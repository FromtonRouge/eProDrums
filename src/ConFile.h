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
#include <QtCore/QStringList>

#include <vector>

/**
 * Package of songs for Rock Band on the Xbox 360 ("CON"), also used by YARG: a small disk with its own files. It is only read.
 */
class ConFile
{
public:
	explicit ConFile(const QString& path);

	/// @return false if it is not a package
	bool open();

	/// Notes of the songs, like "songs/title/title.mid"
	QStringList getMidiNames() const;

	/// @return Empty if this file does not exist, or is damaged
	QByteArray read(const QString& name);

	/**
	 * @param path A package, or a file in it: "C:/Songs/Title_rb3con/songs/title/title.mid"
	 * @param rName Name of the file in the package, empty for the package
	 * @return Path of the package, empty for the other files and for the folders
	 */
	static QString split(const QString& path, QString& rName);

private:
	struct Entry
	{
		QString	name;			///< With its folders
		bool	bDirectory;
		bool	bContiguous;	///< The blocks follow each other
		int		start;			///< First block
		int		size;			///< In bytes
	};

	qint64 getPosition(int block) const;
	int getNextBlock(int block);

	QFile				_file;
	int					_shift;		///< 1 if each table of the blocks is written twice
	std::vector<Entry>	_entries;
};
