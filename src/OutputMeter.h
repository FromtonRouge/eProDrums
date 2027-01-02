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
#include <QtWidgets/QWidget>

/**
 * Level of a stereo output: two bars and a number. Or the one of a track: a thin bar along its volume, with a red end if it was too loud. The engine is in the same thread: it is small, and only painted again if something has moved.
 */
class OutputMeter : public QWidget
{
	Q_OBJECT

signals:
	void signalReset();	///< Click: the sound which was too loud is forgotten

public:
	static constexpr int MINIMUM = -48;	///< In dB, beginning of the bars

	/// @param bTrack The thin one, its left and its right must be the same
	explicit OutputMeter(bool bTrack, QWidget* pParent=nullptr);

	/// Vertical: the loudest sounds are at the top, and the number is below the bars
	void setOrientation(Qt::Orientation orientation);

	/**
	 * @param left Loudest sample since the last call, 1 is the limit of the sound card
	 * @param loudest Loudest one since the last reset
	 */
	void setPeaks(float left, float right, float loudest);

	/// @return false if it is at rest: nothing moves until the next sound
	bool isMoving() const;

	/// "-6 dB", "Clip +2 dB", empty if it is silent
	QString getText() const;
	bool isClipped() const {return _loudest>1;}

	/// @return true if it was painted since the last call
	bool takePainted();

	QSize sizeHint() const override;
	QSize minimumSizeHint() const override;

protected:
	void paintEvent(QPaintEvent* pEvent) override;
	void mousePressEvent(QMouseEvent* pEvent) override;

private:
	QRect getBars() const;
	int getTextWidth() const;
	int getFullLength() const;
	int getLength(double level) const;
	QRect getPart(int bar, int begin, int end) const;	///< Part of a bar. @param begin In pixels, from the silence

private:
	const bool		_bTrack;
	bool			_bVertical;
	double			_levels[2];	///< In dB, they go down slowly
	double			_hold;		///< Number on the right
	QElapsedTimer	_holdTimer;
	QElapsedTimer	_timer;		///< Since the last call of setPeaks()
	float			_loudest;
	bool			_bPainted;
	int				_lengths[2]; ///< What is painted
	QString			_text;
};
