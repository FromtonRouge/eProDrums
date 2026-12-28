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

#include "MidiSession.h"

#include <utility>
#include <vector>

class Slot;

/**
 * Finds the settings of the hi-hat pedal from what the user plays with the metronome: closed hits, open hits,
 * then measures with three closed hits and an open one. The expected state of each hit is known,
 * the settings that give the fewest wrong hits in the engine are kept.
 */
class HiHatLearner
{
public:
	struct Hit
	{
		int time;
		int velocity;
	};

	struct Point
	{
		int time;
		int position;	///< 0 = closed, 127 = open
	};

	/// Same settings as in HiHatPedalElement
	struct Settings
	{
		int securityPosition;
		int controlPosition;
		int openSpeed;
		int closeSpeed;
	};

	struct Result
	{
		Result(): bFound(false), bUnchanged(false), settings(), bPositionUsed(false), bSpeedUsed(false), hitCount(0), rightCount(0), previousRightCount(0), lateCount(0) {}

		bool bFound;
		bool bUnchanged;		///< The settings of the slot are already as good, they are kept
		Settings settings;
		bool bPositionUsed;		///< The detection by position is on in the slot, controlPosition is used
		bool bSpeedUsed;		///< Same thing with the speeds. Turned on if the slot has no detection at all
		int hitCount;			///< Hits of the measures
		int rightCount;			///< Hits of the measures in the right state with these settings
		int previousRightCount;	///< Same thing with the settings of the slot
		int lateCount;			///< Open hits received before the pedal has moved, no setting can open them
	};

	enum MeasureResult
	{
		MEASURE_OK,
		MEASURE_MISSING_HIT,
		MEASURE_TOO_MANY_HITS,
		MEASURE_NOT_OPEN,		///< The pedal does not go up on the last hit
		MEASURE_NOT_CLOSED		///< The pedal is still up on another hit
	};

	static constexpr int MEASURE_LENGTH = 4;	///< Hits of a measure, only the last one is open
	static constexpr int MIN_TRAVEL = 20;		///< Of the pedal between closed and open

	/// @param position Of the pedal at the beginning: a still pedal sends nothing
	explicit HiHatLearner(int position);

	void addPedal(int time, int position);
	void addHit(int time, int velocity) {_hits.push_back(Hit{time, velocity});}

	void addClosedHit(int time) {_closedHits.push_back(time);}

	/// @return false if the pedal is not higher than for the closed hits
	bool addOpenHit(int time);

	/**
	 * The hits are the ones already given to addHit().
	 * @param beats Times of the clicks
	 */
	MeasureResult addMeasure(const std::vector<int>& beats);

	const std::vector<Point>& getPedal() const {return _pedal;}
	int getClosedHitCount() const {return int(_closedHits.size());}
	int getOpenHitCount() const {return int(_openHits.size());}
	int getMeasureCount() const {return int(_rhythmHits.size())/MEASURE_LENGTH;}

	/// Hits of the accepted measures, in the order of the measures
	const std::vector<int>& getRhythmHits() const {return _rhythmHits;}

	int getPosition(int time) const;

	/**
	 * The detections used are the ones of the slot, only their values are changed. The slot itself does not change.
	 */
	Result compute(const Slot& slot) const;

	/// @return For each hit of getRhythmHits(), true if it is open with the settings
	std::vector<bool> getOpenHits(const Slot& slot, const Result& result) const;

private:
	class Bench;

	/// Highest or lowest position between two times
	std::pair<int, int> getRange(int begin, int end) const;
	int getMedian(const std::vector<int>& times) const;

private:
	std::vector<Point>	_pedal;
	std::vector<Hit>	_hits;
	std::vector<int>	_closedHits;	///< Times
	std::vector<int>	_openHits;
	std::vector<int>	_rhythmHits;
};
