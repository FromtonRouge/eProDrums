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

#include "SongAnalysis.h"
#include "SongInfo.h"

#include <QtCore/QCoreApplication>
#include <QtCore/QSet>

#include <algorithm>
#include <cmath>
#include <functional>
#include <map>
#include <set>
#include <tuple>
#include <unordered_map>

namespace
{
	QString tr(const char* szText) {return QCoreApplication::translate("SongAnalysis", szText);}

	const double SHRINK = 50;			// Notes of a usual song added to each song: a short song says nothing alone
	const double DOUBT = 2.25;			// Standard deviations. The errors of a beat often come together, their real spread is used
	const double SONG_DOUBT = 1.5;		// For the weak point of one song
	const double MIN_RATIO = 1.5;		// Compared with the other notes
	const int MIN_NOTES = 30;
	const int MIN_SONG_NOTES = 12;
	const int MIN_CONFUSIONS = 6;
	const int MIN_LEVEL_SONGS = 3;
	const int EXPERT = SongChart::EXPERT;

	/// Expert+ only has more notes for the bass drum
	int getDifficulty(const SongResult& result) {return std::min(result.difficulty, EXPERT);}

	struct Sum
	{
		double	notes = 0;
		double	missed = 0;

		void add(double noteCount, double missedCount) {notes += noteCount; missed += missedCount;}
		double getRate() const {return notes>0 ? missed/notes : 0;}
	};

	/// Usual rate of each play, for each speed
	class UsualRates
	{
	public:
		explicit UsualRates(const SongAnalysis::Plays& plays):
			_plays(plays.size())
		{
			for (size_t i=0; i<plays.size(); ++i)
			{
				for (const SongBeats::Row& row : plays[i]->beats.rows)
				{
					_plays[i][row.speed].add(row.noteCount, row.missedCount);
					_all[row.speed].add(row.noteCount, row.missedCount);
				}
			}
		}

		double get(size_t play, int speed) const
		{
			const Sum& sum = _plays[play][speed];
			return (sum.missed+SHRINK*_all[speed].getRate())/(sum.notes+SHRINK);
		}

	private:
		struct Speeds
		{
			Sum sums[SongBeats::SPEED_COUNT];
			Sum& operator[](int speed) {return sums[speed];}
			const Sum& operator[](int speed) const {return sums[speed];}
		};
		std::vector<Speeds>	_plays;
		Speeds				_all;
	};

	struct Concrete
	{
		int					count = 0;
		int					missedCount = 0;
		std::vector<int>	missedNotes;
	};

	struct Family
	{
		Sum									sum;
		double								expected = 0;
		double								variance = 0;
		int									count = 0;
		int									wrongPadCount = 0;
		int									offTimeCount = 0;
		Sum									changes;	///< Beats and missed notes
		Sum									repeats;
		double								tempos = 0;	///< Weighted by the missed notes
		std::map<int, Sum>					speeds;
		std::map<QString, Concrete>			patterns;
		std::map<size_t, Sum>				plays;
		std::map<size_t, double>			playVariances;
		std::map<QString, SongAnalysis::Place>	places;
	};

	/// A number is faster to compare than the name of a family
	int getFamilyId(const QString& family)
	{
		static thread_local std::unordered_map<QString, int> ids;
		return ids.insert({family, int(ids.size())}).first->second;
	}

	struct FamilyName
	{
		QString	name;
		int		id;
	};

	/// The families are computed once for each pattern: a library has some hundreds of thousands of beats
	const FamilyName& getFamilyName(const QString& pattern)
	{
		static thread_local std::unordered_map<QString, FamilyName> families;
		auto it = families.find(pattern);
		if (it==families.end())
		{
			const QString& name = SongPattern::fromKey(pattern).getFamily();
			it = families.insert({pattern, FamilyName{name, getFamilyId(name)}}).first;
		}
		return it->second;
	}

	const QString& getFamily(const QString& pattern) {return getFamilyName(pattern).name;}

	int findCause(const Family& family)
	{
		const double missed = std::max(1., family.sum.missed);
		if (family.wrongPadCount>=0.35*missed)
		{
			return SongAnalysis::READING;
		}
		if (family.offTimeCount>=0.4*missed)
		{
			return SongAnalysis::TIMING;
		}
		// The first beat is missed, the next ones are right
		const int MIN_BEATS = 10;
		if (family.changes.notes>=MIN_BEATS && family.repeats.notes>=MIN_BEATS && family.changes.getRate()>=2*family.repeats.getRate())
		{
			return SongAnalysis::TRANSITION;
		}
		const int hardest = std::max_element(family.speeds.begin(), family.speeds.end(), [](const std::pair<const int, Sum>& a, const std::pair<const int, Sum>& b) {return a.second.missed<b.second.missed;})->first;
		Sum slower;
		for (const auto& speed : family.speeds)
		{
			if (speed.first<hardest)
			{
				slower.add(speed.second.notes, speed.second.missed);
			}
		}
		return slower.notes>=MIN_NOTES && slower.getRate()<=0.5*family.speeds.at(hardest).getRate() ? SongAnalysis::SPEED : SongAnalysis::COORDINATION;
	}

	/// The last third of the notes is compared with the first ones
	void findTrend(const Family& family, SongAnalysis::WeakPattern& rPattern)
	{
		Sum before;
		Sum after;
		double beforeVariance = 0;
		double afterVariance = 0;
		for (const auto& play : family.plays)
		{
			const bool bBefore = before.notes+play.second.notes/2<family.sum.notes*2/3;
			(bBefore ? before : after).add(play.second.notes, play.second.missed);
			(bBefore ? beforeVariance : afterVariance) += family.playVariances.at(play.first);
		}
		if (before.notes<MIN_NOTES || after.notes<MIN_NOTES)
		{
			return;
		}
		const double difference = after.getRate()-before.getRate();
		const double error = std::sqrt(beforeVariance/(before.notes*before.notes)+afterVariance/(after.notes*after.notes));
		const double MIN_DIFFERENCE = 0.03;
		if (std::abs(difference)>=std::max(MIN_DIFFERENCE, 1.5*error))
		{
			rPattern.trend = difference<0 ? SongAnalysis::BETTER : SongAnalysis::WORSE;
			rPattern.previousRate = before.getRate();
		}
	}

	/// @param only Family, always in the result if it is in the songs. Empty for all the ones which are missed too often
	std::vector<SongAnalysis::WeakPattern> find(const SongAnalysis::Plays& plays, int minSongCount, int minNotes, double doubt, const QString& only=QString())
	{
		const UsualRates usual(plays);
		std::map<QString, Family> families;
		std::set<QString> songs;
		for (size_t i=0; i<plays.size(); ++i)
		{
			const SongHistory::Play& play = *plays[i];
			if (!play.beats.rows.empty())
			{
				songs.insert(play.songId);
			}
			for (const SongBeats::Row& row : play.beats.rows)
			{
				if (row.pattern.isEmpty() || row.count<=0 || (!only.isEmpty() && getFamily(row.pattern)!=only))
				{
					continue;
				}
				Family& rFamily = families[getFamily(row.pattern)];
				const double rate = usual.get(i, row.speed);
				const double notes = double(row.noteCount)/row.count;
				const double variance = std::max(0., row.squares-2*rate*notes*row.missedCount+row.count*notes*notes*rate*rate);
				rFamily.sum.add(row.noteCount, row.missedCount);
				rFamily.expected += rate*row.noteCount;
				rFamily.variance += variance;
				rFamily.count += row.count;
				rFamily.wrongPadCount += row.wrongPadCount;
				rFamily.offTimeCount += row.offTimeCount;
				rFamily.changes.add(row.changeCount, row.changeMissedCount);
				rFamily.repeats.add(row.count-row.changeCount, row.missedCount-row.changeMissedCount);
				rFamily.tempos += row.tempo*row.missedCount;
				rFamily.speeds[row.speed].add(row.noteCount, row.missedCount);
				rFamily.plays[i].add(row.noteCount, row.missedCount);
				rFamily.playVariances[i] += variance;
				Concrete& rConcrete = rFamily.patterns[row.pattern];
				rConcrete.count += row.count;
				rConcrete.missedCount += row.missedCount;
				rConcrete.missedNotes.resize(std::max(rConcrete.missedNotes.size(), row.missedNotes.size()), 0);
				for (size_t note=0; note<row.missedNotes.size(); ++note)
				{
					rConcrete.missedNotes[note] += row.missedNotes[note];
				}
				const SongAnalysis::Place place = {play.songId, row.bar, row.missedCount, play.result.instrument, play.result.difficulty, row.tempo};
				const auto it = rFamily.places.insert({play.songId, place}).first;
				if (row.missedCount>=it->second.missedCount) // The last play if they are the same
				{
					it->second = place;
				}
			}
		}

		std::vector<SongAnalysis::WeakPattern> result;
		const int minSongs = std::min(minSongCount, int(songs.size()));
		for (const auto& item : families)
		{
			const Family& family = item.second;
			const double weight = family.sum.missed-family.expected-doubt*std::sqrt(family.variance);
			if (only.isEmpty() && (int(family.places.size())<minSongs || family.sum.notes<minNotes || weight<=0 || family.sum.missed<=MIN_RATIO*family.expected))
			{
				continue;
			}
			SongAnalysis::WeakPattern pattern;
			pattern.family = item.first;
			const auto itConcrete = std::max_element(family.patterns.begin(), family.patterns.end(), [](const std::pair<const QString, Concrete>& a, const std::pair<const QString, Concrete>& b)
			{
				return a.second.missedCount!=b.second.missedCount ? a.second.missedCount<b.second.missedCount : a.second.count<b.second.count;
			});
			pattern.pattern = SongPattern::fromKey(itConcrete->first);
			const std::vector<int>& notes = itConcrete->second.missedNotes;
			pattern.note = notes.empty() ? -1 : int(std::max_element(notes.begin(), notes.end())-notes.begin());
			pattern.rate = family.sum.getRate();
			pattern.usualRate = family.expected/family.sum.notes;
			pattern.noteCount = int(family.sum.notes);
			pattern.count = family.count;
			pattern.songCount = int(family.places.size());
			pattern.cause = findCause(family);
			pattern.tempo = family.sum.missed>0 ? family.tempos/family.sum.missed : pattern.tempo;
			pattern.weight = weight;
			findTrend(family, pattern);
			for (const auto& place : family.places)
			{
				if (place.second.missedCount>0)
				{
					pattern.places.push_back(place.second);
				}
			}
			std::stable_sort(pattern.places.begin(), pattern.places.end(), [](const SongAnalysis::Place& a, const SongAnalysis::Place& b) {return a.missedCount>b.missedCount;});
			result.push_back(pattern);
		}
		std::stable_sort(result.begin(), result.end(), [](const SongAnalysis::WeakPattern& a, const SongAnalysis::WeakPattern& b) {return a.weight>b.weight;});
		return result;
	}

	std::vector<SongAnalysis::Group> finish(std::vector<SongAnalysis::Group> groups)
	{
		double sum = 0;
		int count = 0;
		for (SongAnalysis::Group& rGroup : groups)
		{
			sum += rGroup.percent;
			count += rGroup.songCount;
			rGroup.percent /= std::max(1, rGroup.songCount);
		}
		const auto it = std::min_element(groups.begin(), groups.end(), [](const SongAnalysis::Group& a, const SongAnalysis::Group& b) {return a.percent<b.percent;});
		const double MIN_DIFFERENCE = 2;
		if (it!=groups.end() && groups.size()>1 && it->percent<=sum/count-MIN_DIFFERENCE)
		{
			it->bWeak = true;
		}
		return groups;
	}

	/// "AC/DC" and "acdc", or "Motorhead" with an accent, are the same text
	QString simplify(const QString& text)
	{
		QString result;
		for (const QChar& c : text.normalized(QString::NormalizationForm_KD).toCaseFolded())
		{
			if (c.isLetterOrNumber() || c.isSpace())
			{
				result += c;
			}
		}
		return result;
	}

	QStringList getWords(const QString& search) {return simplify(search).split(' ', Qt::SkipEmptyParts);}

	/// Without the plays
	bool isSelected(const SongHistory::Song& song, const SongAnalysis::Filter& filter, const QStringList& words, const QSet<QString>& songIds, const SongAnalysis::TechniqueLevels& levels)
	{
		const QString text = words.isEmpty() ? QString() : simplify(song.title+" "+song.artist);
		for (int i=0; i<SongTechniques::COUNT; ++i)
		{
			if (!levels.match(song, i, filter.contains[size_t(i)]))
			{
				return false;
			}
		}
		return !song.isTraining()
			&& (songIds.isEmpty() || songIds.contains(song.id))
			&& (filter.style.isEmpty() || SongInfo::getStyleKey(song.style)==SongInfo::getStyleKey(filter.style))
			&& (filter.drums<0 || (filter.drums==SongAnalysis::WITHOUT_DRUMS ? !song.hasNotes() : song.drums==filter.drums))
			&& (filter.tempo<0 || SongAnalysis::getTempoGroup(song.tempo)==filter.tempo)
			&& (filter.length<0 || SongAnalysis::getLengthGroup(song.length)==filter.length)
			&& (filter.elite==SongAnalysis::ANY || (filter.elite==SongAnalysis::WITHOUT)==(song.eliteNotes<=0))
			&& std::all_of(words.begin(), words.end(), [&text](const QString& word) {return text.contains(word);});
	}

	/// The rhythms of a song: family and speed, its length is 1
	typedef std::map<int, double> Rhythms;

	Rhythms getRhythms(const SongHistory::Song& song)
	{
		// The square root: the usual beat of a song does not hide all the other ones
		Rhythms rhythms;
		double sum = 0;
		for (const SongBeats::Row& row : song.beats.rows)
		{
			if (!row.pattern.isEmpty())
			{
				rhythms[getFamilyName(row.pattern).id*SongBeats::SPEED_COUNT+row.speed] += row.count;
				sum += row.count;
			}
		}
		for (auto& rItem : rhythms)
		{
			rItem.second = std::sqrt(rItem.second/sum);
		}
		return rhythms;
	}

	double compare(const Rhythms& a, const Rhythms& b)
	{
		double sum = 0;
		for (const auto& item : a)
		{
			const auto it = b.find(item.first);
			sum += it!=b.end() ? item.second*it->second : 0;
		}
		return sum;
	}

	double getLength(const SongAnalysis::Song& song) {return song.pSong->length>0 ? song.pSong->length : SongAnalysis::USUAL_LENGTH;}

	/// The techniques of this song which tire the same muscles
	std::set<int> getTiring(const SongAnalysis::Song& song, const SongAnalysis::TechniqueLevels& levels)
	{
		std::set<int> result;
		for (int technique : {SongTechniques::SNARE_ROLLS, SongTechniques::OTHER_ROLLS, SongTechniques::TWO_PAD_ROLLS, SongTechniques::FAST_SNARE, SongTechniques::FAST_CYMBALS, SongTechniques::BLAST_BEATS,
			SongTechniques::FAST_KICK, SongTechniques::DOUBLE_PEDAL})
		{
			if (levels.match(*song.pSong, technique, SongAnalysis::A_LOT))
			{
				result.insert(technique<SongTechniques::HI_HAT_OPENINGS ? int(SongTechniques::HANDS) : int(SongTechniques::FEET));
			}
		}
		return result;
	}

	/// Not two tiring songs of the same kind one after the other, if there is something else to play between them
	void spread(std::vector<SongAnalysis::Song>& rSongs, size_t first, const SongAnalysis::TechniqueLevels& levels)
	{
		for (size_t i=std::max<size_t>(first, 1); i<rSongs.size(); ++i)
		{
			const std::set<int>& previous = getTiring(rSongs[i-1], levels);
			const auto it = std::find_if(rSongs.begin()+std::ptrdiff_t(i), rSongs.end(), [&](const SongAnalysis::Song& song)
			{
				const std::set<int>& next = getTiring(song, levels);
				return std::none_of(next.begin(), next.end(), [&previous](int group) {return previous.count(group)>0;});
			});
			if (it!=rSongs.end())
			{
				std::rotate(rSongs.begin()+std::ptrdiff_t(i), it, it+1);
			}
		}
	}

	/// Songs where the technique is often played, but not out of reach. The last one is easier
	std::vector<SongAnalysis::Song> proposeTechnique(const SongHistory::Data& data, const SongAnalysis::Filter& filter, int technique, double length, const SongAnalysis::Profile& profile)
	{
		SongAnalysis::Filter songFilter = filter;
		songFilter.kind = SongAnalysis::ALL;
		if (songFilter.contains[size_t(technique)]!=SongAnalysis::A_LOT)
		{
			songFilter.contains[size_t(technique)] = SongAnalysis::WITH;
		}
		const std::vector<SongAnalysis::Song>& songs = SongAnalysis::getSongs(data, songFilter, &profile);
		double highest = 0;
		for (const SongAnalysis::Song& song : songs)
		{
			highest = std::max(highest, song.pSong->techniques.getRate(technique, song.pSong->length));
		}

		// Without any percentage: the difficulty written in the song
		const double UNKNOWN_LEVEL = 85;
		const double level = profile.getLevel()>0 ? profile.getLevel() : UNKNOWN_LEVEL;
		const auto getEase = [level](const SongAnalysis::Song& song)
		{
			const int USUAL_DRUMS = 3;
			return song.hasPercent() ? song.getPercent() : level-5-3*((song.pSong->drums>=0 ? song.pSong->drums : USUAL_DRUMS)-USUAL_DRUMS);
		};
		std::vector<std::pair<double, SongAnalysis::Song>> list;
		for (const SongAnalysis::Song& song : songs)
		{
			const double SPREAD = 10;
			const double distance = std::max(0., level-getEase(song))/SPREAD;
			list.push_back({std::sqrt(song.pSong->techniques.getRate(technique, song.pSong->length)/highest)*std::exp(-distance*distance/2), song});
		}
		std::stable_sort(list.begin(), list.end(), [](const std::pair<double, SongAnalysis::Song>& a, const std::pair<double, SongAnalysis::Song>& b) {return a.first>b.first;});
		std::vector<SongAnalysis::Song> result;
		double total = 0;
		const auto take = [&](const std::function<bool(const SongAnalysis::Song&)>& condition, double until)
		{
			for (const auto& item : list)
			{
				const bool bUsed = std::any_of(result.begin(), result.end(), [&item](const SongAnalysis::Song& song) {return song.pSong==item.second.pSong;});
				if (total<until && !bUsed && condition(item.second) && (result.empty() || total+getLength(item.second)<=length*1.1))
				{
					result.push_back(item.second);
					total += getLength(item.second);
				}
			}
		};
		// Not only new songs
		const double KNOWN_SHARE = 0.5;
		take([](const SongAnalysis::Song& song) {return song.isPlayed();}, length*KNOWN_SHARE);
		take([](const SongAnalysis::Song&) {return true;}, length);
		std::stable_sort(result.begin(), result.end(), [&getEase](const SongAnalysis::Song& a, const SongAnalysis::Song& b) {return getEase(a)>getEase(b);});
		const size_t MIN_SONGS = 4;
		if (result.size()>=MIN_SONGS)
		{
			std::rotate(result.begin()+1, result.begin()+2, result.end());
		}
		return result;
	}
}

SongAnalysis::Plays SongAnalysis::select(const SongHistory::Data& data, const Filter& filter)
{
	Plays plays;
	const QStringList& words = getWords(filter.search);
	const QSet<QString> songIds(filter.songIds.begin(), filter.songIds.end());
	const TechniqueLevels levels(data);
	for (const SongHistory::Play& play : data.plays)
	{
		const SongHistory::Song* pSong = data.find(play.songId);
		if (!pSong || !isSelected(*pSong, filter, words, songIds, levels)
			|| (filter.days>0 && play.result.date.date().daysTo(filter.today)>filter.days)
			|| (!filter.kit.isEmpty() && play.kit!=filter.kit))
		{
			continue;
		}
		plays.push_back(&play);
	}
	return plays;
}

std::vector<SongAnalysis::Song> SongAnalysis::getSongs(const SongHistory::Data& data, const Filter& filter, const Profile* pProfile)
{
	const auto group = [&data](const Plays& plays)
	{
		std::map<QString, std::pair<Song, Plays>> songs;
		for (const SongHistory::Play* pPlay : plays)
		{
			auto& rItem = songs[pPlay->songId];
			Song& rSong = rItem.first;
			rItem.second.push_back(pPlay);
			const SongResult& result = pPlay->result;
			const auto getRank = [](const SongResult& value) {return std::make_tuple(getDifficulty(value), value.speed>=0.99, value.percent);};
			if (rSong.playCount==0 || getRank(result)>=getRank(rSong.best))
			{
				rSong.best = result;
			}
			rSong.pSong = data.find(pPlay->songId);
			++rSong.playCount;
			rSong.last = std::max(rSong.last, result.date);
		}
		return songs;
	};

	// The level is compared with all the songs of the same time and of the same drum kit
	Filter allFilter;
	allFilter.days = filter.days;
	allFilter.kit = filter.kit;
	allFilter.today = filter.today;
	const auto& all = group(select(data, allFilter));

	std::vector<Song> result;
	for (const auto& item : filter.kind!=NOT_PLAYED ? group(select(data, filter)) : std::map<QString, std::pair<Song, Plays>>())
	{
		Song song = item.second.first;
		double weights = 0;
		double sum = 0;
		int count = 0;
		for (const auto& other : all)
		{
			const Song& otherSong = other.second.first;
			const int distance = std::abs(otherSong.pSong->drums-song.pSong->drums);
			if (other.first==item.first || song.pSong->drums<0 || otherSong.pSong->drums<0 || distance>1 || getDifficulty(otherSong.best)!=getDifficulty(song.best))
			{
				continue;
			}
			const double weight = distance==0 ? 1 : 0.5;
			weights += weight;
			sum += weight*otherSong.best.percent;
			++count;
		}
		song.bLevel = count>=MIN_LEVEL_SONGS;
		song.level = song.bLevel ? song.best.percent-sum/weights : 0;

		const std::vector<WeakPattern>& patterns = find(item.second.second, 1, MIN_SONG_NOTES, SONG_DOUBT);
		if (!patterns.empty())
		{
			song.weakPoint = patterns[0].getName();
			song.weakFamily = patterns[0].family;
		}
		result.push_back(song);
	}
	std::stable_sort(result.begin(), result.end(), [](const Song& a, const Song& b) {return a.last>b.last;});

	if (filter.kind==NOT_PLAYED || (filter.kind==ALL && filter.days==0 && filter.kit.isEmpty()))
	{
		Profile profile;
		if (!pProfile)
		{
			Filter kitFilter;
			kitFilter.kit = filter.kit;
			profile = Profile(select(data, kitFilter));
			pProfile = &profile;
		}
		std::set<QString> played;
		for (const SongHistory::Play& play : data.plays)
		{
			played.insert(play.songId);
		}
		const QStringList& words = getWords(filter.search);
		const QSet<QString> songIds(filter.songIds.begin(), filter.songIds.end());
		const TechniqueLevels levels(data);
		const size_t first = result.size();
		for (const auto& item : data.songs)
		{
			const bool bVisible = item.second.hasNotes() || filter.drums==WITHOUT_DRUMS || !songIds.isEmpty();
			if (bVisible && !played.count(item.first) && isSelected(item.second, filter, words, songIds, levels))
			{
				Song song;
				song.pSong = &item.second;
				pProfile->estimate(song);
				result.push_back(song);
			}
		}
		std::stable_sort(result.begin()+std::ptrdiff_t(first), result.end(), [](const Song& a, const Song& b) {return a.pSong->title.compare(b.pSong->title, Qt::CaseInsensitive)<0;});
	}
	return result;
}

std::vector<SongAnalysis::Group> SongAnalysis::getStyles(const std::vector<Song>& songs)
{
	std::map<QString, Group> groups;
	for (const Song& song : songs)
	{
		if (!song.pSong->style.isEmpty() && song.isPlayed())
		{
			Group& rGroup = groups[SongInfo::getStyleKey(song.pSong->style)];
			rGroup.name = rGroup.name.isEmpty() ? song.pSong->style : rGroup.name;
			++rGroup.songCount;
			rGroup.percent += song.best.percent;
		}
	}
	std::vector<Group> result;
	for (const auto& item : groups)
	{
		result.push_back(item.second);
	}
	std::stable_sort(result.begin(), result.end(), [](const Group& a, const Group& b) {return a.songCount>b.songCount;});
	return finish(result);
}

std::vector<SongAnalysis::Group> SongAnalysis::getTempos(const std::vector<Song>& songs)
{
	std::vector<Group> result(TEMPO_COUNT);
	for (const Song& song : songs)
	{
		const int group = getTempoGroup(song.pSong->tempo);
		if (group>=0 && song.isPlayed())
		{
			++result[size_t(group)].songCount;
			result[size_t(group)].percent += song.best.percent;
		}
	}
	for (int i=0; i<TEMPO_COUNT; ++i)
	{
		result[size_t(i)].name = getTempoName(i);
	}
	result.erase(std::remove_if(result.begin(), result.end(), [](const Group& group) {return group.songCount==0;}), result.end());
	return finish(result);
}

int SongAnalysis::getTempoGroup(double tempo) {return tempo<=0 ? -1 : tempo<100 ? 0 : tempo<130 ? 1 : tempo<160 ? 2 : 3;}

QString SongAnalysis::getTempoName(int group)
{
	const QStringList NAMES = {tr("Less than 100"), tr("100 to 130"), tr("130 to 160"), tr("160 and more")};
	return NAMES.value(group);
}

int SongAnalysis::getLengthGroup(double length) {return length<=0 ? -1 : length<180 ? 0 : length<300 ? 1 : 2;}

QString SongAnalysis::getLengthName(int group)
{
	const QStringList NAMES = {tr("Less than 3 min"), tr("3 to 5 min"), tr("5 min and more")};
	return NAMES.value(group);
}

const SongAnalysis::TechniqueLevels::Level& SongAnalysis::TechniqueLevels::get(int technique) const
{
	Level& rLevel = _levels[size_t(technique)];
	if (!rLevel.bKnown)
	{
		std::vector<double> rates;
		for (const auto& item : _data.songs)
		{
			const SongHistory::Song& song = item.second;
			if (song.techniques.has(technique) && !song.isTraining())
			{
				rates.push_back(song.techniques.getRate(technique, song.length));
			}
		}
		std::sort(rates.begin(), rates.end());
		rLevel.bKnown = true;
		rLevel.middle = rates.empty() ? 0 : rates[rates.size()/2];
		rLevel.high = rates.empty() ? 0 : rates[rates.size()*3/4];
	}
	return rLevel;
}

bool SongAnalysis::TechniqueLevels::match(const SongHistory::Song& song, int technique, int contains) const
{
	if (contains==ANY)
	{
		return true;
	}
	if (song.techniques.get(technique)==SongTechniques::UNKNOWN)
	{
		return false;
	}
	const double rate = song.techniques.getRate(technique, song.length);
	if (contains==A_LOT)
	{
		return song.techniques.has(technique) && rate>=get(technique).high;
	}
	const bool bWith = song.techniques.has(technique) && (!SongTechniques::isRelative(technique) || rate>=get(technique).middle);
	return bWith==(contains==WITH);
}

int SongAnalysis::TechniqueLevels::getTagLevel(int technique)
{
	return technique==SongTechniques::DOUBLE_PEDAL || technique==SongTechniques::SNARE_ROLLS || technique==SongTechniques::SOLOS || technique==SongTechniques::BLAST_BEATS ? WITH : A_LOT;
}

std::vector<int> SongAnalysis::TechniqueLevels::getTags(const SongHistory::Song& song) const
{
	std::vector<std::pair<double, int>> tags;
	for (int i=0; i<SongTechniques::COUNT; ++i)
	{
		const int level = getTagLevel(i);
		if (match(song, i, level))
		{
			const double ALWAYS_FIRST = 1e9;
			tags.push_back({level==WITH ? ALWAYS_FIRST : song.techniques.getRate(i, song.length)/std::max(1e-6, get(i).high), i});
		}
	}
	std::stable_sort(tags.begin(), tags.end(), [](const std::pair<double, int>& a, const std::pair<double, int>& b) {return a.first>b.first;});
	std::vector<int> result;
	for (size_t i=0; i<std::min(tags.size(), MAX_TAGS); ++i)
	{
		result.push_back(tags[i].second);
	}
	return result;
}

QString SongAnalysis::getCauseText(int cause)
{
	switch (cause)
	{
		case SPEED: return tr("right when it is slower");
		case TIMING: return tr("the right pad, too early or too late");
		case TRANSITION: return tr("missed at the beginning, then right");
		case READING: return tr("another pad is hit");
		default: return tr("missed at any speed");
	}
}

std::vector<SongAnalysis::WeakPattern> SongAnalysis::findPatterns(const Plays& plays, int minSongCount) {return find(plays, minSongCount, MIN_NOTES, DOUBT);}

SongAnalysis::WeakPattern SongAnalysis::describe(const Plays& plays, const QString& family)
{
	const std::vector<WeakPattern>& patterns = family.isEmpty() ? std::vector<WeakPattern>() : find(plays, 1, 0, 0, family);
	return patterns.empty() ? WeakPattern() : patterns[0];
}

SongAnalysis::Rate SongAnalysis::getRate(const Plays& plays, const QString& family, const QDateTime& from)
{
	const UsualRates usual(plays);
	Rate rate;
	std::set<QString> songs;
	for (size_t i=0; i<plays.size(); ++i)
	{
		if (from.isValid() && plays[i]->result.date<from)
		{
			continue;
		}
		for (const SongBeats::Row& row : plays[i]->beats.rows)
		{
			if (!row.pattern.isEmpty() && getFamily(row.pattern)==family)
			{
				rate.noteCount += row.noteCount;
				rate.rate += row.missedCount;
				rate.usualRate += row.noteCount*usual.get(i, row.speed);
				songs.insert(plays[i]->songId);
			}
		}
	}
	rate.rate /= std::max(1, rate.noteCount);
	rate.usualRate /= std::max(1, rate.noteCount);
	rate.songCount = int(songs.size());
	return rate;
}

QString SongAnalysis::Confusion::getText() const {return tr("%1 instead of %2").arg(SongPattern::getPadName(played), SongPattern::getPadName(expected).toLower());}

std::vector<SongAnalysis::Confusion> SongAnalysis::findConfusions(const Plays& plays)
{
	std::map<std::pair<int, int>, std::pair<int, std::set<QString>>> sums;
	for (const SongHistory::Play* pPlay : plays)
	{
		for (const SongBeats::Confusion& confusion : pPlay->beats.confusions)
		{
			auto& rSum = sums[{confusion.expected, confusion.played}];
			rSum.first += confusion.count;
			rSum.second.insert(pPlay->songId);
		}
	}
	std::vector<Confusion> result;
	for (const auto& item : sums)
	{
		if (item.second.first>=MIN_CONFUSIONS && item.second.second.size()>1)
		{
			result.push_back({item.first.first, item.first.second, item.second.first, int(item.second.second.size()), QStringList(item.second.second.begin(), item.second.second.end())});
		}
	}
	std::stable_sort(result.begin(), result.end(), [](const Confusion& a, const Confusion& b) {return a.count>b.count;});
	return result;
}

/**
 * The missed notes depend on the speed first, then on the pattern: a pattern which is missed twice as often as the other notes is also missed twice as often in a new song.
 */
SongAnalysis::Profile::Profile(const Plays& plays)
{
	// The old plays of a song that the user knows by heart now would hide the other songs
	const int MAX_PLAYS = 3;
	std::map<QString, int> counts;
	std::map<QString, double> best;
	Plays used;
	for (auto it=plays.rbegin(); it!=plays.rend(); ++it)
	{
		double& rBest = best[(*it)->songId];
		rBest = std::max(rBest, (*it)->result.percent);
		if (!(*it)->beats.rows.empty() && ++counts[(*it)->songId]<=MAX_PLAYS)
		{
			used.push_back(*it);
		}
	}
	for (const auto& item : best)
	{
		_level += item.second/double(best.size());
	}
	_bValid = counts.size()>=size_t(MIN_SONGS);
	if (!_bValid)
	{
		return;
	}

	Sum speeds[SongBeats::SPEED_COUNT];
	Sum all;
	for (const SongHistory::Play* pPlay : used)
	{
		for (const SongBeats::Row& row : pPlay->beats.rows)
		{
			speeds[row.speed].add(row.noteCount, row.missedCount);
			all.add(row.noteCount, row.missedCount);
		}
	}
	// A speed which was never played is harder than the slower ones
	const double FASTER = 1.5;
	double previous = all.getRate();
	for (int speed=0; speed<SongBeats::SPEED_COUNT; ++speed)
	{
		const double usual = speed>0 && speeds[speed].notes<SHRINK ? std::min(1., std::max(previous*FASTER, all.getRate())) : previous;
		_rates[speed] = (speeds[speed].missed+SHRINK*usual)/(speeds[speed].notes+SHRINK);
		previous = _rates[speed];
	}

	struct Detail
	{
		Sum		missed;
		double	expected = 0;
	};
	std::map<QString, std::map<int, Detail>> families;
	for (const SongHistory::Play* pPlay : used)
	{
		for (const SongBeats::Row& row : pPlay->beats.rows)
		{
			if (!row.pattern.isEmpty())
			{
				Detail& rDetail = families[getFamily(row.pattern)][row.speed];
				rDetail.missed.add(row.noteCount, row.missedCount);
				rDetail.expected += _rates[row.speed]*row.noteCount;
			}
		}
	}
	const double USUAL_MISSED = 5; // Some missed notes are not enough to say that a pattern is hard
	for (const auto& item : families)
	{
		Detail sum;
		for (const auto& speed : item.second)
		{
			sum.missed.add(speed.second.missed.notes, speed.second.missed.missed);
			sum.expected += speed.second.expected;
		}
		Family& rFamily = _families[item.first];
		rFamily.notes = sum.missed.notes;
		rFamily.ratio = (sum.missed.missed+USUAL_MISSED)/(sum.expected+USUAL_MISSED);
		std::fill(std::begin(rFamily.ratios), std::end(rFamily.ratios), rFamily.ratio);
		for (const auto& speed : item.second)
		{
			rFamily.ratios[speed.first] = (speed.second.missed.missed+USUAL_MISSED*rFamily.ratio)/(speed.second.expected+USUAL_MISSED);
		}
	}
	_patterns = findPatterns(plays);
}

double SongAnalysis::Profile::getRate(const SongBeats::Row& row, bool* pKnown) const
{
	const double UNKNOWN = 1.25; // A new pattern is a little harder
	double ratio = 1;
	bool bKnown = false;
	if (!row.pattern.isEmpty())
	{
		const auto it = _families.find(getFamily(row.pattern));
		bKnown = it!=_families.end() && it->second.notes>=MIN_SONG_NOTES;
		ratio = bKnown ? it->second.ratios[row.speed] : UNKNOWN;
	}
	if (pKnown)
	{
		*pKnown = bKnown;
	}
	return std::min(1., _rates[row.speed]*ratio);
}

void SongAnalysis::Profile::estimate(Song& rSong) const
{
	if (!_bValid || !rSong.pSong)
	{
		return;
	}
	auto it = _estimates.find(rSong.pSong->id);
	if (it==_estimates.end())
	{
		it = _estimates.insert({rSong.pSong->id, estimate(*rSong.pSong)}).first;
	}
	const Estimate& result = it->second;
	rSong.bEstimate = result.bKnown;
	rSong.estimate = result.percent;
	if (result.pattern>=0)
	{
		const WeakPattern& pattern = _patterns[size_t(result.pattern)];
		rSong.weakFamily = pattern.family;
		rSong.weakPoint = pattern.getName();
		rSong.weakCount = result.count;
	}
}

SongAnalysis::Profile::Estimate SongAnalysis::Profile::estimate(const SongHistory::Song& song) const
{
	Estimate result;
	const double MIN_KNOWN = 0.6;
	double notes = 0;
	double known = 0;
	double missed = 0;
	std::unordered_map<int, int> counts;
	for (const SongBeats::Row& row : song.beats.rows)
	{
		bool bKnown = false;
		notes += row.noteCount;
		missed += row.noteCount*getRate(row, &bKnown);
		known += bKnown ? row.noteCount : 0;
		if (!row.pattern.isEmpty())
		{
			counts[getFamilyName(row.pattern).id] += row.count;
		}
	}
	result.bKnown = notes>0 && known>=MIN_KNOWN*notes;
	result.percent = notes>0 ? 100*(1-missed/notes) : 0;

	const int MIN_COUNT = 8; // Less often, the song does not help to learn it
	double weight = 0;
	for (size_t i=0; i<_patterns.size(); ++i)
	{
		const WeakPattern& pattern = _patterns[i];
		const auto it = counts.find(getFamilyId(pattern.family));
		const double patternWeight = it!=counts.end() && it->second>=MIN_COUNT ? it->second*(pattern.rate-pattern.usualRate) : 0;
		if (patternWeight>weight)
		{
			weight = patternWeight;
			result.pattern = int(i);
			result.count = it->second;
		}
	}
	return result;
}

int SongAnalysis::count(const SongHistory::Song& song, const QString& family)
{
	int count = 0;
	for (const SongBeats::Row& row : song.beats.rows)
	{
		count += !row.pattern.isEmpty() && getFamily(row.pattern)==family ? row.count : 0;
	}
	return count;
}

std::vector<SongAnalysis::Suggestion> SongAnalysis::findSimilar(const SongHistory::Data& data, const Profile& profile, const QStringList& songIds, int count, int kind)
{
	struct Model
	{
		const SongHistory::Song*	pSong;
		Rhythms						rhythms;
	};
	std::vector<Model> models;
	for (const QString& id : songIds)
	{
		const SongHistory::Song* pSong = data.find(id);
		if (pSong && !pSong->beats.rows.empty())
		{
			models.push_back({pSong, getRhythms(*pSong)});
		}
	}
	std::vector<Suggestion> result;
	if (models.empty())
	{
		return result;
	}
	Filter filter;
	filter.kind = kind;
	for (const Song& song : getSongs(data, filter, &profile))
	{
		if (songIds.contains(song.pSong->id) || song.pSong->beats.rows.empty())
		{
			continue;
		}
		const Rhythms& rhythms = getRhythms(*song.pSong);
		Suggestion suggestion;
		suggestion.song = song;
		const Model* pClosest = nullptr;
		double closest = -1;
		for (const Model& model : models)
		{
			const double similarity = compare(rhythms, model.rhythms);
			double score = similarity;
			if (models.size()>1)
			{
				const bool bStyle = !song.pSong->style.isEmpty() && song.pSong->style.compare(model.pSong->style, Qt::CaseInsensitive)==0;
				const int distance = std::abs(song.pSong->drums-model.pSong->drums);
				score = 0.6*similarity+0.2*bStyle+0.1*std::max(0., 1-std::abs(song.pSong->tempo-model.pSong->tempo)/60)+0.1*std::max(0, 2-distance)/2;
			}
			suggestion.similarity += score/double(models.size());
			if (similarity>closest)
			{
				closest = similarity;
				pClosest = &model;
			}
		}
		suggestion.reason = models.size()==1 ? tr("%1 % of the same rhythms").arg(int(100*closest)) : tr("Close to %1").arg(pClosest->pSong->title);
		result.push_back(suggestion);
	}
	std::stable_sort(result.begin(), result.end(), [](const Suggestion& a, const Suggestion& b) {return a.similarity>b.similarity;});
	const double MIN_SIMILARITY = 0.3;
	result.erase(std::remove_if(result.begin(), result.end(), [MIN_SIMILARITY](const Suggestion& suggestion) {return suggestion.similarity<MIN_SIMILARITY;}), result.end());
	result.resize(std::min(result.size(), size_t(std::max(0, count))));
	return result;
}

std::vector<SongAnalysis::Suggestion> SongAnalysis::findToProgress(const SongHistory::Data& data, const Profile& profile, const Filter& filter, int count, const QString& family)
{
	const auto itPattern = std::find_if(profile.getPatterns().begin(), profile.getPatterns().end(), [&family](const WeakPattern& pattern) {return pattern.family==family;});
	// A little under the usual result: neither easy nor discouraging
	const double target = std::min(96., profile.getLevel()-2);
	const double SPREAD = 5;
	const double MIN_REACH = 0.1;
	Filter newFilter = filter;
	newFilter.kind = NOT_PLAYED;
	std::vector<std::pair<double, Suggestion>> list;
	for (Song song : getSongs(data, newFilter, &profile))
	{
		if (!family.isEmpty())
		{
			song.weakFamily = family;
			song.weakPoint = itPattern!=profile.getPatterns().end() ? itPattern->getName() : tr("This pattern");
			song.weakCount = SongAnalysis::count(*song.pSong, family);
			if (song.weakCount==0)
			{
				continue;
			}
		}
		const double distance = (song.estimate-target)/SPREAD;
		const double reach = std::exp(-distance*distance/2);
		if (!song.bEstimate || reach<MIN_REACH)
		{
			continue;
		}
		Suggestion suggestion;
		suggestion.song = song;
		double score = reach*0.1; // Without a pattern to work on, after the other ones
		if (song.weakCount>0)
		{
			const double USUAL_COUNT = 20;
			score = reach*song.weakCount/(song.weakCount+USUAL_COUNT);
			suggestion.bPattern = true;
			suggestion.reason = tr("%1: %2 times").arg(song.weakPoint).arg(song.weakCount);
		}
		else
		{
			suggestion.reason = tr("As hard as your usual songs");
		}
		list.push_back({score, suggestion});
	}
	std::stable_sort(list.begin(), list.end(), [](const std::pair<double, Suggestion>& a, const std::pair<double, Suggestion>& b) {return a.first>b.first;});

	// Not always the same pattern nor the same band
	const int MAX_FAMILY = 2;
	const int MAX_ARTIST = 1;
	std::vector<Suggestion> result;
	for (int round=1; int(result.size())<count && round<=count; ++round)
	{
		std::map<QString, int> families;
		std::map<QString, int> artists;
		for (const Suggestion& suggestion : result)
		{
			++families[suggestion.song.weakFamily];
			++artists[suggestion.song.pSong->artist.toCaseFolded()];
		}
		for (auto it=list.begin(); it!=list.end() && int(result.size())<count;)
		{
			int& rFamily = families[it->second.song.weakFamily];
			int& rArtist = artists[it->second.song.pSong->artist.toCaseFolded()];
			if ((!family.isEmpty() || rFamily<round*MAX_FAMILY) && rArtist<round*MAX_ARTIST)
			{
				++rFamily;
				++rArtist;
				result.push_back(it->second);
				it = list.erase(it);
			}
			else
			{
				++it;
			}
		}
	}
	return result;
}

QString SongAnalysis::getProposalName(int proposal, int technique)
{
	if (proposal==TECHNIQUE)
	{
		return SongTechniques::getName(technique);
	}
	const QStringList NAMES = {tr("Songs to work on"), tr("Songs with this pattern"), tr("Nearly perfect"), tr("Not played for a long time"), tr("A whole session"), tr("New songs to progress")};
	return NAMES.value(proposal);
}

std::vector<SongAnalysis::Song> SongAnalysis::propose(const SongHistory::Data& data, const Filter& filter, int proposal, int minutes, const QString& family, const Profile* pProfile, int technique)
{
	Profile profile;
	if (!pProfile)
	{
		Filter kitFilter;
		kitFilter.kit = filter.kit;
		profile = Profile(select(data, kitFilter));
		pProfile = &profile;
	}
	if (proposal==TECHNIQUE)
	{
		return technique>=0 && technique<SongTechniques::COUNT ? proposeTechnique(data, filter, technique, 60.*minutes, *pProfile) : std::vector<Song>();
	}
	Filter playedFilter = filter;
	playedFilter.kind = PLAYED;
	std::vector<Song> songs = getSongs(data, playedFilter);
	const auto getNews = [&]()
	{
		const int MAX_NEWS = 100;
		std::vector<Song> news;
		for (const Suggestion& suggestion : findToProgress(data, *pProfile, filter, MAX_NEWS, proposal==ONE_PATTERN ? family : QString()))
		{
			news.push_back(suggestion.song);
		}
		return news;
	};
	const auto remove = [&songs](const std::function<bool(const Song&)>& condition) {songs.erase(std::remove_if(songs.begin(), songs.end(), condition), songs.end());};
	const auto byLevel = [](const Song& a, const Song& b) {return a.bLevel!=b.bLevel ? a.bLevel : a.bLevel ? a.level<b.level : a.best.percent<b.best.percent;};
	const double PERFECT = 99.5;
	if (proposal==TO_WORK_ON)
	{
		remove([PERFECT](const Song& song) {return song.best.percent>=PERFECT || (song.bLevel && song.level>=0);});
		std::stable_sort(songs.begin(), songs.end(), byLevel);
	}
	else if (proposal==ONE_PATTERN)
	{
		std::map<QString, Rate> rates;
		for (const Song& song : songs)
		{
			Filter songFilter = filter;
			songFilter.songIds = QStringList(song.pSong->id);
			rates[song.pSong->id] = getRate(select(data, songFilter), family);
		}
		remove([&rates](const Song& song) {return rates[song.pSong->id].rate<=0;});
		std::stable_sort(songs.begin(), songs.end(), [&rates](const Song& a, const Song& b)
		{
			const Rate& first = rates[a.pSong->id];
			const Rate& second = rates[b.pSong->id];
			return first.rate*first.noteCount>second.rate*second.noteCount;
		});
	}
	else if (proposal==NEAR_FULL_COMBO)
	{
		remove([](const Song& song) {return !song.isNearFullCombo();});
		std::stable_sort(songs.begin(), songs.end(), [](const Song& a, const Song& b) {return a.getMissedCount()<b.getMissedCount();});
	}
	else if (proposal==FORGOTTEN)
	{
		remove([&filter](const Song& song) {return song.last.date().daysTo(filter.today)<FORGOTTEN_DAYS;});
		std::stable_sort(songs.begin(), songs.end(), [](const Song& a, const Song& b) {return a.last<b.last;});
	}

	else if (proposal==NEW_SONGS)
	{
		songs = getNews();
	}

	const double length = 60.*minutes;
	std::vector<Song> result;
	double total = 0;
	const auto add = [&result, &total](const Song& song)
	{
		result.push_back(song);
		total += getLength(song);
	};
	// Warm-up: the easiest ones which are well played. At the end, the most played one
	std::vector<Song> easy = songs;
	const TechniqueLevels levels(data);
	const auto getEase = [&levels](const Song& song)
	{
		const double TIRING = 10;
		return song.best.percent-4*std::max(0, song.pSong->drums)-TIRING*!getTiring(song, levels).empty();
	};
	std::stable_sort(easy.begin(), easy.end(), [&getEase](const Song& a, const Song& b) {return getEase(a)>getEase(b);});
	std::vector<Song> hard = songs;
	std::stable_sort(hard.begin(), hard.end(), byLevel);
	std::set<QString> used;
	const auto take = [&](const std::vector<Song>& list, double until)
	{
		for (const Song& song : list)
		{
			if (total<until && !used.count(song.pSong->id) && (result.empty() || total+getLength(song)<=length*1.1))
			{
				used.insert(song.pSong->id);
				add(song);
			}
		}
	};
	// A third of new songs
	const double OLD_SHARE = 0.67;
	if (proposal!=SESSION)
	{
		const std::vector<Song> news = proposal==ONE_PATTERN ? getNews() : std::vector<Song>();
		take(songs, length*(news.empty() ? 1 : OLD_SHARE));
		take(news, length);
		take(songs, length);
		return result;
	}
	if (songs.empty())
	{
		return result;
	}
	const std::vector<Song> news = getNews();
	const auto addMain = [&]()
	{
		const size_t first = result.size();
		take(hard, length*(news.empty() ? 1 : OLD_SHARE));
		take(news, length);
		take(hard, length);
		spread(result, first, levels);
	};
	take(easy, length*0.2);
	std::vector<Song> favorites = songs;
	favorites.erase(std::remove_if(favorites.begin(), favorites.end(), [&used](const Song& song) {return used.count(song.pSong->id)>0;}), favorites.end());
	std::stable_sort(favorites.begin(), favorites.end(), [](const Song& a, const Song& b) {return a.playCount>b.playCount;});
	if (!favorites.empty() && total+getLength(favorites[0])<=length)
	{
		const Song last = favorites[0];
		used.insert(last.pSong->id);
		total += getLength(last);
		addMain();
		result.push_back(last);
	}
	else
	{
		addMain();
	}
	return result;
}
