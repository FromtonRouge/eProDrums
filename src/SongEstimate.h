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
#pragma once

#include "SessionReplay.h"
#include "YargReplay.h"

#include <map>
#include <vector>

/**
 * What YARG would have received in a song with other settings of eProDrums. The hits of the replay of YARG are matched
 * with the hits that eProDrums has sent during the song: the ones which do not change stay exactly as YARG has received them,
 * the other ones are removed, added or sent to another pad.
 */
class SongEstimate
{
public:
	/// A hit sent to the game
	struct Sent
	{
		int time;		///< In ms, in the session
		int note;		///< Received from the drum kit: with the time and the velocity, it says which hit it is
		int velocity;
		int pad;		///< Pad::Type sent to the game
		int source;		///< Pad::Type which was hit
	};
	typedef std::vector<Sent> List;

	SongEstimate(): _matchedCount(0) {}

	/// @return The hits sent to the game in a part of the session
	static List getSent(const SessionReplay::List& hits, int begin, int end);

	/**
	 * @param hits Received by YARG, sorted by time
	 * @param sent Sent by eProDrums with the settings of the moment, sorted by time
	 * @param songTime Time of the session when YARG has given the name of the song, in ms
	 * @return false if the hits of YARG are not the ones of the session: nothing can be said
	 */
	bool match(const std::vector<YargReplay::Hit>& hits, const List& sent, int songTime);

	/**
	 * @param sent The same hits of the drum kit with other settings
	 * @param[out] pUnknownCount Hits sent to a pad that YARG has never received in this song: they are left out
	 * @return What YARG would have received, sorted by time
	 */
	std::vector<YargReplay::Hit> convert(const List& sent, int* pUnknownCount=nullptr) const;

	int getMatchedCount() const {return _matchedCount;}

	/// @return Pad of YARG, as in SongChart, for a pad sent by eProDrums. -1 if YARG has never received it in this song
	int getPad(int sentPad) const;

	/// @return Time of the session of a time of the song, in ms
	int getSessionTime(double songTime) const;

	/// @return What YARG has received for a hit of the list given to match(), nullptr if it has received nothing
	const YargReplay::Hit* getHit(size_t sent) const {return sent<_matches.size() && _matches[sent]>=0 ? &_hits[size_t(_matches[sent])] : nullptr;}

	/// @return The hit of the session that YARG has received at this time on this pad, nullptr if there is none
	const Sent* findSent(double songTime, int pad) const;

private:
	bool tryMatch(const std::vector<YargReplay::Hit>& hits, const List& sent, int songTime);
	/// @return Offset between the two clocks for the hits of YARG from this one, in ms. false if there is none
	bool vote(size_t first, int minimum, int maximum, int& rOffset) const;
	int getOffset(int time) const;

private:
	std::vector<YargReplay::Hit>	_hits;
	List							_sent;
	std::vector<int>				_matches;	///< For each sent hit, its hit of YARG, -1 if there is none
	std::vector<int>				_offsets;	///< For each sent hit which has one, time of the session minus time of the song
	std::vector<bool>				_used;		///< Hits of YARG which have their hit of the session
	std::map<int, int>				_pads;
	int								_matchedCount;
	int								_voteHits = 0;		///< Hits of YARG used to find the offset of the clocks
	int								_velocityVotes = 0;	///< More votes for a hit with the same velocity
};
