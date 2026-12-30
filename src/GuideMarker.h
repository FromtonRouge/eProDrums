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

#include "GuideTarget.h"

#include <QtCore/QElapsedTimer>
#include <QtGui/QPainterPath>
#include <QtWidgets/QWidget>

class QTimer;

/**
 * Marks of a guide over a window: a frame around the target, a dot which beats on a point, a ring on each note,
 * a band on a zone of the graph, and the rest of the window darker. It is a child of the window which lets the mouse
 * go through, so it also works in a window that the user must answer and in a menu.
 * The marks are animated: they appear, glide from a target to the next one, and beat slowly. Nothing is drawn nor
 * computed without a guide, and only the marks are redrawn while they beat.
 */
class GuideMarker : public QWidget
{
public:
	enum Change
	{
		APPEAR,	///< First target in this window
		MOVE,	///< Another step: the mark glides from the previous target
		FOLLOW	///< Same target at another place: no animation
	};

	explicit GuideMarker(QWidget* pHost);
	virtual ~GuideMarker();

	/**
	 * @param bDim The rest of the window is darker
	 * @param style Of the bubble: info, success, warning or error, which gives the color of the mark
	 */
	void setPlace(const GuideTarget::Place& place, bool bDim, Change change, const QString& style=QString());
	const GuideTarget::Place& getPlace() const {return _to;}
	bool isDim() const {return _bDim;}

	/// @return true while a mark appears or glides
	bool isMoving() const;

	/// Color of a style of bubble: the one of the theme, green, orange or red
	/// @param bPaper On the white page of a score: dark
	static QColor getStyleColor(const QString& style, bool bPaper);

	/// For the tests: the animations are finished at once
	static void setAnimated(bool state);

protected:
	virtual void paintEvent(QPaintEvent* pEvent) override;
	virtual bool eventFilter(QObject* pWatched, QEvent* pEvent) override;

private:
	void onTimer();
	/// Rectangle of the frame or of the hole, for a shape with one rectangle
	static QRectF getRect(const GuideTarget::Place& place);
	static double getRadius(const GuideTarget::Place& place);
	QRegion getBeatRegion() const;

private:
	GuideTarget::Place	_from;
	GuideTarget::Place	_to;
	QString				_style;
	bool				_bDim;
	bool				_bWasDim;
	Change				_change;
	QElapsedTimer		_moveClock;
	QElapsedTimer		_beatClock;
	QTimer*				_pTimer;
	QPainterPath		_veil;			///< Dark part of the window
	QRectF				_veilRect;		///< Hole of this path
	QSize				_veilSize;
};
