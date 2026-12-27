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

#include <random>

/**
 * Measures of the metronome played without any sound, to practice the timing.
 */
struct MeasureMuting
{
	enum Mode
	{
		NEVER,
		REGULAR,	///< Always the same count of measures
		RANDOM
	};

	static const int MAX_MEASURES = 32;
	static const int MIN_PERCENT = 5;
	static const int MAX_PERCENT = 90;

	/// In a row with the random mode, otherwise the exercise would be too long without any reference
	static const int MAX_RANDOM_MEASURES = 4;

	MeasureMuting(): mode(NEVER), playedCount(2), mutedCount(2), percent(30) {}

	bool operator==(const MeasureMuting& other) const
	{
		return mode==other.mode && playedCount==other.playedCount && mutedCount==other.mutedCount && percent==other.percent;
	}

	int mode;
	int playedCount;	///< Regular mode
	int mutedCount;
	int percent;		///< Random mode: probability of a silent measure
};

/**
 * Chooses the silent measures, the first one is always played.
 */
class MeasureMuter
{
public:
	MeasureMuter();

	/// The current measure becomes the first one if something changes
	void setMuting(const MeasureMuting& muting);

	/// The next measure is the first one
	void restart() {_bFirst = true;}

	/// @param measure Index of the current measure: the result is always the same until the next one
	bool isMuted(long long measure);

private:
	MeasureMuting		_muting;
	std::minstd_rand	_random;
	bool				_bFirst;
	bool				_bMuted;	///< Current measure
	long long			_first;
	long long			_current;
	int					_mutedCount;///< In a row
};
