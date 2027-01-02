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

#include "YargPlaylist.h"

#include <QtCore/QCoreApplication>
#include <QtCore/QDir>
#include <QtCore/QFile>
#include <QtCore/QJsonArray>
#include <QtCore/QJsonDocument>
#include <QtCore/QJsonObject>
#include <QtCore/QSaveFile>
#include <QtCore/QUuid>

namespace
{
	QString tr(const char* szText) {return QCoreApplication::translate("YargPlaylist", szText);}

	const char* const AUTHOR = "eProDrums";
}

QString YargPlaylist::getDirectory(const QString& edition) {return edition+"/playlists";}

QString YargPlaylist::getFileName(const SongHistory::Setlist& setlist) {return getFileName(setlist.name, setlist.id);}

QString YargPlaylist::getFileName(const QString& text, const QString& id)
{
	const int MAX_LENGTH = 20;
	QString name;
	for (const QChar c : text.left(MAX_LENGTH))
	{
		const char value = c.toLatin1();
		const bool bUsual = (value>='a' && value<='z') || (value>='A' && value<='Z') || (value>='0' && value<='9');
		name += bUsual ? c : QChar('_');
	}
	return QString("%1.%2.json").arg(name, id.left(8));
}

QStringList YargPlaylist::find(const QString& edition, const SongHistory::Setlist& setlist)
{
	QStringList paths;
	const QUuid id(setlist.id);
	const QDir dir(getDirectory(edition));
	for (const QString& name : dir.entryList({"*.json"}, QDir::Files))
	{
		QFile file(dir.filePath(name));
		if (id.isNull() || !file.open(QIODevice::ReadOnly))
		{
			continue;
		}
		const QJsonObject object = QJsonDocument::fromJson(file.readAll()).object();
		if (QUuid(object["Id"].toString())==id && object["Author"].toString()==AUTHOR)
		{
			paths << dir.filePath(name);
		}
	}
	return paths;
}

QString YargPlaylist::write(const QString& edition, const SongHistory::Setlist& setlist, int* pCount)
{
	QJsonArray songs;
	for (const SongHistory::Setlist::Item& item : setlist.items)
	{
		const QString checksum = QString::fromLatin1(item.checksum.toHex()).toUpper();
		if (!checksum.isEmpty() && !songs.contains(checksum)) // YARG does not accept the same song twice
		{
			songs.append(checksum);
		}
	}
	if (pCount)
	{
		*pCount = int(songs.size());
	}
	if (songs.isEmpty())
	{
		return tr("There is no song that YARG can find in this setlist. The checksum of the songs is only known with the last versions of YARG.");
	}
	if (edition.isEmpty() || !QFileInfo(edition).isDir())
	{
		return tr("The folder of YARG was not found.");
	}

	const QString directory = getDirectory(edition);
	QDir().mkpath(directory);
	const QString path = directory+"/"+getFileName(setlist);
	const QStringList oldPaths = find(edition, setlist);
	if (QFileInfo::exists(path) && !oldPaths.contains(path))
	{
		return tr("Another playlist has this file: %1").arg(QDir::toNativeSeparators(path));
	}
	QSaveFile file(path);
	const QByteArray data = QJsonDocument(QJsonObject{{"Name", setlist.name}, {"Author", AUTHOR}, {"Id", setlist.id}, {"SongHashes", songs}, {"Ephemeral", false}, {"Count", songs.size()}}).toJson();
	if (!file.open(QIODevice::WriteOnly) || file.write(data)!=data.size() || !file.commit())
	{
		return tr("The playlist can't be written in %1: %2").arg(QDir::toNativeSeparators(directory), file.errorString());
	}
	for (const QString& oldPath : oldPaths)
	{
		if (QFileInfo(oldPath)!=QFileInfo(path))
		{
			QFile::remove(oldPath);
		}
	}
	return QString();
}

QString YargPlaylist::remove(const QString& edition, const SongHistory::Setlist& setlist)
{
	for (const QString& path : find(edition, setlist))
	{
		QFile file(path);
		if (!file.remove())
		{
			return tr("The playlist can't be removed from YARG: %1").arg(file.errorString());
		}
	}
	return QString();
}
