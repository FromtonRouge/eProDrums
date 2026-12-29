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

#include "Trigger.h"

#include <vector>

/**
 * Finds the minimum velocity of a trigger from what the user plays: normal hits on the beats and the softest useful ones between them,
 * then everything else but this trigger. The hits must not be filtered.
 */
class MinimumVelocityLearner
{
public:
	struct Hit
	{
		int time;
		int velocity;
	};

	/// A real hit with the false ones around it
	struct Group
	{
		Group(): real(-1) {}

		std::vector<Hit>	hits;
		int					real;	///< Index of the real hit, -1 if all of them are false
	};

	struct Result
	{
		Result(): bFound(false), minimumVelocity(0), hitCount(0), softest(0), falseCount(0), strongestFalse(0), removedCount(0) {}

		bool bFound;			///< The minimum velocity removes some false hits
		int minimumVelocity;	///< Same setting as in Trigger
		int hitCount;			///< Real hits
		int softest;			///< Velocity of the softest real hit
		int falseCount;
		int strongestFalse;
		int removedCount;		///< False hits under the minimum velocity
	};

	static const int GROUP_TIME = 200; ///< In ms, the hits separated by less than this time are in the same group

	/// @param trigger The false hits which are already removed by its mask time and its retrig do not count
	explicit MinimumVelocityLearner(const Trigger& trigger=Trigger());

	/// Click of the metronome, on the beats and between them: a hit far from all of them is false
	void addClick(int time) {_clicks.push_back(time);}

	/// Without the metronome, the strongest hit of each group is real
	void forgetClicks() {_clicks.clear();}

	void addHit(int time, int velocity);

	/// Received while the user does not play this trigger
	void addFalseHit(int time, int velocity) {_falseHits.push_back(Hit{time, velocity});}

	int getHitCount() const;
	std::vector<Group> getGroups() const;
	const std::vector<Hit>& getFalseHits() const {return _falseHits;}

	/// The false hits of the groups, then the ones received while the trigger was not played
	Result compute() const;

private:
	bool isOnClick(int time) const;

private:
	Trigger							_trigger;
	std::vector<int>				_clicks;
	std::vector<std::vector<Hit>>	_groups;
	std::vector<Hit>				_falseHits;
};
