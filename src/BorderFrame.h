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
#include <QtGui/QPainter>
#include <QtGui/QPainterPath>
#include <QtWidgets/QFrame>

/**
 * Frame with a thin rounded border, and a colored edge on the left if asked.
 * It is painted here: with a style sheet, what is in the frame keeps the colors of the theme in which it was created.
 */
class BorderFrame : public QFrame
{
public:
	/// Width of the colored edge, to add to the left margin of the layout
	enum {EDGE_WIDTH = 4};

	/// @param edge Color of the left edge, invalid for none
	/// @param border Color of the border, invalid for the one of the theme
	BorderFrame(QWidget* pParent, const QColor& edge=QColor(), const QColor& border=QColor()):QFrame(pParent), _edge(edge), _border(border) {}

protected:
	void paintEvent(QPaintEvent*) override
	{
		const double RADIUS = 4;
		QPainter painter(this);
		painter.setRenderHint(QPainter::Antialiasing);
		const QRectF frame = QRectF(rect()).adjusted(0.5, 0.5, -0.5, -0.5);
		if (_edge.isValid())
		{
			QPainterPath path;
			path.addRoundedRect(frame, RADIUS, RADIUS);
			painter.save();
			painter.setClipPath(path);
			painter.fillRect(QRectF(0, 0, EDGE_WIDTH, height()), _edge);
			painter.restore();
		}
		painter.setPen(QPen(_border.isValid() ? _border : palette().color(QPalette::Mid), 1));
		painter.setBrush(Qt::NoBrush);
		painter.drawRoundedRect(frame, RADIUS, RADIUS);
	}

private:
	QColor _edge;
	QColor _border;
};
