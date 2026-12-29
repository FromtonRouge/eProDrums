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
#include "HitHistory.h"
#include "MidiSession.h"

#include <QtCore/QFile>
#include <QtCore/QTemporaryDir>

#include <random>

typedef std::vector<std::vector<int>> Events;

/// Everything displayed or sent by the engine
static void listen(MidiEngine& rEngine, Events& rEvents, bool bLive)
{
	const auto getTime = [bLive](const MidiMessage& message) {return bLive?FakePortMidi::now:int(message.getSentTimestamp());};
	QObject::connect(&rEngine, &MidiEngine::signalMidiOut, [&rEvents, getTime](const MidiMessage& m)
	{
		rEvents.push_back({0, getTime(m), m.getStatus(), m.getOriginalNote(), m.getOutputNote(), m.getValue(), m.hiHatState, m.hiHatReason, int(m.hiHatSpeed)});
	});
	QObject::connect(&rEngine, &MidiEngine::signalHitIgnored, [&rEvents, getTime](const MidiMessage& m)
	{
		rEvents.push_back({1, getTime(m), m.getOriginalNote(), m.getValue(), m.padType, m.getIgnoreReason()});
	});
	QObject::connect(&rEngine, &MidiEngine::signalFootCancelStarted, [&rEvents](int time, int maskTime, int velocity) {rEvents.push_back({2, time, maskTime, velocity});});
	QObject::connect(&rEngine, &MidiEngine::signalHiHatState, [&rEvents](int state) {rEvents.push_back({3, state});});
	QObject::connect(&rEngine, &MidiEngine::signalHiHatStartMoving, [&rEvents](int state, int position, int time) {rEvents.push_back({4, state, position, time});});
}

class RandomSession
{
public:
	explicit RandomSession(unsigned int seed): _random(seed) {}

	int get(int low, int high) {return low+int(_random()%(high-low+1));}
	bool isTrue(int percent) {return get(1, 100)<=percent;}

	Slot::Ptr createRandomSlot()
	{
		const Slot::Ptr pSlot = createSlot();
		HiHatPedalElement& p = getPedal(pSlot);
		p.typeOpen->set(Pad::OPEN_HIHAT);
		p.isBlueDetectionByAccent->set(isTrue(50));
		p.isBlueDetectionByPosition->set(isTrue(75));
		p.isBlueDetectionBySpeed->set(isTrue(50));
		p.isBlueDetectionByAcceleration->set(isTrue(50));
		p.isHalfOpenModeEnabled->set(isTrue(40));
		p.isBowAlwaysYellow->set(isTrue(30));
		p.isOpenAboveHalfOpen->set(isTrue(40));
		p.isFootCancel->set(isTrue(50));
		p.isFootCancelAfterPedalHit->set(isTrue(50));
		p.isCancelHitWhileOpen->set(isTrue(30));
		p.footCancelClosingSpeed->set(get(-800, -50));
		p.footCancelMaskTime->set(get(10, 200));
		p.footCancelVelocity->set(get(20, 100));
		p.footCancelAfterPedalHitMaskTime->set(get(10, 200));
		p.footCancelAfterPedalHitVelocity->set(get(20, 100));
		p.cancelOpenHitThreshold->set(get(30, 127));
		p.cancelOpenHitVelocity->set(get(20, 80));
		p.controlPosThreshold->set(get(20, 110));
		p.controlPosDelayTime->set(isTrue(50)?0:get(0, 150));
		p.openSpeed->set(get(50, 800));
		p.closeSpeed->set(get(-800, -50));
		p.openAcceleration->set(get(0, 20000));
		p.closeAcceleration->set(get(-20000, 0));
		p.securityPosition->set(get(0, 40));
		p.halfOpenMaximumPosition->set(get(30, 100));
		p.halfOpenActivationTime->set(get(0, 120));
		for (const Pad::Ptr& pPad : pSlot->getPads())
		{
			pPad->ghostVelocityLimit->set(isTrue(50)?0:get(0, 40));
			pPad->isFlamActivated->set(isTrue(50));
			pPad->typeFlam->set(Pad::TOM1);
		}
		return pSlot;
	}

	DrumKitMidiMap createRandomKit()
	{
		DrumKitMidiMap kit = createKit();
		Trigger::List triggers = kit.getTriggers();
		for (Trigger& rTrigger : triggers)
		{
			rTrigger.maskTime = isTrue(50)?0:get(0, 50);
			rTrigger.retrigLevel = isTrue(50)?0:get(0, 90);
		}
		kit.setTriggers(triggers);
		return kit;
	}

	void play(Player& rPlayer, int startTime, int endTime)
	{
		int position = 0;
		int target = 0;
		for (int time=startTime; time<endTime; ++time)
		{
			if (get(1, 400)==1)
			{
				target = get(0, 127);
			}
			if (position!=target && isTrue(25))
			{
				const int delta = get(1, 15);
				position = position<target?std::min(target, position+delta):std::max(target, position-delta);
				rPlayer.queue(0xB9, 4, 127-position);
			}
			if (get(1, 60)==1)
			{
				const int note = inputNote(get(0, Pad::BASS_DRUM));
				rPlayer.queue(0x99, note, get(1, 127));
				if (isTrue(50))
				{
					rPlayer.queue(0x89, note, 0);
				}
			}
			if (get(1, 90)==1)
			{
				const int note = isTrue(50)?NOTE_HIHAT_BOW:NOTE_HIHAT_EDGE;
				rPlayer.queue(0x99, note, get(0, 127));
				rPlayer.queue(0x99, note, 0); // Same as a note off
			}
			if (get(1, 500)==1)
			{
				rPlayer.queue(0xE9, 3, 4); // Not used by eProDrums
			}
			rPlayer.wait(time);
		}
		rPlayer.wait(endTime+100);
	}

private:
	std::mt19937 _random;
};

TEST(replay, "a replayed session gives exactly the live result")
{
	const QTemporaryDir dir;
	const QString path = dir.filePath("session.csv");
	size_t ignoredCount = 0;
	for (int i=0; i<40; ++i)
	{
		RandomSession random(1000+i);
		const Slot::Ptr pSlot = random.createRandomSlot();
		const int buffer = i%3?random.get(0, 60):0;
		Player player(pSlot, buffer, random.createRandomKit());

		MidiSession session;
		QObject::connect(&player.engine, &MidiEngine::signalMidiIn, &session, &MidiSession::onMidiIn);
		Events live;
		listen(player.engine, live, true);
		random.play(player, 1000, 16000);
		player.engine.stop();

		MidiSession loaded;
		CHECK(session.save(path).isEmpty());
		CHECK(loaded.load(path).isEmpty());
		CHECK_EQUAL(loaded.getMessages().size(), session.getMessages().size());

		MidiEngine engine;
		engine.onDrumKitLoaded(&player.kit, "");
		engine.onSlotChanged(pSlot);
		engine.onInputBufferChanged(buffer);
		Events replayed;
		listen(engine, replayed, false);
		bool bMidiIn = false;
		QObject::connect(&engine, &MidiEngine::signalMidiIn, [&bMidiIn]() {bMidiIn = true;});
		FakePortMidi::output.clear();
		for (int replay=0; replay<2; ++replay) // The first replay must not change the second one
		{
			replayed.clear();
			engine.replay(loaded.getMessages());
			CHECK(!live.empty());
			CHECK(replayed==live);
		}
		CHECK(!bMidiIn);
		CHECK(FakePortMidi::output.empty()); // Nothing is sent to the game
		ignoredCount += std::count_if(live.begin(), live.end(), [](const std::vector<int>& event) {return event[0]==1;});
	}
	CHECK(ignoredCount>500);
}

TEST(replay, "files of sessions")
{
	MidiSession session;
	CHECK(session.load(SAMPLES_DIR "/simulated-hits.csv").isEmpty()); // Recording of the hits only
	CHECK_EQUAL(int(session.getHitCount()), 182);

	HitHistory history;
	history.setHits(session);
	CHECK_EQUAL(int(history.getHits().size()), 182);
	CHECK(!history.isModified());

	const QTemporaryDir dir;
	const QString path = dir.filePath("bad.csv");
	const char* badFiles[] = {"a,b\n1,2\n", "time_ms,status,data1,data2\n", "time_ms,status,data1,data2\n1,153,38,200\n", "time_ms,status,data1,data2\n10,153,38,20\n9,153,38,20\n"};
	for (const char* content : badFiles)
	{
		{
			QFile file(path);
			CHECK(file.open(QIODevice::WriteOnly));
			file.write(content);
		}
		CHECK(!session.load(path).isEmpty());
		CHECK_EQUAL(int(session.getHitCount()), 182);
	}
	CHECK(!session.load(dir.filePath("missing.csv")).isEmpty());
	CHECK(!session.getDate(0).isValid()); // Not an automatic recording

	// An automatic recording has the date of the first message of the drum kit in its name
	const QString recording = dir.filePath("auto-20261229-214222.csv");
	{
		QFile file(recording);
		CHECK(file.open(QIODevice::WriteOnly));
		file.write("time_ms,status,data1,data2\n90000,249,0,0,A Song\n120000,153,38,100\n125000,153,38,100\n");
	}
	CHECK(session.load(recording).isEmpty());
	CHECK(session.getDate(120000)==QDateTime(QDate(2026, 12, 29), QTime(21, 42, 22)) && session.getDate(0)==QDateTime(QDate(2026, 12, 29), QTime(21, 40, 22)));

	// The date of a session which is played is the one of the computer
	Player player(createSlot());
	MidiSession live;
	QObject::connect(&player.engine, &MidiEngine::signalMidiIn, &live, &MidiSession::onMidiIn);
	CHECK(!live.getDate(0).isValid());
	const QDateTime before = QDateTime::currentDateTime();
	player.hit(5000, Pad::SNARE);
	player.hit(8000, Pad::SNARE);
	player.engine.stop();
	CHECK(live.getDate(5000)>=before && live.getDate(5000)<=QDateTime::currentDateTime() && live.getDate(5000).msecsTo(live.getDate(8000))==3000);
}

TEST(replay, "a session is kept until the first message after a start")
{
	MidiSession session;
	const MidiMessage message(5, 0x99, 38, 100);
	session.onMidiIn(message);
	session.onStarted();
	CHECK_EQUAL(int(session.getMessages().size()), 1);
	session.onMidiIn(message);
	session.onMidiIn(message);
	CHECK_EQUAL(int(session.getMessages().size()), 2);
	CHECK(session.isModified());
}
