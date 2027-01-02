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

#include "SongResult.h"

#include <QtCore/QCoreApplication>
#include <QtCore/QDir>
#include <QtCore/QFile>
#include <QtCore/QFileInfo>
#include <QtCore/QJsonDocument>
#include <QtCore/QLocale>
#include <QtCore/QSet>
#include <QtCore/QTimeZone>
#include <QtCore/QtEndian>

#include <algorithm>
#include <cmath>
#include <functional>
#include <iterator>
#include <sqlite3.h>

namespace
{
	const int BUSY_TIMEOUT(500); // ms, YARG may be writing
	const int MAX_ATTEMPTS(8);

	// Values of YARG
	const int FIRST_DRUMS(20);
	const char* const DRUMS[] = {QT_TRANSLATE_NOOP("SongResult", "Drums"), QT_TRANSLATE_NOOP("SongResult", "Pro Drums"),
		QT_TRANSLATE_NOOP("SongResult", "5-Lane Drums"), QT_TRANSLATE_NOOP("SongResult", "Elite Drums")};
	const char* const DIFFICULTIES[] = {QT_TRANSLATE_NOOP("SongResult", "Beginner"), QT_TRANSLATE_NOOP("SongResult", "Easy"), QT_TRANSLATE_NOOP("SongResult", "Medium"),
		QT_TRANSLATE_NOOP("SongResult", "Hard"), QT_TRANSLATE_NOOP("SongResult", "Expert"), QT_TRANSLATE_NOOP("SongResult", "Expert+")};
	const int GOLD_STARS(6);

	QString tr(const char* szText) {return QCoreApplication::translate("SongResult", szText);}

	QString getInstrument(int value)
	{
		const int index = value-FIRST_DRUMS;
		return index>=0 && index<int(std::size(DRUMS)) ? tr(DRUMS[index]) : QString();
	}

	QString getDifficulty(int value) {return value>=0 && value<int(std::size(DIFFICULTIES)) ? tr(DIFFICULTIES[value]) : QString();}

	// The dates of YARG are the ones of .NET: number of 100 ns since the year 1, local time
	const qint64 TICKS(10000); // In one ms
	QDateTime getOrigin() {return QDateTime(QDate(1, 1, 1), QTime(0, 0), QTimeZone::UTC);}
	qint64 toTicks(const QDateTime& date)
	{
		const QDateTime local = date.toLocalTime();
		return getOrigin().msecsTo(QDateTime(local.date(), local.time(), QTimeZone::UTC))*TICKS;
	}
	QDateTime fromTicks(qint64 ticks) {return SongResult::fromTicks(ticks);}

	QString toText(sqlite3_stmt* pStatement, int column)
	{
		const char* pText = reinterpret_cast<const char*>(sqlite3_column_text(pStatement, column));
		return QString::fromUtf8(pText, sqlite3_column_bytes(pStatement, column)).simplified();
	}

	/// @param column Right notes, then the missed ones and the percentage
	double getPercent(sqlite3_stmt* pStatement, int column)
	{
		const int rightCount = sqlite3_column_int(pStatement, column);
		const int noteCount = rightCount+sqlite3_column_int(pStatement, column+1);
		return sqlite3_column_type(pStatement, column+2)!=SQLITE_NULL ? 100*sqlite3_column_double(pStatement, column+2) : noteCount>0 ? 100.*rightCount/noteCount : 0;
	}

	/**
	 * The number of extra hits is only in the statistics at the beginning of the replay. This part changes with the versions of YARG and has
	 * the statistics of all the players: the ones of this player are found with the score and the notes that we already know.
	 * Score, stars, 3 numbers of the star power, 0 to 9 bytes (it depends on the version), number of notes, right notes, extra hits.
	 */
	int readExtraHits(const QString& path, const SongResult& result)
	{
		const int MAX_SIZE = 65536;
		const int STATS_SIZE = 20;
		const int MAX_EXTRA_HITS = 1000000;
		QFile file(path);
		if (!file.open(QIODevice::ReadOnly))
		{
			return -1;
		}
		const QByteArray data = file.read(MAX_SIZE);
		const auto get = [&data](int position) {return position>=0 ? qFromLittleEndian<qint32>(data.constData()+position) : -1;};
		for (int i=STATS_SIZE; i+12<=data.size(); ++i)
		{
			if (get(i)!=result.noteCount || get(i+4)!=result.rightCount)
			{
				continue;
			}
			for (int optional : {1, 0, 8, 9})
			{
				const int extraHits = get(i+8);
				if (get(i-STATS_SIZE-optional)==result.score && extraHits>=0 && extraHits<=MAX_EXTRA_HITS)
				{
					return extraHits;
				}
			}
		}
		return -1;
	}

	/// The first versions of YARG do not have all the columns: nothing is read
	void readAttempts(sqlite3* pDatabase, qint64 gameId, qint64 playerId, SongResult& rResult)
	{
		const char* const SQL = "SELECT g.Date, p.NotesHit, p.NotesMissed, p.Percent, p.Instrument, p.Difficulty, p.Score FROM GameRecords g JOIN PlayerScores p ON p.GameRecordId=g.Id"
			" JOIN GameRecords g0 ON g0.Id=?1 JOIN PlayerScores p0 ON p0.Id=?2"
			" WHERE g.SongChecksum=g0.SongChecksum AND p.PlayerId IS p0.PlayerId AND p.Instrument=p0.Instrument AND p.Difficulty=p0.Difficulty AND ABS(g.SongSpeed-g0.SongSpeed)<0.001"
			" AND g.Date<=g0.Date AND IFNULL(p.IsReplay, 0)=0 ORDER BY g.Date DESC, p.Id";
		sqlite3_stmt* pStatement = nullptr;
		if (sqlite3_prepare_v2(pDatabase, SQL, -1, &pStatement, nullptr)==SQLITE_OK)
		{
			sqlite3_bind_int64(pStatement, 1, gameId);
			sqlite3_bind_int64(pStatement, 2, playerId);
			for (int i=0; sqlite3_step(pStatement)==SQLITE_ROW; ++i)
			{
				const double percent = getPercent(pStatement, 1);
				if (i<MAX_ATTEMPTS)
				{
					SongResult attempt;
					attempt.date = fromTicks(sqlite3_column_int64(pStatement, 0));
					attempt.instrument = sqlite3_column_int(pStatement, 4);
					attempt.difficulty = sqlite3_column_int(pStatement, 5);
					attempt.score = sqlite3_column_int(pStatement, 6);
					rResult.attempts.insert(rResult.attempts.begin(), {attempt.date, percent, attempt.getKey()});
				}
				if (i>0)
				{
					rResult.previousBest = std::max(rResult.previousBest, percent);
				}
			}
		}
		sqlite3_finalize(pStatement);
	}

	/// Columns of a result, the first versions of YARG do not have the last ones
	const char* const COLUMNS = "g.Date, g.SongName, g.SongArtist, g.ReplayFileName, g.SongSpeed, p.Instrument, p.Difficulty, p.Score, p.Stars, p.NotesHit, p.NotesMissed, p.Percent, p.IsFc, g.Id, p.Id";
	enum Column {COLUMN_DATE, COLUMN_TITLE, COLUMN_ARTIST, COLUMN_REPLAY, COLUMN_SPEED, COLUMN_INSTRUMENT, COLUMN_DIFFICULTY, COLUMN_SCORE, COLUMN_STARS, COLUMN_RIGHT, COLUMN_MISSED, COLUMN_PERCENT, COLUMN_FULL_COMBO,
		COLUMN_GAME, COLUMN_PLAYER, COLUMN_CHECKSUM, COLUMN_PROFILE, COLUMN_PROFILE_NAME};

	/// @param end What follows the dates and the instruments. @return Null if the scores can not be read
	sqlite3_stmt* prepare(sqlite3* pDatabase, const char* szEnd, const QDateTime& from, const QDateTime& to)
	{
		sqlite3_stmt* pStatement = nullptr;
		for (const char* szOthers : {"g.SongChecksum, p.PlayerId, (SELECT Name FROM Players WHERE Id=p.PlayerId)", "g.SongChecksum, p.PlayerId, NULL", "g.SongChecksum, NULL, NULL", "NULL, NULL, NULL"})
		{
			const QString sql = QString("SELECT %1, %2 FROM GameRecords g JOIN PlayerScores p ON p.GameRecordId=g.Id"
				" WHERE g.Date BETWEEN ? AND ? AND p.Instrument BETWEEN ? AND ? AND IFNULL(p.IsReplay, 0)=0 ORDER BY %3").arg(COLUMNS, szOthers, szEnd);
			if (sqlite3_prepare_v2(pDatabase, sql.toUtf8().constData(), -1, &pStatement, nullptr)==SQLITE_OK)
			{
				sqlite3_bind_int64(pStatement, 1, toTicks(from));
				sqlite3_bind_int64(pStatement, 2, toTicks(to));
				sqlite3_bind_int(pStatement, 3, FIRST_DRUMS);
				sqlite3_bind_int(pStatement, 4, FIRST_DRUMS+int(std::size(DRUMS))-1);
				return pStatement;
			}
			sqlite3_finalize(pStatement);
			pStatement = nullptr;
		}
		return pStatement;
	}

	/// @param directory Folder of the edition of YARG
	SongResult readRow(sqlite3_stmt* pStatement, const QString& directory)
	{
		SongResult result;
		result.date = fromTicks(sqlite3_column_int64(pStatement, COLUMN_DATE));
		result.title = toText(pStatement, COLUMN_TITLE);
		result.artist = toText(pStatement, COLUMN_ARTIST);
		result.song = result.artist.isEmpty() ? result.title : result.title+" - "+result.artist;
		result.speed = sqlite3_column_double(pStatement, COLUMN_SPEED);
		result.instrument = sqlite3_column_int(pStatement, COLUMN_INSTRUMENT);
		result.difficulty = sqlite3_column_int(pStatement, COLUMN_DIFFICULTY);
		result.score = sqlite3_column_int(pStatement, COLUMN_SCORE);
		result.stars = sqlite3_column_int(pStatement, COLUMN_STARS);
		result.rightCount = sqlite3_column_int(pStatement, COLUMN_RIGHT);
		result.noteCount = result.rightCount+sqlite3_column_int(pStatement, COLUMN_MISSED);
		result.percent = getPercent(pStatement, COLUMN_RIGHT);
		result.bFullCombo = sqlite3_column_int(pStatement, COLUMN_FULL_COMBO)!=0;
		result.checksum = QByteArray(reinterpret_cast<const char*>(sqlite3_column_blob(pStatement, COLUMN_CHECKSUM)), sqlite3_column_bytes(pStatement, COLUMN_CHECKSUM));
		result.profile = toText(pStatement, COLUMN_PROFILE).toLower();
		result.profileName = toText(pStatement, COLUMN_PROFILE_NAME);
		result.editionDirectory = directory;
		return result;
	}

	/// @return Empty if YARG has not saved it
	QString findReplay(sqlite3_stmt* pStatement, const QString& directory)
	{
		const QString replay = QString::fromUtf8(reinterpret_cast<const char*>(sqlite3_column_text(pStatement, COLUMN_REPLAY)));
		const QString path = directory+"/scores/replays/"+replay+".replay";
		return !replay.isEmpty() && !replay.contains('/') && !replay.contains('\\') && QFileInfo::exists(path) ? path : QString();
	}

	/// All the results of all the editions, the oldest one first. If several persons play together, the first one is after the other ones
	/// @param function Called with each row, in the order of its edition
	std::vector<SongResult> readRows(const QStringList& directories, const std::function<void(sqlite3_stmt*, SongResult&)>& function)
	{
		const QDateTime from(QDate(2000, 1, 1), QTime(0, 0));
		const QDateTime to = QDateTime::currentDateTime().addDays(1);
		std::vector<SongResult> results;
		QSet<QString> editions;
		QSet<QString> known; // Plays of the folders before: an export of this computer can be imported here
		for (const QString& directory : directories)
		{
			for (const QString& edition : SongResult::getEditions(directory))
			{
				QSet<QString> keys;
				const QString path = edition+"/scores/scores.db";
				const QString id = QFileInfo(path).canonicalFilePath();
				if (id.isEmpty() || editions.contains(id))
				{
					continue; // The directory of the user can be the usual one, or one of its editions
				}
				editions.insert(id);
				sqlite3* pDatabase = nullptr;
				if (sqlite3_open_v2(path.toUtf8().constData(), &pDatabase, SQLITE_OPEN_READONLY, nullptr)==SQLITE_OK)
				{
					sqlite3_busy_timeout(pDatabase, BUSY_TIMEOUT);
					sqlite3_stmt* pStatement = prepare(pDatabase, "g.Date, p.Id DESC", from, to);
					while (pStatement && sqlite3_step(pStatement)==SQLITE_ROW)
					{
						SongResult result = readRow(pStatement, edition);
						if (result.isValid() && !known.contains(result.getKey()))
						{
							keys.insert(result.getKey());
							function(pStatement, result);
							results.push_back(result);
						}
					}
					sqlite3_finalize(pStatement);
				}
				sqlite3_close(pDatabase);
				known.unite(keys);
			}
		}
		std::stable_sort(results.begin(), results.end(), [](const SongResult& a, const SongResult& b) {return a.date<b.date;});
		return results;
	}

	/**
	 * Folder of one edition of YARG.
	 * @param key See SongResult::getKey(). Empty for the last result between the two dates
	 */
	SongResult readEdition(const QString& directory, const QDateTime& from, const QDateTime& to, const QString& key=QString())
	{
		SongResult result;
		const QString path = directory+"/scores/scores.db";
		if (!QFileInfo::exists(path))
		{
			return result;
		}

		sqlite3* pDatabase = nullptr;
		if (sqlite3_open_v2(path.toUtf8().constData(), &pDatabase, SQLITE_OPEN_READONLY, nullptr)==SQLITE_OK)
		{
			sqlite3_busy_timeout(pDatabase, BUSY_TIMEOUT);
			sqlite3_stmt* pStatement = prepare(pDatabase, "g.Date DESC, p.Id", from, to);
			while (pStatement && !result.isValid() && sqlite3_step(pStatement)==SQLITE_ROW)
			{
				const SongResult& row = readRow(pStatement, directory);
				if (row.isValid() && (key.isEmpty() || row.getKey()==key))
				{
					result = row;
					result.replayPath = findReplay(pStatement, directory);
					readAttempts(pDatabase, sqlite3_column_int64(pStatement, COLUMN_GAME), sqlite3_column_int64(pStatement, COLUMN_PLAYER), result);
				}
			}
			sqlite3_finalize(pStatement);
		}
		sqlite3_close(pDatabase);
		result.extraHitCount = result.replayPath.isEmpty() ? -1 : readExtraHits(result.replayPath, result);
		return result;
	}
}

QDateTime SongResult::fromTicks(qint64 ticks)
{
	const QDateTime date = getOrigin().addMSecs(ticks/TICKS);
	return QDateTime(date.date(), date.time());
}

QStringList SongResult::getEditions(const QString& directory)
{
	QStringList directories;
	if (!directory.isEmpty())
	{
		directories << directory;
		for (const QFileInfo& subDirectory : QDir(directory).entryInfoList(QDir::Dirs|QDir::NoDotAndDotDot))
		{
			directories << subDirectory.filePath();
		}
	}
	return directories;
}

std::vector<SongResult> SongResult::readAll(const QStringList& directories)
{
	return readRows(directories, [](sqlite3_stmt* pStatement, SongResult& rResult) {rResult.replayPath = findReplay(pStatement, rResult.editionDirectory);});
}

QByteArray SongResult::exportScores(const QString& editionDirectory, const std::vector<SongResult>& plays, const std::function<bool(const SongResult&)>& isExported)
{
	QByteArray content;
	sqlite3* pSource = nullptr;
	sqlite3* pCopy = nullptr;
	if (sqlite3_open_v2((editionDirectory+"/scores/scores.db").toUtf8().constData(), &pSource, SQLITE_OPEN_READONLY, nullptr)==SQLITE_OK && sqlite3_open(":memory:", &pCopy)==SQLITE_OK)
	{
		sqlite3_busy_timeout(pSource, BUSY_TIMEOUT);
		sqlite3_backup* pBackup = sqlite3_backup_init(pCopy, "main", pSource, "main");
		bool bOk = pBackup && sqlite3_backup_step(pBackup, -1)==SQLITE_DONE;
		bOk = pBackup && sqlite3_backup_finish(pBackup)==SQLITE_OK && bOk;

		// The games of these plays, then all the games of the same songs: the previous attempts
		sqlite3_stmt* pStatement = nullptr;
		bOk = bOk && sqlite3_exec(pCopy, "CREATE TEMP TABLE KeptPlays (Id integer)", nullptr, nullptr, nullptr)==SQLITE_OK
			&& sqlite3_prepare_v2(pCopy, "INSERT INTO KeptPlays SELECT Id FROM GameRecords WHERE Date BETWEEN ? AND ?", -1, &pStatement, nullptr)==SQLITE_OK;
		for (const SongResult& play : plays)
		{
			if (bOk && play.editionDirectory==editionDirectory)
			{
				sqlite3_bind_int64(pStatement, 1, toTicks(play.date));
				sqlite3_bind_int64(pStatement, 2, toTicks(play.date.addMSecs(1)));
				bOk = sqlite3_step(pStatement)==SQLITE_DONE;
				sqlite3_reset(pStatement);
			}
		}
		sqlite3_finalize(pStatement);
		bOk = bOk && sqlite3_exec(pCopy,
			"CREATE TEMP TABLE KeptGames AS SELECT g.Id FROM GameRecords g WHERE EXISTS"
			" (SELECT 1 FROM GameRecords k WHERE k.Id IN (SELECT Id FROM KeptPlays) AND k.SongName IS g.SongName AND k.SongArtist IS g.SongArtist);"
			"DELETE FROM PlayerScores WHERE GameRecordId NOT IN (SELECT Id FROM KeptGames);"
			"DELETE FROM GameRecords WHERE Id NOT IN (SELECT Id FROM KeptGames);"
			"DROP TABLE KeptPlays; DROP TABLE KeptGames;", nullptr, nullptr, nullptr)==SQLITE_OK;
		if (bOk && isExported)
		{
			// The other players: their scores, on any instrument, and their names
			QStringList ids;
			sqlite3_stmt* pRows = prepare(pCopy, "g.Date", QDateTime(QDate(2000, 1, 1), QTime(0, 0)), QDateTime::currentDateTime().addYears(1));
			while (pRows && sqlite3_step(pRows)==SQLITE_ROW)
			{
				if (isExported(readRow(pRows, editionDirectory)))
				{
					ids << QString::number(sqlite3_column_int64(pRows, COLUMN_PLAYER));
				}
			}
			sqlite3_finalize(pRows);
			bOk = sqlite3_exec(pCopy, QString("DELETE FROM PlayerScores WHERE Id NOT IN (%1); DELETE FROM GameRecords WHERE Id NOT IN (SELECT GameRecordId FROM PlayerScores);").arg(ids.join(",")).toUtf8().constData(),
				nullptr, nullptr, nullptr)==SQLITE_OK;
			sqlite3_stmt* pPlayers = nullptr;
			if (bOk && sqlite3_prepare_v2(pCopy, "SELECT Id, Name FROM Players LIMIT 1", -1, &pPlayers, nullptr)==SQLITE_OK) // Not in the first versions of YARG
			{
				sqlite3_finalize(pPlayers);
				bOk = sqlite3_exec(pCopy, "DELETE FROM Players WHERE Id NOT IN (SELECT PlayerId FROM PlayerScores WHERE PlayerId IS NOT NULL)", nullptr, nullptr, nullptr)==SQLITE_OK;
			}
		}
		bOk = bOk && sqlite3_exec(pCopy, "VACUUM", nullptr, nullptr, nullptr)==SQLITE_OK;
		if (bOk)
		{
			sqlite3_int64 size = 0;
			unsigned char* pData = sqlite3_serialize(pCopy, "main", &size, 0);
			content = QByteArray(reinterpret_cast<const char*>(pData), pData ? qsizetype(size) : 0);
			sqlite3_free(pData);
		}
	}
	sqlite3_close(pCopy);
	sqlite3_close(pSource);
	return content;
}

QString SongResult::getKey() const
{
	return QString("%1 %2 %3 %4").arg(date.toString("yyyyMMddHHmmsszzz")).arg(instrument).arg(difficulty).arg(score);
}

/// The files of the replays are only searched for this one
SongResult SongResult::readPlay(const QStringList& directories, int index)
{
	const std::vector<SongResult>& results = readRows(directories, [](sqlite3_stmt*, SongResult&) {});
	if (index<0 || index>=int(results.size()))
	{
		return SongResult();
	}
	const SongResult& result = results[results.size()-1-size_t(index)];
	return readEdition(result.editionDirectory, result.date, result.date.addMSecs(1), result.getKey());
}

SongResult SongResult::readPlay(const QStringList& directories, const QString& key, int& rIndex)
{
	const std::vector<SongResult>& results = readRows(directories, [](sqlite3_stmt*, SongResult&) {});
	const auto it = std::find_if(results.rbegin(), results.rend(), [&key](const SongResult& result) {return result.getKey()==key;});
	if (it==results.rend())
	{
		return SongResult();
	}
	rIndex = int(it-results.rbegin());
	return readEdition(it->editionDirectory, it->date, it->date.addMSecs(1), key);
}

SongResult SongResult::read(const QString& directory, const QDateTime& from, const QDateTime& to)
{
	SongResult result;
	for (const QString& path : getEditions(directory))
	{
		const SongResult& edition = readEdition(path, from, to);
		if (edition.isValid() && (!result.isValid() || edition.date>result.date))
		{
			result = edition;
		}
	}
	return result;
}

QString SongResult::getPercentText() const
{
	const double EPSILON = 0.001; // YARG saves it with a low precision
	return tr("%1 %").arg(QLocale().toString(std::floor(10*percent+EPSILON)/10, 'g', 4));
}

QString SongResult::getText() const
{
	QStringList texts;
	texts << getPercentText() << tr("%1 of %2 notes").arg(rightCount).arg(noteCount);
	if (extraHitCount>=0)
	{
		texts << (extraHitCount==1 ? tr("1 extra hit") : tr("%1 extra hits").arg(extraHitCount));
	}
	if (bFullCombo)
	{
		texts << tr("full combo");
	}
	if (stars>0)
	{
		texts << (stars==1 ? tr("1 star") : stars<GOLD_STARS ? tr("%1 stars").arg(stars) : tr("gold stars"));
	}
	const QString mode = getModeText();
	if (!mode.isEmpty())
	{
		texts << mode;
	}
	return texts.join(", ");
}

QString SongResult::getModeText() const
{
	QStringList texts(QString(::getInstrument(instrument)+" "+::getDifficulty(difficulty)).trimmed());
	texts.removeAll(QString());
	if (std::abs(speed-1)>0.001)
	{
		texts << tr("speed %1 %").arg(qRound(100*speed));
	}
	return texts.join(", ");
}

QJsonObject SongResult::toJson() const
{
	QJsonObject object{{"song", song}, {"percent", std::round(100*percent)/100}, {"right_notes", rightCount}, {"notes", noteCount}, {"score", score}, {"stars", qMin(stars, GOLD_STARS)},
		{"instrument", ::getInstrument(instrument)}, {"difficulty", ::getDifficulty(difficulty)}, {"full_combo", bFullCombo}, {"speed", std::round(100*speed)/100}};
	if (extraHitCount>=0)
	{
		object["extra_hits"] = extraHitCount;
	}
	return object;
}

QString SongResult::toString() const
{
	QJsonObject object{{"song", song}, {"percent", std::round(1000*percent)/1000}, {"right", rightCount}, {"notes", noteCount}, {"extra", extraHitCount}, {"score", score}, {"stars", stars},
		{"instrument", instrument}, {"difficulty", difficulty}, {"fc", bFullCombo}, {"speed", speed}};
	return QString::fromUtf8(QJsonDocument(object).toJson(QJsonDocument::Compact));
}

bool SongResult::parse(const QString& text, SongResult& rResult)
{
	const QJsonObject object = QJsonDocument::fromJson(text.toUtf8()).object();
	SongResult result;
	result.song = object["song"].toString();
	result.percent = object["percent"].toDouble();
	result.rightCount = object["right"].toInt();
	result.noteCount = object["notes"].toInt();
	result.extraHitCount = object["extra"].toInt(-1);
	result.score = object["score"].toInt();
	result.stars = object["stars"].toInt();
	result.instrument = object["instrument"].toInt(-1);
	result.difficulty = object["difficulty"].toInt(-1);
	result.speed = object["speed"].toDouble(1);
	result.bFullCombo = object["fc"].toBool();
	if (!result.isValid())
	{
		return false;
	}
	rResult = result;
	return true;
}
