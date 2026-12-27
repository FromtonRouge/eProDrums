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

#include "EProPlot.h"
#include "EProPlotCurve.h"
#include "Icons.h"

#include <qwt_plot_grid.h>
#include <qwt_scale_draw.h>
#include <qwt_scale_widget.h>
#include <qwt_scale_map.h>
#include <algorithm>
#include <cmath>
#include <QPainter>
#include <qwt_plot_marker.h>
#include <qwt_text.h>

#include <QLocale>
#include <QPen>
#include <QMenu>
#include <QMouseEvent>

#include <boost/format.hpp>

Q_DECLARE_METATYPE(EProPlotCurve*);

namespace
{
	/// Time in ms with all its digits. Qwt keeps only 6 of them: 1.2e+06 after 20 minutes
	class TimeScaleDraw : public QwtScaleDraw
	{
	public:
		virtual QwtText label(double value) const override
		{
			const double time = std::round(value*1000)/1000; // Decimals only when the zoom is very high
			return QLocale().toString(time, 'f', QLocale::FloatingPointShortest);
		}
	};
}

const QColor EProPlot::COLOR_BACKGROUND(24, 28, 32);

EProPlot::EProPlot(QWidget* pParent, int plotTimeWindow)
	: QwtPlot(pParent)
	, _defaultScaleLength(5000)
	, _lastTime(0)
	, _bLanesVisible(false)
	, _movedLane(-1)
{
	setMinimumSize(1,1);
	setAutoReplot(false);
	
    setAxisScale(QwtPlot::yLeft, 0, 127, 30);
    setAxisMaxMinor(QwtPlot::yLeft, 2);
    setAxisScale(QwtPlot::xBottom, 0, plotTimeWindow, 1000);
	setAxisScaleDraw(QwtPlot::xBottom, new TimeScaleDraw);

    setCanvasBackground(COLOR_BACKGROUND);

	_pGrid = new QwtPlotGrid;
	_pGrid->setMajorPen(QPen(Qt::gray, 0, Qt::DotLine));
	_pGrid->setVisible(false);
	_pGrid->attach(this);
}

EProPlot::~EProPlot()
{
}

bool EProPlot::isGridVisible() const
{
	return _pGrid->isVisible();
}

void EProPlot::setGridVisible(bool bVisible)
{
	_pGrid->setVisible(bVisible);
	replot();
}

void EProPlot::setLanes(const Lanes& lanes)
{
	_lanes = lanes;
	_defaultOrder = getLaneOrder();
	_itemLanes.clear();
	for (int i=0; i<int(_lanes.size()); ++i)
	{
		for (const EProPlotCurve* pCurve : _lanes[i].curves)
		{
			for (const QwtPlotItem* pItem : pCurve->getItems())
			{
				_itemLanes[pItem] = i;
			}
		}
	}
	updateLanes();
}

void EProPlot::setLanesVisible(bool bVisible)
{
	if (_bLanesVisible!=bVisible)
	{
		_bLanesVisible = bVisible;
		_pGrid->enableY(!bVisible);
		_movedLane = -1;
		QwtScaleWidget* pScale = axisWidget(QwtPlot::yLeft);
		pScale->removeEventFilter(this);
		pScale->setToolTip(bVisible ? tr("Drag a name to change the order of the lanes") : QString());
		if (bVisible)
		{
			pScale->installEventFilter(this);
			pScale->setCursor(Qt::OpenHandCursor);
		}
		else
		{
			pScale->unsetCursor();
		}
		if (!bVisible)
		{
			_laneLabels.clear();
			setAxisScaleDraw(QwtPlot::yLeft, new QwtScaleDraw);
			updateLayout();
		}
		replot();
	}
}

QStringList EProPlot::getLaneOrder() const
{
	QStringList result;
	for (const Lane& lane : _lanes)
	{
		result << lane.key;
	}
	return result;
}

void EProPlot::setLaneOrder(const QStringList& keys)
{
	QStringList order;
	for (const QString& key : keys)
	{
		if (_defaultOrder.contains(key) && !order.contains(key))
		{
			order << key;
		}
	}
	for (int i=0; i<_defaultOrder.size(); ++i)
	{
		if (!order.contains(_defaultOrder[i]))
		{
			order.insert(std::min<int>(i, order.size()), _defaultOrder[i]);
		}
	}
	applyLaneOrder(order);
}

/**
 * @param keys Same keys as the current ones, in another order
 */
void EProPlot::applyLaneOrder(const QStringList& keys)
{
	const QStringList previous = getLaneOrder();
	if (keys==previous)
	{
		return;
	}
	Lanes lanes;
	for (const QString& key : keys)
	{
		lanes.push_back(_lanes[previous.indexOf(key)]);
	}
	_lanes = lanes;
	for (int& rLane : _itemLanes)
	{
		rLane = int(keys.indexOf(previous[rLane]));
	}
	updateLanes();
	replot();
	emit signalLaneOrderChanged();
}

void EProPlot::moveLane(int from, int to)
{
	const auto getIndex = [this](int position) {return int(std::find(_positions.begin(), _positions.end(), position)-_positions.begin());};
	QStringList keys = getLaneOrder();
	keys.move(getIndex(from), getIndex(to));
	_movedLane = to;
	applyLaneOrder(keys);
}

void EProPlot::setMovedLane(int lane)
{
	_movedLane = lane;
	setAxisScaleDraw(QwtPlot::yLeft, new LaneScaleDraw(_laneLabels, _movedLane));
	axisWidget(QwtPlot::yLeft)->setCursor(lane>=0 ? Qt::ClosedHandCursor : Qt::OpenHandCursor);
	updateLayout();
}

void EProPlot::onScaleMouseEvent(const QMouseEvent* pEvent)
{
	const int y = canvas()->mapFromGlobal(pEvent->globalPosition().toPoint()).y();
	switch (pEvent->type())
	{
	case QEvent::MouseButtonPress:
		{
			setMovedLane(getLaneAt(y));
			break;
		}
	case QEvent::MouseMove:
		{
			// The lanes are exchanged at once: the user sees the result
			const int lane = getLaneAt(y);
			if (_movedLane>=0 && lane>=0 && lane!=_movedLane)
			{
				moveLane(_movedLane, lane);
			}
			break;
		}
	default:
		{
			setMovedLane(-1);
			break;
		}
	}
}

bool EProPlot::eventFilter(QObject* pObject, QEvent* pEvent)
{
	if (_bLanesVisible && pObject==axisWidget(QwtPlot::yLeft))
	{
		const QMouseEvent* pMouseEvent = static_cast<const QMouseEvent*>(pEvent);
		switch (pEvent->type())
		{
		case QEvent::MouseButtonPress:
		case QEvent::MouseButtonRelease:
			if (pMouseEvent->button()==Qt::LeftButton)
			{
				onScaleMouseEvent(pMouseEvent);
				return true;
			}
			break;
		case QEvent::MouseMove:
			if (_movedLane>=0)
			{
				onScaleMouseEvent(pMouseEvent);
				return true;
			}
			break;
		default:
			break;
		}
	}
	return QwtPlot::eventFilter(pObject, pEvent);
}

int EProPlot::getLane(const QwtPlotItem* pItem) const
{
	const auto it = _itemLanes.constFind(pItem);
	return it!=_itemLanes.constEnd() ? _positions[it.value()] : -1;
}

int EProPlot::getLaneAt(double y) const
{
	const QwtScaleMap yMap = canvasMap(QwtPlot::yLeft);
	for (int i=0; i<int(_laneLabels.size()); ++i)
	{
		if (LaneScaleDraw::getZone(yMap, i, int(_laneLabels.size())).contains(y))
		{
			return i;
		}
	}
	return -1;
}

QwtScaleMap EProPlot::getLaneMap(int lane, const QwtScaleMap& yMap) const
{
	const QwtInterval zone = LaneScaleDraw::getZone(yMap, lane, int(_laneLabels.size()));
	const double margin = std::min(3., zone.width()/6);
	QwtScaleMap result;
	result.setScaleInterval(0, 127);
	result.setPaintInterval(zone.maxValue()-margin/3, zone.minValue()+margin);
	return result;
}

void EProPlot::setItemLane(const QwtPlotItem* pItem, const EProPlotCurve* pCurve)
{
	const auto it = _itemLanes.constFind(pCurve);
	if (it!=_itemLanes.constEnd())
	{
		const int lane = it.value();
		_itemLanes[pItem] = lane;
	}
	else
	{
		_itemLanes.remove(pItem);
	}
}

void EProPlot::updateLanes()
{
	LaneScaleDraw::Labels labels;
	_positions.assign(_lanes.size(), -1);
	for (int i=0; i<int(_lanes.size()); ++i)
	{
		const Lane& lane = _lanes[i];
		bool bVisible = false;
		for (const EProPlotCurve* pCurve : lane.curves)
		{
			bVisible = bVisible || (pCurve->isVisible() && (!lane.bOptional || pCurve->dataSize()>0));
		}
		if (bVisible)
		{
			const EProPlotCurve* pFirst = lane.curves.front();
			_positions[i] = int(labels.size());
			labels.push_back(LaneScaleDraw::Label{lane.name.isEmpty() ? pFirst->title().text() : lane.name, pFirst->pen().color()});
		}
	}

	if (_bLanesVisible && (labels!=_laneLabels || !dynamic_cast<LaneScaleDraw*>(axisScaleDraw(QwtPlot::yLeft))))
	{
		_laneLabels = labels;
		setAxisScaleDraw(QwtPlot::yLeft, new LaneScaleDraw(labels, _movedLane));
		updateLayout();
	}
}

void EProPlot::replot()
{
	if (_bLanesVisible)
	{
		updateLanes();
	}
	updateAxes(); // The margin depends on the new scale
	const double end = std::floor(axisScaleDiv(QwtPlot::xBottom).upperBound());
	setRightMargin(this, axisScaleDraw(QwtPlot::xBottom)->label(end).text());
	QwtPlot::replot();
}

void EProPlot::setRightMargin(QwtPlot* pPlot, const QString& label)
{
	QString text(label);
	for (QChar& rChar : text)
	{
		rChar = rChar.isDigit() ? QChar('8') : rChar; // Same width for all the numbers
	}
	QwtScaleWidget* pScale = pPlot->axisWidget(QwtPlot::xBottom);
	int start, end;
	pScale->getMinBorderDist(start, end);
	const int margin = int(std::ceil(QwtText(text).textSize(pScale->font()).width()/2))+1;
	if (margin!=end)
	{
		pScale->setMinBorderDist(start, margin);
	}
}

/**
 * Each item of a lane is drawn with the scale of its lane.
 */
void EProPlot::drawItems(QPainter* pPainter, const QRectF& canvasRect, const QwtScaleMap maps[QwtAxis::AxisPositions]) const
{
	if (!_bLanesVisible)
	{
		QwtPlot::drawItems(pPainter, canvasRect, maps);
		return;
	}

	const QwtScaleMap& yMap = maps[QwtPlot::yLeft];
	const int count = int(_laneLabels.size());
	pPainter->save();
	pPainter->setPen(QPen(QColor(255, 255, 255, 35), 1));
	for (int i=0; i<count; ++i)
	{
		const double y = qRound(LaneScaleDraw::getZone(yMap, i, count).minValue());
		pPainter->drawLine(QPointF(canvasRect.left(), y), QPointF(canvasRect.right(), y));
	}
	pPainter->restore();

	for (const QwtPlotItem* pItem : itemList())
	{
		if (!pItem->isVisible())
		{
			continue;
		}

		const bool bLane = _itemLanes.contains(pItem);
		const int lane = getLane(pItem);
		if (bLane && lane<0)
		{
			continue; // Hidden lane
		}

		pPainter->save();
		pPainter->setRenderHint(QPainter::Antialiasing, pItem->testRenderHint(QwtPlotItem::RenderAntialiased));
		if (bLane)
		{
			const QwtInterval zone = LaneScaleDraw::getZone(yMap, lane, count);
			const QRectF laneRect(canvasRect.left(), zone.minValue(), canvasRect.width(), zone.width());
			if (pItem->rtti()!=QwtPlotItem::Rtti_PlotMarker) // The text of a marker can be higher than the lane
			{
				pPainter->setClipRect(laneRect, Qt::IntersectClip);
			}
			pItem->draw(pPainter, maps[pItem->xAxis()], getLaneMap(lane, yMap), laneRect);
		}
		else
		{
			pItem->draw(pPainter, maps[pItem->xAxis()], yMap, canvasRect);
		}
		pPainter->restore();
	}
}

void EProPlot::showCurve(const QVariant& itemInfo, bool bChecked, int)
{
	if (itemInfo.canConvert<QwtPlotItem *>())
	{
		EProPlotCurve* p = dynamic_cast<EProPlotCurve*>(qvariant_cast<QwtPlotItem *>(itemInfo));
		if (p)
		{
			p->setVisible(bChecked);
			replot();
		}
	}
}

void EProPlot::showAll()
{
	const QwtPlotItemList& list = itemList();
	QwtPlotItemList::const_iterator it = list.begin();
	while (it!=list.end())
	{
		QwtPlotItem* p = *(it++);
		EProPlotCurve* pCurve = dynamic_cast<EProPlotCurve*>(p);
		if (pCurve)
		{
			pCurve->setVisible(true);
		}
	}
}

void EProPlot::clear()
{
	const QwtPlotItemList& list = itemList();
	QwtPlotItemList::const_iterator it = list.begin();
	while (it!=list.end())
	{
		QwtPlotItem* p = *(it++);
		EProPlotCurve* pCurve = dynamic_cast<EProPlotCurve*>(p);
		if (pCurve)
		{
			pCurve->clear();
		}
	}
}

void EProPlot::resetZoomAround(double x)
{
	const QwtScaleMap map = canvasMap(QwtPlot::xBottom);
	const double time = map.invTransform(x);
	const double start = std::max(0., time-(time-map.s1())/(map.s2()-map.s1())*_defaultScaleLength);
	setAxisScale(QwtPlot::xBottom, start, start+_defaultScaleLength);
	replot();
}

void EProPlot::onResetZoom()
{
	setAxisScale(QwtPlot::xBottom, _lastTime, _lastTime+_defaultScaleLength);
	setAxisScale(QwtPlot::yLeft, 0, 127);
	replot();
}

void EProPlot::onCurveVisibilityTriggered()
{
	QAction* pAction = qobject_cast<QAction*>(sender());
	EProPlotCurve* p = pAction->data().value<EProPlotCurve*>();
	p->setVisible(!p->isVisible());
	replot();
	emit signalVisibilityChanged();
}

void EProPlot::mousePressEvent(QMouseEvent* pEvent)
{
	Qt::MouseButtons buttons = pEvent->buttons();
	if (buttons & Qt::RightButton)
	{
		QMenu menu(this);
		menu.addAction(Icons::get(Icons::ZOOM_RESET), tr("Reset Zoom"), this, SLOT(onResetZoom()));
		QAction* pActionGrid = menu.addAction(tr("Grid"), this, [this](bool bVisible)
		{
			setGridVisible(bVisible);
			emit signalVisibilityChanged();
		});
		pActionGrid->setCheckable(true);
		pActionGrid->setChecked(isGridVisible());
		emit signalMenu(&menu);
		if (_bLanesVisible)
		{
			QAction* pActionOrder = menu.addAction(tr("Default Order of the Lanes"), this, [this]() {setLaneOrder(QStringList());});
			pActionOrder->setEnabled(getLaneOrder()!=_defaultOrder);
		}
		menu.addSeparator();
		
		// Build the menu used to control curve visibility
		QPixmap pixmap(12,12);
		const QwtPlotItemList& list = itemList();
		QwtPlotItemList::const_iterator it = list.begin();
		while (it!=list.end())
		{
			QwtPlotItem* p = *(it++);
			EProPlotCurve* pCurve = dynamic_cast<EProPlotCurve*>(p);
			if (pCurve)
			{
				QAction* p = new QAction(pCurve->title().text(), &menu);
				connect(p, SIGNAL(triggered(bool)), this, SLOT(onCurveVisibilityTriggered()));
				const QwtSymbol* pSymbol = pCurve->symbol();
				pixmap.fill(pSymbol && pSymbol->style()==QwtSymbol::XCross ? pSymbol->pen().color() : pCurve->pen().color());
				p->setIcon(QIcon(pixmap));
				p->setIconVisibleInMenu(true);
				p->setCheckable(true);
				p->setChecked(pCurve->isVisible());
				QVariant v;
				v.setValue(pCurve);
				p->setData(v);
				menu.addAction(p);
			}
		}

		menu.exec(QCursor::pos());
	}
	QwtPlot::mousePressEvent(pEvent);
}
