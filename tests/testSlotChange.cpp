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
#include "SlotTemplate.h"
#include "TriggerConfig.h"

#include <QtCore/QTemporaryDir>

typedef std::vector<int> Notes;

static const int NOTE_NEXT = 60;
static const int NOTE_PREVIOUS = 61;

static DrumKitMidiMap createKitWithSlotTriggers()
{
	DrumKitMidiMap kit = createKit();
	Trigger::List triggers = kit.getTriggers();
	Trigger next("Rim 1", Pad::NEXT_SLOT);
	next.inputNotes.insert(DrumNote(NOTE_NEXT));
	Trigger previous("Rim 2", Pad::PREVIOUS_SLOT);
	previous.inputNotes.insert(DrumNote(NOTE_PREVIOUS));
	triggers.push_back(next);
	triggers.push_back(previous);
	kit.setTriggers(triggers);
	return kit;
}

TEST(slotchange, "a trigger asks for another slot, nothing is sent to the game")
{
	for (int buffer : {0, 30})
	{
		Player player(createSlot(), buffer, createKitWithSlotTriggers());
		std::vector<int> requests;
		QObject::connect(&player.engine, &MidiEngine::signalSlotRequested, [&requests](int offset) {requests.push_back(offset);});

		player.hitNote(1000, NOTE_NEXT);
		player.release(1005, NOTE_NEXT);
		player.hitNote(1060, NOTE_NEXT, 20); // Double hit
		player.wait(1100);
		CHECK(FakePortMidi::output.empty());
		CHECK_EQUAL(requests, std::vector<int>{1});

		player.hitNote(1600, NOTE_PREVIOUS);
		player.hitNote(3000, NOTE_PREVIOUS);
		CHECK_EQUAL(requests, std::vector<int>{1, -1, -1});

		player.hit(4000, Pad::SNARE);
		player.wait(4100);
		CHECK_EQUAL(player.takeNotes(), Notes{Pad::NOTE_SNARE});
	}
}

TEST(slotchange, "a replayed session does not change the slot")
{
	Player player(createSlot(), 0, createKitWithSlotTriggers());
	player.engine.stop();
	int requests = 0;
	QObject::connect(&player.engine, &MidiEngine::signalSlotRequested, [&requests](int) {++requests;});
	player.engine.replay({{1000, 0x99, NOTE_NEXT, 100}, {2000, 0x99, inputNote(Pad::SNARE), 100}});
	CHECK_EQUAL(requests, 0);
}

TEST(slotchange, "the slot triggers are saved with the other ones")
{
	const TriggerConfig saved(4, createKitWithSlotTriggers().getTriggers());
	const QTemporaryDir dir;
	const QString path = dir.filePath("slots.triggers");
	CHECK(saved.save(path).isEmpty());
	TriggerConfig loaded;
	CHECK(loaded.load(path).isEmpty());
	CHECK(loaded.toXml()==saved.toXml());
	CHECK_EQUAL(int(loaded.triggers.back().padType), int(Pad::PREVIOUS_SLOT));
}

/// The pedal does not move after the change: the new slot must know its position
TEST(slotchange, "the new slot knows the position of a still pedal")
{
	const Slot::Ptr pRockBand = createSlot();
	SlotTemplate::apply(SlotTemplate::ROCK_BAND, *pRockBand);
	const Slot::Ptr pElite = createSlot();
	SlotTemplate::apply(SlotTemplate::YARG_ELITE, *pElite);

	for (int buffer : {0, 30})
	{
		Player player(pRockBand, buffer);
		pElite->onDrumKitLoaded(&player.kit, "");

		// Opened slowly: closed for Rock Band, open for YARG
		for (int i=0; i<=50; ++i)
		{
			player.movePedal(1000+i*20, i*2);
		}
		player.wait(2100);
		player.hitHiHat(2200);
		player.wait(2300);
		player.engine.onSlotChanged(pElite);
		player.wait(2400);
		player.hitHiHat(2500);
		player.wait(2600);
		CHECK_EQUAL(player.takeNotes(), Notes{Pad::NOTE_HIHAT, Pad::NOTE_OPEN_HIHAT});

		// Closed in the second slot, then back to the first one
		player.movePedal(3000, 0);
		player.wait(3100);
		player.engine.onSlotChanged(pRockBand);
		player.wait(3200);
		player.hitHiHat(3300);
		player.wait(3400);
		CHECK_EQUAL(player.takeNotes(), Notes{Pad::NOTE_HIHAT});
	}
}
