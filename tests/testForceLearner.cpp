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
#include "ForceLearner.h"

#include <random>

namespace
{
	const int BEAT(428); // ms between two clicks, 70 bpm

	/// Plays the two parts, with a click for each hit
	struct Drummer
	{
		int accent;
		int normal;
		int ghost;
		int deviation;	///< Of the velocities
		int late;		///< ms

		ForceLearner play(bool bBeats=true) const
		{
			std::mt19937 random(5);
			const auto vary = [&random](int value, int range) {return value-range+int(random()%(2*range+1));};
			ForceLearner learner;
			int time = 1000;
			for (ForceLearner::Part part : {ForceLearner::PART_ACCENTS, ForceLearner::PART_GHOSTS})
			{
				for (int i=0; i<32; ++i, time+=BEAT)
				{
					const bool bBeat = i%2==0;
					if (bBeats) {learner.addBeat(time, bBeat);}
					const int velocity = part==ForceLearner::PART_ACCENTS ? (bBeat ? accent : normal) : bBeat ? normal : ghost;
					learner.addHit(part, vary(time+late, 40), std::max(1, std::min(127, vary(velocity, deviation))));
				}
			}
			return learner;
		}
	};
}

TEST(forcelearner, "the values are halfway between the two kinds of hits")
{
	for (int late : {-80, 0, 80})
	{
		const ForceLearner learner = Drummer{105, 75, 35, 6, late}.play();
		const ForceLearner::Result result = learner.compute(ScoreMatcher::ForceCheck());
		CHECK(result.bAccents && result.bGhosts && !result.bTooLoud);
		CHECK_EQUAL(result.accentCount, 16);
		CHECK_EQUAL(result.rightAccents, 16);
		CHECK_EQUAL(result.ghostCount, 16);
		CHECK_EQUAL(result.rightGhosts, 16);
		CHECK(std::abs(result.normalVelocity-75)<=4);
		CHECK(std::abs(result.check.ghostLimit-55)<=4);
		CHECK(result.check.accentPercent>=14 && result.check.accentPercent<=26);
		const std::vector<ForceLearner::Hit> hits = learner.getHits(ForceLearner::PART_GHOSTS);
		for (size_t i=0; i<hits.size(); ++i) {CHECK_EQUAL(hits[i].bBeat, i%2==0);}
	}
}

TEST(forcelearner, "a hit is received before its click")
{
	ForceLearner learner;
	learner.addBeat(1000, true);
	learner.addBeat(1400, false);
	learner.addHit(ForceLearner::PART_ACCENTS, 990, 100);
	learner.addHit(ForceLearner::PART_ACCENTS, 1500, 100);
	learner.addHit(ForceLearner::PART_ACCENTS, 1700, 100);
	const std::vector<ForceLearner::Hit> hits = learner.getHits(ForceLearner::PART_ACCENTS);
	CHECK(hits[0].bBeat && !hits[1].bBeat && hits[2].bBeat);
}

TEST(forcelearner, "a mistake, or no metronome")
{
	ForceLearner learner = Drummer{105, 75, 35, 0, 0}.play(false);
	const ForceLearner::Result before = learner.compute(ScoreMatcher::ForceCheck());
	CHECK_EQUAL(before.check.accentPercent, 20);
	CHECK_EQUAL(before.check.ghostLimit, 55);
	learner.addHit(ForceLearner::PART_GHOSTS, 90000, 75);
	learner.addHit(ForceLearner::PART_GHOSTS, 90400, 90); // Too loud for a ghost note
	const ForceLearner::Result after = learner.compute(ScoreMatcher::ForceCheck());
	CHECK(after.check==before.check);
	CHECK_EQUAL(after.ghostCount, 17);
	CHECK_EQUAL(after.rightGhosts, 16);
}

TEST(forcelearner, "the values which are not found are kept")
{
	ScoreMatcher::ForceCheck current;
	current.ghostLimit = 50;
	current.accentPercent = 33;

	// The gain of the pad is too high
	const ForceLearner::Result loud = Drummer{127, 127, 40, 0, 0}.play().compute(current);
	CHECK(!loud.bAccents && loud.bTooLoud && loud.bGhosts);
	CHECK_EQUAL(loud.check.accentPercent, 33);
	CHECK_EQUAL(loud.check.ghostLimit, 84);

	// The same force everywhere, or nothing
	const ForceLearner::Result same = Drummer{80, 80, 80, 5, 0}.play().compute(current);
	CHECK(same.check==current);
	const ForceLearner::Result nothing = ForceLearner().compute(current);
	CHECK(nothing.check==current && !nothing.bAccents && !nothing.bGhosts && !nothing.bTooLoud);
	ForceLearner few;
	for (int i=0; i<8; ++i) {few.addHit(ForceLearner::PART_ACCENTS, i*400, i%2 ? 60 : 110);}
	CHECK(!few.compute(current).bAccents);
}
