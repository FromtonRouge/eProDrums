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

#include "SongTechniques.h"

#include "SongPattern.h"

#include <QtCore/QCoreApplication>

#include <algorithm>
#include <cmath>
#include <functional>
#include <map>
#include <set>
#include <vector>

namespace
{
	QString tr(const char* szText) {return QCoreApplication::translate("SongTechniques", szText);}

	const double FAST_SNARE_GAP = 0.14;		// s, sixteenth notes from 107 bpm
	const double RUFF_GAP = 0.09;			// s, three notes are enough: thirty-second notes from 83 bpm
	const double FAST_GAP = 0.17;			// s, sixteenth notes from 88 bpm: for one foot, or for one hand on a cymbal
	const int MIN_SNARE_HITS = 4;
	const int MIN_RUFF_HITS = 3;
	const int MIN_CYMBAL_HITS = 8;
	const int MIN_FILL_HITS = 3;			// In a beat
	const int LONG_PART = 8;				// Beats: it is a groove, not a fill any more
	const int MIN_FILL_KICKS = 2;			// Between the hands: one is only an accent
	const double BLAST_GAP = 0.16;			// s, the snare on the sixteenth notes from 94 bpm: slower, it is a build-up of a pop song
	const int MIN_BLAST_HITS = 8;
	const int READING_BARS = 4;				// The eyes know what was in the last bars

	struct Beat
	{
		int					index = 0;		///< In the song, the empty ones also have a number
		int					bar = 0;
		int					inBar = 0;
		quint32				tick = 0;
		bool				bCompound = false;	///< In 6/8: the eighth notes are not triplets
		SongPattern::Notes	notes;

		/// Different moments with one of these pads
		template <typename Function> int count(const Function& isPad) const
		{
			std::set<int> positions;
			for (const SongPattern::Note& note : notes)
			{
				if (isPad(note.pad))
				{
					positions.insert(note.position);
				}
			}
			return int(positions.size());
		}
	};

	std::vector<Beat> getBeats(const SongChart& chart, const std::vector<const SongChart::Chord*>& chords)
	{
		std::vector<Beat> beats;
		const double quarter = chart.getResolution();
		int bar = 0;
		int firstBeat = 0; // Of the bar
		SongChart::Measure measure = chart.getMeasureAt(0);
		const auto countBeats = [&]() {return std::max(1, int(std::ceil((measure.end-measure.start)/quarter-0.05)));};
		for (const SongChart::Chord* pChord : chords)
		{
			for (; pChord->tick+quarter/30>=measure.end; measure=chart.getMeasureAt(++bar)) // A little early in the next bar
			{
				firstBeat += countBeats();
			}
			const int position = SongPattern::toPosition(std::max(0., (double(pChord->tick)-measure.start)*SongPattern::BEAT/quarter));
			const int inBar = std::min(position/SongPattern::BEAT, countBeats()-1);
			if (beats.empty() || beats.back().index!=firstBeat+inBar)
			{
				Beat beat;
				beat.index = firstBeat+inBar;
				beat.bar = bar;
				beat.inBar = inBar;
				beat.tick = measure.start+quint32(inBar*quarter);
				beat.bCompound = measure.beatUnit>=8 && measure.beatCount%3==0 && measure.beatCount>3;
				beats.push_back(beat);
			}
			for (const SongChart::Note& note : pChord->notes)
			{
				beats.back().notes.push_back({position-inBar*SongPattern::BEAT, note.pad});
			}
		}
		for (Beat& rBeat : beats)
		{
			std::sort(rBeat.notes.begin(), rBeat.notes.end());
		}
		return beats;
	}

	/// @param maxGap Beats between two of them, 1 if they follow each other. @return First and last indexes of the parts
	std::vector<std::pair<size_t, size_t>> getParts(const std::vector<Beat>& beats, const std::vector<bool>& selected, int maxGap)
	{
		std::vector<std::pair<size_t, size_t>> parts;
		for (size_t i=0; i<beats.size(); ++i)
		{
			if (!selected[i])
			{
				continue;
			}
			if (!parts.empty() && beats[i].index-beats[parts.back().second].index<=maxGap)
			{
				parts.back().second = i;
			}
			else
			{
				parts.push_back({i, i});
			}
		}
		return parts;
	}

	int getLength(const std::vector<Beat>& beats, const std::pair<size_t, size_t>& part) {return beats[part.second].index-beats[part.first].index+1;}

	/// @return true if the bass drum is played alone between the hits of the hands, as in the triplets hand, hand, foot
	bool isKickFill(const std::vector<Beat>& beats, const std::pair<size_t, size_t>& part)
	{
		std::set<int> hands;
		std::set<int> others; // The bass drum is not alone with a cymbal: it is an accent
		std::set<int> kicks;
		for (size_t i=part.first; i<=part.second; ++i)
		{
			for (const SongPattern::Note& note : beats[i].notes)
			{
				const int position = beats[i].index*SongPattern::BEAT+note.position;
				const bool bHand = note.pad==SongChart::RED || SongPattern::isTom(note.pad);
				(note.pad==SongChart::KICK ? kicks : bHand ? hands : others).insert(position);
			}
		}
		return !hands.empty() && std::count_if(kicks.begin(), kicks.end(), [&](int position)
		{
			return position>*hands.begin() && position<*hands.rbegin() && !hands.count(position) && !others.count(position);
		})>=MIN_FILL_KICKS;
	}

	/// @return The fills, and the ones with the bass drum between the hands
	std::pair<int, int> countFills(const std::vector<Beat>& beats)
	{
		std::map<std::pair<int, int>, const Beat*> places;
		std::vector<bool> selected;
		for (const Beat& beat : beats)
		{
			places[{beat.bar, beat.inBar}] = &beat;
			selected.push_back(beat.count([](int pad) {return pad==SongChart::RED || SongPattern::isTom(pad);})>=MIN_FILL_HITS && beat.count(SongPattern::isCymbal)<=1);
		}
		std::pair<int, int> count(0, 0);
		for (const auto& part : getParts(beats, selected, 1))
		{
			// The same thing in the bars around: it is the rhythm of the song
			const auto isRepeated = [&](int distance)
			{
				for (size_t i=part.first; i<=part.second; ++i)
				{
					const auto it = places.find({beats[i].bar+distance, beats[i].inBar});
					if (it==places.end() || !(it->second->notes==beats[i].notes))
					{
						return false;
					}
				}
				return true;
			};
			if (getLength(beats, part)<LONG_PART && !isRepeated(-1) && !isRepeated(1) && !isRepeated(-2) && !isRepeated(2))
			{
				++count.first;
				count.second += isKickFill(beats, part);
			}
		}
		return count;
	}

	/// The first and the last note of a triplet on a pad, without the one in the middle nor the eighth note
	int countShuffle(const std::vector<Beat>& beats)
	{
		const int THIRD = SongPattern::BEAT/3;
		return int(std::count_if(beats.begin(), beats.end(), [THIRD](const Beat& beat)
		{
			std::map<int, std::set<int>> positions;
			for (const SongPattern::Note& note : beat.notes)
			{
				if (note.pad!=SongChart::KICK)
				{
					positions[note.pad].insert(note.position);
				}
			}
			return !beat.bCompound && std::any_of(positions.begin(), positions.end(), [THIRD](const std::pair<const int, std::set<int>>& pad)
			{
				return pad.second.count(0) && pad.second.count(2*THIRD) && !pad.second.count(THIRD) && !pad.second.count(SongPattern::BEAT/2);
			});
		}));
	}

	/// The bass drum on the second or on the last sixteenth note, under the hands. After another bass drum, it is a fast kick
	int countOffbeatKicks(const std::vector<Beat>& beats)
	{
		const int SIXTEENTH = SongPattern::BEAT/4;
		return int(std::count_if(beats.begin(), beats.end(), [SIXTEENTH](const Beat& beat)
		{
			std::set<int> kicks;
			bool bHands = false;
			for (const SongPattern::Note& note : beat.notes)
			{
				if (note.pad==SongChart::KICK)
				{
					kicks.insert(note.position);
				}
				bHands = bHands || note.pad!=SongChart::KICK;
			}
			return bHands && !beat.bCompound && ((kicks.count(SIXTEENTH) && !kicks.count(0)) || (kicks.count(3*SIXTEENTH) && !kicks.count(2*SIXTEENTH)));
		}));
	}

	/// The snare all the time, very fast, with a bass drum for each hit. @return Beats
	int countBlastBeats(const std::vector<const SongChart::Chord*>& chords, quint32 resolution)
	{
		const auto has = [](const SongChart::Chord* pChord, int pad)
		{
			return std::any_of(pChord->notes.begin(), pChord->notes.end(), [pad](const SongChart::Note& note) {return note.pad==pad && !note.isLane();});
		};
		double beats = 0;
		size_t first = 0;
		size_t last = 0;
		int hits = 0;
		const auto finish = [&]()
		{
			if (hits>=MIN_BLAST_HITS)
			{
				const auto kicks = std::count_if(chords.begin()+first, chords.begin()+last+1, [&has](const SongChart::Chord* pChord) {return has(pChord, SongChart::KICK);});
				beats += kicks>=hits-1 ? double(chords[last]->tick-chords[first]->tick)/resolution : 0;
			}
			hits = 0;
		};
		for (size_t i=0; i<chords.size(); ++i)
		{
			if (!has(chords[i], SongChart::RED))
			{
				continue;
			}
			if (hits>0 && chords[i]->time-chords[last]->time>BLAST_GAP)
			{
				finish();
			}
			first = hits==0 ? i : first;
			last = i;
			++hits;
		}
		finish();
		return int(std::lround(beats));
	}

	int countTomGrooves(const std::vector<Beat>& beats)
	{
		std::vector<bool> selected;
		for (const Beat& beat : beats)
		{
			selected.push_back(beat.count(SongPattern::isTom)>=2 && beat.count(SongPattern::isCymbal)<=1);
		}
		int count = 0;
		for (const auto& part : getParts(beats, selected, 2))
		{
			const int length = getLength(beats, part);
			count += length>=LONG_PART ? length : 0;
		}
		return count;
	}

	/// Only the parts which are marked by the author: the same rhythm without this mark is usually something else
	int countDisco(const std::vector<Beat>& beats, const SongChart::Hints& hints)
	{
		return int(std::count_if(beats.begin(), beats.end(), [&hints](const Beat& beat)
		{
			return std::any_of(hints.disco.begin(), hints.disco.end(), [&beat](const SongChart::Hints::Part& part) {return beat.tick>=part.start && beat.tick<part.end;});
		}));
	}

	int countReading(const std::vector<Beat>& beats)
	{
		int count = 0;
		for (size_t i=0; i<beats.size(); ++i)
		{
			bool bKnown = false;
			for (size_t j=i; j>0 && !bKnown && beats[j-1].bar>=beats[i].bar-READING_BARS; --j)
			{
				bKnown = beats[j-1].notes==beats[i].notes;
			}
			count += !bKnown;
		}
		return count;
	}

	/// On the snare, as in a score: the authors write a flam on two pads. @param chords Marked for a score
	int countFlams(const std::vector<const SongChart::Chord*>& chords)
	{
		return int(std::count_if(chords.begin(), chords.end(), [](const SongChart::Chord* pChord)
		{
			return std::any_of(pChord->notes.begin(), pChord->notes.end(), [](const SongChart::Note& note) {return note.bFlam && note.pad==SongChart::RED;});
		}));
	}

	/// From closed to open, in the same rhythm
	int countOpenings(const SongChart::Hints& hints, const std::vector<const SongChart::Chord*>& chords, quint32 resolution)
	{
		if (hints.hiHatOpen.empty())
		{
			return SongTechniques::UNKNOWN;
		}
		std::vector<quint32> hits = hints.hiHatHits;
		if (hits.empty())
		{
			for (const SongChart::Chord* pChord : chords)
			{
				if (std::any_of(pChord->notes.begin(), pChord->notes.end(), [](const SongChart::Note& note) {return note.pad==SongChart::YELLOW_CYMBAL;}))
				{
					hits.push_back(pChord->tick);
				}
			}
		}
		int count = 0;
		bool bPreviousOpen = true;
		quint32 previous = 0;
		for (quint32 tick : hits)
		{
			const quint32 margin = resolution/32; // The marks are not always exactly at the same place
			const bool bOpen = std::any_of(hints.hiHatOpen.begin(), hints.hiHatOpen.end(), [tick, margin](const SongChart::Hints::Part& part) {return tick+margin>=part.start && tick+margin<part.end;});
			count += bOpen && !bPreviousOpen && tick-previous<=2*resolution;
			bPreviousOpen = bOpen;
			previous = tick;
		}
		return count;
	}
}

/**
 * The track of the Elite Drums has the drums of a real kit: its author has written the flams, the open hi-hat and the force of the hits. Nothing to guess.
 */
void SongTechniques::readElite(const SongChart::Track& elite, quint32 resolution, SongTechniques& rResult)
{
	int dynamics = 0;
	int flams = 0;
	int openings = 0;
	int rolls = 0;
	int otherRolls = 0;
	bool bPreviousOpen = true;
	quint32 previous = 0;
	for (const SongChart::Chord& chord : elite.chords)
	{
		if (chord.bFreeEnding)
		{
			continue;
		}
		bool bFlam = false;
		for (const SongChart::Note& note : chord.notes)
		{
			dynamics += note.bGhost || note.bAccent;
			bFlam = bFlam || (note.bFlam && note.pad!=SongChart::ELITE_KICK);
			rolls += note.pad==SongChart::ELITE_SNARE && note.bTremolo && note.bLaneStart;
			otherRolls += note.pad!=SongChart::ELITE_SNARE && note.pad!=SongChart::ELITE_KICK && note.bTremolo && note.bLaneStart;
			if (note.pad==SongChart::ELITE_HI_HAT)
			{
				// From closed to open, in the same rhythm. The drummer chooses for some notes: they change nothing
				openings += note.bOpen && !bPreviousOpen && chord.tick-previous<=2*resolution;
				bPreviousOpen = note.bAnyHiHat ? bPreviousOpen : note.bOpen;
				previous = chord.tick;
			}
		}
		flams += bFlam;
	}
	rResult._counts[DYNAMICS] = dynamics;
	rResult._counts[FLAMS] = flams;
	rResult._counts[HI_HAT_OPENINGS] = openings;
	rResult._counts[SNARE_ROLLS] = std::max(rResult._counts[SNARE_ROLLS], rolls);
	rResult._counts[OTHER_ROLLS] = std::max(rResult._counts[OTHER_ROLLS], otherRolls);
}

SongTechniques SongTechniques::compute(const SongChart& chart)
{
	SongTechniques result;
	const SongChart::Track& elite = chart.getTrack(SongChart::ELITE, SongChart::EXPERT);
	SongChart::Track track = chart.getTrack(SongChart::PRO, SongChart::EXPERT);
	if (track.chords.empty())
	{
		track = SongChart::toPro(elite); // A song for the Elite Drums only: nearly the same notes
	}
	chart.markScore(track); // The flams
	std::vector<const SongChart::Chord*> chords;
	for (const SongChart::Chord& chord : track.chords)
	{
		if (!chord.bFreeEnding)
		{
			chords.push_back(&chord);
		}
	}
	if (chords.empty())
	{
		return result;
	}
	const SongChart::Hints& hints = chart.getHints();
	const quint32 resolution = quint32(chart.getResolution());
	const std::vector<Beat>& beats = getBeats(chart, chords);
	result._counts.fill(0);

	int snareHits = 0;		// Fast ones, one after the other
	int ruffHits = 0;		// Very fast ones
	bool bRuff = false;
	double lastSnare = -1;
	double lastKick = -1;
	std::map<int, std::vector<const SongChart::Chord*>> cymbals;
	double cymbalBeats = 0;
	const auto finishSnare = [&]()
	{
		result._counts[FAST_SNARE] += snareHits>=MIN_SNARE_HITS || bRuff;
		snareHits = 0;
		ruffHits = 0;
		bRuff = false;
	};
	const auto finishCymbal = [&](std::vector<const SongChart::Chord*>& rHits)
	{
		if (rHits.size()>=size_t(MIN_CYMBAL_HITS))
		{
			cymbalBeats += double(rHits.back()->tick-rHits.front()->tick)/resolution;
		}
		rHits.clear();
	};
	for (const SongChart::Chord* pChord : chords)
	{
		const auto find = [pChord](int pad) -> const SongChart::Note*
		{
			const auto it = std::find_if(pChord->notes.begin(), pChord->notes.end(), [pad](const SongChart::Note& note) {return note.pad==pad;});
			return it!=pChord->notes.end() ? &*it : nullptr;
		};
		const SongChart::Note* pSnare = find(SongChart::RED);
		result._counts[SNARE_ROLLS] += pSnare && pSnare->bTremolo && pSnare->bLaneStart;
		result._counts[DYNAMICS] += int(std::count_if(pChord->notes.begin(), pChord->notes.end(), [](const SongChart::Note& note) {return note.bGhost || note.bAccent;}));
		for (const SongChart::Note& note : pChord->notes)
		{
			result._counts[OTHER_ROLLS] += note.bTremolo && note.bLaneStart && note.pad!=SongChart::RED && note.pad!=SongChart::KICK;
			result._counts[TWO_PAD_ROLLS] += note.bTrill && note.bLaneStart;
		}

		// The bass drum can be played at the same time
		const bool bOtherHand = std::any_of(pChord->notes.begin(), pChord->notes.end(), [](const SongChart::Note& note) {return note.pad!=SongChart::RED && note.pad!=SongChart::KICK;});
		if (bOtherHand || (pSnare && (pSnare->isLane() || pChord->time-lastSnare>FAST_SNARE_GAP)))
		{
			finishSnare();
		}
		if (pSnare && !bOtherHand && !pSnare->isLane())
		{
			++snareHits;
			ruffHits = snareHits>1 && pChord->time-lastSnare<=RUFF_GAP ? ruffHits+1 : 1;
			bRuff = bRuff || ruffHits>=MIN_RUFF_HITS;
			lastSnare = pChord->time;
		}
		if (find(SongChart::KICK))
		{
			result._counts[FAST_KICK] += lastKick>=0 && pChord->time-lastKick<FAST_GAP;
			lastKick = pChord->time;
		}
		for (int pad : {SongChart::YELLOW_CYMBAL, SongChart::BLUE_CYMBAL})
		{
			const SongChart::Note* pCymbal = find(pad);
			if (pCymbal && !pCymbal->isLane())
			{
				std::vector<const SongChart::Chord*>& rHits = cymbals[pad];
				if (!rHits.empty() && pChord->time-rHits.back()->time>FAST_GAP)
				{
					finishCymbal(rHits);
				}
				rHits.push_back(pChord);
			}
		}
	}
	finishSnare();
	for (auto& rItem : cymbals)
	{
		finishCymbal(rItem.second);
	}

	const std::pair<int, int> fills = countFills(beats);
	result._counts[FILLS] = fills.first;
	result._counts[KICK_FILLS] = fills.second;

	// With the two pedals if the song has them: in Expert, half of the bass drums of a fast part are missing
	const SongChart::Track& twoPedals = chart.getTrack(SongChart::PRO, SongChart::EXPERT_PLUS);
	std::vector<const SongChart::Chord*> allKicks;
	for (const SongChart::Chord& chord : twoPedals.chords)
	{
		if (!chord.bFreeEnding)
		{
			allKicks.push_back(&chord);
		}
	}
	result._counts[BLAST_BEATS] = countBlastBeats(allKicks.empty() ? chords : allKicks, resolution);
	result._counts[OFFBEAT_KICK] = countOffbeatKicks(beats);
	result._counts[SHUFFLE] = countShuffle(beats);
	result._counts[FLAMS] = countFlams(chords);
	result._counts[TOM_GROOVES] = countTomGrooves(beats);
	result._counts[FAST_CYMBALS] = int(std::lround(cymbalBeats));
	result._counts[DYNAMICS] = hints.bDynamics ? result._counts[DYNAMICS] : int(UNKNOWN);
	result._counts[SOLOS] = int(hints.solos.size());
	result._counts[HI_HAT_OPENINGS] = countOpenings(hints, chords, resolution);
	result._counts[DISCO] = countDisco(beats, hints);
	result._counts[DOUBLE_PEDAL] = std::max(0, chart.getTrack(SongChart::PRO, SongChart::EXPERT_PLUS).getNoteCount()-track.getNoteCount());
	result._counts[TRIPLETS] = int(std::count_if(beats.begin(), beats.end(), [](const Beat& beat)
	{
		return !beat.bCompound && std::any_of(beat.notes.begin(), beat.notes.end(), [](const SongPattern::Note& note) {return note.position%8==0 && note.position%SongPattern::BEAT!=0 && note.position!=SongPattern::BEAT/2;});
	}));
	for (int bar=beats.front().bar; bar<=beats.back().bar; ++bar)
	{
		const SongChart::Measure& measure = chart.getMeasureAt(bar);
		result._counts[OTHER_METERS] += std::abs(double(measure.end)-measure.start-4.*resolution)>resolution/10.;
	}
	result._counts[READING] = countReading(beats);
	if (!elite.chords.empty())
	{
		readElite(elite, resolution, result);
		// The two pedals at the same time are one note, a flam
		const SongChart::Track& plus = chart.getTrack(SongChart::ELITE, SongChart::EXPERT_PLUS);
		int together = 0;
		for (const SongChart::Chord& chord : plus.chords)
		{
			together += std::any_of(chord.notes.begin(), chord.notes.end(), [](const SongChart::Note& note) {return note.pad==SongChart::ELITE_KICK && note.bFlam;});
		}
		result._counts[DOUBLE_PEDAL] = std::max(result._counts[DOUBLE_PEDAL], plus.getNoteCount()+together-elite.getNoteCount());
	}
	return result;
}

double SongTechniques::getRate(int technique, double length) const
{
	const double MIN_LENGTH = 30; // s
	return has(technique) ? 60*get(technique)/std::max(MIN_LENGTH, length) : 0;
}

QString SongTechniques::getText(int technique) const
{
	const int count = get(technique);
	switch (technique)
	{
		case FILLS: return tr("fills: %1").arg(count);
		case KICK_FILLS: return tr("fills with the kick: %1").arg(count);
		case SNARE_ROLLS: return tr("snare rolls: %1").arg(count);
		case OTHER_ROLLS: return tr("tom and cymbal rolls: %1").arg(count);
		case TWO_PAD_ROLLS: return tr("rolls on two pads: %1").arg(count);
		case FAST_SNARE: return tr("fast snare parts: %1").arg(count);
		case FLAMS: return tr("snare flams: %1").arg(count);
		case TOM_GROOVES: return tr("grooves on the toms: %1 beats").arg(count);
		case FAST_CYMBALS: return tr("fast hi-hat or ride: %1 beats").arg(count);
		case DYNAMICS: return tr("ghost notes and accents: %1").arg(count);
		case SOLOS: return tr("drum solos: %1").arg(count);
		case BLAST_BEATS: return tr("blast beats: %1 beats").arg(count);
		case HI_HAT_OPENINGS: return tr("hi-hat openings: about %1").arg(count);
		case DISCO: return tr("disco: %1 beats").arg(count);
		case FAST_KICK: return tr("fast kicks: %1").arg(count);
		case OFFBEAT_KICK: return tr("off-beat kicks: %1 beats").arg(count);
		case DOUBLE_PEDAL: return tr("double pedal: %1 notes in Expert+").arg(count);
		case TRIPLETS: return tr("triplets: %1 beats").arg(count);
		case SHUFFLE: return tr("shuffle: %1 beats").arg(count);
		case OTHER_METERS: return tr("not in 4/4: %1 bars").arg(count);
		default: return tr("new rhythms to read: %1").arg(count);
	}
}

QStringList SongTechniques::getTexts() const
{
	QStringList texts;
	for (int i=0; i<COUNT; ++i)
	{
		if (has(i) && !isRelative(i))
		{
			texts << getText(i);
		}
	}
	return texts;
}

QString SongTechniques::getGroupName(int group) {return group==HANDS ? tr("Hands") : group==FEET ? tr("Feet and hi-hat") : tr("Rhythm and reading");}

QString SongTechniques::getName(int technique)
{
	switch (technique)
	{
		case FILLS: return tr("Fills");
		case KICK_FILLS: return tr("Fills with the kick");
		case SNARE_ROLLS: return tr("Snare rolls");
		case OTHER_ROLLS: return tr("Tom and cymbal rolls");
		case TWO_PAD_ROLLS: return tr("Rolls on two pads");
		case FAST_SNARE: return tr("Fast snare");
		case FLAMS: return tr("Snare flams");
		case TOM_GROOVES: return tr("Grooves on the toms");
		case FAST_CYMBALS: return tr("Fast hi-hat or ride");
		case DYNAMICS: return tr("Ghost notes, accents");
		case SOLOS: return tr("Drum solos");
		case BLAST_BEATS: return tr("Blast beats");
		case HI_HAT_OPENINGS: return tr("Hi-hat openings");
		case DISCO: return tr("Disco beats");
		case FAST_KICK: return tr("Fast kick, one foot");
		case OFFBEAT_KICK: return tr("Off-beat kick");
		case DOUBLE_PEDAL: return tr("Double pedal");
		case TRIPLETS: return tr("Triplets");
		case SHUFFLE: return tr("Shuffle, swing");
		case OTHER_METERS: return tr("Not in 4/4");
		case READING: return tr("Hard to read");
		default: return QString();
	}
}

QString SongTechniques::getToolTip(int technique)
{
	switch (technique)
	{
		case FILLS: return tr("Short parts on the snare and the toms. They are not marked in the songs: eProDrums finds them with the notes");
		case KICK_FILLS: return tr("The fills where the bass drum is played alone at least twice between the hits of the hands, as the triplets hand, hand, foot");
		case SNARE_ROLLS: return tr("The special lanes of the snare in YARG: double strokes or buzz rolls, the extra hits are free");
		case OTHER_ROLLS: return tr("The special lanes of YARG on a tom or on a cymbal: a roll on the floor tom, a crescendo on a crash. The extra hits are free");
		case TWO_PAD_ROLLS: return tr("The special lanes of YARG with two pads, one hand on each: the snare and a tom, two toms, two cymbals. The extra hits are free");
		case FAST_SNARE: return tr("4 fast hits or more on the snare, or 3 very fast ones, outside the lanes: each one counts");
		case FLAMS: return tr("The snare and the first tom at the same time: the usual way to write a flam. The two hands of the drummer on the screen tell it. Without them: not when the other hand plays the rhythm on the toms.\nWith a track for the Elite Drums: the flams written by its author");
		case TOM_GROOVES: return tr("At least 8 beats on the toms");
		case FAST_CYMBALS: return tr("Long parts with fast notes on the hi-hat or on the ride, with one hand");
		case DYNAMICS: return tr("Only the songs which have them: a few authors write them. The tracks for the Elite Drums always have them");
		case SOLOS: return tr("Only the ones marked by the author of the song");
		case BLAST_BEATS: return tr("The fast beats of metal: the snare at least 8 times in a row, about 6 times in a second or more, with a bass drum for each hit. "
			"They are not marked in the songs: eProDrums finds them with the notes, with the two pedals if the song has an Expert+ mode");
		case HI_HAT_OPENINGS: return tr("Probable ones: when the drummer on the screen opens the hi-hat. Not known in all the songs.\nWith a track for the Elite Drums: the real ones");
		case DISCO: return tr("The hi-hat in sixteenth notes with the two hands: only the parts marked as disco by the author of the song");
		case FAST_KICK: return tr("Two fast notes of the bass drum or more, in Expert");
		case OFFBEAT_KICK: return tr("The bass drum on the second or on the last sixteenth note of a beat, under the hands, and not after another bass drum");
		case DOUBLE_PEDAL: return tr("The songs with an Expert+ mode. In Expert, they are still played with one pedal");
		case TRIPLETS: return tr("Beats divided in three");
		case SHUFFLE: return tr("The first and the last note of a triplet on a pad, without the one in the middle: the rhythm of the blues and of the swing");
		case OTHER_METERS: return tr("3/4, 6/8, 7/4... or only some bars");
		case READING: return tr("Many different rhythms, that change all the time. With: more than half of your songs");
		default: return QString();
	}
}

QString SongTechniques::getKey(int technique)
{
	static const QStringList KEYS = {"fills", "fills_with_kick", "snare_rolls", "tom_and_cymbal_rolls", "two_pad_rolls", "fast_snare", "snare_flams", "tom_grooves", "fast_hi_hat_or_ride",
		"ghost_notes_and_accents", "drum_solos", "blast_beats", "hi_hat_openings", "disco_beats", "fast_kick", "offbeat_kick", "double_pedal", "triplets", "shuffle", "not_in_4_4", "hard_to_read"};
	return KEYS.value(technique); // Empty if it does not exist
}

int SongTechniques::fromKey(const QString& key)
{
	for (int i=0; i<COUNT; ++i)
	{
		if (getKey(i)==key)
		{
			return i;
		}
	}
	return -1;
}

QString SongTechniques::toString() const
{
	QStringList values;
	for (int count : _counts)
	{
		values << QString::number(count);
	}
	return values.join(' ');
}

SongTechniques SongTechniques::fromString(const QString& text)
{
	SongTechniques result;
	const QStringList& values = text.split(' ', Qt::SkipEmptyParts);
	for (int i=0; i<COUNT && values.size()==COUNT; ++i)
	{
		result.set(i, values[i].toInt());
	}
	return result;
}
