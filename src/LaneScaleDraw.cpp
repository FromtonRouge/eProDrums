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

#include "LaneScaleDraw.h"

#include <qwt_interval.h>
#include <qwt_scale_map.h>

#include <QtGui/QFontMetrics>
#include <QtGui/QPainter>
#include <QtGui/QPalette>

#include <algorithm>

namespace
{
	const int SQUARE(10);
	const int SPACING(6);
	const double HEADER(20);
}

LaneScaleDraw::LaneScaleDraw(const Labels& labels, int selected):_labels(labels),
	_selected(selected)
{
}

QwtInterval LaneScaleDraw::getZone(const QwtScaleMap& yMap, int lane, int count)
{
	const double top = std::min(yMap.p1(), yMap.p2());
	const double height = std::abs(yMap.p1()-yMap.p2());
	const double header = std::min(HEADER, height/4);
	if (lane<0)
	{
		return QwtInterval(top, top+header);
	}
	const double laneHeight = (height-header)/count;
	return QwtInterval(top+header+lane*laneHeight, top+header+(lane+1)*laneHeight);
}

double LaneScaleDraw::extent(const QFont& font) const
{
	const QFontMetrics metrics(font);
	int width = 0;
	for (const Label& label : _labels)
	{
		width = std::max(width, metrics.horizontalAdvance(label.name));
	}
	return width+SQUARE+3*SPACING;
}

void LaneScaleDraw::draw(QPainter* pPainter, const QPalette& palette) const
{
	pPainter->save();
	pPainter->setRenderHint(QPainter::Antialiasing);
	const double left = pos().x()-extent(pPainter->font());
	for (int i=0; i<int(_labels.size()); ++i)
	{
		const QwtInterval zone = getZone(scaleMap(), i, int(_labels.size()));
		const double center = (zone.minValue()+zone.maxValue())/2;
		if (i==_selected)
		{
			QColor color = palette.color(QPalette::Highlight);
			color.setAlpha(80);
			pPainter->fillRect(QRectF(left, zone.minValue(), pos().x()-left, zone.width()), color);
		}
		pPainter->setPen(QPen(QColor(128, 128, 128), 1));
		pPainter->setBrush(_labels[i].color);
		pPainter->drawRoundedRect(QRectF(left+SPACING, center-SQUARE/2., SQUARE, SQUARE), 2, 2);

		pPainter->setPen(palette.color(QPalette::Text));
		const QRectF rect(left+2*SPACING+SQUARE, center-20, pos().x()-left, 40);
		pPainter->drawText(rect, Qt::AlignLeft|Qt::AlignVCenter, _labels[i].name);
	}
	pPainter->restore();
}
