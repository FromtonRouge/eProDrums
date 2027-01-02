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

#pragma once

#include "DrumKitMidiMap.h"
#include "FakePortMidi.h"
#include "HiHatPedalElement.h"
#include "MidiEngine.h"
#include "Slot.h"

#include <vector>

/**
 * A drum kit without defects: the pad N sends the note 100+N. The hi-hat also has a bow and an edge.
 */
enum BenchNote
{
	NOTE_FIRST_PAD = 100,
	NOTE_HIHAT_BOW = 120,
	NOTE_HIHAT_EDGE = 121
};

inline int inputNote(int padType) {return NOTE_FIRST_PAD+padType;}
DrumKitMidiMap createKit();

/**
 * @return slot where all the detections of the hi-hat are disabled
 */
Slot::Ptr createSlot();
HiHatPedalElement& getPedal(const Slot::Ptr& pSlot);

/**
 * Plays the drum kit in the engine, the time is simulated.
 */
class Player
{
public:
	explicit Player(const Slot::Ptr& pSlot, int buffer=0, const DrumKitMidiMap& drumKit=createKit());

	void hit(int time, int padType, int velocity=100) {send(time, 0x99, inputNote(padType), velocity);}
	void hitNote(int time, int note, int velocity=100) {send(time, 0x99, note, velocity);}
	void release(int time, int note) {send(time, 0x89, note, 0);}

	/**
	 * @param position 0 = closed, 127 = open
	 */
	void movePedal(int time, int position) {send(time, 0xB9, 4, 127-position);}
	void hitHiHat(int time, int velocity=100, int note=NOTE_HIHAT_EDGE) {hitNote(time, note, velocity);}
	void send(int time, int status, int data1, int data2);

	/**
	 * Processed with the other messages of the same millisecond, at the next wait() or send().
	 * @param age Time since the message has arrived, in ms: more than 0 if the engine was late
	 */
	void queue(int status, int data1, int data2, int age=0) {FakePortMidi::input.push_back(FakePortMidi::Message{age, status, data1, data2});}

	/// The engine was not called since the last time: everything in the queue is read at this time
	void wakeUp(int time) {process(time);}

	/**
	 * Without any message, the engine is called every millisecond.
	 */
	void wait(int untilTime);

	/**
	 * @return notes sent to the game since the last call
	 */
	std::vector<int> takeNotes();
	std::vector<int> takeVelocities();
	int takeNoteOffCount();

	MidiEngine		engine;
	DrumKitMidiMap	kit;

private:
	void process(int time);

private:
	int _time;
};
