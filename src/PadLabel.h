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

#include <QtGui/QColor>
#include <QtWidgets/QLabel>

/**
 * Name of a pad in big letters on its color: the user sees from the drum kit where to play.
 */
class PadLabel : public QLabel
{
public:
	PadLabel(const QString& name, const QColor& color, QWidget* pParent): QLabel(name, pParent)
	{
		setObjectName("labelPad");
		setAlignment(Qt::AlignCenter);
		QFont bigFont = font();
		bigFont.setPointSizeF(bigFont.pointSizeF()*2);
		bigFont.setBold(true);
		setFont(bigFont);

		// Readable on the yellow as on the blue
		const bool bDarkText = qGray(color.rgb())>140;
		setStyleSheet(QString("QLabel {background-color: %1; color: %2; border-radius: 6px; padding: 6px;}").arg(color.name(), bDarkText ? "black" : "white"));
	}
};
