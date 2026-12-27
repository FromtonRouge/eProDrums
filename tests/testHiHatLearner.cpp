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
#include "Foot.h"
#include "HiHatLearner.h"
#include "HiHatPositionCurve.h"
#include "SlotTemplate.h"

#include <cstdlib>
#include <iostream>
#include <string>

static const Foot FEET[] = {
	//									closed open move openLead closeLead interval step noise bounce
	{"usual",							2,	90,	90,	45,	80,	8,	1,	1,	4},
	{"quick foot",						0,	100,45,	30,	50,	5,	1,	0,	6},
	{"slow foot",						5,	80,	150,90,	130,10,	1,	1,	5},
	{"does not press the pedal much",	18,	85,	90,	50,	85,	8,	1,	2,	8},
	{"opens a little",					3,	38,	70,	40,	70,	8,	1,	1,	4},
	{"pedal with few positions",		0,	96,	90,	50,	85,	12,	8,	0,	0},
	{"slow module",						4,	90,	90,	60,	90,	25,	2,	0,	5},
	{"noisy pedal",						6,	95,	80,	45,	75,	3,	1,	3,	6},
	// Some hits arrive before the pedal has really moved: no setting is perfect
	{"opens at the last moment",		4,	90,	80,	22,	75,	6,	1,	1,	5},
	{"moves the foot a lot",			5,	95,	80,	45,	75,	8,	1,	1,	16}};

static HiHatLearner learn(const Foot& foot, int beat, std::mt19937& rGenerator, int& rMeasures)
{
	HiHatLearner learner(foot.closed);
	const auto play = [&](const std::vector<Foot::Hit>& hits, int begin, int end)
	{
		return foot.play(hits, begin, end, rGenerator, [&](int time, int position)
		{
			if (position>=0) {learner.addPedal(time, position);}
			else {learner.addHit(time, 100);}
		});
	};
	int time = 1000;
	for (const Foot::Hit& hit : play(Foot::createHits(time, beat, "x", 8), 0, time+9*beat)) {learner.addClosedHit(hit.time);}
	time += 12*beat;
	int count = 0;
	std::vector<Foot::Hit> open = Foot::createHits(time, beat, "o", 8);
	open.push_back(Foot::Hit{time+9*beat, false}); // The foot goes back
	for (const Foot::Hit& hit : play(open, time-2*beat, time+11*beat))
	{
		if (hit.bOpen && learner.addOpenHit(hit.time)) {++count;}
	}
	CHECK(count>=7); // The pedal can still be moving on the first hit
	time += 16*beat;
	std::vector<Foot::Hit> rhythm = Foot::createHits(time, beat, "xxxo", 8);
	rhythm.push_back(Foot::Hit{time+32*beat, false});
	play(rhythm, time-2*beat, time+34*beat);
	rMeasures = 0;
	for (int i=0; i<8; ++i, time+=4*beat)
	{
		if (learner.addMeasure({time, time+beat, time+2*beat, time+3*beat})==HiHatLearner::MEASURE_OK) {++rMeasures;}
	}
	return learner;
}

/// @return Percentage of the hits in the right state in another performance, played by the engine
static double getScore(const Slot::Ptr& pSlot, const Foot& foot, const std::string& pattern, int interval, std::mt19937& rGenerator)
{
	Player player(pSlot);
	std::vector<bool> states;
	QObject::connect(&player.engine, &MidiEngine::signalMidiOut, [&](const MidiMessage& message)
	{
		if (message.isNoteOnMsg()) {states.push_back(message.hiHatState==HiHatPositionCurve::HHS_OPEN);}
	});
	const std::vector<Foot::Hit> hits = foot.play(Foot::createHits(1000, interval, pattern, 40), 0, 2000+interval*int(pattern.size())*40, rGenerator, [&](int time, int position)
	{
		if (position>=0) {player.movePedal(time, position);}
		else {player.hitHiHat(time);}
	});
	CHECK_EQUAL(int(states.size()), int(hits.size()));
	int right = 0;
	for (size_t i=0; i<hits.size() && i<states.size(); ++i) {right += states[i]==hits[i].bOpen;}
	return 100.*right/hits.size();
}

static void apply(HiHatPedalElement& rPedal, const HiHatLearner::Result& result)
{
	rPedal.securityPosition->set(result.settings.securityPosition);
	if (result.bPositionUsed) {rPedal.controlPosThreshold->set(result.settings.controlPosition);}
	if (result.bSpeedUsed)
	{
		rPedal.isBlueDetectionBySpeed->set(true);
		rPedal.openSpeed->set(result.settings.openSpeed);
		rPedal.closeSpeed->set(result.settings.closeSpeed);
	}
}

TEST(hihatlearner, "the settings work with other rhythms of the same drummer")
{
	std::mt19937 generator(3);
	for (SlotTemplate::Type type : {SlotTemplate::ROCK_BAND, SlotTemplate::YARG_ELITE})
	{
		for (const Foot& foot : FEET)
		{
			const Slot::Ptr pSlot = createSlot();
			SlotTemplate::apply(type, *pSlot);
			const double before = getScore(pSlot, foot, "xxxoxxxxxoxxxxxo", 300, generator);
			const double fastBefore = getScore(pSlot, foot, "xxxxxxxxxxxxxx.o....", 130, generator);
			int measures = 0;
			const HiHatLearner learner = learn(foot, 500, generator, measures);
			const HiHatLearner::Result result = learner.compute(*pSlot);
			apply(getPedal(pSlot), result);
			const double after = getScore(pSlot, foot, "xxxoxxxxxoxxxxxo", 300, generator);
			const double other = getScore(pSlot, foot, "xoxxxoxo", 350, generator);
			const double fast = getScore(pSlot, foot, "xxxxxxxxxxxxxx.o....", 130, generator);
			CHECK_EQUAL(measures, 8);
			CHECK(result.bFound);
			CHECK_EQUAL(result.hitCount, 32);
			CHECK(result.rightCount>=result.previousRightCount);
			CHECK_EQUAL(int(learner.getOpenHits(*pSlot, result).size()), 32);
			if (std::getenv("HIHAT_DETAILS") || result.rightCount<30 || after<95 || other<90 || fast<90 || after<before-2 || fast<fastBefore-4)
			{
				const std::string text = std::string(foot.szName) + ": " + std::to_string(result.previousRightCount) + " -> " + std::to_string(result.rightCount)
					+ ", other rhythms " + std::to_string(before) + " -> " + std::to_string(after) + ", " + std::to_string(other) + " %, fast " + std::to_string(fastBefore) + " -> " + std::to_string(fast) + " %, secured " + std::to_string(result.settings.securityPosition)
					+ " control " + std::to_string(result.settings.controlPosition) + " speeds " + std::to_string(result.settings.openSpeed) + " " + std::to_string(result.settings.closeSpeed) + " late " + std::to_string(result.lateCount) + (result.bUnchanged ? " unchanged" : "");
				if (std::getenv("HIHAT_DETAILS")) {std::cout << text << std::endl;}
				else {Test::fail(__FILE__, __LINE__, text);}
			}
		}
	}
}

TEST(hihatlearner, "only the detections of the slot are used")
{
	std::mt19937 generator(4);
	int measures = 0;
	const HiHatLearner learner = learn(FEET[0], 500, generator, measures);
	const Slot::Ptr pSlot = createSlot();
	HiHatPedalElement& pedal = getPedal(pSlot);
	pedal.controlPosThreshold->set(99);
	pedal.openSpeed->set(1234);

	// Without any detection the speed is turned on
	HiHatLearner::Result result = learner.compute(*pSlot);
	CHECK(result.bFound && result.bSpeedUsed && !result.bPositionUsed);
	CHECK_EQUAL(result.previousRightCount, 24);
	CHECK_EQUAL(result.rightCount, 32);

	pedal.isBlueDetectionByPosition->set(true);
	result = learner.compute(*pSlot);
	CHECK(result.bFound && !result.bSpeedUsed && result.bPositionUsed);
	CHECK(result.rightCount>result.previousRightCount);
	CHECK(result.settings.controlPosition>result.settings.securityPosition);
	CHECK_EQUAL(result.settings.openSpeed, 1234);

	// The slot is only read
	CHECK_EQUAL(pedal.controlPosThreshold->get(), 99);
	CHECK_EQUAL(pedal.securityPosition->get(), 0);
	CHECK(!pedal.isBlueDetectionBySpeed->get());
	CHECK_EQUAL(pedal.getCurrentControlPos(), 0);
}

TEST(hihatlearner, "a foot that is late")
{
	std::mt19937 generator(6);
	const Foot late = {"late", 3, 90, 80, -25, 80, 8, 1, 1, 3};
	int measures = 0;
	const HiHatLearner learner = learn(late, 500, generator, measures);
	CHECK_EQUAL(measures, 8);
	const Slot::Ptr pSlot = createSlot();
	SlotTemplate::apply(SlotTemplate::YARG_ELITE, *pSlot);
	const HiHatLearner::Result result = learner.compute(*pSlot);
	CHECK(result.lateCount>=6);
	CHECK(result.rightCount>=24);
}

TEST(hihatlearner, "measures with a mistake")
{
	HiHatLearner learner(0);
	CHECK(!learner.compute(*createSlot()).bFound);
	learner.addHit(100, 90);
	learner.addClosedHit(100);
	CHECK(!learner.addOpenHit(1000)); // The pedal has not moved
	learner.addPedal(1500, 90);
	CHECK(learner.addOpenHit(2000));
	CHECK_EQUAL(learner.getPosition(1499), 0);
	CHECK_EQUAL(learner.getPosition(1500), 90);
	learner.addPedal(2500, 0);

	int time = 10000;
	const auto measure = [&](const std::vector<int>& hits, int open, int closed)
	{
		time += 4000;
		for (int hit : hits) {learner.addHit(time+std::abs(hit), hit<0 ? 20 : 100);}
		learner.addPedal(time+open, 90);
		learner.addPedal(time+closed, 0);
		return learner.addMeasure({time, time+500, time+1000, time+1500});
	};
	CHECK_EQUAL(int(measure({0, 510, 990, 1500}, 1450, 1900)), int(HiHatLearner::MEASURE_OK));
	CHECK_EQUAL(int(measure({0, 510, 1500}, 1450, 1900)), int(HiHatLearner::MEASURE_MISSING_HIT));
	CHECK_EQUAL(int(measure({0, 200, 510, 990, 1500}, 1450, 1900)), int(HiHatLearner::MEASURE_TOO_MANY_HITS));
	CHECK_EQUAL(int(measure({0, -200, 510, 990, 1500}, 1450, 1900)), int(HiHatLearner::MEASURE_OK)); // Noise of the pedal
	CHECK_EQUAL(int(measure({0, 510, 990, 1500}, 1800, 1900)), int(HiHatLearner::MEASURE_NOT_OPEN));
	CHECK_EQUAL(int(measure({0, 510, 990, 1500}, 450, 1900)), int(HiHatLearner::MEASURE_NOT_CLOSED));
	CHECK_EQUAL(learner.getMeasureCount(), 2);
}

TEST(hihatlearner, "a secured position under the closed pedal is changed even without mistake")
{
	std::mt19937 generator(8);
	const Foot foot = {"high closed position", 24, 88, 90, 50, 85, 8, 1, 1, 6};
	int measures = 0;
	const HiHatLearner learner = learn(foot, 500, generator, measures);
	const Slot::Ptr pSlot = createSlot();
	SlotTemplate::apply(SlotTemplate::YARG_ELITE, *pSlot);
	HiHatLearner::Result result = learner.compute(*pSlot);
	CHECK(result.bFound && !result.bUnchanged);
	CHECK(result.settings.securityPosition>=24 && result.settings.securityPosition<45);
	CHECK(result.rightCount>=result.previousRightCount);

	// The settings found are then kept
	apply(getPedal(pSlot), result);
	result = learner.compute(*pSlot);
	CHECK(result.bUnchanged);
	CHECK_EQUAL(result.rightCount, result.previousRightCount);
}
