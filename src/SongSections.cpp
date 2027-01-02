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

#include "SongSections.h"

#include <algorithm>

namespace
{
	const double EARLY(0.05);	///< A section is sometimes written a bit before its bar, in s
}

std::vector<SongSections::Section> SongSections::read(const SongChart& chart, const Score& score)
{
	std::vector<Section> sections;
	const std::vector<double>& times = score.getSong().times;
	if (times.size()<2 || int(times.size())!=score.getMeasureCount()+1)
	{
		return sections;
	}
	for (const SongChart::Section& section : chart.getSections())
	{
		if (section.time+EARLY>=times.back())
		{
			break;
		}
		const int measure = std::max(0, int(std::upper_bound(times.begin(), times.end()-1, section.time+EARLY)-times.begin())-1);
		if (!sections.empty() && sections.back().measure==measure)
		{
			sections.pop_back(); // Less than one bar
		}
		if (section.time+EARLY<times.front())
		{
			continue; // Before the score
		}
		if (!sections.empty())
		{
			sections.back().end = measure;
		}
		sections.push_back(Section{measure, score.getMeasureCount(), section.name});
	}
	return sections;
}
