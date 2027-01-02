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

#include "Export.h"
#include "SongResult.h"

#include <QtCore/QByteArray>
#include <QtCore/QString>
#include <QtCore/QStringList>

#include <functional>
#include <vector>

/**
 * The songs of YARG which were played in the sessions of an export: what another computer needs to compute their reports.
 * In the archive, the folder Yarg is like the folder of the saved data of YARG, with one folder for each edition of the game:
 * the scores with only these songs, their replays, and their notes without the sound. Choose this folder in the settings of
 * eProDrums, page YARG, to have these songs in the tab Song.
 */
namespace YargExport
{
	/// In the archive
	extern const char* const FOLDER;

	/// What is exported for a song
	struct Song
	{
		QString	name;		///< "Name - Artist"
		bool	bReplay;	///< YARG has kept its replay
		bool	bNotes;		///< The song was found in the folders of YARG
	};

	/**
	 * @param sessions Contents of the files of the sessions
	 * @param directories Folders of the saved data of YARG, see YargListener::getSavedDirectories()
	 * @return The songs which were played until their end in these sessions and which are in the scores of YARG, the oldest one first
	 */
	std::vector<SongResult> findPlays(const std::vector<QByteArray>& sessions, const QStringList& directories);

	/// @return true if these two results are the ones of the same play: a result of a session has no date
	bool isSamePlay(const SongResult& a, const SongResult& b);

	/**
	 * Can be long: a song which is not known is searched in the folders of YARG. Nothing is changed in the files of YARG.
	 * @param findSong Folder or package of a song if it is already known, otherwise empty
	 * @param rSongs One for each play
	 * @param isExported The scores and the names of the other players are not in the file, even for the same song
	 * @return Files for Export::write()
	 */
	Export::Files create(const std::vector<SongResult>& plays, const std::function<QString(const SongResult&)>& findSong, std::vector<Song>& rSongs,
		const std::function<bool(const SongResult&)>& isExported=std::function<bool(const SongResult&)>());
}
