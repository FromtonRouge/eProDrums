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

#include <string>
#include <vector>

/**
 * Sounds of the clicks of a measure, one text per beat: "A", or "BCC" if the beat is divided in 3.
 * A letter is a sound (see MetronomeSounds), a dot is silent.
 */
struct ClickPattern
{
	static const int MAX_BEATS = 64;
	static const int MAX_DIVISION = 4;

	std::vector<std::string> beats;

	/**
	 * @param text For example "ABBB", or "A(BCC)B." with a divided beat and a silent one
	 * @return false if the text is wrong, rPattern is not changed
	 */
	static bool parse(const std::string& text, ClickPattern& rPattern);
	std::string toString() const;

	/// The new beats have the sound B
	void setBeatCount(int count);

	/// The new clicks have the sound C
	void setDivision(int beat, int division);
	void setDivision(int division);

	/// @return 0 if the beats are not divided in the same way
	int getDivision() const;
};
