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

#include <atomic>
#include <functional>
#include <memory>
#include <string>
#include <vector>

/**
 * Sound output with a low latency. Everything is done in its own thread.
 */
class AudioOutput
{
public:
	/**
	 * Fill the next mono samples.
	 * @param time When the first sample will be heard, in nanoseconds (std::chrono::steady_clock)
	 */
	typedef std::function<void(float* pSamples, int count, int rate, long long time)> Render;

	/// Stereo outputs of a sound card: 1-2, 3-4... Most of the time there is only one
	struct Pairs
	{
		static constexpr int MAX = 8;

		float*	pSamples[MAX] = {};	///< Left and right samples, interleaved
		int		count = 0;

		Pairs() {}
		explicit Pairs(float* pStereo): count(1) {pSamples[0] = pStereo;}

		/// The first one if this output does not exist
		float* get(int pair) const {return pSamples[pair>0 && pair<count ? pair : 0];}
	};

	/// Adds samples to the outputs, after the mono ones. Called right after Render, from the same thread
	typedef std::function<void(const Pairs& pairs, int count, int rate)> StereoRender;

	/// Stereo output of the mono samples, called from the thread of the output
	typedef std::function<int()> MonoPair;
	typedef std::function<void(const std::string& error)> ErrorHandler;

	/// Creates the output of the default device
	typedef std::function<std::unique_ptr<AudioOutput>()> Factory;

public:
	virtual ~AudioOutput() {}

	/// Before start(): music on the two channels, over the mono samples
	void setStereoRender(const StereoRender& render) {_stereoRender = render;}

	/// Before start(): only used if there are several outputs
	void setMonoPair(const MonoPair& monoPair) {_monoPair = monoPair;}

	/// Both functions are called from the thread of the output
	virtual void start(const Render& render, const ErrorHandler& errorHandler) = 0;

	/// The functions are not called anymore when it returns
	virtual void stop() = 0;

	static std::unique_ptr<AudioOutput> create() {return route ? route() : factory();}

	/**
	 * Read a sound file (wav, flac or mp3).
	 * @param maxDuration In seconds, the end is cut
	 * @param channelCount Of the result: the samples of the channels are interleaved
	 */
	static bool decode(const void* pData, size_t size, int rate, double maxDuration, std::vector<float>& rSamples, int channelCount=1);

	/// Only replaced by the tests
	static Factory factory;

	/// Used instead of the default device while the sound program plays everything, see SoundProgram
	static Factory route;

	static constexpr int RATE = 48000;	///< Asked to the device

	/// Loudest samples of the default device, left and right. More than 1 is too loud. Set to 0 by the one who reads them
	static std::atomic<float> peaks[2];

	/// Keeps the loudest sample of each channel, from the thread of the sound
	static void measure(const float* pSamples, int count, int channelCount, std::atomic<float>* pPeaks);

	/// What a sound file is read from
	struct Source
	{
		std::function<size_t(void* pData, size_t size)>	read;	///< @return Bytes read
		std::function<bool(long long offset, int origin)>	seek;	///< origin: 0 from the beginning, 1 from the current place, 2 from the end
	};

	/**
	 * A long sound file read little by little (wav, flac or mp3): always in stereo, at RATE.
	 */
	class Stream
	{
	public:
		virtual ~Stream() {}

		/// @param frame From the beginning, a frame is one sample of each channel
		virtual bool seek(long long frame) = 0;

		/// @return Frames read, less than asked at the end of the file
		virtual int read(float* pSamples, int frameCount) = 0;
	};

	/// @return Null if the file is not a sound
	static std::unique_ptr<Stream> open(const Source& source);

	/**
	 * Changes the rate of interleaved samples, little by little.
	 */
	class Resampler
	{
	public:
		Resampler(int channelCount, int rateIn, int rateOut);
		~Resampler();

		/**
		 * @param rInCount Frames given, then frames used
		 * @return Frames written
		 */
		int process(const float* pIn, int& rInCount, float* pOut, int outCount);

		/// After a jump in the sound
		void reset();

	private:
		struct Data;
		std::unique_ptr<Data> _pData;
	};

protected:
	StereoRender _stereoRender;
	MonoPair _monoPair;
};
