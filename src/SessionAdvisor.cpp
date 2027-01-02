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
#pragma once
#include "SessionAdvisor.h"

#include "DoubleHitLearner.h"
#include "MidiMessage.h"
#include "Pad.h"
#include "SettingsProposal.h"
#include "SlotParameter.h"
#include "SongEstimate.h"
#include "SongPlay.h"

#include <QtCore/QJsonArray>

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <limits>
#include <set>
#include <tuple>

namespace
{
	const int MIN_CASES(4);				// Less is not worth a setting
	const int LEAD_TIME(2000);			// ms, messages played before the part: the engine knows where the pedal is
	const int MAX_TIMES(30);			// Hits to look at
	const int MAX_HIHAT_EXERCISES(6);	// The search of the hi-hat plays them many times
	const int MAX_HIHAT_SONGS(2);
	const int SONG_TIME_BEFORE(15000);	// ms, the song can begin before YARG gives its name
	const double SONG_HIHAT_WINDOW(0.1);	// s between a hit of the hi-hat and the note that it should have been

	// A double hit: one or two hits just after a stronger one
	const int CLUSTER_TIME(40);			// ms between a hit and its false hits: more is a fast note of the drummer
	const int MASK_MARGIN(3);			// ms after the last false hit
	const int MAX_CLUSTER(3);			// More is a buzz roll...
	const int MAX_FALSE_LEVEL(60);		// %
	const int BURST_INTERVAL(25);		// ms, on average: ... or the pad which vibrates, if the hits are nearer than the ones of a roll
	const int BURST_LEVEL(30);			// % of the first hit, for all the other ones

	// A freeze: nothing comes from the drum kit, then the hits played meanwhile come in the same instant
	const int STALL_BURST_TIME(5);		// ms
	const int MIN_STALL_HITS(5);
	const int MIN_STALL_SAME(3);		// Hits of the same note: a drummer can't do it, and a double hit is two hits
	const int MIN_STALL_SILENCE(500);	// ms
	const int STALL_BEAT_COUNT(8);		// Beats before the freeze which give their usual interval

	// The same thing seen in the beats of YARG: some are late, then they come back where they would be without the freeze
	const int MIN_LATE_BEAT(150);		// ms
	const int BEAT_MARGIN(40);			// ms
	const int MIN_BEAT_RETURN(30);		// ms, more than the precision of a beat: after a pause, all the beats are moved by the same time
	const int MAX_BEAT_SILENCE(4000);	// ms
	const int MAX_LATE_BEATS(6);
	const int STALL_MARGIN(1000);		// ms between the hits and the beats of the same freeze

	const int MIN_PERIOD_STALLS(3);
	const int MIN_STALL_PERIOD(30000);	// ms
	const int STALL_PERIOD_MARGIN(2000);// ms
	const int MAX_STALL_DATES(8);

	// A very weak hit at the same time as a much stronger one on another pad
	const int WEAK_VELOCITY(20);
	const int CROSSTALK_TIME(8);		// ms
	const int CROSSTALK_RATIO(3);

	// All the hits early or late
	const int MIN_OFFSET(12);			// ms
	const int MIN_OFFSET_NOTES(24);
	const int MIN_PAD_NOTES(8);
	const int MAX_PAD_SPREAD(10);		// ms
	const int MIN_DELAY(-100);			// Same limits as in the metronome
	const int MAX_DELAY(300);
	const int MIN_BEAT_OFFSET(10);		// ms

	// A pad which is often at the maximum
	const int MIN_CLIP_HITS(10);
	const int CLIP_PERCENT(30);

	typedef std::tuple<int, int, int> Key; // Time, note or pad, velocity
	typedef SessionReplay::Hit Hit;

	Key getKey(const Hit& hit) {return Key(hit.time, hit.note, hit.velocity);}
	Key getPadKey(const Hit& hit) {return Key(hit.time, hit.padType, hit.velocity);}
	Key getPadKey(const ScoreMatcher::Hit& hit) {return Key(hit.time, hit.inputPadType, hit.velocity);}
	bool isKept(const Hit& hit) {return hit.ignoreReason==MidiMessage::NOT_IGNORED;}

	/// Settings tried with the hits of the session
	struct Setup
	{
		Setup(const DrumKitMidiMap& kit, const Slot& slot, const SessionReplay::Settings& settings, int shift=0): kit(kit), pSlot(new Slot(slot)), settings(settings), shift(shift) {}
		Setup(const Setup& other): kit(other.kit), pSlot(new Slot(*other.pSlot)), settings(other.settings), shift(other.shift) {}
		Setup& operator=(const Setup& other)
		{
			kit = other.kit;
			pSlot.reset(new Slot(*other.pSlot));
			settings = other.settings;
			shift = other.shift;
			return *this;
		}

		DrumKitMidiMap			kit;
		Slot::Ptr				pSlot;
		SessionReplay::Settings	settings;
		int						shift;	///< Of the notes of the exercises, in ms: the clicks are heard later
	};

	/// What the hits give with some settings
	struct Outcome
	{
		Outcome(): right(0) {}

		std::vector<Hit>							hits;		///< Of the part, sorted by time
		TimingStats									timing;
		std::vector<std::vector<ScoreMatcher::Hit>>	takeHits;	///< For each exercise
		std::vector<ScoreMatcher::Report>			reports;
		std::vector<int>							songRights;	///< Right notes of each song
		std::vector<bool>							songKnown;	///< false: a hit goes to a pad that YARG has never received, the count is the one of YARG
		int											right;		///< In all the exercises and all the songs
	};

	/// A song of the part: its hits of YARG are the ones of the session
	struct SongData
	{
		const SessionAdvisor::Song*	pSong;
		SongEstimate				estimate;
		SongPlay					play;		///< With the settings of the user: the same numbers as YARG
		SongEstimate::List			sent;		///< Hits sent to YARG during the song
		int							begin;		///< Of its hits in the session, in ms
		int							end;
		MidiSession::List			messages;	///< Of the song only
	};

	ScoreMatcher::Report compare(const ExerciseTake& take, const std::vector<ScoreMatcher::Hit>& hits, int shift)
	{
		if (shift==0)
		{
			return take.compare(hits);
		}
		std::vector<ScoreMatcher::Expected> expected = take.expected;
		for (ScoreMatcher::Expected& rNote : expected)
		{
			rNote.time += shift;
			rNote.rollEnd += rNote.rollEnd>0 ? shift : 0;
		}
		ScoreMatcher::Options options;
		options.force = take.force;
		options.bPrecise = take.bPrecise;
		options.bNoPedal = take.bNoPedal;
		options.bNoControl = take.bNoControl;
		options.missingSounds = take.missingSounds;
		options.bOneCrash = take.bOneCrash;
		options.begin = take.begin+shift;
		options.end = take.end+shift;
		return ScoreMatcher::compare(expected, hits, take.end+shift+10*ScoreMatcher::WINDOW, options);
	}

	/// @return true if the exercise was played in this session: another session can have been opened since
	bool isPlayedIn(const ExerciseTake& take, const MidiSession::List& messages)
	{
		const auto isHit = [](const MidiSession::Message& message) {return (message.status & 0xF0)==0x90 && message.data2>0;};
		const auto itHit = std::find_if(take.messages.begin(), take.messages.end(), isHit);
		if (itHit==take.messages.end())
		{
			return false;
		}
		auto it = std::lower_bound(messages.begin(), messages.end(), itHit->time, [](const MidiSession::Message& message, int time) {return message.time<time;});
		for (; it!=messages.end() && it->time==itHit->time; ++it)
		{
			if (it->status==itHit->status && it->data1==itHit->data1 && it->data2==itHit->data2)
			{
				return true;
			}
		}
		return false;
	}

	/// Hits of a trigger at the maximum velocity
	struct Clip
	{
		QString				name;
		int					count;
		int					clipped;
		std::vector<int>	times;
	};

	bool isFound(const ScoreMatcher::Result& result)
	{
		return result.hit>=0 && result.status!=ScoreMatcher::PENDING && result.status!=ScoreMatcher::MISSING;
	}

	QString getTriggerLabel(const QString& trigger, const QString& key)
	{
		return key=="minimum_velocity" ? SessionAdvisor::tr("%1, minimum velocity").arg(trigger)
			: key=="mask_time_ms" ? SessionAdvisor::tr("%1, mask time").arg(trigger)
			: key=="retrig_window_ms" ? SessionAdvisor::tr("%1, retrig window").arg(trigger)
			: SessionAdvisor::tr("%1, retrig level").arg(trigger);
	}

	QString getTriggerText(const QString& key, int value)
	{
		return key=="minimum_velocity" ? QString::number(value) : key=="retrig_level" ? SessionAdvisor::tr("%1 %").arg(value) : SessionAdvisor::tr("%1 ms").arg(value);
	}

	int* findValue(Trigger& rTrigger, const QString& key)
	{
		return key=="minimum_velocity" ? &rTrigger.minimumVelocity : key=="mask_time_ms" ? &rTrigger.maskTime : key=="retrig_window_ms" ? &rTrigger.retrigWindow
			: key=="retrig_level" ? &rTrigger.retrigLevel : nullptr;
	}

	/**
	 * One analysis: the hits with the settings of the user, then each problem.
	 */
	class Analysis
	{
		Q_DECLARE_TR_FUNCTIONS(SessionAdvisor)

	public:
		explicit Analysis(const SessionAdvisor::Input& input):
			_input(input),
			_base(*input.pKit, *input.pSlot, input.settings)
		{
			// The last position of the pedal before the part, then the part
			const int cc = input.pKit->getHiHatControlCC();
			const MidiSession::Message* pPedal = nullptr;
			for (const MidiSession::Message& message : input.messages)
			{
				if (message.time>input.end)
				{
					break;
				}
				if (message.time>=input.begin-LEAD_TIME)
				{
					if (_messages.empty() && pPedal)
					{
						_messages.push_back(*pPedal);
					}
					_messages.push_back(message);
				}
				else if ((message.status & 0xF0)==0xB0 && message.data1==cc)
				{
					pPedal = &message;
				}
			}
			for (const SessionAdvisor::Exercise& exercise : input.exercises)
			{
				if (!exercise.take.isEmpty() && exercise.take.begin>=input.begin && exercise.take.begin<=input.end && isPlayedIn(exercise.take, input.messages))
				{
					_exercises.push_back(&exercise);
				}
			}
			std::stable_sort(_exercises.begin(), _exercises.end(), [](const SessionAdvisor::Exercise* pA, const SessionAdvisor::Exercise* pB) {return pA->take.begin<pB->take.begin;});
			const Trigger::List& triggers = input.pKit->getTriggers();
			for (size_t i=0; i<triggers.size(); ++i)
			{
				for (size_t note=0; note<triggers[i].inputNotes.size(); ++note)
				{
					_triggers[triggers[i].inputNotes.at(note).midiNote] = int(i);
				}
			}
		}

		SessionAdvisor::Result run()
		{
			_result.begin = _input.begin;
			_result.end = _input.end;
			if (_messages.empty())
			{
				return _result;
			}
			_outcome = play(_base);
			_result.hitCount = int(_outcome.hits.size());
			findStalls();
			findSongs();
			addSongs(_outcome);
			for (size_t i=0; i<_exercises.size(); ++i)
			{
				for (const ScoreMatcher::Result& note : _outcome.reports[i].notes)
				{
					if (isFound(note))
					{
						_found.insert(getPadKey(_outcome.takeHits[i][note.hit]));
					}
				}
				for (int hit : _outcome.reports[i].extraHits)
				{
					_extra[getPadKey(_outcome.takeHits[i][hit])] = _exercises[i]->name;
				}
			}

			const Trigger::List& triggers = _input.pKit->getTriggers();
			for (size_t i=0; i<triggers.size(); ++i)
			{
				findDoubleHits(int(i), triggers[i]);
				findWeakHits(int(i), triggers[i]);
				findClips(int(i), triggers[i]);
			}
			addClips();
			addStalls();
			findHiHat();
			findLateHits();
			findBeatOffset();
			combine();
			for (const SessionAdvisor::Song& song : _input.songs)
			{
				_result.songNames << song.name;
			}
			for (const SessionAdvisor::Stall& stall : _result.stalls)
			{
				_result.songNames << stall.song;
			}
			_result.songNames.removeDuplicates();
			return _result;
		}

		std::vector<SessionAdvisor::PadCount> measure()
		{
			std::vector<SessionAdvisor::PadCount> pads;
			if (_messages.empty())
			{
				return pads;
			}
			_bMeasure = true;
			_outcome = play(_base);
			findStalls(); // Their hits are not counted
			const Trigger::List& triggers = _input.pKit->getTriggers();
			for (size_t i=0; i<triggers.size(); ++i)
			{
				findDoubleHits(int(i), triggers[i]);
				findWeakHits(int(i), triggers[i]);
				SessionAdvisor::PadCount pad;
				pad.trigger = triggers[i].name;
				for (const Hit& hit : _outcome.hits)
				{
					if (getTrigger(hit)==int(i) && isKept(hit))
					{
						++pad.hits;
						pad.clipped += hit.velocity>=127;
					}
				}
				const auto getCount = [this](const QString& id)
				{
					const auto it = _result.counts.find(id);
					return it==_result.counts.end() ? 0 : it->second;
				};
				pad.doubleHits = getCount("double_hits:"+triggers[i].name);
				pad.weakHits = getCount("weak_hits:"+triggers[i].name);
				if (pad.hits>0)
				{
					pads.push_back(pad);
				}
			}
			return pads;
		}

	private:
		Outcome play(Setup& rSetup) const
		{
			Outcome outcome;
			const SessionReplay& replay = SessionReplay::create(_messages, rSetup.kit, *rSetup.pSlot, rSetup.settings);
			for (const Hit& hit : replay.hits)
			{
				if (hit.time>=_input.begin && hit.time<=_input.end)
				{
					outcome.hits.push_back(hit);
				}
			}
			outcome.timing = replay.timing;
			for (const SessionAdvisor::Exercise* pExercise : _exercises)
			{
				outcome.takeHits.push_back(pExercise->take.play(rSetup.kit, *rSetup.pSlot, rSetup.settings.buffer));
				outcome.reports.push_back(compare(pExercise->take, outcome.takeHits.back(), rSetup.shift));
				outcome.right += outcome.reports.back().all.right;
			}
			addSongs(outcome);
			return outcome;
		}

		/// Messages of a part, with the position of the pedal at its beginning
		MidiSession::List getMessages(int begin, int end) const
		{
			MidiSession::List messages;
			const int cc = _input.pKit->getHiHatControlCC();
			const MidiSession::Message* pPedal = nullptr;
			for (const MidiSession::Message& message : _messages)
			{
				if (message.time>end)
				{
					break;
				}
				if (message.time>=begin)
				{
					if (pPedal && messages.empty())
					{
						messages.push_back(*pPedal);
					}
					messages.push_back(message);
				}
				else if ((message.status & 0xF0)==0xB0 && message.data1==cc)
				{
					pPedal = &message;
				}
			}
			return messages;
		}

		/**
		 * The songs which can be counted again: the hits of YARG are found in the session, and the rules give the same numbers as YARG.
		 */
		void findSongs()
		{
			for (const SessionAdvisor::Song& song : _input.songs)
			{
				if (song.end<_input.begin || song.end>_input.end || song.player.hits.empty() || song.track.chords.empty())
				{
					continue;
				}
				SongData data;
				data.pSong = &song;
				data.begin = std::max(_input.begin, song.begin-SONG_TIME_BEFORE);
				data.end = song.end;
				data.sent = SongEstimate::getSent(_outcome.hits, data.begin, data.end);
				data.play = SongPlay::compute(song.chart, song.track, song.player);
				if (!data.play.isExact(song.player) || !data.estimate.match(song.player.hits, data.sent, song.begin))
				{
					continue; // Wrong numbers are worse than nothing
				}
				data.messages = getMessages(data.begin-LEAD_TIME, data.end);
				if (getSongRight(data, _outcome.hits)==data.play.rightCount)
				{
					_songs.push_back(data);

					// A hit which is not an extra hit for YARG is a note of the song: it is real, whatever its velocity
					std::set<std::pair<double, int>> extras;
					for (const SongPlay::ExtraHit& extra : data.play.extraHits)
					{
						extras.insert(std::make_pair(extra.time, extra.pad));
					}
					for (size_t i=0; i<data.sent.size(); ++i)
					{
						const SongEstimate::Sent& sent = data.sent[i];
						if (const YargReplay::Hit* pHit = data.estimate.getHit(i))
						{
							if (extras.count(std::make_pair(pHit->time, pHit->pad))>0)
							{
								_extra[Key(sent.time, sent.source, sent.velocity)] = song.name;
							}
							else
							{
								_found.insert(Key(sent.time, sent.source, sent.velocity));
							}
						}
					}
				}
			}
		}

		/**
		 * @param[out] pKnown false if a hit is sent to a pad that YARG has never received in this song: nothing can be said
		 * @return Right notes that YARG would count with these hits. The count of YARG if it is not known
		 */
		static int getSongRight(const SongData& song, const std::vector<Hit>& hits, bool* pKnown=nullptr)
		{
			int unknown = 0;
			YargReplay::Player player(song.pSong->player);
			player.hits = song.estimate.convert(SongEstimate::getSent(hits, song.begin, song.end), &unknown);
			if (pKnown)
			{
				*pKnown = unknown==0;
			}
			return unknown>0 ? song.play.rightCount : SongPlay::compute(song.pSong->chart, song.pSong->track, player).rightCount;
		}

		void addSongs(Outcome& rOutcome) const
		{
			for (const SongData& song : _songs)
			{
				bool bKnown = true;
				rOutcome.songRights.push_back(getSongRight(song, rOutcome.hits, &bKnown));
				rOutcome.songKnown.push_back(bKnown);
				rOutcome.right += rOutcome.songRights.back();
			}
		}

		/// @return The hits of the user which are not sent in the same way, or not sent anymore
		std::set<Key> findChanged(const Outcome& outcome) const
		{
			std::multimap<Key, const Hit*> after;
			for (const Hit& hit : outcome.hits)
			{
				after.insert(std::make_pair(getKey(hit), &hit));
			}
			std::set<Key> changed;
			for (const Hit& hit : _outcome.hits)
			{
				const auto it = after.find(getKey(hit));
				if (it==after.end() || !SessionReplay::isSame(hit, *it->second))
				{
					changed.insert(getKey(hit));
				}
				if (it!=after.end())
				{
					after.erase(it);
				}
			}
			return changed;
		}

		int getTrigger(const Hit& hit) const
		{
			const auto it = _triggers.find(hit.note);
			return it==_triggers.end() ? -1 : it->second;
		}

		void addCount(const QString& id, const QString& title, int count)
		{
			if (count>0)
			{
				_result.counts[id] = count;
				_result.titles[id] = title;
			}
		}

		static SessionAdvisor::Change createTriggerChange(const Trigger& trigger, const QString& key, int after)
		{
			Trigger copy(trigger);
			const int before = *findValue(copy, key);
			return SessionAdvisor::Change{SessionAdvisor::Change::TRIGGER, trigger.name, key, getTriggerLabel(trigger.name, key), before, after, getTriggerText(key, before), getTriggerText(key, after)};
		}

		/**
		 * Plays the hits with the changes of a suggestion about some false hits.
		 * @param falseHits The ones which must be removed
		 * @return false if the changes remove nothing, change too many other hits or lose notes of the exercises
		 */
		bool check(SessionAdvisor::Suggestion& rSuggestion, const std::set<Key>& falseHits, int& rRemoved, Outcome& rOutcome)
		{
			Setup setup(_base);
			SessionAdvisor::apply(rSuggestion.changes, setup.kit, *setup.pSlot, setup.settings);
			rOutcome = play(setup);
			const std::set<Key>& changed = findChanged(rOutcome);
			rRemoved = 0;
			int others = 0;
			for (const Key& key : changed)
			{
				(falseHits.count(key)>0 ? rRemoved : others) += 1;
			}
			rSuggestion.gain = rOutcome.right-_outcome.right;
			rSuggestion.bGain = !_exercises.empty() || !_songs.empty();
			_changed[rSuggestion.id] = changed;
			_others[rSuggestion.id] = others;
			return rRemoved>0 && 4*others<=rRemoved && rSuggestion.gain>=0;
		}

		void findDoubleHits(int index, const Trigger& trigger)
		{
			// All the hits of the trigger, also the ones which are already removed: the correction is computed from what the drum kit sends
			std::vector<const Hit*> hits;
			for (const Hit& hit : _outcome.hits)
			{
				if (getTrigger(hit)==index && !isInStall(hit.time))
				{
					hits.push_back(&hit);
				}
			}
			DoubleHitLearner learner(true);
			std::set<Key> falseHits;
			std::vector<int> times;
			QStringList sources;
			int maxInterval = 0;
			int longestBurst = 0;
			for (size_t begin=0; begin<hits.size();)
			{
				size_t end = begin+1;
				while (end<hits.size() && hits[end]->time-hits[end-1]->time<CLUSTER_TIME) {++end;}
				const int count = int(end-begin);
				// Not in the history of the pads: its older sessions were counted without them
				const bool bBurst = !_bMeasure && count>MAX_CLUSTER && hits[end-1]->time-hits[begin]->time<=BURST_INTERVAL*(count-1);
				const int maxLevel = bBurst ? BURST_LEVEL : MAX_FALSE_LEVEL;
				bool bFalse = count>=2 && (count<=MAX_CLUSTER || bBurst);
				for (size_t i=begin+1; i<end && bFalse; ++i)
				{
					// A hit which is a note of an exercise is real, whatever its velocity
					bFalse = 100*hits[i]->velocity<=maxLevel*hits[begin]->velocity && _found.count(getPadKey(*hits[i]))==0;
				}
				for (size_t i=begin; i<end; ++i)
				{
					if (!bFalse)
					{
						learner.addRollHit(hits[i]->time, hits[i]->velocity);
						continue;
					}
					learner.addSingleHit(hits[i]->time, hits[i]->velocity);
					if (i>begin && isKept(*hits[i]))
					{
						falseHits.insert(getKey(*hits[i]));
						times.push_back(hits[i]->time);
						maxInterval = std::max(maxInterval, hits[i]->time-hits[begin]->time);
						const auto it = _extra.find(getPadKey(*hits[i]));
						if (it!=_extra.end() && !sources.contains(it->second))
						{
							sources << it->second;
						}
					}
				}
				if (bFalse)
				{
					learner.endGroup();
					longestBurst = bBurst ? std::max(longestBurst, count-1) : longestBurst;
				}
				begin = end;
			}

			SessionAdvisor::Suggestion suggestion;
			suggestion.id = "double_hits:"+trigger.name;
			suggestion.title = tr("Double hits on %1").arg(trigger.name);
			suggestion.count = int(falseHits.size());
			addCount(suggestion.id, suggestion.title, suggestion.count);
			if (_bMeasure || suggestion.count<MIN_CASES)
			{
				return;
			}
			const DoubleHitLearner::Result& learned = learner.compute();
			if (!learned.bFound)
			{
				return;
			}

			// Never lighter than now: the hits which are already removed stay removed
			const bool bRetrig = trigger.retrigLevel>0;
			const int values[] = {std::max(trigger.maskTime, learned.maskTime), bRetrig ? std::max(trigger.retrigWindow, learned.retrigWindow) : learned.retrigWindow,
				std::max(trigger.retrigLevel, learned.retrigLevel)};
			const char* keys[] = {"mask_time_ms", "retrig_window_ms", "retrig_level"};
			for (int i=0; i<3; ++i)
			{
				const SessionAdvisor::Change& change = createTriggerChange(trigger, keys[i], values[i]);
				if (change.before!=change.after && (i!=1 || values[2]>0)) // The window is not used without a level
				{
					suggestion.changes.push_back(change);
				}
			}
			if (suggestion.changes.empty())
			{
				return;
			}
			suggestion.evidence = tr("%1 hits follow another one by less than %2 ms, and are weaker.").arg(suggestion.count).arg(maxInterval+1);
			if (longestBurst>0)
			{
				suggestion.evidence += ' '+tr("Up to %1 of them come after the same hit: no drummer plays this, the pad vibrates.").arg(longestBurst);
			}
			suggestion.times = times;
			suggestion.sources = sources;
			int removed = 0;
			Outcome outcome;
			if (!check(suggestion, falseHits, removed, outcome))
			{
				// The mask time alone is lighter: it removes nothing after the false hits
				const SessionAdvisor::Change& mask = createTriggerChange(trigger, "mask_time_ms", std::max(trigger.maskTime, maxInterval+MASK_MARGIN));
				suggestion.changes.assign(1, mask);
				if (mask.before==mask.after || !check(suggestion, falseHits, removed, outcome))
				{
					// Said anyway: the drum module has finer settings
					suggestion.changes.clear();
					suggestion.group = SessionAdvisor::MODULE;
					suggestion.gain = 0;
					suggestion.bGain = false;
					suggestion.evidence += ' '+tr("No setting of eProDrums removes them without removing real notes: look at the retrigger cancel and the mask time of this pad on the drum module.");
					_changed.erase(suggestion.id);
					_result.suggestions.push_back(suggestion);
					return;
				}
			}
			suggestion.check = getCheckText(removed, _others[suggestion.id]);
			_result.suggestions.push_back(suggestion);
		}

		static QString getCheckText(int removed, int others)
		{
			return others==0 ? tr("Checked with the same hits: %1 removed, no other hit changed").arg(removed)
				: others==1 ? tr("Checked with the same hits: %1 removed, 1 other hit changes").arg(removed)
				: tr("Checked with the same hits: %1 removed, %2 other hits change").arg(removed).arg(others);
		}

		void findWeakHits(int index, const Trigger& trigger)
		{
			std::set<Key> falseHits;
			std::vector<std::pair<int, int>> falseList; // Velocity, time
			std::map<int, int> partners; // Trigger, count
			QStringList sources;
			int softest = 128; // Of the other hits
			int crosstalkCount = 0;
			for (size_t i=0; i<_outcome.hits.size(); ++i)
			{
				const Hit& hit = _outcome.hits[i];
				if (getTrigger(hit)!=index || !isKept(hit) || isInStall(hit.time))
				{
					continue;
				}
				int partner = -1;
				const auto look = [&](size_t other)
				{
					const Hit& near = _outcome.hits[other];
					const int nearTrigger = getTrigger(near);
					if (nearTrigger>=0 && nearTrigger!=index && near.velocity>=CROSSTALK_RATIO*hit.velocity)
					{
						partner = nearTrigger;
					}
				};
				for (size_t other=i; other>0 && hit.time-_outcome.hits[other-1].time<=CROSSTALK_TIME; --other) {look(other-1);}
				for (size_t other=i+1; other<_outcome.hits.size() && _outcome.hits[other].time-hit.time<=CROSSTALK_TIME; ++other) {look(other);}
				const auto extra = _extra.find(getPadKey(hit));
				const bool bFalse = hit.velocity<=WEAK_VELOCITY && _found.count(getPadKey(hit))==0 && (partner>=0 || extra!=_extra.end());
				if (!bFalse)
				{
					softest = std::min(softest, hit.velocity);
					continue;
				}
				falseList.push_back(std::make_pair(hit.velocity, hit.time));
				if (partner>=0)
				{
					++partners[partner];
					++crosstalkCount;
				}
				if (extra!=_extra.end() && !sources.contains(extra->second))
				{
					sources << extra->second;
				}
			}

			SessionAdvisor::Suggestion suggestion;
			suggestion.id = "weak_hits:"+trigger.name;
			suggestion.title = tr("Very weak hits on %1").arg(trigger.name);
			addCount(suggestion.id, suggestion.title, int(falseList.size()));
			if (_bMeasure || int(falseList.size())<MIN_CASES)
			{
				return;
			}

			// Above the false hits if the real ones are stronger, otherwise just under the softest real hit
			std::sort(falseList.begin(), falseList.end());
			const int strongest = falseList.back().first;
			const int limit = softest>strongest ? strongest+1+std::min(3, (softest-strongest-1)/2) : softest;
			for (const std::pair<int, int>& hit : falseList)
			{
				if (hit.first<limit)
				{
					suggestion.times.push_back(hit.second);
				}
			}
			suggestion.count = int(suggestion.times.size());
			if (suggestion.count<MIN_CASES || limit<=trigger.minimumVelocity)
			{
				return;
			}
			std::sort(suggestion.times.begin(), suggestion.times.end());
			for (const Hit& hit : _outcome.hits)
			{
				if (getTrigger(hit)==index && isKept(hit) && hit.velocity<limit)
				{
					falseHits.insert(getKey(hit));
				}
			}
			suggestion.changes.push_back(createTriggerChange(trigger, "minimum_velocity", limit));
			int removed = 0;
			Outcome outcome;
			if (!check(suggestion, falseHits, removed, outcome))
			{
				return;
			}
			if (2*crosstalkCount>=int(falseList.size()))
			{
				const auto most = std::max_element(partners.begin(), partners.end(), [](const std::pair<const int, int>& a, const std::pair<const int, int>& b) {return a.second<b.second;});
				suggestion.evidence = tr("%1 hits under velocity %2, at the same time as a much stronger hit, mostly on %3: the vibrations go from one pad to the other.")
					.arg(suggestion.count).arg(limit).arg(_input.pKit->getTriggers()[most->first].name);
			}
			else
			{
				suggestion.evidence = tr("%1 hits under velocity %2 which are extra hits in the exercises or in the songs.").arg(suggestion.count).arg(limit);
			}
			int kept = 128;
			for (const Hit& hit : outcome.hits)
			{
				if (getTrigger(hit)==index && isKept(hit))
				{
					kept = std::min(kept, hit.velocity);
				}
			}
			suggestion.check = getCheckText(removed, _others[suggestion.id])+(kept<128 ? tr(". The weakest hit kept is %1").arg(kept) : QString());
			suggestion.sources = sources;
			_result.suggestions.push_back(suggestion);
		}

		/// A pad which is often at 127 has too much gain on the drum module
		void findClips(int index, const Trigger& trigger)
		{
			Clip clip{trigger.name, 0, 0, std::vector<int>()};
			for (const Hit& hit : _outcome.hits)
			{
				if (getTrigger(hit)==index && isKept(hit))
				{
					++clip.count;
					if (hit.velocity>=127)
					{
						++clip.clipped;
						clip.times.push_back(hit.time);
					}
				}
			}
			if (clip.count>=MIN_CLIP_HITS && 100*clip.clipped>=CLIP_PERCENT*clip.count)
			{
				_clips.push_back(clip);
			}
		}

		/// The hits of a freeze are not looked at for the other problems: they are not what the drum kit does
		bool isInStall(int time) const
		{
			for (const SessionAdvisor::Stall& stall : _result.stalls)
			{
				if (stall.bTogether && time>=stall.time && time<=stall.time+STALL_BURST_TIME)
				{
					return true;
				}
			}
			return false;
		}

		void findStalls()
		{
			std::vector<const MidiSession::Message*> kit, beats;
			for (const MidiSession::Message& message : _messages)
			{
				if (message.status<0xF0)
				{
					kit.push_back(&message);
				}
				else if (message.status==MidiSession::STATUS_BEAT && message.data2==MidiSession::SOURCE_YARG)
				{
					beats.push_back(&message);
				}
			}
			for (size_t begin=0; begin<kit.size();)
			{
				size_t end = begin+1;
				while (end<kit.size() && kit[end]->time-kit[begin]->time<=STALL_BURST_TIME) {++end;}
				std::map<int, int> notes;
				int count = 0;
				int same = 0;
				for (size_t i=begin; i<end; ++i)
				{
					if (MidiSession::isHit(*kit[i]))
					{
						++count;
						same = std::max(same, ++notes[((kit[i]->status & 0x0F)<<8)|kit[i]->data1]);
					}
				}
				const int time = kit[begin]->time;
				const int silence = begin>0 ? time-kit[begin-1]->time : 0;
				if (count>=MIN_STALL_HITS && same>=MIN_STALL_SAME && silence>=MIN_STALL_SILENCE && time>=_input.begin && time<=_input.end)
				{
					_result.stalls.push_back(SessionAdvisor::Stall{time, silence, count, getStallBeats(beats, time-silence, time), getSongName(time), true});
				}
				begin = end;
			}
			findLateBeats();

			// The same time between them, or a multiple when nothing was played during a freeze
			const std::vector<SessionAdvisor::Stall>& stalls = _result.stalls;
			if (int(stalls.size())<MIN_PERIOD_STALLS)
			{
				return;
			}
			int period = stalls[1].time-stalls[0].time;
			for (size_t i=2; i<stalls.size(); ++i)
			{
				period = std::min(period, stalls[i].time-stalls[i-1].time);
			}
			if (period<MIN_STALL_PERIOD)
			{
				return;
			}
			// The end of a freeze is not precise: compared with the average, the error does not grow with the multiples
			std::vector<int> ranks(1, 0);
			for (size_t i=1; i<stalls.size(); ++i)
			{
				ranks.push_back(ranks.back()+(stalls[i].time-stalls[i-1].time+period/2)/period);
			}
			const double average = double(stalls.back().time-stalls.front().time)/ranks.back();
			for (size_t i=1; i<stalls.size(); ++i)
			{
				if (std::abs(stalls[i].time-stalls.front().time-ranks[i]*average)>STALL_PERIOD_MARGIN)
				{
					return;
				}
			}
			_result.stallPeriod = int(average);
		}

		/// The hits have the time of their arrival in the computer: when only the programs stop, the beats of YARG are the only trace
		void findLateBeats()
		{
			// A song, or another unit of beat, can move the beats. The count of beats is not looked at: a beat lost in a freeze changes it
			struct Beat {int time; int part;};
			std::vector<Beat> beats;
			int part = 0;
			QString unit;
			for (const MidiSession::Message& message : _input.messages)
			{
				if (message.status==MidiSession::STATUS_SONG)
				{
					++part;
				}
				else if (message.status==MidiSession::STATUS_RHYTHM && message.text.section('/', -1)!=unit)
				{
					unit = message.text.section('/', -1);
					++part;
				}
				else if (message.status==MidiSession::STATUS_BEAT && message.data2==MidiSession::SOURCE_YARG)
				{
					beats.push_back(Beat{message.time, part});
				}
			}

			std::vector<SessionAdvisor::Stall> stalls;
			for (size_t i=STALL_BEAT_COUNT; i<beats.size(); ++i)
			{
				const int origin = beats[i-1].time;
				const int silence = beats[i].time-origin;
				if (silence>MAX_BEAT_SILENCE || beats[i].part!=beats[i-STALL_BEAT_COUNT].part)
				{
					continue;
				}
				std::vector<int> intervals;
				for (size_t j=i-STALL_BEAT_COUNT+1; j<i; ++j)
				{
					intervals.push_back(beats[j].time-beats[j-1].time);
				}
				const int previous = intervals.back();
				std::sort(intervals.begin(), intervals.end());
				const int median = intervals[intervals.size()/2];
				int sum = 0;
				int count = 0;
				for (int interval : intervals)
				{
					if (std::abs(interval-median)<=BEAT_MARGIN)
					{
						sum += interval;
						++count;
					}
				}
				const int usual = (sum+count/2)/count; // More precise than the median: YARG sends its beats every 11 ms
				// When the song slows down, the previous beat is already longer
				if (usual<=2*BEAT_MARGIN || silence-usual<MIN_LATE_BEAT || std::abs(previous-usual)>BEAT_MARGIN)
				{
					continue;
				}

				int last = -1; // Last late beat
				int lastDistance = 0; // From the place where a beat is expected
				for (size_t j=i; j<i+MAX_LATE_BEATS && j+1<beats.size() && beats[j+1].part==beats[i].part; ++j)
				{
					const int time = beats[j].time-origin;
					const int distance = std::abs(time-(time+usual/2)/usual*usual);
					if (distance>BEAT_MARGIN)
					{
						last = beats[j].time;
						lastDistance = distance;
					}
					else if (last>=0 && lastDistance-distance>=MIN_BEAT_RETURN && std::abs(beats[j+1].time-beats[j].time-usual)<=BEAT_MARGIN)
					{
						const int begin = origin+usual;
						const bool bKnown = std::any_of(_result.stalls.begin(), _result.stalls.end(), [begin, last](const SessionAdvisor::Stall& stall)
							{return stall.time>=begin-STALL_MARGIN && stall.time-stall.silence<=last+STALL_MARGIN;});
						if (!bKnown && last>=_input.begin && last<=_input.end)
						{
							const int hits = int(std::count_if(_messages.begin(), _messages.end(), [begin, last](const MidiSession::Message& message)
								{return message.time>=begin && message.time<=last && MidiSession::isHit(message);}));
							stalls.push_back(SessionAdvisor::Stall{last, last-begin, hits, SessionAdvisor::Stall::BEATS_STOPPED, getSongName(last), false});
						}
						i = j;
						break;
					}
				}
			}
			_result.stalls.insert(_result.stalls.end(), stalls.begin(), stalls.end());
			std::sort(_result.stalls.begin(), _result.stalls.end(), [](const SessionAdvisor::Stall& a, const SessionAdvisor::Stall& b) {return a.time<b.time;});
		}

		/// The beats of YARG stop too when the whole computer is slowed down
		static SessionAdvisor::Stall::Beats getStallBeats(const std::vector<const MidiSession::Message*>& beats, int begin, int end)
		{
			const auto first = std::lower_bound(beats.begin(), beats.end(), begin, [](const MidiSession::Message* pBeat, int time) {return pBeat->time<time;});
			const size_t index = first-beats.begin(); // First beat in the freeze, or after it
			if (index<STALL_BEAT_COUNT+1 || index>=beats.size())
			{
				return SessionAdvisor::Stall::BEATS_UNKNOWN;
			}
			std::vector<int> intervals;
			for (size_t i=index-STALL_BEAT_COUNT; i<index; ++i)
			{
				intervals.push_back(beats[i]->time-beats[i-1]->time);
			}
			std::sort(intervals.begin(), intervals.end());
			const int usual = intervals[intervals.size()/2];
			if (beats[index-1]->time<begin-2*usual)
			{
				return SessionAdvisor::Stall::BEATS_UNKNOWN; // The song was not playing just before
			}
			for (size_t i=index; i<beats.size() && beats[i-1]->time<end; ++i)
			{
				if (2*(beats[i]->time-beats[i-1]->time)>3*usual) // A slow song has less than two beats in a freeze
				{
					return SessionAdvisor::Stall::BEATS_STOPPED;
				}
			}
			return beats[index]->time<=end+usual ? SessionAdvisor::Stall::BEATS_REGULAR : SessionAdvisor::Stall::BEATS_UNKNOWN;
		}

		/// @return Song of YARG which is played at this time, read in the session: its replay is not needed
		QString getSongName(int time) const
		{
			QString name;
			for (const MidiSession::Message& message : _input.messages)
			{
				if (message.time>time)
				{
					break;
				}
				if (message.status==MidiSession::STATUS_SONG)
				{
					name = message.data1==MidiSession::SONG_RESULT ? QString() : message.text;
				}
			}
			return name;
		}

		void addStalls()
		{
			const std::vector<SessionAdvisor::Stall>& stalls = _result.stalls;
			if (stalls.empty())
			{
				return;
			}
			SessionAdvisor::Suggestion suggestion;
			suggestion.id = "freezes";
			suggestion.group = SessionAdvisor::COMPUTER;
			suggestion.count = int(stalls.size());
			std::vector<int> silences, lateSilences;
			QStringList dates;
			int hits = 0;
			int lateHits = 0;
			int least = std::numeric_limits<int>::max();
			int most = 0;
			int stopped = 0;
			int regular = 0;
			for (const SessionAdvisor::Stall& stall : stalls)
			{
				if (stall.bTogether)
				{
					silences.push_back(stall.silence);
					hits += stall.hitCount;
					least = std::min(least, stall.hitCount);
					most = std::max(most, stall.hitCount);
					stopped += stall.beats==SessionAdvisor::Stall::BEATS_STOPPED;
					regular += stall.beats==SessionAdvisor::Stall::BEATS_REGULAR;
				}
				else
				{
					lateSilences.push_back(stall.silence);
					lateHits += stall.hitCount;
				}
				suggestion.times.push_back(stall.time);
				if (!stall.song.isEmpty() && !suggestion.sources.contains(stall.song))
				{
					suggestion.sources << stall.song;
				}
				if (_input.start.isValid() && dates.size()<=MAX_STALL_DATES)
				{
					dates << (dates.size()<MAX_STALL_DATES ? _input.start.addMSecs(stall.time).toString("HH:mm:ss") : QString("..."));
				}
			}
			const auto getMedian = [](std::vector<int>& rTimes)
			{
				std::sort(rTimes.begin(), rTimes.end());
				return tr("%1 s").arg(rTimes[rTimes.size()/2]/1000., 0, 'f', 1);
			};
			const bool bOne = stalls.size()==1;
			QStringList lines;
			if (!silences.empty())
			{
				suggestion.title = bOne ? tr("1 freeze: the hits stop, then come all at once") : tr("%1 freezes: the hits stop, then come all at once").arg(stalls.size());
				const QString silence = getMedian(silences);
				lines << (silences.size()==1
					? tr("The drum kit sent nothing for %1, then %2 hits came in the same instant.").arg(silence).arg(hits)
					: least==most
						? tr("%1 times, the drum kit sent nothing for about %2, then %3 hits came in the same instant: %4 hits in all.").arg(silences.size()).arg(silence).arg(most).arg(hits)
						: tr("%1 times, the drum kit sent nothing for about %2, then %3 to %4 hits came in the same instant: %5 hits in all.").arg(silences.size()).arg(silence).arg(least).arg(most).arg(hits));
			}
			if (!lateSilences.empty())
			{
				if (silences.empty())
				{
					suggestion.title = bOne ? tr("1 freeze: YARG stops, then goes on") : tr("%1 freezes: YARG stops, then goes on").arg(stalls.size());
				}
				const QString silence = getMedian(lateSilences);
				lines << (lateSilences.size()==1
					? tr("The beats of YARG stopped for %1. Hits played meanwhile: %2.").arg(silence).arg(lateHits)
					: tr("%1 times, the beats of YARG stopped for about %2. Hits played meanwhile: %3.").arg(lateSilences.size()).arg(silence).arg(lateHits));
			}
			lines << (silences.empty()
				? tr("YARG can receive these hits late, or lose some of them: the notes missed there are not yours, and no setting of eProDrums corrects it.")
				: tr("These hits are not played late, they are received late: the notes missed there are not yours, and no setting of eProDrums corrects it."));
			if (stopped>0 && regular==0)
			{
				lines << tr("The beats of YARG stop at the same time: the whole computer is slowed down, not only the link with the drum kit.");
			}
			else if (regular>0 && stopped==0)
			{
				lines << tr("The beats of YARG go on meanwhile: look at the link with the drum kit (cable, Bluetooth, driver).");
			}
			if (_result.stallPeriod>0)
			{
				lines << tr("It comes back every %1: look for what the computer does at this period.").arg(SessionAdvisor::getDurationText(_result.stallPeriod));
			}
			if (!dates.isEmpty())
			{
				lines << tr("Time of the computer: %1.").arg(dates.join(", "));
			}
			suggestion.evidence = lines.join(' ');
			addCount(suggestion.id, tr("Freezes"), suggestion.count);
			_result.suggestions.push_back(suggestion);
		}

		/// One suggestion for all the pads: it is the same thing to do
		void addClips()
		{
			if (_clips.empty())
			{
				return;
			}
			std::stable_sort(_clips.begin(), _clips.end(), [](const Clip& a, const Clip& b) {return a.clipped*b.count>b.clipped*a.count;});
			SessionAdvisor::Suggestion suggestion;
			suggestion.id = "maximum";
			suggestion.group = SessionAdvisor::MODULE;
			QStringList pads;
			for (const Clip& clip : _clips)
			{
				suggestion.count += clip.clipped;
				pads << tr("%1 (%2 of %3 hits)").arg(clip.name).arg(clip.clipped).arg(clip.count);
			}
			suggestion.title = _clips.size()==1 ? tr("%1 is often at the maximum").arg(_clips.front().name) : tr("%1 pads are often at the maximum").arg(_clips.size());
			suggestion.evidence = _clips.size()==1
				? tr("%1 of %2 hits are at 127: lower the gain or the sensitivity of this pad on the drum module. The accents can't be told from the other hits.").arg(_clips.front().clipped).arg(_clips.front().count)
				: tr("At 127: %1. Lower the gain or the sensitivity of these pads on the drum module: the accents can't be told from the other hits.").arg(pads.join(", "));
			suggestion.times = _clips.front().times;
			addCount(suggestion.id, suggestion.title, suggestion.count);
			_result.suggestions.push_back(suggestion);
		}

		/// The exercises say which notes of the hi-hat are open or closed. In a song, the hi-hat is sent to another pad when it is open
		void findHiHat()
		{
			std::vector<size_t> used, usedSongs;
			QStringList sources;
			std::vector<int> times;
			int closedCount = 0, closedWrong = 0, openCount = 0, openWrong = 0;
			for (size_t i=0; i<_exercises.size(); ++i)
			{
				const ExerciseTake& take = _exercises[i]->take;
				const ScoreMatcher::Report& report = _outcome.reports[i];
				int wrong = 0;
				for (size_t note=0; note<report.notes.size(); ++note)
				{
					const ScoreMatcher::Expected& expected = take.expected[note];
					if (expected.hiHat==Score::HIHAT_ANY || report.notes[note].status==ScoreMatcher::PENDING)
					{
						continue;
					}
					const bool bWrong = report.notes[note].status==ScoreMatcher::WRONG_HIHAT;
					(expected.hiHat==Score::HIHAT_CLOSED ? closedCount : openCount) += 1;
					(expected.hiHat==Score::HIHAT_CLOSED ? closedWrong : openWrong) += bWrong;
					wrong += bWrong;
					if (bWrong && report.notes[note].hit>=0)
					{
						times.push_back(_outcome.takeHits[i][report.notes[note].hit].time);
					}
				}
				if (wrong>0)
				{
					used.push_back(i);
					sources << _exercises[i]->name;
				}
			}

			// In a song: an extra hit which comes from the hi-hat, at the time of a missed note of another pad of the hi-hat
			int songClosed = 0, songOpen = 0;
			for (size_t i=0; i<_songs.size(); ++i)
			{
				const SongData& song = _songs[i];
				std::set<int> pads;
				for (const SongEstimate::Sent& sent : song.sent)
				{
					if (sent.source==Pad::HIHAT && song.estimate.getPad(sent.pad)>=0)
					{
						pads.insert(song.estimate.getPad(sent.pad));
					}
				}
				if (!song.pSong->track.bElite && !song.pSong->track.bFiveLanes && pads.count(SongChart::YELLOW_CYMBAL)>0)
				{
					pads.insert(SongChart::BLUE_CYMBAL); // Where eProDrums sends an open hi-hat for Rock Band, even if it was never open in this song
				}
				int wrong = 0;
				std::set<size_t> taken;
				for (const SongPlay::ExtraHit& extra : song.play.extraHits)
				{
					const SongEstimate::Sent* pSent = song.estimate.findSent(extra.time, extra.pad);
					if (!pSent || pSent->source!=Pad::HIHAT)
					{
						continue;
					}
					for (size_t note=0; note<song.play.notes.size(); ++note)
					{
						const SongPlay::Note& missed = song.play.notes[note];
						if (missed.state==SongPlay::MISSED && missed.pad!=extra.pad && pads.count(missed.pad)>0 && std::abs(missed.time-extra.time)<=SONG_HIHAT_WINDOW && taken.insert(note).second)
						{
							(pSent->pad==Pad::HIHAT ? songClosed : songOpen) += 1;
							times.push_back(pSent->time);
							++wrong;
							break;
						}
					}
				}
				if (wrong>0)
				{
					usedSongs.push_back(i);
					sources << song.pSong->name;
				}
			}

			const int exerciseCount = closedWrong+openWrong;
			const int songCount = songClosed+songOpen;
			const int closedTotal = closedWrong+songOpen;	// Open when it had to be closed
			const int openTotal = openWrong+songClosed;
			const QString asked = songCount==0 ? tr("the score asks") : exerciseCount==0 ? tr("the song asks") : tr("the score or the song asks");
			SessionAdvisor::Suggestion suggestion;
			suggestion.id = "hihat";
			suggestion.count = exerciseCount+songCount;
			suggestion.title = closedTotal>=2*openTotal ? tr("Hi-hat open when %1 for a closed one").arg(asked)
				: openTotal>=2*closedTotal ? tr("Hi-hat closed when %1 for an open one").arg(asked) : tr("Wrong state of the hi-hat");
			addCount(suggestion.id, suggestion.title, suggestion.count);
			if (suggestion.count<MIN_CASES)
			{
				return;
			}
			if (int(used.size())>MAX_HIHAT_EXERCISES)
			{
				used.erase(used.begin(), used.end()-MAX_HIHAT_EXERCISES); // The last ones
			}
			if (int(usedSongs.size())>MAX_HIHAT_SONGS)
			{
				usedSongs.erase(usedSongs.begin(), usedSongs.end()-MAX_HIHAT_SONGS);
			}
			sources.removeDuplicates();
			suggestion.sources = sources;
			suggestion.times = times;
			QStringList evidence;
			if (exerciseCount>0)
			{
				evidence << (closedWrong>0 && openWrong>0
					? tr("%1 of %2 closed notes were sent open, and %3 of %4 open notes were sent closed.").arg(closedWrong).arg(closedCount).arg(openWrong).arg(openCount)
					: closedWrong>0 ? tr("%1 of %2 closed notes were sent open.").arg(closedWrong).arg(closedCount)
					: tr("%1 of %2 open notes were sent closed.").arg(openWrong).arg(openCount));
			}
			if (songCount>0)
			{
				evidence << (songClosed>0 && songOpen>0
					? tr("In the songs, %1 hits of the hi-hat were sent closed and %2 open when the note was on the other pad of the hi-hat.").arg(songClosed).arg(songOpen)
					: songClosed>0 ? tr("In the songs, %1 hits of the hi-hat were sent closed when the note was on its open pad.").arg(songClosed)
					: tr("In the songs, %1 hits of the hi-hat were sent open when the note was on its closed pad.").arg(songOpen));
			}
			suggestion.evidence = evidence.join(' ');

			Setup setup(_base);
			const auto getRight = [&](const Slot& slot)
			{
				int right = 0;
				for (size_t index : used)
				{
					const ExerciseTake& take = _exercises[index]->take;
					right += compare(take, take.play(setup.kit, slot, setup.settings.buffer), 0).all.right;
				}
				for (size_t index : usedSongs)
				{
					Slot copy(slot);
					right += getSongRight(_songs[index], SessionReplay::create(_songs[index].messages, setup.kit, copy, setup.settings).hits);
				}
				return right;
			};
			const SettingsProposal& proposal = SettingsProposal::findHiHat(_input.pSlot, getRight);
			if (proposal.changes.empty())
			{
				if (exerciseCount>=MIN_CASES) // Only the exercises are sure: in a song the note can be the one of the ride
				{
					suggestion.group = SessionAdvisor::PLAYING;
					suggestion.evidence += ' '+tr("No setting of the hi-hat gives more right notes with these hits: it comes from the foot.");
					_result.suggestions.push_back(suggestion);
				}
				return;
			}
			const SlotParameter::List& parameters = SlotParameter::getAll(*_input.pSlot);
			for (const SettingsProposal::Change& change : proposal.changes)
			{
				const SlotParameter* pParameter = SlotParameter::find(parameters, change.key);
				suggestion.changes.push_back(SessionAdvisor::Change{SessionAdvisor::Change::SLOT, change.key, QString(), change.label, change.before, change.after,
						pParameter->getText(change.before), pParameter->getText(change.after)});
			}
			SessionAdvisor::apply(suggestion.changes, setup.kit, *setup.pSlot, setup.settings);
			const Outcome& outcome = play(setup);
			int fixed = 0, broken = 0;
			for (size_t i=0; i<_exercises.size(); ++i)
			{
				for (size_t note=0; note<_outcome.reports[i].notes.size(); ++note)
				{
					const ScoreMatcher::Status before = _outcome.reports[i].notes[note].status;
					const ScoreMatcher::Status after = outcome.reports[i].notes[note].status;
					fixed += before==ScoreMatcher::WRONG_HIHAT && after!=ScoreMatcher::WRONG_HIHAT;
					broken += before!=ScoreMatcher::WRONG_HIHAT && after==ScoreMatcher::WRONG_HIHAT;
				}
			}
			suggestion.gain = outcome.right-_outcome.right;
			suggestion.bGain = true;
			if (suggestion.gain<=0)
			{
				return;
			}
			int songGain = 0;
			for (size_t i=0; i<_songs.size(); ++i)
			{
				songGain += outcome.songRights[i]-_outcome.songRights[i];
			}
			QStringList checks;
			if (exerciseCount>0)
			{
				checks << (broken==0 ? tr("Checked with the exercises: %1 notes of the hi-hat become right, none becomes wrong").arg(fixed)
					: broken==1 ? tr("Checked with the exercises: %1 notes of the hi-hat become right, 1 becomes wrong").arg(fixed)
					: tr("Checked with the exercises: %1 notes of the hi-hat become right, %2 become wrong").arg(fixed).arg(broken));
			}
			if (songCount>0)
			{
				checks << (songGain>0 ? tr("Checked with the hits of the songs and the rules of YARG: %1 more right notes").arg(songGain)
					: songGain==0 ? tr("Checked with the hits of the songs and the rules of YARG: the same count of right notes")
					: tr("Checked with the hits of the songs and the rules of YARG: %1 right notes are lost").arg(-songGain));
			}
			suggestion.check = checks.join(". ");
			_changed[suggestion.id] = findChanged(outcome);
			_result.suggestions.push_back(suggestion);
		}

		/// @return false if the hits are not all early, or all late, by the same time
		static bool isConstant(double average, int count, const std::map<int, std::pair<double, int>>& pads, int& rMinimum, int& rMaximum)
		{
			if (count<MIN_OFFSET_NOTES || std::abs(average)<MIN_OFFSET)
			{
				return false;
			}
			rMinimum = rMaximum = int(std::lround(average));
			for (const auto& pad : pads)
			{
				if (pad.second.second<MIN_PAD_NOTES)
				{
					continue;
				}
				const double padAverage = pad.second.first/pad.second.second;
				if (std::abs(padAverage-average)>MAX_PAD_SPREAD || padAverage*average<=0)
				{
					return false;
				}
				rMinimum = std::min(rMinimum, int(std::lround(padAverage)));
				rMaximum = std::max(rMaximum, int(std::lround(padAverage)));
			}
			return true;
		}

		/// Compared with the notes of the exercises, or with the clicks of the metronome
		void findLateHits()
		{
			double sum = 0;
			int count = 0;
			std::map<int, std::pair<double, int>> pads; // Sum, count
			QStringList sources;
			for (size_t i=0; i<_exercises.size(); ++i)
			{
				const ScoreMatcher::Report& report = _outcome.reports[i];
				for (size_t note=0; note<report.notes.size(); ++note)
				{
					if (isFound(report.notes[note]) && report.notes[note].status!=ScoreMatcher::REMOVED && report.notes[note].status!=ScoreMatcher::WRONG_PAD)
					{
						sum += report.notes[note].difference;
						++count;
						std::pair<double, int>& rPad = pads[_exercises[i]->take.expected[note].padType];
						rPad.first += report.notes[note].difference;
						++rPad.second;
					}
				}
				sources << _exercises[i]->name;
			}
			const bool bExercises = count>=MIN_OFFSET_NOTES;
			if (!bExercises)
			{
				// Too few notes in the exercises: the clicks of the metronome say more
				sum = 0;
				count = 0;
				pads.clear();
				sources.clear();
				const TimingStats::Report& report = _outcome.timing.compute();
				if (!report.bMetronome)
				{
					return;
				}
				count = report.all.count;
				sum = report.all.average*count;
				for (const auto& pad : report.pads)
				{
					pads[pad.first] = std::make_pair(pad.second.average*pad.second.count, pad.second.count);
				}
			}
			const double average = count>0 ? sum/count : 0;
			int minimum = 0, maximum = 0;
			if (!isConstant(average, count, pads, minimum, maximum))
			{
				return;
			}
			const int offset = int(std::lround(average));
			SessionAdvisor::Suggestion suggestion;
			suggestion.id = "late_hits";
			suggestion.count = count;
			suggestion.title = offset>0 ? tr("All your hits are %1 ms late").arg(offset) : tr("All your hits are %1 ms early").arg(-offset);
			sources.removeDuplicates();
			suggestion.sources = sources;
			const QString range = minimum==maximum ? QString() : ' '+tr("The same on every pad (%1 to %2 ms).").arg(minimum).arg(maximum);
			const int before = _input.settings.metronomeDelay;
			const int after = std::max(MIN_DELAY, std::min(MAX_DELAY, before+offset));
			suggestion.evidence = (bExercises ? tr("%1 notes of the exercises compared with their hits.").arg(count) : tr("%1 hits compared with the clicks of the metronome.").arg(count))+range;
			if (after==before)
			{
				suggestion.group = SessionAdvisor::PLAYING;
				_result.suggestions.push_back(suggestion);
				return;
			}
			suggestion.evidence += ' '+(offset>0 ? tr("The sound of the clicks is probably heard late: it is a calibration, more than your playing.")
					: tr("The clicks are probably drawn too late: it is a calibration, more than your playing."));
			suggestion.changes.push_back(SessionAdvisor::Change{SessionAdvisor::Change::METRONOME_DELAY, QString(), QString(), tr("Metronome, sound delay"), before, after,
					tr("%1 ms").arg(before), tr("%1 ms").arg(after)});
			if (!_exercises.empty())
			{
				Setup setup(_base);
				SessionAdvisor::apply(suggestion.changes, setup.kit, *setup.pSlot, setup.settings);
				setup.shift = after-before;
				const Outcome& outcome = play(setup);
				suggestion.gain = outcome.right-_outcome.right;
				suggestion.bGain = true;
				if (suggestion.gain<0)
				{
					return;
				}
			}
			_changed[suggestion.id] = std::set<Key>();
			_result.suggestions.push_back(suggestion);
		}

		/// The beats of YARG are sent with its audio calibration
		void findBeatOffset()
		{
			const TimingStats::Report& report = _outcome.timing.compute();
			int offset = 0;
			if (report.bMetronome || !_outcome.timing.findSongOffset(offset) || std::abs(offset-_input.settings.songOffset)<MIN_BEAT_OFFSET)
			{
				return;
			}
			const int difference = offset-_input.settings.songOffset; // The same number as the change
			SessionAdvisor::Suggestion suggestion;
			suggestion.id = "beat_offset";
			suggestion.count = report.all.count;
			suggestion.title = difference>0 ? tr("In the last song, your hits are %1 ms after the beats").arg(difference) : tr("In the last song, your hits are %1 ms before the beats").arg(-difference);
			suggestion.evidence = tr("%1 hits compared with the beats of YARG. YARG sends its beats shifted by its audio calibration: this setting moves them in the graph and in Timing. Nothing changes in YARG.").arg(report.all.count);
			suggestion.changes.push_back(SessionAdvisor::Change{SessionAdvisor::Change::BEAT_OFFSET, QString(), QString(), tr("Beat offset"), _input.settings.songOffset, offset,
					tr("%1 ms").arg(_input.settings.songOffset), tr("%1 ms").arg(offset)});
			_changed[suggestion.id] = std::set<Key>();
			_result.suggestions.push_back(suggestion);
		}

		/// All the changes together: a suggestion which makes the result worse with the other ones is left aside
		void combine()
		{
			std::stable_sort(_result.suggestions.begin(), _result.suggestions.end(), [](const SessionAdvisor::Suggestion& a, const SessionAdvisor::Suggestion& b)
			{
				return a.group!=b.group ? a.group<b.group : a.gain!=b.gain ? a.gain>b.gain : a.count>b.count;
			});
			Setup all(_base);
			Outcome allOutcome = _outcome;
			std::set<Key> allChanged;
			for (SessionAdvisor::Suggestion& rSuggestion : _result.suggestions)
			{
				rSuggestion.bIgnored = _input.ignored.contains(rSuggestion.id);
				if (rSuggestion.changes.empty() || rSuggestion.bIgnored)
				{
					continue;
				}
				Setup setup(all);
				SessionAdvisor::apply(rSuggestion.changes, setup.kit, *setup.pSlot, setup.settings);
				setup.shift = setup.settings.metronomeDelay-_input.settings.metronomeDelay;
				const Outcome& outcome = play(setup);
				const std::set<Key>& changed = findChanged(outcome);
				const std::set<Key>& alone = _changed[rSuggestion.id];
				int unexpected = 0;
				for (const Key& key : changed)
				{
					unexpected += allChanged.count(key)==0 && alone.count(key)==0;
				}
				if (outcome.right<allOutcome.right || 20*unexpected>int(allChanged.size()+alone.size())+20)
				{
					rSuggestion.bConflict = true;
					continue;
				}
				all = setup;
				allOutcome = outcome;
				allChanged = changed;
			}
			for (size_t i=0; i<_exercises.size(); ++i)
			{
				_result.references.push_back(SessionAdvisor::Reference{_exercises[i]->name, _exercises[i]->take.begin, _outcome.reports[i].all.count, _outcome.reports[i].all.right, allOutcome.reports[i].all.right, false});
			}
			for (size_t i=0; i<_songs.size(); ++i)
			{
				if (!allOutcome.songKnown[i])
				{
					continue; // "The same result" would be wrong
				}
				_result.references.push_back(SessionAdvisor::Reference{_songs[i].pSong->name, _songs[i].pSong->begin, _songs[i].play.noteCount, _outcome.songRights[i], allOutcome.songRights[i], true});
			}
			std::stable_sort(_result.references.begin(), _result.references.end(), [](const SessionAdvisor::Reference& a, const SessionAdvisor::Reference& b) {return a.begin<b.begin;});
		}

	private:
		const SessionAdvisor::Input&					_input;
		bool											_bMeasure = false;	///< Only the counts: no setting is searched
		Setup											_base;		///< Settings of the user
		MidiSession::List								_messages;	///< Of the part
		std::vector<const SessionAdvisor::Exercise*>	_exercises;	///< Played in the part
		std::vector<SongData>							_songs;		///< Played in the part, and which can be counted again
		std::map<int, int>								_triggers;	///< Index of the trigger of each note
		Outcome											_outcome;	///< With the settings of the user
		std::set<Key>									_found;		///< Hits which are a note of an exercise or of a song, see getPadKey()
		std::map<Key, QString>							_extra;		///< Hits which are not in the score of their exercise, or extra hits of their song
		std::map<QString, std::set<Key>>				_changed;	///< Hits changed by each suggestion alone
		std::map<QString, int>							_others;	///< The ones which are not its false hits
		std::vector<Clip>								_clips;		///< Pads which are often at the maximum
		SessionAdvisor::Result							_result;
	};
}

SessionAdvisor::Result SessionAdvisor::analyze(const Input& input)
{
	return input.pKit && input.pSlot ? Analysis(input).run() : Result();
}

std::vector<SessionAdvisor::PadCount> SessionAdvisor::measure(const Input& input)
{
	return input.pKit && input.pSlot ? Analysis(input).measure() : std::vector<PadCount>();
}

void SessionAdvisor::apply(const Changes& changes, DrumKitMidiMap& rKit, Slot& rSlot, SessionReplay::Settings& rSettings)
{
	Trigger::List triggers = rKit.getTriggers();
	const SlotParameter::List& parameters = SlotParameter::getAll(rSlot);
	for (const Change& change : changes)
	{
		switch (change.target)
		{
		case Change::SLOT:
			{
				const SlotParameter* pParameter = SlotParameter::find(parameters, change.name);
				AnyProperty::Value value;
				if (pParameter && pParameter->convert(change.after, value).isEmpty())
				{
					pParameter->pProperty->setValue(value);
				}
				break;
			}
		case Change::TRIGGER:
			for (Trigger& rTrigger : triggers)
			{
				int* pValue = findValue(rTrigger, change.key);
				if (rTrigger.name==change.name && pValue)
				{
					*pValue = change.after.toInt();
				}
			}
			break;
		case Change::METRONOME_DELAY:
			rSettings.metronomeDelay = change.after.toInt();
			break;
		case Change::BEAT_OFFSET:
			rSettings.songOffset = change.after.toInt();
			break;
		}
	}
	rKit.setTriggers(triggers);
}

SessionAdvisor::Changes SessionAdvisor::Result::getChanges() const
{
	Changes changes;
	for (const Suggestion& suggestion : suggestions)
	{
		if (!suggestion.bIgnored && !suggestion.bConflict)
		{
			changes.insert(changes.end(), suggestion.changes.begin(), suggestion.changes.end());
		}
	}
	return changes;
}

const SessionAdvisor::Suggestion* SessionAdvisor::Result::find(const QString& id) const
{
	for (const Suggestion& suggestion : suggestions)
	{
		if (suggestion.id==id)
		{
			return &suggestion;
		}
	}
	return nullptr;
}

QJsonObject SessionAdvisor::Result::toJson() const
{
	static const char* const GROUPS[] = {"setting", "drum_module", "computer", "playing"};
	static const char* const BEATS[] = {"unknown", "stopped_too", "regular"};
	QJsonArray freezes;
	for (const Stall& stall : stalls)
	{
		QJsonObject object{{"at_ms", stall.time}, {stall.bTogether ? "nothing_received_for_ms" : "yarg_stopped_for_ms", stall.silence},
			{stall.bTogether ? "hits_received_together" : "hits_played_meanwhile", stall.hitCount}, {"beats_of_yarg", BEATS[stall.beats]}};
		if (!stall.song.isEmpty())
		{
			object["song"] = stall.song;
		}
		freezes.append(object);
	}
	QJsonArray list;
	for (const Suggestion& suggestion : suggestions)
	{
		QJsonObject object{{"id", suggestion.id}, {"kind", GROUPS[suggestion.group]}, {"title", suggestion.title}, {"seen", suggestion.evidence}, {"cases", suggestion.count}};
		QJsonArray changes, times;
		for (const Change& change : suggestion.changes)
		{
			changes.append(QJsonObject{{"setting", change.label}, {"before", change.beforeText}, {"after", change.afterText}});
		}
		for (size_t i=0; i<suggestion.times.size() && int(i)<MAX_TIMES; ++i)
		{
			times.append(suggestion.times[i]);
		}
		if (!changes.isEmpty())
		{
			object["changes"] = changes;
		}
		if (!suggestion.check.isEmpty())
		{
			object["checked"] = suggestion.check;
		}
		if (!times.isEmpty())
		{
			object["hits_ms"] = times;
		}
		if (!suggestion.sources.isEmpty())
		{
			object["seen_in"] = QJsonArray::fromStringList(suggestion.sources);
		}
		if (suggestion.bGain)
		{
			object["right_notes_won"] = suggestion.gain;
		}
		if (suggestion.bIgnored)
		{
			object["ignored_by_the_user"] = true;
		}
		if (suggestion.bConflict)
		{
			object["left_aside"] = "With the other changes, it gives a worse result";
		}
		list.append(object);
	}
	QJsonArray exercises, songs;
	for (const Reference& reference : references)
	{
		if (reference.bSong)
		{
			songs.append(QJsonObject{{"song", reference.name}, {"begin_ms", reference.begin}, {"notes", reference.count}, {"right_in_yarg", reference.rightBefore}, {"right_with_all_the_changes_estimate", reference.rightAfter}});
		}
		else
		{
			exercises.append(QJsonObject{{"exercise", reference.name}, {"begin_ms", reference.begin}, {"notes", reference.count}, {"right", reference.rightBefore}, {"right_with_all_the_changes", reference.rightAfter}});
		}
	}
	QJsonObject result{{"from_ms", begin}, {"to_ms", end}, {"hits", hitCount}, {"suggestions", list}, {"exercises", exercises}, {"songs", songs}};
	if (!freezes.isEmpty())
	{
		result["freezes"] = freezes;
		if (stallPeriod>0)
		{
			result["freezes_every_ms"] = stallPeriod;
		}
	}
	return result;
}

QString SessionAdvisor::getDurationText(int ms)
{
	const int seconds = (std::max(0, ms)+500)/1000;
	return seconds<60 ? tr("%1 s").arg(seconds) : seconds<600 && seconds%60>0 ? tr("%1 min %2 s").arg(seconds/60).arg(seconds%60) : tr("%1 min").arg(seconds/60);
}
