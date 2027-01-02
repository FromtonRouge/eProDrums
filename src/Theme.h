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

class QStyle;

/**
 * Light or dark theme of the application. The graphs are always dark: the colors of the pads are more readable.
 */
namespace Theme
{
	enum Type
	{
		SYSTEM,
		LIGHT,
		DARK,
		TYPE_COUNT
	};

	/// Theme saved in the settings of the user
	Type getSelected();

	/// Save and apply the theme
	void select(Type type);

	/// Can be called at any time, the opened windows are updated
	void apply(Type type);

	QString getName(Type type);

	/// Of the application. Not QStyle::name(): it is empty when a style has our changes
	QString getStyleName();

	/// Fusion, used by the dark theme of Windows 10, with checked buttons which are easy to see
	QStyle* createFusionStyle();
}
