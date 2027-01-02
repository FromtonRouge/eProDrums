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
#include <QtCore/QStringList>

#include <array>
#include <vector>

/**
 * Sound of each pad, to hear the exercises for YARG. The files are read where they are, they are never copied.
 */
class DrumSamples
{
public:
	enum Strength
	{
		SOFT,
		NORMAL,
		ACCENT,
		STRENGTH_COUNT
	};

	/// In stereo, see OpusFile
	typedef std::vector<float> Sound;

	/// Computed sounds: always possible
	DrumSamples();

	/**
	 * @param path One of these:
	 * - a folder with the names of YARG (vel1pad0smp0) or with simple names (kick, snare, tom1, tom2, tom3, hihat, hihat open, ride, crash, with "soft", "light" or "accent" and a number at the end)
	 * - one long sound with a hit every 4 seconds: 3 strengths for each pad, in the order of the simple names
	 * The computed sounds are kept for the pads which are not found.
	 * @return Error message, empty if a sound is found
	 */
	QString load(const QString& path);

	/// @param pad See SongChart::Pad. @param turn The hits of a drummer are never twice the same: number of the hit
	const Sound& get(int pad, Strength strength, int turn) const;

	/// The games have only one hi-hat. Made from the hi-hat and from the crash if the user has no sound for it ("hihat open")
	const Sound& getOpenHiHat(Strength strength, int turn) const;

	/// A hit between the beats of a roll, on the snare or on a tom: softer and darker than a normal one. Made from the normal ones if there is no "light" sound
	const Sound& getLight(int pad, int turn) const;

	/// Pads whose sound was not found
	QStringList getMissing() const;

	/// Sound files which were read
	int getFileCount() const {return _fileCount;}

	/**
	 * Folder of the sounds of YARG on this computer, empty if it is not found. The folder chosen in the settings of the launcher of YARG is read too.
	 * @param shown Folder shown by the user, searched first: the one of the sounds, or a folder over it
	 */
	static QString findYarg(const QString& shown=QString());

	/// @return Folder with the sounds of YARG in this one, itself included. Empty if there is none
	static QString findSounds(const QString& directory);

	/// Folder where YARG is installed by its launcher, only changed by the tests
	static QString yargDirectory;

	/// File of the settings of the launcher of YARG, only changed by the tests
	static QString launcherSettings;

	/// In the order of the long sound
	static const std::vector<int>& getPads();
	static QString getFileName(int pad);

private:
	typedef std::array<std::vector<Sound>, STRENGTH_COUNT> PadSounds;

	bool loadLongSound(const QString& path);
	void createOpenHiHat();
	void createLight(int pad);

	std::array<PadSounds, 8>	_sounds;
	std::array<bool, 8>			_loaded;
	std::array<std::vector<Sound>, 8>	_light;	///< Empty for the other pads
	PadSounds					_openHiHat;
	bool						_bOpenHiHat;	///< It was found in a file
	int							_fileCount;		///< Of the last sounds loaded
};
