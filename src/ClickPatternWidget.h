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

#include "ClickPattern.h"

#include <QtWidgets/QWidget>

/**
 * Grid of the pattern of the metronome, like the one of Reaper: one column per click and one row per sound.
 */
class ClickPatternWidget : public QWidget
{
	Q_OBJECT

signals:
	void signalChanged(); ///< Only by the user
	void signalDefault(); ///< The user wants the default pattern

public:
	ClickPatternWidget(QWidget* pParent);

	/// No signal is emitted
	void setPattern(const ClickPattern& pattern);
	const ClickPattern& getPattern() const {return _pattern;}

	/**
	 * @param division Index of the click in the beat
	 * @param row 0 for A, 3 for D
	 */
	QRect getCellRect(int beat, int division, int row) const;

	/// Button that divides a beat
	QRect getDivisionRect(int beat) const;

	static QColor getColor(char sound);

	virtual QSize sizeHint() const {return minimumSizeHint();}
	virtual QSize minimumSizeHint() const;

protected:
	virtual void paintEvent(QPaintEvent*);
	virtual void mousePressEvent(QMouseEvent* pEvent);
	virtual void mouseMoveEvent(QMouseEvent* pEvent);
	virtual void mouseReleaseEvent(QMouseEvent*);
	virtual void mouseDoubleClickEvent(QMouseEvent* pEvent) {mousePressEvent(pEvent);}
	virtual void contextMenuEvent(QContextMenuEvent* pEvent);

private:
	int getClickCount() const;
	int getCellWidth() const;

	/// @return false if there is no beat at this position
	bool findClick(int x, int& rBeat, int& rDivision) const;
	void setSound(int beat, int division, char sound);

private:
	ClickPattern	_pattern;
	char			_dragSound; ///< Drawn while the button of the mouse is down, 0 if it is up
};
