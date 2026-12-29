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
#include <QtCore/QTimeZone>
#include <QtCore/QtEndian>

#include <algorithm>
#include <cmath>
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
	QDateTime fromTicks(qint64 ticks)
	{
		const QDateTime date = getOrigin().addMSecs(ticks/TICKS);
		return QDateTime(date.date(), date.time());
	}

	/// Each edition of the game has its own folder in the directory, which can also be one of them
	QStringList getEditions(const QString& directory)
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
		const char* const SQL = "SELECT g.Date, p.NotesHit, p.NotesMissed, p.Percent FROM GameRecords g JOIN PlayerScores p ON p.GameRecordId=g.Id"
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
					rResult.attempts.insert(rResult.attempts.begin(), {fromTicks(sqlite3_column_int64(pStatement, 0)), percent});
				}
				if (i>0)
				{
					rResult.previousBest = std::max(rResult.previousBest, percent);
				}
			}
		}
		sqlite3_finalize(pStatement);
	}

	/// Folder of one edition of YARG. @param index 0 for the last result between the two dates, 1 for the one before...
	SongResult readEdition(const QString& directory, const QDateTime& from, const QDateTime& to, int index=0)
	{
		SongResult result;
		const QString path = directory+"/scores/scores.db";
		if (!QFileInfo::exists(path))
		{
			return result;
		}

		sqlite3* pDatabase = nullptr;
		sqlite3_stmt* pStatement = nullptr;
		QString replay;
		if (sqlite3_open_v2(path.toUtf8().constData(), &pDatabase, SQLITE_OPEN_READONLY, nullptr)==SQLITE_OK)
		{
			sqlite3_busy_timeout(pDatabase, BUSY_TIMEOUT);
			const char* const SQL = "SELECT g.Date, g.SongName, g.SongArtist, g.ReplayFileName, g.SongSpeed, p.Instrument, p.Difficulty, p.Score, p.Stars, p.NotesHit, p.NotesMissed, p.Percent, p.IsFc, g.Id, p.Id"
				" FROM GameRecords g JOIN PlayerScores p ON p.GameRecordId=g.Id"
				" WHERE g.Date BETWEEN ? AND ? AND p.Instrument BETWEEN ? AND ? AND IFNULL(p.IsReplay, 0)=0 ORDER BY g.Date DESC, p.Id LIMIT 1 OFFSET ?";
			if (sqlite3_prepare_v2(pDatabase, SQL, -1, &pStatement, nullptr)==SQLITE_OK)
			{
				sqlite3_bind_int64(pStatement, 1, toTicks(from));
				sqlite3_bind_int64(pStatement, 2, toTicks(to));
				sqlite3_bind_int(pStatement, 3, FIRST_DRUMS);
				sqlite3_bind_int(pStatement, 4, FIRST_DRUMS+int(std::size(DRUMS))-1);
				sqlite3_bind_int(pStatement, 5, index);
				if (sqlite3_step(pStatement)==SQLITE_ROW)
				{
					const QString artist = toText(pStatement, 2);
					result.date = fromTicks(sqlite3_column_int64(pStatement, 0));
					result.song = toText(pStatement, 1);
					result.song = artist.isEmpty() ? result.song : result.song+" - "+artist;
					replay = QString::fromUtf8(reinterpret_cast<const char*>(sqlite3_column_text(pStatement, 3)));
					result.speed = sqlite3_column_double(pStatement, 4);
					result.instrument = sqlite3_column_int(pStatement, 5);
					result.difficulty = sqlite3_column_int(pStatement, 6);
					result.score = sqlite3_column_int(pStatement, 7);
					result.stars = sqlite3_column_int(pStatement, 8);
					result.rightCount = sqlite3_column_int(pStatement, 9);
					result.noteCount = result.rightCount+sqlite3_column_int(pStatement, 10);
					result.percent = getPercent(pStatement, 9);
					result.bFullCombo = sqlite3_column_int(pStatement, 12)!=0;
					result.editionDirectory = directory;
					readAttempts(pDatabase, sqlite3_column_int64(pStatement, 13), sqlite3_column_int64(pStatement, 14), result);
				}
			}
		}
		sqlite3_finalize(pStatement);
		sqlite3_close(pDatabase);

		if (result.isValid() && !replay.isEmpty() && !replay.contains('/') && !replay.contains('\\'))
		{
			const QString path = directory+"/scores/replays/"+replay+".replay";
			result.extraHitCount = readExtraHits(path, result);
			result.replayPath = QFileInfo::exists(path) ? path : QString();
		}
		return result;
	}
}

SongResult SongResult::readPlay(const QStringList& directories, int index)
{
	const int MAX_PLAYS = 1000;
	const QDateTime from(QDate(2000, 1, 1), QTime(0, 0));
	const QDateTime to = QDateTime::currentDateTime().addDays(1);
	std::vector<SongResult> results; // The next one of each edition
	std::vector<std::pair<QString, int>> editions;
	for (const QString& directory : directories)
	{
		for (const QString& path : getEditions(directory))
		{
			const SongResult& result = readEdition(path, from, to);
			if (result.isValid())
			{
				results.push_back(result);
				editions.push_back({path, 0});
			}
		}
	}
	for (int i=0; i<=index && i<MAX_PLAYS && !results.empty(); ++i)
	{
		const size_t last = std::max_element(results.begin(), results.end(), [](const SongResult& a, const SongResult& b) {return a.date<b.date;})-results.begin();
		if (i==index)
		{
			return results[last];
		}
		results[last] = readEdition(editions[last].first, from, to, ++editions[last].second);
		if (!results[last].isValid())
		{
			results.erase(results.begin()+last);
			editions.erase(editions.begin()+last);
		}
	}
	return SongResult();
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
