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

class HitFilter;

/**
 * Finds the correction of the double hits of a trigger from what the user plays: some separate strong hits, then a roll.
 * The hits must not be filtered.
 */
class DoubleHitLearner
{
public:
	struct Hit
	{
		int time;
		int velocity;
	};
	typedef std::vector<Hit> Hits;

	struct Result
	{
		Result(): bFound(false), maskTime(0), retrigWindow(Trigger::DEFAULT_RETRIG_WINDOW), retrigLevel(0),
			hitCount(0), falseCount(0), removedCount(0), rollCount(0), rollIgnoredCount(0), rollLostCount(0) {}

		bool bFound;			///< There are some false hits, otherwise there is nothing to correct

		/// Same settings as in Trigger
		int maskTime;
		int retrigWindow;
		int retrigLevel;

		int hitCount;			///< Real separate hits
		int falseCount;			///< Hits received after them
		int removedCount;		///< False hits ignored with these settings
		int rollCount;
		int rollIgnoredCount;
		int rollLostCount;		///< Ignored hits of the roll that look real
	};

	static const int MAX_FALSE_TIME = 500; ///< In ms, a hit is not a rebound anymore after this time

	/// @param bDoubles The second part is not a roll: two quick hits, a pause, and so on. It is easier with the foot
	explicit DoubleHitLearner(bool bDoubles=false);

	/// The hits separated by less than MAX_FALSE_TIME are grouped: the first one is real, the other ones are false
	void addSingleHit(int time, int velocity);

	/// To be called when nothing is played for a while, or at the end
	void endGroup();

	/// All the hits of the roll, with their false hits
	void addRollHit(int time, int velocity);

	const std::vector<Hits>& getGroups() const {return _groups;}
	const Hits& getRoll() const {return _roll;}
	int getFalseCount() const;
	int getPlayedTwiceCount() const {return _playedTwiceCount;}	///< Groups refused because their second hit looks real

	/**
	 * The lightest correction that removes the false hits and keeps the roll.
	 */
	Result compute() const;

private:
	bool isLikeFalseHit(int interval, int level) const;

	/// Also counts the false hits that arrive at the same speed as the roll: they can't be told from the real ones
	void countRoll(HitFilter& rFilter, Result& rResult) const;

private:
	bool				_bDoubles;
	Hits				_group;
	std::vector<Hits>	_groups;
	Hits				_roll;
	int					_playedTwiceCount;
};
