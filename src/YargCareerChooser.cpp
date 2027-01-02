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

#include "YargCareerChooser.h"

#include "SongInfo.h"

#include <QtCore/QRegularExpression>

#include <algorithm>
#include <cmath>
#include <random>

namespace
{
	QString getArtistKey(const QString& artist) {return artist.simplified().toCaseFolded();}

	/// The year can be written with other texts
	int getYear(const QString& text)
	{
		static const QRegularExpression YEAR("(\\d{4})");
		return YEAR.match(text).captured(1).toInt();
	}
}

struct YargCareerChooser::Context
{
	QSet<QString>			ids;
	QSet<QString>			names;
	std::map<QString, int>	artists;
	std::map<QString, int>	styles;		///< Of the tier
	std::vector<int>		work;		///< Songs of the career for each technique to work on
	int						workCount = 0;	///< Songs of the tier to work on
};

/// "Title (Live)" and "Title [2x bass pedal]" are the same song
QString YargCareerChooser::getSongName(const QString& title, const QString& artist)
{
	static const QRegularExpression VERSION("\\s*[\\(\\[][^\\)\\]]*[\\)\\]]\\s*$");
	const QString clean = title.simplified().toCaseFolded();
	const QString base = QString(clean).remove(VERSION);
	return (base.isEmpty() ? clean : base)+"\n"+getArtistKey(artist);
}

YargCareerChooser::YargCareerChooser(const SongHistory::Data& data, const SongAnalysis::TechniqueLevels& levels, const YargCareer::Criteria& criteria, const std::vector<YargRefusal>& refusals):
	_data(data),
	_work(criteria.getTechniques(YargCareer::WORK_ON)),
	_bMoreStyles(!criteria.moreStyles.isEmpty())
{
	QSet<QString> played;
	for (const SongHistory::Play& play : data.plays) {played.insert(play.songId);}
	QSet<QString> refusedNames;
	QSet<QString> refusedArtists;
	for (const YargRefusal& refusal : refusals)
	{
		refusal.songId.isEmpty() ? refusedArtists.insert(getArtistKey(refusal.artist)) : refusedNames.insert(getSongName(refusal.title, refusal.artist));
	}
	const auto getStyles = [](const QStringList& names)
	{
		QSet<QString> keys;
		for (const QString& name : names) {keys.insert(SongInfo::getStyleKey(name));}
		return keys;
	};
	const QSet<QString> moreStyles = getStyles(criteria.moreStyles);
	const QSet<QString> refusedStyles = getStyles(criteria.refusedStyles);
	const QList<int> avoided = criteria.getTechniques(YargCareer::AVOID);
	const auto isIn = [](double value, double min, double max) {return (min<=0 || value>=min) && (max<=0 || (value>0 && value<=max));};

	std::map<QString, size_t> indexes; // By name of song
	for (const auto& item : data.songs)
	{
		const SongHistory::Song& song = item.second;
		const int SECONDS = 60;
		if (!song.hasNotes() || song.isTraining() || song.checksum.isEmpty() || song.path.isEmpty() || song.drums<0
			|| !isIn(std::round(song.tempo), criteria.minTempo, criteria.maxTempo)
			|| !isIn(song.length, criteria.minLength*SECONDS, criteria.maxLength*SECONDS)
			|| !isIn(getYear(song.year), criteria.minYear, criteria.maxYear)
			|| (criteria.kind!=SongAnalysis::ALL && played.contains(song.id)!=(criteria.kind==SongAnalysis::PLAYED))
			|| (criteria.bElite && song.eliteNotes<=0))
		{
			continue;
		}
		Candidate candidate;
		candidate.pSong = &song;
		candidate.name = getSongName(song.title, song.artist);
		candidate.artist = getArtistKey(song.artist);
		candidate.style = SongInfo::getStyleKey(song.style);
		if (refusedNames.contains(candidate.name) || refusedArtists.contains(candidate.artist) || refusedStyles.contains(candidate.style)
			|| std::any_of(avoided.begin(), avoided.end(), [&](int technique) {return levels.match(song, technique, SongAnalysis::WITH);}))
		{
			continue;
		}
		for (int technique : _work) {candidate.work.push_back(levels.match(song, technique, SongAnalysis::WITH));}
		candidate.bPreferred = moreStyles.contains(candidate.style);
		const auto it = indexes.find(candidate.name);
		if (it==indexes.end())
		{
			indexes[candidate.name] = _candidates.size();
			_candidates.push_back(candidate);
		}
		else if (played.contains(song.id) && !played.contains(_candidates[it->second].pSong->id)) // The version that the user knows
		{
			_candidates[it->second] = candidate;
		}
	}

	std::vector<size_t> order(_candidates.size());
	for (size_t i=0; i<order.size(); ++i) {order[i] = i;}
	std::stable_sort(order.begin(), order.end(), [this](size_t a, size_t b) {return _candidates[a].pSong->tempo<_candidates[b].pSong->tempo;});
	for (size_t i=0; i<order.size(); ++i) {_candidates[order[i]].tempoRank = order.size()>1 ? double(i)/double(order.size()-1) : 0;}
}

std::array<int, YargCareer::MAX_DRUMS+1> YargCareerChooser::getCounts() const
{
	std::array<int, YargCareer::MAX_DRUMS+1> counts = {};
	for (const Candidate& candidate : _candidates) {++counts[size_t(std::min(candidate.pSong->drums, int(YargCareer::MAX_DRUMS)))];}
	return counts;
}

const YargCareerChooser::Candidate* YargCareerChooser::find(const YargCareer& career, const Context& context, size_t tier, bool bWork, unsigned int seed) const
{
	const size_t last = std::max<size_t>(1, career.tiers.size()-1);
	const double position = double(tier)/double(last);
	const double target = career.firstDrums+(career.lastDrums-career.firstDrums)*position;
	const double NEAR_DIFFICULTY = 1.01;
	const double UNUSUAL_LENGTH = 90;		// In s: an intro, or a medley of 15 minutes
	const double MAX_USUAL_LENGTH = 480;
	std::mt19937 random(seed);
	const Candidate* pBest = nullptr;
	double bestCost = 0;
	for (const Candidate& candidate : _candidates)
	{
		const double chance = double(random())/double(std::mt19937::max()); // For each song: the same seed gives the same career
		if (context.ids.contains(candidate.pSong->id) || context.names.contains(candidate.name))
		{
			continue;
		}
		const double distance = std::abs(candidate.pSong->drums-target);
		const bool bMatch = std::find(candidate.work.begin(), candidate.work.end(), true)!=candidate.work.end();
		if (bWork && (!bMatch || distance>NEAR_DIFFICULTY))
		{
			continue;
		}
		const auto getCount = [](const std::map<QString, int>& counts, const QString& key)
		{
			const auto it = counts.find(key);
			return it==counts.end() || key.isEmpty() ? 0 : it->second;
		};
		const double AGAIN = career.criteria.bArtistOnce ? 1000 : 1.5; // Only if there is nobody else
		const double LEVEL = 4;			// For one level of difficulty: more than what the user likes, or the last tier could be easier than the others
		const int MAX_SAME_STYLE = 2;
		double cost = LEVEL*distance+AGAIN*getCount(context.artists, candidate.artist)+0.7*std::min(MAX_SAME_STYLE, getCount(context.styles, candidate.style))+0.9*chance;
		cost += candidate.pSong->length<UNUSUAL_LENGTH || candidate.pSong->length>MAX_USUAL_LENGTH ? 1.5 : 0;
		cost += _bMoreStyles && !candidate.bPreferred ? 2.5 : 0;
		cost += career.criteria.bTempoUp ? 8*std::abs(candidate.tempoRank-position) : 0;
		if (bWork)
		{
			// The techniques which are the least in the career first
			int least = -1;
			for (size_t i=0; i<candidate.work.size(); ++i) {least = candidate.work[i] && (least<0 || context.work[i]<least) ? context.work[i] : least;}
			const int fewest = *std::min_element(context.work.begin(), context.work.end());
			const int MAX_ADVANCE = 2; // The difficulty stays more important
			cost += 0.6*std::min(MAX_ADVANCE, least-fewest);
		}
		if (!pBest || cost<bestCost)
		{
			pBest = &candidate;
			bestCost = cost;
		}
	}
	return pBest;
}

void YargCareerChooser::choose(YargCareer& rCareer, unsigned int seed) const
{
	// The tiers keep their ids, and the songs of the user their tier: the last one if it does not exist any more
	std::vector<YargCareer::Song> removed;
	const size_t count = size_t(std::max(1, rCareer.tierCount));
	for (size_t i=0; i<rCareer.tiers.size(); ++i)
	{
		std::vector<YargCareer::Song>& rSongs = rCareer.tiers[i].songs;
		rSongs.erase(std::remove_if(rSongs.begin(), rSongs.end(), [](const YargCareer::Song& song) {return !song.bChosen;}), rSongs.end());
		if (i>=count) {removed.insert(removed.end(), rSongs.begin(), rSongs.end());}
	}
	rCareer.tiers.resize(count);
	rCareer.tiers.back().songs.insert(rCareer.tiers.back().songs.end(), removed.begin(), removed.end());

	Context context;
	context.work.resize(size_t(_work.size()), 0);
	const auto use = [&](const Candidate& candidate)
	{
		++context.styles[candidate.style];
		context.workCount += std::find(candidate.work.begin(), candidate.work.end(), true)!=candidate.work.end();
		for (size_t i=0; i<candidate.work.size(); ++i) {context.work[i] += candidate.work[i];}
	};
	std::map<QString, const Candidate*> candidates;
	for (const Candidate& candidate : _candidates) {candidates[candidate.pSong->id] = &candidate;}
	for (const YargCareer::Tier& tier : rCareer.tiers)
	{
		for (const YargCareer::Song& song : tier.songs)
		{
			context.ids.insert(song.songId);
			context.names.insert(getSongName(song.title, song.artist));
			++context.artists[getArtistKey(song.artist)];
		}
	}
	for (size_t i=0; i<count; ++i)
	{
		YargCareer::Tier& rTier = rCareer.tiers[i];
		rTier.id = rTier.id.isEmpty() ? YargCareer::createId() : rTier.id;
		context.styles.clear();
		context.workCount = 0;
		for (const YargCareer::Song& song : rTier.songs)
		{
			const auto it = candidates.find(song.songId);
			if (it!=candidates.end()) {use(*it->second);}
		}
		while (int(rTier.songs.size())<rCareer.songCount)
		{
			const bool bWork = !_work.isEmpty() && context.workCount<rCareer.criteria.workCount;
			++seed;
			const Candidate* pCandidate = bWork ? find(rCareer, context, i, true, seed) : nullptr;
			pCandidate = pCandidate ? pCandidate : find(rCareer, context, i, false, seed);
			if (!pCandidate)
			{
				break;
			}
			rTier.songs.push_back(YargCareer::Song(*pCandidate->pSong));
			context.ids.insert(pCandidate->pSong->id);
			context.names.insert(pCandidate->name);
			++context.artists[pCandidate->artist];
			use(*pCandidate);
		}
		std::stable_sort(rTier.songs.begin(), rTier.songs.end(), [this](const YargCareer::Song& a, const YargCareer::Song& b)
		{
			const SongHistory::Song* pA = _data.find(a.songId);
			const SongHistory::Song* pB = _data.find(b.songId);
			const int drumsA = pA ? pA->drums : -1;
			const int drumsB = pB ? pB->drums : -1;
			return drumsA!=drumsB ? drumsA<drumsB : (pA ? pA->tempo : 0)<(pB ? pB->tempo : 0);
		});
	}
}

const SongHistory::Song* YargCareerChooser::findOne(const YargCareer& career, size_t tier, int replaced, const QSet<QString>& excluded) const
{
	if (tier>=career.tiers.size())
	{
		return nullptr;
	}
	Context context;
	context.ids = excluded;
	context.work.resize(size_t(_work.size()), 0);
	std::map<QString, const Candidate*> candidates;
	for (const Candidate& candidate : _candidates) {candidates[candidate.pSong->id] = &candidate;}
	for (size_t i=0; i<career.tiers.size(); ++i)
	{
		for (size_t j=0; j<career.tiers[i].songs.size(); ++j)
		{
			const YargCareer::Song& song = career.tiers[i].songs[j];
			context.ids.insert(song.songId);
			context.names.insert(getSongName(song.title, song.artist));
			if (i==tier && int(j)==replaced)
			{
				continue;
			}
			++context.artists[getArtistKey(song.artist)];
			const auto it = candidates.find(song.songId);
			if (it==candidates.end())
			{
				continue;
			}
			for (size_t k=0; k<it->second->work.size(); ++k) {context.work[k] += it->second->work[k];}
			if (i==tier)
			{
				++context.styles[it->second->style];
				context.workCount += std::find(it->second->work.begin(), it->second->work.end(), true)!=it->second->work.end();
			}
		}
	}
	const unsigned int seed = 1+unsigned(excluded.size());
	const bool bWork = !_work.isEmpty() && context.workCount<career.criteria.workCount;
	const Candidate* pCandidate = bWork ? find(career, context, tier, true, seed) : nullptr;
	pCandidate = pCandidate ? pCandidate : find(career, context, tier, false, seed);
	return pCandidate ? pCandidate->pSong : nullptr;
}
