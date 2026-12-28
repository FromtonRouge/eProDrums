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

#include "EProPlotZoomer.h"
#include "qwt_plot_panner.h"
#include "qwt_plot_magnifier.h"
#include "qwt_plot_canvas.h"
#include "qwt_plot.h"
#include <qwt_scale_map.h>
#include <qwt_text.h>
#include <QMouseEvent>
#include <QWheelEvent>
#include <QPen>
#include <boost/format.hpp>
#include <cmath>
#include <iostream>

/**
 * Only the time is zoomed. With the wheel, the time under the mouse does not move.
 */
class EProPlotZoomer::TimeMagnifier : public QwtPlotMagnifier
{
public:
	TimeMagnifier(QwtPlotCanvas* pCanvas, EProPlotZoomer* pZoomer)
		: QwtPlotMagnifier(pCanvas)
		, _pZoomer(pZoomer)
		, _wheelPosition(-1)
	{
		setMouseButton(Qt::NoButton); // Zoom when clicking Qt::RightButton disabled
		setWheelFactor(1/wheelFactor()); // Forward to zoom in, it is the opposite in Qwt
	}

protected:
	virtual void widgetWheelEvent(QWheelEvent* pEvent) override
	{
		_wheelPosition = pEvent->position().x();
		QwtPlotMagnifier::widgetWheelEvent(pEvent);
		_wheelPosition = -1;
	}

	virtual void rescale(double factor) override
	{
		if (factor<=0)
		{
			return;
		}
		const QwtScaleMap& map = plot()->canvasMap(QwtPlot::xBottom);
		const double time = _wheelPosition>=0 ? map.invTransform(_wheelPosition) : (map.s1()+map.s2())/2; // Middle with the keyboard
		plot()->setAxisScale(QwtPlot::xBottom, time-(time-map.s1())*factor, time+(map.s2()-time)*factor);
		plot()->replot();
		_pZoomer->refreshTracker();
	}

private:
	EProPlotZoomer*	_pZoomer;
	double			_wheelPosition;	///< In the canvas, negative without the wheel
};

EProPlotZoomer::EProPlotZoomer(QwtPlotCanvas* pCanvas)
	: QwtPlotZoomer( QwtPlot::xBottom, QwtPlot::yLeft, pCanvas)
	, _bModifierPressed(false)
	, _bLanesVisible(false)
{
	_plotPanner = new QwtPlotPanner(pCanvas);
	_plotPanner->setAxisEnabled(QwtPlot::xBottom, true);
	_plotPanner->setAxisEnabled(QwtPlot::yLeft, false);
	_plotPanner->setMouseButton(Qt::MiddleButton);
	_plotPanner->setEnabled(true);

	new TimeMagnifier(pCanvas, this); // Zoom with the wheel, deleted with the canvas

	setRubberBandPen(QPen(QColor(Qt::white)));
	setTrackerPen(QPen(QColor(Qt::white)));
	setTrackerMode(AlwaysOn);

	connect(this, SIGNAL(appended(const QPoint&)), this, SLOT(onPlotSelectionAppended(const QPoint&)));
	connect(this, SIGNAL(moved(const QPoint&)), this, SLOT(onPlotSelectionMoved(const QPoint&)));
}

void EProPlotZoomer::setLanesVisible(bool state)
{
	_bLanesVisible = state;
}

void EProPlotZoomer::zoom(const QRectF& rect)
{
	const QRectF current = scaleRect();
	QwtPlotZoomer::zoom(QRectF(rect.left(), current.top(), rect.width(), current.height()));
}

EProPlotZoomer::~EProPlotZoomer()
{
}

void EProPlotZoomer::widgetMousePressEvent(QMouseEvent*	pMouseEvent)
{
	QMouseEvent* pNewMouseEvent = pMouseEvent;

	switch(pMouseEvent->button())
	{
	case Qt::LeftButton:
		{
			_pressPosition = pMouseEvent->pos();
			_bModifierPressed = false;
			setRubberBandPen(QPen(QColor(Qt::white)));
			setTrackerPen(QPen(QColor(Qt::white)));

			Qt::KeyboardModifiers kbModifiers = pMouseEvent->modifiers();
			if (kbModifiers & Qt::ControlModifier)
			{
			setRubberBandPen(QPen(QColor(Qt::green)));
			setTrackerPen(QPen(QColor(Qt::green)));
				_bModifierPressed = true;
				pNewMouseEvent = new QMouseEvent(pMouseEvent->type(), pMouseEvent->pos(), pMouseEvent->button(), pMouseEvent->buttons(), Qt::NoModifier);
			}
			else
			{
				emit leftMouseClicked(pMouseEvent->pos());
			}
			QwtPlotZoomer::widgetMousePressEvent(pNewMouseEvent);
			break;
		}

	case Qt::RightButton:
		{
			break;
		}

	default:
		{
			break;
		}
	}
}

void EProPlotZoomer::widgetMouseReleaseEvent(QMouseEvent* pMouseEvent)
{
	QMouseEvent* pNewMouseEvent = pMouseEvent;

	switch(pMouseEvent->button())
	{
	case Qt::LeftButton:
		{

			setRubberBandPen(QPen(QColor(Qt::white)));
			setTrackerPen(QPen(QColor(Qt::white)));
			_rect.first = 0;
			_rect.second = 0;

			Qt::KeyboardModifiers kbModifiers = pMouseEvent->modifiers();
			if (kbModifiers & Qt::ControlModifier)
			{
				_bModifierPressed = true;
				pNewMouseEvent = new QMouseEvent(pMouseEvent->type(), pMouseEvent->pos(), pMouseEvent->button(), pMouseEvent->buttons(), Qt::NoModifier);
			}
			emit inRectSelection(false);
			QwtPlotZoomer::widgetMouseReleaseEvent(pNewMouseEvent);

			const int MAX_MOVE = 3; // The user is not measuring a zone
			if (kbModifiers==Qt::NoModifier && (pMouseEvent->pos()-_pressPosition).manhattanLength()<=MAX_MOVE)
			{
				emit leftMouseReleased(pMouseEvent->pos());
			}
			break;
		}
	case Qt::RightButton:
		{
			break;
		}
	case Qt::MiddleButton:
		{
			break;
		}
	default:
		{
			break;
		}
	}
}

void EProPlotZoomer::widgetMouseDoubleClickEvent(QMouseEvent* pMouseEvent)
{
	if (pMouseEvent->button()==Qt::LeftButton && pMouseEvent->modifiers()==Qt::NoModifier)
	{
		_pressPosition = QPoint(-1000, -1000); // The next release is not a click
		emit leftMouseDoubleClicked(pMouseEvent->pos());
	}
}

bool EProPlotZoomer::accept(QPolygon&	polygon) const
{
	if (_bModifierPressed)
	{
		return QwtPlotZoomer::accept(polygon);
	}

	_bModifierPressed = false;
	return false;
}

void EProPlotZoomer::widgetKeyPressEvent(QKeyEvent*	pKeyEvent)
{
	Qt::KeyboardModifiers kbModifiers = pKeyEvent->modifiers();
	if (kbModifiers & Qt::ControlModifier)
	{
			setRubberBandPen(QPen(QColor(Qt::green)));
			setTrackerPen(QPen(QColor(Qt::green)));
		_bModifierPressed = true;
	}
}

void EProPlotZoomer::widgetKeyReleaseEvent(QKeyEvent*	pKeyEvent)
{
	_bModifierPressed = false;
	setRubberBandPen(QPen(QColor(Qt::white)));
	setTrackerPen(QPen(QColor(Qt::white)));
	QwtPlotZoomer::widgetKeyReleaseEvent(pKeyEvent);
}

QwtText EProPlotZoomer::trackerText(const QPoint& pointInPixel) const
{
	boost::format fmtMsg("%.1f (ms), %.1f (unit)");
	const QPointF& point = invTransform(pointInPixel);
	std::string szPoint;
	if (_bLanesVisible)
	{
		const double value = _laneValueProvider ? _laneValueProvider(pointInPixel) : -1;
		szPoint = value>=0 ? (fmtMsg%point.x()%value).str() : (boost::format("%.1f (ms)")%point.x()).str();
	}
	else
	{
		szPoint = (fmtMsg%point.x()%point.y()).str();
	}

	if (_bModifierPressed)
	{
		return QwtText(szPoint.c_str());
	}
	else
	{
		if (_rect.first==0 && _rect.second==0)
		{
			const QString szPosition(szPoint.c_str());
			const QString szInfo = _infoProvider ? _infoProvider(point, pointInPixel) : QString();
			if (szInfo.isEmpty())
			{
				return QwtText(szPosition);
			}

			// Displayed like a tooltip, otherwise the text is not readable over the curves
			const QString szMargin(QChar::Nbsp);
			const QString szText = szMargin + (szPosition + "\n" + szInfo).replace("\n", szMargin + "\n" + szMargin) + szMargin;
			QwtText text(szText, QwtText::PlainText);
			text.setRenderFlags(Qt::AlignLeft | Qt::AlignVCenter);
			text.setBorderRadius(3);
			text.setBorderPen(QPen(QColor(120, 120, 120)));
			text.setBackgroundBrush(QColor(30, 30, 30));
			return text;
		}
		else
		{
			if (_bLanesVisible)
			{
				return QwtText((boost::format("%.1f (ms)")%_rect.first).str().c_str());
			}
			return QwtText((fmtMsg%_rect.first%_rect.second).str().c_str());
		}
	}
}

void EProPlotZoomer::onPlotSelectionAppended(const QPoint& pointInPixel)
{
	if (_plotSelectionPoints.size()>=2)
	{
		_plotSelectionPoints.clear();
	}
	_plotSelectionPoints.push_back(invTransform(pointInPixel));
}

void EProPlotZoomer::onPlotSelectionMoved(const QPoint& pointInPixel)
{
	if (_plotSelectionPoints.size()==2)
	{
		const QPointF& p1 = _plotSelectionPoints[0];
		const QPointF& p2 = invTransform(pointInPixel);

		_rect.first = int(std::abs(p2.x()-p1.x()));
		_rect.second = int(std::abs(p2.y()-p1.y()));
	}
	else
	{
		_rect.first = 0;
		_rect.second = 0;
	}
	emit inRectSelection(true);
}
