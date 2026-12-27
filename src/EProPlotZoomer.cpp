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
#include <qwt_text.h>
#include <QMouseEvent>
#include <QPen>
#include <boost/format.hpp>
#include <cmath>
#include <iostream>

EProPlotZoomer::EProPlotZoomer(QwtPlotCanvas* pCanvas)
	: QwtPlotZoomer( QwtPlot::xBottom, QwtPlot::yLeft, pCanvas)
	, _bModifierPressed(false)
	, _bTimeOnly(false)
{
	_plotPanner = new QwtPlotPanner(pCanvas);
	_plotPanner->setAxisEnabled(QwtPlot::xBottom, true);
	_plotPanner->setAxisEnabled(QwtPlot::yLeft, true);
	_plotPanner->setMouseButton(Qt::MiddleButton);
	_plotPanner->setEnabled(true);

	// Plot magnifier, allow zooming by wheel
	_pPlotMagnifier = new QwtPlotMagnifier(pCanvas);
	_pPlotMagnifier->setMouseButton(Qt::NoButton); // Zoom when clicking Qt::RightButton disabled

	setRubberBandPen(QPen(QColor(Qt::white)));
	setTrackerPen(QPen(QColor(Qt::white)));
	setTrackerMode(AlwaysOn);

	connect(this, SIGNAL(appended(const QPoint&)), this, SLOT(onPlotSelectionAppended(const QPoint&)));
	connect(this, SIGNAL(moved(const QPoint&)), this, SLOT(onPlotSelectionMoved(const QPoint&)));
}

void EProPlotZoomer::setTimeOnly(bool state)
{
	_bTimeOnly = state;
	_plotPanner->setAxisEnabled(QwtPlot::yLeft, !state);
	_pPlotMagnifier->setAxisEnabled(QwtPlot::yLeft, !state);
}

void EProPlotZoomer::zoom(const QRectF& rect)
{
	QRectF result(rect);
	if (_bTimeOnly)
	{
		const QRectF current = scaleRect();
		result = QRectF(rect.left(), current.top(), rect.width(), current.height());
	}
	QwtPlotZoomer::zoom(result);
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
	if (_bTimeOnly)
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
			if (_bTimeOnly)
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
