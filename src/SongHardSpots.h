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

#include <vector>

/**
 * Hard spots of a song: the bars with an error (missed note or extra hit) in most of the last attempts of this song.
 * One attempt says where the errors were this time, several attempts say where they always are.
 */
struct SongHardSpots
{
	/// Consecutive bars of the same part of the song
	struct Spot
	{
		int		firstBar = 0;		///< From 1
		int		lastBar = 0;
		QString	part;				///< Can be empty
		int		attemptCount = 0;	///< Attempts with an error in each of these bars: the lowest count of the bars
		int		errorCount = 0;		///< In all the attempts
		int		lastErrorCount = 0;	///< In the last attempt
	};

	/// A part of the song which has a name
	struct Section
	{
		QString	name;
		int		firstBar = 1;
	};

	/// Attempts needed
	static const int MIN_ATTEMPTS = 2;
	static const int MAX_LEVEL = 4;
	static const size_t MAX_SPOTS = 5;

	/// @return Attempts with an error in a bar which make it a hard one: two thirds of them, and at least two
	static int getMinCount(int attemptCount);

	/**
	 * @param older Other attempts of the song, in any order: the ones without details or with other notes are not used
	 * @param last The one which is displayed
	 */
	static SongHardSpots create(const std::vector<SongReport>& older, const SongReport& last);

	/// "Bars 20 to 23 (Chorus 1): errors in 4 of your 5 attempts"
	QString getText(const Spot& spot) const;

	/// One sentence: how many attempts were read, or why there is nothing
	QString getSummary() const;

	/// @param bar From 1
	/// @return Attempts with an error in this bar
	int getCount(int bar) const;

	/// @return From 0, no error in any attempt, to MAX_LEVEL, an error in every attempt: the color of the bar in the strip
	int getLevel(int bar) const;

	/// @return Name of the part of this bar, empty if it has none
	QString findSection(int bar) const;

	/// "Bar 34 (Chorus 1): errors in 3 of your 4 attempts"
	QString getBarText(int bar) const;

	/// For the assistants
	QJsonObject toJson() const;

	int					attemptCount = 0;	///< Attempts used, with the last one
	std::vector<Spot>	spots;				///< The ones missed the most often first
	std::vector<int>	barCounts;			///< Attempts with an error for each bar of the song, the bar 1 first. Empty without enough attempts
	std::vector<Section>	sections;		///< In the order of the song
};
