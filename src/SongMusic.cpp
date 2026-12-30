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

#include "SongMusic.h"

#include <rubberband/RubberBandStretcher.h>

#include <algorithm>
#include <chrono>
#include <cmath>

namespace
{
	const int BLOCK = 1024;				// Frames made at once
	const long long FADE = 720;			// 15 ms: no click at the beginning and at the end of the bars
	const double SAME_SPEED = 1e-6;
	const int CHANNELS = SongAudio::CHANNELS;
	const int SLOT = 2*CHANNELS;		// Samples of a frame in the ring: the music, then the drums
}

SongMusic::Generator::Stream::Stream()
{
}

SongMusic::Generator::Stream::~Stream()
{
}

bool SongMusic::Generator::Stream::open(const QStringList& paths, double speed)
{
	bOpen = !paths.isEmpty() && audio.open(paths);
	if (bOpen && std::abs(speed-1)>SAME_SPEED)
	{
		using RubberBand::RubberBandStretcher;
		const RubberBandStretcher::Options options = RubberBandStretcher::OptionProcessRealTime | RubberBandStretcher::OptionEngineFiner | RubberBandStretcher::OptionChannelsTogether;
		pStretcher.reset(new RubberBandStretcher(size_t(RATE), size_t(CHANNELS), options, 1/speed, 1.));
	}
	return bOpen;
}

/// @param time In the sound files
void SongMusic::Generator::Stream::start(double time)
{
	if (!bOpen)
	{
		return;
	}
	if (!pStretcher)
	{
		audio.seek(time);
		return;
	}

	// The stretcher needs some sound before the first frame, and gives it back late: the real sound of the song is better than silence
	pStretcher->reset();
	discard = (long long)(pStretcher->getStartDelay());
	audio.seek(time-double(pStretcher->getPreferredStartPad())/RATE);
}

void SongMusic::Generator::Stream::read(float* pSamples, int frameCount)
{
	if (!bOpen)
	{
		std::fill(pSamples, pSamples+size_t(frameCount)*CHANNELS, 0.f);
		return;
	}
	if (!pStretcher)
	{
		audio.read(pSamples, frameCount);
		return;
	}
	while (frameCount>0)
	{
		const int available = pStretcher->available();
		if (available<=0)
		{
			const int count = int(std::clamp<size_t>(pStretcher->getSamplesRequired(), 256, BLOCK));
			input.resize(size_t(count)*CHANNELS);
			audio.read(input.data(), count);
			for (int channel=0; channel<CHANNELS; ++channel)
			{
				channels[channel].resize(size_t(count));
				for (int i=0; i<count; ++i)
				{
					channels[channel][size_t(i)] = input[size_t(i)*CHANNELS+channel];
				}
			}
			const float* const inputs[CHANNELS] = {channels[0].data(), channels[1].data()};
			pStretcher->process(inputs, size_t(count), false);
			continue;
		}
		const int count = int(std::min<long long>(std::min(available, BLOCK), discard>0 ? discard : frameCount));
		for (int channel=0; channel<CHANNELS; ++channel)
		{
			channels[channel].resize(size_t(count));
		}
		float* const outputs[CHANNELS] = {channels[0].data(), channels[1].data()};
		const int retrieved = int(pStretcher->retrieve(outputs, size_t(count)));
		if (discard>0)
		{
			discard -= retrieved;
			continue;
		}
		for (int i=0; i<retrieved; ++i)
		{
			pSamples[2*i] = channels[0][size_t(i)];
			pSamples[2*i+1] = channels[1][size_t(i)];
		}
		pSamples += size_t(retrieved)*CHANNELS;
		frameCount -= retrieved;
	}
}

SongMusic::Generator::Generator(const Plan& plan):
	_plan(plan),
	_bOpen(false),
	_frame(0),
	_pass(0),
	_bStarted(false)
{
	_bOpen = _plan.speed>0 && _plan.end>_plan.begin && _music.open(_plan.paths, _plan.speed);
	if (_bOpen)
	{
		_drums.open(_plan.drumPaths, _plan.speed);
	}
}

SongMusic::Generator::~Generator()
{
}

/// Rounded once from the beginning: the passes never drift from the clicks
long long SongMusic::Generator::getPassEnd(int pass) const
{
	return std::llround((_plan.count+(pass+1)*_plan.getPassDuration())*RATE);
}

/// In the sound files, for a frame of a pass
double SongMusic::Generator::getTime(int pass, long long frame) const
{
	const long long begin = pass==0 ? 0 : getPassEnd(pass-1);
	return _plan.begin+_plan.delay-(pass==0 ? _plan.count*_plan.speed : 0)+double(frame-begin)/RATE*_plan.speed;
}

/**
 * The last frames of a pass: the bars are left little by little while the sound just before their beginning comes.
 * The first note of the next pass is then complete. At the very end, the sound only fades.
 */
void SongMusic::Generator::fillEnd(int frameCount, bool bLast)
{
	Stream* const streams[] = {&_music, &_drums};
	for (int i=0; i<2; ++i)
	{
		_end[i].resize(size_t(frameCount)*CHANNELS);
		streams[i]->read(_end[i].data(), frameCount);
	}
	if (!bLast)
	{
		const double time = getTime(_pass+1, getPassEnd(_pass)-frameCount);
		_music.start(time);
		_drums.start(time);
	}
	std::vector<float> next(size_t(frameCount)*CHANNELS);
	for (int i=0; i<2; ++i)
	{
		if (!bLast)
		{
			streams[i]->read(next.data(), frameCount);
		}
		for (int frame=0; frame<frameCount; ++frame)
		{
			const float gain = float(frame+1)/frameCount;
			for (int channel=0; channel<CHANNELS; ++channel)
			{
				const size_t index = size_t(frame)*CHANNELS+channel;
				_end[i][index] = _end[i][index]*(1-gain)+next[index]*gain;
			}
		}
	}
}

void SongMusic::Generator::read(float* pMusic, float* pDrums, int frameCount)
{
	while (frameCount>0)
	{
		if (!_bOpen || (_plan.passCount>0 && _pass>=_plan.passCount))
		{
			std::fill(pMusic, pMusic+size_t(frameCount)*CHANNELS, 0.f);
			std::fill(pDrums, pDrums+size_t(frameCount)*CHANNELS, 0.f);
			_frame += frameCount;
			return;
		}
		const long long begin = _pass==0 ? 0 : getPassEnd(_pass-1);
		const long long end = getPassEnd(_pass);
		if (_frame>=end)
		{
			++_pass; // Its sound is already started by the end of the pass before
			continue;
		}
		if (!_bStarted)
		{
			// The first pass begins with the music before the bars, during the count
			_bStarted = true;
			_music.start(getTime(0, 0));
			_drums.start(getTime(0, 0));
		}
		const long long fade = std::max(begin, end-FADE);
		int count = 0;
		if (_frame<fade)
		{
			count = int(std::min<long long>(frameCount, fade-_frame));
			_music.read(pMusic, count);
			_drums.read(pDrums, count);
			for (int i=0; _frame+i<FADE && i<count; ++i) // No click when the sound comes
			{
				const float gain = float(_frame+i)/FADE;
				for (float* pSamples : {pMusic, pDrums})
				{
					pSamples[2*i] *= gain;
					pSamples[2*i+1] *= gain;
				}
			}
		}
		else
		{
			if (_frame==fade)
			{
				fillEnd(int(end-fade), _plan.passCount>0 && _pass+1>=_plan.passCount);
			}
			count = int(std::min<long long>(frameCount, end-_frame));
			const size_t first = size_t(_frame-fade)*CHANNELS;
			std::copy(_end[0].begin()+first, _end[0].begin()+first+size_t(count)*CHANNELS, pMusic);
			std::copy(_end[1].begin()+first, _end[1].begin()+first+size_t(count)*CHANNELS, pDrums);
		}
		pMusic += size_t(count)*CHANNELS;
		pDrums += size_t(count)*CHANNELS;
		frameCount -= count;
		_frame += count;
	}
}

SongMusic::SongMusic(const Plan& plan):
	_plan(plan),
	_ring(size_t(CAPACITY)*SLOT),
	_written(0),
	_consumed(0),
	_volume(1),
	_drumsVolume(0),
	_bStop(false)
{
	_thread = std::thread([this]() {run();});
}

SongMusic::~SongMusic()
{
	{
		std::lock_guard<std::mutex> lock(_mutex);
		_bStop = true;
	}
	_condition.notify_all();
	_thread.join();
}

void SongMusic::run()
{
	Generator generator(_plan);
	std::vector<float> music(size_t(BLOCK)*CHANNELS);
	std::vector<float> drums(size_t(BLOCK)*CHANNELS);
	long long written = 0;
	while (!_bStop)
	{
		// Never over the samples which are not heard yet
		if (written+BLOCK>_consumed+CAPACITY)
		{
			std::unique_lock<std::mutex> lock(_mutex);
			_condition.wait_for(lock, std::chrono::milliseconds(5), [this]() {return _bStop.load();});
			continue;
		}
		generator.read(music.data(), drums.data(), BLOCK);
		for (int i=0; i<BLOCK; ++i)
		{
			const size_t slot = size_t((written+i)%CAPACITY)*SLOT;
			_ring[slot] = music[size_t(i)*CHANNELS];
			_ring[slot+1] = music[size_t(i)*CHANNELS+1];
			_ring[slot+2] = drums[size_t(i)*CHANNELS];
			_ring[slot+3] = drums[size_t(i)*CHANNELS+1];
		}
		written += BLOCK;
		_written = written;
	}
}

void SongMusic::render(float* pSamples, int count, long long position)
{
	// What is not ready is not played later: the music stays with the clicks
	const long long written = _written;
	const long long consumed = _consumed;
	const float volume = _volume;
	const float drumsVolume = _drumsVolume;
	const long long first = std::max(position, consumed); // Never back: these samples can be replaced
	for (long long frame=std::max(0LL, first); frame<std::min(written, position+count); ++frame)
	{
		const size_t slot = size_t(frame%CAPACITY)*SLOT;
		const size_t index = size_t(frame-position)*CHANNELS;
		pSamples[index] += volume*_ring[slot]+drumsVolume*_ring[slot+2];
		pSamples[index+1] += volume*_ring[slot+1]+drumsVolume*_ring[slot+3];
	}
	_consumed = std::max(consumed, position+count);
}

bool SongMusic::waitFor(long long position, int timeout) const
{
	const auto end = std::chrono::steady_clock::now()+std::chrono::milliseconds(timeout);
	while (_written<position)
	{
		if (std::chrono::steady_clock::now()>end)
		{
			return false;
		}
		std::this_thread::sleep_for(std::chrono::milliseconds(2));
	}
	return true;
}
