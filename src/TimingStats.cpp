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

#include "TimingStats.h"
#include "MidiSession.h"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <tuple>

namespace
{
	const int DIVISIONS[] = {1, 2, 3, 4, 6};
	const int DEFAULT_DIVISION = 4;		// The hits do not follow the beats
	const double MAX_DIFFERENCE = 0.3;	// A hit farther from a note is between two notes
	const double MIN_RATIO = 0.9;		// Part of the hits near a note, the others are mistakes
	const double BETTER_DEVIATION = 0.6;// More notes for each beat only if the hits are really more regular
	const double MAX_PAUSE = 2.5;		// Longest duration between two beats of a song, in beats: otherwise the game was paused
	const int METRONOME_TIMEOUT = 10000;// In ms, after the last click the beats of a song are used again

	/// Average and standard deviation, without the list of the values
	class Accumulator
	{
	public:
		Accumulator(): _count(0), _average(0), _sum(0) {}

		void add(double value)
		{
			++_count;
			const double difference = value-_average;
			_average += difference/_count;
			_sum += difference*(value-_average);
		}

		TimingStats::Stats get() const
		{
			TimingStats::Stats stats;
			stats.count = _count;
			stats.average = _average;
			stats.deviation = _count>1 ? std::sqrt(_sum/(_count-1)) : 0;
			return stats;
		}

	private:
		int		_count;
		double	_average;
		double	_sum;
	};
}

TimingStats::TimingStats():
	_bMetronome(true),
	_songOffset(0),
	_metronomeOffset(0)
{
}

void TimingStats::clear()
{
	_hits.clear();
	_beats.clear();
	_bMetronome = true;
}

void TimingStats::addHit(int time, int padType)
{
	_hits.push_back(Hit{time, padType});
}

void TimingStats::addBeat(int time, int type, int source)
{
	const bool bMetronome = source==MidiSession::SOURCE_METRONOME;
	if (_beats.empty())
	{
		_bMetronome = bMetronome;
	}
	else if (bMetronome!=_bMetronome)
	{
		if (!bMetronome && time-_beats.back().time<METRONOME_TIMEOUT)
		{
			return;
		}
		clear();
		_bMetronome = bMetronome;
	}
	else if (type&MidiSession::BEAT_START)
	{
		// The first hits can be just before the first click
		const int duration = (_beats.back().time-_beats.front().time)/std::max(1, int(_beats.size())-1)/2;
		_beats.clear();
		_hits.erase(std::remove_if(_hits.begin(), _hits.end(), [&](const Hit& hit) {return hit.time<time-duration;}), _hits.end());
	}

	// The clicks can be known in advance, but they stay sorted
	if (_beats.empty() || time>_beats.back().time)
	{
		_beats.push_back(Beat{time, (type&MidiSession::BEAT_SILENT)!=0});
	}
}

void TimingStats::onSong()
{
	if (!_bMetronome)
	{
		clear();
	}
}

/**
 * With a wrong offset, the hits are compared with the wrong notes: the search begins from several offsets, and the best one is where the hits need the fewest notes.
 */
bool TimingStats::findSongOffset(int& rOffset) const
{
	const int USUAL_OFFSET = 30; // YARG sends its beats too early if it has an audio calibration
	const int START_RANGE = 120;
	const int START_STEP = 40;
	const int MAX_STEPS = 10;
	const int center = _songOffset!=0 ? _songOffset : USUAL_OFFSET;

	bool bFound = false;
	std::tuple<bool, int, int> best;
	TimingStats stats(*this);
	for (int start=center-START_RANGE; start<=center+START_RANGE; start+=START_STEP)
	{
		// Several steps: the hits too far from a note are not counted, so the first average is too small
		stats.setSongOffset(start);
		Report report = stats.compute();
		for (int step=0; step<MAX_STEPS && std::lround(report.all.average)!=0; ++step)
		{
			stats.setSongOffset(stats._songOffset+int(std::lround(report.all.average)));
			report = stats.compute();
		}
		if (report.bMetronome)
		{
			return false;
		}
		if (report.all.count<MIN_OFFSET_HITS)
		{
			continue;
		}

		const bool bManyMistakes = report.all.count<MIN_RATIO*(report.all.count+report.betweenCount);
		const std::tuple<bool, int, int> value(bManyMistakes, report.division, std::abs(stats._songOffset-center));
		if (!bFound || value<best)
		{
			bFound = true;
			best = value;
			rOffset = stats._songOffset;
		}
	}
	return bFound;
}

std::vector<TimingStats::Position> TimingStats::getPositions() const
{
	std::vector<Position> positions;
	const int count = int(_beats.size());
	if (count<2)
	{
		return positions;
	}

	const int offset = _bMetronome ? _metronomeOffset : _songOffset;
	const auto getLength = [&](int beat) {return double(_beats[beat+1].time-_beats[beat].time);};

	// The clicks of the metronome never pause, their duration can change in a measure
	const auto isPause = [&](int beat)
	{
		return !_bMetronome &&
			((beat>0 && getLength(beat)>MAX_PAUSE*getLength(beat-1)) || (beat<count-2 && getLength(beat)>MAX_PAUSE*getLength(beat+1)));
	};

	positions.reserve(_hits.size());
	for (const Hit& hit : _hits)
	{
		const int time = hit.time-offset;
		const auto itNext = std::upper_bound(_beats.begin(), _beats.end(), time, [](int t, const Beat& beat) {return t<beat.time;});
		const int beat = int(itNext-_beats.begin())-1; // The last one before the hit

		Position position;
		position.padType = hit.padType;
		position.onlyBeat = -1;

		const bool bOutside = beat<0 || beat==count-1 || isPause(beat);
		if (!bOutside)
		{
			position.length = getLength(beat);
			position.phase = (time-_beats[beat].time)/position.length;
			position.bSilent = _beats[beat].bSilent;
			position.bSilentEnd = _beats[beat+1].bSilent;
		}
		else if (beat>=0 && (beat==count-1 || time-_beats[beat].time<_beats[beat+1].time-time))
		{
			// Just after the last beat: the next one is not known
			position.length = getLength(beat>0 && !isPause(beat-1) ? beat-1 : std::min(beat, count-2));
			position.phase = (time-_beats[beat].time)/position.length;
			position.bSilent = position.bSilentEnd = _beats[beat].bSilent;
			position.onlyBeat = 0;
		}
		else
		{
			// Just before the first beat
			const int next = beat+1;
			position.length = getLength(std::min(next, count-2));
			position.phase = 1+(time-_beats[next].time)/position.length;
			position.bSilent = position.bSilentEnd = _beats[next].bSilent;
			position.onlyBeat = 1;
		}
		positions.push_back(position);
	}
	return positions;
}

bool TimingStats::compare(const Position& position, int division, int& rIndex, double& rDifference)
{
	const double value = position.phase*division;
	rIndex = int(std::floor(value+0.5));
	rDifference = value-rIndex;
	return position.onlyBeat<0 || rIndex==position.onlyBeat*division;
}

int TimingStats::findDivision(const std::vector<Position>& positions)
{
	int result = 0;
	double resultDeviation = 0;
	for (int division : DIVISIONS)
	{
		int count = 0;
		Accumulator nearHits;
		for (const Position& position : positions)
		{
			int index = 0;
			double difference = 0;
			if (compare(position, division, index, difference))
			{
				++count;
				if (std::abs(difference)<=MAX_DIFFERENCE)
				{
					nearHits.add(difference*position.length/division);
				}
			}
		}

		// The sixteenth notes are also near the beats, or the triplets, but with a bad regularity. A hit which is always late stays late
		const Stats& stats = nearHits.get();
		if (count>0 && stats.count>=MIN_RATIO*count && (result==0 || stats.deviation<BETTER_DEVIATION*resultDeviation))
		{
			result = division;
			resultDeviation = stats.deviation;
		}
	}
	return result>0 ? result : DEFAULT_DIVISION;
}

std::vector<TimingStats::Difference> TimingStats::getDifferences() const
{
	const std::vector<Position>& positions = getPositions();
	const int division = findDivision(positions);
	std::vector<Difference> differences;
	for (size_t rank=0; rank<positions.size(); ++rank)
	{
		int index = 0;
		double difference = 0;
		if (compare(positions[rank], division, index, difference))
		{
			differences.push_back(Difference{rank, difference*positions[rank].length/division, std::abs(difference)>MAX_DIFFERENCE});
		}
	}
	return differences;
}

TimingStats::Report TimingStats::compute() const
{
	const std::vector<Position>& positions = getPositions();

	Report report;
	report.bMetronome = _bMetronome;
	report.division = findDivision(positions);

	Accumulator all;
	Accumulator sound;
	Accumulator silent;
	std::map<int, Accumulator> pads;
	for (const Position& position : positions)
	{
		int index = 0;
		double difference = 0;
		if (!compare(position, report.division, index, difference))
		{
			continue;
		}
		if (std::abs(difference)>MAX_DIFFERENCE)
		{
			++report.betweenCount;
			continue;
		}

		const double value = difference*position.length/report.division;
		all.add(value);
		pads[position.padType].add(value);
		(index==report.division ? position.bSilentEnd : position.bSilent) ? silent.add(value) : sound.add(value);
		report.differences.push_back(value);
	}

	report.all = all.get();
	if (silent.get().count>0)
	{
		report.sound = sound.get();
		report.silent = silent.get();
	}
	for (const auto& pad : pads)
	{
		report.pads[pad.first] = pad.second.get();
	}
	return report;
}
