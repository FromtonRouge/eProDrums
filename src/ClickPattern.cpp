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
#include "ClickPattern.h"

#include <cctype>

bool ClickPattern::parse(const std::string& text, ClickPattern& rPattern)
{
	ClickPattern pattern;
	bool bGroup = false;
	for (char c : text)
	{
		c = char(std::toupper(static_cast<unsigned char>(c)));
		if (c==' ')
		{
			continue;
		}
		if (c=='(')
		{
			if (bGroup)
			{
				return false;
			}
			bGroup = true;
			pattern.beats.push_back(std::string());
		}
		else if (c==')')
		{
			if (!bGroup || pattern.beats.back().empty())
			{
				return false;
			}
			bGroup = false;
		}
		else if ((c>='A' && c<='D') || c=='.')
		{
			if (!bGroup)
			{
				pattern.beats.push_back(std::string());
			}
			pattern.beats.back() += c;
			if (int(pattern.beats.back().size())>MAX_DIVISION)
			{
				return false;
			}
		}
		else
		{
			return false;
		}
	}
	if (bGroup || pattern.beats.empty() || int(pattern.beats.size())>MAX_BEATS)
	{
		return false;
	}
	rPattern = pattern;
	return true;
}

std::string ClickPattern::toString() const
{
	std::string text;
	for (const std::string& beat : beats)
	{
		text += beat.size()==1 ? beat : "("+beat+")";
	}
	return text;
}

void ClickPattern::setBeatCount(int count)
{
	beats.resize(count, "B");
}

void ClickPattern::setDivision(int beat, int division)
{
	beats[beat].resize(division, 'C');
}

void ClickPattern::setDivision(int division)
{
	for (int beat=0; beat<int(beats.size()); ++beat)
	{
		setDivision(beat, division);
	}
}

int ClickPattern::getDivision() const
{
	for (const std::string& beat : beats)
	{
		if (beat.size()!=beats[0].size())
		{
			return 0;
		}
	}
	return beats.empty() ? 1 : int(beats[0].size());
}
