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

#include <algorithm>
#include <cmath>
#include <functional>
#include <random>
#include <string>
#include <vector>

/**
 * A hi-hat pedal and the foot of a drummer, not very regular.
 */
struct Foot
{
	const char* szName;
	int closed;			///< Positions
	int open;
	int moveTime;		///< To open or to close, in ms
	int openLead;		///< The pedal begins to open before the hit
	int closeLead;		///< The pedal begins to close before the next hit
	int interval;		///< Between two messages of the pedal, in ms
	int step;			///< Precision of the position
	int noise;
	int bounce;			///< Small movement of the foot on the closed hits

	struct Hit
	{
		int time;
		bool bOpen;
	};

	typedef std::function<void(int time, int position)> PedalHandler; ///< position is -1 for a hit

	static int vary(int value, int deviation, std::mt19937& rGenerator)
	{
		return value-deviation+int(rGenerator()%(2*deviation+1));
	}

	/**
	 * Calls the handler for each message, sorted by time. The pedal is closed at the beginning, and at the end if the last hit is closed.
	 */
	std::vector<Hit> play(const std::vector<Hit>& expected, int begin, int end, std::mt19937& rGenerator, const PedalHandler& handler) const
	{
		std::vector<Hit> hits;
		for (const Hit& hit : expected) {hits.push_back(Hit{vary(hit.time, 12, rGenerator), hit.bOpen});}

		// Targets of the pedal
		struct Move {int time; double target; int duration;};
		std::vector<Move> moves;
		for (size_t i=0; i<hits.size(); ++i)
		{
			const bool bPreviousOpen = i>0 && hits[i-1].bOpen;
			const int rest = i>0 && hits[i].time-hits[i-1].time>2000 ? 700 : 0; // The foot is ready before the first hit
			if (hits[i].bOpen && !bPreviousOpen) {moves.push_back(Move{hits[i].time-rest-vary(openLead, 10, rGenerator), double(vary(open, 5, rGenerator)), vary(moveTime, moveTime/6, rGenerator)});}
			if (!hits[i].bOpen && bPreviousOpen) {moves.push_back(Move{hits[i].time-rest-vary(closeLead, 10, rGenerator), double(closed), vary(moveTime, moveTime/6, rGenerator)});}
			if (!hits[i].bOpen && bounce>0)
			{
				moves.push_back(Move{hits[i].time+60, double(closed+rGenerator()%(bounce+1)), 60});
				moves.push_back(Move{hits[i].time+130, double(closed), 60});
			}
		}
		std::sort(moves.begin(), moves.end(), [](const Move& a, const Move& b) {return a.time<b.time;});

		double position = closed;
		double from = closed;
		const Move* pMove = nullptr;
		size_t nextMove = 0;
		size_t nextHit = 0;
		int sent = -1;
		for (int time=begin; time<end; ++time)
		{
			if (nextMove<moves.size() && moves[nextMove].time<=time)
			{
				pMove = &moves[nextMove++];
				from = position;
			}
			if (pMove)
			{
				const double x = std::min(1., double(time-pMove->time+1)/std::max(1, pMove->duration));
				position = from+(pMove->target-from)*x*x*(3-2*x);
			}
			if ((time-begin)%interval==0)
			{
				const int value = int(std::lround((position+(noise ? vary(0, noise, rGenerator) : 0))/step))*step;
				const int limited = std::max(0, std::min(127, value));
				if (limited!=sent)
				{
					sent = limited;
					handler(time, sent);
				}
			}
			for (; nextHit<hits.size() && hits[nextHit].time<=time; ++nextHit) {handler(time, -1);}
		}
		return hits;
	}

	/// @param pattern 'x' closed, 'o' open
	static std::vector<Hit> createHits(int time, int interval, const std::string& pattern, int count)
	{
		std::vector<Hit> hits;
		for (int i=0; i<count; ++i)
		{
			for (char c : pattern)
			{
				if (c!='.') {hits.push_back(Hit{time, c=='o'});}
				time += interval;
			}
		}
		return hits;
	}
};
