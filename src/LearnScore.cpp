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
#include "LearnScore.h"
#include "Pad.h"

#include <QtCore/QFile>
#include <QtCore/QRegularExpression>
#include <QtGui/QPainter>
#include <QtSvg/QSvgRenderer>

#include <algorithm>
#include <iterator>

namespace
{
	const int HEIGHT(100);	// px
	const int MARGIN(8);
	const int PERIOD(16);	// ms, of the cursor
	const QColor COLOR_CURSOR(30, 110, 230); // Same as in ScoreView

	const char* const PATTERNS[LearnScore::PATTERN_COUNT] = {"quarters", "roll", "flams", "double-strokes", "accents", "ghost-notes", "open-fourth"};

	/// The two crashes are never at the same place
	QString getDrum(int padType)
	{
		switch (padType)
		{
		case Pad::SNARE: return "sn";
		case Pad::HIHAT: return "hhc";
		case Pad::OPEN_HIHAT:
		case Pad::SIZZLE_HIHAT: return "hho";
		case Pad::HIHAT_PEDAL: return "hhp";
		case Pad::TOM1: return "tomh";
		case Pad::TOM2: return "tomml";
		case Pad::TOM3: return "tomfl";
		case Pad::LEFT_CRASH:
		case Pad::LEFT_CHAMELEON_CRASH: return "cymca";
		case Pad::RIGHT_CRASH:
		case Pad::RIGHT_CHAMELEON_CRASH: return "cymc";
		case Pad::RIDE: return "cymr";
		case Pad::BASS_DRUM: return "bd";
		default: return QString(); // For example a trigger that changes the slot
		}
	}
}

const char* const LearnScore::BEATS = "data-beats";

LearnScore::LearnScore(QWidget* pParent): QWidget(pParent),
	_beat(-1),
	_duration(0)
{
	_timer.setInterval(PERIOD);
	connect(&_timer, &QTimer::timeout, this, QOverload<>::of(&QWidget::update));
	setObjectName("learnScore");
	setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
}

LearnScore::~LearnScore()
{
}

QString LearnScore::getName(Pattern pattern, const QString& drum)
{
	return QString("%1-%2").arg(PATTERNS[pattern], drum);
}

QList<LearnScore::Drawing> LearnScore::getDrawings()
{
	QList<Drawing> drawings;
	const auto add = [&drawings](Pattern pattern, const QString& drum, const QString& notes)
	{
		drawings << Drawing{getName(pattern, drum), drum, QString(notes).replace('*', drum)};
	};
	for (const char* pDrum : {"sn", "hhc", "hho", "tomh", "tomml", "tomfl", "cymca", "cymc", "cymr"})
	{
		add(QUARTERS, pDrum, "*4 * * *");
		add(ROLL, pDrum, "\\repeat unfold 16 { *16 }");
		add(FLAMS, pDrum, "\\repeat unfold 4 { \\acciaccatura *8 *4 }");
	}
	for (const char* pDrum : {"bd", "hhp"})
	{
		add(QUARTERS, pDrum, "*4 * * *");
		add(DOUBLE_STROKES, pDrum, "\\repeat unfold 2 { *16 * r8 r4 }");
	}
	add(ACCENTS, "sn", "\\repeat unfold 4 { *8-> * }");
	for (const char* pDrum : {"sn", "hhc", "hho", "hhp", "tomh", "tomml", "tomfl", "cymca", "cymc", "cymr", "bd"})
	{
		add(GHOST_NOTES, pDrum, "\\repeat unfold 4 { *8 \\ghost * }");
	}
	add(OPEN_FOURTH, "hhc", "*4 * * hho");
	return drawings;
}

void LearnScore::setPattern(Pattern pattern, int padType)
{
	const QString name = getName(pattern, getDrum(padType));
	_beat = -1;
	_timer.stop();
	if (name!=_name)
	{
		clear();
		QFile file(":/lilypond/assistants/"+name+".svg");
		if (file.open(QIODevice::ReadOnly))
		{
			const QByteArray svg = file.readAll();
			_pRenderer.reset(new QSvgRenderer(svg));
			for (const QString& beat : QRegularExpression(QString("%1=\"([^\"]*)\"").arg(BEATS)).match(svg).captured(1).split(' ', Qt::SkipEmptyParts))
			{
				_beats.push_back(beat.toDouble());
			}
			_pRenderer->setAspectRatioMode(Qt::KeepAspectRatio);
			_name = name;
		}
	}
	setVisible(!_name.isEmpty());
	update();
}

void LearnScore::clear()
{
	_name.clear();
	_pRenderer.reset();
	_beats.clear();
	_beat = -1;
	_timer.stop();
	hide();
}

void LearnScore::setBeat(int beat, int duration)
{
	if (beat<0 || beat+1>=int(_beats.size()))
	{
		return;
	}
	_beat = beat;
	_duration = duration;
	_time.start();
	if (duration>0) {_timer.start();} else {_timer.stop();}
	update();
}

/**
 * It waits on the next beat if its click is late.
 */
double LearnScore::getCursor() const
{
	if (_beat<0)
	{
		return -1;
	}
	const double ratio = _duration>0 ? std::min(1., double(_time.elapsed())/_duration) : 0;
	return _beats[_beat]+ratio*(_beats[_beat+1]-_beats[_beat]);
}

QSize LearnScore::sizeHint() const
{
	return QSize(300, HEIGHT);
}

/**
 * White like the scores of the exercises, even with a dark theme.
 */
void LearnScore::paintEvent(QPaintEvent*)
{
	if (_pRenderer)
	{
		QPainter painter(this);
		painter.setRenderHint(QPainter::Antialiasing);
		painter.setPen(Qt::NoPen);
		painter.setBrush(Qt::white);
		painter.drawRoundedRect(rect(), 4, 4);
		const QRectF place = QRectF(rect()).adjusted(MARGIN, MARGIN, -MARGIN, -MARGIN);
		if (_beat>=0) // Under the notes
		{
			const QRectF box = _pRenderer->viewBoxF();
			const double scale = std::min(place.width()/box.width(), place.height()/box.height());
			const double x = place.center().x()+(getCursor()-box.center().x())*scale;
			painter.setPen(QPen(COLOR_CURSOR, 3, Qt::SolidLine, Qt::RoundCap));
			painter.drawLine(QPointF(x, MARGIN/2), QPointF(x, height()-MARGIN/2));
		}
		_pRenderer->render(&painter, place);
	}
}
