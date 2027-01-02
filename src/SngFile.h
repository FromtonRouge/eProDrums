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
#include <QtCore/QIODevice>
#include <QtCore/QString>
#include <QtCore/QStringList>

#include <map>
#include <memory>
#include <utility>
#include <vector>

/**
 * Song of YARG or of Clone Hero in one file (".sng"): the files of a song folder one after the other, and the lines of song.ini in its header.
 * It is only read. See https://github.com/mdsitton/SngFileFormat
 */
class SngFile
{
public:
	static const qint64 MAX_SIZE = 100*1024*1024;

	explicit SngFile(const QString& path);

	/// @return false if it is not a song
	bool open();

	/// In lower case: this is how they are looked for
	QStringList getNames() const;

	bool contains(const QString& name) const {return _entries.count(name.toLower())!=0;}

	/// @return "notes.mid", "notes.midi" or "notes.chart", in the order of YARG. Empty without notes
	QString findNotes() const;

	/// @return Empty if this file does not exist, or is larger than maxSize
	QByteArray read(const QString& name, qint64 maxSize = MAX_SIZE);

	/// @return The header as the text of a song.ini
	QString getIni() const;

	/// @return A file of the song, opened to be read from any place. Null if it does not exist
	std::unique_ptr<QIODevice> openFile(const QString& name) const;

	/// @return true for a file whose name ends with ".sng"
	static bool isSong(const QString& path);

	/**
	 * @param path A song, or a file in it: "C:/Songs/Title.sng/guitar.opus"
	 * @param rName Name of the file in the song, empty for the song
	 * @return Path of the song, empty for the other files and for the folders
	 */
	static QString split(const QString& path, QString& rName);

	/// @return A usual file, or a file in a song, opened to be read. Null if it does not exist
	static std::unique_ptr<QIODevice> openDevice(const QString& path);

private:
	struct Entry
	{
		qint64	position;	///< In the file of the song
		qint64	size;
	};

	QFile										_file;
	QByteArray									_keys;		///< The files are masked with them
	std::vector<std::pair<QString, QString>>	_texts;		///< Lines of song.ini
	std::map<QString, Entry>					_entries;	///< By name in lower case
};
