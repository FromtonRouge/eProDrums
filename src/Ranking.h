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

#include "SongHistory.h"
#include "Statistics.h"

#include <QtCore/QCoreApplication>
#include <QtCore/QDate>
#include <QtCore/QJsonObject>

#include <functional>
#include <map>
#include <vector>

/**
 * Ranking of the players in a period: one point for each day played, each record beaten and each goal reached. Everybody plays against
 * their own results, so a beginner can win. The same song or the same exercise gives one record and one goal for each day at most.
 */
struct Ranking
{
	Q_DECLARE_TR_FUNCTIONS(Ranking)

public:
	/// What a player has done
	struct Input
	{
		qint64										player;
		const std::vector<SongHistory::Play>*		pPlays;		///< The oldest one first
		const std::vector<Statistics::Attempt>*		pAttempts;	///< The oldest one first
		const std::vector<Statistics::ObjectiveRow>*	pObjectives;
	};

	struct Line
	{
		qint64	player = 0;
		int		days = 0;		///< With a song or an exercise
		int		records = 0;	///< Songs with a better percentage than ever, and exercises whose goal is reached at a faster tempo than ever
		int		goals = 0;		///< Exercises whose goal is reached for the first time, and objectives
		int		rank = 0;		///< From 1, the same one for the same points

		int getPoints() const {return days+records+goals;}
	};

	struct Result
	{
		qint64	player;
		double	value;	///< Percentage of a song, or tempo of an exercise
		QDate	date;
	};

	/// The best result of each player for the same song or the same exercise
	struct Comparison
	{
		QString				id;			///< Of the song, or key of the exercise
		QString				name;
		QString				mode;		///< "Pro Drums Expert", empty for an exercise
		std::vector<Result>	results;	///< The best one first
	};

	/// @param first First day of the period. @param today Of the weeks won: only the weeks which are finished
	static Ranking create(const std::vector<Input>& inputs, const SongHistory::Data& songs, const QDate& first, const QDate& last, const QDate& today);

	/// The best result of each player for this song, with the same instrument, difficulty and speed. Its results are empty if nobody has played it
	static Comparison compareSong(const std::vector<Input>& inputs, const QString& songId, const SongResult& mode);

	/// Nobody has any point
	bool isEmpty() const;

	/// @param getName Name of a player
	QJsonObject toJson(const std::function<QString(qint64)>& getName) const;

	std::vector<Line>		lines;		///< All the players, the best one first
	std::map<qint64, int>	weeksWon;	///< From Monday to Sunday, only the weeks where several players have some points
	std::vector<Comparison>	songs;		///< Played by several players, the last one first
	std::vector<Comparison>	exercises;	///< With the goal reached by several players
};
