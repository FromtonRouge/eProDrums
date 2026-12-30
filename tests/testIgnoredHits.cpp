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

/**
 * Plays a hit which is kept then a hit which must be ignored, without and with the input buffer.
 */
class IgnoredBench
{
public:
	explicit IgnoredBench(int buffer): _buffer(buffer), _sent(0)
	{
		const Slot::Ptr pSlot = createSlot();
		HiHatPedalElement& rPedal = getPedal(pSlot);
		rPedal.isCancelHitWhileOpen->set(true);
		rPedal.cancelOpenHitThreshold->set(80);
		rPedal.cancelOpenHitVelocity->set(50);
		rPedal.isFootCancelAfterPedalHit->set(true);
		rPedal.footCancelAfterPedalHitMaskTime->set(100);
		rPedal.footCancelAfterPedalHitVelocity->set(60);
		pSlot->getPads()[Pad::SNARE]->ghostVelocityLimit->set(20);

		DrumKitMidiMap kit = createKit();
		Trigger::List triggers = kit.getTriggers();
		for (Trigger& rTrigger : triggers)
		{
			if (rTrigger.padType==Pad::TOM1)
			{
				rTrigger.maskTime = 30;
			}
			else if (rTrigger.padType==Pad::TOM2)
			{
				rTrigger.retrigWindow = 200;
				rTrigger.retrigLevel = 60;
			}
			else if (rTrigger.padType==Pad::BASS_DRUM)
			{
				rTrigger.minimumVelocity = 30;
			}
		}
		kit.setTriggers(triggers);

		pPlayer.reset(new Player(pSlot, buffer, kit));
		QObject::connect(&pPlayer->engine, &MidiEngine::signalHitIgnored, [this](const MidiMessage& message)
		{
			_ignored.push_back({message.padType, message.getValue(), message.getIgnoreReason(), FakePortMidi::now});
		});
		QObject::connect(&pPlayer->engine, &MidiEngine::signalMidiOut, [this](const MidiMessage& message) {_sent += message.isNoteOnMsg()?1:0;});
	}

	/// The ignored hit is notified at the time it would have been sent
	void checkLast(int padType, int velocity, int reason, int time)
	{
		pPlayer->wait(time+_buffer+10);
		CHECK_EQUAL(_sent, 1);
		CHECK_EQUAL(_ignored, std::vector<std::vector<int>>{{padType, velocity, reason, time+_buffer}});
		_ignored.clear();
		_sent = 0;
	}

	std::unique_ptr<Player> pPlayer;

private:
	int _buffer;
	int _sent;
	std::vector<std::vector<int>> _ignored;
};

TEST(ignored, "every reason, without and with the buffer")
{
	for (int buffer : {0, 40})
	{
		IgnoredBench bench(buffer);
		Player& rPlayer = *bench.pPlayer;

		rPlayer.hit(1000, Pad::TOM1, 100);
		rPlayer.hit(1015, Pad::TOM1, 60);
		bench.checkLast(Pad::TOM1, 60, MidiMessage::IGNORED_BECAUSE_MASK_TIME, 1015);

		rPlayer.hit(2000, Pad::TOM2, 100);
		rPlayer.hit(2050, Pad::TOM2, 20);
		bench.checkLast(Pad::TOM2, 20, MidiMessage::IGNORED_BECAUSE_RETRIG, 2050);

		rPlayer.hit(2500, Pad::BASS_DRUM, 30);
		rPlayer.hit(2540, Pad::BASS_DRUM, 29);
		bench.checkLast(Pad::BASS_DRUM, 29, MidiMessage::IGNORED_BECAUSE_MINIMUM_VELOCITY, 2540);

		rPlayer.hit(3000, Pad::SNARE, 100);
		rPlayer.wait(3200);
		rPlayer.hit(3300, Pad::SNARE, 10);
		bench.checkLast(Pad::SNARE, 10, MidiMessage::IGNORED_BECAUSE_GHOST, 3300);

		rPlayer.movePedal(4000, 100);
		rPlayer.wait(4100);
		rPlayer.hit(4200, Pad::SNARE, 100);
		rPlayer.wait(4300);
		rPlayer.hitHiHat(4400, 30);
		bench.checkLast(Pad::HIHAT, 30, MidiMessage::IGNORED_BECAUSE_OPEN, 4400);

		rPlayer.movePedal(5000, 0);
		rPlayer.wait(5100);
		rPlayer.hit(5200, Pad::HIHAT_PEDAL, 90);
		rPlayer.hitHiHat(5230, 30);
		bench.checkLast(Pad::HIHAT, 30, MidiMessage::IGNORED_BECAUSE_PEDAL_HIT, 5230);
	}
}

TEST(ignored, "a stop and a start do not block the buffer")
{
	Player player(createSlot(), 40);
	player.hit(100000, Pad::TOM1);
	player.engine.stop();
	player.engine.start("in", "out", 0, 1);
	player.takeNotes();

	player.hit(100, Pad::TOM1); // The clock starts again at 0
	FakePortMidi::now = 100;
	for (int time=101; time<200; ++time)
	{
		player.engine.processMidi(time);
	}
	CHECK_EQUAL(player.takeNotes(), std::vector<int>{Pad::NOTE_TOM1});
}

TEST(ignored, "a stop and a start forget the foot splash cancel")
{
	const Slot::Ptr pSlot = createSlot();
	HiHatPedalElement& rPedal = getPedal(pSlot);
	rPedal.isFootCancel->set(true);
	rPedal.footCancelClosingSpeed->set(-50);
	rPedal.footCancelPos->set(127);
	rPedal.footCancelPosDiff->set(1);
	rPedal.footCancelMaskTime->set(200);
	rPedal.footCancelVelocity->set(100);

	Player player(pSlot);
	for (int i=0; i<10; ++i)
	{
		player.movePedal(90000+i*10, 100-i*10);
	}
	player.hitHiHat(90100, 30);
	CHECK_EQUAL(player.takeNotes(), std::vector<int>{});

	player.engine.stop();
	player.engine.start("in", "out", 0, 1);
	player.hitHiHat(500, 30);
	CHECK_EQUAL(player.takeNotes(), std::vector<int>{Pad::NOTE_HIHAT});
}
