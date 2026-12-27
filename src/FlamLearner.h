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

#include <QtGui/QPolygonF>

#include <vector>

/**
 * Finds the settings of the flams from what the user plays: some flams, then a roll.
 */
class FlamLearner
{
public:
	struct Flam
	{
		int time;		///< Between the two hits, in ms
		int first;		///< Velocities
		int second;
	};

	struct Hit
	{
		int time;
		int velocity;
	};

	struct Result
	{
		Result(): roll(0), flamCount(0), recognizedCount(0), rollCount(0), convertedCount(0) {}

		/// Same settings as in Pad
		QPolygonF curve;
		int roll;

		int flamCount;
		int recognizedCount;	///< Flams converted with these settings
		int rollCount;
		int convertedCount;		///< Hits of the roll converted by mistake
	};

	static const int MAX_FLAM_TIME = 150; ///< In ms, same limit as in the editor of the function

	FlamLearner();

	/// The hits separated by less than MAX_FLAM_TIME are grouped, a flam is a group of two hits
	void addFlamHit(int time, int velocity);

	/// To be called when nothing is played for a while, or at the end
	void endGroup();

	void addRollHit(int time, int velocity) {_roll.push_back(Hit{time, velocity});}

	const std::vector<Flam>& getFlams() const {return _flams;}
	const std::vector<Hit>& getRoll() const {return _roll;}
	int getSingleCount() const {return _singleCount;}		///< Groups of one hit
	int getMultipleCount() const {return _multipleCount;}	///< Groups of more than two hits

	/**
	 * The most tolerant settings that keep the hits of the roll on their pad.
	 * @param currentRoll Current value of "Cancel in a roll", kept if it is enough
	 */
	Result compute(int currentRoll) const;

private:
	int countRecognized(const QPolygonF& curve) const;

	/// Same rule as in Pad::applyFlamAndGhost()
	int countConverted(const QPolygonF& curve, int roll) const;

private:
	std::vector<Hit>	_group;
	std::vector<Flam>	_flams;
	std::vector<Hit>	_roll;
	int					_singleCount;
	int					_multipleCount;
};
