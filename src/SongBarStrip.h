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

#include "SongHardSpots.h"

#include <QtWidgets/QWidget>

/**
 * All the bars of a song in one line: the more attempts have an error in a bar, the stronger its color.
 * The hard spots have their bar number above, the parts of the song have their name under.
 */
class SongBarStrip : public QWidget
{
	Q_OBJECT

public:
	explicit SongBarStrip(QWidget* pParent=nullptr);

	void setHardSpots(const SongHardSpots& spots);
	const SongHardSpots& getHardSpots() const {return _spots;}

	/// @return Bar at this place, from 1, 0 outside
	int getBarAt(const QPoint& position) const;

	QSize sizeHint() const override;
	QSize minimumSizeHint() const override;

protected:
	void paintEvent(QPaintEvent* pEvent) override;
	bool event(QEvent* pEvent) override;

private:
	double getCellWidth() const;
	int getCellTop() const;

private:
	SongHardSpots	_spots;
};
