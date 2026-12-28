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
#pragma once

#include <QtCore/QElapsedTimer>
#include <QtCore/QString>
#include <QtCore/QStringList>
#include <QtCore/QTimer>
#include <QtWidgets/QWidget>

#include <memory>
#include <vector>

class QSvgRenderer;

/**
 * Small score in the windows that learn some settings: what the user must play now.
 * The drawings are files of eProDrums, made with "eProDrumsDocImages --assistants": LilyPond is not needed.
 */
class LearnScore : public QWidget
{
	Q_OBJECT

public:
	enum Pattern
	{
		QUARTERS,		///< One hit on each beat
		ROLL,
		FLAMS,			///< One on each beat
		DOUBLE_STROKES,	///< Two quick hits, then a pause
		ACCENTS,		///< On the beats, with normal hits between them
		GHOST_NOTES,	///< Between the beats, with normal hits on them
		OPEN_FOURTH,	///< Three closed hits, then an open one
		PATTERN_COUNT
	};

	/// Drawing to be made with LilyPond
	struct Drawing
	{
		QString name;
		QString drum;	///< In LilyPond
		QString notes;	///< One measure in drummode
	};

	explicit LearnScore(QWidget* pParent);
	virtual ~LearnScore();

	/// Nothing is displayed if there is no drawing for this pad
	void setPattern(Pattern pattern, int padType);

	/// For the end: there is nothing to play
	void clear();

	/**
	 * The cursor goes from this beat to the next one, like in the exercises. It is removed by setPattern().
	 * @param beat Of the measure, from 0
	 * @param duration Of the beat in ms, 0 to wait on it
	 */
	void setBeat(int beat, int duration);

	/// @return In the coordinates of the drawing, negative without a cursor
	double getCursor() const;

	const QString& getName() const {return _name;} ///< Empty if nothing is displayed

	static QList<Drawing> getDrawings();

	/// Attribute of the files: abscissas of the beats, then of the end of the measure
	static const char* const BEATS;

	/// Width of the measure in the files, in staff spaces
	static const int WIDTH = 46;

protected:
	virtual void paintEvent(QPaintEvent* pEvent);
	virtual QSize sizeHint() const;

private:
	static QString getName(Pattern pattern, const QString& drum);

private:
	QString							_name;
	std::unique_ptr<QSvgRenderer>	_pRenderer;
	std::vector<double>				_beats;		///< See BEATS
	int								_beat;		///< -1 without a cursor
	int								_duration;
	QElapsedTimer					_time;		///< Since this beat
	QTimer							_timer;
};
