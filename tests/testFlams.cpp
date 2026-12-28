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
#include "DialogFunction.h"
#include "FakeAudioOutput.h"
#include "FakePortMidi.h"
#include "FlamLearnDlg.h"
#include "LearnScore.h"
#include "MainWindow.h"
#include "Metronome.h"
#include "PortMidiLibrary.h"
#include "ParamItemProxyModel.h"
#include "Settings.h"
#include "SlotItemModel.h"
#include "SlotListView.h"
#include "SlotTemplate.h"
#include "TreeViewParameters.h"
#include "UserSettings.h"

#include <QtCore/QElapsedTimer>
#include <QtCore/QSettings>
#include <QtCore/QTemporaryDir>
#include <QtCore/QTimer>
#include <QtGui/QAction>
#include <QtGui/QMouseEvent>
#include <QtGui/QUndoStack>
#include <QtWidgets/QApplication>
#include <QtWidgets/QCheckBox>
#include <QtWidgets/QComboBox>
#include <QtWidgets/QLabel>
#include <QtWidgets/QDoubleSpinBox>
#include <QtWidgets/QPushButton>
#include <QtWidgets/QSpinBox>
#include <QtWidgets/QTabBar>

#include <qwt_plot.h>

#include <algorithm>
#include <fstream>
#include <functional>
#include <memory>
#include <random>

typedef std::vector<int> Notes;

static std::mt19937 generator(1234);
static int get(int minimum, int maximum) {return std::uniform_int_distribution<int>(minimum, maximum)(generator);}

static Slot::Ptr createFlamSlot(int padType, int target, const QPolygonF& curve, int roll)
{
	const Slot::Ptr pSlot = createSlot();
	Pad& pad = *pSlot->getPads()[padType];
	pad.isFlamActivated->set(true);
	pad.typeFlam->set(target);
	pad.funcFlams->set(curve);
	pad.flamCancelDuringRoll->set(roll);
	return pSlot;
}

static int noteOf(const Slot::Ptr& pSlot, int padType) {return pSlot->getPads()[padType]->defaultOutputNote->get();}

/// The rule written in the help, computed apart from the engine
static bool isFlam(const QPolygonF& curve, int gap, int roll, int time, int first, int second)
{
	if (gap && roll && gap<=roll)
	{
		return false;
	}
	for (int i=0; i+1<curve.size(); ++i)
	{
		const QPointF a = curve[i];
		const QPointF b = curve[i+1];
		if (a.x()!=b.x() && time>=a.x() && time<=b.x())
		{
			const double factor = a.y()+(b.y()-a.y())*(time-a.x())/(b.x()-a.x());
			return second==127 || second>=int(first*factor+1e-4);
		}
	}
	return false;
}

TEST(flams, "every setting, with and without buffer")
{
	int differences = 0;
	int flams = 0;
	for (int i=0; i<3000; ++i)
	{
		QPolygonF curve;
		std::vector<int> xs;
		for (int j=get(2, 5); j>0; --j) {xs.push_back(get(0, 150));}
		std::sort(xs.begin(), xs.end());
		for (int x : xs) {curve.push_back(QPointF(x, get(0, 200)/100.));}
		const int types[] = {Pad::SNARE, Pad::TOM1, Pad::TOM2, Pad::TOM3, Pad::RIGHT_CRASH, Pad::RIDE, Pad::HIHAT};
		const int padType = types[get(0, 6)];
		const int target = types[get(0, 6)];
		const int roll = get(0, 250);
		const int buffers[] = {0, 5, 20, 60, 150};
		const int buffer = buffers[get(0, 4)];
		const int gap = get(0, 1)?get(1, 300):0;
		const int time = get(1, 160);
		const int first = get(1, 127);
		const int second = get(1, 127);

		const Slot::Ptr pSlot = createFlamSlot(padType, target, curve, roll);
		Player player(pSlot, buffer);
		player.movePedal(100, 0);
		player.wait(1000);
		player.takeNotes();
		if (gap)
		{
			player.hit(2000-gap, padType, 1);
		}
		player.wait(1999);
		player.hit(2000, padType, first);
		player.wait(2000+time-1);
		player.hit(2000+time, padType, second);
		player.wait(2700);
		const Notes notes = player.takeNotes();
		const int normal = noteOf(pSlot, padType);
		// With a hit before, this one and the first hit can also be a flam
		const bool bBefore = gap && isFlam(curve, 0, roll, gap, 1, first);
		const bool bFlam = !bBefore && isFlam(curve, gap, roll, time, first, second);
		Notes expected;
		if (gap) {expected.push_back(normal);}
		expected.push_back(bBefore?noteOf(pSlot, target):normal);
		expected.push_back(bFlam?noteOf(pSlot, target):normal);
		flams += bFlam?1:0;
		if (notes!=expected && ++differences<=5)
		{
			std::cerr << "  pad " << padType << " buffer " << buffer << " gap " << gap << " roll " << roll << " time " << time << " " << first << "->" << second
				<< " got " << toText(notes) << " expected " << toText(expected) << std::endl;
		}
	}
	CHECK(flams>300);
	CHECK_EQUAL(differences, 0);
}

TEST(flams, "same result with and without buffer")
{
	for (const bool bOpenHiHat : {false, true})
	{
		int differences = 0;
		for (int i=0; i<1000; ++i)
		{
			const int ghost = get(0, 1)?get(20, 60):0;
			const QPolygonF curve = Pad(Pad::SNARE).funcFlams->get();
			const int roll = get(0, 2)?100:get(0, 100);
			std::vector<std::pair<int, int>> hits;
			int time = 2000;
			for (int j=0; j<4; ++j)
			{
				time += get(10, 140);
				hits.push_back(std::make_pair(time, get(20, 127)));
			}
			std::vector<Notes> results;
			const int buffers[] = {0, 10, 30, 60, 100};
			for (int buffer : buffers)
			{
				const Slot::Ptr pSlot = createFlamSlot(bOpenHiHat?Pad::HIHAT:Pad::SNARE, bOpenHiHat?Pad::SNARE:Pad::TOM1, curve, roll);
				pSlot->getPads()[bOpenHiHat?Pad::HIHAT:Pad::SNARE]->ghostVelocityLimit->set(ghost);
				if (bOpenHiHat)
				{
					getPedal(pSlot).typeOpen->set(Pad::RIDE);
					getPedal(pSlot).isBlueDetectionByPosition->set(true);
					getPedal(pSlot).controlPosDelayTime->set(0);
				}
				Player player(pSlot, buffer);
				for (int p=0; p<=120; p+=5) {player.movePedal(500+p*2, bOpenHiHat?p:0);}
				player.wait(1500);
				player.takeNotes();
				for (const auto& hit : hits)
				{
					player.wait(hit.first-1);
					bOpenHiHat?player.hitHiHat(hit.first, hit.second):player.hit(hit.first, Pad::SNARE, hit.second);
				}
				player.wait(time+300);
				results.push_back(player.takeNotes());
			}
			for (size_t b=1; b<results.size(); ++b)
			{
				if (results[b]!=results[0])
				{
					if (++differences<=5)
					{
						std::cerr << "  " << (bOpenHiHat?"open hi-hat":"snare") << " roll " << roll << " ghost " << ghost << " hits";
						for (const auto& hit : hits) {std::cerr << " " << hit.first-hits[0].first << "ms/" << hit.second;}
						std::cerr << " no buffer " << toText(results[0]) << " buffer " << buffers[b] << " " << toText(results[b]) << std::endl;
					}
				}
			}
		}
		CHECK_EQUAL(differences, 0);
	}
}

TEST(flams, "changed while playing")
{
	for (int buffer : {0, 30, 60})
	{
		const Slot::Ptr pSlot = createFlamSlot(Pad::SNARE, Pad::TOM1, Pad(Pad::SNARE).funcFlams->get(), 100);
		Pad& snare = *pSlot->getPads()[Pad::SNARE];
		Player player(pSlot, buffer);
		int start = 1000;
		const auto play = [&](int time, int first, int second, int gap)
		{
			start += 1000;
			if (gap) {player.hit(start-gap, Pad::SNARE, 100); player.wait(start-1);}
			player.hit(start, Pad::SNARE, first);
			player.wait(start+time-1);
			player.hit(start+time, Pad::SNARE, second);
			player.wait(start+400);
			return player.takeNotes().back();
		};
		CHECK_EQUAL(play(30, 60, 100, 0), int(Pad::NOTE_TOM1));
		snare.typeFlam->set(Pad::RIDE);
		CHECK_EQUAL(play(30, 60, 100, 0), int(Pad::NOTE_RIDE));
		snare.isFlamActivated->set(false);
		CHECK_EQUAL(play(30, 60, 100, 0), int(Pad::NOTE_SNARE));
		snare.isFlamActivated->set(true);
		CHECK_EQUAL(play(90, 60, 100, 0), int(Pad::NOTE_SNARE));
		snare.funcFlams->set(QPolygonF({QPointF(0, 1.5), QPointF(100, 1.5)}));
		CHECK_EQUAL(play(90, 60, 100, 0), int(Pad::NOTE_RIDE));
		CHECK_EQUAL(play(90, 80, 100, 0), int(Pad::NOTE_SNARE));
		CHECK_EQUAL(play(30, 60, 100, 70), int(Pad::NOTE_SNARE));
		snare.flamCancelDuringRoll->set(50);
		CHECK_EQUAL(play(30, 60, 100, 70), int(Pad::NOTE_RIDE));
	}
}

TEST(flams, "a single hit is never converted")
{
	for (int buffer : {0, 10, 30, 60})
	{
		Player player(createFlamSlot(Pad::SNARE, Pad::TOM1, Pad(Pad::SNARE).funcFlams->get(), 100), buffer);
		player.hit(2000, Pad::SNARE, 100);
		player.wait(2300);
		player.hit(2500, Pad::SNARE, 60);
		player.wait(2529);
		player.hit(2530, Pad::SNARE, 100);
		player.wait(2900);
		CHECK_EQUAL(player.takeNotes(), Notes{Pad::NOTE_SNARE, Pad::NOTE_SNARE, Pad::NOTE_TOM1});
	}
}

TEST(flams, "ghost note before")
{
	for (int buffer : {0, 10, 30, 60})
	{
		const Slot::Ptr pSlot = createFlamSlot(Pad::SNARE, Pad::TOM1, Pad(Pad::SNARE).funcFlams->get(), 100);
		pSlot->getPads()[Pad::SNARE]->ghostVelocityLimit->set(40);
		Player player(pSlot, buffer);
		player.hit(2000, Pad::SNARE, 30);
		player.wait(2029);
		player.hit(2030, Pad::SNARE, 100);
		player.wait(2400);
		CHECK_EQUAL(player.takeNotes(), Notes{Pad::NOTE_SNARE, Pad::NOTE_TOM1});
	}
}

static void waitGui(int duration)
{
	QElapsedTimer timer;
	timer.start();
	while (timer.elapsed()<duration) {QApplication::processEvents(QEventLoop::AllEvents, 5);}
}

/**
 * The real window with two slots, to change the settings like the user.
 */
struct FlamWindow
{
	QTemporaryDir dir;
	std::unique_ptr<MainWindow> pWindow;
	std::string path;

	FlamWindow()
	{
		UserSettings _userSettings;
		for (SlotTemplate::Type type : {SlotTemplate::ROCK_BAND, SlotTemplate::YARG_ELITE})
		{
			const Slot::Ptr pSlot = createSlot();
			pSlot->setName(SlotTemplate::getName(type));
			SlotTemplate::apply(type, *pSlot);
			_userSettings.configSlots.push_back(pSlot);
		}
		path = dir.filePath("test.epd").toStdString();
		{
			std::ofstream ofs(path.c_str());
			boost::archive::xml_oarchive oa(ofs);
			oa << BOOST_SERIALIZATION_NVP(_userSettings);
		}
		QSettings().setValue("DrumKitConfigFile", "");
		QSettings().setValue("TriggersConfigFile", "");
		Settings settings;
		settings.setDrumKitMidiMap(createKit());
		settings.saveDrumKitMidiMap(dir.filePath("test.kit").toStdString());
		settings.setUserSettingsFile(path);
		settings.setLastSelectedSlotIndex(0);
		settings.setMidiIn("in");
		settings.setMidiOut("out");
		settings.getQSettings()->sync();
		pWindow.reset(new MainWindow());
		pWindow->resize(1280, 960);
		pWindow->show();
		waitGui(50);
	}

	QAbstractItemModel* getSlots() const {return pWindow->findChild<SlotListView*>("listViewSlots")->model();}
	Pad& getPad(int slot, int type) const {return *getSlots()->index(slot, 0).data(SlotItemModel::SLOT_ROLE).value<Slot::Ptr>()->getPads()[type];}
	void selectSlot(int i) {pWindow->findChild<SlotListView*>("listViewSlots")->setCurrentIndex(getSlots()->index(i, 0)); waitGui(30);}
	void selectTab(int i) {pWindow->findChild<QTabBar*>("tabBarPadSettings")->setCurrentIndex(i); waitGui(30);}

	/// Editor in the line "row" of the group of the pad, or of the group itself
	QWidget* getEditor(int padType, int row) const
	{
		TreeViewParameters* pTree = pWindow->findChild<TreeViewParameters*>("treeViewPadSettings");
		const QAbstractItemModel* pModel = pTree->model();
		for (int i=0; i<pModel->rowCount(); ++i)
		{
			const QModelIndex group = pModel->index(i, 0);
			if (group.data().toString()==Pad::DICT_NAMES.at(Pad::Type(padType)))
			{
				return pTree->indexWidget(row<0?pModel->index(i, 1):pModel->index(row, 1, group));
			}
		}
		return nullptr;
	}

	bool editCurve(int padType, const std::function<void(DialogFunction&)>& use, bool bAccept=true)
	{
		bool bUsed = false;
		QTimer timer;
		QObject::connect(&timer, &QTimer::timeout, [&]()
		{
			if (DialogFunction* pDialog = qobject_cast<DialogFunction*>(QApplication::activeModalWidget()))
			{
				timer.stop();
				pDialog->resize(700, 500);
				waitGui(50);
				use(*pDialog);
				bUsed = true;
				bAccept?pDialog->accept():pDialog->reject();
			}
		});
		timer.start(5);
		Test::isDialogExpected() = true;
		getEditor(padType, 1)->findChild<QPushButton*>()->click();
		Test::isDialogExpected() = false;
		waitGui(20);
		return bUsed;
	}
};

static QPoint toPixel(DialogFunction& dialog, const QPointF& p)
{
	QwtPlot* pPlot = dialog.findChild<QwtPlot*>();
	return QPointF(pPlot->transform(QwtPlot::xBottom, p.x()), pPlot->transform(QwtPlot::yLeft, p.y())).toPoint();
}

static void drag(DialogFunction& dialog, const QPointF& from, const QPointF& to)
{
	QWidget* pCanvas = dialog.findChild<QwtPlot*>()->canvas();
	const auto send = [&](QEvent::Type type, const QPoint& p, Qt::MouseButton button, Qt::MouseButtons buttons)
	{
		QMouseEvent event(type, p, pCanvas->mapToGlobal(p), button, buttons, Qt::NoModifier);
		QApplication::sendEvent(pCanvas, &event);
	};
	const QPoint a = toPixel(dialog, from);
	const QPoint b = toPixel(dialog, to);
	send(QEvent::MouseMove, a, Qt::NoButton, Qt::NoButton);
	send(QEvent::MouseButtonPress, a, Qt::LeftButton, Qt::LeftButton);
	for (int i=1; i<=10; ++i) {send(QEvent::MouseMove, a+(b-a)*i/10, Qt::NoButton, Qt::LeftButton);}
	send(QEvent::MouseButtonRelease, b, Qt::LeftButton, Qt::NoButton);
}

TEST(flams, "editors of the window")
{
	FlamWindow bench;
	for (int slot : {0, 1})
	{
		bench.selectSlot(slot);
		bench.selectTab(ParamItemProxyModel::TYPE_GHOST_NOTES); // The tab changes, then comes back
		bench.selectTab(ParamItemProxyModel::TYPE_FLAMS);
		for (int type : {Pad::SNARE, Pad::TOM1, Pad::HIHAT, Pad::RIDE, Pad::RIGHT_CRASH})
		{
			Pad& pad = bench.getPad(slot, type);
			QWidget* pGroup = bench.getEditor(type, -1);
			CHECK(pGroup);
			if (!pGroup) {continue;}
			QCheckBox* pCheck = pGroup->findChild<QCheckBox*>();
			CHECK_EQUAL(pCheck->isChecked(), pad.isFlamActivated->get());
			pCheck->click();
			waitGui(10);
			CHECK_EQUAL(pad.isFlamActivated->get(), pCheck->isChecked());
			pCheck->setChecked(true);
			CHECK(pad.isFlamActivated->get());

			QComboBox* pCombo = bench.getEditor(type, 0)->findChild<QComboBox*>();
			CHECK_EQUAL(pCombo->currentData().toInt(), pad.typeFlam->get());
			pCombo->setCurrentIndex(pCombo->findData(int(Pad::TOM3)));
			CHECK_EQUAL(pad.typeFlam->get(), int(Pad::TOM3));

			QSpinBox* pRoll = bench.getEditor(type, 2)->findChild<QSpinBox*>();
			CHECK_EQUAL(pRoll->value(), pad.flamCancelDuringRoll->get());
			pRoll->setValue(33+slot);
			CHECK_EQUAL(pad.flamCancelDuringRoll->get(), 33+slot);

			// Curve: last point from 80 ms to 120 ms, then opened again
			CHECK(bench.editCurve(type, [](DialogFunction& d) {drag(d, QPointF(80, 1.2), QPointF(120, 1.6));}));
			const QPolygonF after = pad.funcFlams->get();
			CHECK(after.size()==4 && std::abs(after[3].x()-120)<2 && std::abs(after[3].y()-1.6)<0.02);
			CHECK(bench.editCurve(type, [&](DialogFunction& d) {CHECK(d.getCurveSamples()==after); drag(d, QPointF(45, 1.0), QPointF(20, 0.5));}, false));
			CHECK(pad.funcFlams->get()==after); // Cancelled
		}
		CHECK_EQUAL(bench.getPad(1-slot, Pad::SNARE).flamCancelDuringRoll->get(), slot?33:100);
	}

	// Undo and redo of the curve
	Pad& tom = bench.getPad(1, Pad::RIGHT_CRASH);
	const QPolygonF curve = tom.funcFlams->get();
	QUndoStack* pStack = bench.pWindow->findChild<QUndoStack*>();
	CHECK(pStack);
	if (pStack)
	{
		pStack->undo();
		CHECK(tom.funcFlams->get()!=curve);
		CHECK(bench.editCurve(Pad::RIGHT_CRASH, [&](DialogFunction& d) {CHECK(d.getCurveSamples()==tom.funcFlams->get());}, false));
		pStack->redo();
		CHECK(tom.funcFlams->get()==curve);
	}

	// Saved then loaded
	bench.pWindow->findChild<QAction*>("actionSave")->trigger();
	std::ifstream ifs(bench.path.c_str());
	boost::archive::xml_iarchive ia(ifs);
	UserSettings _userSettings;
	ia >> BOOST_SERIALIZATION_NVP(_userSettings);
	int slot = 0;
	for (const Slot::Ptr& pSlot : _userSettings.configSlots)
	{
		for (int type : {Pad::SNARE, Pad::TOM1, Pad::HIHAT, Pad::RIDE, Pad::RIGHT_CRASH})
		{
			const Pad& saved = *pSlot->getPads()[type];
			const Pad& pad = bench.getPad(slot, type);
			CHECK(saved.funcFlams->get()==pad.funcFlams->get());
			CHECK_EQUAL(saved.typeFlam->get(), int(Pad::TOM3));
			CHECK_EQUAL(saved.flamCancelDuringRoll->get(), 33+slot);
			CHECK(saved.isFlamActivated->get());
		}
		++slot;
	}
}

TEST(flams, "points of the curve")
{
	const LinearFunction::Description::Ptr pDescription(new LinearFunction::Description());
	pDescription->xMax = 150;
	pDescription->yMax = 2;
	const auto check = [&](const QPointF& from, const QPointF& to, const QPolygonF& expected)
	{
		DialogFunction dialog(pDescription, Pad(Pad::SNARE).funcFlams->get());
		dialog.resize(700, 500);
		dialog.show();
		waitGui(30);
		drag(dialog, from, to);
		const QPolygonF result = dialog.getCurveSamples();
		CHECK_EQUAL(int(result.size()), int(expected.size()));
		for (int i=0; i<std::min(result.size(), expected.size()); ++i)
		{
			CHECK(std::abs(result[i].x()-expected[i].x())<1); // About one pixel
			CHECK(std::abs(result[i].y()-expected[i].y())<0.03);
		}
	};
	check(QPointF(80, 1.2), QPointF(110, 1.2), QPolygonF({QPointF(0, 1), QPointF(45, 1), QPointF(45, 1.15), QPointF(110, 1.2)}));
	check(QPointF(80, 1.2), QPointF(30, 1.2), QPolygonF({QPointF(0, 1), QPointF(45, 1), QPointF(45, 1.15), QPointF(45, 1.2)})); // Stopped by the previous point
	check(QPointF(80, 1.2), QPointF(170, 2.5), QPolygonF({QPointF(0, 1), QPointF(45, 1), QPointF(45, 1.15), QPointF(150, 2)}));
	check(QPointF(20, 1), QPointF(20, 1.4), QPolygonF({QPointF(0, 1.4), QPointF(45, 1.4), QPointF(45, 1.15), QPointF(80, 1.2)}));
	check(QPointF(45, 1.075), QPointF(20, 1.075), QPolygonF({QPointF(0, 1), QPointF(20, 1), QPointF(20, 1.15), QPointF(80, 1.2)}));
	for (double offset : {-0.7, 0.7}) // A few pixels on each side of the vertical line
	{
		check(QPointF(45+offset, 1.075), QPointF(20+offset, 1.075), QPolygonF({QPointF(0, 1), QPointF(20, 1), QPointF(20, 1.15), QPointF(80, 1.2)}));
	}
}

/**
 * Click on Learn, then use the dialog.
 */
static bool learn(const FlamWindow& bench, const std::function<void(FlamLearnDlg&)>& use)
{
	bool bUsed = false;
	QTimer timer;
	QObject::connect(&timer, &QTimer::timeout, [&]()
	{
		if (FlamLearnDlg* pDialog = qobject_cast<FlamLearnDlg*>(QApplication::activeModalWidget()))
		{
			timer.stop();
			use(*pDialog);
			bUsed = true;
			if (pDialog->isVisible()) // Not accepted
			{
				pDialog->reject();
			}
		}
	});
	timer.start(5);
	Test::isDialogExpected() = true;
	for (QPushButton* pButton : bench.getEditor(Pad::SNARE, 1)->findChildren<QPushButton*>())
	{
		if (pButton->text()=="Learn...")
		{
			pButton->click();
			waitGui(50); // The dialog is opened here
			break;
		}
	}
	Test::isDialogExpected() = false;
	return bUsed;
}

TEST(flams, "learn the settings with the metronome")
{
	FakeAudioOutput::Installer installer;
	FlamWindow bench;
	bench.selectSlot(0);
	bench.selectTab(ParamItemProxyModel::TYPE_FLAMS);
	Pad& snare = bench.getPad(0, Pad::SNARE);
	snare.ghostVelocityLimit->set(50); // The first hits are ignored, then sent
	Metronome* pMetronome = bench.pWindow->findChild<Metronome*>();
	Rhythm rhythm;
	rhythm.bpm = 133;
	rhythm.beatCount = 3;
	pMetronome->setRhythm(rhythm);
	const QPolygonF before = snare.funcFlams->get();
	const auto hit = [](int padType, int velocity, int duration)
	{
		FakePortMidi::input.push_back(FakePortMidi::Message{0, 0x99, inputNote(padType), velocity});
		waitGui(duration);
	};
	const auto click = [](FlamLearnDlg& dialog, const char* szName) {dialog.findChild<QPushButton*>(szName)->click();};
	const auto play = [](double beats) // The clicks are not in real time, except their hour
	{
		FakeAudioOutput::pInstance.load()->play(int(48000*beats/2), PortMidiLibrary::now()-(long long)(beats/2*1e9)); // 120 bpm
		waitGui(200);
	};

	// Closed in the middle: nothing changes
	CHECK(learn(bench, [&](FlamLearnDlg& dialog)
	{
		CHECK_EQUAL(int(dialog.getStep()), int(FlamLearnDlg::STEP_READY));
		click(dialog, "pushButtonStart");
		CHECK_EQUAL(int(dialog.getStep()), int(FlamLearnDlg::STEP_COUNT_FLAMS));
		CHECK(pMetronome->isRunning());
		CHECK_EQUAL(pMetronome->getRhythm().bpm, 70.);
	}));
	CHECK(!pMetronome->isRunning());
	CHECK_EQUAL(pMetronome->getRhythm().bpm, 133.);
	CHECK_EQUAL(pMetronome->getRhythm().beatCount, 3);
	CHECK(snare.funcFlams->get()==before);

	// The flams of the pad are off: its group is collapsed, but it can still be opened
	bench.getEditor(Pad::SNARE, -1)->findChild<QCheckBox*>()->click();
	waitGui(50);
	CHECK(!snare.isFlamActivated->get());
	const auto isLearnUsable = [&]()
	{
		const QList<QPushButton*>& buttons = bench.getEditor(Pad::SNARE, 1)->findChildren<QPushButton*>();
		return std::any_of(buttons.begin(), buttons.end(), [](QPushButton* p) {return p->text()=="Learn..." && p->isVisible() && p->isEnabled();});
	};
	TreeViewParameters* pTree = bench.pWindow->findChild<TreeViewParameters*>("treeViewPadSettings");
	CHECK(!isLearnUsable());
	for (int i=0; i<pTree->model()->rowCount(); ++i)
	{
		pTree->setExpanded(pTree->model()->index(i, 0), true);
	}
	waitGui(50);
	CHECK(isLearnUsable());
	CHECK(!snare.isFlamActivated->get());

	pMetronome->setRunning(true); // It goes on after the dialog
	FlamLearner::Result result;
	CHECK(learn(bench, [&](FlamLearnDlg& dialog)
	{
		dialog.findChild<QDoubleSpinBox*>("spinBoxTempo")->setValue(120);
		click(dialog, "pushButtonStart");
		play(3.8);
		click(dialog, "pushButtonStart"); // Retry
		CHECK_EQUAL(dialog.findChild<QPushButton*>("pushButtonStart")->text().toStdString(), std::string("Retry"));
		waitGui(400); // The end of the previous count is not used
		CHECK_EQUAL(int(dialog.getStep()), int(FlamLearnDlg::STEP_COUNT_FLAMS));
		CHECK_EQUAL(dialog.findChild<QLabel*>("labelTitle")->text().toStdString(), std::string("Get ready..."));
		hit(Pad::SNARE, 100, 20); // During the count
		play(1.8);
		CHECK_EQUAL(int(dialog.getStep()), int(FlamLearnDlg::STEP_COUNT_FLAMS));
		CHECK_EQUAL(dialog.findChild<QLabel*>("labelTitle")->text().toStdString(), std::string("Get ready: 3"));
		play(2);
		CHECK_EQUAL(int(dialog.getStep()), int(FlamLearnDlg::STEP_COUNT_FLAMS));
		CHECK_EQUAL(dialog.findChild<QLabel*>("labelTitle")->text().toStdString(), std::string("Get ready: 1"));
		waitGui(150); // The flams are on the next click
		CHECK_EQUAL(int(dialog.getStep()), int(FlamLearnDlg::STEP_FLAMS));

		hit(Pad::TOM1, 100, 20);
		CHECK_EQUAL(dialog.findChild<QLabel*>("labelHint")->text().toStdString(), std::string("You hit Tom 1, play on Snare."));
		for (int i=0; i<FlamLearnDlg::FLAM_COUNT; ++i)
		{
			CHECK_EQUAL(int(dialog.getStep()), int(FlamLearnDlg::STEP_FLAMS));
			hit(Pad::SNARE, 40, 25);
			hit(Pad::SNARE, 100, i==FlamLearnDlg::FLAM_COUNT-1 ? 380 : 180);
		}
		CHECK_EQUAL(int(dialog.getStep()), int(FlamLearnDlg::STEP_COUNT_ROLL));
		CHECK_EQUAL(dialog.findChild<LearnScore*>()->getName().toStdString(), std::string("roll-sn"));
		play(4.8);
		CHECK_EQUAL(dialog.findChild<QLabel*>("labelTitle")->text().toStdString(), std::string("Get ready for the roll: 4"));
		play(3);
		CHECK_EQUAL(dialog.findChild<QLabel*>("labelTitle")->text().toStdString(), std::string("Get ready for the roll: 1"));
		waitGui(150);
		CHECK_EQUAL(int(dialog.getStep()), int(FlamLearnDlg::STEP_ROLL));
		for (int i=0; i<FlamLearnDlg::ROLL_COUNT; ++i)
		{
			hit(Pad::SNARE, 90, 60);
		}
		CHECK_EQUAL(int(dialog.getStep()), int(FlamLearnDlg::STEP_RESULT));
		CHECK(!pMetronome->isRunning());
		result = dialog.getResult();
		CHECK_EQUAL(result.flamCount, FlamLearnDlg::FLAM_COUNT);
		CHECK(result.recognizedCount>=11);
		CHECK_EQUAL(result.rollCount, FlamLearnDlg::ROLL_COUNT);
		CHECK(result.convertedCount<=1);
		CHECK(snare.funcFlams->get()==before);
		click(dialog, "pushButtonApply");
	}));
	CHECK(pMetronome->isRunning());
	CHECK_EQUAL(pMetronome->getRhythm().bpm, 133.);
	CHECK(snare.isFlamActivated->get());
	CHECK(snare.funcFlams->get()==result.curve);
	CHECK_EQUAL(snare.flamCancelDuringRoll->get(), result.roll);
	CHECK_EQUAL(bench.getEditor(Pad::SNARE, 2)->findChild<QSpinBox*>()->value(), result.roll);
	CHECK(bench.editCurve(Pad::SNARE, [&](DialogFunction& dialog) {CHECK(dialog.getCurveSamples()==result.curve);}, false));

	// Only one command
	bench.pWindow->findChild<QUndoStack*>()->undo();
	CHECK(snare.funcFlams->get()==before);
	CHECK_EQUAL(snare.flamCancelDuringRoll->get(), 100);
	pMetronome->setRunning(false);

	// Without the sound there is no count, and the roll can be skipped
	CHECK(learn(bench, [&](FlamLearnDlg& dialog)
	{
		click(dialog, "pushButtonStart");
		pMetronome->setRunning(false);
		waitGui(10);
		CHECK_EQUAL(int(dialog.getStep()), int(FlamLearnDlg::STEP_FLAMS));
	}));
}
