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

#include "ExercisePlayer.h"
#include "SlotParameter.h"

#include <functional>
#include <vector>

/**
 * Some settings to change in a slot, applied only if the user agrees.
 */
struct SettingsProposal
{
	struct Change
	{
		QString		key;	///< See SlotParameter
		QString		label;
		QJsonValue	before;
		QJsonValue	after;
	};

	SettingsProposal(): count(0), rightBefore(0), rightAfter(0) {}

	Slot::Ptr			pSlot;
	std::vector<Change>	changes;
	int					count;			///< Notes of the last exercise, 0 if it is not played
	int					rightBefore;
	int					rightAfter;

	/**
	 * @param values Settings by key
	 * @param[out] rError Empty if all the values are right
	 * @return Only the settings which are different in this slot
	 */
	static SettingsProposal create(const Slot::Ptr& pSlot, const QJsonObject& values, QString& rError);

	/// @return The changes for the user, one line each, in rich text
	QStringList getLines() const;

	/// Rich text for the user: changes and result with the exercise
	QString getText() const;

	/// @return A copy of the slot with the changes
	Slot::Ptr createSlot() const;

	/// Plays the exercise again with the settings before and after the changes
	void compare(const ExerciseTake& take, DrumKitMidiMap& rKit, int buffer);

	/**
	 * Searches the hi-hat settings which give the most right notes. The detections are not enabled or disabled.
	 * @return Without changes if nothing is better
	 */
	static SettingsProposal findHiHat(const ExerciseTake& take, DrumKitMidiMap& rKit, const Slot::Ptr& pSlot, int buffer);

	/**
	 * The same search with any way to count the right notes, for example in several exercises.
	 * @param getRight Right notes with a slot
	 */
	static SettingsProposal findHiHat(const Slot::Ptr& pSlot, const std::function<int(const Slot&)>& getRight);
};
