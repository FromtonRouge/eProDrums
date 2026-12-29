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

#include <algorithm>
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

	SongLayer(const BeatCurve& curve): _curve(curve)
	{
		setZ(40);
	}

	virtual void draw(QPainter* pPainter, const QwtScaleMap& xMap, const QwtScaleMap&, const QRectF& canvasRect) const
	{
		const QColor color(255, 150, 60);

		pPainter->save();
		if (_curve._bSectionsVisible)
		{
			drawSections(pPainter, xMap, canvasRect);
		}
		if (_curve._bRhythmsVisible)
		{
			drawRhythms(pPainter, xMap, canvasRect);
		}
		drawSongs(pPainter, xMap, canvasRect, songs, QChar(0x266A), color);
		drawSongs(pPainter, xMap, canvasRect, results, QChar(0x2605), QColor(120, 220, 130));
		pPainter->restore();
	}

	std::vector<Song> songs;
	std::vector<Song> results;	///< The name is the text of the result

private:
	void drawSongs(QPainter* pPainter, const QwtScaleMap& xMap, const QRectF& canvasRect, const std::vector<Song>& items, QChar icon, const QColor& color) const
	{
		const int MARGIN = 4;
		for (const Song& song : items)
		{
			const double x = qRound(xMap.transform(song.time));
			if (x<canvasRect.left() || x>canvasRect.right())
			{
				continue;
			}

			pPainter->setPen(QPen(color, 2, Qt::DashLine));
			pPainter->drawLine(QPointF(x, canvasRect.top()), QPointF(x, canvasRect.bottom()));

			// On the left of the line if there is not enough space on the right
			const QString text = icon+QString(" ")+song.name;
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
	}

	/**
	 * On the right of the number of the measure, over the lanes: a crash is often played with the first beat.
	 */
	void drawSections(QPainter* pPainter, const QwtScaleMap& xMap, const QRectF& canvasRect) const
	{
		const int MARGIN = 4;
		const QFontMetrics metrics(pPainter->font());
		const int numberWidth = _curve.hasNumbers() ? metrics.horizontalAdvance("00.0")+MARGIN : 0;
		double end = canvasRect.left();
		for (const std::pair<int, int>& section : _curve._sections)
		{
			const double x = qRound(xMap.transform(section.first+_curve._offset));
			if (x<canvasRect.left() || x>canvasRect.right())
			{
				continue;
			}

			const bool bChorus = section.second==MidiSession::SECTION_CHORUS;
			const QColor color = bChorus ? QColor(255, 120, 200) : QColor(110, 190, 255);
			pPainter->setPen(QPen(color, 2));
			pPainter->drawLine(QPointF(x, canvasRect.top()), QPointF(x, canvasRect.bottom()));

			const QString text = bChorus ? QObject::tr("Chorus") : QObject::tr("Verse");
			const QRectF rect(x+1+numberWidth, canvasRect.top()+2, metrics.horizontalAdvance(text)+2*MARGIN, metrics.height()+MARGIN);
			if (rect.left()>=end)
			{
				pPainter->fillRect(rect, QColor(40, 40, 40, 230));
				pPainter->drawText(rect, Qt::AlignCenter, text);
				end = rect.right()+MARGIN;
			}
		}
	}

	/**
	 * Below the names of the songs and the numbers of the measures.
	 */
	void drawRhythms(QPainter* pPainter, const QwtScaleMap& xMap, const QRectF& canvasRect) const
	{
		const int MARGIN = 4;
		const QFontMetrics metrics(pPainter->font());
		bool bReminder = false;
		const std::vector<Label> labels = _curve.getRhythmLabels(xMap.invTransform(canvasRect.left()), xMap.invTransform(canvasRect.right()), bReminder);
		std::vector<QRectF> rects;
		for (const Label& label : labels)
		{
			const double x = qRound(xMap.transform(label.time));
			rects.push_back(QRectF(x+1, canvasRect.top()+metrics.height()+MARGIN+4, metrics.horizontalAdvance(label.text)+2*MARGIN, metrics.height()+MARGIN));
		}

		double end = canvasRect.left();
		for (size_t i=0; i<labels.size(); ++i)
		{
			const bool bHidden = i==0 && bReminder && labels.size()>1 && rects[0].right()>rects[1].left(); // The change is more important
			if (bHidden || rects[i].left()<end)
			{
				continue;
			}
			pPainter->fillRect(rects[i], QColor(40, 40, 40, 230));
			pPainter->setPen(_curve.pen().color());
			pPainter->drawText(rects[i], Qt::AlignCenter, labels[i].text);
			end = rects[i].right()+MARGIN;
		}
	}

private:
	const BeatCurve& _curve;
};

BeatCurve::BeatCurve(const std::string& szName, const QColor& color, QwtPlot* pPlot): EProPlotCurve(szName, color, 1, pPlot),
	_offset(0),
	_bRhythmsVisible(true),
	_bSectionsVisible(true),
	_bNumbersVisible(true),
	_bNewSong(false),
	_lastMeasure(-1),
	_bNewStartAfterSilence(true)
{
	setZ(15); // Between the grid and the hits
	showMarkers(false);

	_pSongLayer = new SongLayer(*this); // Deleted by the plot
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
	case MidiSession::BEAT_MEASURE: number = std::make_pair(number.first+1, 1); _lastMeasure = count; break;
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

void BeatCurve::addResult(int time, const QString& text)
{
	_pSongLayer->results.push_back(SongLayer::Song{time, text});
}

int BeatCurve::getResultCount() const
{
	return int(_pSongLayer->results.size());
}

QString BeatCurve::getResult(int index) const
{
	return _pSongLayer->results[index].name;
}

void BeatCurve::addRhythm(int time, const SongRhythm& rhythm)
{
	std::vector<std::pair<int, SongRhythm>>::iterator it = _rhythms.end();
	while (it!=_rhythms.begin() && time<(it-1)->first)
	{
		--it;
	}
	_rhythms.insert(it, std::make_pair(time, rhythm));
}

void BeatCurve::addSection(int time, int type)
{
	// When a song starts in the middle, YARG sends all the previous sections in a few milliseconds
	const int MIN_DURATION = 500;
	if (type<0 || type>=MidiSession::SECTION_COUNT)
	{
		return;
	}
	if (!_sections.empty() && time-_sections.back().first<MIN_DURATION)
	{
		_sections.pop_back();
	}
	_sections.push_back(std::make_pair(time, type));
}

bool BeatCurve::hasNumbers() const
{
	const EProPlot* pPlot = dynamic_cast<const EProPlot*>(plot());
	return _bNumbersVisible && pPlot && pPlot->isLanesVisible();
}

std::vector<BeatCurve::Label> BeatCurve::getRhythmLabels(double begin, double end, bool& rReminder) const
{
	std::vector<Label> labels;
	size_t next = 0;
	while (next<_rhythms.size() && _rhythms[next].first+_offset<begin)
	{
		++next;
	}

	// Current rhythm on the first visible measure. The last measure can have another one, it is only known at its end
	rReminder = false;
	if (next>0 && _rhythms[next-1].second.isValid())
	{
		int first = 0;
		for (int last=int(dataSize()); first<last;)
		{
			const int middle = (first+last)/2;
			x(middle)+_offset<begin ? first = middle+1 : last = middle;
		}
		const int count = int(dataSize());
		while (first<count && MidiSession::getBeatType(boost::any_cast<int>(getUserData(first)))!=MidiSession::BEAT_MEASURE)
		{
			++first;
		}
		const double limit = next<_rhythms.size() ? std::min<double>(end, _rhythms[next].first+_offset-1) : end;
		if (first<_lastMeasure && x(first)+_offset<=limit)
		{
			labels.push_back(Label{int(x(first))+_offset, _rhythms[next-1].second.getText()});
			rReminder = true;
		}
	}

	for (; next<_rhythms.size() && _rhythms[next].first+_offset<=end; ++next)
	{
		if (_rhythms[next].second.isValid())
		{
			labels.push_back(Label{_rhythms[next].first+_offset, _rhythms[next].second.getText()});
		}
	}
	return labels;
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
	_pSongLayer->results.clear();
	_numbers.clear();
	_rhythms.clear();
	_sections.clear();
	_lastMeasure = -1;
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
void BeatCurve::drawSeries(QPainter* pPainter, const QwtScaleMap& xMap, const QwtScaleMap&, const QRectF& canvasRect, int, int) const
{
	const TimeIndex::Range range = getVisibleRange(xMap, canvasRect, _offset);
	const bool bNumbers = hasNumbers();
	double numberEnd = canvasRect.left();

	pPainter->save();
	for (int i=range.from; i<=range.to; ++i)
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
