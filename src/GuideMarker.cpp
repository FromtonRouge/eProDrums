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

#include "GuideMarker.h"

#include <QtCore/QEvent>
#include <QtCore/QTimer>
#include <QtGui/QPainter>
#include <QtGui/QPainterPath>
#include <QtWidgets/QApplication>

#include <cmath>

namespace
{
	const int MOVE_TIME = 320;		// ms
	const int MOVE_PERIOD = 16;
	const int BEAT_PERIOD = 50;		// The beat is slow: 20 images in a second are enough
	const double BEAT_LENGTH = 1500;
	const int BEAT_SIZE = 400;		// Width plus height of a mark, in pixels, drawn at each period
	const double WAVE_LENGTH = 1200;
	const double POINT_HOLE = 30;	// Radius of the light around a point
	const double APPEAR_MARGIN = 16;
	const int VEIL_ALPHA = 105;
	const QColor PAPER_COLOR(0, 103, 192);
	const double PI = 3.14159265358979;
	bool bAnimated = true;

	double ease(double x)
	{
		x = qBound(0., x, 1.);
		return x*x*(3-2*x);
	}

	double mix(double from, double to, double x) {return from+(to-from)*x;}

	QRectF mix(const QRectF& from, const QRectF& to, double x)
	{
		return QRectF(QPointF(mix(from.left(), to.left(), x), mix(from.top(), to.top(), x)), QPointF(mix(from.right(), to.right(), x), mix(from.bottom(), to.bottom(), x)));
	}

	bool isSingle(GuideTarget::Shape shape) {return shape==GuideTarget::FRAME || shape==GuideTarget::PANEL || shape==GuideTarget::ZONE || shape==GuideTarget::POINT;}

	QRectF getRing(const QRectF& rect)
	{
		const double radius = qMax(9., qMax(rect.width(), rect.height())/2+5);
		return QRectF(rect.center()-QPointF(radius, radius), QSizeF(2*radius, 2*radius));
	}
}

GuideMarker::GuideMarker(QWidget* pHost):
	QWidget(pHost),
	_bDim(false),
	_bWasDim(false),
	_change(APPEAR),
	_pTimer(new QTimer(this))
{
	setProperty(GuideTarget::OWN_PROPERTY, true);
	setAttribute(Qt::WA_TransparentForMouseEvents);
	setAttribute(Qt::WA_NoSystemBackground);
	setFocusPolicy(Qt::NoFocus);
	setGeometry(pHost->rect());
	pHost->installEventFilter(this);
	connect(_pTimer, &QTimer::timeout, this, &GuideMarker::onTimer);
	_beatClock.start();
	raise();
	show();
}

GuideMarker::~GuideMarker()
{
}

void GuideMarker::setAnimated(bool state)
{
	bAnimated = state;
}

bool GuideMarker::isMoving() const
{
	return bAnimated && _change!=FOLLOW && _moveClock.isValid() && _moveClock.elapsed()<MOVE_TIME;
}

QRectF GuideMarker::getRect(const GuideTarget::Place& place)
{
	const QRectF bounds = place.getBounds();
	return place.shape==GuideTarget::POINT ? QRectF(bounds.center()-QPointF(POINT_HOLE, POINT_HOLE), QSizeF(2*POINT_HOLE, 2*POINT_HOLE)) : bounds.adjusted(-4, -4, 4, 4);
}

double GuideMarker::getRadius(const GuideTarget::Place& place)
{
	return place.shape==GuideTarget::POINT ? POINT_HOLE : place.shape==GuideTarget::ZONE ? 4 : 7;
}

QColor GuideMarker::getStyleColor(const QString& style, bool bPaper)
{
	const QPalette palette = QApplication::palette();
	const bool bDark = !bPaper && palette.color(QPalette::Window).lightness()<128;
	return style=="success" ? (bDark ? QColor(85, 205, 120) : QColor(25, 140, 65)) : style=="warning" ? (bDark ? QColor(255, 185, 75) : QColor(205, 120, 0))
		: style=="error" ? (bDark ? QColor(255, 110, 105) : QColor(205, 45, 45)) : bPaper ? PAPER_COLOR : palette.color(QPalette::Highlight);
}

void GuideMarker::setPlace(const GuideTarget::Place& place, bool bDim, Change change, const QString& style)
{
	if (change==FOLLOW && place==_to && bDim==_bDim && style==_style)
	{
		return;
	}
	_style = style;
	if (change!=FOLLOW)
	{
		// From what is displayed now, even in the middle of a move
		GuideTarget::Place current = _to;
		if (isMoving() && isSingle(_from.shape) && isSingle(_to.shape))
		{
			current.rects = {mix(getRect(_from), getRect(_to), ease(_moveClock.elapsed()/double(MOVE_TIME))).adjusted(4, 4, -4, -4)};
		}
		_from = change==MOVE ? current : GuideTarget::Place();
		_bWasDim = change==MOVE && _bDim;
		_change = change;
		_moveClock.start();
	}
	_to = place;
	_bDim = bDim;
	_veilRect = QRectF(); // Rings have no rectangle of their own
	raise();
	update();
	_pTimer->start(isMoving() ? MOVE_PERIOD : BEAT_PERIOD);
}

QRegion GuideMarker::getBeatRegion() const
{
	QRegion region;
	if (_to.shape==GuideTarget::POINT)
	{
		region = getRect(_to).adjusted(-12, -12, 12, 12).toAlignedRect();
	}
	else if (_to.shape==GuideTarget::FRAME || _to.shape==GuideTarget::PANEL)
	{
		// Only the line of the frame and its glow
		const QRect rect = getRect(_to).toAlignedRect();
		region = QRegion(rect.adjusted(-10, -10, 10, 10))-QRegion(rect.adjusted(8, 8, -8, -8));
	}
	else if (_to.shape==GuideTarget::FRAMES)
	{
		for (const QRectF& frame : _to.rects)
		{
			const QRect rect = frame.adjusted(-4, -4, 4, 4).toAlignedRect();
			region += QRegion(rect.adjusted(-10, -10, 10, 10))-QRegion(rect.adjusted(8, 8, -8, -8));
		}
	}
	return region;
}

void GuideMarker::onTimer()
{
	if (isMoving())
	{
		update();
		return;
	}
	const QRegion region = getBeatRegion();
	// The frame of a whole panel is long to draw: its beat has less images
	const QRect bounds = region.boundingRect();
	const int period = BEAT_PERIOD*qBound(1, (bounds.width()+bounds.height())/BEAT_SIZE, 4);
	if (_pTimer->interval()!=period)
	{
		_pTimer->setInterval(period);
		update(); // Last image of the move
	}
	if (region.isEmpty() || !bAnimated)
	{
		_pTimer->stop(); // Rings and zones do not beat
	}
	else
	{
		update(region);
	}
}

bool GuideMarker::eventFilter(QObject* pWatched, QEvent* pEvent)
{
	if (pWatched==parentWidget() && pEvent->type()==QEvent::Resize)
	{
		setGeometry(parentWidget()->rect());
	}
	else if (pWatched==parentWidget() && pEvent->type()==QEvent::ChildAdded)
	{
		QTimer::singleShot(0, this, [this]() {raise();});
	}
	return QWidget::eventFilter(pWatched, pEvent);
}

void GuideMarker::paintEvent(QPaintEvent*)
{
	if (_to.shape==GuideTarget::NONE)
	{
		return;
	}
	QPainter painter(this);
	painter.setRenderHint(QPainter::Antialiasing);
	const QColor color = getStyleColor(_style, _to.bPaper);
	const double t = isMoving() ? _moveClock.elapsed()/double(MOVE_TIME) : 1;
	const double x = ease(t);
	const bool bMorph = _change==MOVE && isSingle(_from.shape) && isSingle(_to.shape);
	const bool bAppear = !bMorph; // Also for rings: the old ones disappear, the new ones appear
	const double beat = bAnimated ? 0.5+0.5*std::sin(2*PI*_beatClock.elapsed()/BEAT_LENGTH) : 0.5;

	// Frame or hole which glides
	const QRectF target = getRect(_to);
	QRectF rect = target;
	double radius = getRadius(_to);
	if (bMorph)
	{
		rect = mix(getRect(_from), target, x);
		radius = mix(getRadius(_from), radius, x);
	}
	else if (isSingle(_to.shape) && _to.shape!=GuideTarget::POINT)
	{
		const double margin = APPEAR_MARGIN*(1-x);
		rect = target.adjusted(-margin, -margin, margin, margin);
	}

	const double veil = mix(_bWasDim ? 1 : 0, _bDim ? 1 : 0, x);
	if (veil>0.01)
	{
		// Computed again only when the hole moves: the beat redraws the same one
		if (_veilRect!=rect || _veilSize!=size())
		{
			QPainterPath holes;
			holes.setFillRule(Qt::WindingFill);
			if (isSingle(_to.shape))
			{
				holes.addRoundedRect(rect, radius, radius);
			}
			for (const QRectF& ring : _to.shape==GuideTarget::RINGS ? _to.rects : std::vector<QRectF>())
			{
				holes.addEllipse(getRing(ring).adjusted(-6, -6, 6, 6));
			}
			for (const QRectF& frame : _to.shape==GuideTarget::FRAMES ? _to.rects : std::vector<QRectF>())
			{
				holes.addRoundedRect(frame.adjusted(-4, -4, 4, 4), radius, radius);
			}
			QPainterPath all;
			all.addRect(this->rect());
			_veil = all.subtracted(holes.simplified());
			_veilRect = rect;
			_veilSize = size();
		}
		painter.fillPath(_veil, QColor(0, 0, 0, int(VEIL_ALPHA*veil)));
	}

	const auto stroke = [&painter, &color](double width, double alpha)
	{
		QColor line = color;
		line.setAlphaF(qBound(0., alpha, 1.));
		painter.setPen(QPen(line, width));
	};
	painter.setBrush(Qt::NoBrush);

	// A frame becomes a dot, or a dot becomes a frame, at the end of the move
	const bool bToPoint = _to.shape==GuideTarget::POINT;
	const bool bFromPoint = bMorph && _from.shape==GuideTarget::POINT;
	double frameAlpha = bToPoint ? (bMorph && !bFromPoint ? 1-ease((t-0.45)/0.45) : 0) : bFromPoint ? ease(t/0.5) : bAppear ? x : 1;
	const double pointAlpha = bToPoint ? (bMorph && !bFromPoint ? ease((t-0.6)/0.4) : x) : 0;
	if (_to.shape==GuideTarget::RINGS || _to.shape==GuideTarget::FRAMES)
	{
		frameAlpha = 0;
	}

	if (frameAlpha>0.01)
	{
		if (_to.shape==GuideTarget::ZONE && !bToPoint)
		{
			QColor fill = color;
			fill.setAlphaF(0.18*frameAlpha);
			painter.setBrush(fill);
			stroke(2, frameAlpha);
			painter.drawRoundedRect(rect, radius, radius);
			painter.setBrush(Qt::NoBrush);
		}
		else
		{
			stroke(9, frameAlpha*(0.06+0.10*beat));
			painter.drawRoundedRect(rect, radius, radius);
			stroke(6, frameAlpha*(0.10+0.14*beat));
			painter.drawRoundedRect(rect, radius, radius);
			stroke(_to.shape==GuideTarget::PANEL ? 3 : 2.5, frameAlpha);
			painter.drawRoundedRect(rect, radius, radius);
		}
	}

	if (pointAlpha>0.01)
	{
		const QPointF center = target.center();
		for (int i=0; i<2 && bAnimated; ++i)
		{
			const double phase = std::fmod(_beatClock.elapsed()/WAVE_LENGTH+0.5*i, 1.);
			const double wave = 9+27*phase;
			stroke(2.5, pointAlpha*0.9*std::pow(1-phase, 1.4));
			painter.drawEllipse(center, wave, wave);
		}
		painter.setPen(Qt::NoPen);
		painter.setBrush(QColor(255, 255, 255, int(255*pointAlpha)));
		painter.drawEllipse(center, 8, 8);
		QColor dot = color;
		dot.setAlphaF(pointAlpha);
		painter.setBrush(dot);
		painter.drawEllipse(center, 6, 6);
		painter.setBrush(Qt::NoBrush);
	}

	// Several frames appear together
	for (const QRectF& frame : _to.shape==GuideTarget::FRAMES ? _to.rects : std::vector<QRectF>())
	{
		const double margin = APPEAR_MARGIN*(1-x)+4;
		const QRectF one = frame.adjusted(-margin, -margin, margin, margin);
		stroke(9, x*(0.06+0.10*beat));
		painter.drawRoundedRect(one, radius, radius);
		stroke(6, x*(0.10+0.14*beat));
		painter.drawRoundedRect(one, radius, radius);
		stroke(2.5, x);
		painter.drawRoundedRect(one, radius, radius);
	}

	// Hollow rings: the note or the point stays visible
	if (_to.shape==GuideTarget::RINGS)
	{
		for (const QRectF& ring : _to.rects)
		{
			const QRectF circle = getRing(ring);
			painter.setPen(QPen(QColor(255, 255, 255, int(215*x)), 5));
			painter.drawEllipse(circle);
			stroke(3, x);
			painter.drawEllipse(circle);
		}
	}
}
