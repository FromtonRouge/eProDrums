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
	const double STEP = 0.7; // Of difficulty, when a career is adapted: nearly the one between two tiers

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

void YargCareers::updateMessages(YargCareer& rCareer) const
{
	if (_pSongs->getHistory().getData().songs.empty()) // Not read yet: the previous ones are better
	{
		return;
	}
	for (size_t i=0; i<rCareer.tiers.size(); ++i) {rCareer.tiers[i].usualMessage = rCareer.createMessage(i, getNumbers(rCareer, int(i)));}
}

QString YargCareers::getMessage(const YargCareer& career, size_t tier) const
{
	const QString& message = career.tiers[tier].message;
	return message.isEmpty() ? career.createMessage(tier, getNumbers(career, int(tier))) : message;
}

void YargCareers::set(const YargCareer& model)
{
	YargCareer* pCareer = findCareer(model.id);
	if (pCareer)
	{
		YargCareer career = model;
		updateMessages(career);
		*pCareer = career;
		const QString edition = getEdition(career);
		if (!edition.isEmpty() && career.getSongCount()>0)
		{
			write(edition, *pCareer); // An error is seen with isUpToDate()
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
	createChooser(career.criteria, career.bForMe).choose(career, QRandomGenerator::global()->generate());
	updateMessages(career);
	_careers.push_back(career);
	save();
	return career.id;
}

QString YargCareers::create(const YargTheme& theme, QString* pError)
{
	YargCareer career;
	career.bForMe = getLevels().isValid();
	const auto fail = [pError](const QString& error)
	{
		if (pError) {*pError = error;}
		return QString();
	};
	if (theme.kind==YargTheme::SETLIST)
	{
		const SongHistory::Setlist* pSetlist = _pSongs->getHistory().findSetlist(theme.value);
		YargCareer::Tier tier;
		for (size_t i=0; pSetlist && i<pSetlist->items.size(); ++i)
		{
			const SongHistory::Song* pSong = _pSongs->getHistory().getData().find(pSetlist->items[i].songId);
			const auto isSame = [pSong](const YargCareer::Song& song) {return song.songId==pSong->id;};
			if (pSong && !pSong->checksum.isEmpty() && !pSong->path.isEmpty() && std::none_of(tier.songs.begin(), tier.songs.end(), isSame)) {tier.songs.push_back(YargCareer::Song(*pSong, true));}
		}
		if (tier.songs.empty())
		{
			return fail(tr("YARG can not find the songs of this setlist."));
		}
		const int songCount = int(tier.songs.size());
		career.name = pSetlist->name;
		career.order = YargCareer::MY_SONGS;
		career.tierCount = std::clamp(qRound(double(songCount)/career.songCount), std::min(2, songCount), int(YargCareer::MAX_TIERS));
		career.songCount = std::min((songCount+career.tierCount-1)/career.tierCount, int(YargCareer::MAX_SONGS));
		career.finishedSongs = std::min(career.finishedSongs, career.songCount);
		career.tiers.push_back(tier);
		return create(career);
	}

	career.criteria.onlyStyle = theme.kind==YargTheme::STYLE ? theme.value : QString();
	career.criteria.onlyArtist = theme.kind==YargTheme::ARTIST ? theme.value : QString();
	if (theme.kind==YargTheme::YEARS)
	{
		const int first = theme.firstYear/YargTheme::DECADE;
		const int last = theme.lastYear/YargTheme::DECADE;
		if (first<=0 || last<first || last-first>=YargCareer::MAX_TIERS)
		{
			return fail(tr("The last years must be after the first ones."));
		}
		career.name = tr("Through the years");
		career.order = YargCareer::YEARS;
		career.criteria.minYear = first*YargTheme::DECADE;
		career.criteria.maxYear = (last+1)*YargTheme::DECADE-1;
		career.tierCount = last-first+1;
	}
	const YargCareerChooser chooser = createChooser(career.criteria, career.bForMe);
	const int count = chooser.getCount();
	if (count==0)
	{
		return fail(tr("eProDrums does not know such songs of YARG yet: look at the tab Songs."));
	}
	if (theme.kind==YargTheme::STYLE || theme.kind==YargTheme::ARTIST)
	{
		career.name = theme.value;
		const std::pair<int, int> range = chooser.getDifficultyRange();
		career.firstDrums = range.first;
		career.lastDrums = range.second;
		const int MIN_SONGS = 3; // In a tier
		if (count<career.tierCount*career.songCount)
		{
			career.songCount = std::clamp(count/career.tierCount, MIN_SONGS, career.songCount);
			career.tierCount = std::clamp(count/career.songCount, 1, career.tierCount);
		}
		career.finishedSongs = std::min(career.finishedSongs, career.songCount);
	}
	return create(career);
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
	career.adaptedTier.clear();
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
	_pictures.forget(id);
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

YargCareerChooser YargCareers::createChooser(const YargCareer::Criteria& criteria, bool bForMe) const
{
	return YargCareerChooser(_pSongs->getHistory().getData(), _pSongs->getLevels(), criteria, _refusals, bForMe ? &getLevels() : nullptr);
}

QString YargCareers::getSongsKey() const {return QString("%1 %2").arg(_pSongs->getHistory().getRevision()).arg(_pSongs->getFilter().kit);}

const YargCareerLevels& YargCareers::getLevels() const
{
	const QString key = getSongsKey();
	if (_levels.first!=key)
	{
		SongAnalysis::Filter filter;
		filter.kit = _pSongs->getFilter().kit;
		const SongHistory::Data& data = _pSongs->getHistory().getData();
		_levels = {key, YargCareerLevels(data, _pSongs->getProfile(), SongAnalysis::select(data, filter))};
	}
	return _levels.second;
}

YargCareer::Numbers YargCareers::getNumbers(const YargCareer& career, int tier) const {return career.getNumbers(_pSongs->getHistory().getData(), _pSongs->getLevels(), tier, career.bForMe ? &getLevels() : nullptr);}

bool YargCareers::choose(const YargCareer& model)
{
	const YargCareerChooser chooser = createChooser(model.criteria, model.bForMe);
	if (!find(model.id) || (chooser.getCount()==0 && (model.order!=YargCareer::MY_SONGS || model.bonus!=YargCareer::NO_BONUS)))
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
	const YargCareerChooser chooser = createChooser(career.criteria, career.bForMe);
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

bool YargCareers::setBonus(const QString& id, int bonus)
{
	const YargCareer* pCareer = find(id);
	if (pCareer && pCareer->bonus!=bonus)
	{
		YargCareer career = *pCareer;
		const YargCareerChooser chooser = createChooser(career.criteria, career.bForMe);
		if (bonus!=YargCareer::NO_BONUS && chooser.getCount()==0)
		{
			return false;
		}
		YargCareer::Tier tier;
		if (career.getTierCount()<career.tiers.size())
		{
			// The songs of the user and the finished ones stay, as in choose()
			const QSet<QString> finished = YargCareerProgress::readFinished(getScoresEdition(career), career);
			tier = career.tiers.back();
			tier.songs.erase(std::remove_if(tier.songs.begin(), tier.songs.end(), [&finished](const YargCareer::Song& song) {return !song.bChosen && !finished.contains(song.getYargId());}), tier.songs.end());
			career.tiers.pop_back();
		}
		career.bonus = bonus;
		if (bonus!=YargCareer::NO_BONUS)
		{
			chooser.addBonus(career, tier, QRandomGenerator::global()->generate());
		}
		else if (!career.tiers.empty())
		{
			career.tiers.back().songs.insert(career.tiers.back().songs.end(), tier.songs.begin(), tier.songs.end());
		}
		set(career);
	}
	return pCareer;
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
	if (!state) {_pictures.forget(id);}
	YargCareer career = *pCareer;
	if (state) {updateMessages(career);}
	const QString& error = state ? write(edition, career) : oldEdition.isEmpty() ? QString() : YargCareerFile::remove(oldEdition, *pCareer);
	if (error.isEmpty())
	{
		if (state && !oldEdition.isEmpty() && QDir(oldEdition)!=QDir(edition))
		{
			YargCareerFile::remove(oldEdition, *pCareer); // Not the same edition as the last time
		}
		*pCareer = career;
		pCareer->edition = edition;
		save();
	}
	return error;
}

QString YargCareers::write(const QString& edition, YargCareer& rCareer)
{
	const YargCareer career = rCareer;
	const QString& error = YargCareerFile::write(edition, career);
	if (error.isEmpty())
	{
		for (size_t i=0; i<career.tiers.size(); ++i)
		{
			const QString message = career.bMessages ? career.tiers[i].getMessage() : QString();
			const QString venue = career.bVenues ? YargCareer::getVenueHint(career.getVenue(i)) : QString();
			if (!message.isEmpty()) {rCareer.tiers[i].sentMessage = message;}
			if (!venue.isEmpty()) {rCareer.tiers[i].sentVenue = venue;}
		}
		std::map<QString, QString> paths;
		for (const YargCareer::Tier& tier : career.tiers)
		{
			for (const YargCareer::Song& song : tier.songs)
			{
				const SongHistory::Song* pSong = _pSongs->getHistory().getData().find(song.songId);
				if (pSong) {paths[song.songId] = pSong->path;}
			}
		}
		_pictures.write(edition, career, paths);
	}
	return error;
}

bool YargCareers::isUpToDate(const YargCareer& career) const {return career.edition.isEmpty() || ExportVisit::isActive() || YargCareerFile::isUpToDate(career.edition, career);}

QString YargCareers::getScoresEdition(const YargCareer& career) const {return career.edition.isEmpty() ? _pSongs->getEdition() : getEdition(career);}

QString YargCareers::getProgressKey(const YargCareer& career) const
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
	return key;
}

const YargCareerProgress& YargCareers::getProgress(const YargCareer& career) const
{
	const QString edition = getScoresEdition(career);
	const Players& players = _pSongs->getPlayers();
	const qint64 player = players.getCurrent();
	const QString key = getProgressKey(career);
	CachedProgress& rCached = _progress[career.id];
	if (rCached.key!=key)
	{
		rCached.key = key;
		rCached.progress = YargCareerProgress::read(edition, career, [&players, player](const QString& profile) {return players.getProfileOwner(profile)==player;});
	}
	return rCached.progress;
}

int YargCareers::findNextTier(const YargCareer& career, const YargCareerProgress& progress)
{
	int unfinished = -1;
	for (size_t i=0; i<career.tiers.size(); ++i)
	{
		if (career.tiers[i].songs.empty()) // YARG does not have it
		{
			continue;
		}
		if (!progress.tiers[i].bOpen)
		{
			return int(i);
		}
		if (unfinished<0 && progress.tiers[i].finishedCount<int(career.tiers[i].songs.size())) {unfinished = int(i);}
	}
	return unfinished;
}

const YargCareerTraining& YargCareers::getTraining(const YargCareer& career, size_t tier) const
{
	const YargCareerProgress& progress = getProgress(career);
	const SongHistory::Data& data = _pSongs->getHistory().getData();
	const QString songsKey = getSongsKey();
	std::set<QString> finished;
	QString key = songsKey;
	for (size_t i=0; i<career.tiers[tier].songs.size(); ++i)
	{
		const QString& songId = career.tiers[tier].songs[i].songId;
		const bool bFinished = progress.tiers[tier].songs[i].isFinished();
		if (bFinished) {finished.insert(songId);}
		key += QString("\n%1 %2").arg(bFinished).arg(songId);
	}
	if (_training.first!=key)
	{
		const QDate today = QDate::currentDate();
		const QString speedsKey = songsKey+today.toString(Qt::ISODate);
		if (_speeds.first!=speedsKey)
		{
			const int DAYS = 90;
			TechniqueSpeed::Plays plays;
			for (const SongHistory::Play& play : data.plays)
			{
				if (play.bRead) {plays.push_back(TechniqueSpeed::Play{play.result.date.date(), play.kit, TechniqueSpeed::fromBeats(play.beats)});}
			}
			_speeds = {speedsKey, TechniqueSpeed::create(plays, today.addDays(-DAYS), today, _pSongs->getFilter().kit).levels};
		}
		_training = {key, YargCareerTraining::create(career.tiers[tier], finished, data, _pSongs->getProfile(), getLevels(), _speeds.second)};
	}
	return _training.second;
}

const YargCareers::Adaptation& YargCareers::getAdaptation(const YargCareer& career) const
{
	const QString key = getSongsKey()+getProgressKey(career);
	std::pair<QString, Adaptation>& rCached = _adaptations[career.id];
	if (rCached.first!=key) {rCached = {key, createAdaptation(career)};}
	return rCached.second;
}

YargCareers::Adaptation YargCareers::createAdaptation(const YargCareer& career) const
{
	const double EASY = 98.5;	// Percentage, with five stars everywhere
	const double HARD = 90;
	Adaptation adaptation;
	const YargCareerProgress& progress = getProgress(career);
	if (!progress.isStarted() || career.order==YargCareer::MY_SONGS)
	{
		return adaptation;
	}
	int finished = -1;
	for (size_t i=0; i<career.getTierCount(); ++i)
	{
		const YargCareerProgress::Tier& state = progress.tiers[i];
		finished = !state.songs.empty() && state.finishedCount==int(state.songs.size()) ? int(i) : finished;
	}
	if (finished<0 || career.tiers[size_t(finished)].id==career.adaptedTier)
	{
		return adaptation;
	}
	const YargCareerProgress::Tier& state = progress.tiers[size_t(finished)];
	const bool bKnown = std::all_of(state.songs.begin(), state.songs.end(), [](const YargCareerProgress::Song& song) {return song.percent>=0;});
	adaptation.finishedTier = size_t(finished);
	adaptation.bFiveStars = std::all_of(state.songs.begin(), state.songs.end(), [](const YargCareerProgress::Song& song) {return song.stars>=YargCareer::MAX_STARS;});
	const int direction = bKnown && adaptation.bFiveStars && state.percent>=EASY ? 1 : bKnown && state.percent<HARD ? -1 : 0;
	if (direction==0)
	{
		return adaptation;
	}
	YargCareer next = career;
	for (size_t i=adaptation.finishedTier+1; i<career.getTierCount(); ++i) {next.tiers[i].shift += direction*STEP;}
	const YargCareerChooser chooser = createChooser(career.criteria, career.bForMe);
	const QSet<QString> done = YargCareerProgress::readFinished(getScoresEdition(career), career); // Also by another player
	const auto getMissed = [&](const QString& songId)
	{
		const YargCareerLevels::Level* pLevel = career.bForMe ? getLevels().find(songId) : nullptr;
		return pLevel ? pLevel->missed : -1;
	};
	QSet<QString> old;
	for (size_t i=adaptation.finishedTier+1; i<career.getTierCount(); ++i)
	{
		for (size_t j=0; j<career.tiers[i].songs.size(); ++j)
		{
			const YargCareer::Song& song = career.tiers[i].songs[j];
			const double level = chooser.getLevel(song.songId);
			const double target = next.getTarget(i, j);
			const SongHistory::Song* pSong = nullptr;
			if (!song.bChosen && !done.contains(song.getYargId()) && !progress.tiers[i].songs[j].isFinished() && direction*(target-level)>STEP) // Already hard enough, or easy enough, for the tier as it was
			{
				old.insert(song.songId);
				// The number of missed notes is displayed: a short song would seem easier
				const int missed = getMissed(song.songId);
				pSong = chooser.findOne(next, i, int(j), old, [&](const SongHistory::Song& other)
				{
					const int otherMissed = getMissed(other.id);
					return missed<0 || otherMissed<0 || direction*(otherMissed-missed)>0;
				});
			}
			const double newLevel = pSong ? chooser.getLevel(pSong->id) : level;
			if (pSong && direction*(newLevel-level)>0 && std::abs(newLevel-target)<std::abs(level-target))
			{
				next.tiers[i].songs[j] = YargCareer::Song(*pSong);
				adaptation.changes.push_back({i, j, next.tiers[i].songs[j]});
			}
			else
			{
				++adaptation.otherCount;
			}
		}
	}
	adaptation.direction = adaptation.changes.empty() ? 0 : direction;
	return adaptation;
}

void YargCareers::adapt(const QString& id, const QSet<QString>* pKept)
{
	const YargCareer* pCareer = find(id);
	const Adaptation adaptation = pCareer ? getAdaptation(*pCareer) : Adaptation();
	if (adaptation.direction==0)
	{
		return;
	}
	YargCareer career = *pCareer;
	career.adaptedTier = career.tiers[adaptation.finishedTier].id;
	bool bChanged = false;
	for (const Adaptation::Change& change : adaptation.changes)
	{
		YargCareer::Song& rSong = career.tiers[change.tier].songs[change.song];
		if (pKept && !pKept->contains(rSong.songId))
		{
			rSong = change.newSong;
			bChanged = true;
		}
	}
	for (size_t i=adaptation.finishedTier+1; bChanged && i<career.getTierCount(); ++i) {career.tiers[i].shift += adaptation.direction*STEP;}
	set(career);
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
	_adaptations.clear(); // They can have a refused song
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
