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

#include "YargExerciseViews.h"

#include <QtGui/QHelpEvent>
#include <QtGui/QPainter>
#include <QtWidgets/QToolTip>

#include <algorithm>
#include <cmath>
#include <map>
#include <set>

namespace
{
	/// From the middle line, one unit for a line or a space
	int getPosition(int drum)
	{
		switch (drum)
		{
			case YargExercise::SNARE: return 1;
			case YargExercise::TOM_1: return 3;
			case YargExercise::TOM_2: return 2;
			case YargExercise::TOM_3: return -1;
			case YargExercise::HI_HAT:
			case YargExercise::OPEN_HI_HAT: return 5;
			case YargExercise::HI_HAT_PEDAL: return -5;
			case YargExercise::RIDE: return 4;
			case YargExercise::LEFT_CRASH: return 6;
			case YargExercise::RIGHT_CRASH: return 7;
			default: return -3;
		}
	}

	bool isCross(int drum) {return drum>=YargExercise::HI_HAT;}
	bool isFoot(int drum) {return drum==YargExercise::KICK || drum==YargExercise::HI_HAT_PEDAL;}
}

YargPartView::YargPartView(QWidget* pParent):QWidget(pParent)
{
	setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
}

void YargPartView::setPart(const YargExercise::Part& part)
{
	_part = part;
	update();
}

QSize YargPartView::sizeHint() const {return QSize(190, 62);}
QSize YargPartView::minimumSizeHint() const {return sizeHint();}

void YargPartView::paintEvent(QPaintEvent*)
{
	QPainter painter(this);
	const QColor color = palette().color(QPalette::WindowText);
	QColor lineColor = color;
	lineColor.setAlphaF(0.45f);
	paint(painter, rect(), _part, color, lineColor);
}

size_t YargPartView::getFirstBar(const YargExercise::Part& part)
{
	return part.kind==YargExercise::Part::FILL && !part.bars.empty() ? part.bars.size()-1 : 0;
}

/**
 * The hands have their stems up and the feet down. The notes of a beat are under one beam: the lengths are not written, the staff is too small.
 */
void YargPartView::paint(QPainter& rPainter, const QRectF& area, const YargExercise::Part& part, const QColor& color, const QColor& lineColor)
{
	if (part.bars.empty())
	{
		return;
	}
	rPainter.save();
	rPainter.setRenderHint(QPainter::Antialiasing);
	const double half = area.height()/24;	// Between a line and the next space
	const double middle = area.center().y()+half;
	const auto getY = [=](double position) {return middle-position*half;};

	// As many bars as there is room for: a bar with sixteenth notes needs more than one with quarter notes
	const double MIN_GAP = 3.2*half;
	size_t barCount = 0;
	int tickCount = 0;
	int minStep = 4*YargExercise::RESOLUTION;
	const size_t first = getFirstBar(part);
	const double inset = first>0 ? 4.5*half : 0;	// Room for the dots which tell that the part begins before
	for (size_t index=first; index<part.bars.size(); ++index)
	{
		const YargExercise::Bar& bar = part.bars[index];
		int step = minStep;
		int previous = -1;
		for (const YargExercise::Note& note : bar.notes)
		{
			if (previous>=0 && note.tick>previous)
			{
				step = std::min(step, note.tick-previous);
			}
			previous = note.tick;
		}
		step = std::max(step, YargExercise::RESOLUTION/4);
		const int ticks = tickCount+bar.getLength();
		if (barCount>0 && (area.width()-2*half-inset)*step/ticks<MIN_GAP)
		{
			break;
		}
		minStep = step;
		tickCount = ticks;
		++barCount;
	}
	const double left = area.left()+half+inset;
	const double width = area.width()-2*half-inset;
	const auto getX = [=](int tick) {return left+width*(tick+YargExercise::RESOLUTION/4.)/(tickCount+YargExercise::RESOLUTION/4.);};

	rPainter.setPen(QPen(lineColor, std::max(1., half/5)));
	for (int line=-4; line<=4; line+=2)
	{
		rPainter.drawLine(QPointF(area.left(), getY(line)), QPointF(area.right(), getY(line)));
	}

	const double stemWidth = std::max(1.1, half*0.3);
	int barStart = 0;
	for (size_t index=first; index<first+barCount; ++index)
	{
		const YargExercise::Bar& bar = part.bars[index];
		if (index>first)
		{
			const double x = getX(barStart)-1.6*half;
			rPainter.setPen(QPen(lineColor, std::max(1., half/5)));
			rPainter.drawLine(QPointF(x, getY(4)), QPointF(x, getY(-4)));
		}
		for (const bool bFeet : {false, true})
		{
			// The stems of a beat, with one beam for the eighth notes and two for the faster ones
			std::map<int, std::vector<int>> beats; // Ticks of the chords of each beat
			std::map<int, std::pair<double, double>> ends; // Lowest and highest position of each chord
			for (const YargExercise::Note& note : bar.notes)
			{
				if (isFoot(note.drum)!=bFeet)
				{
					continue;
				}
				std::vector<int>& rTicks = beats[note.tick/bar.getBeatLength()];
				if (rTicks.empty() || rTicks.back()!=note.tick)
				{
					rTicks.push_back(note.tick);
				}
				const int position = getPosition(note.drum);
				auto it = ends.find(note.tick);
				if (it==ends.end())
				{
					ends[note.tick] = {position, position};
				}
				else
				{
					it->second = {std::min<double>(it->second.first, position), std::max<double>(it->second.second, position)};
				}
				const double x = getX(barStart+note.tick);
				const double y = getY(position);
				QColor noteColor = color;
				if (note.force==YargExercise::GHOST)
				{
					noteColor.setAlphaF(0.55f);
				}
				if (position>=6)
				{
					rPainter.setPen(QPen(lineColor, std::max(1., half/5)));
					rPainter.drawLine(QPointF(x-1.8*half, getY(6)), QPointF(x+1.8*half, getY(6)));
				}
				if (isCross(note.drum))
				{
					rPainter.setPen(QPen(noteColor, half*0.4, Qt::SolidLine, Qt::RoundCap));
					rPainter.drawLine(QPointF(x-half*0.85, y-half*0.8), QPointF(x+half*0.85, y+half*0.8));
					rPainter.drawLine(QPointF(x-half*0.85, y+half*0.8), QPointF(x+half*0.85, y-half*0.8));
					if (note.drum==YargExercise::OPEN_HI_HAT)
					{
						rPainter.setBrush(Qt::NoBrush);
						rPainter.setPen(QPen(noteColor, half*0.3));
						rPainter.drawEllipse(QPointF(x, getY(10.4)), half*0.75, half*0.75);
					}
				}
				else
				{
					rPainter.save();
					rPainter.translate(x, y);
					rPainter.rotate(-22);
					rPainter.setPen(Qt::NoPen);
					rPainter.setBrush(noteColor);
					rPainter.drawEllipse(QPointF(0, 0), half*1.2, half*0.85);
					rPainter.restore();
				}
				if (note.bFlam)
				{
					// The small note before the main one
					rPainter.setPen(Qt::NoPen);
					rPainter.setBrush(noteColor);
					rPainter.drawEllipse(QPointF(x-2*half, y+half*0.3), half*0.7, half*0.5);
				}
				if (note.force==YargExercise::ACCENT && !bFeet)
				{
					rPainter.setPen(QPen(color, stemWidth, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
					rPainter.setBrush(Qt::NoBrush);
					rPainter.drawPolyline(QPolygonF({QPointF(x-half, getY(11.6)), QPointF(x+half, getY(11)), QPointF(x-half, getY(10.4))}));
				}
			}
			const double direction = bFeet ? -1 : 1;
			const double end = bFeet ? -9.5 : 9.3;
			rPainter.setBrush(color);
			for (const auto& beat : beats)
			{
				const std::vector<int>& ticks = beat.second;
				for (size_t i=0; i<ticks.size(); ++i)
				{
					const double x = getX(barStart+ticks[i])+direction*1.05*half;
					rPainter.setPen(QPen(color, stemWidth));
					rPainter.drawLine(QPointF(x, getY(bFeet ? ends[ticks[i]].second : ends[ticks[i]].first)), QPointF(x, getY(end)));
					if (i+1<ticks.size())
					{
						const double next = getX(barStart+ticks[i+1])+direction*1.05*half;
						rPainter.setPen(Qt::NoPen);
						rPainter.drawRect(QRectF(QPointF(x-stemWidth/2, getY(end)), QPointF(next+stemWidth/2, getY(end-direction*0.9))).normalized());
						if (ticks[i+1]-ticks[i]<bar.getBeatLength()/2 && 2*(ticks[i+1]-ticks[i])!=bar.getBeatLength()*2/3)
						{
							rPainter.drawRect(QRectF(QPointF(x-stemWidth/2, getY(end-direction*1.6)), QPointF(next+stemWidth/2, getY(end-direction*2.5))).normalized());
						}
					}
				}
			}
		}
		barStart += bar.getLength();
	}
	// The part begins before, or it goes on
	rPainter.setPen(Qt::NoPen);
	rPainter.setBrush(lineColor);
	for (int i=0; i<3; ++i)
	{
		if (first>0)
		{
			rPainter.drawEllipse(QPointF(area.left()+(1+1.6*i)*half, getY(-7.5)), half*0.4, half*0.4);
		}
		if (first+barCount<part.bars.size())
		{
			rPainter.drawEllipse(QPointF(area.right()-(1+1.6*i)*half, getY(-7.5)), half*0.4, half*0.4);
		}
	}
	rPainter.restore();
}

YargTimelineView::YargTimelineView(QWidget* pParent):QWidget(pParent)
{
	setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
}

void YargTimelineView::setExercise(const YargExercise::Recipe& recipe, const YargExercise::Layout& layout)
{
	_recipe = recipe;
	_layout = layout;
	update();
}

QSize YargTimelineView::sizeHint() const {return QSize(400, 18);}
QSize YargTimelineView::minimumSizeHint() const {return QSize(100, 18);}

QColor YargTimelineView::getColor(int role)
{
	switch (role)
	{
		case ROLE_PATTERN: return QColor(66, 133, 222);
		case ROLE_SONG: return QColor(52, 168, 108);
		case ROLE_FILL: return QColor(236, 150, 48);
		case ROLE_EXERCISE: return QColor(150, 112, 214);
		case ROLE_RANDOM: return QColor(214, 84, 138);
		default: return QColor(140, 140, 140);
	}
}

QString YargTimelineView::getRoleText(int role)
{
	switch (role)
	{
		case ROLE_PATTERN: return tr("written around your pattern");
		case ROLE_SONG: return tr("real bars of a song");
		case ROLE_FILL: return tr("invented fill");
		case ROLE_EXERCISE: return tr("exercise of your list");
		case ROLE_RANDOM: return tr("random part");
		default: return tr("between the parts");
	}
}

int YargTimelineView::getRole(const YargExercise::Recipe& recipe, const YargExercise::Segment& segment)
{
	if (segment.type==YargExercise::Segment::END)
	{
		return ROLE_COUNT;
	}
	if (segment.type!=YargExercise::Segment::PLAY && segment.type!=YargExercise::Segment::LISTEN)
	{
		return ROLE_LINK;
	}
	if (segment.bRandom)
	{
		return ROLE_RANDOM;
	}
	const int kind = segment.part>=0 && segment.part<int(recipe.parts.size()) ? recipe.parts[size_t(segment.part)].kind : int(YargExercise::Part::PATTERN);
	return kind==YargExercise::Part::SONG ? ROLE_SONG : kind==YargExercise::Part::FILL ? ROLE_FILL : kind==YargExercise::Part::EXERCISE ? ROLE_EXERCISE : ROLE_PATTERN;
}

std::vector<int> YargTimelineView::getRoles() const
{
	std::set<int> roles;
	for (const YargExercise::Segment& segment : _layout.segments)
	{
		const int role = getRole(_recipe, segment);
		if (role!=ROLE_COUNT)
		{
			roles.insert(role);
		}
	}
	return std::vector<int>(roles.begin(), roles.end());
}

void YargTimelineView::paintEvent(QPaintEvent*)
{
	QPainter painter(this);
	if (_layout.length<=0)
	{
		return;
	}
	painter.setRenderHint(QPainter::Antialiasing);
	painter.setPen(Qt::NoPen);
	const double GAP = 1;
	for (const YargExercise::Segment& segment : _layout.segments)
	{
		const int role = getRole(_recipe, segment);
		if (role==ROLE_COUNT)
		{
			continue;
		}
		QColor color = getColor(role);
		if (segment.type==YargExercise::Segment::LISTEN)
		{
			color.setAlphaF(0.45f); // Heard, not played
		}
		const double x = width()*segment.startTime/_layout.length;
		const double end = width()*(segment.startTime+segment.getLength())/_layout.length;
		const bool bLink = role==ROLE_LINK;
		painter.setBrush(color);
		painter.drawRoundedRect(QRectF(x, bLink ? height()*0.3 : 0, std::max(1., end-x-GAP), bLink ? height()*0.4 : height()), 2, 2);
	}
}

bool YargTimelineView::event(QEvent* pEvent)
{
	if (pEvent->type()==QEvent::ToolTip && _layout.length>0)
	{
		const QHelpEvent* pHelp = static_cast<QHelpEvent*>(pEvent);
		const double time = _layout.length*pHelp->pos().x()/std::max(1, width());
		for (const YargExercise::Segment& segment : _layout.segments)
		{
			if (time>=segment.startTime && time<segment.startTime+segment.getLength() && segment.type!=YargExercise::Segment::END)
			{
				const QString name = segment.part>=0 && segment.part<int(_recipe.parts.size()) ? _recipe.parts[size_t(segment.part)].name : QString();
				QString text;
				switch (segment.type)
				{
					case YargExercise::Segment::COUNT: text = tr("Count"); break;
					case YargExercise::Segment::SILENCE: text = tr("Silence"); break;
					case YargExercise::Segment::GROOVE: text = tr("Groove to play"); break;
					case YargExercise::Segment::LISTEN: text = tr("%1: you listen").arg(name); break;
					default: text = segment.bRandom ? tr("%1, in a random part").arg(name) : tr("%1, time %2").arg(name).arg(segment.repeat+1); break;
				}
				QToolTip::showText(pHelp->globalPos(), tr("%1\nBar %2, %3 bpm").arg(text).arg(segment.firstBar+1).arg(segment.tempo), this);
				return true;
			}
		}
		QToolTip::hideText();
		return true;
	}
	return QWidget::event(pEvent);
}
