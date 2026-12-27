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
#include "BeatCurve.h"
#include "EProPlot.h"
#include "MidiSession.h"

#include <qwt_plot.h>
#include <qwt_scale_map.h>

#include <QtCore/QObject>
#include <QtGui/QPainter>

#include <vector>

/**
 * Displayed over the hits, otherwise the names would not be readable.
 */
class BeatCurve::SongLayer : public QwtPlotItem
{
public:
	struct Song
	{
		int		time;
		QString	name;
	};

	SongLayer()
	{
		setZ(40);
	}

	virtual void draw(QPainter* pPainter, const QwtScaleMap& xMap, const QwtScaleMap&, const QRectF& canvasRect) const
	{
		const QColor color(255, 150, 60);
		const int MARGIN = 4;

		pPainter->save();
		for (const Song& song : songs)
		{
			const double x = qRound(xMap.transform(song.time));
			if (x<canvasRect.left() || x>canvasRect.right())
			{
				continue;
			}

			pPainter->setPen(QPen(color, 2, Qt::DashLine));
			pPainter->drawLine(QPointF(x, canvasRect.top()), QPointF(x, canvasRect.bottom()));

			// On the left of the line if there is not enough space on the right
			const QString text = QChar(0x266A)+QString(" ")+song.name;
			const QFontMetrics metrics(pPainter->font());
			QRectF rect(x+1, canvasRect.top()+2, metrics.horizontalAdvance(text)+2*MARGIN, metrics.height()+MARGIN);
			if (rect.right()>canvasRect.right() && x-1-rect.width()>=canvasRect.left())
			{
				rect.moveRight(x-1);
			}
			pPainter->fillRect(rect, QColor(40, 40, 40, 230));
			pPainter->setPen(color);
			pPainter->drawText(rect, Qt::AlignCenter, text);
		}
		pPainter->restore();
	}

	std::vector<Song> songs;
};

BeatCurve::BeatCurve(const std::string& szName, const QColor& color, QwtPlot* pPlot): EProPlotCurve(szName, color, 1, pPlot),
	_offset(0),
	_bNumbersVisible(true),
	_bNewSong(false),
	_bNewStartAfterSilence(true)
{
	setZ(15); // Between the grid and the hits
	showMarkers(false);

	_pSongLayer = new SongLayer(); // Deleted by the plot
	_pSongLayer->attach(pPlot);
}

BeatCurve::~BeatCurve()
{
}

void BeatCurve::addBeat(int time, int type)
{
	const int MAX_DURATION = 3000; // ms, a longer silence is a new start

	const int count = int(dataSize());
	std::pair<int, int> number(0, 0);
	const bool bNewStart = _bNewSong || (type&MidiSession::BEAT_START) || (_bNewStartAfterSilence && count>0 && time-x(count-1)>MAX_DURATION);
	if (count>0 && count==int(_numbers.size()) && !bNewStart)
	{
		number = _numbers.back();
	}
	_bNewSong = false;

	switch (MidiSession::getBeatType(type))
	{
	case MidiSession::BEAT_MEASURE: number = std::make_pair(number.first+1, 1); break;
	case MidiSession::BEAT_STRONG: ++number.second; break;
	default: break;
	}
	_numbers.push_back(number);
	add(QPointF(time, 127), type);
}

void BeatCurve::addSong(int time, const QString& name)
{
	_bNewSong = true;
	_pSongLayer->songs.push_back(SongLayer::Song{time, name.isEmpty() ? QObject::tr("New song") : name});
}

int BeatCurve::getSongCount() const
{
	return int(_pSongLayer->songs.size());
}

QString BeatCurve::getSongName(int index) const
{
	return _pSongLayer->songs[index].name;
}

void BeatCurve::clear()
{
	_pSongLayer->songs.clear();
	_numbers.clear();
	_bNewSong = false;
	EProPlotCurve::clear();
}

void BeatCurve::setVisible(bool state)
{
	_pSongLayer->setVisible(state);
	QwtPlotCurve::setVisible(state); // The marker is not used
	if (_visibilityListener)
	{
		_visibilityListener(state);
	}
}

QString BeatCurve::getNumber(int index) const
{
	const int type = MidiSession::getBeatType(boost::any_cast<int>(getUserData(index)));
	const std::pair<int, int>& number = _numbers[index];
	if (type==MidiSession::BEAT_WEAK || number.first==0) // Before the first measure
	{
		return QString();
	}
	return QString("%1.%2").arg(number.first).arg(number.second);
}

/**
 * The first beat of a measure is the brightest one.
 */
void BeatCurve::drawSeries(QPainter* pPainter, const QwtScaleMap& xMap, const QwtScaleMap&, const QRectF& canvasRect, int from, int to) const
{
	if (to<0)
	{
		to = int(dataSize())-1;
	}

	const EProPlot* pPlot = dynamic_cast<const EProPlot*>(plot());
	const bool bNumbers = _bNumbersVisible && pPlot && pPlot->isLanesVisible();
	double numberEnd = canvasRect.left();

	pPainter->save();
	for (int i=from; i<=to; ++i)
	{
		const double x = qRound(xMap.transform(this->x(i)+_offset));
		if (x<canvasRect.left() || x>canvasRect.right())
		{
			continue;
		}

		const int userData = boost::any_cast<int>(getUserData(i));
		const int type = MidiSession::getBeatType(userData);
		QPen linePen(pen());
		QColor color = linePen.color();
		color.setAlpha(type==MidiSession::BEAT_MEASURE ? 255 : type==MidiSession::BEAT_STRONG ? 150 : 90);
		linePen.setColor(color);
		linePen.setWidth(type==MidiSession::BEAT_MEASURE ? 2 : 1);
		if (userData&MidiSession::BEAT_SILENT)
		{
			const qreal dash = 10./linePen.width(); // Longer than the dots of the grid
			linePen.setDashPattern({dash, dash});
			linePen.setCapStyle(Qt::FlatCap);
		}
		pPainter->setPen(linePen);
		pPainter->drawLine(QPointF(x, canvasRect.top()), QPointF(x, canvasRect.bottom()));

		if (bNumbers)
		{
			QString number = getNumber(i);
			if (type==MidiSession::BEAT_MEASURE && (userData&MidiSession::BEAT_SILENT))
			{
				number += " "+QObject::tr("silent");
			}
			const QRectF rect(x+4, canvasRect.top()+2, pPainter->fontMetrics().horizontalAdvance(number), pPainter->fontMetrics().height());
			if (!number.isEmpty() && rect.left()>=numberEnd && rect.right()<=canvasRect.right())
			{
				color.setAlpha(type==MidiSession::BEAT_MEASURE ? 255 : 170);
				pPainter->setPen(color);
				pPainter->drawText(rect, Qt::AlignLeft|Qt::AlignVCenter|Qt::TextDontClip, number);
				numberEnd = rect.right()+8;
			}
		}
	}
	pPainter->restore();
}
