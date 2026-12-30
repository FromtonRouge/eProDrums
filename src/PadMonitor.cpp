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

#include "PadMonitor.h"

#include <QtCore/QTimer>
#include <QtGui/QPaintEvent>
#include <QtGui/QPainter>
#include <QtGui/QPainterPath>

#include <algorithm>

namespace
{
	const int MAX_VELOCITY(127);
	const int HOLD_DURATION(80);	// ms, before the gauge goes down
	const int FALL_DURATION(400);	// ms, from the top to the bottom
	const int REFRESH_PERIOD(25);	// ms
	const int SPACING(6);
	const int MARGIN(4);
	const float GAUGE_COLOR(0.85f);	// Part of the color of the hit in the gauge
	const int FLASH_DURATION(120);	// ms
	const float FLASH_LIGHT(0.4f);	// Part of white in the gauge at the hit
	const int CLIP_HEIGHT(3);
	const QColor CLIP_COLOR(235, 40, 40);

	/// @param ratio Part of the second color
	QColor mix(const QColor& first, const QColor& second, float ratio)
	{
		return QColor::fromRgbF(
			first.redF()+(second.redF()-first.redF())*ratio,
			first.greenF()+(second.greenF()-first.greenF())*ratio,
			first.blueF()+(second.blueF()-first.blueF())*ratio);
	}
}

PadMonitor::PadMonitor(QWidget* pParent):QWidget(pParent),
	_pTimer(new QTimer(this))
{
	setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
	_pTimer->setInterval(REFRESH_PERIOD);
	connect(_pTimer, &QTimer::timeout, this, &PadMonitor::onTimeout);
}

void PadMonitor::setCells(const Cells& cells)
{
	if (_cells==cells)
	{
		return;
	}
	_cells = cells;
	_hits.assign(cells.size(), Hit{0, QColor(), QElapsedTimer(), QElapsedTimer()}); // The pads may have been moved
	update();
}

void PadMonitor::hit(int cell, int velocity, const QColor& color)
{
	Hit& rHit = _hits[cell];
	rHit.velocity = velocity;
	rHit.color = color;
	rHit.timer.start();
	if (velocity>=MAX_VELOCITY)
	{
		rHit.clipTimer.start();
	}
	if (isVisible() && !window()->isMinimized() && !_pTimer->isActive()) // Nothing is drawn in a minimized window
	{
		_pTimer->start();
	}
	update(getRect(cell).adjusted(-1, -1, 1, 1).toAlignedRect());
}

float PadMonitor::getLevel(int velocity, qint64 elapsed)
{
	const float level = std::min(velocity, MAX_VELOCITY)-float(std::max<qint64>(0, elapsed-HOLD_DURATION))*MAX_VELOCITY/FALL_DURATION;
	return std::max(0.f, level);
}

float PadMonitor::getFlash(qint64 elapsed)
{
	return std::max(0.f, 1-float(elapsed)/FLASH_DURATION);
}

float PadMonitor::getLevel(int cell) const
{
	const Hit& hit = _hits[cell];
	return hit.velocity>0 ? getLevel(hit.velocity, hit.timer.elapsed()) : 0;
}

bool PadMonitor::isClipped(int cell) const
{
	const Hit& hit = _hits[cell];
	return hit.clipTimer.isValid() && hit.clipTimer.elapsed()<CLIP_DURATION;
}

int PadMonitor::getVelocity(int cell) const
{
	return getLevel(cell)>0 ? _hits[cell].velocity : 0;
}

void PadMonitor::showEvent(QShowEvent* pEvent)
{
	_pTimer->start(); // It stops if no gauge moves
	QWidget::showEvent(pEvent);
}

void PadMonitor::hideEvent(QHideEvent* pEvent)
{
	_pTimer->stop(); // Also when the window is minimized
	QWidget::hideEvent(pEvent);
}

QRectF PadMonitor::getRect(int cell) const
{
	const qreal width = (this->width()-2*MARGIN-SPACING*qreal(_cells.size()-1))/_cells.size();
	return QRectF(MARGIN+cell*(width+SPACING), MARGIN, width, height()-2*MARGIN);
}

void PadMonitor::onTimeout()
{
	bool bMoving = false;
	for (int i=0; i<int(_cells.size()); ++i)
	{
		Hit& rHit = _hits[i];
		bool bChanged = false;
		if (rHit.velocity>0)
		{
			bChanged = true;
			if (getLevel(i)>0)
			{
				bMoving = true;
			}
			else
			{
				rHit.velocity = 0; // Drawn empty one last time
			}
		}
		if (rHit.clipTimer.isValid())
		{
			if (isClipped(i))
			{
				bMoving = true; // Nothing to draw meanwhile
			}
			else
			{
				rHit.clipTimer.invalidate();
				bChanged = true;
			}
		}
		if (bChanged)
		{
			update(getRect(i).adjusted(-1, -1, 1, 1).toAlignedRect());
		}
	}
	if (!bMoving)
	{
		_pTimer->stop();
	}
}

QSize PadMonitor::sizeHint() const
{
	return QSize(int(_cells.size())*80, 2*fontMetrics().height()+10+2*MARGIN);
}

QSize PadMonitor::minimumSizeHint() const
{
	return QSize(1, sizeHint().height());
}

void PadMonitor::paintEvent(QPaintEvent* pEvent)
{
	if (_cells.empty())
	{
		return;
	}

	QPainter painter(this);
	painter.setRenderHint(QPainter::Antialiasing);
	const QColor background = palette().color(QPalette::Base);
	const QColor text = palette().color(QPalette::WindowText);
	QFont bold = font();
	bold.setBold(true);
	for (int i=0; i<int(_cells.size()); ++i)
	{
		const QRectF rect = getRect(i);
		if (!rect.adjusted(-1, -1, 1, 1).intersects(pEvent->rect()))
		{
			continue;
		}
		const Cell& cell = _cells[i];
		const float level = getLevel(i);
		// Almost the color of the hit: the line of the pad stays visible under it, in the light theme and in the dark one. Lighter just after the hit
		const QColor gaugeColor = level>0 ? mix(background, _hits[i].color, GAUGE_COLOR) : QColor();
		const QColor flashColor = level>0 ? mix(gaugeColor, Qt::white, FLASH_LIGHT*getFlash(_hits[i].timer.elapsed())) : QColor();
		QPainterPath path;
		path.addRoundedRect(rect, 6, 6);
		painter.fillPath(path, background);

		// The gauge, then the color of the pad
		const qreal gaugeHeight = rect.height()*level/MAX_VELOCITY;
		const QRectF gauge(rect.left(), rect.bottom()-gaugeHeight, rect.width(), gaugeHeight);
		painter.save();
		painter.setClipPath(path);
		if (level>0)
		{
			painter.fillRect(gauge, flashColor);
		}
		painter.fillRect(QRectF(rect.left(), rect.bottom()-3, rect.width(), 3), cell.color);
		if (isClipped(i))
		{
			// Apart from the gauge, which can be red too
			painter.fillRect(QRectF(rect.left(), rect.top(), rect.width(), CLIP_HEIGHT+1), background);
			painter.fillRect(QRectF(rect.left(), rect.top(), rect.width(), CLIP_HEIGHT), CLIP_COLOR);
		}
		painter.restore();
		painter.setPen(QPen(QColor(128, 128, 128, 90), 1));
		painter.drawPath(path);

		const QRectF textRect = rect.adjusted(3, 2, -3, -5);
		const QString name = fontMetrics().elidedText(cell.name, Qt::ElideRight, int(textRect.width()));
		if (level<=0)
		{
			painter.setPen(text);
			painter.drawText(textRect, Qt::AlignCenter, name);
			continue;
		}

		// The name and the velocity are readable over the gauge and over the rest of the pad
		const QString velocity = QString::number(_hits[i].velocity);
		const QRectF parts[] = {QRectF(rect.topLeft(), gauge.topRight()), gauge};
		const QColor colors[] = {text, qGray(gaugeColor.rgb())>140 ? QColor(Qt::black) : QColor(Qt::white)}; // A green or a yellow is light. The same during the flash
		for (int part=0; part<2; ++part)
		{
			painter.save();
			painter.setClipRect(parts[part]);
			painter.setPen(colors[part]);
			painter.drawText(textRect, Qt::AlignHCenter|Qt::AlignTop, name);
			painter.setFont(bold);
			painter.drawText(textRect, Qt::AlignHCenter|Qt::AlignBottom, velocity);
			painter.restore();
		}
	}
}
