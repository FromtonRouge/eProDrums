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
#include "SessionReplay.h"
#include "DrumKitMidiMap.h"
#include "MidiEngine.h"

#include <algorithm>
#include <set>

SessionReplay SessionReplay::create(const MidiSession::List& messages, DrumKitMidiMap& rKit, const Slot& slot, const Settings& settings)
{
	SessionReplay replay;
	replay.timing.setMetronomeOffset(settings.metronomeDelay);
	replay.timing.setSongOffset(settings.songOffset);
	const Slot::Ptr pSlot(new Slot(slot)); // The state of the pedal is in the slot
	MidiEngine engine; // Never started: nothing is sent
	pSlot->onDrumKitLoaded(&rKit, "");
	engine.onDrumKitLoaded(&rKit, "");
	engine.onSlotChanged(pSlot);
	engine.onInputBufferChanged(settings.buffer);
	const auto onMessage = [&replay, &rKit](const MidiMessage& message)
	{
		if (message.isControllerMsg() && message.getOriginalNote()==rKit.getHiHatControlCC())
		{
			replay.pedal.push_back(QPoint(int(message.getTimestamp()), 127-message.getValue()));
		}
		else if (message.isNoteOnMsg() && message.getValue()>0)
		{
			replay.hits.push_back(Hit{int(message.getTimestamp()), message.getOriginalNote(), message.getValue(), message.inputPadType, message.padType,
					message.getIgnoreReason(), message.hiHatState, message.hiHatReason, -1});
			if (!message.isIgnored())
			{
				replay.timing.addHit(int(message.getTimestamp()), message.inputPadType);
			}
		}
	};
	QObject::connect(&engine, &MidiEngine::signalMidiOut, &engine, onMessage);
	QObject::connect(&engine, &MidiEngine::signalHitIgnored, &engine, onMessage);
	QObject::connect(&engine, &MidiEngine::signalBeat, &engine, [&replay](int time, int type, int source) {replay.timing.addBeat(time, type, source);});
	QObject::connect(&engine, &MidiEngine::signalSong, &engine, [&replay]() {replay.timing.onSong();});
	engine.replay(messages);

	// The engine forgets the notes which are not in the drum kit
	std::set<int> notes;
	for (const Trigger& trigger : rKit.getTriggers())
	{
		for (size_t i=0; i<trigger.inputNotes.size(); ++i)
		{
			notes.insert(trigger.inputNotes.at(i).midiNote);
		}
	}
	for (const MidiSession::Message& message : messages)
	{
		if ((message.status & 0xF0)==0x90 && message.data2>0 && notes.count(message.data1)==0)
		{
			replay.hits.push_back(Hit{message.time, message.data1, message.data2, Pad::UNKNOWN, Pad::UNKNOWN, MidiMessage::IGNORED, -1, -1, -1});
		}
	}

	std::stable_sort(replay.hits.begin(), replay.hits.end(), [](const Hit& a, const Hit& b) {return a.time<b.time;});
	std::stable_sort(replay.pedal.begin(), replay.pedal.end(), [](const QPoint& a, const QPoint& b) {return a.x()<b.x();});
	size_t next = 0;
	int position = -1;
	for (Hit& rHit : replay.hits)
	{
		for (; next<replay.pedal.size() && replay.pedal[next].x()<=rHit.time; ++next)
		{
			position = replay.pedal[next].y();
		}
		rHit.pedal = position;
	}
	return replay;
}

bool SessionReplay::isSame(const Hit& a, const Hit& b)
{
	const bool bIgnored = a.ignoreReason!=MidiMessage::NOT_IGNORED;
	return bIgnored==(b.ignoreReason!=MidiMessage::NOT_IGNORED) && (bIgnored || a.sentPadType==b.sentPadType);
}
