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

#include "SongPattern.h"

#include <QtWidgets/QWidget>

/**
 * The notes of a pattern on a small staff, without LilyPond. Same positions as in the scores of eProDrums.
 */
class PatternView : public QWidget
{
	Q_OBJECT

public:
	explicit PatternView(QWidget* pParent=nullptr);

	/// @param note Index of the most missed note: it is orange. -1 for none
	void setPattern(const SongPattern& pattern, int note);

	QSize sizeHint() const override;
	QSize minimumSizeHint() const override;

	static void paint(QPainter& rPainter, const QRectF& area, const SongPattern& pattern, int note, const QColor& color, const QColor& lineColor);

	static const QColor COLOR_MISSED;

protected:
	void paintEvent(QPaintEvent*) override;

private:
	SongPattern	_pattern;
	int			_note;
};
