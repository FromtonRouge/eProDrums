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

#include "YargCareerLevels.h"

#include "YargCareer.h"

#include <algorithm>
#include <cmath>
#include <set>

int YargCareerLevels::Level::getSurprise() const
{
	const double SURPRISE = 1.5;
	return level>=written+SURPRISE ? 1 : level<=written-SURPRISE ? -1 : 0;
}

YargCareerLevels::YargCareerLevels(const SongHistory::Data& data, const SongAnalysis::Profile& profile, const SongAnalysis::Plays& plays):
	_bValid(profile.isValid())
{
	if (!_bValid)
	{
		return;
	}
	// The last plays of each song
	const int MAX_PLAYS = 3;
	const double NORMAL_SPEED = 0.999;
	std::map<QString, std::pair<double, int>> results;
	std::set<QString> read;
	for (auto it=plays.rbegin(); it!=plays.rend(); ++it)
	{
		const SongHistory::Play& play = **it;
		if (!play.beats.rows.empty()) {read.insert(play.songId);}
		std::pair<double, int>& rResult = results[play.songId];
		if (play.result.difficulty>=SongChart::EXPERT && play.result.speed>=NORMAL_SPEED && rResult.second<MAX_PLAYS)
		{
			rResult.first += play.result.percent;
			++rResult.second;
		}
	}

	struct Known
	{
		const SongHistory::Song*	pSong;
		double						rate;	///< Missed notes, from 0 to 1
		bool						bPlayed;
	};
	std::vector<Known> songs;
	std::vector<int> written;
	for (const auto& item : data.songs)
	{
		const SongHistory::Song& song = item.second;
		if (song.drums<0 || song.isTraining())
		{
			continue;
		}
		const auto it = results.find(song.id);
		const bool bPlayed = it!=results.end() && it->second.second>0;
		SongAnalysis::Song estimate;
		estimate.pSong = &song;
		profile.estimate(estimate);
		if (!bPlayed && !estimate.bEstimate)
		{
			continue;
		}
		const double rate = 1-(bPlayed ? it->second.first/it->second.second : estimate.estimate)/100;
		songs.push_back({&song, rate, bPlayed});
		written.push_back(std::min(song.drums, int(YargCareer::MAX_DRUMS)));
		Level& rLevel = _levels[song.id];
		rLevel.written = written.back();
		rLevel.bPlayed = bPlayed;
		rLevel.missed = song.beats.getNoteCount()>0 ? int(std::lround(rate*song.beats.getNoteCount())) : -1;
		rLevel.weakPoint = estimate.weakPoint;
		rLevel.weakCount = estimate.weakCount;
	}
	std::stable_sort(songs.begin(), songs.end(), [](const Known& a, const Known& b) {return a.rate<b.rate;});
	std::sort(written.begin(), written.end());

	// The easiest song takes the place of the easiest written one, and so on. All the songs of a difficulty are spread around it
	const double FEW_SONGS = 10; // With so few songs played, the written difficulty is worth as much as the results of the user
	const double MIN_PLAYED_TRUST = 0.8;
	const double trust = read.size()/(read.size()+FEW_SONGS);
	for (size_t i=0; i<songs.size(); ++i)
	{
		const auto range = std::equal_range(written.begin(), written.end(), written[i]);
		const double place = (double(i)-double(range.first-written.begin())+0.5)/double(range.second-range.first);
		const double own = written[i]-0.5+place;
		const double songTrust = songs[i].bPlayed ? std::max(MIN_PLAYED_TRUST, trust) : trust;
		Level& rLevel = _levels[songs[i].pSong->id];
		rLevel.level = std::clamp(songTrust*own+(1-songTrust)*rLevel.written, 0., double(YargCareer::MAX_DRUMS));
	}
}

const YargCareerLevels::Level* YargCareerLevels::find(const QString& songId) const
{
	const auto it = _levels.find(songId);
	return it==_levels.end() ? nullptr : &it->second;
}

double YargCareerLevels::getLevel(const SongHistory::Song& song) const
{
	const Level* pLevel = find(song.id);
	return pLevel ? pLevel->level : std::min(song.drums, int(YargCareer::MAX_DRUMS));
}
