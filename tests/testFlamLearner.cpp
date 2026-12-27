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
#include "Bench.h"
#include "FlamLearner.h"

#include <random>

typedef std::vector<int> Notes;

/**
 * A drummer, not very regular.
 */
struct Drummer
{
	int flamTime;		///< Between the hits of a flam, in ms
	int flamDeviation;
	int soft;			///< Velocities
	int strong;
	int rollTime;		///< Between the hits of a roll, in ms
	int rollDeviation;

	std::vector<FlamLearner::Hit> playFlams(int time, int count, std::mt19937& rGenerator) const
	{
		std::vector<FlamLearner::Hit> hits;
		for (int i=0; i<count; ++i)
		{
			hits.push_back(FlamLearner::Hit{time+i*800, vary(soft, 8, rGenerator)});
			hits.push_back(FlamLearner::Hit{time+i*800+std::max(5, vary(flamTime, flamDeviation, rGenerator)), vary(strong, 10, rGenerator)});
		}
		return hits;
	}

	std::vector<FlamLearner::Hit> playRoll(int time, int count, std::mt19937& rGenerator) const
	{
		std::vector<FlamLearner::Hit> hits;
		for (int i=0; i<count; ++i)
		{
			hits.push_back(FlamLearner::Hit{time, vary(85, 10, rGenerator)});
			time += vary(rollTime, rollDeviation, rGenerator);
		}
		return hits;
	}

	static int vary(int value, int deviation, std::mt19937& rGenerator)
	{
		return std::min(127, std::max(1, std::uniform_int_distribution<int>(value-deviation, value+deviation)(rGenerator)));
	}
};

static int countConverted(const FlamLearner::Result& result, const std::vector<FlamLearner::Hit>& hits)
{
	const Slot::Ptr pSlot = createSlot();
	Pad& snare = *pSlot->getPads()[Pad::SNARE];
	snare.isFlamActivated->set(true);
	snare.typeFlam->set(Pad::TOM1);
	snare.funcFlams->set(result.curve);
	snare.flamCancelDuringRoll->set(result.roll);
	Player player(pSlot);
	for (const FlamLearner::Hit& hit : hits)
	{
		player.hit(hit.time, Pad::SNARE, hit.velocity);
	}
	const Notes& notes = player.takeNotes();
	CHECK_EQUAL(int(notes.size()), int(hits.size()));
	return int(std::count(notes.begin(), notes.end(), int(Pad::NOTE_TOM1)));
}

TEST(flamlearner, "the settings work with other flams and rolls of the same drummer")
{
	std::mt19937 generator(5);
	const Drummer drummers[] = {
		{30, 8, 45, 105, 110, 12},	// Usual
		{60, 12, 50, 100, 120, 10},	// Slow flams
		{95, 12, 40, 105, 125, 10},	// Very slow flams, after the default limit of 80 ms
		{25, 6, 85, 95, 100, 10},	// Nearly the same strength
		{55, 10, 45, 105, 62, 6},	// The roll is as fast as the flams
		{35, 8, 60, 127, 180, 15}};	// Always at the maximum
	for (const Drummer& drummer : drummers)
	{
		for (int i=0; i<20; ++i)
		{
			FlamLearner learner;
			for (const FlamLearner::Hit& hit : drummer.playFlams(1000, 12, generator)) {learner.addFlamHit(hit.time, hit.velocity);}
			learner.endGroup();
			CHECK_EQUAL(int(learner.getFlams().size()), 12);
			for (const FlamLearner::Hit& hit : drummer.playRoll(20000, 32, generator)) {learner.addRollHit(hit.time, hit.velocity);}

			const FlamLearner::Result result = learner.compute(100);
			CHECK(result.recognizedCount>=11);
			CHECK(result.convertedCount<=1);
			CHECK(result.curve.size()==2 && result.curve[0].x()==0 && result.curve[1].x()<=FlamLearner::MAX_FLAM_TIME);

			// The same count as the engine
			std::vector<FlamLearner::Hit> hits = learner.getRoll();
			CHECK_EQUAL(countConverted(result, hits), result.convertedCount);

			const int flams = countConverted(result, drummer.playFlams(1000, 50, generator));
			const int rolls = countConverted(result, drummer.playRoll(1000, 100, generator));
			if (flams<44 || rolls>4)
			{
				Test::fail(__FILE__, __LINE__, "flams of " + std::to_string(drummer.flamTime) + " ms: " + std::to_string(flams) + "/50, roll " + std::to_string(rolls) + "/100, limit "
					+ std::to_string(result.curve[1].x()) + " factor " + std::to_string(result.curve[1].y()) + " roll " + std::to_string(result.roll));
			}
		}
	}
}

TEST(flamlearner, "groups of hits")
{
	FlamLearner learner;
	CHECK(learner.compute(100).curve.isEmpty()); // Nothing played
	const auto play = [&](int time, const std::vector<int>& offsets)
	{
		for (int offset : offsets) {learner.addFlamHit(time+offset, 60+offset);}
	};
	play(1000, {0, 30});
	play(2000, {0});			// Only one hit
	play(3000, {0, 25, 55});	// A double hit
	play(4000, {0, 40});
	learner.endGroup();
	learner.endGroup();
	CHECK_EQUAL(int(learner.getFlams().size()), 2);
	CHECK_EQUAL(learner.getFlams()[1].time, 40);
	CHECK_EQUAL(learner.getFlams()[1].second, 100);
	CHECK_EQUAL(learner.getSingleCount(), 1);
	CHECK_EQUAL(learner.getMultipleCount(), 1);

	// Without a roll the current value does not change
	const FlamLearner::Result result = learner.compute(77);
	CHECK_EQUAL(result.roll, 77);
	CHECK_EQUAL(result.recognizedCount, 2);
	CHECK_EQUAL(result.curve[1].x(), 51.);
	CHECK_EQUAL(result.curve[1].y(), 1.);
}
