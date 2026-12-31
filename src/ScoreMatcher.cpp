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
#include "ScoreMatcher.h"
#include "HiHatPositionCurve.h"
#include "MidiMessage.h"
#include "Pad.h"

#include <algorithm>
#include <cmath>
#include <iterator>
#include <map>
#include <set>
#include <functional>

namespace
{
	const int MAX_VELOCITY(127);
	const double ACCENT_TIME(4000);			// ms, before and after the accent
	const size_t ACCENT_NOTES(6);			// The nearest ones
	const double DOUBLE_TRIGGER_TIME(90);	// ms, after a right hit on the same pad
	const double CROSSTALK_TIME(50);		// ms, around a hit on another pad
	const float WRONG_SOUND_COST(0.5f);		// Between two hits at nearly the same time, the one with the right sound
	const double SAME_NOTE_TIME(1);			// ms, notes written together

	/// Hits of one instrument with its notes
	struct Lane
	{
		std::vector<int> notes;
		std::vector<int> hits;
	};

	/**
	 * Best pairs without crossing: a missing note or an extra hit costs more than any pair in the window.
	 */
	void match(const std::vector<ScoreMatcher::Expected>& expected, const std::vector<double>& windows, const std::vector<ScoreMatcher::Hit>& hits, const int* pNotes, int noteCount,
			const int* pHits, int hitCount, const std::function<bool(int, int)>& isRightSound, std::vector<ScoreMatcher::Result>& rResults, std::vector<char>& rUsed)
	{
		enum Step {STEP_NOTE, STEP_HIT, STEP_PAIR};
		const int width = hitCount+1;
		std::vector<float> previous(width), current(width);
		std::vector<char> steps(size_t(noteCount+1)*width, STEP_HIT);
		for (int j=0; j<=hitCount; ++j) {previous[j] = float(j);}
		for (int i=1; i<=noteCount; ++i)
		{
			const ScoreMatcher::Expected& note = expected[pNotes[i-1]];
			current[0] = float(i);
			steps[size_t(i)*width] = STEP_NOTE;
			for (int j=1; j<=hitCount; ++j)
			{
				char step = STEP_NOTE;
				float cost = previous[j]+1;
				if (current[j-1]+1<cost)
				{
					cost = current[j-1]+1;
					step = STEP_HIT;
				}
				const float difference = float(std::abs(hits[pHits[j-1]].time-note.time)/windows[pNotes[i-1]]);
				if (difference<=1)
				{
					const float pairCost = previous[j-1]+difference+(isRightSound(pNotes[i-1], pHits[j-1]) ? 0 : WRONG_SOUND_COST);
					if (pairCost<=cost)
					{
						cost = pairCost;
						step = STEP_PAIR;
					}
				}
				current[j] = cost;
				steps[size_t(i)*width+j] = step;
			}
			previous.swap(current);
		}

		for (int i=noteCount, j=hitCount; i>0;)
		{
			const char step = steps[size_t(i)*width+j];
			if (step==STEP_PAIR)
			{
				--i;
				--j;
				ScoreMatcher::Result& rResult = rResults[pNotes[i]];
				rResult.hit = pHits[j];
				rResult.difference = hits[pHits[j]].time-expected[pNotes[i]].time;
				rUsed[pHits[j]] = 1;
			}
			else
			{
				step==STEP_NOTE ? --i : --j;
			}
		}
	}

	void addStats(ScoreMatcher::Stats& rStats, bool bRight, bool bTimed, double difference)
	{
		// The average is the sum until the end, the deviation the sum of the squares, see finish()
		++rStats.count;
		rStats.right += bRight ? 1 : 0;
		if (bTimed)
		{
			rStats.average += difference;
			rStats.deviation += difference*difference;
		}
	}

	void finish(ScoreMatcher::Stats& rStats, int timedCount)
	{
		if (timedCount>0)
		{
			rStats.average /= timedCount;
			rStats.deviation = std::sqrt(std::max(0., rStats.deviation/timedCount-rStats.average*rStats.average));
		}
	}
}

int ScoreMatcher::getInstrument(int padType)
{
	if (Pad::isCrash(padType))
	{
		return Pad::RIGHT_CRASH;
	}
	return padType==Pad::OPEN_HIHAT || padType==Pad::SIZZLE_HIHAT ? int(Pad::HIHAT) : padType;
}

bool ScoreMatcher::read(const MidiMessage& message, Hit& rHit)
{
	if (!message.isNoteOnMsg() || message.getValue()==0 || message.inputPadType<0)
	{
		return false;
	}

	rHit.time = int(message.getTimestamp());
	rHit.padType = getInstrument(message.inputPadType);
	rHit.inputPadType = message.inputPadType;
	rHit.sentPadType = message.padType;
	rHit.sound = DrumSound::Type(message.sound);
	switch (message.element) // What the user really hits can play another pad in the games
	{
	case Trigger::CRASH:
	case Trigger::SPLASH:
	case Trigger::CHINA:
		rHit.padType = Pad::RIGHT_CRASH;
		break;
	case Trigger::RIDE:
		rHit.padType = Pad::RIDE;
		break;
	case Trigger::SNARE:
		rHit.padType = Pad::SNARE;
		break;
	}
	rHit.velocity = message.getValue();
	rHit.ignoreReason = message.getIgnoreReason();
	rHit.hiHat = Score::HIHAT_ANY;
	if (rHit.padType==Pad::HIHAT)
	{
		switch (message.hiHatState)
		{
		case HiHatPositionCurve::HHS_SECURED:
		case HiHatPositionCurve::HHS_CLOSED:
			rHit.hiHat = Score::HIHAT_CLOSED;
			break;
		case HiHatPositionCurve::HHS_HALF_OPEN:
			rHit.hiHat = Score::HIHAT_HALF_OPEN;
			break;
		case HiHatPositionCurve::HHS_OPEN:
			rHit.hiHat = Score::HIHAT_OPEN;
			break;
		}
	}
	return true;
}

bool ScoreMatcher::isRightSound(DrumSound::Type expected, DrumSound::Type played, int writtenSounds)
{
	return expected==played || (expected==DrumSound::NORMAL && (played==DrumSound::RIMSHOT || (writtenSounds & 1<<played)==0));
}

/// Without the half-open mode in the slot, a hi-hat a bit open is open
bool ScoreMatcher::isRightHiHat(Score::HiHat expected, Score::HiHat played)
{
	return expected==Score::HIHAT_ANY || played==Score::HIHAT_ANY || expected==played || (expected==Score::HIHAT_HALF_OPEN && played==Score::HIHAT_OPEN);
}

/**
 * A ghost note is only soft. An accent is louder than the notes without a mark around it, on the same pad: the sensitivity of each pad is different.
 */
void ScoreMatcher::checkForce(const std::vector<Expected>& expected, const std::vector<Hit>& hits, const ForceCheck& check, Report& rReport)
{
	const auto isPlayed = [&rReport](size_t i) {return rReport.notes[i].status==RIGHT || rReport.notes[i].status==WRONG_HIHAT || rReport.notes[i].status==WRONG_SOUND;};
	std::map<int, std::vector<size_t>> lanes; // Notes without a mark, by instrument
	std::map<int, bool> ghosts;
	for (size_t i=0; i<expected.size(); ++i)
	{
		if (expected[i].padType>=0 && !expected[i].bGrace && isPlayed(i))
		{
			const int instrument = getInstrument(expected[i].padType);
			if (expected[i].force==Score::FORCE_ANY) {lanes[instrument].push_back(i);}
			ghosts[instrument] |= expected[i].force==Score::FORCE_GHOST;
		}
	}
	std::vector<Status> statuses(expected.size(), RIGHT);
	for (size_t i=0; i<expected.size(); ++i)
	{
		const Expected& note = expected[i];
		if (note.force==Score::FORCE_ANY || note.bGrace || rReport.notes[i].status!=RIGHT)
		{
			continue;
		}
		const int velocity = hits[rReport.notes[i].hit].velocity;
		if (note.force==Score::FORCE_GHOST)
		{
			statuses[i] = velocity<check.ghostLimit ? RIGHT : TOO_LOUD;
			continue;
		}

		const int instrument = getInstrument(note.padType);
		const std::vector<size_t>& lane = lanes[instrument];
		std::vector<std::pair<double, int>> around; // Time from the accent, velocity
		for (auto it=std::lower_bound(lane.begin(), lane.end(), note.time-ACCENT_TIME, [&expected](size_t j, double t) {return expected[j].time<t;});
				it!=lane.end() && expected[*it].time<=note.time+ACCENT_TIME; ++it)
		{
			around.push_back(std::make_pair(std::abs(expected[*it].time-note.time), hits[rReport.notes[*it].hit].velocity));
		}
		std::sort(around.begin(), around.end());
		around.resize(std::min(around.size(), ACCENT_NOTES));
		if (around.empty()) // Only ghost notes: it must not be one of them
		{
			statuses[i] = ghosts[instrument] && velocity<check.ghostLimit ? TOO_SOFT : RIGHT;
			continue;
		}
		std::sort(around.begin(), around.end(), [](const std::pair<double, int>& a, const std::pair<double, int>& b) {return a.second<b.second;});
		const double limit = check.getAccentLimit(around[(around.size()-1)/2].second);
		if (limit>MAX_VELOCITY) // Nobody can play louder
		{
			++rReport.saturatedCount;
		}
		else if (velocity<limit)
		{
			statuses[i] = TOO_SOFT;
		}
	}
	for (size_t i=0; i<statuses.size(); ++i)
	{
		if (statuses[i]!=RIGHT)
		{
			rReport.notes[i].status = statuses[i];
		}
	}
}

/**
 * Hits at a time when nothing is written. The other extra hits often do not come from the user: a pad which triggers two times, or the vibrations of
 * another one.
 */
void ScoreMatcher::findRestHits(const std::vector<Expected>& expected, const std::vector<Hit>& hits, const Options& options, Report& rReport)
{
	std::vector<char> missed(expected.size(), 0); // Its hit is too early or too late: this is only one error
	for (size_t i=0; i<expected.size(); ++i) {missed[i] = expected[i].padType>=0 && (rReport.notes[i].status==MISSING || rReport.notes[i].status==PENDING) ? 1 : 0;}
	std::vector<int> played;
	for (const Result& result : rReport.notes)
	{
		if (result.hit>=0)
		{
			played.push_back(result.hit);
		}
	}
	const auto isInRoll = [&expected](const Hit& hit)
	{
		return std::any_of(expected.begin(), expected.end(), [&hit](const Expected& note)
		{
			return note.rollEnd>0 && note.padType>=0 && getInstrument(note.padType)==hit.padType && hit.time>=note.time-WINDOW && hit.time<note.rollEnd+WINDOW;
		});
	};
	std::copy_if(rReport.extraHits.begin(), rReport.extraHits.end(), std::back_inserter(played), [&](int i) {return isInRoll(hits[i]);});
	const auto isBefore = [&hits](int a, int b) {return hits[a].time<hits[b].time;};
	std::sort(played.begin(), played.end(), isBefore);
	std::vector<size_t> order; // The grace notes are earlier than their place in the score
	for (size_t i=0; i<expected.size(); ++i) {order.push_back(i);}
	std::stable_sort(order.begin(), order.end(), [&expected](size_t a, size_t b) {return expected[a].time<expected[b].time;});

	for (int i : rReport.extraHits)
	{
		const Hit& hit = hits[i];
		if (hit.padType==Pad::HIHAT_PEDAL || hit.time<options.begin || hit.time>=options.end-WINDOW) // The foot closes the hi-hat, or beats the time
		{
			continue;
		}
		bool bError = !isInRoll(hit);
		for (auto it=std::lower_bound(played.begin(), played.end(), hit.time-DOUBLE_TRIGGER_TIME, [&hits](int j, double t) {return hits[j].time<t;});
				it!=played.end() && hits[*it].time<=hit.time+CROSSTALK_TIME && bError; ++it)
		{
			const double delay = hit.time-hits[*it].time;
			bError = hits[*it].padType==hit.padType ? delay<0 : std::abs(delay)>CROSSTALK_TIME;
		}
		int late = -1;
		for (auto it=std::lower_bound(order.begin(), order.end(), hit.time-2*WINDOW, [&expected](size_t j, double t) {return expected[j].time<t;});
				it!=order.end() && expected[*it].time<=hit.time+2*WINDOW && bError; ++it)
		{
			const Expected& note = expected[*it];
			const double delay = std::abs(note.time-hit.time);
			bError = note.padType>=0 || delay>WINDOW; // Another pad can replace the one which is not on the drum kit
			if (missed[*it] && getInstrument(note.padType)==hit.padType && (late<0 || delay<std::abs(expected[late].time-hit.time)))
			{
				late = int(*it);
			}
		}
		if (bError && late>=0)
		{
			missed[late] = 0;
		}
		else if (bError)
		{
			rReport.restHits.push_back(i);
			played.insert(std::upper_bound(played.begin(), played.end(), i, isBefore), i); // If it triggers two times, this is only one error
		}
	}
}

/**
 * As in YARG: the window comes from the time between the notes before and after, where the notes at the same time are one note, and a flam too.
 */
std::vector<double> ScoreMatcher::getWindows(const std::vector<Expected>& expected, bool bPrecise)
{
	const double SLOPE = 0.60615;
	const double GAMMA = 2;
	const double SAME_TIME = 1; // ms
	std::vector<double> windows(expected.size(), WINDOW);
	std::vector<double> times;
	for (const Expected& note : expected)
	{
		if (!note.bGrace)
		{
			times.push_back(note.time);
		}
	}
	std::sort(times.begin(), times.end());
	times.erase(std::unique(times.begin(), times.end(), [SAME_TIME](double a, double b) {return b-a<SAME_TIME;}), times.end());
	if (!bPrecise || times.empty())
	{
		return windows;
	}
	for (size_t i=0; i<expected.size(); ++i)
	{
		const double time = expected[i].time+(expected[i].bGrace ? GRACE_TIME : 0);
		const auto it = std::lower_bound(times.begin(), times.end(), time);
		const size_t index = it==times.end() || (it!=times.begin() && time-*(it-1)<*it-time) ? size_t(it-times.begin())-1 : size_t(it-times.begin());
		const double next = index+1<times.size() ? (times[index+1]-times[index])/2 : PRECISE_MAX_WINDOW/2.;
		const double previous = index>0 ? (times[index]-times[index-1])/2 : next;
		const double smallest = PRECISE_MIN_WINDOW*SLOPE;
		const double size = std::pow((previous+next)/PRECISE_MAX_WINDOW, GAMMA)*(PRECISE_MAX_WINDOW-smallest)+smallest;
		windows[i] = std::clamp(size, double(PRECISE_MIN_WINDOW), double(PRECISE_MAX_WINDOW))/2;
	}
	return windows;
}

bool ScoreMatcher::keepOneCrash(std::vector<Expected>& rNotes)
{
	std::map<qint64, std::vector<size_t>> crashes; // By time, in microseconds
	std::set<qint64> hiHats;
	const auto getKey = [](const Expected& note) {return qRound64(1000*note.time);};
	for (size_t i=0; i<rNotes.size(); ++i)
	{
		if (Pad::isCrash(rNotes[i].padType)) {crashes[getKey(rNotes[i])].push_back(i);}
		if (getInstrument(rNotes[i].padType)==Pad::HIHAT) {hiHats.insert(getKey(rNotes[i]));}
	}

	// The right one stays, or the one which has a sound of the drum kit
	const auto getRank = [&rNotes](size_t i) {return 2*int(rNotes[i].sound!=DrumSound::NORMAL)+int(rNotes[i].padType==Pad::RIGHT_CRASH || rNotes[i].padType==Pad::RIGHT_CHAMELEON_CRASH);};
	bool bChanged = false;
	for (const auto& together : crashes)
	{
		const std::vector<size_t>& indexes = together.second;
		const size_t kept = *std::max_element(indexes.begin(), indexes.end(), [&getRank](size_t a, size_t b) {return getRank(a)<getRank(b);});
		for (const size_t index : indexes)
		{
			if (index!=kept)
			{
				rNotes[index].padType = hiHats.insert(together.first).second ? int(Pad::HIHAT) : int(Pad::UNKNOWN); // The hi-hat can be hit only once
				rNotes[index].hiHat = Score::HIHAT_ANY;
				rNotes[index].sound = DrumSound::NORMAL;
				bChanged = true;
			}
		}
	}
	return bChanged;
}

ScoreMatcher::Report ScoreMatcher::compare(const std::vector<Expected>& score, const std::vector<Hit>& allHits, double now, const Options& options)
{
	// What the drum kit can't do is not checked: without a pedal its notes are like the ones of an unknown instrument, without its controller the hi-hat has no state, two crashes together need the hi-hat if there is only one
	Report report;
	int writtenSounds = 0;
	for (const Expected& note : score) {writtenSounds |= note.padType>=0 && note.sound!=DrumSound::NORMAL ? 1<<note.sound : 0;}
	for (int sound=DrumSound::RIMSHOT; sound<DrumSound::WRITTEN_COUNT; ++sound)
	{
		if ((writtenSounds & options.missingSounds & 1<<sound)!=0) {report.missingSounds.push_back(DrumSound::Type(sound));}
	}
	std::vector<Expected> changed;
	if (options.bNoPedal || options.bNoControl || options.bOneCrash || !report.missingSounds.empty())
	{
		changed = score;
		for (Expected& rNote : changed)
		{
			rNote.padType = options.bNoPedal && rNote.padType==Pad::HIHAT_PEDAL ? int(Pad::UNKNOWN) : rNote.padType;
			rNote.hiHat = options.bNoControl ? Score::HIHAT_ANY : rNote.hiHat;
			rNote.sound = (options.missingSounds & 1<<rNote.sound)!=0 ? DrumSound::NORMAL : rNote.sound;
		}
		report.bOneCrash = options.bOneCrash && keepOneCrash(changed);
	}
	const std::vector<Expected>& expected = changed.empty() ? score : changed;

	report.notes.resize(expected.size(), Result{MISSING, -1, 0});

	std::map<int, Lane> lanes;
	bool bPedal = false;
	for (size_t i=0; i<expected.size(); ++i)
	{
		if (expected[i].padType>=0)
		{
			lanes[getInstrument(expected[i].padType)].notes.push_back(int(i));
			bPedal |= expected[i].padType==Pad::HIHAT_PEDAL;
		}
	}
	std::vector<int> order;
	for (size_t i=0; i<allHits.size(); ++i) {order.push_back(int(i));}
	std::stable_sort(order.begin(), order.end(), [&allHits](int a, int b) {return allHits[a].time<allHits[b].time;});
	for (int i : order)
	{
		if (allHits[i].ignoreReason==MidiMessage::NOT_IGNORED && allHits[i].padType>=0)
		{
			lanes[allHits[i].padType].hits.push_back(i);
		}
	}

	const auto isRightNote = [&](int note, int hit) {return isRightSound(expected[note].sound, allHits[hit].sound, writtenSounds);};
	const std::vector<double> windows = getWindows(expected, options.bPrecise);
	std::vector<char> used(allHits.size(), 0);
	for (auto& rLane : lanes)
	{
		std::vector<int>& rNotes = rLane.second.notes;
		const std::vector<int>& hits = rLane.second.hits;
		std::stable_sort(rNotes.begin(), rNotes.end(), [&expected](int a, int b) {return expected[a].time<expected[b].time;}); // The grace notes are earlier than their place in the score

		// Small groups: nothing can be compared through a silence longer than the window
		size_t note = 0, hit = 0;
		while (note<rNotes.size())
		{
			while (hit<hits.size() && allHits[hits[hit]].time<expected[rNotes[note]].time-WINDOW) {++hit;}
			size_t noteEnd = note, hitEnd = hit;
			double last = expected[rNotes[note]].time;
			while (true)
			{
				if (noteEnd<rNotes.size() && expected[rNotes[noteEnd]].time<=last+WINDOW)
				{
					last = std::max(last, expected[rNotes[noteEnd++]].time);
				}
				else if (hitEnd<hits.size() && allHits[hits[hitEnd]].time<=last+WINDOW)
				{
					last = std::max(last, double(allHits[hits[hitEnd++]].time));
				}
				else
				{
					break;
				}
			}
			match(expected, windows, allHits, rNotes.data()+note, int(noteEnd-note), hits.data()+hit, int(hitEnd-hit), isRightNote, report.notes, used);
			note = noteEnd;
			hit = hitEnd;
		}

		// Two cymbals written together, like a crash and a China: which one is hit first does not matter
		for (size_t i=0; i<rNotes.size(); ++i)
		{
			for (size_t j=i+1; j<rNotes.size() && expected[rNotes[j]].time-expected[rNotes[i]].time<SAME_NOTE_TIME; ++j)
			{
				Result& rA = report.notes[rNotes[i]];
				Result& rB = report.notes[rNotes[j]];
				const auto countRight = [&](int hitOfA, int hitOfB) {return int(hitOfA>=0 && isRightNote(rNotes[i], hitOfA))+int(hitOfB>=0 && isRightNote(rNotes[j], hitOfB));};
				if (countRight(rB.hit, rA.hit)>countRight(rA.hit, rB.hit))
				{
					std::swap(rA, rB);
				}
			}
		}
	}

	// Why are the other notes missing?
	const auto findHit = [&](double time, const std::function<bool(const Hit&)>& isGood)
	{
		int best = -1;
		for (auto it=std::lower_bound(order.begin(), order.end(), time-WINDOW, [&allHits](int i, double t) {return allHits[i].time<t;});
				it!=order.end() && allHits[*it].time<=time+WINDOW; ++it)
		{
			if (!used[*it] && isGood(allHits[*it]) && (best<0 || std::abs(allHits[*it].time-time)<std::abs(allHits[best].time-time)))
			{
				best = *it;
			}
		}
		return best;
	};

	for (size_t i=0; i<expected.size(); ++i)
	{
		const Expected& note = expected[i];
		Result& rResult = report.notes[i];
		if (note.padType<0)
		{
			rResult.status = PENDING; // This instrument is not on the drum kit
			continue;
		}
		const int instrument = getInstrument(note.padType);
		if (rResult.hit>=0)
		{
			rResult.status = instrument!=Pad::HIHAT || isRightHiHat(note.hiHat, allHits[rResult.hit].hiHat) ? RIGHT : WRONG_HIHAT;
			if (!isRightNote(int(i), rResult.hit))
			{
				rResult.status = WRONG_SOUND;
				const DrumSound::Type played = allHits[rResult.hit].sound;
				const auto it = std::find_if(report.soundErrors.begin(), report.soundErrors.end(), [&](const SoundError& error)
				{
					return error.instrument==instrument && error.expected==note.sound && error.played==played;
				});
				if (it==report.soundErrors.end())
				{
					report.soundErrors.push_back(SoundError{instrument, note.sound, played, 1});
				}
				else
				{
					++it->count;
				}
			}
		}
		else if (note.time+WINDOW>now)
		{
			rResult.status = PENDING;
		}
		else
		{
			int hit = findHit(note.time, [instrument](const Hit& h) {return h.ignoreReason!=MidiMessage::NOT_IGNORED && h.padType==instrument;});
			rResult.status = REMOVED;
			if (hit<0)
			{
				hit = findHit(note.time, [instrument](const Hit& h) {return h.ignoreReason==MidiMessage::NOT_IGNORED && h.padType!=instrument && h.padType!=Pad::HIHAT_PEDAL;});
				rResult.status = hit>=0 ? WRONG_PAD : MISSING;
			}
			if (hit>=0)
			{
				used[hit] = 1;
				rResult.hit = hit;
				rResult.difference = allHits[hit].time-note.time;
			}
		}
	}
	if (options.force.bChecked)
	{
		checkForce(expected, allHits, options.force, report);
	}

	std::map<int, int> timedCounts;
	int timedCount = 0;
	for (size_t i=0; i<expected.size(); ++i)
	{
		const Result& result = report.notes[i];
		if (expected[i].padType<0)
		{
			continue;
		}
		++report.counts[result.status];
		if (result.status==PENDING)
		{
			continue;
		}
		const int instrument = getInstrument(expected[i].padType);
		const bool bRight = result.status==RIGHT;
		const bool bFound = bRight || result.status==WRONG_HIHAT || result.status==WRONG_SOUND || result.status==TOO_LOUD || result.status==TOO_SOFT;
		const bool bTimed = !expected[i].bGrace && bFound; // Nobody plays a grace note at an exact time
		addStats(report.all, bRight, bTimed, result.difference);
		addStats(report.pads[instrument], bRight, bTimed, result.difference);
		timedCount += bTimed ? 1 : 0;
		timedCounts[instrument] += bTimed ? 1 : 0;
		report.pads[instrument].forceErrors += result.status==TOO_LOUD || result.status==TOO_SOFT ? 1 : 0;
	}
	finish(report.all, timedCount);
	for (auto& rPad : report.pads) {finish(rPad.second, timedCounts[rPad.first]);}

	for (int i : order)
	{
		const Hit& hit = allHits[i];
		if (!used[i] && hit.ignoreReason==MidiMessage::NOT_IGNORED && hit.time<=now && (hit.padType!=Pad::HIHAT_PEDAL || bPedal)) // The foot closes the hi-hat
		{
			report.extraHits.push_back(i);
		}
	}
	findRestHits(expected, allHits, options, report);
	return report;
}

QString ScoreMatcher::SoundError::getText() const
{
	const QString& name = expected==DrumSound::NORMAL && !Pad::isCrash(instrument) ? Pad::DICT_NAMES[instrument] : DrumSound::getName(expected, instrument);
	return QString("%1: %2 %3").arg(name).arg(count).arg(DrumSound::getPlaceText(played, instrument));
}

QString ScoreMatcher::getRestKey()
{
	return "on a rest";
}

QString ScoreMatcher::getStatusKey(Status status)
{
	static const char* const KEYS[] = {"pending", "right", "wrong hi-hat state", "other pad", "removed by eProDrums", "missing", "too loud", "not loud enough", "wrong sound"};
	return KEYS[status];
}

QString ScoreMatcher::getHiHatName(Score::HiHat state)
{
	static const char* const NAMES[] = {"any", "closed", "half-open", "open"};
	return NAMES[state];
}
