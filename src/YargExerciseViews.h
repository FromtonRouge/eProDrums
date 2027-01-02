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

#include "YargExercise.h"

#include <QtGui/QColor>
#include <QtWidgets/QWidget>

/**
 * The first bars of a part of an exercise for YARG on a small staff, without LilyPond.
 * An invented fill begins with the same groove as the others: its bar with the fill is drawn instead.
 */
class YargPartView : public QWidget
{
	Q_OBJECT

public:
	explicit YargPartView(QWidget* pParent=nullptr);

	void setPart(const YargExercise::Part& part);

	QSize sizeHint() const override;
	QSize minimumSizeHint() const override;

	/// @return Index of the first bar which is drawn
	static size_t getFirstBar(const YargExercise::Part& part);
	/// Only the bars which can be read in this width
	static void paint(QPainter& rPainter, const QRectF& area, const YargExercise::Part& part, const QColor& color, const QColor& lineColor);

protected:
	void paintEvent(QPaintEvent*) override;

private:
	YargExercise::Part _part;
};

/**
 * The whole exercise along the time: what is played, and what is between the parts.
 */
class YargTimelineView : public QWidget
{
	Q_OBJECT

public:
	/// What a color means
	enum Role
	{
		ROLE_PATTERN,
		ROLE_SONG,
		ROLE_FILL,
		ROLE_EXERCISE,
		ROLE_LINK,		///< Count, silence or groove
		ROLE_RANDOM,
		ROLE_COUNT
	};

	explicit YargTimelineView(QWidget* pParent=nullptr);

	void setExercise(const YargExercise::Recipe& recipe, const YargExercise::Layout& layout);

	QSize sizeHint() const override;
	QSize minimumSizeHint() const override;

	static QColor getColor(int role);
	static QString getRoleText(int role);

	/// @return ROLE_COUNT for the bar of the end
	static int getRole(const YargExercise::Recipe& recipe, const YargExercise::Segment& segment);

	/// Roles of this exercise, in the order of Role
	std::vector<int> getRoles() const;

protected:
	void paintEvent(QPaintEvent*) override;
	bool event(QEvent* pEvent) override;

private:
	YargExercise::Recipe	_recipe;
	YargExercise::Layout	_layout;
};
