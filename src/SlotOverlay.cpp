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

#include "SlotOverlay.h"

#include <QtCore/QTimer>
#include <QtGui/QGuiApplication>
#include <QtGui/QPainter>
#include <QtGui/QScreen>

SlotOverlay::SlotOverlay():
	QLabel(NULL, Qt::ToolTip | Qt::FramelessWindowHint | Qt::WindowStaysOnTopHint | Qt::WindowTransparentForInput | Qt::WindowDoesNotAcceptFocus),
	_pTimer(new QTimer(this))
{
	setAttribute(Qt::WA_ShowWithoutActivating);
	setAttribute(Qt::WA_TranslucentBackground);
	setTextFormat(Qt::PlainText); // The name of the slot is free
	setMargin(24);
	setStyleSheet("color: white;");

	QFont overlayFont(font());
	overlayFont.setPointSize(28);
	overlayFont.setBold(true);
	setFont(overlayFont);

	_pTimer->setSingleShot(true);
	_pTimer->setInterval(2000);
	connect(_pTimer, SIGNAL(timeout()), this, SLOT(hide()));
}

SlotOverlay::~SlotOverlay()
{
}

void SlotOverlay::showText(const QString& text)
{
	setText(text);
	adjustSize();

	const QRect& screen = QGuiApplication::primaryScreen()->geometry();
	move(screen.center().x()-width()/2, screen.top()+screen.height()/8);
	show();
	raise();
	_pTimer->start();
}

void SlotOverlay::paintEvent(QPaintEvent* pEvent)
{
	{
		QPainter painter(this);
		painter.setRenderHint(QPainter::Antialiasing);
		painter.setPen(Qt::NoPen);
		painter.setBrush(QColor(0, 0, 0, 190));
		painter.drawRoundedRect(rect(), 12, 12);
	}
	QLabel::paintEvent(pEvent);
}
