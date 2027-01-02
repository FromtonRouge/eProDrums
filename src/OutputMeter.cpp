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
#include "OutputMeter.h"

#include <QtGui/QMouseEvent>
#include <QtGui/QPainter>

#include <algorithm>
#include <cmath>

namespace
{
	const double FALL = 30;			// In dB/s
	const int HOLD = 1500;			// In ms
	const int ORANGE_LEVEL = -12;	// In dB
	const int RED_LEVEL = -3;
	const int BAR = 5;				// In pixels
	const int TRACK_BAR = 4;
	const int TRACK_MARGIN = 2;		// The same length as the line of the slider above
	const int TRACK_CLIP = 8;

	double toDecibels(float peak)
	{
		return peak>0 ? std::max(double(OutputMeter::MINIMUM), 20*std::log10(double(peak))) : OutputMeter::MINIMUM;
	}
}

OutputMeter::OutputMeter(bool bTrack, QWidget* pParent):QWidget(pParent),
	_bTrack(bTrack),
	_bVertical(false),
	_levels{MINIMUM, MINIMUM},
	_hold(MINIMUM),
	_loudest(0),
	_bPainted(false),
	_lengths{0, 0}
{
	setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
	setToolTip(bTrack ? tr("Level of this sound, after its volume. A red end: it was louder than what the sound card can play. Click to forget it") : tr("Loudest sound of this output. Clip: it is louder than what the sound card can play, and it crackles. Lower a volume. Click to forget it"));
	_timer.start();
	_holdTimer.start();
}

void OutputMeter::setOrientation(Qt::Orientation orientation)
{
	_bVertical = orientation==Qt::Vertical;
	setSizePolicy(_bVertical ? QSizePolicy::Fixed : QSizePolicy::Expanding, _bVertical ? QSizePolicy::Expanding : QSizePolicy::Fixed);
	updateGeometry();
	update();
}

void OutputMeter::setPeaks(float left, float right, float loudest)
{
	const double fall = FALL*double(_timer.restart())/1000;
	const float peaks[2] = {left, right};
	bool bChanged = false;
	for (int i=0; i<2; ++i)
	{
		_levels[i] = std::max({double(MINIMUM), _levels[i]-fall, toDecibels(peaks[i])});
		bChanged = bChanged || getLength(_levels[i])!=_lengths[i];
	}
	const double level = std::max(toDecibels(left), toDecibels(right));
	if (level>=_hold || _holdTimer.elapsed()>HOLD)
	{
		_hold = level;
		_holdTimer.start();
	}
	_loudest = loudest;
	if (bChanged || (_bTrack ? isClipped()==_text.isEmpty() : getText()!=_text))
	{
		update();
	}
}

bool OutputMeter::isMoving() const
{
	return _hold>MINIMUM || _levels[0]>MINIMUM || _levels[1]>MINIMUM;
}

QString OutputMeter::getText() const
{
	if (isClipped())
	{
		return tr("Clip +%1 dB").arg(std::max(1, int(std::ceil(toDecibels(_loudest)))));
	}
	return _hold>MINIMUM ? tr("%1 dB").arg(int(std::floor(_hold))) : QString();
}

bool OutputMeter::takePainted()
{
	const bool bPainted = _bPainted;
	_bPainted = false;
	return bPainted;
}

QRect OutputMeter::getBars() const
{
	if (_bTrack)
	{
		return _bVertical ? QRect(0, TRACK_MARGIN, TRACK_BAR, std::max(1, height()-2*TRACK_MARGIN)) : QRect(TRACK_MARGIN, 0, std::max(1, width()-2*TRACK_MARGIN), TRACK_BAR);
	}
	return _bVertical ? QRect((width()-2*BAR-1)/2, 0, 2*BAR+1, std::max(1, height()-fontMetrics().height()-6)) : QRect(0, (height()-2*BAR-1)/2, std::max(1, width()-getTextWidth()-6), 2*BAR+1);
}

int OutputMeter::getTextWidth() const
{
	return fontMetrics().horizontalAdvance(tr("Clip +%1 dB").arg(12))+10;
}

int OutputMeter::getFullLength() const
{
	return _bVertical ? getBars().height() : getBars().width();
}

QRect OutputMeter::getPart(int bar, int begin, int end) const
{
	const QRect bars = getBars();
	const int thickness = _bTrack ? TRACK_BAR : BAR;
	const int side = bar*(BAR+1);
	return _bVertical ? QRect(bars.left()+side, bars.bottom()+1-end, thickness, end-begin) : QRect(bars.left()+begin, bars.top()+side, end-begin, thickness);
}

int OutputMeter::getLength(double level) const
{
	return int(std::lround(getFullLength()*std::clamp((level-MINIMUM)/-double(MINIMUM), 0., 1.)));
}

QSize OutputMeter::minimumSizeHint() const
{
	if (_bTrack)
	{
		return _bVertical ? QSize(TRACK_BAR+1, 20) : QSize(20, TRACK_BAR+1);
	}
	if (_bVertical)
	{
		return QSize(getTextWidth(), fontMetrics().height()+6+40);
	}
	return QSize(getTextWidth()+6+60, std::max(2*BAR+1, fontMetrics().height())+4);
}

QSize OutputMeter::sizeHint() const {return minimumSizeHint()+(_bVertical ? QSize(0, 60) : QSize(60, 0));}

void OutputMeter::paintEvent(QPaintEvent*)
{
	_bPainted = true;
	QPainter painter(this);
	const QRect bars = getBars();
	const bool bDark = palette().color(QPalette::Window).lightness()<128;
	const QColor green = bDark ? QColor(85, 205, 120) : QColor(40, 165, 85);
	const QColor orange = bDark ? QColor(255, 185, 75) : QColor(225, 140, 0);
	const QColor red = bDark ? QColor(255, 110, 105) : QColor(205, 45, 45);
	QColor empty = palette().color(QPalette::WindowText);
	empty.setAlpha(35);
	const int ends[3] = {getLength(ORANGE_LEVEL), getLength(RED_LEVEL), getFullLength()};
	const QColor colors[3] = {green, orange, red};
	_lengths[1] = getLength(_levels[1]);
	for (int i=0; i<(_bTrack ? 1 : 2); ++i)
	{
		_lengths[i] = getLength(_levels[i]);
		for (int j=0, begin=0; j<3; begin=ends[j++])
		{
			const int end = std::min(ends[j], _lengths[i]);
			if (end>begin)
			{
				painter.fillRect(getPart(i, begin, end), colors[j]);
			}
		}
		painter.fillRect(getPart(i, _lengths[i], ends[2]), empty);
	}

	_text = _bTrack && !isClipped() ? QString() : getText();
	if (_bTrack)
	{
		if (isClipped())
		{
			painter.fillRect(getPart(0, std::max(0, ends[2]-TRACK_CLIP), ends[2]), QColor(225, 45, 45));
		}
		return;
	}
	const QRect textRect = _bVertical ? QRect(0, bars.bottom()+5, width(), height()-bars.bottom()-5) : QRect(bars.right()+7, 0, width()-bars.right()-7, height());
	if (isClipped())
	{
		painter.setRenderHint(QPainter::Antialiasing);
		painter.setPen(Qt::NoPen);
		painter.setBrush(QColor(205, 45, 45));
		painter.drawRoundedRect(textRect, 4, 4);
		painter.setPen(Qt::white);
		painter.drawText(textRect, Qt::AlignCenter, _text);
	}
	else
	{
		painter.setPen(palette().color(QPalette::WindowText));
		painter.drawText(textRect, (_bVertical ? Qt::AlignHCenter : Qt::AlignRight)|Qt::AlignVCenter, _text);
	}
}

void OutputMeter::mousePressEvent(QMouseEvent* pEvent)
{
	if (pEvent->button()==Qt::LeftButton)
	{
		emit signalReset();
	}
}
