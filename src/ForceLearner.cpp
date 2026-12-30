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
#include "ForceLearner.h"

#include <algorithm>
#include <cmath>

namespace
{
	const int MAX_VELOCITY(127);
	const size_t MIN_HITS(6);			// Of each kind
	const size_t ERROR_RATIO(10);		// One hit of 10 can be a mistake

	/// @param bBeat Hits on the beats, or between them
	std::vector<int> getVelocities(const std::vector<ForceLearner::Hit>& hits, bool bBeat)
	{
		std::vector<int> velocities;
		for (const ForceLearner::Hit& hit : hits)
		{
			if (hit.bBeat==bBeat) {velocities.push_back(hit.velocity);}
		}
		std::sort(velocities.begin(), velocities.end());
		return velocities;
	}

	/// Without the mistakes. The velocities are sorted
	int getLowest(const std::vector<int>& velocities) {return velocities[velocities.size()/ERROR_RATIO];}
	int getHighest(const std::vector<int>& velocities) {return velocities[velocities.size()-1-velocities.size()/ERROR_RATIO];}

	int clamp(int value, int minimum, int maximum) {return std::max(minimum, std::min(value, maximum));}
}

/**
 * The hit belongs to the nearest beat, which may not be received yet.
 */
bool ForceLearner::isOnBeat(int time) const
{
	std::vector<Beat>::const_iterator itNext = std::upper_bound(_beats.begin(), _beats.end(), time, [](int t, const Beat& beat) {return t<beat.time;});
	if (itNext==_beats.begin())
	{
		return itNext->bBeat;
	}
	const std::vector<Beat>::const_iterator itPrevious = itNext-1;
	if (itNext==_beats.end())
	{
		--itNext;
	}
	const std::vector<Beat>::const_iterator itFirst = itNext==_beats.begin() ? itNext : itNext-1;
	const int interval = itNext->time-itFirst->time;
	return interval>0 && 2*(time-itPrevious->time)>interval ? !itPrevious->bBeat : itPrevious->bBeat;
}

std::vector<ForceLearner::Hit> ForceLearner::getHits(Part part) const
{
	std::vector<Hit> hits(_hits[part]);
	for (size_t i=0; i<hits.size(); ++i)
	{
		hits[i].bBeat = _beats.size()>1 ? isOnBeat(hits[i].time) : i%2==0; // Without a metronome, only the order is known
	}
	return hits;
}

ForceLearner::Result ForceLearner::compute(const ScoreMatcher::ForceCheck& current) const
{
	Result result;
	result.check = current;

	const std::vector<Hit> accentHits = getHits(PART_ACCENTS);
	const std::vector<int> accents = getVelocities(accentHits, true);
	const std::vector<int> normals = getVelocities(accentHits, false);
	result.accentCount = int(accents.size());
	if (!normals.empty())
	{
		result.normalVelocity = normals[(normals.size()-1)/2];
		result.bTooLoud = ScoreMatcher::ForceCheck().getAccentLimit(result.normalVelocity)>MAX_VELOCITY;
	}
	if (std::min(accents.size(), normals.size())>=MIN_HITS && getLowest(accents)>getHighest(normals))
	{
		const double limit = (getLowest(accents)+getHighest(normals))/2.;
		result.bAccents = true;
		result.check.accentPercent = clamp(int(std::lround(100*(limit/result.normalVelocity-1))), ScoreMatcher::ForceCheck::MIN_ACCENT_PERCENT, ScoreMatcher::ForceCheck::MAX_ACCENT_PERCENT);
	}
	const double accentLimit = result.check.getAccentLimit(result.normalVelocity);
	result.rightAccents = int(std::count_if(accents.begin(), accents.end(), [accentLimit](int velocity) {return velocity>=accentLimit;}));

	const std::vector<Hit> ghostHits = getHits(PART_GHOSTS);
	const std::vector<int> ghosts = getVelocities(ghostHits, false);
	const std::vector<int> loud = getVelocities(ghostHits, true);
	result.ghostCount = int(ghosts.size());
	if (std::min(ghosts.size(), loud.size())>=MIN_HITS && getHighest(ghosts)<getLowest(loud))
	{
		result.bGhosts = true;
		result.check.ghostLimit = clamp((getHighest(ghosts)+getLowest(loud)+1)/2, ScoreMatcher::ForceCheck::MIN_GHOST_LIMIT, ScoreMatcher::ForceCheck::MAX_GHOST_LIMIT);
	}
	const int ghostLimit = result.check.ghostLimit;
	result.rightGhosts = int(std::count_if(ghosts.begin(), ghosts.end(), [ghostLimit](int velocity) {return velocity<ghostLimit;}));
	return result;
}
