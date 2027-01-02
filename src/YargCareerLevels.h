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

#include <map>

/**
 * How hard each song is for the user, on the scale of the difficulty written in the songs. There are as many easy songs and hard songs as
 * with the written difficulty, but not the same ones: a slow song with a pattern that the user often misses is harder than what its author has written.
 */
class YargCareerLevels
{
public:
	struct Level
	{
		double	level = 0;			///< From 0 to YargCareer::MAX_DRUMS
		int		written = 0;
		int		missed = -1;		///< Notes that the user should miss, or misses on average in the last plays. -1 if it is not known
		bool	bPlayed = false;
		QString	weakPoint;			///< Pattern of this song that the user misses the most, can be empty
		int		weakCount = 0;		///< How many times it is in the song

		/// The user is surprised by the written difficulty: 1 if the song is harder for them, -1 if it is easier
		int getSurprise() const;
	};

	YargCareerLevels() = default;

	/// @param plays The ones of the profile. Songs played in Expert: their results are better than an estimate
	YargCareerLevels(const SongHistory::Data& data, const SongAnalysis::Profile& profile, const SongAnalysis::Plays& plays);

	/// Enough songs were played. Otherwise, the written difficulty is used
	bool isValid() const {return _bValid;}

	/// @return Null if nothing is known, the written difficulty is then used
	const Level* find(const QString& songId) const;

	double getLevel(const SongHistory::Song& song) const;

private:
	bool					_bValid = false;
	std::map<QString, Level>	_levels;
};
