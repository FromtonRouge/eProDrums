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
#include "MinimumVelocityLearner.h"
#include "HitFilter.h"

#include <algorithm>
#include <cstdlib>

namespace
{
	const int NOTE(1);
	const int CLICK_TOLERANCE(180); // ms, with the delay of the sound
}

MinimumVelocityLearner::MinimumVelocityLearner(const Trigger& trigger): _trigger(trigger)
{
	_trigger.minimumVelocity = 0;
	_trigger.inputNotes = DrumNotes();
	_trigger.inputNotes.insert(DrumNote(NOTE));
}

void MinimumVelocityLearner::addHit(int time, int velocity)
{
	if (_groups.empty() || time-_groups.back().back().time>=GROUP_TIME)
	{
		_groups.push_back(std::vector<Hit>());
	}
	_groups.back().push_back(Hit{time, velocity});
}

bool MinimumVelocityLearner::isOnClick(int time) const
{
	return _clicks.empty() || std::any_of(_clicks.begin(), _clicks.end(), [time](int click) {return std::abs(time-click)<=CLICK_TOLERANCE;});
}

std::vector<MinimumVelocityLearner::Group> MinimumVelocityLearner::getGroups() const
{
	std::vector<Group> groups;
	for (const std::vector<Hit>& hits : _groups)
	{
		const std::vector<Hit>::const_iterator itReal = std::max_element(hits.begin(), hits.end(), [](const Hit& a, const Hit& b) {return a.velocity<b.velocity;});
		Group group;
		group.real = isOnClick(itReal->time) ? int(itReal-hits.begin()) : -1;

		// After the real hit, the other corrections of the trigger already remove some of them
		HitFilter filter;
		filter.setTriggers(Trigger::List(1, _trigger));
		for (size_t i=0; i<hits.size(); ++i)
		{
			if (group.real<0 || int(i)<group.real || filter.onNoteOn(0, NOTE, hits[i].velocity, hits[i].time).result==HitFilter::KEPT)
			{
				group.hits.push_back(hits[i]);
			}
		}
		groups.push_back(group);
	}
	return groups;
}

int MinimumVelocityLearner::getHitCount() const
{
	const std::vector<Group>& groups = getGroups();
	return int(std::count_if(groups.begin(), groups.end(), [](const Group& group) {return group.real>=0;}));
}

/**
 * The smallest limit over the false hits, with a margin: the user can play softer in a song.
 */
MinimumVelocityLearner::Result MinimumVelocityLearner::compute() const
{
	Result result;
	std::vector<int> falseVelocities;
	for (const Group& group : getGroups())
	{
		for (size_t i=0; i<group.hits.size(); ++i)
		{
			const int velocity = group.hits[i].velocity;
			if (int(i)==group.real)
			{
				result.softest = result.hitCount==0 ? velocity : std::min(result.softest, velocity);
				++result.hitCount;
			}
			else
			{
				falseVelocities.push_back(velocity);
			}
		}
	}
	for (const Hit& hit : _falseHits)
	{
		falseVelocities.push_back(hit.velocity);
	}
	if (result.hitCount==0 || falseVelocities.empty())
	{
		return result;
	}

	result.falseCount = int(falseVelocities.size());
	result.strongestFalse = *std::max_element(falseVelocities.begin(), falseVelocities.end());
	if (result.strongestFalse<result.softest)
	{
		const int halfway = result.strongestFalse+(result.softest-result.strongestFalse+1)/2;
		result.minimumVelocity = std::min(halfway, result.strongestFalse*3/2+5);
	}
	else
	{
		result.minimumVelocity = result.softest-std::max(1, result.softest/10); // Never a real hit
	}
	result.removedCount = int(std::count_if(falseVelocities.begin(), falseVelocities.end(), [&result](int velocity) {return velocity<result.minimumVelocity;}));
	result.bFound = result.removedCount>0;
	return result;
}
