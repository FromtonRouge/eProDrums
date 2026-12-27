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

#include <portmidi.h>

#include <chrono>

/**
 * PortMidi is shared by the engine and the clock of the metronome: the last one that uses it closes it.
 * Only used by the thread of the window.
 */
class PortMidiLibrary
{
public:
	static void acquire()
	{
		if (_count++==0)
		{
			Pm_Initialize(); // Also updates the list of the devices
		}
	}

	static void release()
	{
		if (--_count==0)
		{
			Pm_Terminate();
		}
	}

	/// To give to Pm_OpenInput(): the messages are dated when they arrive, not when they are read. In ms
	static PmTimestamp getTime(void*)
	{
		return static_cast<PmTimestamp>((now()-origin())/1000000);
	}

	/// @return Same time in nanoseconds (std::chrono::steady_clock)
	static long long toNanoseconds(PmTimestamp time)
	{
		return origin()+static_cast<long long>(time)*1000000;
	}

	static long long now()
	{
		return std::chrono::duration_cast<std::chrono::nanoseconds>(std::chrono::steady_clock::now().time_since_epoch()).count();
	}

private:
	static long long origin()
	{
		static const long long time = now();
		return time;
	}

	static inline int _count = 0;
};
