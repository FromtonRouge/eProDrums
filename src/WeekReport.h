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

#include <QtCore/QDate>
#include <QtCore/QJsonObject>
#include <QtCore/QString>
#include <QtCore/QStringList>

#include <vector>

/**
 * What was done in a period, compared with the same time before: the songs played in YARG, the records, the first full combos,
 * the time spent on the exercises, the goals reached, and the patterns which are better or worse. The period is the last seven
 * days, the last 30 days, the last 12 months, or everything. Its charts are here too: time played, results, weak patterns.
 * Nothing is kept here: everything comes from the history of the songs and from the statistics of the exercises.
 */
struct WeekReport
{
	static const int DAYS = 7;
	static const int MONTH_DAYS = 30;
	static const int YEAR_MONTHS = 12;
	static const size_t MAX_CURVES = 3;			///< Patterns in the chart
	static const int MAX_MONTH_BUCKETS = 24;	///< Of everything: more months are grouped by year

	enum Period
	{
		WEEK,
		MONTH,
		YEAR,
		ALL,
		PERIOD_COUNT
	};

	/// One column of the charts: a day, a month or a year
	struct Bucket
	{
		QDate	first;
		QDate	last;
		QString	label;					///< Under the axis, one or two lines
		int		songSeconds = 0;		///< Length of the songs played until their end
		int		exerciseSeconds = 0;
		int		playCount = 0;
		double	percent = -1;			///< Average result of these songs, -1 if there is none
		double	difficulty = -1;		///< Average difficulty of their drums, from 0 to 6, -1 if it is not known
	};

	/// A weak pattern during the period
	struct Curve
	{
		QString				family;		///< See SongPattern::getFamily()
		QString				name;
		std::vector<double>	rates;		///< Missed notes from 0 to 1 for each one of curveBuckets, -1 where there are too few notes
	};

	/// Of the period
	struct Totals
	{
		int	playCount = 0;			///< Songs played until their end
		int	songCount = 0;			///< Different ones
		int	exerciseSeconds = 0;
		int	attemptCount = 0;		///< Of the exercises
		int	dayCount = 0;			///< Days with a song or an exercise
	};

	struct SongLine
	{
		QString	songId;
		QString	name;
		double	percent = 0;	///< Best one of the week
		double	before = -1;	///< Best one before the week, -1 if there is none
	};

	struct PatternLine
	{
		QString	family;			///< See SongPattern::getFamily()
		QString	name;
		double	rate = 0;		///< Missed notes in the week, from 0 to 1
		double	before = 0;		///< Before the week
	};

	/// Nothing was played in the period
	bool isEmpty() const {return week.playCount==0 && week.attemptCount==0;}

	/**
	 * @param today Last day of the period if ago is 0
	 * @param ago 1 for the period before, 2... Not used for everything
	 * @param kit Only what was played with this drum kit, empty for all of them. The songs played while eProDrums was closed have no drum kit
	 * @param bPatterns false to skip the patterns, the longest part
	 */
	static WeekReport create(const SongHistory::Data& data, const std::vector<Statistics::Attempt>& attempts, const QDate& today, Period period=WEEK, int ago=0, const QString& kit=QString(),
		bool bPatterns=true);

	/// "week", "month", "year", "all": for the assistants
	static QString getPeriodKey(Period period);
	/// @return PERIOD_COUNT if it is not one of them
	static Period findPeriod(const QString& key);

	/// "24/12/2026 - 30/12/2026", with the format of the user
	QString getPeriodText() const;

	/// "Last seven days: 24/12/2026 - 30/12/2026", only the dates for an older period
	QString getPeriodTitle() const;

	/// "Seven days before", empty for everything: there is nothing before
	QString getBeforeTitle() const;

	/// "Nothing was played in these seven days."
	QString getEmptyText() const;

	/// "45 min", "1 h 05"
	static QString getDurationText(int seconds);

	/// "Song - Artist: 96.2 %, 94 % before"
	static QString getRecordText(const SongLine& line);

	/// "Snare then kick: 12 % missed, 20 % before"
	static QString getPatternText(const PatternLine& line);

	/// Some sentences: the totals, then one for each list which is not empty
	QStringList getSummary() const;

	/// For the assistants
	QJsonObject toJson() const;

	Period						period = WEEK;
	QDate						first;			///< First day
	QDate						last;			///< Last day
	int							ago = 0;
	int							dayCount = 0;	///< Days of the period
	QString						kit;
	Totals						week;			///< Of the period
	Totals						previous;		///< Of the same time before
	std::vector<Bucket>			buckets;		///< For the charts, the oldest one first
	int							firstBucket = 0;	///< Index of the first one of the period: a week also shows the seven days before
	std::vector<Bucket>			curveBuckets;	///< Only their dates and their labels. Empty for a week: too few notes in one day
	std::vector<Curve>			curves;			///< The patterns which are missed the most often, MAX_CURVES at most
	std::vector<SongLine>		records;		///< Songs already played before, with a better percentage. The greatest progress first
	std::vector<SongLine>		newSongs;		///< Never played before
	std::vector<SongLine>		fullCombos;		///< First full combo of the song
	QStringList					goals;			///< Exercises whose goal is reached for the first time
	QStringList					goalKeys;		///< In the same order, see Statistics::Attempt::exercise
	std::vector<PatternLine>	better;			///< Patterns of the songs
	std::vector<PatternLine>	worse;
};
