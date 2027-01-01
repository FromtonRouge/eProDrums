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

#include "WeekReport.h"
#include "Objective.h"
#include "TechniqueSpeed.h"

#include <QtWidgets/QWidget>

#include <vector>

class ChartView;
class PadBarsView;
class QButtonGroup;
class QComboBox;
class QLabel;
class Players;
class QPushButton;
class QToolButton;
class RankingWidget;

/**
 * Tab Progress: what was done in a week, a month, a year or since the beginning, with its charts. See WeekReport.
 */
class WeekWidget : public QWidget
{
	Q_OBJECT

signals:
	/// Another period or another drum kit: the answer is given to setReport()
	/// @param period See WeekReport::Period
	/// @param kit Empty for all the drum kits
	void signalRequested(int period, int ago, const QString& kit);

	/// The user does not want this objective anymore
	void signalObjectiveRemoved(qint64 id);

	/// The user has clicked on the name of a song: what can be done with it is asked
	void signalSongClicked(const QString& songId);

	/// Same thing for some exercises, by their keys: the next one to play is displayed
	void signalExerciseClicked(const QStringList& keys);

	/// Same thing for a pattern: its score is displayed
	void signalPatternClicked(const QString& family);

public:
	explicit WeekWidget(const Players& players, QWidget* pParent=nullptr);

	/// The choice between the progress of the user and the ranking of the players. Not displayed with only one player
	void setRankingVisible(bool bVisible);
	void showRanking(bool state);
	bool isRankingShown() const;
	RankingWidget* getRankingWidget() const {return _pRanking;}

	/**
	 * @param kits Drum kits of the songs and of the exercises: the choice is hidden if there is only one
	 * @param bSongs false while the songs of YARG are read: only the exercises are known
	 */
	void setReport(const WeekReport& report, const QStringList& kits, bool bSongs);
	const WeekReport& getReport() const {return _report;}

	/// What the user wants to reach, and where they are. They do not depend on the period
	void setObjectives(const std::vector<Objective::State>& objectives);
	const std::vector<Objective::State>& getObjectives() const {return _objectives;}

	/// As the menu of an objective
	void removeObjective(int row);

	/// Fastest tempo of each technique, at the end of the period. To call after setReport(): its chart has the same periods
	void setSpeeds(const TechniqueSpeed::Report& speeds);
	const TechniqueSpeed::Report& getSpeeds() const {return _speeds;}

private:
	enum Card {CARD_SONGS, CARD_EXERCISES, CARD_DAYS, CARD_RECORDS, CARD_COUNT};

	void request(int period, int ago);
	void updateCharts(bool bSongs);
	void connectSongs(QLabel* pLabel);

private:
	WeekReport				_report;
	QWidget*				_pModes;
	QPushButton*			_pButtonRanking;
	QWidget*				_pBody;				///< Everything under the period
	RankingWidget*			_pRanking;
	QButtonGroup*			_pPeriods;
	QToolButton*			_pButtonPrevious;
	QToolButton*			_pButtonNext;
	QLabel*					_pLabelPeriod;
	QComboBox*				_pComboKit;
	QWidget*				_pCards;
	std::vector<QLabel*>	_values;	///< In the cards
	std::vector<QLabel*>	_details;	///< Under the values
	QLabel*					_pLabelMessage;
	ChartView*				_pChartTime;		///< Songs and exercises
	QWidget*				_pResults;			///< The two next ones, side by side: they are read together
	ChartView*				_pChartResult;
	ChartView*				_pChartDifficulty;
	ChartView*				_pChartPatterns;
	QLabel*					_pLabelLists;
	std::vector<Objective::State>	_objectives;
	QLabel*					_pLabelObjectives;
	PadBarsView*			_pObjectives;
	QLabel*					_pLabelObjectivesHelp;
	TechniqueSpeed::Report	_speeds;
	QLabel*					_pLabelSpeeds;
	QLabel*					_pLabelSpeedsHelp;
	PadBarsView*			_pSpeeds;
	ChartView*				_pChartSpeeds;
	QLabel*					_pLabelSpeedSongs;
};
