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
#include <QtCore/QString>
#include <QtCore/QStringList>

/**
 * What the user wants to reach: a result in a song of YARG, or all the exercises of a folder done.
 * It is not the goal of an exercise (see ExerciseGoal), which is written in its score.
 * The objectives are kept with the statistics of the exercises, see Statistics::ObjectiveRow.
 */
class Objective
{
	Q_DECLARE_TR_FUNCTIONS(Objective)

public:
	enum Kind {SONG, EXERCISES};

	static const int FULL_COMBO = 0;	///< Value of Item::percent
	static const int MIN_PERCENT = 50;
	static const int MAX_PERCENT = 100;
	static const int MAX_COUNT = 20;	///< More objectives are not read by anybody

	struct Item
	{
		qint64		id = 0;
		Kind		kind = SONG;
		QString		name;					///< Of the song or of the folder, when it was chosen
		QString		songId;
		int			percent = FULL_COMBO;	///< Right notes to reach in the song
		QStringList	exercises;				///< See ExerciseList::Node::getKey()
		QDate		created;
		QDate		reached;				///< Not valid until it is reached. It stays reached

		/// "Full combo", "97 % of right notes", "12 exercises done"
		QString getTarget() const;

		/// The same thing to reach
		bool isSame(const Item& other) const;
	};

	/// Where the user is
	struct State
	{
		Item	item;
		bool	bReached = false;
		QDate	day;			///< When it was reached, if it is known
		int		percent = 0;	///< Length of the bar
		int		target = 100;	///< Place of the objective on the bar
		QString	value;			///< "96.4 %", "8 / 12"
		QString	detail;			///< "objective: 97 %", "reached on ..."
		QString	tip;

		QJsonObject toJson() const;
	};

	static Item fromRow(const Statistics::ObjectiveRow& row);
	static Statistics::ObjectiveRow toRow(const Item& item);

	/// @return Error message for the user, empty if it can be kept
	static QString check(const Item& item);

	/// With the hardest difficulty that was played at the normal speed, as in the list of the songs
	static State getSongState(const Item& item, const SongHistory::Data& data);

	/// @param doneCount Exercises of the item which are done
	static State getExerciseState(const Item& item, int doneCount, const QDate& today);

private:
	static void setReached(State& rState);
};
