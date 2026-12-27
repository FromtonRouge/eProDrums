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

#include <deque>

/**
 * Follows the midi clock of another device: 24 messages per quarter note, and the start and stop messages.
 * The messages arrive a bit early or late, so the times are computed from several ones.
 * All the times are in nanoseconds (std::chrono::steady_clock).
 */
class MidiClock
{
public:
	enum Status
	{
		SONG_POSITION	= 0xF2,
		TICK			= 0xF8,
		START			= 0xFA,
		CONTINUE		= 0xFB,
		STOP			= 0xFC
	};

	static const int TICKS_PER_QUARTER = 24;

	static bool isClockMessage(int status) {return status==SONG_POSITION || status==TICK || status==START || status==CONTINUE || status==STOP;}

public:
	MidiClock();

	void process(int status, int data1, int data2, long long time);

	bool isRunning() const {return _bRunning;}

	/// @return false if the device is stopped or unplugged
	bool isReceiving(long long now) const;

	/// @return Quarter notes per minute, 0 if it is not known
	double getTempo() const;

	/**
	 * @param position In ticks since the beginning of the song, it can be in the future
	 * @return false if it is not known
	 */
	bool getTime(double position, long long& rTime) const;

	/// Changes at each start, and when the position in the song changes
	int getStartCount() const {return _startCount;}
	int getStartPosition() const {return _startPosition;}

private:
	void begin();
	void addTick(double time);
	void computeSpeed();

private:
	std::deque<double>	_ticks;			///< Times of the last ones, without interruption
	double				_length;		///< Time between two ticks, 0 if it is not known
	double				_previousLength;///< Before the last start: used until there are enough ticks
	double				_lastTime;		///< Corrected time of the last tick
	double				_receptionTime;	///< Last tick, -1 if there is none
	int					_errorCount;	///< Successive ticks far from their expected time, > 0 if they are late
	bool				_bRunning;
	bool				_bWaitingTick;	///< The next tick is the first one after a start
	int					_nextPosition;
	int					_startPosition;
	int					_startCount;
};
