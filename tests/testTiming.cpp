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

#include "Test.h"
#include "MidiSession.h"
#include "Pad.h"
#include "TimingStats.h"

#include <cmath>
#include <random>

namespace
{
	const int METRONOME = MidiSession::SOURCE_METRONOME;
	const int YARG = MidiSession::SOURCE_YARG;

	void addBeats(TimingStats& rStats, int start, int count, int length, int source=METRONOME)
	{
		for (int i=0; i<count; ++i)
		{
			const int flag = i==0 && source==METRONOME ? MidiSession::BEAT_START : 0;
			rStats.addBeat(start+i*length, (i%4 ? MidiSession::BEAT_STRONG : MidiSession::BEAT_MEASURE)|flag, source);
		}
	}

	int toMs(double value) {return int(std::lround(value));}
}

TEST(timing, "average and regularity")
{
	TimingStats stats;
	CHECK_EQUAL(stats.compute().all.count, 0);
	stats.addHit(500, Pad::SNARE); // No beat
	CHECK_EQUAL(stats.compute().all.count, 0);
	stats.clear();

	addBeats(stats, 1000, 8, 500);
	for (int i=0; i<8; ++i)
	{
		stats.addHit(1000+i*500+(i%2 ? 20 : 10), Pad::SNARE);
		stats.addHit(1000+i*500-12, Pad::BASS_DRUM);
	}
	const TimingStats::Report& report = stats.compute();
	CHECK_EQUAL(report.division, 1);
	CHECK_EQUAL(report.betweenCount, 0);
	CHECK_EQUAL(report.all.count, 16); // Also just before the first beat and after the last one
	CHECK_EQUAL(int(report.differences.size()), 16);
	CHECK_EQUAL(int(report.pads.size()), 2);
	CHECK_EQUAL(toMs(report.pads.at(Pad::SNARE).average), 15);
	CHECK_EQUAL(toMs(report.pads.at(Pad::SNARE).deviation*10), 53); // 5 * sqrt(8/7)
	CHECK_EQUAL(toMs(report.pads.at(Pad::BASS_DRUM).average), -12);
	CHECK_EQUAL(toMs(report.pads.at(Pad::BASS_DRUM).deviation), 0);
	CHECK_EQUAL(report.silent.count, 0);
	CHECK_EQUAL(report.sound.count, 0);
}

TEST(timing, "the beats are divided if the hits need it")
{
	// In parts of a beat
	const std::vector<std::pair<std::vector<double>, int>> rhythms = {
		{{0}, 1},
		{{0, 1/2.}, 2},
		{{1/2.}, 2}, // Off beat
		{{0, 1/3., 2/3.}, 3},
		{{0, 2/3.}, 3}, // Shuffle
		{{0, 1/4., 1/2., 3/4.}, 4},
		{{0, 3/4.}, 4},
		{{0, 1/4., 3/4.}, 4},
		{{0, 1/6., 1/3., 1/2., 2/3., 5/6.}, 6}};
	for (double bpm : {60., 100., 160.})
	{
		const double length = 60000/bpm;
		for (const auto& rhythm : rhythms)
		{
			std::mt19937 random(1);
			std::normal_distribution<double> distribution(8, 6); // A bit late
			TimingStats stats;
			for (int beat=0; beat<40; ++beat)
			{
				stats.addBeat(int(1000+beat*length), beat%4 ? MidiSession::BEAT_STRONG : MidiSession::BEAT_MEASURE, METRONOME);
				for (double phase : rhythm.first)
				{
					stats.addHit(int(1000+(beat+phase)*length+distribution(random)), Pad::HIHAT);
				}
			}
			const TimingStats::Report& report = stats.compute();
			CHECK_EQUAL(report.division, rhythm.second);
			CHECK(std::abs(report.all.average-8)<2.5);
			CHECK(std::abs(report.all.deviation-6)<2);
		}
	}
}

TEST(timing, "very late hits are still compared with the right beat")
{
	for (int difference : {-70, 45, 62, 80, 100})
	{
		std::mt19937 random(1);
		std::normal_distribution<double> distribution(difference, 10);
		TimingStats stats;
		addBeats(stats, 0, 40, 500);
		for (int i=0; i<40; ++i)
		{
			stats.addHit(int(i*500+distribution(random)), Pad::SNARE);
		}
		CHECK_EQUAL(stats.compute().division, 1);
		CHECK(std::abs(stats.compute().all.average-difference)<4);
	}
}

TEST(timing, "hits between the notes")
{
	TimingStats stats;
	addBeats(stats, 0, 40, 500);
	for (int i=0; i<39; ++i)
	{
		stats.addHit(i*500+5, Pad::SNARE);
	}
	stats.addHit(3*500+230, Pad::TOM1); // Mistake
	const TimingStats::Report& report = stats.compute();
	CHECK_EQUAL(report.division, 1);
	CHECK_EQUAL(report.betweenCount, 1);
	CHECK_EQUAL(toMs(report.all.average), 5);
	CHECK_EQUAL(int(report.pads.count(Pad::TOM1)), 0);
}

TEST(timing, "only the hits played with the beats")
{
	TimingStats stats;
	for (int i=0; i<20; ++i) // Before, during and after
	{
		stats.addHit(i*500+(i<10 ? 0 : 30), Pad::SNARE);
	}
	addBeats(stats, 5000, 4, 500);
	const TimingStats::Report& report = stats.compute();
	CHECK_EQUAL(report.all.count, 4);
	CHECK_EQUAL(toMs(report.all.average), 30);
	CHECK_EQUAL(report.betweenCount, 0);
}

TEST(timing, "offset of the beats of a song")
{
	std::mt19937 random(3);
	std::normal_distribution<double> distribution(0, 18);
	for (int late : {-60, 0, 50, 70, 90, 110}) // The hits too far from a note are not counted at first
	{
		TimingStats stats;
		int offset = 1000;
		CHECK(!stats.findSongOffset(offset));
		addBeats(stats, 0, 200, 480, YARG);
		for (int i=0; i<2*199; ++i)
		{
			stats.addHit(int(i*240+late+distribution(random)), Pad::SNARE);
		}
		CHECK(stats.findSongOffset(offset));
		CHECK(std::abs(offset-late)<=3);
		const int found = offset;
		stats.setSongOffset(found);
		CHECK_EQUAL(toMs(stats.compute().all.average), 0);
		CHECK(stats.findSongOffset(offset)); // The second click changes nothing
		CHECK_EQUAL(offset, found);
	}

	// Sixteenth notes: several offsets are possible, the current one is kept
	for (int late : {-20, 45, 70})
	{
		TimingStats stats;
		addBeats(stats, 0, 100, 480, YARG);
		for (int i=0; i<4*99; ++i)
		{
			stats.addHit(int(i*120+late+distribution(random)/2), Pad::SNARE);
		}
		int offset = 0;
		CHECK(stats.findSongOffset(offset));
		CHECK(std::abs(offset-late)<=3);
		stats.setSongOffset(late+110);
		CHECK(stats.findSongOffset(offset));
		CHECK(std::abs(offset-late-120)<=3);
	}

	for (int source : {METRONOME, YARG})
	{
		TimingStats stats;
		addBeats(stats, 0, 40, 500, source);
		int offset = 1000;
		for (int i=0; i<TimingStats::MIN_OFFSET_HITS; ++i)
		{
			CHECK(!stats.findSongOffset(offset));
			stats.addHit(i*500+20, Pad::SNARE);
		}
		CHECK_EQUAL(stats.findSongOffset(offset), source==YARG);
		CHECK_EQUAL(offset, source==YARG ? 20 : 1000);
	}
}

TEST(timing, "silent measures")
{
	TimingStats stats;
	for (int i=0; i<16; ++i)
	{
		const bool bSilent = i/4%2==1;
		stats.addBeat(i*500, (i%4 ? MidiSession::BEAT_STRONG : MidiSession::BEAT_MEASURE)|(bSilent ? MidiSession::BEAT_SILENT : 0), METRONOME);
		stats.addHit(i*500+(bSilent ? -25 : 4), Pad::SNARE); // An early hit belongs to the next beat
	}
	const TimingStats::Report& report = stats.compute();
	CHECK_EQUAL(report.sound.count, 8);
	CHECK_EQUAL(toMs(report.sound.average), 4);
	CHECK_EQUAL(report.silent.count, 8);
	CHECK_EQUAL(toMs(report.silent.average), -25);
}

TEST(timing, "a new start of the metronome is a new exercise")
{
	TimingStats stats;
	addBeats(stats, 0, 8, 500);
	for (int i=0; i<8; ++i)
	{
		stats.addHit(i*500+40, Pad::SNARE);
	}
	stats.addHit(9985, Pad::SNARE); // Just before the first click
	addBeats(stats, 10000, 4, 400);
	stats.addHit(10395, Pad::SNARE);
	const TimingStats::Report& report = stats.compute();
	CHECK_EQUAL(report.all.count, 2);
	CHECK_EQUAL(toMs(report.all.average), -10);
}

TEST(timing, "very slow metronome and divided clicks")
{
	TimingStats stats;
	addBeats(stats, 0, 6, 6000);
	for (int i=0; i<6; ++i)
	{
		stats.addHit(i*6000+20, Pad::SNARE);
	}
	CHECK_EQUAL(stats.compute().all.count, 6);
	CHECK_EQUAL(toMs(stats.compute().all.average), 20);

	// One beat of 4 is divided
	stats.clear();
	for (int i=0; i<8; ++i)
	{
		for (int j=0; j<(i%4==1 ? 4 : 1); ++j)
		{
			stats.addBeat(i*1000+j*250, j ? MidiSession::BEAT_WEAK : MidiSession::BEAT_STRONG, METRONOME);
			stats.addHit(i*1000+j*250+7, Pad::SNARE);
		}
	}
	CHECK_EQUAL(stats.compute().division, 1);
	CHECK_EQUAL(stats.compute().all.count, 14);
	CHECK_EQUAL(toMs(stats.compute().all.average), 7);
}

TEST(timing, "song of YARG")
{
	TimingStats stats;
	stats.onSong();
	addBeats(stats, 0, 8, 500, YARG);
	addBeats(stats, 20000, 8, 500, YARG); // After a pause
	for (int i=0; i<8; ++i)
	{
		stats.addHit(i*500+30, Pad::SNARE);
		stats.addHit(20000+i*500+30, Pad::SNARE);
	}
	stats.addHit(9000, Pad::SNARE); // During the pause
	CHECK_EQUAL(stats.compute().division, 1);
	CHECK_EQUAL(stats.compute().all.count, 16);
	CHECK_EQUAL(toMs(stats.compute().all.average), 30);
	CHECK(!stats.compute().bMetronome);

	// Offset of the settings
	stats.setSongOffset(20);
	CHECK_EQUAL(toMs(stats.compute().all.average), 10);

	stats.onSong();
	CHECK(stats.isEmpty());

	// The metronome is used if both are playing
	addBeats(stats, 0, 4, 500, YARG);
	addBeats(stats, 2100, 4, 500);
	for (int i=0; i<4; ++i)
	{
		stats.addBeat(3700+i*500, MidiSession::BEAT_STRONG, YARG);
		stats.addHit(2100+i*500+5, Pad::SNARE);
	}
	CHECK(stats.compute().bMetronome);
	CHECK_EQUAL(stats.compute().all.count, 4);
	CHECK_EQUAL(toMs(stats.compute().all.average), 5); // Without the offset

	addBeats(stats, 30000, 4, 500, YARG);
	CHECK(!stats.compute().bMetronome);
}
