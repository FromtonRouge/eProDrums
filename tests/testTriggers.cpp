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
#include "HitGraphWidget.h"
#include "HitHistory.h"
#include "HitHistoryItemModel.h"
#include "ScoreMatcher.h"
#include "TriggerConfig.h"
#include "TriggerItemModel.h"

#include <QtCore/QFile>
#include <QtCore/QTemporaryDir>
#include <QtGui/QMouseEvent>
#include <QtGui/QWheelEvent>
#include <QtWidgets/QApplication>

#include <qwt_interval.h>
#include <qwt_plot.h>
#include <qwt_scale_map.h>
#include <qwt_scale_div.h>

#include <random>

typedef std::vector<int> Velocities;

enum Note
{
	LEFT_BOW = 49,
	LEFT_EDGE = 55,
	RIGHT_BOW = 57,
	SNARE_HEAD = 38
};

/// Two crash cymbals playing the same pad, only the left one is filtered
static DrumKitMidiMap createCrashKit(int maskTime=20, int retrigWindow=200, int retrigLevel=40)
{
	Trigger left(QString::fromUtf8("Crash gauche \xC3\xA9 <1> & 2"), Pad::RIGHT_CRASH);
	left.inputNotes.insert(DrumNote(LEFT_BOW, DrumNote::BOW));
	left.inputNotes.insert(DrumNote(LEFT_EDGE, DrumNote::EDGE));
	left.maskTime = maskTime;
	left.retrigWindow = retrigWindow;
	left.retrigLevel = retrigLevel;

	Trigger right("Crash droite", Pad::RIGHT_CRASH);
	right.inputNotes.insert(DrumNote(RIGHT_BOW));

	Trigger snare("Snare", Pad::SNARE);
	snare.inputNotes.insert(DrumNote(SNARE_HEAD, DrumNote::HEAD));

	DrumKitMidiMap kit;
	kit.setTriggers({left, right, snare});
	return kit;
}

struct Hit
{
	int time;
	int note;
	int velocity;
};

static Velocities play(const DrumKitMidiMap& kit, const std::vector<Hit>& hits, int buffer=0)
{
	Player player(createSlot(), buffer, kit);
	for (const Hit& hit : hits)
	{
		player.hitNote(hit.time, hit.note, hit.velocity);
	}
	player.wait(hits.back().time+buffer+10);
	return player.takeVelocities();
}

TEST(triggers, "retrig: the micro hits after a strong hit are ignored")
{
	const DrumKitMidiMap kit = createCrashKit();
	CHECK_EQUAL(play(kit, {{1000, LEFT_BOW, 120}, {1060, LEFT_BOW, 15}}), Velocities{120});
	CHECK_EQUAL(play(kit, {{1000, LEFT_BOW, 120}, {1060, LEFT_EDGE, 15}}), Velocities{120});
	CHECK_EQUAL(play(kit, {{1000, LEFT_BOW, 120}, {1010, LEFT_BOW, 15}}, 25), Velocities{120});
	CHECK_EQUAL(play(kit, {{1000, LEFT_BOW, 120}, {1040, LEFT_BOW, 15}, {1080, LEFT_BOW, 12}, {1120, LEFT_BOW, 10}}), Velocities{120});

	// A soft hit does not remove the protection of the strong hit before it
	CHECK_EQUAL(play(kit, {{1000, LEFT_BOW, 120}, {1100, LEFT_BOW, 30}, {1121, LEFT_BOW, 18}}), Velocities{120, 30});
}

TEST(triggers, "retrig: the real hits are kept")
{
	const DrumKitMidiMap kit = createCrashKit();
	CHECK_EQUAL(play(kit, {{1000, LEFT_BOW, 120}, {1060, LEFT_BOW, 90}}), Velocities{120, 90});
	CHECK_EQUAL(play(kit, {{1000, LEFT_BOW, 120}, {1300, LEFT_BOW, 15}}), Velocities{120, 15});
	CHECK_EQUAL(play(kit, {{1000, LEFT_BOW, 120}, {1060, RIGHT_BOW, 15}}), Velocities{120, 15}); // Other cymbal of the same pad
	CHECK_EQUAL(play(createCrashKit(0, 200, 0), {{1000, LEFT_BOW, 120}, {1001, LEFT_BOW, 1}}), Velocities{120, 1});
	CHECK_EQUAL(play(createCrashKit(0, 0, 100), {{1000, LEFT_BOW, 120}, {1001, LEFT_BOW, 1}}), Velocities{120, 1});
}

TEST(triggers, "mask time")
{
	CHECK_EQUAL(play(createCrashKit(), {{1000, LEFT_BOW, 60}, {1019, LEFT_BOW, 127}, {1020, LEFT_BOW, 100}}), Velocities{60, 100});
}

TEST(triggers, "the hits played while the window is busy are not masked")
{
	Player player(createSlot(), 0, createCrashKit(60, 200, 40));
	std::vector<int> times;
	QObject::connect(&player.engine, &MidiEngine::signalMidiIn, [&times](const MidiMessage& message) {times.push_back(message.getTimestamp());});
	for (int i=0; i<8; ++i)
	{
		player.queue(0x99, LEFT_BOW, 100, 900-100*i);
	}
	player.wakeUp(2000);
	CHECK_EQUAL(player.takeVelocities(), Velocities(8, 100));
	CHECK_EQUAL(times.size(), size_t(8));
	for (int i=0; i<8; ++i)
	{
		CHECK(std::abs(times[i]-(1100+100*i))<=5); // The time of the computer goes on during the test
	}

	// Never before what is already played, nor after now
	player.queue(0x99, LEFT_BOW, 100, 5000);
	player.queue(0x99, LEFT_BOW, 100, -50);
	player.wakeUp(2500);
	CHECK_EQUAL(times.size(), size_t(10));
	CHECK(times[8]>=times[7]);
	CHECK_EQUAL(times[9], 2500);
}

TEST(triggers, "minimum velocity")
{
	DrumKitMidiMap kit = createCrashKit(60, 200, 40);
	Trigger::List triggers = kit.getTriggers();
	triggers[0].minimumVelocity = 25;
	kit.setTriggers(triggers);
	CHECK_EQUAL(play(kit, {{1000, LEFT_BOW, 24}, {2000, LEFT_BOW, 25}, {3000, RIGHT_BOW, 1}}), Velocities{25, 1});
	CHECK_EQUAL(play(kit, {{1000, LEFT_BOW, 5}, {1031, LEFT_BOW, 127}}), Velocities{127}); // Just before the real hit, which is not masked
	CHECK_EQUAL(play(kit, {{1000, LEFT_BOW, 120}, {1040, LEFT_BOW, 10}, {1062, LEFT_BOW, 100}}), Velocities{120, 100});
}

TEST(triggers, "no note stays on when a hit is ignored")
{
	const DrumKitMidiMap kit = createCrashKit();
	{
		Player player(createSlot(), 0, kit);
		player.hitNote(1000, LEFT_BOW, 120);
		player.release(1010, LEFT_BOW);
		player.hitNote(1060, LEFT_BOW, 15);
		player.release(1070, LEFT_BOW);
		CHECK_EQUAL(player.takeNoteOffCount(), 1);
	}
	{
		Player player(createSlot(), 0, kit);
		player.hitNote(1000, LEFT_BOW, 120);
		player.hitNote(1060, LEFT_BOW, 15);
		player.release(1100, LEFT_BOW);
		player.release(1110, LEFT_BOW);
		CHECK_EQUAL(player.takeNoteOffCount(), 1);
	}
}

TEST(triggers, "an ignored hit does not change a chameleon crash")
{
	DrumKitMidiMap kit = createCrashKit(0);
	Trigger::List triggers = kit.getTriggers();
	triggers[1].padType = Pad::LEFT_CHAMELEON_CRASH;
	kit.setTriggers(triggers);

	Player player(createSlot(), 0, kit);
	player.hitNote(1000, LEFT_BOW, 120);
	player.hitNote(1060, LEFT_BOW, 15);
	player.hitNote(1065, RIGHT_BOW, 100);
	CHECK_EQUAL(player.takeNotes(), std::vector<int>{Pad::NOTE_RIGHT_CRASH, Pad::NOTE_LEFT_CHAMELEON_CRASH});
}

TEST(triggers, "random hits: engine = preview in the settings = direct computation")
{
	std::mt19937 random(5);
	std::mt19937 randomMinimum(6);
	for (int round=0; round<200; ++round)
	{
		const int maskTime = random()%40;
		const int window = random()%400;
		const int level = random()%101;
		const int buffer = round%3?0:25;
		DrumKitMidiMap kit = createCrashKit(maskTime, window, level);
		Trigger::List triggers = kit.getTriggers();
		const int minimum = round%2 ? randomMinimum()%60 : 0;
		triggers[0].minimumVelocity = minimum;
		kit.setTriggers(triggers);
		Player player(createSlot(), buffer, kit);
		HitHistory history;
		QObject::connect(&player.engine, SIGNAL(signalMidiIn(const MidiMessage&)), &history, SLOT(onMidiIn(const MidiMessage&)));

		std::vector<Hit> kept;
		Velocities expected;
		int time = 1000;
		for (int i=0; i<150; ++i)
		{
			time += 1+random()%150;
			const int note = random()%4?LEFT_BOW:LEFT_EDGE;
			const int velocity = 1+random()%127;
			player.hitNote(time, note, velocity);

			float threshold = 0.f;
			for (const Hit& hit : kept)
			{
				if (time-hit.time<window)
				{
					threshold = std::max(threshold, hit.velocity*(level/100.f)*(1.f-float(time-hit.time)/window));
				}
			}
			if ((kept.empty() || time-kept.back().time>=maskTime) && velocity>=threshold && velocity>=minimum)
			{
				kept.push_back({time, note, velocity});
				expected.push_back(velocity);
			}
		}
		player.wait(time+buffer+10);
		CHECK_EQUAL(player.takeVelocities(), expected);

		TriggerItemModel triggerModel;
		triggerModel.setTriggers(kit.getTriggers());
		HitHistoryItemModel hitModel;
		hitModel.update(history.getHits(), triggerModel, -1);
		CHECK_EQUAL(hitModel.getStatistics()[0].second, 150);
		CHECK_EQUAL(hitModel.getStatistics()[0].first, 150-int(kept.size()));
	}
}

TEST(triggers, "wheel on the graph of the hits")
{
	HitHistory::List hits;
	for (int time=0; time<=30000; time+=500)
	{
		hits.push_back(HitHistory::Hit{time, 9, LEFT_BOW, 100});
	}
	TriggerItemModel triggerModel;
	triggerModel.setTriggers(createCrashKit().getTriggers());
	HitHistoryItemModel hitModel;
	hitModel.update(hits, triggerModel, -1);

	HitGraphWidget graph;
	graph.resize(700, 300);
	graph.show();
	graph.update(hitModel, triggerModel, 0);
	QApplication::processEvents();

	QwtPlot* pPlot = NULL; // The only one with a time axis
	for (QwtPlot* p : graph.findChildren<QwtPlot*>())
	{
		pPlot = p->axisScaleDiv(QwtPlot::xBottom).upperBound()>25000 ? p : pPlot;
	}
	CHECK(pPlot!=NULL);
	if (!pPlot)
	{
		return;
	}
	const auto getTimeAt = [&](double x) {return pPlot->canvasMap(QwtPlot::xBottom).invTransform(x);};
	for (double ratio : {0.1, 0.5, 0.9})
	{
		graph.showHit(15000);
		QApplication::processEvents();
		const QPointF position(std::floor(pPlot->canvas()->width()*ratio), 20);
		const double time = getTimeAt(position.x());
		for (int delta : {-120, -120, -120, -120, 120, 120, 120, 120, 120, -60})
		{
			const double width = pPlot->axisScaleDiv(QwtPlot::xBottom).interval().width();
			QWheelEvent event(position, pPlot->canvas()->mapToGlobal(position), QPoint(), QPoint(0, delta), Qt::NoButton, Qt::NoModifier, Qt::NoScrollPhase, false);
			QApplication::sendEvent(pPlot->canvas(), &event);
			QApplication::processEvents();
			CHECK(std::abs(getTimeAt(position.x())-time)<0.01);
			CHECK((pPlot->axisScaleDiv(QwtPlot::xBottom).interval().width()>width)==(delta<0));
			CHECK_EQUAL(pPlot->axisScaleDiv(QwtPlot::yLeft).upperBound(), 127.);
		}

		// Back to the initial zoom
		QMouseEvent event(QEvent::MouseButtonDblClick, position, pPlot->canvas()->mapToGlobal(position), Qt::LeftButton, Qt::LeftButton, Qt::NoModifier);
		QApplication::sendEvent(pPlot->canvas(), &event);
		QApplication::processEvents();
		CHECK(std::abs(getTimeAt(position.x())-time)<0.01);
		CHECK(std::abs(pPlot->axisScaleDiv(QwtPlot::xBottom).interval().width()-5000)<0.01);
	}
}

TEST(triggers, "file of the triggers")
{
	const QTemporaryDir dir;
	const QString path = dir.filePath(QString::fromUtf8("Batterie \xC3\xA9t\xC3\xA9.triggers"));
	TriggerConfig saved(7, createCrashKit().getTriggers());
	saved.triggers[1].minimumVelocity = 33;
	CHECK(saved.save(path).isEmpty());

	TriggerConfig loaded;
	CHECK(loaded.load(path).isEmpty());
	CHECK(loaded.toXml()==saved.toXml());
	CHECK_EQUAL(loaded.triggers[1].minimumVelocity, 33);
	CHECK_EQUAL(int(loaded.hiHatControlCC), 7);

	// A hi-hat without a pedal which sends its position
	TriggerConfig noControl(DrumKitMidiMap::NO_HIHAT_CONTROL, createCrashKit().getTriggers());
	const QString noControlPath = dir.filePath("no-control.triggers");
	CHECK(noControl.save(noControlPath).isEmpty());
	TriggerConfig loadedNoControl;
	CHECK(loadedNoControl.load(noControlPath).isEmpty());
	CHECK_EQUAL(int(loadedNoControl.hiHatControlCC), int(DrumKitMidiMap::NO_HIHAT_CONTROL));
	DrumKitMidiMap kit = createCrashKit();
	CHECK(kit.hasHiHatControl());
	loadedNoControl.applyTo(kit);
	CHECK(!kit.hasHiHatControl());

	// Nothing changes if the file can't be read
	CHECK(!loaded.load(dir.filePath("missing.triggers")).isEmpty());
	const QString damagedPath = dir.filePath("damaged.triggers");
	{
		QFile file(damagedPath);
		CHECK(file.open(QIODevice::WriteOnly));
		file.write(saved.toXml().left(900));
	}
	CHECK(!loaded.load(damagedPath).isEmpty());
	CHECK(loaded.toXml()==saved.toXml());

	CHECK(loaded.load(SAMPLES_DIR "/simulated-hits.triggers").isEmpty()); // Older version, without the minimum velocity
	CHECK(std::all_of(loaded.triggers.begin(), loaded.triggers.end(), [](const Trigger& trigger) {return trigger.minimumVelocity==0;}));
	CHECK(loaded.hasInputNotes());
	CHECK(std::all_of(loaded.triggers.begin(), loaded.triggers.end(), [](const Trigger& trigger) {return trigger.element==Trigger::getDefaultElement(trigger.name, trigger.padType);})); // Without the element
}

TEST(triggers, "element and zones: what the games do not know")
{
	CHECK_EQUAL(int(Trigger("China Cymbal", Pad::RIGHT_CRASH).element), int(Trigger::CHINA));
	CHECK_EQUAL(int(Trigger("My splash", Pad::LEFT_CRASH).element), int(Trigger::SPLASH));
	CHECK_EQUAL(int(Trigger("China Cymbal", Pad::RIDE).element), int(Trigger::RIDE)); // The exercises already count it as a ride
	CHECK_EQUAL(int(Trigger("Next", Pad::NEXT_SLOT).element), int(Trigger::OTHER));

	// The element follows the pad and the name until the user chooses it
	TriggerItemModel model;
	model.setTriggers({Trigger("New trigger")});
	const auto getElement = [&model]() {return int(model.getTriggers()[0].element);};
	model.setData(model.index(0, TriggerItemModel::COLUMN_PAD), int(Pad::RIGHT_CRASH));
	CHECK_EQUAL(getElement(), int(Trigger::CRASH));
	model.setData(model.index(0, TriggerItemModel::COLUMN_NAME), "China");
	CHECK_EQUAL(getElement(), int(Trigger::CHINA));
	model.setData(model.index(0, TriggerItemModel::COLUMN_ELEMENT), int(Trigger::SPLASH));
	model.setData(model.index(0, TriggerItemModel::COLUMN_PAD), int(Pad::RIDE));
	CHECK_EQUAL(getElement(), int(Trigger::SPLASH));

	// In the file
	Trigger snare("Snare");
	for (const DrumNote& note : {DrumNote(38, DrumNote::HEAD), DrumNote(40, DrumNote::RIMSHOT), DrumNote(37, DrumNote::CROSS_STICK)}) {snare.inputNotes.insert(note);}
	Trigger china("White cymbal", Pad::RIGHT_CRASH);
	china.element = Trigger::CHINA;
	china.inputNotes.insert(DrumNote(52));
	const QTemporaryDir dir;
	CHECK(TriggerConfig(4, {snare, china}).save(dir.filePath("kit.triggers")).isEmpty());
	TriggerConfig loaded;
	CHECK(loaded.load(dir.filePath("kit.triggers")).isEmpty());
	CHECK_EQUAL(int(loaded.triggers[1].element), int(Trigger::CHINA));
	CHECK_EQUAL(int(loaded.triggers[0].inputNotes.at(2).hitZone), int(DrumNote::CROSS_STICK));
	CHECK_EQUAL(DrumSound::getMissing(loaded.triggers), 1<<DrumSound::BELL | 1<<DrumSound::SPLASH);
	Trigger splash("Splash", Pad::LEFT_CRASH);
	splash.inputNotes.insert(DrumNote(52)); // The note of the China: it never comes from here
	Trigger bell("Bell", Pad::NEXT_SLOT);
	bell.element = Trigger::RIDE;
	bell.inputNotes.insert(DrumNote(53, DrumNote::BELL));
	CHECK_EQUAL(DrumSound::getMissing({snare, china, splash, bell}), 1<<DrumSound::BELL | 1<<DrumSound::SPLASH);

	// The hits have their sound, the game receives the same notes
	DrumKitMidiMap kit;
	kit.setTriggers(loaded.triggers);
	Player player(createSlot(), 0, kit);
	std::vector<int> sounds;
	QObject::connect(&player.engine, &MidiEngine::signalMidiOut, &player.engine, [&sounds](const MidiMessage& message)
	{
		ScoreMatcher::Hit hit;
		if (ScoreMatcher::read(message, hit)) {sounds.push_back(hit.sound);}
	});
	int time = 0;
	for (int note : {38, 40, 37, 52}) {player.hitNote(time += 1000, note);}
	CHECK_EQUAL(sounds, {DrumSound::NORMAL, DrumSound::RIMSHOT, DrumSound::CROSS_STICK, DrumSound::CHINA});
	CHECK_EQUAL(player.takeNotes(), {Pad::NOTE_SNARE, Pad::NOTE_SNARE, Pad::NOTE_SNARE, Pad::NOTE_RIGHT_CRASH});

	// A second snare is a snare for the exercises, even if it plays a tom in the games
	MidiMessage message(0, 0x90, 38, 100);
	message.inputPadType = message.padType = Pad::TOM3;
	message.element = Trigger::SNARE;
	ScoreMatcher::Hit read;
	CHECK(ScoreMatcher::read(message, read));
	CHECK_EQUAL(read.padType, int(Pad::SNARE));
}

TEST(triggers, "the first trigger having a note wins")
{
	Trigger::List triggers = createCrashKit().getTriggers();
	triggers[1].padType = Pad::RIDE;
	triggers[1].inputNotes.insert(DrumNote(LEFT_BOW));

	TriggerItemModel model;
	model.setTriggers(triggers);
	CHECK(model.getConflicts(0).empty());
	CHECK_EQUAL(int(model.getConflicts(1).size()), 1);

	DrumKitMidiMap kit;
	kit.setTriggers(triggers);
	Player player(createSlot(), 0, kit);
	player.hitNote(1000, LEFT_BOW);
	player.hitNote(2000, RIGHT_BOW);
	CHECK_EQUAL(player.takeNotes(), std::vector<int>{Pad::NOTE_RIGHT_CRASH, Pad::NOTE_RIDE});
}

TEST(triggers, "history of the hits")
{
	HitHistory history;
	const auto add = [&history](int time, int status, int note, int velocity) {history.onMidiIn(MidiMessage(time, status, note, velocity));};
	add(100, 0x99, 49, 120);
	add(150, 0x99, 49, 10);
	add(160, 0x89, 49, 0);
	add(170, 0xB9, 4, 64);
	add(5, 0x99, 38, 90); // The clock starts again
	CHECK_EQUAL(int(history.getHits().size()), 3);
	CHECK_EQUAL(int(history.getHits()[2].time), 5150);
	CHECK(history.isModified());

	const QTemporaryDir dir;
	const QString path = dir.filePath("hits.csv");
	CHECK(history.save(path).isEmpty());
	CHECK(!history.isModified());
	HitHistory loaded;
	CHECK(loaded.load(path).isEmpty());
	CHECK_EQUAL(int(loaded.getHits().size()), 3);

	const char* badFiles[] = {"hello\n", "time_ms,channel,note,velocity\n10,10,49\n", "time_ms,channel,note,velocity\n10,10,49,200\n", "time_ms,channel,note,velocity\n10,10,49,100\n5,10,49,100\n"};
	for (const char* content : badFiles)
	{
		{
			QFile file(path);
			CHECK(file.open(QIODevice::WriteOnly));
			file.write(content);
		}
		CHECK(!loaded.load(path).isEmpty());
		CHECK_EQUAL(int(loaded.getHits().size()), 3);
	}
}
