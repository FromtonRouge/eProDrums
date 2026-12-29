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
#include "SoundDelayLearner.h"

#include <cmath>
#include <random>

namespace
{
	const int SLOW(750); // ms between two clicks, 80 bpm
	const int FAST(500); // 120 bpm
	const int COUNT(SoundDelayLearner::BEAT_COUNT);

	/// One hit on each click, then the click which ends the part
	struct Drummer
	{
		int late;		///< ms after the clicks
		int deviation;
		int seed;

		void play(SoundDelayLearner& rLearner, SoundDelayLearner::Part part, int count=COUNT) const
		{
			std::mt19937 random(seed+part);
			const int interval = part==SoundDelayLearner::PART_SLOW ? SLOW : FAST;
			int time = part==SoundDelayLearner::PART_SLOW ? 5000 : 30000;
			for (int i=0; i<=COUNT; ++i, time+=interval)
			{
				rLearner.addBeat(part, time);
				if (i<count) {rLearner.addHit(part, time+late-deviation+int(random()%(2*deviation+1)));}
			}
		}
	};

	SoundDelayLearner play(int slowLate, int fastLate, int deviation=15)
	{
		SoundDelayLearner learner;
		Drummer{slowLate, deviation, 3}.play(learner, SoundDelayLearner::PART_SLOW);
		Drummer{fastLate, deviation, 3}.play(learner, SoundDelayLearner::PART_FAST);
		return learner;
	}
}

TEST(sounddelaylearner, "the delay is the average of the hits at the two tempos")
{
	for (int late : {-60, -8, 0, 45, 180, 280})
	{
		const SoundDelayLearner::Result result = play(late, late).compute();
		CHECK(result.bFound && !result.bTempo && !result.bLimited);
		CHECK(std::abs(result.delay-late)<=4);
		for (const SoundDelayLearner::Stats& stats : result.parts)
		{
			CHECK_EQUAL(stats.count, COUNT);
			CHECK_EQUAL(stats.usedCount, COUNT);
			CHECK(stats.isFound() && stats.deviation>3 && stats.deviation<15 && std::abs(stats.average-late)<=5);
		}
	}

	// Out of the limits of the setting
	const SoundDelayLearner::Result high = play(340, 340).compute();
	CHECK(high.bFound && high.bLimited);
	CHECK_EQUAL(high.delay, int(SoundDelayLearner::MAX_DELAY));
}

TEST(sounddelaylearner, "the averages of the two tempos are compared")
{
	const SoundDelayLearner::Result result = play(42, 10, 8).compute();
	CHECK(result.bFound && result.bTempo);
	CHECK(std::abs(result.delay-26)<=3);
	CHECK(!play(30, 20, 8).compute().bTempo);
}

TEST(sounddelaylearner, "one hit for each click, and a hit far from the other ones is a mistake")
{
	SoundDelayLearner learner = play(50, 50, 5);
	learner.addHit(SoundDelayLearner::PART_FAST, 30000+3*FAST+200);		// Second hit of a click: not used
	learner.addHit(SoundDelayLearner::PART_FAST, 30000+COUNT*FAST+40);	// After the last click to play
	CHECK_EQUAL(int(learner.getHits(SoundDelayLearner::PART_FAST).size()), COUNT);

	SoundDelayLearner mistakes;
	Drummer{50, 5, 3}.play(mistakes, SoundDelayLearner::PART_FAST);
	Drummer{50, 5, 3}.play(mistakes, SoundDelayLearner::PART_SLOW, COUNT-3);
	mistakes.addHit(SoundDelayLearner::PART_SLOW, 5000+(COUNT-2)*SLOW+300);
	mistakes.addHit(SoundDelayLearner::PART_SLOW, 5000+(COUNT-1)*SLOW-90);
	const std::vector<SoundDelayLearner::Hit> hits = mistakes.getHits(SoundDelayLearner::PART_SLOW);
	CHECK_EQUAL(int(hits.size()), COUNT-1);
	CHECK(hits[0].bUsed && hits[0].beat==0 && std::abs(hits[0].difference-50)<=5);
	CHECK(!hits[COUNT-3].bUsed && hits[COUNT-3].beat==COUNT-2 && hits[COUNT-3].difference==300);
	CHECK(!hits[COUNT-2].bUsed && hits[COUNT-2].beat==COUNT-1 && hits[COUNT-2].difference==-90);
	const SoundDelayLearner::Result result = mistakes.compute();
	CHECK(result.bFound);
	CHECK_EQUAL(result.parts[SoundDelayLearner::PART_SLOW].usedCount, COUNT-3);
	CHECK(std::abs(result.delay-50)<=2);
}

TEST(sounddelaylearner, "a hit is received before its click")
{
	SoundDelayLearner learner;
	learner.addHit(SoundDelayLearner::PART_SLOW, 800); // Before the first click
	learner.addBeat(SoundDelayLearner::PART_SLOW, 1000);
	learner.addHit(SoundDelayLearner::PART_SLOW, 980);
	learner.addHit(SoundDelayLearner::PART_SLOW, 1740);
	std::vector<SoundDelayLearner::Hit> hits = learner.getHits(SoundDelayLearner::PART_SLOW);
	CHECK(hits.size()==1 && hits[0].beat==0 && hits[0].difference==-20);
	learner.addBeat(SoundDelayLearner::PART_SLOW, 1750);
	hits = learner.getHits(SoundDelayLearner::PART_SLOW);
	CHECK(hits.size()==2 && hits[1].beat==1 && hits[1].difference==-10);
}

TEST(sounddelaylearner, "too few hits or irregular hits: nothing is found")
{
	const SoundDelayLearner::Result nothing = SoundDelayLearner().compute();
	CHECK(!nothing.bFound && nothing.delay==0 && nothing.parts[0].count==0);

	SoundDelayLearner few;
	Drummer{30, 10, 3}.play(few, SoundDelayLearner::PART_SLOW);
	Drummer{30, 10, 3}.play(few, SoundDelayLearner::PART_FAST, SoundDelayLearner::MIN_HITS-1);
	const SoundDelayLearner::Result fewResult = few.compute();
	CHECK(!fewResult.bFound && fewResult.parts[SoundDelayLearner::PART_SLOW].isFound());
	CHECK(!fewResult.parts[SoundDelayLearner::PART_FAST].isEnough() && fewResult.parts[SoundDelayLearner::PART_FAST].isRegular());

	// Only the slow tempo
	SoundDelayLearner half;
	Drummer{30, 10, 3}.play(half, SoundDelayLearner::PART_SLOW);
	CHECK(!half.compute().bFound);

	const SoundDelayLearner::Result irregular = play(30, 30, 70).compute();
	CHECK(!irregular.bFound);
	CHECK(irregular.parts[SoundDelayLearner::PART_SLOW].isEnough() && !irregular.parts[SoundDelayLearner::PART_SLOW].isRegular());
}
