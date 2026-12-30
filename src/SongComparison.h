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

#include "SongReport.h"

#include <QtCore/QJsonObject>
#include <QtCore/QString>
#include <QtCore/QStringList>

#include <vector>

/**
 * Two attempts of the same song: what is better and what is worse in the last one, in the whole song,
 * in each of its parts, on each pad, and in the bars where the count of errors has changed the most.
 */
struct SongComparison
{
	/// Errors of a part of the song, of a pad or of some bars, in the two attempts
	struct Change
	{
		QString	name;				///< Part of the song or pad. For the bars: name of their part, can be empty
		int		pad = -1;			///< Only for a pad
		int		firstBar = 0;		///< Only for the bars, from 1
		int		lastBar = 0;
		int		noteCount = 0;		///< Not for the bars
		int		missedBefore = 0;
		int		missedAfter = 0;
		int		extraBefore = 0;
		int		extraAfter = 0;

		int getErrorsBefore() const {return missedBefore+extraBefore;}
		int getErrorsAfter() const {return missedAfter+extraAfter;}

		/// Negative: better
		int getChange() const {return getErrorsAfter()-getErrorsBefore();}
	};

	bool isValid() const {return bValid;}

	/**
	 * @param before The older attempt
	 * @param after The one which is displayed
	 * @return Not valid, with the reason in problem, if the two attempts can not be compared
	 */
	static SongComparison create(const SongReport& before, const SongReport& after);

	/// Whole song: percent, right notes, extra hits, streak, timing. One sentence for each thing
	QStringList getSummary() const;

	/// "Bars 20 to 23 (Chorus 1): 6 errors, now 1"
	static QString getBarsText(const Change& change);

	/// "+3" or "-2" right notes of a part or of a pad, empty if it is the same
	static QString getRightText(const Change& change);

	/// @return Change of a part of the report, nullptr if this part is not in the comparison
	const Change* findPart(const SongReport::Part& part) const;
	const Change* findPad(int pad) const;

	/// For the assistants
	QJsonObject toJson() const;

	bool				bValid = false;
	QString				problem;			///< Why the attempts are not compared
	SongResult			before;				///< The older attempt
	SongResult			after;
	int					extraBefore = 0;	///< Counted in the replays
	int					extraAfter = 0;
	int					streakBefore = 0;
	int					streakAfter = 0;
	SongReport::Timing	timingBefore;
	SongReport::Timing	timingAfter;
	std::vector<Change>	parts;				///< All the parts, in the order of the song
	std::vector<double>	partStarts;			///< Same order, in s
	std::vector<Change>	pads;
	std::vector<Change>	better;				///< Bars with fewer errors, the greatest progress first
	std::vector<Change>	worse;				///< Bars with more errors, the worst first
};
