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

#include <atomic>
#include <chrono>
#include <thread>
#include <vector>

/**
 * No sound: the test decides when the samples are computed.
 */
class FakeAudioOutput : public AudioOutput
{
public:
	FakeAudioOutput() {pInstance = this;}
	virtual ~FakeAudioOutput()
	{
		std::this_thread::sleep_for(std::chrono::milliseconds(closingDelay));
		FakeAudioOutput* pThis = this;
		pInstance.compare_exchange_strong(pThis, nullptr);
	}

	virtual void start(const Render& render, const ErrorHandler& errorHandler)
	{
		_render = render;
		_errorHandler = errorHandler;
	}

	virtual void stop() {}

	/// @param time See AudioOutput::Render
	void play(int count, long long time)
	{
		std::vector<float> samples(count);
		_render(samples.data(), count, RATE, time);
		if (_stereoRender)
		{
			for (float sample : samples) {mixed.insert(mixed.end(), 2, sample);} // As the real output: the clicks are already there
			float* pMixed = mixed.data()+mixed.size()-2*size_t(count);
			_stereoRender(Pairs(pMixed), count, RATE);
			for (size_t i=0; i<2*size_t(count); ++i) {music.push_back(pMixed[i]-samples[i/2]);}
		}
	}

	std::vector<float> music; ///< What the stereo function has added, left and right samples interleaved
	std::vector<float> mixed; ///< With the clicks

	void fail(const std::string& error) {_errorHandler(error);}

	std::atomic<int> closingDelay{0}; ///< In ms

	static inline std::atomic<FakeAudioOutput*> pInstance{nullptr}; ///< The last one

	/**
	 * Replaces the real device during a test.
	 */
	struct Installer
	{
		Installer(): previous(AudioOutput::factory)
		{
			AudioOutput::factory = []() {return std::unique_ptr<AudioOutput>(new FakeAudioOutput());};
		}
		~Installer() {AudioOutput::factory = previous;}

		const AudioOutput::Factory previous;
	};

private:
	Render _render;
	ErrorHandler _errorHandler;
};
