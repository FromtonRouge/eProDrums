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
 * Row of pads: each one is a gauge of the velocity, whose bottom is 0 and whose top is 127. A hit fills it up to its velocity, then
 * the gauge goes down. Another hit puts it at once at its own velocity. The gauge is lighter for a short moment at each hit, as a
 * small flash. A hit at 127 shows a red bar at the top of the pad for a
 * moment, as the light of a mixing desk when the sound is too loud: the hit may have been stronger than what midi can tell.
 *
 * The midi messages are read in the same thread: only the pads whose gauge moves are drawn again, and nothing is done while the
 * pads are hidden or the window is minimized.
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

	/// @param color Color of the hit: the gauge is almost of this color. It is the one of the pad, except for the notes which have their own (open hi-hat, pedal)
	void hit(int cell, int velocity, const QColor& color);

	/// @return Velocity of the last hit of this pad, 0 when its gauge is empty
	int getVelocity(int cell) const;

	/// @return Height of the gauge of this pad now, from 0 to 127
	float getLevel(int cell) const;

	/**
	 * The gauge stays a moment at the velocity of the hit, then it goes down at the same speed for all the hits.
	 * @param elapsed Time since the hit, in ms
	 * @return Height of the gauge, from 0 to 127
	 */
	static float getLevel(int velocity, qint64 elapsed);

	/**
	 * Small flash of a hit: the gauge is lighter, and comes back fast to its color.
	 * @param elapsed Time since the hit, in ms
	 * @return From 1 (at the hit) to 0
	 */
	static float getFlash(qint64 elapsed);

	/// @return true while the red bar of a hit at 127 is displayed on this pad
	bool isClipped(int cell) const;

	static const int CLIP_DURATION = 1000; ///< In ms, longer than the gauge: it is seen after a fast roll

	QSize sizeHint() const override;
	QSize minimumSizeHint() const override;

protected:
	void paintEvent(QPaintEvent* pEvent) override;
	void showEvent(QShowEvent* pEvent) override;
	void hideEvent(QHideEvent* pEvent) override;

private:
	QRectF getRect(int cell) const;
	void onTimeout();

private:
	struct Hit
	{
		int				velocity;
		QColor			color;
		QElapsedTimer	timer;
		QElapsedTimer	clipTimer;	///< Since the last hit at 127, not valid if its bar is not displayed
	};

	Cells				_cells;
	std::vector<Hit>	_hits;	///< Last hit of each pad
	QTimer*				_pTimer;
};
