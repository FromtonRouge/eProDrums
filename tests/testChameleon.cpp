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

static void disableChameleons(const Slot::Ptr& pSlot)
{
	for (const Pad::Ptr& pPad : pSlot->getPads())
	{
		pPad->isChameleon->set(false);
	}
}

static void setChameleon(const Slot::Ptr& pSlot, int padType, int target, const std::vector<int>& triggers, int window=35)
{
	Pad& rPad = *pSlot->getPads()[padType];
	rPad.isChameleon->set(true);
	rPad.typeChameleon->set(target);
	rPad.chameleonTimeWindow->set(window);
	for (auto& rTrigger : rPad.chameleonTriggers)
	{
		rTrigger.second->set(std::find(triggers.begin(), triggers.end(), rTrigger.first)!=triggers.end());
	}
}

TEST(chameleon, "default: the left chameleon crash becomes the hi-hat")
{
	Player player(createSlot());
	player.hit(1000, Pad::RIGHT_CRASH);
	player.hit(1010, Pad::LEFT_CHAMELEON_CRASH);
	player.hit(2000, Pad::LEFT_CHAMELEON_CRASH);
	player.hit(2010, Pad::RIGHT_CRASH); // Already sent: the other crash takes the note of the hi-hat
	CHECK_EQUAL(player.takeNotes(), Notes{Pad::NOTE_RIGHT_CRASH, Pad::NOTE_HIHAT, Pad::NOTE_LEFT_CHAMELEON_CRASH, Pad::NOTE_HIHAT});
}

TEST(chameleon, "default: the right chameleon crash becomes the left crash")
{
	Player player(createSlot());
	player.hit(1000, Pad::RIDE);
	player.hit(1010, Pad::RIGHT_CHAMELEON_CRASH);
	player.hit(2000, Pad::RIGHT_CHAMELEON_CRASH);
	CHECK_EQUAL(player.takeNotes(), Notes{Pad::NOTE_RIDE, Pad::NOTE_LEFT_CRASH, Pad::NOTE_RIGHT_CHAMELEON_CRASH});
}

TEST(chameleon, "disabled")
{
	const Slot::Ptr pSlot = createSlot();
	disableChameleons(pSlot);
	Player player(pSlot);
	player.hit(1000, Pad::RIGHT_CRASH);
	player.hit(1010, Pad::LEFT_CHAMELEON_CRASH);
	CHECK_EQUAL(player.takeNotes(), Notes{Pad::NOTE_RIGHT_CRASH, Pad::NOTE_LEFT_CHAMELEON_CRASH});
}

TEST(chameleon, "only with the chosen pads and in the time window")
{
	const Slot::Ptr pSlot = createSlot();
	disableChameleons(pSlot);
	setChameleon(pSlot, Pad::RIGHT_CRASH, Pad::TOM3, {Pad::SNARE}, 10);
	Player player(pSlot);
	player.hit(1000, Pad::SNARE);
	player.hit(1010, Pad::RIGHT_CRASH);
	player.hit(2000, Pad::SNARE);
	player.hit(2011, Pad::RIGHT_CRASH);
	player.hit(3000, Pad::RIDE);
	player.hit(3005, Pad::RIGHT_CRASH);
	CHECK_EQUAL(player.takeNotes(), Notes{Pad::NOTE_SNARE, Pad::NOTE_TOM3, Pad::NOTE_SNARE, Pad::NOTE_RIGHT_CRASH, Pad::NOTE_RIDE, Pad::NOTE_RIGHT_CRASH});
}

TEST(chameleon, "with the buffer the order of the hits does not matter")
{
	const Slot::Ptr pSlot = createSlot();
	disableChameleons(pSlot);
	setChameleon(pSlot, Pad::RIGHT_CRASH, Pad::HIHAT, {Pad::RIDE});
	Player player(pSlot, 30);
	player.hit(1000, Pad::RIGHT_CRASH);
	player.hit(1010, Pad::RIDE);
	player.wait(1100);
	player.hit(2000, Pad::RIDE);
	player.hit(2010, Pad::RIGHT_CRASH);
	player.wait(2100);
	CHECK_EQUAL(player.takeNotes(), Notes{Pad::NOTE_HIHAT, Pad::NOTE_RIDE, Pad::NOTE_RIDE, Pad::NOTE_HIHAT});
}

TEST(chameleon, "two chameleons: only the second one changes")
{
	const Slot::Ptr pSlot = createSlot();
	disableChameleons(pSlot);
	setChameleon(pSlot, Pad::LEFT_CHAMELEON_CRASH, Pad::HIHAT, {Pad::RIGHT_CRASH});
	setChameleon(pSlot, Pad::RIGHT_CRASH, Pad::RIDE, {Pad::LEFT_CHAMELEON_CRASH});
	Player player(pSlot);
	player.hit(1000, Pad::LEFT_CHAMELEON_CRASH);
	player.hit(1010, Pad::RIGHT_CRASH);
	player.hit(2000, Pad::RIGHT_CRASH);
	player.hit(2010, Pad::LEFT_CHAMELEON_CRASH);
	CHECK_EQUAL(player.takeNotes(), Notes{Pad::NOTE_LEFT_CHAMELEON_CRASH, Pad::NOTE_RIDE, Pad::NOTE_RIGHT_CRASH, Pad::NOTE_HIHAT});
}
