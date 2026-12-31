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
#include "Sqlite.h"

#include <QtCore/QDir>
#include <QtCore/QFile>
#include <QtCore/QFileInfo>
#include <QtCore/QLocale>
#include <QtCore/QSaveFile>
#include <QtCore/QStandardPaths>
#include <QtCore/QTemporaryDir>

#include <algorithm>
#include <cmath>
#include <iterator>
#include <set>

using namespace Sqlite;

namespace
{
	const int VERSION(3);			// PRAGMA user_version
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

	/// Added by the version 3: attempts of another computer, speed of each technique, objectives
	const char* const VERSION_3(
		"ALTER TABLE attempts ADD COLUMN ignored INTEGER NOT NULL DEFAULT 0;"
		"ALTER TABLE attempts ADD COLUMN speeds INTEGER NOT NULL DEFAULT 0;"	// 1 when the table of the speeds has the ones of this attempt
		"CREATE TABLE speeds (attempt INTEGER NOT NULL REFERENCES attempts(id) ON DELETE CASCADE, technique TEXT NOT NULL, speed INTEGER NOT NULL,"
		" notes INTEGER NOT NULL, missed INTEGER NOT NULL);"
		"CREATE INDEX speeds_attempt ON speeds(attempt);"
		"CREATE TABLE objectives (id INTEGER PRIMARY KEY, kind TEXT NOT NULL, name TEXT NOT NULL, data TEXT NOT NULL, created TEXT NOT NULL, reached TEXT NOT NULL);");

	const char* const BACKUP_PREFIX("statistics-");
	const char* const BACKUP_SUFFIX(".db");
	const char* const BACKUP_DATE("yyyyMMdd-HHmmss");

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
	_objectives.clear();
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
	if (version>=0 && version<VERSION) // New file, or the one of a previous version
	{
		if (version>0)
		{
			backup(true); // A previous version of eProDrums can't read the file after this
		}
		Transaction transaction(_pDatabase);
		if (!transaction.isStarted() || (version==0 && !execute(_pDatabase, TABLES)) || (version<=1 && !execute(_pDatabase, MARKS_TABLE)) || !execute(_pDatabase, VERSION_3)
				|| !execute(_pDatabase, "PRAGMA user_version=3") || !transaction.commit())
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
	_path = path;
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
	// The last copy which can be read takes its place
	for (const Backup& copy : getBackups())
	{
		QString copyError;
		if (QFile::copy(copy.path, path) && openFile(path, copyError) && copyError.isEmpty())
		{
			return tr("The statistics were damaged. The file is now %1, and your copy of %2 has taken its place.").arg(damagedPath, QLocale().toString(copy.date, QLocale::ShortFormat));
		}
		close();
		QFile::remove(path);
	}
	QString newError;
	openFile(path, newError);
	return tr("The statistics were damaged. The file is now %1, and new statistics are started.").arg(damagedPath)+(newError.isEmpty() ? QString() : " "+newError);
}

void Statistics::readAttempts()
{
	_attempts.clear();
	Statement statement(_pDatabase, "SELECT a.id, e.key, e.name, a.date, a.first_measure, a.last_measure, a.duration, a.kit, a.slot, a.goal_right, a.goal_tempo, a.goal_passes,"
			" a.notes, a.right_notes, a.extra_hits, a.tempo, a.passes, a.ignored FROM attempts a JOIN exercises e ON e.id=a.exercise ORDER BY a.date, a.id");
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
		attempt.bIgnored = statement.toInt(17)!=0;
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

	_objectives.clear();
	Statement objectives(_pDatabase, "SELECT id, kind, name, data, created, reached FROM objectives ORDER BY id");
	while (objectives.next())
	{
		ObjectiveRow row;
		row.id = objectives.toInt64(0);
		row.kind = objectives.toText(1);
		row.name = objectives.toText(2);
		row.data = objectives.toText(3);
		row.created = QDateTime::fromString(objectives.toText(4), Qt::ISODate).toLocalTime();
		row.reached = QDate::fromString(objectives.toText(5), Qt::ISODate);
		_objectives.push_back(row);
	}
}

bool Statistics::isCounted(const Attempt& attempt) const
{
	return !attempt.bIgnored && attempt.id>getMark(attempt.exercise).lastIgnored;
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

bool Statistics::insertSpeeds(qint64 attempt, const std::vector<Speed>& speeds)
{
	Statement statement(_pDatabase, "INSERT INTO speeds (attempt, technique, speed, notes, missed) VALUES (?, ?, ?, ?, ?)");
	for (const Speed& speed : speeds)
	{
		statement << attempt << speed.technique << speed.speed << speed.count << speed.missed;
		if (!statement.execute())
		{
			return false;
		}
	}
	return true;
}

bool Statistics::insert(Attempt& rAttempt, const std::vector<Note>& notes, const std::vector<Speed>& speeds, bool bSpeeds)
{
	const bool bNew = rAttempt.id<=0;
	bool bDone = (Statement(_pDatabase, "INSERT INTO exercises (key, name) VALUES (?, ?) ON CONFLICT(key) DO UPDATE SET name=excluded.name")
			<< rAttempt.exercise << rAttempt.name).execute();
	if (bDone && !bNew)
	{
		bDone = (Statement(_pDatabase, "DELETE FROM notes WHERE attempt=?") << rAttempt.id).execute() && (Statement(_pDatabase, "DELETE FROM speeds WHERE attempt=?") << rAttempt.id).execute();
	}
	const ExerciseReport::Played& played = rAttempt.played;
	if (bDone)
	{
		Statement statement(_pDatabase, "INSERT OR REPLACE INTO attempts (id, exercise, date, tempo, passes, first_measure, last_measure, duration, notes, right_notes, extra_hits,"
				" goal_right, goal_tempo, goal_passes, kit, slot, ignored, speeds) VALUES (?, (SELECT id FROM exercises WHERE key=?), ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?)");
		bNew ? statement << nullptr : statement << rAttempt.id;
		statement << rAttempt.exercise << rAttempt.date.toUTC().toString(DATE_FORMAT) << played.tempo << played.passCount << rAttempt.firstMeasure << rAttempt.lastMeasure << rAttempt.duration
				<< played.count << played.right << played.extraCount << rAttempt.goal.right << rAttempt.goal.tempo << rAttempt.goal.passCount << rAttempt.kit << rAttempt.slot
				<< int(rAttempt.bIgnored) << int(bSpeeds);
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
	bDone = bDone && insertSpeeds(id, speeds);
	if (bDone)
	{
		rAttempt.id = id;
	}
	return bDone;
}

QString Statistics::write(Attempt& rAttempt, const std::vector<Note>& notes, const std::vector<Speed>& speeds)
{
	if (!_pDatabase)
	{
		return getError();
	}
	Transaction transaction(_pDatabase);
	Attempt attempt = rAttempt;
	if (!transaction.isStarted() || !insert(attempt, notes, speeds, true) || !transaction.commit())
	{
		return getError(); // The transaction is cancelled after
	}

	rAttempt = attempt;
	const qint64 id = attempt.id;
	const auto it = std::find_if(_attempts.begin(), _attempts.end(), [id](const Attempt& other) {return other.id==id;});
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

std::vector<Statistics::Note> Statistics::getNotes(qint64 attempt) const
{
	std::vector<Note> notes;
	if (!_pDatabase)
	{
		return notes;
	}
	Statement statement(_pDatabase, "SELECT pass, bar, beat, pad, hihat, status, difference, velocity, played_pad, played_hihat FROM notes WHERE attempt=? ORDER BY rowid");
	statement << attempt;
	while (statement.next())
	{
		const bool bPlayed = !statement.isNull(6);
		notes.push_back(Note{statement.toInt(0), statement.toInt(1), statement.toDouble(2), statement.toText(3), statement.toText(4), statement.toText(5), bPlayed,
			statement.toDouble(6), statement.toInt(7), statement.toText(8), statement.toText(9)});
	}
	return notes;
}

std::vector<Statistics::AttemptSpeed> Statistics::getSpeeds() const
{
	std::vector<AttemptSpeed> speeds;
	if (!_pDatabase)
	{
		return speeds;
	}
	Statement statement(_pDatabase, "SELECT attempt, technique, speed, notes, missed FROM speeds ORDER BY attempt");
	while (statement.next())
	{
		speeds.push_back(AttemptSpeed{statement.toInt64(0), Speed{statement.toText(1), statement.toInt(2), statement.toInt(3), statement.toInt(4)}});
	}
	return speeds;
}

std::vector<qint64> Statistics::getAttemptsWithoutSpeeds() const
{
	std::vector<qint64> attempts;
	if (!_pDatabase)
	{
		return attempts;
	}
	Statement statement(_pDatabase, "SELECT id FROM attempts WHERE speeds=0 ORDER BY id");
	while (statement.next())
	{
		attempts.push_back(statement.toInt64(0));
	}
	return attempts;
}

QString Statistics::setSpeeds(const std::map<qint64, std::vector<Speed>>& speeds)
{
	if (!_pDatabase)
	{
		return getError();
	}
	if (speeds.empty())
	{
		return QString();
	}

	// All at once: the first start after an update has all the attempts to write
	Transaction transaction(_pDatabase);
	bool bDone = transaction.isStarted();
	for (auto it=speeds.begin(); bDone && it!=speeds.end(); ++it)
	{
		bDone = (Statement(_pDatabase, "DELETE FROM speeds WHERE attempt=?") << it->first).execute() && insertSpeeds(it->first, it->second)
			&& (Statement(_pDatabase, "UPDATE attempts SET speeds=1 WHERE id=?") << it->first).execute();
	}
	return bDone && transaction.commit() ? QString() : getError();
}

QString Statistics::writeObjective(ObjectiveRow& rRow)
{
	if (!_pDatabase)
	{
		return getError();
	}
	Statement statement(_pDatabase, "INSERT OR REPLACE INTO objectives (id, kind, name, data, created, reached) VALUES (?, ?, ?, ?, ?, ?)");
	rRow.id>0 ? statement << rRow.id : statement << nullptr;
	statement << rRow.kind << rRow.name << rRow.data << rRow.created.toUTC().toString(DATE_FORMAT) << (rRow.reached.isValid() ? rRow.reached.toString(Qt::ISODate) : QString(""));
	if (!statement.execute())
	{
		return getError();
	}
	const qint64 id = rRow.id>0 ? rRow.id : sqlite3_last_insert_rowid(_pDatabase);
	rRow.id = id;
	const auto it = std::find_if(_objectives.begin(), _objectives.end(), [id](const ObjectiveRow& row) {return row.id==id;});
	if (it==_objectives.end())
	{
		_objectives.push_back(rRow);
	}
	else
	{
		*it = rRow;
	}
	return QString();
}

QString Statistics::removeObjective(qint64 id)
{
	if (!_pDatabase)
	{
		return getError();
	}
	if (!(Statement(_pDatabase, "DELETE FROM objectives WHERE id=?") << id).execute())
	{
		return getError();
	}
	_objectives.erase(std::remove_if(_objectives.begin(), _objectives.end(), [id](const ObjectiveRow& row) {return row.id==id;}), _objectives.end());
	return QString();
}

QString Statistics::getBackupDirectory() const
{
	return _path.isEmpty() ? QString() : QFileInfo(_path).dir().filePath("backups");
}

std::vector<Statistics::Backup> Statistics::getBackups() const
{
	std::vector<Backup> backups;
	const QString directory = getBackupDirectory();
	if (directory.isEmpty())
	{
		return backups;
	}
	for (const QFileInfo& file : QDir(directory).entryInfoList(QStringList() << QString(BACKUP_PREFIX)+"*"+BACKUP_SUFFIX, QDir::Files))
	{
		const QString name = file.completeBaseName().mid(int(qstrlen(BACKUP_PREFIX)));
		const QDateTime date = QDateTime::fromString(name, BACKUP_DATE);
		if (date.isValid())
		{
			backups.push_back(Backup{file.absoluteFilePath(), date, file.size()});
		}
	}
	std::sort(backups.begin(), backups.end(), [](const Backup& a, const Backup& b) {return a.date>b.date;});
	return backups;
}

QByteArray Statistics::serialize() const
{
	sqlite3_int64 size = 0;
	unsigned char* pData = _pDatabase ? sqlite3_serialize(_pDatabase, "main", &size, 0) : nullptr;
	const QByteArray data(reinterpret_cast<const char*>(pData), pData ? qsizetype(size) : 0);
	sqlite3_free(pData);
	return data;
}

QString Statistics::backup(bool bAlways, const QDateTime& now, QString* pPath)
{
	if (pPath)
	{
		pPath->clear();
	}
	if (!_pDatabase || _path.isEmpty())
	{
		return getError();
	}
	{
		Statement rows(_pDatabase, "SELECT COUNT(*) FROM attempts");
		if ((!rows.next() || rows.toInt(0)==0) && _marks.empty() && _objectives.empty())
		{
			return QString(); // Nothing to lose
		}
	}
	const std::vector<Backup>& backups = getBackups();
	const QByteArray& content = serialize();
	if (content.isEmpty())
	{
		return tr("The statistics can't be copied: %1").arg(getError());
	}
	if (!backups.empty())
	{
		if (!bAlways && backups.front().date.date()>=now.date())
		{
			return QString();
		}
		QFile last(backups.front().path);
		if (last.size()==content.size() && last.open(QIODevice::ReadOnly) && last.readAll()==content)
		{
			return QString(); // Nothing was played since
		}
	}

	const QDir directory(getBackupDirectory());
	QDir().mkpath(directory.path());
	QDateTime date = now;
	const auto getPath = [&]() {return directory.filePath(BACKUP_PREFIX+date.toString(BACKUP_DATE)+BACKUP_SUFFIX);};
	while (QFileInfo::exists(getPath()))
	{
		date = date.addSecs(1);
	}
	QSaveFile file(getPath());
	if (!file.open(QIODevice::WriteOnly) || file.write(content)!=content.size() || !file.commit())
	{
		return tr("The copy of the statistics can't be written in %1: %2").arg(getPath(), file.errorString());
	}
	if (pPath)
	{
		*pPath = getPath();
	}

	// The most recent ones are kept, then the oldest one of each month
	const std::vector<Backup>& all = getBackups();
	std::set<int> months;
	for (size_t i=size_t(KEPT_BACKUPS); i<all.size(); ++i)
	{
		const int month = all[i].date.date().year()*12+all[i].date.date().month();
		const bool bOldestOfMonth = i+1==all.size() || all[i+1].date.date().year()*12+all[i+1].date.date().month()!=month;
		if (bOldestOfMonth && int(months.size())<KEPT_MONTHS)
		{
			months.insert(month);
		}
		else
		{
			QFile::remove(all[i].path);
		}
	}
	return QString();
}

QString Statistics::restore(const QString& backupPath)
{
	if (_path.isEmpty())
	{
		return getError();
	}

	// The copy is checked before anything is replaced. It can come from a previous version: it is opened in another file
	const QString path = _path;
	const QString checkedPath = path+".restore";
	QFile::remove(checkedPath);
	if (!QFile::copy(backupPath, checkedPath))
	{
		return tr("%1 can't be read.").arg(backupPath);
	}
	QString error;
	{
		Statistics checked;
		if (!checked.openFile(checkedPath, error))
		{
			error = error.isEmpty() ? tr("the file is damaged") : error;
		}
	}
	const bool bOpen = _pDatabase!=nullptr;
	if (error.isEmpty() && bOpen)
	{
		error = backup(true);
	}
	if (!error.isEmpty())
	{
		QFile::remove(checkedPath);
		return tr("%1 can't be used: %2").arg(backupPath, error);
	}

	// The current file is only moved: it comes back if the copy can't take its place
	close();
	QFile::remove(path+"-journal");
	const QString replacedPath = path+".replaced";
	QFile::remove(replacedPath);
	const bool bCurrent = QFileInfo::exists(path);
	if ((bCurrent && !QFile::rename(path, replacedPath)) || !QFile::rename(checkedPath, path))
	{
		if (bCurrent && !QFileInfo::exists(path))
		{
			QFile::rename(replacedPath, path);
		}
		QFile::remove(checkedPath);
		QString openError;
		openFile(path, openError);
		return tr("The file %1 can't be replaced.").arg(path);
	}
	if (bOpen)
	{
		QFile::remove(replacedPath);
	}
	else if (bCurrent)
	{
		// Statistics which could not be read, from a newer version for example: no copy was made, the file is kept
		QFile::rename(replacedPath, path+QDateTime::currentDateTime().toString("'.unreadable-'yyyyMMdd-HHmmss"));
	}
	QString openError;
	openFile(path, openError);
	return openError.isEmpty() ? QString() : tr("The statistics can't be read in %1: %2").arg(path, openError);
}

QString Statistics::import(const QString& path, Import& rImport, bool bWrite)
{
	rImport = Import();
	if (!_pDatabase)
	{
		return getError();
	}
	if (QFileInfo(path).canonicalFilePath()==QFileInfo(_path).canonicalFilePath())
	{
		return tr("These are the statistics of this computer.");
	}

	// The file of the other computer is never modified: it can come from a previous version
	QTemporaryDir directory;
	const QString copyPath = directory.filePath("statistics.db");
	Statistics source;
	QString error;
	if (!directory.isValid() || !QFile::copy(path, copyPath) || !source.openFile(copyPath, error) || !error.isEmpty() || !source.isOpen())
	{
		return tr("%1 is not a file of statistics of eProDrums%2").arg(path, error.isEmpty() ? QString(".") : ": "+error);
	}

	const auto getKey = [](const Attempt& attempt)
	{
		return QString("%1|%2|%3|%4").arg(attempt.exercise, attempt.date.toUTC().toString(DATE_FORMAT)).arg(attempt.firstMeasure).arg(attempt.lastMeasure);
	};
	std::set<QString> known;
	std::map<qint64, QDateTime> dates; // By id: when a "Reset the Result" was done just after this attempt
	for (const Attempt& attempt : _attempts)
	{
		known.insert(getKey(attempt));
		dates[attempt.id] = attempt.date;
	}

	// An attempt of another computer has a new id with an old date: the last thing played until each id
	QDateTime latest;
	for (auto& rDate : dates)
	{
		latest = latest.isValid() ? std::max(latest, rDate.second) : rDate.second;
		rDate.second = latest;
	}
	const auto getResetDate = [&](const QString& exercise)
	{
		const auto it = dates.upper_bound(getMark(exercise).lastIgnored);
		return it==dates.begin() ? QDateTime() : std::prev(it)->second;
	};
	std::map<qint64, std::vector<Speed>> speeds;
	for (const AttemptSpeed& speed : source.getSpeeds())
	{
		speeds[speed.attempt].push_back(speed.speed);
	}
	const std::vector<qint64>& withoutSpeeds = source.getAttemptsWithoutSpeeds();

	if (bWrite)
	{
		const QString& backupError = backup(true);
		if (!backupError.isEmpty())
		{
			return backupError;
		}
	}
	Transaction transaction(_pDatabase);
	bool bDone = transaction.isStarted();
	std::set<QString> exercises;
	for (const Attempt& attempt : source.getAttempts())
	{
		if (!known.insert(getKey(attempt)).second)
		{
			++rImport.knownCount;
			continue;
		}

		// Reset on the other computer, or played before a reset of this one: it stays in the time played, not in the result
		const QDateTime resetDate = getResetDate(attempt.exercise);
		Attempt copy = attempt;
		copy.id = 0;
		copy.bIgnored = !source.isCounted(attempt) || (resetDate.isValid() && attempt.date<=resetDate);
		++rImport.attemptCount;
		rImport.ignoredCount += copy.bIgnored;
		exercises.insert(attempt.exercise);
		const QDate day = attempt.date.date();
		rImport.first = rImport.first.isValid() ? std::min(rImport.first, day) : day;
		rImport.last = rImport.last.isValid() ? std::max(rImport.last, day) : day;
		if (bWrite && bDone)
		{
			const bool bSpeeds = !std::binary_search(withoutSpeeds.begin(), withoutSpeeds.end(), attempt.id);
			bDone = insert(copy, source.getNotes(attempt.id), speeds[attempt.id], bSpeeds);
		}
	}
	rImport.exerciseCount = int(exercises.size());

	// An exercise marked as done on one computer is done
	for (const auto& mark : source._marks)
	{
		const Mark local = getMark(mark.first);
		if (mark.second.bDone && !local.bDone)
		{
			++rImport.doneCount;
			if (bWrite && bDone)
			{
				bDone = (Statement(_pDatabase, "INSERT OR REPLACE INTO marks (exercise, done, last_ignored) VALUES (?, 1, ?)") << mark.first << local.lastIgnored).execute();
			}
		}
	}
	if (!bWrite)
	{
		return QString(); // The transaction is cancelled: nothing was written
	}
	if (!bDone || !transaction.commit())
	{
		return getError();
	}
	readAttempts();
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
			" (SELECT n.pad, n.status, CASE WHEN n.status IN ('right', 'wrong hi-hat state', 'wrong sound', 'too loud', 'not loud enough') THEN n.difference END AS d"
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

namespace
{
	/// The ids are numbers: they can be written in the request
	QByteArray getIdList(const std::vector<qint64>& ids)
	{
		QByteArray list;
		for (const qint64 id : ids)
		{
			list += (list.isEmpty() ? "" : ",")+QByteArray::number(id);
		}
		return list;
	}
}

std::vector<Statistics::BarStats> Statistics::getBars(const std::vector<qint64>& attempts) const
{
	std::vector<BarStats> bars;
	if (!_pDatabase || attempts.empty())
	{
		return bars;
	}
	// A note which was not reached is "pending": it is not an error
	const QByteArray sql = "SELECT bar, COUNT(DISTINCT CASE WHEN status NOT IN ('right', 'pending') THEN attempt END), SUM(status NOT IN ('on a rest', 'pending')), SUM(status NOT IN ('right', 'pending'))"
			" FROM notes WHERE attempt IN ("+getIdList(attempts)+") GROUP BY bar ORDER BY bar";
	Statement statement(_pDatabase, sql.constData());
	while (statement.next())
	{
		bars.push_back(BarStats{statement.toInt(0), statement.toInt(1), statement.toInt(2), statement.toInt(3)});
	}
	return bars;
}

std::vector<Statistics::PadStats> Statistics::getPads(const std::vector<qint64>& attempts) const
{
	std::vector<PadStats> pads;
	if (!_pDatabase || attempts.empty())
	{
		return pads;
	}
	const QByteArray sql = "SELECT pad, COUNT(*), SUM(status='right'), AVG(d), AVG(d*d) FROM"
			" (SELECT pad, status, CASE WHEN status IN ('right', 'wrong hi-hat state', 'wrong sound', 'too loud', 'not loud enough') THEN difference END AS d"
			" FROM notes WHERE status NOT IN ('on a rest', 'pending') AND attempt IN ("+getIdList(attempts)+"))"
			" GROUP BY pad ORDER BY CAST(SUM(status='right') AS REAL)/COUNT(*), pad";
	Statement statement(_pDatabase, sql.constData());
	while (statement.next())
	{
		const double average = statement.toDouble(3);
		pads.push_back(PadStats{statement.toText(0), statement.toInt(1), statement.toInt(2), average, std::sqrt(std::max(0., statement.toDouble(4)-average*average))});
	}
	return pads;
}

QByteArray Statistics::getContent() const
{
	return !_pDatabase || _attempts.empty() ? QByteArray() : serialize();
}
