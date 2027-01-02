// ============================================================
// 
// This file is a part of the eProDrums rock band project
// 
// Copyright (C) 2012 by Vissale Neang <fromtonrouge at gmail dot com>
// 
// This program is free software; you can redistribute it and/or
// modify it under the terms of the GNU General Public License as
// published by the Free Software Foundation; either version 2 of
// the License or (at your option) version 3 or any later version
// 
// This program is distributed in the hope that it will be useful,
// but WITHOUT ANY WARRANTY; without even the implied warranty of
// MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
// GNU General Public License for more details.
// 
// You should have received a copy of the GNU General Public License
// along with this program.  If not, see <http://www.gnu.org/licenses/>.
// 
// ============================================================ 

#include "SongPlay.h"

#include <algorithm>
#include <cmath>
#include <limits>

namespace
{
	const double COUNTDOWN = 9; // In s: the hits are free in a silence of this length
	const int NOBODY = -1; // No pad

	/**
	 * Works as YARG: the time goes from one event to the next one, a hit or the end of the time to play a note.
	 */
	class Referee
	{
	public:
		Referee(const SongChart& chart, const SongChart::Track& track, const YargReplay::Player& player, SongPlay& rPlay):
			_chart(chart), _chords(track.chords), _endings(track.endings), _lastFree(track.lastFree), _player(player), _rPlay(rPlay)
		{
			double last = 0;
			int phraseCount = 0;
			const double ending = _endings.empty() ? std::numeric_limits<double>::max() : _endings[0].start;
			for (size_t i=0; i<_chords.size(); ++i)
			{
				const SongChart::Chord& chord = _chords[i];
				_firstNotes.push_back(int(_rPlay.notes.size()));
				_pendingCounts.push_back(int(chord.notes.size()));
				for (const SongChart::Note& note : chord.notes)
				{
					_rPlay.notes.push_back({int(i), note.pad, chord.time, NOT_PLAYED, 0});
				}
				_rPlay.noteCount += chord.bFreeEnding ? 0 : int(chord.notes.size());
				phraseCount = std::max(phraseCount, chord.phrase+1);

				if (chord.time-last>=COUNTDOWN && last<ending)
				{
					_countdowns.push_back({last, std::min(chord.time, ending)});
				}
				last = chord.time;

				// Time to play it
				const double half = i+1<_chords.size() ? (_chords[i+1].time-chord.time)/2 : _player.window.max/2;
				const double before = i>0 ? (chord.time-_chords[i-1].time)/2 : half;
				const double length = _player.window.getLength(before+half);
				_fronts.push_back(chord.time+_player.window.getFront(length));
				_backs.push_back(chord.time+_player.window.getBack(length));
			}
			_lostPhrases.resize(phraseCount, false);
			_quarterBar = 2*_chart.getMeasureResolution();
		}

		void run()
		{
			for (const YargReplay::Hit& hit : _player.hits)
			{
				advance(hit.time);
				_pad = hit.pad;
				_velocity = hit.velocity;
				_hitTime = hit.time;
				if (_pad!=NOBODY)
				{
					onLaneHit();
				}
				update(hit.time);
				_pad = NOBODY;
			}
			advance(std::numeric_limits<double>::max());
			for (SongPlay::Note& rNote : _rPlay.notes)
			{
				rNote.state = rNote.state==NOT_PLAYED ? int(SongPlay::MISSED) : rNote.state;
			}
		}

	private:
		static const int NOT_PLAYED = -1;

		/// The notes that nobody can play any more are missed
		void advance(double time)
		{
			while (_index<int(_chords.size()))
			{
				const double end = std::nextafter(_backs[_index], std::numeric_limits<double>::max());
				if (end>=time)
				{
					break;
				}
				const int index = _index;
				update(std::max(end, _time));
				if (_index==index)
				{
					break;
				}
			}
		}

		void update(double time)
		{
			_time = time;
			do
			{
				_bAgain = false;
				updateEnding();
				updateStarPower();
				if (_index<int(_chords.size()))
				{
					findNote();
				}
				_pad = _index<int(_chords.size()) ? _pad : NOBODY;
			} while (_bAgain);
		}

		void updateEnding()
		{
			if (!_endings.empty())
			{
				if (_time>=_endings[0].start && !_bEnding && !_bEndingDone)
				{
					_bEnding = true;
					_bFree = true;
				}
				else if (_time>_endings[0].end)
				{
					_bFree = false;
				}
			}
		}

		void updateStarPower()
		{
			const quint32 position = _chart.getMeasureTick(_time);
			if (_bStarPower)
			{
				_starPower -= std::min(_starPower, position-_position);
				_bStarPower = _starPower>0;
			}
			_position = position;
		}

		bool canActivate() const {return _starPower>=2*_quarterBar;}

		bool isInCountdown() const
		{
			return std::any_of(_countdowns.begin(), _countdowns.end(), [this](const SongChart::Range& range) {return _time>=range.start && _time<range.end;});
		}

		SongPlay::Note& getNote(int chord, int index) {return _rPlay.notes[_firstNotes[chord]+index];}
		bool isPlayed(int chord, int index) {return getNote(chord, index).state!=NOT_PLAYED;}

		void findNote()
		{
			for (int i=_index; i<int(_chords.size()); ++i)
			{
				const SongChart::Chord& chord = _chords[i];
				if (_time<_fronts[i] || _time>_backs[i])
				{
					if (i==_index && _time>_backs[i])
					{
						for (int j=0; j<int(chord.notes.size()); ++j)
						{
							if (isPlayed(i, j) || playRoll(i, j))
							{
								continue;
							}
							const SongChart::Note& note = chord.notes[j];
							if (note.bKickLane && !note.bKickLaneStart && chord.time<=_kickLaneEnd)
							{
								hit(i, j, SongPlay::GIVEN);
							}
							else if (note.bActivator && canActivate())
							{
								hit(i, j, SongPlay::GIVEN, true);
							}
							else
							{
								miss(i, j);
							}
						}
					}
					break;
				}

				bool bHit = false;
				for (int j=0; j<int(chord.notes.size()) && !bHit; ++j)
				{
					if (chord.notes[j].pad==_pad && _pad!=NOBODY)
					{
						// A note already played on this pad also takes the hit
						hit(i, j, SongPlay::RIGHT);
						bHit = true;
					}
				}
				if (bHit)
				{
					_pad = NOBODY;
					break;
				}
			}
			if (_pad!=NOBODY)
			{
				addExtraHit();
				_pad = NOBODY;
			}
		}

		void addExtraHit()
		{
			if (_index==0 || _index>=int(_chords.size()) || isInCountdown() || _bFree || isInLane() || isNearLane())
			{
				return;
			}
			const SongChart::Chord& chord = _chords[_index];
			if (chord.phrase==_chords[_index-1].phrase) // Not lost before its first note
			{
				losePhrase(chord.phrase);
			}
			_streak = 0;
			_rPlay.extraHits.push_back({_time, _pad, _velocity});
		}

		void losePhrase(int phrase)
		{
			if (phrase>=0)
			{
				_lostPhrases[phrase] = true;
			}
		}

		void hit(int chord, int index, int state, bool bFill=false)
		{
			SongPlay::Note& rNote = getNote(chord, index);
			if (rNote.state!=NOT_PLAYED)
			{
				return;
			}
			const SongChart::Chord& current = _chords[chord];
			const SongChart::Note& note = current.notes[index];
			rNote.state = state;
			rNote.offset = state==SongPlay::RIGHT ? 1000*(_time-current.time) : 0;
			--_pendingCounts[chord];
			skipPreviousNotes(chord);
			if (_bEnding && current.bFreeEnding)
			{
				rNote.state = SongPlay::FREE;
				onPlayed(chord);
				startLane(chord, note);
				return;
			}

			if (current.phrase>=0 && !_lostPhrases[current.phrase])
			{
				if (_bStarPower && _player.bNoOverlap)
				{
					losePhrase(current.phrase);
				}
				else if (current.bPhraseEnd && isRight(chord))
				{
					_starPower = std::min(_starPower+(current.bUnison && _player.bUnisonBonus ? 2 : 1)*_quarterBar, 4*_quarterBar);
					++_rPlay.phraseCount;
				}
			}
			if (!bFill && note.bActivator && canActivate() && !_bStarPower && isActivated(chord))
			{
				_bStarPower = true;
				++_rPlay.activationCount;
			}
			if (note.bKickLaneStart)
			{
				_bKickLane = true;
				extendKickLane(_time);
			}
			else if (note.bKickLaneEnd)
			{
				_bKickLane = false;
			}

			_rPlay.longestStreak = std::max(_rPlay.longestStreak, ++_streak);
			++_rPlay.rightCount;
			onPlayed(chord);

			startLane(chord, note);
		}

		void startLane(int chord, const SongChart::Note& note)
		{
			if (!_player.bLanes || !note.isLane())
			{
				return;
			}
			if (note.bLaneStart)
			{
				_lanePad = note.pad;
				if (note.bTrill && chord+1<int(_chords.size()) && _chords[chord+1].notes[0].bTrill)
				{
					_lanePad = _chords[chord+1].notes[0].pad;
					_nextLanePad = note.pad;
				}
				_laneEnd = _time+_player.laneTime;
			}
			else if (note.bLaneEnd)
			{
				_lanePad = _nextLanePad = NOBODY;
			}
		}

		void miss(int chord, int index)
		{
			SongPlay::Note& rNote = getNote(chord, index);
			if (rNote.state!=NOT_PLAYED)
			{
				return;
			}
			const SongChart::Chord& current = _chords[chord];
			const SongChart::Note& note = current.notes[index];
			if (_bEnding && current.bFreeEnding)
			{
				for (int i=0; i<int(current.notes.size()); ++i)
				{
					SongPlay::Note& rFree = getNote(chord, i);
					rFree.state = rFree.state==NOT_PLAYED ? int(SongPlay::FREE) : rFree.state;
				}
				_pendingCounts[chord] = 0;
				onPlayed(chord);
				return;
			}
			rNote.state = SongPlay::MISSED;
			--_pendingCounts[chord];
			losePhrase(current.phrase);
			if (note.bKickLaneStart)
			{
				_bKickLane = true;
			}
			else if (note.bKickLaneEnd)
			{
				_bKickLane = false;
			}
			_streak = 0;
			onPlayed(chord);

			if (note.bLaneStart)
			{
				_lanePad = note.pad;
				_nextLanePad = note.bTremolo || chord+1>=int(_chords.size()) ? NOBODY : _chords[chord+1].notes[0].pad;
			}
			if (note.bLaneEnd && (_lanePad==note.pad || _nextLanePad==note.pad))
			{
				_lanePad = _nextLanePad = NOBODY;
			}
		}

		bool isRight(int chord)
		{
			for (int i=0; i<int(_chords[chord].notes.size()); ++i)
			{
				if (getNote(chord, i).state!=SongPlay::RIGHT && getNote(chord, i).state!=SongPlay::GIVEN)
				{
					return false;
				}
			}
			return true;
		}

		bool isActivated(int chord)
		{
			for (int i=0; i<int(_chords[chord].notes.size()); ++i)
			{
				const int state = getNote(chord, i).state;
				if (_chords[chord].notes[i].bActivator && state!=SongPlay::RIGHT && state!=SongPlay::GIVEN)
				{
					return false;
				}
			}
			return true;
		}

		/// The chord has no more notes to play
		void onPlayed(int chord)
		{
			if (_pendingCounts[chord]<=0)
			{
				if (_bEnding && chord==_lastFree)
				{
					_bEnding = _bFree = false;
					_bEndingDone = true;
				}
				++_index;
				_bAgain = true;
			}
		}

		void skipPreviousNotes(int chord)
		{
			for (int i=chord-1; i>=0 && _pendingCounts[i]>0; --i)
			{
				for (int j=0; j<int(_chords[i].notes.size()); ++j)
				{
					if (!isPlayed(i, j))
					{
						playRoll(i, j);
					}
				}
				for (int j=0; j<int(_chords[i].notes.size()); ++j)
				{
					miss(i, j);
				}
			}
		}

		/// The notes of a roll are given if the drummer plays fast enough
		bool playRoll(int chord, int index)
		{
			const SongChart::Note& note = _chords[chord].notes[index];
			if (!note.isLane() || note.bLaneStart || _chords[chord].time>_laneEnd)
			{
				return false;
			}
			hit(chord, index, SongPlay::GIVEN);
			return true;
		}

		void extendKickLane(double time)
		{
			_kickLaneEnd = time+_player.laneTime*(_player.difficulty==SongChart::EXPERT_PLUS ? 1 : 2); // Two feet or one
		}

		/// The roll continues with this hit
		void onLaneHit()
		{
			if (_index>=int(_chords.size()))
			{
				return;
			}
			const std::vector<SongChart::Note>& notes = _chords[_index].notes;
			if (_pad==SongChart::KICK)
			{
				if (_bKickLane && std::any_of(notes.begin(), notes.end(), [](const SongChart::Note& note) {return note.bKickLane;}))
				{
					extendKickLane(getLastEvent());
				}
			}
			else if (_lanePad==_pad && std::any_of(notes.begin(), notes.end(), [](const SongChart::Note& note) {return note.isLane();}))
			{
				_laneEnd = getLastEvent()+_player.laneTime;
				if (_nextLanePad!=NOBODY)
				{
					std::swap(_lanePad, _nextLanePad);
				}
			}
		}

		bool isInLane() const
		{
			return _pad==SongChart::KICK ? _bKickLane : _lanePad!=NOBODY && (_pad==_lanePad || _pad==_nextLanePad);
		}

		/// A hit just before or just after a roll belongs to it
		bool isNearLane() const
		{
			const bool bKick = _pad==SongChart::KICK;
			if (bKick ? _bKickLane : _lanePad!=NOBODY)
			{
				return false;
			}
			const SongChart::Chord& next = _chords[_index];
			const SongChart::Chord& previous = _chords[_index-1];
			const bool bNext = next.time-_time<_player.laneProtection;
			const bool bPrevious = _time-previous.time<_player.laneProtection;
			if (bKick)
			{
				return (bNext && next.notes[0].bKickLaneStart) || (bPrevious && previous.notes[0].bKickLaneEnd);
			}
			return (bNext && next.notes[0].bLaneStart && isLanePad(_index)) || (bPrevious && previous.notes[0].bLaneEnd && isLanePad(_index-1));
		}

		/// The pad is one of the pads of the roll which starts or ends with this chord
		bool isLanePad(int chord) const
		{
			const SongChart::Note& note = _chords[chord].notes[0];
			const int other = note.bTremolo ? -1 : note.bLaneEnd ? chord-1 : chord+1;
			return note.pad==_pad || (other>=0 && other<int(_chords.size()) && _chords[other].notes[0].pad==_pad);
		}

		/// Last time when something happened in the game before the hit
		double getLastEvent() const
		{
			double last = _time;
			const auto add = [&](double time) {last = time<_hitTime ? std::max(last, time) : last;};
			for (int i=_index; i<int(_chords.size()) && _fronts[i]<=_hitTime; ++i)
			{
				add(_fronts[i]);
				add(_backs[i]);
			}
			add(_bKickLane ? _kickLaneEnd : last);
			add(_lanePad!=NOBODY ? _laneEnd : last);
			for (const SongChart::Range& countdown : _countdowns)
			{
				add(countdown.start);
				add(countdown.end);
			}
			if (_bStarPower && _chart.getMeasureTick(_hitTime)>=_position+_starPower)
			{
				// End of the star power
				double before = _time;
				double after = _hitTime;
				while (after-before>1e-9)
				{
					const double middle = (before+after)/2;
					(_chart.getMeasureTick(middle)>=_position+_starPower ? after : before) = middle;
				}
				add(after);
			}
			return last;
		}

		const SongChart&						_chart;
		const std::vector<SongChart::Chord>&	_chords;
		const std::vector<SongChart::Range>&	_endings;
		const int								_lastFree;
		const YargReplay::Player&				_player;
		SongPlay&								_rPlay;

		std::vector<int>				_firstNotes;	///< Of each chord, in the notes of the result
		std::vector<int>				_pendingCounts;	///< Notes not played yet in each chord
		std::vector<double>				_fronts;
		std::vector<double>				_backs;
		std::vector<SongChart::Range>	_countdowns;
		std::vector<bool>				_lostPhrases;

		double	_time = std::numeric_limits<double>::lowest();
		double	_hitTime = 0;
		int		_index = 0;				///< First chord with notes to play
		bool	_bAgain = false;
		int		_pad = NOBODY;			///< Hit without a note yet
		double	_velocity = 0;
		int		_streak = 0;

		quint32	_quarterBar = 0;
		quint32	_starPower = 0;
		quint32	_position = 0;
		bool	_bStarPower = false;

		bool	_bEnding = false;		///< The free ending is not finished
		bool	_bFree = false;			///< No extra hits
		bool	_bEndingDone = false;

		int		_lanePad = NOBODY;		///< Next pad of the roll
		int		_nextLanePad = NOBODY;	///< The other pad of the roll
		double	_laneEnd = -1;			///< The notes are given until this time
		bool	_bKickLane = false;
		double	_kickLaneEnd = -1;
	};
}

bool SongPlay::isExact(const YargReplay::Player& player) const
{
	return rightCount==player.rightCount && noteCount==player.noteCount && int(extraHits.size())==player.extraHitCount && longestStreak==player.longestStreak;
}

void SongPlay::findUnisonBonus(const SongChart& chart, const SongChart::Track& track, YargReplay::Player& rPlayer)
{
	rPlayer.bUnisonBonus = true;
	if (std::any_of(track.chords.begin(), track.chords.end(), [](const SongChart::Chord& chord) {return chord.bUnison;}) && !compute(chart, track, rPlayer).isExact(rPlayer))
	{
		rPlayer.bUnisonBonus = false;
		rPlayer.bUnisonBonus = !compute(chart, track, rPlayer).isExact(rPlayer);
	}
}

SongPlay SongPlay::compute(const SongChart& chart, const SongChart::Track& track, const YargReplay::Player& player)
{
	SongPlay play;
	Referee(chart, track, player, play).run();
	return play;
}
