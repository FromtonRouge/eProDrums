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
#include "FakeAudioOutput.h"
#include "MidiMessage.h"
#include "MidiSession.h"
#include "Metronome.h"
#include "MinimumVelocityLearnDlg.h"
#include "MinimumVelocityLearner.h"

#include <QtCore/QCoreApplication>
#include <QtCore/QElapsedTimer>
#include <QtWidgets/QLabel>
#include <QtWidgets/QProgressBar>
#include <QtWidgets/QPushButton>

#include <string>
#include <vector>

typedef MinimumVelocityLearner::Result Result;

TEST(minimumvelocity, "between the false hits and the softest real one")
{
	MinimumVelocityLearner learner;
	CHECK(!learner.compute().bFound);
	for (int i=0; i<8; ++i)
	{
		const int time = 1000*(i+1);
		learner.addClick(time);
		learner.addClick(time+500);
		learner.addHit(time-40, 5+i); // Before the real one
		learner.addHit(time+20, 110);
		learner.addHit(time+530, 48+i);
	}
	CHECK_EQUAL(learner.getHitCount(), 8*2);
	Result result = learner.compute();
	CHECK(result.bFound);
	CHECK_EQUAL(result.softest, 48);
	CHECK_EQUAL(result.strongestFalse, 12);
	CHECK_EQUAL(result.falseCount, 8);
	CHECK_EQUAL(result.removedCount, 8);
	CHECK_EQUAL(result.minimumVelocity, 12*3/2+5); // Not halfway: the user can play softer

	learner.addFalseHit(20000, 40);
	result = learner.compute();
	CHECK_EQUAL(result.minimumVelocity, 44); // Halfway
	CHECK_EQUAL(result.removedCount, 9);

	// A false hit as strong as a real one: never remove a real one
	learner.addFalseHit(21000, 60);
	result = learner.compute();
	CHECK_EQUAL(result.minimumVelocity, 44);
	CHECK_EQUAL(result.removedCount, 9);
	CHECK_EQUAL(result.falseCount, 10);

	// Alone between two clicks: not played, but it can't be known without the clicks
	learner.addHit(30250, 7);
	CHECK_EQUAL(learner.getHitCount(), 16);
	learner.forgetClicks();
	CHECK_EQUAL(learner.getHitCount(), 17);
	CHECK_EQUAL(learner.compute().softest, 7);
}

TEST(minimumvelocity, "neighbours, and only strong false hits")
{
	for (int softest : {2, 3, 10, 127})
	{
		for (int strongest=1; strongest<=127; ++strongest)
		{
			MinimumVelocityLearner learner;
			learner.addHit(1000, softest);
			learner.addFalseHit(2000, strongest);
			const Result result = learner.compute();
			CHECK(result.minimumVelocity<=softest);
			CHECK_EQUAL(result.bFound, strongest<softest && result.minimumVelocity>strongest);
			CHECK_EQUAL(result.bFound, strongest<softest);
		}
	}
}

TEST(minimumvelocity, "the double hits which are already corrected do not count")
{
	Trigger trigger("Tom", Pad::TOM1);
	for (bool bCorrected : {false, true})
	{
		trigger.maskTime = bCorrected ? 20 : 0;
		trigger.minimumVelocity = 100; // The previous value is not used
		MinimumVelocityLearner learner(trigger);
		learner.addHit(1000, 125);
		learner.addHit(1010, 40);
		learner.addHit(2000, 30);
		const Result result = learner.compute();
		CHECK_EQUAL(result.hitCount, 2);
		CHECK_EQUAL(result.softest, 30);
		CHECK_EQUAL(result.falseCount, bCorrected ? 0 : 1);
		CHECK(!result.bFound);
	}
}

namespace
{
	const int KICK(36);
	const int SNARE(38);

	struct Bench
	{
		Bench(Metronome* pMetronome, Pad::Type padType=Pad::BASS_DRUM): time(1000)
		{
			Trigger kick("Kick <1>", padType);
			kick.inputNotes.insert(DrumNote(KICK));
			Trigger snare("Snare", Pad::SNARE);
			snare.inputNotes.insert(DrumNote(SNARE));
			pDialog.reset(new MinimumVelocityLearnDlg({snare, kick}, 1, Qt::red, pMetronome, nullptr));
			pDialog->show();
		}

		static void wait(int duration)
		{
			QElapsedTimer timer;
			timer.start();
			while (timer.elapsed()<duration)
			{
				QCoreApplication::processEvents(QEventLoop::AllEvents, 5);
			}
		}

		void hit(int delay, int note, int velocity) {pDialog->onMidiIn(MidiMessage(time+delay, 0x99, note, velocity));}
		void call(const char* szSlot) {QMetaObject::invokeMethod(pDialog.get(), szSlot);}
		QPushButton* getButton(const char* szName) const {return pDialog->findChild<QPushButton*>(szName);}
		std::string getText(const char* szName) const {return pDialog->findChild<QLabel*>(szName)->text().toStdString();}
		bool hasHint(const char* szText) const {return getText("labelHint").find(szText)!=std::string::npos;}

		void beat(bool bPlay, int softVelocity=50)
		{
			for (int type : {MidiSession::BEAT_STRONG, MidiSession::BEAT_WEAK})
			{
				pDialog->onBeat(time, type, MidiSession::SOURCE_METRONOME);
				if (bPlay)
				{
					hit(-30, KICK, 9);
					hit(15, KICK, type==MidiSession::BEAT_STRONG ? 115 : softVelocity);
					call("onSilence");
				}
				time += 500;
			}
		}

		std::unique_ptr<MinimumVelocityLearnDlg> pDialog;
		int time;
	};
}

TEST(minimumvelocity, "learning with the metronome")
{
	FakeAudioOutput::Installer installer;
	Metronome metronome;
	Rhythm rhythm = metronome.getRhythm();
	rhythm.bpm = 133;
	metronome.setRhythm(rhythm);
	{
		Bench bench(&metronome);
		MinimumVelocityLearnDlg& rDialog = *bench.pDialog;
		CHECK(bench.getText("labelText").find("Kick <1>")!=std::string::npos);
		bench.getButton("pushButtonStart")->click();
		Bench::wait(20);
		CHECK_EQUAL(metronome.getRhythm().bpm, 60.);
		for (int i=0; i<4; ++i) {bench.beat(false);}
		CHECK_EQUAL(rDialog.getStep(), MinimumVelocityLearnDlg::STEP_COUNT_HITS);
		Bench::wait(550);
		CHECK_EQUAL(rDialog.getStep(), MinimumVelocityLearnDlg::STEP_HITS);

		for (int i=0; i<3; ++i) {bench.beat(true, 90);}
		CHECK(bench.hasHint("Play softer"));
		bench.beat(true);
		CHECK_EQUAL(bench.getText("labelHint"), std::string(" "));
		bench.hit(250, SNARE, 90);
		CHECK(bench.hasHint("You hit Snare"));
		CHECK_EQUAL(rDialog.findChild<QProgressBar*>("progress")->value(), 8);
		for (int i=0; i<4; ++i) {bench.beat(true);}
		CHECK_EQUAL(rDialog.getStep(), MinimumVelocityLearnDlg::STEP_COUNT_OTHERS);

		bench.hit(0, KICK, 100); // Ignored during the count
		CHECK(bench.getText("labelText").find("do not play Kick <1>")!=std::string::npos);
		for (int i=0; i<8; ++i) {bench.beat(false);}
		CHECK_EQUAL(bench.getText("labelTitle"), std::string("Get ready for the other drums: 1"));
		Bench::wait(550);
		CHECK_EQUAL(rDialog.getStep(), MinimumVelocityLearnDlg::STEP_OTHERS);
		for (int i=0; i<5; ++i) {bench.beat(false);}
		CHECK(bench.hasHint("Play the other drums"));
		bench.hit(0, SNARE, 120);
		bench.hit(5, KICK, 14);
		CHECK_EQUAL(bench.getText("labelHint"), std::string(" "));
		for (int i=0; i<8; ++i) {bench.beat(false);}
		CHECK_EQUAL(rDialog.getStep(), MinimumVelocityLearnDlg::STEP_RESULT);
		CHECK(!metronome.isRunning());
		const Result& result = rDialog.getResult();
		CHECK_EQUAL(result.hitCount, int(MinimumVelocityLearnDlg::HIT_COUNT));
		CHECK_EQUAL(result.falseCount, 17);
		CHECK_EQUAL(result.minimumVelocity, 14*3/2+5);
		CHECK_EQUAL(bench.getText("labelTitle"), std::string("Minimum velocity: 26"));
		bench.getButton("pushButtonApply")->click();
		CHECK_EQUAL(rDialog.result(), int(QDialog::Accepted));
	}
	CHECK_EQUAL(metronome.getRhythm().bpm, 133.);

	// The user stops the metronome during the hits, then plays the drum by mistake
	Bench bench(&metronome, Pad::TOM1);
	bench.getButton("pushButtonStart")->click();
	Bench::wait(20);
	bench.call("onCountEnd");
	for (int i=0; i<2; ++i) {bench.beat(true);}
	metronome.setRunning(false);
	Bench::wait(20);
	bench.time += 60000;
	for (int i=0; i<6; ++i, bench.time+=500) {bench.hit(0, KICK, 60); bench.call("onSilence");}
	CHECK_EQUAL(bench.pDialog->findChild<QProgressBar*>("progress")->value(), 10);
	bench.getButton("pushButtonNext")->click();
	for (int i=0; i<8; ++i) {bench.call("onTick");}
	bench.call("onCountEnd");
	CHECK_EQUAL(bench.pDialog->getStep(), MinimumVelocityLearnDlg::STEP_OTHERS);
	bench.hit(0, KICK, 100);
	CHECK(bench.hasHint("click on Retry"));
	for (int i=0; i<13; ++i) {bench.call("onTick");}
	CHECK_EQUAL(bench.pDialog->getStep(), MinimumVelocityLearnDlg::STEP_RESULT);
	CHECK(bench.hasHint("Learn Double Hits"));
	bench.getButton("pushButtonStart")->click();
	CHECK(!bench.pDialog->getResult().bFound);
	CHECK_EQUAL(bench.pDialog->getStep(), MinimumVelocityLearnDlg::STEP_COUNT_HITS);
}

TEST(minimumvelocity, "learning without the metronome")
{
	Bench bench(nullptr);
	MinimumVelocityLearnDlg& rDialog = *bench.pDialog;
	bench.hit(0, KICK, 100); // Not started
	bench.getButton("pushButtonStart")->click();
	CHECK_EQUAL(rDialog.getStep(), MinimumVelocityLearnDlg::STEP_HITS);
	bench.getButton("pushButtonNext")->click();
	bench.getButton("pushButtonNext")->click();
	CHECK_EQUAL(bench.getText("labelTitle"), std::string("No hit received"));
	CHECK(!bench.getButton("pushButtonApply")->isEnabled());

	bench.getButton("pushButtonStart")->click();
	bench.hit(0, 5, 100);
	CHECK(bench.hasHint("an unknown element (note 5)"));
	for (int i=0; i<MinimumVelocityLearnDlg::HIT_COUNT; ++i, bench.time+=500)
	{
		bench.hit(0, KICK, i%2 ? 40 : 100);
		bench.call("onSilence");
	}
	CHECK_EQUAL(rDialog.getStep(), MinimumVelocityLearnDlg::STEP_COUNT_OTHERS);
	bench.getButton("pushButtonNext")->click();
	CHECK_EQUAL(bench.getText("labelTitle"), std::string("No false hit, nothing to correct"));
	CHECK(!bench.getButton("pushButtonApply")->isEnabled());
}
