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

#include "TimeIndex.h"

#include <algorithm>

TimeIndex::TimeIndex(): _maxDelay(0)
{
}

void TimeIndex::add(double time)
{
	const double lastTime = _lastTimes.empty() ? time : std::max(time, _lastTimes.back());
	_maxDelay = std::max(_maxDelay, lastTime-time);
	_lastTimes.push_back(lastTime);
}

void TimeIndex::clear()
{
	_lastTimes.clear();
	_maxDelay = 0;
}

TimeIndex::Range TimeIndex::getRange(double begin, double end) const
{
	const int count = int(_lastTimes.size());

	// All the previous points are before the begin
	const int first = int(std::lower_bound(_lastTimes.begin(), _lastTimes.end(), begin)-_lastTimes.begin());

	// This point and all the next ones are after the end
	const int last = int(std::upper_bound(_lastTimes.begin(), _lastTimes.end(), end+_maxDelay)-_lastTimes.begin());

	return Range{std::max(0, first-1), std::min(count-1, last)};
}
