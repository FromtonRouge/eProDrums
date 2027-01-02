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
#include <vector>

/**
 * Replaces the midi devices: the tests write the input and read the output.
 */
namespace FakePortMidi
{
	struct Message
	{
		int time;
		int status;
		int data1;
		int data2;
	};

	extern std::deque<Message> input;	///< Read by the engine at the next processMidi(). The time is the one since the message has arrived, in ms
	extern std::deque<Message> clockInput;	///< Other device, named "clock"
	extern int openedCount;				///< Streams
	extern std::vector<Message> output;	///< Everything sent by the engine
	extern int now;						///< Time given to the output messages

	/// "in" and "out" by default
	void setDeviceNames(const char* inputName, const char* outputName);
}
