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

#include "SongChart.h"

#include <QtCore/QString>

#include <vector>

/**
 * Words of a song, for the singer. They come from the files of the song on this computer, they are never copied.
 */
class SongLyrics
{
public:
	struct Syllable
	{
		double	time;		///< In s in the song
		QString	text;		///< With a space at the end of a word
		double	end;		///< Estimated if the file does not tell it
	};

	struct Line
	{
		double					begin;
		double					end;
		std::vector<Syllable>	syllables;

		QString getText() const;
	};

	SongLyrics() {}
	explicit SongLyrics(const SongChart& chart);

	bool isEmpty() const {return _lines.empty();}
	const std::vector<Line>& getLines() const {return _lines;}

	/// @return Index of the line which is sung at this time, or of the next one. The number of lines after the last one
	int findLine(double time) const;

	/// @return Without the signs of the game. @param rbJoined The next syllable is in the same word. Empty if there is nothing to read
	static QString clean(const QString& text, bool& rbJoined);

private:
	std::vector<Line> _lines;
};
