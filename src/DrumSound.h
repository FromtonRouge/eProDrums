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

#include "Trigger.h"

#include <QtCore/QString>

/**
 * What a hit sounds like, when the pad is not enough to tell it: a rimshot is on the pad of the snare, a China cymbal on the one of a crash. The games do not know
 * these sounds: only the scores and the exercises use them. They come from the element of the trigger and from the zone of its note.
 */
struct DrumSound
{
	enum Type
	{
		NORMAL=0,		///< Head of the snare, bow of the ride, crash...
		RIMSHOT,
		CROSS_STICK,
		BELL,
		SPLASH,
		CHINA,
		WRITTEN_COUNT,	///< A score only has the previous ones
		RIM=WRITTEN_COUNT,
		EDGE
	};

	static Type get(Trigger::Element element, DrumNote::HitZone zone);

	/**
	 * @return One bit for each sound (1<<Type) that no note of the triggers has
	 */
	static int getMissing(const Trigger::List& triggers);

	/// @param padType For the normal sound: Head, Bow or Crash
	static QString getName(Type type, int padType);

	/// @return Where the hit was: "on the bow", "as a rimshot"...
	static QString getPlaceText(Type type, int padType);

	/// For the tools of the agents, in the same words as getName()
	static QString getKey(Type type, int padType) {return getName(type, padType).toLower();}

	/// @return Sentence for the user: this sound is written in the score but the triggers do not have it
	static QString getMissingText(Type type);
};
