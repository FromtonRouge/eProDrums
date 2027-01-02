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

#include "YargCareerFile.h"

#include "SongResult.h"
#include "Sqlite.h"
#include "YargPlaylist.h"

#include <QtCore/QCoreApplication>
#include <QtCore/QDir>
#include <QtCore/QFile>
#include <QtCore/QFileInfo>
#include <QtCore/QJsonArray>
#include <QtCore/QJsonDocument>
#include <QtCore/QSaveFile>
#include <QtCore/QUuid>

#include <algorithm>
#include <cmath>

using namespace Sqlite;

namespace
{
	QString tr(const char* szText) {return QCoreApplication::translate("YargCareerFile", szText);}

	QJsonObject readObject(const QString& path)
	{
		QFile file(path);
		return file.open(QIODevice::ReadOnly) ? QJsonDocument::fromJson(file.readAll()).object() : QJsonObject();
	}

	bool isSameId(const QString& a, const QString& b)
	{
		const QUuid id(a);
		return !id.isNull() && id==QUuid(b);
	}

	QString getHash(const YargCareer::Song& song) {return QString::fromLatin1(song.checksum.toHex()).toUpper();}

	/// The tiers that YARG can play: without an empty one
	std::vector<size_t> getTiers(const YargCareer& career)
	{
		std::vector<size_t> result;
		for (size_t i=0; i<career.tiers.size(); ++i)
		{
			if (!career.tiers[i].songs.empty()) {result.push_back(i);}
		}
		return result;
	}

	const char* getUnlockType(const YargCareer& career) {return career.unlock==YargCareer::STARS ? "StarCount" : "CompletionCount";}

	/// @return Null if there is no score
	sqlite3* openScores(const QString& edition)
	{
		const int BUSY_TIMEOUT = 500; // ms, YARG may be writing
		const QString path = edition+"/scores/scores.db";
		sqlite3* pDatabase = nullptr;
		if (edition.isEmpty() || !QFileInfo::exists(path) || sqlite3_open_v2(path.toUtf8().constData(), &pDatabase, SQLITE_OPEN_READONLY, nullptr)!=SQLITE_OK)
		{
			sqlite3_close(pDatabase);
			return nullptr;
		}
		sqlite3_busy_timeout(pDatabase, BUSY_TIMEOUT);
		return pDatabase;
	}
}

QString YargCareerFile::getDirectory(const QString& edition) {return edition+"/custom/careers";}

QString YargCareerFile::getFileName(const YargCareer& career) {return YargPlaylist::getFileName(career.name, career.id);}

QStringList YargCareerFile::find(const QString& edition, const YargCareer& career)
{
	QStringList paths;
	const QDir dir(getDirectory(edition));
	for (const QString& name : edition.isEmpty() ? QStringList() : dir.entryList({"*.json"}, QDir::Files))
	{
		if (isSameId(readObject(dir.filePath(name))["Id"].toString(), career.id)) {paths << dir.filePath(name);}
	}
	return paths;
}

QString YargCareerFile::write(const QString& edition, const YargCareer& career)
{
	if (getTiers(career).empty())
	{
		return tr("This career has no song.");
	}
	if (edition.isEmpty() || !QFileInfo(edition).isDir())
	{
		return tr("The folder of YARG was not found.");
	}
	const QString directory = getDirectory(edition);
	QDir().mkpath(directory);
	const QString path = directory+"/"+getFileName(career);
	const QStringList oldPaths = find(edition, career);
	const auto itSame = std::find_if(oldPaths.begin(), oldPaths.end(), [&path](const QString& oldPath) {return QFileInfo(oldPath)==QFileInfo(path);});
	if (QFileInfo::exists(path) && itSame==oldPaths.end())
	{
		return tr("Another career has this file: %1").arg(QDir::toNativeSeparators(path));
	}

	QJsonObject object = oldPaths.isEmpty() ? QJsonObject() : readObject(oldPaths[0]);
	std::map<QString, QJsonObject> oldTiers;
	for (const QJsonValue& tier : object["Tiers"].toArray()) {oldTiers[QUuid(tier["Id"].toString()).toString()] = tier.toObject();}
	QJsonArray tiers;
	for (size_t i : getTiers(career))
	{
		const YargCareer::Tier& tier = career.tiers[i];
		QJsonArray songs;
		for (const YargCareer::Song& song : tier.songs)
		{
			songs.append(QJsonObject{{"Id", song.getYargId()}, {"Identifier", "SongHash"}, {"SongHash", getHash(song)}, {"Description", song.getName()}});
		}
		QJsonObject jsonTier = oldTiers[QUuid(tier.id).toString()];
		jsonTier["Name"] = career.getTierName(i);
		jsonTier["Id"] = tier.id;
		jsonTier["Songs"] = songs;
		jsonTier["UnlockType"] = getUnlockType(career);
		jsonTier["UnlockCriteria"] = career.getUnlockCount(i);
		for (const auto& value : {std::make_pair("Description", ""), std::make_pair("CompletionBonus", "None"), std::make_pair("VenueSize", "NotSpecified"), std::make_pair("CompletionMode", "SingleSong")})
		{
			if (!jsonTier.contains(value.first)) {jsonTier[value.first] = value.second;}
		}
		jsonTier["IsBonus"] = false; // YARG would not count its stars for the next tiers
		tiers.append(jsonTier);
	}
	object["Name"] = career.name;
	object["Title"] = career.name;
	object["Id"] = career.id;
	object["Type"] = "Career";
	if (object["Description"].toString().isEmpty()) {object["Description"] = tr("Songs chosen with eProDrums");}
	if (!object.contains("Version")) {object["Version"] = 1;} // The progress of another version would be lost
	object["Tiers"] = tiers;

	// Only upper case and lower case have changed: YARG deletes a file which does not have exactly its name
	if (itSame!=oldPaths.end() && *itSame!=path && !QFile::rename(*itSame, path))
	{
		return tr("The career can't be renamed in %1").arg(QDir::toNativeSeparators(directory));
	}
	QSaveFile file(path);
	const QByteArray data = QJsonDocument(object).toJson();
	if (!file.open(QIODevice::WriteOnly) || file.write(data)!=data.size() || !file.commit())
	{
		return tr("The career can't be written in %1: %2").arg(QDir::toNativeSeparators(directory), file.errorString());
	}
	for (const QString& oldPath : oldPaths)
	{
		if (QFileInfo(oldPath)!=QFileInfo(path))
		{
			// The pictures of the user are in a folder with the same name
			QDir().rename(QFileInfo(oldPath).path()+"/"+QFileInfo(oldPath).completeBaseName(), directory+"/"+QFileInfo(path).completeBaseName());
			QFile::remove(oldPath);
		}
	}
	return QString();
}

QString YargCareerFile::remove(const QString& edition, const YargCareer& career)
{
	for (const QString& path : find(edition, career))
	{
		QFile file(path);
		if (!file.remove())
		{
			return tr("The career can't be removed from YARG: %1").arg(file.errorString());
		}
	}
	return QString();
}

bool YargCareerFile::isUpToDate(const QString& edition, const YargCareer& career)
{
	const QStringList paths = find(edition, career);
	const std::vector<size_t> indexes = getTiers(career);
	const QJsonObject object = paths.size()==1 ? readObject(paths[0]) : QJsonObject();
	const QJsonArray tiers = object["Tiers"].toArray();
	bool bSame = !tiers.isEmpty() && object["Name"].toString()==career.name && size_t(tiers.size())==indexes.size();
	for (size_t i=0; bSame && i<indexes.size(); ++i)
	{
		const YargCareer::Tier& tier = career.tiers[indexes[i]];
		const QJsonValue jsonTier = tiers[qsizetype(i)];
		const QJsonArray songs = jsonTier["Songs"].toArray();
		bSame = isSameId(jsonTier["Id"].toString(), tier.id) && jsonTier["Name"].toString()==career.getTierName(indexes[i]) && jsonTier["UnlockType"].toString()==getUnlockType(career) && !jsonTier["IsBonus"].toBool()
			&& jsonTier["UnlockCriteria"].toInt()==career.getUnlockCount(indexes[i]) && size_t(songs.size())==tier.songs.size();
		for (size_t j=0; bSame && j<tier.songs.size(); ++j) {bSame = songs[qsizetype(j)]["SongHash"].toString().compare(getHash(tier.songs[j]), Qt::CaseInsensitive)==0;}
	}
	return bSame;
}

QSet<QString> YargCareerProgress::readFinished(const QString& edition, const YargCareer& career)
{
	QSet<QString> ids;
	sqlite3* pDatabase = openScores(edition);
	if (pDatabase)
	{
		Statement statement(pDatabase, "SELECT DISTINCT c.CareerSongId FROM CareerSongCompletions c JOIN CareerSaves s ON s.Id=c.CareerSaveId WHERE LOWER(s.CareerId)=? AND s.IsDeleted=0");
		statement << career.id.toLower();
		while (statement.next()) {ids.insert(QUuid(statement.toText(0)).toString(QUuid::WithoutBraces));}
	}
	sqlite3_close(pDatabase);
	return ids;
}

YargCareerProgress YargCareerProgress::read(const QString& edition, const YargCareer& career, const std::function<bool(const QString& profile)>& isMine)
{
	YargCareerProgress progress;
	std::map<QString, Song> songs; // By id in YARG
	sqlite3* pDatabase = openScores(edition);
	if (pDatabase)
	{
		// One save for each group of players. The last one which was played, alone if possible. "New career" in YARG hides the previous one
		qint64 save = -1;
		{
			Statement saves(pDatabase, "SELECT s.Id, s.CreatedAt, s.LastPlayedAt, p.ProfileId, (SELECT COUNT(*) FROM CareerSaveProfiles o WHERE o.CareerSaveId=s.Id) FROM CareerSaves s"
				" JOIN CareerSaveProfiles p ON p.CareerSaveId=s.Id WHERE LOWER(s.CareerId)=? AND s.IsDeleted=0 ORDER BY 5, s.LastPlayedAt DESC");
			saves << career.id.toLower();
			while (save<0 && saves.next())
			{
				if (isMine(saves.toText(3).toLower()))
				{
					save = saves.toInt64(0);
					progress.started = SongResult::fromTicks(saves.toInt64(1));
					progress.last = saves.toInt64(2)>0 ? SongResult::fromTicks(saves.toInt64(2)) : progress.started;
				}
			}
		}
		if (save>=0)
		{
			QSet<qint64> counted; // Several players can have a score in the same game
			Statement completions(pDatabase, "SELECT c.Id, c.CareerSongId, c.BandStars, c.CompletedAt, p.PlayerId, p.Percent, p.NotesHit, p.NotesMissed, p.Instrument FROM CareerSongCompletions c"
				" LEFT JOIN PlayerScores p ON p.GameRecordId=c.GameRecordId WHERE c.CareerSaveId=?");
			completions << save;
			while (completions.next())
			{
				Song& rSong = songs[QUuid(completions.toText(1)).toString(QUuid::WithoutBraces)];
				if (!counted.contains(completions.toInt64(0)))
				{
					counted.insert(completions.toInt64(0));
					++rSong.playCount;
					rSong.stars = std::max(rSong.stars, std::clamp(completions.toInt(2), 0, int(YargCareer::MAX_STARS)));
					const QDateTime date = SongResult::fromTicks(completions.toInt64(3));
					rSong.last = rSong.last.isValid() ? std::max(rSong.last, date) : date;
				}
				const int noteCount = completions.toInt(6)+completions.toInt(7);
				if (SongResult::isDrums(completions.toInt(8)) && isMine(completions.toText(4).toLower()))
				{
					const double percent = !completions.toText(5).isEmpty() ? 100*completions.toDouble(5) : noteCount>0 ? 100.*completions.toInt(6)/noteCount : 0;
					rSong.percent = std::max(rSong.percent, percent);
				}
			}
		}
	}
	sqlite3_close(pDatabase);

	double percentSum = 0;
	int percentCount = 0;
	int previous = 0; // Stars or finished songs of the tiers before
	for (size_t i=0; i<career.tiers.size(); ++i)
	{
		Tier tier;
		double tierSum = 0;
		int tierCount = 0;
		for (const YargCareer::Song& item : career.tiers[i].songs)
		{
			const auto it = songs.find(item.getYargId());
			const Song song = it==songs.end() ? Song() : it->second;
			tier.songs.push_back(song);
			tier.finishedCount += song.isFinished();
			tier.stars += song.stars;
			tier.playedTime += song.playCount*item.length;
			progress.remainingTime += song.isFinished() ? 0 : item.length;
			if (song.percent>=0)
			{
				tierSum += song.percent;
				++tierCount;
			}
		}
		tier.percent = tierCount>0 ? tierSum/tierCount : -1;
		tier.missing = std::max(0, career.getUnlockCount(i)-previous);
		tier.bOpen = i==0 || tier.missing==0;
		previous += career.unlock==YargCareer::STARS ? tier.stars : tier.finishedCount;
		percentSum += tierSum;
		percentCount += tierCount;
		progress.finishedCount += tier.finishedCount;
		progress.stars += tier.stars;
		progress.openCount += tier.bOpen;
		progress.playedTime += tier.playedTime;
		progress.tiers.push_back(tier);
	}
	progress.percent = percentCount>0 ? percentSum/percentCount : -1;
	return progress;
}
