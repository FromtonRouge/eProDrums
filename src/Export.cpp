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

#include "Export.h"
#include "ExercisePlayer.h"
#include "MidiSession.h"
#include "SongResult.h"
#include "ZipWriter.h"

#include <QtCore/QCoreApplication>
#include <QtCore/QDir>
#include <QtCore/QFile>
#include <QtCore/QFileInfo>
#include <QtCore/QJsonDocument>
#include <QtCore/QJsonObject>
#include <QtCore/QRegularExpression>
#include <QtCore/QSaveFile>

#include <algorithm>
#include <set>

namespace
{
	const char* const SESSION_FOLDER("Sessions/");
	const char* const EXERCISE_FOLDER("Exercises/");

	QString tr(const char* pText) {return QCoreApplication::translate("Export", pText);}

	/// Not renamed by the user
	bool isRecording(const QFileInfo& info)
	{
		static const QRegularExpression EXPRESSION("^auto-\\d{8}-\\d{6}\\.csv$");
		return EXPRESSION.match(info.fileName()).hasMatch();
	}

	QByteArray read(const QString& path)
	{
		QFile file(path);
		return file.open(QIODevice::ReadOnly) ? file.readAll() : QByteArray();
	}

	/// @return Empty if the file is not a session
	QString getSessionText(const QString& path)
	{
		MidiSession session;
		if (!session.load(path).isEmpty())
		{
			return QString();
		}
		const MidiSession::List& messages = session.getMessages();
		const int seconds = (messages.back().time-messages.front().time)/1000;
		QString text = tr("%1:%2, %3 hits").arg(seconds/60).arg(seconds%60, 2, 10, QChar('0')).arg(session.getHitCount());
		QStringList songs;
		std::map<QString, QStringList> results; // Of each song
		QString name;
		for (const MidiSession::Message& message : messages)
		{
			if (message.status!=MidiSession::STATUS_SONG || message.text.isEmpty())
			{
				continue;
			}
			SongResult result;
			if (message.data1!=MidiSession::SONG_RESULT)
			{
				name = message.text;
			}
			else if (SongResult::parse(message.text, result))
			{
				name = name.isEmpty() ? result.song : name; // YARG was on another computer without its folder
				results[name] << result.getPercentText();
			}
			if (!name.isEmpty() && !songs.contains(name))
			{
				songs << name;
			}
		}
		for (const QString& song : songs)
		{
			const std::map<QString, QStringList>::const_iterator it = results.find(song);
			text += ", "+song+(it==results.end() ? QString() : " ("+it->second.join(", ")+")");
		}
		return text;
	}

	/// @return Newest files first
	QFileInfoList getFiles(const QStringList& dirs, const QString& filter)
	{
		QFileInfoList files;
		std::set<QString> paths;
		for (const QString& dir : dirs)
		{
			const QFileInfoList& infos = dir.isEmpty() ? QFileInfoList() : QDir(dir).entryInfoList({filter}, QDir::Files);
			for (const QFileInfo& info : infos)
			{
				if (paths.insert(info.canonicalFilePath()).second)
				{
					files << info;
				}
			}
		}
		std::stable_sort(files.begin(), files.end(), [](const QFileInfo& a, const QFileInfo& b) {return a.lastModified()>b.lastModified();});
		return files;
	}

	/// @return Same name with a number if it is already used
	QString getUniqueName(const QString& name, std::set<QString>& rNames)
	{
		const int dot = int(name.lastIndexOf('.'));
		QString unique = name;
		for (int i=2; !rNames.insert(unique.toLower()).second; ++i)
		{
			unique = QString("%1 (%2)%3").arg(name.left(dot)).arg(i).arg(name.mid(dot));
		}
		return unique;
	}
}

Export::List Export::find(const QStringList& sessionDirs, const QString& exerciseDir, const std::vector<Result>& results, const QDateTime& now)
{
	List list;
	const auto isRecent = [&now](const QDateTime& date) {return date.secsTo(now)<RECENT_HOURS*3600;};

	// The names given by the user are better than the ones of the automatic recordings
	const QFileInfoList& sessions = getFiles(sessionDirs, "*.csv");
	for (const bool bRecording : {false, true})
	{
		int count = 0;
		for (const QFileInfo& info : sessions)
		{
			if (isRecording(info)!=bRecording || count>=MAX_FILES)
			{
				continue;
			}
			const QByteArray& data = read(info.filePath());
			if (std::any_of(list.begin(), list.end(), [&data](const Item& item) {return item.data==data;}))
			{
				continue;
			}
			const QString& text = getSessionText(info.filePath());
			if (!text.isEmpty())
			{
				list.push_back(Item{SESSION_FOLDER+info.fileName(), text, info.lastModified(), data, isRecent(info.lastModified())});
				++count;
			}
		}
	}
	const auto isOlder = [](const Item& a, const Item& b) {return a.date<b.date;};
	const List::iterator itLast = std::max_element(list.begin(), list.end(), isOlder);
	if (itLast!=list.end())
	{
		itLast->bSelected = true;
	}

	const QString& result = tr("result of an exercise");
	int count = 0;
	for (const QFileInfo& info : getFiles({exerciseDir}, "*.exercise"))
	{
		ExerciseTake take;
		const QByteArray& data = read(info.filePath());
		if (count<MAX_FILES && take.fromJson(QJsonDocument::fromJson(data).object()).isEmpty() && !take.isEmpty())
		{
			list.push_back(Item{EXERCISE_FOLDER+info.fileName(), result, info.lastModified(), data, isRecent(info.lastModified())});
			++count;
		}
	}
	for (const Result& file : results)
	{
		if (std::none_of(list.begin(), list.end(), [&file](const Item& item) {return item.data==file.data;}))
		{
			QString name = file.title;
			name.replace(QRegularExpression("[\\\\/:*?\"<>|\\x00-\\x1f]"), "-");
			list.push_back(Item{EXERCISE_FOLDER+(name.isEmpty() ? tr("Exercise") : name)+".exercise", result, now, file.data, true, file.player});
		}
	}

	std::stable_sort(list.begin(), list.end(), [&isOlder](const Item& a, const Item& b) {return isOlder(b, a);});
	std::set<QString> names;
	for (Item& rItem : list)
	{
		rItem.name = getUniqueName(rItem.name, names);
	}
	return list;
}

void Export::keepPlayers(List& rItems, const std::vector<qint64>& players)
{
	const auto isOther = [&players](const Item& item) {return item.player!=ANYBODY && std::find(players.begin(), players.end(), item.player)==players.end();};
	rItems.erase(std::remove_if(rItems.begin(), rItems.end(), isOther), rItems.end());
}

QString Export::write(const QString& path, const Files& files, const List& items)
{
	ZipWriter zip;
	const QDateTime& now = QDateTime::currentDateTime();
	for (const std::pair<QString, QByteArray>& file : files)
	{
		zip.add(file.first, file.second, now);
	}
	for (const Item& item : items)
	{
		if (item.bSelected)
		{
			zip.add(item.name, item.data, item.date);
		}
	}

	QSaveFile file(path);
	const QByteArray& data = zip.finish();
	return file.open(QIODevice::WriteOnly) && file.write(data)==data.size() && file.commit() ? QString() : file.errorString();
}
