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
