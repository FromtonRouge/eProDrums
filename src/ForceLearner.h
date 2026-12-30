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

#include "ScoreMatcher.h"

#include <vector>

/**
 * Finds how to check the accents and the ghost notes from what the user plays with the metronome: accents on the beats with normal hits between them,
 * then normal hits on the beats with ghost notes between them. Each value is halfway between the two kinds of hits.
 */
class ForceLearner
{
public:
	enum Part
	{
		PART_ACCENTS,
		PART_GHOSTS,
		PART_COUNT
	};

	struct Hit
	{
		int		time;
		int		velocity;
		bool	bBeat;	///< On a beat, otherwise between two beats
	};

	struct Result
	{
		Result(): bAccents(false), bGhosts(false), bTooLoud(false), normalVelocity(0), accentCount(0), rightAccents(0), ghostCount(0), rightGhosts(0) {}

		ScoreMatcher::ForceCheck check;	///< The values which are not found are not changed

		bool	bAccents;		///< Found: the accents are louder than the normal hits
		bool	bGhosts;		///< Found: the ghost notes are softer than the normal hits
		bool	bTooLoud;		///< The normal hits are near the maximum velocity: there is no room for the accents
		int		normalVelocity;	///< Of the hits between the accents
		int		accentCount;
		int		rightAccents;	///< With these values
		int		ghostCount;
		int		rightGhosts;
	};

	/// @param bBeat false between two beats
	void addBeat(int time, bool bBeat) {_beats.push_back(Beat{time, bBeat});}
	void addHit(Part part, int time, int velocity) {_hits[part].push_back(Hit{time, velocity, true});}

	/// The hits are compared with the beats known now: a hit can be received a bit before its beat
	std::vector<Hit> getHits(Part part) const;
	int getHitCount(Part part) const {return int(_hits[part].size());}

	Result compute(const ScoreMatcher::ForceCheck& current) const;

private:
	struct Beat
	{
		int		time;
		bool	bBeat;
	};

	bool isOnBeat(int time) const;

private:
	std::vector<Beat>	_beats;	///< Regular, on a beat and between two beats in turn
	std::vector<Hit>	_hits[PART_COUNT];
};
