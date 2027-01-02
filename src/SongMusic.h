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

#include "SongAudio.h"
#include "SoundMixer.h"

#include <QtCore/QStringList>

#include <atomic>
#include <condition_variable>
#include <memory>
#include <mutex>
#include <thread>
#include <vector>

namespace RubberBand
{
	class RubberBandStretcher;
}

/**
 * Music of a song played behind an exercise: some bars, repeated, slower or faster at the same pitch, or in another key.
 * The drums of the song have their own volume: without them, or to hear what the drummer plays.
 * The files are read and stretched in another thread, a bit before they are heard. The thread of the sound only copies samples.
 */
class SongMusic
{
public:
	static constexpr int RATE = SongAudio::RATE;
	static constexpr int MAX_KEY = 12;

	/// What is played. The times are in s
	struct Plan
	{
		QStringList	paths;			///< Sound files without the drums, see SongAudio::Files
		QStringList	drumPaths;		///< The ones of the drums, can be empty
		double		delay = 0;		///< See SongAudio::Files
		double		begin = 0;		///< In the song: beginning of the first bar
		double		end = 0;		///< End of the last bar
		double		speed = 1;		///< 1: as in the song, 0.5: twice slower
		double		count = 0;		///< Time of the exercise before the first bar: the music before this bar is heard
		int			passCount = 1;	///< Times the bars are played, 0: until the end
		double		gap = 0;		///< Time of the exercise between two passes: there are only the clicks
		int			key = 0;		///< In semitones, from -MAX_KEY to MAX_KEY. The files of the drums do not change

		/// Time of the exercise for the bars
		double getPassDuration() const {return (end-begin)/speed;}

		/// Files with the same volume in the mixer
		struct Part
		{
			int			channel;	///< See SoundMixer::Channel
			QStringList	paths;
		};
		std::vector<Part> getParts() const;
	};

	/**
	 * The samples in the order of the exercise, without any thread.
	 */
	class Generator
	{
	public:
		explicit Generator(const Plan& plan);
		~Generator();

		/// false if no sound file can be read: there is only silence
		bool isOpen() const {return _bOpen;}

		/**
		 * The next frames, from the first click of the exercise. Left and right samples are interleaved.
		 * @param pDrums Same thing for the drums of the song: silence if they have no file
		 */
		void read(float* pMusic, float* pDrums, int frameCount);

		/// Same thing for each part of the plan, interleaved
		void readParts(const std::vector<float*>& parts, int frameCount);
		const std::vector<Plan::Part>& getParts() const {return _parts;}

		/// The next frame is this one, or one just after it. @return It
		long long seek(long long frame);

	private:
		/// One part
		struct Stream
		{
			Stream();
			~Stream();
			bool open(const Plan::Part& part, double speed, int key);
			void start(double time);
			void read(float* pSamples, int frameCount);

			SongAudio			audio;
			bool				bOpen = false;
			std::unique_ptr<RubberBand::RubberBandStretcher> pStretcher;	///< Null at the speed of the song
			long long			discard = 0;	///< First frames of the stretcher which are not played
			std::vector<float>	input;
			std::vector<float>	channels[SongAudio::CHANNELS];
		};

		long long getPassBegin(int pass) const;	///< The count is in the first one
		long long getPassEnd(int pass) const;
		double getTime(int pass, long long frame) const;
		void fillEnd(int frameCount, bool bLast);

		Plan		_plan;
		std::vector<Plan::Part>	_parts;
		std::vector<std::unique_ptr<Stream>> _streams;	///< One for each part
		bool		_bOpen;
		long long	_frame;		///< The next one
		int			_pass;
		bool		_bStarted;	///< The sound of the current pass
		long long	_soundBegin;	///< Frame where the sound comes after a silence
		std::vector<std::vector<float>> _end;	///< Last frames of the current pass, for each part
	};

	/// The files are opened in the other thread
	explicit SongMusic(const Plan& plan, const std::shared_ptr<const SoundMixer::Levels>& pLevels=std::make_shared<SoundMixer::Levels>());
	~SongMusic();

	/// Adds the music. From the thread of the sound, see Metronome::Companion
	void render(const AudioOutput::Pairs& pairs, int count, long long position);

	/// @param volume From 0 to 1
	void setVolume(double volume) {_volume = float(volume);}

	/// Volume of the drums of the song, from 0 to 1. Nothing is heard if they have no file
	void setDrumsVolume(double volume) {_drumsVolume = float(volume);}

	/// For the tests. @return false if the music of this position is not ready after this time, in ms
	bool waitFor(long long position, int timeout) const;

private:
	SongMusic(const SongMusic&);
	SongMusic& operator=(const SongMusic&);

	void run();

	static const long long CAPACITY = 1<<17; ///< In frames: more than 2 s

	const Plan				_plan;
	const std::vector<Plan::Part> _parts;
	const size_t			_slot;		///< Samples of a frame in the ring
	const std::shared_ptr<const SoundMixer::Levels> _pLevels;
	std::vector<float>		_ring;
	std::atomic<long long>	_written;	///< Frames from the first click
	std::atomic<long long>	_consumed;
	std::atomic<float>		_volume;
	std::atomic<float>		_drumsVolume;
	std::atomic<bool>		_bStop;
	std::mutex				_mutex;
	std::condition_variable	_condition;
	std::thread				_thread;
};
