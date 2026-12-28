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

#include "Statistics.h"

#include <QtCore/QDir>
#include <QtCore/QFile>
#include <QtCore/QFileInfo>
#include <QtCore/QStandardPaths>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <sqlite3.h>

namespace
{
	const int VERSION(2);			// PRAGMA user_version
	const int BUSY_TIMEOUT(500);	// ms, eProDrums can be started twice
	const char* const DATE_FORMAT("yyyy-MM-ddTHH:mm:ssZ");

	const char* const TABLES(
		"CREATE TABLE exercises (id INTEGER PRIMARY KEY, key TEXT NOT NULL UNIQUE, name TEXT NOT NULL);"
		"CREATE TABLE attempts (id INTEGER PRIMARY KEY, exercise INTEGER NOT NULL REFERENCES exercises(id), date TEXT NOT NULL,"	// UTC
		" tempo REAL NOT NULL, passes INTEGER NOT NULL, first_measure INTEGER NOT NULL, last_measure INTEGER NOT NULL, duration INTEGER NOT NULL,"
		" notes INTEGER NOT NULL, right_notes INTEGER NOT NULL, extra_hits INTEGER NOT NULL,"
		" goal_right INTEGER NOT NULL, goal_tempo REAL NOT NULL, goal_passes INTEGER NOT NULL, kit TEXT NOT NULL, slot TEXT NOT NULL);"
		"CREATE INDEX attempts_exercise ON attempts(exercise);"
		"CREATE INDEX attempts_date ON attempts(date);"
		"CREATE TABLE notes (attempt INTEGER NOT NULL REFERENCES attempts(id) ON DELETE CASCADE, pass INTEGER NOT NULL, bar INTEGER NOT NULL, beat REAL NOT NULL,"
		" pad TEXT NOT NULL, hihat TEXT NOT NULL, status TEXT NOT NULL, difference REAL, velocity INTEGER, played_pad TEXT, played_hihat TEXT);"
		"CREATE INDEX notes_attempt ON notes(attempt);");

	/// Added by the version 2
	const char* const MARKS_TABLE(
		"CREATE TABLE marks (exercise TEXT PRIMARY KEY, done INTEGER NOT NULL, last_ignored INTEGER NOT NULL);");

	/// Prepared request, the values are bound in the order of the calls
	class Statement
	{
	public:
		Statement(sqlite3* pDatabase, const char* pSql): _pStatement(nullptr), _index(0), _result(sqlite3_prepare_v2(pDatabase, pSql, -1, &_pStatement, nullptr)) {}
		~Statement() {sqlite3_finalize(_pStatement);}

		Statement& operator<<(int value) {return bind(sqlite3_bind_int(_pStatement, ++_index, value));}
		Statement& operator<<(qint64 value) {return bind(sqlite3_bind_int64(_pStatement, ++_index, value));}
		Statement& operator<<(double value) {return bind(sqlite3_bind_double(_pStatement, ++_index, value));}
		Statement& operator<<(const QString& value)
		{
			const QByteArray& data = value.toUtf8();
			return bind(sqlite3_bind_text(_pStatement, ++_index, data.constData(), int(data.size()), SQLITE_TRANSIENT));
		}
		Statement& operator<<(std::nullptr_t) {return bind(sqlite3_bind_null(_pStatement, ++_index));}

		/// @return true if there is a row
		bool next()
		{
			if (_result==SQLITE_OK || _result==SQLITE_ROW)
			{
				_result = sqlite3_step(_pStatement);
			}
			return _result==SQLITE_ROW;
		}

		/// The request changes the database: all its values are used
		bool execute()
		{
			next();
			const bool bDone = _result==SQLITE_DONE;
			sqlite3_reset(_pStatement);
			_index = 0;
			_result = bDone ? SQLITE_OK : _result;
			return bDone;
		}

		int toInt(int column) const {return sqlite3_column_int(_pStatement, column);}
		qint64 toInt64(int column) const {return sqlite3_column_int64(_pStatement, column);}
		double toDouble(int column) const {return sqlite3_column_double(_pStatement, column);}
		QString toText(int column) const
		{
			const char* pText = reinterpret_cast<const char*>(sqlite3_column_text(_pStatement, column));
			return QString::fromUtf8(pText, sqlite3_column_bytes(_pStatement, column));
		}

	private:
		Statement(const Statement&);
		Statement& operator=(const Statement&);

		Statement& bind(int result)
		{
			_result = _result==SQLITE_OK ? result : _result;
			return *this;
		}

	private:
		sqlite3_stmt*	_pStatement;
		int				_index;
		int				_result;
	};

	bool execute(sqlite3* pDatabase, const char* pSql) {return sqlite3_exec(pDatabase, pSql, nullptr, nullptr, nullptr)==SQLITE_OK;}

	/// Nothing is written if commit() is not called
	class Transaction
	{
	public:
		Transaction(sqlite3* pDatabase): _pDatabase(pDatabase), _bStarted(execute(pDatabase, "BEGIN IMMEDIATE")) {}
		~Transaction()
		{
			if (_bStarted)
			{
				execute(_pDatabase, "ROLLBACK");
			}
		}

		bool isStarted() const {return _bStarted;}
		bool commit()
		{
			const bool bDone = execute(_pDatabase, "COMMIT");
			_bStarted = !bDone;
			return bDone;
		}

	private:
		sqlite3*	_pDatabase;
		bool		_bStarted;
	};

	/// Beginning of this local day
	QString toUtc(const QDate& date) {return date.startOfDay().toUTC().toString(DATE_FORMAT);}
}

Statistics::Statistics(): _pDatabase(nullptr)
{
}

Statistics::~Statistics()
{
	close();
}

QString Statistics::getDefaultPath()
{
	return QDir(QStandardPaths::writableLocation(QStandardPaths::AppLocalDataLocation)).filePath("statistics.db");
}

void Statistics::close()
{
	sqlite3_close(_pDatabase);
	_pDatabase = nullptr;
	_attempts.clear();
	_marks.clear();
}

QString Statistics::getError() const
{
	return _pDatabase ? QString::fromUtf8(sqlite3_errmsg(_pDatabase)) : tr("the file is not open");
}

bool Statistics::openFile(const QString& path, QString& rError)
{
	close();
	int version = -1;
	int result = sqlite3_open_v2(path.toUtf8().constData(), &_pDatabase, SQLITE_OPEN_READWRITE | SQLITE_OPEN_CREATE, nullptr);
	if (result==SQLITE_OK)
	{
		sqlite3_busy_timeout(_pDatabase, BUSY_TIMEOUT);
		Statement statement(_pDatabase, "PRAGMA user_version");
		if (statement.next())
		{
			version = statement.toInt(0);
		}
		result = sqlite3_errcode(_pDatabase);
	}
	if (version>=0 && version<=VERSION)
	{
		bool bRight = false;
		{
			Statement statement(_pDatabase, "PRAGMA quick_check(1)");
			bRight = statement.next() && statement.toText(0)=="ok";
			rError = bRight ? QString() : getError();
		} // The file can't be closed before the end of the request
		if (!bRight)
		{
			close();
			return false;
		}
	}
	if (version==0 || version==1) // New file, or the one of a previous version
	{
		Transaction transaction(_pDatabase);
		if (!transaction.isStarted() || (version==0 && !execute(_pDatabase, TABLES)) || !execute(_pDatabase, MARKS_TABLE)
				|| !execute(_pDatabase, "PRAGMA user_version=2") || !transaction.commit())
		{
			rError = getError();
		}
	}
	else if (version>VERSION)
	{
		rError = tr("it comes from a newer version of eProDrums");
	}
	else if (version<0)
	{
		rError = getError();
		close();
		return result!=SQLITE_NOTADB && result!=SQLITE_CORRUPT;
	}
	if (rError.isEmpty())
	{
		execute(_pDatabase, "PRAGMA foreign_keys=ON");
		readAttempts();
	}
	else
	{
		close();
	}
	return true;
}

QString Statistics::open(const QString& path)
{
	QDir().mkpath(QFileInfo(path).path());
	QString error;
	if (openFile(path, error))
	{
		return error.isEmpty() ? QString() : tr("The statistics can't be read in %1: %2").arg(path, error);
	}

	const QString damagedPath = path+QDateTime::currentDateTime().toString("'.damaged-'yyyyMMdd-HHmmss");
	QFile::remove(path+"-journal"); // Of the damaged file: SQLite would use it for the new one
	if (!QFile::rename(path, damagedPath))
	{
		return tr("The statistics can't be read in %1: %2").arg(path, error);
	}
	QString newError;
	openFile(path, newError);
	return tr("The statistics were damaged. The file is now %1, and new statistics are started.").arg(damagedPath)+(newError.isEmpty() ? QString() : " "+newError);
}

void Statistics::readAttempts()
{
	_attempts.clear();
	Statement statement(_pDatabase, "SELECT a.id, e.key, e.name, a.date, a.first_measure, a.last_measure, a.duration, a.kit, a.slot, a.goal_right, a.goal_tempo, a.goal_passes,"
			" a.notes, a.right_notes, a.extra_hits, a.tempo, a.passes FROM attempts a JOIN exercises e ON e.id=a.exercise ORDER BY a.date, a.id");
	while (statement.next())
	{
		Attempt attempt;
		attempt.id = statement.toInt64(0);
		attempt.exercise = statement.toText(1);
		attempt.name = statement.toText(2);
		attempt.date = QDateTime::fromString(statement.toText(3), Qt::ISODate).toLocalTime();
		attempt.firstMeasure = statement.toInt(4);
		attempt.lastMeasure = statement.toInt(5);
		attempt.duration = statement.toInt(6);
		attempt.kit = statement.toText(7);
		attempt.slot = statement.toText(8);
		attempt.goal.right = statement.toInt(9);
		attempt.goal.tempo = statement.toDouble(10);
		attempt.goal.passCount = statement.toInt(11);
		attempt.played.count = statement.toInt(12);
		attempt.played.right = statement.toInt(13);
		attempt.played.extraCount = statement.toInt(14);
		attempt.played.tempo = statement.toDouble(15);
		attempt.played.passCount = statement.toInt(16);
		_attempts.push_back(attempt);
	}

	_marks.clear();
	Statement marks(_pDatabase, "SELECT exercise, done, last_ignored FROM marks");
	while (marks.next())
	{
		Mark& rMark = _marks[marks.toText(0)];
		rMark.bDone = marks.toInt(1)!=0;
		rMark.lastIgnored = marks.toInt64(2);
	}
}

Statistics::Mark Statistics::getMark(const QString& exercise) const
{
	const auto it = _marks.find(exercise);
	return it==_marks.end() ? Mark() : it->second;
}

QString Statistics::setMarks(const Marks& marks)
{
	if (!_pDatabase)
	{
		return getError();
	}
	Transaction transaction(_pDatabase);
	bool bDone = transaction.isStarted();
	for (const auto& mark : marks)
	{
		bDone = bDone && (Statement(_pDatabase, "INSERT OR REPLACE INTO marks (exercise, done, last_ignored) VALUES (?, ?, ?)")
				<< mark.first << int(mark.second.bDone) << mark.second.lastIgnored).execute();
	}
	if (!bDone || !transaction.commit())
	{
		return getError();
	}
	for (const auto& mark : marks) {_marks[mark.first] = mark.second;}
	return QString();
}

qint64 Statistics::getLastId() const
{
	qint64 id = 0;
	for (const Attempt& attempt : _attempts) {id = std::max(id, attempt.id);}
	return id;
}

const Statistics::Attempt* Statistics::find(qint64 id) const
{
	const auto it = std::find_if(_attempts.begin(), _attempts.end(), [id](const Attempt& attempt) {return attempt.id==id;});
	return it==_attempts.end() ? nullptr : &*it;
}

QString Statistics::write(Attempt& rAttempt, const std::vector<Note>& notes)
{
	if (!_pDatabase)
	{
		return getError();
	}
	Transaction transaction(_pDatabase);
	const bool bNew = rAttempt.id<=0;
	bool bDone = transaction.isStarted();
	bDone = bDone && (Statement(_pDatabase, "INSERT INTO exercises (key, name) VALUES (?, ?) ON CONFLICT(key) DO UPDATE SET name=excluded.name")
			<< rAttempt.exercise << rAttempt.name).execute();
	if (bDone && !bNew)
	{
		bDone = (Statement(_pDatabase, "DELETE FROM notes WHERE attempt=?") << rAttempt.id).execute();
	}
	const ExerciseReport::Played& played = rAttempt.played;
	if (bDone)
	{
		Statement statement(_pDatabase, "INSERT OR REPLACE INTO attempts (id, exercise, date, tempo, passes, first_measure, last_measure, duration, notes, right_notes, extra_hits,"
				" goal_right, goal_tempo, goal_passes, kit, slot) VALUES (?, (SELECT id FROM exercises WHERE key=?), ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?)");
		bNew ? statement << nullptr : statement << rAttempt.id;
		statement << rAttempt.exercise << rAttempt.date.toUTC().toString(DATE_FORMAT) << played.tempo << played.passCount << rAttempt.firstMeasure << rAttempt.lastMeasure << rAttempt.duration
				<< played.count << played.right << played.extraCount << rAttempt.goal.right << rAttempt.goal.tempo << rAttempt.goal.passCount << rAttempt.kit << rAttempt.slot;
		bDone = statement.execute();
	}
	const qint64 id = bNew ? sqlite3_last_insert_rowid(_pDatabase) : rAttempt.id;
	if (bDone)
	{
		Statement statement(_pDatabase, "INSERT INTO notes (attempt, pass, bar, beat, pad, hihat, status, difference, velocity, played_pad, played_hihat) VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?)");
		for (const Note& note : notes)
		{
			statement << id << note.pass << note.bar << note.beat << note.pad << note.hiHat << note.status;
			if (note.bPlayed)
			{
				statement << note.difference << note.velocity << note.playedPad << note.playedHiHat;
			}
			else
			{
				statement << nullptr << nullptr << nullptr << nullptr;
			}
			if (!statement.execute())
			{
				bDone = false;
				break;
			}
		}
	}
	if (!bDone || !transaction.commit())
	{
		return getError(); // The transaction is cancelled after
	}

	rAttempt.id = id;
	const auto it = std::find_if(_attempts.begin(), _attempts.end(), [id](const Attempt& attempt) {return attempt.id==id;});
	if (it==_attempts.end())
	{
		_attempts.push_back(rAttempt);
	}
	else
	{
		*it = rAttempt;
	}
	return QString();
}

std::vector<Statistics::Day> Statistics::getDays(const QDate& since) const
{
	std::vector<Day> days;
	for (const Attempt& attempt : _attempts)
	{
		const QDate date = attempt.date.date();
		if (date<since)
		{
			continue;
		}
		const auto it = std::find_if(days.begin(), days.end(), [&date](const Day& day) {return day.date==date;});
		Day& rDay = it==days.end() ? (days.push_back(Day{date, 0, 0}), days.back()) : *it;
		rDay.duration += attempt.duration;
		++rDay.attemptCount;
	}
	std::sort(days.begin(), days.end(), [](const Day& a, const Day& b) {return a.date<b.date;});
	return days;
}

std::vector<Statistics::PadStats> Statistics::getPads(const QDate& since, const QString& exercise) const
{
	std::vector<PadStats> pads;
	if (!_pDatabase)
	{
		return pads;
	}
	// The timing only comes from the hits on the right pad
	Statement statement(_pDatabase, "SELECT pad, COUNT(*), SUM(status='right'), AVG(d), AVG(d*d) FROM"
			" (SELECT n.pad, n.status, CASE WHEN n.status IN ('right', 'wrong hi-hat state', 'too loud', 'not loud enough') THEN n.difference END AS d"
			" FROM notes n JOIN attempts a ON a.id=n.attempt JOIN exercises e ON e.id=a.exercise WHERE n.status<>'on a rest' AND a.date>=? AND (?='' OR e.key=?))"
			" GROUP BY pad ORDER BY CAST(SUM(status='right') AS REAL)/COUNT(*), pad");
	statement << toUtc(since) << exercise << exercise;
	while (statement.next())
	{
		const double average = statement.toDouble(3);
		pads.push_back(PadStats{statement.toText(0), statement.toInt(1), statement.toInt(2), average, std::sqrt(std::max(0., statement.toDouble(4)-average*average))});
	}
	return pads;
}

QByteArray Statistics::getContent() const
{
	if (!_pDatabase || _attempts.empty())
	{
		return QByteArray();
	}
	sqlite3_int64 size = 0;
	unsigned char* pData = sqlite3_serialize(_pDatabase, "main", &size, 0);
	const QByteArray data(reinterpret_cast<const char*>(pData), pData ? qsizetype(size) : 0);
	sqlite3_free(pData);
	return data;
}
