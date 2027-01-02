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
#include "HistoryImport.h"
#include "ExportVisit.h"
#include "SongResult.h"
#include "YargExport.h"
#include "ZipReader.h"

#include <QtCore/QDir>
#include <QtCore/QFile>
#include <QtCore/QFileInfo>
#include <QtCore/QLocale>
#include <QtCore/QSaveFile>
#include <QtCore/QSet>
#include <QtCore/QTemporaryDir>

#include <algorithm>

namespace
{
	const char* const STATISTICS_NAME("statistics.db");

	bool writeFile(const QString& path, const QByteArray& content)
	{
		QDir().mkpath(QFileInfo(path).path());
		QSaveFile file(path);
		return file.open(QIODevice::WriteOnly) && file.write(content)==content.size() && file.commit();
	}

	/// @return false if a file can't be written
	bool writeSongs(const ZipReader::Files& files, const QString& directory)
	{
		const QString folder = YargExport::FOLDER;
		for (const std::pair<QString, QByteArray>& file : files)
		{
			if (file.first.startsWith(folder) && !writeFile(QDir(directory).filePath(file.first.mid(folder.size())), file.second))
			{
				return false;
			}
		}
		return true;
	}
}

QStringList HistoryImport::Result::getLines() const
{
	const QLocale locale;
	QStringList lines;
	if (!bExercises)
	{
		lines << tr("This export has no exercise.");
	}
	else if (exercises.attemptCount==0)
	{
		lines << (exercises.knownCount>0 ? tr("Exercises: nothing new, its %1 attempts are already here.").arg(exercises.knownCount) : tr("Exercises: nothing was played."));
	}
	else
	{
		lines << tr("Exercises: %1 new attempts of %2 exercises, from %3 to %4.").arg(exercises.attemptCount).arg(exercises.exerciseCount)
			.arg(locale.toString(exercises.first, QLocale::ShortFormat), locale.toString(exercises.last, QLocale::ShortFormat));
		if (exercises.knownCount>0)
		{
			lines << tr("%1 other attempts are already here.").arg(exercises.knownCount);
		}
		if (exercises.ignoredCount>0)
		{
			lines << tr("%1 of the new attempts are older than a \"Reset the Result\": they count in the time played, not in the result of their exercise.").arg(exercises.ignoredCount);
		}
	}
	if (exercises.doneCount>0)
	{
		lines << tr("Exercises marked as done on the other computer: %1.").arg(exercises.doneCount);
	}
	if (songCount>0)
	{
		lines << (knownSongCount>0 ? tr("Songs played in YARG: %1 new ones, %2 are already here.").arg(songCount).arg(knownSongCount) : tr("Songs played in YARG: %1 new ones.").arg(songCount));
	}
	else
	{
		lines << (knownSongCount>0 ? tr("Songs played in YARG: nothing new, its %1 songs are already here.").arg(knownSongCount) : tr("This export has no song played in YARG."));
	}
	return lines;
}

QJsonObject HistoryImport::Result::toJson() const
{
	QJsonObject object{{"export", name}, {"new_attempts", exercises.attemptCount}, {"attempts_already_here", exercises.knownCount}, {"new_attempts_before_a_reset", exercises.ignoredCount},
		{"exercises", exercises.exerciseCount}, {"exercises_marked_as_done", exercises.doneCount}, {"new_songs_played", songCount}, {"songs_already_here", knownSongCount},
		{"nothing_new", isEmpty()}, {"summary", getLines().join(" ")}};
	if (exercises.first.isValid())
	{
		object["first_day"] = exercises.first.toString(Qt::ISODate);
		object["last_day"] = exercises.last.toString(Qt::ISODate);
	}
	return object;
}

bool HistoryImport::isImported(const QString& edition, const QString& importDirectory)
{
	return !importDirectory.isEmpty() && QDir::cleanPath(edition).startsWith(QDir::cleanPath(importDirectory)+"/", Qt::CaseInsensitive);
}

QString HistoryImport::run(const QString& archive, const ImportStatistics& importStatistics, const QStringList& savedDirectories, const QString& importDirectory, Result& rResult, bool bWrite)
{
	rResult = Result();
	rResult.name = QFileInfo(archive).fileName();
	const QString& checkError = ExportVisit::check(archive);
	if (!checkError.isEmpty())
	{
		return checkError;
	}
	QFile file(archive);
	ZipReader::Files files;
	const QString& readError = file.open(QIODevice::ReadOnly) ? ZipReader::read(file.readAll(), files) : file.errorString();
	if (!readError.isEmpty())
	{
		return tr("%1 can't be read: %2").arg(archive, readError);
	}
	QTemporaryDir temporary;
	if (!temporary.isValid())
	{
		return tr("A temporary folder can't be created.");
	}

	// The songs first: they are only read here. Nothing is written if the exercises can't be added
	const QString songDirectory = temporary.filePath("yarg");
	if (!writeSongs(files, songDirectory))
	{
		return tr("The files of %1 can't be copied.").arg(archive);
	}
	const auto addProfile = [](std::vector<Players::Profile>& rProfiles, const SongResult& result)
	{
		if (!result.profile.isEmpty() && std::none_of(rProfiles.begin(), rProfiles.end(), [&result](const Players::Profile& profile) {return profile.id==result.profile;}))
		{
			rProfiles.push_back(Players::Profile{result.profile, result.profileName});
		}
	};
	QSet<QString> known;
	for (const SongResult& result : SongResult::readAll(savedDirectories))
	{
		known.insert(result.getKey());
		addProfile(rResult.localProfiles, result);
		if (!isImported(result.editionDirectory, importDirectory))
		{
			addProfile(rResult.playedProfiles, result);
		}
	}
	for (const SongResult& result : SongResult::readAll(QStringList() << songDirectory))
	{
		++(known.contains(result.getKey()) ? rResult.knownSongCount : rResult.songCount);
		addProfile(rResult.profiles, result);
	}

	const auto itStatistics = std::find_if(files.begin(), files.end(), [](const std::pair<QString, QByteArray>& file) {return file.first==STATISTICS_NAME;});
	if (itStatistics!=files.end())
	{
		const QString path = temporary.filePath(STATISTICS_NAME);
		const QString& error = writeFile(path, itStatistics->second) ? importStatistics(path, rResult.exercises, bWrite) : tr("The files of %1 can't be copied.").arg(archive);
		if (!error.isEmpty())
		{
			return error;
		}
		rResult.bExercises = true;
		Players::completeProfiles(rResult.exercises.players, rResult.profiles);
	}

	if (bWrite && rResult.songCount>0)
	{
		if (importDirectory.isEmpty())
		{
			return tr("The songs of %1 can't be kept: the history of the songs is not open.").arg(archive);
		}

		// Each export keeps its folder: the scores of YARG are not merged, they are read together
		const QString name = QFileInfo(archive).completeBaseName();
		QString directory = QDir(importDirectory).filePath(name);
		for (int i=2; QFileInfo::exists(directory); ++i)
		{
			directory = QDir(importDirectory).filePath(QString("%1-%2").arg(name).arg(i));
		}
		if (!writeSongs(files, directory))
		{
			QDir(directory).removeRecursively();
			return tr("The songs of %1 can't be copied in %2.").arg(archive, QDir::toNativeSeparators(directory));
		}
		rResult.songDirectory = directory;
	}
	return QString();
}
