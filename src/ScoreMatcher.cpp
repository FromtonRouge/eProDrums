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
#include <functional>

namespace
{
	/// Hits of one instrument with its notes
	struct Lane
	{
		std::vector<int> notes;
		std::vector<int> hits;
	};

	/**
	 * Best pairs without crossing: a missing note or an extra hit costs more than any pair in the window.
	 */
	void match(const std::vector<ScoreMatcher::Expected>& expected, const std::vector<ScoreMatcher::Hit>& hits, const int* pNotes, int noteCount,
			const int* pHits, int hitCount, std::vector<ScoreMatcher::Result>& rResults, std::vector<char>& rUsed)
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
				const float difference = float(std::abs(hits[pHits[j-1]].time-note.time)/ScoreMatcher::WINDOW);
				if (difference<=1 && previous[j-1]+difference<=cost)
				{
					cost = previous[j-1]+difference;
					step = STEP_PAIR;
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
	rHit.sentPadType = message.padType;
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

/// Without the half-open mode in the slot, a hi-hat a bit open is open
bool ScoreMatcher::isRightHiHat(Score::HiHat expected, Score::HiHat played)
{
	return expected==Score::HIHAT_ANY || played==Score::HIHAT_ANY || expected==played || (expected==Score::HIHAT_HALF_OPEN && played==Score::HIHAT_OPEN);
}

ScoreMatcher::Report ScoreMatcher::compare(const std::vector<Expected>& expected, const std::vector<Hit>& allHits, double now)
{
	Report report;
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
			match(expected, allHits, rNotes.data()+note, int(noteEnd-note), hits.data()+hit, int(hitEnd-hit), report.notes, used);
			note = noteEnd;
			hit = hitEnd;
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

	std::map<int, int> timedCounts;
	int timedCount = 0;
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
		}
		else if (note.time+WINDOW>now)
		{
			rResult.status = PENDING;
			++report.counts[PENDING];
			continue;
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

		++report.counts[rResult.status];
		const bool bRight = rResult.status==RIGHT;
		const bool bTimed = !note.bGrace && (bRight || rResult.status==WRONG_HIHAT); // Nobody plays a grace note at an exact time
		addStats(report.all, bRight, bTimed, rResult.difference);
		addStats(report.pads[instrument], bRight, bTimed, rResult.difference);
		timedCount += bTimed ? 1 : 0;
		timedCounts[instrument] += bTimed ? 1 : 0;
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
	return report;
}

QString ScoreMatcher::getStatusKey(Status status)
{
	static const char* const KEYS[] = {"pending", "right", "wrong hi-hat state", "other pad", "removed by eProDrums", "missing"};
	return KEYS[status];
}

QString ScoreMatcher::getHiHatName(Score::HiHat state)
{
	static const char* const NAMES[] = {"any", "closed", "half-open", "open"};
	return NAMES[state];
}
