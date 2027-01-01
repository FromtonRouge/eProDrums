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

#include "DrumSound.h"
#include "Trigger.h"

#include <QtCore/QMap>

#include <array>

/**
 * Notes of the drum kit for a plugin: the same ones, or the ones that the plugin knows.
 */
class KitNotes
{
public:
	enum Mode
	{
		SAME,
		GENERAL_MIDI,
		CUSTOM,
		MODE_COUNT
	};

	KitNotes();

	/// @param custom Note of the drum kit -> note sent, only used with CUSTOM. The other notes are the same ones
	void set(Mode mode, const Trigger::List& triggers, const QMap<int, int>& custom);

	/// Every message in the right order: the pedal says if the hi-hat is open. @return The new note
	int convert(int status, int data1, int data2);

	/// @param bOpen Only for the hi-hat. @return -1 if it is not known
	static int getGeneralMidi(const Trigger& trigger, int zone, bool bOpen);

private:
	std::array<int, 128>	_closed;	///< Hi-hat closed, and all the other notes
	std::array<int, 128>	_open;
	std::array<int, 128>	_playing;	///< Last note sent for each note: its end must be the same one
	bool					_bOpen;
};
