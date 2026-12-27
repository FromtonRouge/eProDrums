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
#include "EProPlot.h"
#include "GlobalShortcuts.h"
#include "HitHistoryItemModel.h"
#include "MainWindow.h"
#include "Settings.h"
#include "SettingsDlg.h"
#include "SlotItemModel.h"
#include "SlotListView.h"
#include "SlotOverlay.h"
#include "SlotTemplate.h"
#include "TreeViewParameters.h"
#include "TriggerConfig.h"
#include "TriggerTableView.h"
#include "UserSettings.h"

#include <QtCore/QElapsedTimer>
#include <QtCore/QSettings>
#include <QtCore/QTemporaryDir>
#include <QtCore/QTimer>
#include <QtGui/QAction>
#include <QtGui/QMouseEvent>
#include <QtWidgets/QApplication>
#include <QtWidgets/QComboBox>
#include <QtWidgets/QMenu>
#include <QtWidgets/QPushButton>
#include <QtWidgets/QSpinBox>

#include <qwt_plot_curve.h>
#include <qwt_scale_map.h>
#include <qwt_text.h>

#include <fstream>
#include <memory>

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

typedef std::vector<int> Notes;

static const int NOTE_NEXT = 60;

/**
 * The real window with two slots, started on the fake midi devices.
 */
class WindowBench
{
public:
	/// @param nextSlotShortcut Taken from the whole computer while the window exists
	explicit WindowBench(const QKeySequence& nextSlotShortcut=QKeySequence())
	{
		DrumKitMidiMap kit = createKit();
		Trigger::List triggers = kit.getTriggers();
		Trigger next("Rim", Pad::NEXT_SLOT);
		next.inputNotes.insert(DrumNote(NOTE_NEXT));
		triggers.push_back(next);
		for (Trigger& rTrigger : triggers)
		{
			if (rTrigger.padType==Pad::TOM2)
			{
				rTrigger.retrigWindow = 300;
				rTrigger.retrigLevel = 90;
			}
		}
		kit.setTriggers(triggers);

		const QString triggersPath = _dir.filePath("test.triggers");
		CHECK(TriggerConfig(4, triggers).save(triggersPath).isEmpty());

		UserSettings _userSettings;
		for (SlotTemplate::Type type : {SlotTemplate::ROCK_BAND, SlotTemplate::YARG_ELITE})
		{
			const Slot::Ptr pSlot = createSlot();
			pSlot->setName(SlotTemplate::getName(type));
			SlotTemplate::apply(type, *pSlot);
			_userSettings.configSlots.push_back(pSlot);
		}
		const std::string slotsPath = _dir.filePath("test.epd").toStdString();
		{
			std::ofstream ofs(slotsPath.c_str());
			boost::archive::xml_oarchive oa(ofs);
			oa << BOOST_SERIALIZATION_NVP(_userSettings);
		}

		QSettings().setValue("DrumKitConfigFile", ""); // The files of the previous test do not exist anymore
		QSettings().setValue("TriggersConfigFile", "");
		Settings settings;
		settings.setTriggersConfigFile(triggersPath);
		settings.setDrumKitMidiMap(kit);
		settings.saveDrumKitMidiMap(_dir.filePath("test.kit").toStdString());
		settings.setUserSettingsFile(slotsPath);
		settings.setLastSelectedSlotIndex(0);
		settings.setMidiIn("in");
		settings.setMidiOut("out");
		settings.setSlotShortcut(Settings::SHORTCUT_NEXT_SLOT, nextSlotShortcut);
		settings.setSlotShortcut(Settings::SHORTCUT_PREVIOUS_SLOT, QKeySequence());
		settings.getQSettings()->sync();

		FakePortMidi::input.clear();
		FakePortMidi::output.clear();
		pWindow.reset(new MainWindow());
		pWindow->show();
		pSlots = pWindow->findChild<SlotListView*>("listViewSlots");
		wait(20);
	}

	static void wait(int duration)
	{
		QElapsedTimer timer;
		timer.start();
		while (timer.elapsed()<duration)
		{
			QApplication::processEvents(QEventLoop::AllEvents, 5);
		}
	}

	void send(int status, int data1, int data2)
	{
		FakePortMidi::input.push_back(FakePortMidi::Message{0, status, data1, data2});
		wait(15);
	}

	Notes takeNotes()
	{
		Notes notes;
		for (const FakePortMidi::Message& message : FakePortMidi::output)
		{
			if ((message.status & 0xF0)==0x90)
			{
				notes.push_back(message.data1);
			}
		}
		FakePortMidi::output.clear();
		return notes;
	}

	int getSelectedSlot() const
	{
		const QModelIndexList& selected = pSlots->selectionModel()->selectedIndexes();
		return selected.isEmpty()?-1:selected.front().row();
	}

	QwtPlotCurve* getCurve(const QString& title) const
	{
		for (QwtPlotItem* pItem : pWindow->findChild<EProPlot*>()->itemList(QwtPlotItem::Rtti_PlotCurve))
		{
			if (pItem->title().text()==title)
			{
				return static_cast<QwtPlotCurve*>(pItem);
			}
		}
		return nullptr;
	}

	int getCurveSize(const QString& title) const
	{
		const QwtPlotCurve* pCurve = getCurve(title);
		return pCurve?static_cast<int>(pCurve->dataSize()):-1;
	}

	/**
	 * Click on the cross of the last ignored hit.
	 * @param offset Distance to the center of the cross in pixels
	 * @param move Distance between the press and the release
	 */
	void clickOnLastCross(const QPoint& offset=QPoint(), const QPoint& move=QPoint())
	{
		EProPlot* pPlot = pWindow->findChild<EProPlot*>();
		wait(50);
		const QPointF hit = getCurve("Ignored hits")->sample(getCurveSize("Ignored hits")-1);
		const QPoint position = offset+QPoint(int(pPlot->transform(QwtPlot::xBottom, hit.x())), int(pPlot->transform(QwtPlot::yLeft, hit.y())));
		sendMouse(QEvent::MouseButtonPress, position);
		sendMouse(QEvent::MouseButtonRelease, position+move);
		wait(30);
	}

	QString getSelectedPadSetting() const
	{
		return pWindow->findChild<TreeViewParameters*>("treeViewPadSettings")->currentIndex().data().toString();
	}

	std::unique_ptr<MainWindow>	pWindow;
	SlotListView*				pSlots;

private:
	void sendMouse(QEvent::Type type, const QPoint& position)
	{
		QWidget* pCanvas = pWindow->findChild<EProPlot*>()->canvas();
		QMouseEvent event(type, position, pCanvas->mapToGlobal(position), Qt::LeftButton, type==QEvent::MouseButtonPress?Qt::LeftButton:Qt::NoButton, Qt::NoModifier);
		QApplication::sendEvent(pCanvas, &event);
	}

private:
	QTemporaryDir _dir;
};

TEST(window, "a hit on a trigger changes the slot")
{
	WindowBench bench;
	CHECK_EQUAL(bench.getSelectedSlot(), 0);
	bench.send(0xB9, 4, 127); // Closed
	for (int position=10; position<=100; position+=5)
	{
		bench.send(0xB9, 4, 127-position);
	}
	bench.takeNotes();

	bench.send(0x99, NOTE_NEXT, 100);
	CHECK(bench.takeNotes().empty());
	CHECK_EQUAL(bench.getSelectedSlot(), 1);

	// Displayed above the game
	SlotOverlay* pOverlay = nullptr;
	for (QWidget* pWidget : QApplication::topLevelWidgets())
	{
		pOverlay = pOverlay?pOverlay:qobject_cast<SlotOverlay*>(pWidget);
	}
	CHECK(pOverlay && pOverlay->isVisible() && pOverlay->text()=="YARG Elite");

	bench.send(0x99, NOTE_HIHAT_EDGE, 100); // The pedal has not moved
	CHECK_EQUAL(bench.takeNotes(), Notes{Pad::NOTE_OPEN_HIHAT});

	// After the last slot comes the first one
	bench.wait(550);
	bench.send(0x99, NOTE_NEXT, 100);
	CHECK_EQUAL(bench.getSelectedSlot(), 0);
}

TEST(window, "add a slot from a template with the menu")
{
	WindowBench bench;
	const QMenu* pTemplates = nullptr;
	for (const QMenu* pMenu : bench.pSlots->findChildren<QMenu*>())
	{
		pTemplates = pMenu->title()=="Add From Template"?pMenu:pTemplates;
	}
	CHECK(pTemplates && pTemplates->actions().size()==2);
	pTemplates->actions().back()->trigger();
	CHECK_EQUAL(bench.pSlots->model()->rowCount(), 3);
	CHECK_EQUAL(bench.getSelectedSlot(), 2);
	CHECK_EQUAL(bench.pSlots->currentIndex().data().toString().toStdString(), std::string("YARG Elite_1"));

	bench.send(0x99, inputNote(Pad::SNARE), 100); // The new slot has the notes of the kit
	CHECK_EQUAL(bench.takeNotes(), Notes{Pad::NOTE_SNARE});
}

TEST(window, "replay the last session, again when a setting changes")
{
	WindowBench bench;
	for (int velocity : {100, 10, 100, 10})
	{
		bench.send(0x99, inputNote(Pad::RIDE), velocity);
	}
	bench.pWindow->findChild<QAction*>("actionReplay_Session")->trigger();
	bench.takeNotes();
	CHECK_EQUAL(bench.getCurveSize("Ride"), 4);
	CHECK_EQUAL(bench.getCurveSize("Ignored hits"), 0);

	const Slot::Ptr pSlot = bench.pSlots->selectionModel()->selectedIndexes().front().data(SlotItemModel::SLOT_ROLE).value<Slot::Ptr>();
	pSlot->getPads()[Pad::RIDE]->ghostVelocityLimit->set(20);
	for (QSpinBox* pSpinBox : bench.pWindow->findChildren<QSpinBox*>())
	{
		if (pSpinBox->toolTip().startsWith("Midi input buffer"))
		{
			pSpinBox->setValue(5);
		}
	}
	bench.wait(250);
	CHECK_EQUAL(bench.getCurveSize("Ride"), 2);
	CHECK_EQUAL(bench.getCurveSize("Ignored hits"), 2);
	CHECK(FakePortMidi::output.empty());
}

/**
 * What the settings show, read while the dialog is opened.
 */
struct SettingsBench
{
	SettingsBench(): count(0)
	{
		Test::isDialogExpected() = true;
		QObject::connect(&_timer, &QTimer::timeout, [this]()
		{
			if (SettingsDlg* pDialog = qobject_cast<SettingsDlg*>(QApplication::activeModalWidget()))
			{
				++count;
				WindowBench::wait(30);
				trigger = pDialog->findChild<TriggerTableView*>()->currentIndex().siblingAtColumn(0).data().toString().toStdString();
				const QModelIndex& hit = pDialog->findChild<QTableView*>("tableViewHits")->currentIndex();
				velocity = hit.siblingAtColumn(HitHistoryItemModel::COLUMN_VELOCITY).data().toInt();
				result = hit.siblingAtColumn(HitHistoryItemModel::COLUMN_RESULT).data().toString().toStdString();
				pDialog->reject();
			}
		});
		_timer.start(5);
	}

	~SettingsBench() {Test::isDialogExpected() = false;}

	int			count;
	std::string	trigger;
	int			velocity;
	std::string	result;

private:
	QTimer _timer;
};

TEST(window, "a click on a cross shows the trigger that ignored the hit")
{
	WindowBench bench;
	bench.getCurve("Ignored hits")->setVisible(true);
	const std::string triggerName = Trigger::getDefaultName(Pad::TOM2).toStdString();

	SettingsBench settings;
	bench.send(0x99, inputNote(Pad::TOM2), 110);
	bench.send(0x99, inputNote(Pad::TOM2), 20);
	bench.send(0x99, inputNote(Pad::SNARE), 100);
	CHECK_EQUAL(bench.getCurveSize("Ignored hits"), 1);
	bench.clickOnLastCross();
	CHECK_EQUAL(settings.count, 1);
	CHECK_EQUAL(settings.trigger, triggerName);
	CHECK_EQUAL(settings.velocity, 20);
	const std::string ignored = settings.result;
	CHECK(!ignored.empty());

	// Beside the cross, or to measure a zone
	bench.clickOnLastCross(QPoint(0, -20));
	bench.clickOnLastCross(QPoint(), QPoint(15, 0));
	CHECK_EQUAL(settings.count, 1);

	// The clock starts again at 0, but the history of the hits goes on
	for (const char* text : {"Stop", "Start"})
	{
		for (QPushButton* pButton : bench.pWindow->findChildren<QPushButton*>())
		{
			if (pButton->text()==text)
			{
				pButton->click();
			}
		}
		bench.wait(20);
	}
	bench.send(0x99, inputNote(Pad::TOM2), 110);
	bench.send(0x99, inputNote(Pad::TOM2), 25);
	CHECK_EQUAL(bench.getCurveSize("Ignored hits"), 1);
	bench.clickOnLastCross();
	CHECK_EQUAL(settings.count, 2);
	CHECK_EQUAL(settings.velocity, 25);
	CHECK_EQUAL(settings.result, ignored);

	// In a replayed session
	bench.pWindow->findChild<QAction*>("actionReplay_Session")->trigger();
	bench.clickOnLastCross();
	CHECK_EQUAL(settings.count, 3);
	CHECK_EQUAL(settings.trigger, triggerName);
	CHECK_EQUAL(settings.velocity, 25);

	// A hidden cross does nothing
	bench.getCurve("Ignored hits")->setVisible(false);
	bench.clickOnLastCross();
	CHECK_EQUAL(settings.count, 3);
}

TEST(window, "a click on a cross shows the pad setting that ignored the hit")
{
	WindowBench bench;
	bench.getCurve("Ignored hits")->setVisible(true);
	const Slot::Ptr pSlot = bench.pSlots->selectionModel()->selectedIndexes().front().data(SlotItemModel::SLOT_ROLE).value<Slot::Ptr>();
	HiHatPedalElement& rPedal = getPedal(pSlot);
	const QComboBox* pType = bench.pWindow->findChild<QComboBox*>("comboBoxPadSettingsType");

	for (int padType : {Pad::RIDE, Pad::HIHAT})
	{
		// The open hi-hat is converted to a ride: its own setting must be shown
		bench.send(0xB9, 4, padType==Pad::HIHAT?0:127);
		pSlot->getPads()[padType]->ghostVelocityLimit->set(20);
		bench.send(0x99, inputNote(padType), 10);
		bench.clickOnLastCross();
		CHECK_EQUAL(pType->currentText().toStdString(), std::string("Ghost Notes"));
		CHECK_EQUAL(bench.getSelectedPadSetting().toStdString(), Pad::getName(Pad::Type(padType)).toStdString());
	}

	rPedal.isCancelHitWhileOpen->set(true);
	rPedal.cancelOpenHitThreshold->set(80);
	rPedal.cancelOpenHitVelocity->set(50);
	bench.send(0x99, NOTE_HIHAT_EDGE, 40);
	bench.clickOnLastCross();
	CHECK_EQUAL(pType->currentText().toStdString(), std::string("Foot Splash Cancel"));
	CHECK_EQUAL(bench.getSelectedPadSetting().toStdString(), std::string("Cancel while open"));

	bench.send(0xB9, 4, 127);
	rPedal.isFootCancelAfterPedalHit->set(true);
	rPedal.footCancelAfterPedalHitMaskTime->set(200);
	rPedal.footCancelAfterPedalHitVelocity->set(60);
	bench.send(0x99, inputNote(Pad::HIHAT_PEDAL), 90);
	bench.send(0x99, NOTE_HIHAT_EDGE, 45);
	bench.clickOnLastCross();
	CHECK_EQUAL(bench.getSelectedPadSetting().toStdString(), std::string("Foot splash cancel after a pedal hit"));

	rPedal.isFootCancelAfterPedalHit->set(false);
	rPedal.isFootCancel->set(true);
	rPedal.footCancelClosingSpeed->set(-1);
	rPedal.footCancelPos->set(127);
	rPedal.footCancelPosDiff->set(0);
	rPedal.footCancelMaskTime->set(200);
	rPedal.footCancelVelocity->set(100);
	for (int position=100; position>=0; position-=20)
	{
		bench.send(0xB9, 4, 127-position);
	}
	const int count = bench.getCurveSize("Ignored hits");
	bench.send(0x99, NOTE_HIHAT_EDGE, 35);
	CHECK_EQUAL(bench.getCurveSize("Ignored hits"), count+1);
	bench.clickOnLastCross();
	CHECK_EQUAL(bench.getSelectedPadSetting().toStdString(), std::string("Foot splash cancel from control speed"));
}

#ifdef _WIN32
TEST(window, "global shortcuts")
{
	GlobalShortcuts shortcuts;
	std::vector<int> activated;
	QObject::connect(&shortcuts, &GlobalShortcuts::activated, [&activated](int id) {activated.push_back(id);});

	CHECK(!shortcuts.setShortcut(0, QKeySequence("A")).isEmpty()); // Would block this key in all the applications
	CHECK(!shortcuts.setShortcut(0, QKeySequence("Ctrl+Tab")).isEmpty());
	CHECK(shortcuts.setShortcut(0, QKeySequence()).isEmpty());

	const QKeySequence shortcut("Ctrl+Alt+Shift+F23");
	CHECK(shortcuts.setShortcut(7, shortcut).isEmpty());
	CHECK(!shortcuts.setShortcut(8, shortcut).isEmpty()); // Already used

	PostThreadMessageW(GetCurrentThreadId(), WM_HOTKEY, 7, 0);
	PostThreadMessageW(GetCurrentThreadId(), WM_HOTKEY, 8, 0);
	WindowBench::wait(50);
	CHECK_EQUAL(activated, std::vector<int>{7});

	CHECK(shortcuts.setShortcut(7, QKeySequence()).isEmpty());
	CHECK(shortcuts.setShortcut(8, shortcut).isEmpty()); // Free again
}

TEST(window, "a global shortcut changes the slot")
{
	WindowBench bench(QKeySequence("Ctrl+Alt+Shift+F22"));
	for (int slot : {1, 0})
	{
		PostThreadMessageW(GetCurrentThreadId(), WM_HOTKEY, Settings::SHORTCUT_NEXT_SLOT, 0);
		bench.wait(50);
		CHECK_EQUAL(bench.getSelectedSlot(), slot);
	}
}
#endif
