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

#include "YargCareers.h"

#include "ExportVisit.h"
#include "Songs.h"

#include <QtCore/QCryptographicHash>
#include <QtCore/QDir>
#include <QtCore/QFileInfo>
#include <QtCore/QJsonArray>
#include <QtCore/QJsonDocument>
#include <QtCore/QRandomGenerator>

#include <algorithm>
#include <cmath>

namespace
{
	const char* const CAREERS = "yarg_careers";		// Of SongHistory::getDocument()
	const char* const REFUSALS = "yarg_career_refusals";
	const int MAX_NAME = 60;

	QJsonArray readArray(const SongHistory& history, const char* szId) {return QJsonDocument::fromJson(history.getDocument(szId)).array();}
	void writeArray(SongHistory& rHistory, const char* szId, const QJsonArray& array) {rHistory.setDocument(szId, QJsonDocument(array).toJson(QJsonDocument::Compact));}
}

YargCareers::YargCareers(Songs* pSongs):QObject(pSongs),
	_pSongs(pSongs)
{
	for (const QJsonValue& value : readArray(_pSongs->getHistory(), CAREERS)) {_careers.push_back(YargCareer::fromJson(value.toObject()));}
	for (const QJsonValue& value : readArray(_pSongs->getHistory(), REFUSALS)) {_refusals.push_back({value["song"].toString(), value["title"].toString(), value["artist"].toString()});}
}

const YargCareer* YargCareers::find(const QString& id) const
{
	const auto it = std::find_if(_careers.begin(), _careers.end(), [&id](const YargCareer& career) {return career.id==id;});
	return it==_careers.end() ? nullptr : &*it;
}

YargCareer* YargCareers::findCareer(const QString& id) {return const_cast<YargCareer*>(find(id));}

const YargCareer* YargCareers::findByName(const QString& name) const
{
	const auto it = std::find_if(_careers.begin(), _careers.end(), [&name](const YargCareer& career) {return career.name.compare(name.simplified(), Qt::CaseInsensitive)==0;});
	return it==_careers.end() ? nullptr : &*it;
}

QString YargCareers::getFreeName(const QString& name, const QString& id) const
{
	const QString text = name.simplified().left(MAX_NAME).trimmed(); // Without a space at the end: see findByName()
	const QString base = text.isEmpty() ? tr("My career") : text;
	QString result = base;
	for (int i=2; std::any_of(_careers.begin(), _careers.end(), [&](const YargCareer& career) {return career.id!=id && career.name.compare(result, Qt::CaseInsensitive)==0;}); ++i)
	{
		result = QString("%1 (%2)").arg(base).arg(i);
	}
	return result;
}

void YargCareers::save()
{
	QJsonArray careers;
	for (const YargCareer& career : _careers) {careers.append(career.toJson());}
	writeArray(_pSongs->getHistory(), CAREERS, careers);
	emit signalChanged();
}

QString YargCareers::getEdition(const YargCareer& career) const {return career.edition.isEmpty() || !ExportVisit::isActive() ? career.edition : _pSongs->getEdition();}

void YargCareers::set(const YargCareer& career)
{
	YargCareer* pCareer = findCareer(career.id);
	if (pCareer)
	{
		*pCareer = career;
		const QString edition = getEdition(career);
		if (!edition.isEmpty() && career.getSongCount()>0)
		{
			YargCareerFile::write(edition, career); // An error is seen with isUpToDate()
		}
		save();
	}
}

QString YargCareers::create(const YargCareer& model)
{
	YargCareer career = model;
	career.id = YargCareer::createId();
	career.name = getFreeName(model.name);
	career.edition.clear();
	createChooser(career.criteria).choose(career, QRandomGenerator::global()->generate());
	_careers.push_back(career);
	save();
	return career.id;
}

QString YargCareers::duplicate(const QString& id)
{
	const YargCareer* pCareer = find(id);
	if (!pCareer)
	{
		return QString();
	}
	YargCareer career = *pCareer;
	career.id = YargCareer::createId();
	career.name = getFreeName(career.name);
	career.edition.clear();
	for (YargCareer::Tier& rTier : career.tiers) {rTier.id = YargCareer::createId();}
	_careers.insert(_careers.begin()+(pCareer-_careers.data())+1, career);
	save();
	return career.id;
}

void YargCareers::rename(const QString& id, const QString& name)
{
	const YargCareer* pCareer = find(id);
	if (pCareer && !name.simplified().isEmpty())
	{
		YargCareer career = *pCareer;
		career.name = getFreeName(name, id);
		set(career);
	}
}

QString YargCareers::remove(const QString& id)
{
	const YargCareer* pCareer = find(id);
	if (!pCareer)
	{
		return tr("This career does not exist.");
	}
	const QString edition = getEdition(*pCareer);
	const QString& error = edition.isEmpty() ? QString() : YargCareerFile::remove(edition, *pCareer);
	if (error.isEmpty())
	{
		_careers.erase(_careers.begin()+(pCareer-_careers.data()));
		_progress.erase(id);
		_replaced.erase(id);
		save();
	}
	return error;
}

YargCareerChooser YargCareers::createChooser(const YargCareer::Criteria& criteria) const {return YargCareerChooser(_pSongs->getHistory().getData(), _pSongs->getLevels(), criteria, _refusals);}
YargCareer::Numbers YargCareers::getNumbers(const YargCareer& career, int tier) const {return career.getNumbers(_pSongs->getHistory().getData(), _pSongs->getLevels(), tier);}

bool YargCareers::choose(const YargCareer& model)
{
	const YargCareerChooser chooser = createChooser(model.criteria);
	if (!find(model.id) || chooser.getCount()==0)
	{
		return false;
	}
	YargCareer career = model;
	const QSet<QString> finished = YargCareerProgress::readFinished(getScoresEdition(career), career);
	for (YargCareer::Tier& rTier : career.tiers)
	{
		for (YargCareer::Song& rSong : rTier.songs) {rSong.bChosen |= finished.contains(rSong.getYargId());}
	}
	_replaced.erase(career.id);
	chooser.choose(career, QRandomGenerator::global()->generate());
	set(career);
	return true;
}

bool YargCareers::replaceSong(const QString& id, size_t tier, size_t song)
{
	const YargCareer* pCareer = find(id);
	if (!pCareer || tier>=pCareer->tiers.size() || song>=pCareer->tiers[tier].songs.size())
	{
		return false;
	}
	YargCareer career = *pCareer;
	QSet<QString>& rReplaced = _replaced[id];
	rReplaced.insert(career.tiers[tier].songs[song].songId);
	const YargCareerChooser chooser = createChooser(career.criteria);
	const SongHistory::Song* pSong = chooser.findOne(career, tier, int(song), rReplaced);
	if (!pSong && rReplaced.size()>1) // All the songs were already proposed: from the first one again
	{
		rReplaced = {career.tiers[tier].songs[song].songId};
		pSong = chooser.findOne(career, tier, int(song), rReplaced);
	}
	if (!pSong)
	{
		return false;
	}
	career.tiers[tier].songs[song] = YargCareer::Song(*pSong, true);
	set(career);
	return true;
}

void YargCareers::removeSong(const QString& id, size_t tier, size_t song)
{
	const YargCareer* pCareer = find(id);
	if (pCareer && tier<pCareer->tiers.size() && song<pCareer->tiers[tier].songs.size())
	{
		YargCareer career = *pCareer;
		std::vector<YargCareer::Song>& rSongs = career.tiers[tier].songs;
		_replaced[id].insert(rSongs[song].songId);
		rSongs.erase(rSongs.begin()+std::ptrdiff_t(song));
		set(career);
	}
}

bool YargCareers::addSong(const QString& id, size_t tier, const QString& songId)
{
	const YargCareer* pCareer = find(id);
	const SongHistory::Song* pSong = _pSongs->getHistory().getData().find(songId);
	if (!pCareer || tier>=pCareer->tiers.size() || !pSong || pSong->checksum.isEmpty() || pSong->path.isEmpty() || pCareer->contains(songId))
	{
		return false;
	}
	YargCareer career = *pCareer;
	career.tiers[tier].songs.push_back(YargCareer::Song(*pSong, true));
	set(career);
	return true;
}

void YargCareers::renameTier(const QString& id, size_t tier, const QString& name)
{
	const YargCareer* pCareer = find(id);
	if (pCareer && tier<pCareer->tiers.size())
	{
		YargCareer career = *pCareer;
		career.tiers[tier].name = name.simplified().left(MAX_NAME).trimmed();
		set(career);
	}
}

QString YargCareers::setInYarg(const QString& id, bool state)
{
	YargCareer* pCareer = findCareer(id);
	if (!pCareer)
	{
		return tr("This career does not exist.");
	}
	const QString edition = state ? _pSongs->getEdition() : QString();
	const QString oldEdition = getEdition(*pCareer);
	const QString& error = state ? YargCareerFile::write(edition, *pCareer) : oldEdition.isEmpty() ? QString() : YargCareerFile::remove(oldEdition, *pCareer);
	if (error.isEmpty())
	{
		if (state && !oldEdition.isEmpty() && QDir(oldEdition)!=QDir(edition))
		{
			YargCareerFile::remove(oldEdition, *pCareer); // Not the same edition as the last time
		}
		pCareer->edition = edition;
		save();
	}
	return error;
}

bool YargCareers::isUpToDate(const YargCareer& career) const {return career.edition.isEmpty() || ExportVisit::isActive() || YargCareerFile::isUpToDate(career.edition, career);}

QString YargCareers::getScoresEdition(const YargCareer& career) const {return career.edition.isEmpty() ? _pSongs->getEdition() : getEdition(career);}

const YargCareerProgress& YargCareers::getProgress(const YargCareer& career) const
{
	const QString edition = getScoresEdition(career);
	const Players& players = _pSongs->getPlayers();
	const qint64 player = players.getCurrent();
	QString key = QString("%1 %2").arg(edition).arg(player);
	for (const Players::Player& other : players.getPlayers()) // Who has each profile of YARG
	{
		key += QString(" %1 %2 %3").arg(other.id).arg(other.bOthers).arg(other.bNoProfile)+other.refused.join(' ');
		for (const Players::Profile& profile : other.profiles) {key += " "+profile.id;}
	}
	for (const char* szFile : {"scores.db", "scores.db-wal"})
	{
		const QFileInfo info(edition+"/scores/"+szFile);
		key += QString(" %1 %2").arg(info.lastModified().toMSecsSinceEpoch()).arg(info.size());
	}
	key += QString::fromLatin1(QCryptographicHash::hash(QJsonDocument(career.toJson()).toJson(QJsonDocument::Compact), QCryptographicHash::Md5).toHex());
	CachedProgress& rCached = _progress[career.id];
	if (rCached.key!=key)
	{
		rCached.key = key;
		rCached.progress = YargCareerProgress::read(edition, career, [&players, player](const QString& profile) {return players.getProfileOwner(profile)==player;});
	}
	return rCached.progress;
}

void YargCareers::addRefusal(const YargRefusal& refusal)
{
	if (std::find(_refusals.begin(), _refusals.end(), refusal)==_refusals.end() && !refusal.getName().isEmpty())
	{
		_refusals.push_back(refusal);
	}
	QJsonArray refusals;
	for (const YargRefusal& other : _refusals) {refusals.append(QJsonObject{{"song", other.songId}, {"title", other.title}, {"artist", other.artist}});}
	writeArray(_pSongs->getHistory(), REFUSALS, refusals);
	emit signalChanged();
}

void YargCareers::removeRefusal(const YargRefusal& refusal)
{
	_refusals.erase(std::remove(_refusals.begin(), _refusals.end(), refusal), _refusals.end());
	addRefusal(YargRefusal()); // Only writes them
}

QStringList YargCareers::getStyles() const
{
	std::map<QString, int> counts;
	for (const auto& item : _pSongs->getHistory().getData().songs)
	{
		if (item.second.hasNotes() && !item.second.style.isEmpty() && !item.second.isTraining()) {++counts[item.second.style];}
	}
	std::vector<std::pair<QString, int>> items(counts.begin(), counts.end());
	std::stable_sort(items.begin(), items.end(), [](const std::pair<QString, int>& a, const std::pair<QString, int>& b) {return a.second>b.second;});
	QStringList styles;
	for (const auto& item : items) {styles << item.first;}
	return styles;
}

QList<int> YargCareers::findWeakTechniques() const
{
	const int MIN_SONGS = 5;
	const double MIN_DIFFERENCE = 1;	// Percentage
	const int MAX_TECHNIQUES = 3;
	SongAnalysis::Filter filter;
	filter.kind = SongAnalysis::PLAYED;
	const std::vector<SongAnalysis::Song>& songs = _pSongs->getSongs(filter);
	std::vector<std::pair<double, int>> weak;
	for (int technique=0; technique<SongTechniques::COUNT; ++technique)
	{
		double sum = 0;
		double squares = 0;
		int count = 0;
		for (const SongAnalysis::Song& song : songs)
		{
			if (song.bLevel && _pSongs->getLevels().match(*song.pSong, technique, SongAnalysis::A_LOT))
			{
				sum += song.level;
				squares += song.level*song.level;
				++count;
			}
		}
		if (count<MIN_SONGS)
		{
			continue;
		}
		const double average = sum/count;
		const double error = std::sqrt(std::max(0., squares/count-average*average)/count);
		if (average<=-std::max(MIN_DIFFERENCE, 1.5*error)) // Not one bad song
		{
			weak.push_back({average, technique});
		}
	}
	std::stable_sort(weak.begin(), weak.end());
	QList<int> result;
	for (size_t i=0; i<std::min(weak.size(), size_t(MAX_TECHNIQUES)); ++i) {result << weak[i].second;}
	return result;
}
