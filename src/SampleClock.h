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

#include <cmath>

/**
 * When the samples of a device will be heard. The system does not call at regular times and hides the size of its
 * buffers. But all the samples follow the first one at a regular speed: their count gives the time. The
 * difference with the clock only corrects the speed of the device and the interruptions of the sound.
 * Everything is in ns.
 */
class SampleClock
{
public:
	/// @param startDelay Between the first call and the first sound
	explicit SampleClock(double startDelay): _startDelay(startDelay) {}

	/**
	 * @param now When the device asks for samples
	 * @param writtenCount Samples given before, 0 for a new start
	 * @return When the next sample will be heard
	 */
	long long compute(double now, long long writtenCount, int rate)
	{
		const double SETTLE_BEGIN = 0.2e9;		// The first calls only fill the buffers
		const double SETTLE_END = 0.7e9;
		const double MAX_SHIFT = 50e6;			// The sound was interrupted, or the computer was in standby

		const double length = 1e9*double(writtenCount)/rate;
		if (writtenCount==0)
		{
			_startTime = now;
			_reference = 0;
			_referenceCount = 0;
			_shift = 0;
		}
		const double difference = now-_startTime-length;
		if (length>=SETTLE_BEGIN && length<SETTLE_END)
		{
			_reference += (difference-_reference)/(++_referenceCount);
		}
		else if (length>=SETTLE_END && _referenceCount>0)
		{
			const double error = difference-_reference-_shift;
			_shift += std::abs(error)>MAX_SHIFT ? error : 0.02*error;
		}
		return static_cast<long long>(_startTime+_startDelay+_shift+length);
	}

private:
	double	_startDelay;
	double	_startTime = 0;			///< First call
	double	_reference = 0;			///< Usual difference between the clock and the samples
	int		_referenceCount = 0;
	double	_shift = 0;
};
