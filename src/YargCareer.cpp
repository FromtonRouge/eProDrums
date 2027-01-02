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

#include "YargCareer.h"

#include "SongInfo.h"

#include <QtCore/QCoreApplication>
#include <QtCore/QCryptographicHash>
#include <QtCore/QJsonArray>
#include <QtCore/QSet>
#include <QtCore/QUuid>

#include <algorithm>

namespace
{
	QString tr(const char* szText) {return QCoreApplication::translate("YargCareer", szText);}

	const char* const WISHES[] = {"any", "work_on", "avoid"};

	/// "90 to 150 bpm", "up to 6 min"
	QString getRangeText(int min, int max, const QString& unit)
	{
		const QString text = min>0 && max>0 ? tr("%1 to %2").arg(min).arg(max) : min>0 ? tr("from %1").arg(min) : max>0 ? tr("up to %1").arg(max) : QString();
		return text.isEmpty() || unit.isEmpty() ? text : text+" "+unit;
	}

	QStringList toTexts(const QJsonValue& value)
	{
		QStringList texts;
		for (const QJsonValue& item : value.toArray()) {texts << item.toString();}
		return texts;
	}

	/// The names are sorted by their number of songs
	template<class T> QList<T> sortByCount(const std::map<T, int>& counts)
	{
		std::vector<std::pair<T, int>> items(counts.begin(), counts.end());
		std::stable_sort(items.begin(), items.end(), [](const std::pair<T, int>& a, const std::pair<T, int>& b) {return a.second>b.second;});
		QList<T> result;
		for (const auto& item : items) {result << item.first;}
		return result;
	}
}

bool YargCareer::Criteria::isEmpty() const
{
	return getTexts().isEmpty();
}

QList<int> YargCareer::Criteria::getTechniques(int wish) const
{
	QList<int> result;
	for (int i=0; i<SongTechniques::COUNT; ++i)
	{
		if (techniques[size_t(i)]==wish) {result << i;}
	}
	return result;
}

QStringList YargCareer::Criteria::getTexts() const
{
	const auto getNames = [this](int wish)
	{
		QStringList names;
		for (int technique : getTechniques(wish)) {names << SongTechniques::getName(technique);}
		return names.join(", ");
	};
	QStringList texts;
	if (!getTechniques(WORK_ON).isEmpty()) {texts << tr("Work on: %1").arg(getNames(WORK_ON));}
	if (!getTechniques(AVOID).isEmpty()) {texts << tr("Avoid: %1").arg(getNames(AVOID));}
	if (!moreStyles.isEmpty()) {texts << tr("More %1").arg(moreStyles.join(", "));}
	if (!refusedStyles.isEmpty()) {texts << tr("No %1").arg(refusedStyles.join(", "));}
	QStringList ranges = {getRangeText(minTempo, maxTempo, tr("bpm")), getRangeText(minLength, maxLength, tr("min"))};
	ranges.removeAll(QString());
	if (!ranges.isEmpty()) {texts << ranges.join(", ");}
	if (minYear>0 || maxYear>0) {texts << tr("Years: %1").arg(getRangeText(minYear, maxYear, QString()));}
	if (kind!=SongAnalysis::ALL) {texts << (kind==SongAnalysis::PLAYED ? tr("Only songs already played") : tr("Only songs never played"));}
	if (bTempoUp) {texts << tr("The tempo goes up with the tiers");}
	if (!bArtistOnce) {texts << tr("An artist can come several times");}
	if (bElite) {texts << tr("Only with an Elite Drums track");}
	return texts;
}

YargCareer::Song::Song(const SongHistory::Song& song, bool bChosenByUser):
	songId(song.id), checksum(song.checksum), title(song.title), artist(song.artist), length(song.length), bChosen(bChosenByUser)
{
}

QString YargCareer::Song::getYargId() const
{
	// Guid of .NET: only the three first numbers are in the other order
	QByteArray bytes = QCryptographicHash::hash(checksum, QCryptographicHash::Md5);
	std::reverse(bytes.begin(), bytes.begin()+4);
	std::reverse(bytes.begin()+4, bytes.begin()+6);
	std::reverse(bytes.begin()+6, bytes.begin()+8);
	return QUuid::fromRfc4122(bytes).toString(QUuid::WithoutBraces);
}

QString YargCareer::createId() {return QUuid::createUuid().toString(QUuid::WithoutBraces);}

bool YargCareer::contains(const QString& songId) const
{
	return std::any_of(tiers.begin(), tiers.end(), [&songId](const Tier& tier)
	{
		return std::any_of(tier.songs.begin(), tier.songs.end(), [&songId](const Song& song) {return song.songId==songId;});
	});
}

int YargCareer::getSongCount() const
{
	int count = 0;
	for (const Tier& tier : tiers) {count += int(tier.songs.size());}
	return count;
}

QString YargCareer::getTierName(size_t tier) const
{
	if (tier>=tiers.size())
	{
		return QString();
	}
	if (!tiers[tier].name.isEmpty())
	{
		return tiers[tier].name;
	}
	const QStringList NAMES = {tr("Warm-up"), tr("Steady"), tr("Faster"), tr("Solid"), tr("Hard"), tr("Harder"), tr("Fierce"), tr("Wild"), tr("Extreme"), tr("Fearless"), tr("Master")};
	return tier>0 && tier+1==tiers.size() ? tr("Final") : int(tier)<NAMES.size() ? NAMES[int(tier)] : tr("Tier %1").arg(tier+1);
}

int YargCareer::getUnlockCount(size_t tier) const
{
	int count = 0;
	for (size_t i=0; i<std::min(tier, tiers.size()); ++i)
	{
		const int songs = int(tiers[i].songs.size());
		count += unlock==STARS ? songs*stars : std::min(songs, finishedSongs);
	}
	return count;
}

YargCareer::Numbers YargCareer::getNumbers(const SongHistory::Data& data, const SongAnalysis::TechniqueLevels& levels, int tier) const
{
	QSet<QString> played;
	for (const SongHistory::Play& play : data.plays) {played.insert(play.songId);}
	Numbers numbers;
	QSet<QString> artists;
	std::map<QString, int> styles;
	std::map<int, int> techniques;
	const QList<int> work = criteria.getTechniques(WORK_ON);
	int drumsCount = 0;
	double drumsSum = 0;
	const auto extend = [](double value, double& rMin, double& rMax)
	{
		if (value>0)
		{
			rMin = rMin<=0 ? value : std::min(rMin, value);
			rMax = std::max(rMax, value);
		}
	};
	for (size_t i=0; i<tiers.size(); ++i)
	{
		if (tier>=0 && size_t(tier)!=i)
		{
			continue;
		}
		for (const Song& song : tiers[i].songs)
		{
			++numbers.songCount;
			numbers.length += song.length;
			extend(song.length, numbers.minLength, numbers.maxLength);
			numbers.notPlayedCount += !played.contains(song.songId);
			if (!song.artist.isEmpty()) {artists.insert(song.artist.toCaseFolded());}
			const SongHistory::Song* pSong = data.find(song.songId);
			if (!pSong)
			{
				continue;
			}
			extend(pSong->tempo, numbers.minTempo, numbers.maxTempo);
			if (!pSong->style.isEmpty()) {++styles[pSong->style];}
			if (pSong->drums>=0)
			{
				++drumsCount;
				drumsSum += pSong->drums;
			}
			for (int technique : levels.getTags(*pSong)) {++techniques[technique];}
			numbers.workCount += std::any_of(work.begin(), work.end(), [&](int technique) {return levels.match(*pSong, technique, SongAnalysis::WITH);});
		}
	}
	numbers.artistCount = int(artists.size());
	numbers.styles = sortByCount(styles);
	numbers.techniques = sortByCount(techniques);
	numbers.drums = drumsCount>0 ? drumsSum/drumsCount : -1;
	return numbers;
}

QJsonObject YargCareer::toJson() const
{
	QJsonObject wishes;
	for (int i=0; i<SongTechniques::COUNT; ++i)
	{
		const int wish = criteria.techniques[size_t(i)];
		if (wish!=ANY) {wishes[SongTechniques::getKey(i)] = WISHES[wish];}
	}
	QJsonArray jsonTiers;
	for (const Tier& tier : tiers)
	{
		QJsonArray songs;
		for (const Song& song : tier.songs)
		{
			songs.append(QJsonObject{{"id", song.songId}, {"checksum", QString::fromLatin1(song.checksum.toHex())}, {"title", song.title}, {"artist", song.artist}, {"length", song.length}, {"chosen", song.bChosen}});
		}
		jsonTiers.append(QJsonObject{{"id", tier.id}, {"name", tier.name}, {"songs", songs}});
	}
	return QJsonObject{{"id", id}, {"name", name}, {"tier_count", tierCount}, {"song_count", songCount}, {"first_drums", firstDrums}, {"last_drums", lastDrums}, {"unlock", unlock==STARS ? "stars" : "songs"}, {"stars", stars},
		{"finished_songs", finishedSongs}, {"edition", edition}, {"tiers", jsonTiers}, {"criteria", QJsonObject{{"techniques", wishes}, {"work_count", criteria.workCount}, {"min_tempo", criteria.minTempo}, {"max_tempo", criteria.maxTempo},
			{"min_length", criteria.minLength}, {"max_length", criteria.maxLength}, {"min_year", criteria.minYear}, {"max_year", criteria.maxYear}, {"kind", criteria.kind}, {"more_styles", QJsonArray::fromStringList(criteria.moreStyles)},
			{"refused_styles", QJsonArray::fromStringList(criteria.refusedStyles)}, {"tempo_up", criteria.bTempoUp}, {"artist_once", criteria.bArtistOnce}, {"elite", criteria.bElite}}}};
}

YargCareer YargCareer::fromJson(const QJsonObject& object)
{
	YargCareer career;
	career.id = object["id"].toString();
	career.name = object["name"].toString();
	career.tierCount = std::clamp(object["tier_count"].toInt(career.tierCount), 1, MAX_TIERS);
	career.songCount = std::clamp(object["song_count"].toInt(career.songCount), 1, MAX_SONGS);
	career.firstDrums = std::clamp(object["first_drums"].toInt(career.firstDrums), 0, MAX_DRUMS);
	career.lastDrums = std::clamp(object["last_drums"].toInt(career.lastDrums), 0, MAX_DRUMS);
	career.unlock = object["unlock"].toString()=="songs" ? FINISHED_SONGS : STARS;
	career.stars = std::clamp(object["stars"].toInt(career.stars), 1, MAX_STARS);
	career.finishedSongs = std::clamp(object["finished_songs"].toInt(career.finishedSongs), 1, MAX_SONGS);
	career.edition = object["edition"].toString();
	const QJsonObject json = object["criteria"].toObject();
	Criteria& rCriteria = career.criteria;
	const QJsonObject wishes = json["techniques"].toObject();
	for (auto it=wishes.begin(); it!=wishes.end(); ++it)
	{
		const int technique = SongTechniques::fromKey(it.key());
		const auto itWish = std::find(std::begin(WISHES), std::end(WISHES), it.value().toString());
		if (technique>=0 && itWish!=std::end(WISHES)) {rCriteria.techniques[size_t(technique)] = int(itWish-std::begin(WISHES));}
	}
	rCriteria.workCount = std::clamp(json["work_count"].toInt(rCriteria.workCount), 1, MAX_SONGS);
	rCriteria.minTempo = json["min_tempo"].toInt();
	rCriteria.maxTempo = json["max_tempo"].toInt();
	rCriteria.minLength = json["min_length"].toInt();
	rCriteria.maxLength = json["max_length"].toInt();
	rCriteria.minYear = json["min_year"].toInt();
	rCriteria.maxYear = json["max_year"].toInt();
	rCriteria.kind = std::clamp(json["kind"].toInt(rCriteria.kind), int(SongAnalysis::PLAYED), int(SongAnalysis::ALL));
	rCriteria.moreStyles = toTexts(json["more_styles"]);
	rCriteria.refusedStyles = toTexts(json["refused_styles"]);
	rCriteria.bTempoUp = json["tempo_up"].toBool();
	rCriteria.bArtistOnce = json["artist_once"].toBool(true);
	rCriteria.bElite = json["elite"].toBool();
	for (const QJsonValue& jsonTier : object["tiers"].toArray())
	{
		Tier tier;
		tier.id = jsonTier["id"].toString();
		tier.name = jsonTier["name"].toString();
		for (const QJsonValue& jsonSong : jsonTier["songs"].toArray())
		{
			Song song;
			song.songId = jsonSong["id"].toString();
			song.checksum = QByteArray::fromHex(jsonSong["checksum"].toString().toLatin1());
			song.title = jsonSong["title"].toString();
			song.artist = jsonSong["artist"].toString();
			song.length = jsonSong["length"].toDouble();
			song.bChosen = jsonSong["chosen"].toBool();
			tier.songs.push_back(song);
		}
		career.tiers.push_back(tier);
	}
	return career;
}
