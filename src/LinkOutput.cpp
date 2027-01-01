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
#include "LinkOutput.h"

#include <algorithm>
#include <chrono>

namespace
{
	const int BLOCK = 240;						// In frames: 5 ms
	const int LEAD = 2400;						// Written before they are played, at least: this thread can be late
	const int USUAL_BLOCK = 1200;				// In frames. Bigger than this, a block needs more
	const long long SILENT_TIME = 300000000;	// In ns: without any news after this time, the sound program is stopped
	const int WAIT = 3;							// In ms
}

class LinkWriter::Output : public AudioOutput
{
public:
	Output(const std::shared_ptr<LinkWriter>& pWriter, const MonoPair& monoPair): _pWriter(pWriter), _bStarted(false)
	{
		setMonoPair(monoPair);
	}
	~Output() override {stop();}

	void start(const Render& render, const ErrorHandler&) override
	{
		stop();
		_render = render;
		_bStarted = true;
		_pWriter->add(this);
	}

	void stop() override
	{
		if (_bStarted)
		{
			_bStarted = false;
			_pWriter->remove(this);
		}
	}

	void render(const Pairs& pairs, std::vector<float>& rMono, int count, long long time)
	{
		std::fill(rMono.begin(), rMono.end(), 0.f);
		_render(rMono.data(), count, SoundLink::RATE, time);
		float* pSamples = pairs.get(_monoPair ? _monoPair() : 0);
		for (int i=0; i<count; ++i)
		{
			pSamples[2*i] += rMono[size_t(i)];
			pSamples[2*i+1] += rMono[size_t(i)];
		}
		if (_stereoRender)
		{
			_stereoRender(pairs, count, SoundLink::RATE);
		}
	}

private:
	std::shared_ptr<LinkWriter>	_pWriter;
	Render						_render;
	bool						_bStarted;
};

LinkWriter::LinkWriter(const std::shared_ptr<SoundLink>& pLink):_pLink(pLink),
	_bStop(false),
	_mono(size_t(BLOCK))
{
	for (std::vector<float>& rPair : _pairs)
	{
		rPair.resize(size_t(BLOCK)*2);
	}
	_thread = std::thread([this]() {run();});
}

LinkWriter::~LinkWriter()
{
	{
		std::lock_guard<std::mutex> lock(_stopMutex);
		_bStop = true;
	}
	_stopCondition.notify_all();
	_thread.join();
}

std::unique_ptr<AudioOutput> LinkWriter::createOutput(const std::shared_ptr<LinkWriter>& pWriter, const AudioOutput::MonoPair& monoPair)
{
	return std::unique_ptr<AudioOutput>(new Output(pWriter, monoPair));
}

void LinkWriter::add(Output* pOutput)
{
	std::lock_guard<std::mutex> lock(_mutex);
	_outputs.push_back(pOutput);
}

void LinkWriter::remove(Output* pOutput)
{
	std::lock_guard<std::mutex> lock(_mutex);
	_outputs.erase(std::remove(_outputs.begin(), _outputs.end(), pOutput), _outputs.end());
}

long long LinkWriter::getNow()
{
	return std::chrono::duration_cast<std::chrono::nanoseconds>(std::chrono::steady_clock::now().time_since_epoch()).count();
}

void LinkWriter::run()
{
	const long long LENGTH = 1000000000LL*BLOCK/SoundLink::RATE;
	const long long LEAD_TIME = 1000000000LL*LEAD/SoundLink::RATE;
	std::uint32_t sequence = _pLink->clockSequence;
	long long newsTime = getNow();
	long long silentTime = 0; // When the next block would be heard, 0 if the sound program answers
	while (true)
	{
		const long long now = getNow();
		const std::uint32_t newSequence = _pLink->clockSequence;
		if (newSequence!=sequence)
		{
			sequence = newSequence;
			newsTime = now;
			silentTime = 0;
		}
		if (now-newsTime<SILENT_TIME && _pLink->getTime(_pLink->written)!=0)
		{
			const int lead = LEAD+std::max(0, _pLink->blockFrames-USUAL_BLOCK);
			while (_pLink->written-_pLink->consumed<lead && _pLink->getRoom()>=BLOCK)
			{
				write(_pLink->getTime(_pLink->written), false);
			}
		}
		else
		{
			silentTime = silentTime==0 ? now+LEAD_TIME : silentTime;
			for (; silentTime<now+LEAD_TIME; silentTime+=LENGTH)
			{
				write(silentTime, true);
			}
		}

		std::unique_lock<std::mutex> lock(_stopMutex);
		if (_stopCondition.wait_for(lock, std::chrono::milliseconds(WAIT), [this]() {return _bStop;}))
		{
			return;
		}
	}
}

/// @param bLost Nobody hears it
void LinkWriter::write(long long time, bool bLost)
{
	AudioOutput::Pairs pairs;
	pairs.count = SoundLink::PAIRS;
	for (int i=0; i<SoundLink::PAIRS; ++i)
	{
		std::fill(_pairs[i].begin(), _pairs[i].end(), 0.f);
		pairs.pSamples[i] = _pairs[i].data();
	}
	{
		std::lock_guard<std::mutex> lock(_mutex);
		for (Output* pOutput : _outputs)
		{
			pOutput->render(pairs, _mono, BLOCK, time);
		}
	}
	if (bLost)
	{
		return;
	}
	const long long written = _pLink->written;
	for (int i=0; i<BLOCK; ++i)
	{
		float* pFrame = _pLink->samples+size_t((written+i)%SoundLink::FRAMES)*SoundLink::CHANNELS;
		for (int pair=0; pair<SoundLink::PAIRS; ++pair)
		{
			pFrame[2*pair] = _pairs[pair][size_t(i)*2];
			pFrame[2*pair+1] = _pairs[pair][size_t(i)*2+1];
		}
	}
	_pLink->written = written+BLOCK;
}
