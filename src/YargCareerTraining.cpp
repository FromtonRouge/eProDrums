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

#include "YargCareerTraining.h"

#include <algorithm>

YargCareerTraining YargCareerTraining::create(const YargCareer::Tier& tier, const std::set<QString>& finished, const SongHistory::Data& data, const SongAnalysis::Profile& profile, const YargCareerLevels& levels, const std::vector<TechniqueSpeed::Level>& speeds)
{
	YargCareerTraining training;
	std::vector<const SongHistory::Song*> songs;
	for (const YargCareer::Song& item : tier.songs)
	{
		const SongHistory::Song* pSong = data.find(item.songId);
		if (pSong && finished.find(item.songId)==finished.end()) {songs.push_back(pSong);}
	}

	for (const SongAnalysis::WeakPattern& pattern : profile.getPatterns())
	{
		Pattern item{pattern, 0};
		for (const SongHistory::Song* pSong : songs) {item.count += SongAnalysis::count(*pSong, pattern.family);}
		if (item.count>=MIN_COUNT) {training.patterns.push_back(item);}
	}
	// What the user should win
	const auto getGain = [](const Pattern& item) {return item.count*(item.pattern.rate-item.pattern.usualRate);};
	std::stable_sort(training.patterns.begin(), training.patterns.end(), [&getGain](const Pattern& a, const Pattern& b) {return getGain(a)>getGain(b);});
	training.patterns.resize(std::min(training.patterns.size(), size_t(MAX_PATTERNS)));

	const SongHistory::Song* pHardest = nullptr;
	double level = -1;
	for (const SongHistory::Song* pSong : songs)
	{
		const YargCareerLevels::Level* pLevel = levels.find(pSong->id);
		if (pLevel && pLevel->missed>0 && pLevel->level>level)
		{
			level = pLevel->level;
			pHardest = pSong;
			training.missed = pLevel->missed;
			training.bPlayed = pLevel->bPlayed;
		}
	}
	if (pHardest)
	{
		training.hardest = pHardest->id;
		const SongBeats* pPlayed = nullptr;
		for (const SongHistory::Play& play : data.plays) {pPlayed = play.songId==pHardest->id && !play.beats.rows.empty() ? &play.beats : pPlayed;}
		const SongBeats::Row* pWorst = nullptr;
		double worst = 0;
		for (const SongBeats::Row& row : (pPlayed ? *pPlayed : pHardest->beats).rows)
		{
			const double missed = pPlayed ? row.missedCount : row.count>0 ? profile.getRate(row)*row.noteCount/row.count : 0;
			if (missed>worst)
			{
				pWorst = &row;
				worst = missed;
			}
		}
		if (pWorst)
		{
			const int BARS = 2; // The pattern can be at the end of its bar
			training.firstBar = pWorst->bar+1;
			training.lastBar = pWorst->bar+BARS;
		}
	}

	double most = 1;
	for (const SongHistory::Song* pSong : songs)
	{
		const TechniqueSpeed::SongSpeeds& songSpeeds = TechniqueSpeed::getSongSpeeds(pSong->beats);
		for (const TechniqueSpeed::Level& known : speeds)
		{
			const int speed = known.isKnown() ? songSpeeds[size_t(known.technique)] : 0;
			if (speed>known.comfort*most)
			{
				most = double(speed)/known.comfort;
				training.fastest = pSong->id;
				training.technique = known.technique;
				training.speed = speed;
				training.comfort = known.comfort;
			}
		}
	}
	return training;
}
