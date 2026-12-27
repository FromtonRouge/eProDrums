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

#include <qwt_plot_histogram.h>
#include <qwt_plot_intervalcurve.h>

/**
 * Colored zones under a curve, only the visible part is drawn. Its data is an EProPlotIntervalData, the times are the values of the samples.
 */
class IntervalLayer : public QwtPlotIntervalCurve
{
public:
	explicit IntervalLayer(const QString& title): QwtPlotIntervalCurve(title) {}

protected:
	virtual void drawSeries(QPainter* pPainter, const QwtScaleMap& xMap, const QwtScaleMap& yMap, const QRectF& canvasRect, int from, int to) const override;
};

/**
 * Rectangles, only the visible ones are drawn. Its data is an EProPlotIntervalData, the times are the intervals of the samples.
 */
class MaskLayer : public QwtPlotHistogram
{
public:
	explicit MaskLayer(const QString& title): QwtPlotHistogram(title) {}

protected:
	virtual void drawSeries(QPainter* pPainter, const QwtScaleMap& xMap, const QwtScaleMap& yMap, const QRectF& canvasRect, int from, int to) const override;
};
