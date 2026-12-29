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

#include "HitGraphWidget.h"
#include "EProPlot.h"

#include <qwt_plot.h>
#include <qwt_plot_canvas.h>
#include <qwt_plot_grid.h>
#include <qwt_plot_item.h>
#include <qwt_plot_layout.h>
#include <qwt_plot_picker.h>
#include <qwt_scale_draw.h>
#include <qwt_scale_map.h>
#include <qwt_text.h>

#include <QtCore/QSignalBlocker>
#include <QtGui/QMouseEvent>
#include <QtGui/QPainter>
#include <QtGui/QWheelEvent>
#include <QtWidgets/QGridLayout>
#include <QtWidgets/QLabel>
#include <QtWidgets/QApplication>
#include <QtWidgets/QScrollBar>

#include <algorithm>
#include <cmath>

typedef HitHistoryItemModel::Row Row;
typedef HitHistoryItemModel::Rows Rows;

static const QColor COLOR_LIMIT(255, 200, 60);
static const QColor COLOR_IGNORED(255, 70, 70);
static const QColor COLOR_IGNORED_BAR(130, 130, 130);

static const double DEFAULT_LENGTH = 5000;
static const double MIN_LENGTH = 200;
static const double MARGIN = 200;			// Empty space before the first hit and after the last one
static const double MAX_LEVEL = 150;		// In %
static const int	CLICK_DISTANCE = 8;		// In pixels

static bool isIgnored(const Row& row)
{
	return row.result.result!=HitFilter::KEPT;
}

/**
 * A color is not enough: the snare is also red.
 */
static void drawCross(QPainter* pPainter, const QPointF& center)
{
	const double SIZE = 3.5;
	pPainter->setPen(QPen(COLOR_IGNORED, 2));
	pPainter->drawLine(center+QPointF(-SIZE, -SIZE), center+QPointF(SIZE, SIZE));
	pPainter->drawLine(center+QPointF(-SIZE, SIZE), center+QPointF(SIZE, -SIZE));
}

/**
 * Level of the last hit of each trigger.
 */
class HitMeterItem : public QwtPlotItem
{
public:
	struct Bar
	{
		Bar(): kept(0), ignored(0), bLast(false) {}
		QColor	color;
		int		kept;		///< Velocity of the last kept hit
		int		ignored;	///< Velocity of the last ignored hit, if it is after the kept one
		bool	bLast;		///< The last hit of the kit
	};

	virtual int rtti() const {return QwtPlotItem::Rtti_PlotUserItem;}

	virtual void draw(QPainter* pPainter, const QwtScaleMap& xMap, const QwtScaleMap& yMap, const QRectF&) const
	{
		for (size_t i=0; i<bars.size(); ++i)
		{
			const Bar& bar = bars[i];
			const double left = xMap.transform(i-0.35);
			const double right = xMap.transform(i+0.35);
			if (bar.kept)
			{
				const QRectF rect(QPointF(left, yMap.transform(bar.kept)), QPointF(right, yMap.transform(0)));
				pPainter->fillRect(rect, bar.color);
				if (bar.bLast)
				{
					pPainter->setPen(QPen(Qt::white, 1));
					pPainter->setBrush(Qt::NoBrush);
					pPainter->drawRect(rect);
				}
			}

			if (bar.ignored)
			{
				const double y = yMap.transform(bar.ignored);
				pPainter->setPen(QPen(COLOR_IGNORED_BAR, 2));
				pPainter->drawLine(QPointF(left, y), QPointF(right, y));
				drawCross(pPainter, QPointF((left+right)/2, y));
			}
		}
	}

	std::vector<Bar> bars;
};

/**
 * Hits over time, and limits of the selected trigger.
 */
class HitTimeItem : public QwtPlotItem
{
public:
	HitTimeItem(): selectedTrigger(-1) {}
	virtual int rtti() const {return QwtPlotItem::Rtti_PlotUserItem;}

	virtual void draw(QPainter* pPainter, const QwtScaleMap& xMap, const QwtScaleMap& yMap, const QRectF& canvasRect) const
	{
		const double start = xMap.s1();
		const double end = xMap.s2();

		// A hit before the visible part can have a visible limit
		const double maxLimit = std::max(trigger.maskTime, trigger.retrigWindow);
		const Rows::const_iterator itBegin = std::lower_bound(rows.begin(), rows.end(), start-maxLimit, [](const Row& row, double time) {return row.hit.time<time;});

		const double bottom = yMap.transform(0);
		if (trigger.minimumVelocity>0 && selectedTrigger>=0)
		{
			const double y = yMap.transform(trigger.minimumVelocity);
			QColor color(COLOR_LIMIT);
			color.setAlpha(40);
			pPainter->fillRect(QRectF(QPointF(canvasRect.left(), y), QPointF(canvasRect.right(), bottom)), color);
			pPainter->setPen(QPen(COLOR_LIMIT, 1));
			pPainter->drawLine(QPointF(canvasRect.left(), y), QPointF(canvasRect.right(), y));
		}
		for (Rows::const_iterator it=itBegin; it!=rows.end() && it->hit.time<=end; ++it)
		{
			if (it->result.trigger!=selectedTrigger || isIgnored(*it))
			{
				continue;
			}

			const double x = xMap.transform(it->hit.time);
			if (trigger.maskTime>0)
			{
				QColor color(COLOR_LIMIT);
				color.setAlpha(70);
				pPainter->fillRect(QRectF(QPointF(x, canvasRect.top()), QPointF(xMap.transform(it->hit.time+trigger.maskTime), bottom)), color);
			}

			if (trigger.retrigLevel>0 && trigger.retrigWindow>0)
			{
				const QPointF top(x, yMap.transform(it->hit.velocity*trigger.retrigLevel/100.));
				const QPointF right(xMap.transform(it->hit.time+trigger.retrigWindow), bottom);
				QColor color(COLOR_LIMIT);
				color.setAlpha(50);
				pPainter->setPen(Qt::NoPen);
				pPainter->setBrush(color);
				pPainter->drawPolygon(QPolygonF() << QPointF(x, bottom) << top << right);
				pPainter->setPen(QPen(COLOR_LIMIT, 1));
				pPainter->drawLine(top, right);
			}
		}

		for (Rows::const_iterator it=itBegin; it!=rows.end() && it->hit.time<=end; ++it)
		{
			const double x = xMap.transform(it->hit.time);
			const double y = yMap.transform(it->hit.velocity);
			const bool bKnown = it->result.trigger>=0;
			QPen pen(isIgnored(*it) || !bKnown?COLOR_IGNORED_BAR:it->color, 3);
			pen.setCapStyle(Qt::FlatCap);
			pPainter->setPen(pen);
			pPainter->drawLine(QPointF(x, bottom), QPointF(x, y));
			if (isIgnored(*it))
			{
				drawCross(pPainter, QPointF(x, y));
			}
		}
	}

	/**
	 * @return row of the hit near the given position, -1 if there is none
	 */
	int find(const QPointF& pos, const QwtScaleMap& xMap, const QwtScaleMap& yMap) const
	{
		int result = -1;
		double best = CLICK_DISTANCE;
		const double bottom = yMap.transform(0);
		const double start = xMap.invTransform(pos.x()-CLICK_DISTANCE);
		const Rows::const_iterator itBegin = std::lower_bound(rows.begin(), rows.end(), start, [](const Row& row, double time) {return row.hit.time<time;});
		for (Rows::const_iterator it=itBegin; it!=rows.end() && xMap.transform(it->hit.time)<=pos.x()+CLICK_DISTANCE; ++it)
		{
			const double y = yMap.transform(it->hit.velocity);
			const double distance = std::hypot(xMap.transform(it->hit.time)-pos.x(), pos.y()<y?y-pos.y():pos.y()>bottom?pos.y()-bottom:0.);
			if (distance<best)
			{
				best = distance;
				result = static_cast<int>(it-rows.begin());
			}
		}
		return result;
	}

	Rows	rows;
	Trigger	trigger;			///< Selected trigger
	int		selectedTrigger;
};

/**
 * Hits of the selected trigger relative to the previous one.
 */
class HitRetrigItem : public QwtPlotItem
{
public:
	virtual int rtti() const {return QwtPlotItem::Rtti_PlotUserItem;}

	virtual void draw(QPainter* pPainter, const QwtScaleMap& xMap, const QwtScaleMap& yMap, const QRectF& canvasRect) const
	{
		QColor color(COLOR_LIMIT);
		color.setAlpha(50);
		const QPointF origin(xMap.transform(0), yMap.transform(0));
		if (trigger.maskTime>0)
		{
			const double x = xMap.transform(trigger.maskTime);
			pPainter->fillRect(QRectF(QPointF(origin.x(), canvasRect.top()), QPointF(x, origin.y())), color);
			pPainter->setPen(QPen(COLOR_LIMIT, 1));
			pPainter->drawLine(QPointF(x, canvasRect.top()), QPointF(x, origin.y()));
		}

		if (trigger.retrigLevel>0 && trigger.retrigWindow>0)
		{
			const QPointF top(origin.x(), yMap.transform(trigger.retrigLevel));
			const QPointF right(xMap.transform(trigger.retrigWindow), origin.y());
			pPainter->setPen(Qt::NoPen);
			pPainter->setBrush(color);
			pPainter->drawPolygon(QPolygonF() << origin << top << right);
			pPainter->setPen(QPen(COLOR_LIMIT, 1));
			pPainter->drawLine(top, right);
		}

		for (const Row& row : rows)
		{
			const QPointF center(xMap.transform(row.result.interval), yMap.transform(std::min<double>(row.result.level, MAX_LEVEL)));
			if (isIgnored(row))
			{
				drawCross(pPainter, center);
			}
			else
			{
				pPainter->setPen(QPen(EProPlot::COLOR_BACKGROUND, 1));
				pPainter->setBrush(row.color);
				pPainter->drawEllipse(center, 4, 4);
			}
		}
	}

	Rows	rows;
	Trigger	trigger;
};

/**
 * Describes the hit under the cursor.
 */
class HitPicker : public QwtPlotPicker
{
public:
	HitPicker(QwtPlot* pPlot, const HitTimeItem* pItem): QwtPlotPicker(QwtPlot::xBottom, QwtPlot::yLeft, pPlot->canvas()), _pItem(pItem)
	{
		setTrackerMode(QwtPicker::AlwaysOn);
		setRubberBand(QwtPicker::NoRubberBand);
		setTrackerPen(QPen(Qt::white));
	}

	int find(const QPointF& pos) const
	{
		return _pItem->find(pos, plot()->canvasMap(xAxis()), plot()->canvasMap(yAxis()));
	}

protected:
	virtual QwtText trackerText(const QPoint& pos) const
	{
		const int index = find(pos);
		if (index<0)
		{
			return QwtText();
		}

		const Row& row = _pItem->rows[index];
		QString result = QObject::tr("%1\nvelocity %2").arg(row.result.trigger>=0?row.triggerName:QObject::tr("Unknown note %1").arg(row.hit.note)).arg(row.hit.velocity);
		if (row.hasPrevious())
		{
			result += QObject::tr("\n%1 ms after, %2 %").arg(row.result.interval).arg(row.result.level);
		}
		if (isIgnored(row))
		{
			result += QObject::tr("\nignored");
		}

		QwtText text(result, QwtText::PlainText);
		text.setRenderFlags(Qt::AlignLeft);
		text.setBackgroundBrush(QColor(0, 0, 0, 200));
		return text;
	}

private:
	const HitTimeItem* _pItem;
};

/**
 * Time in seconds.
 */
class SecondScaleDraw : public QwtScaleDraw
{
public:
	virtual QwtText label(double value) const {return QString::number(value/1000.);}
};

/**
 * Vertical trigger names.
 */
class TriggerScaleDraw : public QwtScaleDraw
{
public:
	TriggerScaleDraw(const QStringList& names): _names(names)
	{
		enableComponent(QwtAbstractScaleDraw::Ticks, false);
		setLabelRotation(-90);
		setLabelAlignment(Qt::AlignLeft | Qt::AlignVCenter);
	}

	const QStringList& getNames() const {return _names;}

	virtual QwtText label(double value) const
	{
		const int index = qRound(value);
		return index>=0 && index<_names.size() && std::abs(value-index)<0.01?_names[index]:QString();
	}

private:
	QStringList _names;
};

HitGraphWidget::HitGraphWidget(QWidget* pParent): QWidget(pParent),
	_firstTime(0),
	_lastTime(0),
	_start(0),
	_length(DEFAULT_LENGTH),
	_dragTime(0),
	_bDragging(false)
{
	_pPlotMeter = createPlot(tr("Level of the last hit of each trigger. The cross is a hit ignored after it"));
	_pPlotMeter->setAxisScaleDraw(QwtPlot::xBottom, new TriggerScaleDraw(QStringList()));
	_pMeterItem = new HitMeterItem;
	_pMeterItem->attach(_pPlotMeter);

	_pPlotTime = createPlot(tr("Hits over time (s). The hits of the selected trigger are ignored in the yellow areas.<br>Wheel = zoom, drag = move, double-click = reset the zoom, click on a hit = select its trigger"));
	_pPlotTime->setAxisScaleDraw(QwtPlot::xBottom, new SecondScaleDraw);
	_pTimeItem = new HitTimeItem;
	_pTimeItem->attach(_pPlotTime);
	_pPicker = new HitPicker(_pPlotTime, _pTimeItem);
	_pPlotTime->canvas()->installEventFilter(this);

	_pPlotRetrig = createPlot(tr("Hits of the selected trigger relative to its previous hit: time in ms, and velocity in %.<br>The false hits are usually grouped at the bottom left: the yellow area must cover them, but not the real hits"));
	QList<double> ticks;
	ticks << 0 << 50 << 100 << MAX_LEVEL;
	_pPlotRetrig->setAxisScaleDiv(QwtPlot::yLeft, QwtScaleDiv(0, MAX_LEVEL, QList<double>(), QList<double>(), ticks));
	_pRetrigItem = new HitRetrigItem;
	_pRetrigItem->attach(_pPlotRetrig);

	_pScrollBar = new QScrollBar(Qt::Horizontal, this);
	connect(_pScrollBar, SIGNAL(valueChanged(int)), this, SLOT(onScroll(int)));

	_pLabelRetrig = new QLabel(this);
	QGridLayout* pLayout = new QGridLayout(this);
	pLayout->setContentsMargins(0, 6, 0, 0);
	pLayout->setVerticalSpacing(2);
	const QList<QLabel*> labels = QList<QLabel*>() << new QLabel(tr("Last hit"), this) << new QLabel(tr("Hits (s)"), this) << _pLabelRetrig;
	for (int i=0; i<labels.size(); ++i)
	{
		QFont boldFont = font();
		boldFont.setBold(true);
		labels[i]->setFont(boldFont);
		labels[i]->setAlignment(Qt::AlignCenter);
		labels[i]->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Fixed); // A long name does not change the size of the graphs
		pLayout->addWidget(labels[i], 0, i);
	}
	pLayout->addWidget(_pPlotMeter, 1, 0, 2, 1);
	pLayout->addWidget(_pPlotTime, 1, 1);
	pLayout->addWidget(_pScrollBar, 2, 1);
	pLayout->addWidget(_pPlotRetrig, 1, 2, 2, 1);
	pLayout->setRowStretch(1, 1);
	pLayout->setColumnStretch(0, 5);
	pLayout->setColumnStretch(1, 8);
	pLayout->setColumnStretch(2, 5);

	setTimeRange(0, DEFAULT_LENGTH);
}

HitGraphWidget::~HitGraphWidget()
{
}

QwtPlot* HitGraphWidget::createPlot(const QString& toolTip)
{
	QwtPlot* pPlot = new QwtPlot(this);
	pPlot->setMinimumSize(1, 1);
	pPlot->setAutoReplot(false);
	pPlot->setCanvasBackground(EProPlot::COLOR_BACKGROUND);
	pPlot->plotLayout()->setAlignCanvasToScales(true);
	pPlot->canvas()->setToolTip(toolTip);
	static_cast<QwtPlotCanvas*>(pPlot->canvas())->setFrameStyle(QFrame::NoFrame);

	QList<double> ticks;
	ticks << 0 << 32 << 64 << 96 << 127;
	pPlot->setAxisScaleDiv(QwtPlot::yLeft, QwtScaleDiv(0, 127, QList<double>(), QList<double>(), ticks));

	QwtPlotGrid* pGrid = new QwtPlotGrid;
	pGrid->enableX(false);
	pGrid->setMajorPen(QPen(QColor(90, 90, 90), 0, Qt::DotLine));
	pGrid->attach(pPlot);

	// Same size as the other texts of the dialog
	for (int axis : {QwtPlot::xBottom, QwtPlot::yLeft})
	{
		pPlot->setAxisFont(axis, font());
	}
	return pPlot;
}

void HitGraphWidget::update(const HitHistoryItemModel& hits, const TriggerItemModel& triggers, int selectedTrigger, bool bNewHits)
{
	const Trigger::List& list = triggers.getTriggers();
	const Rows& rows = hits.getRows();
	const bool bSelected = selectedTrigger>=0 && selectedTrigger<static_cast<int>(list.size());
	const Trigger trigger = bSelected?list[selectedTrigger]:Trigger();

	// Last hits
	QStringList names;
	_pMeterItem->bars.assign(list.size(), HitMeterItem::Bar());
	QList<double> ticks;
	for (size_t i=0; i<list.size(); ++i)
	{
		_pMeterItem->bars[i].color = triggers.getPadColor(list[i].padType);
		names << fontMetrics().elidedText(list[i].name, Qt::ElideRight, 115);
		ticks << i;
	}
	for (const Row& row : rows)
	{
		if (row.result.trigger>=0)
		{
			HitMeterItem::Bar& rBar = _pMeterItem->bars[row.result.trigger];
			rBar.ignored = isIgnored(row)?row.hit.velocity:0;
			rBar.kept = isIgnored(row)?rBar.kept:row.hit.velocity;
		}
	}
	if (!rows.empty() && rows.back().result.trigger>=0)
	{
		_pMeterItem->bars[rows.back().result.trigger].bLast = true;
	}
	if (static_cast<const TriggerScaleDraw*>(_pPlotMeter->axisScaleDraw(QwtPlot::xBottom))->getNames()!=names)
	{
		_pPlotMeter->setAxisScaleDraw(QwtPlot::xBottom, new TriggerScaleDraw(names)); // The texts are cached by the scale draw
	}
	_pPlotMeter->setAxisScaleDiv(QwtPlot::xBottom, QwtScaleDiv(-0.6, std::max<double>(list.size(), 1)-0.4, QList<double>(), QList<double>(), ticks));
	_pPlotMeter->replot();

	// Hits over time, go back to the last hit as soon as the user plays (but not while the graph is moved with the mouse)
	const bool bAtEnd = _pScrollBar->value()==_pScrollBar->maximum();
	const bool bFollow = bNewHits && QApplication::mouseButtons()==Qt::NoButton;
	_pTimeItem->rows = rows;
	_pTimeItem->trigger = trigger;
	_pTimeItem->selectedTrigger = bSelected?selectedTrigger:-2; // Not -1, used by the unknown notes
	_firstTime = rows.empty()?0:rows.front().hit.time-MARGIN;
	_lastTime = rows.empty()?0:rows.back().hit.time+MARGIN;
	// The space after the last hit is smaller than the visible part
	setTimeRange(bFollow || bAtEnd?_lastTime-MARGIN+std::min(MARGIN, _length/10)-_length:_start, _length);

	// Hits relative to the previous one
	_pRetrigItem->trigger = trigger;
	_pRetrigItem->rows.clear();
	const double maxInterval = std::max(500., std::ceil(std::max(trigger.retrigWindow, trigger.maskTime)*1.2/100.)*100.);
	for (const Row& row : rows)
	{
		if (bSelected && row.result.trigger==selectedTrigger && row.hasPrevious() && row.result.interval<maxInterval)
		{
			_pRetrigItem->rows.push_back(row);
		}
	}
	_pPlotRetrig->setAxisScale(QwtPlot::xBottom, 0, maxInterval);
	_pLabelRetrig->setText(bSelected?tr("%1 (ms, %)").arg(trigger.name):QString());
	_pPlotRetrig->replot();
}

void HitGraphWidget::showHit(int time)
{
	const double LENGTH = 1000;
	setTimeRange(time-LENGTH/2, LENGTH);
}

void HitGraphWidget::setTimeRange(double start, double length)
{
	const double total = std::max(_lastTime-_firstTime, DEFAULT_LENGTH);
	_length = std::min(std::max(length, MIN_LENGTH), total);
	_start = std::max(_firstTime, std::min(start, _firstTime+total-_length));
	_pPlotTime->setAxisScale(QwtPlot::xBottom, _start, _start+_length);
	EProPlot::setRightMargin(_pPlotTime, QString::number(int(_lastTime/1000))+".88"); // The graph can be zoomed down to 200 ms
	updateScrollBar();
	_pPlotTime->replot();
}

void HitGraphWidget::updateScrollBar()
{
	const QSignalBlocker blocker(_pScrollBar);
	const double total = std::max(_lastTime-_firstTime, DEFAULT_LENGTH);
	_pScrollBar->setRange(0, qRound(total-_length));
	_pScrollBar->setPageStep(qRound(_length));
	_pScrollBar->setSingleStep(std::max(1, qRound(_length/10)));
	_pScrollBar->setValue(qRound(_start-_firstTime));
}

void HitGraphWidget::onScroll(int value)
{
	setTimeRange(_firstTime+value, _length);
}

bool HitGraphWidget::eventFilter(QObject* pObject, QEvent* pEvent)
{
	const QwtScaleMap& xMap = _pPlotTime->canvasMap(QwtPlot::xBottom);
	switch (pEvent->type())
	{
	case QEvent::Wheel:
		{
			// The time under the cursor does not move
			const QWheelEvent* pWheelEvent = static_cast<QWheelEvent*>(pEvent);
			const double time = xMap.invTransform(pWheelEvent->position().x());
			const double ratio = (time-_start)/_length;
			const double length = _length*std::pow(0.8, pWheelEvent->angleDelta().y()/120.);
			const double total = std::max(_lastTime-_firstTime, DEFAULT_LENGTH);
			const double newLength = std::min(std::max(length, MIN_LENGTH), total);
			setTimeRange(time-ratio*newLength, newLength);
			return true;
		}
	case QEvent::MouseButtonPress:
		{
			const QMouseEvent* pMouseEvent = static_cast<QMouseEvent*>(pEvent);
			if (pMouseEvent->button()==Qt::LeftButton)
			{
				_bDragging = false;
				_dragPos = pMouseEvent->pos();
				_dragTime = xMap.invTransform(_dragPos.x());
			}
			break;
		}
	case QEvent::MouseMove:
		{
			const QMouseEvent* pMouseEvent = static_cast<QMouseEvent*>(pEvent);
			if (pMouseEvent->buttons() & Qt::LeftButton)
			{
				const int MIN_DRAG = 4;
				_bDragging = _bDragging || std::abs(pMouseEvent->pos().x()-_dragPos.x())>=MIN_DRAG;
				if (_bDragging)
				{
					setTimeRange(_start+_dragTime-xMap.invTransform(pMouseEvent->pos().x()), _length);
				}
			}
			break;
		}
	case QEvent::MouseButtonRelease:
		{
			const QMouseEvent* pMouseEvent = static_cast<QMouseEvent*>(pEvent);
			if (pMouseEvent->button()==Qt::LeftButton && !_bDragging)
			{
				const int row = _pPicker->find(pMouseEvent->pos());
				if (row>=0)
				{
					emit hitClicked(row);
				}
			}
			break;
		}
	case QEvent::MouseButtonDblClick:
		{
			// Like the wheel, the time under the cursor does not move
			const double time = xMap.invTransform(static_cast<QMouseEvent*>(pEvent)->pos().x());
			setTimeRange(time-(time-_start)/_length*DEFAULT_LENGTH, DEFAULT_LENGTH);
			break;
		}
	default:
		{
			break;
		}
	}
	return QWidget::eventFilter(pObject, pEvent);
}
