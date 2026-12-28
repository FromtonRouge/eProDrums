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

#include "Score.h"

/**
 * Scores already drawn by LilyPond on this computer: it needs about two seconds for each one. The exercises only contain the
 * LilyPond text, everything here can be deleted.
 */
class ScoreCache
{
public:
	/// The folder of eProDrums is used by default
	static void setDirectory(const QString& path);

	/// @param rScore With its text, its title and its instructions. The drawing is added
	/// @return false if this score is not drawn yet, or with another version of eProDrums
	static bool read(Score& rScore);

	/// @return true if this score is already drawn, without reading it
	static bool contains(const Score& score);

	static void write(const Score& score);

private:
	static QString getDirectory();
	static QString getFileName(const Score& score);
};
