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
#include "FlamLearner.h"
#include "Pad.h"

#include <algorithm>
#include <cmath>

namespace
{
	const int MIN_TIME(20);				// ms, shortest limit
	const int MAX_ROLL(250);			// ms, see "Cancel in a roll"
	const int MIN_FACTOR(10);			// In 1/20: 0.5
	const int MAX_FACTOR(30);			// 1.5, a higher value would refuse the soft flams of a song
	const int DEFAULT_FACTOR(20);		// 1

	QPolygonF createCurve(int time, int factor)
	{
		return QPolygonF({QPointF(0, factor/20.), QPointF(time, factor/20.)});
	}
}

FlamLearner::FlamLearner():
	_singleCount(0),
	_multipleCount(0)
{
}

void FlamLearner::addFlamHit(int time, int velocity)
{
	if (!_group.empty() && time-_group.back().time>MAX_FLAM_TIME)
	{
		endGroup();
	}
	_group.push_back(Hit{time, velocity});
}

void FlamLearner::endGroup()
{
	if (_group.size()==2)
	{
		_flams.push_back(Flam{_group[1].time-_group[0].time, _group[0].velocity, _group[1].velocity});
	}
	else if (!_group.empty())
	{
		++(_group.size()==1 ? _singleCount : _multipleCount);
	}
	_group.clear();
}

int FlamLearner::countRecognized(const QPolygonF& curve) const
{
	return int(std::count_if(_flams.begin(), _flams.end(), [&](const Flam& flam) {return Pad::isFlam(curve, flam.time, flam.first, flam.second);}));
}

int FlamLearner::countConverted(const QPolygonF& curve, int roll) const
{
	int count = 0;
	bool bConverted = false; // The previous hit
	for (size_t i=1; i<_roll.size(); ++i)
	{
		const bool bCancelled = i>=2 && roll!=0 && _roll[i-1].time-_roll[i-2].time<=roll;
		bConverted = !bConverted && !bCancelled && Pad::isFlam(curve, _roll[i].time-_roll[i-1].time, _roll[i-1].velocity, _roll[i].velocity);
		count += bConverted ? 1 : 0;
	}
	return count;
}

FlamLearner::Result FlamLearner::compute(int currentRoll) const
{
	Result result;
	result.roll = currentRoll;
	result.flamCount = int(_flams.size());
	result.rollCount = int(_roll.size());
	if (_flams.empty())
	{
		return result;
	}

	// One missed flam in ten must not change the result
	const size_t ignored = _flams.size()/10;
	std::vector<int> times;
	std::vector<double> factors;
	for (const Flam& flam : _flams)
	{
		times.push_back(flam.time);
		if (flam.second<127) // The maximum is always accepted, the real strength is not known
		{
			factors.push_back(double(flam.second)/flam.first);
		}
	}
	std::sort(times.begin(), times.end());
	std::sort(factors.begin(), factors.end());
	const int longest = times[times.size()-1-ignored];

	std::vector<int> intervals; // Of the roll
	for (size_t i=1; i<_roll.size(); ++i)
	{
		const int interval = _roll[i].time-_roll[i-1].time;
		if (interval<=MAX_ROLL)
		{
			intervals.push_back(interval);
		}
	}
	std::sort(intervals.begin(), intervals.end());

	// A margin, but not up to the hits of the roll
	int time = int(std::ceil(longest*1.15))+5;
	if (!intervals.empty())
	{
		const int shortest = intervals[intervals.size()/10];
		if (shortest>longest)
		{
			time = std::min(time, (longest+shortest)/2);
		}
	}
	time = std::max(MIN_TIME, std::min(int(MAX_FLAM_TIME), time));

	// Strength of the second hit: tolerant by default, more strict only if it is useful for the roll
	const auto toFactor = [](double ratio) {return std::max(MIN_FACTOR, std::min(MAX_FACTOR, int(std::floor(ratio*0.9*20))));};
	int lowest = DEFAULT_FACTOR;
	int highest = DEFAULT_FACTOR;
	if (!factors.empty())
	{
		lowest = std::min(DEFAULT_FACTOR, toFactor(factors.front()));
		highest = std::max(lowest, toFactor(factors[std::min(ignored, factors.size()-1)]));
	}

	std::vector<int> rolls(1, currentRoll);
	if (!intervals.empty())
	{
		const int slowest = intervals[intervals.size()-1-intervals.size()/10];
		const int needed = std::min(MAX_ROLL, int(std::ceil(slowest*1.15))+5);
		if (needed>currentRoll)
		{
			rolls.push_back(needed);
		}
	}

	bool bFirst = true;
	for (int factor=lowest; factor<=highest; ++factor)
	{
		for (int roll : rolls)
		{
			const QPolygonF& curve = createCurve(time, factor);
			const int converted = countConverted(curve, roll);
			if (bFirst || converted<result.convertedCount)
			{
				bFirst = false;
				result.curve = curve;
				result.roll = roll;
				result.convertedCount = converted;
			}
		}
	}
	result.recognizedCount = countRecognized(result.curve);
	return result;
}
