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
#include "Bench.h"
#include "DoubleHitLearner.h"
#include "HitFilter.h"
#include "Test.h"

#include <algorithm>
#include <random>
#include <string>

namespace
{
	struct SimulatedHit
	{
		int time;
		int velocity;
		bool bReal;
	};

	/**
	 * A drum that vibrates after the hits.
	 */
	struct Drum
	{
		const char*	szName;
		int			falseTime;		///< Of the first false hit, in ms
		int			timeDeviation;
		int			falseLevel;		///< In % of the real hit
		int			levelDeviation;
		int			count;			///< Maximum of false hits after a hit
		int			chance;			///< Of each false hit, in %
		int			rollTime;		///< Between the hits of the roll, in ms

		void hit(int time, int velocity, std::mt19937& rGenerator, std::vector<SimulatedHit>& rHits) const
		{
			rHits.push_back(SimulatedHit{time, velocity, true});
			for (int i=1; i<=count; ++i)
			{
				const int level = velocity*vary(falseLevel, levelDeviation, rGenerator)/100/i;
				if (vary(50, 50, rGenerator)<chance && level>=5) // The module does not send the weakest ones
				{
					rHits.push_back(SimulatedHit{time+i*vary(falseTime, timeDeviation, rGenerator), std::min(127, level), false});
				}
			}
		}

		std::vector<SimulatedHit> playSingles(int count, std::mt19937& rGenerator) const
		{
			std::vector<SimulatedHit> hits;
			for (int i=0; i<count; ++i) {hit(1000+i*1200, vary(112, 15, rGenerator), rGenerator, hits);}
			return sort(hits);
		}

		std::vector<SimulatedHit> playRoll(int count, std::mt19937& rGenerator) const
		{
			std::vector<SimulatedHit> hits;
			for (int i=0, time=100000; i<count; ++i, time+=vary(rollTime, rollTime/10, rGenerator)) {hit(time, vary(90, 18, rGenerator), rGenerator, hits);}
			return sort(hits);
		}

		static std::vector<SimulatedHit> sort(std::vector<SimulatedHit> hits)
		{
			std::stable_sort(hits.begin(), hits.end(), [](const SimulatedHit& a, const SimulatedHit& b) {return a.time<b.time;});
			return hits;
		}

		static int vary(int value, int deviation, std::mt19937& rGenerator)
		{
			return std::uniform_int_distribution<int>(value-deviation, value+deviation)(rGenerator);
		}
	};

	struct Count
	{
		int falseHits = 0;
		int removed = 0;
		int realHits = 0;
		int lost = 0;
	};

	Count filter(const DoubleHitLearner::Result& result, const std::vector<SimulatedHit>& hits)
	{
		Trigger trigger;
		trigger.inputNotes.insert(DrumNote(38));
		trigger.maskTime = result.maskTime;
		trigger.retrigWindow = result.retrigWindow;
		trigger.retrigLevel = result.retrigLevel;
		HitFilter hitFilter;
		hitFilter.setTriggers(Trigger::List(1, trigger));
		Count count;
		for (const SimulatedHit& hit : hits)
		{
			const bool bIgnored = hitFilter.onNoteOn(9, 38, hit.velocity, hit.time).result!=HitFilter::KEPT;
			++(hit.bReal ? count.realHits : count.falseHits);
			(hit.bReal ? count.lost : count.removed) += bIgnored;
		}
		return count;
	}
}

TEST(doublehits, "the settings work with other hits of the same drum")
{
	std::mt19937 generator(3);
	const Drum drums[] = {
		{"snare", 28, 6, 20, 8, 1, 60, 110},
		{"cymbal, several weak hits", 45, 12, 22, 8, 3, 80, 125},
		{"long vibration", 110, 25, 14, 5, 2, 80, 150},
		{"as strong as the real hit", 18, 5, 85, 12, 1, 70, 110},
		{"rare", 30, 6, 25, 6, 1, 25, 100},
		{"very fast roll", 25, 5, 25, 8, 1, 60, 65}};
	for (const Drum& drum : drums)
	{
		Count singles;
		Count rolls;
		DoubleHitLearner::Result result;
		for (int i=0; i<10; ++i)
		{
			DoubleHitLearner learner;
			for (const SimulatedHit& hit : drum.playSingles(12, generator)) {learner.addSingleHit(hit.time, hit.velocity);}
			learner.endGroup();
			CHECK_EQUAL(int(learner.getGroups().size()), 12);
			for (const SimulatedHit& hit : drum.playRoll(32, generator)) {learner.addRollHit(hit.time, hit.velocity);}
			result = learner.compute();
			if (!result.bFound) {continue;} // No luck, the drum did not vibrate
			CHECK_EQUAL(result.removedCount, result.falseCount);

			const auto add = [](Count& rTotal, const Count& count)
			{
				rTotal.falseHits += count.falseHits;
				rTotal.removed += count.removed;
				rTotal.realHits += count.realHits;
				rTotal.lost += count.lost;
			};
			add(singles, filter(result, drum.playSingles(100, generator)));
			add(rolls, filter(result, drum.playRoll(100, generator)));
		}
		if (singles.removed<singles.falseHits*0.95 || rolls.removed<rolls.falseHits*0.9 || rolls.lost>rolls.realHits*0.02)
		{
			Test::fail(__FILE__, __LINE__, std::string(drum.szName) + ": false hits " + std::to_string(singles.removed) + "/" + std::to_string(singles.falseHits)
				+ ", roll " + std::to_string(rolls.removed) + "/" + std::to_string(rolls.falseHits) + ", lost " + std::to_string(rolls.lost) + "/" + std::to_string(rolls.realHits)
				+ ", last mask " + std::to_string(result.maskTime) + " window " + std::to_string(result.retrigWindow) + " level " + std::to_string(result.retrigLevel));
		}
	}
}

TEST(doublehits, "groups of hits")
{
	DoubleHitLearner learner;
	CHECK(!learner.compute().bFound); // Nothing played
	learner.addSingleHit(1000, 110);
	learner.addSingleHit(2500, 120);
	learner.endGroup();
	learner.endGroup();
	CHECK_EQUAL(int(learner.getGroups().size()), 2);
	CHECK_EQUAL(learner.getFalseCount(), 0);
	CHECK(!learner.compute().bFound); // A good drum

	learner.addSingleHit(4000, 120);
	learner.addSingleHit(4150, 100); // Really played
	learner.addSingleHit(6000, 120);
	learner.addSingleHit(6030, 24);
	learner.endGroup();
	CHECK_EQUAL(learner.getPlayedTwiceCount(), 1);
	CHECK_EQUAL(int(learner.getGroups().size()), 3);
	CHECK_EQUAL(learner.getFalseCount(), 1);

	// Lightest correction, without a mask time because the false hit is weak
	const DoubleHitLearner::Result result = learner.compute();
	CHECK(result.bFound);
	CHECK_EQUAL(result.removedCount, 1);
	CHECK_EQUAL(result.maskTime, 0);
	CHECK(result.retrigLevel>=25 && result.retrigLevel<=60);
	CHECK(result.retrigWindow>=50 && result.retrigWindow<=150);
	CHECK_EQUAL(result.rollCount, 0);
}

TEST(doublehits, "the roll limits the correction")
{
	DoubleHitLearner learner;
	for (int i=0; i<12; ++i)
	{
		learner.addSingleHit(1000+i*1200, 120);
		learner.addSingleHit(1030+i*1200, 30);
	}
	learner.endGroup();
	learner.addRollHit(20000, 90); // Played before the roll
	for (int i=0; i<32; ++i)
	{
		learner.addRollHit(21000+i*70, i%2 ? 38 : 120); // The soft hits of the roll arrive after the false hits
	}
	CHECK_EQUAL(int(learner.getRoll().size()), 32);
	const DoubleHitLearner::Result result = learner.compute();
	CHECK_EQUAL(result.removedCount, 12);
	CHECK_EQUAL(result.rollLostCount, 0);
	CHECK_EQUAL(result.rollIgnoredCount, 0);
}

TEST(doublehits, "the false hits can't be told from the roll")
{
	DoubleHitLearner learner;
	for (int i=0; i<12; ++i)
	{
		learner.addSingleHit(1000+i*1200, 120);
		learner.addSingleHit(1090+i*1200, 90);
	}
	learner.endGroup();
	for (int i=0; i<32; ++i)
	{
		learner.addRollHit(21000+i*90, i%2 ? 85 : 115);
	}

	// Never a success: the user knows it
	const DoubleHitLearner::Result result = learner.compute();
	CHECK(result.bFound);
	CHECK(result.removedCount<result.falseCount || result.rollLostCount>=10);
}
