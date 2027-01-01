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
#include "GroupFrame.h"

#include <QtGui/QPainter>
#include <QtWidgets/QLabel>
#include <QtWidgets/QVBoxLayout>

namespace
{
	QColor getLineColor(const QPalette& palette)
	{
		QColor color = palette.color(QPalette::WindowText);
		color.setAlpha(40);
		return color;
	}
}

GroupFrame::GroupFrame(QWidget* pParent): QWidget(pParent)
{
}

QVBoxLayout* GroupFrame::add(QVBoxLayout* pLayout, const char* szName, const QString& title, int stretch)
{
	GroupFrame* pFrame = new GroupFrame(pLayout->parentWidget());
	pFrame->setObjectName(szName);
	QVBoxLayout* pFrameLayout = new QVBoxLayout(pFrame);
	pFrameLayout->setContentsMargins(8, 7, 8, 7);
	if (!title.isEmpty())
	{
		QLabel* pTitle = new QLabel(title, pFrame);
		QFont font = pTitle->font();
		font.setBold(true);
		pTitle->setFont(font);
		pFrameLayout->addWidget(pTitle);
	}
	pLayout->addWidget(pFrame, stretch);
	return pFrameLayout;
}

void GroupFrame::paintEvent(QPaintEvent*)
{
	QPainter painter(this);
	painter.setRenderHint(QPainter::Antialiasing);
	painter.setPen(getLineColor(palette()));
	painter.setBrush(palette().base());
	painter.drawRoundedRect(QRectF(rect()).adjusted(0.5, 0.5, -0.5, -0.5), 5, 5);
}

GroupLine::GroupLine(QWidget* pParent): QWidget(pParent)
{
	setOrientation(Qt::Horizontal);
}

void GroupLine::setOrientation(Qt::Orientation orientation)
{
	const int thickness = 5;
	const bool bHorizontal = orientation==Qt::Horizontal;
	_orientation = orientation;
	setMinimumSize(bHorizontal ? QSize(0, thickness) : QSize(thickness, 0));
	setMaximumSize(bHorizontal ? QSize(QWIDGETSIZE_MAX, thickness) : QSize(thickness, QWIDGETSIZE_MAX));
	update();
}

void GroupLine::paintEvent(QPaintEvent*)
{
	QPainter painter(this);
	painter.fillRect(_orientation==Qt::Horizontal ? QRect(0, height()/2, width(), 1) : QRect(width()/2, 0, 1, height()), getLineColor(palette()));
}
