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
	typedef std::function<void(const std::string& error)> ErrorHandler;

	/// Creates the output of the default device
	typedef std::function<std::unique_ptr<AudioOutput>()> Factory;

public:
	virtual ~AudioOutput() {}

	/// Both functions are called from the thread of the output
	virtual void start(const Render& render, const ErrorHandler& errorHandler) = 0;

	/// The functions are not called anymore when it returns
	virtual void stop() = 0;

	static std::unique_ptr<AudioOutput> create() {return factory();}

	/**
	 * Read a sound file (wav, flac or mp3).
	 * @param maxDuration In seconds, the end is cut
	 * @param channelCount Of the result: the samples of the channels are interleaved
	 */
	static bool decode(const void* pData, size_t size, int rate, double maxDuration, std::vector<float>& rSamples, int channelCount=1);

	/// Only replaced by the tests
	static Factory factory;
};
