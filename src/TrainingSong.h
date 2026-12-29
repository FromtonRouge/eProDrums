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

#include "SongPassage.h"
#include "SongPattern.h"

#include <QtCore/QByteArray>
#include <QtCore/QString>

#include <functional>
#include <utility>
#include <vector>

class DrumSamples;

/**
 * A song for YARG made with the patterns of the user: song.ini, notes.mid, and one sound file for each part of the drum kit.
 */
namespace TrainingSong
{
	const int MIN_TEMPO = 50;
	const int MAX_TEMPO = 200;
	const int MAX_FILLS = 16;

	struct Options
	{
		QString								title;
		int									tempo = 90;
		std::vector<SongPattern>			patterns;		///< Each one comes in a groove
		std::vector<std::pair<int, int>>	confusions;		///< Pads that the user mixes up: they are often in the fills
		int									fillCount = 8;	///< Short fills to read
		unsigned int						seed = 1;		///< Other fills with another number
	};

	struct Section
	{
		QString								name;
		std::vector<SongPassage::PatternBar>	bars;
	};
	std::vector<Section> createSections(const Options& options);

	/// Drums for all the drum kits with 4 lanes, and the names of the sections
	QByteArray createMidi(const std::vector<Section>& sections, int tempo);

	struct Result
	{
		QString	directory;
		int		noteCount = 0;
		double	length = 0;		///< In s
	};

	/**
	 * It takes some seconds: not in the thread of the windows.
	 * @param directory A new folder is created in it, nothing is replaced
	 * @param progress From 0 to 100
	 * @return Error message, empty if the song is written
	 */
	QString write(const Options& options, const DrumSamples& samples, const QString& directory, Result& rResult, const std::function<void(int)>& progress=std::function<void(int)>());
}
