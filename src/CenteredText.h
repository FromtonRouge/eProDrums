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
#include <QtGui/QFontMetricsF>
#include <QtGui/QPainter>

/**
 * Qt centers the line of a text, with the empty place that the font keeps above the letters: the text looks too low in a button or in a frame.
 * Here the letters are centered.
 */
namespace CenteredText
{
	/// @return Baseline of a text whose capitals are centered on y. The small letters and the ones with a tail do not move the text
	inline double getBaseline(const QFontMetricsF& metrics, double y) {return y+metrics.capHeight()/2;}

	/// The text begins at x
	inline void draw(QPainter& rPainter, double x, double y, const QString& text)
	{
		rPainter.drawText(QPointF(x, getBaseline(QFontMetricsF(rPainter.font(), rPainter.device()), y)), text);
	}

	/// In the middle of the rectangle, from what is really drawn on each side
	inline void draw(QPainter& rPainter, const QRectF& rect, const QString& text)
	{
		const QFontMetricsF metrics(rPainter.font(), rPainter.device());
		const QRectF& bounds = metrics.tightBoundingRect(text);
		rPainter.drawText(QPointF(rect.center().x()-bounds.center().x(), getBaseline(metrics, rect.center().y())), text);
	}
}
