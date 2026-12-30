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

#include "Statistics.h"

#include <QtCore/QCoreApplication>
#include <QtCore/QJsonObject>
#include <QtCore/QStringList>

#include <vector>

/**
 * What was done with one exercise: time, attempts, progress, and the bars and the pads which are missed. Computed from the statistics.
 */
struct ExerciseStats
{
	Q_DECLARE_TR_FUNCTIONS(ExerciseStats)

public:
	/// One whole attempt, played until its end
	struct Point
	{
		QDateTime				date;
		double					tempo;
		int						percent;
		ExerciseReport::Grade	grade;
	};

	static const int STUCK_ATTEMPTS = 3;	///< Whole attempts in a row which are not better than an older one, see isBetter()
	static const int AGAIN_DAYS = 30;		///< A done exercise is played again after this time
	static const int DETAIL_ATTEMPTS = 10;	///< Last whole attempts whose bars and pads are read
	static const int MAX_WORK_BARS = 4;
	static const int SLOWER_STEP = 10;		///< bpm, advice of an exercise which is stuck

	/**
	 * @param attempts Of this exercise, the oldest one first: all of them, with the bars played alone and the attempts stopped before the end
	 * @param goal Of the exercise now. Without a tempo, the goal of each attempt is used
	 * @param bMarked "Mark as Done"
	 */
	static ExerciseStats create(const std::vector<const Statistics::Attempt*>& attempts, const ExerciseGoal& goal, bool bMarked, const QDate& today);

	/// The bars and the pads of the last whole attempts are read in the statistics: slower, for one exercise at a time
	void readDetails(const Statistics& statistics);

	/// @return False if the older attempt was as fast with as many right notes: a faster attempt, or one with more right notes at this tempo, is a progress
	static bool isBetter(const Point& point, const Point& older);

	bool isPlayed() const {return attemptCount>0;}
	bool hasWorkBars() const {return workLastBar>=workFirstBar;}
	const Point* getBest() const {return best>=0 ? &points[size_t(best)] : nullptr;}

	/// @return In how many of the attempts of the details this bar has an error
	int getBarCount(int bar) const;

	/// @return Minimum of getBarCount() for a bar to work on
	static int getMinCount(int attemptCount);

	/// Lines for the user, empty if nothing was played
	QStringList getSummary() const;

	/// @return What to do when the exercise is stuck, or done for a long time. Empty otherwise
	QString getAdvice() const;
	QJsonObject toJson() const;

	static QString getDurationText(int seconds);

	ExerciseGoal						goal;
	bool								bMarked = false;
	ExerciseReport::Grade				grade = ExerciseReport::NOT_PLAYED;	///< Of the best attempt, DONE if the exercise is marked
	int									attemptCount = 0;	///< All of them
	int									seconds = 0;		///< Of all of them
	std::vector<QDate>					days;				///< With an attempt, the oldest one first
	QDateTime							last;				///< Last attempt
	int									daysSinceLast = -1;	///< -1 if it was never played
	std::vector<Point>					points;				///< Whole attempts, the oldest one first
	int									best = -1;			///< In points, -1 if there is none
	int									stuckCount = 0;		///< Last whole attempts in a row which are not better than an older one
	bool								bStuck = false;		///< Not done, and STUCK_ATTEMPTS attempts without progress
	bool								bPlayAgain = false;	///< Done, and not played for AGAIN_DAYS days

	// Details, see readDetails()
	std::vector<qint64>					detailIds;			///< Last whole attempts
	std::vector<Statistics::BarStats>	bars;
	std::vector<Statistics::PadStats>	pads;				///< From the worst to the best
	int									workFirstBar = 0;	///< Bars with an error in most of these attempts, around the worst one: see hasWorkBars()
	int									workLastBar = -1;
};
