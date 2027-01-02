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

#include "SongChart.h"
#include "YargReplay.h"

/**
 * A song played by a drummer: each note is right or missed, and each hit has its note or is an extra hit. Same rules as YARG.
 */
struct SongPlay
{
	enum State
	{
		MISSED,
		RIGHT,
		GIVEN,	///< Right without its own hit: in a roll, or a fill that the drummer does not play
		FREE	///< Not counted: ending of the song
	};

	struct Note
	{
		int		chord;		///< In the track
		int		pad;		///< As in SongChart
		double	time;		///< In s
		int		state;
		double	offset;		///< In ms, positive when the hit is late. Only for RIGHT
	};

	struct ExtraHit
	{
		double	time;		///< In s
		int		pad;
		double	velocity;	///< From 0 to 1
	};

	/// Same numbers as in YARG: the notes are the ones of the replay
	bool isExact(const YargReplay::Player& player) const;

	/**
	 * YARG fills the gauge twice for a phrase which is shared with another instrument. In a band, all the players of this phrase must have it:
	 * the other ones are not read, so the numbers of YARG say if the bonus was given.
	 */
	static void findUnisonBonus(const SongChart& chart, const SongChart::Track& track, YargReplay::Player& rPlayer);

	static SongPlay compute(const SongChart& chart, const SongChart::Track& track, const YargReplay::Player& player);

	std::vector<Note>		notes;		///< In the order of the song
	std::vector<ExtraHit>	extraHits;
	int						rightCount = 0;
	int						noteCount = 0;
	int						longestStreak = 0;
	int						phraseCount = 0;		///< Star power phrases
	int						activationCount = 0;	///< Star power activations
};
