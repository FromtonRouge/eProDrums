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
#include "ClickPatternWidget.h"

#include <QtGui/QContextMenuEvent>
#include <QtGui/QMouseEvent>
#include <QtGui/QPainter>
#include <QtWidgets/QMenu>

#include <algorithm>

static const int ROW_COUNT = 4;
static const int LABEL_WIDTH = 16;
static const int HEADER_HEIGHT = 16;
static const int ROW_HEIGHT = 15;
static const int FOOTER_HEIGHT = 18;
static const int MIN_CELL_WIDTH = 18;
static const int MAX_CELL_WIDTH = 64;

ClickPatternWidget::ClickPatternWidget(QWidget* pParent): QWidget(pParent),
	_dragSound(0)
{
	setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
	setToolTip(tr("Click in the grid to change the sound of a beat, click on its dot to make it silent.<br>"
		"<b>+</b> divides the beat: 2, 3 or 4 clicks.<br>"
		"Right-click to go back to the default pattern"));
}

void ClickPatternWidget::setPattern(const ClickPattern& pattern)
{
	_pattern = pattern;
	updateGeometry();
	update();
}

QColor ClickPatternWidget::getColor(char sound)
{
	switch (sound)
	{
	case 'A': return QColor(214, 92, 60);
	case 'B': return QColor(52, 120, 190);
	case 'C': return QColor(46, 140, 130);
	case 'D': return QColor(130, 90, 170);
	default: return QColor();
	}
}

int ClickPatternWidget::getClickCount() const
{
	int count = 0;
	for (const std::string& beat : _pattern.beats)
	{
		count += int(beat.size());
	}
	return count;
}

int ClickPatternWidget::getCellWidth() const
{
	return std::max(MIN_CELL_WIDTH, std::min(MAX_CELL_WIDTH, (width()-LABEL_WIDTH-1)/std::max(1, getClickCount())));
}

QSize ClickPatternWidget::minimumSizeHint() const
{
	return QSize(LABEL_WIDTH+getClickCount()*MIN_CELL_WIDTH+1, HEADER_HEIGHT+ROW_COUNT*ROW_HEIGHT+FOOTER_HEIGHT);
}

QRect ClickPatternWidget::getCellRect(int beat, int division, int row) const
{
	int column = division;
	for (int i=0; i<beat; ++i)
	{
		column += int(_pattern.beats[i].size());
	}
	const int width = getCellWidth();
	return QRect(LABEL_WIDTH+column*width, HEADER_HEIGHT+row*ROW_HEIGHT, width, ROW_HEIGHT);
}

QRect ClickPatternWidget::getDivisionRect(int beat) const
{
	const QRect first = getCellRect(beat, 0, ROW_COUNT);
	return QRect(first.left(), first.top(), first.width()*int(_pattern.beats[beat].size()), FOOTER_HEIGHT);
}

bool ClickPatternWidget::findClick(int x, int& rBeat, int& rDivision) const
{
	for (int beat=0; beat<int(_pattern.beats.size()); ++beat)
	{
		for (int division=0; division<int(_pattern.beats[beat].size()); ++division)
		{
			const QRect rect = getCellRect(beat, division, 0);
			if (x>=rect.left() && x<=rect.right())
			{
				rBeat = beat;
				rDivision = division;
				return true;
			}
		}
	}
	return false;
}

void ClickPatternWidget::setSound(int beat, int division, char sound)
{
	char& rSound = _pattern.beats[beat][division];
	if (rSound!=sound)
	{
		rSound = sound;
		update();
		emit signalChanged();
	}
}

void ClickPatternWidget::paintEvent(QPaintEvent*)
{
	QPainter painter(this);
	painter.setRenderHint(QPainter::Antialiasing);
	const QColor text = palette().color(isEnabled() ? QPalette::Active : QPalette::Disabled, QPalette::WindowText);
	QColor thin = text;
	thin.setAlpha(50);
	QColor thick = text;
	thick.setAlpha(130);

	painter.setPen(text);
	for (int row=0; row<ROW_COUNT; ++row)
	{
		painter.drawText(QRect(0, HEADER_HEIGHT+row*ROW_HEIGHT, LABEL_WIDTH-3, ROW_HEIGHT), Qt::AlignCenter, QString(QChar('A'+row)));
	}

	QFont smallFont = font();
	smallFont.setPointSizeF(std::max(6., smallFont.pointSizeF()*0.85));
	painter.setFont(smallFont);
	const int beatCount = int(_pattern.beats.size());
	for (int beat=0; beat<beatCount; ++beat)
	{
		const std::string& sounds = _pattern.beats[beat];
		const QRect footer = getDivisionRect(beat);
		painter.setPen(text);
		painter.drawText(QRect(footer.left(), 0, footer.width(), HEADER_HEIGHT), Qt::AlignCenter, QString::number(beat+1));
		painter.drawText(footer, Qt::AlignCenter, sounds.size()==1 ? QString("+") : QString(QChar(0xD7))+QString::number(sounds.size()));
		for (int division=0; division<int(sounds.size()); ++division)
		{
			const QRect top = getCellRect(beat, division, 0);
			const QColor color = getColor(sounds[division]);
			if (color.isValid())
			{
				painter.setPen(Qt::NoPen);
				painter.setBrush(color);
				painter.drawEllipse(QRectF(getCellRect(beat, division, sounds[division]-'A')).center()+QPointF(0.5, 0.5), 5, 5);
			}
			painter.setPen(division==0 ? thick : thin);
			painter.drawLine(QPointF(top.left()+0.5, HEADER_HEIGHT+0.5), QPointF(top.left()+0.5, footer.top()+0.5));
		}
	}
	if (beatCount>0)
	{
		const int right = getDivisionRect(beatCount-1).right()+1;
		painter.setPen(thick);
		painter.drawLine(QPointF(right+0.5, HEADER_HEIGHT+0.5), QPointF(right+0.5, HEADER_HEIGHT+ROW_COUNT*ROW_HEIGHT+0.5));
		for (int row=0; row<=ROW_COUNT; ++row)
		{
			const double y = HEADER_HEIGHT+row*ROW_HEIGHT+0.5;
			painter.setPen(row%ROW_COUNT==0 ? thick : thin);
			painter.drawLine(QPointF(LABEL_WIDTH+0.5, y), QPointF(right+0.5, y));
		}
	}
}

void ClickPatternWidget::mousePressEvent(QMouseEvent* pEvent)
{
	const QPoint position = pEvent->position().toPoint();
	int beat = 0;
	int division = 0;
	if (pEvent->button()!=Qt::LeftButton || !findClick(position.x(), beat, division))
	{
		return;
	}

	const int row = (position.y()-HEADER_HEIGHT)/ROW_HEIGHT;
	if (getDivisionRect(beat).contains(position))
	{
		_pattern.setDivision(beat, int(_pattern.beats[beat].size())%ClickPattern::MAX_DIVISION+1);
		updateGeometry();
		update();
		emit signalChanged();
	}
	else if (position.y()>=HEADER_HEIGHT && row<ROW_COUNT)
	{
		const char sound = char('A'+row);
		_dragSound = _pattern.beats[beat][division]==sound ? '.' : sound;
		setSound(beat, division, _dragSound);
	}
}

void ClickPatternWidget::mouseMoveEvent(QMouseEvent* pEvent)
{
	int beat = 0;
	int division = 0;
	if (_dragSound!=0 && findClick(pEvent->position().toPoint().x(), beat, division))
	{
		setSound(beat, division, _dragSound);
	}
}

void ClickPatternWidget::mouseReleaseEvent(QMouseEvent*)
{
	_dragSound = 0;
}

void ClickPatternWidget::contextMenuEvent(QContextMenuEvent* pEvent)
{
	QMenu menu(this);
	connect(menu.addAction(tr("Default Pattern")), &QAction::triggered, this, &ClickPatternWidget::signalDefault);
	menu.exec(pEvent->globalPos());
}
