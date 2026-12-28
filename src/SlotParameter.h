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

#include "AnyProperty.h"
#include "Slot.h"

#include <QtCore/QJsonValue>
#include <QtCore/QString>

#include <vector>

/**
 * A setting of a slot with a name that never changes: an exercise can try other values, and an assistant can propose them.
 */
struct SlotParameter
{
	enum Type
	{
		SWITCH,
		NUMBER,
		PAD,		///< See Pad::DICT_NAMES
		CURVE		///< Lines, two points for each one: [[x1, y1], [x2, y2], ...]
	};

	typedef std::vector<SlotParameter> List;

	QString				key;	///< For example "hihat.position.threshold"
	QString				label;	///< Same words as in Pad Settings
	QString				help;
	AnyProperty::Ptr	pProperty;
	Type				type;
	int					minimum;
	int					maximum;

	QJsonValue getValue() const;

	/// @return For the user
	QString getText(const QJsonValue& value) const;

	/**
	 * @param[out] rResult Can be given to the property
	 * @return Error message, empty if the value is right
	 */
	QString convert(const QJsonValue& value, AnyProperty::Value& rResult) const;

	/// All the settings of the slot. The properties are the ones of the slot
	static List getAll(const Slot& slot);

	/// @return nullptr if this key does not exist
	static const SlotParameter* find(const List& parameters, const QString& key);
};
