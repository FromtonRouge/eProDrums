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
#include "TechniqueSpeed.h"
#include "YargCareer.h"
#include "YargCareerLevels.h"

#include <set>
#include <vector>

/**
 * What to practice before a tier of a career: the patterns that the user misses and which are in its songs, its hardest song and its fastest one.
 */
struct YargCareerTraining
{
	struct Pattern
	{
		SongAnalysis::WeakPattern	pattern;
		int							count = 0;	///< How many times it is in the songs of the tier
	};
	static const int MAX_PATTERNS = 3;
	static const int MIN_COUNT = 8;		///< Less often, it does not make the tier harder

	/// Nothing is known about the songs of this tier
	bool isEmpty() const {return patterns.empty() && hardest.isEmpty() && fastest.isEmpty();}

	/// @param finished Ids of the songs which do not have to be prepared
	/// @param speeds What the user plays well, see TechniqueSpeed::create()
	static YargCareerTraining create(const YargCareer::Tier& tier, const std::set<QString>& finished, const SongHistory::Data& data, const SongAnalysis::Profile& profile, const YargCareerLevels& levels, const std::vector<TechniqueSpeed::Level>& speeds);

	std::vector<Pattern>	patterns;		///< The most useful one first

	QString					hardest;		///< Id of a song, empty if it is not known
	int						missed = 0;		///< See YargCareerLevels::Level
	bool					bPlayed = false;	///< Same one
	int						firstBar = 0;	///< From 1: where the hardest pattern of this song is for the first time, or where the user has the most errors. 0 if it is not known
	int						lastBar = 0;

	QString					fastest;		///< Id of a song with something faster than what the user plays well, empty if there is none
	int						technique = TechniqueSpeed::COUNT;
	int						speed = 0;		///< See TechniqueSpeed
	int						comfort = 0;
};
