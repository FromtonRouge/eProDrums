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

#include "IntervalLayer.h"
#include "EProPlotIntervalData.h"

#include <qwt_scale_map.h>

namespace
{
	const int PEN_MARGIN = 5; // Pixels
}

void IntervalLayer::drawSeries(QPainter* pPainter, const QwtScaleMap& xMap, const QwtScaleMap& yMap, const QRectF& canvasRect, int, int) const
{
	const EProPlotIntervalData* pData = static_cast<const EProPlotIntervalData*>(data());
	const TimeIndex::Range range = pData->getRange(xMap.invTransform(canvasRect.left()-PEN_MARGIN), xMap.invTransform(canvasRect.right()+PEN_MARGIN));
	if (!range.isEmpty())
	{
		QwtPlotIntervalCurve::drawSeries(pPainter, xMap, yMap, canvasRect, range.from, range.to);
	}
}

void MaskLayer::drawSeries(QPainter* pPainter, const QwtScaleMap& xMap, const QwtScaleMap& yMap, const QRectF& canvasRect, int, int) const
{
	const double begin = xMap.invTransform(canvasRect.left()-PEN_MARGIN);
	const double end = xMap.invTransform(canvasRect.right()+PEN_MARGIN);
	int from = 0;
	int to = int(dataSize())-1;
	while (from<=to && sample(from).interval.maxValue()<begin)
	{
		++from;
	}
	while (from<=to && sample(to).interval.minValue()>end)
	{
		--to;
	}
	if (from<=to)
	{
		QwtPlotHistogram::drawSeries(pPainter, xMap, yMap, canvasRect, from, to);
	}
}
