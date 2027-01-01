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
#include "ScoreDrums.h"
#include "Pad.h"
#include "Score.h"
#include "ScoreMatcher.h"
#include "SongChart.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <limits>
#include <map>

namespace
{
	const int CHANNELS = 2;
	const long long FADE = 400;					// In frames, when a sound is stopped
	const float NORMAL_PEAK = 0.8f;				// Of the kick and of the snare at the highest volume, without accent
	const float MAX_LEVEL = 8;					// A nearly silent sound stays soft
	const int TURNS = 4;						// Sounds of a pad which are measured
	const float SOFT_LIMIT = 0.8f;				// Over it, the sound is rounded and never reaches 1
	const int BLOCK = 256;						// In frames
	const double ROLL_STEP = 0.065;				// In s, between two hits of a free roll
	const long long END_MARGIN = 65*48;			// In frames: the metronome stops its sound just before the end of the exercise
	const long long END_FADE = 40*48;
	const long long NO_STOP = std::numeric_limits<long long>::max();

	/// @return false if nothing is heard
	bool findSound(const Score::Note& note, ScoreDrums::Hit& rHit)
	{
		rHit.strength = note.force==Score::FORCE_ACCENT ? DrumSamples::ACCENT : note.force==Score::FORCE_GHOST ? DrumSamples::SOFT : DrumSamples::NORMAL;
		rHit.gain = note.force==Score::FORCE_ANY ? 0.9f : 1.f;
		rHit.bOpen = false;
		switch (note.padType)
		{
		case Pad::BASS_DRUM:
			rHit.pad = SongChart::KICK;
			break;
		case Pad::SNARE:
			rHit.pad = SongChart::RED;
			if (note.sound==DrumSound::RIMSHOT)
			{
				rHit.strength = DrumSamples::ACCENT;
			}
			else if (note.sound==DrumSound::CROSS_STICK) // It has no sound: it is not as loud as the snare
			{
				rHit.strength = DrumSamples::SOFT;
			}
			break;
		case Pad::TOM1:
			rHit.pad = SongChart::YELLOW;
			break;
		case Pad::TOM2:
			rHit.pad = SongChart::BLUE;
			break;
		case Pad::TOM3:
			rHit.pad = SongChart::GREEN;
			break;
		case Pad::HIHAT:
			rHit.pad = SongChart::YELLOW_CYMBAL;
			rHit.bOpen = note.hiHat==Score::HIHAT_OPEN || note.hiHat==Score::HIHAT_HALF_OPEN;
			break;
		case Pad::OPEN_HIHAT:
		case Pad::SIZZLE_HIHAT:
			rHit.pad = SongChart::YELLOW_CYMBAL;
			rHit.bOpen = true;
			break;
		case Pad::HIHAT_PEDAL:
			rHit.pad = SongChart::YELLOW_CYMBAL;
			rHit.strength = DrumSamples::SOFT;
			break;
		case Pad::RIDE:
			rHit.pad = SongChart::BLUE_CYMBAL;
			break;
		case Pad::LEFT_CRASH:
		case Pad::RIGHT_CRASH:
		case Pad::LEFT_CHAMELEON_CRASH:
		case Pad::RIGHT_CHAMELEON_CRASH:
			rHit.pad = SongChart::GREEN_CYMBAL;
			break;
		default:
			return false; // Not on the drum kit
		}
		return true;
	}

	const DrumSamples::Sound& getSound(const DrumSamples& samples, const ScoreDrums::Hit& hit, int turn)
	{
		return hit.bOpen ? samples.getOpenHiHat(hit.strength, turn) : samples.get(hit.pad, hit.strength, turn);
	}

	/// The sounds of a plugin are recorded with the room needed by its loudest accent: its other hits are soft, much more than the ones of YARG
	float findLevel(const DrumSamples& samples)
	{
		float peak = 0;
		for (int pad : {int(SongChart::KICK), int(SongChart::RED)})
		{
			for (int turn=0; turn<TURNS; ++turn)
			{
				for (const float sample : samples.get(pad, DrumSamples::NORMAL, turn)) {peak = std::max(peak, std::abs(sample));}
			}
		}
		return peak>0 ? std::min(MAX_LEVEL, NORMAL_PEAK/peak) : 1.f;
	}

	float limit(float sample)
	{
		const float over = std::abs(sample)-SOFT_LIMIT;
		return over<=0 ? sample : std::copysign(SOFT_LIMIT+(1-SOFT_LIMIT)*std::tanh(over/(1-SOFT_LIMIT)), sample);
	}
}

ScoreDrums::Plan ScoreDrums::createPlan(const Score& score, double tempo, int passCount, int firstMeasure, int measureCount)
{
	Plan plan;
	plan.passCount = passCount;
	plan.count = score.getDuration(firstMeasure, tempo);
	std::vector<double> times(1, 0.);
	for (int i=0; i<measureCount; ++i) {times.push_back(times.back()+score.getDuration(firstMeasure+i, tempo));}
	plan.passDuration = times.back();
	const auto getTime = [&](double moment)
	{
		const int index = std::clamp(score.findMeasure(moment)-firstMeasure, 0, measureCount-1);
		const Score::Measure& measure = score.getMeasures()[size_t(firstMeasure+index)];
		return times[size_t(index)]+(moment-measure.begin)/measure.length*(times[size_t(index)+1]-times[size_t(index)]);
	};
	for (const Score::Note& note : score.getNotes())
	{
		const int measure = score.findMeasure(note.moment);
		Hit hit;
		if (measure<firstMeasure || measure>=firstMeasure+measureCount || !findSound(note, hit))
		{
			continue;
		}
		hit.time = getTime(note.moment);
		if (note.bGrace)
		{
			hit.time -= ScoreMatcher::GRACE_TIME/1000.;
			hit.gain *= 0.5f;
		}
		plan.hits.push_back(hit);
		if (note.roll>0)
		{
			const double length = std::min(getTime(note.moment+note.roll), plan.passDuration)-hit.time;
			const int count = int(std::lround(length/ROLL_STEP));
			Hit next = hit;
			next.gain *= 0.7f;
			for (int i=1; i<count; ++i)
			{
				next.time = hit.time+i*length/count;
				plan.hits.push_back(next);
			}
		}
	}
	std::stable_sort(plan.hits.begin(), plan.hits.end(), [](const Hit& a, const Hit& b) {return a.time<b.time;});
	return plan;
}

ScoreDrums::ScoreDrums(const Plan& plan, const std::shared_ptr<const DrumSamples>& pSamples):
	_pSamples(pSamples),
	_maxLength(0),
	_count(plan.count),
	_passDuration(plan.passDuration),
	_passCount(plan.passCount),
	_level(findLevel(*pSamples)),
	_volume(0)
{
	std::map<std::pair<int, int>, int> turns;
	std::vector<size_t> hiHats;
	for (const Hit& hit : plan.hits)
	{
		if (hit.pad==SongChart::YELLOW_CYMBAL)
		{
			hiHats.push_back(_sounds.size());
		}
		_sounds.push_back(Sound{std::llround(hit.time*RATE), NO_STOP, false, turns[{hit.pad+(hit.bOpen ? int(SongChart::PAD_COUNT) : 0), hit.strength}]++, hit});
	}
	for (size_t i=0; i<hiHats.size(); ++i)
	{
		Sound& rSound = _sounds[hiHats[i]];
		size_t next = i+1;
		while (next<hiHats.size() && _sounds[hiHats[next]].start<=rSound.start) {++next;} // The stick and the pedal at the same time are both heard
		rSound.bStopInNextPass = next==hiHats.size();
		rSound.stop = rSound.bStopInNextPass ? _sounds[hiHats[0]].start+std::llround(_passDuration*RATE) : _sounds[hiHats[next]].start;
	}

	// The sounds of a pad do not all have the same length
	for (const Sound& sound : _sounds)
	{
		for (int turn=0; turn<16; ++turn) {_maxLength = std::max(_maxLength, (long long)(getSound(*_pSamples, sound.hit, turn).size()/CHANNELS));}
	}
}

/// Rounded once from the beginning, as in SongMusic
long long ScoreDrums::getPassBegin(int pass) const
{
	return std::llround((_count+pass*_passDuration)*RATE);
}

float ScoreDrums::render(float* pSamples, int count, long long position) const
{
	const float volume = _volume*_level;
	if (volume<=0 || _sounds.empty() || _passDuration<=0)
	{
		return 0;
	}
	float peak = 0;
	std::array<float, size_t(BLOCK*CHANNELS)> block;
	for (int done=0; done<count; done+=BLOCK)
	{
		const int length = std::min(BLOCK, count-done);
		block.fill(0);
		mix(block.data(), length, position+done, volume);
		for (int i=0; i<length*CHANNELS; ++i)
		{
			// The sum is limited, not only the drums: the clicks and the music are already there, and do not change without drums
			const float sample = block[size_t(i)];
			float& rSample = pSamples[done*CHANNELS+i];
			rSample += limit(rSample+sample)-limit(rSample);
			peak = std::max(peak, std::abs(limit(sample)));
		}
	}
	return peak;
}

void ScoreDrums::mix(float* pSamples, int count, long long position, float volume) const
{
	const auto findPass = [this](long long frame) {return int(std::floor((double(frame)/RATE-_count)/_passDuration));};
	const long long end = _passCount>0 ? getPassBegin(_passCount)-END_MARGIN : NO_STOP;
	const int firstPass = std::max(0, findPass(position-_maxLength)-1);
	int lastPass = findPass(position+count)+1; // The grace note of the next pass can be before its beginning
	lastPass = _passCount>0 ? std::min(lastPass, _passCount-1) : lastPass;
	for (int pass=firstPass; pass<=lastPass; ++pass)
	{
		const long long begin = getPassBegin(pass);
		const long long first = position-begin; // In the pass
		auto it = std::lower_bound(_sounds.begin(), _sounds.end(), first-_maxLength, [](const Sound& sound, long long frame) {return sound.start<frame;});
		for (; it!=_sounds.end() && it->start<first+count; ++it)
		{
			const DrumSamples::Sound& sound = getSound(*_pSamples, it->hit, it->turn+pass);
			const bool bStopped = it->stop!=NO_STOP && !(it->bStopInNextPass && _passCount>0 && pass==_passCount-1);
			const long long length = std::min((long long)(sound.size()/CHANNELS), bStopped ? it->stop-it->start+FADE : NO_STOP);
			const long long from = std::max(0LL, first-it->start);
			const long long to = std::min(length, first+count-it->start);
			for (long long i=from; i<to; ++i)
			{
				const long long frame = begin+it->start+i;
				if (frame>=end)
				{
					break;
				}
				float gain = volume*it->hit.gain;
				if (bStopped && i>=it->stop-it->start)
				{
					gain *= float(length-i)/FADE;
				}
				if (end-frame<END_FADE)
				{
					gain *= float(end-frame)/END_FADE;
				}
				const size_t out = size_t(frame-position)*CHANNELS;
				pSamples[out] += gain*sound[size_t(i)*CHANNELS];
				pSamples[out+1] += gain*sound[size_t(i)*CHANNELS+1];
			}
		}
	}
}
