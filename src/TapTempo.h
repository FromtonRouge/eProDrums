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

/**
 * Tempo of several taps on the beat: the average of all the taps since the first one.
 */
class TapTempo
{
public:
	TapTempo(): _pause(2), _count(0), _first(0), _last(0) {}

	/// @param pause After this time without any tap, the next one is the first one of a new tempo. In seconds
	void setPause(double pause) {_pause = pause;}
	double getPause() const {return _pause;}

	/// @param time In seconds
	void tap(double time)
	{
		if (_count>0 && time-_last>_pause)
		{
			reset();
		}
		if (_count==0)
		{
			_first = time;
		}
		_last = time;
		++_count;
	}

	void reset() {_count = 0;}

	/// @return Number of taps
	int getCount() const {return _count;}

	/// @return Time of the last tap, in seconds
	double getLast() const {return _last;}

	/// @return Beats per minute, 0 if there are not enough taps
	double getAverage() const {return _count>1 && _last>_first ? 60*(_count-1)/(_last-_first) : 0;}

private:
	double	_pause;
	int		_count;
	double	_first;
	double	_last;
};
