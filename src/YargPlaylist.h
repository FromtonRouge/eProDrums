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

#include "SongHistory.h"

#include <QtCore/QString>
#include <QtCore/QStringList>

/**
 * A setlist written as a playlist of YARG, which reads these files when it starts. The favorites and the other playlists are never changed.
 */
namespace YargPlaylist
{
	/// Folder of the playlists, in the one of an edition of YARG
	QString getDirectory(const QString& edition);

	/// Same name as if YARG had created it
	QString getFileName(const QString& name, const QString& id);
	QString getFileName(const SongHistory::Setlist& setlist);

	/// @return Files of this setlist, more than one if its name has changed
	QStringList find(const QString& edition, const SongHistory::Setlist& setlist);

	/**
	 * The previous version of this playlist is replaced. The songs without a checksum are not written.
	 * @param pCount Songs in the playlist
	 * @return Error message, empty if it is written
	 */
	QString write(const QString& edition, const SongHistory::Setlist& setlist, int* pCount=nullptr);

	/// @return Error message, empty if YARG does not have this playlist anymore
	QString remove(const QString& edition, const SongHistory::Setlist& setlist);
}
