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

#include "Ranking.h"

#include <QtWidgets/QWidget>

#include <functional>

class ColumnFlow;
class Players;
class QLabel;
class QVBoxLayout;

/**
 * The ranking of the players, in the tab Progress.
 */
class RankingWidget : public QWidget
{
	Q_OBJECT

signals:
	void signalSongClicked(const QString& songId);
	void signalExerciseClicked(const QString& key);

public:
	static const int MAX_LINES = 8;	///< Songs and exercises

	RankingWidget(const Players& players, QWidget* pParent=nullptr);

	void setRanking(const Ranking& ranking);
	const Ranking& getRanking() const {return _ranking;}

	/**
	 * The best result of each player for something, in one line if there is enough space.
	 * @param bPercent The value is a percentage, otherwise a tempo
	 * @param onClick The name is a link if it is not empty
	 */
	static QWidget* createComparison(const Ranking::Comparison& comparison, bool bPercent, const Players& players, QWidget* pParent, const std::function<void()>& onClick=std::function<void()>());

private:
	void addTitle(const QString& title, const QString& detail);
	void addComparisons(const std::vector<Ranking::Comparison>& comparisons, bool bPercent);

private:
	const Players&	_players;
	Ranking			_ranking;
	QWidget*		_pContent;	///< Replaced each time
	ColumnFlow*		_pFlow;
	QVBoxLayout*	_pLayoutContent;
};
