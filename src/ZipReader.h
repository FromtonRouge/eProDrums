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
#include <QtCore/QString>

#include <utility>
#include <vector>

/**
 * Reads a zip archive which is in memory: the files written by ZipWriter, or by the usual programs.
 * The archive comes from somewhere else: a file with a name which could be written out of a folder is refused.
 */
namespace ZipReader
{
	typedef std::vector<std::pair<QString, QByteArray>> Files;

	/**
	 * @param rFiles Path in the archive (the separator is /) and content, in the order of the archive. The folders are not given
	 * @param maxSize Of all the files together, in bytes
	 * @return Error message, empty if the whole archive is read
	 */
	QString read(const QByteArray& zip, Files& rFiles, qint64 maxSize=qint64(1024)*1024*1024);
}
