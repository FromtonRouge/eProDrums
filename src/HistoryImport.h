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

#include "Players.h"
#include "Statistics.h"

#include <QtCore/QCoreApplication>
#include <QtCore/QJsonObject>
#include <QtCore/QString>
#include <QtCore/QStringList>

#include <functional>

/**
 * What was played on another computer is added to the history of this one: the attempts of the exercises, and the songs played in YARG.
 * It comes from a file written by Export Everything on the other computer. The same file can be given twice: what is already here is skipped.
 * The sessions, the settings and the drum kit of the export are not used: see ExportVisit to look at them.
 */
class HistoryImport
{
	Q_DECLARE_TR_FUNCTIONS(HistoryImport)

public:
	struct Result
	{
		QString				name;					///< Of the file
		bool				bExercises = false;		///< The export has statistics
		Statistics::Import	exercises;
		int					songCount = 0;			///< Songs played in YARG which are not known here
		int					knownSongCount = 0;
		std::vector<Players::Profile>	profiles;	///< Of YARG, in all the songs of the export
		std::vector<Players::Profile>	localProfiles;	///< In the songs which are already here
		std::vector<Players::Profile>	playedProfiles;	///< Only in the ones which were played on this computer, without the previous imports
		QString				songDirectory;			///< Where their scores, their replays and their notes are kept. Empty if nothing was copied

		/// Nothing to add
		bool isEmpty() const {return exercises.attemptCount==0 && exercises.doneCount==0 && songCount==0;}

		/// One sentence for each thing found
		QStringList getLines() const;
		QJsonObject toJson() const;
	};

	/// See Statistics::import()
	typedef std::function<QString(const QString& path, Statistics::Import& rImport, bool bWrite)> ImportStatistics;

	/**
	 * @param archive File written by Export Everything
	 * @param savedDirectories Where the songs played are already read, see YargListener::getSavedDirectories()
	 * @param importDirectory Where the songs of the other computers are kept, each export in its folder. It is one of the saved directories
	 * @param bWrite false to know what would be added, without any change
	 * @return Error message, empty if it is done
	 */
	static QString run(const QString& archive, const ImportStatistics& importStatistics, const QStringList& savedDirectories, const QString& importDirectory, Result& rResult, bool bWrite);

	/// @param edition Folder of the scores of a song, see SongResult::editionDirectory. @return true if it was played on another computer
	static bool isImported(const QString& edition, const QString& importDirectory);
};
