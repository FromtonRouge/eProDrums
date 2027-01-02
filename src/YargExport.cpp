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

#include "YargExport.h"
#include "MidiSession.h"
#include "SongChart.h"
#include "SongReport.h"
#include "YargReplay.h"

#include <QtCore/QFile>
#include <QtCore/QFileInfo>
#include <QtCore/QRegularExpression>

#include <algorithm>
#include <map>
#include <set>

const char* const YargExport::FOLDER = "Yarg/";

namespace
{
	const qint64 MAX_REPLAY_SIZE = 64*1024*1024;
	const qint64 MAX_INI_SIZE = 1024*1024;

	QByteArray read(const QString& path, qint64 maxSize)
	{
		QFile file(path);
		return file.open(QIODevice::ReadOnly) && file.size()<=maxSize ? file.readAll() : QByteArray();
	}

	/// @return A name of folder which is not used yet
	QString getFolderName(const QString& name, std::set<QString>& rNames)
	{
		QString folder = name.simplified();
		folder.replace(QRegularExpression("[\\\\/:*?\"<>|\\x00-\\x1f]"), "-");
		while (folder.endsWith('.') || folder.endsWith(' '))
		{
			folder.chop(1); // Not a name for Windows
		}
		folder = folder.isEmpty() ? QString("Song") : folder;
		QString unique = folder;
		for (int i=2; !rNames.insert(unique.toLower()).second; ++i)
		{
			unique = QString("%1 (%2)").arg(folder).arg(i);
		}
		return unique;
	}
}

bool YargExport::isSamePlay(const SongResult& a, const SongResult& b)
{
	return a.song==b.song && a.score==b.score && a.rightCount==b.rightCount && a.noteCount==b.noteCount && a.instrument==b.instrument && a.difficulty==b.difficulty;
}

std::vector<SongResult> YargExport::findPlays(const std::vector<QByteArray>& sessions, const QStringList& directories)
{
	// The results are written in the sessions without their date
	std::vector<SongResult> results;
	for (const QByteArray& session : sessions)
	{
		for (const QString& line : QString::fromUtf8(session).split('\n'))
		{
			SongResult result;
			if (line.section(',', 1, 1).toInt()==MidiSession::STATUS_SONG && line.section(',', 2, 2).toInt()==MidiSession::SONG_RESULT && SongResult::parse(line.section(',', 4).trimmed(), result))
			{
				results.push_back(result);
			}
		}
	}
	std::vector<SongResult> plays;
	if (results.empty())
	{
		return plays;
	}
	const std::vector<SongResult>& all = SongResult::readAll(directories);
	std::vector<bool> used(all.size(), false);
	for (const SongResult& result : results)
	{
		// The last one: the same score twice is very rare
		for (size_t i=all.size(); i>0; --i)
		{
			if (!used[i-1] && isSamePlay(all[i-1], result))
			{
				used[i-1] = true;
				break;
			}
		}
	}
	for (size_t i=0; i<all.size(); ++i)
	{
		if (used[i])
		{
			plays.push_back(all[i]);
		}
	}
	return plays;
}

Export::Files YargExport::create(const std::vector<SongResult>& plays, const std::function<QString(const SongResult&)>& findSong, std::vector<Song>& rSongs,
	const std::function<bool(const SongResult&)>& isExported)
{
	Export::Files files;
	rSongs.clear();
	QStringList editions;
	for (const SongResult& play : plays)
	{
		rSongs.push_back(Song{play.song, false, false});
		if (!editions.contains(play.editionDirectory))
		{
			editions << play.editionDirectory;
		}
	}

	std::set<QString> editionNames;
	for (const QString& edition : editions)
	{
		const QByteArray& scores = SongResult::exportScores(edition, plays, isExported);
		if (scores.isEmpty())
		{
			continue;
		}
		const QString folder = FOLDER+getFolderName(QFileInfo(edition).fileName(), editionNames)+"/";
		files.push_back(std::make_pair(folder+"scores/scores.db", scores));
		files.push_back(std::make_pair(folder+"settings.json", QByteArray("{\"SongFolders\": [\"songs\"]}\n"))); // See SongReport::getSongDirectories()

		std::set<QString> replays, songNames;
		std::set<QByteArray> checksums;
		for (size_t i=0; i<plays.size(); ++i)
		{
			const SongResult& play = plays[i];
			YargReplay replay;
			if (play.editionDirectory!=edition || play.replayPath.isEmpty() || !YargReplay::read(play.replayPath, replay))
			{
				continue;
			}
			const QByteArray& data = read(play.replayPath, MAX_REPLAY_SIZE);
			if (data.isEmpty())
			{
				continue;
			}
			rSongs[i].bReplay = true;
			if (replays.insert(play.replayPath).second)
			{
				files.push_back(std::make_pair(folder+"scores/replays/"+QFileInfo(play.replayPath).fileName(), data));
			}
			if (checksums.count(replay.songChecksum)>0)
			{
				rSongs[i].bNotes = true; // Played twice
				continue;
			}

			// The notes, without the sound
			const QString known = findSong ? findSong(play) : QString();
			QString path = known.isEmpty() ? QString() : SongChart::findSong(known, replay.songChecksum);
			path = path.isEmpty() ? SongReport::findSong(SongReport::getSongDirectories(edition), replay.songChecksum, replay.song) : path;
			QString fileName;
			bool bPackage = false;
			const QByteArray& notes = path.isEmpty() ? QByteArray() : SongChart::readNotes(path, fileName, bPackage);
			if (notes.isEmpty())
			{
				continue;
			}
			const QString songFolder = folder+"songs/"+getFolderName(play.song, songNames)+"/";
			files.push_back(std::make_pair(songFolder+fileName, notes));
			const QByteArray& ini = bPackage
				? QString("[song]\nname = %1\nartist = %2\n%3 = true\n").arg(play.title.isEmpty() ? play.song : play.title, play.artist, SongChart::PACKAGE_KEY).toUtf8()
				: SongChart::readIni(path).toUtf8().left(MAX_INI_SIZE);
			if (!ini.isEmpty())
			{
				files.push_back(std::make_pair(songFolder+"song.ini", ini));
			}
			checksums.insert(replay.songChecksum);
			rSongs[i].bNotes = true;
		}
	}
	return files;
}
