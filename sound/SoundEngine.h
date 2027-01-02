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
#include "SoundLink.h"

#include <atomic>
#include <functional>
#include <memory>
#include <mutex>
#include <vector>

/**
 * What is heard: the plugin played by the hits, and the sounds of eProDrums.
 */
class SoundEngine
{
public:
	/// The plugin, seen by the engine
	struct Instrument
	{
		virtual ~Instrument() {}
		virtual void send(int offset, int status, int data1, int data2) = 0;
		virtual const float* const* process(int count) = 0;
		virtual int getMaxBlock() const = 0;
	};

	explicit SoundEngine(SoundLink& rLink);

	/// Before a new device
	void setRate(int rate);

	/// Nothing is played by the previous one when it returns
	void setInstrument(Instrument* pInstrument);

	/// A short sound on one stereo output
	void playTest(int pair) {_testPair = pair;}

	/// See SoundDevice::Render
	void render(float* pSamples, int count, int channelCount, long long time, long long now);

private:
	void playApplication(float* pSamples, int count, int channelCount, long long time);
	void playInstrument(float* pSamples, int count, int channelCount, long long now);
	void playTestSound(float* pSamples, int count, int channelCount);

private:
	SoundLink&			_rLink;
	int					_rate;
	std::mutex			_mutex;				///< Only taken by the thread of the sound if it is free
	Instrument*			_pInstrument;
	std::uint32_t		_readMessages;
	long long			_previousTime;		///< Of the last render(), 0 for the first one
	std::unique_ptr<AudioOutput::Resampler> _pResampler;	///< Null at the rate of eProDrums
	std::vector<float>	_input;
	std::vector<float>	_output;
	std::atomic<int>	_testPair;			///< -1: nothing
	int					_playedPair;
	int					_testPosition;
};
