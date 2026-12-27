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

#include "Slot.h"

#include <QtCore/QString>

/**
 * Slots already set for a game. The settings which depend on the pedal (positions, speeds) are average values.
 */
namespace SlotTemplate
{
	enum Type
	{
		EMPTY,			///< Everything is disabled
		ROCK_BAND,
		YARG_ELITE,
		TYPE_COUNT
	};

	QString getName(Type type);
	QString getDescription(Type type);

	/**
	 * @param rSlot New slot, it must have all the pads
	 */
	void apply(Type type, Slot& rSlot);
}
