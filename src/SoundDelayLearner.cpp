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
#include "SoundDelayLearner.h"

#include <algorithm>
#include <cmath>

namespace
{
	const double EARLIEST(-150);	// ms: a hit before it belongs to the previous click
	const int MAX_DISTANCE(75);		// ms from the median: farther, a hit is a mistake
}

/**
 * @param earliest A hit belongs to the last click which is not later than this time after it, in ms
 */
std::vector<SoundDelayLearner::Hit> SoundDelayLearner::getHits(Part part, double earliest) const
{
	std::vector<Hit> hits;
	const std::vector<int>& beats = _beats[part];
	std::vector<int> times(_hits[part]);
	std::sort(times.begin(), times.end());
	for (int time : times)
	{
		const int beat = int(std::upper_bound(beats.begin(), beats.end(), time-earliest)-beats.begin())-1;
		if (beat>=0 && beat<BEAT_COUNT && (hits.empty() || hits.back().beat!=beat))
		{
			hits.push_back(Hit{beat, time-beats[beat], true});
		}
	}
	return hits;
}

/**
 * The fast clicks are near each other: their hits are searched around the average of the slow ones.
 */
std::vector<SoundDelayLearner::Hit> SoundDelayLearner::getHits(Part part) const
{
	double earliest = EARLIEST;
	if (part==PART_FAST && _beats[part].size()>1)
	{
		std::vector<Hit> slowHits = getHits(PART_SLOW, EARLIEST);
		const Stats slow = getStats(slowHits);
		if (slow.isFound())
		{
			const double interval = double(_beats[part].back()-_beats[part].front())/(_beats[part].size()-1);
			earliest = slow.average-interval/2;
		}
	}
	std::vector<Hit> hits = getHits(part, earliest);
	getStats(hits);
	return hits;
}

/**
 * The hits which are far from the median are not used.
 */
SoundDelayLearner::Stats SoundDelayLearner::getStats(std::vector<Hit>& rHits)
{
	Stats stats;
	stats.count = int(rHits.size());
	if (rHits.empty())
	{
		return stats;
	}
	std::vector<int> differences;
	for (const Hit& hit : rHits)
	{
		differences.push_back(hit.difference);
	}
	std::sort(differences.begin(), differences.end());
	const double median = (differences[(differences.size()-1)/2]+differences[differences.size()/2])/2.;

	double sum = 0;
	for (Hit& rHit : rHits)
	{
		rHit.bUsed = std::abs(rHit.difference-median)<=MAX_DISTANCE;
		if (rHit.bUsed)
		{
			++stats.usedCount;
			sum += rHit.difference;
		}
	}
	stats.average = sum/stats.usedCount; // The hits of the median are always used
	double squares = 0;
	for (const Hit& hit : rHits)
	{
		squares += hit.bUsed ? (hit.difference-stats.average)*(hit.difference-stats.average) : 0;
	}
	stats.deviation = std::sqrt(squares/stats.usedCount);
	return stats;
}

SoundDelayLearner::Result SoundDelayLearner::compute() const
{
	Result result;
	for (int part=0; part<PART_COUNT; ++part)
	{
		std::vector<Hit> hits = getHits(Part(part));
		result.parts[part] = getStats(hits);
	}
	const Stats& slow = result.parts[PART_SLOW];
	const Stats& fast = result.parts[PART_FAST];
	result.bFound = slow.isFound() && fast.isFound();
	if (result.bFound)
	{
		const int delay = int(std::lround((slow.average+fast.average)/2));
		result.delay = std::max(int(MIN_DELAY), std::min(delay, int(MAX_DELAY)));
		result.bLimited = result.delay!=delay;
		result.bTempo = std::abs(slow.average-fast.average)>MAX_TEMPO_DIFFERENCE;
	}
	return result;
}
