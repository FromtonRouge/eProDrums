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

#include "PatternView.h"

#include <QtGui/QPainter>
#include <QtGui/QPainterPath>

#include <algorithm>
#include <cmath>
#include <map>

const QColor PatternView::COLOR_MISSED(255, 150, 45);

namespace
{
	/// From the middle line, one unit for a line or a space
	int getPosition(int pad)
	{
		switch (pad)
		{
			case SongChart::RED: return 1;
			case SongChart::YELLOW: return 4;
			case SongChart::BLUE: return 2;
			case SongChart::GREEN: return -2;
			case SongChart::YELLOW_CYMBAL: return 5;
			case SongChart::BLUE_CYMBAL: return 4;
			case SongChart::GREEN_CYMBAL: return 6;
			default: return -3;
		}
	}

	struct Length
	{
		int		beams;
		bool	bDotted;
	};

	/// @param units Until the next note
	Length getLength(int units, bool bTriplet)
	{
		if (bTriplet)
		{
			return {units>=32 ? 0 : units>=16 ? 1 : units>=8 ? 2 : 3, false};
		}
		return units>=48 ? Length{0, false} : units>=36 ? Length{1, true} : units>=24 ? Length{1, false} : units>=18 ? Length{2, true} : units>=12 ? Length{2, false} : units>=6 ? Length{3, false} : Length{4, false};
	}

	/// Notes at the same time, for the hands or for the feet
	struct Chord
	{
		int					position;
		std::vector<int>	notes; ///< Indexes
	};
}

PatternView::PatternView(QWidget* pParent):QWidget(pParent),
	_note(-1)
{
	setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
}

void PatternView::setPattern(const SongPattern& pattern, int note)
{
	_pattern = pattern;
	_note = note;
	update();
}

QSize PatternView::sizeHint() const {return QSize(118, 84);}
QSize PatternView::minimumSizeHint() const {return sizeHint();}

void PatternView::paintEvent(QPaintEvent*)
{
	QPainter painter(this);
	const QColor color = palette().color(QPalette::WindowText);
	QColor lineColor = color;
	lineColor.setAlphaF(0.45f);
	paint(painter, rect(), _pattern, _note, color, lineColor);
}

/**
 * The hands are above, with their stems up. The feet are below. The width of a note does not depend on its length: a beat is short.
 */
void PatternView::paint(QPainter& rPainter, const QRectF& area, const SongPattern& pattern, int note, const QColor& color, const QColor& lineColor)
{
	if (pattern.isEmpty())
	{
		return;
	}
	rPainter.save();
	rPainter.setRenderHint(QPainter::Antialiasing);
	const double half = area.height()/27;	// Between a line and the next space
	const double middle = area.center().y()+1.5*half;
	const auto getY = [=](double position) {return middle-position*half;};
	const auto& notes = pattern.getNotes();
	const double left = area.left()+4*half;
	const double right = area.right()-4*half;

	// A small part of the width depends on the time, so that a triplet does not look like eighth notes
	std::map<int, double> places;
	for (const SongPattern::Note& other : notes)
	{
		places[other.position] = 0;
	}
	places[0]; // Rests at the beginning
	int index = 0;
	const double usual = std::min(right-left, std::max<size_t>(3, places.size())*7*half);
	const double start = area.center().x()-usual/2+1.5*half;
	for (auto& rPlace : places)
	{
		const double even = places.size()>1 ? index/double(places.size()) : 0;
		rPlace.second = start+usual*(0.3*even+0.7*rPlace.first/double(SongPattern::BEAT));
		++index;
	}

	rPainter.setPen(QPen(lineColor, std::max(1., half/5)));
	for (int line=-4; line<=4; line+=2)
	{
		rPainter.drawLine(QPointF(area.left(), getY(line)), QPointF(area.right(), getY(line)));
	}

	const double stemWidth = std::max(1.2, half*0.32);
	for (const bool bFeet : {false, true})
	{
		std::vector<Chord> chords;
		bool bTriplet = false;
		for (size_t i=0; i<notes.size(); ++i)
		{
			if ((notes[i].pad==SongChart::KICK)!=bFeet)
			{
				continue;
			}
			bTriplet = bTriplet || notes[i].position%3;
			if (chords.empty() || chords.back().position!=notes[i].position)
			{
				chords.push_back({notes[i].position, {}});
			}
			chords.back().notes.push_back(int(i));
		}
		if (chords.empty())
		{
			continue;
		}

		std::vector<Length> lengths;
		std::vector<double> stems;
		double end = bFeet ? 1e9 : -1e9; // In positions: all the beams are horizontal
		for (size_t i=0; i<chords.size(); ++i)
		{
			lengths.push_back(getLength((i+1<chords.size() ? chords[i+1].position : int(SongPattern::BEAT))-chords[i].position, bTriplet));
			stems.push_back(places[chords[i].position]+(bFeet ? -1 : 1)*1.15*half);
			for (int other : chords[i].notes)
			{
				const int position = getPosition(notes[size_t(other)].pad);
				end = bFeet ? std::min(end, position-6.5) : std::max(end, position+6.5);
			}
		}

		// A rest before the first note
		if (chords[0].position>0)
		{
			const Length length = getLength(chords[0].position, bTriplet);
			const double x = places[0];
			const double y = bFeet ? -5 : 1;
			rPainter.setPen(QPen(color, stemWidth, Qt::SolidLine, Qt::RoundCap));
			if (length.beams==0)
			{
				rPainter.drawPolyline(QPolygonF({QPointF(x-half*0.6, getY(y+2.5)), QPointF(x+half*0.6, getY(y+1)), QPointF(x-half*0.5, getY(y)), QPointF(x+half*0.6, getY(y-1.5)), QPointF(x-half*0.4, getY(y-1.8))}));
			}
			else
			{
				const double top = y+0.5+length.beams;
				rPainter.drawLine(QPointF(x+half, getY(top)), QPointF(x-half*0.2, getY(y-2)));
				for (int i=0; i<length.beams; ++i)
				{
					rPainter.drawLine(QPointF(x+half*(1-0.24*i), getY(top-1.4*i)), QPointF(x-half*(0.7+0.2*i), getY(top-0.2-1.4*i)));
					rPainter.setBrush(color);
					rPainter.drawEllipse(QPointF(x-half*(0.7+0.2*i), getY(top-1.4*i)), half*0.4, half*0.4);
				}
			}
			if (length.bDotted)
			{
				rPainter.setBrush(color);
				rPainter.setPen(Qt::NoPen);
				rPainter.drawEllipse(QPointF(x+half*2, getY(y)), half*0.35, half*0.35);
			}
		}

		// Beams, or a flag for a note alone
		rPainter.setBrush(color);
		const double beamHeight = 1.0*half;
		const double direction = bFeet ? -1 : 1; // Towards the notes
		for (int level=0; level<4; ++level)
		{
			const double y = getY(end)+direction*level*1.7*half;
			for (size_t i=0; i<chords.size(); ++i)
			{
				if (lengths[i].beams<=level)
				{
					continue;
				}
				rPainter.setPen(Qt::NoPen);
				const bool bNext = i+1<chords.size() && lengths[i+1].beams>level;
				const bool bPrevious = i>0 && lengths[i-1].beams>level;
				if (bNext)
				{
					rPainter.drawRect(QRectF(QPointF(stems[i]-stemWidth/2, y), QPointF(stems[i+1]+stemWidth/2, y+direction*beamHeight)).normalized());
				}
				else if (!bPrevious && chords.size()>1)
				{
					const double x = i>0 ? stems[i]-2.2*half : stems[i]+2.2*half;
					rPainter.drawRect(QRectF(QPointF(x, y), QPointF(stems[i], y+direction*beamHeight)).normalized());
				}
				else if (chords.size()==1)
				{
					QPainterPath flag(QPointF(stems[i], y));
					flag.cubicTo(QPointF(stems[i]+0.3*half, y+direction*1.5*half), QPointF(stems[i]+2.6*half, y+direction*2*half), QPointF(stems[i]+1.6*half, y+direction*4*half));
					rPainter.setPen(QPen(color, stemWidth, Qt::SolidLine, Qt::RoundCap));
					rPainter.setBrush(Qt::NoBrush);
					rPainter.drawPath(flag);
					rPainter.setBrush(color);
				}
			}
		}
		if (bTriplet)
		{
			QFont font = rPainter.font();
			font.setItalic(true);
			font.setBold(true);
			font.setPixelSize(std::max(7, int(4*half)));
			rPainter.setFont(font);
			rPainter.setPen(color);
			const double y = getY(end)-direction*2.5*half;
			const bool bSix = std::any_of(chords.begin(), chords.end(), [](const Chord& chord) {return chord.position%16!=0;});
			rPainter.drawText(QRectF((stems.front()+stems.back())/2-6*half, y-3*half, 12*half, 6*half), Qt::AlignCenter, bSix ? "6" : "3");
		}

		for (size_t i=0; i<chords.size(); ++i)
		{
			const double x = places[chords[i].position];
			double farthest = getPosition(notes[size_t(chords[i].notes[0])].pad);
			bool bMissedAlone = false;
			for (int other : chords[i].notes)
			{
				const int position = getPosition(notes[size_t(other)].pad);
				farthest = bFeet ? std::max<double>(farthest, position) : std::min<double>(farthest, position);
				const bool bMissed = other==note;
				bMissedAlone = bMissed && chords[i].notes.size()==1;
				const QColor noteColor = bMissed ? COLOR_MISSED : color;
				const double y = getY(position);
				if (position>=6)
				{
					rPainter.setPen(QPen(lineColor, std::max(1., half/5)));
					rPainter.drawLine(QPointF(x-2*half, getY(6)), QPointF(x+2*half, getY(6)));
				}
				if (SongPattern::isCymbal(notes[size_t(other)].pad))
				{
					rPainter.setPen(QPen(noteColor, half*0.42, Qt::SolidLine, Qt::RoundCap));
					rPainter.drawLine(QPointF(x-half, y-half*0.9), QPointF(x+half, y+half*0.9));
					rPainter.drawLine(QPointF(x-half, y+half*0.9), QPointF(x+half, y-half*0.9));
				}
				else
				{
					rPainter.save();
					rPainter.translate(x, y);
					rPainter.rotate(-22);
					rPainter.setPen(Qt::NoPen);
					rPainter.setBrush(noteColor);
					rPainter.drawEllipse(QPointF(0, 0), half*1.32, half*0.92);
					rPainter.restore();
				}
				if (lengths[i].bDotted)
				{
					rPainter.setPen(Qt::NoPen);
					rPainter.setBrush(noteColor);
					rPainter.drawEllipse(QPointF(x+2.3*half, getY(position%2==0 ? position+1 : position)), half*0.38, half*0.38);
				}
			}
			rPainter.setPen(QPen(bMissedAlone ? COLOR_MISSED : color, stemWidth));
			rPainter.drawLine(QPointF(stems[i], getY(farthest)), QPointF(stems[i], getY(end)));
		}
	}
	rPainter.restore();
}
