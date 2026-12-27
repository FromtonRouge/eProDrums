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
#include "Settings.h"
#include "SlotItemModel.h"
#include "SlotTemplate.h"

#include <QtGui/QUndoStack>

#include <memory>
#include <sstream>

typedef std::vector<int> Notes;

static std::string toXml(const Slot::Ptr& pSlot)
{
	std::ostringstream oss;
	{
		boost::archive::xml_oarchive oa(oss);
		const Slot slot(*pSlot);
		oa << BOOST_SERIALIZATION_NVP(slot);
	}
	return oss.str();
}

struct SlotBench
{
	SlotBench(): model(&settings, &slotList)
	{
		model.setUndoStack(&undoStack);
	}

	std::vector<std::string> getNames() const
	{
		std::vector<std::string> names;
		for (const Slot::Ptr& pSlot : slotList)
		{
			names.push_back(pSlot->getName().toStdString());
		}
		return names;
	}

	Settings		settings;
	Slot::List		slotList;
	QUndoStack		undoStack;
	SlotItemModel	model;
};

static Slot::Ptr createSlotFromTemplate(SlotTemplate::Type type)
{
	SlotBench bench;
	bench.model.addSlot(type);
	return bench.slotList.front();
}

TEST(slots, "add, templates, undo")
{
	SlotBench bench;
	bench.model.addSlot();
	bench.model.addSlot(SlotTemplate::ROCK_BAND);
	bench.model.addSlot(SlotTemplate::YARG_ELITE);
	const QModelIndex& index = bench.model.addSlot(SlotTemplate::YARG_ELITE);
	CHECK_EQUAL(index.row(), 3);
	CHECK_EQUAL(bench.getNames(), std::vector<std::string>{"default", "Rock Band", "YARG Elite", "YARG Elite_1"});
	for (const Slot::Ptr& pSlot : bench.slotList)
	{
		CHECK_EQUAL(int(pSlot->getPads().size()), int(Pad::TYPE_COUNT));
	}

	bench.undoStack.undo();
	CHECK_EQUAL(int(bench.slotList.size()), 3);
	const std::string elite = toXml(bench.slotList[2]);
	bench.undoStack.undo();
	bench.undoStack.redo();
	CHECK(toXml(bench.slotList[2])==elite);
}

TEST(slots, "copy and paste")
{
	SlotBench bench;
	bench.model.addSlot(SlotTemplate::ROCK_BAND);
	const std::string original = toXml(bench.slotList[0]);
	const std::unique_ptr<QMimeData> pData(bench.model.mimeData({bench.model.index(0, 0)}));
	CHECK(bench.model.pasteSlot(pData.get(), 1).isValid());
	CHECK_EQUAL(bench.getNames(), std::vector<std::string>{"Rock Band", "Rock Band_1"});

	// Nothing is shared
	getPedal(bench.slotList[1]).controlPosThreshold->set(12);
	bench.slotList[1]->getPads()[Pad::SNARE]->isFlamActivated->set(false);
	bench.slotList[1]->getPads()[Pad::LEFT_CHAMELEON_CRASH]->chameleonTriggers[Pad::RIDE]->set(false);
	CHECK(toXml(bench.slotList[0])==original);

	QMimeData damaged;
	damaged.setData(bench.model.mimeTypes().front(), "<damaged>");
	CHECK(!bench.model.pasteSlot(&damaged, 1).isValid());
	CHECK_EQUAL(int(bench.slotList.size()), 2);
}

/// Hi-hat hit closed, opened quickly, closed, then opened slowly
static Notes playHiHat(const Slot::Ptr& pSlot)
{
	Player player(pSlot);
	player.movePedal(1000, 0);
	player.hitHiHat(1100);
	for (int i=1; i<=10; ++i)
	{
		player.movePedal(1200+i*10, i*10);
	}
	player.hitHiHat(1400);
	for (int i=1; i<=10; ++i)
	{
		player.movePedal(1500+i*10, 100-i*10);
	}
	player.hitHiHat(1700);
	for (int i=1; i<=50; ++i)
	{
		player.movePedal(2000+i*20, i*2);
	}
	player.hitHiHat(3500);
	return player.takeNotes();
}

/// Snare flam, then two crashes
static Notes playFlamAndCrashes(const Slot::Ptr& pSlot)
{
	Player player(pSlot);
	player.hit(1000, Pad::SNARE, 40);
	player.hit(1030, Pad::SNARE, 110);
	player.hit(2000, Pad::RIGHT_CRASH);
	player.hit(2010, Pad::LEFT_CHAMELEON_CRASH);
	return player.takeNotes();
}

TEST(slots, "Rock Band template")
{
	const Slot::Ptr pSlot = createSlotFromTemplate(SlotTemplate::ROCK_BAND);

	// Opened slowly the hi-hat stays yellow
	CHECK_EQUAL(playHiHat(pSlot), Notes{Pad::NOTE_HIHAT, Pad::NOTE_RIDE, Pad::NOTE_HIHAT, Pad::NOTE_HIHAT});
	CHECK_EQUAL(playFlamAndCrashes(pSlot), Notes{Pad::NOTE_SNARE, Pad::NOTE_TOM1, Pad::NOTE_RIGHT_CRASH, Pad::NOTE_HIHAT});
}

TEST(slots, "YARG Elite template")
{
	const Slot::Ptr pSlot = createSlotFromTemplate(SlotTemplate::YARG_ELITE);

	// The real state of the hi-hat, and every pad keeps its note
	CHECK_EQUAL(playHiHat(pSlot), Notes{Pad::NOTE_HIHAT, Pad::NOTE_OPEN_HIHAT, Pad::NOTE_HIHAT, Pad::NOTE_OPEN_HIHAT});
	CHECK_EQUAL(playFlamAndCrashes(pSlot), Notes{Pad::NOTE_SNARE, Pad::NOTE_SNARE, Pad::NOTE_RIGHT_CRASH, Pad::NOTE_LEFT_CHAMELEON_CRASH});
}
