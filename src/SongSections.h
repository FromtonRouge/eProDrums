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
#include "SongChart.h"

#include <vector>

/**
 * Parts of a song named by its author (intro, verse, chorus...), in the bars of a score of this song.
 */
class SongSections
{
public:
	struct Section
	{
		int		measure;	///< First one in the performance, from 0
		int		end;		///< Measure after the last one
		QString	name;
	};

	static std::vector<Section> read(const SongChart& chart, const Score& score);
};
