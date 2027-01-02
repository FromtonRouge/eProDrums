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

#include "DrumSamples.h"

#include <atomic>
#include <memory>
#include <vector>

class Score;

/**
 * The notes of an exercise, played by eProDrums with its drum sounds. They follow the samples of the clicks, like the music of a song: see SongMusic.
 */
class ScoreDrums
{
public:
	static constexpr int RATE = 48000;

	struct Hit
	{
		double					time;		///< In s, since the beginning of the pass. A grace note can be before it
		int						pad;		///< See SongChart::Pad
		bool					bOpen;		///< Open hi-hat
		DrumSamples::Strength	strength;
		float					gain;		///< From 0 to 1
		bool					bLight = false; ///< Between the beats of a roll, see DrumSamples::getLight()
	};

	/// What is played. The times are in s
	struct Plan
	{
		std::vector<Hit>	hits;				///< Of one pass, sorted
		double				count = 0;			///< Time before the first pass, from the first click
		double				passDuration = 0;
		int					passCount = 1;		///< 0: until the end
		double				gap = 0;			///< Between two passes
	};

	/// @param firstMeasure, measureCount Measures of the performance which are played in each pass
	static Plan createPlan(const Score& score, double tempo, int passCount, int firstMeasure, int measureCount);

	/// @param pSamples Never null
	ScoreDrums(const Plan& plan, const std::shared_ptr<const DrumSamples>& pSamples);

	/**
	 * Adds the drums to the other sounds, left and right samples interleaved: call it after them, so that the sum stays under the limit. From the thread of the sound, see Metronome::Companion: nothing is allocated.
	 * @param position First frame, since the first click. It can jump
	 * @return Loudest sample of the drums alone
	 */
	float render(float* pSamples, int count, long long position) const;

	/// @param volume From 0 to 1, 0 at the beginning
	void setVolume(double volume) {_volume = float(volume);}

private:
	struct Sound
	{
		long long	start;	///< In frames, since the beginning of the pass
		long long	stop;	///< Another hit on the hi-hat stops it, after which the sound fades
		bool		bStopInNextPass;	///< This other hit is in the next pass: there is none after the last one
		int			turn;	///< For the sounds of the pad which are different each time
		Hit			hit;
	};

	long long getPassBegin(int pass) const;
	void mix(float* pSamples, int count, long long position, float volume) const;

	const std::shared_ptr<const DrumSamples>	_pSamples;
	std::vector<Sound>							_sounds;
	long long									_maxLength;	///< Of a sound, in frames
	double										_count;
	double										_passDuration;
	double										_cycle;		///< From the beginning of a pass to the next one
	int											_passCount;
	float										_level;		///< Gain which makes all the drum kits as loud
	std::atomic<float>							_volume;
};
