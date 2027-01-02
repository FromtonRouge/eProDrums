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

#include "SongHistory.h"
#include "ConFile.h"
#include "SngFile.h"
#include "SongInfo.h"
#include "SongPassage.h"
#include "SongReport.h"
#include "Sqlite.h"
#include "YargListener.h"

#include <QtConcurrent/QtConcurrentMap>
#include <QtConcurrent/QtConcurrentRun>
#include <QtCore/QCoreApplication>
#include <QtCore/QDateTime>
#include <QtCore/QDir>
#include <QtCore/QDirIterator>
#include <QtCore/QFileInfo>
#include <QtCore/QHash>
#include <QtCore/QJsonArray>
#include <QtCore/QJsonDocument>
#include <QtCore/QJsonObject>
#include <QtCore/QPointer>
#include <QtCore/QSet>
#include <QtCore/QStandardPaths>
#include <QtCore/QThread>
#include <QtCore/QThreadPool>
#include <QtCore/QUuid>

#include <algorithm>
#include <cmath>
#include <iterator>
#include <map>
#include <set>

using namespace Sqlite;

namespace
{
	const int VERSION(5);			// PRAGMA user_version
	const int BEATS_VERSION(1);		// To change with SongBeats::compute(): the replays and the songs are read again
	const int RULES_VERSION(100*BEATS_VERSION+1);	// To change with the rules of YARG in SongPlay: only the plays which were not counted as YARG are read again
	const int LIBRARY_VERSION(100*BEATS_VERSION+6);	// To change with SongTechniques::compute(): only the songs are read again
	const qint64 FIRST_PLAYER(1);	// See Statistics
	const int BUSY_TIMEOUT(5000);	// ms, the other thread writes for a short time

	/// Each file with songs, or without any: it is only read again when it changes
	const char* const LIBRARY_TABLES(
		"CREATE TABLE library_files (path TEXT PRIMARY KEY, size INTEGER NOT NULL, time INTEGER NOT NULL, version INTEGER NOT NULL);"
		"CREATE TABLE library (path TEXT PRIMARY KEY, file TEXT NOT NULL, id TEXT NOT NULL, title TEXT NOT NULL, artist TEXT NOT NULL, style TEXT NOT NULL, year TEXT NOT NULL, charter TEXT NOT NULL, drums INTEGER NOT NULL, tempo REAL NOT NULL, length REAL NOT NULL, beats TEXT NOT NULL, techniques TEXT NOT NULL, elite INTEGER NOT NULL);"
		"CREATE INDEX library_file ON library (file);");
	/// Added by the version 5: several players. What was practiced before belongs to the first one
	const char* const PLAYER_TABLES(
		"CREATE TABLE player_practices (player INTEGER NOT NULL, family TEXT NOT NULL, content TEXT NOT NULL, PRIMARY KEY (player, family));"
		"INSERT INTO player_practices (player, family, content) SELECT 1, family, content FROM practices;"
		"DROP TABLE practices;"
		"PRAGMA user_version=5;");
	const char* const TABLES(
		"CREATE TABLE plays (key TEXT PRIMARY KEY, version INTEGER NOT NULL, problem TEXT NOT NULL, song_path TEXT NOT NULL, beats TEXT NOT NULL);"
		"CREATE TABLE kits (play TEXT PRIMARY KEY, kit TEXT NOT NULL);"
		"CREATE TABLE setlists (id TEXT PRIMARY KEY, position INTEGER NOT NULL, content TEXT NOT NULL);"
		"CREATE TABLE practices (family TEXT PRIMARY KEY, content TEXT NOT NULL);");

	QString toString(const QJsonObject& object) {return QString::fromUtf8(QJsonDocument(object).toJson(QJsonDocument::Compact));}
	QJsonObject toObject(const QString& text) {return QJsonDocument::fromJson(text.toUtf8()).object();}

	QString toString(const SongBeats& beats)
	{
		QJsonArray rows;
		for (const SongBeats::Row& row : beats.rows)
		{
			QJsonArray missedNotes;
			for (int count : row.missedNotes)
			{
				missedNotes.append(count);
			}
			rows.append(QJsonArray{row.pattern, row.speed, row.count, row.noteCount, row.missedCount, row.squares, missedNotes, row.wrongPadCount, row.offTimeCount, row.changeCount, row.changeMissedCount,
				std::round(10*row.tempo)/10, row.bar});
		}
		QJsonArray confusions;
		for (const SongBeats::Confusion& confusion : beats.confusions)
		{
			confusions.append(QJsonArray{confusion.expected, confusion.played, confusion.count});
		}
		return toString(QJsonObject{{"rows", rows}, {"confusions", confusions}});
	}

	SongBeats toBeats(const QString& text, QHash<QString, QString>& rPatterns)
	{
		SongBeats beats;
		const QJsonObject object = toObject(text);
		for (const QJsonValue& value : object["rows"].toArray())
		{
			const QJsonArray array = value.toArray();
			SongBeats::Row row;
			row.pattern = array.at(0).toString();
			row.pattern = *rPatterns.insert(row.pattern, rPatterns.value(row.pattern, row.pattern)); // The same text is only once in the memory
			row.speed = qBound(0, array.at(1).toInt(), SongBeats::SPEED_COUNT-1);
			row.count = array.at(2).toInt();
			row.noteCount = array.at(3).toInt();
			row.missedCount = array.at(4).toInt();
			row.squares = array.at(5).toInt();
			for (const QJsonValue& count : array.at(6).toArray())
			{
				row.missedNotes.push_back(count.toInt());
			}
			row.wrongPadCount = array.at(7).toInt();
			row.offTimeCount = array.at(8).toInt();
			row.changeCount = array.at(9).toInt();
			row.changeMissedCount = array.at(10).toInt();
			row.tempo = array.at(11).toDouble();
			row.bar = array.at(12).toInt();
			beats.rows.push_back(row);
		}
		for (const QJsonValue& value : object["confusions"].toArray())
		{
			const QJsonArray array = value.toArray();
			beats.confusions.push_back({array.at(0).toInt(), array.at(1).toInt(), array.at(2).toInt()});
		}
		return beats;
	}

	/// Short: a library has thousands of songs
	QString toNotesText(const SongBeats& beats)
	{
		QStringList lines;
		for (const SongBeats::Row& row : beats.rows)
		{
			lines << QString("%1;%2;%3;%4;%5;%6").arg(row.pattern).arg(row.speed).arg(row.count).arg(row.noteCount).arg(qRound(row.tempo)).arg(row.bar);
		}
		return lines.join('\n');
	}

	SongBeats toNotes(const QString& text, QHash<QString, QString>& rPatterns)
	{
		SongBeats beats;
		for (const QString& line : text.split('\n', Qt::SkipEmptyParts))
		{
			const QStringList& values = line.split(';');
			SongBeats::Row row;
			row.pattern = values.value(0);
			row.pattern = *rPatterns.insert(row.pattern, rPatterns.value(row.pattern, row.pattern)); // The same text is only once in the memory
			row.speed = qBound(0, values.value(1).toInt(), SongBeats::SPEED_COUNT-1);
			row.count = values.value(2).toInt();
			row.noteCount = values.value(3).toInt();
			row.tempo = values.value(4).toDouble();
			row.bar = values.value(5).toInt();
			beats.rows.push_back(row);
		}
		return beats;
	}

	/// @return false if the file is not there now, or used by another program: what it contains is not known
	bool canRead(const QString& path)
	{
		QFile file(path);
		return file.open(QIODevice::ReadOnly);
	}

	/// @param path Folder of the song, or file in a package
	bool canReadSong(const QString& path)
	{
		QString name;
		const QString package = ConFile::split(path, name);
		return canRead(package.isEmpty() ? SongChart::findNotes(path) : package);
	}

	/**
	 * All the songs of the folders of YARG, played or not. Each one is read once: its notes are needed to compare it with the other ones.
	 */
	class Library
	{
	public:
		Library(sqlite3* pDatabase, const SongHistory::Progress& progress):
			_pDatabase(pDatabase), _progress(progress)
		{
			Statement files(_pDatabase, "SELECT path, size, time FROM library_files WHERE version=?");
			files << LIBRARY_VERSION;
			while (files.next())
			{
				File& rFile = _files[files.toText(0)];
				rFile.size = files.toInt64(1);
				rFile.time = files.toInt64(2);
			}
			QHash<QString, QString> patterns;
			Statement songs(_pDatabase, "SELECT file, path, id, title, artist, style, year, charter, drums, tempo, length, beats, techniques, elite FROM library ORDER BY path");
			while (songs.next())
			{
				const auto it = _files.find(songs.toText(0));
				if (it==_files.end())
				{
					continue;
				}
				SongHistory::Song song;
				song.path = songs.toText(1);
				song.id = songs.toText(2);
				song.checksum = QByteArray::fromHex(song.id.toLatin1());
				song.title = songs.toText(3);
				song.artist = songs.toText(4);
				song.style = songs.toText(5);
				song.year = songs.toText(6);
				song.charter = songs.toText(7);
				song.drums = songs.toInt(8);
				song.tempo = songs.toDouble(9);
				song.length = songs.toDouble(10);
				song.beats = toNotes(songs.toText(11), patterns);
				song.techniques = SongTechniques::fromString(songs.toText(12));
				song.eliteNotes = songs.toInt(13);
				it->second.songs.push_back(song);
			}
		}

		/**
		 * Finds the songs which are new, moved or changed.
		 * @param bAll All the folders of YARG are known now
		 * @return false if it was stopped
		 */
		bool search(const QStringList& directories, bool bAll)
		{
			std::vector<File> news;
			std::set<QString> seen;
			bool bAllFolders = bAll;
			QStringList searched;
			QSet<QString> folders;
			for (const QString& directory : directories)
			{
				if (directory.isEmpty() || folders.contains(directory))
				{
					continue;
				}
				folders.insert(directory);
				int count = 0;
				QDirIterator it(directory, QDir::Dirs|QDir::Files|QDir::NoDotAndDotDot, QDirIterator::Subdirectories);
				addPlace(directory, true, news, seen);
				while (it.hasNext())
				{
					const QString path = it.next();
					addPlace(path, it.fileInfo().isDir(), news, seen);
					const int STEP = 200;
					if (++count%STEP==0 && !go(QCoreApplication::translate("SongHistory", "Looking for your songs...")))
					{
						return false;
					}
				}
				const bool bExists = QDir(directory).exists(); // Until the end
				bAllFolders = bAllFolders && bExists;
				if (bExists)
				{
					searched << QDir::cleanPath(directory)+"/";
				}
			}

			// Several threads: the notes of some thousands of songs. Not too many, the disk can be slow
			const size_t CHUNK = 40;
			QThreadPool pool;
			pool.setMaxThreadCount(std::max(1, std::min(4, QThread::idealThreadCount()/2)));
			for (size_t i=0; i<news.size(); i+=CHUNK)
			{
				if (!go(QCoreApplication::translate("SongHistory", "Reading your songs: %1 of %2").arg(i).arg(news.size())))
				{
					return false;
				}
				const auto end = news.begin()+std::ptrdiff_t(std::min(news.size(), i+CHUNK));
				QtConcurrent::blockingMap(&pool, news.begin()+std::ptrdiff_t(i), end, [](File& rFile)
				{
					rFile.songs = readSongs(rFile.place);
					rFile.bRead = canRead(rFile.path);
				});
				Transaction transaction(_pDatabase);
				for (auto it=news.begin()+std::ptrdiff_t(i); it!=end; ++it)
				{
					if (it->bRead) // Otherwise the next time: the disk was disconnected, or another program uses the file
					{
						write(*it);
						_files[it->path] = *it;
					}
				}
				transaction.commit();
			}

			// The deleted ones, but not all the songs of a disk which is not connected today, or of YARG if its settings can not be read
			Transaction transaction(_pDatabase);
			for (auto it=_files.begin(); it!=_files.end();)
			{
				if (seen.count(it->first))
				{
					++it;
					continue;
				}
				const QString path = QDir::cleanPath(it->first);
				const bool bDeleted = bAllFolders || std::any_of(searched.begin(), searched.end(), [&path](const QString& directory) {return path.startsWith(directory);});
				if (bDeleted)
				{
					remove(it->first);
				}
				it = bDeleted || bAll ? _files.erase(it) : std::next(it);
			}
			transaction.commit();
			return true;
		}

		/// By id: the same song can be in several folders
		std::map<QString, SongHistory::Song> getSongs() const
		{
			std::map<QString, SongHistory::Song> songs;
			for (const auto& file : _files)
			{
				for (const SongHistory::Song& song : file.second.songs)
				{
					songs.insert({song.id, song});
				}
			}
			return songs;
		}

	private:
		struct File
		{
			QString							path;	///< Notes, or package
			QString							place;	///< Folder of the song, or package
			qint64							size = 0;
			qint64							time = 0;
			bool							bRead = true;	///< false if the file can not be opened now
			std::vector<SongHistory::Song>	songs;
		};

		bool go(const QString& text) const {return !_progress || _progress(text);}

		void addPlace(const QString& place, bool bFolder, std::vector<File>& rNews, std::set<QString>& rSeen)
		{
			// Any file without a usual extension can be a package for Rock Band. A ".sng" file is a song in one file
			static const QSet<QString> KNOWN = {"ini", "mid", "midi", "chart", "ogg", "opus", "mp3", "wav", "flac", "aiff", "png", "jpg", "jpeg", "bmp", "gif", "webp", "mp4", "webm", "avi", "mkv", "mpeg", "ogv", "txt", "json", "dta", "mogg",
				"milo_xbox", "png_xbox", "yargsong", "yarground", "zip", "rar", "7z", "db", "rpp", "exe", "dll",
				"dat", "eof", "reapeaks", "rpp-bak", "yargup", "ds_store", "xml", "log", "bak", "tmp", "pdf", "html", "url", "lnk"};
			if (!bFolder && KNOWN.contains(QFileInfo(place).suffix().toLower()))
			{
				return;
			}
			const QFileInfo info(bFolder ? SongChart::findNotes(place) : place);
			if (info.filePath().isEmpty() || !info.isFile() || !rSeen.insert(info.filePath()).second)
			{
				return;
			}
			File file;
			file.path = info.filePath();
			file.place = place;
			file.size = info.size();
			file.time = info.lastModified().toMSecsSinceEpoch();
			const QFileInfo ini(place+"/song.ini");
			if (bFolder && ini.isFile())
			{
				file.time = std::max(file.time, ini.lastModified().toMSecsSinceEpoch());
			}
			const auto it = _files.find(file.path);
			if (it==_files.end() || it->second.size!=file.size || it->second.time!=file.time)
			{
				rNews.push_back(file);
			}
		}

		static std::vector<SongHistory::Song> readSongs(const QString& place)
		{
			QStringList paths(place);
			QString name;
			if (!SngFile::isSong(place) && !ConFile::split(place, name).isEmpty())
			{
				paths.clear();
				ConFile file(place);
				if (file.open())
				{
					for (const QString& midi : file.getMidiNames())
					{
						paths << place+"/"+midi;
					}
				}
			}
			std::vector<SongHistory::Song> songs;
			for (const QString& path : paths)
			{
				SongHistory::Song song;
				song.checksum = SongChart::computeChecksum(path);
				if (song.checksum.isEmpty())
				{
					continue;
				}
				song.id = QString::fromLatin1(song.checksum.toHex());
				song.path = path;
				const SongInfo info = SongInfo::read(path, false);
				song.title = info.title.isEmpty() ? QFileInfo(path).completeBaseName() : info.title;
				song.artist = info.artist;
				song.style = info.style;
				song.year = info.year;
				song.charter = info.charter;
				song.drums = info.drums;
				SongChart chart;
				if (SongChart::read(path, chart))
				{
					SongChart::Track track = chart.getTrack(SongChart::PRO, SongChart::EXPERT);
					if (track.chords.empty())
					{
						track = SongChart::toPro(chart.getTrack(SongChart::ELITE, SongChart::EXPERT)); // A song for the Elite Drums only
					}
					song.eliteNotes = chart.getEliteNoteCount();
					if (!track.chords.empty())
					{
						song.length = track.chords.back().time;
						song.tempo = SongPassage(chart, track, 0, SongPassage::getBarCount(chart, track)-1).getTempo();
						song.beats = SongBeats::computeNotes(chart, SongChart::PRO, track);
						song.techniques = SongTechniques::compute(chart);
					}
				}
				songs.push_back(song);
			}
			return songs;
		}

		void remove(const QString& path)
		{
			(Statement(_pDatabase, "DELETE FROM library WHERE file=?") << path).execute();
			(Statement(_pDatabase, "DELETE FROM library_files WHERE path=?") << path).execute();
		}

		void write(const File& file)
		{
			remove(file.path);
			(Statement(_pDatabase, "INSERT OR REPLACE INTO library_files (path, size, time, version) VALUES (?, ?, ?, ?)") << file.path << file.size << file.time << LIBRARY_VERSION).execute();
			for (const SongHistory::Song& song : file.songs)
			{
				(Statement(_pDatabase, "INSERT OR REPLACE INTO library (path, file, id, title, artist, style, year, charter, drums, tempo, length, beats, techniques, elite) VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?)")
					<< song.path << file.path << song.id << song.title << song.artist << song.style << song.year << song.charter << song.drums << song.tempo << song.length << toNotesText(song.beats) << song.techniques.toString() << song.eliteNotes).execute();
			}
		}

	private:
		sqlite3*				_pDatabase;
		SongHistory::Progress	_progress;
		std::map<QString, File>	_files;	///< By path
	};

	/// "Pop Rock", "Pop-Rock" and "Pop/Rock" are the same style: the usual name in these songs is kept
	void mergeStyles(std::map<QString, SongHistory::Song>& rSongs)
	{
		std::map<QString, std::map<QString, int>> names;
		for (const auto& item : rSongs)
		{
			++names[SongInfo::getStyleKey(item.second.style)][item.second.style];
		}
		std::map<QString, QString> usual;
		for (const auto& item : names)
		{
			usual[item.first] = std::max_element(item.second.begin(), item.second.end(), [](const std::pair<const QString, int>& a, const std::pair<const QString, int>& b) {return a.second<b.second;})->first;
		}
		for (auto& rItem : rSongs)
		{
			rItem.second.style = usual[SongInfo::getStyleKey(rItem.second.style)];
		}
	}

	sqlite3* openDatabase(const QString& path, QString& rError)
	{
		sqlite3* pDatabase = nullptr;
		QDir().mkpath(QFileInfo(path).path());
		bool bOk = sqlite3_open_v2(path.toUtf8().constData(), &pDatabase, SQLITE_OPEN_READWRITE|SQLITE_OPEN_CREATE, nullptr)==SQLITE_OK;
		if (bOk)
		{
			sqlite3_busy_timeout(pDatabase, BUSY_TIMEOUT);
			int version = -1;
			{
				Statement statement(pDatabase, "PRAGMA user_version");
				version = statement.next() ? statement.toInt(0) : -1;
			}
			if (version>=0 && version<VERSION)
			{
				Transaction transaction(pDatabase);
				{
					Statement statement(pDatabase, "PRAGMA user_version"); // Another thread may have done it
					version = statement.next() ? statement.toInt(0) : -1;
				}
				bOk = transaction.isStarted();
				if (bOk && version<VERSION)
				{
					if (version<4)
					{
						// The songs are read again
						bOk = execute(pDatabase, version==0 ? TABLES : "DROP TABLE IF EXISTS songs; DROP TABLE IF EXISTS files; DROP TABLE IF EXISTS library; DROP TABLE IF EXISTS library_files;") && execute(pDatabase, LIBRARY_TABLES);
					}
					bOk = bOk && execute(pDatabase, PLAYER_TABLES) && transaction.commit();
					version = bOk ? VERSION : version;
				}
			}
			bOk = bOk && version==VERSION;
			rError = version>VERSION ? QCoreApplication::translate("SongHistory", "it comes from a newer version of eProDrums") : QString::fromUtf8(sqlite3_errmsg(pDatabase));
		}
		if (!bOk)
		{
			sqlite3_close(pDatabase);
			return nullptr;
		}
		rError.clear();
		return pDatabase;
	}

}

const char* const SongHistory::CHARTER = "eProDrums";

bool SongHistory::Song::isTraining() const {return charter==CHARTER || artist==CHARTER;}

const SongHistory::Song* SongHistory::Data::find(const QString& songId) const
{
	const auto it = songs.find(songId);
	return it!=songs.end() ? &it->second : nullptr;
}

int SongHistory::Setlist::getNext() const
{
	const auto it = std::find_if(items.begin(), items.end(), [](const Item& item) {return item.percent<0;});
	return it!=items.end() ? int(it-items.begin()) : -1;
}

bool SongHistory::Setlist::contains(const QString& songId) const
{
	return std::any_of(items.begin(), items.end(), [&songId](const Item& item) {return item.songId==songId;});
}

double SongHistory::Setlist::getLength() const
{
	double length = 0;
	for (const Item& item : items)
	{
		length += item.length;
	}
	return length;
}

double SongHistory::Setlist::getPercent(const Progress& progress, const QString& songId)
{
	const auto it = progress.percents.find(songId);
	return it==progress.percents.end() ? -1 : it->second;
}

void SongHistory::Setlist::setPlayer(qint64 previous, qint64 player)
{
	Progress& rPrevious = progress[previous];
	rPrevious = Progress();
	rPrevious.bStarted = bStarted;
	for (const Item& item : items)
	{
		if (item.percent>=0)
		{
			rPrevious.percents[item.songId] = item.percent;
		}
	}
	const Progress next = progress[player];
	progress.erase(player);
	bStarted = next.bStarted;
	for (Item& rItem : items)
	{
		rItem.percent = getPercent(next, rItem.songId);
	}
}

SongHistory::SongHistory(QObject* pParent):QObject(pParent),
	_pDatabase(nullptr),
	_pData(std::make_shared<Data>()),
	_revision(0),
	_songsRevision(0),
	_player(FIRST_PLAYER),
	_bReading(false),
	_bRead(false),
	_bNextAll(false),
	_pCancelled(std::make_shared<std::atomic<bool>>(false))
{
}

SongHistory::~SongHistory()
{
	*_pCancelled = true;
	sqlite3_close(_pDatabase);
}

QString SongHistory::getDefaultPath()
{
	return QDir(QStandardPaths::writableLocation(QStandardPaths::AppLocalDataLocation)).filePath("songs.db");
}

QString SongHistory::getImportDirectory() const
{
	return _path.isEmpty() ? QString() : QFileInfo(_path).dir().filePath("imported");
}

QString SongHistory::open(const QString& path)
{
	sqlite3_close(_pDatabase);
	QString error;
	_path = path;
	_pDatabase = openDatabase(path, error);
	_setlists.clear();
	_practices.clear();
	_player = FIRST_PLAYER; // See setPlayer()
	if (!_pDatabase)
	{
		return tr("The history of the songs can't be read in %1: %2").arg(path, error);
	}
	execute(_pDatabase, "CREATE TABLE IF NOT EXISTS documents (id TEXT PRIMARY KEY, content TEXT NOT NULL)"); // The older versions of eProDrums ignore it
	readSetlists();
	readPractices();
	return QString();
}

QString SongHistory::findPath(const QString& songId) const
{
	const Song* pSong = _pData->find(songId);
	if (pSong && !pSong->path.isEmpty())
	{
		return pSong->path;
	}
	if (_pDatabase && !songId.isEmpty())
	{
		Statement statement(_pDatabase, "SELECT path FROM library WHERE id=? LIMIT 1");
		statement << songId;
		if (statement.next())
		{
			return statement.toText(0);
		}
	}
	return QString();
}

QString SongHistory::getSongId(const SongResult& result)
{
	return result.checksum.isEmpty() ? result.song : QString::fromLatin1(result.checksum.toHex());
}

SongHistory::Data SongHistory::read(const QString& path, const QStringList& directories, const Progress& progress, bool bSearch, const QStringList& missing)
{
	Data data;
	bool bGo = true;
	const Progress watch = [&](const QString& text) {bGo = bGo && (!progress || progress(text)); return bGo;};
	const std::vector<SongResult>& results = SongResult::readAll(directories);
	QString error;
	sqlite3* pDatabase = openDatabase(path, error);

	std::map<QString, QString> kits;
	if (pDatabase)
	{
		Statement statement(pDatabase, "SELECT play, kit FROM kits");
		while (statement.next())
		{
			kits[statement.toText(0)] = statement.toText(1);
		}
	}

	std::set<QString> played;
	for (const SongResult& result : results)
	{
		Play play;
		play.result = result;
		play.songId = getSongId(result);
		const auto itKit = kits.find(result.getKey());
		play.kit = itKit!=kits.end() ? itKit->second : QString();
		Song& rSong = data.songs[play.songId];
		rSong.id = play.songId;
		rSong.checksum = result.checksum;
		rSong.title = result.title;
		rSong.artist = result.artist;
		played.insert(play.songId);
		data.plays.push_back(play);
	}
	if (!pDatabase)
	{
		return data;
	}

	// The songs of the folders, played or not
	Library library(pDatabase, watch);
	std::map<QString, Song> songs = library.getSongs();
	const auto isLost = [&](const Song& song)
	{
		const auto it = songs.find(song.id);
		QString name;
		const QString package = it!=songs.end() ? ConFile::split(it->second.path, name) : QString();
		return !song.checksum.isEmpty() && (it==songs.end() || !QFileInfo::exists(package.isEmpty() ? it->second.path : package));
	};
	if (bSearch || std::any_of(data.songs.begin(), data.songs.end(), [&](const std::pair<const QString, Song>& song) {return !missing.contains(song.first) && isLost(song.second);}))
	{
		QStringList songDirectories;
		bool bAll = true;
		for (const QString& directory : directories)
		{
			// The usual folder does not exist if YARG is only on another computer
			bAll = bAll && (directory.isEmpty() || directory==YargListener::defaultDirectory || QDir(directory).exists());
			for (const QString& edition : SongResult::getEditions(directory))
			{
				bool bRead = true;
				songDirectories << SongReport::getSongDirectories(edition, &bRead);
				bAll = bAll && bRead;
			}
		}
		library.search(songDirectories, bAll && !songDirectories.isEmpty());
		songs = library.getSongs();
	}
	for (const auto& item : songs)
	{
		Song& rSong = data.songs[item.first];
		const Song known = rSong;
		rSong = item.second;
		if (played.count(item.first)) // With its name in YARG
		{
			rSong.title = known.title.isEmpty() ? rSong.title : known.title;
			rSong.artist = known.artist.isEmpty() ? rSong.artist : known.artist;
		}
	}
	mergeStyles(data.songs);
	for (const QString& id : played)
	{
		if (isLost(data.songs[id]))
		{
			data.songs[id].path.clear();
			data.missing << id;
		}
	}

	// The replays are only read once
	QHash<QString, QString> patterns;
	std::vector<size_t> news;
	{
		std::map<QString, size_t> indexes;
		for (size_t i=0; i<data.plays.size(); ++i)
		{
			indexes[data.plays[i].result.getKey()] = i;
		}
		std::vector<bool> known(data.plays.size(), false);
		Statement statement(pDatabase, "SELECT key, problem, song_path, beats FROM plays WHERE version=CASE problem WHEN '' THEN ? ELSE ? END");
		statement << BEATS_VERSION << RULES_VERSION;
		while (statement.next())
		{
			const auto it = indexes.find(statement.toText(0));
			if (it==indexes.end())
			{
				continue;
			}
			Play& rPlay = data.plays[it->second];
			rPlay.problem = statement.toText(1);
			rPlay.bRead = rPlay.problem.isEmpty();
			known[it->second] = rPlay.bRead || statement.toText(2)==data.songs[rPlay.songId].path; // The song is found now
			if (rPlay.bRead)
			{
				rPlay.beats = toBeats(statement.toText(3), patterns);
			}
		}
		for (size_t i=0; i<known.size(); ++i)
		{
			if (!known[i])
			{
				news.push_back(i);
			}
		}
	}
	for (size_t i=0; i<news.size() && bGo; ++i)
	{
		if (!watch(tr("Reading what you played: %1 of %2").arg(i+1).arg(news.size())))
		{
			break;
		}
		Play& rPlay = data.plays[news[i]];
		const Song& song = data.songs[rPlay.songId];
		const SongReport report = SongReport::createBeats(rPlay.result, song.path, rPlay.beats);
		rPlay.problem = report.bDetailed ? QString() : report.problem;
		rPlay.bRead = report.bDetailed;
		if (!rPlay.bRead && ((!rPlay.result.replayPath.isEmpty() && !canRead(rPlay.result.replayPath)) || (!song.path.isEmpty() && !canReadSong(song.path))))
		{
			continue; // The next time
		}
		(Statement(pDatabase, "INSERT OR REPLACE INTO plays (key, version, problem, song_path, beats) VALUES (?, ?, ?, ?, ?)")
			<< rPlay.result.getKey() << (rPlay.bRead ? BEATS_VERSION : RULES_VERSION) << rPlay.problem << song.path << (rPlay.bRead ? ::toString(rPlay.beats) : QString(""))).execute();
	}
	sqlite3_close(pDatabase);
	return data;
}

void SongHistory::refresh(const QStringList& directories, bool bAll)
{
	if (_bReading)
	{
		_nextDirectories = directories;
		_bNextAll = _bNextAll || bAll;
		return;
	}
	_bReading = true;
	const QString path = _path;
	const bool bSearch = !_bRead || bAll; // Once: YARG also reads its folders when it starts
	const QStringList missing = _pData->missing;
	const std::shared_ptr<std::atomic<bool>> pCancelled = _pCancelled;
	QPointer<SongHistory> pThis(this);
	const auto progress = [pCancelled, pThis](const QString& text)
	{
		if (!*pCancelled)
		{
			// The object can not be deleted here: its destructor changes the flag, and the event is lost with it
			QMetaObject::invokeMethod(qApp, [pThis, text]()
			{
				if (pThis)
				{
					emit pThis->signalProgress(text);
				}
			}, Qt::QueuedConnection);
		}
		return !*pCancelled;
	};
	QtConcurrent::run([path, directories, progress, bSearch, missing]() {return std::make_shared<Data>(read(path, directories, progress, bSearch, missing));}).then(this, [this](const std::shared_ptr<Data>& pData) {onRead(pData);});
}

void SongHistory::replaceData(const std::shared_ptr<Data>& pData)
{
	const auto isSame = [](const std::pair<const QString, Song>& a, const std::pair<const QString, Song>& b)
	{
		const std::vector<SongBeats::Row>& rows = a.second.beats.rows;
		const std::vector<SongBeats::Row>& others = b.second.beats.rows;
		return a.first==b.first && std::equal(rows.begin(), rows.end(), others.begin(), others.end(), [](const SongBeats::Row& row, const SongBeats::Row& other)
		{
			return row.count==other.count && row.speed==other.speed && row.tempo==other.tempo && row.noteCount==other.noteCount && row.pattern==other.pattern;
		});
	};
	_songsRevision += !std::equal(_pData->songs.begin(), _pData->songs.end(), pData->songs.begin(), pData->songs.end(), isSame);
	_pData = pData;
	shareOut(*_pData);
	++_revision;
}

void SongHistory::setData(const Data& data)
{
	replaceData(std::make_shared<Data>(data));
	_bRead = true;
	emit signalChanged();
}

/// Each play goes to the one who has played it. The plays are moved: they can be thousands, with their beats
void SongHistory::shareOut(Data& rData) const
{
	if (!_getOwner && rData.others.empty())
	{
		return;
	}
	std::vector<Play> plays = std::move(rData.plays);
	for (auto& rOther : rData.others)
	{
		std::move(rOther.second.begin(), rOther.second.end(), std::back_inserter(plays));
	}
	std::stable_sort(plays.begin(), plays.end(), [](const Play& a, const Play& b) {return a.result.date<b.result.date;});
	rData.plays.clear();
	rData.others.clear();
	for (Play& rPlay : plays)
	{
		const qint64 owner = _getOwner ? _getOwner(rPlay.result) : _player;
		(owner==_player ? rData.plays : rData.others[owner]).push_back(std::move(rPlay));
	}
}

void SongHistory::setPlayer(qint64 player, const std::function<qint64(const SongResult&)>& getOwner)
{
	_getOwner = getOwner;
	if (player!=_player)
	{
		for (Setlist& rSetlist : _setlists)
		{
			rSetlist.setPlayer(_player, player);
		}
		_player = player;
		readPractices();
	}
	shareOut(*_pData);
	++_revision;
	emit signalChanged();
}

void SongHistory::removePlayer(qint64 player, qint64 giveTo)
{
	for (size_t i=0; i<_setlists.size(); ++i)
	{
		Setlist& rSetlist = _setlists[i];
		const auto it = rSetlist.progress.find(player);
		if (it==rSetlist.progress.end())
		{
			continue;
		}
		const Setlist::Progress removed = it->second;
		rSetlist.progress.erase(it);
		if (giveTo!=0)
		{
			if (giveTo!=_player)
			{
				rSetlist.setPlayer(_player, giveTo);
			}
			const bool bFollowed = removed.bStarted && !rSetlist.bStarted; // The older results of the receiver are not the ones of this start
			for (Setlist::Item& rItem : rSetlist.items)
			{
				const double percent = Setlist::getPercent(removed, rItem.songId);
				rItem.percent = bFollowed ? percent : std::max(rItem.percent, percent);
			}
			rSetlist.bStarted = (rSetlist.bStarted || removed.bStarted) && rSetlist.getNext()>=0;
			if (giveTo!=_player)
			{
				rSetlist.setPlayer(giveTo, _player);
			}
		}
		writeSetlist(rSetlist, int(i));
	}
	if (_pDatabase)
	{
		if (giveTo!=0)
		{
			(Statement(_pDatabase, "UPDATE OR IGNORE player_practices SET player=? WHERE player=?") << giveTo << player).execute();
		}
		(Statement(_pDatabase, "DELETE FROM player_practices WHERE player=?") << player).execute();
	}
	readPractices();
	emit signalChanged();
}

const std::vector<SongHistory::Play>& SongHistory::getPlays(qint64 player) const
{
	static const std::vector<Play> EMPTY;
	if (player==_player)
	{
		return _pData->plays;
	}
	const auto it = _pData->others.find(player);
	return it==_pData->others.end() ? EMPTY : it->second;
}

const SongHistory::Play* SongHistory::findLastPlay(const std::function<bool(const Play&)>& accept) const
{
	const Play* pLast = nullptr;
	const auto search = [&](const std::vector<Play>& plays)
	{
		const auto it = std::find_if(plays.rbegin(), plays.rend(), accept);
		pLast = it!=plays.rend() && (!pLast || it->result.date>pLast->result.date) ? &*it : pLast;
	};
	search(_pData->plays);
	for (const auto& other : _pData->others) {search(other.second);}
	return pLast;
}

std::vector<SongHistory::Profile> SongHistory::getProfiles(const std::function<bool(const Play&)>& accept) const
{
	std::map<QString, Profile> profiles;
	std::map<QString, QDateTime> dates;
	const auto add = [&](const std::vector<Play>& plays)
	{
		for (const Play& play : plays)
		{
			if (play.result.profile.isEmpty() || (accept && !accept(play)))
			{
				continue;
			}
			Profile& rProfile = profiles[play.result.profile];
			QDateTime& rDate = dates[play.result.profile];
			rProfile.id = play.result.profile;
			if (!play.result.profileName.isEmpty() && (!rDate.isValid() || play.result.date>=rDate))
			{
				rProfile.name = play.result.profileName;
				rDate = play.result.date;
			}
			++rProfile.playCount;
			rProfile.eliteCount += play.result.instrument==SongResult::ELITE_DRUMS;
		}
	};
	add(_pData->plays);
	for (const auto& other : _pData->others) {add(other.second);}
	std::vector<Profile> result;
	for (const auto& profile : profiles) {result.push_back(profile.second);}
	std::stable_sort(result.begin(), result.end(), [](const Profile& a, const Profile& b) {return a.playCount>b.playCount;});
	return result;
}

void SongHistory::onRead(const std::shared_ptr<Data>& pData)
{
	// The kits can have been written meanwhile
	if (_pDatabase)
	{
		std::map<QString, Play*> plays;
		for (Play& rPlay : pData->plays)
		{
			plays[rPlay.result.getKey()] = &rPlay;
		}
		Statement statement(_pDatabase, "SELECT play, kit FROM kits");
		while (statement.next())
		{
			const auto it = plays.find(statement.toText(0));
			if (it!=plays.end())
			{
				it->second->kit = statement.toText(1);
			}
		}
	}
	replaceData(pData);
	_bReading = false;
	_bRead = true;
	emit signalProgress(QString());
	emit signalChanged();
	if (!_nextDirectories.isEmpty())
	{
		const QStringList directories = _nextDirectories;
		const bool bAll = _bNextAll;
		_nextDirectories.clear();
		_bNextAll = false;
		refresh(directories, bAll);
	}
}

void SongHistory::setKit(const SongResult& result, const QString& kit)
{
	if (!_pDatabase || !result.date.isValid() || kit.isEmpty())
	{
		return;
	}
	const QString key = result.getKey();
	(Statement(_pDatabase, "INSERT OR REPLACE INTO kits (play, kit) VALUES (?, ?)") << key << kit).execute();
}

QStringList SongHistory::getKits() const
{
	QStringList kits;
	for (const Play& play : _pData->plays)
	{
		if (!play.kit.isEmpty() && !kits.contains(play.kit))
		{
			kits << play.kit;
		}
	}
	kits.sort(Qt::CaseInsensitive);
	return kits;
}

void SongHistory::readSetlists()
{
	Statement statement(_pDatabase, "SELECT id, content FROM setlists ORDER BY position");
	while (statement.next())
	{
		const QJsonObject object = toObject(statement.toText(1));
		Setlist setlist;
		setlist.id = statement.toText(0);
		setlist.name = object["name"].toString();
		setlist.bStarted = object["started"].toBool();
		setlist.edition = object["edition"].toString();
		setlist.technique = SongTechniques::fromKey(object["technique"].toString());
		if (object.contains("band")) // Not in the old ones
		{
			setlist.band.clear();
			for (const QJsonValue& value : object["band"].toArray()) {setlist.band << value.toString();}
		}
		setlist.bClicks = object["clicks"].toBool();
		for (const QJsonValue& value : object["songs"].toArray())
		{
			Setlist::Item item;
			item.songId = value["id"].toString();
			item.checksum = QByteArray::fromHex(value["checksum"].toString().toLatin1());
			item.title = value["title"].toString();
			item.artist = value["artist"].toString();
			item.length = value["length"].toDouble();
			item.percent = value["percent"].toDouble(-1);
			item.key = std::clamp(value["key"].toInt(), -12, 12);
			item.speed = std::clamp(value["speed"].toInt(100), MIN_SPEED, MAX_SPEED);
			item.note = value["note"].toString();
			setlist.items.push_back(item);
		}

		// The values above are the ones of the first player, as before there were several of them
		const QJsonObject players = object["players"].toObject();
		for (auto itPlayer=players.begin(); itPlayer!=players.end(); ++itPlayer)
		{
			Setlist::Progress& rProgress = setlist.progress[itPlayer.key().toLongLong()];
			rProgress.bStarted = itPlayer.value().toObject()["started"].toBool();
			const QJsonObject percents = itPlayer.value().toObject()["percents"].toObject();
			for (auto itSong=percents.begin(); itSong!=percents.end(); ++itSong) {rProgress.percents[itSong.key()] = itSong.value().toDouble();}
		}
		_setlists.push_back(setlist);
	}
}

void SongHistory::readPractices()
{
	_practices.clear();
	if (!_pDatabase || _player==0)
	{
		return;
	}
	Statement practices(_pDatabase, "SELECT family, content FROM player_practices WHERE player=?");
	practices << _player;
	while (practices.next())
	{
		const QJsonObject object = toObject(practices.toText(1));
		Practice practice;
		practice.family = practices.toText(0);
		practice.pattern = object["pattern"].toString();
		practice.note = object["note"].toInt(-1);
		practice.date = QDate::fromString(object["date"].toString(), Qt::ISODate);
		practice.rate = object["rate"].toDouble();
		practice.usualRate = object["usual_rate"].toDouble();
		practice.tempo = object["tempo"].toDouble(practice.tempo);
		practice.cause = object["cause"].toInt();
		for (const QJsonValue& value : object["exercises"].toArray())
		{
			practice.exercises << value.toString();
		}
		for (const QJsonValue& value : object["scores"].toArray())
		{
			practice.scores.push_back({value["name"].toString(), value["text"].toString(), value["tempo"].toInt(), value["repeat"].toInt()});
		}
		_practices.push_back(practice);
	}
}

const SongHistory::Setlist* SongHistory::findSetlist(const QString& id) const
{
	const auto it = std::find_if(_setlists.begin(), _setlists.end(), [&id](const Setlist& setlist) {return setlist.id==id;});
	return it!=_setlists.end() ? &*it : nullptr;
}

QString SongHistory::createSetlistId() {return QUuid::createUuid().toString(QUuid::WithoutBraces);}

void SongHistory::setSetlist(const Setlist& setlist)
{
	auto it = std::find_if(_setlists.begin(), _setlists.end(), [&setlist](const Setlist& other) {return other.id==setlist.id;});
	if (it==_setlists.end())
	{
		it = _setlists.insert(it, setlist);
	}
	else
	{
		*it = setlist;
	}
	writeSetlist(setlist, int(it-_setlists.begin()));
	emit signalChanged();
}

void SongHistory::writeSetlist(const Setlist& current, int position)
{
	if (!_pDatabase)
	{
		return;
	}
	Setlist setlist = current; // The first player has the usual values, see readSetlists()
	if (_player!=FIRST_PLAYER)
	{
		setlist.setPlayer(_player, FIRST_PLAYER);
	}
	QJsonObject players;
	for (const auto& player : setlist.progress)
	{
		QJsonObject percents;
		for (const auto& percent : player.second.percents)
		{
			if (setlist.contains(percent.first)) {percents[percent.first] = percent.second;}
		}
		if (player.first!=0 && (player.second.bStarted || !percents.isEmpty())) // Nothing is kept for the guest
		{
			players[QString::number(player.first)] = QJsonObject{{"started", player.second.bStarted}, {"percents", percents}};
		}
	}
	QJsonArray songs;
	for (const Setlist::Item& item : setlist.items)
	{
		QJsonObject song{{"id", item.songId}, {"checksum", QString::fromLatin1(item.checksum.toHex())}, {"title", item.title}, {"artist", item.artist}, {"length", item.length}, {"percent", item.percent}};
		if (item.key!=0 || item.speed!=100 || !item.note.isEmpty())
		{
			song["key"] = item.key;
			song["speed"] = item.speed;
			song["note"] = item.note;
		}
		songs.append(song);
	}
	(Statement(_pDatabase, "INSERT OR REPLACE INTO setlists (id, position, content) VALUES (?, ?, ?)") << setlist.id << position
		<< ::toString(QJsonObject{{"name", setlist.name}, {"started", setlist.bStarted}, {"edition", setlist.edition}, {"technique", SongTechniques::getKey(setlist.technique)}, {"songs", songs}, {"players", players},
			{"band", QJsonArray::fromStringList(setlist.band)}, {"clicks", setlist.bClicks}})).execute();
}

QByteArray SongHistory::getDocument(const QString& id) const
{
	if (!_pDatabase)
	{
		return QByteArray();
	}
	Statement statement(_pDatabase, "SELECT content FROM documents WHERE id=?");
	statement << id;
	return statement.next() ? statement.toText(0).toUtf8() : QByteArray();
}

void SongHistory::setDocument(const QString& id, const QByteArray& content)
{
	if (_pDatabase)
	{
		(Statement(_pDatabase, "INSERT OR REPLACE INTO documents (id, content) VALUES (?, ?)") << id << QString::fromUtf8(content)).execute();
	}
}

void SongHistory::removeSetlist(const QString& id)
{
	_setlists.erase(std::remove_if(_setlists.begin(), _setlists.end(), [&id](const Setlist& setlist) {return setlist.id==id;}), _setlists.end());
	if (_pDatabase)
	{
		(Statement(_pDatabase, "DELETE FROM setlists WHERE id=?") << id).execute();
	}
	emit signalChanged();
}

QString SongHistory::onResult(const SongResult& result)
{
	const QString songId = getSongId(result);
	const qint64 owner = _getOwner ? _getOwner(result) : _player;
	QString id;
	const std::vector<Setlist> setlists = _setlists;
	for (Setlist setlist : setlists)
	{
		if (owner!=_player)
		{
			setlist.setPlayer(_player, owner);
		}
		const auto it = std::find_if(setlist.items.begin(), setlist.items.end(), [&songId](const Setlist::Item& item) {return item.songId==songId;});
		if (setlist.bStarted && it!=setlist.items.end())
		{
			it->percent = std::max(it->percent, result.percent);
			setlist.bStarted = setlist.getNext()>=0;
			id = setlist.id;
			if (owner!=_player)
			{
				setlist.setPlayer(owner, _player);
			}
			setSetlist(setlist);
		}
	}
	return id;
}

void SongHistory::setPractice(const Practice& practice)
{
	const auto it = std::find_if(_practices.begin(), _practices.end(), [&practice](const Practice& other) {return other.family==practice.family;});
	if (it==_practices.end())
	{
		_practices.push_back(practice);
	}
	else
	{
		*it = practice;
	}
	QJsonArray scores;
	for (const SongPassage::Exercise& exercise : practice.scores)
	{
		scores.append(QJsonObject{{"name", exercise.name}, {"text", exercise.text}, {"tempo", exercise.tempo}, {"repeat", exercise.repeatCount}});
	}
	if (_pDatabase && _player!=0)
	{
		(Statement(_pDatabase, "INSERT OR REPLACE INTO player_practices (player, family, content) VALUES (?, ?, ?)") << _player << practice.family << ::toString(QJsonObject{{"pattern", practice.pattern}, {"note", practice.note},
			{"date", practice.date.toString(Qt::ISODate)}, {"rate", practice.rate}, {"usual_rate", practice.usualRate}, {"tempo", practice.tempo}, {"cause", practice.cause}, {"exercises", QJsonArray::fromStringList(practice.exercises)}, {"scores", scores}})).execute();
	}
	emit signalChanged();
}
