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
#include "SongBarStrip.h"
#include "ChartView.h"

#include <QtGui/QHelpEvent>
#include <QtGui/QPainter>
#include <QtWidgets/QToolTip>

#include <algorithm>

namespace
{
	const int CELL_HEIGHT = 16;
	const double MAX_CELL_WIDTH = 14;
	const int LEGEND_CELL = 10;
}

SongBarStrip::SongBarStrip(QWidget* pParent):QWidget(pParent)
{
	setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
}

void SongBarStrip::setHardSpots(const SongHardSpots& spots)
{
	_spots = spots;
	updateGeometry();
	update();
}

QSize SongBarStrip::sizeHint() const
{
	// Bar numbers, the bars, the names of the parts, the legend
	return QSize(300, 3*fontMetrics().height()+CELL_HEIGHT+12);
}

QSize SongBarStrip::minimumSizeHint() const
{
	return QSize(120, sizeHint().height());
}

double SongBarStrip::getCellWidth() const
{
	return _spots.barCounts.empty() ? 0 : std::min(MAX_CELL_WIDTH, double(width())/_spots.barCounts.size());
}

int SongBarStrip::getCellTop() const
{
	return fontMetrics().height()+3;
}

int SongBarStrip::getBarAt(const QPoint& position) const
{
	const double cellWidth = getCellWidth();
	const int top = getCellTop();
	if (cellWidth<=0 || position.x()<0 || position.y()<top-2 || position.y()>top+CELL_HEIGHT+2)
	{
		return 0;
	}
	const int bar = int(position.x()/cellWidth)+1;
	return bar<=int(_spots.barCounts.size()) ? bar : 0;
}

bool SongBarStrip::event(QEvent* pEvent)
{
	if (pEvent->type()==QEvent::ToolTip)
	{
		const QHelpEvent* pHelp = static_cast<QHelpEvent*>(pEvent);
		const int bar = getBarAt(pHelp->pos());
		if (bar<=0)
		{
			QToolTip::hideText();
			pEvent->ignore();
		}
		else
		{
			QToolTip::showText(pHelp->globalPos(), _spots.getBarText(bar), this);
		}
		return true;
	}
	return QWidget::event(pEvent);
}

void SongBarStrip::paintEvent(QPaintEvent*)
{
	const int barCount = int(_spots.barCounts.size());
	if (barCount==0)
	{
		return;
	}
	QPainter painter(this);
	const QFontMetrics metrics = fontMetrics();
	const bool bDark = palette().color(QPalette::Window).lightness()<128;
	const QColor ink = palette().color(QPalette::WindowText);
	QColor secondary = ink;
	secondary.setAlpha(165);
	const double cellWidth = getCellWidth();
	const int top = getCellTop();
	const int gap = cellWidth>=4 ? 1 : 0;
	const auto getX = [cellWidth](int bar) {return qRound((bar-1)*cellWidth);}; // Left of the bar, from 1

	// The bars. In a long song several bars share a pixel: the one with the most errors is seen
	std::vector<int> levels(size_t(std::max(1, getX(barCount+1)+1)), -1);
	for (int bar=1; bar<=barCount; ++bar)
	{
		const int left = getX(bar);
		const int right = std::min(int(levels.size()), left+std::max(1, getX(bar+1)-left-gap));
		for (int x=std::max(0, left); x<right; ++x)
		{
			levels[size_t(x)] = std::max(levels[size_t(x)], _spots.getLevel(bar));
		}
	}
	painter.setPen(Qt::NoPen);
	for (size_t x=0; x<levels.size();)
	{
		size_t end = x+1;
		while (end<levels.size() && levels[end]==levels[x])
		{
			++end;
		}
		if (levels[x]>=0)
		{
			painter.setBrush(ChartView::getLevelColor(levels[x], bDark));
			painter.drawRect(int(x), top, int(end-x), CELL_HEIGHT);
		}
		x = end;
	}

	// The hard spots: a line over their bars, and the number of their first bar. In the order of the song
	std::vector<SongHardSpots::Spot> spots = _spots.spots;
	std::sort(spots.begin(), spots.end(), [](const SongHardSpots::Spot& left, const SongHardSpots::Spot& right) {return left.firstBar<right.firstBar;});
	int textEnd = -100;
	for (const SongHardSpots::Spot& spot : spots)
	{
		const int left = getX(spot.firstBar);
		const int right = std::max(left+2, getX(spot.lastBar+1)-gap);
		painter.setPen(Qt::NoPen);
		painter.setBrush(ink);
		painter.drawRect(left, top-3, right-left, 2);
		const QString text = QString::number(spot.firstBar);
		const int textWidth = metrics.horizontalAdvance(text);
		const int textLeft = std::min(std::max(0, (left+right-textWidth)/2), width()-textWidth);
		if (textLeft>textEnd+3)
		{
			painter.setPen(ink);
			painter.drawText(QRect(textLeft, 0, textWidth+1, metrics.height()), Qt::AlignLeft|Qt::AlignVCenter, text);
			textEnd = textLeft+textWidth;
		}
	}

	// The parts of the song: a mark where each one begins, its name if there is room
	const int namesTop = top+CELL_HEIGHT+3;
	textEnd = -100;
	for (size_t i=0; i<_spots.sections.size(); ++i)
	{
		const SongHardSpots::Section& section = _spots.sections[i];
		if (section.firstBar>barCount)
		{
			continue;
		}
		const int left = getX(section.firstBar);
		painter.setPen(Qt::NoPen);
		painter.setBrush(secondary);
		painter.drawRect(left, top+CELL_HEIGHT, 1, 4);
		const int textWidth = metrics.horizontalAdvance(section.name);
		if (left>textEnd+6 && left+textWidth<=width())
		{
			painter.setPen(secondary);
			painter.drawText(QRect(left+3, namesTop, textWidth+1, metrics.height()), Qt::AlignLeft|Qt::AlignVCenter, section.name);
			textEnd = left+3+textWidth;
		}
	}

	// What the colors mean
	const int legendTop = namesTop+metrics.height()+4;
	int x = 0;
	painter.setPen(secondary);
	const QString none = tr("No error");
	painter.drawText(QRect(x, legendTop, metrics.horizontalAdvance(none)+1, metrics.height()), Qt::AlignLeft|Qt::AlignVCenter, none);
	x += metrics.horizontalAdvance(none)+6;
	painter.setPen(Qt::NoPen);
	for (int level=0; level<=SongHardSpots::MAX_LEVEL; ++level)
	{
		painter.setBrush(ChartView::getLevelColor(level, bDark));
		painter.drawRect(x, legendTop+(metrics.height()-LEGEND_CELL)/2, LEGEND_CELL, LEGEND_CELL);
		x += LEGEND_CELL+2;
	}
	painter.setPen(secondary);
	painter.drawText(QRect(x+4, legendTop, width()-x-4, metrics.height()), Qt::AlignLeft|Qt::AlignVCenter, tr("Errors in each of your %1 attempts").arg(_spots.attemptCount));
}
