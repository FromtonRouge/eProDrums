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
#include <QtCore/QDateTime>
#include <QtCore/QString>
#include <QtCore/QStringList>

#include <utility>
#include <vector>

/**
 * One file with everything needed to study on another computer what was played: sessions, results of the exercises, settings.
 */
namespace Export
{
	/// The player is not known, for example in a session
	const qint64 ANYBODY = -1;

	/// Session or result of an exercise: the user chooses the ones to export
	struct Item
	{
		QString		name;		///< In the archive
		QString		text;		///< For the user
		QDateTime	date;
		QByteArray	data;
		bool		bSelected;
		qint64		player = ANYBODY;	///< Who has played this result of an exercise
	};
	typedef std::vector<Item> List;

	/// Name in the archive and content
	typedef std::vector<std::pair<QString, QByteArray>> Files;

	/// Result of an exercise which is not saved
	struct Result
	{
		QString		title;
		QByteArray	data;
		qint64		player = ANYBODY;
	};

	/// Items selected by default: the ones of the last hours
	const int RECENT_HOURS = 12;

	/// The older sessions and the older results are not in the list
	const int MAX_FILES = 40;

	/**
	 * A file found twice, for example an automatic recording which was also saved by the user, is only once in the list.
	 * @return From the newest to the oldest, the last session is always selected
	 */
	List find(const QStringList& sessionDirs, const QString& exerciseDir, const std::vector<Result>& results, const QDateTime& now);

	/// The results of the other players are removed from the list
	void keepPlayers(List& rItems, const std::vector<qint64>& players);

	/**
	 * @param files Always written
	 * @param items Only the selected ones are written
	 * @return Error message, empty if the archive is written
	 */
	QString write(const QString& path, const Files& files, const List& items);
}
