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

#include "ExerciseStats.h"

#include <QtWidgets/QWidget>

#include <vector>

class ChartView;
class SongBarStrip;
class QLabel;
class QPushButton;

/**
 * Right notes of each pad: one row for each pad, with its name. A chart with columns has no room for the names of ten pads.
 * Also used for other things with a name and a bar: the objectives, the speed of each technique.
 */
class PadBarsView : public QWidget
{
	Q_OBJECT

signals:
	/// Right click on a row
	void signalMenuRequested(int row, const QPoint& globalPosition);

	/// On the name of a row which is a link
	void signalClicked(int row);

public:
	struct Row
	{
		QString	name;
		int		percent;		///< Of right notes: length of the bar
		QString	detail;			///< After the percent, for example "14 ms late". Can be empty
		QString	tip;
		QString	value;			///< Written in place of the percent, for example "150 bpm". Empty for the percent
		int		target = -1;	///< A mark on the bar, from 0 to 100. -1 without it
		bool	bDone = false;	///< The bar is green: say it in the detail too
		bool	bLink = false;	///< See signalClicked()
	};

	explicit PadBarsView(QWidget* pParent=nullptr);

	void setRows(const std::vector<Row>& rows);
	const std::vector<Row>& getRows() const {return _rows;}

	/// @return -1 if there is none
	int getRowAt(const QPoint& position) const;

	/// @return Where the name of a row is drawn: never empty, a long name is cut
	QRect getNameRect(int row) const;

	QSize sizeHint() const override;
	QSize minimumSizeHint() const override;

protected:
	bool event(QEvent* pEvent) override;
	void paintEvent(QPaintEvent* pEvent) override;
	void contextMenuEvent(QContextMenuEvent* pEvent) override;
	void mouseMoveEvent(QMouseEvent* pEvent) override;
	void mousePressEvent(QMouseEvent* pEvent) override;
	void mouseReleaseEvent(QMouseEvent* pEvent) override;

private:
	int getRowHeight() const;
	int getLinkAt(const QPoint& position) const;
	QString getValue(const Row& row) const;
	int getNameWidth() const;

private:
	std::vector<Row> _rows;
};

/**
 * Statistics of one exercise: time, attempts, best result, tempo and right notes of each attempt, the bars and the pads which are missed.
 */
class ExerciseStatsWidget : public QWidget
{
	Q_OBJECT

signals:
	/// The bars which are missed the most are to be played alone. Numbers written on the score
	void signalPractice(int firstBar, int lastBar);

public:
	explicit ExerciseStatsWidget(QWidget* pParent=nullptr);

	/// @param name Of the exercise, empty if no exercise is displayed. @param stats With its details, see ExerciseStats::readDetails()
	void setStats(const QString& name, const ExerciseStats& stats);
	const ExerciseStats& getStats() const {return _stats;}

	/// Not while an exercise is played
	void setPracticeEnabled(bool state);

private:
	void updateCharts();
	void updateBars();

private:
	ExerciseStats			_stats;
	bool					_bPractice;
	QLabel*					_pLabelName;
	QLabel*					_pLabelMessage;
	QWidget*				_pCards;
	std::vector<QLabel*>	_values;
	std::vector<QLabel*>	_details;
	QWidget*				_pAdvice;
	QLabel*					_pLabelAdvice;
	ChartView*				_pChartTempo;
	ChartView*				_pChartPercent;
	QWidget*				_pBars;
	QLabel*					_pTitleBars;
	SongBarStrip*			_pBarStrip;
	QLabel*					_pLabelBars;
	QPushButton*			_pButtonPractice;
	QLabel*					_pTitlePads;
	PadBarsView*			_pPadBars;
};
