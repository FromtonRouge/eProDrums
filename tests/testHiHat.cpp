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

typedef std::vector<int> Notes;
typedef HiHatPedalElement Pedal;

static const int CLOSED = Pad::NOTE_HIHAT;
static const int OPEN = Pad::NOTE_OPEN_HIHAT;
static const int SIZZLE = Pad::NOTE_SIZZLE_HIHAT;

/// Secured under 10, open above 60 if the detection by position is enabled
static Slot::Ptr createHiHatSlot()
{
	const Slot::Ptr pSlot = createSlot();
	Pedal& rPedal = getPedal(pSlot);
	rPedal.securityPosition->set(10);
	rPedal.controlPosThreshold->set(60);
	rPedal.typeOpen->set(Pad::OPEN_HIHAT);
	return pSlot;
}

/// Closed, half-open, completely open, half-open, closed: one hit each time
static Notes playGesture(const Slot::Ptr& pSlot, int buffer=0)
{
	Player player(pSlot, buffer);
	player.movePedal(1000, 0);
	player.hitHiHat(1100);
	player.movePedal(1200, 30);
	player.movePedal(1210, 40);
	player.movePedal(1300, 41);
	player.hitHiHat(1400);
	player.movePedal(1500, 90);
	player.movePedal(1510, 120);
	player.hitHiHat(1600);
	player.movePedal(1700, 60);
	player.movePedal(1710, 50);
	player.hitHiHat(1800);
	player.movePedal(1900, 5);
	player.hitHiHat(2000);
	player.wait(2100);
	return player.takeNotes();
}

/// @return reason of the state of the hi-hat for each hit
static std::vector<int> listenReasons(Player& rPlayer, std::vector<int>& rReasons)
{
	QObject::connect(&rPlayer.engine, &MidiEngine::signalMidiOut, [&rReasons](const MidiMessage& message)
	{
		if (message.isNoteOnMsg())
		{
			rReasons.push_back(message.hiHatReason);
		}
	});
	return rReasons;
}

TEST(hihat, "half-open mode of Rock Band: a slow opening stays closed")
{
	const Slot::Ptr pSlot = createHiHatSlot();
	getPedal(pSlot).typeOpen->set(Pad::RIDE);
	getPedal(pSlot).isHalfOpenModeEnabled->set(true);
	CHECK_EQUAL(playGesture(pSlot), Notes{CLOSED, CLOSED, CLOSED, CLOSED, CLOSED});

	getPedal(pSlot).isOpenAboveHalfOpen->set(true);
	CHECK_EQUAL(playGesture(pSlot), Notes{CLOSED, CLOSED, Pad::NOTE_RIDE, CLOSED, CLOSED});
}

TEST(hihat, "half-open mode with a sizzle note")
{
	const Slot::Ptr pSlot = createHiHatSlot();
	getPedal(pSlot).isHalfOpenModeEnabled->set(true);
	getPedal(pSlot).typeHalfOpen->set(Pad::SIZZLE_HIHAT);
	CHECK_EQUAL(playGesture(pSlot), Notes{CLOSED, SIZZLE, SIZZLE, SIZZLE, CLOSED});

	getPedal(pSlot).isOpenAboveHalfOpen->set(true);
	CHECK_EQUAL(playGesture(pSlot), Notes{CLOSED, SIZZLE, OPEN, SIZZLE, CLOSED});
	CHECK_EQUAL(playGesture(pSlot, 25), Notes{CLOSED, SIZZLE, OPEN, SIZZLE, CLOSED});
}

TEST(hihat, "half-open mode with a still pedal")
{
	const Slot::Ptr pSlot = createHiHatSlot();
	getPedal(pSlot).isHalfOpenModeEnabled->set(true);
	getPedal(pSlot).typeHalfOpen->set(Pad::SIZZLE_HIHAT);
	Player player(pSlot);
	player.movePedal(1000, 0);
	player.movePedal(1200, 40);
	player.hitHiHat(1230); // Before the activation time (50 ms)
	player.hitHiHat(1400);
	CHECK_EQUAL(player.takeNotes(), Notes{CLOSED, SIZZLE});
}

TEST(hihat, "position only: closed under the threshold")
{
	const Slot::Ptr pSlot = createHiHatSlot();
	getPedal(pSlot).isBlueDetectionByPosition->set(true);
	std::vector<int> reasons;
	Player player(pSlot);
	listenReasons(player, reasons);
	player.movePedal(1000, 0);
	player.movePedal(1200, 40);
	player.movePedal(1300, 70);
	player.hitHiHat(1350);
	player.movePedal(1400, 59);
	player.hitHiHat(1500);
	CHECK_EQUAL(player.takeNotes(), Notes{OPEN, CLOSED});
	CHECK_EQUAL(reasons, std::vector<int>{Pedal::REASON_POSITION, Pedal::REASON_POSITION});
}

TEST(hihat, "a drum kit which loses the controller of its pedal has a closed hi-hat")
{
	const Slot::Ptr pSlot = createHiHatSlot();
	getPedal(pSlot).isBlueDetectionByPosition->set(true);
	Player player(pSlot);
	player.movePedal(1000, 0);
	player.movePedal(1200, 70);
	player.hitHiHat(1350);
	CHECK_EQUAL(player.takeNotes(), Notes{OPEN});

	// The same number: nothing changes
	player.engine.onDrumKitLoaded(&player.kit, "");
	player.hitHiHat(1500);
	CHECK_EQUAL(player.takeNotes(), Notes{OPEN});

	// No controller anymore: the last position of the pedal is forgotten, and its messages are not read
	player.kit.setHiHatControlCC(DrumKitMidiMap::NO_HIHAT_CONTROL);
	player.engine.onDrumKitLoaded(&player.kit, "");
	player.hitHiHat(1700);
	player.movePedal(1800, 90);
	player.hitHiHat(1900);
	CHECK_EQUAL(player.takeNotes(), (Notes{CLOSED, CLOSED}));
}

TEST(hihat, "position: the delay starts again each time, even with a still pedal")
{
	const Slot::Ptr pSlot = createHiHatSlot();
	getPedal(pSlot).isBlueDetectionByPosition->set(true);
	getPedal(pSlot).controlPosDelayTime->set(100);
	std::vector<int> reasons;
	Player player(pSlot);
	listenReasons(player, reasons);
	for (int time : {1000, 3000})
	{
		player.movePedal(time, 0);
		player.movePedal(time+200, 80);
		player.hitHiHat(time+299);
		player.hitHiHat(time+300);
		player.movePedal(time+400, 5);
	}
	CHECK_EQUAL(player.takeNotes(), Notes{CLOSED, OPEN, CLOSED, OPEN});
	CHECK_EQUAL(reasons, std::vector<int>{Pedal::REASON_POSITION_DELAY, Pedal::REASON_POSITION, Pedal::REASON_POSITION_DELAY, Pedal::REASON_POSITION});
}

TEST(hihat, "the secured position always wins")
{
	const Slot::Ptr pSlot = createHiHatSlot();
	getPedal(pSlot).isBlueDetectionByPosition->set(true);
	getPedal(pSlot).securityPosition->set(80);
	std::vector<int> reasons;
	Player player(pSlot);
	listenReasons(player, reasons);
	player.movePedal(1000, 0);
	player.movePedal(1200, 70);
	player.hitHiHat(1300);
	player.movePedal(1400, 81);
	player.hitHiHat(1500);
	CHECK_EQUAL(player.takeNotes(), Notes{CLOSED, OPEN});
	CHECK_EQUAL(reasons, std::vector<int>{Pedal::REASON_SECURED, Pedal::REASON_POSITION});
}

TEST(hihat, "the acceleration keeps the hi-hat open under the threshold")
{
	const Slot::Ptr pSlot = createHiHatSlot();
	Pedal& rPedal = getPedal(pSlot);
	rPedal.isBlueDetectionByPosition->set(true);
	rPedal.isBlueDetectionByAcceleration->set(true);
	rPedal.openAcceleration->set(1000);
	rPedal.closeAcceleration->set(-1000);
	std::vector<int> reasons;
	Player player(pSlot);
	listenReasons(player, reasons);
	player.movePedal(1000, 0);
	player.movePedal(1100, 1);
	player.movePedal(1110, 15);
	player.movePedal(1120, 30);
	player.hitHiHat(1125);
	player.movePedal(1130, 70);
	player.hitHiHat(1135);
	player.movePedal(1400, 5);
	player.hitHiHat(1410);
	CHECK_EQUAL(player.takeNotes(), Notes{OPEN, OPEN, CLOSED});
	CHECK_EQUAL(reasons, std::vector<int>{Pedal::REASON_ACCELERATION, Pedal::REASON_ACCELERATION, Pedal::REASON_SECURED});
}

TEST(hihat, "bow always closed, accent on the edge")
{
	const Slot::Ptr pSlot = createHiHatSlot();
	Pedal& rPedal = getPedal(pSlot);
	rPedal.isBowAlwaysYellow->set(true);
	rPedal.isBlueDetectionByAccent->set(true);
	rPedal.isBlueDetectionByPosition->set(true);
	Player player(pSlot);
	player.movePedal(1000, 0);
	player.movePedal(1100, 50);
	player.hitHiHat(1200, 127);
	player.hitHiHat(1400, 30);
	player.hitHiHat(1600, 127, NOTE_HIHAT_BOW);
	player.movePedal(1700, 100);
	player.hitHiHat(1800, 30);
	player.hitHiHat(2000, 30, NOTE_HIHAT_BOW);
	CHECK_EQUAL(player.takeNotes(), Notes{OPEN, CLOSED, CLOSED, OPEN, CLOSED});
}

/// Slot with the detection by speed only
static Slot::Ptr createSpeedSlot()
{
	const Slot::Ptr pSlot = createHiHatSlot();
	Pedal& rPedal = getPedal(pSlot);
	rPedal.isBlueDetectionBySpeed->set(true);
	rPedal.openSpeed->set(330);
	rPedal.closeSpeed->set(-330);
	return pSlot;
}

/// Regular movement of 5 measures, one every 20 ms, with a hit at any time between the measures. The last hit gives the state
static int playMovement(const Slot::Ptr& pSlot, int from, int step, int hitTime, int padType)
{
	Player player(pSlot);
	player.movePedal(1000, 0); // The slot keeps the state of the previous movement
	bool bHit = false;
	for (int i=0; i<5; ++i)
	{
		const int time = 2000+20*i;
		if (!bHit && hitTime<=time)
		{
			player.hit(hitTime, padType);
			bHit = true;
		}
		player.movePedal(time, from+step*i);
	}
	player.hitHiHat(2300);
	return player.takeNotes().back();
}

TEST(hihat, "a hit does not change the speed of the pedal")
{
	const Slot::Ptr pSlot = createSpeedSlot();
	for (int padType : {Pad::HIHAT, Pad::SNARE})
	{
		for (int hitTime=2021; hitTime<=2060; ++hitTime)
		{
			CHECK_EQUAL(playMovement(pSlot, 12, 4, hitTime, padType), CLOSED);	// 200 unit/s
			CHECK_EQUAL(playMovement(pSlot, 12, 8, hitTime, padType), OPEN);	// 400 unit/s
		}
	}
}

TEST(hihat, "a hit does not change the speed of the pedal when it closes")
{
	const Slot::Ptr pSlot = createSpeedSlot();
	for (int hitTime : {2041, 2050, 2055, 2059, 2060})
	{
		for (int step : {-4, -8})
		{
			Player player(pSlot);
			player.movePedal(1000, 12);
			player.movePedal(1010, 60); // Open
			player.movePedal(2000, 60);
			player.movePedal(2020, 60+step);
			player.movePedal(2040, 60+2*step);
			player.hit(hitTime, Pad::SNARE);
			player.movePedal(2060, 60+3*step);
			player.hitHiHat(2300);
			CHECK_EQUAL(player.takeNotes().back(), step==-4?OPEN:CLOSED);
		}
	}
}

TEST(hihat, "a hit does not change the acceleration of the pedal")
{
	const Slot::Ptr pSlot = createHiHatSlot();
	Pedal& rPedal = getPedal(pSlot);
	rPedal.isBlueDetectionByAcceleration->set(true);
	rPedal.openAcceleration->set(20000);
	rPedal.closeAcceleration->set(-20000);
	for (int hitTime=2021; hitTime<=2060; ++hitTime)
	{
		CHECK_EQUAL(playMovement(pSlot, 12, 4, hitTime, Pad::SNARE), CLOSED);
	}
}

TEST(hihat, "a hit in the same millisecond does not hide the position of the pedal")
{
	const Slot::Ptr pSlot = createHiHatSlot();
	getPedal(pSlot).isBlueDetectionByPosition->set(true);
	Player player(pSlot);
	player.movePedal(1000, 0);
	player.hit(1200, Pad::SNARE);
	player.movePedal(1200, 90);
	player.hitHiHat(1300);
	CHECK_EQUAL(player.takeNotes().back(), OPEN);
}

TEST(hihat, "the last position of a millisecond is the one of the pedal")
{
	const Slot::Ptr pSlot = createHiHatSlot();
	getPedal(pSlot).isBlueDetectionByPosition->set(true);
	Player player(pSlot);
	player.movePedal(1000, 127);
	player.queue(0xB9, 4, 40);
	player.queue(0xB9, 4, 90);
	player.movePedal(1200, 0);
	player.hitHiHat(1300);
	CHECK_EQUAL(player.takeNotes().back(), CLOSED);
}

/// @return Notes of a hit when the pedal is open, then when it is closed
static std::vector<int> closeDuringStop(const Slot::Ptr& pSlot, int step, bool bStopped)
{
	const int INTERVAL = 4;
	const int DURATION = 1000;
	Player player(pSlot);
	int time = 1000;
	player.movePedal(time, 0);
	for (int position=step; position<127+step; position+=step) {player.movePedal(time+=INTERVAL, std::min(127, position));}
	player.wait(time += 300);
	player.hitHiHat(time);
	player.wait(time += 100);

	int age = DURATION;
	for (int position=127-step; position>-step; position-=step)
	{
		const int value = 127-std::max(0, position);
		time += INTERVAL;
		age -= INTERVAL;
		if (bStopped) {player.queue(0xB9, 4, value, age);} else {player.send(time, 0xB9, 4, value);}
	}
	time += age;
	if (bStopped) {player.wakeUp(time);} else {player.wait(time);}
	player.wait(time += 500);
	player.hitHiHat(time);
	return player.takeNotes();
}

TEST(hihat, "a pedal which closes while the window is busy is closed")
{
	for (int step : {4, 8, 16, 32, 64})
	{
		const Slot::Ptr pPosition = createHiHatSlot();
		getPedal(pPosition).isBlueDetectionByPosition->set(true);
		for (const Slot::Ptr& pSlot : {pPosition, createSpeedSlot()})
		{
			for (bool bStopped : {false, true})
			{
				CHECK_EQUAL(closeDuringStop(pSlot, step, bStopped), (std::vector<int>{OPEN, CLOSED}));
			}
		}
	}
}

/// @param positions Of the pedal when it closes, one every 8 ms after a pause
static int playClosing(const Slot::Ptr& pSlot, const std::vector<int>& opening, const std::vector<int>& positions, int hitAfter)
{
	Player player(pSlot);
	int time = 1000;
	player.movePedal(time, 0);
	time += 500;
	for (int position : opening) {player.movePedal(time+=8, position);}
	time += 350;
	for (int position : positions) {player.movePedal(time+=8, position);}
	player.hitHiHat(time+hitAfter);
	return player.takeNotes().back();
}

TEST(hihat, "the pedal begins to close just before the hit")
{
	const Slot::Ptr pSlot = createSpeedSlot();
	getPedal(pSlot).openSpeed->set(195);
	getPedal(pSlot).closeSpeed->set(-200);
	const std::vector<int> opening = {1, 5, 15, 30, 50, 70, 88, 98};

	// Measured on a real pedal: only one or two messages before the hit
	CHECK_EQUAL(playClosing(pSlot, opening, {92}, 5), CLOSED);
	CHECK_EQUAL(playClosing(pSlot, opening, {57}, 5), CLOSED);
	CHECK_EQUAL(playClosing(pSlot, opening, {90, 60}, 3), CLOSED);

	// A pedal held open goes down a little, slowly or not
	CHECK_EQUAL(playClosing(pSlot, opening, {97}, 5), OPEN);
	CHECK_EQUAL(playClosing(pSlot, opening, {94}, 5), OPEN);
	CHECK_EQUAL(playClosing(pSlot, opening, {97, 96}, 300), OPEN);

	// Some modules send a big step, then nothing: the pedal has stopped, it is still open
	CHECK_EQUAL(playClosing(pSlot, opening, {46}, 80), OPEN);
	CHECK_EQUAL(playClosing(pSlot, opening, {46, 60}, 5), OPEN);

	getPedal(pSlot).isBlueDetectionByPosition->set(true);
	CHECK_EQUAL(playClosing(pSlot, opening, {92}, 5), CLOSED);
	CHECK_EQUAL(playClosing(pSlot, opening, {97}, 5), OPEN);
	getPedal(pSlot).isBlueDetectionByPosition->set(false);

	// Pedal with few positions: one step is nothing
	CHECK_EQUAL(playClosing(pSlot, {8, 24, 48, 72, 96}, {88}, 5), OPEN);
	CHECK_EQUAL(playClosing(pSlot, {8, 24, 48, 72, 96}, {64}, 5), CLOSED);
}
