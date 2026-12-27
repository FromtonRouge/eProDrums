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
#include "DoubleHitLearner.h"
#include "HitFilter.h"

#include <algorithm>
#include <cstdlib>

namespace
{
	const int NOTE(1);
	const int ROLL_START(500);			// ms, a hit played before the roll is not a part of it

	// A second hit that arrives late and strong is played by the user
	const int PLAYED_TIME(100);			// ms
	const int PLAYED_LEVEL(60);			// %

	// The next false hits can be a bit later and stronger than the ones of the learning
	const int TIME_MARGIN(5);			// ms
	const double VELOCITY_MARGIN(1.25);

	// Tested settings
	const int MAX_MASK_TIME(60);
	const int MAX_WINDOW(500);
	const int WINDOW_STEP(25);
	const int STEP(5);

	int getLevel(int first, int velocity)
	{
		return 100*velocity/std::max(1, first);
	}

	HitFilter createFilter(int maskTime, int window, int level)
	{
		Trigger trigger;
		trigger.inputNotes.insert(DrumNote(NOTE));
		trigger.maskTime = maskTime;
		trigger.retrigWindow = window;
		trigger.retrigLevel = level;
		HitFilter filter;
		filter.setTriggers(Trigger::List(1, trigger));
		return filter;
	}

	bool isIgnored(HitFilter& rFilter, int time, int velocity)
	{
		return rFilter.onNoteOn(0, NOTE, velocity, time).result!=HitFilter::KEPT;
	}
}

DoubleHitLearner::DoubleHitLearner(bool bDoubles):
	_bDoubles(bDoubles),
	_playedTwiceCount(0)
{
}

void DoubleHitLearner::addSingleHit(int time, int velocity)
{
	if (!_group.empty() && time-_group.back().time>MAX_FALSE_TIME)
	{
		endGroup();
	}
	_group.push_back(Hit{time, velocity});
}

void DoubleHitLearner::endGroup()
{
	if (_group.empty())
	{
		return;
	}

	const Hit first = _group.front();
	const bool bPlayedTwice = std::any_of(_group.begin()+1, _group.end(), [&](const Hit& hit)
	{
		return hit.time-first.time>=PLAYED_TIME && getLevel(first.velocity, hit.velocity)>=PLAYED_LEVEL;
	});
	if (bPlayedTwice)
	{
		++_playedTwiceCount;
	}
	else
	{
		_groups.push_back(_group);
	}
	_group.clear();
}

void DoubleHitLearner::addRollHit(int time, int velocity)
{
	if (!_bDoubles && !_roll.empty() && time-_roll.back().time>ROLL_START && _roll.size()<8)
	{
		_roll.clear();
	}
	_roll.push_back(Hit{time, velocity});
}

int DoubleHitLearner::getFalseCount() const
{
	int count = 0;
	for (const Hits& group : _groups)
	{
		count += int(group.size())-1;
	}
	return count;
}

bool DoubleHitLearner::isLikeFalseHit(int interval, int level) const
{
	for (const Hits& group : _groups)
	{
		for (size_t i=1; i<group.size(); ++i)
		{
			if (std::abs(group[i].time-group[0].time-interval)<=12 && level<=getLevel(group[0].velocity, group[i].velocity)*3/2+5)
			{
				return true;
			}
		}
	}
	return false;
}

void DoubleHitLearner::countRoll(HitFilter& rFilter, Result& rResult) const
{
	rResult.rollIgnoredCount = 0;
	rResult.rollLostCount = 0;
	int regularCount = 0;			// Like the false hits, but exactly between two kept hits
	int lastKept = -1;
	std::vector<int> ignoredTimes;	// Since the last kept hit
	for (const Hit& hit : _roll)
	{
		const HitFilter::Hit filtered = rFilter.onNoteOn(0, NOTE, hit.velocity, hit.time);
		if (filtered.result==HitFilter::KEPT)
		{
			if (ignoredTimes.size()==1)
			{
				const double position = double(ignoredTimes[0]-lastKept)/std::max(1, hit.time-lastKept);
				regularCount += position>=0.42 && position<=0.58;
			}
			ignoredTimes.clear();
			lastKept = hit.time;
		}
		else
		{
			++rResult.rollIgnoredCount;
			if (isLikeFalseHit(filtered.interval, filtered.level))
			{
				ignoredTimes.push_back(hit.time);
			}
			else
			{
				++rResult.rollLostCount;
			}
		}
	}

	if (regularCount>=3 && 2*regularCount>rResult.rollIgnoredCount)
	{
		rResult.rollLostCount += regularCount;
	}
}

/**
 * Tries all the settings with the filter of the engine.
 */
DoubleHitLearner::Result DoubleHitLearner::compute() const
{
	Result result;
	result.hitCount = int(_groups.size());
	result.falseCount = getFalseCount();
	result.rollCount = int(_roll.size());
	result.bFound = result.falseCount>0;
	if (!result.bFound)
	{
		return result;
	}

	const auto test = [this](int maskTime, int window, int level, Result& rResult)
	{
		rResult.maskTime = maskTime;
		rResult.retrigWindow = window;
		rResult.retrigLevel = level;
		rResult.removedCount = 0;
		int marginCount = 0;
		HitFilter filter = createFilter(maskTime, window, level);
		for (const Hits& group : _groups)
		{
			for (const bool bMargin : {false, true})
			{
				filter.reset();
				isIgnored(filter, group[0].time, group[0].velocity);
				for (size_t i=1; i<group.size(); ++i)
				{
					const bool bIgnored = bMargin
						? isIgnored(filter, group[i].time+TIME_MARGIN, std::min(127, int(group[i].velocity*VELOCITY_MARGIN)+1))
						: isIgnored(filter, group[i].time, group[i].velocity);
					(bMargin ? marginCount : rResult.removedCount) += bIgnored;
				}
			}
		}

		filter.reset();
		countRoll(filter, rResult);
		return (rResult.falseCount-rResult.removedCount) + 0.5*(rResult.falseCount-marginCount) + rResult.rollLostCount;
	};

	// The lightest correction has the smallest zone of ignored hits
	double bestErrors = 0;
	double bestArea = 0;
	Result best = result;
	bool bFirst = true;
	const auto tryBest = [&](int maskTime, int window, int level)
	{
		Result candidate = result;
		const double errors = test(maskTime, window, level, candidate);
		const double area = maskTime + window*level/200.;
		if (bFirst || errors<bestErrors || (errors==bestErrors && area<bestArea))
		{
			bFirst = false;
			bestErrors = errors;
			bestArea = area;
			best = candidate;
		}
	};
	for (int maskTime=0; maskTime<=MAX_MASK_TIME; maskTime+=STEP)
	{
		tryBest(maskTime, result.retrigWindow, 0);
		for (int level=STEP; level<=100; level+=STEP)
		{
			for (int window=WINDOW_STEP; window<=MAX_WINDOW; window+=WINDOW_STEP)
			{
				tryBest(maskTime, window, level);
			}
		}
	}
	return best;
}
