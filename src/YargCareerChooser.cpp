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
#include "YargCareerLevels.h"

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

YargCareerChooser::YargCareerChooser(const SongHistory::Data& data, const SongAnalysis::TechniqueLevels& levels, const YargCareer::Criteria& criteria, const std::vector<YargRefusal>& refusals, const YargCareerLevels* pDifficulty):
	_data(data),
	_pDifficulty(pDifficulty),
	_work(criteria.getTechniques(YargCareer::WORK_ON)),
	_bMoreStyles(!criteria.moreStyles.isEmpty())
{
	std::map<QString, int> playCounts;
	for (const SongHistory::Play& play : data.plays) {++playCounts[play.songId];}
	const auto isPlayed = [&playCounts](const QString& id) {return playCounts.find(id)!=playCounts.end();};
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
	const QString onlyStyle = SongInfo::getStyleKey(criteria.onlyStyle);
	const QString onlyArtist = getArtistKey(criteria.onlyArtist);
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
			|| (criteria.kind!=SongAnalysis::ALL && isPlayed(song.id)!=(criteria.kind==SongAnalysis::PLAYED))
			|| (criteria.bElite && song.eliteNotes<=0))
		{
			continue;
		}
		Candidate candidate;
		candidate.pSong = &song;
		candidate.name = getSongName(song.title, song.artist);
		candidate.artist = getArtistKey(song.artist);
		candidate.style = SongInfo::getStyleKey(song.style);
		candidate.level = getLevel(song);
		candidate.year = getYear(song.year);
		candidate.playCount = isPlayed(song.id) ? playCounts[song.id] : 0;
		if ((!onlyStyle.isEmpty() && candidate.style!=onlyStyle) || (!onlyArtist.isEmpty() && candidate.artist!=onlyArtist))
		{
			continue;
		}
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
		else if (isPlayed(song.id) && !isPlayed(_candidates[it->second].pSong->id)) // The version that the user knows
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
	for (const Candidate& candidate : _candidates) {++counts[size_t(std::lround(candidate.level))];}
	return counts;
}

double YargCareerChooser::getLevel(const SongHistory::Song& song) const {return _pDifficulty ? _pDifficulty->getLevel(song) : std::min(song.drums, int(YargCareer::MAX_DRUMS));}

double YargCareerChooser::getLevel(const QString& songId) const
{
	const SongHistory::Song* pSong = _data.find(songId);
	return pSong ? getLevel(*pSong) : -1;
}

std::pair<int, int> YargCareerChooser::getDifficultyRange() const
{
	const size_t EXTREME = 20; // One song in 20
	if (_candidates.empty())
	{
		return {0, 0};
	}
	std::vector<double> values;
	for (const Candidate& candidate : _candidates) {values.push_back(candidate.level);}
	std::sort(values.begin(), values.end());
	return {int(std::lround(values[values.size()/EXTREME])), int(std::lround(values[values.size()-1-values.size()/EXTREME]))};
}

std::pair<int, int> YargCareerChooser::getYearRange() const
{
	std::pair<int, int> range(0, 0);
	for (const Candidate& candidate : _candidates)
	{
		if (candidate.year>0) {range = {range.first==0 ? candidate.year : std::min(range.first, candidate.year), std::max(range.second, candidate.year)};}
	}
	return range;
}

std::map<int, int> YargCareerChooser::getYears() const
{
	std::map<int, int> years;
	for (const Candidate& candidate : _candidates)
	{
		if (candidate.year>0) {++years[candidate.year];}
	}
	return years;
}

std::vector<std::pair<QString, int>> YargCareerChooser::getArtists(int minCount) const
{
	std::map<QString, std::pair<QString, int>> counts;
	for (const Candidate& candidate : _candidates)
	{
		std::pair<QString, int>& rCount = counts[candidate.artist];
		rCount = {candidate.pSong->artist.simplified(), rCount.second+1};
	}
	std::vector<std::pair<QString, int>> artists;
	for (const auto& item : counts)
	{
		if (!item.first.isEmpty() && item.second.second>=minCount) {artists.push_back(item.second);}
	}
	std::stable_sort(artists.begin(), artists.end(), [](const std::pair<QString, int>& a, const std::pair<QString, int>& b) {return a.second>b.second;});
	return artists;
}

double YargCareerChooser::getTarget(const YargCareer& career, size_t tier, int replaced) const
{
	if (career.order!=YargCareer::YEARS || career.tiers[tier].bBonus)
	{
		return career.getTarget(tier);
	}
	// Each song has its own difficulty: the ones which are not taken
	std::vector<double> targets;
	for (int i=0; i<career.songCount; ++i) {targets.push_back(career.getTarget(tier, size_t(i)));}
	for (size_t i=0; i<career.tiers[tier].songs.size() && targets.size()>1; ++i)
	{
		const double level = getLevel(career.tiers[tier].songs[i].songId);
		if (int(i)!=replaced && level>=0)
		{
			targets.erase(std::min_element(targets.begin(), targets.end(), [level](double a, double b) {return std::abs(a-level)<std::abs(b-level);}));
		}
	}
	return targets[0];
}

const YargCareerChooser::Candidate* YargCareerChooser::find(const YargCareer& career, const Context& context, size_t tier, double target, bool bWork, unsigned int seed) const
{
	const double position = std::min(1., double(tier)/double(std::max<size_t>(1, career.getTierCount()-1)));
	const YargCareer::Tier& current = career.tiers[tier];
	const bool bFavorites = current.bBonus && career.bonus==YargCareer::FAVORITES;
	const bool bYears = career.order==YargCareer::YEARS && current.minYear>0;
	const double NEAR_DIFFICULTY = 1.01;
	const double UNUSUAL_LENGTH = 90;		// In s: an intro, or a medley of 15 minutes
	const double MAX_USUAL_LENGTH = 480;
	std::mt19937 random(seed);
	const Candidate* pBest = nullptr;
	double bestCost = 0;
	for (const Candidate& candidate : _candidates)
	{
		const double chance = double(random())/double(std::mt19937::max()); // For each song: the same seed gives the same career
		if (context.ids.contains(candidate.pSong->id) || context.names.contains(candidate.name) || (bYears && (candidate.year<current.minYear || candidate.year>current.maxYear)))
		{
			continue;
		}
		const double distance = std::abs(candidate.level-target);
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
		const double AGAIN = career.criteria.isArtistOnce() ? 1000 : !career.criteria.onlyArtist.isEmpty() ? 0 : 1.5; // Only if there is nobody else
		const double LEVEL = bFavorites ? 0.5 : 4; // For one level of difficulty: more than what the user likes, or the last tier could be easier than the others
		const int MAX_SAME_STYLE = 2;
		double cost = LEVEL*distance+AGAIN*getCount(context.artists, candidate.artist)+0.7*std::min(MAX_SAME_STYLE, getCount(context.styles, candidate.style))+0.9*chance;
		cost += candidate.pSong->length<UNUSUAL_LENGTH || candidate.pSong->length>MAX_USUAL_LENGTH ? 1.5 : 0;
		cost += _bMoreStyles && !candidate.bPreferred ? 2.5 : 0;
		const int MAX_PLAYS = 10;
		cost -= bFavorites ? 2*std::min(MAX_PLAYS, candidate.playCount) : 0;
		cost += career.criteria.bTempoUp && !current.bBonus ? 8*std::abs(candidate.tempoRank-position) : 0;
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

void YargCareerChooser::sort(std::vector<YargCareer::Song>& rSongs) const
{
	std::stable_sort(rSongs.begin(), rSongs.end(), [this](const YargCareer::Song& a, const YargCareer::Song& b)
	{
		const double levelA = getLevel(a.songId);
		const double levelB = getLevel(b.songId);
		const SongHistory::Song* pA = _data.find(a.songId);
		const SongHistory::Song* pB = _data.find(b.songId);
		return levelA!=levelB ? levelA<levelB : (pA ? pA->tempo : 0)<(pB ? pB->tempo : 0);
	});
}

void YargCareerChooser::choose(YargCareer& rCareer, unsigned int seed) const
{
	YargCareer::Tier bonus;
	if (rCareer.getTierCount()<rCareer.tiers.size())
	{
		bonus = rCareer.tiers.back();
		rCareer.tiers.pop_back();
	}
	bonus.bBonus = true;
	const size_t count = size_t(std::max(1, rCareer.tierCount));
	const size_t oldCount = rCareer.tiers.size();
	const double shift = oldCount>0 ? rCareer.tiers.back().shift : 0;
	std::vector<YargCareer::Song> removed;
	const auto removeOthers = [](std::vector<YargCareer::Song>& rSongs) {rSongs.erase(std::remove_if(rSongs.begin(), rSongs.end(), [](const YargCareer::Song& song) {return !song.bChosen;}), rSongs.end());};
	removeOthers(bonus.songs);
	if (rCareer.bonus==YargCareer::NO_BONUS) {removed = bonus.songs;}
	if (rCareer.order==YargCareer::MY_SONGS)
	{
		// Only shared again
		for (const YargCareer::Tier& tier : rCareer.tiers) {removed.insert(removed.end(), tier.songs.begin(), tier.songs.end());}
		sort(removed);
		rCareer.tiers.resize(count);
		for (size_t i=0; i<count; ++i) {rCareer.tiers[i].songs.assign(removed.begin()+std::ptrdiff_t(i*removed.size()/count), removed.begin()+std::ptrdiff_t((i+1)*removed.size()/count));}
	}
	else
	{
		// The tiers keep their ids, and the songs of the user their tier: the last one if it does not exist any more
		for (size_t i=0; i<rCareer.tiers.size(); ++i)
		{
			std::vector<YargCareer::Song>& rSongs = rCareer.tiers[i].songs;
			removeOthers(rSongs);
			if (i>=count) {removed.insert(removed.end(), rSongs.begin(), rSongs.end());}
		}
		rCareer.tiers.resize(count);
		rCareer.tiers.back().songs.insert(rCareer.tiers.back().songs.end(), removed.begin(), removed.end());
	}
	for (size_t i=oldCount; i<count; ++i) {rCareer.tiers[i].shift = shift;} // As hard as the ones before
	const std::pair<int, int> years = getYearRange();
	const int firstYear = rCareer.criteria.minYear>0 ? rCareer.criteria.minYear : years.first;
	const int lastYear = std::max(firstYear, rCareer.criteria.maxYear>0 ? rCareer.criteria.maxYear : years.second);
	for (size_t i=0; i<count; ++i)
	{
		YargCareer::Tier& rTier = rCareer.tiers[i];
		const bool bYears = rCareer.order==YargCareer::YEARS && firstYear>0;
		const int yearCount = lastYear-firstYear+1;
		rTier.minYear = bYears ? firstYear+int(i)*yearCount/int(count) : 0;
		rTier.maxYear = bYears ? std::max(rTier.minYear, firstYear+(int(i)+1)*yearCount/int(count)-1) : 0;
	}
	if (rCareer.bonus!=YargCareer::NO_BONUS) {rCareer.tiers.push_back(bonus);}
	for (YargCareer::Tier& rTier : rCareer.tiers) {rTier.id = rTier.id.isEmpty() ? YargCareer::createId() : rTier.id;}

	Context context = createContext(rCareer);
	// The bonus first: the last tier would take its songs
	if (rCareer.bonus!=YargCareer::NO_BONUS) {fill(rCareer, rCareer.tiers.size()-1, context, seed);}
	for (size_t i=0; i<count; ++i) {fill(rCareer, i, context, seed);}
}

void YargCareerChooser::addBonus(YargCareer& rCareer, const YargCareer::Tier& tier, unsigned int seed) const
{
	YargCareer::Tier bonus = tier;
	bonus.bBonus = true;
	bonus.id = tier.id.isEmpty() ? YargCareer::createId() : tier.id;
	rCareer.tiers.push_back(bonus);
	Context context = createContext(rCareer);
	fill(rCareer, rCareer.tiers.size()-1, context, seed);
}

YargCareerChooser::Context YargCareerChooser::createContext(const YargCareer& career) const
{
	Context context;
	context.work.resize(size_t(_work.size()), 0);
	for (const YargCareer::Tier& tier : career.tiers)
	{
		for (const YargCareer::Song& song : tier.songs)
		{
			context.ids.insert(song.songId);
			context.names.insert(getSongName(song.title, song.artist));
			++context.artists[getArtistKey(song.artist)];
		}
	}
	return context;
}

void YargCareerChooser::fill(YargCareer& rCareer, size_t tier, Context& rContext, unsigned int& rSeed) const
{
	YargCareer::Tier& rTier = rCareer.tiers[tier];
	const int songCount = rTier.bBonus ? int(YargCareer::BONUS_SONGS) : rCareer.order==YargCareer::MY_SONGS ? 0 : rCareer.songCount;
	const auto use = [&](const Candidate& candidate)
	{
		++rContext.styles[candidate.style];
		rContext.workCount += std::find(candidate.work.begin(), candidate.work.end(), true)!=candidate.work.end();
		for (size_t i=0; i<candidate.work.size(); ++i) {rContext.work[i] += candidate.work[i];}
	};
	rContext.styles.clear();
	rContext.workCount = 0;
	for (const YargCareer::Song& song : rTier.songs)
	{
		const auto it = std::find_if(_candidates.begin(), _candidates.end(), [&song](const Candidate& candidate) {return candidate.pSong->id==song.songId;});
		if (it!=_candidates.end()) {use(*it);}
	}
	while (int(rTier.songs.size())<songCount)
	{
		const bool bWork = !_work.isEmpty() && !rTier.bBonus && rContext.workCount<rCareer.criteria.workCount;
		const double target = getTarget(rCareer, tier, -1);
		++rSeed;
		const Candidate* pCandidate = bWork ? find(rCareer, rContext, tier, target, true, rSeed) : nullptr;
		pCandidate = pCandidate ? pCandidate : find(rCareer, rContext, tier, target, false, rSeed);
		if (!pCandidate)
		{
			break;
		}
		rTier.songs.push_back(YargCareer::Song(*pCandidate->pSong));
		rContext.ids.insert(pCandidate->pSong->id);
		rContext.names.insert(pCandidate->name);
		++rContext.artists[pCandidate->artist];
		use(*pCandidate);
	}
	sort(rTier.songs);
}

const SongHistory::Song* YargCareerChooser::findOne(const YargCareer& career, size_t tier, int replaced, const QSet<QString>& excluded, const std::function<bool(const SongHistory::Song&)>& accept) const
{
	if (tier>=career.tiers.size())
	{
		return nullptr;
	}
	Context context;
	context.ids = excluded;
	context.work.resize(size_t(_work.size()), 0);
	std::map<QString, const Candidate*> candidates;
	for (const Candidate& candidate : _candidates)
	{
		candidates[candidate.pSong->id] = &candidate;
		if (accept && !accept(*candidate.pSong)) {context.ids.insert(candidate.pSong->id);}
	}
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
	const bool bWork = !_work.isEmpty() && !career.tiers[tier].bBonus && context.workCount<career.criteria.workCount;
	const double target = getTarget(career, tier, replaced);
	const Candidate* pCandidate = bWork ? find(career, context, tier, target, true, seed) : nullptr;
	pCandidate = pCandidate ? pCandidate : find(career, context, tier, target, false, seed);
	return pCandidate ? pCandidate->pSong : nullptr;
}
