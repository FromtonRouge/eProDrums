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

#include "AudioOutput.h"

#include <QtCore/QString>
#include <QtCore/QStringList>

#include <memory>
#include <vector>

/**
 * The sound of a song of YARG: one file for each instrument, read little by little and mixed without the drums.
 * Always in stereo at RATE, the samples of the two channels are interleaved. The files are only read.
 */
class SongAudio
{
public:
	static constexpr int RATE = AudioOutput::RATE;
	static constexpr int CHANNELS = 2;

	/// Sound files of a song
	struct Files
	{
		QStringList	paths;				///< Without the drums and the crowd. Empty if the song has no sound that can be read
		QStringList	drumPaths;			///< Files of the drums. Empty: the drums are in the music, they can't be removed
		double		delay = 0;			///< In s: the notes begin this time after the sound

		bool isEmpty() const {return paths.isEmpty();}
	};

	/// @param songPath Folder of the song, or song in one file (see SngFile). A package for Rock Band has no sound that can be read
	static Files find(const QString& songPath);

	SongAudio();
	~SongAudio();

	/// @return false if no file can be read
	bool open(const QStringList& paths);

	/// @param time In s from the beginning of the sound. Before it, there is silence
	void seek(double time);

	/// Always all the frames: silence before the beginning and after the end
	void read(float* pSamples, int frameCount);

	/// One sound file
	class Reader
	{
	public:
		virtual ~Reader() {}
		virtual int getRate() const = 0;
		virtual bool seek(long long frame) = 0;
		/// In stereo. @return Frames read, less than asked at the end
		virtual int read(float* pSamples, int frameCount) = 0;
	};

	/// @return Null if the file is not a sound: Ogg Vorbis, Opus, wav, flac or mp3
	static std::unique_ptr<Reader> openFile(const QString& path);

private:
	struct Track
	{
		std::unique_ptr<Reader>					pReader;
		std::unique_ptr<AudioOutput::Resampler>	pResampler;	///< Null if the file is at RATE
		std::vector<float>						input;		///< Read and not used yet by the resampler
		size_t									used = 0;	///< Frames of the input
		bool									bEnd = false;

		void seek(double time);
		void read(float* pSamples, int frameCount);
	};

	std::vector<Track>	_tracks;
	std::vector<float>	_buffer;
	long long			_silence;	///< Frames before the beginning of the sound
};
