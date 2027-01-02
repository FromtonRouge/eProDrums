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

#include <functional>

class QPrinter;

/**
 * One page for each musician: the order of the songs, their keys, their tempos and the notes.
 */
class RehearsalSheet
{
public:
	/// @param getSongKey See MusicKey, from the id of the song
	static QString createHtml(const SongHistory::Setlist& setlist, const std::function<int(const QString&)>& getSongKey);

	static void print(const QString& html, QPrinter& rPrinter);

	/// @return Error message, empty if the document is written
	static QString writePdf(const QString& html, const QString& title, const QString& path);
};
