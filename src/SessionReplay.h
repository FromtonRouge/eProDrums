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

#include "MidiSession.h"
#include "Slot.h"
#include "TimingStats.h"

#include <QtCore/QPoint>

#include <vector>

class DrumKitMidiMap;

/**
 * What a session gives with some settings: nothing is sent to the game and nothing changes in the application.
 */
struct SessionReplay
{
	struct Hit
	{
		int time;			///< In ms
		int note;			///< Received from the drum kit
		int velocity;
		int padType;		///< Pad which was hit, Pad::UNKNOWN if the note is not in the drum kit
		int sentPadType;	///< Pad sent to the game
		int ignoreReason;	///< See MidiMessage::IgnoreReason
		int hiHatState;		///< See MidiMessage
		int hiHatReason;
		int pedal;			///< Position of the hi-hat pedal, 0 closed, 127 open, -1 if it is not known
	};
	typedef std::vector<Hit> List;

	struct Settings
	{
		int buffer;
		int metronomeDelay;
		int songOffset;
	};

	List				hits;	///< Sorted by time
	std::vector<QPoint>	pedal;	///< x: time, y: position
	TimingStats			timing;

	/// Real engine with a copy of the slot
	static SessionReplay create(const MidiSession::List& messages, DrumKitMidiMap& rKit, const Slot& slot, const Settings& settings);

	/// @return true if the game receives the same thing
	static bool isSame(const Hit& a, const Hit& b);
};
