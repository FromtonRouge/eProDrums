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

#include <QtCore/QFileInfo>

#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>

namespace
{
	const int BLOCK = 1024;				// Frames made at once
	const long long FADE = 720;			// 15 ms: no click at the beginning and at the end of the bars
	const long long LATE = SongMusic::RATE/2; // The music which is late by this time begins later
	const double SAME_SPEED = 1e-6;
	const int CHANNELS = SongAudio::CHANNELS;
}

SongMusic::Generator::Stream::Stream()
{
}

SongMusic::Generator::Stream::~Stream()
{
}

bool SongMusic::Generator::Stream::open(const Plan::Part& part, double speed, int key)
{
	bOpen = !part.paths.isEmpty() && audio.open(part.paths);
	key = SoundMixer::isDrumFile(part.channel) ? 0 : std::clamp(key, -MAX_KEY, MAX_KEY);
	if (bOpen && (key!=0 || std::abs(speed-1)>SAME_SPEED))
	{
		using RubberBand::RubberBandStretcher;
		const RubberBandStretcher::Options options = RubberBandStretcher::OptionProcessRealTime | RubberBandStretcher::OptionEngineFiner | RubberBandStretcher::OptionChannelsTogether
				| (key!=0 && part.channel==SoundMixer::VOCALS ? RubberBandStretcher::OptionFormantPreserved : 0); // The voice of the same singer
		pStretcher.reset(new RubberBandStretcher(size_t(RATE), size_t(CHANNELS), options, 1/speed, std::pow(2., key/12.)));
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
	_bStarted(false),
	_soundBegin(0)
{
	if (_plan.speed>0 && _plan.end>_plan.begin)
	{
		for (const Plan::Part& part : plan.getParts())
		{
			std::unique_ptr<Stream> pStream(new Stream());
			if (pStream->open(part, _plan.speed, _plan.key))
			{
				_bOpen = _bOpen || !SoundMixer::isDrumFile(part.channel);
			}
			_parts.push_back(part); // Silence if its files can't be read
			_streams.push_back(std::move(pStream));
		}
	}
	_end.resize(_parts.size());
}

SongMusic::Generator::~Generator()
{
}

/// Rounded once from the beginning: the passes never drift from the clicks
long long SongMusic::Generator::getPassEnd(int pass) const
{
	return std::llround((_plan.count+(pass+1)*_plan.getPassDuration()+pass*_plan.gap)*RATE);
}

long long SongMusic::Generator::getPassBegin(int pass) const
{
	return pass==0 ? 0 : getPassEnd(pass-1)+std::llround(_plan.gap*RATE);
}

long long SongMusic::Generator::seek(long long frame)
{
	const double cycle = _plan.getPassDuration()+_plan.gap;
	_pass = cycle>0 ? std::max(0, int((double(frame)/RATE-_plan.count)/cycle)-1) : 0;
	while (cycle>0 && frame>=getPassEnd(_pass)-FADE) // The sound can't begin in the end of a pass
	{
		frame = std::max(frame, getPassEnd(_pass));
		++_pass;
	}
	_frame = frame;
	_bStarted = false;
	return _frame;
}

/// In the sound files, for a frame of a pass
double SongMusic::Generator::getTime(int pass, long long frame) const
{
	const long long begin = getPassBegin(pass);
	return _plan.begin+_plan.delay-(pass==0 ? _plan.count*_plan.speed : 0)+double(frame-begin)/RATE*_plan.speed;
}

/**
 * The last frames of a pass: the bars are left little by little while the sound just before their beginning comes.
 * The first note of the next pass is then complete. At the very end, the sound only fades.
 */
void SongMusic::Generator::fillEnd(int frameCount, bool bLast)
{
	for (size_t i=0; i<_streams.size(); ++i)
	{
		_end[i].resize(size_t(frameCount)*CHANNELS);
		_streams[i]->read(_end[i].data(), frameCount);
	}
	if (!bLast)
	{
		const double time = getTime(_pass+1, getPassEnd(_pass)-frameCount);
		for (const std::unique_ptr<Stream>& pStream : _streams)
		{
			pStream->start(time);
		}
	}
	std::vector<float> next(size_t(frameCount)*CHANNELS);
	for (size_t i=0; i<_streams.size(); ++i)
	{
		if (!bLast)
		{
			_streams[i]->read(next.data(), frameCount);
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
	std::vector<std::vector<float>> samples(_parts.size(), std::vector<float>(size_t(frameCount)*CHANNELS));
	std::vector<float*> parts;
	for (std::vector<float>& rSamples : samples)
	{
		parts.push_back(rSamples.data());
	}
	readParts(parts, frameCount);
	std::fill(pMusic, pMusic+size_t(frameCount)*CHANNELS, 0.f);
	std::fill(pDrums, pDrums+size_t(frameCount)*CHANNELS, 0.f);
	for (size_t i=0; i<_parts.size(); ++i)
	{
		float* pOutput = SoundMixer::isDrumFile(_parts[i].channel) ? pDrums : pMusic;
		for (size_t j=0; j<samples[i].size(); ++j)
		{
			pOutput[j] += samples[i][j];
		}
	}
}

void SongMusic::Generator::readParts(const std::vector<float*>& parts, int frameCount)
{
	size_t offset = 0; // In samples
	while (frameCount>0)
	{
		if (!_bOpen || (_plan.passCount>0 && _pass>=_plan.passCount))
		{
			for (float* pSamples : parts)
			{
				std::fill(pSamples+offset, pSamples+offset+size_t(frameCount)*CHANNELS, 0.f);
			}
			_frame += frameCount;
			return;
		}
		const long long begin = getPassBegin(_pass);
		const long long end = getPassEnd(_pass);
		if (_frame>=end)
		{
			++_pass;
			_bStarted = _plan.gap<=0; // Its sound is already started by the end of the pass before
			continue;
		}
		if (!_bStarted && _pass>0 && _frame<begin-FADE) // Between two passes
		{
			const int silence = int(std::min<long long>(frameCount, begin-FADE-_frame));
			for (float* pSamples : parts)
			{
				std::fill(pSamples+offset, pSamples+offset+size_t(silence)*CHANNELS, 0.f);
			}
			offset += size_t(silence)*CHANNELS;
			frameCount -= silence;
			_frame += silence;
			continue;
		}
		if (!_bStarted)
		{
			// The first pass begins with the music before the bars, during the count
			_bStarted = true;
			_soundBegin = _frame;
			for (const std::unique_ptr<Stream>& pStream : _streams)
			{
				pStream->start(getTime(_pass, _frame));
			}
		}
		const long long fade = std::max(begin, end-FADE);
		int count = 0;
		if (_frame<fade)
		{
			count = int(std::min<long long>(frameCount, fade-_frame));
			for (size_t part=0; part<_streams.size(); ++part)
			{
				float* pSamples = parts[part]+offset;
				_streams[part]->read(pSamples, count);
				for (int i=0; _frame+i<_soundBegin+FADE && i<count; ++i) // No click when the sound comes
				{
					const float gain = float(_frame+i-_soundBegin)/FADE;
					pSamples[2*i] *= gain;
					pSamples[2*i+1] *= gain;
				}
			}
		}
		else
		{
			if (_frame==fade)
			{
				fillEnd(int(end-fade), _plan.gap>0 || (_plan.passCount>0 && _pass+1>=_plan.passCount));
			}
			count = int(std::min<long long>(frameCount, end-_frame));
			const size_t first = size_t(_frame-fade)*CHANNELS;
			for (size_t part=0; part<_streams.size(); ++part)
			{
				std::copy(_end[part].begin()+ptrdiff_t(first), _end[part].begin()+ptrdiff_t(first+size_t(count)*CHANNELS), parts[part]+offset);
			}
		}
		offset += size_t(count)*CHANNELS;
		frameCount -= count;
		_frame += count;
	}
}

/// The files of the songs have the same names as in YARG
std::vector<SongMusic::Plan::Part> SongMusic::Plan::getParts() const
{
	const auto getBase = [](const QString& path) {return QFileInfo(path).completeBaseName().toLower();};
	const bool bBass = std::any_of(paths.begin(), paths.end(), [&](const QString& path) {return getBase(path)=="bass";});
	std::vector<Part> parts;
	const auto add = [&parts](int channel, const QString& path)
	{
		const auto it = std::find_if(parts.begin(), parts.end(), [channel](const Part& part) {return part.channel==channel;});
		(it==parts.end() ? *parts.insert(parts.end(), Part{channel, QStringList()}) : *it).paths << path;
	};
	for (const QString& path : paths)
	{
		const QString name = getBase(path);
		add(name=="guitar" || (name=="rhythm" && bBass) ? SoundMixer::GUITAR
			: name=="bass" || name=="rhythm" ? SoundMixer::BASS // "rhythm" is the bass if there is no other one
			: name=="keys" ? SoundMixer::KEYS
			: name.startsWith("vocals") ? SoundMixer::VOCALS : SoundMixer::OTHERS, path);
	}
	for (const QString& path : drumPaths)
	{
		// With three files or more: the kick, the snare, then the other ones. With two: the kick, then everything else
		const QString name = getBase(path);
		add(drumPaths.size()>1 && name=="drums_1" ? SoundMixer::KICK : drumPaths.size()>2 && name=="drums_2" ? SoundMixer::SNARE : SoundMixer::OTHER_DRUMS, path);
	}
	return parts;
}

SongMusic::SongMusic(const Plan& plan, const std::shared_ptr<const SoundMixer::Levels>& pLevels):
	_plan(plan),
	_parts(plan.getParts()),
	_slot(_parts.size()*CHANNELS),
	_pLevels(pLevels),
	_ring(size_t(CAPACITY)*_slot),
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
	std::vector<std::vector<float>> samples(_parts.size(), std::vector<float>(size_t(BLOCK)*CHANNELS));
	std::vector<float*> parts;
	for (std::vector<float>& rSamples : samples)
	{
		parts.push_back(rSamples.data());
	}
	long long written = 0;
	while (!_bStop)
	{
		// Started in the middle of the exercise: the samples of the past are not made, it would take too long in another key
		const long long consumed = _consumed;
		if (written+LATE<consumed)
		{
			const long long next = generator.seek(consumed+LATE);
			for (long long frame=consumed; frame<std::min(next, consumed+CAPACITY); ++frame)
			{
				std::fill_n(_ring.data()+size_t(frame%CAPACITY)*_slot, _slot, 0.f);
			}
			written = next;
			_written = written;
			continue;
		}

		// Never over the samples which are not heard yet
		if (written+BLOCK>_consumed+CAPACITY)
		{
			std::unique_lock<std::mutex> lock(_mutex);
			_condition.wait_for(lock, std::chrono::milliseconds(5), [this]() {return _bStop.load();});
			continue;
		}
		if (generator.getParts().size()==_parts.size())
		{
			generator.readParts(parts, BLOCK);
		}
		for (int i=0; i<BLOCK; ++i)
		{
			float* pSlot = _ring.data()+size_t((written+i)%CAPACITY)*_slot;
			for (const float* pSamples : parts)
			{
				*(pSlot++) = pSamples[size_t(i)*CHANNELS];
				*(pSlot++) = pSamples[size_t(i)*CHANNELS+1];
			}
		}
		written += BLOCK;
		_written = written;
	}
}

void SongMusic::render(const AudioOutput::Pairs& pairs, int count, long long position)
{
	// What is not ready is not played later: the music stays with the clicks
	const long long written = _written;
	const long long consumed = _consumed;
	const long long first = std::max({0LL, position, consumed}); // Never back: these samples can be replaced
	const long long end = std::min(written, position+count);
	const float soloVolume = _pLevels->drumsVolume;
	const float drumsVolume = soloVolume==SoundMixer::NO_VOLUME ? float(_drumsVolume) : soloVolume;

	// The parts which are heard: never two for the same line of the mixer
	struct Part
	{
		size_t	index;
		int		channel;
		int		group;
		float	gain;
		float*	pSamples;
	};
	std::array<Part, SoundMixer::CHANNEL_COUNT> parts;
	size_t partCount = 0;
	for (size_t i=0; i<_parts.size() && partCount<parts.size(); ++i)
	{
		const int channel = _parts[i].channel;
		const float gain = _volume*(SoundMixer::isDrumFile(channel) ? drumsVolume : 1.f)*_pLevels->gains[size_t(channel)];
		if (gain>0)
		{
			parts[partCount++] = Part{i, channel, SoundMixer::getGroup(channel), gain, pairs.get(_pLevels->pairs[size_t(channel)])};
		}
	}

	// The level of a group is the one of the sum of its parts
	std::array<float, SoundMixer::CHANNEL_COUNT> peaks = {};
	const auto measure = [&peaks](int channel, float sample) {peaks[size_t(channel)] = std::max(peaks[size_t(channel)], std::abs(sample));};
	for (long long frame=first; partCount>0 && frame<end; ++frame)
	{
		const float* pSlot = _ring.data()+size_t(frame%CAPACITY)*_slot;
		for (int side=0; side<CHANNELS; ++side)
		{
			float drums = 0;
			float band = 0;
			for (size_t i=0; i<partCount; ++i)
			{
				const Part& part = parts[i];
				const float sample = part.gain*pSlot[part.index*CHANNELS+size_t(side)];
				part.pSamples[size_t(frame-position)*CHANNELS+size_t(side)] += sample;
				measure(part.channel, sample);
				(part.group==SoundMixer::DRUMS ? drums : band) += sample;
			}
			measure(SoundMixer::DRUMS, drums);
			measure(SoundMixer::BAND, band);
			measure(SoundMixer::MUSIC, drums+band);
		}
	}
	for (int i=SoundMixer::MUSIC; i<SoundMixer::CHANNEL_COUNT; ++i)
	{
		_pLevels->addPeak(i, peaks[size_t(i)]);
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
