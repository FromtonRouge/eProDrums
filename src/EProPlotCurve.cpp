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

#include "EProPlotCurve.h"
#include "EProPlotMarker.h"
#include "EProPlotData.h"
#include "EProPlot.h"
#include "qwt_plot.h"
#include <qwt_scale_map.h>
#include <qwt_text.h>
#include <QPainter>
#include <limits>
#include <boost/format.hpp>
#include <boost/bind.hpp>
#include <boost/lambda/lambda.hpp>
#include <algorithm>


EProPlotCurve::EProPlotCurve(const std::string& szName, const QColor& color, int width, QwtPlot* pPlot):
    QwtPlotCurve(szName.c_str()),
	_bMarkerPlaced(false)
{
	setStyle(Sticks);
	attach(pPlot);

	QPen pen(color);
	pen.setWidth(width);
	setPen(pen);

	_pMarkerInformation = new EProPlotMarker(pPlot, QwtSymbol::Diamond, color);
	setPaintAttribute(ClipPolygons, true);

	setData(new EProPlotData());
}

EProPlotCurve::~EProPlotCurve()
{
}

void EProPlotCurve::clear()
{
	_markers.clear();
	_bMarkerPlaced = false;
	_pMarkerInformation->setVisible(false);
	EProPlotData* pData = static_cast<EProPlotData*>(data());
	pData->clear();
}

void EProPlotCurve::add(const QPointF& point, const boost::any& userData)
{
	EProPlotData* pData = static_cast<EProPlotData*>(data());
	pData->add(point, userData);
}

const boost::any& EProPlotCurve::getUserData(int i) const
{
	EProPlotData* pData = static_cast<EProPlotData*>(const_cast<QwtSeriesData<QPointF>*>(data()));
	return pData->sampleUser(i);
}

void EProPlotCurve::showMarkers(bool state)
{
	_pMarkerInformation->setVisible(state && _bMarkerPlaced);
	std::for_each(_markers.begin(), _markers.end(), boost::bind(&EProPlotMarker::setVisible, boost::lambda::_1, state));
}

int EProPlotCurve::updateMarkers(const QPoint& pos)
{
	bool bVisibleState = isVisible();
	int index = findClosestPoint(pos);
	if (index>=0)
	{
		const QPointF& point = sample(index);
		_bMarkerPlaced = true;
		_pMarkerInformation->setVisible(isVisible());
		_pMarkerInformation->move(point.x(), point.y());
		if (_ownerProvider && plot())
		{
			if (EProPlot* pPlot = dynamic_cast<EProPlot*>(plot()))
			{
				pPlot->setItemLane(_pMarkerInformation, pPlot->isLanesVisible() ? _ownerProvider(index) : NULL);
			}
		}
	}
	else
	{
		bVisibleState = false;
		_pMarkerInformation->setVisible(false);
	}

	std::for_each(_markers.begin(), _markers.end(), boost::bind(&EProPlotMarker::setVisible, boost::lambda::_1, bVisibleState));

	return index;
}

void EProPlotCurve::setMarkerInformationLabel(const std::string& szLabel)
{
	QwtText label(szLabel.c_str());
	label.setColor(QColor(Qt::white));
	_pMarkerInformation->setLabel(label);
}

void EProPlotCurve::setMarkerInformationOutlineColor(const QColor& qColorOutline)
{
	_pMarkerInformation->setOutlineColor(qColorOutline);
}

EProPlotMarker* EProPlotCurve::createMarker(const QPointF& point, QwtSymbol::Style style, const QColor& inColor, const QColor& outColor, const QSize& size)
{
	EProPlotMarker* pNewMarker = new EProPlotMarker(plot(), style, inColor, outColor, size);
	pNewMarker->move(point.x(), point.y());
	_markers.push_back(pNewMarker);
	return pNewMarker;
}

void EProPlotCurve::setVisible(bool state)
{
	showMarkers(state);
	QwtPlotCurve::setVisible(state);
}

void EProPlotCurve::setColor(const QColor& color)
{
	QPen p(pen());
	p.setColor(color);
	setPen(p);

	_pMarkerInformation->setColor(color);
}

std::vector<const QwtPlotItem*> EProPlotCurve::getItems() const
{
	std::vector<const QwtPlotItem*> result(1, this);
	result.push_back(_pMarkerInformation);
	result.insert(result.end(), _markers.begin(), _markers.end());
	return result;
}

/**
 * @return NULL if the lanes are not displayed
 */
const EProPlot* EProPlotCurve::getLanePlot() const
{
	const EProPlot* pPlot = dynamic_cast<const EProPlot*>(plot());
	return pPlot && pPlot->isLanesVisible() ? pPlot : NULL;
}

int EProPlotCurve::getLane(int index) const
{
	const EProPlot* pPlot = getLanePlot();
	return pPlot ? pPlot->getLane(_ownerProvider ? _ownerProvider(index) : this) : -1;
}

bool EProPlotCurve::toPixel(int index, QPointF& rPixel) const
{
	QwtScaleMap yMap = plot()->canvasMap(QwtPlot::yLeft);
	if (const EProPlot* pPlot = getLanePlot())
	{
		const int lane = getLane(index);
		if (lane<0)
		{
			return false;
		}
		yMap = pPlot->getLaneMap(lane, yMap);
	}
	rPixel = QPointF(plot()->canvasMap(QwtPlot::xBottom).transform(x(index)), yMap.transform(y(index)));
	return true;
}

int EProPlotCurve::findClosestPoint(const QPoint& pos) const
{
	if (!getLanePlot())
	{
		return closestPoint(pos);
	}

	// A session can have a lot of points
	const QwtScaleMap xMap = plot()->canvasMap(QwtPlot::xBottom);
	const QwtScaleMap yMap = plot()->canvasMap(QwtPlot::yLeft);
	QwtScaleMap laneMap;
	int mapLane = -1;

	int result = -1;
	double minDistance = std::numeric_limits<double>::max();
	for (int i=0; i<int(dataSize()); ++i)
	{
		const int lane = _ownerProvider || i==0 ? getLane(i) : mapLane;
		if (lane>=0)
		{
			if (lane!=mapLane)
			{
				mapLane = lane;
				laneMap = getLanePlot()->getLaneMap(lane, yMap);
			}
			const QPointF delta = QPointF(xMap.transform(x(i)), laneMap.transform(y(i)))-pos;
			const double distance = delta.x()*delta.x()+delta.y()*delta.y();
			if (distance<minDistance)
			{
				minDistance = distance;
				result = i;
			}
		}
	}
	return result;
}

TimeIndex::Range EProPlotCurve::getVisibleRange(const QwtScaleMap& xMap, const QRectF& canvasRect, double offset) const
{
	const int MARGIN = 10; // Pixels, for the width of the sticks and of the symbols
	const EProPlotData* pData = static_cast<const EProPlotData*>(data());
	return pData->getRange(xMap.invTransform(canvasRect.left()-MARGIN)-offset, xMap.invTransform(canvasRect.right()+MARGIN)-offset);
}

/**
 * Each point is drawn in the lane of its owner.
 */
void EProPlotCurve::drawSeries(QPainter* pPainter, const QwtScaleMap& xMap, const QwtScaleMap& yMap, const QRectF& canvasRect, int, int) const
{
	const TimeIndex::Range range = getVisibleRange(xMap, canvasRect);
	if (range.isEmpty())
	{
		return;
	}
	const int from = range.from;
	const int to = range.to;

	const EProPlot* pPlot = getLanePlot();
	if (!pPlot)
	{
		QwtPlotCurve::drawSeries(pPainter, xMap, yMap, canvasRect, from, to);
		return;
	}

	if (style()==Sticks)
	{
		// A lane is not high: the hits are easier to see
		const int STICK_WIDTH(4);
		QPen stickPen(pPainter->pen());
		stickPen.setWidth(STICK_WIDTH);
		stickPen.setCapStyle(Qt::FlatCap);
		pPainter->setPen(stickPen);
	}

	if (!_ownerProvider)
	{
		QwtPlotCurve::drawSeries(pPainter, xMap, yMap, canvasRect, from, to);
		return;
	}

	for (int i=from; i<=to; ++i)
	{
		const double x = xMap.transform(this->x(i));
		const int lane = getLane(i);
		if (lane>=0 && x>=canvasRect.left() && x<=canvasRect.right())
		{
			QwtPlotCurve::drawSeries(pPainter, xMap, pPlot->getLaneMap(lane, yMap), canvasRect, i, i);
		}
	}
}
