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
#include <QtGui/QPainter>
#include <QtGui/QPainterPath>

#include <algorithm>

namespace
{
	const int LIGHT_DURATION(450);	// ms
	const int FULL_LIGHT(120);		// ms, before the light goes down
	const int REFRESH_PERIOD(25);	// ms
	const int SPACING(6);
	const int MARGIN(4);

	QColor mix(const QColor& a, const QColor& b, float ratio)
	{
		return QColor::fromRgbF(
			a.redF()+(b.redF()-a.redF())*ratio,
			a.greenF()+(b.greenF()-a.greenF())*ratio,
			a.blueF()+(b.blueF()-a.blueF())*ratio);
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
	_hits.assign(cells.size(), Hit{0, QColor(), QElapsedTimer()}); // The pads may have been moved
	update();
}

void PadMonitor::hit(int cell, int velocity, const QColor& color)
{
	Hit& rHit = _hits[cell];
	rHit.velocity = velocity;
	rHit.color = color;
	rHit.timer.start();
	if (isVisible() && !_pTimer->isActive())
	{
		_pTimer->start();
	}
	update();
}

float PadMonitor::getLight(int cell) const
{
	const Hit& hit = _hits[cell];
	if (hit.velocity<=0)
	{
		return 0;
	}
	const float ratio = float(hit.timer.elapsed()-FULL_LIGHT)/(LIGHT_DURATION-FULL_LIGHT);
	return 1-std::max(0.f, std::min(1.f, ratio));
}

int PadMonitor::getVelocity(int cell) const
{
	return getLight(cell)>0 ? _hits[cell].velocity : 0;
}

void PadMonitor::onTimeout()
{
	bool bLight = false;
	for (int i=0; i<int(_cells.size()); ++i)
	{
		bLight = bLight || getLight(i)>0;
	}
	if (!bLight)
	{
		_pTimer->stop();
	}
	update();
}

QSize PadMonitor::sizeHint() const
{
	return QSize(int(_cells.size())*80, 2*fontMetrics().height()+10+2*MARGIN);
}

QSize PadMonitor::minimumSizeHint() const
{
	return QSize(1, sizeHint().height());
}

void PadMonitor::paintEvent(QPaintEvent*)
{
	if (_cells.empty())
	{
		return;
	}

	QPainter painter(this);
	painter.setRenderHint(QPainter::Antialiasing);
	const QColor background = palette().color(QPalette::Base);
	const QColor text = palette().color(QPalette::WindowText);
	const qreal width = (this->width()-2*MARGIN-SPACING*qreal(_cells.size()-1))/_cells.size();
	for (int i=0; i<int(_cells.size()); ++i)
	{
		const Cell& cell = _cells[i];
		const float light = getLight(i);
		const QRectF rect(MARGIN+i*(width+SPACING), MARGIN, width, height()-2*MARGIN);
		QPainterPath path;
		path.addRoundedRect(rect, 6, 6);

		const QColor color = light>0 ? mix(background, _hits[i].color, light) : background;
		painter.fillPath(path, color);

		// Color of the pad
		painter.save();
		painter.setClipPath(path);
		painter.fillRect(QRectF(rect.left(), rect.bottom()-3, rect.width(), 3), cell.color);
		painter.restore();
		painter.setPen(QPen(QColor(128, 128, 128, 90), 1));
		painter.drawPath(path);

		painter.setPen(light>0 ? (color.lightness()>128 ? Qt::black : Qt::white) : text);
		const QRectF textRect = rect.adjusted(3, 2, -3, -5);
		const QString name = fontMetrics().elidedText(cell.name, Qt::ElideRight, int(textRect.width()));
		if (light>0)
		{
			painter.drawText(textRect, Qt::AlignHCenter|Qt::AlignTop, name);
			QFont font = this->font();
			font.setBold(true);
			painter.setFont(font);
			painter.drawText(textRect, Qt::AlignHCenter|Qt::AlignBottom, QString::number(_hits[i].velocity));
			painter.setFont(this->font());
		}
		else
		{
			painter.drawText(textRect, Qt::AlignCenter, name);
		}
	}
}
