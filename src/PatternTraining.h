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

#include "SongAnalysis.h"
#include "SongPassage.h"
#include "Statistics.h"

#include <QtCore/QDate>
#include <QtCore/QString>

#include <vector>

/**
 * How a pattern becomes a habit: exercises from the pattern alone to the real songs, short reviews on other days, then the proof in the songs.
 */
namespace PatternTraining
{
	/// Bars around a pattern: what is played before and after it
	typedef std::vector<SongPassage::PatternBar> Bars;

	/// The pattern alone, with silences then without them. The most missed note is orange
	Bars createAlone(const SongPattern& pattern, int note);

	/// In a simple groove, more and more often. A fill is at the end of the bars. A drum on the last sixteenth note of the pattern leads to a kick, as in the songs
	Bars createGroove(const SongPattern& pattern);

	/// Same rhythm with its pads in another order each time, to read them. Empty if there is only one pad
	Bars createReading(const SongPattern& pattern);

	/**
	 * From the easiest one to the songs. The files of the songs are read again.
	 * @param pError Why there is no exercise
	 */
	std::vector<SongPassage::Exercise> createExercises(const SongAnalysis::WeakPattern& pattern, const SongHistory::Data& data, QString* pError=nullptr);

	enum State
	{
		TO_WORK_ON,		///< Not practiced yet, or missed again in the songs
		IN_PROGRESS,
		TO_CONFIRM,		///< The exercises are done: the songs must say the same thing
		ACQUIRED
	};
	QString getStateText(int state);
	QString getStateKey(int state);	///< For the assistant

	struct Progress
	{
		int					state = TO_WORK_ON;
		int					doneCount = 0;		///< Exercises whose goal is reached
		int					exerciseCount = 0;
		QDate				review;				///< Next day to play it again, not valid if some exercises are not done
		SongAnalysis::Rate	songs;				///< In the songs played after the day of the first exercise
	};

	/// Days between two reviews: longer and longer
	const std::vector<int>& getReviewDays();

	/**
	 * @param attempts All the attempts of the exercises, the oldest one first
	 * @param kit Only this drum kit, empty for all of them
	 */
	Progress getProgress(const SongHistory::Practice& practice, const std::vector<Statistics::Attempt>& attempts, const SongAnalysis::Plays& plays, const QString& kit, const QDate& today=QDate::currentDate());
}
