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

#include "ToggleSwitch.h"

#include <QtGui/QGuiApplication>
#include <QtGui/QPainter>
#include <QtGui/QPalette>

namespace
{
	const QSizeF TRACK_SIZE(32, 16);
	const int MARGIN(3); // For the focus
}

ToggleSwitch::ToggleSwitch(QWidget* pParent):QCheckBox(pParent)
{
	setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
}

QSize ToggleSwitch::sizeHint() const
{
	return QSize(int(TRACK_SIZE.width())+2*MARGIN, int(TRACK_SIZE.height())+2*MARGIN);
}

bool ToggleSwitch::hitButton(const QPoint& position) const
{
	return rect().contains(position);
}

QRectF ToggleSwitch::getTrack() const
{
	QRectF result(QPointF(0, 0), TRACK_SIZE);
	result.moveCenter(QRectF(rect()).center());
	return result;
}

void ToggleSwitch::paintEvent(QPaintEvent*)
{
	// The style changes some colors of the check boxes, like the base
	const QPalette& colors = QGuiApplication::palette();
	const QColor text = colors.color(QPalette::Active, QPalette::WindowText);
	QColor color = isChecked()?colors.color(QPalette::Active, QPalette::Accent):text;
	if (!isChecked())
	{
		color.setAlphaF(underMouse()?0.5f:0.4f);
	}
	const QRectF track = getTrack();

	QPainter painter(this);
	painter.setRenderHint(QPainter::Antialiasing);
	painter.setOpacity(isEnabled()?1.:0.4);
	painter.setPen(Qt::NoPen);
	painter.setBrush(color);
	painter.drawRoundedRect(track, track.height()/2, track.height()/2);

	const qreal radius = track.height()/2-2.5;
	const qreal offset = track.height()/2;
	painter.setBrush(Qt::white);
	painter.drawEllipse(QPointF(isChecked()?track.right()-offset:track.left()+offset, track.center().y()), radius, radius);

	if (hasFocus())
	{
		painter.setBrush(Qt::NoBrush);
		painter.setPen(QPen(text, 1));
		const QRectF focus = track.adjusted(-2, -2, 2, 2);
		painter.drawRoundedRect(focus, focus.height()/2, focus.height()/2);
	}
}
