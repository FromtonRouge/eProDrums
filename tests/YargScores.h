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

#include "SongChart.h"
#include "Test.h"

#include <QtCore/QDateTime>
#include <QtCore/QDir>
#include <QtCore/QFile>
#include <QtCore/QStringList>
#include <QtCore/QTimeZone>

#include <sqlite3.h>

/**
 * Score database of YARG, with the tables of the first versions, or of the last ones.
 */
class Scores
{
public:
	explicit Scores(const QString& directory, bool bChecksums=false): _directory(directory+"/scores"), _count(0), _bChecksums(bChecksums)
	{
		QDir().mkpath(_directory+"/replays");
		execute("CREATE TABLE GameRecords (Id integer primary key autoincrement, Date bigint, SongName varchar, SongArtist varchar, SongCharter varchar, ReplayFileName varchar, GameVersion varchar, BandScore integer, BandStars integer, SongSpeed float);"
				"CREATE TABLE PlayerScores (Id integer primary key autoincrement, GameRecordId integer, PlayerId varchar, Instrument integer, Difficulty integer, Score integer, Stars integer, NotesHit integer, NotesMissed integer, IsFc integer, IsReplay integer, Percent float)");
		if (_bChecksums)
		{
			execute("ALTER TABLE GameRecords ADD COLUMN SongChecksum blob");
		}
	}

	/// @param player Instrument, difficulty, score, stars, notes hit, notes missed, full combo, replay, percent
	void add(const QDateTime& date, const QString& name, const QStringList& players, float speed=1)
	{
		const qint64 ticks = toTicks(date);
		execute(QString("INSERT INTO GameRecords (Date, SongName, SongArtist, ReplayFileName, SongSpeed) VALUES (%1, '%2', 'Band', '%2', %3)").arg(ticks).arg(name).arg(speed));
		++_count;
		for (const QString& player : players)
		{
			execute(QString("INSERT INTO PlayerScores (GameRecordId, Instrument, Difficulty, Score, Stars, NotesHit, NotesMissed, IsFc, IsReplay, Percent) VALUES (%1, %2)").arg(_count).arg(player));
		}
	}

	/// The song of a folder, with its replay. @param player See add()
	void addSong(const QDateTime& date, const QString& name, const QString& songPath, const QString& replayPath, const QString& player)
	{
		add(date, name, {player});
		execute(QString("UPDATE GameRecords SET SongChecksum=x'%1' WHERE Id=%2").arg(QString::fromLatin1(SongChart::computeChecksum(songPath).toHex())).arg(_count));
		if (!replayPath.isEmpty())
		{
			const QString copy = _directory+"/replays/"+name+".replay";
			QFile::remove(copy);
			CHECK(QFile::copy(replayPath, copy));
		}
	}

	/// The last game was played with this profile. Only with the checksums, as in the last versions
	void setProfile(const QString& id, const QString& name)
	{
		execute(QString("CREATE TABLE IF NOT EXISTS Players (Id varchar primary key, Name varchar); INSERT OR REPLACE INTO Players VALUES ('%1', '%2'); UPDATE PlayerScores SET PlayerId='%1' WHERE GameRecordId=%3").arg(id, name).arg(_count));
	}

	/// Since YARG 0.16
	void addCareerTables()
	{
		execute("CREATE TABLE CareerSaves (Id integer primary key autoincrement, CareerId varchar, CareerVersion integer, CreatedAt bigint, LastPlayedAt bigint, CompletedAt bigint, IsDeleted integer);"
				"CREATE TABLE CareerSaveProfiles (Id integer primary key autoincrement, CareerSaveId integer, ProfileId varchar);"
				"CREATE TABLE CareerSongCompletions (Id integer primary key autoincrement, CareerSaveId integer, CareerId varchar, TierId varchar, TierIndex integer, CareerSongId varchar, SongIndex integer, SongChecksum blob,"
				" GameRecordId integer, BandStars integer, BandScore integer, CompletedAt bigint, Source integer)");
	}

	void addCareerSave(int id, const QString& career, const QStringList& profiles, const QDateTime& created, const QDateTime& lastPlayed, bool bDeleted)
	{
		execute(QString("INSERT INTO CareerSaves VALUES (%1, '%2', 1, %3, %4, NULL, %5)").arg(id).arg(career).arg(toTicks(created)).arg(toTicks(lastPlayed)).arg(int(bDeleted)));
		for (const QString& profile : profiles) {execute(QString("INSERT INTO CareerSaveProfiles (CareerSaveId, ProfileId) VALUES (%1, '%2')").arg(id).arg(profile));}
	}

	/// The last game was played in this career
	void addCompletion(int save, const QString& career, const QString& song, int stars, const QDateTime& date)
	{
		execute(QString("INSERT INTO CareerSongCompletions (CareerSaveId, CareerId, CareerSongId, GameRecordId, BandStars, CompletedAt) VALUES (%1, '%2', '%3', %4, %5, %6)").arg(save).arg(career, song).arg(_count).arg(stars).arg(toTicks(date)));
	}

	/// Beginning of a replay with two players, only the second one has the same score. @param optional Number of bytes which depend on the version of YARG
	void addReplay(const QString& name, int score, int noteCount, int rightCount, int extraHits, int optional)
	{
		QByteArray data("YAREPLAY");
		data.append(33, 'x');
		for (int playerScore : {score+1, score})
		{
			const float stars = 5.2f;
			const auto append = [&data](qint32 value) {data.append(reinterpret_cast<const char*>(&value), 4);};
			append(playerScore);
			data.append(reinterpret_cast<const char*>(&stars), 4);
			append(12);
			append(11);
			append(3);
			data.append(optional, char(1));
			append(noteCount);
			append(rightCount);
			append(playerScore==score ? extraHits : 777);
			append(2500);
		}
		QFile file(_directory+"/replays/"+name+".replay");
		CHECK(file.open(QIODevice::WriteOnly));
		file.write(data);
	}

private:
	static qint64 toTicks(const QDateTime& date) {return QDateTime(QDate(1, 1, 1), QTime(0, 0), QTimeZone::UTC).msecsTo(QDateTime(date.date(), date.time(), QTimeZone::UTC))*10000;}

	void execute(const QString& sql)
	{
		sqlite3* pDatabase = nullptr;
		CHECK_EQUAL(sqlite3_open((_directory+"/scores.db").toUtf8().constData(), &pDatabase), SQLITE_OK);
		CHECK_EQUAL(sqlite3_exec(pDatabase, sql.toUtf8().constData(), nullptr, nullptr, nullptr), SQLITE_OK);
		sqlite3_close(pDatabase);
	}

	QString	_directory;
	int		_count;
	bool	_bChecksums;
};
