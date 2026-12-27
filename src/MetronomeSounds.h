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

#include <QtCore/QString>

#include <memory>
#include <vector>

/**
 * Sound of one letter of the pattern of the metronome: a file, or a computed one.
 */
struct ClickSound
{
	typedef std::shared_ptr<const std::vector<float>> Samples;

	static const int MIN_GAIN = -40;
	static const int MAX_GAIN = 6;
	static const int MIN_FREQUENCY = 100;
	static const int MAX_FREQUENCY = 8000;

	ClickSound(int gain=0, int frequency=1000): gain(gain), frequency(frequency) {}

	/**
	 * Read the file (wav, flac or mp3), only the beginning if it is long.
	 * @param path Empty to use the frequency
	 * @return Error message, empty if there is no error. After an error the frequency is used, but the path is kept
	 */
	QString setFile(const QString& path);

	int gain;		///< In dB
	int frequency;	///< In Hz, not used with a file
	QString path;
	Samples samples;	///< null if there is no file
};

/**
 * Sounds of the metronome, inspired by the settings of Reaper.
 */
struct MetronomeSounds
{
	enum Shape
	{
		SHAPE_WOOD,
		SHAPE_SINE,
		SHAPE_TRIANGLE,
		SHAPE_SQUARE,
		SHAPE_COUNT
	};

	static const int COUNT = 4; ///< A, B, C and D
	static const int MIN_LENGTH = 5;
	static const int MAX_LENGTH = 200;

	/// Rate of the samples of the files
	static const int RATE = 48000;

	MetronomeSounds();

	/// @param position In samples since the beginning of the click
	float getSample(int sound, int position, int rate) const;

	/// @return In samples
	int getLength(int sound, int rate) const;

	ClickSound clicks[COUNT];
	int shape;
	int length; ///< Of the computed sounds, in ms
};
