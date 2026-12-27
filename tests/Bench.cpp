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

#include <algorithm>

DrumKitMidiMap createKit()
{
	DrumKitMidiMap kit;
	Trigger::List triggers = kit.getTriggers();
	for (Trigger& rTrigger : triggers)
	{
		rTrigger.inputNotes.insert(DrumNote(inputNote(rTrigger.padType), DrumNote::NONE));
		if (rTrigger.padType==Pad::HIHAT)
		{
			rTrigger.inputNotes.insert(DrumNote(NOTE_HIHAT_BOW, DrumNote::BOW));
			rTrigger.inputNotes.insert(DrumNote(NOTE_HIHAT_EDGE, DrumNote::EDGE));
		}
	}
	kit.setTriggers(triggers);
	return kit;
}

Slot::Ptr createSlot()
{
	const Slot::Ptr pSlot(new Slot());
	for (int type=0; type<Pad::TYPE_COUNT; ++type)
	{
		const Pad::Ptr pPad(type==Pad::HIHAT_PEDAL?new HiHatPedalElement():new Pad(Pad::Type(type)));
		pSlot->getPads().push_back(pPad);
	}
	return pSlot;
}

HiHatPedalElement& getPedal(const Slot::Ptr& pSlot)
{
	return *boost::dynamic_pointer_cast<HiHatPedalElement>(pSlot->getPads()[Pad::HIHAT_PEDAL]);
}

Player::Player(const Slot::Ptr& pSlot, int buffer, const DrumKitMidiMap& drumKit):
	kit(drumKit),
	_time(0)
{
	pSlot->onDrumKitLoaded(&kit, "");
	engine.onDrumKitLoaded(&kit, "");
	engine.start("in", "out", 0, 1);
	engine.onSlotChanged(pSlot);
	engine.onInputBufferChanged(buffer);
	FakePortMidi::input.clear();
	FakePortMidi::output.clear();
}

void Player::process(int time)
{
	_time = time;
	FakePortMidi::now = time;
	engine.processMidi(time);
}

void Player::send(int time, int status, int data1, int data2)
{
	queue(status, data1, data2);
	process(time);
}

void Player::wait(int untilTime)
{
	while (_time<untilTime)
	{
		process(_time+1);
	}
}

static std::vector<int> takeNoteOns(int FakePortMidi::Message::*pData)
{
	std::vector<int> result;
	for (const FakePortMidi::Message& message : FakePortMidi::output)
	{
		if ((message.status & 0xF0)==0x90)
		{
			result.push_back(message.*pData);
		}
	}
	FakePortMidi::output.clear();
	return result;
}

std::vector<int> Player::takeNotes()
{
	return takeNoteOns(&FakePortMidi::Message::data1);
}

std::vector<int> Player::takeVelocities()
{
	return takeNoteOns(&FakePortMidi::Message::data2);
}

int Player::takeNoteOffCount()
{
	const std::vector<FakePortMidi::Message>& output = FakePortMidi::output;
	const int count = static_cast<int>(std::count_if(output.begin(), output.end(), [](const FakePortMidi::Message& message) {return (message.status & 0xF0)==0x80;}));
	FakePortMidi::output.clear();
	return count;
}
