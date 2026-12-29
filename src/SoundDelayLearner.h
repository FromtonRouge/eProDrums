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

#include <vector>

/**
 * Finds the sound delay of the metronome from what the user plays: one hit on each click, at two tempos.
 * The delay of a sound card is the same at the two tempos, the habit of a drummer to play early or late often changes:
 * the two averages are compared.
 */
class SoundDelayLearner
{
public:
	enum Part
	{
		PART_SLOW,
		PART_FAST,
		PART_COUNT
	};

	static const int BEAT_COUNT = 16;			///< Clicks of each part, one hit on each
	static const int MIN_HITS = 12;				///< Of a part, near each other
	static const int MAX_DEVIATION = 25;		///< ms, the hits of a part are too irregular above it
	static const int MAX_TEMPO_DIFFERENCE = 15;	///< ms between the averages of the two tempos
	static const int MIN_DELAY = -100;			///< ms, limits of the setting
	static const int MAX_DELAY = 300;

	struct Hit
	{
		int		beat;		///< Click of the part, from 0
		int		difference;	///< ms after its click, negative before it
		bool	bUsed;		///< false if it is far from the other ones: a mistake
	};

	struct Stats
	{
		Stats(): count(0), usedCount(0), average(0), deviation(0) {}

		bool isEnough() const {return usedCount>=MIN_HITS;}
		bool isRegular() const {return deviation<=MAX_DEVIATION;}
		bool isFound() const {return isEnough() && isRegular();}

		int		count;		///< Clicks with a hit
		int		usedCount;
		double	average;	///< ms after the clicks, of the used hits
		double	deviation;	///< Standard deviation in ms
	};

	struct Result
	{
		Result(): bFound(false), bTempo(false), bLimited(false), delay(0) {}

		bool	bFound;		///< The two parts are found
		bool	bTempo;		///< The averages of the two tempos are not the same: the delay also comes from the drummer
		bool	bLimited;	///< The average is out of the limits of the setting
		int		delay;		///< ms, the new value of the setting
		Stats	parts[PART_COUNT];
	};

	/// Clicks on which the user plays, in order. The one after the last hit can be given: the hits near it are not used
	void addBeat(Part part, int time) {_beats[part].push_back(time);}
	void addHit(Part part, int time) {_hits[part].push_back(time);}
	int getBeatCount(Part part) const {return int(_beats[part].size());}

	/// One hit for each click at most, the first one. The hits are compared with the clicks known now
	std::vector<Hit> getHits(Part part) const;

	Result compute() const;

private:
	std::vector<Hit> getHits(Part part, double earliest) const;
	static Stats getStats(std::vector<Hit>& rHits);

private:
	std::vector<int>	_beats[PART_COUNT];
	std::vector<int>	_hits[PART_COUNT];
};
