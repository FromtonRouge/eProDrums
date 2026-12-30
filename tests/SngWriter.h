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

#include <QtCore/QByteArray>
#include <QtCore/QFile>
#include <QtCore/QString>

#include <utility>
#include <vector>

/**
 * Writes a song in one file, as SngFile reads it: the tests make their own songs.
 */
namespace SngWriter
{
	inline QByteArray toNumber(quint64 value, int size)
	{
		QByteArray data;
		for (int i=0; i<size; ++i)
		{
			data += char(quint8(value>>(8*i)));
		}
		return data;
	}

	/// @param texts Lines of song.ini. @param files With their names as they are written, in any case
	inline QByteArray write(const std::vector<std::pair<QString, QString>>& texts, const std::vector<std::pair<QString, QByteArray>>& files)
	{
		QByteArray keys;
		for (int i=0; i<16; ++i)
		{
			keys += char(37*i+11);
		}
		QByteArray lines = toNumber(texts.size(), 8);
		for (const auto& rText : texts)
		{
			lines += toNumber(quint64(rText.first.toUtf8().size()), 4)+rText.first.toUtf8()+toNumber(quint64(rText.second.toUtf8().size()), 4)+rText.second.toUtf8();
		}
		qint64 listSize = 8;
		qint64 dataSize = 0;
		for (const auto& rFile : files)
		{
			listSize += 1+rFile.first.toUtf8().size()+16;
			dataSize += rFile.second.size();
		}
		QByteArray data = QByteArray("SNGPKG")+toNumber(1, 4)+keys+toNumber(quint64(lines.size()), 8)+lines+toNumber(quint64(listSize), 8)+toNumber(files.size(), 8);
		qint64 position = data.size()+listSize-8+8; // After the list and the size of the files
		for (const auto& rFile : files)
		{
			data += toNumber(quint64(rFile.first.toUtf8().size()), 1)+rFile.first.toUtf8()+toNumber(quint64(rFile.second.size()), 8)+toNumber(quint64(position), 8);
			position += rFile.second.size();
		}
		data += toNumber(quint64(dataSize), 8);
		for (const auto& rFile : files)
		{
			QByteArray masked = rFile.second;
			for (qsizetype i=0; i<masked.size(); ++i)
			{
				masked[i] = char(quint8(masked[i])^quint8(keys[i%16])^quint8(i));
			}
			data += masked;
		}
		return data;
	}

	inline bool save(const QString& path, const std::vector<std::pair<QString, QString>>& texts, const std::vector<std::pair<QString, QByteArray>>& files)
	{
		const QByteArray& data = write(texts, files);
		QFile file(path);
		return file.open(QIODevice::WriteOnly) && file.write(data)==data.size();
	}
}
