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

#include "Score.h"

#include <QtCore/QString>

#include <map>
#include <vector>

class MidiMessage;

/**
 * Compares the hits of the user with the notes of a score: missing hits, hi-hat not in the right state, early or late...
 */
class ScoreMatcher
{
public:
	/// A hit is compared with a note if it is nearer than this time, in ms
	static const int WINDOW = 100;

	/// The first hit of a flam is this time before the second one, in ms
	static const int GRACE_TIME = 35;

	/// Note of the score, at the time when it must be played
	struct Expected
	{
		double			time;		///< In ms
		int				padType;
		Score::HiHat	hiHat;
		bool			bGrace;
	};

	struct Hit
	{
		int				time;
		int				padType;	///< Pad which was hit
		int				sentPadType;///< Pad received by the game, it can be converted
		int				velocity;
		Score::HiHat	hiHat;		///< State of the hi-hat in the engine, HIHAT_ANY for the other pads
		int				ignoreReason;	///< See MidiMessage::IgnoreReason
	};

	enum Status
	{
		PENDING,		///< Not played yet
		RIGHT,
		WRONG_HIHAT,	///< On time, but open instead of closed...
		WRONG_PAD,		///< Another pad was hit at this time
		REMOVED,		///< eProDrums has not sent the hit
		MISSING,
		STATUS_COUNT
	};

	struct Result
	{
		Status	status;
		int		hit;		///< Index of the hit, -1 if there is none
		double	difference;	///< In ms, positive if the hit is late
	};

	struct Stats
	{
		Stats(): count(0), right(0), average(0), deviation(0) {}

		int		count;
		int		right;
		double	average;	///< In ms, only for the notes found
		double	deviation;
	};

	struct Report
	{
		Report() {for (int& rCount : counts) {rCount = 0;}}

		std::vector<Result>		notes;			///< One for each expected note
		std::vector<int>		extraHits;		///< Indexes of the hits which are not in the score
		int						counts[STATUS_COUNT];
		Stats					all;
		std::map<int, Stats>	pads;

		int getPlayedCount() const {return all.count;} ///< Without the pending notes
	};

	/// @return false if the message is not a hit
	static bool read(const MidiMessage& message, Hit& rHit);

	/// The crashes are the same instrument
	static int getInstrument(int padType);

	/**
	 * @param expected Sorted by time
	 * @param now The notes after this time are pending if they are not played
	 */
	static Report compare(const std::vector<Expected>& expected, const std::vector<Hit>& hits, double now);

	static QString getStatusKey(Status status);
	static QString getHiHatName(Score::HiHat state);

private:
	static bool isRightHiHat(Score::HiHat expected, Score::HiHat played);
};
