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
#include <QtGui/QColor>
#include <QtWidgets/QWidget>

#include <vector>

class QTimer;

/**
 * Row of pads: a pad lights up when it is hit, with the velocity of the hit.
 */
class PadMonitor : public QWidget
{
	Q_OBJECT

public:
	struct Cell
	{
		QString	name;
		QColor	color;

		bool operator==(const Cell& other) const {return name==other.name && color==other.color;}
	};
	typedef std::vector<Cell> Cells;

public:
	explicit PadMonitor(QWidget* pParent=nullptr);

	void setCells(const Cells& cells);
	const Cells& getCells() const {return _cells;}

	/// @param color Color of the hit, it can be different from the color of the pad
	void hit(int cell, int velocity, const QColor& color);

	/// @return Velocity displayed on this pad, 0 if it is off
	int getVelocity(int cell) const;

	QSize sizeHint() const override;
	QSize minimumSizeHint() const override;

protected:
	void paintEvent(QPaintEvent*) override;

private:
	/// Light of a pad, from 1 (just hit) to 0
	float getLight(int cell) const;
	void onTimeout();

private:
	struct Hit
	{
		int				velocity;
		QColor			color;
		QElapsedTimer	timer;
	};

	Cells				_cells;
	std::vector<Hit>	_hits;	///< Last hit of each pad
	QTimer*				_pTimer;
};
