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
#include "SoundEngine.h"

#include <algorithm>
#include <cmath>

SoundEngine::SoundEngine(SoundLink& rLink):_rLink(rLink),
	_rate(SoundLink::RATE),
	_pInstrument(nullptr),
	_readMessages(rLink.messageCount.load()),
	_previousTime(0),
	_testPair(-1),
	_playedPair(-1),
	_testPosition(0)
{
	_rLink.setClock(0, 0);
	_rLink.consumed = _rLink.written.load(); // Written for the previous program
}

void SoundEngine::setRate(int rate)
{
	_rate = rate;
	_previousTime = 0;
	_pResampler.reset(rate==SoundLink::RATE ? nullptr : new AudioOutput::Resampler(SoundLink::CHANNELS, SoundLink::RATE, rate));
	_rLink.setClock(0, 0);
}

void SoundEngine::setInstrument(Instrument* pInstrument)
{
	std::lock_guard<std::mutex> lock(_mutex);
	_pInstrument = pInstrument;
	_readMessages = _rLink.messageCount.load();
}

void SoundEngine::render(float* pSamples, int count, int channelCount, long long time, long long now)
{
	playApplication(pSamples, count, channelCount, time);
	playInstrument(pSamples, count, channelCount, now);
	playTestSound(pSamples, count, channelCount);
	if (channelCount<=SoundLink::CHANNELS)
	{
		AudioOutput::measure(pSamples, count, channelCount, _rLink.peaks);
	}
	for (int i=0; i<count*channelCount; ++i)
	{
		pSamples[i] = std::min(1.f, std::max(-1.f, pSamples[i]));
	}
}

namespace
{
	/// The output can be the one of another sound card, with more channels
	int getChannel(int pair, int channelCount)
	{
		return pair>=0 && 2*pair+1<channelCount ? 2*pair : 0;
	}
}

void SoundEngine::playApplication(float* pSamples, int count, int channelCount, long long time)
{
	const int CHANNELS = SoundLink::CHANNELS;
	long long consumed = _rLink.consumed.load();
	_rLink.setClock(consumed, time);

	const int available = int(std::min<long long>(SoundLink::FRAMES, _rLink.written.load()-consumed));
	// The resampler takes a bit more or a bit less than this
	const int wanted = _pResampler ? int(std::ceil(double(count)*SoundLink::RATE/_rate))+1 : count;
	_rLink.blockFrames = wanted;
	int given = std::max(0, std::min(available, wanted));
	_input.resize(size_t(wanted)*size_t(CHANNELS));
	for (int i=0; i<given; ++i)
	{
		const float* pFrame = _rLink.samples+size_t((consumed+i)%SoundLink::FRAMES)*size_t(CHANNELS);
		std::copy(pFrame, pFrame+CHANNELS, _input.begin()+ptrdiff_t(i)*CHANNELS);
	}

	const float* pFrames = _input.data();
	int played = given;
	if (_pResampler)
	{
		_output.resize(size_t(count)*size_t(CHANNELS));
		played = _pResampler->process(_input.data(), given, _output.data(), count);
		pFrames = _output.data();
	}
	_rLink.consumed = consumed+given;

	for (int pair=0; pair<SoundLink::PAIRS; ++pair)
	{
		const int channel = getChannel(pair, channelCount);
		for (int i=0; i<played; ++i)
		{
			const float* pFrame = pFrames+ptrdiff_t(i)*CHANNELS+2*pair;
			float* pOutput = pSamples+ptrdiff_t(i)*channelCount+channel;
			pOutput[0] += channelCount>1 ? pFrame[0] : 0.5f*(pFrame[0]+pFrame[1]);
			if (channelCount>1)
			{
				pOutput[1] += pFrame[1];
			}
		}
	}
}

void SoundEngine::playInstrument(float* pSamples, int count, int channelCount, long long now)
{
	const long long previousTime = _previousTime;
	_previousTime = now;
	if (!_mutex.try_lock())
	{
		return; // The plugin is being changed
	}
	std::lock_guard<std::mutex> lock(_mutex, std::adopt_lock);
	if (!_pInstrument)
	{
		return;
	}

	// The hits since the last block keep the time between them
	struct Hit
	{
		int					offset;
		SoundLink::Message	message;
	};
	static thread_local std::vector<Hit> hits;
	hits.clear();
	SoundLink::Message message;
	const double length = previousTime>0 ? double(std::max(1LL, now-previousTime)) : 1;
	int lastOffset = 0;
	while (_rLink.receive(_readMessages, message))
	{
		const double position = previousTime>0 ? double(message.time-previousTime)/length : 0;
		lastOffset = std::max(lastOffset, int(std::min(1., std::max(0., position))*(count-1)));
		hits.push_back(Hit{lastOffset, message});
	}

	const float gain = _rLink.kitVolume.load();
	const int channel = getChannel(_rLink.kitPair.load(), channelCount);
	float peak = 0;
	size_t next = 0;
	for (int begin=0; begin<count;)
	{
		const int size = std::min(_pInstrument->getMaxBlock(), count-begin);
		for (; next<hits.size() && hits[next].offset<begin+size; ++next)
		{
			_pInstrument->send(hits[next].offset-begin, hits[next].message.status, hits[next].message.data1, hits[next].message.data2);
		}
		const float* const* pChannels = _pInstrument->process(size);
		if (pChannels && pChannels[0])
		{
			const float* pLeft = pChannels[0];
			const float* pRight = pChannels[1] ? pChannels[1] : pLeft;
			for (int i=0; i<size; ++i)
			{
				float* pOutput = pSamples+ptrdiff_t(begin+i)*channelCount+channel;
				const float left = gain*pLeft[i];
				const float right = gain*pRight[i];
				peak = std::max(peak, std::max(std::abs(left), std::abs(right)));
				pOutput[0] += channelCount>1 ? left : 0.5f*(left+right);
				if (channelCount>1)
				{
					pOutput[1] += right;
				}
			}
		}
		begin += size;
	}
	if (peak>_rLink.kitPeak.load())
	{
		_rLink.kitPeak = peak;
	}
}

void SoundEngine::playTestSound(float* pSamples, int count, int channelCount)
{
	const int pair = _testPair.exchange(-1);
	if (pair>=0)
	{
		_playedPair = pair;
		_testPosition = 0;
	}
	if (_playedPair<0)
	{
		return;
	}
	const double DURATION = 0.5;
	const int channel = getChannel(_playedPair, channelCount);
	for (int i=0; i<count && _playedPair>=0; ++i, ++_testPosition)
	{
		const double time = double(_testPosition)/_rate;
		const double envelope = std::min(1., time*200)*std::exp(-8*time);
		const float value = float(0.25*envelope*std::sin(2*3.14159265358979*880*time));
		for (int j=channel; j<std::min(channelCount, channel+2); ++j)
		{
			pSamples[ptrdiff_t(i)*channelCount+j] += value;
		}
		if (time>=DURATION)
		{
			_playedPair = -1;
		}
	}
}
