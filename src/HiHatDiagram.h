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

#include <QtCore/QString>

class QImage;

/**
 * Small diagrams displayed in the tooltips of the hi-hat settings: position of the pedal over time and
 * the resulting state of the hi-hat. The values are examples, they are not the ones of the slot.
 */
class HiHatDiagram
{
public:
	enum Type
	{
		ZONES,
		POSITION,
		SPEED,
		ACCELERATION,
		HALF_OPEN,
		ACCENT,
		TYPE_COUNT
	};

	/**
	 * @return A rich text tooltip: the text, then the diagram
	 */
	static QString createToolTip(Type type, const QString& szText);

	static QImage createImage(Type type, qreal scale);
};
