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

#include "CommandLine.h"
#include "Test.h"
#include "YargReplay.h"
#include "YargScores.h"
#include "Bench.h"
#include "BeatCurve.h"
#include "DockIcons.h"
#include "DoubleHitLearnDlg.h"
#include "MinimumVelocityLearnDlg.h"
#include "ForceLearnDlg.h"
#include "SoundDelayLearnDlg.h"
#include "LearnScore.h"
#include "HiHatLearnDrummer.h"
#include "EProPlot.h"
#include "Export.h"
#include "ExportDlg.h"
#include "ExportVisit.h"
#include "ZipReader.h"
#include "Exercises.h"
#include "ExerciseReportView.h"
#include "ExerciseStatsWidget.h"
#include "HistoryDlg.h"
#include "ObjectiveDlg.h"
#include "ExercisesWidget.h"
#include "ExerciseTree.h"
#include "DrumSoundsMenu.h"
#include "OpusFile.h"
#include "FakeAudioOutput.h"
#include "FakeLilypond.h"
#include "GlobalShortcuts.h"
#include "GroupFrame.h"
#include "Guide.h"
#include "GuideBubble.h"
#include "GuideMarker.h"
#include "GuideTarget.h"
#include "DrumKitItemModel.h"
#include "HitGraphWidget.h"
#include "HitHistoryItemModel.h"
#include "HitSearchWidget.h"
#include "MidiSession.h"
#include "TriggerItemModel.h"
#include "Icons.h"
#include "MainWindow.h"
#include "Theme.h"
#include "Metronome.h"
#include "MixerWidget.h"
#include "ClickPatternWidget.h"
#include "EProPlotCurve.h"
#include "BeatCurve.h"
#include "HiHatPositionCurve.h"
#include "PadMonitor.h"
#include "ParamItemProxyModel.h"
#include "TimeSpinBox.h"
#include "TimeBar.h"
#include "TimeIndex.h"
#include "MetronomeSoundsDlg.h"
#include "MetronomeWidget.h"
#include "LyricsWindow.h"
#include "MusicKey.h"
#include "Rehearsal.h"
#include "RehearsalView.h"
#include "MidiDevicesWidget.h"
#include "FakeHistory.h"
#include "PatternsWidget.h"
#include "PlayerChoice.h"
#include "PictureDlg.h"
#include "PlayerDialogs.h"
#include "Players.h"
#include "PlayersPage.h"
#include "RankingWidget.h"
#include "Songs.h"
#include "SongCards.h"
#include "SongPreview.h"
#include "SongTags.h"
#include "SongsWidget.h"
#include "VolumeField.h"
#include "WeekWidget.h"
#include "ChartView.h"
#include "OutputMeter.h"
#include "PadHistory.h"
#include "SongBarStrip.h"
#include "SongWidget.h"
#include "TabShape.h"
#include "TimingWidget.h"
#include "PortMidiLibrary.h"
#include "Lilypond.h"
#include "LilypondDlg.h"
#include "ScoreView.h"
#include "ScoreWindow.h"
#include "SongResult.h"
#include "RealSoundProgram.h"
#include "Settings.h"
#include "SettingsDlg.h"
#include "SlotItemModel.h"
#include "SlotListView.h"
#include "SlotOverlay.h"
#include "SlotTemplate.h"
#include "Parameter.h"
#include "TreeViewParameters.h"
#include "TriggerConfig.h"
#include "TriggerTableView.h"
#include "UserSettings.h"
#include "DrumSamples.h"
#include "YargCareerFile.h"
#include "YargCareerParts.h"
#include "YargCareers.h"
#include "YargCareersWidget.h"
#include "YargExerciseDlg.h"
#include "YargExercisesPage.h"
#include "YargExerciseViews.h"
#include "YargListener.h"
#include "ZipWriter.h"

#include <QtCore/QDir>
#include <QtGui/QBackingStore>
#include <QtGui/QTextDocumentFragment>
#include <QtCore/QElapsedTimer>
#include <QtCore/QMimeData>
#include <QtCore/QUrl>
#include <QtGui/QDropEvent>
#include <QtGui/QWindow>
#include <QtCore/QFile>
#include <QtCore/QJsonArray>
#include <QtCore/QJsonDocument>
#include <QtCore/QJsonObject>
#include <QtCore/QSettings>
#include <QtCore/QTemporaryDir>
#include <QtCore/QTimer>
#include <QtGui/QAction>
#include <QtGui/QImage>
#include <QtGui/QKeyEvent>
#include <QtGui/QMouseEvent>
#include <QtWidgets/QWidgetAction>
#include <QtGui/QShortcut>
#include <QtGui/QPainter>
#include <QtGui/QUndoStack>
#include <QtGui/QWheelEvent>
#include <QtNetwork/QTcpServer>
#include <QtNetwork/QNetworkAccessManager>
#include <QtNetwork/QNetworkProxy>
#include <QtNetwork/QNetworkReply>
#include <QtNetwork/QUdpSocket>
#include <QtCore/QThread>
#include <QtSvg/QSvgRenderer>
#include <QtGui/QStyleHints>
#include <QtWidgets/QApplication>
#include <QtWidgets/QCheckBox>
#include <QtWidgets/QDialogButtonBox>
#include <QtWidgets/QComboBox>
#include <QtWidgets/QDockWidget>
#include <QtWidgets/QLabel>
#include <QtWidgets/QLayout>
#include <QtWidgets/QProxyStyle>
#include <QtWidgets/QLineEdit>
#include <QtWidgets/QListWidget>
#include <QtWidgets/QPlainTextEdit>
#include <QtWidgets/QMainWindow>
#include <QtWidgets/QMenu>
#include <QtWidgets/QMenuBar>
#include <QtWidgets/QMessageBox>
#include <QtWidgets/QProgressBar>
#include <QtWidgets/QPushButton>
#include <QtWidgets/QDoubleSpinBox>
#include <QtWidgets/QTextBrowser>
#include <QtGui/QTextDocumentFragment>
#include <QtWidgets/QToolButton>
#include <QtWidgets/QToolTip>
#include <QtWidgets/QTreeWidgetItemIterator>
#include <QtWidgets/QScrollBar>
#include <QtWidgets/QSlider>
#include <QtWidgets/QTableView>
#include <QtWidgets/QTabWidget>
#include <QtWidgets/QRadioButton>
#include <QtWidgets/QSpinBox>
#include <QtWidgets/QTabBar>
#include <QtWidgets/QToolBar>
#include <QtWidgets/QTreeWidget>
#include <QtWidgets/QTableWidget>

#include <qwt_plot_marker.h>
#include <qwt_scale_draw.h>
#include <qwt_scale_widget.h>
#include <qwt_plot_curve.h>
#include <qwt_scale_map.h>
#include <qwt_text.h>

#include <boost/iostreams/copy.hpp>
#include <boost/iostreams/device/back_inserter.hpp>
#include <boost/iostreams/filter/zlib.hpp>
#include <boost/iostreams/filtering_stream.hpp>

#include <set>
#include <chrono>
#include <cstring>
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

/// Without the links
static QString toPlain(const QLabel* pLabel) {return QTextDocumentFragment::fromHtml(pLabel->text()).toPlainText().replace(QChar(0x2028), '\n').replace(QChar(0xA0), ' ');}

static void clickOn(QWidget* pWidget, const QPoint& position)
{
	for (QEvent::Type type : {QEvent::MouseButtonPress, QEvent::MouseButtonRelease})
	{
		QMouseEvent event(type, position, pWidget->mapToGlobal(position), Qt::LeftButton, type==QEvent::MouseButtonPress ? Qt::LeftButton : Qt::NoButton, Qt::NoModifier);
		QApplication::sendEvent(pWidget, &event);
	}
}

/// Something opens a menu. @return Names of its actions, the chosen one is triggered
static QStringList useMenu(const std::function<void()>& open, const QString& action=QString())
{
	QStringList actions;
	QTimer timer;
	QElapsedTimer clock;
	clock.start();
	bool bDone = false;
	QObject::connect(&timer, &QTimer::timeout, &timer, [&]()
	{
		QMenu* pMenu = qobject_cast<QMenu*>(QApplication::activePopupWidget());
		if (pMenu && !bDone)
		{
			bDone = true;
			for (QAction* pAction : pMenu->actions())
			{
				actions << (pAction->objectName().isEmpty() ? pAction->text() : pAction->objectName());
			}
			pMenu->close();
			for (QAction* pAction : pMenu->actions())
			{
				if (!action.isEmpty() && pAction->objectName()==action)
				{
					pAction->trigger();
				}
			}
		}
	});
	timer.start(10);
	open();
	while (!bDone && clock.elapsed()<2000)
	{
		QApplication::processEvents(QEventLoop::AllEvents, 10);
	}
	return actions;
}

/**
 * The real window with two slots, started on the fake midi devices.
 */
class WindowBench
{
public:
	/**
	 * @param nextSlotShortcut Taken from the whole computer while the window exists
	 * @param bKeepMetronome Settings of the previous window
	 * @param bKeepCurves Curves displayed in the previous window
	 * @param bKeepExercises List of the previous window
	 */
	/// File of "My Scores", beside the copy of the pack
	static QString getScoresPath()
	{
		return QFileInfo(QSettings().value("ExerciseList/Copy").toString()).dir().filePath("my-scores.exercisepack");
	}

	explicit WindowBench(const QKeySequence& nextSlotShortcut=QKeySequence(), bool bKeepMetronome=false, bool bKeepCurves=false, bool bKeepExercises=false)
	{
		if (!bKeepExercises)
		{
			QSettings().remove("ExerciseList/Modified");
			QFile::remove(QSettings().value("StatisticsFile").toString());
			QFile::remove(getScoresPath());
			for (const char* szKey : {"Player", "PlayersAsk", "PlayersAskPause", "PlayersRanking", "PlayersQuestionAnswered", "PlayersGuest"})
			{
				QSettings().remove(szKey);
			}
		}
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
		QSettings().setValue("YargDir", "");
		QSettings().setValue("RecordingDir", _dir.filePath("recordings"));
		QSettings().remove("OpenedSessionDir");
		QSettings().setValue("BeatOffset", 0);
		QSettings().remove("ContinuousScrolling");
		QSettings().remove("SongRhythms");
		QSettings().remove("SongSections");
		if (!bKeepMetronome)
		{
			QSettings().remove("Metronome");
		}
		if (!bKeepCurves)
		{
			QSettings().remove("GraphCurves");
		}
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
		pWindow->resize(1280, 960); // Enough space for the lanes of the graph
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

	/**
	 * @return State of the action before the click, -1 if it does not exist
	 */
	int clickInGraphMenu(const QString& text)
	{
		int state = -1;
		QTimer::singleShot(50, [&]()
		{
			QMenu* pMenu = qobject_cast<QMenu*>(QApplication::activePopupWidget());
			for (QAction* pAction : pMenu ? pMenu->actions() : QList<QAction*>())
			{
				if (pAction->text()==text)
				{
					state = pAction->isChecked();
					pAction->trigger();
				}
			}
			if (pMenu)
			{
				pMenu->close();
			}
		});
		EProPlot* pPlot = pWindow->findChild<EProPlot*>();
		const QPoint position(300, 60);
		QMouseEvent event(QEvent::MouseButtonPress, position, pPlot->mapToGlobal(position), Qt::RightButton, Qt::RightButton, Qt::NoModifier);
		QApplication::sendEvent(pPlot, &event);
		return state;
	}

	void send(int status, int data1, int data2)
	{
		FakePortMidi::input.push_back(FakePortMidi::Message{0, status, data1, data2});
		wait(15);
		for (int i=0; i<200 && !FakePortMidi::input.empty(); ++i) // Windows can read the messages every 16 ms, and later if the computer is busy
		{
			wait(5);
		}
		wait(5); // What the hit does can be queued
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

	/// @param szState Text of the button before the click
	void clickOnRun(const char* szState)
	{
		QPushButton* pButton = pWindow->findChild<QPushButton*>("pushButtonRun");
		CHECK_EQUAL(pButton->text().toStdString(), std::string(szState));
		pButton->click();
	}

	void sendMouse(QEvent::Type type, const QPoint& position)
	{
		QWidget* pCanvas = pWindow->findChild<EProPlot*>()->canvas();
		QMouseEvent event(type, position, pCanvas->mapToGlobal(position), Qt::LeftButton, type==QEvent::MouseButtonPress?Qt::LeftButton:Qt::NoButton, Qt::NoModifier);
		QApplication::sendEvent(pCanvas, &event);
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
		pPlot->updateLayout();
		QPointF hit;
		CHECK(dynamic_cast<const EProPlotCurve*>(getCurve("Ignored hits"))->toPixel(getCurveSize("Ignored hits")-1, hit));
		const QPoint position = offset+hit.toPoint();
		sendMouse(QEvent::MouseButtonPress, position);
		sendMouse(QEvent::MouseButtonRelease, position+move);
		wait(30);
	}

	QString getSelectedPadSetting() const
	{
		return pWindow->findChild<TreeViewParameters*>("treeViewPadSettings")->currentIndex().data().toString();
	}

	DrumKitMidiMap* getKit() {return &_kit;}

	std::unique_ptr<MainWindow>	pWindow;
	SlotListView*				pSlots;

private:
	QTemporaryDir _dir;
	DrumKitMidiMap _kit = createKit();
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
	bench.send(0xB9, 4, 0); // Open hi-hat
	for (int velocity : {100, 10, 100, 10})
	{
		bench.send(0x99, NOTE_HIHAT_EDGE, velocity);
	}
	bench.pWindow->findChild<QAction*>("actionReplay_Session")->trigger();
	bench.takeNotes();
	CHECK_EQUAL(bench.getCurveSize("Hi-hat"), 4);
	CHECK_EQUAL(bench.getCurveSize("Ignored hits"), 0);

	const Slot::Ptr pSlot = bench.pSlots->selectionModel()->selectedIndexes().front().data(SlotItemModel::SLOT_ROLE).value<Slot::Ptr>();
	getPedal(pSlot).isCancelHitWhileOpen->set(true);
	getPedal(pSlot).cancelOpenHitThreshold->set(80);
	getPedal(pSlot).cancelOpenHitVelocity->set(50);
	for (QSpinBox* pSpinBox : bench.pWindow->findChildren<QSpinBox*>())
	{
		if (pSpinBox->toolTip().startsWith("Midi input buffer"))
		{
			pSpinBox->setValue(5);
		}
	}
	bench.wait(250);
	CHECK_EQUAL(bench.getCurveSize("Hi-hat"), 2);
	CHECK_EQUAL(bench.getCurveSize("Ignored hits"), 2);
	CHECK(FakePortMidi::output.empty());
}

TEST(window, "a session is opened when its file is dropped on the window")
{
	WindowBench bench;
	bench.send(0x99, inputNote(Pad::SNARE), 100);
	const QTemporaryDir dir;
	{
		QFile file(dir.filePath("My session.CSV"));
		CHECK(file.open(QIODevice::WriteOnly));
		file.write(("time_ms,status,data1,data2\n10,153,"+std::to_string(inputNote(Pad::RIDE))+",100\n900,153,"+std::to_string(inputNote(Pad::RIDE))+",100\n").c_str());
	}

	// On a widget of the window, like with the mouse
	QWidget* pTarget = bench.pWindow->findChild<EProPlot*>()->canvas();
	const auto drop = [&](const QString& name)
	{
		QMimeData data;
		data.setUrls({QUrl::fromLocalFile(dir.filePath("notes.txt")), QUrl::fromLocalFile(dir.filePath(name))});
		QDragEnterEvent enter(QPoint(10, 10), Qt::CopyAction|Qt::MoveAction, &data, Qt::LeftButton, Qt::NoModifier);
		enter.ignore();
		QApplication::sendEvent(pTarget, &enter);
		if (enter.isAccepted())
		{
			QDropEvent event(QPointF(10, 10), Qt::CopyAction|Qt::MoveAction, &data, Qt::LeftButton, Qt::NoModifier);
			QApplication::sendEvent(bench.pWindow.get(), &event);
			CHECK_EQUAL(int(event.dropAction()), int(Qt::CopyAction));
		}
		bench.wait(30);
		return enter.isAccepted();
	};
	CHECK(!drop("other.txt"));
	CHECK_EQUAL(bench.getCurveSize("Ride"), 0);
	CHECK(drop("My session.CSV"));
	CHECK_EQUAL(bench.getCurveSize("Ride"), 2);
	CHECK_EQUAL(bench.getCurveSize("Snare"), 0);
	CHECK_EQUAL(bench.pWindow->findChild<QPushButton*>("pushButtonRun")->text().toStdString(), std::string("Start"));

	// The session that was played is not lost
	const QDir recordings(QSettings().value("RecordingDir").toString());
	CHECK_EQUAL(int(recordings.entryList(QStringList("auto-*.csv")).size()), 1);
}

TEST(window, "the sessions are recorded automatically")
{
	QTemporaryDir recordings;
	const QDir dir(recordings.path());
	const auto getFiles = [&]() {return dir.entryList(QStringList("*.csv"), QDir::Files, QDir::Name);};
	const auto getHitCount = [&](const QString& name)
	{
		MidiSession session;
		CHECK(session.load(dir.filePath(name)).isEmpty());
		return int(session.getHitCount());
	};

	// The oldest automatic recordings are deleted, not the files of the user
	QStringList old;
	for (int i=0; i<MidiSession::MAX_RECORDINGS; ++i)
	{
		old << QString("auto-20200101-0000%1.csv").arg(i, 2, 10, QChar('0'));
	}
	const QStringList others = QStringList() << "auto-20190101-000000-ligneD.csv" << "session-20190101-0000.csv";
	for (const QString& name : old+others)
	{
		QFile file(dir.filePath(name));
		CHECK(file.open(QIODevice::WriteOnly));
	}

	QString name;
	{
		WindowBench bench;
		QSettings().setValue("RecordingDir", recordings.path());

		// Only a move of the pedal
		bench.send(0xB9, 4, 60);
		bench.clickOnRun("Running");
		CHECK_EQUAL(int(getFiles().size()), int((old+others).size()));

		bench.clickOnRun("Start");
		bench.wait(30);
		for (int i=0; i<3; ++i)
		{
			bench.send(0x99, inputNote(Pad::SNARE), 100);
		}
		bench.clickOnRun("Running");
		const QStringList files = getFiles();
		CHECK_EQUAL(int(files.size()), int((old+others).size())); // One more, one less
		CHECK(!files.contains(old[0]));
		CHECK(files.contains(old[1]) && files.contains(others[0]) && files.contains(others[1]));
		for (const QString& file : files)
		{
			name = (old+others).contains(file) ? name : file;
		}
		CHECK(!name.isEmpty());
		CHECK_EQUAL(getHitCount(name), 3);

		// Another session
		bench.clickOnRun("Start");
		bench.wait(1100); // The name contains the seconds
		bench.send(0x99, inputNote(Pad::SNARE), 100);
		CHECK_EQUAL(int(getFiles().size()), int(files.size()));
		CHECK(getFiles().contains(old[1]));
	}

	// The window is closed without Stop
	const QStringList files = getFiles();
	CHECK(!files.contains(old[1]));
	CHECK(files.contains(name));
	QString last;
	for (const QString& file : files)
	{
		last = (old+others).contains(file) || file==name ? last : file;
	}
	CHECK_EQUAL(getHitCount(last), 1);
}

TEST(window, "offset of the beats in the graph")
{
	QwtPlot plot;
	BeatCurve* pBeats = new BeatCurve("Beats", QColor(Qt::white), &plot);
	pBeats->addBeat(100, 0);
	QwtScaleMap map;
	map.setScaleInterval(0, 200);
	map.setPaintInterval(0, 200);
	for (int offset : {0, -30, 45})
	{
		pBeats->setOffset(offset);
		QImage image(200, 20, QImage::Format_RGB32);
		image.fill(Qt::black);
		QPainter painter(&image);
		pBeats->draw(&painter, map, map, QRectF(0, 0, 200, 20));
		painter.end();
		int lit = -1;
		for (int x=0; x<image.width(); ++x)
		{
			lit = image.pixelColor(x, 10).value()>100?x:lit;
		}
		CHECK(std::abs(lit-(100+offset))<=1);
	}
	CHECK_EQUAL(pBeats->sample(0).x(), 100.);
}

TEST(window, "the songs and beats of YARG in the graph, also in a replay")
{
	const QTemporaryDir dir;
	CHECK(QDir(dir.path()).mkdir("release"));
	QFile songFile(dir.filePath("release/currentSong.txt"));
	CHECK(songFile.open(QIODevice::WriteOnly));
	songFile.write("My Song\nMy Band\nAlbum");
	songFile.close();
	YargListener::defaultDirectory = dir.filePath("missing");
	YargListener::listenAddress = QHostAddress::LocalHost;
	YargListener::listenPort = 0;
	const QString BEATS = "Songs and beats (YARG)";
	WindowBench bench;
	const YargListener* pListener = bench.pWindow->findChild<YargListener*>();
	QUdpSocket yarg;
	const auto sendBeat = [&](int type)
	{
		QByteArray datagram(66, 0);
		datagram.replace(0, 4, "GRAY");
		datagram[4] = 5;
		datagram[6] = 2;
		datagram[7] = 1;
		datagram[40] = char(type);
		yarg.writeDatagram(datagram, QHostAddress::LocalHost, pListener->getPort());
		bench.wait(70);
	};

	// The folder is not the default one
	Test::isDialogExpected() = true;
	std::string result;
	QTimer timer;
	QObject::connect(&timer, &QTimer::timeout, [&]()
	{
		if (SettingsDlg* pDialog = qobject_cast<SettingsDlg*>(QApplication::activeModalWidget()))
		{
			timer.stop();
			QTreeWidget* pTree = pDialog->findChild<QTreeWidget*>("treeWidget");
			for (int i=0; i<pTree->topLevelItemCount(); ++i)
			{
				CHECK(!pTree->topLevelItem(i)->icon(0).isNull());
			}
			pTree->setCurrentItem(pTree->topLevelItem(SettingsDlg::SETTING_YARG));
			CHECK(pDialog->findChild<QWidget*>("pageYarg")->isVisible());
			const QLabel* pResult = pDialog->findChild<QLabel*>("labelYargDirResult");
			bench.wait(100);
			CHECK(pResult->text().startsWith("No file"));
			pDialog->findChild<QLineEdit*>("lineEditYargDir")->setText("\"" + QDir::toNativeSeparators(dir.path()) + "\" ");
			bench.wait(450);
			result = pResult->text().section('\n', 0, 0).toStdString();
			QSpinBox* pOffset = pDialog->findChild<QSpinBox*>("spinBoxBeatOffset");
			pOffset->setValue(-30);
			QWheelEvent wheelEvent(QPointF(5, 5), pOffset->mapToGlobal(QPointF(5, 5)), QPoint(), QPoint(0, 120), Qt::NoButton, Qt::NoModifier, Qt::NoScrollPhase, false);
			QApplication::sendEvent(pOffset, &wheelEvent);
			pDialog->reject();
		}
	});
	timer.start(5);
	bench.pWindow->findChild<QAction*>("actionSettings")->trigger();
	Test::isDialogExpected() = false;
	CHECK_EQUAL(result, std::string("YARG found, current song: My Song - My Band"));

	CHECK(!bench.getCurve(BEATS)->isVisible());
	CHECK(!pListener->isListening());
	bench.getCurve(BEATS)->setVisible(true);
	CHECK(pListener->isListening());

	sendBeat(3); // The song starts before the first hit
	bench.send(0x99, inputNote(Pad::SNARE), 100);
	sendBeat(0);
	sendBeat(3);
	bench.send(0x99, inputNote(Pad::SNARE), 100);
	sendBeat(1);
	CHECK_EQUAL(bench.getCurveSize(BEATS), 2);
	const double first = bench.getCurve(BEATS)->sample(0).x();
	const double second = bench.getCurve(BEATS)->sample(1).x();
	CHECK(first>=bench.getCurve("Snare")->sample(0).x() && first<bench.getCurve("Snare")->sample(1).x());

	const BeatCurve* pBeats = static_cast<BeatCurve*>(bench.getCurve(BEATS));
	CHECK_EQUAL(pBeats->getSongCount(), 1);
	CHECK_EQUAL(pBeats->getOffset(), -30); // The recorded times do not change
	CHECK_EQUAL(QSettings().value("BeatOffset").toInt(), -30);

	SongResult songResult;
	songResult.song = "My Song - My Band";
	songResult.percent = 97;
	songResult.rightCount = 97;
	songResult.noteCount = 100;
	emit const_cast<YargListener*>(pListener)->signalResult(songResult);
	CHECK_EQUAL(pBeats->getResultCount(), 1);
	CHECK_EQUAL(bench.pWindow->statusBar()->currentMessage().toStdString(), std::string("My Song - My Band: 97 %, 97 of 100 notes"));

	bench.pWindow->findChild<QAction*>("actionReplay_Session")->trigger();
	CHECK_EQUAL(pBeats->getSongCount(), 1);
	CHECK_EQUAL(pBeats->getSongName(0).toStdString(), std::string("My Song - My Band"));
	CHECK_EQUAL(pBeats->getResultCount(), 1);
	CHECK_EQUAL(pBeats->getResult(0).toStdString(), std::string("97 %, 97 of 100 notes")); // Not enough hits for the timing
	CHECK_EQUAL(bench.getCurveSize("Snare"), 2);
	CHECK_EQUAL(bench.getCurveSize(BEATS), 2);
	CHECK_EQUAL(bench.getCurve(BEATS)->sample(0).x(), first);
	CHECK_EQUAL(bench.getCurve(BEATS)->sample(1).x(), second);

	sendBeat(1); // The engine is stopped
	CHECK_EQUAL(bench.getCurveSize(BEATS), 2);

	// Start again in the middle of the song
	bench.clickOnRun("Start");
	bench.wait(100);
	CHECK_EQUAL(bench.getCurveSize(BEATS), 0);
	CHECK_EQUAL(pBeats->getSongCount(), 1);
	bench.getCurve(BEATS)->setVisible(false);
	CHECK(!pListener->isListening());
}

TEST(metronomewindow, "position of the metronome dock")
{
	struct Closer // The layout is saved when the window is closed
	{
		~Closer() {QSettings().remove("windowState");}
	} closer;
	QSettings().remove("windowState");
	{
		// First start: behind the slots
		WindowBench bench;
		QDockWidget* pDock = bench.pWindow->findChild<QDockWidget*>("dockWidgetMetronome");
		QDockWidget* pSlots = bench.pWindow->findChild<QDockWidget*>("dockWidgetSlots");
		CHECK(!pDock->isHidden());
		CHECK(bench.pWindow->tabifiedDockWidgets(pSlots).contains(pDock));
		CHECK(!pSlots->visibleRegion().isEmpty());
		CHECK(pDock->visibleRegion().isEmpty());
	}
	{
		// Layout of an older version, without this dock
		QMainWindow window;
		for (const char* szName : {"toolBar", "toolBarTime"})
		{
			window.addToolBar(szName)->setObjectName(szName);
		}
		QDockWidget* pPrevious = nullptr;
		for (const char* szName : {"dockWidgetUndo", "dockWidgetSlots", "dockWidgetPadSettings"})
		{
			QDockWidget* pDock = new QDockWidget(&window);
			pDock->setObjectName(szName);
			window.addDockWidget(Qt::LeftDockWidgetArea, pDock);
			if (QString(szName)=="dockWidgetSlots")
			{
				window.tabifyDockWidget(pPrevious, pDock);
			}
			pPrevious = pDock;
		}
		QSettings().setValue("windowState", window.saveState());
	}
	{
		WindowBench bench;
		QDockWidget* pDock = bench.pWindow->findChild<QDockWidget*>("dockWidgetMetronome");
		CHECK(!pDock->isHidden());
		CHECK(bench.pWindow->tabifiedDockWidgets(bench.pWindow->findChild<QDockWidget*>("dockWidgetSlots")).contains(pDock));
		CHECK(!bench.pWindow->findChild<QDockWidget*>("dockWidgetSlots")->visibleRegion().isEmpty());
		bench.pWindow->addDockWidget(Qt::RightDockWidgetArea, pDock);
		bench.wait(20);
		bench.pWindow->close();
	}
	{
		WindowBench bench;
		QDockWidget* pDock = bench.pWindow->findChild<QDockWidget*>("dockWidgetMetronome");
		CHECK_EQUAL(int(bench.pWindow->dockWidgetArea(pDock)), int(Qt::RightDockWidgetArea));
		CHECK(!pDock->visibleRegion().isEmpty());
		pDock->close();
		bench.pWindow->close();
	}
	WindowBench bench;
	CHECK(bench.pWindow->findChild<QDockWidget*>("dockWidgetMetronome")->isHidden());
}

TEST(window, "layout and top bar")
{
	FakeAudioOutput::Installer installer;
	struct Closer
	{
		~Closer() {QSettings().remove("windowState");}
	} closer;
	QSettings().remove("windowState");
	{
		WindowBench bench;
		MainWindow& window = *bench.pWindow;
		QDockWidget* pSlots = window.findChild<QDockWidget*>("dockWidgetSlots");
		QDockWidget* pPads = window.findChild<QDockWidget*>("dockWidgetPadSettings");

		// The graph uses the full height, the time bar is under it and the settings are on the right
		const auto getRect = [&](const QWidget* p) {return QRect(p->mapTo(&window, QPoint(0, 0)), p->size());};
		const QRect graph = getRect(window.findChild<EProPlot*>());
		const QRect timeBar = getRect(window.findChild<TimeBar*>());
		CHECK(timeBar.top()>=graph.bottom());
		CHECK(getRect(pSlots).left()>=graph.right());
		CHECK(getRect(pPads).left()>=graph.right());
		CHECK(getRect(pPads).top()>=getRect(pSlots).bottom());
		CHECK(window.findChild<QDockWidget*>("dockWidgetUndo")->isHidden());

		// The devices are only selected when the engine is stopped
		QToolBar* pToolBar = window.findChild<QToolBar*>("toolBar");
		QLabel* pDevices = pToolBar->findChild<QLabel*>("labelDevices");
		const auto isSelectable = [&]()
		{
			const QList<QComboBox*> comboBoxes = pToolBar->findChildren<QComboBox*>();
			CHECK_EQUAL(int(comboBoxes.size()), 2);
			CHECK_EQUAL(comboBoxes[0]->isHidden(), comboBoxes[1]->isHidden());
			return !comboBoxes[0]->isHidden();
		};
		CHECK(!isSelectable() && !pDevices->isHidden());
		CHECK(!pDevices->text().isEmpty());
		bench.clickOnRun("Running");
		CHECK(isSelectable() && pDevices->isHidden());
		bench.clickOnRun("Start");
		CHECK(!isSelectable());

		// Under the mouse the button tells what it does
		QPushButton* pRun = window.findChild<QPushButton*>("pushButtonRun");
		const int width = pRun->width();
		QEnterEvent enter(QPointF(5, 5), QPointF(5, 5), pRun->mapToGlobal(QPointF(5, 5)));
		QApplication::sendEvent(pRun, &enter);
		CHECK_EQUAL(pRun->text().toStdString(), std::string("Stop"));
		QEvent leave(QEvent::Leave);
		QApplication::sendEvent(pRun, &leave);
		CHECK_EQUAL(pRun->text().toStdString(), std::string("Running"));
		CHECK_EQUAL(pRun->width(), width);

		// The text stays readable when the theme changes
		const QPalette palette = QApplication::palette();
		for (const QColor& color : {QColor(Qt::white), QColor(Qt::black)})
		{
			QPalette other = palette;
			other.setColor(QPalette::WindowText, color);
			QApplication::setPalette(other);
			bench.wait(20);
			CHECK_EQUAL(pRun->palette().color(QPalette::ButtonText).name().toStdString(), color.name().toStdString());
		}
		QApplication::setPalette(palette);

		// Metronome
		Metronome* pMetronome = window.findChild<Metronome*>();
		QToolButton* pSummary = window.findChild<QToolButton*>("buttonMetronome");
		CHECK_EQUAL(pSummary->text().toStdString(), std::string("120 bpm  4/4"));
		window.findChild<MetronomeWidget*>()->findChild<QDoubleSpinBox*>("spinBoxBpm")->setValue(95);
		window.findChild<MetronomeWidget*>()->findChild<QSpinBox*>("spinBoxBeatCount")->setValue(3);
		CHECK_EQUAL(pSummary->text().toStdString(), std::string("95 bpm  3/4"));
		QDockWidget* pDock = window.findChild<QDockWidget*>("dockWidgetMetronome");
		CHECK(pDock->visibleRegion().isEmpty());
		pSummary->click();
		bench.wait(20);
		CHECK(!pDock->visibleRegion().isEmpty());
		window.findChild<QToolButton*>("buttonMetronomePlay")->click();
		CHECK(pMetronome->isRunning());
		window.findChild<QToolButton*>("buttonMetronomePlay")->click();
		CHECK(!pMetronome->isRunning());

		// Moved by the user, then saved
		window.addDockWidget(Qt::LeftDockWidgetArea, pSlots);
		pPads->hide();
		bench.wait(20);
		window.close();
	}
	WindowBench bench;
	QDockWidget* pSlots = bench.pWindow->findChild<QDockWidget*>("dockWidgetSlots");
	QDockWidget* pPads = bench.pWindow->findChild<QDockWidget*>("dockWidgetPadSettings");
	CHECK_EQUAL(int(bench.pWindow->dockWidgetArea(pSlots)), int(Qt::LeftDockWidgetArea));
	CHECK(pPads->isHidden());
	Metronome* pMetronome = bench.pWindow->findChild<Metronome*>();
	pMetronome->setRunning(true);
	bench.pWindow->findChild<QAction*>("actionDefaultLayout")->trigger();
	bench.wait(20);
	CHECK(pMetronome->isRunning());
	pMetronome->setRunning(false);
	CHECK_EQUAL(int(bench.pWindow->dockWidgetArea(pSlots)), int(Qt::RightDockWidgetArea));
	CHECK(!pPads->isHidden());
	CHECK(!pSlots->visibleRegion().isEmpty());
}

TEST(window, "the timing is not computed while the window is minimized")
{
	WindowBench bench;
	bench.pWindow->findChild<QDockWidget*>("dockWidgetTiming")->raise();
	bench.wait(50);
	TimingWidget* pTiming = bench.pWindow->findChild<TimingWidget*>();
	const QTimer* pTimer = pTiming->findChild<QTimer*>(QString(), Qt::FindDirectChildrenOnly);
	CHECK(pTiming->isVisible());
	bench.send(0x99, inputNote(Pad::SNARE), 100);
	bench.wait(20);
	CHECK(pTimer->isActive());
	pTiming->updateReport();
	CHECK(!pTimer->isActive());

	// The midi messages are read in the same thread: the hits are kept, and the result is updated when the window comes back
	bench.pWindow->showMinimized();
	bench.wait(50);
	bench.send(0x99, inputNote(Pad::SNARE), 100);
	bench.wait(20);
	CHECK(bench.pWindow->isMinimized() && !pTimer->isActive());
	bench.pWindow->showNormal();
	bench.wait(50);
	bench.send(0x99, inputNote(Pad::SNARE), 100);
	bench.wait(20);
	CHECK(pTimer->isActive());
}

#ifdef _WIN32
TEST(window, "Windows keeps the timers exact when the window is minimized or behind a game")
{
	// Since Windows 11 the drum kit would be read every 15 ms instead of every millisecond: the engine asks for exact timers
	const ULONG TIMERS = 0x4; // PROCESS_POWER_THROTTLING_IGNORE_TIMER_RESOLUTION
	PROCESS_POWER_THROTTLING_STATE state = {};
	state.Version = PROCESS_POWER_THROTTLING_CURRENT_VERSION;
	state.ControlMask = TIMERS;
	state.StateMask = TIMERS;
	if (!SetProcessInformation(GetCurrentProcess(), ProcessPowerThrottling, &state, sizeof(state)))
	{
		return; // Before Windows 11
	}
	WindowBench bench;
	state = {};
	state.Version = PROCESS_POWER_THROTTLING_CURRENT_VERSION;
	if (GetProcessInformation(GetCurrentProcess(), ProcessPowerThrottling, &state, sizeof(state)))
	{
		CHECK((state.ControlMask & TIMERS) && !(state.StateMask & TIMERS));
		CHECK((state.ControlMask & PROCESS_POWER_THROTTLING_EXECUTION_SPEED) && !(state.StateMask & PROCESS_POWER_THROTTLING_EXECUTION_SPEED)); // Not slowed down either
	}
}
#endif

/// The hits are read from the table of the dock
static QStringList getTimingRows(WindowBench& bench)
{
	bench.pWindow->findChild<TimingWidget*>()->updateReport();
	QStringList rows;
	const QTreeWidget* pTree = bench.pWindow->findChild<QTreeWidget*>("treeTiming");
	for (int i=0; i<pTree->topLevelItemCount(); ++i)
	{
		const QTreeWidgetItem* pItem = pTree->topLevelItem(i);
		rows << QString("%1: %2, %3").arg(pItem->text(0), pItem->text(1), pItem->text(2));
	}
	return rows;
}

TEST(metronomewindow, "sound delay computed with the average")
{
	WindowBench bench;
	const QTemporaryDir dir;
	const QString path = dir.filePath("delay.csv");
	{
		QFile file(path);
		CHECK(file.open(QIODevice::WriteOnly));
		QTextStream stream(&file);
		stream << "time_ms,status,data1,data2\n";
		for (int i=0; i<32; ++i)
		{
			// 34 ms late with the sound, later in the silent measures
			const int time = 1000+i*500;
			stream << time << ",253," << (i%4 ? 1 : 0)+(i>=20 ? 16 : 0)+(i==0 ? 32 : 0) << ",1\n";
			stream << time+(i>=20 ? 60 : i%2 ? 31 : 37) << ",153," << inputNote(Pad::SNARE) << ",100\n";
		}
	}
	QSpinBox* pDelay = bench.pWindow->findChild<QSpinBox*>("spinBoxDelay");
	QPushButton* pUseAverage = bench.pWindow->findChild<QPushButton*>("pushButtonDelay");
	pUseAverage->click(); // No hit
	CHECK_EQUAL(pDelay->value(), 0);

	pDelay->setValue(10);
	CHECK_EQUAL(bench.pWindow->findChild<MidiSession*>()->load(path).toStdString(), std::string());
	bench.pWindow->findChild<QAction*>("actionReplay_Session")->trigger();
	CHECK_EQUAL(getTimingRows(bench).join("|").toStdString(), std::string("With the sound: 20, 24 ms late|Silent measures: 12, 50 ms late|Snare: 32, 34 ms late"));
	for (int i=0; i<2; ++i)
	{
		pUseAverage->click();
		CHECK_EQUAL(pDelay->value(), 34); // The second time, nothing changes
	}
	CHECK_EQUAL(getTimingRows(bench).join("|").toStdString(), std::string("With the sound: 20, On the beat|Silent measures: 12, 26 ms late|Snare: 32, 10 ms late"));
	CHECK_EQUAL(QSettings().value("Metronome/Delay").toInt(), 34);
}

TEST(metronomewindow, "timing of the hits")
{
	WindowBench bench;
	MainWindow& window = *bench.pWindow;
	QLabel* pAverage = window.findChild<QLabel*>("labelTimingAverage");
	QLabel* pDetails = window.findChild<QLabel*>("labelTimingDetails");
	CHECK(pAverage->text()=="No result yet");
	CHECK(pDetails->text().contains("Ctrl+M"));

	// Session with a silent measure. The open hi-hat becomes a ride for the game, but it is still the hi-hat which is late
	const QTemporaryDir dir;
	const QString path = dir.filePath("session.csv");
	{
		QFile file(path);
		CHECK(file.open(QIODevice::WriteOnly));
		QTextStream stream(&file);
		stream << "time_ms,status,data1,data2\n";
		stream << "900,185,4,0\n"; // Open
		for (int i=0; i<8; ++i)
		{
			const int time = 1000+i*500;
			stream << time-20 << ",153," << inputNote(Pad::BASS_DRUM) << ",100\n";
			stream << time << ",253," << (i%4 ? 1 : 0)+(i>=4 ? 16 : 0)+(i==0 ? 32 : 0) << ",1\n";
			stream << time+30 << ",153," << NOTE_HIHAT_EDGE << ",100\n";
		}
	}
	MidiSession* pSession = window.findChild<MidiSession*>();
	CHECK_EQUAL(pSession->load(path).toStdString(), std::string());
	window.findChild<QAction*>("actionReplay_Session")->trigger();
	const QString expected = "With the sound: 8, 5 ms late|Silent measures: 8, 5 ms late|Hi-hat: 8, 30 ms late|Bass Drum: 8, 20 ms early";
	CHECK_EQUAL(getTimingRows(bench).join("|").toStdString(), expected.toStdString());
	CHECK(pAverage->text()=="5 ms late");
	CHECK(pDetails->text()=="Compared with each click of the metronome.");

	// The sound card plays the clicks 25 ms later: corrected at once, also in the saved sessions
	QSpinBox* pDelay = window.findChild<QSpinBox*>("spinBoxDelay");
	pDelay->setValue(25);
	CHECK(getTimingRows(bench).contains("Hi-hat: 8, 5 ms late")); // The dock is hidden
	CHECK_EQUAL(pAverage->text().toStdString(), std::string("20 ms early"));
	CHECK_EQUAL(QSettings().value("Metronome/Delay").toInt(), 25);

	// Not with the 8 hits of the measure with the sound, there are not enough of them
	window.findChild<QPushButton*>("pushButtonDelay")->click();
	CHECK_EQUAL(pDelay->value(), 25);
	pDelay->setValue(0);

	// A setting changes: same result, nothing is counted twice
	bench.pSlots->setCurrentIndex(bench.pSlots->model()->index(1, 0));
	bench.wait(200);
	CHECK_EQUAL(getTimingRows(bench).join("|").toStdString(), expected.toStdString());

	window.findChild<QPushButton*>("pushButtonTimingClear")->click();
	CHECK(getTimingRows(bench).isEmpty());

	// Real hits with the metronome, refreshed while playing if the dock is visible
	bench.clickOnRun("Start");
	bench.wait(30);
	FakeAudioOutput::Installer installer;
	QDockWidget* pDock = window.findChild<QDockWidget*>("dockWidgetTiming");
	pDock->raise();
	bench.wait(20);
	CHECK(!pDock->visibleRegion().isEmpty());
	Metronome* pMetronome = window.findChild<Metronome*>();
	pMetronome->setRunning(true);
	FakeAudioOutput::pInstance.load()->play(48000*2, PortMidiLibrary::now()); // The next 2 seconds
	QElapsedTimer clock;
	clock.start();
	for (int i=0; i<4; ++i)
	{
		bench.wait(std::max(0, 100+i*500-int(clock.elapsed()))); // On the clicks, without drifting
		bench.send(0x99, inputNote(Pad::SNARE), 100);
	}
	bench.wait(485);
	CHECK(pAverage->text().contains("ms") || pAverage->text()=="On the beat");
	CHECK(getTimingRows(bench).join("|").startsWith("Snare: 4, "));

	// New start of the engine. The metronome stops with it, but can be used alone
	bench.clickOnRun("Running");
	CHECK(!pMetronome->isRunning());
	bench.clickOnRun("Start");
	bench.wait(30);
	CHECK(getTimingRows(bench).isEmpty());
	CHECK(!pMetronome->isRunning());
	window.findChild<QCheckBox*>("checkBoxStopWithDrums")->click();
	pMetronome->setRunning(true);
	bench.clickOnRun("Running");
	CHECK(pMetronome->isRunning());
	pMetronome->setRunning(false);
	window.findChild<QCheckBox*>("checkBoxStopWithDrums")->click();
}

TEST(window, "the timing dock is added to the previous layout")
{
	// The selected tab is read in the tab bars of Qt, as the user sees it. The visible region and the place of a dock depend on the screen: a Mac without a screen has none
	const auto findTab = [](const MainWindow& window, const QDockWidget* pDock)
	{
		std::pair<QTabBar*, int> found(nullptr, -1);
		for (QTabBar* pBar : window.findChildren<QTabBar*>(QString(), Qt::FindDirectChildrenOnly))
		{
			for (int i=0; i<pBar->count(); ++i)
			{
				if (qvariant_cast<quintptr>(pBar->tabData(i))==reinterpret_cast<quintptr>(pDock))
				{
					found = {pBar, i}; // The last one: the tab bars of a previous layout are not removed yet
				}
			}
		}
		return found;
	};
	// "selected", or everything which helps to understand why it is not
	const auto getState = [&findTab](const MainWindow& window, const QDockWidget* pDock)
	{
		const std::pair<QTabBar*, int> tab = findTab(window, pDock);
		if (tab.first && tab.first->currentIndex()==tab.second)
		{
			return std::string("selected");
		}
		QString text = QString("%1 is not selected.").arg(pDock->objectName());
		for (const QTabBar* pBar : window.findChildren<QTabBar*>(QString(), Qt::FindDirectChildrenOnly))
		{
			QStringList tabs;
			for (int i=0; i<pBar->count(); ++i)
			{
				tabs << (i==pBar->currentIndex() ? "*" : "")+pBar->tabText(i);
			}
			text += QString(" Tabs%1: %2.").arg(pBar->isHidden() ? " (hidden)" : "", tabs.join(", "));
		}
		const QObjectList& children = window.children();
		for (const QDockWidget* pOther : window.findChildren<QDockWidget*>(QString(), Qt::FindDirectChildrenOnly))
		{
			const QRect rect = pOther->geometry();
			text += QString(" %1: %2%3child %4 of %5, %6,%7 %8x%9.").arg(pOther->objectName(), pOther->isHidden() ? "hidden, " : "", pOther->isFloating() ? "floating, " : "")
				.arg(children.indexOf(const_cast<QDockWidget*>(pOther))).arg(children.size()).arg(rect.x()).arg(rect.y()).arg(rect.width()).arg(rect.height());
		}
		return text.toStdString();
	};
	struct Closer
	{
		~Closer() {QSettings().remove("windowState"); QSettings().remove("windowDocks");}
	} closer;
	for (const char* szCurrent : {"dockWidgetSlots", "dockWidgetMetronome"})
	{
		QSettings().remove("windowState");
		QSettings().remove("windowDocks");
		{
			// Same layout without this dock, on the left
			WindowBench bench;
			MainWindow& window = *bench.pWindow;
			QDockWidget* pSlots = window.findChild<QDockWidget*>("dockWidgetSlots");
			QDockWidget* pMetronome = window.findChild<QDockWidget*>("dockWidgetMetronome");
			delete window.findChild<QDockWidget*>("dockWidgetTiming");
			window.addDockWidget(Qt::LeftDockWidgetArea, pSlots);
			window.tabifyDockWidget(pSlots, pMetronome);
			QDockWidget* pCurrent = window.findChild<QDockWidget*>(szCurrent);
			for (int i=0; i<50 && getState(window, pCurrent)!="selected"; ++i)
			{
				// The tabs are created when the window is laid out. Then as a click on the tab
				window.layout()->activate();
				bench.wait(20);
				const std::pair<QTabBar*, int> tab = findTab(window, pCurrent);
				if (tab.first)
				{
					tab.first->setCurrentIndex(tab.second);
				}
			}
			CHECK_EQUAL(getState(window, pCurrent), std::string("selected"));
			CHECK(getState(window, pCurrent==pSlots ? pMetronome : pSlots)!="selected");
			QSettings().setValue("windowState", window.saveState(1));
			QSettings().sync();
		}
		{
			WindowBench bench;
			MainWindow& window = *bench.pWindow;
			QDockWidget* pTiming = window.findChild<QDockWidget*>("dockWidgetTiming");
			QDockWidget* pCurrent = window.findChild<QDockWidget*>(szCurrent);
			CHECK_EQUAL(int(window.dockWidgetArea(pTiming)), int(Qt::LeftDockWidgetArea));
			CHECK(window.tabifiedDockWidgets(window.findChild<QDockWidget*>("dockWidgetSlots")).contains(pTiming));
			CHECK_EQUAL(getState(window, pCurrent), std::string("selected")); // The same tab is still selected, at once
			window.layout()->activate();
			bench.wait(40);
			CHECK_EQUAL(getState(window, pCurrent), std::string("selected")); // And when the window is laid out
			CHECK(getState(window, pTiming)!="selected");
			pTiming->close();
			window.close();
		}
		WindowBench bench; // Closed by the user
		CHECK(bench.pWindow->findChild<QDockWidget*>("dockWidgetTiming")->isHidden());
		CHECK_EQUAL(int(bench.pWindow->dockWidgetArea(bench.pWindow->findChild<QDockWidget*>("dockWidgetSlots"))), int(Qt::LeftDockWidgetArea));
	}
}

TEST(window, "geometry of the first start")
{
	const QSize size(1280, 800);
	CHECK(MainWindow::getFirstGeometry(size, QRect(0, 0, 1920, 1040)).size()==size);
	for (const QRect& available : {QRect(0, 0, 1920, 1040), QRect(0, 0, 1280, 672), QRect(-1280, 40, 1280, 672)})
	{
		const QRect geometry = MainWindow::getFirstGeometry(size, available);
		CHECK(available.contains(geometry.adjusted(0, 0, 16, 40))); // With its frame
	}
}

TEST(window, "color of the Start button")
{
	MidiDevicesWidget widget;
	widget.show();
	QPushButton* pRun = widget.findChild<QPushButton*>("pushButtonRun");
	const auto isGray = [&]() {return pRun->styleSheet().contains(widget.palette().color(QPalette::Disabled, QPalette::WindowText).name());};
	CHECK(!pRun->isEnabled() && isGray());
	const MidiDevice::List devices(1, MidiDevice("a", 0));
	widget.setMidiInDevices(devices);
	CHECK(!pRun->isEnabled() && isGray());
	widget.setMidiOutDevices(devices);
	CHECK(pRun->isEnabled() && !isGray());
}

TEST(window, "the last slot is selected at the next start")
{
	WindowBench bench;
	const auto restart = [&]()
	{
		bench.pWindow.reset();
		bench.pWindow.reset(new MainWindow());
		bench.pWindow->show();
		bench.pSlots = bench.pWindow->findChild<SlotListView*>("listViewSlots");
		bench.wait(20);
	};
	bench.send(0x99, NOTE_NEXT, 100);
	CHECK_EQUAL(bench.getSelectedSlot(), 1);
	CHECK_EQUAL(Settings().getLastSelectedSlotIndex(), 1);
	restart();
	CHECK_EQUAL(bench.getSelectedSlot(), 1);
	CHECK_EQUAL(bench.pSlots->currentIndex().row(), 1);

	// Moved with the keyboard, without a click before
	bench.pSlots->setFocus(Qt::TabFocusReason);
	for (QAction* pAction : bench.pSlots->actions())
	{
		if (pAction->text()=="Move Up")
		{
			pAction->trigger();
		}
	}
	CHECK_EQUAL(bench.getSelectedSlot(), 0);
	CHECK_EQUAL(Settings().getLastSelectedSlotIndex(), 0);
}

TEST(window, "the pads are gauges of the velocity")
{
	// The gauge stays a moment at the velocity, then goes down at the same speed for all the hits
	CHECK_EQUAL(PadMonitor::getLevel(100, 0), 100.f);
	CHECK_EQUAL(PadMonitor::getLevel(100, 80), 100.f);
	CHECK_EQUAL(PadMonitor::getLevel(100, 280), 36.5f);
	CHECK_EQUAL(PadMonitor::getLevel(127, 280), 63.5f);
	CHECK_EQUAL(PadMonitor::getLevel(100, 400), 0.f);
	CHECK(PadMonitor::getLevel(127, 470)>0 && PadMonitor::getLevel(127, 480)==0);
	CHECK(PadMonitor::getLevel(20, 140)>0 && PadMonitor::getLevel(20, 145)==0);
	CHECK_EQUAL(PadMonitor::getLevel(200, 0), 127.f); // Never over the top
	CHECK_EQUAL(PadMonitor::getLevel(0, 0), 0.f);

	// The small flash of a hit is short
	CHECK_EQUAL(PadMonitor::getFlash(0), 1.f);
	CHECK_EQUAL(PadMonitor::getFlash(60), 0.5f);
	CHECK_EQUAL(PadMonitor::getFlash(120), 0.f);
	CHECK_EQUAL(PadMonitor::getFlash(5000), 0.f);

	PadMonitor pads;
	pads.setCells({PadMonitor::Cell{"Snare", QColor(200, 0, 0)}, PadMonitor::Cell{"Tom", QColor(0, 0, 200)}});
	const auto isNear = [](const QColor& color, const QColor& other, int difference)
	{
		return std::abs(color.red()-other.red())<=difference && std::abs(color.green()-other.green())<=difference && std::abs(color.blue()-other.blue())<=difference;
	};
	pads.resize(200, 60);
	const QColor background = pads.palette().color(QPalette::Base);
	const QColor padColor(200, 0, 0);
	const QColor clipColor(235, 40, 40);
	const auto getColor = [&pads](int x, int y)
	{
		QImage image(pads.size(), QImage::Format_ARGB32_Premultiplied);
		image.fill(Qt::magenta);
		pads.render(&image);
		return image.pixelColor(x, y);
	};
	CHECK(getColor(50, 10)==background && getColor(50, 44)==background);
	CHECK_EQUAL(pads.getLevel(0), 0.f);

	// A hit fills its pad from the bottom up to its velocity: the half of the height here. The top is 127
	pads.hit(0, 64, padColor);
	CHECK_EQUAL(pads.getVelocity(0), 64);
	CHECK(pads.getLevel(0)>0 && pads.getLevel(0)<=64);
	CHECK(getColor(6, 24)==background); // Beside the texts
	const QColor flashColor = getColor(6, 34);
	CHECK(flashColor!=background && flashColor.red()>flashColor.green()+40); // Lighter at the hit: a small flash
	CHECK(getColor(50, 54)==padColor); // Its line stays under the gauge

	// After the flash, almost the color of the pad
	pads.hit(0, 100, padColor);
	WindowBench::wait(130);
	const QColor gaugeColor = getColor(6, 48);
	CHECK(gaugeColor!=background && isNear(gaugeColor, padColor, 45) && !isNear(gaugeColor, background, 100));
	CHECK(flashColor.lightness()>gaugeColor.lightness() && flashColor.green()>gaugeColor.green());
	CHECK(getColor(150, 44)==background && pads.getVelocity(1)==0); // Not the other pad

	// Another hit puts the gauge at once at its own velocity: lower, or higher
	pads.hit(0, 30, padColor);
	CHECK(pads.getVelocity(0)==30 && pads.getLevel(0)<=30);
	CHECK(!pads.isClipped(0) && getColor(50, 5)==background); // No red bar under 127
	pads.hit(0, 126, padColor);
	CHECK(!pads.isClipped(0) && getColor(50, 5)!=clipColor);
	pads.hit(0, 127, QColor(0, 0, 200)); // A note with its own color, as the open hi-hat
	CHECK(pads.getVelocity(0)==127 && pads.getLevel(0)>100);
	const QColor ownColor = getColor(6, 24);
	CHECK(ownColor.blue()>ownColor.red()+50 && ownColor.blue()>ownColor.green()+50);

	// 127 is the top: a red bar at the top of the pad, as when the sound is too loud on a mixing desk. A line separates it from the gauge
	CHECK(pads.isClipped(0) && !pads.isClipped(1));
	CHECK(getColor(50, 5)==clipColor && getColor(50, 7)==background && getColor(150, 5)==background);
	pads.hit(0, 50, padColor); // It stays with a softer hit, and after the gauge
	CHECK(pads.isClipped(0) && getColor(50, 5)==clipColor && pads.getVelocity(0)==50);

	// Then it goes down to the bottom
	const float level = pads.getLevel(0);
	for (int i=0; i<100 && pads.getLevel(0)>0; ++i)
	{
		WindowBench::wait(20);
	}
	CHECK(level>0 && pads.getLevel(0)==0 && pads.getVelocity(0)==0);
	CHECK(getColor(6, 34)==background && getColor(6, 24)==background);
	for (int i=0; i<200 && pads.isClipped(0); ++i)
	{
		WindowBench::wait(20);
	}
	CHECK(!pads.isClipped(0) && getColor(50, 5)==background);

	// Nothing moves while the pads are not seen: hidden, or in a minimized window. The midi messages are read in the same thread
	QWidget window;
	PadMonitor* pShown = new PadMonitor(&window);
	pShown->setCells(pads.getCells());
	const QTimer* pTimer = pShown->findChild<QTimer*>();
	pShown->hit(0, 100, padColor);
	CHECK(!pTimer->isActive() && pShown->getVelocity(0)==100); // Not shown yet
	window.show();
	WindowBench::wait(20);
	pShown->hit(0, 100, padColor);
	CHECK(pTimer->isActive());
	window.showMinimized();
	WindowBench::wait(50);
	pShown->hit(0, 100, padColor);
	CHECK(window.isMinimized() && !pTimer->isActive() && pShown->getVelocity(0)==100); // The last hit is known when the window comes back
	window.showNormal();
	WindowBench::wait(20);
	pShown->hit(0, 100, padColor);
	CHECK(pTimer->isActive());
	window.hide();
	CHECK(!pTimer->isActive());
	pShown->hit(0, 100, padColor);
	CHECK(!pTimer->isActive());
}

TEST(window, "time field")
{
	TimeSpinBox field;
	int changed = -1;
	QObject::connect(&field, &TimeSpinBox::signalValueChanged, [&](int time) {changed = time;});
	field.setMilliseconds(59*1000+250);
	CHECK_EQUAL(changed, 59250);
	field.setCurrentSection(QDateTimeEdit::SecondSection);
	field.stepBy(1); // The minutes follow
	CHECK_EQUAL(field.getMilliseconds(), 60250);
	CHECK_EQUAL(field.text().toStdString(), std::string("0:01:00.250"));
	field.setCurrentSection(QDateTimeEdit::MinuteSection);
	field.stepBy(-1);
	CHECK_EQUAL(changed, 250);
	field.stepBy(-1); // Not under 0
	CHECK_EQUAL(changed, 0);
}

TEST(metronomewindow, "metronome")
{
	FakeAudioOutput::Installer installer;
	const auto now = []() {return (long long)std::chrono::duration_cast<std::chrono::nanoseconds>(std::chrono::steady_clock::now().time_since_epoch()).count();};
	WindowBench bench;
	Metronome* pMetronome = bench.pWindow->findChild<Metronome*>();
	MetronomeWidget* pWidget = bench.pWindow->findChild<MetronomeWidget*>();
	QDockWidget* pDock = bench.pWindow->findChild<QDockWidget*>("dockWidgetMetronome");
	pDock->raise();
	bench.wait(20);
	CHECK(pWidget->isVisible());
	QPushButton* pButton = pWidget->findChild<QPushButton*>("pushButtonMetronome");
	QDoubleSpinBox* pBpm = pWidget->findChild<QDoubleSpinBox*>("spinBoxBpm");
	CHECK_EQUAL(pBpm->value(), 120.);

	// The wheel does not change a value
	QWheelEvent wheelEvent(QPointF(5, 5), pBpm->mapToGlobal(QPointF(5, 5)), QPoint(), QPoint(0, 120), Qt::NoButton, Qt::NoModifier, Qt::NoScrollPhase, false);
	QApplication::sendEvent(pBpm, &wheelEvent);
	CHECK_EQUAL(pBpm->value(), 120.);

	// Slider and buttons
	QSlider* pTempo = pWidget->findChild<QSlider*>("sliderBpm");
	QPushButton* pSlower = pWidget->findChild<QPushButton*>("pushButtonSlower");
	QPushButton* pFaster = pWidget->findChild<QPushButton*>("pushButtonFaster");
	CHECK_EQUAL(pTempo->value(), 120);
	pTempo->setValue(90);
	CHECK_EQUAL(pBpm->value(), 90.);
	pBpm->setValue(300); // Faster than the slider
	CHECK_EQUAL(pTempo->value(), pTempo->maximum());
	CHECK_EQUAL(pMetronome->getRhythm().bpm, 300.);
	pBpm->setValue(97.5); // Not rounded
	CHECK_EQUAL(pTempo->value(), 98);
	CHECK_EQUAL(pMetronome->getRhythm().bpm, 97.5);
	pSlower->click();
	CHECK_EQUAL(pMetronome->getRhythm().bpm, 92.5);
	pFaster->click();
	pFaster->click();
	CHECK_EQUAL(pMetronome->getRhythm().bpm, 102.5);
	pBpm->setValue(300); // Out of the slider
	CHECK_EQUAL(pMetronome->getRhythm().bpm, 300.);
	pFaster->click();
	CHECK_EQUAL(pMetronome->getRhythm().bpm, 305.);
	pBpm->setValue(22);
	pSlower->click();
	CHECK_EQUAL(pMetronome->getRhythm().bpm, double(Rhythm::MIN_BPM));
	QApplication::sendEvent(pTempo, &wheelEvent);
	CHECK_EQUAL(pMetronome->getRhythm().bpm, double(Rhythm::MIN_BPM));
	pBpm->setValue(150);
	CHECK_EQUAL(pTempo->value(), 150);
	CHECK_EQUAL(pBpm->text().toStdString(), std::string("150 bpm"));
	pWidget->findChild<QSpinBox*>("spinBoxBeatCount")->setValue(3);
	QComboBox* pDivision = pWidget->findChild<QComboBox*>("comboBoxDivision");
	pDivision->setCurrentIndex(1);
	emit pDivision->activated(1);
	pWidget->findChild<QSlider*>("sliderVolume")->setValue(-20);
	CHECK_EQUAL(pMetronome->getRhythm().getClicks().size(), size_t(6));
	CHECK_EQUAL(pMetronome->getRhythm().volume, -20);
	QCheckBox* pSound = pWidget->findChild<QCheckBox*>("checkBoxSound");
	CHECK(pSound->isChecked());
	pSound->click(); // The beats are still displayed in the graph
	CHECK(!pMetronome->getRhythm().bSound);
	CHECK(!pWidget->findChild<QSlider*>("sliderVolume")->isEnabled());

	pButton->click();
	CHECK(pMetronome->isRunning());
	bench.send(0x99, inputNote(Pad::SNARE), 100);
	FakeAudioOutput::pInstance.load()->play(48000, now()); // Clicks after 100, 300, 500, 700 and 900 ms
	bench.wait(20);
	CHECK_EQUAL(bench.getCurveSize("Metronome"), 5);
	CHECK(bench.getCurve("Metronome")->isVisible());
	const double first = bench.getCurve("Metronome")->sample(0).x();
	CHECK(std::abs(first-bench.getCurve("Snare")->sample(0).x()-115)<=20);
	CHECK(std::abs(bench.getCurve("Metronome")->sample(4).x()-first-800)<=1);
	bench.send(0x99, inputNote(Pad::SNARE), 100);
	CHECK_EQUAL(bench.getCurveSize("Songs and beats (YARG)"), 0);

	pButton->click();
	CHECK(!pMetronome->isRunning());
	bench.wait(50); // Closed in another thread
	CHECK(!FakeAudioOutput::pInstance);

	// Behind another dock or minimized: it goes on, and the shortcut works
	QAction* pAction = bench.pWindow->findChild<QAction*>("actionMetronome");
	CHECK_EQUAL(pAction->shortcut().toString().toStdString(), std::string("Ctrl+M"));
	pAction->trigger();
	CHECK(pButton->isChecked());
	CHECK_EQUAL(pButton->text().toStdString(), std::string("Stop"));
	bench.pWindow->findChild<QDockWidget*>("dockWidgetSlots")->raise();
	bench.wait(30);
	CHECK(pMetronome->isRunning());
	bench.pWindow->showMinimized();
	bench.wait(50);
	CHECK(pMetronome->isRunning());
	bench.pWindow->showNormal();
	bench.wait(50);
	pDock->close(); // The top bar has its own button
	CHECK(pMetronome->isRunning());
	QToolButton* pTopButton = bench.pWindow->findChild<QToolButton*>("buttonMetronomePlay");
	pTopButton->click();
	CHECK(!pMetronome->isRunning());
	CHECK(!pButton->isChecked());

	bench.pWindow->findChild<QAction*>("actionReplay_Session")->trigger();
	CHECK_EQUAL(bench.getCurveSize("Metronome"), 5);
	CHECK_EQUAL(bench.getCurve("Metronome")->sample(0).x(), first);
	CHECK_EQUAL(bench.getCurveSize("Snare"), 2);

	const Rhythm rhythm = Settings().getMetronomeRhythm(); // Next start
	CHECK_EQUAL(rhythm.bpm, 150.);
	CHECK_EQUAL(rhythm.basis, 1.);
	CHECK_EQUAL(rhythm.beatCount, 3);
	CHECK_EQUAL(rhythm.beatUnit, 4);
	CHECK_EQUAL(Settings().getMetronomePatterns().value("3/4").toString().toStdString(), std::string("(AC)(BC)(BC)"));
	CHECK_EQUAL(rhythm.volume, -20);
	CHECK(!rhythm.bSound);
}

TEST(metronomewindow, "pattern and sounds of the metronome")
{
	FakeAudioOutput::Installer installer;
	const QTemporaryDir dir;
	QFile text(dir.filePath("text.wav"));
	text.open(QIODevice::WriteOnly);
	text.write("This is not a sound");
	text.close();
	{
		WindowBench bench;
		Metronome* pMetronome = bench.pWindow->findChild<Metronome*>();
		MetronomeWidget* pWidget = bench.pWindow->findChild<MetronomeWidget*>();
		bench.pWindow->findChild<QDockWidget*>("dockWidgetMetronome")->raise();
		bench.wait(20);
		ClickPatternWidget* pPattern = pWidget->findChild<ClickPatternWidget*>("clickPattern");
		QSpinBox* pBeatCount = pWidget->findChild<QSpinBox*>("spinBoxBeatCount");
		QComboBox* pBeatUnit = pWidget->findChild<QComboBox*>("comboBoxBeatUnit");
		QComboBox* pBasis = pWidget->findChild<QComboBox*>("comboBoxBasis");
		QComboBox* pDivision = pWidget->findChild<QComboBox*>("comboBoxDivision");
		QLineEdit* pText = pWidget->findChild<QLineEdit*>("lineEditPattern");
		const auto getPattern = [&]() // The grid, the text and the metronome always say the same thing
		{
			const std::string pattern = pPattern->getPattern().toString();
			CHECK_EQUAL(pText->text().toStdString(), pattern);
			CHECK_EQUAL(pMetronome->getRhythm().getPattern().toString(), pattern);
			return pattern;
		};
		const auto sendMouse = [&](QEvent::Type type, const QPointF& position)
		{
			const Qt::MouseButton button = type==QEvent::MouseMove ? Qt::NoButton : Qt::LeftButton;
			QMouseEvent event(type, position, pPattern->mapToGlobal(position), button, type==QEvent::MouseButtonRelease ? Qt::NoButton : Qt::LeftButton, Qt::NoModifier);
			QApplication::sendEvent(pPattern, &event);
		};
		const auto click = [&](const QRect& rect)
		{
			sendMouse(QEvent::MouseButtonPress, QRectF(rect).center());
			sendMouse(QEvent::MouseButtonRelease, QRectF(rect).center());
		};
		CHECK_EQUAL(getPattern(), std::string("ABBB"));
		click(pPattern->getCellRect(1, 0, 2)); // C
		click(pPattern->getCellRect(3, 0, 1)); // The dot of the B: silent
		CHECK_EQUAL(getPattern(), std::string("ACB."));
		click(pPattern->getDivisionRect(2));
		click(pPattern->getDivisionRect(2));
		CHECK_EQUAL(getPattern(), std::string("AC(BCC)."));
		CHECK_EQUAL(pDivision->currentIndex(), -1);
		click(pPattern->getCellRect(2, 2, 3));
		CHECK_EQUAL(getPattern(), std::string("AC(BCD)."));
		click(pPattern->getDivisionRect(2)); // 4
		click(pPattern->getDivisionRect(2)); // 1
		CHECK_EQUAL(getPattern(), std::string("ACB."));
		CHECK_EQUAL(pDivision->currentIndex(), 0);

		// Several cells with the button down
		sendMouse(QEvent::MouseButtonPress, QRectF(pPattern->getCellRect(0, 0, 3)).center());
		for (int beat=1; beat<4; ++beat)
		{
			sendMouse(QEvent::MouseMove, QRectF(pPattern->getCellRect(beat, 0, 3)).center());
		}
		sendMouse(QEvent::MouseButtonRelease, QRectF(pPattern->getCellRect(3, 0, 3)).center());
		sendMouse(QEvent::MouseMove, QRectF(pPattern->getCellRect(0, 0, 0)).center());
		CHECK_EQUAL(getPattern(), std::string("DDDD"));

		// Text
		const auto type = [&](const char* szText)
		{
			pText->setText(szText);
			emit pText->editingFinished();
		};
		type("ab(xy)");
		CHECK_EQUAL(getPattern(), std::string("DDDD"));
		type("ac");
		CHECK_EQUAL(getPattern(), std::string("ACBB"));
		type("acb.aaa");
		CHECK_EQUAL(getPattern(), std::string("ACB."));

		// Each time signature keeps its own pattern
		pBeatCount->setValue(3);
		CHECK_EQUAL(getPattern(), std::string("ABB"));
		pBeatCount->setValue(4);
		CHECK_EQUAL(getPattern(), std::string("ACB."));

		// The basis follows the compound time signatures, but it can be changed
		CHECK_EQUAL(pBasis->currentText().toStdString(), std::string("1/4"));
		pBeatCount->setValue(6);
		CHECK_EQUAL(pBasis->currentText().toStdString(), std::string("1/4"));
		pBeatUnit->setCurrentText("8");
		CHECK_EQUAL(pBasis->currentText().toStdString(), std::string("1/4 dotted"));
		CHECK_EQUAL(pMetronome->getRhythm().getBeatLength(), 60./120/3);
		pBasis->setCurrentText("1/8");
		pBeatCount->setValue(9);
		CHECK_EQUAL(pBasis->currentText().toStdString(), std::string("1/8"));
		CHECK_EQUAL(pMetronome->getRhythm().getBeatLength(), 60./120);

		// Long measure: with a scroll bar, always inside the dock
		QDockWidget* pDock = bench.pWindow->findChild<QDockWidget*>("dockWidgetMetronome");
		const int width = pDock->width();
		pBeatUnit->setCurrentText("4");
		pBeatCount->setValue(31);
		CHECK_EQUAL(pBasis->currentText().toStdString(), std::string("1/4"));
		bench.wait(50);
		CHECK_EQUAL(getPattern(), "A"+std::string(30, 'B'));
		CHECK_EQUAL(pDock->width(), width);
		const QWidget* pViewport = pPattern->parentWidget();
		pBeatCount->setValue(64);
		bench.wait(50);
		CHECK_EQUAL(pDock->width(), width);
		CHECK(pPattern->width()>pViewport->width());
		CHECK(pViewport->height()>=pPattern->minimumSizeHint().height());
		CHECK(pPattern->rect().contains(pPattern->getDivisionRect(63)));
		pBeatCount->setValue(31);
		bench.wait(50);
		CHECK(pViewport->height()>=pPattern->minimumSizeHint().height());
		CHECK(pPattern->rect().contains(pPattern->getDivisionRect(30)));
		click(pPattern->getCellRect(9, 0, 0));
		CHECK_EQUAL(getPattern(), "A"+std::string(8, 'B')+"A"+std::string(21, 'B'));
		emit pPattern->signalDefault();
		CHECK_EQUAL(getPattern(), "A"+std::string(30, 'B'));
		pBeatCount->setValue(4);

		// Sounds
		pWidget->findChild<QPushButton*>("pushButtonSounds")->click();
		MetronomeSoundsDlg* pDlg = bench.pWindow->findChild<MetronomeSoundsDlg*>();
		CHECK(pDlg->isVisible() && !pDlg->isModal());
		pDlg->findChild<QSpinBox*>("spinBoxGainB")->setValue(-12);
		pDlg->findChild<QSpinBox*>("spinBoxFrequencyD")->setValue(440);
		pDlg->findChild<QComboBox*>("comboBoxShape")->setCurrentIndex(MetronomeSounds::SHAPE_SQUARE);
		pDlg->findChild<QSpinBox*>("spinBoxLength")->setValue(80);
		CHECK_EQUAL(pMetronome->getSounds().clicks[1].gain, -12);
		pDlg->setFile(0, text.fileName()); // Wrong file: nothing changes
		CHECK(pDlg->findChild<QLabel*>("labelError")->text().startsWith("text.wav: "));
		CHECK(pMetronome->getSounds().clicks[0].path.isEmpty());
		pDlg->close();
	}
	{
		WindowBench bench(QKeySequence(), true); // Next start
		const Metronome* pMetronome = bench.pWindow->findChild<Metronome*>();
		CHECK_EQUAL(pMetronome->getRhythm().pattern, std::string("ACB."));
		const MetronomeSounds& sounds = pMetronome->getSounds();
		CHECK_EQUAL(sounds.clicks[1].gain, -12);
		CHECK_EQUAL(sounds.clicks[3].frequency, 440);
		CHECK_EQUAL(sounds.shape, int(MetronomeSounds::SHAPE_SQUARE));
		CHECK_EQUAL(sounds.length, 80);
		bench.pWindow->findChild<MetronomeWidget*>()->findChild<QPushButton*>("pushButtonSounds")->click();
		QDialogButtonBox* pButtons = bench.pWindow->findChild<MetronomeSoundsDlg*>()->findChild<QDialogButtonBox*>();
		pButtons->button(QDialogButtonBox::RestoreDefaults)->click();
		CHECK_EQUAL(pMetronome->getSounds().clicks[1].gain, -3);
		CHECK_EQUAL(Settings().getMetronomeSounds().clicks[1].gain, -3);
	}
}

TEST(metronomewindow, "silent measures of the metronome")
{
	FakeAudioOutput::Installer installer;
	{
		WindowBench bench;
		Metronome* pMetronome = bench.pWindow->findChild<Metronome*>();
		MetronomeWidget* pWidget = bench.pWindow->findChild<MetronomeWidget*>();
		bench.pWindow->findChild<QDockWidget*>("dockWidgetMetronome")->raise();
		bench.wait(20);
		QComboBox* pMode = pWidget->findChild<QComboBox*>("comboBoxMuting");
		QSpinBox* pPlayed = pWidget->findChild<QSpinBox*>("spinBoxPlayed");
		QSpinBox* pMuted = pWidget->findChild<QSpinBox*>("spinBoxMuted");
		QSpinBox* pPercent = pWidget->findChild<QSpinBox*>("spinBoxPercent");
		CHECK_EQUAL(pMetronome->getRhythm().muting.mode, int(MeasureMuting::NEVER));
		CHECK(pPlayed->isHidden() && pMuted->isHidden() && pPercent->isHidden());
		pMode->setCurrentText("Randomly");
		CHECK(pPlayed->isHidden() && pMuted->isHidden() && !pPercent->isHidden());
		pPercent->setValue(45);
		CHECK_EQUAL(pMetronome->getRhythm().muting.percent, 45);
		pMode->setCurrentText("Regularly");
		CHECK(!pPlayed->isHidden() && !pMuted->isHidden() && pPercent->isHidden());
		pPlayed->setValue(1);
		pMuted->setValue(3);
		pWidget->findChild<QSpinBox*>("spinBoxBeatCount")->setValue(2);
		pWidget->findChild<QDoubleSpinBox*>("spinBoxBpm")->setValue(400);

		// In the graph and in the session
		pMetronome->setRunning(true);
		bench.send(0x99, inputNote(Pad::SNARE), 100);
		FakeAudioOutput::pInstance.load()->play(48000, PortMidiLibrary::now());
		bench.wait(20);
		const auto getTypes = [&]()
		{
			std::vector<int> types;
			const EProPlotCurve* pCurve = dynamic_cast<const EProPlotCurve*>(bench.getCurve("Metronome"));
			for (int i=0; i<4; ++i)
			{
				types.push_back(boost::any_cast<int>(pCurve->getUserData(i)));
			}
			return types;
		};
		const std::vector<int> expected = {MidiSession::BEAT_START, 1, MidiSession::BEAT_SILENT, MidiSession::BEAT_SILENT+1};
		CHECK_EQUAL(getTypes(), expected);
		pMetronome->setRunning(false);
		bench.pWindow->findChild<QDockWidget*>("dockWidgetMetronome")->close(); // Stops nothing else
		bench.wait(20);
		bench.clickOnRun("Running");
		bench.pWindow->findChild<QAction*>("actionReplay_Session")->trigger();
		CHECK_EQUAL(getTypes(), expected);
	}
	WindowBench bench(QKeySequence(), true); // Next start
	const MeasureMuting& muting = bench.pWindow->findChild<Metronome*>()->getRhythm().muting;
	CHECK_EQUAL(muting.mode, int(MeasureMuting::REGULAR));
	CHECK_EQUAL(muting.playedCount, 1);
	CHECK_EQUAL(muting.mutedCount, 3);
	CHECK_EQUAL(muting.percent, 45);
}

TEST(metronomewindow, "tempo of the taps on the metronome")
{
	FakeAudioOutput::Installer installer;
	{
		WindowBench bench;
		MetronomeWidget* pWidget = bench.pWindow->findChild<MetronomeWidget*>();
		bench.pWindow->findChild<QDockWidget*>("dockWidgetMetronome")->raise();
		bench.wait(20);
		QPushButton* pTap = pWidget->findChild<QPushButton*>("pushButtonTap");
		QPushButton* pAverage = pWidget->findChild<QPushButton*>("pushButtonAverage");
		QPushButton* pWhole = pWidget->findChild<QPushButton*>("pushButtonWhole");
		QLabel* pCount = pWidget->findChild<QLabel*>("labelTaps");
		QDoubleSpinBox* pBpm = pWidget->findChild<QDoubleSpinBox*>("spinBoxBpm");
		const auto press = [&](int key, bool bRepeat=false, Qt::KeyboardModifiers modifiers=Qt::NoModifier)
		{
			QKeyEvent shortcut(QEvent::ShortcutOverride, key, modifiers, QString(), bRepeat);
			shortcut.ignore();
			QApplication::sendEvent(pTap, &shortcut);
			QKeyEvent event(QEvent::KeyPress, key, modifiers, QString(), bRepeat);
			QApplication::sendEvent(pTap, &event);
			return shortcut.isAccepted(); // Otherwise it can be a shortcut
		};
		CHECK(!pCount->isVisible());

		// The mouse, then any key
		pTap->click();
		CHECK(pCount->isVisible());
		CHECK_EQUAL(pCount->text().toStdString(), std::string("First tap"));
		CHECK_EQUAL(pBpm->value(), 120.);
		for (int key : {Qt::Key_Space, Qt::Key_A, Qt::Key_Delete, Qt::Key_Return})
		{
			bench.wait(200);
			CHECK(press(key));
			CHECK(press(key, true)); // Key held down
		}
		CHECK_EQUAL(pCount->text().toStdString(), std::string("5 taps"));
		CHECK(!press(Qt::Key_Tab));
		CHECK(!press(Qt::Key_Shift));
		CHECK(!press(Qt::Key_L, false, Qt::ControlModifier));
		CHECK_EQUAL(pCount->text().toStdString(), std::string("5 taps"));
		const double average = QLocale().toDouble(pAverage->text());
		CHECK(average>200 && average<=300);
		CHECK_EQUAL(pBpm->value(), double(qRound(average)));
		CHECK_EQUAL(pWhole->text().toInt(), qRound(average));
		pAverage->click();
		CHECK_EQUAL(pBpm->value(), average);
		CHECK_EQUAL(pWidget->findChild<QComboBox*>("comboBoxPause")->currentData().toInt(), 2);

		press(Qt::Key_Escape);
		CHECK(!pCount->isVisible());
		CHECK_EQUAL(pBpm->value(), average); // Kept
		pTap->click();
		CHECK_EQUAL(pCount->text().toStdString(), std::string("First tap"));
		pWidget->findChild<QPushButton*>("pushButtonTapReset")->click();
		CHECK(!pCount->isVisible());

		// Pads: only after a click on Tap
		QLabel* pHint = pWidget->findChild<QLabel*>("labelTapHint");
		pWhole->click();
		pBpm->setValue(77);
		const auto hit = [&](const std::vector<int>& pads)
		{
			for (int pad : pads)
			{
				bench.send(0x99, inputNote(Pad::Type(pad)), 100);
			}
		};
		hit({Pad::SNARE});
		CHECK(!pCount->isVisible());
		pTap->click();
		CHECK_EQUAL(pHint->text().toStdString(), std::string("Click, press a key or hit a pad"));
		CHECK(!pWhole->isVisible());
		bench.wait(400); // The click is not on the beat of the hits
		for (int i=0; i<6; ++i)
		{
			hit(i%2 ? std::vector<int>{Pad::SNARE} : std::vector<int>{Pad::BASS_DRUM, Pad::SNARE}); // Together: only one tap
			CHECK_EQUAL(pCount->text().toStdString(), i==0 ? std::string("First tap") : std::to_string(i+1)+" taps");
			bench.wait(250);
		}
		CHECK(pWhole->isVisible() && !pHint->isVisible());
		CHECK(pBpm->value()>170 && pBpm->value()<=240);
		CHECK_EQUAL(pBpm->value(), pWhole->text().toDouble());

		// End of the taps: the user can play
		const double tempo = pBpm->value();
		bench.wait(2100);
		hit({Pad::SNARE});
		bench.wait(200);
		hit({Pad::SNARE});
		CHECK_EQUAL(pBpm->value(), tempo);
		CHECK_EQUAL(pCount->text().toStdString(), std::string("6 taps"));

		// Play: the hits are not taps anymore
		pTap->click();
		CHECK_EQUAL(pCount->text().toStdString(), std::string("First tap"));
		pWidget->findChild<QPushButton*>("pushButtonMetronome")->click();
		hit({Pad::SNARE});
		CHECK(!pCount->isVisible());
		CHECK_EQUAL(pBpm->value(), tempo);
		pWidget->findChild<QPushButton*>("pushButtonMetronome")->click();
		pAverage->click();
		QComboBox* pPause = pWidget->findChild<QComboBox*>("comboBoxPause");
		pPause->setCurrentIndex(pPause->findData(5));
		emit pPause->activated(pPause->currentIndex());
	}
	WindowBench bench(QKeySequence(), true); // Next start
	CHECK(bench.pWindow->findChild<QPushButton*>("pushButtonAverage")->isChecked());
	CHECK_EQUAL(bench.pWindow->findChild<QComboBox*>("comboBoxPause")->currentData().toInt(), 5);
}

TEST(metronomewindow, "the metronome uses the tempo of the song of YARG")
{
	const QTemporaryDir dir;
	const auto writeSong = [&dir](const QByteArray& content)
	{
		QFile file(dir.filePath("currentSong.txt"));
		CHECK(file.open(QIODevice::WriteOnly));
		file.write(content);
	};
	writeSong("My <b>Song</b>\nMy Band");
	YargListener::defaultDirectory = dir.path();
	FakeAudioOutput::Installer installer;
	WindowBench bench;
	YargListener* pListener = bench.pWindow->findChild<YargListener*>();
	MetronomeWidget* pWidget = bench.pWindow->findChild<MetronomeWidget*>();
	bench.pWindow->findChild<QDockWidget*>("dockWidgetMetronome")->raise();
	QLabel* pSong = pWidget->findChild<QLabel*>("labelSong");
	QPushButton* pUse = pWidget->findChild<QPushButton*>("pushButtonSong");
	QComboBox* pClock = pWidget->findChild<QComboBox*>("comboBoxClock");
	const Rhythm& rhythm = bench.pWindow->findChild<Metronome*>()->getRhythm();
	qint64 time = 1000;
	const auto send = [&](int beat, float bpm, int scene=2, int pause=1)
	{
		QByteArray datagram(66, 0);
		datagram.replace(0, 4, "GRAY");
		datagram[4] = 5;
		datagram[6] = char(scene);
		datagram[7] = char(pause);
		std::memcpy(datagram.data()+9, &bpm, sizeof(bpm));
		datagram[40] = char(beat);
		pListener->processDatagram(datagram, QHostAddress::LocalHost, time);
	};
	const auto play = [&](float bpm, int beatCount, int beatUnit, int measureCount)
	{
		for (int i=0; i<beatCount*measureCount; ++i)
		{
			const int beat = i%beatCount;
			send(beat==0 ? 0 : beatUnit==8 && (beat%2 || beat==beatCount-1) ? 2 : 1, bpm);
			time += qRound64(240000/bpm/beatUnit);
		}
		bench.wait(80); // The name is read in another thread
	};
	const auto stop = [&]() {send(3, 0, 1, 0);};
	bench.wait(20);
	CHECK(pUse->isHidden() && pSong->isHidden());

	// The user decides
	play(125, 3, 4, 1);
	CHECK(pUse->isHidden());
	play(125, 3, 4, 2);
	CHECK(pUse->isVisible() && pUse->isEnabled());
	CHECK_EQUAL(toPlain(pSong).toStdString(), std::string("My <b>Song</b> - My Band\n125 bpm  3/4"));
	CHECK(pSong->text().startsWith("<a href=\"song:My &lt;b&gt;Song&lt;/b&gt; - My Band\">My &lt;b&gt;Song&lt;/b&gt; - My Band</a>")); // The name can contain anything
	CHECK_EQUAL(rhythm.bpm, 120.);
	int changeCount = 0;
	QObject::connect(pWidget, &MetronomeWidget::signalRhythmChanged, [&changeCount]() {++changeCount;});
	pUse->click();
	CHECK_EQUAL(changeCount, 1);
	CHECK_EQUAL(rhythm.bpm, 125.);
	CHECK_EQUAL(rhythm.beatCount, 3);
	CHECK_EQUAL(rhythm.beatUnit, 4);
	CHECK_EQUAL(rhythm.basis, 1.);
	CHECK_EQUAL(QString::fromStdString(rhythm.pattern).size(), 3);
	CHECK_EQUAL(bench.pWindow->findChild<QToolButton*>("buttonMetronome")->text().toStdString(), std::string("125 bpm  3/4"));
	CHECK(!pUse->isEnabled());
	pWidget->findChild<QPushButton*>("pushButtonSlower")->click();
	CHECK(pUse->isEnabled());

	// The previous song is still displayed after a fail, and during the first measure of the next one
	stop();
	CHECK(pUse->isVisible());
	writeSong("Next");
	play(200, 6, 8, 1);
	CHECK_EQUAL(toPlain(pSong).toStdString(), std::string("My <b>Song</b> - My Band\n125 bpm  3/4"));
	play(200, 6, 8, 2);
	const QString bpm = QLocale().toString(133.33, 'g', 6);
	CHECK_EQUAL(toPlain(pSong).toStdString(), ("Next\n"+bpm+" bpm  6/8").toStdString());
	pUse->click();
	CHECK_EQUAL(rhythm.bpm, 133.33); // Dotted quarter notes
	CHECK_EQUAL(rhythm.basis, 1.5);
	CHECK_EQUAL(rhythm.beatUnit, 8);
	CHECK(std::abs(rhythm.getBeatLength()-0.15)<0.0001);
	CHECK(!pUse->isEnabled());

	// Back to 4/4: the tempo counts the quarter notes again
	play(90, 4, 4, 3);
	pUse->click();
	CHECK_EQUAL(rhythm.bpm, 90.);
	CHECK_EQUAL(rhythm.basis, 1.);
	pWidget->findChild<QPushButton*>("pushButtonFaster")->click();

	// The name arrives after the tempo
	stop();
	pListener->setDirectory("");
	writeSong("");
	play(100, 4, 4, 3);
	writeSong("Late");
	bench.wait(700);
	CHECK_EQUAL(toPlain(pSong).toStdString(), std::string("Late\n100 bpm  4/4"));

	// Its name is a link. Here the folder of YARG is empty
	CHECK(pSong->text().startsWith("<a href=\"song:Late\">Late</a>"));
	{
		// The songs are read too late: nothing opens alone
		const int delay = std::exchange(MainWindow::maxMenuDelay, -1);
		emit pSong->linkActivated("song:Late");
		const auto isRead = [&bench]() {return bench.pWindow->statusBar()->currentMessage().startsWith("The songs of YARG are read");};
		for (int i=0; i<200 && !isRead(); ++i)
		{
			bench.wait(10);
		}
		CHECK(isRead() && !QApplication::activePopupWidget());
		MainWindow::maxMenuDelay = delay;
	}
	const QStringList actions = useMenu([pSong]() {emit pSong->linkActivated("song:Late");});
	CHECK_EQUAL(actions.join(',').toStdString(), std::string("This song is not in the folders of YARG."));
	CHECK(pUse->isEnabled());

	// Another device gives the tempo
	pClock->setCurrentText("clock");
	CHECK(!pUse->isEnabled());
	pClock->setCurrentIndex(0);
	CHECK(pUse->isEnabled());
}

TEST(metronomewindow, "metronome with the midi clock of a device")
{
	FakeAudioOutput::Installer installer;
	FakePortMidi::clockInput.clear();
	const int openedCount = FakePortMidi::openedCount;
	{
		WindowBench bench;
		CHECK_EQUAL(FakePortMidi::openedCount-openedCount, 2); // Drum kit and game
		Metronome* pMetronome = bench.pWindow->findChild<Metronome*>();
		MetronomeWidget* pWidget = bench.pWindow->findChild<MetronomeWidget*>();
		QComboBox* pClock = pWidget->findChild<QComboBox*>("comboBoxClock");
		QLabel* pLabel = pWidget->findChild<QLabel*>("labelClock");
		QPushButton* pButton = pWidget->findChild<QPushButton*>("pushButtonMetronome");
		QDockWidget* pDock = bench.pWindow->findChild<QDockWidget*>("dockWidgetMetronome");
		QStringList names;
		for (int i=0; i<pClock->count(); ++i)
		{
			names << pClock->itemText(i);
		}
		CHECK_EQUAL(names.join(",").toStdString(), std::string("Off,in,clock"));
		CHECK(pLabel->isHidden());
		const auto play = [&](std::deque<FakePortMidi::Message>& rInput, int tickCount)
		{
			rInput.push_back({0, 0xFA, 0, 0});
			QElapsedTimer timer;
			timer.start();
			for (int i=0; i<tickCount; ++i) // 125 bpm
			{
				rInput.push_back({0, 0xF8, 0, 0});
				while (timer.elapsed()<(i+1)*20)
				{
					QApplication::processEvents(QEventLoop::AllEvents, 2);
				}
			}
		};

		// Other device
		pClock->setCurrentText("clock");
		CHECK_EQUAL(FakePortMidi::openedCount-openedCount, 3);
		CHECK_EQUAL(pLabel->text().toStdString(), std::string("No clock received"));
		CHECK(!pWidget->findChild<QDoubleSpinBox*>("spinBoxBpm")->isEnabled());
		CHECK(!pWidget->findChild<QSlider*>("sliderBpm")->isEnabled());
		CHECK(!pWidget->findChild<QPushButton*>("pushButtonFaster")->isEnabled());
		CHECK(!pButton->isEnabled());
		bench.send(0x99, inputNote(Pad::SNARE), 100);
		play(FakePortMidi::clockInput, 20);
		CHECK(pMetronome->isRunning());
		CHECK_EQUAL(pButton->text().toStdString(), std::string("Stop"));
		CHECK(std::abs(pLabel->text().section(' ', 0, 0).toDouble()-125)<8);
		FakeAudioOutput::pInstance.load()->play(48000, PortMidiLibrary::now());
		bench.wait(20);
		CHECK(bench.getCurveSize("Metronome")>=1);
		FakePortMidi::clockInput.push_back({0, 0xFC, 0, 0});
		bench.wait(30);
		CHECK(!pMetronome->isRunning());
		play(FakePortMidi::input, 5); // Not the selected device
		CHECK(!pMetronome->isRunning());

		// Drum kit: the clock is not a hit
		pClock->setCurrentText("in");
		CHECK_EQUAL(FakePortMidi::openedCount-openedCount, 2);
		const int hitCount = bench.getCurveSize("Snare");
		bench.takeNotes();
		play(FakePortMidi::input, 10);
		CHECK(pMetronome->isRunning());
		CHECK(bench.takeNotes().empty());
		CHECK_EQUAL(bench.getCurveSize("Snare"), hitCount);
		CHECK_EQUAL(bench.getCurveSize("Unknown"), 0);
		bench.send(0x99, inputNote(Pad::SNARE), 100);
		CHECK_EQUAL(bench.getCurveSize("Snare"), hitCount+1);

		// Also when the engine is stopped, and after a new start
		bench.clickOnRun("Running");
		bench.wait(30);
		CHECK_EQUAL(FakePortMidi::openedCount-openedCount, 1);
		play(FakePortMidi::input, 5);
		CHECK(pMetronome->isRunning());
		bench.clickOnRun("Start");
		bench.wait(30);
		CHECK_EQUAL(FakePortMidi::openedCount-openedCount, 2);
		CHECK(pLabel->text()=="No clock received");
		play(FakePortMidi::input, 5);
		CHECK(pMetronome->isRunning());

		// The dock is not needed
		pDock->close();
		CHECK(pMetronome->isRunning());
		FakePortMidi::input.push_back({0, 0xFC, 0, 0});
		bench.wait(30);
		CHECK(!pMetronome->isRunning());
		CHECK(pMetronome->isClockMode());
		play(FakePortMidi::input, 5);
		CHECK(pMetronome->isRunning());
		pDock->show();
		CHECK(pMetronome->isRunning());

		pClock->setCurrentIndex(0);
		CHECK(!pMetronome->isRunning());
		CHECK(pButton->isEnabled());
		CHECK_EQUAL(FakePortMidi::openedCount-openedCount, 2);
		pClock->setCurrentText("clock");
		CHECK_EQUAL(Settings().getMetronomeClock().toStdString(), std::string("clock"));
	}
	CHECK_EQUAL(FakePortMidi::openedCount, openedCount);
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

TEST(graphwindow, "graph with one lane for each pad")
{
	{
		WindowBench bench;
		EProPlot* pPlot = bench.pWindow->findChild<EProPlot*>();
		const auto getLane = [&](const char* szCurve) {return pPlot->getLane(bench.getCurve(szCurve));};
		CHECK(pPlot->isLanesVisible()); // By default

		// The three states of the hi-hat are in the same lane, over the pedal
		CHECK_EQUAL(getLane("Left Crash"), 0);
		CHECK_EQUAL(getLane("Hi-hat"), 3);
		CHECK_EQUAL(getLane("Open Hi-hat"), 3);
		CHECK_EQUAL(getLane("Hi Hat Position"), 4);
		CHECK_EQUAL(getLane("Snare"), 8);
		CHECK_EQUAL(getLane("Unknown"), -1); // Nothing to display
		CHECK_EQUAL(getLane("Metronome"), -1); // Over all the lanes

		// A hit is drawn in its lane, and lights its pad
		PadMonitor* pPads = bench.pWindow->findChild<PadMonitor*>();
		bench.send(0x99, inputNote(Pad::SNARE), 100);
		bench.send(0x99, inputNote(Pad::TOM1), 64);
		CHECK_EQUAL(pPads->getCells()[7].name.toStdString(), std::string("Snare"));
		CHECK_EQUAL(pPads->getVelocity(7), 100);
		CHECK_EQUAL(pPads->getVelocity(0), 0);
		const auto getHitLane = [&](const char* szCurve)
		{
			QPointF pixel;
			const EProPlotCurve* pCurve = dynamic_cast<const EProPlotCurve*>(bench.getCurve(szCurve));
			CHECK(pCurve->toPixel(int(pCurve->dataSize())-1, pixel));
			return pPlot->getLaneAt(pixel.y());
		};
		bench.wait(50);
		pPlot->updateLayout();
		CHECK_EQUAL(getHitLane("Snare"), 8);
		CHECK_EQUAL(getHitLane("Tom 1"), getLane("Tom 1"));

		// The lane of a hidden pad gives its place to the others
		bench.getCurve("Left Crash")->setVisible(false);
		pPlot->replot();
		CHECK_EQUAL(getLane("Left Crash"), -1);
		CHECK_EQUAL(getHitLane("Snare"), 7);
		bench.getCurve("Left Crash")->setVisible(true);

		// An ignored hit is in the lane of its pad
		bench.getCurve("Ignored hits")->setVisible(true);
		bench.send(0x99, inputNote(Pad::TOM2), 100);
		bench.send(0x99, inputNote(Pad::TOM2), 30);
		CHECK_EQUAL(getHitLane("Ignored hits"), getLane("Tom 2"));

		// The pads go out
		bench.wait(500);
		CHECK_EQUAL(pPads->getVelocity(7), 0);

		QPushButton* pClassic = bench.pWindow->findChild<QPushButton*>("buttonClassic");
		CHECK(!pClassic->isChecked());
		pClassic->click();
		CHECK(!pPlot->isLanesVisible());
		QPointF pixel;
		const EProPlotCurve* pSnare = dynamic_cast<const EProPlotCurve*>(bench.getCurve("Snare"));
		CHECK(pSnare->toPixel(0, pixel));
		CHECK_EQUAL(int(pixel.y()), int(pPlot->transform(QwtPlot::yLeft, pSnare->y(0))));
	}
	WindowBench bench(QKeySequence(), true); // Next start
	EProPlot* pPlot = bench.pWindow->findChild<EProPlot*>();
	CHECK(!pPlot->isLanesVisible());
	CHECK(bench.pWindow->findChild<QPushButton*>("buttonClassic")->isChecked());
	bench.pWindow->findChild<QPushButton*>("buttonLanes")->click();
	CHECK(pPlot->isLanesVisible());
}

TEST(graphwindow, "order of the lanes")
{
	const auto dragLane = [](EProPlot* pPlot, int from, int to, bool bRelease=true)
	{
		QWidget* pScale = pPlot->axisWidget(QwtPlot::yLeft);
		const auto send = [&](QEvent::Type type, int lane)
		{
			const QwtScaleMap map = pPlot->getLaneMap(lane, pPlot->canvasMap(QwtPlot::yLeft));
			const QPoint global = pPlot->canvas()->mapToGlobal(QPoint(0, int(map.transform(64))));
			const QPoint position(5, pScale->mapFromGlobal(global).y());
			QMouseEvent event(type, position, pScale->mapToGlobal(position), type==QEvent::MouseMove ? Qt::NoButton : Qt::LeftButton,
				type==QEvent::MouseButtonRelease ? Qt::NoButton : Qt::LeftButton, Qt::NoModifier);
			QApplication::sendEvent(pScale, &event);
		};
		send(QEvent::MouseButtonPress, from);
		for (int lane=from; lane!=to; lane+=(to>from ? 1 : -1)) // The other lanes move at the same time
		{
			send(QEvent::MouseMove, lane+(to>from ? 1 : -1));
		}
		if (bRelease)
		{
			send(QEvent::MouseButtonRelease, to);
		}
	};
	const auto getPad = [](const WindowBench& bench, int index) {return bench.pWindow->findChild<PadMonitor*>()->getCells()[index].name.toStdString();};
	{
		WindowBench bench;
		EProPlot* pPlot = bench.pWindow->findChild<EProPlot*>();
		bench.wait(50);
		pPlot->updateLayout();

		// The snare at the top: the other lanes go down, and the pads have the same order
		dragLane(pPlot, 8, 0);
		CHECK_EQUAL(pPlot->getLane(bench.getCurve("Snare")), 0);
		CHECK_EQUAL(pPlot->getLane(bench.getCurve("Left Crash")), 1);
		CHECK_EQUAL(pPlot->getLane(bench.getCurve("Tom 3")), 8);
		CHECK_EQUAL(pPlot->getLane(bench.getCurve("Hi Hat Position")), 5);
		CHECK_EQUAL(pPlot->getLane(bench.getCurve("Open Hi-hat")), 4);
		CHECK_EQUAL(getPad(bench, 0), std::string("Snare"));
		CHECK_EQUAL(getPad(bench, 1), std::string("Left Crash"));
		bench.send(0x99, inputNote(Pad::SNARE), 90);
		CHECK_EQUAL(bench.pWindow->findChild<PadMonitor*>()->getVelocity(0), 90);

		// A hidden lane does not change the result: the ride goes under the hi-hat
		bench.getCurve("Left Crash")->setVisible(false);
		pPlot->replot();
		dragLane(pPlot, 2, 3);
		CHECK_EQUAL(pPlot->getLane(bench.getCurve("Hi-hat")), 2);
		CHECK_EQUAL(pPlot->getLane(bench.getCurve("Ride")), 3);
	}
	{
		WindowBench bench(QKeySequence(), true); // Next start
		EProPlot* pPlot = bench.pWindow->findChild<EProPlot*>();
		CHECK_EQUAL(pPlot->getLane(bench.getCurve("Snare")), 0);
		CHECK_EQUAL(getPad(bench, 3), std::string("Hi-hat"));

		// An unknown lane is not used, a new one is at its default position
		pPlot->setLaneOrder({"Snare", "Cowbell", "LeftCrash", "RightCrash", "Ride", "Pedal", "Tom1", "Tom2", "Tom3", "BassDrum"});
		CHECK_EQUAL(pPlot->getLane(bench.getCurve("Snare")), 0);
		CHECK_EQUAL(pPlot->getLane(bench.getCurve("Hi-hat")), 3);
		pPlot->setLaneOrder(QStringList()); // Default order
		CHECK_EQUAL(pPlot->getLane(bench.getCurve("Snare")), 8);
	}
	WindowBench bench(QKeySequence(), true);
	CHECK_EQUAL(getPad(bench, 0), std::string("Left Crash"));
}

TEST(graphwindow, "numbers of the measures")
{
	WindowBench bench;
	BeatCurve* pCurve = dynamic_cast<BeatCurve*>(bench.getCurve("Metronome"));
	int time = 1000;
	const auto add = [&](int type) {pCurve->addBeat(time, type); time += 500; return pCurve->getNumber(int(pCurve->dataSize())-1).toStdString();};
	CHECK_EQUAL(add(MidiSession::BEAT_STRONG), std::string()); // Started in the middle of a measure
	CHECK_EQUAL(add(MidiSession::BEAT_MEASURE), std::string("1.1"));
	CHECK_EQUAL(add(MidiSession::BEAT_WEAK), std::string());
	CHECK_EQUAL(add(MidiSession::BEAT_STRONG), std::string("1.2"));
	CHECK_EQUAL(add(MidiSession::BEAT_MEASURE|MidiSession::BEAT_SILENT), std::string("2.1"));
	time += 10000; // Very slow
	CHECK_EQUAL(add(MidiSession::BEAT_STRONG), std::string("2.2"));
	CHECK_EQUAL(add(MidiSession::BEAT_MEASURE), std::string("3.1"));
	CHECK_EQUAL(add(MidiSession::BEAT_MEASURE|MidiSession::BEAT_START), std::string("1.1")); // Stopped, then started again
	CHECK_EQUAL(add(MidiSession::BEAT_MEASURE|MidiSession::BEAT_SILENT), std::string("2.1"));
	pCurve->addSong(time, "Song");
	CHECK_EQUAL(add(MidiSession::BEAT_MEASURE), std::string("1.1"));
	pCurve->clear();
	CHECK_EQUAL(add(MidiSession::BEAT_MEASURE), std::string("1.1"));

	// YARG does not tell when it starts
	pCurve = dynamic_cast<BeatCurve*>(bench.getCurve("Songs and beats (YARG)"));
	CHECK_EQUAL(add(MidiSession::BEAT_MEASURE), std::string("1.1"));
	CHECK_EQUAL(add(MidiSession::BEAT_MEASURE), std::string("2.1"));
	time += 10000;
	CHECK_EQUAL(add(MidiSession::BEAT_MEASURE), std::string("1.1"));

	// The real metronome, started twice
	FakeAudioOutput::Installer installer;
	pCurve = dynamic_cast<BeatCurve*>(bench.getCurve("Metronome"));
	pCurve->clear();
	Metronome* pMetronome = bench.pWindow->findChild<Metronome*>();
	bench.send(0x99, inputNote(Pad::SNARE), 100);
	for (int start=0; start<2; ++start)
	{
		pMetronome->setRunning(true);
		FakeAudioOutput::pInstance.load()->play(48000*3, PortMidiLibrary::now()); // 120 bpm, 6 beats
		bench.wait(20);
		pMetronome->setRunning(false);
		bench.wait(50);
	}
	QStringList numbers;
	for (int i=0; i<int(pCurve->dataSize()); ++i)
	{
		numbers << pCurve->getNumber(i);
	}
	CHECK_EQUAL(numbers.join(" ").toStdString(), std::string("1.1 1.2 1.3 1.4 2.1 2.2 1.1 1.2 1.3 1.4 2.1 2.2"));
}

/**
 * @return Labels separated by commas, with their time, and a star for a reminder
 */
static std::string getLabels(const BeatCurve& curve, double begin, double end)
{
	bool bReminder = false;
	QStringList result;
	for (const BeatCurve::Label& label : curve.getRhythmLabels(begin, end, bReminder))
	{
		result << QString("%1%2 %3").arg(result.isEmpty() && bReminder ? "*" : "").arg(label.time).arg(label.text);
	}
	return result.join(", ").toStdString();
}

TEST(graphwindow, "tempo and time signature of the song in the graph")
{
	WindowBench bench;
	EProPlot* pPlot = bench.pWindow->findChild<EProPlot*>();
	BeatCurve* pCurve = dynamic_cast<BeatCurve*>(bench.getCurve("Songs and beats (YARG)"));
	YargListener::listenAddress = QHostAddress::LocalHost;
	YargListener::listenPort = 0;
	pCurve->setVisible(true);
	for (int i=0; i<40; ++i)
	{
		pCurve->addBeat(1000+i*500, i%4 ? MidiSession::BEAT_STRONG : MidiSession::BEAT_MEASURE); // Measures every 2 s from 1000
	}
	CHECK_EQUAL(getLabels(*pCurve, 0, 30000), std::string());
	pCurve->addRhythm(9000, SongRhythm(145, 7, 4));
	pCurve->addRhythm(1000, SongRhythm(120, 4, 4)); // Always sorted
	CHECK_EQUAL(getLabels(*pCurve, 0, 5000), std::string("1000 120 bpm  4/4"));
	CHECK_EQUAL(getLabels(*pCurve, 0, 10000), std::string("1000 120 bpm  4/4, 9000 145 bpm  7/4"));
	CHECK_EQUAL(getLabels(*pCurve, 0, 900), std::string());

	// Reminder on the first visible measure
	CHECK_EQUAL(getLabels(*pCurve, 1001, 5000), std::string("*3000 120 bpm  4/4"));
	CHECK_EQUAL(getLabels(*pCurve, 3000, 5000), std::string("*3000 120 bpm  4/4"));
	CHECK_EQUAL(getLabels(*pCurve, 3001, 4900), std::string());
	CHECK_EQUAL(getLabels(*pCurve, 7001, 10000), std::string("9000 145 bpm  7/4"));
	CHECK_EQUAL(getLabels(*pCurve, 5001, 10000), std::string("*7000 120 bpm  4/4, 9000 145 bpm  7/4"));
	CHECK_EQUAL(getLabels(*pCurve, 9001, 14000), std::string("*11000 145 bpm  7/4"));
	CHECK_EQUAL(getLabels(*pCurve, 16900, 20000), std::string("*17000 145 bpm  7/4"));
	CHECK_EQUAL(getLabels(*pCurve, 17001, 20000), std::string()); // The last measure is not finished
	CHECK_EQUAL(getLabels(*pCurve, 50000, 60000), std::string());

	// Next song: not known before the end of its first measure
	pCurve->addRhythm(12000, SongRhythm());
	CHECK_EQUAL(getLabels(*pCurve, 9001, 14000), std::string("*11000 145 bpm  7/4"));
	CHECK_EQUAL(getLabels(*pCurve, 12500, 18000), std::string());

	pCurve->setOffset(-30);
	CHECK_EQUAL(getLabels(*pCurve, 960, 5000), std::string("970 120 bpm  4/4"));
	CHECK_EQUAL(getLabels(*pCurve, 971, 5000), std::string("*2970 120 bpm  4/4"));
	pCurve->setOffset(0);

	// Really drawn at the top of the line
	const auto isDrawn = [&](int time)
	{
		pPlot->setAxisScale(QwtPlot::xBottom, 500, 5500);
		pPlot->replot();
		pPlot->updateLayout();
		const QImage image = pPlot->canvas()->grab().toImage();
		const QPoint position(int(pPlot->transform(QwtPlot::xBottom, time))+3, QFontMetrics(pPlot->canvas()->font()).height()+11); // Left border of the label
		const QColor color = image.pixelColor(position*image.devicePixelRatio());
		return std::abs(color.red()-40)<=4 && std::abs(color.green()-40)<=4 && std::abs(color.blue()-40)<=4;
	};
	CHECK(isDrawn(1000));
	CHECK(!isDrawn(5000));
	pCurve->clear();
	CHECK_EQUAL(getLabels(*pCurve, 0, 30000), std::string());

	// From the messages of the game to the session
	YargListener* pListener = bench.pWindow->findChild<YargListener*>();
	qint64 now = 1000;
	const auto play = [&](int beatCount, int measureCount, float bpm, bool bSong=true)
	{
		for (int i=0; i<beatCount*measureCount; ++i)
		{
			QByteArray datagram(66, 0);
			datagram.replace(0, 4, "GRAY");
			datagram[4] = 5;
			datagram[6] = 2;
			datagram[7] = bSong;
			std::memcpy(datagram.data()+9, &bpm, sizeof(bpm));
			datagram[40] = char(i%beatCount ? 1 : 0);
			pListener->processDatagram(datagram, QHostAddress::LocalHost, now);
			now += qRound64(60000/bpm);
			bench.wait(5);
		}
	};
	const auto getTexts = [&]()
	{
		QStringList result;
		bool bReminder;
		for (const BeatCurve::Label& label : pCurve->getRhythmLabels(-1, 1e9, bReminder))
		{
			int index = 0;
			while (index<int(pCurve->dataSize()) && pCurve->x(index)!=label.time)
			{
				++index;
			}
			result << QString("%1: %2").arg(index).arg(label.text); // Exactly on this beat
		}
		return result.join(", ").toStdString();
	};
	play(4, 2, 150);
	bench.send(0x99, inputNote(Pad::SNARE), 100); // The session begins here
	play(4, 1, 152); // Too small to be displayed
	play(7, 2, 150);
	play(4, 2, 150);
	const std::string expected = "0: 150 bpm  4/4, 12: 150 bpm  7/4, 26: 150 bpm  4/4";
	CHECK_EQUAL(getTexts(), expected);
	play(1, 1, 150, false); // Loading
	play(4, 2, 150);
	CHECK_EQUAL(getTexts(), expected+", 34: 150 bpm  4/4"); // Next song
	bench.pWindow->findChild<QAction*>("actionReplay_Session")->trigger();
	CHECK_EQUAL(getTexts(), std::string("34: 150 bpm  4/4, 4: 150 bpm  7/4, 18: 150 bpm  4/4, 26: 150 bpm  4/4")); // The first beats are not in the session
	pCurve->setVisible(false);
}

TEST(graphwindow, "verses and choruses in the graph")
{
	WindowBench bench;
	EProPlot* pPlot = bench.pWindow->findChild<EProPlot*>();
	BeatCurve* pCurve = dynamic_cast<BeatCurve*>(bench.getCurve("Songs and beats (YARG)"));
	YargListener::listenAddress = QHostAddress::LocalHost;
	YargListener::listenPort = 0;
	pCurve->setVisible(true);
	YargListener* pListener = bench.pWindow->findChild<YargListener*>();
	qint64 now = 1000;
	const auto send = [&](int beat, int light)
	{
		QByteArray datagram(66, 0);
		datagram.replace(0, 4, "GRAY");
		datagram[4] = 5;
		datagram[6] = 2;
		datagram[7] = 1;
		datagram[13] = char(light);
		datagram[40] = char(beat);
		pListener->processDatagram(datagram, QHostAddress::LocalHost, now += 500);
	};
	send(3, 0);
	bench.send(0x99, inputNote(Pad::SNARE), 100);
	send(0, 5); // With the first beat of a measure
	bench.wait(600);
	send(0, 2);
	CHECK_EQUAL(int(pCurve->getSections().size()), 2);
	CHECK_EQUAL(pCurve->getSections()[0].second, int(MidiSession::SECTION_VERSE));
	CHECK_EQUAL(pCurve->getSections()[1].second, int(MidiSession::SECTION_CHORUS));
	for (int i=0; i<2; ++i)
	{
		CHECK(std::abs(pCurve->getSections()[i].first-pCurve->x(i))<=5);
	}
	const std::vector<std::pair<int, int>> sections = pCurve->getSections();
	bench.pWindow->findChild<QAction*>("actionReplay_Session")->trigger();
	CHECK(pCurve->getSections()==sections);

	// All the previous sections are sent at once when the song starts in the middle
	pCurve->clear();
	CHECK(pCurve->getSections().empty());
	for (int i=0; i<9; ++i)
	{
		pCurve->addSection(1000+i*11, i%2);
	}
	pCurve->addSection(3000, MidiSession::SECTION_CHORUS);
	pCurve->addSection(3600, 99);
	CHECK(pCurve->getSections()==(std::vector<std::pair<int, int>>{{1088, MidiSession::SECTION_VERSE}, {3000, MidiSession::SECTION_CHORUS}}));

	// Color of the lines, with the offset
	pCurve->setOffset(200);
	pPlot->setAxisScale(QwtPlot::xBottom, 0, 5000);
	pPlot->replot();
	pPlot->updateLayout();
	const QImage image = pPlot->canvas()->grab().toImage();
	const auto hasColor = [&](int time, const QColor& color)
	{
		const int x = qRound(pPlot->transform(QwtPlot::xBottom, time));
		const int y = image.height()/2+3;
		return image.pixelColor(x, y)==color || image.pixelColor(x-1, y)==color || image.pixelColor(x+1, y)==color;
	};
	CHECK(hasColor(1288, QColor(110, 190, 255)));
	CHECK(hasColor(3200, QColor(255, 120, 200)));
	pCurve->setVisible(false);
}

TEST(graphwindow, "options of the songs in the graph")
{
	WindowBench bench;
	EProPlot* pPlot = bench.pWindow->findChild<EProPlot*>();
	BeatCurve* pCurve = dynamic_cast<BeatCurve*>(bench.getCurve("Songs and beats (YARG)"));
	YargListener::listenAddress = QHostAddress::LocalHost;
	YargListener::listenPort = 0;
	pCurve->setVisible(true);
	for (int i=0; i<9; ++i)
	{
		pCurve->addBeat(1000+i*500, i%4 ? MidiSession::BEAT_STRONG : MidiSession::BEAT_MEASURE);
	}
	pCurve->addRhythm(1000, SongRhythm(120, 4, 4));
	pCurve->addSection(3000, MidiSession::SECTION_CHORUS);
	pPlot->setAxisScale(QwtPlot::xBottom, 0, 5000);

	const auto getDisplay = [&]() // "R" for the tempo, "S" for the chorus
	{
		pPlot->replot();
		pPlot->updateLayout();
		const QImage image = pPlot->canvas()->grab().toImage();
		const QPoint label(int(pPlot->transform(QwtPlot::xBottom, 1000))+3, QFontMetrics(pPlot->canvas()->font()).height()+11);
		const QColor background = image.pixelColor(label*image.devicePixelRatio());
		std::string result;
		if (std::abs(background.red()-40)<=4 && std::abs(background.green()-40)<=4 && std::abs(background.blue()-40)<=4)
		{
			result += "R";
		}
		const int x = qRound(pPlot->transform(QwtPlot::xBottom, 3000));
		for (int i=x-1; i<=x+1; ++i)
		{
			if (image.pixelColor(i, image.height()/2+3)==QColor(255, 120, 200))
			{
				return result+"S";
			}
		}
		return result;
	};
	std::vector<std::string> displays(1, getDisplay());

	QTimer timer;
	Test::isDialogExpected() = true;
	QObject::connect(&timer, &QTimer::timeout, &timer, [&]()
	{
		if (SettingsDlg* pDialog = qobject_cast<SettingsDlg*>(QApplication::activeModalWidget()))
		{
			timer.stop();
			QTreeWidget* pTree = pDialog->findChild<QTreeWidget*>("treeWidget");
			pTree->setCurrentItem(pTree->topLevelItem(SettingsDlg::SETTING_YARG));
			QCheckBox* pRhythms = pDialog->findChild<QCheckBox*>("checkBoxSongRhythms");
			QCheckBox* pSections = pDialog->findChild<QCheckBox*>("checkBoxSongSections");
			CHECK(pRhythms->isChecked() && pSections->isChecked());
			for (QCheckBox* pBox : {pRhythms, pSections, pRhythms})
			{
				pBox->click();
				displays.push_back(getDisplay());
			}
			// The hi-hat pedal can have no controller
			// Two buttons to save and two to clear: each one is with what it changes
			const QWidget* pTriggers = pDialog->findChild<QWidget*>("widgetTriggers");
			const QWidget* pHits = pDialog->findChild<QWidget*>("widgetHits");
			CHECK(pTriggers->findChild<QPushButton*>("pushButtonClearNotes") && pHits->findChild<QPushButton*>("pushButtonClearHits") && pHits->findChild<QPushButton*>("pushButtonSaveHits"));
			CHECK(!pTriggers->findChild<QPushButton*>("pushButtonSaveTriggers") && !pHits->findChild<QPushButton*>("pushButtonSaveTriggers")); // The file is for the whole page
			QCheckBox* pControl = pDialog->findChild<QCheckBox*>("checkBoxCC");
			QSpinBox* pControlNumber = pDialog->findChild<QSpinBox*>("spinBoxCC");
			CHECK(pControl->isChecked() && pControlNumber->isEnabled());
			pControl->click();
			CHECK(!pControlNumber->isEnabled());
			pControl->click();
			CHECK(pControlNumber->isEnabled());
			CHECK_EQUAL(pControlNumber->value(), 4);
			QCheckBox* pSongTab = pDialog->findChild<QCheckBox*>("checkBoxSongTab");
			CHECK(pSongTab->isChecked());
			pSongTab->click();
			CHECK(!QSettings().value("SongTabShown", true).toBool());
			pSongTab->click();
			CHECK(QSettings().value("SongTabShown", false).toBool());
			pDialog->accept();
		}
	});
	timer.start(5);
	bench.pWindow->findChild<QAction*>("actionSettings")->trigger();
	Test::isDialogExpected() = false;
	CHECK_EQUAL(displays, (std::vector<std::string>{"RS", "S", "", "R"}));
	CHECK(QSettings().value("SongRhythms").toBool());
	CHECK(!QSettings().value("SongSections").toBool());
	CHECK_EQUAL(int(pCurve->getSections().size()), 1); // Only hidden
	pCurve->setVisible(false);
}

/**
 * Plays in the window that learns the double hits, without waiting.
 */
struct DoubleHitPlayer
{
	std::function<void(const MidiMessage&)> send;
	DoubleHitLearnDlg* pDialog;
	int note;
	int time;

	void hit(int delay, int hitNote, int velocity)
	{
		send(MidiMessage(time+delay, 0x99, hitNote, velocity));
	}

	void silence()
	{
		QMetaObject::invokeMethod(pDialog, "onSilence");
		time += 1200;
	}

	void playSingles(bool bFalseHits)
	{
		for (int i=0; i<DoubleHitLearnDlg::HIT_COUNT; ++i)
		{
			hit(0, note, 115);
			if (bFalseHits) {hit(30+i%3, note, 24);}
			silence();
		}
	}

	void count()
	{
		while (pDialog->getStep()==DoubleHitLearnDlg::STEP_COUNT_ROLL) {QMetaObject::invokeMethod(pDialog, "onCount");}
	}

	std::string getText(const char* szName) const {return pDialog->findChild<QLabel*>(szName)->text().toStdString();}
	QPushButton* getButton(const char* szName) const {return pDialog->findChild<QPushButton*>(szName);}
};

TEST(graphwindow, "learning of the double hits")
{
	const Trigger::List triggers = createKit().getTriggers(); // Copy, the kit is temporary
	DoubleHitLearnDlg dialog(triggers, 0, Qt::red, nullptr, nullptr); // Snare, without metronome
	dialog.show();
	const int note = triggers[0].inputNotes.at(0).midiNote;
	const int otherNote = triggers[1].inputNotes.at(0).midiNote;
	DoubleHitPlayer player{[&](const MidiMessage& message) {dialog.onMidiIn(message);}, &dialog, note, 1000};

	player.hit(0, note, 100); // Not started
	CHECK_EQUAL(dialog.getStep(), DoubleHitLearnDlg::STEP_READY);
	CHECK(!player.getButton("pushButtonApply")->isVisible());
	player.getButton("pushButtonStart")->click();
	CHECK_EQUAL(player.getText("labelTitle"), std::string("Hit!"));

	// The false hits of the other pads are not mistakes, but another pad alone is one
	player.hit(0, note, 40);
	CHECK_EQUAL(player.getText("labelTitle"), std::string("Wait..."));
	CHECK(player.getText("labelHint").find("Hit harder")==0);
	player.hit(10, otherNote, 20);
	CHECK(player.getText("labelHint").find("Hit harder")==0);
	player.silence();
	player.hit(0, otherNote, 100);
	CHECK(player.getText("labelHint").find("You hit ")==0);
	player.hit(300, 5, 100);
	CHECK(player.getText("labelHint").find("note 5")!=std::string::npos);

	player.playSingles(true);
	CHECK_EQUAL(dialog.getStep(), DoubleHitLearnDlg::STEP_COUNT_ROLL); // The first hit is also counted, the last one is ignored
	player.count();
	CHECK_EQUAL(dialog.getStep(), DoubleHitLearnDlg::STEP_ROLL);
	for (int i=0; i<DoubleHitLearnDlg::ROLL_COUNT; ++i, player.time+=100) {player.hit(0, note, 90);}
	CHECK_EQUAL(dialog.getStep(), DoubleHitLearnDlg::STEP_RESULT);
	CHECK(dialog.getResult().bFound);
	CHECK_EQUAL(dialog.getResult().removedCount, dialog.getResult().falseCount);
	CHECK_EQUAL(dialog.getResult().rollCount, int(DoubleHitLearnDlg::ROLL_COUNT));
	CHECK_EQUAL(dialog.getResult().rollIgnoredCount, 0);
	CHECK(player.getButton("pushButtonApply")->isVisible() && player.getButton("pushButtonApply")->isEnabled());

	// Without a false hit, no roll and nothing to apply
	player.getButton("pushButtonStart")->click();
	player.playSingles(false);
	CHECK_EQUAL(dialog.getStep(), DoubleHitLearnDlg::STEP_RESULT);
	CHECK(player.getText("labelTitle").find("No false hit")==0);
	CHECK(!player.getButton("pushButtonApply")->isEnabled());

	// Without the roll
	player.getButton("pushButtonStart")->click();
	player.playSingles(true);
	player.getButton("pushButtonNext")->click();
	CHECK_EQUAL(dialog.getStep(), DoubleHitLearnDlg::STEP_RESULT);
	CHECK(dialog.getResult().bFound);
	CHECK_EQUAL(dialog.getResult().rollCount, 0);
}

TEST(graphwindow, "double strokes instead of a roll with the foot")
{
	const Trigger::List triggers = createKit().getTriggers();
	int bassDrum = 0;
	while (triggers[bassDrum].padType!=Pad::BASS_DRUM) {++bassDrum;}
	DoubleHitLearnDlg dialog(triggers, bassDrum, QColor("#ff8000"), nullptr, nullptr);
	dialog.show();
	const int note = triggers[bassDrum].inputNotes.at(0).midiNote;
	DoubleHitPlayer player{[&](const MidiMessage& message) {dialog.onMidiIn(message);}, &dialog, note, 1000};
	CHECK_EQUAL(player.getText("labelPad"), triggers[bassDrum].name.toStdString());
	CHECK(dialog.findChild<QLabel*>("labelPad")->styleSheet().contains("#ff8000"));
	CHECK(player.getText("labelText").find("roll")==std::string::npos);

	player.getButton("pushButtonStart")->click();
	player.playSingles(true);
	CHECK(player.getText("labelTitle").find("double strokes")!=std::string::npos);
	CHECK(player.getButton("pushButtonNext")->text().contains("double strokes"));
	player.count();
	CHECK_EQUAL(dialog.findChild<QProgressBar*>("progress")->maximum(), int(DoubleHitLearnDlg::DOUBLE_COUNT));
	for (int i=0; i<DoubleHitLearnDlg::DOUBLE_COUNT; ++i)
	{
		CHECK_EQUAL(dialog.getStep(), DoubleHitLearnDlg::STEP_ROLL);
		player.hit(0, note, 100);
		player.time += i%2 ? 900 : 150; // The pauses do not begin the step again
	}
	CHECK_EQUAL(dialog.getStep(), DoubleHitLearnDlg::STEP_RESULT);
	CHECK_EQUAL(dialog.getResult().removedCount, dialog.getResult().falseCount);
	CHECK_EQUAL(dialog.getResult().rollCount, int(DoubleHitLearnDlg::DOUBLE_COUNT));
	CHECK_EQUAL(dialog.getResult().rollIgnoredCount, 0);
	CHECK(player.getText("labelText").find("double strokes")!=std::string::npos);
}

TEST(graphwindow, "learning of the double hits with the metronome")
{
	FakeAudioOutput::Installer installer;
	Metronome metronome;
	Rhythm rhythm;
	rhythm.bpm = 133;
	rhythm.beatCount = 3;
	rhythm.volume = -10;
	metronome.setRhythm(rhythm);
	metronome.setRunning(true);
	const Trigger::List triggers = createKit().getTriggers();
	{
		DoubleHitLearnDlg dialog(triggers, 0, Qt::red, &metronome, nullptr);
		dialog.show();
		QDoubleSpinBox* pTempo = dialog.findChild<QDoubleSpinBox*>("spinBoxTempo");
		DoubleHitPlayer player{[&](const MidiMessage& message) {dialog.onMidiIn(message);}, &dialog, triggers[0].inputNotes.at(0).midiNote, 1000};
		const auto beats = [&](int count)
		{
			for (int i=0; i<count; ++i, player.time+=1000) 
			{
				dialog.onBeat(player.time, MidiSession::BEAT_STRONG, MidiSession::SOURCE_METRONOME);
				dialog.onBeat(player.time+500, MidiSession::BEAT_WEAK, MidiSession::SOURCE_METRONOME); // Not counted
			}
		};
		CHECK_EQUAL(metronome.getRhythm().bpm, 133.); // Not started
		CHECK(pTempo->isVisible());

		player.getButton("pushButtonStart")->click();
		WindowBench::wait(20);
		CHECK(metronome.isRunning());
		CHECK_EQUAL(metronome.getRhythm().bpm, 60.);
		CHECK_EQUAL(metronome.getRhythm().beatCount, 4);
		CHECK_EQUAL(int(metronome.getRhythm().getClicks().size()), 8); // With the soft clicks
		CHECK_EQUAL(metronome.getRhythm().volume, -10);
		pTempo->setValue(65); // Used at once
		CHECK_EQUAL(metronome.getRhythm().bpm, 65.);
		pTempo->setValue(60);
		dialog.onBeat(player.time, 0, MidiSession::SOURCE_YARG);
		player.hit(0, player.note, 110); // Too early
		CHECK_EQUAL(player.getText("labelTitle"), std::string("Get ready..."));
		for (int i=4; i>0; --i)
		{
			beats(1);
			CHECK_EQUAL(player.getText("labelTitle"), "Get ready: "+std::to_string(i));
		}
		player.hit(-950, player.note, 110); // On the last click of the count
		CHECK_EQUAL(dialog.getStep(), DoubleHitLearnDlg::STEP_COUNT_HITS);
		WindowBench::wait(550); // The hits are on the next click
		CHECK_EQUAL(dialog.getStep(), DoubleHitLearnDlg::STEP_HITS);
		CHECK_EQUAL(dialog.findChild<QProgressBar*>("progress")->value(), 0);
		CHECK_EQUAL(player.getText("labelTitle"), std::string("One strong hit on each beat"));

		// Retry after a mistake, also when the count is not finished
		for (int count : {4, 2})
		{
			player.hit(0, player.note, 110);
			CHECK_EQUAL(player.getButton("pushButtonStart")->text().toStdString(), std::string("Retry"));
			CHECK(player.getButton("pushButtonStart")->isVisible());
			player.getButton("pushButtonStart")->click();
			WindowBench::wait(20);
			CHECK(metronome.isRunning());
			CHECK_EQUAL(player.getText("labelTitle"), std::string("Get ready..."));
			CHECK_EQUAL(dialog.findChild<QProgressBar*>("progress")->value(), 0);
			beats(count);
		}
		beats(2);
		WindowBench::wait(550);
		CHECK_EQUAL(dialog.getStep(), DoubleHitLearnDlg::STEP_HITS);
		player.playSingles(true);

		// The metronome is only used for the count of the roll
		CHECK_EQUAL(dialog.getStep(), DoubleHitLearnDlg::STEP_COUNT_ROLL);
		CHECK_EQUAL(player.getText("labelTitle"), std::string("Well done! Stop, a roll is next"));
		for (int i=4; i>0; --i)
		{
			beats(1);
			CHECK_EQUAL(player.getText("labelTitle"), "Well done! Stop, a roll is next: "+std::to_string(i));
		}
		WindowBench::wait(200);
		CHECK(metronome.isRunning()); // The last click is heard
		WindowBench::wait(350);
		CHECK_EQUAL(dialog.getStep(), DoubleHitLearnDlg::STEP_ROLL);
		CHECK(!metronome.isRunning());
		for (int i=0; i<DoubleHitLearnDlg::ROLL_COUNT; ++i, player.time+=100) {player.hit(0, player.note, 90);}
		CHECK_EQUAL(dialog.getStep(), DoubleHitLearnDlg::STEP_RESULT);
		CHECK(dialog.getResult().bFound);
		CHECK_EQUAL(dialog.getResult().hitCount, int(DoubleHitLearnDlg::HIT_COUNT));
		CHECK_EQUAL(dialog.getResult().falseCount, int(DoubleHitLearnDlg::HIT_COUNT));

		// Again with another tempo, then the sound device is lost: the window tells when to hit
		pTempo->setValue(50);
		player.getButton("pushButtonStart")->click();
		CHECK_EQUAL(metronome.getRhythm().bpm, 50.);
		beats(4);
		WindowBench::wait(650); // Slower
		CHECK_EQUAL(dialog.getStep(), DoubleHitLearnDlg::STEP_HITS);
		metronome.setRunning(false);
		WindowBench::wait(20);
		CHECK_EQUAL(player.getText("labelTitle"), std::string("Hit!"));
		player.playSingles(true);
		CHECK_EQUAL(dialog.getStep(), DoubleHitLearnDlg::STEP_COUNT_ROLL);
		player.count();
		player.getButton("pushButtonNext")->click();
		CHECK(dialog.getResult().bFound);

		// Same thing during the count
		player.getButton("pushButtonStart")->click();
		WindowBench::wait(20);
		CHECK_EQUAL(dialog.getStep(), DoubleHitLearnDlg::STEP_COUNT_HITS);
		metronome.setRunning(false);
		WindowBench::wait(20);
		CHECK_EQUAL(player.getText("labelTitle"), std::string("Hit!"));
	}
	CHECK(metronome.isRunning());
	CHECK_EQUAL(metronome.getRhythm().bpm, 133.);
	CHECK_EQUAL(metronome.getRhythm().beatCount, 3);

	// The user does not want the sound of the metronome
	metronome.setRunning(false);
	rhythm.bSound = false;
	metronome.setRhythm(rhythm);
	DoubleHitLearnDlg dialog(triggers, 0, Qt::red, &metronome, nullptr);
	dialog.show();
	CHECK(!dialog.findChild<QDoubleSpinBox*>("spinBoxTempo")->isVisible());
	dialog.findChild<QPushButton*>("pushButtonStart")->click();
	CHECK_EQUAL(dialog.getStep(), DoubleHitLearnDlg::STEP_HITS);
	CHECK(!metronome.isRunning());
}

TEST(graphwindow, "the learned double hits change the selected trigger")
{
	FakeAudioOutput::Installer installer;
	WindowBench bench;
	Metronome* pMetronome = bench.pWindow->findChild<Metronome*>();
	const double tempo = pMetronome->getRhythm().bpm;
	Test::isDialogExpected() = true;

	// The drum kit is not started: its hits can't be received
	bench.clickOnRun("Running");
	bool bRefused = false;
	QTimer::singleShot(100, [&]()
	{
		SettingsDlg* pDialog = qobject_cast<SettingsDlg*>(QApplication::activeModalWidget());
		if (!pDialog)
		{
			return;
		}
		pDialog->findChild<TriggerTableView*>()->selectRow(0);
		QTimer::singleShot(50, [&]()
		{
			if (QMessageBox* pMessage = qobject_cast<QMessageBox*>(QApplication::activeModalWidget()))
			{
				bRefused = pMessage->text().contains("click on Start");
			}
			QApplication::activeModalWidget()->close();
		});
		pDialog->findChild<QPushButton*>("pushButtonLearn")->click();
		pDialog->reject();
	});
	bench.pWindow->findChild<QAction*>("actionSettings")->trigger();
	CHECK(bRefused);
	bench.clickOnRun("Start");
	bench.wait(30);

	bool bUsed = false;
	QTimer::singleShot(100, [&]()
	{
		SettingsDlg* pDialog = qobject_cast<SettingsDlg*>(QApplication::activeModalWidget());
		if (!pDialog)
		{
			return;
		}
		TriggerTableView* pTable = pDialog->findChild<TriggerTableView*>();
		const TriggerItemModel* pModel = static_cast<TriggerItemModel*>(pTable->model());
		QPushButton* pButton = pDialog->findChild<QPushButton*>("pushButtonLearn");
		pTable->setCurrentIndex(QModelIndex());
		CHECK(!pButton->isEnabled());
		int row = 0;
		while (pModel->getTriggers()[row].padType!=Pad::TOM1) {++row;}
		pTable->selectRow(row);
		CHECK(pButton->isEnabled());

		int count = 0;
		const auto learn = [&](const char* szLastButton, const std::function<void()>& open)
		{
			QTimer::singleShot(50, [&]()
			{
				if (DoubleHitLearnDlg* pLearn = qobject_cast<DoubleHitLearnDlg*>(QApplication::activeModalWidget()))
				{
					++count;
					DoubleHitPlayer player{[&](const MidiMessage& message) {pDialog->forwardMidiIn(message);}, pLearn, inputNote(Pad::TOM1), 100000};
					player.getButton("pushButtonStart")->click();
					CHECK_EQUAL(pMetronome->getRhythm().bpm, 60.);
					FakeAudioOutput::pInstance.load()->play(48000*39/10, PortMidiLibrary::now()); // 4 real clicks
					bench.wait(600);
					CHECK_EQUAL(pLearn->getStep(), DoubleHitLearnDlg::STEP_HITS);
					player.playSingles(true);
					player.count();
					player.getButton("pushButtonNext")->click();
					player.getButton(szLastButton)->click();
				}
			});
			open();
		};
		learn("pushButtonCancel", [&]() {pButton->click();});
		CHECK_EQUAL(count, 1);
		CHECK_EQUAL(pModel->getTriggers()[row].retrigLevel, 0);
		learn("pushButtonApply", [&]() {emit pTable->learnRequested();}); // Same thing with the menu
		CHECK_EQUAL(count, 2);
		const auto learnMinimum = [&](const char* szLastButton, const std::function<void()>& open)
		{
			QTimer::singleShot(50, [&]()
			{
				if (MinimumVelocityLearnDlg* pLearn = qobject_cast<MinimumVelocityLearnDlg*>(QApplication::activeModalWidget()))
				{
					++count;
					pLearn->findChild<QPushButton*>("pushButtonStart")->click();
					QMetaObject::invokeMethod(pLearn, "onCountEnd");
					pDialog->forwardMidiIn(MidiMessage(200000, 0x99, inputNote(Pad::TOM1), 100));
					pLearn->findChild<QPushButton*>("pushButtonNext")->click();
					QMetaObject::invokeMethod(pLearn, "onCountEnd");
					pDialog->forwardMidiIn(MidiMessage(201000, 0x99, inputNote(Pad::TOM1), 10));
					pLearn->findChild<QPushButton*>("pushButtonNext")->click();
					pLearn->findChild<QPushButton*>(szLastButton)->click();
				}
			});
			open();
		};
		CHECK(pDialog->findChild<QPushButton*>("pushButtonLearnMinimum")->isEnabled());
		learnMinimum("pushButtonCancel", [&]() {pDialog->findChild<QPushButton*>("pushButtonLearnMinimum")->click();});
		CHECK_EQUAL(pModel->getTriggers()[row].minimumVelocity, 0);
		learnMinimum("pushButtonApply", [&]() {emit pTable->learnMinimumRequested();});
		CHECK_EQUAL(count, 4);
		CHECK_EQUAL(pModel->getTriggers()[row].minimumVelocity, 20);
		const Trigger& trigger = pModel->getTriggers()[row];
		CHECK(trigger.retrigLevel>=25 && trigger.retrigWindow>=50 && trigger.maskTime==0);
		for (const Trigger& other : pModel->getTriggers())
		{
			if (other.padType!=Pad::TOM1 && other.padType!=Pad::TOM2) {CHECK_EQUAL(other.retrigLevel, 0);} // TOM2: see WindowBench
		}
		bUsed = true;
		pDialog->reject();
	});
	bench.pWindow->findChild<QAction*>("actionSettings")->trigger();
	Test::isDialogExpected() = false;
	CHECK(bUsed);
	CHECK(!pMetronome->isRunning());
	CHECK_EQUAL(pMetronome->getRhythm().bpm, tempo);
}

TEST(graphwindow, "points displayed in the graph")
{
	TimeIndex index;
	CHECK(index.getRange(0, 100).isEmpty());

	// Some points are late, like the beats of a song
	std::vector<double> times;
	for (int i=0; i<2000; ++i)
	{
		times.push_back(i*10-(i%7==3 ? 45 : 0));
		index.add(times.back());
	}
	bool bComplete = true;
	bool bNeighbours = true;
	bool bShort = true;
	for (int begin=-500; begin<21000; begin+=333)
	{
		for (int length : {0, 7, 100, 5000})
		{
			const TimeIndex::Range range = index.getRange(begin, begin+length);
			for (int i=0; i<int(times.size()); ++i)
			{
				bComplete = bComplete && (times[i]<begin || times[i]>begin+length || (i>=range.from && i<=range.to));
			}
			bNeighbours = bNeighbours && (range.from==0 || times[range.from]<begin) && (range.to==int(times.size())-1 || times[range.to]>begin+length);
			bShort = bShort && range.to-range.from<=length/10+20;
		}
	}
	CHECK(bComplete);
	CHECK(bNeighbours);
	CHECK(bShort);
	index.clear();
	CHECK(index.getRange(0, 100).isEmpty());
}

TEST(graphwindow, "a long session is drawn like a short one")
{
	WindowBench bench;
	EProPlot* pPlot = bench.pWindow->findChild<EProPlot*>();
	HiHatPositionCurve* pPosition = dynamic_cast<HiHatPositionCurve*>(bench.getCurve("Hi Hat Position"));
	EProPlotCurve* pHiHat = dynamic_cast<EProPlotCurve*>(bench.getCurve("Hi-hat"));
	EProPlotCurve* pSnare = dynamic_cast<EProPlotCurve*>(bench.getCurve("Snare"));
	pPosition->activateFootCancel(true);
	pPosition->showFootCancelLayers(true);
	const auto getImage = [&](int begin, int end)
	{
		pPlot->clear();
		pPosition->setHiHatState(HiHatPositionCurve::HHS_CLOSED);
		for (int t=begin; t<end; t+=20)
		{
			pPosition->setHiHatState(HiHatPositionCurve::HiHatState(t/400%4));
			pPosition->add(QPointF(t, 20+t/20%50*2));
			if (t%400==0)
			{
				pPosition->addFootCancelInfo(t+100, 150, 90);
				pHiHat->add(QPointF(t+50, 100));
				pSnare->add(QPointF(t+7, 80));
			}
		}
		pPlot->setAxisScale(QwtPlot::xBottom, 100007, 105007);
		pPlot->replot();
		pPlot->updateLayout();
		return pPlot->canvas()->grab().toImage();
	};

	for (bool bLanes : {true, false})
	{
		pPlot->setLanesVisible(bLanes);
		const QImage expected = getImage(97600, 107200); // A little more than the visible part
		CHECK(getImage(0, 200000)==expected);
		CHECK(getImage(0, 97600)!=expected);
	}
}

TEST(graphwindow, "scrolling of the graph")
{
	WindowBench bench;
	EProPlot* pPlot = bench.pWindow->findChild<EProPlot*>();
	const auto getTimes = [&]() {return pPlot->axisScaleDiv(QwtPlot::xBottom).interval();};
	const auto hit = [&]() // Returns its time
	{
		bench.send(0x99, inputNote(Pad::SNARE), 100);
		bench.wait(120);
		for (const QwtPlotItem* pItem : pPlot->itemList(QwtPlotItem::Rtti_PlotCurve))
		{
			const QwtPlotCurve* pCurve = static_cast<const QwtPlotCurve*>(pItem);
			if (pCurve->title().text()=="Snare" && pCurve->dataSize()>0)
			{
				return pCurve->sample(int(pCurve->dataSize())-1).x();
			}
		}
		CHECK(false);
		return 0.;
	};

	// In the settings, the wheel does not change it
	const auto select = [&](int before, int after)
	{
		Test::isDialogExpected() = true;
		bool bUsed = false;
		QTimer timer;
		QObject::connect(&timer, &QTimer::timeout, [&]()
		{
			if (SettingsDlg* pDialog = qobject_cast<SettingsDlg*>(QApplication::activeModalWidget()))
			{
				timer.stop();
				QTreeWidget* pTree = pDialog->findChild<QTreeWidget*>("treeWidget");
				pTree->setCurrentItem(pTree->topLevelItem(SettingsDlg::SETTING_CURVE));
				QComboBox* pScrolling = pDialog->findChild<QComboBox*>("comboBoxScrolling");
				CHECK(pScrolling->isVisible());
				CHECK_EQUAL(pScrolling->currentIndex(), before);
				for (int delta : {-120, 120})
				{
					QWheelEvent wheelEvent(QPointF(5, 5), pScrolling->mapToGlobal(QPointF(5, 5)), QPoint(), QPoint(0, delta), Qt::NoButton, Qt::NoModifier, Qt::NoScrollPhase, false);
					QApplication::sendEvent(pScrolling, &wheelEvent);
					CHECK_EQUAL(pScrolling->currentIndex(), before);
				}
				pScrolling->setCurrentIndex(after);
				emit pScrolling->activated(after);
				bUsed = true;
				pDialog->accept();
			}
		});
		timer.start(5);
		bench.pWindow->findChild<QAction*>("actionSettings")->trigger();
		Test::isDialogExpected() = false;
		CHECK(bUsed);
	};

	// Continuous by default. Page by page: a new page starts with the hit that does not fit
	select(1, 0);
	hit();
	CHECK_EQUAL(getTimes().minValue(), 0.);
	pPlot->setAxisScale(QwtPlot::xBottom, 0, 50); // Zoom
	pPlot->replot();
	double time = hit();
	CHECK_EQUAL(getTimes().minValue(), std::floor(time));
	CHECK_EQUAL(getTimes().width(), 50.);

	select(0, 1);
	pPlot->setAxisScale(QwtPlot::xBottom, 0, 400);
	pPlot->replot();
	double previous = 0;
	for (int i=0; i<6; ++i)
	{
		time = hit();
		CHECK(getTimes().maxValue()>=time);
		CHECK(std::abs(getTimes().width()-400)<0.01);
		if (getTimes().minValue()>0)
		{
			CHECK(getTimes().maxValue()-time<=10); // On the right
			CHECK(time-previous>350 || getTimes().contains(previous)); // Still visible, unless the computer is slow
		}
		else
		{
			CHECK(time<=400);
		}
		previous = time;
	}
	CHECK(time>400);

	// The graph also moves when the pedal does not stop
	struct PaintCounter : public QObject
	{
		int count = 0;
		virtual bool eventFilter(QObject*, QEvent* pEvent) override {count += pEvent->type()==QEvent::Paint ? 1 : 0; return false;}
	} counter;
	pPlot->canvas()->installEventFilter(&counter);
	const double before = getTimes().maxValue();
	for (int i=0; i<60; ++i)
	{
		bench.send(0xB9, 4, i%2 ? 40+i : 80);
		bench.wait(5);
	}
	CHECK(counter.count>=5);
	CHECK(getTimes().maxValue()>before+200);
	pPlot->canvas()->removeEventFilter(&counter);

	// The hits are also on the right without zoom. At the beginning the graph is filled from the left
	QMetaObject::invokeMethod(pPlot, "onResetZoom");
	CHECK_EQUAL(getTimes().width(), 5000.);
	CHECK(getTimes().contains(time));
	bench.clickOnRun("Running");
	bench.clickOnRun("Start");
	bench.wait(30);
	hit();
	CHECK_EQUAL(getTimes().minValue(), 0.);
	CHECK_EQUAL(getTimes().maxValue(), 5000.);

	select(1, 0);
	CHECK(!QSettings().value("ContinuousScrolling").toBool());
}

TEST(graphwindow, "times of a long session")
{
	WindowBench bench;
	EProPlot* pPlot = bench.pWindow->findChild<EProPlot*>();
	const auto getLabel = [&](double value) {return pPlot->axisScaleDraw(QwtPlot::xBottom)->label(value).text();};
	const QLocale locale;
	for (int time : {0, 5000, 999000, 1200000, 1201500, 1200050, 1234567, 36000000})
	{
		CHECK_EQUAL(getLabel(time).toStdString(), locale.toString(time).toStdString());
	}
	CHECK_EQUAL(getLabel(1200000.5).toStdString(), locale.toString(1200000.5, 'f', 1).toStdString());
	CHECK_EQUAL(getLabel(0.1+0.2).toStdString(), locale.toString(0.3, 'f', 1).toStdString()); // Without rounding error

	// All the labels of the axis are different
	for (double length : {5000., 200., 5.})
	{
		pPlot->setAxisScale(QwtPlot::xBottom, 1200000, 1200000+length);
		pPlot->replot();
		QStringList labels;
		for (double tick : pPlot->axisScaleDiv(QwtPlot::xBottom).ticks(QwtScaleDiv::MajorTick))
		{
			labels << getLabel(tick);
		}
		CHECK(labels.size()>=3);
		CHECK_EQUAL(labels.removeDuplicates(), 0);
	}
}

TEST(graphwindow, "zoom of the graph")
{
	WindowBench bench;
	EProPlot* pPlot = bench.pWindow->findChild<EProPlot*>();
	QWidget* pCanvas = pPlot->canvas();
	const auto getTimeAt = [&](double x) {return pPlot->canvasMap(QwtPlot::xBottom).invTransform(x);};
	const auto getWidth = [&](QwtAxisId axis) {return pPlot->axisScaleDiv(axis).interval().width();};
	const auto isNear = [](double a, double b) {return std::abs(a-b)<0.01;};
	const auto turnWheel = [&](double x, int delta)
	{
		const QPointF position(x, pCanvas->height()/3);
		QWheelEvent event(position, pCanvas->mapToGlobal(position), QPoint(), QPoint(0, delta), Qt::NoButton, Qt::NoModifier, Qt::NoScrollPhase, false);
		QApplication::sendEvent(pCanvas, &event);
		QApplication::processEvents();
	};

	for (const char* szMode : {"buttonLanes", "buttonClassic"})
	{
		bench.pWindow->findChild<QPushButton*>(szMode)->click();
		bench.wait(30);
		for (double position : {0.1, 0.5, 0.9})
		{
			pPlot->setAxisScale(QwtPlot::xBottom, 10000, 15000);
			pPlot->replot();
			const double x = std::floor(pCanvas->width()*position);
			const double time = getTimeAt(x);
			for (int delta : {120, 120, -120, 60}) // Forward to zoom in
			{
				const double width = getWidth(QwtPlot::xBottom);
				turnWheel(x, delta);
				CHECK(isNear(getWidth(QwtPlot::xBottom), width*std::pow(0.9, delta/120.)));
				CHECK(isNear(getTimeAt(x), time)); // The time under the mouse does not move
				CHECK_EQUAL(pPlot->axisScaleDiv(QwtPlot::yLeft).lowerBound(), 0.);
				CHECK_EQUAL(pPlot->axisScaleDiv(QwtPlot::yLeft).upperBound(), 127.);
			}
		}
	}

	// Ctrl + drag and middle button: only the time too
	const auto drag = [&](Qt::MouseButton button, Qt::KeyboardModifiers modifiers, const QPoint& from, const QPoint& to)
	{
		const auto send = [&](QEvent::Type type, const QPoint& position, Qt::MouseButton changed, Qt::MouseButtons buttons)
		{
			QMouseEvent event(type, position, pCanvas->mapToGlobal(position), changed, buttons, modifiers);
			QApplication::sendEvent(pCanvas, &event);
		};
		send(QEvent::MouseButtonPress, from, button, button);
		send(QEvent::MouseMove, (from+to)/2, Qt::NoButton, button);
		send(QEvent::MouseMove, to, Qt::NoButton, button);
		send(QEvent::MouseButtonRelease, to, button, Qt::NoButton);
		QApplication::processEvents();
	};
	for (const char* szMode : {"buttonLanes", "buttonClassic"})
	{
		bench.pWindow->findChild<QPushButton*>(szMode)->click();
		bench.wait(30);
		for (bool bZoom : {true, false})
		{
			pPlot->setAxisScale(QwtPlot::xBottom, 10000, 15000);
			pPlot->replot();
			const QPoint from(100, 60);
			const QPoint to(250, 200);
			const double first = getTimeAt(from.x());
			const double last = getTimeAt(to.x());
			drag(bZoom ? Qt::LeftButton : Qt::MiddleButton, bZoom ? Qt::ControlModifier : Qt::NoModifier, from, to);
			const QwtInterval times = pPlot->axisScaleDiv(QwtPlot::xBottom).interval();
			CHECK(std::abs(times.minValue()-(bZoom ? first : 10000-(last-first)))<20);
			CHECK(std::abs(times.width()-(bZoom ? last-first : 5000))<20);
			CHECK_EQUAL(pPlot->axisScaleDiv(QwtPlot::yLeft).lowerBound(), 0.);
			CHECK_EQUAL(pPlot->axisScaleDiv(QwtPlot::yLeft).upperBound(), 127.);
		}
	}

	// Double-click: default length, around the mouse too
	for (double start : {10000., 100.})
	{
		for (int x : {60, 300})
		{
			pPlot->setAxisScale(QwtPlot::xBottom, start, start+800);
			pPlot->replot();
			const double time = getTimeAt(x);
			bench.sendMouse(QEvent::MouseButtonPress, QPoint(x, 60));
			bench.sendMouse(QEvent::MouseButtonRelease, QPoint(x, 60));
			CHECK(isNear(getWidth(QwtPlot::xBottom), 800));
			bench.sendMouse(QEvent::MouseButtonDblClick, QPoint(x, 60));
			bench.sendMouse(QEvent::MouseButtonRelease, QPoint(x, 60));
			QApplication::processEvents();
			CHECK(isNear(getWidth(QwtPlot::xBottom), 5000));
			CHECK(isNear(getTimeAt(x), time) || start<1000);
			CHECK((pPlot->axisScaleDiv(QwtPlot::xBottom).lowerBound()==0)==(start<1000)); // Nothing before 0
			CHECK_EQUAL(getWidth(QwtPlot::yLeft), 127.);
		}
	}

	// Same width everywhere, with or without a label on the border
	pPlot->setAxisScale(QwtPlot::xBottom, 10000, 15000);
	pPlot->replot();
	const double right = pPlot->canvasMap(QwtPlot::xBottom).p2();
	for (int start=10000; start<=12000; start+=130)
	{
		pPlot->setAxisScale(QwtPlot::xBottom, start, start+5000);
		pPlot->replot();
		QApplication::processEvents();
		CHECK_EQUAL(pPlot->canvasMap(QwtPlot::xBottom).p2(), right);
	}

	// With the keyboard, around the middle
	pPlot->setAxisScale(QwtPlot::xBottom, 10000, 15000);
	pPlot->replot();
	QKeyEvent event(QEvent::KeyPress, Qt::Key_Plus, Qt::NoModifier, "+");
	QApplication::sendEvent(pCanvas, &event);
	CHECK(isNear(pPlot->axisScaleDiv(QwtPlot::xBottom).lowerBound(), 10250));
	CHECK(isNear(pPlot->axisScaleDiv(QwtPlot::xBottom).upperBound(), 14750));
	CHECK_EQUAL(getWidth(QwtPlot::yLeft), 127.);
}

TEST(graphwindow, "grid of the graph")
{
	WindowBench bench;
	EProPlot* pPlot = bench.pWindow->findChild<EProPlot*>();
	const auto clickOnGrid = [&](bool bExpected) {CHECK_EQUAL(bench.clickInGraphMenu("Grid"), int(bExpected));};
	const auto loadFile = [&](bool bOldFile)
	{
		std::ifstream ifs(QSettings().value("UserSettingsFile").toString().toStdString().c_str());
		std::string content((std::istreambuf_iterator<char>(ifs)), std::istreambuf_iterator<char>());
		if (bOldFile) // Without the bit of the grid
		{
			const std::string tag = "<bits>";
			const size_t position = content.find(tag, content.find("<curveVisibility"));
			CHECK(position!=std::string::npos);
			content.erase(position+tag.size(), 1);
		}
		std::istringstream iss(content);
		boost::archive::xml_iarchive ia(iss);
		UserSettings _userSettings;
		ia >> BOOST_SERIALIZATION_NVP(_userSettings);
		CHECK(_userSettings.isCurveVisible(UserSettings::CURVE_METRONOME));
		return _userSettings.isCurveVisible(UserSettings::CURVE_GRID);
	};

	CHECK(!pPlot->isGridVisible());
	clickOnGrid(false);
	CHECK(pPlot->isGridVisible());
	bench.pWindow->findChild<QAction*>("actionSave")->trigger();
	CHECK(loadFile(false));
	CHECK(!loadFile(true));
	clickOnGrid(true);
	CHECK(!pPlot->isGridVisible());
	bench.pWindow->findChild<QAction*>("actionSave")->trigger();
	CHECK(!loadFile(false));
}

TEST(graphwindow, "the displayed curves are kept without saving the configuration")
{
	const QString BEATS = "Songs and beats (YARG)";
	YargListener::listenAddress = QHostAddress::LocalHost;
	YargListener::listenPort = 0;
	{
		WindowBench bench;
		CHECK_EQUAL(bench.clickInGraphMenu(BEATS), 0);
		CHECK_EQUAL(bench.clickInGraphMenu("Snare"), 1);
		CHECK_EQUAL(bench.clickInGraphMenu("Grid"), 0);
	}
	{
		// This file is new and has the default curves
		WindowBench bench(QKeySequence(), false, true);
		CHECK(bench.getCurve(BEATS)->isVisible());
		CHECK(!bench.getCurve("Snare")->isVisible());
		CHECK(bench.getCurve("Ride")->isVisible());
		CHECK(bench.pWindow->findChild<EProPlot*>()->isGridVisible());
		CHECK(bench.pWindow->findChild<YargListener*>()->isListening());
		CHECK_EQUAL(bench.clickInGraphMenu(BEATS), 1);
	}
	{
		WindowBench bench(QKeySequence(), false, true);
		CHECK(!bench.getCurve(BEATS)->isVisible());
		CHECK(!bench.getCurve("Snare")->isVisible());
	}
	WindowBench bench;
	CHECK(bench.getCurve("Snare")->isVisible());

	// Saved by a version with less curves: the new ones are not changed
	UserSettings settings;
	settings.restoreCurveVisibility("01");
	CHECK(settings.isCurveVisible(UserSettings::CURVE_HIHAT_CONTROL));
	CHECK(!settings.isCurveVisible(UserSettings::CURVE_HIHAT_ACCELERATION));
	CHECK(settings.isCurveVisible(UserSettings::CURVE_HIHAT));
	CHECK(!settings.isCurveVisible(UserSettings::CURVE_BEATS));
}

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
	for (const char* szText : {"Running", "Start"})
	{
		bench.clickOnRun(szText);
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

TEST(window, "the settings go back to the last hits, and are saved in their files")
{
	WindowBench bench;
	Test::isDialogExpected() = true;
	bool bUsed = false;
	QTimer::singleShot(100, [&]()
	{
		SettingsDlg* pDialog = qobject_cast<SettingsDlg*>(QApplication::activeModalWidget());
		if (!pDialog)
		{
			return;
		}

		// The last hit is visible again as soon as the user plays
		for (int i=0; i<40; ++i)
		{
			FakePortMidi::input.push_back(FakePortMidi::Message{0, 0x99, inputNote(Pad::SNARE), 100});
			bench.wait(5);
		}
		bench.wait(100);
		QTableView* pList = pDialog->findChild<QTableView*>("tableViewHits");
		HitGraphWidget* pGraph = pDialog->findChild<HitGraphWidget*>();
		QScrollBar* pTime = pGraph->findChild<QScrollBar*>();
		pDialog->findChild<QTabWidget*>("tabWidgetHits")->setCurrentWidget(pList);
		bench.wait(30);
		CHECK(pList->verticalScrollBar()->maximum()>0); // The list was hidden when it was filled
		CHECK_EQUAL(pList->verticalScrollBar()->value(), pList->verticalScrollBar()->maximum());
		pGraph->showHit(0);
		CHECK_EQUAL(pTime->value(), 0);
		pList->scrollToTop();
		pDialog->findChild<TriggerTableView*>()->selectRow(2);
		bench.wait(100);
		CHECK_EQUAL(pList->verticalScrollBar()->value(), 0); // Not without a new hit
		bench.wait(1500);
		bench.send(0x99, inputNote(Pad::SNARE), 100);
		bench.wait(100);
		CHECK_EQUAL(pList->verticalScrollBar()->value(), pList->verticalScrollBar()->maximum());
		const HitHistoryItemModel::Rows& rows = static_cast<HitHistoryItemModel*>(pList->model())->getRows();
		const int last = rows.back().hit.time-rows.front().hit.time+200; // Empty space before the first hit
		CHECK(pTime->value()>500);
		CHECK_EQUAL(last-pTime->value(), 900); // 1000 ms are visible, with a small space after the last hit

		// Save is enabled when there is something to save, without any question
		QPushButton* pSaveTriggers = pDialog->findChild<QPushButton*>("pushButtonSaveTriggers");
		QPushButton* pSaveKit = pDialog->findChild<QPushButton*>("pushButtonSave");
		CHECK(!pSaveTriggers->isEnabled());
		CHECK(!pSaveKit->isEnabled());
		Settings settings;
		TriggerItemModel* pTriggers = static_cast<TriggerItemModel*>(pDialog->findChild<TriggerTableView*>()->model());
		pTriggers->setCorrection(1, 33, 0, 0);
		CHECK(pSaveTriggers->isEnabled());
		CHECK(!pSaveKit->isEnabled());
		pSaveTriggers->click();
		CHECK(!pSaveTriggers->isEnabled());
		TriggerConfig config;
		CHECK(config.load(settings.getTriggersConfigFile()).isEmpty());
		CHECK_EQUAL(config.triggers[1].maskTime, 33);
		pTriggers->setMinimumVelocity(1, 21);
		CHECK(pSaveTriggers->isEnabled());
		QSpinBox* pMinimum = qobject_cast<QSpinBox*>(pDialog->findChild<TriggerTableView*>()->indexWidget(pTriggers->index(1, TriggerItemModel::COLUMN_MINIMUM_VELOCITY)));
		CHECK(pMinimum && pMinimum->value()==21);
		pMinimum->setValue(22);
		pSaveTriggers->click();
		CHECK(config.load(settings.getTriggersConfigFile()).isEmpty());
		CHECK_EQUAL(config.triggers[1].minimumVelocity, 22);

		QAbstractItemModel* pPads = pDialog->findChild<QTableView*>("tableViewDrumKit")->model();
		const QModelIndex index = pPads->index(3, 1);
		Pad::MidiDescription description = pPads->data(index, Qt::EditRole).value<Pad::MidiDescription>();
		description.color = "#102030";
		pPads->setData(index, QVariant::fromValue(description));
		CHECK(pSaveKit->isEnabled());
		CHECK(!pSaveTriggers->isEnabled());
		const auto readKit = [&]()
		{
			QFile file(QString::fromStdString(settings.getDrumKitConfigPath().string()));
			CHECK(file.open(QIODevice::ReadOnly));
			return file.readAll();
		};
		const QByteArray before = readKit();
		pSaveKit->click();
		CHECK(!pSaveKit->isEnabled());
		CHECK(readKit()!=before);
		CHECK_EQUAL(pTriggers->getTriggers()[1].maskTime, 33);
		bUsed = QApplication::activeModalWidget()==pDialog;
		pDialog->reject();
	});
	bench.pWindow->findChild<QAction*>("actionSettings")->trigger();
	Test::isDialogExpected() = false;
	CHECK(bUsed);
}

TEST(window, "a click on a cross shows the pad setting that ignored the hit")
{
	WindowBench bench;
	bench.getCurve("Ignored hits")->setVisible(true);
	const Slot::Ptr pSlot = bench.pSlots->selectionModel()->selectedIndexes().front().data(SlotItemModel::SLOT_ROLE).value<Slot::Ptr>();
	HiHatPedalElement& rPedal = getPedal(pSlot);
	const QTabBar* pTabs = bench.pWindow->findChild<QTabBar*>("tabBarPadSettings");

	CHECK_EQUAL(pTabs->count(), 4);
	for (int i=0; i<pTabs->count(); ++i)
	{
		CHECK(!pTabs->tabIcon(i).isNull());
	}
	bench.send(0xB9, 4, 0);
	rPedal.isCancelHitWhileOpen->set(true);
	rPedal.cancelOpenHitThreshold->set(80);
	rPedal.cancelOpenHitVelocity->set(50);
	bench.send(0x99, NOTE_HIHAT_EDGE, 40);
	bench.clickOnLastCross();
	CHECK_EQUAL(pTabs->tabText(pTabs->currentIndex()).toStdString(), std::string("Foot splash"));
	CHECK_EQUAL(bench.getSelectedPadSetting().toStdString(), std::string("Cancel while open"));

	bench.send(0xB9, 4, 127);
	rPedal.isFootCancelAfterPedalHit->set(true);
	rPedal.footCancelAfterPedalHitMaskTime->set(200);
	rPedal.footCancelAfterPedalHitVelocity->set(60);
	bench.send(0x99, inputNote(Pad::HIHAT_PEDAL), 90);
	bench.send(0x99, NOTE_HIHAT_EDGE, 45);
	bench.clickOnLastCross();
	CHECK_EQUAL(bench.getSelectedPadSetting().toStdString(), std::string("Cancel after a pedal hit"));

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
	CHECK_EQUAL(bench.getSelectedPadSetting().toStdString(), std::string("Cancel from the pedal speed"));

	// In the selected slot, also when slots are added
	for (int row : {1, 2})
	{
		if (row==2)
		{
			bench.pSlots->actions().front()->trigger();
		}
		bench.pSlots->setCurrentIndex(bench.pSlots->model()->index(row, 0));
		HiHatPedalElement& rSelected = getPedal(bench.pSlots->currentIndex().data(SlotItemModel::SLOT_ROLE).value<Slot::Ptr>());
		rSelected.isCancelHitWhileOpen->set(true);
		rSelected.cancelOpenHitThreshold->set(80);
		rSelected.cancelOpenHitVelocity->set(50);
		bench.send(0xB9, 4, 0);
		bench.send(0x99, NOTE_HIHAT_EDGE, 40);
		bench.clickOnLastCross();
		CHECK_EQUAL(bench.getSelectedPadSetting().toStdString(), std::string("Cancel while open"));
	}
}

#ifdef _WIN32
TEST(window, "the settings of a disabled detection are hidden")
{
	WindowBench bench;
	const Slot::Ptr pSlot = bench.pSlots->selectionModel()->selectedIndexes().front().data(SlotItemModel::SLOT_ROLE).value<Slot::Ptr>();
	HiHatPedalElement& rPedal = getPedal(pSlot);
	QTabBar* pTabs = bench.pWindow->findChild<QTabBar*>("tabBarPadSettings");
	TreeViewParameters* pTree = bench.pWindow->findChild<TreeViewParameters*>("treeViewPadSettings");
	const QAbstractItemModel* pModel = pTree->model();
	CHECK_EQUAL(pTabs->count(), 4);

	// Number of groups of each tab
	const std::vector<int> groups = {7, 4, 3, int(Pad::TYPE_COUNT)-1};
	for (int i=pTabs->count()-1; i>=0; --i)
	{
		pTabs->setCurrentIndex(i);
		CHECK_EQUAL(pModel->rowCount(), groups[i]);
	}

	// Only the groups that can be disabled are collapsed
	const int POSITION(2);
	const int SPEED(3);
	rPedal.isBlueDetectionByPosition->set(false);
	rPedal.isBlueDetectionBySpeed->set(true);
	pTabs->setCurrentIndex(1);
	pTabs->setCurrentIndex(0);
	CHECK(pTree->isExpanded(pModel->index(0, 0)));
	CHECK(pTree->isExpanded(pModel->index(1, 0)));
	CHECK(!pTree->isExpanded(pModel->index(POSITION, 0)));
	CHECK(pTree->isExpanded(pModel->index(SPEED, 0)));

	// With the mouse on the switch, then with undo
	QCheckBox* pSwitch = pTree->indexWidget(pModel->index(POSITION, 1))->findChild<QCheckBox*>();
	const QColor off = pSwitch->grab().toImage().pixelColor(pSwitch->rect().center());
	pSwitch->click();
	CHECK_EQUAL(off.saturation(), 0);
	CHECK(pSwitch->grab().toImage().pixelColor(pSwitch->rect().center()).saturation()>50);
	CHECK(rPedal.isBlueDetectionByPosition->get());
	CHECK(pTree->isExpanded(pModel->index(POSITION, 0)));
	bench.pWindow->findChild<QUndoStack*>()->undo();
	CHECK(!rPedal.isBlueDetectionByPosition->get());
	CHECK(!pTree->isExpanded(pModel->index(POSITION, 0)));

	// A group opened by the user stays opened when another one changes
	pTree->expand(pModel->index(POSITION, 0));
	pTree->indexWidget(pModel->index(SPEED, 1))->findChild<QCheckBox*>()->click();
	CHECK(!pTree->isExpanded(pModel->index(SPEED, 0)));
	CHECK(pTree->isExpanded(pModel->index(POSITION, 0)));
}

TEST(window, "theme and icons")
{
	WindowBench bench;
	QMenu* pMenu = bench.pWindow->findChild<QMenu*>("menuTheme");
	CHECK_EQUAL(pMenu->actions().size(), int(Theme::TYPE_COUNT));
	CHECK(pMenu->actions()[Theme::SYSTEM]->isChecked());

	const auto getInk = [](Icons::Type type, qreal ratio)
	{
		// Average brightness of the visible pixels
		const QImage image = Icons::get(type).pixmap(QSize(20, 20), ratio).toImage();
		CHECK_EQUAL(image.width(), int(20*ratio));
		int count = 0;
		int sum = 0;
		for (int y=0; y<image.height(); ++y)
		{
			for (int x=0; x<image.width(); ++x)
			{
				const QColor color = image.pixelColor(x, y);
				if (color.alpha()>100)
				{
					++count;
					sum += color.lightness();
				}
			}
		}
		CHECK(count>5);
		return count?sum/count:-1;
	};

	// Icon of the application: the drum is in the middle, the corners are transparent
	const QIcon& icon = bench.pWindow->windowIcon();
	CHECK_EQUAL(int(icon.availableSizes().size()), 9);
	for (int size : {16, 32, 256})
	{
		const QImage image = icon.pixmap(QSize(size, size), 1.).toImage();
		CHECK_EQUAL(image.width(), size);
		CHECK(image.pixelColor(size/2, size/2).lightness()>150);
		CHECK(image.pixelColor(0, 0).alpha()<50);
	}

	// In color, except when it is disabled
	const auto getSaturation = [](QIcon::Mode mode)
	{
		return Icons::get(Icons::OPEN).pixmap(QSize(20, 20), 1., mode).toImage().pixelColor(10, 7).saturation();
	};
	CHECK(getSaturation(QIcon::Normal)>150);
	CHECK(getSaturation(QIcon::Disabled)<60);

	for (Theme::Type theme : {Theme::DARK, Theme::LIGHT})
	{
		pMenu->actions()[theme]->trigger();
		CHECK_EQUAL(int(Theme::getSelected()), int(theme));

		// The platform of the tests has no color scheme
		QPalette palette;
		palette.setColor(QPalette::WindowText, theme==Theme::DARK?Qt::white:Qt::black);
		QApplication::setPalette(palette);
		for (int type=0; type<Icons::TYPE_COUNT; ++type)
		{
			CHECK_EQUAL(getInk(Icons::Type(type), 1.)>135, theme==Theme::DARK);
			CHECK_EQUAL(getInk(Icons::Type(type), 1.5)>135, theme==Theme::DARK);
		}

		// The title of a panel keeps its icon and its text with the style of each theme
		QDockWidget* pDock = bench.pWindow->findChild<QDockWidget*>("dockWidgetSlots");
		const QProxyStyle* pStyle = qobject_cast<const QProxyStyle*>(pDock->style());
		CHECK(pStyle!=nullptr);
		CHECK_EQUAL(pStyle->baseStyle()->name().toStdString(), Theme::getStyleName().toStdString());

		// A checked button is easy to see in Fusion, also when another window is in front
		const std::unique_ptr<QStyle> pFusion(Theme::createFusionStyle());
		QPushButton command;
		QToolButton tool;
		tool.setAutoRaise(true);
		for (QAbstractButton* pButton : std::initializer_list<QAbstractButton*>{&command, &tool})
		{
			QPalette colors(theme==Theme::DARK ? QColor(50, 50, 50) : QColor(240, 240, 240));
			colors.setColor(QPalette::Highlight, QColor(0, 120, 215));
			colors.setColor(QPalette::Inactive, QPalette::Highlight, Qt::gray);
			pButton->setStyle(pFusion.get());
			pButton->setPalette(colors);
			pButton->setCheckable(true);
			pButton->resize(60, 30);
			const auto getSaturation = [pButton](bool bChecked)
			{
				pButton->setChecked(bChecked);
				return pButton->grab().toImage().pixelColor(30, 15).saturation();
			};
			CHECK(getSaturation(false)<40);
			CHECK(getSaturation(true)>90);
		}
		const int titleHeight = pDock->widget()->geometry().top();
		CHECK(titleHeight>=16);
		const QImage title = pDock->grab(QRect(0, 0, pDock->width(), titleHeight)).toImage();
		int colored = 0;
		int ink = 0;
		const QColor background = title.pixelColor(title.width()/2, title.height()/2);
		for (int y=0; y<title.height(); ++y)
		{
			for (int x=0; x<title.width()/2; ++x)
			{
				const QColor color = title.pixelColor(x, y);
				colored += x<40 && color.saturation()>90;
				ink += x>=40 && std::abs(color.lightness()-background.lightness())>30; // In the tests, the color of the text can be the one of the other theme
			}
		}
		CHECK(colored>=15); // The purple of the icon
		CHECK(ink>=15); // The text, after the icon

		// Its two buttons have the colors of the theme, as the ones of a panel made now
		bench.wait(50);
		QDockWidget reference("Reference", bench.pWindow.get());
		const auto getButton = [](const QDockWidget& dock)
		{
			const QAbstractButton* pButton = dock.findChild<QAbstractButton*>("qt_dockwidget_closebutton");
			CHECK(pButton!=nullptr);
			return pButton ? pButton->icon().pixmap(QSize(16, 16)).toImage().convertToFormat(QImage::Format_ARGB32) : QImage();
		};
		CHECK(!getButton(reference).isNull());
		CHECK(getButton(*pDock)==getButton(reference));
	}
	QApplication::setPalette(QPalette());
	pMenu->actions()[Theme::SYSTEM]->trigger();
	CHECK_EQUAL(int(Theme::getSelected()), int(Theme::SYSTEM));
}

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

TEST(window, "what is used together is in the same frame")
{
	WindowBench bench;
	const auto getFrame = [](const QWidget* pParent, const char* szWidget)
	{
		const QWidget* pWidget = pParent->findChild<QWidget*>(szWidget);
		CHECK(pWidget!=nullptr);
		while (pWidget && !dynamic_cast<const GroupFrame*>(pWidget))
		{
			pWidget = pWidget->parentWidget();
		}
		return pWidget ? pWidget->objectName().toStdString() : std::string();
	};

	// Metronome: to play, what is played, how it sounds. The columns are the same in the three frames
	bench.pWindow->findChild<QDockWidget*>("dockWidgetMetronome")->raise();
	bench.wait(50);
	const MetronomeWidget* pMetronome = bench.pWindow->findChild<MetronomeWidget*>();
	for (const char* szName : {"pushButtonMetronome", "pushButtonTap", "spinBoxBpm", "comboBoxClock", "checkBoxStopWithDrums", "pushButtonSong"})
	{
		CHECK_EQUAL(getFrame(pMetronome, szName), std::string("frameMetronomePlay"));
	}
	for (const char* szName : {"spinBoxBeatCount", "clickPattern", "lineEditPattern", "comboBoxMuting"})
	{
		CHECK_EQUAL(getFrame(pMetronome, szName), std::string("frameMetronomeRhythm"));
	}
	for (const char* szName : {"checkBoxSound", "sliderVolume", "spinBoxDelay", "pushButtonLearnDelay", "pushButtonDelay"})
	{
		CHECK_EQUAL(getFrame(pMetronome, szName), std::string("frameMetronomeSound"));
	}
	const auto getLeft = [pMetronome](const char* szName) {return pMetronome->findChild<QWidget*>(szName)->mapTo(pMetronome, QPoint()).x();};
	CHECK_EQUAL(getLeft("spinBoxBpm"), getLeft("lineEditPattern"));
	CHECK_EQUAL(getLeft("spinBoxBpm"), getLeft("spinBoxDelay"));
	CHECK_EQUAL(getLeft("pushButtonTap"), getLeft("comboBoxDivision"));
	CHECK_EQUAL(getLeft("pushButtonTap"), getLeft("pushButtonSounds"));

	// Setlists: Delete is for the setlist, Remove the Song for one of its songs
	const SongsWidget* pSongs = bench.pWindow->findChild<SongsWidget*>();
	for (const char* szName : {"comboSetlist", "buttonDeleteSetlist", "buttonStartSetlist", "buttonSendSetlist", "labelSetlist"})
	{
		CHECK_EQUAL(getFrame(pSongs, szName), std::string("frameSetlist"));
	}
	for (const char* szName : {"editSetlistSearch", "treeSetlist", "buttonRemoveFromSetlist"})
	{
		CHECK_EQUAL(getFrame(pSongs, szName), std::string("frameSetlistSongs"));
	}
}

TEST(window, "the tabs of the panels and the slots have an icon")
{
	WindowBench bench;
	const auto countTabs = [&bench](bool bIcon)
	{
		int count = 0;
		for (const QTabBar* pTabBar : bench.pWindow->findChildren<QTabBar*>(QString(), Qt::FindDirectChildrenOnly))
		{
			for (int i=0; i<pTabBar->count(); ++i)
			{
				count += pTabBar->isVisible() && pTabBar->tabIcon(i).isNull()!=bIcon;
			}
		}
		return count;
	};
	// The icons of a group of tabs are shown together. If a name would be cut, only the selected tab keeps its name
	bool bIconsOnly = false;
	const auto checkRoom = [&bench, &bIconsOnly]()
	{
		for (const QTabBar* pTabBar : bench.pWindow->findChildren<QTabBar*>(QString(), Qt::FindDirectChildrenOnly))
		{
			int icons = 0;
			for (int i=0; i<pTabBar->count(); ++i)
			{
				icons += !pTabBar->tabIcon(i).isNull();
			}
			if (pTabBar->isVisible() && pTabBar->count()>0)
			{
				CHECK(icons==0 || icons==pTabBar->count());
				int names = 0;
				for (int i=0; i<pTabBar->count(); ++i)
				{
					names += pTabBar->fontMetrics().horizontalAdvance(pTabBar->tabText(i));
					CHECK(!pTabBar->tabText(i).isEmpty() && pTabBar->tabToolTip(i)==pTabBar->tabText(i)); // The name is still there
				}
				if (DockIcons::hasIconsOnly(pTabBar))
				{
					bIconsOnly = true;
					CHECK_EQUAL(icons, pTabBar->count());
					for (int i=0; i<pTabBar->count(); ++i)
					{
						const int name = pTabBar->fontMetrics().horizontalAdvance(pTabBar->tabText(i));
						CHECK(i==pTabBar->currentIndex() ? pTabBar->tabRect(i).width()>name : pTabBar->tabRect(i).width()<60);
					}
				}
				else
				{
					CHECK(names<=pTabBar->width());
					const int width = pTabBar->sizeHint().width()+(icons==0 ? pTabBar->count()*(pTabBar->iconSize().width()+4) : 0);
					CHECK_EQUAL(width<=pTabBar->width(), icons>0);
				}
			}
		}
	};
	bool bWith = false;
	bool bWithout = false;
	bench.pWindow->resize(3200, 900);
	std::vector<int> widths = {1600, 300};
	for (int width=480; width<=1120; width+=40) // Somewhere between, there is enough room for the names but not for the icons
	{
		widths.push_back(width);
	}
	widths.push_back(1600);
	for (int width : widths)
	{
		bench.pWindow->resizeDocks({bench.pWindow->findChild<QDockWidget*>("dockWidgetPadSettings")}, {width}, Qt::Horizontal);
		bench.wait(80);
		checkRoom();
		bWith = bWith || countTabs(true)>=5;
		bWithout = bWithout || countTabs(false)>=5;
	}
	CHECK(bWith);
	CHECK(bWithout);
	CHECK(bIconsOnly);
	CHECK(countTabs(true)>=5);

	// The name goes to the tab which is selected
	bench.pWindow->resizeDocks({bench.pWindow->findChild<QDockWidget*>("dockWidgetPadSettings")}, {300}, Qt::Horizontal);
	bench.wait(80);
	for (QTabBar* pTabBar : bench.pWindow->findChildren<QTabBar*>(QString(), Qt::FindDirectChildrenOnly))
	{
		if (pTabBar->isVisible() && DockIcons::hasIconsOnly(pTabBar))
		{
			for (int i=0; i<pTabBar->count(); ++i)
			{
				pTabBar->setCurrentIndex(i);
				bench.wait(30);
				CHECK(DockIcons::hasIconsOnly(pTabBar));
				checkRoom();
			}
		}
	}
	bench.pWindow->resizeDocks({bench.pWindow->findChild<QDockWidget*>("dockWidgetPadSettings")}, {1600}, Qt::Horizontal);
	bench.wait(80);

	// A panel moved to another group of tabs, or shown again
	QDockWidget* pSlots = bench.pWindow->findChild<QDockWidget*>("dockWidgetSlots");
	QDockWidget* pLogs = bench.pWindow->findChild<QDockWidget*>("dockWidgetLogs");
	const int before = countTabs(true);
	pLogs->show();
	bench.pWindow->tabifyDockWidget(pSlots, pLogs);
	bench.wait(80);
	checkRoom();
	CHECK(countTabs(true)>before);
	pLogs->hide();
	bench.wait(80);
	pLogs->show();
	bench.wait(80);
	checkRoom();
	CHECK(countTabs(true)>before);

	for (int row=0; row<bench.pSlots->model()->rowCount(); ++row)
	{
		CHECK(!bench.pSlots->model()->index(row, 0).data(Qt::DecorationRole).value<QIcon>().isNull());
	}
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

/**
 * Click on Learn Hi-Hat, then use the dialog.
 */
static bool learnHiHat(const WindowBench& bench, const std::function<void(HiHatLearnDlg&)>& use)
{
	bool bUsed = false;
	QTimer timer;
	QObject::connect(&timer, &QTimer::timeout, [&]()
	{
		if (HiHatLearnDlg* pDialog = qobject_cast<HiHatLearnDlg*>(QApplication::activeModalWidget()))
		{
			timer.stop();
			use(*pDialog);
			bUsed = true;
			if (pDialog->isVisible())
			{
				pDialog->reject();
			}
		}
	});
	timer.start(5);
	Test::isDialogExpected() = true;
	bench.pWindow->findChild<QPushButton*>("pushButtonLearnHiHat")->click();
	Test::isDialogExpected() = false;
	return bUsed;
}

TEST(hihatwindow, "learn the hi-hat with the metronome")
{
	FakeAudioOutput::Installer installer;
	WindowBench bench;
	const auto getSlot = [&](int row) {return bench.pSlots->model()->index(row, 0).data(SlotItemModel::SLOT_ROLE).value<Slot::Ptr>();};
	HiHatPedalElement& rockBand = getPedal(getSlot(0));
	HiHatPedalElement& elite = getPedal(getSlot(1));
	Metronome* pMetronome = bench.pWindow->findChild<Metronome*>();
	QUndoStack* pUndoStack = bench.pWindow->findChild<QUndoStack*>();
	const auto getTopTempo = [&]()
	{
		for (QAbstractButton* p : bench.pWindow->findChildren<QAbstractButton*>())
		{
			if (p->text().contains("bpm")) {return p->text().toStdString();}
		}
		return std::string("not found");
	};
	bench.pWindow->findChild<QDoubleSpinBox*>("spinBoxBpm")->setValue(133);
	const double bpm = pMetronome->getRhythm().bpm;
	CHECK_EQUAL(bpm, 133.);
	const std::string topTempo = getTopTempo();
	CHECK(topTempo.find("133 bpm")==0);

	// Only in its tab
	QPushButton* pButton = bench.pWindow->findChild<QPushButton*>("pushButtonLearnHiHat");
	QTabBar* pTabs = bench.pWindow->findChild<QTabBar*>("tabBarPadSettings");
	pTabs->setCurrentIndex(ParamItemProxyModel::TYPE_FLAMS);
	CHECK(!pButton->isVisible());
	pTabs->setCurrentIndex(ParamItemProxyModel::TYPE_HIHAT);
	CHECK(pButton->isVisible());

	const auto click = [](HiHatLearnDlg& dialog, const char* szName) {dialog.findChild<QPushButton*>(szName)->click();};
	const auto getText = [](HiHatLearnDlg& dialog, const char* szName) {return dialog.findChild<QLabel*>(szName)->text().toStdString();};
	const Foot foot = {"high closed position", 24, 88, 90, 50, 85, 8, 1, 1, 6};
	std::mt19937 generator(5);

	// The hits and the pedal of the drum kit
	bench.send(0xB9, 4, 127-20);
	CHECK(learnHiHat(bench, [&](HiHatLearnDlg& dialog)
	{
		CHECK_EQUAL(int(dialog.getStep()), int(HiHatLearnDlg::STEP_READY));
		CHECK_EQUAL(dialog.getLearner().getPosition(0), 20);
		CHECK(!dialog.findChild<QPushButton*>("pushButtonApply")->isVisible());
		click(dialog, "pushButtonStart");
		CHECK(pMetronome->isRunning());
		CHECK_EQUAL(pMetronome->getRhythm().bpm, 120.);
		CHECK_EQUAL(getText(dialog, "labelTitle"), std::string("Get ready..."));
		for (int i=0; i<8; ++i)
		{
			dialog.onBeat(PortMidiLibrary::now()/1000000, i%4==0 ? MidiSession::BEAT_MEASURE : MidiSession::BEAT_STRONG, MidiSession::SOURCE_METRONOME);
			CHECK_EQUAL(getText(dialog, "labelTitle"), i<4 ? "Get ready..." : "Closed hi-hat: "+std::to_string(8-i)); // The sticks first
		}
		bench.send(0x99, inputNote(Pad::HIHAT), 100); // Too early
		QElapsedTimer timer;
		timer.start();
		while (dialog.getStep()==HiHatLearnDlg::STEP_COUNT_CLOSED && timer.elapsed()<2000) {bench.wait(10);}
		CHECK_EQUAL(int(dialog.getStep()), int(HiHatLearnDlg::STEP_CLOSED));
		CHECK(timer.elapsed()<600); // Half a beat, the first hit can be a bit early
		CHECK_EQUAL(dialog.getLearner().getClosedHitCount(), 0);
		bench.send(0x99, inputNote(Pad::SNARE), 100);
		CHECK_EQUAL(getText(dialog, "labelHint"), std::string("You hit Snare, play on the hi-hat."));
		const auto play = [&]()
		{
			for (int i=0; i<HiHatLearnDlg::STILL_COUNT; ++i)
			{
				bench.send(0x99, inputNote(Pad::HIHAT), 100);
				bench.wait(170);
			}
		};
		play();
		CHECK_EQUAL(dialog.getLearner().getClosedHitCount(), 8);
		CHECK_EQUAL(int(dialog.getStep()), int(HiHatLearnDlg::STEP_COUNT_OPEN));
		CHECK_EQUAL(dialog.findChild<LearnScore*>()->getName().toStdString(), "quarters-hho");
		QMetaObject::invokeMethod(&dialog, "onCountEnd");
		bench.send(0x99, inputNote(Pad::HIHAT), 100); // Still closed
		CHECK_EQUAL(dialog.getLearner().getOpenHitCount(), 0);
		CHECK(getText(dialog, "labelHint").find("The pedal is not higher than before")==0);
		bench.wait(170);
		bench.send(0xB9, 4, 127-90);
		play();
		CHECK_EQUAL(dialog.getLearner().getOpenHitCount(), 8);
		CHECK_EQUAL(int(dialog.getStep()), int(HiHatLearnDlg::STEP_COUNT_RHYTHM));
		CHECK_EQUAL(dialog.findChild<LearnScore*>()->getName().toStdString(), "open-fourth-hhc");

		// The metronome is stopped from the main window
		pMetronome->setRunning(false);
		bench.wait(20);
		CHECK_EQUAL(int(dialog.getStep()), int(HiHatLearnDlg::STEP_READY));
		CHECK(getText(dialog, "labelHint").find("The metronome is stopped")==0);
	}));
	CHECK(!pMetronome->isRunning());
	CHECK_EQUAL(pMetronome->getRhythm().bpm, bpm);
	CHECK_EQUAL(getTopTempo(), topTempo);
	CHECK_EQUAL(pUndoStack->count(), 0);

	// A mistake in the rhythm, then the result
	HiHatLearner::Result result;
	const int securityPosition = rockBand.securityPosition->get();
	const int openSpeed = elite.openSpeed->get();
	CHECK(learnHiHat(bench, [&](HiHatLearnDlg& dialog)
	{
		click(dialog, "pushButtonStart");
		playHiHatLearning(dialog, foot, "xxxoxxx.", generator);
		CHECK_EQUAL(int(dialog.getStep()), int(HiHatLearnDlg::STEP_RHYTHM));
		CHECK_EQUAL(dialog.getLearner().getMeasureCount(), 1);
		CHECK(getText(dialog, "labelHint").find("This measure is not counted, a hit is missing")==0);
		click(dialog, "pushButtonStart"); // Retry
		CHECK_EQUAL(dialog.getLearner().getClosedHitCount(), 0);
		playHiHatLearning(dialog, foot, "xxxoxxxoxxxoxxxoxxxoxxxoxxxoxxxo", generator);
		CHECK_EQUAL(int(dialog.getStep()), int(HiHatLearnDlg::STEP_RESULT));
		CHECK(!pMetronome->isRunning());
		result = dialog.getResult();
		CHECK(result.bFound && !result.bUnchanged);
		CHECK_EQUAL(result.hitCount, 32);
		CHECK(result.rightCount>=31);
		CHECK(result.previousRightCount<result.rightCount); // Closed above the secured position
		CHECK_EQUAL(rockBand.securityPosition->get(), securityPosition);
		dialog.findChild<QCheckBox*>("checkBoxAllSlots")->setChecked(true);
		click(dialog, "pushButtonApply");
	}));
	CHECK_EQUAL(rockBand.securityPosition->get(), result.settings.securityPosition);
	CHECK_EQUAL(rockBand.openSpeed->get(), result.settings.openSpeed);
	CHECK_EQUAL(rockBand.closeSpeed->get(), result.settings.closeSpeed);
	CHECK(!rockBand.isBlueDetectionByPosition->get());
	CHECK(rockBand.isHalfOpenModeEnabled->get());
	CHECK(elite.securityPosition->get()>24 && elite.securityPosition->get()<45);
	CHECK(elite.controlPosThreshold->get()>elite.securityPosition->get());
	CHECK(!elite.isHalfOpenModeEnabled->get());

	// Only one command for all the slots
	CHECK_EQUAL(pUndoStack->count(), 1);
	pUndoStack->undo();
	CHECK_EQUAL(rockBand.securityPosition->get(), securityPosition);
	CHECK_EQUAL(elite.securityPosition->get(), securityPosition);
	CHECK_EQUAL(elite.openSpeed->get(), openSpeed);
	pUndoStack->redo();

	// The settings are now right
	CHECK(learnHiHat(bench, [&](HiHatLearnDlg& dialog)
	{
		click(dialog, "pushButtonStart");
		playHiHatLearning(dialog, foot, "xxxoxxxoxxxoxxxo", generator);
		QPushButton* pFinish = dialog.findChild<QPushButton*>("pushButtonNext");
		CHECK(pFinish->isVisible()); // 4 measures are enough
		pFinish->click();
		CHECK_EQUAL(int(dialog.getStep()), int(HiHatLearnDlg::STEP_RESULT));
		CHECK_EQUAL(dialog.getResult().hitCount, 16);
		CHECK(dialog.getResult().rightCount>=15);
		CHECK_EQUAL(dialog.findChild<QPushButton*>("pushButtonApply")->isEnabled(), !dialog.getResult().bUnchanged);
	}));
}

namespace
{
	/// Called while the next window is open, then this window is closed
	void onNextWindow(const std::function<void(QWidget*)>& check)
	{
		QTimer::singleShot(200, qApp, [check]()
		{
			QWidget* pDialog = QApplication::activeModalWidget();
			CHECK(pDialog!=nullptr);
			if (pDialog)
			{
				check(pDialog);
				pDialog->close();
			}
		});
	}

	/// One of the exercises of eProDrums, as a click on it
	void selectExercise(WindowBench& bench, int index)
	{
		ExerciseTree* pTree = bench.pWindow->findChild<ExerciseTree*>("treeExercises");
		const QString name = QFileInfo(Exercises::getProvidedFiles()[index]).completeBaseName();
		for (const ExerciseList::Node* pNode : bench.pWindow->findChild<Exercises*>()->getList().getExercises())
		{
			if (pNode->provided==name)
			{
				pTree->setCurrentItem(pTree->findItem(pNode->id));
				return;
			}
		}
		CHECK(!"this exercise is in the list");
	}

	/// @return "Folder[Exercise, Other[]], Exercise"
	std::string toText(const ExerciseList::Node& folder)
	{
		std::string text;
		for (const ExerciseList::Node::Ptr& pNode : folder.children)
		{
			text += (text.empty() ? "" : ", ")+pNode->name.toStdString()+(pNode->bFolder ? "["+toText(*pNode)+"]" : "");
		}
		return text;
	}

	/// In the pack, then in "My Scores"
	int findId(const ExerciseList& list, const QString& name)
	{
		std::vector<const ExerciseList::Node*> nodes = {&list.getScores(), &list.getRoot()};
		while (!nodes.empty())
		{
			const ExerciseList::Node* pNode = nodes.back();
			nodes.pop_back();
			if (pNode->name==name)
			{
				return pNode->id;
			}
			for (const ExerciseList::Node::Ptr& pChild : pNode->children)
			{
				nodes.push_back(pChild.get());
			}
		}
		return -1;
	}

	/// @param row Exercise of eProDrums
	QByteArray createResult(int row=0)
	{
		ExerciseTake take;
		take.score = FakeLilypond::read(FakeLilypond::getFiles()[row]);
		take.score.title = "My result";
		take.tempo = 100;
		take.begin = 1000;
		take.end = 9000;
		for (size_t i=0; i<take.score.getNotes().size(); ++i)
		{
			take.expected.push_back(ScoreMatcher::Expected{1000.+i*100, Pad::SNARE, Score::HIHAT_ANY, false, Score::FORCE_ANY, 0});
		}
		return QJsonDocument(take.toJson()).toJson(QJsonDocument::Compact);
	}
}

TEST(exercisewindow, "a folder is added at the first level from the menu of another one")
{
	WindowBench bench;
	ExerciseTree* pTree = bench.pWindow->findChild<ExerciseTree*>("treeExercises");
	const auto click = [pTree](QTreeWidgetItem* pItem, const QString& text)
	{
		pTree->scrollToItem(pItem);
		bool bFound = false;
		QTimer::singleShot(50, [&bFound, text]()
		{
			QMenu* pMenu = qobject_cast<QMenu*>(QApplication::activePopupWidget());
			for (QAction* pAction : pMenu ? pMenu->actions() : QList<QAction*>())
			{
				if (pAction->text()==text)
				{
					bFound = true;
					pAction->trigger();
				}
			}
			if (pMenu)
			{
				pMenu->close();
			}
		});
		emit pTree->customContextMenuRequested(pTree->visualItemRect(pItem).center());
		return bFound;
	};
	QTreeWidgetItem* pFirst = pTree->topLevelItem(0);
	pFirst->setExpanded(true);
	const int count = pFirst->childCount();
	CHECK(!click(pFirst->child(0), "New Root Folder")); // Only on the folders of the first level
	CHECK(click(pTree->topLevelItem(0), "New Root Folder"));
	CHECK_EQUAL(pTree->topLevelItemCount(), 7);
	CHECK_EQUAL(pTree->topLevelItem(0)->childCount(), count);
	CHECK(click(pTree->topLevelItem(0), "New Folder"));
	CHECK_EQUAL(pTree->topLevelItemCount(), 7);
	CHECK_EQUAL(pTree->topLevelItem(0)->childCount(), count+1);

	// The statistics of the exercise under the mouse: it is displayed. Not for a folder
	Exercises& rExercises = *bench.pWindow->findChild<Exercises*>();
	QTreeWidgetItem* pLast = pTree->topLevelItem(0);
	while (ExerciseTree::isFolder(pLast) && pLast->childCount()>0)
	{
		pLast->setExpanded(true);
		pLast = pLast->child(0);
	}
	CHECK(!ExerciseTree::isFolder(pLast));
	CHECK(!rExercises.isStatisticsVisible());
	click(pTree->topLevelItem(0), "Statistics...");
	CHECK(!rExercises.isStatisticsVisible());
	pTree->setCurrentItem(pLast); // As a click with the right button
	CHECK(click(pLast, "Statistics..."));
	CHECK(rExercises.isStatisticsVisible());
	CHECK(rExercises.getCurrentNode() && rExercises.getCurrentNode()->id==ExerciseTree::getId(pLast));
	rExercises.showStatistics(false);
}

TEST(exercisewindow, "the exercises are in folders, and the list is kept")
{
	QTemporaryDir dir;
	QStringList paths;
	for (int i=0; i<2; ++i)
	{
		paths << dir.filePath(QString("Song %1.exercise").arg(i+1));
		QFile file(paths.back());
		CHECK(file.open(QIODevice::WriteOnly));
		file.write(createResult(i));
	}
	const QString listPath = dir.filePath("Practice.exerciselist");
	{
		WindowBench bench;
		Exercises& rExercises = *bench.pWindow->findChild<Exercises*>();
		const ExerciseList& list = rExercises.getList();
		ExerciseTree* pTree = bench.pWindow->findChild<ExerciseTree*>("treeExercises");
		QLabel* pLabel = bench.pWindow->findChild<QLabel*>("labelList");
		QPlainTextEdit* pDescription = bench.pWindow->findChild<QPlainTextEdit*>("editDescription");
		CHECK_EQUAL(pLabel->text().toStdString(), "Drum lessons");
		const QList<QAction*> addProvided = bench.pWindow->findChild<QMenu*>("menuAddProvided")->actions();
		CHECK(addProvided.size()==4 && !addProvided[0]->isEnabled() && addProvided[1]->isEnabled());
		CHECK_EQUAL(pTree->topLevelItemCount(), 6);

		// Folder and sub-folder, with their names
		pTree->setCurrentItem(nullptr);
		ExercisesWidget* pWidget = bench.pWindow->findChild<ExercisesWidget*>();
		emit pWidget->signalAddFolder(pWidget->getSelectedFolder());
		CHECK_EQUAL(pLabel->text().toStdString(), "Drum lessons *");
		CHECK_EQUAL(pTree->topLevelItemCount(), 7);
		pTree->topLevelItem(6)->setText(0, "Songs");
		bench.wait(20);
		pTree->setCurrentItem(pTree->topLevelItem(6));
		emit pWidget->signalAddFolder(pWidget->getSelectedFolder());
		CHECK_EQUAL(pTree->topLevelItem(6)->childCount(), 1);
		pTree->topLevelItem(6)->child(0)->setText(0, "Hard <b>");
		bench.wait(20);
		pTree->topLevelItem(6)->setText(0, "  "); // Refused
		bench.wait(20);
		CHECK_EQUAL(pTree->topLevelItem(6)->text(0).toStdString(), "Songs");
		const int songs = findId(list, "Songs");
		const int hard = findId(list, "Hard <b>");

		// Files added to a folder ("Add Scores Here..."), then moved
		rExercises.open(paths, songs, 0);
		CHECK_EQUAL(toText(*list.find(songs)), "Song 1, Song 2, Hard <b>[]");
		CHECK_EQUAL(rExercises.getCurrent(), findId(list, "Song 2"));
		CHECK(pTree->findItem(rExercises.getCurrent())->font(0).bold());
		emit pTree->signalMoved({findId(list, "Song 1")}, hard, ExerciseList::END);
		CHECK_EQUAL(toText(*list.find(songs)), "Song 2, Hard <b>[Song 1]");
		emit pTree->signalMoved({hard}, songs, 0);
		CHECK_EQUAL(toText(*list.find(songs)), "Hard <b>[Song 1], Song 2");
		CHECK_EQUAL(rExercises.move({songs}, hard).toStdString(), "A folder can't be moved into itself.");

		// A real drop on a folder of the pack: the files do not go into the pack, but to "My Scores"
		QMimeData mime;
		mime.setUrls({QUrl::fromLocalFile(paths[0]), QUrl::fromLocalFile(dir.filePath("other.txt"))});
		bench.pWindow->findChild<QDockWidget*>("dockWidgetExercises")->raise();
		bench.wait(20);
		const QPointF position = pTree->visualItemRect(pTree->topLevelItem(0)).center();
		QDropEvent drop(position, Qt::CopyAction | Qt::MoveAction, &mime, Qt::LeftButton, Qt::NoModifier);
		QDragEnterEvent enter(position.toPoint(), Qt::CopyAction | Qt::MoveAction, &mime, Qt::LeftButton, Qt::NoModifier);
		QApplication::sendEvent(pTree->viewport(), &enter);
		CHECK(enter.isAccepted());
		QApplication::sendEvent(pTree->viewport(), &drop);
		CHECK(drop.isAccepted() && drop.dropAction()==Qt::CopyAction);
		bench.wait(30);
		CHECK_EQUAL(int(list.getRoot().children[0]->children.size()), 9);
		CHECK_EQUAL(toText(list.getScores()), "Dropped scores[Song 1]");
		CHECK(pWidget->isScores() && bench.pWindow->findChild<QTabBar*>("tabsLists")->tabText(1)=="My Scores (1)");
		CHECK(bench.pWindow->findChild<ExerciseTree*>("treeScores")->findItem(rExercises.getCurrent()));
		CHECK(rExercises.remove({rExercises.getCurrent()}).isEmpty());
		CHECK_EQUAL(rExercises.getCurrent(), int(ExerciseList::ROOT));
		CHECK_EQUAL(int(rExercises.getResults().size()), 3); // Export Everything still needs it

		pTree->findItem(hard)->setExpanded(false);
		pDescription->setPlainText("Exercises to improve my hi-hat\nSlowly");
		CHECK_EQUAL(list.description.toStdString(), "Exercises to improve my hi-hat\nSlowly");
		CHECK(rExercises.isListModified());
	}

	// Closed without saving: nothing is lost
	{
		WindowBench bench(QKeySequence(), false, false, true);
		Exercises& rExercises = *bench.pWindow->findChild<Exercises*>();
		const ExerciseList& list = rExercises.getList();
		CHECK_EQUAL(toText(*list.find(findId(list, "Songs"))), "Hard <b>[Song 1], Song 2");
		CHECK(!list.find(findId(list, "Hard <b>"))->bExpanded);
		CHECK_EQUAL(bench.pWindow->findChild<QPlainTextEdit*>("editDescription")->toPlainText().toStdString(), "Exercises to improve my hi-hat\nSlowly");
		CHECK(rExercises.isListModified());
		CHECK(rExercises.select(findId(list, "Song 1")).isEmpty()); // Its score is in the list
		CHECK_EQUAL(rExercises.getPlayer().getScore().title.toStdString(), "My result");

		CHECK_EQUAL(rExercises.saveList(listPath).toStdString(), "");
		CHECK_EQUAL(bench.pWindow->findChild<QLabel*>("labelList")->text().toStdString(), "Practice");
		CHECK(!rExercises.saveList(dir.filePath("nothing/x.exercisepack")).isEmpty());
		CHECK_EQUAL(rExercises.getListPath().toStdString(), listPath.toStdString());
	}

	// The file is read again: it can be changed on another computer
	{
		ExerciseList list;
		CHECK_EQUAL(list.read(listPath).toStdString(), "");
		list.description = "Changed";
		CHECK(list.write(listPath).isEmpty());
	}
	{
		WindowBench bench(QKeySequence(), false, false, true);
		Exercises& rExercises = *bench.pWindow->findChild<Exercises*>();
		CHECK(!rExercises.isListModified());
		CHECK_EQUAL(rExercises.getList().description.toStdString(), "Changed");
		rExercises.newList();
		CHECK_EQUAL(bench.pWindow->findChild<ExerciseTree*>("treeExercises")->topLevelItemCount(), 0);
		QMenu* pRecent = bench.pWindow->findChild<QMenu*>("menuRecentLists");
		CHECK_EQUAL(int(pRecent->actions().size()), 1);
		CHECK_EQUAL(bench.pWindow->findChild<QLabel*>("labelList")->text().toStdString(), "New pack");
		bench.pWindow->findChild<QMenu*>("menuAddProvided")->actions()[1]->trigger();
		CHECK_EQUAL(bench.pWindow->findChild<ExerciseTree*>("treeExercises")->topLevelItemCount(), 1);

		// Not saved: a question first
		Test::isDialogExpected() = true;
		onNextWindow([](QWidget* pDialog) {static_cast<QMessageBox*>(pDialog)->button(QMessageBox::Cancel)->click();});
		pRecent->actions().front()->trigger();
		CHECK_EQUAL(rExercises.getList().description.toStdString(), "");
		onNextWindow([](QWidget* pDialog) {static_cast<QMessageBox*>(pDialog)->button(QMessageBox::Discard)->click();});
		pRecent->actions().front()->trigger();
		Test::isDialogExpected() = false;
		CHECK_EQUAL(rExercises.getList().description.toStdString(), "Changed");
		CHECK(!rExercises.isListModified());
	}

	// The file is not there anymore, for example on a USB key: the copy is used
	CHECK(QFile::remove(listPath));
	WindowBench bench(QKeySequence(), false, false, true);
	CHECK_EQUAL(bench.pWindow->findChild<Exercises*>()->getList().description.toStdString(), "Changed");
}

TEST(exercisewindow, "an exercise takes the place of the graph, its hits follow the settings")
{
	FakeAudioOutput::Installer installer;
	WindowBench bench;
	QWidget* pView = bench.pWindow->findChild<ScoreView*>();
	ExerciseTree* pTree = bench.pWindow->findChild<ExerciseTree*>("treeExercises");
	QPushButton* pPlay = bench.pWindow->findChild<QPushButton*>("buttonPlayExercise");
	CHECK_EQUAL(pTree->topLevelItem(0)->childCount(), 9);
	CHECK(pView->isHidden() && !pPlay->isEnabled());

	selectExercise(bench, 0);
	CHECK(!pView->isHidden() && bench.pWindow->findChild<GraphSubWindow*>()->isHidden());
	CHECK(bench.pWindow->findChild<QPushButton*>("buttonScore")->isChecked());
	CHECK_EQUAL(bench.pWindow->findChild<QSpinBox*>("spinBoxTempo")->value(), 90);
	bench.wait(30);

	// The first notes are closed: the pedal is open
	const Slot::Ptr pSlot = bench.pSlots->selectionModel()->selectedIndexes().front().data(SlotItemModel::SLOT_ROLE).value<Slot::Ptr>();
	const HiHatPedalElement::Ptr pPedal = boost::dynamic_pointer_cast<HiHatPedalElement>(pSlot->getPads()[Pad::HIHAT_PEDAL]);
	pPedal->isBlueDetectionByPosition->set(true);
	pPedal->controlPosThreshold->set(40);
	pPedal->controlPosDelayTime->set(0);
	ExercisePlayer& rPlayer = bench.pWindow->findChild<Exercises*>()->getPlayer();
	bench.send(0xB9, 4, 127-80);
	bench.pWindow->findChild<QSpinBox*>("spinBoxTempo")->setValue(240);
	pPlay->click();
	CHECK_EQUAL(pPlay->text().toStdString(), "Stop");
	CHECK_EQUAL(rPlayer.getPosition().count, 4);
	FakeAudioOutput::pInstance.load()->play(48000*2, PortMidiLibrary::now()); // The count, and one measure: 2 s
	QElapsedTimer count;
	count.start();
	while (rPlayer.getPosition().count>0 && count.elapsed()<3000)
	{
		bench.wait(1);
	}
	for (int i=0; i<4; ++i)
	{
		bench.send(0x99, NOTE_HIHAT_EDGE, 100);
		bench.wait(110);
	}
	bench.wait(50);
	CHECK(rPlayer.getState()==ExercisePlayer::PLAYING);
	CHECK_EQUAL(rPlayer.getReport().counts[ScoreMatcher::WRONG_HIHAT], 4);
	pPlay->click();
	CHECK(rPlayer.getState()==ExercisePlayer::FINISHED);
	CHECK(!bench.pWindow->findChild<Metronome*>()->isRunning());
	CHECK_EQUAL(rPlayer.getReport().counts[ScoreMatcher::WRONG_HIHAT], 4);
	bench.wait(30);

	// The same hits with another setting
	pPedal->controlPosThreshold->set(100);
	for (QSpinBox* pSpinBox : bench.pWindow->findChildren<QSpinBox*>())
	{
		if (pSpinBox->toolTip().startsWith("Midi input buffer"))
		{
			pSpinBox->setValue(5);
		}
	}
	bench.wait(250);
	CHECK_EQUAL(rPlayer.getReport().counts[ScoreMatcher::WRONG_HIHAT], 0);
	CHECK_EQUAL(rPlayer.getReport().all.right, 4);

	// Back to the graph
	bench.pWindow->findChild<QPushButton*>("buttonLanes")->click();
	CHECK(pView->isHidden() && !bench.pWindow->findChild<GraphSubWindow*>()->isHidden());
	selectExercise(bench, 1);
	selectExercise(bench, 0); // The result is not lost
	CHECK_EQUAL(rPlayer.getReport().all.right, 4);
}

TEST(exercisewindow, "an exercise is drawn when it is opened")
{
	WindowBench bench;
	Exercises& rExercises = *bench.pWindow->findChild<Exercises*>();
	ExercisePlayer& rPlayer = rExercises.getPlayer();
	QPushButton* pPlay = bench.pWindow->findChild<QPushButton*>("buttonPlayExercise");
	QPushButton* pButton = bench.pWindow->findChild<QPushButton*>("buttonScoreMessage");
	const auto getId = [&rExercises](const char* pName) {return findId(rExercises.getList(), pName);};
	const auto wait = [&](ExercisePlayer::State state)
	{
		for (int i=0; i<200 && (rPlayer.getState()!=state || rExercises.getState()["exercise_state"]=="being drawn"); ++i)
		{
			bench.wait(20);
		}
		return rPlayer.getState()==state;
	};
	QStringList calls;
	const auto onShown = [&calls](const QString& error) {calls << (error.isEmpty() ? QString("shown") : error);};

	// The first time LilyPond is needed, then the drawing is kept
	const int first = getId("Find the beat");
	CHECK_EQUAL(rExercises.select(first, onShown).toStdString(), "");
	CHECK(!bench.pWindow->findChild<ScoreView*>()->isHidden() && !pPlay->isEnabled() && pButton->isHidden());
	CHECK_EQUAL(rExercises.getState()["exercise_state"].toString().toStdString(), "being drawn");
	CHECK(!rExercises.isDrawing()); // The list can be changed
	CHECK(wait(ExercisePlayer::READY) && pPlay->isEnabled());
	CHECK_EQUAL(calls.join('|').toStdString(), "shown");
	CHECK_EQUAL(rPlayer.getScore().title.toStdString(), "Find the beat");
	CHECK(rExercises.select(getId("Rests")).isEmpty() && rPlayer.getState()==ExercisePlayer::EMPTY);
	CHECK(rExercises.select(first).isEmpty() && rPlayer.getState()==ExercisePlayer::READY);

	// Several ones quickly: only the last one is shown
	calls.clear();
	rExercises.select(getId("Rests"), onShown);
	rExercises.select(getId("Eighth notes"), onShown);
	CHECK(wait(ExercisePlayer::READY));
	CHECK_EQUAL(calls.join('|').toStdString(), "Another exercise was selected.|shown");
	CHECK_EQUAL(rPlayer.getScore().title.toStdString(), "Eighth notes");

	// Removed, or another list, while it is drawn
	calls.clear();
	rExercises.select(getId("Around the drums"), onShown);
	CHECK(rExercises.remove({getId("Around the drums")}).isEmpty());
	rExercises.select(getId("The bass drum"), onShown);
	CHECK(rExercises.openProvidedList("Double pedal").isEmpty());
	bench.wait(300);
	CHECK_EQUAL(calls.join('|').toStdString(), "This exercise was removed.|Another exercise pack is open.");
	CHECK_EQUAL(rExercises.getState()["exercise_state"].toString().toStdString(), "no exercise");

	// The list of someone else
	QTemporaryDir dir;
	{
		ExerciseList list;
		for (const char* pSource : {"sn4 error", "sn4 #(system \"dir\")", "sn4 sn sn"})
		{
			ExerciseList::Node::Ptr pNode(new ExerciseList::Node);
			pNode->name = QString(pSource).mid(4, 6).trimmed();
			pNode->score.title = pNode->name;
			pNode->score.source = pSource;
			CHECK(list.add(std::move(pNode)).isEmpty());
		}
		CHECK(list.write(dir.filePath("friend.exercisepack")).isEmpty());
	}
	CHECK_EQUAL(rExercises.openList(dir.filePath("friend.exercisepack")).toStdString(), "");
	calls.clear();
	rExercises.select(getId("error"), onShown);
	CHECK(wait(ExercisePlayer::EMPTY));
	CHECK_EQUAL(int(calls.size()), 1);
	CHECK(calls.value(0).contains("this is not music") && pButton->text()=="Try Again" && !pButton->isHidden());
	pButton->click();
	CHECK_EQUAL(rExercises.getState()["exercise_state"].toString().toStdString(), "being drawn");
	CHECK(wait(ExercisePlayer::EMPTY) && !pButton->isHidden());

	// A program is never started without the agreement of the user
	calls.clear();
	rExercises.select(getId("#(syst"), onShown);
	CHECK_EQUAL(rExercises.getState()["exercise_state"].toString().toStdString(), "not drawn");
	CHECK(calls.value(0).contains("system") && calls.value(0).contains("someone you trust") && pButton->text()=="Draw This Score");
	pButton->click();
	CHECK(wait(ExercisePlayer::READY) && pButton->isHidden());

	// LilyPond can be too old: the user is not blocked
	rExercises.select(getId("error"), onShown);
	CHECK(wait(ExercisePlayer::EMPTY));
	QPushButton* pOther = bench.pWindow->findChild<QPushButton*>("buttonScoreMessageOther");
	CHECK(!pOther->isHidden() && pOther->text()=="Use Another LilyPond..." && !pOther->geometry().intersects(pButton->geometry()));
	const auto answer = [pOther](bool bChanged)
	{
		QString text;
		Test::isDialogExpected() = true;
		onNextWindow([&text, bChanged](QWidget* pDialog)
		{
			text = pDialog->findChild<QLabel*>("labelLilypond")->text();
			static_cast<QDialog*>(pDialog)->done(bChanged ? QDialog::Accepted : QDialog::Rejected);
		});
		pOther->click();
		Test::isDialogExpected() = false;
		return text;
	};
	const QVariant program = QSettings().value("LilypondProgram");
	CHECK(answer(false).contains("Another version can be used"));
	CHECK_EQUAL(rExercises.getState()["exercise_state"].toString().toStdString(), "not drawn");
	CHECK(QSettings().value("LilypondProgram")==program && !pOther->isHidden());
	answer(true); // The score is drawn again at once
	const QString state = rExercises.getState()["exercise_state"].toString();
	QSettings().setValue("LilypondProgram", program);
	CHECK(state=="being drawn" || (Lilypond().getProgram().isEmpty() && state=="not drawn"));
	CHECK(wait(ExercisePlayer::EMPTY));
}

TEST(exercisewindow, "without LilyPond, only the exercises already drawn are shown")
{
	const QByteArray path = qgetenv("PATH");
	const QVariant program = QSettings().value("LilypondProgram");
	QSettings().remove("LilypondProgram");
	qputenv("PATH", "");
	{
		WindowBench bench;
		Exercises& rExercises = *bench.pWindow->findChild<Exercises*>();
		const ExerciseList& list = rExercises.getList();
		QStringList calls;
		CHECK(rExercises.select(findId(list, "Study: your first song"), [&calls](const QString& error) {calls << error;}).isEmpty());
		QPushButton* pInstall = bench.pWindow->findChild<QPushButton*>("buttonScoreMessage");
		if (Lilypond().getProgram().isEmpty()) // It can also be in the usual folder
		{
			CHECK(calls.value(0).contains("not on this computer") && pInstall->text()=="Install LilyPond...");
			Test::isDialogExpected() = true;
			bool bAsked = false;
			onNextWindow([&bAsked](QWidget* pDialog) {bAsked = qobject_cast<LilypondDlg*>(pDialog)!=nullptr; static_cast<QDialog*>(pDialog)->reject();});
			pInstall->click();
			Test::isDialogExpected() = false;
			CHECK(bAsked && !pInstall->isHidden());
		}
		CHECK(rExercises.select(findId(list, "Rolls")).isEmpty() && rExercises.getPlayer().getState()==ExercisePlayer::READY);
		CHECK(pInstall->isHidden());
	}
	qputenv("PATH", path);
	QSettings().setValue("LilypondProgram", program);
}

TEST(exercisewindow, "LilyPond can't be downloaded, or only a part of it")
{
	const QDir dir(Lilypond::getDownloadDir());
	CHECK(dir.path().contains("eProDrumsTests"));
	struct Cleaner
	{
		~Cleaner()
		{
			QNetworkProxy::setApplicationProxy(QNetworkProxy(QNetworkProxy::DefaultProxy));
			QDir(Lilypond::getDownloadDir()).removeRecursively();
			Test::isDialogExpected() = false;
		}
	} cleaner;
	Test::isDialogExpected() = true;

	// Not complete: another one is used, or none
	const QString folder = "lilypond-9.0.0";
	CHECK(dir.mkpath(folder+"/bin"));
	for (const char* pName : {"lilypond", "lilypond.exe"})
	{
		QFile program(dir.filePath(folder+"/bin/"+pName));
		CHECK(program.open(QIODevice::WriteOnly));
	}
	CHECK(!Lilypond().getProgram().contains(folder));
	QFile marker(dir.filePath(folder+'/'+Lilypond::getDownloadMarker()));
	CHECK(marker.open(QIODevice::WriteOnly));
	CHECK(Lilypond().getProgram().contains(folder));

	// No network
	quint16 port = 0;
	{
		QTcpServer server;
		CHECK(server.listen(QHostAddress::LocalHost));
		port = server.serverPort();
	}
	QNetworkProxy::setApplicationProxy(QNetworkProxy(QNetworkProxy::HttpProxy, "127.0.0.1", port));
	const auto wait = [](int ms) {QEventLoop loop; QTimer::singleShot(ms, &loop, &QEventLoop::quit); loop.exec();};
	const auto countArchives = [&dir]() {return QDir(dir.path()).entryList({"*.zip", "*.gz"}, QDir::Files).size();};
	QString error;
	QTimer timer;
	QObject::connect(&timer, &QTimer::timeout, [&error]()
	{
		if (QMessageBox* pBox = qobject_cast<QMessageBox*>(QApplication::activeModalWidget()))
		{
			error = pBox->text();
			pBox->close();
		}
	});
	timer.start(20);
	{
		LilypondDlg dialog(nullptr);
		dialog.show();
		QPushButton* pDownload = dialog.findChild<QPushButton*>("buttonDownload");
		pDownload->click();
		CHECK(!pDownload->isEnabled());
		for (int i=0; i<300 && error.isEmpty(); ++i) {wait(20);}
		CHECK(error.contains("can't be downloaded"));
		wait(20);
		CHECK(pDownload->isEnabled() && dialog.isVisible()); // It can be tried again
		CHECK_EQUAL(int(countArchives()), 0);
	}

	// Cancelled while it waits for the site
	error.clear();
	QTcpServer server;
	CHECK(server.listen(QHostAddress::LocalHost));
	QNetworkProxy::setApplicationProxy(QNetworkProxy(QNetworkProxy::HttpProxy, "127.0.0.1", server.serverPort()));
	{
		LilypondDlg dialog(nullptr);
		dialog.show();
		dialog.findChild<QPushButton*>("buttonDownload")->click();
		wait(100);
		CHECK_EQUAL(error.toStdString(), ""); // For example Qt without https
		CHECK_EQUAL(int(countArchives()), 1);
		dialog.reject();
	}
	CHECK_EQUAL(int(countArchives()), 0);
}

TEST(window, "a score on the full screen")
{
	FakeAudioOutput::Installer installer;
	WindowBench bench;
	ScoreView* pView = bench.pWindow->findChild<ScoreView*>();
	QWidget* pFullScreen = bench.pWindow->findChild<QWidget*>("scoreWindow");
	QAction* pAction = bench.pWindow->findChild<QAction*>("actionFullScreenScore");
	QToolButton* pButton = bench.pWindow->findChild<QToolButton*>("buttonFullScreen");
	CHECK(pFullScreen->isHidden() && !pAction->isEnabled() && !pButton->isEnabled()); // No score
	QWidget* pParent = pView->parentWidget();

	selectExercise(bench, 0);
	CHECK(pAction->isEnabled() && pButton->isEnabled());
	bench.pWindow->findChild<QPushButton*>("buttonLanes")->click();
	pAction->trigger(); // Also from the graph
	bench.wait(30);
	CHECK(!pFullScreen->isHidden() && pView->window()==pFullScreen && pView->isVisible());
	CHECK(bench.pWindow->findChild<QPushButton*>("buttonScore")->isChecked());

	// The same tempo and the same exercise in the two windows
	QSpinBox* pTempo = bench.pWindow->findChild<QSpinBox*>("spinBoxTempo");
	QSpinBox* pFullScreenTempo = pFullScreen->findChild<QSpinBox*>("spinBoxTempoFullScreen");
	CHECK_EQUAL(pFullScreenTempo->value(), 90);
	pFullScreenTempo->setValue(120);
	CHECK_EQUAL(pTempo->value(), 120);
	pTempo->setValue(100);
	CHECK_EQUAL(pFullScreenTempo->value(), 100);
	QPushButton* pPlay = pFullScreen->findChild<QPushButton*>("buttonPlayFullScreen");
	ExercisePlayer& rPlayer = bench.pWindow->findChild<Exercises*>()->getPlayer();
	pPlay->click();
	CHECK(rPlayer.isPlaying() && !pFullScreenTempo->isEnabled());
	CHECK_EQUAL(pPlay->text().toStdString(), "Stop");
	pPlay->click();
	CHECK(!rPlayer.isPlaying());

	// The view goes back above the time bar
	pFullScreen->findChild<QPushButton*>("buttonLeaveFullScreen")->click();
	bench.wait(30);
	CHECK(pFullScreen->isHidden() && pView->parentWidget()==pParent && pView->isVisible());
	CHECK(pView->geometry().bottom()<bench.pWindow->findChild<TimeBar*>()->geometry().top());

	// Closed with the keyboard, or with the graph
	pButton->click();
	CHECK(!pFullScreen->isHidden());
	pFullScreen->close();
	CHECK(pFullScreen->isHidden() && pView->parentWidget()==pParent);
	pButton->click();
	bench.pWindow->findChild<QPushButton*>("buttonClassic")->click();
	CHECK(pFullScreen->isHidden() && pView->isHidden() && pView->parentWidget()==pParent);

	// The application is closed from the full screen
	pAction->trigger();
	bench.pWindow->close();
	CHECK(pFullScreen->isHidden() && pView->parentWidget()==pParent);
}

namespace
{
	/// Assistant connected to the window
	class McpClient
	{
	public:
		explicit McpClient(const QString& address): _url(address) {}

		/// @return Status of the reply, 0 if there is none
		int post(const QByteArray& body, QByteArray& rReply, const QByteArray& origin=QByteArray(), const QByteArray& type="application/json")
		{
			QNetworkRequest request(_url);
			request.setHeader(QNetworkRequest::ContentTypeHeader, type);
			request.setRawHeader("Accept", "application/json, text/event-stream");
			if (!origin.isEmpty())
			{
				request.setRawHeader("Origin", origin);
			}
			QNetworkReply* pReply = _manager.post(request, body);
			QElapsedTimer timer;
			timer.start();
			while (!pReply->isFinished() && timer.elapsed()<5000) {WindowBench::wait(5);}
			rReply = pReply->readAll();
			pReply->deleteLater();
			return pReply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
		}

		const QJsonObject call(const QString& method, const QJsonObject& params=QJsonObject())
		{
			QByteArray reply;
			const int id = ++_id; // Another call can be done while this one waits
			CHECK_EQUAL(post(QJsonDocument(QJsonObject{{"jsonrpc", "2.0"}, {"id", id}, {"method", method}, {"params", params}}).toJson(), reply), 200);
			const QJsonObject object = QJsonDocument::fromJson(reply).object();
			CHECK_EQUAL(object["id"].toInt(), id);
			return object;
		}

		QJsonObject useTool(const QString& name, const QJsonObject& arguments, bool bError=false)
		{
			const QJsonObject result = call("tools/call", QJsonObject{{"name", name}, {"arguments", arguments}})["result"].toObject();
			const QString text = result["content"][0]["text"].toString();
			if (result["isError"].toBool()!=bError)
			{
				std::cerr << name.toStdString() << ": " << text.left(300).toStdString() << std::endl;
			}
			CHECK_EQUAL(result["isError"].toBool(), bError);
			CHECK(!text.isEmpty());
			return bError ? QJsonObject{{"error", text}} : QJsonDocument::fromJson(text.toUtf8()).object();
		}

	private:
		QUrl					_url;
		QNetworkAccessManager	_manager;
		int						_id = 0;
	};
}

TEST(mcp, "an assistant reads a result and proposes some settings")
{
	WindowBench bench;
	Exercises* pExercises = bench.pWindow->findChild<Exercises*>();
	CHECK(!pExercises->getServer().isRunning()); // Never without the agreement of the user
	CHECK_EQUAL(pExercises->getServer().start(0).toStdString(), ""); // Any free port
	McpClient client(pExercises->getServer().getAddress());

	const QJsonObject info = client.call("initialize", QJsonObject{{"protocolVersion", "2025-03-26"}, {"capabilities", QJsonObject()}})["result"].toObject();
	CHECK_EQUAL(info["protocolVersion"].toString().toStdString(), "2025-03-26");
	CHECK(info["capabilities"].toObject().contains("tools") && !info["instructions"].toString().isEmpty());
	const QString& instructions = info["instructions"].toString();
	CHECK(instructions.contains("To learn and practice: 1. get_statistics"));
	CHECK(instructions.indexOf("5. change_settings.")>0 && instructions.indexOf("5. change_settings.")<2000); // The end is not read by some assistants
	QByteArray reply;
	CHECK_EQUAL(client.post("{\"jsonrpc\":\"2.0\",\"method\":\"notifications/initialized\"}", reply), 202);
	CHECK_EQUAL(client.post("{", reply), 200);
	CHECK(reply.contains("-32700"));
	CHECK(info["capabilities"].toObject().contains("resources") && !info["capabilities"]["resources"].toObject().contains("subscribe"));
	CHECK(client.call("server/discover").contains("error")); // Only in the new version
	CHECK(client.call("subscriptions/listen").contains("error"));
	CHECK(!client.call("ping")["result"].toObject().contains("resultType"));
	CHECK_EQUAL(client.call("resources/list")["result"]["resources"].toArray().size(), 5);
	const QJsonValue content = client.call("resources/read", QJsonObject{{"uri", "eprodrums://state"}})["result"]["contents"][0];
	CHECK_EQUAL(QJsonDocument::fromJson(content["text"].toString().toUtf8()).object()["exercise_state"].toString().toStdString(), "no exercise");
	CHECK(client.call("resources/read", QJsonObject{{"uri", "eprodrums://exercise/result"}})["result"]["contents"][0]["text"].toString().contains("nothing"));
	CHECK(client.call("resources/read", QJsonObject{{"uri", "file:///C:/"}}).contains("error"));
	CHECK_EQUAL(int(client.call("tools/list")["result"].toObject()["tools"].toArray().size()), 72);

	// The programs check the schemas, a tool which has been used must not change them
	client.useTool("list_exercises", QJsonObject());
	client.useTool("get_state", QJsonObject());
	for (const QJsonValue& tool : client.call("tools/list")["result"]["tools"].toArray())
	{
		const QJsonObject schema = tool["inputSchema"].toObject();
		CHECK(schema["type"]=="object" && schema["properties"].isObject());
		CHECK(!schema.contains("required") || schema["required"].isArray());

		// Only what can lose something without an undo
		const QString name = tool["name"].toString();
		CHECK_EQUAL(tool["annotations"]["destructiveHint"].toBool(), QStringList({"configuration", "change_kit", "edit_exercise_pack", "edit_players", "edit_setlist", "edit_yarg_career", "exercise_pack_file"}).contains(name));
		CHECK(!tool["annotations"]["destructiveHint"].toBool() || !tool["annotations"]["readOnlyHint"].toBool(true));
	}

	// Requests ready to use
	CHECK(info["capabilities"].toObject().contains("prompts"));
	const QJsonArray prompts = client.call("prompts/list")["result"]["prompts"].toArray();
	CHECK_EQUAL(prompts.size(), 3);
	const QJsonArray tools = client.call("tools/list")["result"]["tools"].toArray();
	for (const QJsonValue& prompt : prompts)
	{
		CHECK(!prompt["title"].toString().isEmpty() && !prompt["description"].toString().isEmpty());
		const QJsonValue message = client.call("prompts/get", QJsonObject{{"name", prompt["name"]}, {"arguments", QJsonObject{{"details", "Too many\nhits"}}}})["result"]["messages"][0];
		CHECK_EQUAL(message["role"].toString().toStdString(), "user");
		const QString text = message["content"]["text"].toString();
		CHECK(text.contains("Too many hits") && !client.call("prompts/get", QJsonObject{{"name", prompt["name"]}})["result"]["messages"][0]["content"]["text"].toString().contains("noticed"));

		// The tools that it names exist
		QRegularExpressionMatchIterator it = QRegularExpression("\\b[a-z]+(_[a-z]+)+\\b").globalMatch(text);
		while (it.hasNext())
		{
			const QString word = it.next().captured();
			CHECK(word=="learn_flams" || word=="scan_values" || word=="max_interval_ms" || std::any_of(tools.begin(), tools.end(), [&word](const QJsonValue& tool) {return tool["name"]==word;}));
		}
	}
	CHECK(client.call("prompts/get", QJsonObject{{"name", "analyze_session"}, {"arguments", QJsonObject{{"session", "evening.csv"}}}})["result"]["messages"][0]["content"]["text"].toString().contains("evening.csv"));
	CHECK(client.call("prompts/get", QJsonObject{{"name", "unknown"}}).contains("error"));
	CHECK(pExercises->getNames().contains("Hi-hat: closed and open")); // Used by tune_hihat

	// Not from a web page
	CHECK_EQUAL(client.post("{}", reply, "https://example.com"), 403);
	CHECK_EQUAL(client.post("{}", reply, QByteArray(), "text/plain"), 415);
	McpClient other(pExercises->getServer().getAddress().replace("/mcp", "/other"));
	CHECK_EQUAL(other.post("{}", reply), 404);

	CHECK_EQUAL(client.useTool("get_state", QJsonObject())["exercise_state"].toString().toStdString(), "no exercise");
	CHECK(client.useTool("get_result", QJsonObject(), true)["error"].toString().contains("not played yet"));
	CHECK(client.useTool("list_settings", QJsonObject{{"filter", "hihat"}})["settings"].toArray().size()>20);
	CHECK(client.useTool("list_settings", QJsonObject{{"filtre", "hihat"}}, true)["error"].toString().contains("filter"));
	QJsonObject exercise{{"title", "Test"}, {"instructions", "Play"}, {"lilypond", "hhc4 #(system \"dir\")"}, {"tempo", 90}};
	CHECK(client.useTool("show_exercise", exercise, true)["error"].toString().contains("system"));

	// Eight open hits, the threshold is too high
	const Slot::Ptr pSlot = bench.pSlots->selectionModel()->selectedIndexes().front().data(SlotItemModel::SLOT_ROLE).value<Slot::Ptr>();
	const HiHatPedalElement::Ptr pPedal = boost::dynamic_pointer_cast<HiHatPedalElement>(pSlot->getPads()[Pad::HIHAT_PEDAL]);
	pPedal->isBlueDetectionByPosition->set(true);
	pPedal->isBlueDetectionBySpeed->set(false);
	pPedal->isBlueDetectionByAcceleration->set(false);
	pPedal->isBlueDetectionByAccent->set(false);
	pPedal->isHalfOpenModeEnabled->set(false);
	pPedal->securityPosition->set(5);
	pPedal->controlPosThreshold->set(100);
	ExerciseTake take;
	CHECK_EQUAL(take.score.load("<svg xmlns='http://www.w3.org/2000/svg' viewBox='0 0 10 10'/>", "music\nwritten 0.0 1 0.0 0 openhihat\nwritten 0.5 2 0.0 0 closedhihat\nlength 1.0\nscore\nsignature 0.0 4 4\nnote 1 0.0\nnote 2 0.5\n").toStdString(), "");
	take.tempo = 120;
	take.begin = 2000;
	take.end = 10000;
	for (int time=2000; time<10000; time+=1000)
	{
		const bool bOpen = time%2000==0;
		take.expected.push_back(ScoreMatcher::Expected{double(time), Pad::HIHAT, bOpen ? Score::HIHAT_OPEN : Score::HIHAT_CLOSED, false, Score::FORCE_ANY, 0});
		take.messages.push_back(MidiSession::Message{time-300, 0xB9, 4, bOpen ? 127-60 : 127, QString()});
		take.messages.push_back(MidiSession::Message{time+10, 0x99, NOTE_HIHAT_EDGE, 100, QString()});
	}
	ExercisePlayer& rPlayer = pExercises->getPlayer();
	rPlayer.setTake(take, take.play(*bench.getKit(), *pSlot, 0));
	const QJsonObject result = client.useTool("get_result", QJsonObject());
	CHECK_EQUAL(result["right"].toInt(), 4);
	CHECK_EQUAL(result["wrong_hi-hat_state"].toInt(), 4);
	CHECK_EQUAL(result["errors"].toArray().size(), 4);
	CHECK_EQUAL(result["errors"][0]["pedal_around_hit"][3]["position"].toInt(), 60);
	CHECK_EQUAL(result["pedal_at_hits"]["open"]["median"].toInt(), 60);
	CHECK_EQUAL(result["pedal_at_hits"]["closed"]["max"].toInt(), 0);

	const QJsonObject changes{{"hihat.position.threshold", 30}};
	CHECK_EQUAL(client.useTool("try_settings", QJsonObject{{"changes", changes}})["right_after"].toInt(), 8);
	CHECK_EQUAL(pPedal->controlPosThreshold->get(), 100);
	CHECK(client.useTool("try_settings", QJsonObject{{"changes", QJsonObject{{"hihat.position.threshold", 300}}}}, true)["error"].toString().contains("127"));
	CHECK(client.useTool("try_settings", QJsonObject{{"changes", QJsonObject{{"unknown", 3}}}}, true)["error"].toString().contains("unknown"));

	const QJsonValue scan = client.useTool("try_settings", QJsonObject{{"scan_key", "hihat.position.threshold"}, {"scan_values", QJsonArray({20, 50, 70})}})["scan"];
	CHECK_EQUAL(scan[0]["right"].toInt(), 8);
	CHECK_EQUAL(scan[1]["right"].toInt(), 8);
	CHECK_EQUAL(scan[2]["right"].toInt(), 4);
	client.useTool("try_settings", QJsonObject{{"scan_key", "unknown"}, {"scan_values", QJsonArray({20})}}, true);
	client.useTool("try_settings", QJsonObject(), true);

	// The user decides
	QWidget* pGroup = bench.pWindow->findChild<QWidget*>("groupProposal");
	client.useTool("change_settings", QJsonObject{{"changes", changes}, {"reason", "<b>Open</b> at 60"}});
	CHECK(!pGroup->isHidden());
	CHECK(bench.pWindow->findChild<QLabel*>("labelProposal")->text().contains("&lt;b&gt;Open")); // Only text
	bench.pWindow->findChild<QPushButton*>("buttonRejectProposal")->click();
	CHECK_EQUAL(client.useTool("get_state", QJsonObject())["changes"].toArray().last()["state"].toString().toStdString(), "rejected");
	CHECK_EQUAL(pPedal->controlPosThreshold->get(), 100);
	client.useTool("change_settings", QJsonObject{{"changes", changes}, {"reason", "Open at 60"}});
	bench.pWindow->findChild<QPushButton*>("buttonApplyProposal")->click();
	CHECK(pGroup->isHidden());
	CHECK_EQUAL(client.useTool("get_state", QJsonObject())["changes"].toArray().last()["state"].toString().toStdString(), "accepted");
	CHECK_EQUAL(pPedal->controlPosThreshold->get(), 30);
	bench.wait(200);
	CHECK_EQUAL(rPlayer.getReport().all.right, 8);
	QUndoStack* pUndo = bench.pWindow->findChild<QUndoStack*>();
	pUndo->undo();
	CHECK(pPedal->controlPosThreshold->get()!=30);
	pPedal->controlPosThreshold->set(100);

	// Without an assistant
	bench.wait(200);
	bench.pWindow->findChild<QPushButton*>("buttonFindSettings")->click();
	CHECK(!pGroup->isHidden());
	bench.pWindow->findChild<QPushButton*>("buttonApplyProposal")->click();
	bench.wait(200);
	CHECK_EQUAL(rPlayer.getReport().all.right, 8);
	const int threshold = pPedal->controlPosThreshold->get();
	CHECK(threshold>10 && threshold<50); // Far from the two positions
	pExercises->getServer().stop();
	CHECK_EQUAL(client.post("{}", reply), 0);
}

TEST(mcp, "the command line gives the port")
{
	CHECK_EQUAL(CommandLine::parse({}).mcpPort, 0);
	CHECK_EQUAL(CommandLine::parse({}).error, "");
	CHECK_EQUAL(CommandLine::parse({"--mcp"}).mcpPort, int(McpServer::DEFAULT_PORT));
	CHECK_EQUAL(CommandLine::parse({"--mcp", "47900"}).mcpPort, 47900);
	CHECK_EQUAL(CommandLine::parse({"--mcp=47900"}).mcpPort, 47900);
	const CommandLine& help = CommandLine::parse({"--mcp", "--help"});
	CHECK(help.bHelp && help.mcpPort==McpServer::DEFAULT_PORT && help.error.empty());
	CHECK(CommandLine::getHelp().find("--mcp")!=std::string::npos);
	const std::vector<std::vector<std::string>> wrongs = {{"--mcp", "0"}, {"--mcp", "65536"}, {"--mcp=-1"}, {"--mcp", "abc"}, {"--unknown"}};
	for (const std::vector<std::string>& wrong : wrongs)
	{
		const CommandLine& commandLine = CommandLine::parse(wrong);
		CHECK(!commandLine.error.empty() && commandLine.mcpPort==0);
	}
}

namespace
{
	/// A window with a connected assistant
	struct ToolBench : public WindowBench
	{
		const FakeAudioOutput::Installer installer; ///< The tools can play an exercise: a computer without a sound card would stop it

		ToolBench():
			rExercises(*pWindow->findChild<Exercises*>()),
			error(rExercises.getServer().start(0)),
			client(rExercises.getServer().getAddress())
		{
			CHECK_EQUAL(error.toStdString(), "");
		}

		~ToolBench() {QSettings().remove("ExerciseAssistantDirect");}

		const QJsonObject use(const QString& name, const QJsonObject& arguments=QJsonObject()) {return client.useTool(name, arguments);}
		QString refuse(const QString& name, const QJsonObject& arguments=QJsonObject()) {return client.useTool(name, arguments, true)["error"].toString();}
		QString getLastChange() {return use("get_state")["changes"].toArray().last()["state"].toString();}
		void answer(bool bAccepted) {pWindow->findChild<QPushButton*>(bAccepted ? "buttonApplyProposal" : "buttonRejectProposal")->click();}
		QJsonValue getValue(const QString& key) {return use("list_settings")["application_values"][key];}
		Slot::Ptr getSlot(int row) const {return pSlots->model()->index(row, 0).data(SlotItemModel::SLOT_ROLE).value<Slot::Ptr>();}

		Exercises&	rExercises;
		QString		error;
		McpClient	client;
	};
}

/// One display for each thing that the user does: see ActivityBar
TEST(windowactivity, "each activity has its panels, and keeps what the user opens and closes")
{
	struct Closer // The layouts are saved when the window is closed
	{
		Closer() {clear();}
		~Closer() {clear();}
		static void clear()
		{
			for (const char* szKey : {"activity", "activities", "windowState", "windowDocks"}) {QSettings().remove(szKey);}
		}
	} closer;
	const auto getPanels = [](const MainWindow& window)
	{
		QStringList names;
		for (const QDockWidget* pDock : window.findChildren<QDockWidget*>(QString(), Qt::FindDirectChildrenOnly))
		{
			if (!pDock->isHidden())
			{
				names << pDock->objectName().mid(QString("dockWidget").size());
			}
		}
		names.sort();
		return names.join(' ').toStdString();
	};
	const auto getButton = [](const MainWindow& window, const QString& key) {return window.findChild<QPushButton*>("buttonActivity_"+key);};
	const auto isInFront = [](const MainWindow& window, const QString& name)
	{
		const QList<QTabBar*> tabBars = window.findChildren<QTabBar*>(QString(), Qt::FindDirectChildrenOnly);
		const QString title = window.findChild<QDockWidget*>("dockWidget"+name)->windowTitle();
		return std::any_of(tabBars.begin(), tabBars.end(), [&title](const QTabBar* pTabBar) {return !pTabBar->isHidden() && pTabBar->tabText(pTabBar->currentIndex())==title;});
	};
	const auto toggle = [](const MainWindow& window, const QString& name) {window.findChild<QDockWidget*>("dockWidget"+name)->toggleViewAction()->trigger();};
	const std::string ALL = "Analysis Exercises Metronome Mixer PadSettings Slots Song Timing Week";
	{
		// The first time: everything, as before
		ToolBench bench;
		MainWindow& window = *bench.pWindow;
		const auto click = [&](const char* szKey) {getButton(window, szKey)->click(); bench.wait(30);};
		const auto getView = [&]() {return bench.use("show_view");};
		const QTabWidget* pPages = window.findChild<QTabWidget*>("tabSongs");
		CHECK(getButton(window, "everything")->isChecked());
		CHECK_EQUAL(getPanels(window), ALL);

		click("drum_kit");
		CHECK_EQUAL(getPanels(window), std::string("Analysis PadSettings Slots Timing"));
		CHECK(isInFront(window, "Slots"));
		CHECK_EQUAL(getView()["center"].toString().toStdString(), "lanes");
		click("practice");
		CHECK_EQUAL(getPanels(window), std::string("Exercises Metronome Mixer Week"));
		CHECK(isInFront(window, "Exercises"));
		CHECK_EQUAL(getView()["center"].toString().toStdString(), "score");
		click("yarg");
		CHECK_EQUAL(getPanels(window), std::string("Mixer Slots Song Week"));
		CHECK(isInFront(window, "Song"));
		CHECK_EQUAL(getView()["center"].toString().toStdString(), "songs");
		CHECK_EQUAL(pPages->currentIndex(), 0);
		click("rehearsal");
		CHECK_EQUAL(getPanels(window), std::string("Metronome Mixer"));
		CHECK(isInFront(window, "Mixer"));
		CHECK_EQUAL(pPages->currentIndex(), 1);
		CHECK_EQUAL(bench.use("get_state")["activity"].toString().toStdString(), "rehearsal");
		click("everything");
		CHECK_EQUAL(getPanels(window), ALL);
		CHECK_EQUAL(getView()["center"].toString().toStdString(), "lanes");

		// Opened and closed by the user: still there, and nothing changes in the other ones
		click("practice");
		toggle(window, "Timing");
		toggle(window, "Mixer");
		window.findChild<QPushButton*>("buttonClassic")->click();
		CHECK_EQUAL(getPanels(window), std::string("Exercises Metronome Timing Week"));
		click("yarg");
		CHECK_EQUAL(getPanels(window), std::string("Mixer Slots Song Week"));
		click("practice");
		CHECK_EQUAL(getPanels(window), std::string("Exercises Metronome Timing Week"));
		CHECK_EQUAL(getView()["center"].toString().toStdString(), "classic");
		window.findChild<QPushButton*>("buttonLanes")->click();
		click("practice"); // Already there
		CHECK(getButton(window, "practice")->isChecked());

		// Opened by a command: not kept. A panel of the user that a command shows again stays
		click("rehearsal");
		window.findChild<QPushButton*>("buttonSongs")->click();
		CHECK_EQUAL(getPanels(window), std::string("Metronome Mixer Song"));
		click("drum_kit");
		window.findChild<QToolButton*>("buttonMetronome")->click();
		CHECK_EQUAL(getPanels(window), std::string("Analysis Metronome PadSettings Slots Timing"));
		click("rehearsal");
		CHECK_EQUAL(getPanels(window), std::string("Metronome Mixer"));
		click("drum_kit");
		CHECK_EQUAL(getPanels(window), std::string("Analysis Metronome PadSettings Slots Timing"));

		// A command which opens another panel: the one of the user is in front again the next time
		click("yarg");
		window.findChild<QDockWidget*>("dockWidgetExercises")->show(); // As Practice from a song
		window.findChild<QDockWidget*>("dockWidgetExercises")->raise();
		bench.wait(30);
		CHECK(isInFront(window, "Exercises"));
		click("drum_kit");
		click("yarg");
		CHECK_EQUAL(getPanels(window), std::string("Mixer Slots Song Week"));
		CHECK(isInFront(window, "Song"));

		click("drum_kit");
		for (const char* szFront : {"Timing", "Slots"})
		{
			bench.use("show_view", QJsonObject{{"tab", QString(szFront).toLower()}});
			window.findChild<QDockWidget*>("dockWidgetSong")->show(); // As at the end of a song
			window.findChild<QDockWidget*>("dockWidgetSong")->raise();
			bench.wait(30);
			CHECK(isInFront(window, "Song"));
			click("yarg");
			click("drum_kit");
			CHECK_EQUAL(getPanels(window), std::string("Analysis Metronome PadSettings Slots Timing"));
			CHECK(isInFront(window, szFront));
		}
		click("yarg");

		// The setlists are only for the rehearsal
		window.findChild<QPushButton*>("buttonLanes")->click();
		click("rehearsal");
		click("yarg");
		window.findChild<QPushButton*>("buttonSongs")->click();
		CHECK_EQUAL(pPages->currentIndex(), 0);
		click("drum_kit");

		// Only the display of this activity goes back to its first place
		window.findChild<QAction*>("actionDefaultLayout")->trigger();
		CHECK_EQUAL(getPanels(window), std::string("Analysis PadSettings Slots Timing"));

		// The assistant does the same things
		QJsonObject view = bench.use("show_view", QJsonObject{{"activity", "practice"}, {"tab", "undo"}});
		CHECK_EQUAL(view["activity"].toString().toStdString(), "practice");
		CHECK_EQUAL(getPanels(window), std::string("Exercises Metronome Timing Undo Week"));
		view = bench.use("show_view", QJsonObject{{"activity", "yarg"}, {"center", "graph"}});
		CHECK_EQUAL(view["center"].toString().toStdString(), "lanes");
		bench.use("show_view", QJsonObject{{"activity", "practice"}, {"hide_tab", "undo"}});
		CHECK_EQUAL(getPanels(window), std::string("Exercises Metronome Timing Week"));
		bench.refuse("show_view", QJsonObject{{"activity", "unknown"}});
		bench.use("show_view", QJsonObject{{"tab", "exercises"}});
		bench.wait(30);
		window.close();
	}
	{
		// The next start
		ToolBench bench;
		MainWindow& window = *bench.pWindow;
		CHECK(getButton(window, "practice")->isChecked());
		CHECK_EQUAL(getPanels(window), std::string("Exercises Metronome Timing Week"));
		CHECK(isInFront(window, "Exercises"));
		CHECK_EQUAL(bench.use("show_view")["center"].toString().toStdString(), "score");
		getButton(window, "everything")->click();
		CHECK_EQUAL(getPanels(window), ALL);

		// A score on the full screen comes back in the window
		bench.use("show_exercise", QJsonObject{{"title", "A bar"}, {"instructions", "Slowly"}, {"tempo", 60}, {"lilypond", "\\score {\n  \\new DrumStaff \\drummode {sn4 sn sn sn}\n  \\layout {}\n}"}});
		CHECK(bench.use("show_view", QJsonObject{{"full_screen", true}})["full_screen"].toBool());
		const QJsonObject view = bench.use("show_view", QJsonObject{{"activity", "yarg"}});
		CHECK(!view["full_screen"].toBool());
		CHECK_EQUAL(view["center"].toString().toStdString(), "songs");
		CHECK_EQUAL(getPanels(window), std::string("Mixer Slots Song Week"));
	}
}

TEST(windowactivity, "the buttons of the activities in a narrow window")
{
	WindowBench bench;
	MainWindow& window = *bench.pWindow;
	const QWidget* pBar = window.findChild<QWidget*>("activityBar");
	const QList<QPushButton*> buttons = pBar->findChildren<QPushButton*>();
	CHECK_EQUAL(int(buttons.size()), 5);
	const auto getNames = [&]()
	{
		QStringList names;
		for (const QPushButton* pButton : buttons) {names << pButton->text();}
		return names.join(',').toStdString();
	};
	for (QDockWidget* pDock : window.findChildren<QDockWidget*>(QString(), Qt::FindDirectChildrenOnly))
	{
		pDock->hide(); // Their size is not the subject
	}
	const auto check = [&]()
	{
		// At the right of all the menus
		const QMenuBar* pMenuBar = window.menuBar();
		const int left = pBar->mapTo(pMenuBar, QPoint(0, 0)).x();
		for (QAction* pAction : pMenuBar->actions())
		{
			const QRect rect = pMenuBar->actionGeometry(pAction);
			CHECK(!rect.isEmpty() && rect.right()<left);
		}
		CHECK(left+pBar->width()<=pMenuBar->width());
	};
	window.resize(1500, 800);
	bench.wait(50);
	CHECK_EQUAL(getNames(), std::string("Drum Kit,Practice,YARG,Rehearsal,Everything"));
	check();
	window.menuBar()->setFixedWidth(800);
	bench.wait(50);
	CHECK_EQUAL(getNames(), std::string(",,,,Everything"));
	check();
	for (const char* szKey : {"yarg", "everything"}) // A short name, then a long one
	{
		window.findChild<QPushButton*>(QString("buttonActivity_")+szKey)->click();
		bench.wait(50);
		CHECK_EQUAL(pBar->width(), pBar->sizeHint().width());
		check();
	}
	for (const char* szKey : {"activity", "activities"}) {QSettings().remove(szKey);}
}

TEST(windowactivity, "the first display of an activity has its panel in front")
{
	for (const char* szKey : {"activity", "activities", "windowState", "windowDocks"}) {QSettings().remove(szKey);}
	for (const auto& front : {std::make_pair("practice", "dockWidgetExercises"), std::make_pair("yarg", "dockWidgetSong"), std::make_pair("rehearsal", "dockWidgetMixer"), std::make_pair("drum_kit", "dockWidgetSlots")})
	{
		WindowBench bench;
		MainWindow& window = *bench.pWindow;
		QDockWidget* pFront = window.findChild<QDockWidget*>(front.second);
		const auto getFront = [&window]()
		{
			QString title;
			for (const QTabBar* pTabBar : window.findChildren<QTabBar*>(QString(), Qt::FindDirectChildrenOnly))
			{
				title = pTabBar->isHidden() ? title : pTabBar->tabText(pTabBar->currentIndex());
			}
			return title.toStdString();
		};
		for (QDockWidget* pDock : window.tabifiedDockWidgets(pFront)) // The user reads it, then another one
		{
			pFront->raise();
			pDock->raise();
		}
		pFront->raise();
		bench.wait(30);
		window.findChild<QPushButton*>(QString("buttonActivity_")+front.first)->click();
		bench.wait(30);
		CHECK_EQUAL(getFront(), pFront->windowTitle().toStdString());
		window.findChild<QAction*>("actionDefaultLayout")->trigger();
		bench.wait(30);
		CHECK_EQUAL(getFront(), pFront->windowTitle().toStdString());
		for (const char* szKey : {"activity", "activities"}) {QSettings().remove(szKey);}
	}
}

/**
 * An exercise for YARG: the window which prepares it, the exercises which are written, and the tools of the assistant.
 */
TEST(yargexercise, "the small score of an invented fill shows its fill")
{
	// All the fills begin with the same bar of groove: their small scores must not be the same
	const std::vector<YargExercise::Part>& fills = YargExercise::createFills({{SongChart::YELLOW, SongChart::BLUE}}, 4, 1);
	const auto draw = [](const YargExercise::Part& part)
	{
		QImage image(190, 62, QImage::Format_ARGB32);
		image.fill(Qt::white);
		QPainter painter(&image);
		YargPartView::paint(painter, image.rect(), part, Qt::black, Qt::gray);
		return image;
	};
	CHECK_EQUAL(int(fills.size()), 4);
	for (size_t i=0; i<fills.size(); ++i)
	{
		CHECK_EQUAL(int(YargPartView::getFirstBar(fills[i])), 1);
		for (size_t j=0; j<i; ++j)
		{
			CHECK(draw(fills[i])!=draw(fills[j]));
		}
	}

	// The other parts are drawn from their first bar
	YargExercise::Part pattern = fills[0];
	pattern.kind = YargExercise::Part::PATTERN;
	CHECK_EQUAL(int(YargPartView::getFirstBar(pattern)), 0);
	CHECK(draw(pattern)!=draw(fills[0]));
	pattern.bars[1] = fills[1].bars[1];
	CHECK(draw(pattern)==draw([&]() {YargExercise::Part other = fills[1]; other.kind = YargExercise::Part::PATTERN; return other;}()));
}

TEST(yargexercise, "window, manager and assistant")
{
	const QTemporaryDir dir;
	const QString yargBefore = YargListener::defaultDirectory;
	YargListener::defaultDirectory = dir.path();
	ToolBench bench;
	Songs& rSongs = *bench.pWindow->findChild<Songs*>();
	SongTab* pTab = bench.pWindow->findChild<SongTab*>();
	const auto waitFor = [&bench](const std::function<bool()>& condition)
	{
		for (int i=0; i<3000 && !condition(); ++i) // Long: the sounds are written, and the computer can be busy
		{
			bench.wait(10);
		}
		CHECK(condition());
	};
	bench.pWindow->findChild<QPushButton*>("buttonSongs")->click();
	waitFor([&]() {return rSongs.getHistory().isRead() && !rSongs.getHistory().isReading();});

	// A pattern which is missed in four songs
	FakeHistory history;
	history.today = QDate::currentDate();
	for (int song=0; song<6; ++song)
	{
		const QString title = QString("Song %1").arg(song+1);
		history.addSong(title, song<4 ? "Rock" : "Metal", 3, 100+20*song);
		for (int day : {20, 10, 2})
		{
			SongHistory::Play& rPlay = history.addPlay(title, day+song, song==5 ? 99.6 : 80+song*3);
			history.addRow(rPlay, "0.0 0.5 24.5", SongBeats::MEDIUM, 100, {0.03, 0.03, 0.03});
			history.addRow(rPlay, "0.1 0.5 24.5", SongBeats::MEDIUM, 100, {0.03, 0.03, 0.03});
			if (song<4)
			{
				history.addRow(rPlay, "0.0 0.5 24.5 36.0", SongBeats::MEDIUM, 25, {0.1, 0.05, 0.05, 0.7});
			}
		}
	}
	rSongs.getHistory().setData(history.data);
	pTab->showPage(SongTab::PAGE_ALL);
	bench.wait(50);

	// An exercise for YARG with what the user misses: nothing is written before they say so
	const Songs::ExerciseProposal& idea = rSongs.getExerciseIdea();
	CHECK_EQUAL(int(std::count_if(idea.recipe.parts.begin(), idea.recipe.parts.end(), [](const YargExercise::Part& part) {return part.kind==YargExercise::Part::PATTERN;})), 1);
	CHECK_EQUAL(idea.recipe.title.toStdString(), std::string("Drum Exercise 1"));
	CHECK(rSongs.getExerciseIdea().recipe.seed!=rSongs.getExerciseIdea().recipe.seed); // Other fills each time
	rSongs.setExerciseSounds(Songs::SIMPLE_SOUNDS);
	rSongs.setExerciseDirectory(dir.filePath("YARG Songs"));
	QLabel* pPanelSongs = bench.pWindow->findChild<QLabel*>("labelPatternSongs");
	CHECK(pPanelSongs && pPanelSongs->text().contains(" songs: "));
	CHECK(bench.pWindow->findChild<QLabel*>("labelYargExerciseContent")->text().contains("written by eProDrums around"));
	CHECK_EQUAL(bench.pWindow->findChild<QPushButton*>("buttonYargManager")->text().toStdString(), std::string("My Exercises (0)..."));
	{
		YargExerciseDlg dialog(&rSongs, bench.pWindow.get());
		dialog.prepare();
		waitFor([&dialog]() {return !dialog.isBusy();});
		QListWidget* pParts = dialog.findChild<QListWidget*>("listYargParts");
		QTabWidget* pTabs = dialog.findChild<QTabWidget*>("tabsYargExercise");
		QPushButton* pWrite = dialog.findChild<QPushButton*>("buttonYargWrite");
		QLabel* pState = dialog.findChild<QLabel*>("labelYargState");
		QLabel* pSummary = dialog.findChild<QLabel*>("labelYargSummary");
		const int partCount = pParts->count();
		CHECK(partCount>=2);
		CHECK_EQUAL(pTabs->tabText(1).toStdString(), std::string("My exercises (0)"));
		CHECK(dialog.findChild<QLabel*>("labelYargSounds")->text().contains("simple sounds"));
		CHECK(dialog.findChild<QLabel*>("labelYargDirectory")->text().contains("does not read this folder yet"));

		// The order of the parts, one part less, then back
		const QString first = dialog.getRecipe().parts[0].key;
		dialog.movePart(0, 1);
		CHECK(dialog.getRecipe().parts[1].key==first);
		pParts->findChildren<QToolButton*>("buttonYargRemovePart")[1]->click();
		waitFor([&]() {return pParts->count()==partCount-1;});
		CHECK(dialog.getRecipe().parts[0].key!=first && (partCount<3 || dialog.getRecipe().parts[1].key!=first));
		dialog.findChildren<QPushButton*>("buttonYargAdd")[0]->click();
		waitFor([&]() {return pParts->count()==partCount;});
		CHECK(dialog.getRecipe().parts.back().key==first);
		const int proposed = int(dialog.findChildren<QPushButton*>("buttonYargAdd").size());
		dialog.findChild<QPushButton*>("buttonYargOtherFills")->click();
		CHECK(proposed>0 && !dialog.findChildren<QPushButton*>("buttonYargAdd").isEmpty());
		CHECK_EQUAL(pParts->count(), partCount); // Only what is proposed changes

		// How it is played
		dialog.findChild<QSpinBox*>("spinYargTempo")->setValue(200);
		dialog.findChild<QSpinBox*>("spinYargRepeat")->setValue(2);
		dialog.findChild<QCheckBox*>("checkYargRandom")->setChecked(true);
		pParts->findChildren<QSpinBox*>("spinYargPartRepeat")[0]->setValue(5);
		CHECK(pSummary->text().contains("played 2 times, then 1 random part"));
		const YargExercise::Recipe& recipe = dialog.getRecipe();
		CHECK_EQUAL(recipe.randomCount, 1);
		CHECK_EQUAL(recipe.repeatCount, 2);
		CHECK_EQUAL(recipe.parts[0].repeatCount, 5);
		CHECK_EQUAL(recipe.tempo, 200);
		const double length = YargExercise::createLayout(recipe).length;
		dialog.findChild<QSpinBox*>("spinYargFit")->setValue(1);
		dialog.findChild<QPushButton*>("buttonYargFit")->click();
		CHECK(YargExercise::createLayout(dialog.getRecipe()).length<length);

		CHECK(pWrite->isEnabled());
		pWrite->click();
		waitFor([pState]() {return pState->text().startsWith("The exercise \"Drum Exercise 1\" is written");});
		CHECK(QFileInfo::exists(dir.filePath("YARG Songs/Drum Exercise 1/notes.mid")));
		CHECK(QFileInfo::exists(dir.filePath("YARG Songs/Drum Exercise 1/song.opus")));
		CHECK(pState->text().contains("Only once"));
		CHECK_EQUAL(pTabs->tabText(1).toStdString(), std::string("My exercises (1)"));

		// The window goes on with this exercise: it is written again, not a second time
		CHECK_EQUAL(pWrite->text().toStdString(), std::string("Write This Exercise Again"));
		dialog.findChild<QLineEdit*>("editYargTitle")->setText("Tom Reading");
		pWrite->click();
		waitFor([pState]() {return pState->text().startsWith("The exercise \"Tom Reading\" is written");});
		CHECK(!QFileInfo::exists(dir.filePath("YARG Songs/Drum Exercise 1")));
		CHECK_EQUAL(int(rSongs.getWrittenExercises().size()), 1);
		CHECK_EQUAL(rSongs.getWrittenExercises()[0].info.recipe.tempo, 200);
		CHECK_EQUAL(rSongs.getWrittenExercises()[0].info.sounds.toStdString(), std::string("Simple sounds"));
		CHECK_EQUAL(rSongs.getNewExerciseTitle().toStdString(), std::string("Drum Exercise 1"));

		// The sounds of YARG are not on this computer: nothing is written before the user chooses
		const QString yargDirectory = DrumSamples::yargDirectory;
		const QString launcherSettings = DrumSamples::launcherSettings;
		DrumSamples::yargDirectory = dir.filePath("No YARG");
		DrumSamples::launcherSettings = dir.filePath("No launcher/settings.json");
		dialog.setSounds(QString());
		waitFor([&dialog]() {return !dialog.isBusy();});
		CHECK(!dialog.findChild<QFrame*>("frameYargSounds")->isHidden());
		CHECK(dialog.findChild<QLabel*>("labelYargWarning")->text().contains("Nothing is written before you choose"));
		CHECK(!pWrite->isEnabled());
		CHECK(!dialog.findChild<QPushButton*>("buttonYargListen")->isEnabled());
		CHECK(bench.refuse("write_yarg_exercise", QJsonObject{{"title", "No sound"}}).contains("nothing is written"));
		{
			// Even if it is asked: never other sounds than the chosen ones
			YargExercise::Recipe noSound = dialog.getRecipe();
			noSound.title = "No sound";
			QString writeError;
			bool bAnswered = false;
			rSongs.writeExercise(noSound, QString(), &dialog, [&](const QString& error, const QString&, const YargExercise::Result&)
			{
				writeError = error;
				bAnswered = true;
			});
			waitFor([&bAnswered]() {return bAnswered;});
			CHECK(writeError.contains("nothing is written"));
			CHECK(QDir(dir.filePath("YARG Songs")).entryList({"No sound*"}, QDir::Dirs).isEmpty());
		}
		dialog.findChild<QPushButton*>("buttonYargKeepSimple")->click();
		waitFor([&dialog]() {return !dialog.isBusy();});
		CHECK(dialog.findChild<QFrame*>("frameYargSounds")->isHidden());
		CHECK(pWrite->isEnabled());
		CHECK(rSongs.getExerciseSounds()==Songs::SIMPLE_SOUNDS);

		// Listen: two bars with these sounds, then the button is ready again
		{
			FakeAudioOutput::Installer installer;
			QPushButton* pListen = dialog.findChild<QPushButton*>("buttonYargListen");
			CHECK(pListen->isEnabled());
			pListen->click();
			CHECK_EQUAL(pListen->text().toStdString(), std::string("Stop"));
			FakeAudioOutput::pInstance.load()->play(48000, 0);
			bench.wait(20);
			CHECK_EQUAL(pListen->text().toStdString(), std::string("Stop"));
			FakeAudioOutput::pInstance.load()->play(48000*20, 0); // Until the end
			waitFor([pListen]() {return pListen->text()=="Listen";});
			CHECK(!FakeAudioOutput::pInstance);
			pListen->click();
			CHECK_EQUAL(pListen->text().toStdString(), std::string("Stop"));
			pListen->click();
			CHECK_EQUAL(pListen->text().toStdString(), std::string("Listen"));
			CHECK(!FakeAudioOutput::pInstance);
		}

		// The sounds of YARG where its launcher installs it: the folder is in its settings
		QDir().mkpath(dir.filePath("Games/YARG Installs/abc/installation/YARG_Data/StreamingAssets/drumSfx"));
		QDir().mkpath(dir.filePath("No launcher"));
		QFile settings(DrumSamples::launcherSettings);
		CHECK(settings.open(QIODevice::WriteOnly));
		settings.write(QJsonDocument(QJsonObject{{"downloadLocation", QDir::toNativeSeparators(dir.filePath("Games"))}}).toJson());
		settings.close();
		CHECK(DrumSamples::findYarg().isEmpty()); // No sound in this folder yet
		QFile sound(dir.filePath("Games/YARG Installs/abc/installation/YARG_Data/StreamingAssets/drumSfx/vel1pad0smp0.opus"));
		CHECK(sound.open(QIODevice::WriteOnly));
		sound.close();
		CHECK(DrumSamples::findYarg().endsWith("/drumSfx"));
		CHECK(DrumSamples::findYarg(dir.filePath("Games")).endsWith("/drumSfx"));
		DrumSamples::yargDirectory = yargDirectory;
		DrumSamples::launcherSettings = launcherSettings;

		// The manager: the exercise can be changed, or removed
		YargExercisesPage* pManager = dialog.findChild<YargExercisesPage*>();
		CHECK(pManager->findChild<QLabel*>("labelYargPlays")->text().startsWith("Not played in YARG yet"));
		CHECK(pManager->findChild<QLabel*>("labelYargFacts")->text().contains("200 bpm"));
		CHECK(!pManager->findChild<QPushButton*>("buttonYargRemove")->isEnabled());
		pManager->findChild<QPushButton*>("buttonYargEdit")->click();
		CHECK_EQUAL(pTabs->currentIndex(), 0);
		CHECK(dialog.findChild<QLabel*>("labelYargContext")->text().contains("\"Tom Reading\""));
		CHECK_EQUAL(dialog.getRecipe().tempo, 200);
		CHECK_EQUAL(int(dialog.getRecipe().parts.size()), int(rSongs.getWrittenExercises()[0].info.recipe.parts.size()));

		// Exercises of the list: one exercise for YARG, or one for each
		const std::vector<ExerciseList::Node*>& nodes = rSongs.getExercises().getList().getExercises();
		dialog.setExercises({nodes[0]->id, nodes[1]->id});
		waitFor([&dialog]() {return !dialog.isBusy();});
		CHECK_EQUAL(int(dialog.getRecipe().parts.size()), 2);
		CHECK_EQUAL(dialog.getRecipe().parts[0].kind, int(YargExercise::Part::EXERCISE));
		CHECK_EQUAL(dialog.getRecipe().parts[0].name.toStdString(), nodes[0]->name.toStdString());
		CHECK(!dialog.findChildren<QPushButton*>("buttonYargAdd").isEmpty()); // What is missed in the songs is only proposed
		QRadioButton* pSeparate = dialog.findChild<QRadioButton*>("radioYargSeparate");
		CHECK(!pSeparate->isHidden());
		CHECK_EQUAL(pSeparate->text().toStdString(), std::string("2 exercises for YARG, one for each"));
		pSeparate->setChecked(true);
		CHECK(!dialog.findChild<QLineEdit*>("editYargTitle")->isEnabled());
		CHECK(pSummary->text().contains("2 exercises for YARG"));
		pWrite->click();
		waitFor([pState]() {return pState->text().startsWith("2 exercises are written");});
		CHECK_EQUAL(int(rSongs.getWrittenExercises().size()), 3);
		CHECK(QFileInfo::exists(YargExercise::list(dir.filePath("YARG Songs"))[0].directory+"/notes.mid"));
		const std::vector<int> all = {nodes[0]->id};
		CHECK(!rSongs.getExercises().isFullScore(nodes[0]->id));
		CHECK_EQUAL(int(rSongs.getExercises().getListedExercises(all).size()), 1);

		// Other exercises are chosen in a tree, with the icons of the list
		Test::isDialogExpected() = true;
		bool bChosen = false;
		int foundCount = 0;
		onNextWindow([&](QWidget* pChooser)
		{
			QTreeWidget* pTree = pChooser->findChild<QTreeWidget*>("treeYargChoose");
			CHECK(pTree!=nullptr);
			if (!pTree)
			{
				return;
			}
			int count = 0;
			int iconCount = 0;
			for (QTreeWidgetItemIterator it(pTree); *it; ++it)
			{
				++count;
				iconCount += (*it)->icon(0).isNull() ? 0 : 1;
				if ((*it)->data(0, Qt::UserRole).toInt()==nodes[2]->id)
				{
					(*it)->setSelected(true);
					bChosen = true;
				}
			}
			CHECK(count>3);
			CHECK_EQUAL(iconCount, count);

			// The search keeps the exercises with all the words, in their name or in their folders, and opens their folders
			QLineEdit* pSearch = pChooser->findChild<QLineEdit*>("editYargChooseSearch");
			CHECK(pSearch!=nullptr);
			const auto countShown = [pTree](bool bExercises)
			{
				int shown = 0;
				for (QTreeWidgetItemIterator it(pTree); *it; ++it)
				{
					shown += !(*it)->isHidden() && ((*it)->data(0, Qt::UserRole).toInt()>=0)==bExercises;
				}
				return shown;
			};
			const int exerciseCount = countShown(true);
			const int folderCount = countShown(false);
			const QTreeWidgetItem* pChosen = nullptr;
			std::vector<const QTreeWidgetItem*> closed;
			for (QTreeWidgetItemIterator it(pTree); *it; ++it)
			{
				pChosen = (*it)->data(0, Qt::UserRole).toInt()==nodes[2]->id ? *it : pChosen;
				if ((*it)->childCount()>0 && !(*it)->isExpanded())
				{
					closed.push_back(*it);
				}
			}
			CHECK(pChosen && pChosen->parent() && !closed.empty());
			pSearch->setText(pChosen->text(0).toUpper()+"  "+pChosen->parent()->text(0).left(3));
			CHECK(!pChosen->isHidden() && !pChosen->parent()->isHidden() && pChosen->parent()->isExpanded());
			CHECK(countShown(true)>=1 && countShown(true)<exerciseCount);
			CHECK(countShown(false)<folderCount);
			CHECK(pChosen->isSelected());
			pSearch->setText("no exercise has this name");
			CHECK_EQUAL(countShown(true)+countShown(false), 0);
			CHECK(pTree->selectedItems().isEmpty()); // Qt leaves out the hidden items: what the search hides is not added by OK
			pSearch->clear();
			CHECK_EQUAL(countShown(true), exerciseCount);
			CHECK_EQUAL(countShown(false), folderCount);
			CHECK(std::none_of(closed.begin(), closed.end(), [](const QTreeWidgetItem* pItem) {return pItem->isExpanded();}));

			// Enter in the field does not close the window
			QKeyEvent enter(QEvent::KeyPress, Qt::Key_Return, Qt::NoModifier);
			QApplication::sendEvent(pSearch, &enter);
			CHECK(pChooser->isVisible());

			// A folder chosen during a search only adds what is found in it
			QTreeWidgetItem* pFolder = const_cast<QTreeWidgetItem*>(pChosen->parent());
			CHECK(pFolder->data(0, Qt::UserRole).toInt()>=0);
			pSearch->setText(pChosen->text(0));
			int inFolder = 0;
			for (QTreeWidgetItemIterator it(pFolder); *it && (*it==pFolder || (*it)->parent()==pFolder); ++it)
			{
				const int id = (*it)->data(0, Qt::UserRole).toInt();
				inFolder += *it!=pFolder;
				foundCount += *it!=pFolder && !(*it)->isHidden() && id!=nodes[0]->id && id!=nodes[1]->id;
			}
			CHECK(foundCount>=1 && foundCount<inFolder);
			pFolder->setSelected(true);
			pChooser->findChild<QDialogButtonBox*>()->button(QDialogButtonBox::Ok)->click();
		});
		dialog.findChild<QPushButton*>("buttonYargChoose")->click();
		Test::isDialogExpected() = false;
		CHECK(bChosen);
		waitFor([&dialog]() {return !dialog.isBusy();});
		CHECK_EQUAL(int(dialog.getRecipe().parts.size()), 2+foundCount);

		// More exercises than an exercise for YARG can hold: the other ones are left out, and the window says it
		std::vector<int> many;
		for (const ExerciseList::Node* pNode : nodes)
		{
			many.push_back(pNode->id);
		}
		CHECK(many.size()>size_t(YargExercise::MAX_PARTS));
		dialog.setExercises(many);
		waitFor([&dialog]() {return !dialog.isBusy();});
		CHECK(int(dialog.getRecipe().parts.size())<=int(YargExercise::MAX_PARTS));
		CHECK(!dialog.getRecipe().parts.empty());
		CHECK(pState->text().contains("left out: an exercise for YARG has 32 parts at most"));

		// Two of them go to the recycle bin
		pTabs->setCurrentIndex(1);
		QList<QCheckBox*> checks = pManager->findChildren<QCheckBox*>("checkYargExercise");
		CHECK_EQUAL(int(checks.size()), 3);
		for (QCheckBox* pCheck : checks)
		{
			pCheck->setChecked(pCheck->text()!="Tom Reading");
		}
		CHECK_EQUAL(pManager->findChild<QPushButton*>("buttonYargRemove")->text().toStdString(), std::string("Remove 2 Exercises from YARG"));
		pManager->findChild<QPushButton*>("buttonYargRemove")->click();
		CHECK(pManager->findChild<QLabel*>("labelYargManagerState")->text().startsWith("2 exercises are in the recycle bin"));
		CHECK_EQUAL(int(rSongs.getWrittenExercises().size()), 1);
		CHECK_EQUAL(pTabs->tabText(1).toStdString(), std::string("My exercises (1)"));
	}
	CHECK_EQUAL(rSongs.getExerciseCount(), 1);
	const SongTab::Page pageBefore = pTab->getPage();
	pTab->showPage(SongTab::PAGE_ALL); // The panel is written again when it is displayed
	bench.wait(50);
	int managerButtons = 0;
	for (const QPushButton* pButton : bench.pWindow->findChildren<QPushButton*>("buttonYargManager"))
	{
		if (pButton->isVisible())
		{
			++managerButtons;
			CHECK_EQUAL(pButton->text().toStdString(), std::string("My Exercises (1)..."));
		}
	}
	CHECK_EQUAL(managerButtons, 1);
	pTab->showPage(pageBefore);

	// The assistant: what is proposed, then an exercise with the agreement of the user
	const QJsonObject prepared = bench.use("prepare_yarg_exercise");
	CHECK(prepared["parts"].toArray().size()>=2);
	CHECK(prepared["parts"].toArray().at(0).toObject()["in_exercise"].toBool());
	CHECK_EQUAL(prepared["parts"].toArray().at(0).toObject()["kind"].toString().toStdString(), std::string("pattern"));
	CHECK_EQUAL(prepared["sounds"].toObject()["sounds"].toString().toStdString(), std::string("simple"));
	CHECK(!prepared["folder_read_by_yarg"].toBool());
	CHECK_EQUAL(prepared["title"].toString().toStdString(), std::string("Drum Exercise 1"));
	CHECK(bench.use("prepare_yarg_exercise")["parts"].toArray()==prepared["parts"].toArray()); // The same fills: their keys can be used
	CHECK(bench.use("prepare_yarg_exercise", QJsonObject{{"other_fills", true}})["parts"].toArray()!=prepared["parts"].toArray());
	const QJsonObject listed = bench.use("prepare_yarg_exercise", QJsonObject{{"exercises", QJsonArray{rSongs.getExercises().getList().getExercises()[0]->id}}});
	CHECK_EQUAL(listed["parts"].toArray().at(0).toObject()["kind"].toString().toStdString(), std::string("exercise"));
	CHECK(!listed["parts"].toArray().at(1).toObject()["in_exercise"].toBool());
	const QString listedKey = listed["parts"].toArray().at(0).toObject()["key"].toString();
	CHECK(bench.refuse("prepare_yarg_exercise", QJsonObject{{"exercises", QJsonArray{-5}}}).contains("not in the list"));
	QJsonArray manyIds;
	for (const ExerciseList::Node* pNode : rSongs.getExercises().getList().getExercises())
	{
		manyIds.append(pNode->id);
	}
	const QJsonObject many = bench.use("prepare_yarg_exercise", QJsonObject{{"exercises", manyIds}});
	const QJsonArray manyParts = many["parts"].toArray();
	CHECK(std::count_if(manyParts.begin(), manyParts.end(), [](const QJsonValue& part) {return part.toObject()["in_exercise"].toBool();})<=YargExercise::MAX_PARTS);
	CHECK(many["problems"].toArray().last().toString().contains("left out: an exercise for YARG has 32 parts at most") || many["problems"].toArray().first().toString().contains("left out: an exercise for YARG has 32 parts at most"));
	bench.use("prepare_yarg_exercise", QJsonObject{{"exercises", QJsonArray{rSongs.getExercises().getList().getExercises()[0]->id}}}); // The proposal of the next calls
	CHECK(bench.refuse("write_yarg_exercise", QJsonObject{{"tempo", 900}}).contains("not possible"));
	CHECK(bench.refuse("write_yarg_exercise", QJsonObject{{"parts", QJsonArray{QJsonObject{{"key", "nothing"}}}}}).contains("No part"));
	CHECK(bench.refuse("write_yarg_exercise", QJsonObject{{"replace", "Nothing"}}).contains("No exercise"));
	CHECK(bench.refuse("write_yarg_exercise", QJsonObject{{"repeat", 16}, {"random_parts", 8}, {"parts", QJsonArray{QJsonObject{{"key", listedKey}, {"repeat", 16}}}}, {"tempo", 50}, {"between_bars", 4}}).contains("minutes at most"));
	bench.use("write_yarg_exercise", QJsonObject{{"title", "Mine"}, {"parts", QJsonArray{QJsonObject{{"key", listedKey}, {"repeat", 2}}}}, {"between_parts", "groove"}, {"tempo", 120}, {"reason", "To read it in YARG"}});
	bench.wait(50);
	CHECK(!QFileInfo::exists(dir.filePath("YARG Songs/Mine")));
	bench.answer(true);

	// Nothing is seen before it is complete: neither in the list, nor by YARG
	int seenCount = 0;
	for (int i=0; i<2000 && bench.use("get_state")["yarg_exercise_being_written"].toBool(); ++i)
	{
		++seenCount;
		const bool bThere = QFileInfo::exists(dir.filePath("YARG Songs/Mine/notes.mid")); // A song for YARG
		CHECK(!bThere || QFileInfo::exists(dir.filePath("YARG Songs/Mine/drums_4.opus")));
		for (const QString& work : QDir(dir.filePath("YARG Songs")).entryList({"*.new*"}, QDir::Dirs))
		{
			CHECK(!QFileInfo::exists(dir.filePath("YARG Songs/"+work+"/notes.mid"))); // Never a song in the work folder
		}
		for (const QJsonValue& exercise : bench.use("list_yarg_exercises")["exercises"].toArray())
		{
			CHECK(QFileInfo::exists(exercise.toObject()["folder"].toString()+"/drums_4.opus"));
			CHECK(!exercise.toObject()["folder"].toString().contains(".new"));
		}
		if (i==0)
		{
			CHECK(bench.refuse("write_yarg_exercise", QJsonObject{{"title", "Other"}}).contains("being written"));
		}
		bench.wait(5);
	}
	CHECK(seenCount>0);
	waitFor([&bench]() {return bench.use("get_state").contains("last_yarg_exercise");});
	CHECK(QFileInfo::exists(dir.filePath("YARG Songs/Mine/notes.mid")) && QFileInfo::exists(dir.filePath("YARG Songs/Mine/eprodrums-exercise.json")));
	CHECK(QDir(dir.filePath("YARG Songs")).entryList({"*.new*"}, QDir::Dirs).isEmpty());
	CHECK(!bench.use("get_state").contains("yarg_exercise_being_written"));
	const QJsonObject last = bench.use("get_state")["last_yarg_exercise"].toObject();
	CHECK_EQUAL(last["exercises"].toArray().at(0).toObject()["title"].toString().toStdString(), std::string("Mine"));
	CHECK(last["text"].toString().contains("Only once"));
	const QJsonObject exercises = bench.use("list_yarg_exercises");
	CHECK_EQUAL(exercises["exercises"].toArray().size(), 2);
	CHECK_EQUAL(exercises["exercises"].toArray().at(0).toObject()["title"].toString().toStdString(), std::string("Mine"));
	CHECK_EQUAL(exercises["exercises"].toArray().at(0).toObject()["plays_in_yarg"].toInt(), 0);
	const QJsonObject details = bench.use("list_yarg_exercises", QJsonObject{{"title", "mine"}, {"score", true}});
	CHECK_EQUAL(details["recipe"].toObject()["between_parts"].toString().toStdString(), std::string("groove"));
	CHECK_EQUAL(details["recipe"].toObject()["parts"].toArray().at(0).toObject()["repeat"].toInt(), 2);
	CHECK_EQUAL(details["tempo"].toInt(), 120);
	CHECK(details["score"].toString().contains("\\tempo 4 = 120"));
	CHECK(bench.refuse("list_yarg_exercises", QJsonObject{{"title", "Nothing"}}).contains("No exercise"));

	// Written again by the assistant, then removed
	bench.use("write_yarg_exercise", QJsonObject{{"replace", "Mine"}, {"tempo", 100}, {"listen_first", true}});
	bench.answer(true);
	waitFor([&rSongs]() {return rSongs.getWrittenExercises()[0].info.recipe.tempo==100;});
	CHECK_EQUAL(rSongs.getWrittenExercises()[0].info.title.toStdString(), std::string("Mine"));
	CHECK(rSongs.getWrittenExercises()[0].info.recipe.bListen);
	CHECK_EQUAL(int(rSongs.getWrittenExercises().size()), 2);
	CHECK(bench.refuse("remove_yarg_exercises", QJsonObject{{"titles", QJsonArray{"Nothing"}}}).contains("No exercise"));
	CHECK(bench.refuse("remove_yarg_exercises").contains("Nothing to remove"));
	bench.use("remove_yarg_exercises", QJsonObject{{"all", true}});
	CHECK_EQUAL(int(rSongs.getWrittenExercises().size()), 2);
	bench.answer(true);
	waitFor([&rSongs]() {return rSongs.getWrittenExercises().empty();});
	CHECK(QDir(dir.filePath("YARG Songs")).exists());

	// The assistant opens the window for a user who wants to choose themself
	Test::isDialogExpected() = true;
	int opened = 0;
	onNextWindow([&](QWidget* pDialog)
	{
		++opened;
		CHECK(qobject_cast<YargExerciseDlg*>(pDialog));
		CHECK_EQUAL(pDialog->findChild<QTabWidget*>("tabsYargExercise")->currentIndex(), 1);
	});
	bench.use("open_window", QJsonObject{{"window", "yarg_exercises"}});
	bench.wait(400);
	onNextWindow([&](QWidget* pDialog)
	{
		++opened;
		YargExerciseDlg* pYargDialog = qobject_cast<YargExerciseDlg*>(pDialog);
		CHECK(pYargDialog && pDialog->findChild<QTabWidget*>("tabsYargExercise")->currentIndex()==0);
		for (int i=0; i<200 && pYargDialog && pYargDialog->isBusy(); ++i)
		{
			bench.wait(10);
		}
		CHECK(pYargDialog && pYargDialog->getRecipe().parts.size()==1 && pYargDialog->getRecipe().parts[0].kind==YargExercise::Part::EXERCISE);
	});
	bench.use("open_window", QJsonObject{{"window", "yarg_exercise"}, {"exercises", QJsonArray{rSongs.getExercises().getList().getExercises()[0]->id}}});
	bench.wait(400);
	CHECK_EQUAL(opened, 2);
	CHECK(!QApplication::activeModalWidget());
	Test::isDialogExpected() = false;
	CHECK(bench.refuse("open_window", QJsonObject{{"window", "yarg_exercise"}, {"exercises", QJsonArray{123456}}}).contains("not found"));
	YargListener::defaultDirectory = yargBefore;
}

TEST(windowsongs, "only what has changed is computed again")
{
	const QTemporaryDir dir;
	YargListener::defaultDirectory = dir.path();
	ToolBench bench;
	Songs& rSongs = *bench.pWindow->findChild<Songs*>();
	SongHistory& rHistory = rSongs.getHistory();
	SongsWidget* pWidget = bench.pWindow->findChild<SongsWidget*>();
	QTreeWidget* pTree = pWidget->findChild<QTreeWidget*>("treeSongs");
	QTreeWidget* pTreeSetlist = pWidget->findChild<QTreeWidget*>("treeSetlist");
	QTabWidget* pTabs = pWidget->findChild<QTabWidget*>("tabSongs");
	FakeHistory history;
	history.today = QDate::currentDate();
	const auto addRow = [&history](const QString& title, const char* szPattern, int count)
	{
		SongBeats::Row row;
		row.pattern = szPattern;
		row.speed = SongBeats::MEDIUM;
		row.count = count;
		row.noteCount = count*int(row.pattern.split(' ').size());
		history.data.songs[title].beats.rows.push_back(row);
	};
	for (int song=0; song<8; ++song)
	{
		const QString title = QString("Song %1").arg(song+1);
		history.addSong(title, "Rock", 3, 120);
		addRow(title, "0.0 0.5 24.5", 100);
		if (song<6)
		{
			SongHistory::Play& rPlay = history.addPlay(title, 2+song, 80+song);
			history.addRow(rPlay, "0.0 0.5 24.5", SongBeats::MEDIUM, 100, {0.03, 0.03, 0.03});
		}
	}
	bench.pWindow->findChild<QPushButton*>("buttonSongs")->click();
	for (int i=0; i<500 && (!rHistory.isRead() || rHistory.isReading()); ++i)
	{
		bench.wait(10);
	}
	rHistory.setData(history.data);
	pTabs->setCurrentIndex(0);
	rSongs.setSelection(QStringList());
	CHECK_EQUAL(pTree->topLevelItemCount(), 8);

	// A setlist does not change the list of the songs
	pTree->topLevelItem(0)->setData(0, Qt::UserRole+50, "same");
	const auto isSame = [pTree]() {return pTree->topLevelItem(0)->data(0, Qt::UserRole+50).toString()=="same";};
	bench.use("edit_setlist", QJsonObject{{"action", "create"}, {"name", "Tonight"}, {"songs", QJsonArray{"Song 2", "Song 8"}}});
	pTabs->setCurrentIndex(0);
	bench.use("edit_setlist", QJsonObject{{"action", "add"}, {"name", "Tonight"}, {"songs", QJsonArray{"Song 1"}}});
	CHECK(isSame());

	// Its results and its suggestions are computed when its page is displayed
	const int RESULT = 7;
	CHECK(!pTreeSetlist->isVisible());
	CHECK_EQUAL(pTreeSetlist->topLevelItemCount(), 3);
	CHECK(pTreeSetlist->topLevelItem(0)->text(RESULT).isEmpty());
	pTabs->setCurrentIndex(1);
	CHECK(pTreeSetlist->isVisible());
	CHECK_EQUAL(pTreeSetlist->topLevelItem(0)->text(RESULT).left(2).toStdString(), std::string("81"));
	CHECK(!pTreeSetlist->topLevelItem(1)->text(RESULT).isEmpty()); // Never played: its estimate
	CHECK(isSame());

	// A new play: the list and the page of the setlists follow, also after another tab
	pTabs->setCurrentIndex(0);
	const int songsRevision = rHistory.getSongsRevision();
	history.addRow(history.addPlay("Song 2", 0, 97), "0.0 0.5 24.5", SongBeats::MEDIUM, 100, {0, 0, 0});
	rHistory.setData(history.data);
	CHECK(!isSame());
	CHECK_EQUAL(rHistory.getSongsRevision(), songsRevision); // The rhythms of the songs are still the same
	pTabs->setCurrentIndex(1);
	CHECK_EQUAL(pTreeSetlist->topLevelItem(0)->text(RESULT).left(2).toStdString(), std::string("97"));

	// The estimate of a song follows its notes and the plays
	const auto getEstimate = [&rSongs]()
	{
		SongAnalysis::Filter filter;
		filter.kind = SongAnalysis::ALL;
		filter.songIds = QStringList("Song 8");
		const std::vector<SongAnalysis::Song> songs = rSongs.getSongs(filter);
		return songs.size()==1 && songs[0].bEstimate ? songs[0].estimate : -1.;
	};
	const double estimate = getEstimate();
	CHECK(estimate>90 && estimate<100);
	CHECK_EQUAL(getEstimate(), estimate);
	addRow("Song 8", "0.0 0.25 0.5 0.75", 30);
	rHistory.setData(history.data);
	CHECK(rHistory.getSongsRevision()!=songsRevision);
	CHECK(getEstimate()>0 && getEstimate()<estimate);
	for (const char* szTitle : {"Song 1", "Song 2", "Song 3"})
	{
		history.addRow(history.addPlay(szTitle, 0, 60), "0.0 0.5 24.5", SongBeats::MEDIUM, 100, {0.4, 0.4, 0.4});
	}
	const double before = getEstimate();
	rHistory.setData(history.data);
	CHECK(getEstimate()>0 && getEstimate()<before);
	rHistory.removeSetlist(rHistory.getSetlists()[0].id);
}

/**
 * An invented history: the list, the patterns of several songs, their exercises, a setlist. By the user, then by the assistant.
 */
TEST(windowsongs, "songs, patterns and setlists")
{
	const QTemporaryDir dir;
	YargListener::defaultDirectory = dir.path();
	ToolBench bench;
	Songs& rSongs = *bench.pWindow->findChild<Songs*>();
	SongsWidget* pWidget = bench.pWindow->findChild<SongsWidget*>();
	SongTab* pTab = bench.pWindow->findChild<SongTab*>();
	QTreeWidget* pTree = pWidget->findChild<QTreeWidget*>("treeSongs");
	const auto waitFor = [&bench](const std::function<bool()>& condition)
	{
		for (int i=0; i<500 && !condition(); ++i)
		{
			bench.wait(10);
		}
		CHECK(condition());
	};

	// Nothing is read before the user looks at it
	CHECK(!rSongs.getHistory().isRead() && !rSongs.getHistory().isReading());
	CHECK(pWidget->isHidden());
	bench.pWindow->findChild<QPushButton*>("buttonSongs")->click();
	CHECK(!pWidget->isHidden());
	CHECK(!bench.pWindow->findChild<EProPlot*>()->isVisible());
	waitFor([&]() {return rSongs.getHistory().isRead() && !rSongs.getHistory().isReading();});
	CHECK(pWidget->findChild<QLabel*>("labelSongsMessage")->text().startsWith("No song yet"));

	FakeHistory history;
	history.today = QDate::currentDate();
	const char* const PATTERN = "0.0 0.5 24.5 36.0";
	for (int song=0; song<6; ++song)
	{
		const QString title = QString("Song %1").arg(song+1);
		history.addSong(title, song<4 ? "Rock" : "Metal", 3, 100+20*song);
		for (int day : {20, 10, 2})
		{
			SongHistory::Play& rPlay = history.addPlay(title, day+song, song==5 ? 99.6 : 80+song*3);
			rPlay.kit = song==0 ? "Other" : "Mine";
			history.addRow(rPlay, "0.0 0.5 24.5", SongBeats::MEDIUM, 100, {0.03, 0.03, 0.03});
			history.addRow(rPlay, "0.1 0.5 24.5", SongBeats::MEDIUM, 100, {0.03, 0.03, 0.03});
			if (song<4)
			{
				history.addRow(rPlay, PATTERN, SongBeats::MEDIUM, 25, {0.1, 0.05, 0.05, 0.7});
			}
		}
	}
	const QTemporaryDir songDir;
	QImage cover(300, 300, QImage::Format_RGB32);
	cover.fill(QColor(10, 200, 30));
	CHECK(cover.save(songDir.filePath("album.png")));
	history.data.songs["Song 3"].path = songDir.path();
	rSongs.getHistory().setData(history.data);
	CHECK_EQUAL(pTree->topLevelItemCount(), 6);
	const auto hasCover = [](QTreeWidget* pList, const QString& title)
	{
		const QList<QTreeWidgetItem*> items = pList->findItems(title, Qt::MatchExactly, 0)+pList->findItems(title, Qt::MatchExactly, 1);
		const QRect row = items.isEmpty() ? QRect() : pList->visualItemRect(items[0]);
		const int column = items.isEmpty() || items[0]->text(0)==title ? 0 : 1;
		const QImage image = pList->viewport()->grab().toImage();
		const double ratio = image.devicePixelRatio();
		return image.pixelColor(QPoint(int((pList->columnViewportPosition(column)+20)*ratio), int(row.center().y()*ratio)))==QColor(10, 200, 30);
	};
	waitFor([&]() {return hasCover(pTree, "Song 3");});
	CHECK(!hasCover(pTree, "Song 1"));
	pWidget->findChild<QPushButton*>("buttonSongsPlayed")->click();
	const auto getTitle = [pTree](int row) {return pTree->topLevelItem(row)->text(SongsWidget::COLUMN_SONG).toStdString();};
	CHECK_EQUAL(getTitle(0), std::string("Song 1")); // The last one played
	pWidget->sort(SongsWidget::COLUMN_BEST, false);
	CHECK_EQUAL(getTitle(0), std::string("Song 6"));
	pWidget->sort(SongsWidget::COLUMN_TEMPO, true);
	CHECK_EQUAL(getTitle(0), std::string("Song 1"));
	CHECK_EQUAL(pTree->topLevelItem(0)->text(SongsWidget::COLUMN_WEAK).toStdString(), std::string("Kick on the beat and on the last sixteenth"));

	// Filters
	QComboBox* pComboStyle = pWidget->findChild<QComboBox*>("comboSongStyle");
	pComboStyle->setCurrentIndex(pComboStyle->findText("Metal"));
	CHECK_EQUAL(pTree->topLevelItemCount(), 2);
	pComboStyle->setCurrentIndex(0);
	QComboBox* pComboDrums = pWidget->findChild<QComboBox*>("comboSongDrums");
	pComboDrums->setCurrentIndex(pComboDrums->findText("No drums"));
	CHECK_EQUAL(rSongs.getFilter().drums, SongAnalysis::WITHOUT_DRUMS);
	CHECK_EQUAL(pTree->topLevelItemCount(), 0);
	pComboDrums->setCurrentIndex(0);
	pWidget->findChild<QLineEdit*>("editSongSearch")->setText("g 3");
	CHECK_EQUAL(pTree->topLevelItemCount(), 1);
	pWidget->findChild<QLineEdit*>("editSongSearch")->clear();
	QComboBox* pComboKit = pWidget->findChild<QComboBox*>("comboSongKit");
	pComboKit->setCurrentIndex(pComboKit->findText("Other"));
	CHECK_EQUAL(pTree->topLevelItemCount(), 1);
	pComboKit->setCurrentIndex(0);
	CHECK_EQUAL(pTree->topLevelItemCount(), 6);
	{
		QWheelEvent wheel(QPointF(5, 5), pComboStyle->mapToGlobal(QPointF(5, 5)), QPoint(), QPoint(0, -120), Qt::NoButton, Qt::NoModifier, Qt::NoScrollPhase, false);
		pComboStyle->clearFocus();
		QApplication::sendEvent(pComboStyle, &wheel);
		CHECK_EQUAL(pComboStyle->currentIndex(), 0); // Only when it was clicked
	}

	// Several songs: what they have in common
	pTree->topLevelItem(0)->setSelected(true);
	CHECK(pTab->getPage()==SongTab::PAGE_SONG);
	pTree->topLevelItem(1)->setSelected(true);
	CHECK(pTab->getPage()==SongTab::PAGE_SELECTED);
	CHECK_EQUAL(int(rSongs.findPatterns(Songs::SCOPE_SELECTED).size()), 1);
	pTree->clearSelection();
	CHECK(pTab->getPage()==SongTab::PAGE_ALL);
	bench.wait(20);
	const auto getVisible = [pTab](const char* szName)
	{
		QList<QWidget*> widgets;
		for (QWidget* pChild : pTab->findChildren<QWidget*>(szName))
		{
			if (pChild->isVisibleTo(pTab))
			{
				widgets << pChild;
			}
		}
		return widgets;
	};
	CHECK_EQUAL(int(getVisible("patternCard").size()), 1);
	CHECK_EQUAL(int(getVisible("patternTask").size()), 1);

	// The names of the songs are links
	{
		QLabel* pLabelSongs = qobject_cast<QLabel*>(getVisible("labelPatternSongs")[0]);
		CHECK(pLabelSongs->text().contains("<a href=\"song:Song 1\">Song 1</a>"));
		const QStringList actions = useMenu([pLabelSongs]() {emit pLabelSongs->linkActivated("song:Song 1");}, "actionShowInSongs");
		CHECK(actions.contains("actionSongScore") && actions.contains("Add to a Setlist"));
		CHECK_EQUAL(rSongs.getSelection().join(',').toStdString(), std::string("Song 1"));
		pTree->clearSelection();
		pTab->findChild<QPushButton*>("buttonAllSongs")->click();
		bench.wait(20);
	}

	// Only to read the score: nothing is written
	Exercises& rExercises = bench.rExercises;
	const int oldCount = int(rExercises.getList().getExercises().size());
	CHECK_EQUAL(int(getVisible("buttonPatternScore").size()), int(getVisible("buttonPatternPractice").size()));
	const auto show = [&]() {qobject_cast<QPushButton*>(getVisible("buttonPatternScore")[0])->click();};
	show();
	CHECK(rExercises.isTemporary() && !rExercises.getView()->isHidden() && pWidget->isHidden());
	CHECK(rExercises.getCurrentNode()->name.startsWith("1. Alone"));
	CHECK_EQUAL(int(rExercises.getList().getExercises().size()), oldCount);
	CHECK(rSongs.getHistory().getPractices().empty());
	{
		// The tab Progress can have another drum kit than the songs: its patterns are still known
		const QString known = rSongs.findPatterns(Songs::SCOPE_ALL)[0].family;
		const SongAnalysis::Filter filter = rSongs.getFilter();
		SongAnalysis::Filter other = filter;
		other.kit = "Another drum kit";
		rSongs.setFilter(other);
		selectExercise(bench, 0);
		CHECK(rSongs.findPatterns(Songs::SCOPE_ALL).empty());
		CHECK_EQUAL(rSongs.showScore(known).toStdString(), std::string());
		CHECK(rExercises.isTemporary() && rExercises.getCurrentNode()->name.startsWith("1. Alone"));
		rSongs.setFilter(filter);
	}
	bench.pWindow->findChild<QPushButton*>("buttonSongs")->click();
	bench.wait(20);

	// The exercises are written once
	const auto press = [&]() {qobject_cast<QPushButton*>(getVisible("buttonPatternPractice")[0])->click();};
	press();
	const int count = int(rExercises.getList().getExercises().size())-oldCount;
	CHECK_EQUAL(count, 2);
	CHECK(pWidget->isHidden()); // The score is in the center
	CHECK(!rExercises.getView()->isHidden());
	bench.pWindow->findChild<QPushButton*>("buttonSongs")->click();
	bench.wait(20);
	press();
	CHECK_EQUAL(int(rExercises.getList().getExercises().size())-oldCount, count);
	CHECK_EQUAL(int(rSongs.getHistory().getPractices().size()), 1);
	const QString family = rSongs.getHistory().getPractices()[0].family;
	const int practicedId = rExercises.getCurrent();
	bench.pWindow->findChild<QPushButton*>("buttonSongs")->click();
	bench.wait(20);
	show(); // The one that Practice displays
	CHECK(!rExercises.isTemporary() && rExercises.getCurrent()==practicedId);
	selectExercise(bench, 0);
	CHECK(rExercises.getCurrent()!=practicedId);
	emit bench.pWindow->findChild<QLabel*>("labelWeekLists")->linkActivated("pattern:"+family); // In the tab Progress
	CHECK_EQUAL(rExercises.getCurrent(), practicedId);
	CHECK(bench.refuse("practice_pattern", QJsonObject{{"family", "x"}, {"only_show", true}}).contains("not known"));
	{
		// The first one is done and the second one is removed from the list: still the next one to play
		const QStringList keys = rSongs.getHistory().getPractices()[0].exercises;
		CHECK_EQUAL(int(keys.size()), 2);
		CHECK(rExercises.setDone({rExercises.find(keys[0])->id}, true).isEmpty());
		const int secondId = rExercises.find(keys[1])->id;
		CHECK(rSongs.showScore(family).isEmpty() && rExercises.getCurrent()==secondId);
		selectExercise(bench, 0);
		CHECK(rExercises.remove({secondId}).isEmpty() && !rExercises.find(keys[1]));
		CHECK(rSongs.showScore(family).isEmpty());
		CHECK(rExercises.isTemporary() && rExercises.getCurrentNode()->getKey()==keys[1]);
		selectExercise(bench, 0);
		CHECK(rExercises.undo().isEmpty() && rExercises.find(keys[1]));
		CHECK(rExercises.setDone({rExercises.find(keys[0])->id}, false).isEmpty());

		// The name given by YARG can have tags
		const QString raw = "<i>"+rSongs.getHistory().getData().find("Song 1")->getName().replace(" ", "</i>  ");
		CHECK(useMenu([&bench, raw]() {emit bench.pWindow->findChild<MetronomeWidget*>()->signalSongClicked(raw);}).contains("actionSongScore"));
		selectExercise(bench, 0);
	}

	// The assistant sees the same things
	const QJsonObject list = bench.use("list_songs", QJsonObject{{"sort", "best"}, {"limit", 3}});
	CHECK_EQUAL(list["count"].toInt(), 6);
	CHECK_EQUAL(list["songs"].toArray().size(), 3);
	CHECK_EQUAL(list["songs"].toArray()[0].toObject()["song"].toString().toStdString(), std::string("Song 1"));
	CHECK_EQUAL(bench.use("list_songs", QJsonObject{{"tempo", "over_160"}})["count"].toInt(), 3);
	CHECK(bench.refuse("list_songs", QJsonObject{{"sort", "color"}}).contains("sort"));
	const QJsonObject found = bench.use("find_patterns");
	CHECK_EQUAL(found["patterns"].toArray().size(), 1);
	CHECK_EQUAL(found["patterns"].toArray()[0].toObject()["family"].toString().toStdString(), family.toStdString());
	CHECK_EQUAL(found["practiced"].toArray()[0].toObject()["state"].toString().toStdString(), std::string("to_work_on"));
	CHECK_EQUAL(found["today"].toArray().size(), 1);
	CHECK(bench.refuse("find_patterns", QJsonObject{{"songs", QJsonArray{"Song 1"}}}).contains("Two songs"));
	CHECK(bench.refuse("find_patterns", QJsonObject{{"songs", QJsonArray{"Song 1", "Nothing"}}}).contains("Nothing"));
	CHECK(bench.refuse("practice_pattern", QJsonObject{{"family", "x"}}).contains("not known"));

	// Setlists
	const QJsonObject setlist = bench.use("edit_setlist", QJsonObject{{"action", "create"}, {"name", "Tonight"}, {"songs", QJsonArray{"Song 2", "Song 1 - Band", "Song 3"}}});
	CHECK_EQUAL(setlist["songs"].toArray().size(), 3);
	QTreeWidget* pTreeSetlist = pWidget->findChild<QTreeWidget*>("treeSetlist");
	CHECK_EQUAL(pTreeSetlist->topLevelItemCount(), 3);
	bench.use("edit_setlist", QJsonObject{{"action", "move"}, {"name", "tonight"}, {"songs", QJsonArray{"Song 3"}}, {"position", 1}});
	CHECK(pTreeSetlist->topLevelItem(0)->text(1).startsWith("Song 3"));
	CHECK(bench.refuse("edit_setlist", QJsonObject{{"action", "move"}, {"name", "Tonight"}, {"songs", QJsonArray{"Song 3"}}, {"position", 9}}).contains("position"));
	CHECK(bench.refuse("edit_setlist", QJsonObject{{"action", "add"}, {"name", "Other"}}).contains("does not exist"));
	bench.pWindow->findChild<QPushButton*>("buttonSongs")->click();
	pWidget->findChild<QPushButton*>("buttonStartSetlist")->click();
	QLabel* pNext = pWidget->findChild<QLabel*>("labelNextSong");
	CHECK(pNext->isVisibleTo(pWidget));
	CHECK(toPlain(pNext).startsWith("Song 3"));
	CHECK(useMenu([pNext]() {emit pNext->linkActivated("song:Song 3");}).contains("actionSongScore"));
	{
		// The menu of a song of the setlist
		pTreeSetlist->clearSelection();
		pTreeSetlist->topLevelItem(0)->setSelected(true);
		const QStringList actions = useMenu([pTreeSetlist]() {QTimer::singleShot(0, pTreeSetlist, [pTreeSetlist]() {emit pTreeSetlist->customContextMenuRequested(QPoint(5, 5));});});
		CHECK(actions.contains("actionSongScore") && actions.contains("actionShowInSongs") && actions.contains("Remove the Song"));
		pTreeSetlist->clearSelection();
	}
	QLabel* pNextCover = pWidget->findChild<QLabel*>("labelNextSongCover");
	waitFor([&]() {return pNextCover->isVisibleTo(pWidget) && hasCover(pTreeSetlist, "Song 3");});
	CHECK(pNextCover->pixmap().toImage().pixelColor(5, 5)==QColor(10, 200, 30));
	SongResult result;
	result.song = "Song 3";
	result.percent = 91.27;
	result.noteCount = 100;
	result.rightCount = 91;
	result.date = QDateTime::currentDateTime();
	rSongs.getHistory().onResult(result);
	CHECK(toPlain(pNext).startsWith("Song 2"));
	CHECK(!pNextCover->isVisibleTo(pWidget)); // This one has no cover
	CHECK_EQUAL(pTreeSetlist->topLevelItem(0)->text(7).replace(',', '.').toStdString(), std::string("91.2 %"));
	CHECK_EQUAL(bench.use("get_state")["setlist"].toObject()["next_song"].toString().toStdString(), std::string("Song 2"));
	CHECK_EQUAL(bench.use("get_state")["center"].toString().toStdString(), std::string("songs"));

	// The user moves a song with the mouse: only the order changes
	pTreeSetlist->insertTopLevelItem(1, pTreeSetlist->takeTopLevelItem(2));
	bench.wait(20);
	CHECK_EQUAL(rSongs.getHistory().getSetlists()[0].items[1].title.toStdString(), std::string("Song 1"));
	pTreeSetlist->topLevelItem(2)->setSelected(true);
	pWidget->findChild<QPushButton*>("buttonRemoveFromSetlist")->click();
	CHECK_EQUAL(int(rSongs.getHistory().getSetlists()[0].items.size()), 2);

	// Songs which were never played
	for (int i=0; i<8; ++i)
	{
		const QString title = QString("New %1").arg(i+1);
		history.addSong(title, "Rock", 3, 120);
		history.data.songs[title].artist = i==0 ? QString::fromUtf8("Mot\xC3\xB6r Band") : "Other "+title;
		for (const char* szPattern : {"0.0 0.5 24.5", PATTERN})
		{
			SongBeats::Row row;
			row.pattern = szPattern;
			row.speed = SongBeats::MEDIUM;
			row.count = szPattern==PATTERN ? 10+i : 100;
			row.noteCount = row.count*int(row.pattern.split(' ').size());
			history.data.songs[title].beats.rows.push_back(row);
		}
	}
	history.addSong("Unknown", "Rock", 3, 120);
	for (int i=0; i<SongTechniques::COUNT; ++i)
	{
		history.data.songs["New 2"].techniques.set(i, 0);
	}
	history.data.songs["New 2"].techniques.set(SongTechniques::DOUBLE_PEDAL, 120);
	history.data.songs["New 2"].techniques.set(SongTechniques::FILLS, 7);
	history.data.songs["New 2"].path = QString(TEST_SONGS_DIR)+"/chart";
	history.data.songs["New 3"].eliteNotes = 500; // It has a track for the Elite Drums
	history.data.songs["Song 1"].beats = history.data.songs["New 8"].beats;
	rSongs.getHistory().setData(history.data);
	bench.wait(20);
	CHECK(pWidget->isVisible());
	pWidget->showSetlist(QString());
	bench.wait(20);
	CHECK_EQUAL(pTree->topLevelItemCount(), 6);
	SongCards* pSuggestions = pWidget->findChild<SongCards*>("songSuggestions");
	CHECK(pSuggestions->isHidden()); // The averages are there
	CHECK(!pWidget->findChild<QWidget*>("songStyles")->isHidden());
	pWidget->findChild<QPushButton*>("buttonSongsNotPlayed")->click();
	CHECK_EQUAL(pTree->topLevelItemCount(), 9);
	CHECK(pWidget->findChild<QWidget*>("songStyles")->isHidden());
	const auto findItem = [pTree](const QString& title) {return pTree->findItems(title, Qt::MatchExactly, SongsWidget::COLUMN_SONG)[0];};
	CHECK(findItem("New 1")->text(SongsWidget::COLUMN_BEST).startsWith("about 9"));
	CHECK(findItem("New 1")->text(SongsWidget::COLUMN_WEAK).endsWith("10 times"));
	CHECK(!findItem("Unknown")->text(SongsWidget::COLUMN_BEST).contains('%'));
	CHECK(!pSuggestions->isHidden());
	CHECK_EQUAL(int(pSuggestions->getVisibleIds().size()), 3);
	const QStringList firstIds = pSuggestions->getVisibleIds();
	pSuggestions->findChild<QPushButton*>("buttonOtherSongs")->click();
	CHECK(pSuggestions->getVisibleIds()!=firstIds);
	pWidget->findChild<QPushButton*>("buttonSongsAll")->click();
	CHECK_EQUAL(pTree->topLevelItemCount(), 15);
	CHECK(pWidget->findChild<QLabel*>("labelSongCount")->text().startsWith("15 songs, 6 played"));

	if (!qEnvironmentVariableIsEmpty("EPRODRUMS_TEST_IMAGES"))
	{
		bench.pWindow->grab().save(qEnvironmentVariable("EPRODRUMS_TEST_IMAGES")+"/songs.png");
	}

	// Only the songs with some techniques
	QPushButton* pButtonContains = pWidget->findChild<QPushButton*>("buttonSongContains");
	const auto clickContains = [pButtonContains](int technique, int contains)
	{
		pButtonContains->menu()->findChild<QPushButton*>(QString("contains_%1_%2").arg(SongTechniques::getKey(technique)).arg(contains))->click();
	};
	CHECK(pTree->isColumnHidden(SongsWidget::COLUMN_CONTAINS));
	clickContains(SongTechniques::DOUBLE_PEDAL, SongAnalysis::WITH);
	CHECK_EQUAL(pButtonContains->text().toStdString(), std::string("Contains: 1"));
	CHECK_EQUAL(pTree->topLevelItemCount(), 1);
	CHECK(pTree->isColumnHidden(SongsWidget::COLUMN_WEAK));
	CHECK(!pTree->isColumnHidden(SongsWidget::COLUMN_CONTAINS));
	CHECK_EQUAL(pTree->topLevelItem(0)->text(SongsWidget::COLUMN_SONG).toStdString(), std::string("New 2"));
	CHECK_EQUAL(pTree->topLevelItem(0)->text(SongsWidget::COLUMN_CONTAINS).toStdString(), std::string("Double pedal 120"));
	clickContains(SongTechniques::FILLS, SongAnalysis::WITHOUT);
	CHECK_EQUAL(pTree->topLevelItemCount(), 0);
	if (!qEnvironmentVariableIsEmpty("EPRODRUMS_TEST_IMAGES"))
	{
		pButtonContains->menu()->grab().save(qEnvironmentVariable("EPRODRUMS_TEST_IMAGES")+"/contains.png");
	}
	pButtonContains->menu()->findChild<QPushButton*>("buttonClearContains")->click();
	CHECK_EQUAL(pTree->topLevelItemCount(), 15);
	CHECK(pTree->isColumnHidden(SongsWidget::COLUMN_CONTAINS));

	// Only the songs with a track for the Elite Drums, or without it: there is no number to display
	pButtonContains->menu()->findChild<QPushButton*>(QString("contains_elite_%1").arg(SongAnalysis::WITH))->click();
	CHECK_EQUAL(pButtonContains->text().toStdString(), std::string("Contains: 1"));
	CHECK_EQUAL(pTree->topLevelItemCount(), 1);
	CHECK_EQUAL(pTree->topLevelItem(0)->text(SongsWidget::COLUMN_SONG).toStdString(), std::string("New 3"));
	CHECK(pTree->isColumnHidden(SongsWidget::COLUMN_CONTAINS));
	CHECK(!pTree->isColumnHidden(SongsWidget::COLUMN_WEAK));
	pButtonContains->menu()->findChild<QPushButton*>(QString("contains_elite_%1").arg(SongAnalysis::WITHOUT))->click();
	CHECK_EQUAL(pTree->topLevelItemCount(), 14);
	pButtonContains->menu()->findChild<QPushButton*>("buttonClearContains")->click();
	CHECK_EQUAL(pTree->topLevelItemCount(), 15);
	CHECK_EQUAL(rSongs.getFilter().elite, int(SongAnalysis::ANY));
	CHECK_EQUAL(pButtonContains->text().toStdString(), std::string("Contains"));
	const size_t setlistCount = rSongs.getHistory().getSetlists().size();
	for (QAction* pAction : pWidget->findChild<QMenu*>("menuTechniques")->actions())
	{
		if (pAction->text()=="Fills")
		{
			pAction->trigger();
		}
	}
	CHECK_EQUAL(rSongs.getHistory().getSetlists().size(), setlistCount+1);
	CHECK_EQUAL(rSongs.getHistory().getSetlists().back().name.toStdString(), std::string("Fills"));
	CHECK_EQUAL(int(rSongs.getHistory().getSetlists().back().items.size()), 1);
	CHECK_EQUAL(rSongs.getHistory().getSetlists().back().technique, int(SongTechniques::FILLS));
	CHECK(!pTreeSetlist->isColumnHidden(2));
	CHECK_EQUAL(pTreeSetlist->topLevelItem(0)->text(2).toStdString(), std::string("7"));
	rSongs.getHistory().removeSetlist(rSongs.getHistory().getSetlists().back().id);

	// Also when it is the first setlist
	const std::vector<SongHistory::Setlist> oldSetlists = rSongs.getHistory().getSetlists();
	for (const SongHistory::Setlist& setlist : oldSetlists)
	{
		rSongs.getHistory().removeSetlist(setlist.id);
	}
	bench.wait(20);
	CHECK(rSongs.getHistory().getSetlists().empty());
	CHECK_EQUAL(pTreeSetlist->topLevelItemCount(), 0);
	CHECK_EQUAL(pWidget->findChild<QLabel*>("labelSetlist")->text().toStdString(), std::string("No setlist yet"));
	CHECK(pWidget->findChild<QComboBox*>("comboSetlist")->currentText().isEmpty());
	CHECK(!pWidget->findChild<QComboBox*>("comboSetlist")->isEnabled());
	for (QAction* pAction : pWidget->findChild<QMenu*>("menuTechniques")->actions())
	{
		if (pAction->text()=="Fills")
		{
			pAction->trigger();
		}
	}
	bench.wait(20);
	CHECK_EQUAL(int(rSongs.getHistory().getSetlists().size()), 1);
	CHECK_EQUAL(pWidget->findChild<QComboBox*>("comboSetlist")->currentText().toStdString(), std::string("Fills"));
	CHECK_EQUAL(pTreeSetlist->topLevelItemCount(), 1);
	CHECK(pWidget->findChild<QTabWidget*>("tabSongs")->currentIndex()==1);
	rSongs.getHistory().removeSetlist(rSongs.getHistory().getSetlists().back().id);
	for (const SongHistory::Setlist& setlist : oldSetlists)
	{
		rSongs.getHistory().setSetlist(setlist);
	}
	pWidget->showSetlist(QString());
	bench.wait(20);

	// What to expect, in the tab
	SongPreview* pPreview = pTab->findChild<SongPreview*>();
	CHECK(pPreview->isHidden());
	pTree->clearSelection();
	findItem("New 2")->setSelected(true);
	CHECK(pTab->getPage()==SongTab::PAGE_SONG);
	CHECK(!pPreview->isHidden());
	CHECK(pTab->findChild<SongWidget*>()->isHidden());
	CHECK(pPreview->findChild<QLabel*>("labelPreviewTitle")->text().startsWith("New 2"));
	CHECK(pPreview->findChild<QLabel*>("labelPreviewEstimate")->text().contains("about 9"));
	CHECK_EQUAL(int(pPreview->findChildren<QWidget*>("previewPattern").size()), 1);
	{
		// The album is before the other things
		const QTemporaryDir albumDir;
		QFile file(albumDir.filePath("song.ini"));
		CHECK(file.open(QIODevice::WriteOnly) && file.write("[song]\nname = New 2\nalbum = Blue  Room\ncharter = One, Two, Three\ncharter_drums = Two, Three\n")>0);
		file.close();
		const SongHistory::Data data = rSongs.getHistory().getData();
		SongHistory::Data other = data;
		other.songs["New 2"].path = albumDir.path();
		const QLabel* pInfo = pPreview->findChild<QLabel*>("labelPreviewInfo");
		const QString info = pInfo->text();
		rSongs.getHistory().setData(other);
		CHECK_EQUAL(pInfo->text().toStdString(), ("Blue Room\n"+QString(info).replace("charter: me", "charter: Two, Three")).toStdString());
		rSongs.getHistory().setData(data);
		CHECK_EQUAL(pInfo->text().toStdString(), info.toStdString());
	}
	SongTagsView* pTags = dynamic_cast<SongTagsView*>(pTab->findChild<QWidget*>("songTags"));
	CHECK(pTags && !pTags->isHidden());
	CHECK_EQUAL(pTags->accessibleName().toStdString(), std::string("fills: 7, double pedal: 120 notes in Expert+"));
	CHECK(pTags->heightForWidth(60)>pTags->heightForWidth(400));

	// A click on an icon chooses the songs which have it, a second one displays the other songs again
	CHECK(rSongs.getTags("New 2")==(std::vector<int>{SongTechniques::DOUBLE_PEDAL, SongTechniques::FILLS}));
	CHECK(rSongs.getTags("New 3").empty());
	const auto clickIcon = [&]()
	{
		const QStringList selection = rSongs.getSelection();
		pTree->scrollToItem(findItem("New 2"));
		const QRect rect = pTree->visualItemRect(findItem("New 2"));
		const int right = pTree->columnViewportPosition(SongsWidget::COLUMN_SONG)+pTree->columnWidth(SongsWidget::COLUMN_SONG);
		const QPoint position(right-4-12, rect.center().y());
		for (QEvent::Type type : {QEvent::MouseButtonPress, QEvent::MouseButtonRelease})
		{
			QMouseEvent event(type, position, pTree->viewport()->mapToGlobal(position), Qt::LeftButton, type==QEvent::MouseButtonPress ? Qt::LeftButton : Qt::NoButton, Qt::NoModifier);
			QApplication::sendEvent(pTree->viewport(), &event);
		}
		bench.wait(20);
		CHECK(rSongs.getSelection()==selection);
	};
	clickIcon();
	CHECK_EQUAL(pTree->topLevelItemCount(), 1);
	CHECK(rSongs.isTechniqueActive(SongTechniques::DOUBLE_PEDAL));
	CHECK_EQUAL(rSongs.getFilter().contains[SongTechniques::DOUBLE_PEDAL], int(SongAnalysis::WITH));
	clickIcon();
	CHECK_EQUAL(pTree->topLevelItemCount(), 15);
	CHECK(!rSongs.isTechniqueActive(SongTechniques::DOUBLE_PEDAL));

	// The mouse moves during the click on the icon: the rows from the last clicked one are not selected
	{
		pTree->scrollToItem(findItem("New 2"));
		const auto send = [pTree](QEvent::Type type, const QPoint& position, Qt::MouseButtons buttons)
		{
			QMouseEvent event(type, position, pTree->viewport()->mapToGlobal(position), type==QEvent::MouseMove ? Qt::NoButton : Qt::LeftButton, buttons, Qt::NoModifier);
			QApplication::sendEvent(pTree->viewport(), &event);
		};
		const int row = pTree->indexOfTopLevelItem(findItem("New 2"));
		const QPoint other(pTree->columnViewportPosition(SongsWidget::COLUMN_TEMPO)+5, pTree->visualItemRect(pTree->topLevelItem(row>=3 ? row-3 : row+3)).center().y());
		send(QEvent::MouseButtonPress, other, Qt::LeftButton);
		send(QEvent::MouseButtonRelease, other, Qt::NoButton);
		const QStringList selection = rSongs.getSelection();
		CHECK_EQUAL(int(selection.size()), 1);
		const QPoint icon(pTree->columnViewportPosition(SongsWidget::COLUMN_SONG)+pTree->columnWidth(SongsWidget::COLUMN_SONG)-4-12, pTree->visualItemRect(findItem("New 2")).center().y());
		send(QEvent::MouseButtonPress, icon, Qt::LeftButton);
		for (int i=1; i<=12; ++i)
		{
			send(QEvent::MouseMove, icon+QPoint(-i, 0), Qt::LeftButton);
		}
		CHECK(rSongs.getSelection()==selection);
		send(QEvent::MouseButtonRelease, icon+QPoint(-12, 0), Qt::NoButton);
		bench.wait(20);
		CHECK(rSongs.isTechniqueActive(SongTechniques::DOUBLE_PEDAL));
		rSongs.toggleTechnique(SongTechniques::DOUBLE_PEDAL);
		CHECK_EQUAL(pTree->topLevelItemCount(), 15);
		pTree->clearSelection();
		findItem("New 2")->setSelected(true);
	}

	// Its score can be written without any play
	const size_t scoreCount = rExercises.getList().getExercises().size();
	pPreview->findChild<QPushButton*>("buttonPreviewScore")->click();
	CHECK_EQUAL(rExercises.getList().getExercises().size(), scoreCount+1);
	CHECK(rExercises.getCurrentNode()->pParent->name.startsWith("New 2"));
	bench.pWindow->findChild<QPushButton*>("buttonSongs")->click();
	bench.wait(20);

	// Songs like this one: the button follows the selection
	QPushButton* pButtonSimilar = pWidget->findChild<QPushButton*>("buttonSimilarSongs");
	pButtonSimilar->click();
	CHECK(pSuggestions->findChild<QLabel*>("labelSongCards")->text().contains("New 2"));
	CHECK(!pSuggestions->getVisibleIds().contains("New 2"));
	pTree->clearSelection();
	findItem("Song 1")->setSelected(true);
	CHECK(pPreview->isHidden());
	CHECK_EQUAL(pSuggestions->getVisibleIds()[0].toStdString(), std::string("New 8"));
	pButtonSimilar->click();
	CHECK(pSuggestions->findChild<QLabel*>("labelSongCards")->text().contains("progress"));

	// The user adds songs to the setlist with the keyboard or the mouse
	pWidget->showSetlist(rSongs.getHistory().getSetlists()[0].id);
	bench.wait(20);
	SongCards* pResults = pWidget->findChild<SongCards*>("setlistSearchResults");
	QLineEdit* pEdit = pWidget->findChild<QLineEdit*>("editSetlistSearch");
	const auto pressKey = [pEdit](int key)
	{
		QKeyEvent event(QEvent::KeyPress, key, Qt::NoModifier);
		QApplication::sendEvent(pEdit, &event);
	};
	CHECK(pResults->isHidden());
	pEdit->setText("new motor");
	CHECK_EQUAL(int(pResults->getCards().size()), 1);
	const size_t oldItems = rSongs.getHistory().getSetlists()[0].items.size();
	pressKey(Qt::Key_Return);
	CHECK_EQUAL(rSongs.getHistory().getSetlists()[0].items.size(), oldItems+1);
	CHECK_EQUAL(rSongs.getHistory().getSetlists()[0].items.back().title.toStdString(), std::string("New 1"));
	CHECK(pResults->getCards().empty()); // It is in the setlist now
	pressKey(Qt::Key_Return);
	CHECK_EQUAL(rSongs.getHistory().getSetlists()[0].items.size(), oldItems+1);
	pressKey(Qt::Key_Escape);
	CHECK(pEdit->text().isEmpty());
	CHECK(pResults->isHidden());
	rSongs.stopSetlist(rSongs.getHistory().getSetlists()[0].id);
	SongCards* pGoesWell = pWidget->findChild<SongCards*>("setlistSuggestions");
	CHECK(!pGoesWell->isHidden());
	if (!qEnvironmentVariableIsEmpty("EPRODRUMS_TEST_IMAGES"))
	{
		pEdit->setText("new");
		bench.pWindow->grab().save(qEnvironmentVariable("EPRODRUMS_TEST_IMAGES")+"/setlist.png");
		pEdit->clear();
	}
	const QString suggested = pGoesWell->getVisibleIds()[0];
	for (QPushButton* pButton : pGoesWell->findChildren<QPushButton*>("buttonAddSong"))
	{
		if (pButton->isVisibleTo(pGoesWell)) // The old cards are only hidden: without an event loop, they are not deleted
		{
			pButton->click();
			break;
		}
	}
	CHECK_EQUAL(rSongs.getHistory().getSetlists()[0].items.back().songId.toStdString(), suggested.toStdString());
	CHECK(!pGoesWell->getVisibleIds().contains(suggested));

	// The same things for the assistant
	const QJsonObject news = bench.use("list_songs", QJsonObject{{"which", "not_played"}, {"search", "NEW 1"}});
	CHECK_EQUAL(news["count"].toInt(), 1);
	CHECK(news["songs"].toArray()[0].toObject()["probable_percent"].toInt()>=90);
	CHECK_EQUAL(news["songs"].toArray()[0].toObject()["weak_point_times"].toInt(), 10);
	CHECK(!news["songs"].toArray()[0].toObject().contains("best_percent"));
	CHECK(bench.refuse("list_songs", QJsonObject{{"which", "loud"}}).contains("which"));
	const QJsonObject pedal = bench.use("list_songs", QJsonObject{{"which", "all"}, {"contains", QJsonArray{"double_pedal"}}});
	CHECK_EQUAL(pedal["count"].toInt(), 1);
	CHECK_EQUAL(pedal["songs"].toArray()[0].toObject()["contains"].toObject()["fills"].toInt(), 7);
	CHECK_EQUAL(pedal["songs"].toArray()[0].toObject()["stands_out_for"].toArray().size(), 2);
	CHECK_EQUAL(bench.use("list_songs", QJsonObject{{"which", "all"}, {"without", QJsonArray{"double_pedal"}}})["count"].toInt(), 0); // Not known in the other ones
	CHECK(bench.refuse("list_songs", QJsonObject{{"contains", QJsonArray{"cowbell"}}}).contains("snare_rolls"));
	CHECK(bench.refuse("list_songs", QJsonObject{{"length", "long"}}).contains("over_5_min"));
	const QJsonObject elite = bench.use("list_songs", QJsonObject{{"which", "all"}, {"elite_drums", "with"}});
	CHECK_EQUAL(elite["count"].toInt(), 1);
	CHECK_EQUAL(elite["songs"].toArray()[0].toObject()["song"].toString().toStdString(), std::string("New 3"));
	CHECK(elite["songs"].toArray()[0].toObject()["elite_drums"].toBool());
	CHECK_EQUAL(bench.use("list_songs", QJsonObject{{"which", "all"}, {"elite_drums", "without"}})["count"].toInt(), pedal["count"].toInt()+13);
	CHECK(!pedal["songs"].toArray()[0].toObject().contains("elite_drums"));
	CHECK(bench.refuse("list_songs", QJsonObject{{"elite_drums", "maybe"}}).contains("elite_drums"));
	CHECK(bench.refuse("suggest_songs", QJsonObject{{"a_lot_of", QJsonArray{"cowbell"}}}).contains("fills"));
	CHECK(bench.refuse("edit_setlist", QJsonObject{{"action", "create"}, {"name", "Rolls"}, {"proposal", "technique"}}).contains("snare_rolls"));
	const QJsonArray like = bench.use("suggest_songs", QJsonObject{{"like", QJsonArray{"Song 1"}}, {"limit", 2}})["songs"].toArray();
	CHECK_EQUAL(like.size(), 2);
	CHECK_EQUAL(like[0].toObject()["id"].toString().toStdString(), std::string("New 8"));
	CHECK(like[0].toObject()["similarity"].toDouble()>0.99);
	CHECK(bench.use("suggest_songs")["songs"].toArray().size()>=5);
	CHECK(bench.use("suggest_songs", QJsonObject{{"pattern", family}})["songs"].toArray()[0].toObject()["reason"].toString().contains("times"));
	CHECK(!bench.use("suggest_songs", QJsonObject{{"setlist", "tonight"}})["songs"].toArray().isEmpty());
	CHECK(bench.refuse("suggest_songs", QJsonObject{{"setlist", "Nothing"}}).contains("does not exist"));
	CHECK(bench.refuse("practice_song", QJsonObject{{"song", "New 1"}}).contains("full_score"));
	const QJsonObject mixed = bench.use("edit_setlist", QJsonObject{{"action", "create"}, {"name", "Mixed"}, {"songs", QJsonArray{"New 3", "Song 2"}}});
	CHECK_EQUAL(mixed["songs"].toArray().size(), 2);
	CHECK(!bench.use("edit_setlist", QJsonObject{{"action", "create"}, {"name", "Only new"}, {"proposal", "new_songs"}})["songs"].toArray().isEmpty());
	rSongs.getHistory().removeSetlist(rSongs.getHistory().getSetlists()[2].id);
	rSongs.getHistory().removeSetlist(rSongs.getHistory().getSetlists()[1].id);

	// The files of YARG and the new songs need the agreement of the user
	bench.use("edit_setlist", QJsonObject{{"action", "send_to_yarg"}, {"name", "Tonight"}});
	CHECK(rSongs.getHistory().getSetlists()[0].edition.isEmpty());
	bench.use("edit_setlist", QJsonObject{{"action", "delete"}, {"name", "Tonight"}});
	CHECK_EQUAL(int(rSongs.getHistory().getSetlists().size()), 1);
	// Two setlists never have the same name
	const QString first = rSongs.createSetlist("Concert", {});
	const QString second = rSongs.createSetlist("concert", {});
	CHECK_EQUAL(rSongs.getHistory().findSetlist(second)->name.toStdString(), std::string("concert 2"));
	rSongs.renameSetlist(second, " Concert ");
	CHECK_EQUAL(rSongs.getHistory().findSetlist(second)->name.toStdString(), std::string("Concert 2"));
	rSongs.renameSetlist(second, "Other");
	rSongs.renameSetlist(first, "CONCERT");
	CHECK_EQUAL(rSongs.getHistory().findSetlist(first)->name.toStdString(), std::string("CONCERT"));
	rSongs.renameSetlist(first, " ");
	CHECK_EQUAL(rSongs.getHistory().findSetlist(first)->name.toStdString(), std::string("CONCERT"));
}

TEST(windowsongs, "the exercises of a pattern stay the same in another pack")
{
	const QTemporaryDir dir;
	YargListener::defaultDirectory = dir.path();
	const QVariant oldFile = QSettings().value("SongHistoryFile");
	QSettings().setValue("SongHistoryFile", dir.filePath("songs.db")); // Without the patterns of the other tests
	ToolBench bench;
	QSettings().setValue("SongHistoryFile", oldFile);
	Songs& rSongs = *bench.pWindow->findChild<Songs*>();
	Exercises& rExercises = bench.rExercises;
	const auto createData = [](int tempo)
	{
		FakeHistory history;
		history.today = QDate::currentDate();
		for (int song=0; song<4; ++song)
		{
			const QString title = QString("Song %1").arg(song+1);
			history.addSong(title, "Rock", 3, tempo);
			SongHistory::Play& rPlay = history.addPlay(title, 40+song, 85);
			history.addRow(rPlay, "0.0 0.5 24.5", SongBeats::MEDIUM, 200, {0.03, 0.03, 0.03});
			for (const char* szPattern : {"0.0 0.5 24.5 36.0", "0.1 0.5 12.0 24.5"})
			{
				history.addRow(rPlay, szPattern, SongBeats::MEDIUM, 40, {0.1, 0.05, 0.05, 0.7});
				rPlay.beats.rows.back().tempo = tempo;
			}
		}
		return history.data;
	};
	rSongs.getHistory().setData(createData(118));
	const std::vector<SongAnalysis::WeakPattern> patterns = rSongs.findPatterns(Songs::SCOPE_ALL);
	CHECK_EQUAL(int(patterns.size()), 2);
	const QString family = patterns[0].family;
	CHECK_EQUAL(rSongs.practice(family).toStdString(), std::string());
	const QStringList keys = rSongs.findPractice(family)->exercises;
	CHECK_EQUAL(int(keys.size()), 2);
	Statistics& rStatistics = const_cast<Statistics&>(rExercises.getStatistics());
	const auto play = [&](const QString& key, int daysAgo)
	{
		Statistics::Attempt attempt;
		attempt.exercise = key;
		attempt.date = QDateTime::currentDateTime().addDays(-daysAgo);
		attempt.goal.right = 90;
		attempt.goal.tempo = 100;
		attempt.played.count = 100;
		attempt.played.right = 95;
		attempt.played.tempo = 100;
		attempt.played.passCount = 1;
		CHECK_EQUAL(rStatistics.write(attempt, {}).toStdString(), std::string());
	};

	// The first exercise is done: the pattern is not finished, a new one is not proposed
	play(keys[0], 0);
	std::vector<Songs::Task> tasks = rSongs.getToday();
	CHECK_EQUAL(int(tasks.size()), 1);
	CHECK(tasks[0].family==family && !tasks[0].bReview);
	CHECK(tasks[0].reason.startsWith("Started: 1 of 2"));

	// All of them are done: another pattern
	play(keys[1], 0);
	tasks = rSongs.getToday();
	CHECK_EQUAL(int(tasks.size()), 1);
	CHECK(tasks[0].family!=family);

	// Another pack, and other songs since: the exercises are in "My Scores", they stay
	rSongs.getHistory().setData(createData(131));
	CHECK(!rExercises.isListModified());
	CHECK_EQUAL(rExercises.newList().toStdString(), std::string());
	CHECK(rExercises.find(keys[0]) && ExerciseList::isScore(*rExercises.find(keys[0])));
	std::vector<int> ids;
	CHECK_EQUAL(rSongs.practice(family, std::function<void(const QString&)>(), &ids).toStdString(), std::string());
	CHECK_EQUAL(int(ids.size()), 2);
	CHECK(rExercises.find(keys[0]) && rExercises.find(keys[1]));
	CHECK(rSongs.findPractice(family)->exercises==keys);
	CHECK_EQUAL(rSongs.getProgress(*rSongs.findPractice(family)).doneCount, 2);
	CHECK(rExercises.getCurrentNode() && ids.front()<=rExercises.getCurrentNode()->id);
}

TEST(windowsongs, "the report of a song of the list, and another folder of YARG")
{
	const QTemporaryDir dir;
	const QString edition = dir.filePath("other/release");
	const QDateTime now = QDateTime::currentDateTime();
	Scores scores(edition, true);
	const QString song = QString(TEST_SONGS_DIR)+"/chart";
	scores.addSong(now.addDays(-3), "Old", song, "", "21, 4, 500, 5, 90, 10, 0, 0, 0.9");
	scores.addSong(now.addDays(-2), "Middle", QString(TEST_SONGS_DIR)+"/four lanes", "", "21, 4, 600, 5, 90, 10, 0, 0, 0.9");
	scores.addSong(now.addDays(-1), "Last", QString(TEST_SONGS_DIR)+"/five lanes", "", "21, 4, 700, 5, 90, 10, 0, 0, 0.9");
	YargListener::defaultDirectory = dir.filePath("nothing");
	ToolBench bench;
	Songs& rSongs = *bench.pWindow->findChild<Songs*>();
	QLabel* pSong = bench.pWindow->findChild<QLabel*>("labelSongName");
	const auto waitFor = [&bench](const std::function<bool()>& condition)
	{
		for (int i=0; i<500 && !condition(); ++i)
		{
			bench.wait(10);
		}
		CHECK(condition());
	};
	bench.pWindow->findChild<QPushButton*>("buttonSongs")->click();
	waitFor([&]() {return rSongs.getHistory().isRead() && !rSongs.getHistory().isReading();});
	CHECK(rSongs.getHistory().getData().plays.empty());

	// The list follows the folder, without a new start
	bench.use("change_settings", QJsonObject{{"changes", QJsonObject{{"yarg.folder", dir.filePath("other")}}}, {"reason", "Test"}});
	bench.answer(true);
	waitFor([&]() {return rSongs.getHistory().getData().plays.size()==3;});

	// A song is played, and eProDrums does not know it: the numbers are not the same anymore
	scores.addSong(now.addSecs(-60), "Unknown", song, "", "21, 4, 800, 5, 90, 10, 0, 0, 0.9");
	const QString id = rSongs.getHistory().getData().plays[1].songId;
	rSongs.setSelection(QStringList(id));
	waitFor([&]() {return toPlain(pSong)=="Middle - Band";});
	const QJsonArray songs = bench.use("list_songs", QJsonObject{{"which", "played"}, {"search", "Middle"}})["songs"].toArray();
	CHECK_EQUAL(int(songs.size()), 1);
	const QString playId = songs[0].toObject()["play_id"].toString();
	CHECK_EQUAL(bench.use("get_song_report", QJsonObject{{"play_id", playId}})["song"].toString().toStdString(), std::string("Middle - Band"));
	CHECK_EQUAL(bench.use("get_song_report")["song"].toString().toStdString(), std::string("Unknown - Band"));
	CHECK(bench.refuse("get_song_report", QJsonObject{{"play_id", "nothing"}}).contains("no such song"));
	bench.pWindow->findChild<QToolButton*>("toolButtonNextSong")->click();
	waitFor([&]() {return toPlain(pSong)=="Last - Band";});

	// Its name opens the menu of this song
	useMenu([pSong]() {emit pSong->linkActivated("song:Last - Band");}, "actionShowInSongs");
	CHECK_EQUAL(rSongs.getSelection().join(',').toStdString(), rSongs.getHistory().getData().plays[2].songId.toStdString());
}

/**
 * The songs of a setlist one after the other, for a band: by the user, then by the assistant.
 */
TEST(rehearsalwindow, "a rehearsal: the songs of a setlist, their keys, their parts, and the loops")
{
	const QTemporaryDir dir;
	const int barCount = FakeLilypond::read(FakeLilypond::getFiles().back()).getMeasureCount(); // All the scores have this drawing
	CHECK(barCount>=4);
	Scores scores(dir.filePath("yarg/release"), true);
	QJsonArray folders;
	for (int song=1; song<=3; ++song)
	{
		const QString folder = dir.filePath(QString("song%1").arg(song));
		CHECK(QDir().mkpath(folder));
		QFile file(folder+"/notes.chart");
		CHECK(file.open(QIODevice::WriteOnly));
		QString notes;
		for (int bar=0; bar<barCount; ++bar)
		{
			for (int i=0; i<4; ++i) {notes += QString("  %1 = N %2 0\n").arg((4*bar+i)*192).arg((bar+i*song)%5);}
		}
		// The last chart has no drums
		file.write(QString("[Song]\n{\n  Resolution = 192\n}\n[SyncTrack]\n{\n  0 = TS 4\n  0 = B 240000\n}\n[Events]\n{\n  0 = E \"section Intro\"\n  768 = E \"section Chorus\"\n  1536 = E \"section Bridge\"\n  %2 = E \"section Solo\"\n"
			"  192 = E \"phrase_start\"\n  192 = E \"lyric La\"\n  384 = E \"phrase_end\"\n  576 = E \"phrase_start\"\n  576 = E \"lyric Paper\"\n  768 = E \"lyric lanterns on the water tonight\"\n  2304 = E \"phrase_end\"\n"
			"  2496 = E \"phrase_start\"\n  2496 = E \"lyric Count the windows one by one\"\n  2688 = E \"phrase_end\"\n}\n%1").arg(song==3 ? QString() : "[ExpertDrums]\n{\n"+notes+"}\n").arg(768*(barCount-1)).toUtf8());
		file.close();
		QFile ini(folder+"/song.ini");
		CHECK(ini.open(QIODevice::WriteOnly) && ini.write(QString("[song]\nname = Tune %1\nartist = Band\n").arg(song).toUtf8())>0);
		ini.close();
		QFile sound(folder+"/guitar.ogg");
		CHECK(sound.open(QIODevice::WriteOnly) && sound.write("ogg")==3);
		sound.close();
		scores.addSong(QDateTime::currentDateTime().addDays(-song), QString("Tune %1").arg(song), folder, "", "21, 4, 500, 5, 90, 10, 0, 0, 0.9");
		folders.append(folder);
	}
	QFile settings(dir.filePath("yarg/release/settings.json"));
	CHECK(settings.open(QIODevice::WriteOnly));
	settings.write(QJsonDocument(QJsonObject{{"SongFolders", folders}}).toJson());
	settings.close();
	const QString yargBefore = YargListener::defaultDirectory;
	YargListener::defaultDirectory = dir.filePath("yarg");
	{
		ToolBench bench;
		Songs& rSongs = *bench.pWindow->findChild<Songs*>();
		Exercises& rExercises = bench.rExercises;
		ExercisePlayer& rPlayer = rExercises.getPlayer();
		SoundMixer& rMixer = *bench.pWindow->findChild<SoundMixer*>();
		SongsWidget* pWidget = bench.pWindow->findChild<SongsWidget*>();
		Rehearsal& rRehearsal = *bench.pWindow->findChild<Rehearsal*>();
		RehearsalView* pView = rRehearsal.getView();
		const auto waitFor = [&bench](const std::function<bool()>& condition)
		{
			for (int i=0; i<1000 && !condition(); ++i) {bench.wait(10);}
			CHECK(condition());
		};
		rSongs.use();
		waitFor([&]() {return rSongs.getHistory().isRead() && !rSongs.getHistory().isReading() && rSongs.getHistory().getData().plays.size()==3;});
		const auto playSound = []() {FakeAudioOutput::pInstance.load()->play(48000*4, PortMidiLibrary::now());}; // The sound card of the test
		const auto hasBlueBars = [&rExercises]()
		{
			rExercises.getView()->verticalScrollBar()->setValue(0);
			const QImage image = rExercises.getView()->viewport()->grab().toImage();
			int count = 0;
			for (int y=0; y<image.height(); y+=2)
			{
				for (int x=0; x<image.width(); x+=2)
				{
					const QColor color = image.pixelColor(x, y); // A light blue on white
					count += std::abs(color.red()-220)<=3 && std::abs(color.green()-232)<=3 && std::abs(color.blue()-251)<=3;
				}
			}
			return count>100;
		};
		const auto press = [pView](Qt::Key key)
		{
			QKeyEvent event(QEvent::KeyPress, key, Qt::NoModifier);
			QCoreApplication::sendEvent(pView, &event);
		};

		// The setlist, and its settings by the user
		bench.use("edit_setlist", QJsonObject{{"action", "create"}, {"name", "Friday"}, {"songs", QJsonArray{"Tune 1", "Tune 2", "Tune 3"}}});
		bench.pWindow->findChild<QPushButton*>("buttonSongs")->click();
		QTreeWidget* pTree = pWidget->findChild<QTreeWidget*>("treeSetlist");
		QWidget* pSettings = pWidget->findChild<QWidget*>("widgetRehearsalSong");
		CHECK(pSettings->isHidden() && pTree->isColumnHidden(3) && pTree->isColumnHidden(4) && pTree->isColumnHidden(5));
		const QString setlistId = pWidget->getSetlist();
		const auto getSetlist = [&]() {return *rSongs.getHistory().findSetlist(setlistId);};
		pTree->topLevelItem(0)->setSelected(true);
		CHECK(!pSettings->isHidden());
		for (int i=0; i<3; ++i) {pWidget->findChild<QToolButton*>("buttonKeyDownSetlist")->click();}
		CHECK_EQUAL(getSetlist().items[0].key, -3);
		CHECK(!pTree->isColumnHidden(3) && pTree->topLevelItem(0)->text(3).contains("3"));
		CHECK(pTree->topLevelItem(0)->isSelected());
		pWidget->findChild<QSpinBox*>("spinBoxSetlistTempo")->setValue(125);
		CHECK_EQUAL(getSetlist().items[0].speed, 125);
		QLineEdit* pNote = pWidget->findChild<QLineEdit*>("editSetlistNote");
		pNote->setFocus();
		pNote->insert("Twice");
		pTree->clearSelection(); // Another song: the note is not lost
		pTree->topLevelItem(1)->setSelected(true);
		CHECK_EQUAL(getSetlist().items[0].note.toStdString(), std::string("Twice"));
		CHECK(getSetlist().items[1].note.isEmpty() && pNote->text().isEmpty());
		pWidget->findChild<QCheckBox*>("checkBoxBand_guitar")->click();
		CHECK_EQUAL(getSetlist().band.join(',').toStdString(), std::string("drums,vocals,guitar"));
		QComboBox* pSongKey = pWidget->findChild<QComboBox*>("comboSetlistSongKey");
		pTree->clearSelection();
		pTree->topLevelItem(0)->setSelected(true);
		pSongKey->setCurrentIndex(pSongKey->findData(MusicKey::find("E")));
		emit pSongKey->activated(pSongKey->currentIndex());
		CHECK_EQUAL(rExercises.getSongKey(getSetlist().items[0].songId), MusicKey::find("E"));

		// The first song is presented: nothing is played
		const float guitar = rMixer.getLevels()->gains[SoundMixer::GUITAR];
		CHECK(guitar>0 && !rExercises.getWidget()->isFollowing());
		rExercises.getWidget()->setMusic(false); // The user has practised without it
		pWidget->findChild<QPushButton*>("buttonRehearse")->click();
		CHECK(rExercises.getWidget()->isMusic());
		CHECK(rRehearsal.isActive() && pView->isVisible());
		CHECK_EQUAL(bench.use("get_state")["full_screen"].toBool(), true);
		waitFor([&]() {return rRehearsal.getState()==Rehearsal::READY;});
		CHECK(!rPlayer.isPlaying());
		CHECK_EQUAL(pView->findChild<QLabel*>("labelRehearsalTitle")->text().toStdString(), std::string("Tune 1"));
		CHECK_EQUAL(pView->findChild<QLabel*>("labelRehearsalNote")->text().toStdString(), std::string("Twice"));
		CHECK_EQUAL(pView->findChild<QLabel*>("labelRehearsalKey")->text().toStdString(), MusicKey::getName(MusicKey::transpose(MusicKey::find("E"), -3)).toStdString());
		CHECK(pView->findChild<QLabel*>("labelRehearsalBand")->text().contains("guitar"));
		CHECK(pView->findChild<QLabel*>("labelRehearsalNext")->text().contains("Tune 2"));
		CHECK_EQUAL(rRehearsal.getTempo(), 300);
		CHECK_EQUAL(rPlayer.getKey(), -3);
		CHECK_EQUAL(rMixer.getLevels()->gains[SoundMixer::GUITAR].load(), 0.f);
		CHECK_EQUAL(int(rRehearsal.getSections().size()), 4);
		CHECK_EQUAL(rRehearsal.getSections()[1].measure, 1);
		CHECK_EQUAL(rRehearsal.getSections()[1].end, 2);
		CHECK(rExercises.isTemporary()); // The list of the user does not change

		// Another key: kept in the setlist, not in the exercises
		pView->findChild<QToolButton*>("buttonKeyUpRehearsal")->click();
		CHECK_EQUAL(getSetlist().items[0].key, -2);
		CHECK_EQUAL(rPlayer.getKey(), -2);
		rExercises.setMusicKey(-4); // With the menu of the music
		CHECK_EQUAL(getSetlist().items[0].key, -4);
		CHECK_EQUAL(pView->findChild<KeyControl*>("keyRehearsal")->getValue(), -4);

		// Only the chorus, in a loop, then the beginning again
		press(Qt::Key_Right);
		press(Qt::Key_Right);
		press(Qt::Key_L);
		CHECK(rRehearsal.getSection()==1 && rRehearsal.isLoop());
		press(Qt::Key_Space);
		CHECK(rRehearsal.getState()==Rehearsal::PLAYING && rPlayer.isPlaying() && rPlayer.isFollowed() && !pView->isVisible());
		CHECK(rPlayer.getTake().firstMeasure==1 && rPlayer.getTake().lastMeasure==1);
		playSound();
		bench.wait(2500); // One bar is 0.8 s: still the same one
		CHECK(rPlayer.isPlaying() && hasBlueBars());
		bench.use("rehearse", QJsonObject{{"action", "stop"}});
		waitFor([&]() {return rRehearsal.getState()==Rehearsal::READY;});
		CHECK(pView->isVisible() && rRehearsal.getIndex()==0 && rRehearsal.getSection()==1);
		press(Qt::Key_L);

		// The bars chosen on the score
		pView->findChild<QPushButton*>("buttonRehearsalScore")->click();
		QPushButton* pBack = bench.pWindow->findChild<QPushButton*>("buttonRehearsalBack");
		pBack = pBack ? pBack : rExercises.getView()->findChild<QPushButton*>("buttonRehearsalBack");
		CHECK(!pView->isVisible() && pBack && pBack->isVisible());
		rExercises.getView()->setSelection(2, 3);
		emit rExercises.getWidget()->signalPlay(300, 0);
		CHECK(rPlayer.isPlaying() && rPlayer.getTake().firstMeasure==2 && rPlayer.getTake().lastMeasure==3);
		rExercises.stop();
		bench.wait(50);
		CHECK(rRehearsal.getState()==Rehearsal::READY && !pView->isVisible() && pBack->isVisible());
		pBack->click();
		CHECK(pView->isVisible() && !pBack->isVisible());

		// The normal command is never a loop, even if the exercise is played until Stop
		pView->findChild<QPushButton*>("buttonRehearsalScore")->click();
		rExercises.getView()->setSelection(-1, -1);
		emit rExercises.getWidget()->signalPlay(300, 0);
		CHECK(rRehearsal.getState()==Rehearsal::PLAYING && !rRehearsal.isLoop() && rPlayer.getPassCount()==1);
		CHECK(!hasBlueBars());
		rExercises.stop();
		waitFor([&]() {return rRehearsal.getState()==Rehearsal::READY;});
		QCheckBox* pLoop = pView->findChild<QCheckBox*>("checkBoxRehearsalLoop");
		CHECK(pView->isVisible() && !pLoop->isHidden());
		const auto countFilled = [pLoop]() // The box is empty, or full
		{
			const QImage image = pLoop->grab().toImage();
			const QColor filled = pLoop->palette().color(QPalette::Active, QPalette::Highlight);
			int count = 0;
			for (int y=0; y<image.height(); ++y)
			{
				for (int x=0; x<image.height(); ++x) {count += image.pixelColor(x, y)==filled;}
			}
			return count;
		};
		CHECK(!pLoop->isChecked());
		CHECK_EQUAL(countFilled(), 0);
		pLoop->click();
		CHECK(rRehearsal.isLoop() && countFilled()>=10);
		pLoop->click();
		CHECK(!rRehearsal.isLoop() && countFilled()==0);

		// Without bars, a loop of the whole song
		pView->findChild<QPushButton*>("buttonRehearsalScore")->click();
		rExercises.getView()->setSelection(-1, -1);
		rExercises.getWidget()->findChild<QAction*>("actionPlayLoop")->trigger();
		CHECK(rRehearsal.getState()==Rehearsal::PLAYING && rRehearsal.isLoop() && rPlayer.getPassCount()==0);
		CHECK(!hasBlueBars());
		rExercises.stop();
		waitFor([&]() {return rRehearsal.getState()==Rehearsal::READY;});
		CHECK(pView->isVisible() && rExercises.isScreenAwake()); // The musicians talk
		rRehearsal.setLoop(false);

		// The tempo chosen beside the score is the one of the song
		pView->findChild<QPushButton*>("buttonRehearsalScore")->click();
		rExercises.getWidget()->setTempo(180);
		emit rExercises.getWidget()->signalPlay(180, 1);
		CHECK_EQUAL(int(std::lround(rPlayer.getTake().tempo)), 180);
		CHECK_EQUAL(getSetlist().items[0].speed, 75);
		rExercises.stop();
		waitFor([&]() {return rRehearsal.getState()==Rehearsal::READY;});
		pView->findChild<QPushButton*>("buttonRehearsalScore")->click();
		rExercises.getView()->setSelection(1, 2);
		rExercises.getWidget()->setTempo(150); // Some bars, slower: not the whole song
		emit rExercises.getWidget()->signalPlay(150, 0);
		rExercises.stop();
		bench.wait(50);
		CHECK_EQUAL(getSetlist().items[0].speed, 75);
		pView->parentWidget()->findChild<QPushButton*>("buttonRehearsalBack")->click();
		CHECK_EQUAL(rExercises.getWidget()->getTempo(), 180);
		rRehearsal.setSpeed(125);
		CHECK_EQUAL(rExercises.getWidget()->getTempo(), 300);

		// From the solo until the end: the next song is presented by itself
		const QJsonObject played = bench.use("rehearse", QJsonObject{{"action", "play"}, {"part", "solo"}});
		CHECK_EQUAL(played["state"].toString().toStdString(), std::string("playing"));
		CHECK_EQUAL(played["section"].toString().toStdString(), std::string("Solo"));
		CHECK(!hasBlueBars());
		playSound();
		waitFor([&]() {return rRehearsal.getIndex()==1 && rRehearsal.getState()==Rehearsal::READY;});
		CHECK(pView->isVisible() && !rPlayer.isPlaying());
		CHECK_EQUAL(rPlayer.getKey(), 0);
		CHECK(pView->findChild<QLabel*>("labelRehearsalNote")->isHidden());
		CHECK_EQUAL(rRehearsal.getTempo(), 240);

		// A song without drums has no score: the band goes on with the other ones
		const QJsonObject problem = bench.use("rehearse", QJsonObject{{"action", "next"}});
		CHECK_EQUAL(problem["state"].toString().toStdString(), std::string("problem"));
		CHECK(!problem["problem"].toString().isEmpty());
		CHECK(!pView->findChild<QPushButton*>("buttonRehearsalStart")->isEnabled());
		CHECK(bench.refuse("rehearse", QJsonObject{{"action", "next"}}).contains("3 songs"));
		press(Qt::Key_PageUp);
		waitFor([&]() {return rRehearsal.getIndex()==1 && rRehearsal.getState()==Rehearsal::READY;});

		// The words of the song
		LyricsWindow* pLyrics = rRehearsal.getLyricsWindow();
		pView->findChild<QPushButton*>("buttonRehearsalLyrics")->click();
		bench.wait(50);
		CHECK(pLyrics->isVisible() && pLyrics->getLyrics().getLines().size()==3);
		for (const bool bPlaying : {true, false}) // The singer has the keyboard
		{
			QKeyEvent space(QEvent::KeyPress, Qt::Key_Space, Qt::NoModifier);
			QCoreApplication::sendEvent(pLyrics, &space);
			CHECK_EQUAL(rPlayer.isPlaying(), bPlaying);
		}
		waitFor([&]() {return rRehearsal.getState()==Rehearsal::READY;});
		// The next line takes the place of the current one little by little
		CHECK(!pLyrics->isMoving());
		bench.use("rehearse", QJsonObject{{"action", "play"}, {"part", "beginning"}});
		playSound();
		const auto getImage = [pLyrics]() {return pLyrics->grab().toImage();};
		waitFor([&]() {return pLyrics->isMoving();});
		const QImage beginning = getImage();
		bench.wait(100);
		CHECK(pLyrics->isMoving() && getImage()!=beginning);
		waitFor([&]() {return !pLyrics->isMoving();});
		CHECK(rPlayer.isPlaying() && getImage()!=beginning);

		// The color goes through the letters
		const auto countSung = [&getImage]()
		{
			const QImage image = getImage();
			int count = 0;
			for (int y=0; y<image.height(); ++y)
			{
				for (int x=0; x<image.width(); ++x) {count += image.pixelColor(x, y)==QColor(255, 196, 60);}
			}
			return count;
		};
		std::vector<int> counts;
		for (int i=0; i<5; ++i)
		{
			counts.push_back(countSung());
			bench.wait(40);
		}
		CHECK(std::is_sorted(counts.begin(), counts.end()) && std::set<int>(counts.begin(), counts.end()).size()>=3);

		// Only a part of the window was drawn each time: it is the same as all at once
		const auto isClean = [&]()
		{
			const QImage* pScreen = pLyrics->backingStore() ? dynamic_cast<const QImage*>(pLyrics->backingStore()->paintDevice()) : nullptr;
			const QImage image = getImage().convertToFormat(QImage::Format_RGB32);
			return pScreen && pScreen->convertToFormat(QImage::Format_RGB32).copy(image.rect())==image;
		};
		bool bClean = false;
		for (int i=0; i<20 && !bClean; ++i)
		{
			bench.wait(15);
			bClean = isClean();
		}
		CHECK(bClean && !pLyrics->isMoving());
		rExercises.stop();
		CHECK(!pLyrics->isMoving());
		waitFor([&]() {return rRehearsal.getState()==Rehearsal::READY;});
		bench.use("rehearse", QJsonObject{{"lyrics", false}});
		CHECK(!pLyrics->isVisible());

		// The setlist changes during the rehearsal
		bench.use("edit_setlist", QJsonObject{{"action", "set_rehearsal"}, {"name", "Friday"}, {"songs", QJsonArray{"Tune 2"}}, {"key_semitones", 5}, {"tempo_percent", 50}, {"note", "Slow"}, {"song_key", "Am"}, {"who_plays", QJsonArray{"drums"}}, {"clicks", true}});
		CHECK_EQUAL(rPlayer.getKey(), 5);
		CHECK_EQUAL(rRehearsal.getTempo(), 120);
		CHECK_EQUAL(pView->findChild<QLabel*>("labelRehearsalNote")->text().toStdString(), std::string("Slow"));
		CHECK_EQUAL(rMixer.getLevels()->gains[SoundMixer::GUITAR].load(), guitar);
		CHECK(bench.refuse("edit_setlist", QJsonObject{{"action", "set_rehearsal"}, {"name", "Friday"}, {"songs", QJsonArray{"Tune 2"}}, {"key_semitones", 13}}).contains("12"));
		CHECK(bench.refuse("edit_setlist", QJsonObject{{"action", "set_rehearsal"}, {"name", "Friday"}, {"who_plays", QJsonArray{"banjo"}}}).contains("musician"));
		CHECK(bench.refuse("edit_setlist", QJsonObject{{"action", "set_rehearsal"}, {"name", "Friday"}, {"key_semitones", 1}}).contains("songs is missing"));
		CHECK(bench.refuse("edit_setlist", QJsonObject{{"action", "set_rehearsal"}, {"name", "Friday"}, {"songs", QJsonArray{"Tune 2"}}, {"song_key", "H"}}).contains("song_key"));
		bench.use("edit_setlist", QJsonObject{{"action", "move"}, {"name", "Friday"}, {"songs", QJsonArray{"Tune 2"}}, {"position", 1}});
		CHECK(rRehearsal.getIndex()==0 && rRehearsal.getItem()->title=="Tune 2");
		const QString sheet = dir.filePath("friday.pdf");
		bench.use("edit_setlist", QJsonObject{{"action", "rehearsal_sheet"}, {"name", "Friday"}, {"path", sheet}});
		CHECK(QFileInfo(sheet).size()>0);
		CHECK(bench.refuse("edit_setlist", QJsonObject{{"action", "rehearsal_sheet"}, {"name", "Friday"}, {"path", sheet}}).contains("exists"));

		// The end: everything is as before
		pView->findChild<QPushButton*>("buttonRehearsalEnd")->click();
		CHECK(!rRehearsal.isActive() && !pView->isVisible());
		CHECK_EQUAL(bench.use("get_state")["full_screen"].toBool(), false);
		CHECK(!rExercises.getWidget()->isFollowing() && !rExercises.isScreenAwake() && !rExercises.getWidget()->isMusic());
		CHECK_EQUAL(rPlayer.getKey(), 0);
		CHECK_EQUAL(rMixer.getLevels()->gains[SoundMixer::GUITAR].load(), guitar);
		CHECK(bench.refuse("rehearse", QJsonObject{{"action", "play"}}).contains("no rehearsal"));

		// The parts of the song without a rehearsal
		CHECK_EQUAL(bench.use("get_state")["song_parts"].toArray().size(), 4);
		emit rExercises.getWidget()->findChild<QMenu*>("menuSections")->aboutToShow();
		rExercises.getWidget()->findChild<QAction*>("actionSection2")->trigger();
		CHECK_EQUAL(rExercises.getSelectedSection(), 1);
		CHECK(rExercises.getSelectedMeasures()==std::make_pair(1, 1));
		CHECK(rExercises.getWidget()->getPlayText().contains("Chorus"));
		rExercises.getView()->setSelection(0, 1);
		CHECK_EQUAL(rExercises.getSelectedSection(), -1);
		CHECK(rExercises.getSelectedMeasures()==std::make_pair(0, 1));
		CHECK(bench.use("play_exercise", QJsonObject{{"part", "intro"}, {"follow", true}})["playing"].toBool());
		CHECK(rPlayer.getTake().firstMeasure==0 && rPlayer.getTake().lastMeasure==0);
		bench.use("stop_exercise");
		CHECK(bench.refuse("play_exercise", QJsonObject{{"part", "outro"}}).contains("song_parts"));

		// Removed during the rehearsal, then another score is chosen in the list
		bench.use("rehearse", QJsonObject{{"action", "start"}, {"setlist", "Friday"}, {"number", 2}, {"full_screen", false}});
		CHECK(rRehearsal.isActive() && rRehearsal.getItem()->title=="Tune 1");
		bench.use("edit_setlist", QJsonObject{{"action", "remove"}, {"name", "Friday"}, {"songs", QJsonArray{"Tune 1"}}});
		CHECK(!rRehearsal.isActive());
		bench.use("rehearse", QJsonObject{{"action", "start"}, {"setlist", "Friday"}, {"full_screen", false}});
		waitFor([&]() {return rRehearsal.getState()==Rehearsal::READY;});
		selectExercise(bench, 0);
		CHECK(!rRehearsal.isActive() && !rExercises.getWidget()->isFollowing());

		// Also when the song of the rehearsal has a problem: its page is not in front of the exercise
		bench.use("rehearse", QJsonObject{{"action", "start"}, {"setlist", "Friday"}, {"number", 2}, {"full_screen", false}});
		CHECK(rRehearsal.getState()==Rehearsal::PROBLEM && pView->isVisible());
		selectExercise(bench, 1);
		CHECK(!rRehearsal.isActive() && !pView->isVisible());

		// A loop is only for this time, and the words of a song are not the ones of an exercise
		rExercises.getWidget()->setRepeatCount(3);
		rExercises.getWidget()->findChild<QAction*>("actionPlayLoop")->trigger();
		CHECK(rPlayer.isPlaying() && rPlayer.getPassCount()==0);
		rExercises.stop();
		CHECK_EQUAL(rExercises.getCurrentNode()->repeatCount, 3);
		pLyrics->open();
		bench.wait(50);
		CHECK(pLyrics->isVisible() && pLyrics->getLyrics().isEmpty());
		pLyrics->hide();

		// Anything, in any order
		bench.use("edit_setlist", QJsonObject{{"action", "add"}, {"name", "Friday"}, {"songs", QJsonArray{"Tune 1", "Tune 2", "Tune 3"}}});
		const QByteArray seedText = qgetenv("EPRODRUMS_TEST_SEED");
		std::mt19937 random(seedText.isEmpty() ? 1u : seedText.toUInt());
		const auto pick = [&random](int count) {return int(random()%unsigned(count));};
		rExercises.getWidget()->setFollowing(false);
		rExercises.getWidget()->setMusic(false);
		QWidget* pBackButton = pView->parentWidget()->findChild<QPushButton*>("buttonRehearsalBack");
		QStringList done;
		for (int step=0; step<(seedText.isEmpty() ? 150 : 600); ++step)
		{
			const QStringList titles = {"Tune 1", "Tune 2", "Tune 3"};
			const int action = pick(26);
			done << QString::number(action);
			if (!seedText.isEmpty()) {std::cerr << action << ' ' << std::flush;}
			const auto clickView = [pView](const char* pName) {QPushButton* pButton = pView->findChild<QPushButton*>(pName); if (pButton->isVisible()) {pButton->click();}};
			switch (action)
			{
			case 0: case 1: case 2: emit pWidget->signalRehearse(setlistId, pick(std::max(1, int(getSetlist().items.size())))); break;
			case 3: case 4: case 5: rExercises.getWidget()->togglePlay(); break;
			case 6: if (pView->isVisible()) {press(Qt::Key_Space);} break;
			case 7: if (pView->isVisible()) {press(pick(2)==0 ? Qt::Key_Left : Qt::Key_Right);} break;
			case 8: if (pView->isVisible()) {press(Qt::Key_L);} break;
			case 9: if (pView->isVisible()) {press(Qt::Key_PageUp);} break;
			case 10: if (pView->isVisible()) {press(Qt::Key_PageDown);} break;
			case 11: clickView("buttonRehearsalScore"); break;
			case 12: if (pBackButton->isVisible()) {static_cast<QPushButton*>(pBackButton)->click();} break;
			case 13: clickView("buttonRehearsalLyrics"); break;
			case 14: if (pick(4)==0) {clickView("buttonRehearsalEnd");} break;
			case 15: if (!rPlayer.isPlaying() && pick(3)==0) {selectExercise(bench, pick(3));} break;
			case 16: rExercises.setMusicKey(pick(25)-12); break;
			case 17: rRehearsal.setSpeed(50+pick(101)); break;
			case 18: rRehearsal.setKey(pick(25)-12); break;
			case 19: rExercises.getWidget()->findChild<QAction*>("actionPlayLoop")->trigger(); break;
			case 20: if (!rPlayer.isPlaying()) {rExercises.getView()->setSelection(pick(4)-1, pick(4)-1);} break;
			case 21: if (!rPlayer.isPlaying()) {rExercises.selectSection(pick(5)-1);} break;
			case 22: rSongs.addToSetlist(setlistId, {rSongs.getHistory().getData().plays[size_t(pick(3))].songId}); break;
			case 23:
			{
				SongHistory::Setlist setlist = getSetlist();
				if (setlist.items.size()>1)
				{
					pick(4)==0 ? setlist.items.erase(setlist.items.begin()+pick(int(setlist.items.size()))) : setlist.items.begin();
					std::shuffle(setlist.items.begin(), setlist.items.end(), random);
					rSongs.getHistory().setSetlist(setlist);
				}
				break;
			}
			case 24: if (rPlayer.isPlaying() && FakeAudioOutput::pInstance.load()) {playSound();} break;
			case 25: if (pBackButton->isVisible()) {rExercises.getWidget()->setTempo(60+pick(200));} break;
			}
			bench.wait(pick(3)==0 ? 30 : 0);
			if (pick(3)!=0)
			{
				continue; // Several actions before the next events
			}
			bench.wait(20);
			QString error;
			const Rehearsal::State state = rRehearsal.getState();
			const SongHistory::Setlist::Item* pItem = rRehearsal.getItem();
			if (!rRehearsal.isActive())
			{
				error = pView->isVisible() || pBackButton->isVisible() ? "visible" : rMixer.getLevels()->gains[SoundMixer::GUITAR]!=guitar ? "band" : rExercises.isScreenAwake()!=rPlayer.isPlaying() ? "screen" : "";
			}
			else if (!pItem)
			{
				error = "no item";
			}
			else
			{
				const QString songId = rPlayer.getScore().getSong().id;
				error = (state==Rehearsal::PLAYING)!=rPlayer.isPlaying() ? "playing" : !rExercises.isScreenAwake() ? "screen off" : !rExercises.getWidget()->isFollowing() ? "not followed"
					: (state==Rehearsal::READY || state==Rehearsal::PLAYING) && songId!=pItem->songId ? "other song" : songId==pItem->songId && rPlayer.getKey()!=pItem->key ? "key"
					: songId==pItem->songId && rExercises.getWidget()->getMusicKey()!=pItem->key ? "key of the widget"
					: state==Rehearsal::READY && pView->isVisible()==pBackButton->isVisible() ? "presentation" : state==Rehearsal::PLAYING && (pView->isVisible() || pBackButton->isVisible()) ? "presentation while playing"
					: pView->isVisible() && rExercises.getWidget()->getTempo()!=rRehearsal.getTempo() && state==Rehearsal::READY ? "tempo" : pView->isVisible() && pView->findChild<QLabel*>("labelRehearsalTitle")->text()!=pItem->title ? "title"
					: pView->isVisible() && pView->findChild<QCheckBox*>("checkBoxRehearsalLoop")->isChecked()!=rRehearsal.isLoop() ? "loop" : rMixer.getLevels()->gains[SoundMixer::SCORE]!=0 ? "drums" : "";
			}
			if (!error.isEmpty())
			{
				CHECK_EQUAL(QString("%1 in the state %2 after %3").arg(error).arg(state).arg(done.mid(std::max(0, int(done.size())-25)).join(' ')).toStdString(), std::string());
				break;
			}
		}
		rRehearsal.stop();
		rExercises.stop();
		pLyrics->hide();
	}
	YargListener::defaultDirectory = yargBefore;
}

TEST(windowsongs, "the music of a song is known at the start, and an old full score finds its song")
{
	const QTemporaryDir dir;
	const QString song = dir.filePath("song");
	CHECK(QDir().mkpath(song));
	for (const QFileInfo& file : QDir(QString(TEST_SONGS_DIR)+"/chart").entryInfoList({"notes.*", "song.ini"}, QDir::Files)) {CHECK(QFile::copy(file.filePath(), song+"/"+file.fileName()));}
	QFile sound(song+"/song.ogg");
	CHECK(sound.open(QIODevice::WriteOnly) && sound.write("ogg")==3);
	sound.close();
	Scores scores(dir.filePath("yarg/release"), true);
	scores.addSong(QDateTime::currentDateTime().addDays(-1), "Mine", song, "", "21, 4, 500, 5, 90, 10, 0, 0, 0.9");
	QFile settings(dir.filePath("yarg/release/settings.json"));
	CHECK(settings.open(QIODevice::WriteOnly));
	settings.write(QJsonDocument(QJsonObject{{"SongFolders", QJsonArray{song, dir.filePath("other")}}}).toJson());
	settings.close();

	// The same song, written by somebody else
	QFile ini(dir.filePath("other/song.ini"));
	CHECK(QDir().mkpath(dir.filePath("other")) && ini.open(QIODevice::WriteOnly) && ini.write("[song]\nname = Mine\nartist = Band\n")>0);
	ini.close();
	QFile notes(song+"/notes.chart");
	QFile otherNotes(dir.filePath("other/notes.chart"));
	CHECK(notes.open(QIODevice::ReadOnly) && otherNotes.open(QIODevice::WriteOnly));
	otherNotes.write(notes.readAll().replace("= N 2 0", "= N 3 0"));
	otherNotes.close();
	YargListener::defaultDirectory = dir.filePath("yarg");
	const auto findScore = [](Exercises& rExercises)
	{
		ExerciseList::Node* pFound = nullptr;
		for (ExerciseList::Node* pNode : rExercises.getList().getExercises()) {pFound = pNode->name.startsWith("Full score") ? pNode : pFound;}
		CHECK(pFound);
		return pFound;
	};
	const auto waitFor = [](WindowBench& rBench, const std::function<bool()>& condition)
	{
		for (int i=0; i<500 && !condition(); ++i) {rBench.wait(10);}
		CHECK(condition());
	};
	{
		ToolBench bench;
		Songs& rSongs = *bench.pWindow->findChild<Songs*>();
		rSongs.use();
		waitFor(bench, [&]() {return rSongs.getHistory().isRead() && !rSongs.getHistory().isReading() && !rSongs.getHistory().getData().plays.empty();});
		emit rSongs.signalScore(rSongs.getHistory().getData().plays[0].songId);
		bench.wait(300);
		const ExerciseList::Node* pFull = findScore(bench.rExercises);
		CHECK(pFull && bench.pWindow->findChild<ExerciseTree*>("treeScores")->hasSound(pFull->id));
	}
	WindowBench bench(QKeySequence(), false, false, true); // Next start
	Songs& rSongs = *bench.pWindow->findChild<Songs*>();
	Exercises& rExercises = *bench.pWindow->findChild<Exercises*>();
	const ExerciseTree* pTree = bench.pWindow->findChild<ExerciseTree*>("treeScores");
	ExerciseList::Node* pNode = findScore(rExercises);
	CHECK(!rSongs.getHistory().isRead()); // The user has not opened the songs
	CHECK(pNode && pTree->hasSound(pNode->id));
	if (!pNode)
	{
		return;
	}

	// A score of an older version only has the name of its song. The user has changed its own name, and its last result was reset
	const QString songId = Score::Song::readId(pNode->score.source);
	Score texts;
	texts.source = Score::Song::remove(pNode->score.source);
	texts.readTexts();
	pNode->score = texts;
	pNode->name = "Full score to learn";
	pNode->oldTake.score = texts;
	CHECK(Score::Song::readId(pNode->score.source).isEmpty());
	emit rExercises.getWidget()->signalUpdateScore(pNode->id);
	emit rExercises.getWidget()->signalUpdateScores(ExerciseList::SCORES); // Only the last click counts: the whole folder, when the songs are read
	waitFor(bench, [&]() {return !Score::Song::readId(findScore(rExercises)->score.source).isEmpty();});
	bench.wait(300);
	CHECK(pTree->hasSound(findScore(rExercises)->id));
	CHECK_EQUAL(int(rSongs.findReports(QString(), ExerciseList::toName(rSongs.createReport(songId).result.song)).size()), 2);
	CHECK_EQUAL(Score::Song::readId(pNode->score.source).toStdString(), songId.toStdString()); // Not the other song with this name
	CHECK(pNode->oldTake.score.source.isEmpty() && pNode->score.instructions==texts.instructions && pNode->name=="Full score to learn");

	// None of them has these notes: the score of the user stays
	texts.source.replace("sn", "tomh");
	texts.readTexts();
	pNode->score = texts;
	CHECK(rExercises.getServer().start(0).isEmpty());
	McpClient client(rExercises.getServer().getAddress());
	CHECK(client.useTool("edit_exercise_pack", QJsonObject{{"action", "update_score"}, {"id", pNode->id}}, true)["error"].toString().contains("Several songs"));
	CHECK(pNode->score.source==texts.source);
}

/**
 * Two songs are in the scores of YARG: the last one has all its files, YARG has not saved the replay of the other one.
 */
TEST(windowsongs, "report of the songs in the tab Song")
{
	const QTemporaryDir dir;
	const QString song = QString(TEST_SONGS_DIR)+"/chart";
	const QString replayPath = song+"/prodrums-expertplus-1.replay";
	YargReplay replay;
	CHECK(YargReplay::read(replayPath, replay));
	const YargReplay::Player& player = replay.players[0];
	YargListener::defaultDirectory = dir.path();
	ToolBench bench;
	SongWidget* pWidget = bench.pWindow->findChild<SongWidget*>();
	QLabel* pSong = pWidget->findChild<QLabel*>("labelSongName");
	QLabel* pDetails = pWidget->findChild<QLabel*>("labelSongDetails");
	const auto waitReport = [&](const QString& text)
	{
		for (int i=0; i<100 && !toPlain(pSong).contains(text); ++i)
		{
			bench.wait(20);
		}
		CHECK_EQUAL(toPlain(pSong).toStdString(), text.toStdString());
		bench.wait(20);
	};

	// The files of YARG are not read before the tab is used
	bench.wait(50);
	CHECK(!pWidget->getReport().isValid());
	CHECK(bench.refuse("get_song_report").contains("no such song"));
	CHECK(bench.refuse("get_song_report", QJsonObject{{"play", -1}}).contains("0 or more"));
	bench.use("show_view", QJsonObject{{"tab", "song"}});
	waitReport("No song yet");
	CHECK(pDetails->text().startsWith("Play a song in YARG"));
	CHECK(pWidget->findChild<QTreeWidget*>("treeSongPads")->isHidden());

	Scores scores(dir.filePath("nightly"), true);
	const QDateTime now = QDateTime::currentDateTime();
	scores.addSong(now.addSecs(-900), "Lost", song, "", "21, 5, 500, 6, 98, 2, 0, 0, 0.98");
	scores.addSong(now.addSecs(-60), "Mine", song, replayPath, QString("21, 5, %1, 3, %2, %3, 0, 0, 0.99").arg(player.score).arg(player.rightCount).arg(player.noteCount-player.rightCount));
	QFile settings(dir.filePath("nightly/settings.json"));
	CHECK(settings.open(QIODevice::WriteOnly));
	settings.write(QJsonDocument(QJsonObject{{"SongFolders", QJsonArray{TEST_SONGS_DIR}}}).toJson());
	settings.close();

	const QJsonObject report = bench.use("get_song_report");
	CHECK(report["detailed"].toBool());
	CHECK_EQUAL(report["right_notes"].toInt(), player.rightCount);
	CHECK_EQUAL(report["longest_streak"].toInt(), player.longestStreak);
	CHECK_EQUAL(report["attempts"].toArray().size(), 2);
	CHECK_EQUAL(report["previous_best_percent"].toDouble(), 98.);
	CHECK(!report["hardest_bars"].toArray().isEmpty());
	const QJsonObject lost = bench.use("get_song_report", QJsonObject{{"play", 1}});
	CHECK_EQUAL(lost["song"].toString().toStdString(), std::string("Lost - Band"));
	CHECK(lost["why_not_detailed"].toString().contains("not saved a replay"));

	// At the end of the song the tab changes alone. It comes in front of the other ones, if the user wants it
	YargListener* pListener = bench.pWindow->findChild<YargListener*>();
	QDockWidget* pSongDock = bench.pWindow->findChild<QDockWidget*>("dockWidgetSong");
	QDockWidget* pOtherDock = bench.pWindow->findChild<QDockWidget*>("dockWidgetExercises");
	CHECK(bench.getValue("yarg.show_song_tab").toBool());
	bench.use("change_settings", QJsonObject{{"changes", QJsonObject{{"yarg.show_song_tab", false}}}, {"reason", "Test"}});
	pOtherDock->show();
	pOtherDock->raise();
	bench.wait(50);
	CHECK(pSongDock->visibleRegion().isEmpty() && !pOtherDock->visibleRegion().isEmpty());
	pListener->requestReport(0, [pListener](const SongReport& report) {emit pListener->signalReport(report, -1);});
	waitReport("Mine - Band");
	bench.wait(50);
	CHECK(pSongDock->visibleRegion().isEmpty());

	// As in YARG, the stars are gold only for the gold stars
	QLabel* pStars = pWidget->findChild<QLabel*>("labelSongStars");
	const QString threeStars(3, QChar(0x2605));
	CHECK(pStars && pStars->text().startsWith(threeStars) && !pStars->text().contains(threeStars+QChar(0x2605)) && !pStars->text().contains("#ffb300"));
	const SongReport playedReport = pWidget->getReport();
	SongReport goldReport = playedReport;
	goldReport.result.stars = 6;
	pWidget->setReport(goldReport, -1);
	CHECK(pStars->text().contains(QString("#ffb300\">")+QString(5, QChar(0x2605))) && pStars->toolTip()=="Gold stars");
	goldReport.result.stars = 5;
	pWidget->setReport(goldReport, -1);
	CHECK(pStars->text().startsWith(QString(5, QChar(0x2605))) && pStars->toolTip().isEmpty());
	pWidget->setReport(playedReport, -1);

	bench.use("change_settings", QJsonObject{{"changes", QJsonObject{{"yarg.show_song_tab", true}}}, {"reason", "Test"}});
	emit pListener->signalReport(pWidget->getReport(), 1); // An older song which is asked does not move the tabs
	bench.wait(50);
	CHECK(pSongDock->visibleRegion().isEmpty());
	pListener->requestReport(0, [pListener](const SongReport& report) {emit pListener->signalReport(report, -1);});
	waitReport("Mine - Band");
	bench.wait(50);
	CHECK(!pSongDock->visibleRegion().isEmpty() && pOtherDock->visibleRegion().isEmpty());
	const auto getText = [&](const char* szName) {return pWidget->findChild<QLabel*>(szName)->text();};
	CHECK_EQUAL(getText("labelSongNotes").toStdString(), QString("%1 / %2").arg(player.rightCount).arg(player.noteCount).toStdString());
	CHECK_EQUAL(getText("labelSongExtraHits").toInt(), player.extraHitCount);
	CHECK_EQUAL(getText("labelSongStreak").toInt(), player.longestStreak);
	CHECK(getText("labelSongRegularity").contains("ms"));
	CHECK(getText("labelSongRecord").contains("New record"));
	CHECK(getText("labelSongMode").startsWith("Pro Drums Expert+"));
	CHECK_EQUAL(getText("labelSongInfo").toStdString(), std::string("Charter: me"));
	{
		const SongReport report = pWidget->getReport();
		SongReport other = report;
		other.info.album = "Blue Room";
		other.info.year = "1997";
		pWidget->setReport(other, -1);
		CHECK_EQUAL(getText("labelSongInfo").toStdString(), std::string("Blue Room\n1997, charter: me"));
		other.info.drumCharter = "The Drummer";
		pWidget->setReport(other, -1);
		CHECK_EQUAL(getText("labelSongInfo").toStdString(), std::string("Blue Room\n1997, charter: The Drummer"));
		CHECK(other.toJson()["charter"]=="The Drummer");
		pWidget->setReport(report, -1);
		bench.wait(20); // The new buttons are shown
	}
	CHECK(pWidget->findChild<QLabel*>("labelSongCover")->isHidden());

	// Exercises with the hardest bars, only once
	const QJsonObject hardest = report["hardest_bars"].toArray()[0].toObject();
	const auto getButtons = [&]()
	{
		QList<QPushButton*> buttons;
		for (QPushButton* pButton : pWidget->findChildren<QPushButton*>("buttonSongPractice"))
		{
			if (pButton->isVisibleTo(pWidget))
			{
				buttons << pButton;
			}
		}
		return buttons;
	};
	CHECK_EQUAL(int(getButtons().size()), int(report["hardest_bars"].toArray().size()));
	const size_t exerciseCount = bench.rExercises.getList().getExercises().size();
	const auto getCount = [&]() {return int(bench.rExercises.getList().getExercises().size()-exerciseCount);};

	// Only the score of these bars: nothing is added, until the user asks for it. Then it is in the folder of the song
	const auto waitScore = [&]()
	{
		for (int i=0; i<200 && bench.rExercises.getPlayer().getScore().isEmpty(); ++i)
		{
			bench.wait(25);
		}
		return !bench.rExercises.getPlayer().getScore().isEmpty();
	};
	const QList<QPushButton*> barButtons = pWidget->findChildren<QPushButton*>("buttonSongBars");
	CHECK(barButtons.size()>=getButtons().size());
	for (QPushButton* pButton : barButtons)
	{
		if (pButton->isVisibleTo(pWidget))
		{
			pButton->click();
			break;
		}
	}
	CHECK(waitScore());
	CHECK_EQUAL(getCount(), 0);
	CHECK(bench.rExercises.isTemporary());
	CHECK(bench.rExercises.getPlayer().getScore().source.contains("%% song-times:")); // With the music of the song
	const int temporaryId = bench.rExercises.getCurrentNode()->id;
	const QJsonObject onlyShown = bench.use("practice_song", QJsonObject{{"only_show", true}});
	CHECK(!onlyShown.contains("exercises"));
	CHECK_EQUAL(bench.rExercises.getCurrentNode()->id, temporaryId); // The same one
	CHECK_EQUAL(getCount(), 0);
	CHECK(bench.refuse("practice_song", QJsonObject{{"only_show", true}, {"full_score", true}}).contains("only_show"));
	CHECK(bench.refuse("practice_song", QJsonObject{{"only_show", true}, {"first_bar", 5000}}).contains("bars"));
	CHECK(bench.rExercises.addTemporary().isEmpty());
	CHECK_EQUAL(getCount(), 1);
	CHECK(!bench.rExercises.isTemporary());
	CHECK_EQUAL(bench.rExercises.getCurrentNode()->pParent->pParent->name.toStdString(), std::string("Mine - Band"));
	CHECK(bench.rExercises.undo().isEmpty());
	CHECK_EQUAL(getCount(), 0);

	getButtons()[0]->click();
	const int practiceCount = getCount();
	CHECK(practiceCount==2 || practiceCount==3);
	const ExerciseList::Node* pNode = bench.rExercises.getCurrentNode();
	CHECK(pNode->name.startsWith("1. "));
	CHECK_EQUAL(pNode->repeatCount, 4);
	CHECK(pNode->pParent->name.contains(QString::number(hardest["from_bar"].toInt())));
	CHECK_EQUAL(pNode->pParent->pParent->name.toStdString(), std::string("Mine - Band"));
	CHECK_EQUAL(pNode->pParent->pParent->pParent->name.toStdString(), std::string("My Songs"));
	const int practiceId = pNode->id;
	bench.wait(300);
	const QJsonObject practice = bench.use("practice_song");
	CHECK_EQUAL(getCount(), practiceCount);
	CHECK_EQUAL(int(practice["exercises"].toArray().size()), practiceCount);
	CHECK_EQUAL(practice["exercises"].toArray()[0].toObject()["id"].toInt(), practiceId);
	bench.use("practice_song", QJsonObject{{"first_bar", 2}});
	CHECK(getCount()>practiceCount);
	CHECK(bench.rExercises.undo().isEmpty()); // All of them at once, with their folder
	CHECK_EQUAL(getCount(), practiceCount);
	CHECK(bench.refuse("practice_song", QJsonObject{{"first_bar", 5000}}).contains("bars"));
	CHECK(bench.refuse("practice_song", QJsonObject{{"last_bar", 3}}).contains("first_bar"));
	CHECK(bench.refuse("practice_song", QJsonObject{{"play", 1}}).contains("not saved a replay"));

	// The whole song, in the folder of the song
	QPushButton* pButtonScore = pWidget->findChild<QPushButton*>("buttonSongScore");
	CHECK(pButtonScore->isVisibleTo(pWidget));
	pButtonScore->click();
	CHECK_EQUAL(getCount(), practiceCount+1);
	pNode = bench.rExercises.getCurrentNode();
	CHECK(pNode->name.startsWith("Full score (Pro Drums Expert+"));
	CHECK_EQUAL(pNode->repeatCount, 1);
	CHECK_EQUAL(pNode->pParent->name.toStdString(), std::string("Mine - Band"));
	const int scoreId = pNode->id;
	bench.wait(300);
	CHECK_EQUAL(bench.use("practice_song", QJsonObject{{"full_score", true}})["exercises"].toArray()[0].toObject()["id"].toInt(), scoreId);
	CHECK_EQUAL(getCount(), practiceCount+1);
	CHECK(bench.refuse("practice_song", QJsonObject{{"full_score", true}, {"first_bar", 2}}).contains("whole song"));

	// Written again from the list: an old score gets its accents and its music
	{
		ExerciseList::Node* pOld = bench.rExercises.getList().find(scoreId);
		const QString now = pOld->score.source;
		Score texts;
		texts.source = QString(now).replace("%% instructions: ", "%% instructions: Old. ").replace("%% song-tempo: ", "%% song-tempo: 9");
		texts.readTexts();
		pOld->score = texts;
		const QString key = pOld->getKey();
		const ExercisesWidget* pExercises = bench.rExercises.getWidget();
		CHECK(pExercises->isFullScore(scoreId) && !pExercises->isFullScore(practiceId));
		emit bench.rExercises.getWidget()->signalUpdateScore(scoreId);
		pOld = bench.rExercises.getList().find(scoreId);
		CHECK(now.contains("%% song-tempo: ") && !pOld->score.source.contains("%% song-tempo: 9") && pOld->score.source.contains("Old. "));
		CHECK_EQUAL(pOld->getKey().toStdString(), key.toStdString()); // Its statistics stay
		CHECK(pOld->name.startsWith("Full score (Pro Drums Expert+"));
		bench.wait(300);
		bench.use("edit_exercise_pack", QJsonObject{{"action", "update_score"}, {"id", scoreId}});
		CHECK(bench.refuse("edit_exercise_pack", QJsonObject{{"action", "update_score"}, {"id", practiceId}}).contains("full score"));
		bench.wait(300);
		CHECK_EQUAL(getCount(), practiceCount+1);
	}

	// All the full scores of a folder
	{
		const auto update = [&bench](int folder)
		{
			QJsonObject arguments{{"action", "update_scores"}};
			if (folder!=ExerciseList::SCORES) {arguments["folder"] = folder;} // The default one
			bench.use("edit_exercise_pack", arguments);
			for (int i=0; i<500 && !bench.rExercises.getState().contains("full_scores_written_again"); ++i) {bench.wait(10);} // The songs are read before the first time
			return bench.rExercises.getState()["full_scores_written_again"].toObject();
		};
		const QLabel* pLabel = bench.pWindow->findChild<QLabel*>("labelDrawing");
		ExerciseList::Node* pFull = bench.rExercises.getList().find(scoreId);
		const int songFolder = pFull->pParent->id;
		CHECK(bench.rExercises.hasFullScores(songFolder) && !bench.rExercises.hasFullScores(ExerciseList::ROOT) && !bench.rExercises.hasFullScores(scoreId));
		CHECK(bench.refuse("edit_exercise_pack", QJsonObject{{"action", "update_scores"}, {"folder", ExerciseList::ROOT}}).contains("no full score"));
		QJsonObject result = update(songFolder);
		CHECK_EQUAL(result["already_up_to_date"].toInt(), 1);
		CHECK_EQUAL(result["written_again"].toInt(), 0);
		CHECK_EQUAL(pLabel->text().toStdString(), std::string("Full scores written again: 0. Already up to date: 1."));

		const QString now = pFull->score.source;
		const auto makeOld = [&]()
		{
			pFull = bench.rExercises.getList().find(scoreId);
			Score texts;
			texts.source = QString(now).replace("%% song-tempo: ", "%% song-tempo: 9");
			texts.readTexts();
			pFull->score = texts;
			return texts.source;
		};
		const QString old = makeOld();
		CHECK(old!=now);
		result = update(ExerciseList::SCORES);
		CHECK_EQUAL(result["written_again"].toInt(), 1);
		pFull = bench.rExercises.getList().find(scoreId);
		CHECK(pFull->score.source==now);
		for (int i=0; i<400 && bench.rExercises.getState().contains("scores_being_drawn"); ++i) {bench.wait(10);}
		CHECK(pLabel->text().startsWith("Full scores written again: 1."));

		// A result on the notes of a score is never lost
		makeOld();
		ExerciseTake& rTake = pFull->take;
		rTake.score = pFull->score;
		rTake.tempo = 70;
		rTake.expected.push_back(ScoreMatcher::Expected{1000, Pad::SNARE, Score::HiHat(0), false, Score::Force(0), 0});
		CHECK(!rTake.isEmpty());
		result = update(ExerciseList::SCORES);
		CHECK_EQUAL(int(result["not_changed_result_shown"].toArray().size()), 1);
		CHECK(pFull->score.source==old && pLabel->text().contains("Reset the Result") && pLabel->text().contains("Mine"));
		pFull->take = ExerciseTake();
		CHECK_EQUAL(update(ExerciseList::SCORES)["written_again"].toInt(), 1);
		CHECK(bench.rExercises.getList().find(scoreId)->score.source==now);

		// From the menu of the folder My Songs, and it waits while the user plays
		makeOld();
		ExerciseTree* pTree = bench.pWindow->findChild<ExerciseTree*>("treeScores");
		const int mySongs = pFull->pParent->pParent->id;
		QStringList actions;
		for (int id : {scoreId, mySongs})
		{
			QTimer::singleShot(50, pTree, [&actions]()
			{
				QMenu* pMenu = qobject_cast<QMenu*>(QApplication::activePopupWidget());
				CHECK(pMenu);
				for (QAction* pAction : pMenu ? pMenu->actions() : QList<QAction*>())
				{
					actions << (pAction->objectName().startsWith("actionUpdateScore") ? pAction->objectName()+(pAction->isEnabled() ? "" : " disabled") : QString());
				}
				if (pMenu) {pMenu->close();}
			});
			pTree->scrollToItem(pTree->findItem(id));
			pTree->setCurrentItem(pTree->findItem(id));
			emit pTree->customContextMenuRequested(pTree->visualItemRect(pTree->findItem(id)).center());
		}
		actions.removeAll(QString());
		CHECK_EQUAL(actions.join(',').toStdString(), std::string("actionUpdateScore,actionUpdateScores"));
		bench.use("open_exercise", QJsonObject{{"id", practiceId}});
		bench.use("play_exercise");
		CHECK(bench.rExercises.getPlayer().isPlaying());
		emit bench.rExercises.getWidget()->signalUpdateScores(mySongs);
		bench.wait(100);
		CHECK(pLabel->text().contains("finished to play") && bench.rExercises.getState().contains("full_scores_being_written_again"));
		CHECK(bench.rExercises.getList().find(scoreId)->score.source==old);
		bench.use("stop_exercise");
		bench.wait(200);
		CHECK(bench.rExercises.getList().find(scoreId)->score.source==now);
		CHECK_EQUAL(bench.rExercises.getCurrent(), practiceId); // The user keeps his exercise

		// Cancelled before the first one: nothing changes
		makeOld();
		const int current = bench.rExercises.getCurrent();
		CHECK(bench.rExercises.updateScores(ExerciseList::SCORES).isEmpty());
		CHECK(!bench.rExercises.updateScores(ExerciseList::SCORES).isEmpty() || !bench.rExercises.getState().contains("full_scores_being_written_again"));
		bench.rExercises.cancelDrawing();
		bench.wait(50);
		CHECK(!bench.rExercises.getState().contains("full_scores_being_written_again"));
		CHECK_EQUAL(bench.rExercises.getCurrent(), current);
		bench.rExercises.getList().find(scoreId)->score.source = now;
		bench.wait(300);
	}

	// Written before the music of the songs: the same bars are not there twice. They learn where they are in the song, also when they were played
	{
		ExerciseList::Node* pOld = bench.rExercises.getList().find(practiceId);
		const QString linked = pOld->score.source;
		const QString key = pOld->getKey();
		CHECK(linked.contains("%% song-times:"));
		pOld->score.source = Score::Song::remove(linked);
		CHECK(!pOld->score.source.contains("song-times") && !pOld->score.source.contains("%% song:"));
		CHECK_EQUAL(pOld->getKey().toStdString(), key.toStdString()); // Its statistics stay
		CHECK_EQUAL(bench.use("practice_song")["exercises"].toArray()[0].toObject()["id"].toInt(), practiceId);
		CHECK_EQUAL(getCount(), practiceCount+1);
		CHECK(bench.rExercises.getList().find(practiceId)->score.source==linked);

		for (int i=0; i<200 && bench.rExercises.getPlayer().getScore().isEmpty(); ++i)
		{
			bench.wait(25); // It is drawn again
		}
		CHECK(!bench.rExercises.getPlayer().getScore().isEmpty());
		pOld = bench.rExercises.getList().find(practiceId);
		pOld->score.source = Score::Song::remove(linked);
		pOld->take.score = bench.rExercises.getPlayer().getScore();
		pOld->take.score.source = pOld->score.source;
		pOld->take.tempo = 70;
		pOld->take.expected.push_back(ScoreMatcher::Expected{1000, Pad::SNARE, Score::HiHat(0), false, Score::Force(0), 0});
		CHECK(!pOld->take.isEmpty());
		CHECK_EQUAL(bench.use("practice_song")["exercises"].toArray()[0].toObject()["id"].toInt(), practiceId);
		CHECK_EQUAL(getCount(), practiceCount+1);
		pOld = bench.rExercises.getList().find(practiceId);
		CHECK(pOld->score.source==linked && !pOld->take.isEmpty());
		CHECK(!pOld->take.score.source.contains("song-times")); // The result keeps the times it was played with
		CHECK(bench.rExercises.getPlayer().getScore().source==linked); // The next attempt has the music
		pOld->take = ExerciseTake();
		bench.use("practice_song", QJsonObject{{"full_score", true}});
	}

	// Written by another version, with other words under the title: the score is not there twice, and it gets the new words
	ExerciseList::Node* pOldScore = bench.rExercises.getList().find(scoreId);
	const QString newSource = pOldScore->score.source;
	CHECK(newSource.contains("%% instructions: Charter: me. Pro Drums Expert+"));
	pOldScore->score.source.replace("%% instructions: ", "%% instructions: 1997. ");
	CHECK(pOldScore->score.source!=newSource);
	CHECK_EQUAL(bench.use("practice_song", QJsonObject{{"full_score", true}})["exercises"].toArray()[0].toObject()["id"].toInt(), scoreId);
	CHECK_EQUAL(getCount(), practiceCount+1);
	CHECK(bench.rExercises.getList().find(scoreId)->score.source==newSource);

	// Written before the last rests of the songs: they are added, and the statistics stay. With a result on its notes, it does not change: the new one is added once
	{
		const auto getFullScore = [&bench]() {return bench.use("practice_song", QJsonObject{{"full_score", true}})["exercises"].toArray()[0].toObject()["id"].toInt();};
		const QString key = pOldScore->getKey();
		const QString oldSource = Score::Song::remove(SongPassage::removeLastRests(newSource));
		CHECK(oldSource!=Score::Song::remove(newSource));
		pOldScore->score.source = oldSource;
		CHECK_EQUAL(pOldScore->getKey().toStdString(), key.toStdString());
		CHECK_EQUAL(getFullScore(), scoreId);
		CHECK_EQUAL(getCount(), practiceCount+1);
		pOldScore = bench.rExercises.getList().find(scoreId);
		CHECK(pOldScore->score.source==newSource);

		pOldScore->score.source = oldSource;
		pOldScore->take.score.source = oldSource;
		pOldScore->take.expected.push_back(ScoreMatcher::Expected{1000, Pad::SNARE, Score::HiHat(0), false, Score::Force(0), 0});
		CHECK(!pOldScore->take.isEmpty());
		const int otherId = getFullScore();
		CHECK(otherId!=scoreId && getFullScore()==otherId);
		CHECK_EQUAL(getCount(), practiceCount+2);
		CHECK(bench.rExercises.getList().find(otherId)->score.source==newSource);
		pOldScore = bench.rExercises.getList().find(scoreId);
		CHECK(pOldScore->score.source==oldSource);
		pOldScore->take = ExerciseTake();
		pOldScore->score.source = newSource;
		CHECK(bench.rExercises.remove({otherId}).isEmpty());
		CHECK_EQUAL(getCount(), practiceCount+1);
	}
	bench.use("show_view", QJsonObject{{"tab", "song"}});
	CHECK(pDetails->isHidden());
	const QTreeWidget* pPads = pWidget->findChild<QTreeWidget*>("treeSongPads");
	CHECK_EQUAL(pPads->topLevelItemCount(), report["pads"].toArray().size());
	CHECK(pPads->isVisible() && pPads->verticalScrollBar()->maximum()==0);
	const SongCurveView* pCurve = pWidget->findChild<SongCurveView*>("songCurve");
	QStringList texts;
	for (int x=0; x<pCurve->width(); ++x)
	{
		texts << pCurve->getText(QPoint(x, 20));
	}
	CHECK(texts.join("|").contains("missed note, "));
	CHECK(texts.join("|").contains("extra hit, "));
	CHECK(pCurve->getText(QPoint(-50, 20)).isEmpty());

	// The average of the whole song is written on the curve
	const int average = qRound(pWidget->getReport().timing.average);
	CHECK(pWidget->getReport().timing.count>0);
	CHECK_EQUAL(pCurve->getAverageText().toStdString(), (average==0 ? QString("Average: on time") : QString("Average: %1 ms %2").arg(std::abs(average)).arg(average<0 ? "early" : "late")).toStdString());
	CHECK(texts.join("|").contains(pCurve->getAverageText()+" for the whole song"));
	SongCurveView emptyCurve;
	CHECK(emptyCurve.getAverageText().isEmpty());

	// The previous songs
	QToolButton* pPrevious = pWidget->findChild<QToolButton*>("toolButtonPreviousSong");
	QToolButton* pNext = pWidget->findChild<QToolButton*>("toolButtonNextSong");
	CHECK(pPrevious->isEnabled() && !pNext->isEnabled());
	pPrevious->click();
	waitReport("Lost - Band");
	CHECK(pCurve->isHidden() && pPads->isHidden());
	CHECK(pDetails->text().contains("not saved a replay"));
	CHECK_EQUAL(getText("labelSongStreak").toStdString(), std::string("?"));
	pPrevious->click();
	for (int i=0; i<100 && pPrevious->isEnabled(); ++i)
	{
		bench.wait(20);
	}
	CHECK(!pPrevious->isEnabled());
	CHECK_EQUAL(toPlain(pSong).toStdString(), std::string("Lost - Band"));
	pNext->click();
	waitReport("Mine - Band");
	CHECK(pCurve->isVisible());
	bench.use("take_screenshot", QJsonObject{{"part", "song"}});
}

TEST(windowsongs, "two attempts of a song are compared in the tab Song")
{
	const QTemporaryDir dir;
	const QString song = QString(TEST_SONGS_DIR)+"/chart";
	const QString replayPath = song+"/prodrums-expertplus-1.replay";
	YargReplay replay;
	CHECK(YargReplay::read(replayPath, replay));
	const YargReplay::Player& player = replay.players[0];
	YargListener::defaultDirectory = dir.path();

	// Three attempts of the same song, the oldest one has no replay
	Scores scores(dir.filePath("nightly"), true);
	const QDateTime now = QDateTime::currentDateTime();
	const QString row = QString("21, 5, %1, 3, %2, %3, 0, 0, 0.99").arg(player.score).arg(player.rightCount).arg(player.noteCount-player.rightCount);
	scores.addSong(now.addSecs(-7200), "Lost", song, "", "21, 5, 500, 6, 98, 2, 0, 0, 0.98");
	scores.addSong(now.addSecs(-3600), "Mine", song, replayPath, row);
	scores.addSong(now.addSecs(-60), "Mine", song, replayPath, row);
	QFile settings(dir.filePath("nightly/settings.json"));
	CHECK(settings.open(QIODevice::WriteOnly));
	settings.write(QJsonDocument(QJsonObject{{"SongFolders", QJsonArray{TEST_SONGS_DIR}}}).toJson());
	settings.close();

	ToolBench bench;
	SongWidget* pWidget = bench.pWindow->findChild<SongWidget*>();
	QComboBox* pCombo = pWidget->findChild<QComboBox*>("comboBoxSongCompare");
	QWidget* pFrame = pWidget->findChild<QWidget*>("songComparison");
	QLabel* pLabel = pWidget->findChild<QLabel*>("labelSongComparison");
	SongAttemptsView* pAttempts = pWidget->findChild<SongAttemptsView*>();
	QTreeWidget* pPads = pWidget->findChild<QTreeWidget*>("treeSongPads");
	CHECK(pCombo && pFrame && pLabel && pAttempts && pPads);
	const auto waitText = [&](const QString& text)
	{
		for (int i=0; i<250 && !pLabel->text().contains(text); ++i)
		{
			bench.wait(20);
		}
		CHECK(pLabel->text().contains(text));
		bench.wait(20);
	};
	const auto choose = [&](int index)
	{
		pCombo->setCurrentIndex(index);
		emit pCombo->activated(index);
	};
	bench.use("show_view", QJsonObject{{"tab", "song"}});
	for (int i=0; i<250 && !pWidget->getReport().bDetailed; ++i)
	{
		bench.wait(20);
	}
	CHECK(pWidget->getReport().bDetailed);
	const SongReport played = pWidget->getReport();
	const std::vector<SongResult::Attempt> attempts = played.result.attempts;
	CHECK_EQUAL(int(attempts.size()), 3);
	CHECK_EQUAL(attempts[2].key.toStdString(), played.result.getKey().toStdString());

	// The hard spots are read by themselves: the two attempts with a replay are the same one
	QWidget* pHardSpots = pWidget->findChild<QWidget*>("songHardSpots");
	QLabel* pLabelHardSpots = pWidget->findChild<QLabel*>("labelSongHardSpots");
	CHECK(pHardSpots && pLabelHardSpots);
	const auto getSpotLabels = [&]()
	{
		QStringList texts;
		for (QLabel* pSpot : pWidget->findChildren<QLabel*>("labelSongHardSpot"))
		{
			if (pSpot->isVisibleTo(pWidget))
			{
				texts << pSpot->text();
			}
		}
		return texts;
	};
	for (int i=0; i<250 && pLabelHardSpots->text().startsWith("Reading"); ++i)
	{
		bench.wait(20);
	}
	bench.wait(50);
	CHECK(pHardSpots->isVisibleTo(pWidget));
	const SongHardSpots hardSpots = pWidget->getHardSpots();
	CHECK_EQUAL(hardSpots.attemptCount, 2);
	CHECK(!played.errors.empty() && !hardSpots.spots.empty());
	CHECK_EQUAL(pLabelHardSpots->text().toStdString(), std::string("The bars with an error in most of your 2 attempts:"));
	CHECK_EQUAL(int(getSpotLabels().size()), int(hardSpots.spots.size()));
	CHECK(getSpotLabels().value(0).endsWith(": errors in each of your 2 attempts"));

	// All the bars of the song in one line
	{
		SongBarStrip* pStrip = pWidget->findChild<SongBarStrip*>("songBarStrip");
		CHECK(pStrip && pStrip->isVisibleTo(pWidget));
		CHECK(!hardSpots.barCounts.empty() && int(hardSpots.barCounts.size())==played.barCount);
		const int bar = hardSpots.spots[0].firstBar;
		CHECK_EQUAL(hardSpots.getLevel(bar), 4);
		const double cellWidth = std::min(14., double(pStrip->width())/hardSpots.barCounts.size());
		CHECK_EQUAL(pStrip->getBarAt(QPoint(int((bar-0.5)*cellWidth), pStrip->fontMetrics().height()+8)), bar);
		CHECK_EQUAL(pStrip->getBarAt(QPoint(int((bar-0.5)*cellWidth), 0)), 0); // Above the bars
		CHECK(!pStrip->grab().toImage().isNull());

		// A long song in a narrow tab, two bars for each pixel: a bar missed in each attempt is seen beside a bar without error,
		// and the hard spot of the first bars has its number
		SongHardSpots longSong;
		longSong.attemptCount = 3;
		longSong.barCounts.assign(400, 0);
		longSong.barCounts[0] = longSong.barCounts[1] = longSong.barCounts[119] = 3;
		SongHardSpots::Spot first;
		first.firstBar = 1;
		first.lastBar = 2;
		first.attemptCount = 3;
		longSong.spots.push_back(first);
		SongBarStrip strip;
		strip.resize(200, strip.sizeHint().height());
		strip.setHardSpots(longSong);
		const QImage image = strip.grab().toImage();
		const bool bDark = strip.palette().color(QPalette::Window).lightness()<128;
		const int cellTop = strip.fontMetrics().height()+3;
		CHECK(image.pixelColor(60, cellTop+2).rgb()==ChartView::getLevelColor(4, bDark).rgb()); // The bars 120 and 121
		CHECK(image.pixelColor(62, cellTop+2).rgb()==ChartView::getLevelColor(0, bDark).rgb());
		bool bNumber = false;
		for (int x=0; x<12; ++x)
		{
			for (int y=0; y<cellTop-4; ++y)
			{
				bNumber = bNumber || image.pixelColor(x, y).rgb()!=image.pixelColor(199, 0).rgb();
			}
		}
		CHECK(bNumber);
	}
	{
		QList<QPushButton*> spotButtons;
		for (QPushButton* pButton : pWidget->findChildren<QPushButton*>("buttonSongPracticeHardSpot"))
		{
			if (pButton->isVisibleTo(pWidget))
			{
				spotButtons << pButton;
			}
		}
		CHECK_EQUAL(int(spotButtons.size()), int(hardSpots.spots.size()));
		const size_t count = bench.rExercises.getList().getExercises().size();
		CHECK(!spotButtons.isEmpty());
		spotButtons.value(0)->click();
		CHECK(bench.rExercises.getList().getExercises().size()>count);
		CHECK(bench.rExercises.getCurrentNode()->pParent->name.contains(QString::number(hardSpots.spots[0].firstBar)));
		bench.wait(300);
		bench.use("show_view", QJsonObject{{"tab", "song"}});
	}

	// An answer for another song is not used
	pWidget->setHardSpots({}, "another key");
	CHECK_EQUAL(pWidget->getHardSpots().attemptCount, 2);

	// Nothing is compared before the user asks for it. The last attempt is not in the list: it is the report
	CHECK(pCombo->isVisibleTo(pWidget) && !pFrame->isVisibleTo(pWidget));
	CHECK_EQUAL(pCombo->count(), 3);
	CHECK_EQUAL(pCombo->itemText(0).toStdString(), std::string("Nothing"));
	const auto getPercent = [](double percent) {return QLocale().toString(percent, 'f', 1)+" %";}; // With the decimal point of the user
	CHECK(pCombo->itemText(1).endsWith(getPercent(99)) && pCombo->itemText(2).endsWith(getPercent(98)));
	CHECK_EQUAL(pCombo->itemData(1).toString().toStdString(), attempts[1].key.toStdString());
	CHECK(!pPads->topLevelItem(0)->text(1).contains("("));

	// The same replay in the two attempts: nothing has changed
	choose(1);
	CHECK(pFrame->isVisibleTo(pWidget));
	CHECK_EQUAL(pLabel->text().toStdString(), std::string("Reading the other attempt..."));
	waitText("now");
	CHECK_EQUAL(pLabel->text().toStdString(), QString("%1, now %1: the same count of right notes.").arg(getPercent(99)).toStdString());
	CHECK(pWidget->getComparison().isValid());
	CHECK_EQUAL(int(pWidget->findChildren<QLabel*>("labelSongChange").size()), 0);
	CHECK(!pPads->topLevelItem(0)->text(1).contains("("));
	CHECK(pPads->topLevelItem(0)->toolTip(1).startsWith("In the other attempt:"));

	// An attempt without a replay
	choose(2);
	waitText("can not be compared");
	CHECK(pLabel->text().contains("replay"));
	CHECK(!pWidget->getComparison().isValid());
	choose(0);
	CHECK(!pFrame->isVisibleTo(pWidget));

	// A click on the bar of an attempt compares it, another click stops. Not the last one
	const QPoint first(pAttempts->width()/2-pAttempts->width()/5, pAttempts->height()/2);
	CHECK_EQUAL(pAttempts->getAttempt(QPoint(pAttempts->width()/2, pAttempts->height()/2)), 1);
	CHECK_EQUAL(pAttempts->getAttempt(first), 0);
	CHECK_EQUAL(pAttempts->getAttempt(QPoint(2, 2)), -1);
	const QPoint middle(pAttempts->width()/2, pAttempts->height()/2);
	const QPoint last(middle.x()+pAttempts->width()/5, middle.y());
	const auto click = [&](const QPoint& position)
	{
		QMouseEvent event(QEvent::MouseButtonRelease, position, pAttempts->mapToGlobal(position), Qt::LeftButton, Qt::NoButton, Qt::NoModifier);
		QApplication::sendEvent(pAttempts, &event);
	};
	CHECK_EQUAL(pAttempts->getAttempt(last), 2);
	CHECK(pAttempts->getToolTip(middle).endsWith("Click to compare it with the last one"));
	CHECK(pAttempts->getToolTip(last).endsWith(getPercent(99)));
	CHECK(pAttempts->getToolTip(QPoint(2, 2)).isEmpty());
	click(middle);
	CHECK_EQUAL(pCombo->currentIndex(), 1);
	waitText("now");
	CHECK(pAttempts->getToolTip(middle).endsWith("Click to stop the comparison"));
	click(middle);
	CHECK_EQUAL(pCombo->currentIndex(), 0);
	CHECK(!pFrame->isVisibleTo(pWidget));
	click(last);
	CHECK_EQUAL(pCombo->currentIndex(), 0);
	pWidget->compare("not an attempt");
	CHECK(!pFrame->isVisibleTo(pWidget));

	// An older attempt with other errors: the bars which are better, the ones which are worse with a button to work on them
	SongReport before = played;
	before.result.rightCount -= 2;
	before.result.percent = 100.*before.result.rightCount/before.result.noteCount;
	before.pads[0].rightCount -= 2;
	before.errors.clear();
	for (int i=0; i<4; ++i)
	{
		SongReport::Error error;
		error.bar = 200;
		error.time = played.length;
		before.errors.push_back(error);
	}
	pWidget->compare(attempts[1].key);
	pWidget->setComparison(before, "another key"); // Not the one which is expected
	CHECK(!pWidget->getComparison().isValid());
	pWidget->setComparison(before, attempts[1].key);
	CHECK(pLabel->text().contains("2 more right notes."));
	bench.wait(50);
	const SongComparison comparison = pWidget->getComparison();
	CHECK_EQUAL(int(comparison.better.size()), 1);
	CHECK(!comparison.worse.empty());
	QStringList changes;
	for (QLabel* pChange : pWidget->findChildren<QLabel*>("labelSongChange"))
	{
		if (pChange->isVisibleTo(pWidget))
		{
			changes << pChange->text();
		}
	}
	CHECK_EQUAL(int(changes.size()), int(1+comparison.worse.size()));
	CHECK(changes.value(0).startsWith("Bar 200") && changes.value(0).endsWith(": 4 errors, now no error"));
	CHECK(changes.value(1).contains("no error, now "));
	CHECK(pPads->topLevelItem(0)->text(1).endsWith("(+2)"));
	QList<QPushButton*> buttons;
	for (QPushButton* pButton : pWidget->findChildren<QPushButton*>("buttonSongPracticeChange"))
	{
		if (pButton->isVisibleTo(pWidget))
		{
			buttons << pButton;
		}
	}
	CHECK_EQUAL(int(buttons.size()), int(comparison.worse.size()));
	const size_t exerciseCount = bench.rExercises.getList().getExercises().size();
	CHECK(!buttons.isEmpty());
	buttons.value(0)->click();
	CHECK(bench.rExercises.getList().getExercises().size()>exerciseCount);
	CHECK(bench.rExercises.getCurrentNode()->pParent->name.contains(QString::number(comparison.worse[0].firstBar)));
	bench.wait(300);

	// The song is played again: it is compared with the same attempt, which is read again
	pWidget->setReport(played, -1);
	CHECK_EQUAL(pCombo->currentIndex(), 1);
	CHECK_EQUAL(pLabel->text().toStdString(), std::string("Reading the other attempt..."));
	waitText("the same count of right notes");

	// Another song: nothing to compare
	SongReport other = played;
	other.result.attempts.clear();
	other.result.score += 1;
	pWidget->setReport(other, -1);
	CHECK(!pFrame->isVisibleTo(pWidget) && !pCombo->isVisibleTo(pWidget));
	CHECK(!pHardSpots->isVisibleTo(pWidget) && pWidget->getHardSpots().attemptCount==0);
	CHECK(!pWidget->getComparison().isValid());

	// A song without details: its attempts are displayed, but a click does nothing and the tooltip does not promise it
	SongReport noDetails = played;
	noDetails.bDetailed = false;
	noDetails.result.score += 2;
	pWidget->setReport(noDetails, -1);
	CHECK(pAttempts->isVisibleTo(pWidget) && !pCombo->isVisibleTo(pWidget));
	CHECK(pAttempts->getToolTip(middle).endsWith(getPercent(99)));
	click(middle);
	CHECK(!pFrame->isVisibleTo(pWidget));
	pWidget->setReport(played, -1);
	CHECK(pCombo->isVisibleTo(pWidget) && !pFrame->isVisibleTo(pWidget));
	CHECK(pAttempts->getToolTip(middle).contains("Click to compare"));

	// An assistant
	const QJsonObject report = bench.use("get_song_report", QJsonObject{{"compare_with", "previous"}});
	CHECK_EQUAL(report["attempts"].toArray()[1].toObject()["play_id"].toString().toStdString(), attempts[1].key.toStdString());
	const QJsonObject json = report["comparison"].toObject();
	CHECK_EQUAL(json["compared_with"].toObject()["play_id"].toString().toStdString(), attempts[1].key.toStdString());
	CHECK_EQUAL(json["right_notes_before"].toInt(), player.rightCount);
	CHECK_EQUAL(json["right_notes_now"].toInt(), player.rightCount);
	CHECK(json["bars_with_more_errors"].toArray().isEmpty() && json["pads_which_changed"].toArray().isEmpty());
	CHECK(!bench.use("get_song_report").contains("comparison"));
	CHECK(!report.contains("hard_spots") && !bench.use("get_song_report").contains("hard_spots"));
	const QJsonObject withSpots = bench.use("get_song_report", QJsonObject{{"hard_spots", true}, {"compare_with", "previous"}});
	CHECK(withSpots.contains("comparison"));
	CHECK_EQUAL(withSpots["hard_spots"].toObject()["attempts_read"].toInt(), 2);
	CHECK_EQUAL(withSpots["hard_spots"].toObject()["attempts_with_errors_by_bar"].toArray().size(), qsizetype(hardSpots.barCounts.size()));
	CHECK_EQUAL(withSpots["hard_spots"].toObject()["spots"].toArray().size(), qsizetype(hardSpots.spots.size()));
	CHECK_EQUAL(withSpots["hard_spots"].toObject()["spots"].toArray()[0].toObject()["first_bar"].toInt(), hardSpots.spots[0].firstBar);
	CHECK(bench.use("get_song_report", QJsonObject{{"play", 2}, {"hard_spots", true}})["hard_spots"].toObject()["why_empty"].toString().contains("two attempts"));
	const QJsonObject oldest = bench.use("get_song_report", QJsonObject{{"compare_with", attempts[0].key}})["comparison"].toObject();
	CHECK(oldest["why_not_compared"].toString().contains("can not be compared"));
	CHECK(bench.refuse("get_song_report", QJsonObject{{"compare_with", attempts[2].key}}).contains("older attempt of this report"));
	CHECK(bench.refuse("get_song_report", QJsonObject{{"compare_with", "x"}}).contains("previous"));
	CHECK(bench.refuse("get_song_report", QJsonObject{{"play", 2}, {"compare_with", "previous"}}).contains("no older attempt"));

	// It can also show the comparison to the user
	bench.use("show_view", QJsonObject{{"compare_song_with", "previous"}});
	CHECK_EQUAL(pCombo->currentIndex(), 1);
	waitText("the same count of right notes");
	bench.use("show_view", QJsonObject{{"compare_song_with", attempts[0].key}});
	CHECK_EQUAL(pCombo->currentIndex(), 2);
	waitText("can not be compared");
	CHECK(bench.refuse("show_view", QJsonObject{{"compare_song_with", attempts[2].key}}).contains("older attempt"));
	CHECK_EQUAL(pCombo->currentIndex(), 2);
	bench.use("show_view", QJsonObject{{"compare_song_with", "none"}});
	CHECK(pCombo->currentIndex()==0 && !pFrame->isVisibleTo(pWidget));
}

TEST(windowsongs, "the timing at the end of a song")
{
	SongResult result;
	result.rightCount = result.noteCount = 10;
	result.percent = 100;
	QTemporaryDir dir;
	const QString path = dir.filePath("song.csv");
	const auto write = [&](int hitCount, int source)
	{
		QFile file(path);
		CHECK(file.open(QIODevice::WriteOnly));
		file.write("time_ms,status,data1,data2\n900,249,0,0,Song\n");
		for (int i=0; i<hitCount; ++i)
		{
			file.write(QString("%1,%2,%3,%4\n%5,153,%6,100\n").arg(1000+i*500).arg(MidiSession::STATUS_BEAT).arg(i%4 ? MidiSession::BEAT_STRONG : MidiSession::BEAT_MEASURE).arg(source)
					.arg(1000+i*500+(i%2 ? 10 : 30)).arg(inputNote(Pad::SNARE)).toLatin1());
		}
		file.write(QString("%1,%2,1,%3\n").arg(1000+hitCount*500).arg(MidiSession::STATUS_BEAT).arg(source).toLatin1());
		file.write(QString("%1,249,1,0,%2\n").arg(2000+hitCount*500).arg(result.toString()).toUtf8());
	};
	ToolBench bench;
	const BeatCurve* pBeats = static_cast<BeatCurve*>(bench.getCurve("Songs and beats (YARG)"));
	const auto getText = [&]()
	{
		bench.use("open_session", QJsonObject{{"file", path}});
		CHECK_EQUAL(pBeats->getResultCount(), 1);
		return pBeats->getResult(0).toStdString();
	};
	write(40, MidiSession::SOURCE_YARG);
	CHECK_EQUAL(getText(), std::string("100 %, 10 of 10 notes, 20 ms late, regularity \xC2\xB1 10 ms"));
	CHECK_EQUAL(bench.use("read_session", QJsonObject{{"file", path}})["timing_of_the_last_song"].toObject()["suggested_yarg_beat_offset_ms"].toInt(-1), 20);

	const auto useAverage = [&]() // In the settings
	{
		bool bDone = false;
		Test::isDialogExpected() = true;
		QTimer::singleShot(50, [&]()
		{
			if (SettingsDlg* pDialog = qobject_cast<SettingsDlg*>(QApplication::activeModalWidget()))
			{
				pDialog->showPage(SettingsDlg::SETTING_YARG);
				QPushButton* pButton = pDialog->findChild<QPushButton*>("pushButtonBeatOffset");
				CHECK(pButton->isVisible());
				pButton->click();
				CHECK_EQUAL(pDialog->findChild<QSpinBox*>("spinBoxBeatOffset")->value(), pBeats->getOffset());
				bDone = true;
				pDialog->reject();
			}
		});
		bench.pWindow->findChild<QAction*>("actionSettings")->trigger();
		Test::isDialogExpected() = false;
		CHECK(bDone);
	};
	CHECK_EQUAL(pBeats->getOffset(), 0);
	useAverage();
	CHECK_EQUAL(pBeats->getOffset(), 20);
	CHECK_EQUAL(int(std::lround(bench.pWindow->findChild<TimingWidget*>()->getReport().all.average)), 0);
	useAverage();
	CHECK_EQUAL(pBeats->getOffset(), 20);

	write(10, MidiSession::SOURCE_YARG);
	CHECK_EQUAL(getText(), std::string("100 %, 10 of 10 notes"));
	useAverage(); // Not enough hits
	CHECK_EQUAL(pBeats->getOffset(), 20);
	write(40, MidiSession::SOURCE_METRONOME);
	CHECK_EQUAL(getText(), std::string("100 %, 10 of 10 notes"));
	useAverage();
	CHECK_EQUAL(pBeats->getOffset(), 20);
}

TEST(mcp, "a screenshot shows the timing of the hits played while the window is minimized")
{
	ToolBench bench;
	MainWindow& window = *bench.pWindow;
	bench.use("show_view", QJsonObject{{"tab", "timing"}});
	const QLabel* pAverage = window.findChild<QLabel*>("labelTimingAverage");
	CHECK(pAverage->isVisible() && pAverage->text()=="No result yet");

	// The timing is not computed in a minimized window: the midi messages are read in the same thread
	window.showMinimized();
	bench.wait(50);
	const QTemporaryDir dir;
	const QString path = dir.filePath("session.csv");
	{
		QFile file(path);
		CHECK(file.open(QIODevice::WriteOnly));
		QTextStream stream(&file);
		stream << "time_ms,status,data1,data2\n";
		for (int i=0; i<8; ++i)
		{
			const int time = 1000+i*500;
			stream << time << ",253," << (i%4 ? 1 : 0)+(i==0 ? 32 : 0) << ",1\n";
			stream << time+30 << ",153," << inputNote(Pad::SNARE) << ",100\n";
		}
	}
	CHECK_EQUAL(window.findChild<MidiSession*>()->load(path).toStdString(), std::string());
	window.findChild<QAction*>("actionReplay_Session")->trigger();
	CHECK(window.isMinimized() && pAverage->text()=="No result yet");

	// The assistant sees the result, not the one of the moment when the window was minimized
	CHECK(bench.use("take_screenshot", QJsonObject{{"part", "timing"}})["width"].toInt()>0);
	CHECK_EQUAL(pAverage->text().toStdString(), "30 ms late");
	window.showNormal();
}

namespace
{
	/// A session in a file: the lines of the messages
	struct SessionFile
	{
		void add(int time, int status, int data1, int data2) {lines << QString("%1,%2,%3,%4").arg(time).arg(status).arg(data1).arg(data2);}
		void hit(int time, int padType, int velocity=100) {add(time, 0x99, inputNote(padType), velocity);}

		/// Clicks of the metronome with hits which are all late, then double hits of the snare
		void play(int begin, int late, int doubleCount)
		{
			for (int beat=0; beat<40; ++beat)
			{
				const int time = begin+beat*500;
				add(time, MidiSession::STATUS_BEAT, (beat%4 ? MidiSession::BEAT_WEAK : MidiSession::BEAT_MEASURE)+(beat==0 ? MidiSession::BEAT_START : 0), MidiSession::SOURCE_METRONOME);
				hit(time+late, beat%2 ? Pad::TOM1 : Pad::BASS_DRUM);
			}
			for (int i=0; i<doubleCount; ++i)
			{
				hit(begin+21000+i*400, Pad::SNARE, 100);
				hit(begin+21000+i*400+18, Pad::SNARE, 30);
			}
			hit(begin+26000, Pad::BASS_DRUM);
		}

		void load(MainWindow& rWindow)
		{
			const QString path = dir.filePath("session.csv");
			QFile file(path);
			CHECK(file.open(QIODevice::WriteOnly));
			file.write(("time_ms,status,data1,data2\n"+lines.join('\n')+'\n').toLatin1());
			file.close();
			CHECK_EQUAL(rWindow.findChild<MidiSession*>()->load(path).toStdString(), std::string());
			rWindow.findChild<QAction*>("actionReplay_Session")->trigger();
		}

		QTemporaryDir	dir;
		QStringList		lines;
	};

	/// Without the tags, and with the characters that a test can write
	QString getPlainText(const QString& html)
	{
		return QTextDocumentFragment::fromHtml(html).toPlainText().replace(QChar(0xB7), '-').replace(QChar(0x2192), "->").replace(QChar(0x2713), "ok").replace(QChar(0xA0), ' ').simplified();
	}

	/// The widgets of the previous display are hidden, and deleted later
	QPushButton* findShownButton(const MainWindow& rWindow, const char* pName)
	{
		for (QPushButton* pButton : rWindow.findChildren<QPushButton*>(pName))
		{
			if (pButton->isVisible())
			{
				return pButton;
			}
		}
		return nullptr;
	}

	QStringList getCards(const MainWindow& rWindow)
	{
		QStringList ids;
		for (const QFrame* pCard : rWindow.findChildren<QFrame*>("analysisCard"))
		{
			if (!pCard->isHidden())
			{
				ids << pCard->property("suggestion").toString();
			}
		}
		return ids;
	}

	QPushButton* getCardButton(const MainWindow& rWindow, const QString& id, const char* pName)
	{
		for (const QFrame* pCard : rWindow.findChildren<QFrame*>("analysisCard"))
		{
			if (!pCard->isHidden() && pCard->property("suggestion").toString()==id)
			{
				return pCard->findChild<QPushButton*>(pName);
			}
		}
		return nullptr;
	}

	QString getCardText(const MainWindow& rWindow, const QString& id)
	{
		QStringList texts;
		for (const QFrame* pCard : rWindow.findChildren<QFrame*>("analysisCard"))
		{
			for (const QLabel* pLabel : pCard->isHidden() || pCard->property("suggestion").toString()!=id ? QList<QLabel*>() : pCard->findChildren<QLabel*>())
			{
				texts << getPlainText(pLabel->text());
			}
		}
		return texts.join(" | ");
	}

	/// Lines of the analyses in the graph
	QStringList getAnalysisMarks(const MainWindow& rWindow)
	{
		QStringList marks;
		for (const QwtPlotItem* pItem : rWindow.findChild<EProPlot*>()->itemList(QwtPlotItem::Rtti_PlotMarker))
		{
			const QString text = static_cast<const QwtPlotMarker*>(pItem)->label().text().trimmed();
			if (text.startsWith("Analysis"))
			{
				marks << QString("%1 at %2").arg(text.section(' ', 0, 1)).arg(int(static_cast<const QwtPlotMarker*>(pItem)->xValue()));
			}
		}
		return marks;
	}
}

TEST(analysis, "the tab proposes the settings of a part of the session, and applies them")
{
	ToolBench bench;
	MainWindow& window = *bench.pWindow;
	QDockWidget* pDock = window.findChild<QDockWidget*>("dockWidgetAnalysis");
	QLabel* pMessage = window.findChild<QLabel*>("labelAnalysisMessage");
	QLabel* pRange = window.findChild<QLabel*>("labelAnalysisRange");
	QPushButton* pAnalyze = window.findChild<QPushButton*>("buttonAnalyze");
	QComboBox* pCombo = window.findChild<QComboBox*>("comboAnalyses");
	const auto getTrigger = [&]()
	{
		QJsonObject trigger;
		for (const QJsonValue& value : bench.use("get_kit")["triggers"].toArray())
		{
			trigger = value["pad"].toString()==Pad::getName(Pad::SNARE) ? value.toObject() : trigger;
		}
		return trigger;
	};
	const QString snare = getTrigger()["trigger"].toString();
	CHECK(!snare.isEmpty());
	const QString doubles = "double_hits:"+snare;
	bench.use("show_view", QJsonObject{{"tab", "analysis"}});
	CHECK(pDock->isVisible() && pDock->windowTitle()=="Analysis" && pMessage->isVisible() && pMessage->text().startsWith("Play some songs"));

	// Nothing yet
	pAnalyze->click();
	bench.wait(20);
	CHECK(pMessage->text().startsWith("There is nothing to analyze yet"));
	CHECK(getAnalysisMarks(window).isEmpty());

	SessionFile file;
	file.play(1000, 30, 8);
	file.load(window);
	pAnalyze->click();
	bench.wait(20);
	CHECK_EQUAL(getCards(window).join(' ').toStdString(), ("late_hits "+doubles).toStdString());
	CHECK_EQUAL(pDock->windowTitle().toStdString(), "Analysis (2)");
	CHECK_EQUAL(getPlainText(pRange->text()).toStdString(), "Since the beginning of the session - 26 s - 57 hits");
	CHECK_EQUAL(getAnalysisMarks(window).join(", ").toStdString(), "Analysis 1 at 27000");
	CHECK(!pMessage->isVisible() && !pCombo->isVisible());
	const QString card = getCardText(window, doubles);
	CHECK(card.contains("Double hits on "+snare) && card.contains("8 hits follow another one") && card.contains("Checked with the same hits: 8 removed, no other hit changed"));
	CHECK(getCardText(window, "late_hits").contains("All your hits are 30 ms late") && getCardText(window, "late_hits").contains("Metronome, sound delay: 0 ms -> 30 ms"));

	// A hit of the suggestion in the graph, the next one at the next click
	EProPlot* pPlot = window.findChild<EProPlot*>();
	getCardButton(window, doubles, "buttonShow")->click();
	CHECK(pPlot->isVisible());
	CHECK_EQUAL(int(pPlot->axisScaleDiv(QwtPlot::xBottom).interval().minValue()), 22009-250);
	getCardButton(window, doubles, "buttonShow")->click();
	CHECK_EQUAL(int(pPlot->axisScaleDiv(QwtPlot::xBottom).interval().maxValue()), 22409+250);

	// All its hits are in a list under the card
	HitResults* pFound = window.findChild<HitResults*>();
	bench.wait(20);
	CHECK(pFound->isVisible() && pFound->getItems().size()==8 && pFound->getCurrent()==1);
	CHECK_EQUAL(getPlainText(window.findChild<QLabel*>("labelFoundHits")->text()).toStdString(), ("8 results Double hits on "+snare).toStdString());
	CHECK_EQUAL(window.findChild<QLabel*>("labelFoundPosition")->text().toStdString(), "2 / 8");
	window.findChild<QPushButton*>("buttonPreviousHit")->click();
	CHECK(pFound->getCurrent()==0 && int(pPlot->axisScaleDiv(QwtPlot::xBottom).interval().minValue())==22009-250);
	window.findChild<QPushButton*>("buttonPreviousHit")->click();
	CHECK_EQUAL(pFound->getCurrent(), 7); // It begins again
	window.findChild<QToolButton*>("buttonCloseHits")->click();
	bench.wait(20);
	CHECK(!pFound->isVisible());

	// Nothing more was played
	pAnalyze->click();
	bench.wait(20);
	CHECK(pMessage->isVisible() && pMessage->text()=="Nothing was played since the last analysis." && getCards(window).size()==2);

	// A suggestion that the user does not want is not in Apply All
	CHECK(findShownButton(window, "buttonApplyAll") && findShownButton(window, "buttonApplyAll")->text()=="Apply All (2)");
	getCardButton(window, "late_hits", "buttonIgnore")->click();
	bench.wait(20);
	CHECK(!findShownButton(window, "buttonApplyAll") && pDock->windowTitle()=="Analysis (1)");
	CHECK(getCardButton(window, "late_hits", "buttonRestore") && !getCardButton(window, "late_hits", "buttonApply"));
	getCardButton(window, "late_hits", "buttonRestore")->click();
	bench.wait(20);
	CHECK_EQUAL(pDock->windowTitle().toStdString(), "Analysis (2)");

	// Apply All: the trigger of the drum kit and the delay of the metronome
	const QJsonObject before = getTrigger();
	CHECK_EQUAL(bench.getValue("metronome.sound_delay_ms").toInt(), 0);
	findShownButton(window, "buttonApplyAll")->click();
	bench.wait(20);
	const QJsonObject after = getTrigger();
	CHECK(after!=before && bench.getValue("metronome.sound_delay_ms").toInt()==30);
	CHECK_EQUAL(pDock->windowTitle().toStdString(), "Analysis");
	CHECK(getCardText(window, doubles).contains("Applied") && getCardButton(window, doubles, "buttonRevert") && !getCardButton(window, doubles, "buttonApply"));
	CHECK(getCardButton(window, doubles, "buttonShow") && !getCardButton(window, doubles, "buttonIgnore"));

	// The same hits with the new settings: the eight double hits are removed
	CHECK_EQUAL(bench.use("read_session", QJsonObject{{"content", "hits"}, {"only_removed", true}})["hits"].toArray().size(), 8);

	// Revert puts the previous values back, for this suggestion only
	getCardButton(window, doubles, "buttonRevert")->click();
	bench.wait(20);
	CHECK(getTrigger()==before && bench.getValue("metronome.sound_delay_ms").toInt()==30);
	CHECK(getCardButton(window, doubles, "buttonApply") && pDock->windowTitle()=="Analysis (1)");
	getCardButton(window, doubles, "buttonApply")->click();
	bench.wait(20);
	CHECK(getTrigger()==after);

	// The session goes on: only what was played since Analysis 1 is analyzed, and compared with it
	file.play(31000, 30, 0); // The click is heard 30 ms after its time: the hits are still 30 ms after it
	file.load(window);
	pAnalyze->click();
	bench.wait(20);
	CHECK_EQUAL(getAnalysisMarks(window).join(", ").toStdString(), "Analysis 1 at 27000, Analysis 2 at 57000");
	CHECK_EQUAL(getPlainText(pRange->text()).toStdString(), "Since Analysis 1 - 30 s - 41 hits");
	CHECK(getCards(window).isEmpty() && pMessage->isVisible() && pMessage->text().startsWith("Nothing to change"));
	const QLabel* pComparisons = window.findChild<QLabel*>("labelAnalysisComparisons");
	const QString comparisons = pComparisons ? getPlainText(pComparisons->text()) : QString();
	CHECK(comparisons.contains("Double hits on "+snare+": 8 -> 0. The setting applied after the previous analysis works."));
	CHECK(comparisons.contains("All your hits are 30 ms late. The setting applied after the previous analysis works."));
	CHECK(pCombo->isVisible() && pCombo->count()==2 && pCombo->itemText(1).startsWith("Analysis 2 ("));

	// A previous analysis can be seen again
	pCombo->setCurrentIndex(0);
	emit pCombo->activated(0);
	bench.wait(20);
	CHECK_EQUAL(getCards(window).size(), 2);
	CHECK(getPlainText(pRange->text()).startsWith("Since the beginning of the session"));

	// The whole session, with the settings of now: there is only one, and it adds no mark
	QPushButton* pWhole = window.findChild<QPushButton*>("buttonAnalyzeWhole");
	pWhole->click();
	pWhole->click();
	bench.wait(20);
	CHECK_EQUAL(pCombo->count(), 3);
	CHECK(pCombo->currentText().startsWith("Whole session (") && getPlainText(pRange->text()).startsWith("Whole session - 56 s"));
	CHECK_EQUAL(getAnalysisMarks(window).size(), 2);
	CHECK(getCards(window).isEmpty());

	// Another session has its own analyses
	SessionFile other;
	other.play(500, 30, 6);
	other.load(window);
	pAnalyze->click();
	bench.wait(20);
	CHECK_EQUAL(getAnalysisMarks(window).join(", ").toStdString(), "Analysis 1 at 26500");
	CHECK(!pCombo->isVisible() && getCards(window).isEmpty()); // The trigger is corrected now

	// A suggestion which is ignored in an analysis is ignored in the other ones too
	SessionFile late;
	late.play(700, 60, 0); // 30 ms after the click, which is heard 30 ms after its time
	late.load(window);
	pAnalyze->click();
	bench.wait(20);
	pWhole->click();
	bench.wait(20);
	CHECK(pCombo->count()==2 && pCombo->currentIndex()==1 && getCards(window).join(' ')=="late_hits");
	CHECK(getCardButton(window, "late_hits", "buttonApply"));
	getCardButton(window, "late_hits", "buttonIgnore")->click();
	bench.wait(20);
	pCombo->setCurrentIndex(0);
	emit pCombo->activated(0);
	bench.wait(20);
	CHECK(getPlainText(pRange->text()).startsWith("Since the beginning of the session"));
	CHECK(getCardButton(window, "late_hits", "buttonRestore") && !getCardButton(window, "late_hits", "buttonApply"));
	CHECK_EQUAL(pDock->windowTitle().toStdString(), "Analysis");
	if (!getCardButton(window, "late_hits", "buttonRestore"))
	{
		return;
	}
	getCardButton(window, "late_hits", "buttonRestore")->click();
	bench.wait(20);
	pCombo->setCurrentIndex(1);
	emit pCombo->activated(1);
	bench.wait(20);
	CHECK(getCardButton(window, "late_hits", "buttonApply") && pDock->windowTitle()=="Analysis (1)");
}

TEST(analysis, "an exercise of the session says what the hi-hat should have been, and an assistant applies the advice")
{
	ToolBench bench;
	MainWindow& window = *bench.pWindow;
	const Slot::Ptr pSlot = bench.getSlot(0);
	const HiHatPedalElement::Ptr pPedal = boost::dynamic_pointer_cast<HiHatPedalElement>(pSlot->getPads()[Pad::HIHAT_PEDAL]);
	pPedal->isBlueDetectionByPosition->set(true);
	pPedal->isBlueDetectionBySpeed->set(false);
	pPedal->isBlueDetectionByAcceleration->set(false);
	pPedal->isBlueDetectionByAccent->set(false);
	pPedal->isHalfOpenModeEnabled->set(false);
	pPedal->securityPosition->set(5);
	pPedal->controlPosThreshold->set(100);

	// Sixteen notes of the hi-hat, the open ones with the pedal at 60: the threshold is too high
	SessionFile file;
	ExerciseTake take;
	take.tempo = 120;
	take.begin = 2000;
	take.end = 18000;
	for (int time=2000; time<18000; time+=1000)
	{
		const bool bOpen = time%2000==0;
		take.expected.push_back(ScoreMatcher::Expected{double(time), Pad::HIHAT, bOpen ? Score::HIHAT_OPEN : Score::HIHAT_CLOSED, false, Score::FORCE_ANY, 0});
		take.messages.push_back(MidiSession::Message{time-300, 0xB9, 4, bOpen ? 127-60 : 127, QString()});
		take.messages.push_back(MidiSession::Message{time+10, 0x99, NOTE_HIHAT_EDGE, 100, QString()});
		file.add(time-300, 0xB9, 4, bOpen ? 127-60 : 127);
		file.add(time+10, 0x99, NOTE_HIHAT_EDGE, 100);
	}
	file.load(window);
	bench.rExercises.addPlayedTake("Open and closed", take);

	const QJsonObject advice = bench.use("get_advice");
	bench.wait(20);
	CHECK_EQUAL(advice["analysis"].toString().toStdString(), "Analysis 1");
	CHECK_EQUAL(advice["suggestions"].toArray().size(), 1);
	const QJsonObject suggestion = advice["suggestions"][0].toObject();
	CHECK(suggestion["id"]=="hihat" && suggestion["kind"]=="setting" && suggestion["right_notes_won"]==8 && suggestion["seen_in"][0]=="Open and closed");
	CHECK_EQUAL(advice["exercises"][0]["right"].toInt(), 8);
	CHECK_EQUAL(advice["exercises"][0]["right_with_all_the_changes"].toInt(), 16);

	// The user sees the same thing
	CHECK_EQUAL(getCards(window).join(' ').toStdString(), "hihat");
	const QString results = getPlainText(window.findChild<QLabel*>("labelAnalysisResults")->text());
	CHECK(results.contains("Open and closed: 50 % -> 100 % +8 notes"));
	CHECK(getCardText(window, "hihat").contains("in Open and closed") && getCardText(window, "hihat").contains("+8 notes"));

	// The texts of a card follow the theme, also when it changes after the analysis
	{
		const QLabel* pCardLabel = window.findChild<QFrame*>("analysisCard")->findChild<QLabel*>();
		const QLabel* pResults = window.findChild<QLabel*>("labelAnalysisResults");
		const Qt::ColorScheme scheme = QApplication::styleHints()->colorScheme();
		for (Qt::ColorScheme other : {scheme==Qt::ColorScheme::Dark ? Qt::ColorScheme::Light : Qt::ColorScheme::Dark, scheme})
		{
			QApplication::styleHints()->setColorScheme(other);
			bench.wait(100);
			const QColor textColor = window.palette().color(QPalette::WindowText);
			CHECK(pCardLabel->palette().color(QPalette::WindowText)==textColor);
			CHECK(pResults->palette().color(QPalette::WindowText)==textColor);
			CHECK(window.findChild<QFrame*>("analysisCard")->styleSheet().isEmpty());
		}
		QApplication::styleHints()->unsetColorScheme();
		bench.wait(50);
	}

	// The assistant applies it with the agreement of the user
	CHECK(bench.refuse("apply_advice", QJsonObject{{"ids", QJsonArray({"unknown"})}, {"reason", "Test"}}).contains("\"unknown\" is not a suggestion"));
	bench.use("apply_advice", QJsonObject{{"reason", "The open notes are read as closed"}});
	CHECK(window.findChild<QLabel*>("labelProposal")->text().contains("Hi-hat"));
	bench.answer(false);
	bench.wait(20);
	CHECK_EQUAL(pPedal->controlPosThreshold->get(), 100);
	CHECK(getCardButton(window, "hihat", "buttonApply"));

	// The whole session is analyzed again before the answer: the banner does not show this analysis
	bench.use("get_advice", QJsonObject{{"whole_session", true}});
	bench.use("apply_advice", QJsonObject{{"reason", "The open notes are read as closed"}});
	bench.use("get_advice", QJsonObject{{"whole_session", true}});
	onNextWindow([](QWidget* pDialog) {CHECK(qobject_cast<QMessageBox*>(pDialog)->text().contains("Another analysis is displayed now."));});
	Test::isDialogExpected() = true;
	bench.answer(true);
	Test::isDialogExpected() = false;
	bench.wait(20);
	CHECK_EQUAL(pPedal->controlPosThreshold->get(), 100);
	CHECK(bench.getLastChange().startsWith("accepted, but not done"));
	CHECK(getCardButton(window, "hihat", "buttonApply"));

	bench.use("apply_advice", QJsonObject{{"ids", QJsonArray({"hihat"})}, {"reason", "The open notes are read as closed"}});
	bench.answer(true);
	bench.wait(20);
	CHECK(pPedal->controlPosThreshold->get()<67);
	CHECK_EQUAL(bench.getLastChange().toStdString(), "accepted");
	CHECK(getCardButton(window, "hihat", "buttonRevert") && getCardText(window, "hihat").contains("Applied"));
	CHECK(bench.refuse("apply_advice", QJsonObject{{"reason", "Again"}}).contains("No suggestion is waiting"));

	// The settings of the slot are undone as the other ones
	const int applied = pPedal->controlPosThreshold->get();
	window.findChild<QUndoStack*>()->undo();
	CHECK(pPedal->controlPosThreshold->get()!=applied);
}

TEST(analysis, "some hits are searched in the session, by the user and by an assistant")
{
	ToolBench bench;
	MainWindow& window = *bench.pWindow;
	bench.use("show_view", QJsonObject{{"tab", "analysis"}});
	QPushButton* pFind = window.findChild<QPushButton*>("buttonFindHits");
	HitSearchForm* pForm = window.findChild<HitSearchForm*>();
	HitResults* pFound = window.findChild<HitResults*>();
	QListView* pList = window.findChild<QListView*>("listFoundHits");
	QLabel* pTitle = window.findChild<QLabel*>("labelFoundHits");
	QLabel* pMessage = window.findChild<QLabel*>("labelFoundMessage");
	CHECK(!pForm->isVisible() && !pFound->isVisible());
	CHECK(bench.refuse("find_hits", QJsonObject{{"kind", "weak"}}).contains("open_session"));
	pFind->click();
	bench.wait(20);
	CHECK(pForm->isVisible() && pFound->isVisible() && getPlainText(pTitle->text())=="No result" && pMessage->text().startsWith("There is nothing to search yet"));

	// Another drum kit without any session
	const QToolButton* pOpenClosed = window.findChild<QToolButton*>("buttonFind_open_or_closed");
	const int control = bench.use("get_kit")["hihat_control_cc"].toInt();
	CHECK(control>=0 && pOpenClosed->isEnabled());
	for (int cc : {-1, control})
	{
		bench.use("change_kit", QJsonObject{{"hihat_control_cc", cc}, {"reason", "Test"}});
		bench.answer(true);
		bench.wait(20);
		CHECK_EQUAL(pOpenClosed->isEnabled(), cc>=0);
	}

	// The list follows the session, then the fields
	SessionFile file;
	file.play(1000, 30, 8);
	file.load(window);
	bench.wait(20);
	CHECK(getPlainText(pTitle->text())=="8 results" && !pMessage->isVisible() && pFound->getCurrent()==-1);
	CHECK_EQUAL(window.findChild<QLabel*>("labelFoundPosition")->text().toStdString(), QString("%1 / 8").arg(QChar(0x2013)).toStdString());
	QSpinBox* pTime = window.findChild<QSpinBox*>("spinBoxFindTime");
	QComboBox* pOther = window.findChild<QComboBox*>("comboFindOther");
	CHECK(pTime->isVisible() && pTime->value()==40 && !pOther->isVisible());
	pTime->setValue(18);
	CHECK_EQUAL(pFound->getItems().size(), 8); // Not at each digit
	bench.wait(400);
	CHECK_EQUAL(pFound->getItems().size(), 0);
	pTime->setValue(19);
	bench.wait(400);
	CHECK_EQUAL(pFound->getItems().size(), 8);

	// A click on a result shows it in the graph
	EProPlot* pPlot = window.findChild<EProPlot*>();
	const QRect row = pList->visualRect(pList->model()->index(2, 0));
	clickOn(pList->viewport(), row.topLeft()+QPoint(20, 10));
	const int shown = pFound->getItems()[2].begin;
	CHECK(pFound->getCurrent()==2 && std::abs(pPlot->axisScaleDiv(QwtPlot::xBottom).interval().minValue()-(shown+9-250))<2);
	QKeyEvent down(QEvent::KeyPress, Qt::Key_Down, Qt::NoModifier);
	QApplication::sendEvent(pList, &down);
	CHECK(pFound->getCurrent()==3 && pPlot->axisScaleDiv(QwtPlot::xBottom).interval().contains(pFound->getItems()[3].begin));

	// Each kind has its own fields and keeps its values. The trigger is the same for all of them
	QComboBox* pTrigger = window.findChild<QComboBox*>("comboFindTrigger");
	CHECK(pTrigger->count()>5 && pTrigger->currentIndex()==0);
	pTrigger->setCurrentIndex(1);
	const QString trigger = pTrigger->currentData().toString();
	window.findChild<QToolButton*>("buttonFind_two_pads_together")->click();
	bench.wait(20);
	CHECK(pOther->isVisible() && pTime->value()==20 && pTrigger->currentIndex()==1 && pForm->getQuery().kind==HitSearch::TOGETHER && pForm->getQuery().trigger==trigger);
	window.findChild<QToolButton*>("buttonFind_removed")->click();
	bench.wait(20);
	CHECK(!pOther->isVisible() && !pTime->isVisible() && window.findChild<QComboBox*>("comboFindReason")->isVisible());
	window.findChild<QToolButton*>("buttonFind_close_together")->click();
	CHECK(pTime->value()==19 && pForm->getQuery().trigger==trigger);
	window.findChild<QToolButton*>("buttonFind_error_in_yarg")->click();
	bench.wait(20);
	CHECK(pMessage->text()=="No song of YARG in this part of the session." && !window.findChild<QSpinBox*>("spinBoxFindMinimum")->isVisible());

	// An assistant: its search is in the form
	const QJsonObject found = bench.use("find_hits", QJsonObject{{"kind", "close_together"}, {"time_ms", 30}, {"to_ms", 22500}, {"show_result", 2}});
	CHECK(found["count"].toInt()==2 && found["results"].toArray().size()==2 && found["results"][0]["from_ms"].toInt()==22000 && found["results"][0]["to_ms"].toInt()==22018 && found["results"][0]["found"].toString().endsWith("18 ms"));
	CHECK(pForm->getQuery().time==30 && pForm->getQuery().end==22500 && pFound->getCurrent()==1 && pTrigger->currentIndex()==0);
	QComboBox* pPart = window.findChild<QComboBox*>("comboFindPart");
	CHECK(pPart->currentText()=="From 0:00:00 to 0:00:22");
	const int partCount = pPart->count();
	window.findChild<QToolButton*>("buttonFind_weak")->click(); // Still in this part of the session
	bench.wait(20);
	CHECK(pPart->currentText()=="From 0:00:00 to 0:00:22" && pPart->count()==partCount && pForm->getQuery().end==22500);
	pPart->setCurrentIndex(0);
	window.findChild<QToolButton*>("buttonFind_close_together")->click();
	bench.wait(20);
	CHECK(pPart->count()==partCount-1 && pForm->getQuery().end<pForm->getQuery().begin);
	bench.use("find_hits", QJsonObject{{"kind", "close_together"}, {"time_ms", 30}, {"to_ms", 22500}});
	pForm->setSession(DrumKitMidiMap(), std::vector<HitSearchForm::Part>(), true); // Another session
	CHECK(pPart->count()==1 && pForm->getQuery().end<pForm->getQuery().begin);
	window.findChild<QToolButton*>("buttonFind_close_together")->click(); // Read again
	bench.wait(20);
	CHECK(bench.refuse("find_hits", QJsonObject{{"kind", "funny"}}).contains("two_pads_together"));
	CHECK(bench.refuse("find_hits", QJsonObject{{"kind", "weak"}, {"trigger", "Cowbell of someone"}}).contains("get_kit"));
	CHECK(bench.refuse("find_hits", QJsonObject{{"kind", "close_together"}, {"show_result", 99}}).contains("There is no result 99"));

	// The hi-hat: no trigger, and only what the drum kit can do
	QToolButton* pOpen = window.findChild<QToolButton*>("buttonFind_open_or_closed");
	QComboBox* pHiHat = window.findChild<QComboBox*>("comboFindHiHat");
	QSpinBox* pDifference = window.findChild<QSpinBox*>("spinBoxFindDifference");
	CHECK(!pHiHat->isVisible() && !pDifference->isVisible() && pOpen->isEnabled());
	pOpen->click();
	bench.wait(20);
	CHECK(pHiHat->isVisible() && !pDifference->isVisible() && !pTrigger->isVisible() && pMessage->text().contains("was not received in this session"));
	pHiHat->setCurrentIndex(pHiHat->findData(HitSearch::NEAR_LIMIT));
	CHECK(pDifference->isVisible() && pDifference->value()==10 && pForm->getQuery().hiHat==HitSearch::NEAR_LIMIT);
	window.findChild<QToolButton*>("buttonFind_uneven_hands")->click();
	CHECK(pDifference->isVisible() && pDifference->value()==15 && pTime->isVisible() && !pHiHat->isVisible());
	window.findChild<QToolButton*>("buttonFind_hole_in_a_run")->click();
	CHECK(!pDifference->isVisible() && !pTime->isVisible() && !window.findChild<QSpinBox*>("spinBoxFindMinimum")->isVisible());
	CHECK(bench.use("find_hits", QJsonObject{{"kind", "open_or_closed"}, {"hihat", "closed"}})["count"].toInt()==0 && pHiHat->currentData().toInt()==HitSearch::CLOSED_HITS);
	CHECK(bench.refuse("find_hits", QJsonObject{{"kind", "open_or_closed"}, {"hihat", "funny"}}).contains("near_limit"));
	CHECK(bench.refuse("find_hits", QJsonObject{{"kind", "hole_in_a_run"}, {"trigger", trigger}}).contains("only about the hi-hat"));
	DrumKitMidiMap kit; // Another one, while this kind of search is displayed
	Trigger hiHat;
	hiHat.name = "My Hi-Hat";
	hiHat.padType = Pad::HIHAT;
	hiHat.inputNotes.insert(DrumNote(42));
	kit.setTriggers(Trigger::List(1, hiHat));
	kit.setHiHatControlCC(DrumKitMidiMap::NO_HIHAT_CONTROL);
	pForm->setSession(kit, std::vector<HitSearchForm::Part>());
	CHECK(pForm->getQuery().kind==HitSearch::CLOSE && pTrigger->isVisible() && !window.findChild<QToolButton*>("buttonFind_false_pedal_hit")->isEnabled());
	CHECK(!pOpen->isEnabled() && pOpen->toolTip().contains("does not send the position") && window.findChild<QToolButton*>("buttonFind_hole_in_a_run")->isEnabled());

	pFind->click();
	bench.wait(20);
	CHECK(!pForm->isVisible() && !pFound->isVisible());
}

TEST(analysis, "a song played in YARG is counted again with the suggestions")
{
	ToolBench bench;
	MainWindow& window = *bench.pWindow;
	const QString songPath = QString(TEST_SONGS_DIR)+"/chart";
	const QString replayPath = songPath+"/prodrums-expertplus-1.replay";
	YargReplay replay;
	CHECK(YargReplay::read(replayPath, replay) && replay.players.size()==1);
	const YargReplay::Player& player = replay.players[0];
	SongResult result;
	result.song = replay.song;
	result.score = player.score;
	result.rightCount = player.rightCount;
	result.noteCount = player.noteCount;
	result.extraHitCount = player.extraHitCount;
	result.instrument = player.instrument;
	result.difficulty = player.difficulty;
	result.percent = 100.*player.rightCount/player.noteCount;
	result.replayPath = replayPath;
	const SongReport report = SongReport::create(result, songPath);
	CHECK(report.bDetailed);

	// The session of this play: each hit that YARG has received was sent by eProDrums, and a pad has double hits that YARG has not received
	const std::map<int, int> pads = {{SongChart::KICK, Pad::BASS_DRUM}, {SongChart::RED, Pad::SNARE}, {SongChart::YELLOW, Pad::TOM1}, {SongChart::BLUE, Pad::TOM2}, {SongChart::GREEN, Pad::TOM3},
		{SongChart::YELLOW_CYMBAL, Pad::HIHAT}, {SongChart::BLUE_CYMBAL, Pad::RIDE}, {SongChart::GREEN_CYMBAL, Pad::RIGHT_CRASH}};
	std::vector<std::pair<int, QString>> lines;
	const auto add = [&lines](int time, int status, int data1, int data2, const QString& text=QString())
	{
		lines.push_back(std::make_pair(time, QString("%1,%2,%3,%4").arg(time).arg(status).arg(data1).arg(data2)+(text.isEmpty() ? QString() : ','+text)));
	};
	const int songBegin = 8000;
	int doubles = 0, last = 0;
	std::map<int, int> counts;
	for (const YargReplay::Hit& hit : player.hits)
	{
		counts[hit.pad] += hit.pad!=SongChart::KICK;
	}
	const int doublePad = std::max_element(counts.begin(), counts.end(), [](const std::pair<const int, int>& a, const std::pair<const int, int>& b) {return a.second<b.second;})->first;
	std::vector<int> padTimes; // A false hit only after a hit which is alone
	for (const YargReplay::Hit& hit : player.hits)
	{
		if (hit.pad==doublePad)
		{
			padTimes.push_back(songBegin+int(std::lround(1000*hit.time)));
		}
	}
	const auto isAlone = [&padTimes](int time)
	{
		return std::count_if(padTimes.begin(), padTimes.end(), [time](int other) {return std::abs(other-time)<300;})==1;
	};
	add(5000, MidiSession::STATUS_SONG, 0, 0, replay.song);
	for (const YargReplay::Hit& hit : player.hits)
	{
		const auto it = pads.find(hit.pad);
		CHECK(it!=pads.end());
		const int time = songBegin+int(std::lround(1000*hit.time));
		const int velocity = std::max(1, int(std::lround(127*hit.velocity)));
		add(time, 0x99, inputNote(it->second), velocity);
		if (hit.pad==doublePad && doubles<8 && isAlone(time))
		{
			add(time+18, 0x99, inputNote(it->second), std::max(1, velocity/4));
			++doubles;
		}
		last = time;
	}
	CHECK_EQUAL(doubles, 8);
	add(last+4000, MidiSession::STATUS_SONG, MidiSession::SONG_RESULT, 0, result.toString());
	std::stable_sort(lines.begin(), lines.end(), [](const std::pair<int, QString>& a, const std::pair<int, QString>& b) {return a.first<b.first;});
	SessionFile file;
	for (const auto& line : lines)
	{
		file.lines << line.second;
	}
	file.load(window);

	// Without the replay of the song, only the hits are looked at
	QPushButton* pAnalyze = window.findChild<QPushButton*>("buttonAnalyze");
	QLabel* pRange = window.findChild<QLabel*>("labelAnalysisRange");
	pAnalyze->click();
	bench.wait(20);
	CHECK(!getPlainText(pRange->text()).contains("song"));
	CHECK_EQUAL(getCards(window).size(), 1);
	CHECK(!window.findChild<QLabel*>("labelAnalysisResults")->isVisible());

	// Nothing is known about the errors, then the replay says them
	const QJsonObject unknown = bench.use("find_hits", QJsonObject{{"kind", "error_in_yarg"}});
	CHECK(unknown["count"].toInt(-1)==0 && unknown["warning"].toString().startsWith("The errors of 1 song are not known"));

	// YARG has given the result of the song: its replay says what YARG has received
	emit window.findChild<YargListener*>()->signalReport(report, -1);
	window.findChild<QPushButton*>("buttonAnalyzeWhole")->click();
	bench.wait(20);
	CHECK(getPlainText(pRange->text()).contains(" - 1 song - "));
	CHECK_EQUAL(getCards(window).size(), 1);
	const QString card = getCardText(window, getCards(window).value(0));
	CHECK(card.contains("Double hits on") && card.contains("in "+replay.song) && card.contains("8 removed, no other hit changed"));
	const QString results = getPlainText(window.findChild<QLabel*>("labelAnalysisResults")->text());
	CHECK_EQUAL(results.toStdString(), "WITH THESE SETTINGS 1 song: the same result.");
	const QJsonObject advice = bench.use("get_advice", QJsonObject{{"whole_session", true}});
	CHECK_EQUAL(advice["songs"][0]["song"].toString().toStdString(), replay.song.toStdString());
	CHECK(advice["songs"][0]["right_in_yarg"].toInt()==player.rightCount && advice["songs"][0]["right_with_all_the_changes_estimate"].toInt()==player.rightCount);
	CHECK(advice["suggestions"][0]["right_notes_won"].toInt(-1)==0);
	const QJsonObject errors = bench.use("find_hits", QJsonObject{{"kind", "error_in_yarg"}});
	CHECK_EQUAL(errors["count"].toInt(), player.noteCount-player.rightCount+player.extraHitCount);
	CHECK(!errors.contains("warning") && errors["results"][0]["bar"].toInt()>0 && errors["results"][0]["song"].toString()==replay.song);
	const QJsonObject missed = bench.use("find_hits", QJsonObject{{"kind", "error_in_yarg"}, {"error", "missed_notes"}});
	CHECK(missed["count"].toInt()==player.noteCount-player.rightCount && missed["results"][0]["found"].toString().startsWith("Missed note: "));
}

TEST(mcp, "the display and the metronome change at once, the other settings after the agreement")
{
	ToolBench bench;
	const QJsonObject state = bench.use("get_state");
	CHECK(state["drum_kit_started"].toBool());
	CHECK_EQUAL(state["slots"].toArray().size(), 2);
	CHECK_EQUAL(state["midi_in"].toString().toStdString(), "in");
	CHECK(state["changes_need_agreement"].toBool());

	// The pattern is checked with the new time signature
	const QJsonObject changes{{"metronome.tempo", 93.5}, {"metronome.time_signature", "3/4"}, {"metronome.pattern", "A(BC)B"}, {"metronome.silent_measures", "regularly"}, {"graph.lanes", false},
			{"graph.curves.grid", true}, {"window.theme", "Dark"}, {"metronome.sounds.b.frequency_hz", 700}, {"buffer_ms", 30}, {"snare.flam.cancel_in_roll", 12}};
	const QJsonObject result = bench.use("change_settings", QJsonObject{{"changes", changes}, {"reason", "Test"}});
	CHECK_EQUAL(result["display_and_metronome"].toString().toStdString(), "done");
	CHECK_EQUAL(result["state"].toString().toStdString(), "waiting for the user");
	const Rhythm& rhythm = bench.pWindow->findChild<Metronome*>()->getRhythm();
	CHECK_EQUAL(rhythm.bpm, 93.5);
	CHECK_EQUAL(rhythm.beatCount, 3);
	CHECK_EQUAL(rhythm.pattern, "A(BC)B");
	CHECK_EQUAL(result["changed_values"]["metronome.pattern"].toString().toStdString(), "A(BC)B");
	CHECK_EQUAL(rhythm.muting.mode, int(MeasureMuting::REGULAR));
	CHECK_EQUAL(bench.pWindow->findChild<QDoubleSpinBox*>("spinBoxBpm")->value(), 93.5);
	CHECK(!bench.pWindow->findChild<EProPlot*>()->isLanesVisible());
	CHECK(bench.pWindow->findChild<QPushButton*>("buttonClassic")->isChecked());
	CHECK(bench.pWindow->findChild<EProPlot*>()->isGridVisible());
	CHECK(Theme::getSelected()==Theme::DARK);
	const Pad::Ptr pSnare = bench.getSlot(0)->getPads()[Pad::SNARE];
	CHECK(bench.getValue("buffer_ms").toInt()!=30);
	CHECK(pSnare->flamCancelDuringRoll->get()!=12);
	bench.answer(true);
	CHECK_EQUAL(bench.getLastChange().toStdString(), "accepted");
	CHECK_EQUAL(bench.getValue("buffer_ms").toInt(), 30);
	CHECK_EQUAL(pSnare->flamCancelDuringRoll->get(), 12);

	// All the changes or none
	CHECK(bench.refuse("change_settings", QJsonObject{{"changes", QJsonObject{{"metronome.tempo", 1000}, {"metronome.volume_db", -20}}}, {"reason", "Test"}}).contains("400"));
	CHECK(bench.getValue("metronome.volume_db").toInt()!=-20);
	CHECK(bench.refuse("change_settings", QJsonObject{{"changes", QJsonObject{{"window.theme", "Pink"}}}, {"reason", "Test"}}).contains("Light"));
	CHECK(bench.refuse("change_settings", QJsonObject{{"changes", QJsonObject{{"buffer_ms", 30}}}, {"reason", "Test"}}).contains("already"));
	CHECK(bench.refuse("change_settings", QJsonObject{{"changes", QJsonObject{{"buffer_ms", 0}}}}).contains("reason"));
	CHECK(bench.use("change_settings", QJsonObject{{"changes", QJsonObject{{"metronome.pattern", "AB"}}}, {"reason", "Test"}})["display_and_metronome"].toString().contains("3 beats"));

	// Another slot, without asking
	CHECK(!bench.rExercises.isDirect());
	CHECK(bench.rExercises.setAssistant(true, true).isEmpty());
	CHECK(bench.use("change_settings", QJsonObject{{"changes", QJsonObject{{"yarg.folder", "//computer/share"}}}, {"reason", "Test"}})["state"].toString().startsWith("not done"));
	CHECK(bench.getValue("yarg.folder").toString().isEmpty());
	CHECK_EQUAL(bench.use("change_settings", QJsonObject{{"changes", QJsonObject{{"snare.flam.cancel_in_roll", 9}, {"buffer_ms", 0}}}, {"slot", "YARG Elite"}, {"reason", "Test"}})["state"].toString().toStdString(), "done at once");
	CHECK_EQUAL(bench.getSlot(1)->getPads()[Pad::SNARE]->flamCancelDuringRoll->get(), 9);
	CHECK_EQUAL(pSnare->flamCancelDuringRoll->get(), 12);
	CHECK_EQUAL(bench.getValue("buffer_ms").toInt(), 0);
	bench.use("configuration", QJsonObject{{"action", "undo"}});
	CHECK(bench.getSlot(1)->getPads()[Pad::SNARE]->flamCancelDuringRoll->get()!=9);
	bench.use("change_settings", QJsonObject{{"changes", QJsonObject{{"window.theme", "Same as the System"}, {"graph.lanes", true}}}, {"reason", "Test"}});
}

TEST(mcp, "all the application settings can be written again")
{
	// Each value is accepted by its own setting, and the limits are the ones of the controls
	ToolBench bench;
	QSettings().setValue("ExerciseAssistantDirect", true);
	const QJsonObject values = bench.use("list_settings")["application_values"].toObject();
	CHECK(values.size()>45);
	const QJsonArray settings = bench.use("list_settings", QJsonObject{{"filter", "."}})["settings"].toArray();
	for (const QJsonValue& setting : settings)
	{
		if (!setting["application"].toBool() || setting["key"].toString().startsWith("shortcuts") || setting["key"].toString()=="metronome.midi_clock" || setting["key"].toString()=="exercises.music_key" || setting["key"].toString()=="exercises.song_key") // Needs a song
		{
			continue;
		}
		const QString key = setting["key"].toString();
		QJsonValue other;
		if (setting["type"].toString()=="switch")
		{
			other = !setting["value"].toBool();
		}
		else if (setting.toObject().contains("maximum"))
		{
			other = setting["value"]==setting["maximum"] ? setting["minimum"] : setting["maximum"];
		}
		else if (setting.toObject().contains("choices"))
		{
			other = setting["choices"][setting["value"]==setting["choices"][0] ? 1 : 0];
		}
		else
		{
			continue;
		}
		for (const QJsonValue& value : {other, setting["value"]})
		{
			bench.use("change_settings", QJsonObject{{"changes", QJsonObject{{key, value}}}, {"reason", "Test"}});
			if (bench.getValue(key)!=value)
			{
				std::cerr << key.toStdString() << std::endl;
			}
			CHECK(bench.getValue(key)==value);
		}
	}
}

TEST(mcp, "the slots and the configuration")
{
	ToolBench bench;
	CHECK_EQUAL(bench.use("edit_slots", QJsonObject{{"action", "select"}, {"slot", "YARG Elite"}})["selected"].toString().toStdString(), "YARG Elite");
	CHECK_EQUAL(bench.getSelectedSlot(), 1);
	CHECK(bench.refuse("edit_slots", QJsonObject{{"action", "select"}, {"slot", "Unknown"}}).contains("Rock Band, YARG Elite"));
	CHECK_EQUAL(bench.use("edit_slots", QJsonObject{{"action", "add"}, {"template", "Rock Band"}, {"name", "Trial"}})["added"].toString().toStdString(), "Trial");
	CHECK_EQUAL(bench.use("edit_slots", QJsonObject{{"action", "copy"}, {"slot", "Rock Band"}, {"name", "Copy"}})["added"].toString().toStdString(), "Copy");
	CHECK_EQUAL(bench.pSlots->model()->rowCount(), 4);
	CHECK_EQUAL(bench.getSlot(1)->getName().toStdString(), "Copy");
	CHECK_EQUAL(bench.getSelectedSlot(), 2); // Still the same one
	bench.refuse("edit_slots", QJsonObject{{"action", "add"}, {"name", "Copy"}});

	bench.use("edit_slots", QJsonObject{{"action", "remove"}, {"slot", "Copy"}});
	CHECK_EQUAL(bench.pSlots->model()->rowCount(), 4);
	bench.answer(false);
	CHECK_EQUAL(bench.pSlots->model()->rowCount(), 4);
	bench.use("edit_slots", QJsonObject{{"action", "remove"}, {"slot", "Copy"}});
	bench.answer(true);
	CHECK_EQUAL(bench.pSlots->model()->rowCount(), 3);
	bench.use("edit_slots", QJsonObject{{"action", "rename"}, {"slot", "3"}, {"name", "Renamed"}});
	bench.answer(true);
	CHECK_EQUAL(bench.getSlot(2)->getName().toStdString(), "Renamed");
	bench.use("edit_slots", QJsonObject{{"action", "move"}, {"slot", "Renamed"}, {"position", 1}});
	bench.answer(true);
	CHECK_EQUAL(bench.getSlot(0)->getName().toStdString(), "Renamed");

	// Several changes wait, the user answers to each one
	QWidget* pGroup = bench.pWindow->findChild<QWidget*>("groupProposal");
	const int first = bench.use("change_settings", QJsonObject{{"changes", QJsonObject{{"snare.flam.cancel_in_roll", 21}}}, {"slot", "Renamed"}, {"reason", "First"}})["change_id"].toInt();
	const int second = bench.use("change_settings", QJsonObject{{"changes", QJsonObject{{"buffer_ms", 21}}}, {"reason", "Second"}})["change_id"].toInt();
	bench.use("edit_slots", QJsonObject{{"action", "remove"}, {"slot", "Renamed"}, {"reason", "Third"}});
	bench.use("change_settings", QJsonObject{{"changes", QJsonObject{{"snare.flam.cancel_in_roll", 22}}}, {"slot", "Renamed"}, {"reason", "Fourth"}});
	const int count = bench.use("get_state")["changes"].toArray().size();
	CHECK_EQUAL(bench.use("change_settings", QJsonObject{{"changes", QJsonObject{{"buffer_ms", 21}}}, {"reason", "Second"}})["change_id"].toInt(), second); // Same one
	CHECK_EQUAL(bench.use("get_state")["changes"].toArray().size(), count);
	CHECK(bench.pWindow->findChild<QLabel*>("labelProposal")->text().contains("First"));
	bench.use("open_exercise", QJsonObject{{"name", bench.use("list_exercises")["exercises"][0]}}); // Not lost
	CHECK(!pGroup->isHidden());
	CHECK_EQUAL(bench.use("cancel_change", QJsonObject{{"change_id", second}})["state"].toString().toStdString(), "cancelled");
	bench.refuse("cancel_change", QJsonObject{{"change_id", second}});
	bench.wait(700);
	bench.answer(true);
	CHECK_EQUAL(bench.getSlot(0)->getPads()[Pad::SNARE]->flamCancelDuringRoll->get(), 21);
	CHECK_EQUAL(bench.use("get_state")["changes"][count-4]["change_id"].toInt(), first);
	CHECK(bench.pWindow->findChild<QLabel*>("labelProposal")->text().contains("Third"));
	bench.answer(true); // Double click: too early
	CHECK_EQUAL(bench.pSlots->model()->rowCount(), 3);
	bench.wait(700);
	bench.answer(true);
	CHECK_EQUAL(bench.pSlots->model()->rowCount(), 2);
	bench.wait(700);
	onNextWindow([](QWidget* pDialog) {CHECK(qobject_cast<QMessageBox*>(pDialog)->text().contains("does not exist anymore"));});
	Test::isDialogExpected() = true;
	bench.answer(true);
	Test::isDialogExpected() = false;
	CHECK(bench.getLastChange().startsWith("accepted, but not done"));
	CHECK(pGroup->isHidden());
	bench.pWindow->findChild<QUndoStack*>()->undo();
	CHECK_EQUAL(bench.pSlots->model()->rowCount(), 3);

	// The files
	QTemporaryDir dir;
	const QString path = dir.filePath("new.epd");
	bench.use("configuration", QJsonObject{{"action", "save_as"}, {"path", path}});
	CHECK(QFile::exists(path));
	CHECK(bench.refuse("configuration", QJsonObject{{"action", "save_as"}, {"path", path}}).contains("already exists"));
	const QString copy = dir.filePath("copy.epd");
	CHECK_EQUAL(bench.use("configuration", QJsonObject{{"action", "save_copy"}, {"path", copy}})["current_configuration"].toString().toStdString(), path.toStdString());
	CHECK(QFile::exists(copy));
	for (const char* pWrong : {"new.epd", "//computer/share/new.epd", "\\\\computer\\share\\new.epd"})
	{
		CHECK(bench.refuse("configuration", QJsonObject{{"action", "save_as"}, {"path", pWrong}}).contains("on this computer"));
		CHECK(bench.refuse("open_exercise", QJsonObject{{"path", QString(pWrong).replace(".epd", ".ly")}}).contains("on this computer"));
	}
	CHECK(bench.refuse("configuration", QJsonObject{{"action", "save_as"}, {"path", dir.filePath("new.exe")}}).contains("epd"));
	bench.use("edit_slots", QJsonObject{{"action", "add"}, {"name", "Lost"}});

	// It always asks: there is no undo
	QSettings().setValue("ExerciseAssistantDirect", true);
	CHECK_EQUAL(bench.use("configuration", QJsonObject{{"action", "open"}, {"path", path}})["state"].toString().toStdString(), "waiting for the user");
	CHECK_EQUAL(bench.pSlots->model()->rowCount(), 4);
	bench.answer(true);
	CHECK_EQUAL(bench.pSlots->model()->rowCount(), 3);
	CHECK(bench.getSelectedSlot()>=0);
}

TEST(mcp, "a session is read and tried with other settings")
{
	QTemporaryDir recordings;
	const QString path = QDir(recordings.path()).filePath("evening.csv");
	{
		QFile file(path);
		CHECK(file.open(QIODevice::WriteOnly));
		file.write("time_ms,status,data1,data2\n");
		const auto write = [&file](int time, int status, int data1, int data2) {file.write(QString("%1,%2,%3,%4\n").arg(time).arg(status).arg(data1).arg(data2).toLatin1());};
		write(500, 0xB9, 4, 127-60);
		for (int i=0; i<10; ++i)
		{
			write(1000+i*500, 0x99, NOTE_HIHAT_EDGE, 100);
			write(1000+i*500, 0x99, inputNote(Pad::SNARE), 90);
			write(1040+i*500, 0x99, inputNote(Pad::SNARE), 20); // Double hit
			write(1100+i*500, 0x99, 56, 80); // Not in the drum kit
		}
		SongResult result;
		result.percent = 90;
		result.rightCount = 9;
		result.noteCount = 10;
		result.extraHitCount = 2;
		file.write("7000,249,0,0,Song\n7100,249,1,0,"+result.toString().toUtf8()+"\n7200,249,1,0,damaged\n");
	}
	ToolBench bench;
	QSettings().setValue("RecordingDir", recordings.path());
	const QJsonObject list = bench.use("list_sessions");
	CHECK_EQUAL(list["sessions"][0]["file"].toString().toStdString(), "evening.csv");

	const QJsonObject changes{{"hihat.position.enabled", true}, {"hihat.position.threshold", 100}, {"hihat.speed.enabled", false}, {"hihat.acceleration.enabled", false}, {"hihat.half_open.enabled", false}, {"hihat.accent.enabled", false}};
	QSettings().setValue("ExerciseAssistantDirect", true);
	bench.use("change_settings", QJsonObject{{"changes", changes}, {"reason", "Test"}});
	const QJsonObject summary = bench.use("read_session", QJsonObject{{"file", "evening.csv"}});
	CHECK_EQUAL(summary["pads"]["Snare"]["sent"].toInt(), 20);
	CHECK_EQUAL(summary["pads"]["Snare"]["shortest_interval_ms"].toInt(), 40);
	CHECK_EQUAL(summary["pads"]["Hi-hat"]["sent"].toInt(), 10);
	CHECK_EQUAL(summary["unknown_notes"]["56"].toInt(), 10);
	CHECK_EQUAL(summary["hits_for_each_10_s"][0].toInt(), 40);
	CHECK_EQUAL(summary["songs_and_sections"].toArray().size(), 2);
	CHECK_EQUAL(summary["songs_and_sections"][0]["song"].toString().toStdString(), "Song");
	CHECK_EQUAL(summary["songs_and_sections"][1]["result"]["extra_hits"].toInt(), 2);
	const QJsonArray cowbell({QJsonObject{{"trigger", "Cowbell"}, {"pad", "Ride"}, {"notes", QJsonArray({QJsonObject{{"note", 56}}})}}});
	CHECK_EQUAL(bench.use("try_on_session", QJsonObject{{"file", "evening.csv"}, {"triggers", cowbell}})["changed_count"].toInt(), 10);
	const QJsonArray hits = bench.use("read_session", QJsonObject{{"file", path}, {"content", "hits"}, {"pad", "Hi-hat"}, {"from_ms", 2000}, {"to_ms", 3000}})["hits"].toArray();
	CHECK_EQUAL(hits.size(), 3);
	CHECK_EQUAL(hits[0]["pedal"].toInt(), 60);
	CHECK(hits[0]["state"].toString().startsWith("closed"));
	CHECK_EQUAL(bench.use("read_session", QJsonObject{{"file", path}, {"content", "pedal"}})["ms_and_position"][0][1].toInt(), 60);

	// The snare is played by the first trigger
	const QJsonArray triggers = bench.use("get_kit")["triggers"].toArray();
	QString snare;
	for (const QJsonValue& trigger : triggers)
	{
		snare = trigger["pad"].toString()=="Snare" ? trigger["trigger"].toString() : snare;
	}
	const QJsonArray newTriggers({QJsonObject{{"trigger", snare}, {"mask_time_ms", 60}}});
	const QJsonObject trial = bench.use("try_on_session", QJsonObject{{"file", "evening.csv"}, {"changes", QJsonObject{{"hihat.position.threshold", 30}}}, {"triggers", newTriggers}});
	CHECK_EQUAL(trial["hits"].toInt(), 40);
	CHECK_EQUAL(trial["changed_count"].toInt(), 20); // 10 open hits and 10 double hits
	CHECK_EQUAL(trial["changed"]["Snare: Snare -> removed (mask time)"].toInt(), 10);
	CHECK(bench.getKit()->getTriggers().front().maskTime!=60);
	bench.refuse("try_on_session", QJsonObject{{"file", "evening.csv"}});

	// Another slot is compared with the selected one
	const QJsonObject other = bench.use("try_on_session", QJsonObject{{"file", "evening.csv"}, {"slot", "YARG Elite"}});
	CHECK(other["compared_with"].toString().endsWith("Rock Band") && other["slot"]=="YARG Elite");
	CHECK_EQUAL(bench.use("read_session", QJsonObject{{"file", "evening.csv"}, {"slot", "YARG Elite"}})["slot"].toString().toStdString(), "YARG Elite");

	// The double hits, each one with the hit before
	const QJsonArray doubles = bench.use("read_session", QJsonObject{{"file", "evening.csv"}, {"content", "hits"}, {"max_interval_ms", 41}})["hits"].toArray();
	CHECK_EQUAL(doubles.size(), 20);
	CHECK_EQUAL(doubles[1]["ms_after_previous"].toInt(), 40);
	CHECK_EQUAL(doubles[1]["velocity"].toInt(), 20);
	CHECK_EQUAL(summary["pads"]["Snare"]["short_intervals"]["30 to 49 ms"].toInt(), 10);
	CHECK(!summary["pads"]["Hi-hat"].toObject().contains("short_intervals"));

	// Several values at once: the pedal is at 60
	const auto scan = [](const QString& key, const QJsonArray& values, QJsonObject more=QJsonObject())
	{
		more["file"] = "evening.csv";
		more["scan_key"] = key;
		more["scan_values"] = values;
		return more;
	};
	const QJsonObject thresholds = bench.use("try_on_session", scan("hihat.position.threshold", QJsonArray({20, 50, 70, 100})));
	CHECK_EQUAL(thresholds["scan"].toArray().size(), 4);
	CHECK_EQUAL(thresholds["scan"][0]["changed_count"].toInt(), 10);
	CHECK_EQUAL(thresholds["scan"][1]["changed_count"].toInt(), 10);
	CHECK_EQUAL(thresholds["scan"][2]["changed_count"].toInt(), 0);
	CHECK_EQUAL(thresholds["scan"][3]["changed_count"].toInt(), 0); // Current value
	CHECK_EQUAL(thresholds["hits"].toInt(), 40);
	CHECK_EQUAL(thresholds["sent_now"].toInt(), 30);
	CHECK(!thresholds.contains("changed") && !thresholds.contains("note"));
	const QJsonObject masks = bench.use("try_on_session", scan("mask_time_ms", QJsonArray({0, 30, 60}), QJsonObject{{"scan_trigger", snare}, {"changes", QJsonObject{{"hihat.position.threshold", 30}}}}));
	CHECK_EQUAL(masks["changed_count"].toInt(), 10); // Only the changes, without the scan
	CHECK_EQUAL(masks["scan"][1]["sent"].toInt(), 30);
	CHECK_EQUAL(masks["scan"][2]["sent"].toInt(), 20);
	CHECK_EQUAL(masks["scan"][2]["changed"]["Snare: Snare -> removed (mask time)"].toInt(), 10);
	CHECK_EQUAL(bench.use("try_on_session", scan("buffer_ms", QJsonArray({0, 30})))["scan"].toArray().size(), 2);
	const QJsonObject minimums = bench.use("try_on_session", scan("minimum_velocity", QJsonArray({0, 20, 21}), QJsonObject{{"scan_trigger", snare}}));
	CHECK_EQUAL(minimums["scan"][1]["changed_count"].toInt(), 0);
	CHECK_EQUAL(minimums["scan"][2]["changed"]["Snare: Snare -> removed (minimum velocity)"].toInt(), 10);
	CHECK(bench.refuse("try_on_session", scan("mask_time_ms", QJsonArray({10}))).contains("scan_trigger"));
	CHECK(bench.refuse("try_on_session", scan("buffer_ms", QJsonArray({10}), QJsonObject{{"scan_trigger", snare}})).contains("mask_time_ms"));
	CHECK(bench.refuse("try_on_session", scan("mask_time_ms", QJsonArray({10}), QJsonObject{{"scan_trigger", "Unknown"}})).contains("Unknown"));
	CHECK(bench.refuse("try_on_session", scan("mask_time_ms", QJsonArray({900}), QJsonObject{{"scan_trigger", snare}})).contains("200"));
	CHECK(bench.refuse("try_on_session", scan("hihat.position.threshold", QJsonArray({20, 300}))).contains("127"));
	CHECK(bench.refuse("try_on_session", scan("unknown", QJsonArray({20}))).contains("unknown"));
	CHECK(bench.refuse("try_on_session", scan("buffer_ms", QJsonArray())).contains("together"));
	QJsonArray tooMany;
	for (int i=0; i<51; ++i) {tooMany.append(i);}
	CHECK(bench.refuse("try_on_session", scan("buffer_ms", tooMany)).contains("50"));
	bench.refuse("read_session", QJsonObject{{"file", "other.csv"}});
	bench.refuse("list_settings", QJsonObject{{"filter", "nothing"}});
	bench.refuse("read_session", QJsonObject{{"file", "../test.epd"}});

	// In the graph
	const QJsonObject opened = bench.use("open_session", QJsonObject{{"file", "evening.csv"}});
	CHECK_EQUAL(opened["hits"].toInt(), 40);
	CHECK_EQUAL(bench.use("get_state")["session_in_graph"].toString().toStdString(), "evening.csv");
	CHECK(!bench.use("get_state")["drum_kit_started"].toBool());
	CHECK_EQUAL(bench.use("read_session")["pads"]["Snare"]["sent"].toInt(), 20);
	bench.use("show_view", QJsonObject{{"from_ms", 1000}, {"to_ms", 3000}, {"tab", "timing"}});
	CHECK_EQUAL(bench.use("show_view")["graph_from_ms"].toInt(), 1000);
	const QwtScaleDiv& scale = bench.pWindow->findChild<EProPlot*>()->axisScaleDiv(QwtPlot::xBottom);
	CHECK_EQUAL(scale.interval().minValue(), 1000.);
	CHECK_EQUAL(scale.interval().maxValue(), 3000.);
	const QString copy = QDir(recordings.path()).filePath("copy.csv");
	bench.use("save_session", QJsonObject{{"path", copy}});
	CHECK(QFile::exists(copy));
	bench.refuse("save_session", QJsonObject{{"path", copy}});

	// The kit: always with the agreement
	const QJsonObject change{{"triggers", QJsonArray({QJsonObject{{"trigger", snare}, {"mask_time_ms", 60}}, QJsonObject{{"trigger", "Cowbell"}, {"pad", "Ride"}, {"notes", QJsonArray({QJsonObject{{"note", 56}, {"zone", "bell"}}})}}})},
			{"pads", QJsonArray({QJsonObject{{"pad", "Ride"}, {"output_note", 59}, {"color", "#123456"}}})}, {"reason", "Test"}};
	CHECK_EQUAL(bench.use("change_kit", change)["state"].toString().toStdString(), "waiting for the user");
	bench.answer(true);
	CHECK_EQUAL(bench.getLastChange().toStdString(), "accepted");
	const QJsonObject kit = bench.use("get_kit");
	CHECK_EQUAL(kit["triggers"].toArray().size(), triggers.size()+1);
	CHECK_EQUAL(kit["triggers"][int(triggers.size())]["notes"][0]["note"].toInt(), 56);
	CHECK_EQUAL(kit["triggers"][int(triggers.size())]["element"].toString().toStdString(), "Ride");
	CHECK(bench.refuse("change_kit", QJsonObject{{"triggers", QJsonArray({QJsonObject{{"trigger", snare}, {"element", "Triangle"}}})}, {"reason", "Test"}}).contains("Triangle"));
	bench.use("change_kit", QJsonObject{{"triggers", QJsonArray({QJsonObject{{"trigger", "Cowbell"}, {"pad", "Right Crash"}, {"element", "China"}, {"notes", QJsonArray({QJsonObject{{"note", 56}, {"zone", "cross-stick"}}})}}})}, {"reason", "Test"}});
	bench.answer(true);
	const QJsonValue changedTrigger = bench.use("get_kit")["triggers"][int(triggers.size())];
	CHECK_EQUAL((changedTrigger["element"].toString()+", "+changedTrigger["pad"].toString()+", "+changedTrigger["notes"][0]["zone"].toString()).toStdString(), "China, Right Crash, cross-stick");

	// The name and the pad can change the element, not the one which is chosen, and the user sees it
	const auto getElement = [&bench, &triggers]() {return bench.use("get_kit")["triggers"][int(triggers.size())]["element"].toString().toStdString();};
	const QLabel* pProposal = bench.pWindow->findChild<QLabel*>("labelProposal");
	bench.use("change_kit", QJsonObject{{"triggers", QJsonArray({QJsonObject{{"trigger", "Cowbell"}, {"element", "Crash"}, {"new_name", "Old China"}}})}, {"reason", "Test"}});
	bench.answer(true);
	CHECK_EQUAL(getElement(), "Crash");
	bench.use("change_kit", QJsonObject{{"triggers", QJsonArray({QJsonObject{{"trigger", "Old China"}, {"new_name", "Cowbell"}}})}, {"reason", "Test"}});
	bench.answer(true);
	bench.use("change_kit", QJsonObject{{"triggers", QJsonArray({QJsonObject{{"trigger", "Cowbell"}, {"pad", "Ride"}}})}, {"reason", "Test"}});
	CHECK(pProposal->text().contains("Cowbell: element"));
	bench.answer(true);
	CHECK_EQUAL(getElement(), "Ride");
	TriggerConfig saved;
	CHECK(saved.load(kit["triggers_file"].toString()).isEmpty());
	CHECK_EQUAL(int(saved.triggers.size()), int(triggers.size())+1);
	bench.wait(200); // The session in the graph uses it
	CHECK_EQUAL(bench.use("read_session")["pads"]["Snare"]["removed"]["mask time"].toInt(), 10);
	CHECK(bench.refuse("change_kit", QJsonObject{{"triggers", QJsonArray({QJsonObject{{"trigger", snare}, {"mask_time_ms", 900}}})}, {"reason", "Test"}}).contains("200"));
	CHECK(bench.refuse("change_kit", QJsonObject{{"pads", QJsonArray({QJsonObject{{"pad", "Ride"}, {"color", "red"}}})}, {"reason", "Test"}}).contains("color"));
	bench.use("change_kit", QJsonObject{{"remove_triggers", QJsonArray({"Cowbell"})}, {"reason", "Test"}});
	bench.answer(true);
	CHECK_EQUAL(bench.use("get_kit")["triggers"].toArray().size(), triggers.size());
	CHECK(bench.use("start_drum_kit")["started"].toBool());
	CHECK_EQUAL(bench.use("get_state")["session_in_graph"].toString().toStdString(), "live");
	bench.refuse("start_drum_kit", QJsonObject{{"midi_in", "nothing"}});
	CHECK(!bench.use("stop_drum_kit")["started"].toBool());
}

TEST(mcpfiles, "a waiting change is not done if something else has changed")
{
	ToolBench bench;
	const auto read = [](const QString& path) {QFile file(path); CHECK(file.open(QIODevice::ReadOnly)); return file.readAll();};
	const auto change = [&bench](int velocity)
	{
		QSettings().setValue("ExerciseAssistantDirect", true);
		bench.use("change_settings", QJsonObject{{"changes", QJsonObject{{"snare.flam.cancel_in_roll", velocity}}}, {"reason", "Test"}});
		QSettings().setValue("ExerciseAssistantDirect", false);
	};
	const auto acceptButRefused = [&bench](const QString& text)
	{
		int count = 0;
		onNextWindow([&](QWidget* pDialog) {++count; CHECK(qobject_cast<QMessageBox*>(pDialog)->text().contains(text));});
		Test::isDialogExpected() = true;
		bench.answer(true);
		Test::isDialogExpected() = false;
		CHECK_EQUAL(count, 1);
		const QJsonArray changes = bench.use("get_state")["changes"].toArray();
		CHECK(std::any_of(changes.begin(), changes.end(), [&text](const QJsonValue& state) {return state["state"].toString().startsWith("accepted, but not done") && state["state"].toString().contains(text);}));
		bench.wait(700);
	};
	const auto pVelocity = bench.getSlot(0)->getPads()[Pad::SNARE]->flamCancelDuringRoll;
	QUndoStack* pStack = bench.pWindow->findChild<QUndoStack*>();

	// Same index and same text, but another command
	change(9);
	const int index = pStack->index();
	bench.use("configuration", QJsonObject{{"action", "undo"}});
	pStack->undo();
	change(14);
	CHECK_EQUAL(pStack->index(), index);
	acceptButRefused("changed meanwhile");
	CHECK_EQUAL(pVelocity->get(), 14);

	pStack->undo();
	bench.use("configuration", QJsonObject{{"action", "redo"}});
	bench.answer(true);
	CHECK_EQUAL(bench.getLastChange().toStdString(), "accepted");
	CHECK_EQUAL(pVelocity->get(), 14);
	bench.wait(700);

	// The slots of another configuration must not replace the ones of this file
	QTemporaryDir dir;
	const QString first = bench.use("get_state")["configuration_file"].toString();
	CHECK(QFileInfo(first).isFile());
	const QByteArray before = read(first);
	bench.use("configuration", QJsonObject{{"action", "save"}});
	bench.use("configuration", QJsonObject{{"action", "save_as"}, {"path", dir.filePath("second.epd")}});
	acceptButRefused("Another configuration");
	CHECK(read(first)==before);
	CHECK(bench.use("get_state")["configuration_file"].toString().endsWith("second.epd"));
	bench.use("configuration", QJsonObject{{"action", "save"}});
	bench.answer(true);
	CHECK_EQUAL(bench.getLastChange().toStdString(), "accepted");
	bench.wait(700);

	// The files which can't be written or read
	const QString tooLong = dir.filePath(QString(300, 'a')+".epd");
	for (const char* pAction : {"save_as", "save_copy"})
	{
		CHECK(bench.refuse("configuration", QJsonObject{{"action", pAction}, {"path", tooLong}}).contains("is not saved"));
	}
	CHECK(bench.use("get_state")["configuration_file"].toString().endsWith("second.epd"));
	const QString second = dir.filePath("second.epd");
	CHECK(QFile::setPermissions(second, QFileDevice::ReadOwner|QFileDevice::ReadUser));
	bench.use("configuration", QJsonObject{{"action", "save"}});
	acceptButRefused("is not saved");
	CHECK(QFile::setPermissions(second, QFileDevice::ReadOwner|QFileDevice::ReadUser|QFileDevice::WriteOwner|QFileDevice::WriteUser));
	const QString damaged = dir.filePath("damaged.epd");
	{
		QFile file(damaged);
		CHECK(file.open(QIODevice::WriteOnly) && file.write(read(second).left(2000))==2000);
	}
	bench.use("configuration", QJsonObject{{"action", "open"}, {"path", damaged}});
	acceptButRefused("is not opened");
	CHECK_EQUAL(bench.pSlots->model()->rowCount(), 2); // Nothing is lost
	CHECK_EQUAL(bench.getSlot(0)->getPads()[Pad::SNARE]->flamCancelDuringRoll->get(), 14);
	CHECK(bench.use("get_state")["configuration_file"].toString().endsWith("second.epd"));
}

TEST(mcpfiles, "the changes of the drum kit are in the files")
{
	ToolBench bench;
	const QString kitFile = bench.use("get_kit")["kit_file"].toString();
	const QString triggersFile = bench.use("get_kit")["triggers_file"].toString();
	const auto getSnareNote = [](const DrumKitMidiMap& kit)
	{
		const DrumKitMidiMap::Description::Pads& pads = kit.getDescription().pads;
		return std::find_if(pads.begin(), pads.end(), [](const Pad::MidiDescription& pad) {return pad.type==Pad::SNARE;})->outputNote;
	};
	const auto readTriggers = [&triggersFile]() {TriggerConfig config; CHECK(config.load(triggersFile).isEmpty()); return config;};

	// The empty arguments are like missing ones
	const QJsonObject change{{"pads", QJsonArray({QJsonObject{{"pad", "Snare"}, {"output_note", 40}}})}, {"save_kit_as", ""}, {"save_triggers_as", ""}, {"open_kit", ""}, {"open_triggers", ""}, {"reason", "Test"}};
	CHECK(getSnareNote(*Settings().getDrumKitMidiMap())!=40);
	bench.use("change_kit", change);
	bench.answer(true);
	CHECK_EQUAL(bench.getLastChange().toStdString(), "accepted");
	CHECK_EQUAL(getSnareNote(*Settings().getDrumKitMidiMap()), 40); // Read again, as at the next start
	CHECK_EQUAL(bench.use("get_kit")["kit_file"].toString().toStdString(), kitFile.toStdString());
	CHECK_EQUAL(bench.use("get_kit")["triggers_file"].toString().toStdString(), triggersFile.toStdString());
	bench.wait(700);

	// A note is for one trigger only
	const auto getTrigger = [](const QString& name, int note, const QString& pad="Left Crash") {return QJsonObject{{"trigger", name}, {"pad", pad}, {"notes", QJsonArray({QJsonObject{{"note", note}}})}};};
	QString snare;
	for (const QJsonValue& trigger : bench.use("get_kit")["triggers"].toArray())
	{
		snare = trigger["pad"].toString()=="Snare" ? trigger["trigger"].toString() : snare;
	}
	const QString& conflict = bench.refuse("change_kit", QJsonObject{{"triggers", QJsonArray({getTrigger("Splash", inputNote(Pad::SNARE))})}, {"reason", "Test"}});
	CHECK(conflict.contains(QString::number(inputNote(Pad::SNARE))) && conflict.contains("Splash") && conflict.contains(snare));
	bench.refuse("change_kit", QJsonObject{{"triggers", QJsonArray({getTrigger("Splash", 56), getTrigger("Bell", 56)})}, {"reason", "Test"}});
	bench.use("change_kit", QJsonObject{{"triggers", QJsonArray({getTrigger("Splash", inputNote(Pad::SNARE)), getTrigger(snare, 57, "Snare")})}, {"reason", "The note moves"}});
	bench.answer(false);
	bench.wait(700);

	// The file can't be written: nothing changes
	const TriggerConfig before = readTriggers();
	CHECK(QFile::setPermissions(kitFile, QFileDevice::ReadOwner|QFileDevice::ReadUser));
	bench.use("change_kit", QJsonObject{{"triggers", QJsonArray({getTrigger("Splash", 56)})}, {"pads", QJsonArray({QJsonObject{{"pad", "Snare"}, {"output_note", 41}}})}, {"reason", "Test"}});
	onNextWindow([](QWidget* pDialog) {CHECK(qobject_cast<QMessageBox*>(pDialog)->text().contains("is not saved"));});
	Test::isDialogExpected() = true;
	bench.answer(true);
	Test::isDialogExpected() = false;
	CHECK(QFile::setPermissions(kitFile, QFileDevice::ReadOwner|QFileDevice::ReadUser|QFileDevice::WriteOwner|QFileDevice::WriteUser));
	CHECK(bench.getLastChange().startsWith("accepted, but not done"));
	CHECK(readTriggers().toXml()==before.toXml());
	for (const QJsonValue& pad : bench.use("get_kit")["pads"].toArray())
	{
		CHECK(pad["pad"].toString()!="Snare" || pad["output_note"].toInt()==40);
	}
	CHECK_EQUAL(bench.use("get_kit")["kit_file"].toString().toStdString(), kitFile.toStdString());
	CHECK_EQUAL(bench.use("get_kit")["triggers_file"].toString().toStdString(), triggersFile.toStdString());
	bench.wait(700);

	// Another kit keeps the triggers
	QTemporaryDir dir;
	const QString other = dir.filePath("other.kit");
	CHECK(QFile::copy(kitFile, other));
	bench.use("change_kit", QJsonObject{{"pads", QJsonArray({QJsonObject{{"pad", "Snare"}, {"output_note", 42}}})}, {"triggers", QJsonArray({getTrigger("Splash", 56)})}, {"reason", "Test"}});
	bench.answer(true);
	bench.wait(700);
	bench.use("change_kit", QJsonObject{{"open_kit", other}, {"reason", "Test"}});
	bench.answer(true);
	CHECK_EQUAL(bench.getLastChange().toStdString(), "accepted");
	const QJsonObject opened = bench.use("get_kit");
	CHECK_EQUAL(opened["kit_file"].toString().toStdString(), other.toStdString());
	CHECK_EQUAL(opened["triggers"].toArray().last()["trigger"].toString().toStdString(), "Splash");
	CHECK_EQUAL(getSnareNote(*Settings().getDrumKitMidiMap()), 40);
}

TEST(mcpfiles, "the notes which are not in the drum kit are not double hits")
{
	QTemporaryDir recordings;
	{
		QFile file(QDir(recordings.path()).filePath("other kit.csv"));
		CHECK(file.open(QIODevice::WriteOnly));
		file.write("time_ms,status,data1,data2\n1000,153,56,90\n1000,153,57,90\n2000,153,56,90\n2020,153,57,90\n3000,153,56,90\n3030,153,56,20\n");
	}
	ToolBench bench;
	QSettings().setValue("RecordingDir", recordings.path());
	const QJsonArray hits = bench.use("read_session", QJsonObject{{"file", "other kit.csv"}, {"content", "hits"}, {"max_interval_ms", 40}})["hits"].toArray();
	CHECK_EQUAL(hits.size(), 2);
	CHECK_EQUAL(hits[0]["ms"].toInt(), 3000);
	CHECK_EQUAL(hits[1]["ms_after_previous"].toInt(), 30);
}

namespace
{
	QByteArray readFile(const QString& path)
	{
		QFile file(path);
		CHECK(file.open(QIODevice::ReadOnly));
		return file.readAll();
	}

	void replaceFile(const QString& path, const QByteArray& content)
	{
		QFile file(path);
		CHECK(file.open(QIODevice::WriteOnly) && file.write(content)==content.size());
	}

	/// Command Open of the menu
	void openConfiguration(WindowBench& bench, const QString& path, bool bError)
	{
		Test::isDialogExpected() = true;
		int errorCount = 0;
		onNextWindow([&](QWidget* pDialog)
		{
			QLineEdit* pEdit = pDialog->findChild<QLineEdit*>("fileNameEdit");
			CHECK(pEdit!=nullptr);
			if (pEdit)
			{
				pEdit->setText(QDir::toNativeSeparators(path));
				if (bError)
				{
					onNextWindow([&](QWidget* pBox) {errorCount += qobject_cast<QMessageBox*>(pBox) ? 1 : 0;});
				}
				static_cast<QDialog*>(pDialog)->accept();
			}
		});
		CHECK(QMetaObject::invokeMethod(bench.pWindow.get(), "on_actionOpen_triggered"));
		Test::isDialogExpected() = false;
		CHECK_EQUAL(errorCount, int(bError));
	}

	QStringList getSlotNames(const WindowBench& bench)
	{
		QStringList names;
		for (int i=0; i<bench.pSlots->model()->rowCount(); ++i) {names << bench.pSlots->model()->index(i, 0).data().toString();}
		return names;
	}
}

TEST(mcpfiles, "a damaged configuration does not replace the current one")
{
	WindowBench bench;
	QTemporaryDir dir;
	const QString good = QSettings().value("UserSettingsFile").toString();
	CHECK(QMetaObject::invokeMethod(bench.pWindow.get(), "on_actionSave_triggered"));
	const QByteArray content = readFile(good);
	const QStringList names = getSlotNames(bench);
	CHECK_EQUAL(int(names.size()), 2);
	bench.pSlots->setCurrentIndex(bench.pSlots->model()->index(1, 0));
	const QString damaged = dir.filePath("damaged.epd");
	for (const QByteArray& bytes : {QByteArray(), QByteArray("abc"), content.left(content.size()/2)})
	{
		replaceFile(damaged, bytes);
		openConfiguration(bench, damaged, true);
		CHECK(getSlotNames(bench)==names);
		CHECK_EQUAL(bench.getSelectedSlot(), 1);
		CHECK_EQUAL(QSettings().value("UserSettingsFile").toString().toStdString(), good.toStdString());
		CHECK(QMetaObject::invokeMethod(bench.pWindow.get(), "on_actionSave_triggered"));
		CHECK(readFile(good)==content);
		CHECK(readFile(damaged)==bytes);
	}
}

TEST(mcpfiles, "another configuration: its slots only, never none")
{
	WindowBench bench;
	QTemporaryDir dir;
	QUndoStack* pStack = bench.pWindow->findChild<QUndoStack*>();
	const QStringList names = getSlotNames(bench);
	const QString copy = dir.filePath("copy.epd");
	CHECK(QFile::copy(QSettings().value("UserSettingsFile").toString(), copy));

	// The changes of the old slots can't be undone in the new ones
	bench.pSlots->setCurrentIndex(bench.pSlots->model()->index(0, 0));
	QMetaObject::invokeMethod(bench.pSlots, "onRemoveSlot");
	CHECK_EQUAL(int(getSlotNames(bench).size()), 1);
	CHECK(pStack->canUndo());
	openConfiguration(bench, copy, false);
	CHECK(getSlotNames(bench)==names);
	CHECK(!pStack->canUndo() && !pStack->canRedo());
	pStack->undo();
	CHECK(getSlotNames(bench)==names);

	// The last slot stays
	for (int i=0; i<4; ++i)
	{
		bench.pSlots->setCurrentIndex(bench.pSlots->model()->index(0, 0));
		QMetaObject::invokeMethod(bench.pSlots, "onRemoveSlot");
		bench.wait(5);
	}
	CHECK_EQUAL(int(getSlotNames(bench).size()), 1);
	CHECK_EQUAL(bench.getSelectedSlot(), 0);
	CHECK(!bench.pSlots->model()->index(-1, 0).isValid());
	CHECK(!bench.pSlots->model()->data(QModelIndex()).isValid());

	// A file without any slot, saved by an older version after an error
	const QString empty = dir.filePath("empty.epd");
	{
		std::ofstream ofs(empty.toStdString().c_str());
		boost::archive::xml_oarchive oa(ofs);
		const UserSettings _userSettings;
		oa << BOOST_SERIALIZATION_NVP(_userSettings);
	}
	openConfiguration(bench, empty, false);
	CHECK_EQUAL(getSlotNames(bench).join(',').toStdString(), std::string("default"));
	CHECK_EQUAL(bench.getSelectedSlot(), 0);
	bench.send(0x99, inputNote(Pad::SNARE), 100);
	CHECK_EQUAL(int(bench.takeNotes().size()), 1);
	bench.clickOnRun("Running");
}

TEST(mcpfiles, "names of the files with accents")
{
	WindowBench bench;
	QTemporaryDir dir;
	const QString first = QSettings().value("UserSettingsFile").toString();
	const QString accent = QString("%1t%1 ").arg(QChar(0xE9))+QChar(0x65E5)+QChar(0xD83E)+QChar(0xDD41); // Also a letter of Japan and an emoji
	const QString slotsPath = dir.filePath(accent+".epd");
	const QString kitPath = dir.filePath(accent+".kit");
	CHECK(QFile::copy(first, slotsPath));
	openConfiguration(bench, slotsPath, false);
	CHECK(bench.pWindow->windowTitle().contains(accent));
	QMetaObject::invokeMethod(bench.pSlots, "onRemoveSlot");
	CHECK(QMetaObject::invokeMethod(bench.pWindow.get(), "on_actionSave_triggered"));
	CHECK(readFile(slotsPath)!=readFile(first));
	{
		Settings settings;
		settings.saveDrumKitMidiMap(kitPath.toStdString());
		CHECK_EQUAL(QString::fromStdString(settings.getDrumKitConfigPath().generic_string()).toUtf8().toHex().toStdString(), kitPath.toUtf8().toHex().toStdString());
	}
	CHECK_EQUAL(QDir(dir.path()).entryList(QDir::Files).join('|').toUtf8().toHex().toStdString(), (accent+".epd|"+accent+".kit").toUtf8().toHex().toStdString());

	// They are read at the next start
	const auto restart = [&]()
	{
		bench.pWindow.reset();
		bench.pWindow.reset(new MainWindow());
		bench.pSlots = bench.pWindow->findChild<SlotListView*>();
		CHECK_EQUAL(int(getSlotNames(bench).size()), 1);
		CHECK(bench.pWindow->windowTitle().contains(accent));
	};
	restart();

	// Written under another name by an older version
	const QString simple = QString("%1.epd").arg(QChar(0xE9));
	const QString wrong = QString::fromLocal8Bit(simple.toUtf8());
	if (wrong!=simple)
	{
		CHECK(QFile::rename(slotsPath, dir.filePath(wrong)));
		QSettings().setValue("UserSettingsFile", dir.filePath(simple));
		bench.pWindow.reset();
		{
			Settings settings;
		}
		CHECK(QFile::exists(dir.filePath(simple)) && !QFile::exists(dir.filePath(wrong)));
	}
}

TEST(mcpfiles, "a damaged drum kit does not stop eProDrums")
{
	WindowBench bench;
	const QString kitPath = QSettings().value("DrumKitConfigFile").toString();
	const QByteArray content = readFile(kitPath);
	CHECK(content.size()>1000);
	bench.pWindow.reset();
	for (const QByteArray& bytes : {QByteArray(), QByteArray("abc"), content.left(content.size()/2)})
	{
		replaceFile(kitPath, bytes);
		QSettings().setValue("DrumKitConfigFile", kitPath);
		int errorCount = 0;
		onNextWindow([&](QWidget* pDialog) {errorCount += qobject_cast<QMessageBox*>(pDialog) ? 1 : 0;});
		Test::isDialogExpected() = true;
		bench.pWindow.reset(new MainWindow());
		Test::isDialogExpected() = false;
		CHECK_EQUAL(errorCount, 1);
		CHECK(readFile(kitPath)==bytes); // Maybe the user can repair it
		CHECK(QSettings().value("DrumKitConfigFile").toString().isEmpty());
		bench.pWindow.reset();
	}

	// Another one is opened: the current drum kit stays
	replaceFile(kitPath, content);
	QTemporaryDir dir;
	const QString damaged = dir.filePath("damaged.kit");
	replaceFile(damaged, "abc");
	QSettings().setValue("DrumKitConfigFile", kitPath);
	Settings settings;
	const size_t triggerCount = settings.getDrumKitMidiMap()->getTriggers().size();
	onNextWindow([](QWidget*) {});
	Test::isDialogExpected() = true;
	settings.loadDrumKitMidiMap(damaged.toStdString());
	Test::isDialogExpected() = false;
	CHECK_EQUAL(settings.getDrumKitMidiMap()->getTriggers().size(), triggerCount);
	CHECK_EQUAL(QSettings().value("DrumKitConfigFile").toString().toStdString(), kitPath.toStdString());
}

TEST(mcpfiles, "the server starts when all the tools are ready")
{
	WindowBench bench;
	bench.pWindow.reset();
	QTemporaryDir dir;
	const QString damaged = dir.filePath("damaged.epd");
	{
		QFile file(damaged);
		CHECK(file.open(QIODevice::WriteOnly) && file.write("damaged")>0);
	}
	{
		Settings settings;
		settings.setUserSettingsFile(damaged.toStdString());
		settings.getQSettings()->sync();
	}
	bool bFree = false; // Maybe eProDrums is running on this computer
	{
		QTcpServer server;
		bFree = server.listen(QHostAddress::LocalHost, McpServer::DEFAULT_PORT);
	}
	QSettings().setValue("ExerciseAssistant", true);
	int count = 0;
	onNextWindow([&](QWidget* pDialog)
	{
		++count;
		Exercises* pExercises = pDialog->parent()->findChild<Exercises*>();
		CHECK(pExercises && !pExercises->getServer().isRunning());
	});
	Test::isDialogExpected() = true;
	bench.pWindow.reset(new MainWindow());
	Test::isDialogExpected() = false;
	QSettings().remove("ExerciseAssistant");
	CHECK_EQUAL(count, 1);
	McpServer& rServer = bench.pWindow->findChild<Exercises*>()->getServer();
	CHECK_EQUAL(rServer.isRunning(), bFree);
	if (bFree)
	{
		CHECK_EQUAL(McpClient(rServer.getAddress()).call("tools/list")["result"]["tools"].toArray().size(), 72);
	}
}

TEST(exercisewindow, "the lists of eProDrums")
{
	const auto getTitle = [](WindowBench& bench) {return bench.pWindow->findChild<QLabel*>("labelList")->text().toStdString();};
	{
		WindowBench bench;
		Exercises& rExercises = *bench.pWindow->findChild<Exercises*>();
		const QList<QAction*> lists = bench.pWindow->findChild<QMenu*>("menuProvidedLists")->actions();
		CHECK_EQUAL(int(lists.size()), 4);
		lists[2]->trigger(); // No question: nothing has changed
		CHECK_EQUAL(getTitle(bench), "Rock and metal");
		CHECK(bench.pWindow->findChild<QPlainTextEdit*>("editDescription")->toPlainText().contains("blast beat"));
		CHECK(!rExercises.isListModified() && rExercises.getListPath().isEmpty());
		CHECK(rExercises.select(findId(rExercises.getList(), "Punk: fast beat")).isEmpty());
	}

	// The next version has more exercises: they are added, except if the user has changed the list
	const QString copyPath = QSettings().value("ExerciseList/Copy").toString();
	const auto removeOne = [&copyPath]()
	{
		ExerciseList list;
		CHECK(list.read(copyPath).isEmpty());
		ExerciseList::Nodes removed;
		list.remove(findId(list, "Punk: fast beat"), removed);
		CHECK_EQUAL(int(removed.size()), 1);
		CHECK(list.write(copyPath).isEmpty());
	};
	for (bool bModified : {false, true})
	{
		removeOne();
		QSettings().setValue("ExerciseList/Modified", bModified);
		WindowBench bench(QKeySequence(), false, false, true);
		const ExerciseList& list = bench.pWindow->findChild<Exercises*>()->getList();
		CHECK_EQUAL(getTitle(bench), bModified ? "Rock and metal *" : "Rock and metal");
		CHECK_EQUAL(findId(list, "Punk: fast beat")!=-1, !bModified);
		CHECK_EQUAL(int(list.getRoot().children.size()), 5);
	}
}

TEST(mcpfiles, "an assistant organizes the exercises")
{
	QTemporaryDir dir;
	ToolBench bench;
	const ExerciseList& list = bench.rExercises.getList();
	const auto edit = [&bench](const QString& action, QJsonObject arguments) {arguments["action"] = action; return bench.use("edit_exercise_pack", arguments);};
	bench.use("exercise_pack_file", {{"action", "new"}});
	edit("add_provided", {{"name", "Drum lessons"}});
	CHECK_EQUAL(toText(list.getRoot()).substr(0, 27), "Drum lessons[Check your kit");
	CHECK_EQUAL(edit("describe", {{"description", "Goal: ghost notes"}})["state"].toString().toStdString(), "done");
	const int folder = edit("add_folder", {{"name", "Warm-up"}, {"position", 1}})["id"].toInt();
	const int inside = edit("add_folder", {{"name", "Slow"}, {"folder", folder}})["id"].toInt();
	const int ghosts = findId(list, "Ghost notes");
	const int rolls = findId(list, "Rolls");
	edit("move", {{"id", ghosts}, {"folder", folder}});
	edit("move", {{"id", rolls}, {"folder", folder}});
	CHECK_EQUAL(toText(*list.find(folder)), "Slow[], Ghost notes, Rolls");
	edit("move", {{"id", inside}, {"folder", folder}, {"position", 2}});
	CHECK_EQUAL(toText(*list.find(folder)), "Ghost notes, Slow[], Rolls");
	edit("move", {{"id", rolls}, {"folder", folder}, {"position", 1}});
	CHECK_EQUAL(toText(*list.find(folder)), "Rolls, Ghost notes, Slow[]");
	edit("rename", {{"id", rolls}, {"name", "Rolls at 80"}});
	CHECK_EQUAL(bench.use("open_exercise", {{"id", rolls}})["title"].toString().toStdString(), "Rolls");

	const QJsonObject content = bench.use("list_exercises");
	CHECK_EQUAL(content["tree"][0]["folder"].toString().toStdString(), "Warm-up");
	CHECK_EQUAL(content["tree"][0]["items"][0]["exercise"].toString().toStdString(), "Rolls at 80");
	CHECK_EQUAL(content["selected_id"].toInt(), rolls);
	CHECK_EQUAL(content["description"].toString().toStdString(), "Goal: ghost notes");
	CHECK(bench.use("get_state")["exercise_pack"]["not_saved_in_file"].toBool());

	for (const QJsonObject& wrong : {QJsonObject{{"action", "move"}, {"id", folder}, {"folder", inside}}, QJsonObject{{"action", "move"}, {"id", 0}, {"folder", folder}},
			QJsonObject{{"action", "rename"}, {"id", rolls}}, QJsonObject{{"action", "add_folder"}, {"name", "x"}, {"folder", rolls}}, QJsonObject{{"action", "remove"}, {"id", 999999}},
			QJsonObject{{"action", "add_provided"}}, QJsonObject{{"action", "add_provided"}, {"name", "Drum lessons"}}, QJsonObject{{"action", "draw_again"}, {"id", rolls}}, QJsonObject{{"action", "other"}}})
	{
		CHECK(!bench.refuse("edit_exercise_pack", wrong).isEmpty());
	}

	// What can be lost needs a click, even if all the changes are accepted
	QSettings().setValue("ExerciseAssistantDirect", true);
	edit("describe", {{"description", "Other"}});
	CHECK_EQUAL(list.description.toStdString(), "Goal: ghost notes");
	bench.answer(true);
	CHECK_EQUAL(list.description.toStdString(), "Other");
	edit("remove", {{"id", folder}});
	CHECK(list.find(folder)!=nullptr);
	bench.answer(true);
	CHECK(list.find(folder)==nullptr && list.find(rolls)==nullptr);
	const size_t count = list.getExercises().size();
	edit("add_provided", {{"name", "Drum lessons"}});
	CHECK_EQUAL(int(list.getExercises().size()), int(count)+2);

	const auto useFile = [&bench](const QString& action, const QString& path) {return bench.use("exercise_pack_file", {{"action", action}, {"path", path}});};
	const QString path = dir.filePath("Assistant.exercisepack");
	bench.refuse("exercise_pack_file", {{"action", "save"}});
	bench.refuse("exercise_pack_file", {{"action", "save_as"}, {"path", dir.filePath("Assistant.txt")}});
	CHECK_EQUAL(useFile("save_as", path)["state"].toString().toStdString(), "done");
	bench.refuse("exercise_pack_file", {{"action", "save_as"}, {"path", path}}); // Nothing is replaced
	useFile("new", QString()); // Everything is in the file
	CHECK_EQUAL(int(list.getExercises().size()), 0);
	useFile("open", path);
	CHECK_EQUAL(list.description.toStdString(), "Other");
	edit("add_folder", {{"name", "New"}});
	useFile("new", QString());
	CHECK(!list.getRoot().children.empty());
	bench.answer(false);
	CHECK(!list.getRoot().children.empty());
	useFile("save", QString());
	CHECK(bench.rExercises.isListModified());
	bench.answer(true);
	CHECK(!bench.rExercises.isListModified());
	bench.refuse("exercise_pack_file", {{"action", "open"}, {"path", "//server/share/x.exercisepack"}});

	// The lists of eProDrums
	const QJsonArray provided = bench.use("list_exercises")["provided_packs"].toArray();
	CHECK_EQUAL(int(provided.size()), 4);
	bench.refuse("exercise_pack_file", {{"action", "open_provided"}, {"name", "Other"}});
	bench.use("exercise_pack_file", {{"action", "open_provided"}, {"name", provided[3]}});
	CHECK_EQUAL(bench.use("list_exercises")["title"].toString().toStdString(), "Double pedal");

	// The result of an exercise which is being played is not lost
	FakeAudioOutput::Installer installer;
	useFile("open", path);
	CHECK_EQUAL(bench.use("open_exercise", {{"name", "One foot, one hand"}})["exercise_state"].toString().toStdString(), "ready, not played"); // After its drawing
	bench.use("open_exercise", {{"name", "Rolls"}});
	bench.use("play_exercise");
	bench.refuse("exercise_pack_file", {{"action", "new"}});
	CHECK(!list.getRoot().children.empty());
	bench.rExercises.getPlayer().stop();
}

TEST(mcpwindow, "the exercises, the windows, the images and the help")
{
	ToolBench bench;
	const QJsonArray names = bench.use("list_exercises")["exercises"].toArray();
	CHECK_EQUAL(names.size(), 76);
	CHECK(bench.refuse("play_exercise").contains("show_exercise"));
	bench.use("open_exercise", QJsonObject{{"name", names[1]}});
	CHECK_EQUAL(bench.use("get_state")["center"].toString().toStdString(), "score");
	CHECK(bench.use("play_exercise", QJsonObject{{"tempo", 100}, {"times", 2}})["playing"].toBool());
	CHECK_EQUAL(bench.use("get_state")["exercise_state"].toString().toStdString(), "playing");
	CHECK(bench.refuse("change_settings", QJsonObject{{"changes", QJsonObject{{"metronome.tempo", 90}}}, {"reason", "Test"}}).contains("playing"));
	CHECK(bench.use("stop_exercise")["exercise_state"].toString()!="playing");
	CHECK(bench.use("metronome", QJsonObject{{"action", "start"}})["playing"].toBool());
	CHECK(!bench.use("metronome", QJsonObject{{"action", "stop"}})["playing"].toBool());
	bench.refuse("metronome", QJsonObject{{"action", "use_song"}});
	bench.refuse("metronome", QJsonObject{{"action", "use_my_average"}});
	CHECK_EQUAL(bench.use("get_timing", QJsonObject{{"clear", true}})["all"]["hits"].toInt(), 0);

	// The user must answer in the window: only what changes nothing can be used
	Test::isDialogExpected() = true;
	int count = 0;
	onNextWindow([&](QWidget* pDialog)
	{
		++count;
		CHECK_EQUAL(pDialog->findChild<QStackedWidget*>("stackedWidget")->currentIndex(), int(SettingsDlg::SETTING_YARG));
		CHECK(!bench.use("get_state")["open_window"].toString().isEmpty());
		CHECK(bench.refuse("metronome", QJsonObject{{"action", "start"}}).contains("is open"));
	});
	bench.use("open_window", QJsonObject{{"window", "settings_yarg"}});
	bench.wait(400);
	onNextWindow([&](QWidget* pDialog) {count += qobject_cast<QMessageBox*>(pDialog) ? 0 : 1;});
	bench.use("open_window", QJsonObject{{"window", "learn_flams"}, {"pad", "Snare"}});
	bench.wait(400);
	CHECK_EQUAL(count, 2);
	CHECK(!QApplication::activeModalWidget());
	Test::isDialogExpected() = false;
	bench.refuse("open_window", QJsonObject{{"window", "learn_flams"}});
	bench.refuse("open_window", QJsonObject{{"window", "unknown"}});

	// The image is not in the text
	const QJsonObject image = bench.client.call("tools/call", QJsonObject{{"name", "take_screenshot"}, {"arguments", QJsonObject()}})["result"].toObject();
	CHECK_EQUAL(image["content"].toArray().size(), 2);
	CHECK_EQUAL(image["content"][1]["type"].toString().toStdString(), "image");
	const QImage picture = QImage::fromData(QByteArray::fromBase64(image["content"][1]["data"].toString().toLatin1()));
	CHECK(picture.width()>1000 && !image["content"][0]["text"].toString().contains("image_png"));
	bench.refuse("take_screenshot", QJsonObject{{"part", "open_window"}});
	bench.use("show_view", QJsonObject{{"tab", "logs"}});
	CHECK(bench.use("take_screenshot", QJsonObject{{"part", "logs"}})["width"].toInt()>0);
	CHECK(bench.use("read_log").contains("lines"));
	bench.use("show_view", QJsonObject{{"default_layout", true}, {"center", "graph"}});

	// The score on the full screen
	CHECK(bench.use("show_view", QJsonObject{{"full_screen", true}})["full_screen"].toBool());
	CHECK(bench.use("get_state")["full_screen"].toBool());
	const auto isScreenshotOf = [&bench](const QWidget* pWidget, bool bFullScreen)
	{
		const QJsonObject& screenshot = bench.use("take_screenshot");
		const double ratio = double(pWidget->height())/pWidget->width();
		return screenshot["full_screen"].toBool()==bFullScreen && std::abs(screenshot["height"].toDouble()/screenshot["width"].toDouble()-ratio)<0.005;
	};
	ScoreWindow* pScoreWindow = bench.pWindow->findChild<ScoreWindow*>();
	CHECK(pScoreWindow && std::abs(double(pScoreWindow->height())/pScoreWindow->width()-double(bench.pWindow->height())/bench.pWindow->width())>0.01);
	CHECK(isScreenshotOf(pScoreWindow, true)); // What the user sees
	bench.refuse("show_view", QJsonObject{{"full_screen", true}, {"center", "graph"}});
	CHECK(bench.use("take_screenshot", QJsonObject{{"part", "center"}})["width"].toInt()>0);
	CHECK(!bench.use("show_view", QJsonObject{{"full_screen", false}})["full_screen"].toBool());
	CHECK_EQUAL(bench.use("get_state")["center"].toString().toStdString(), "score");
	CHECK(isScreenshotOf(bench.pWindow.get(), false));
	bench.use("show_view", QJsonObject{{"center", "graph"}});

	CHECK_EQUAL(bench.use("read_help")["pages"].toArray().size(), 15);
	CHECK(bench.use("read_help", QJsonObject{{"page", "hi-hat"}})["text"].toString().size()>1000);
	CHECK(bench.use("read_help", QJsonObject{{"search", "sound delay"}})["results"].toArray().size()>0);
	bench.refuse("read_help", QJsonObject{{"page", "../../secret"}});
}

namespace
{
	/// Assistant with the version 2026-07-28 of the protocol
	class ModernClient
	{
	public:
		explicit ModernClient(const QString& address): _url(address) {}

		/// @param changes Headers to replace, or to remove if they are null
		QNetworkReply* send(const QString& method, QJsonObject params, const QJsonValue& id, const std::map<QByteArray, QByteArray>& changes=std::map<QByteArray, QByteArray>())
		{
			const QByteArray VERSION("2026-07-28");
			std::map<QByteArray, QByteArray> headers{{"MCP-Protocol-Version", VERSION}, {"Mcp-Method", method.toUtf8()}};
			const QString name = params[method=="resources/read" ? "uri" : "name"].toString();
			if (!name.isEmpty())
			{
				headers["Mcp-Name"] = name.toUtf8();
			}
			for (const auto& change : changes)
			{
				headers[change.first] = change.second;
			}
			if (!params.contains("_meta"))
			{
				params["_meta"] = QJsonObject{{"io.modelcontextprotocol/protocolVersion", QString(VERSION)}, {"io.modelcontextprotocol/clientCapabilities", QJsonObject()}};
			}
			QNetworkRequest request(_url);
			request.setHeader(QNetworkRequest::ContentTypeHeader, "application/json");
			request.setRawHeader("Accept", "application/json, text/event-stream");
			for (const auto& header : headers)
			{
				if (!header.second.isNull())
				{
					request.setRawHeader(header.first, header.second);
				}
			}
			return _manager.post(request, QJsonDocument(QJsonObject{{"jsonrpc", "2.0"}, {"id", id}, {"method", method}, {"params", params}}).toJson());
		}

		/// @return Complete reply, with the status of http in "status"
		const QJsonObject call(const QString& method, const QJsonObject& params=QJsonObject(), const std::map<QByteArray, QByteArray>& changes=std::map<QByteArray, QByteArray>())
		{
			const std::unique_ptr<QNetworkReply> pReply(send(method, params, ++_id, changes));
			QElapsedTimer timer;
			timer.start();
			while (!pReply->isFinished() && timer.elapsed()<5000) {WindowBench::wait(5);}
			QJsonObject object = QJsonDocument::fromJson(pReply->readAll()).object();
			CHECK_EQUAL(object["id"].toInt(), _id);
			object["status"] = pReply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
			return object;
		}

	private:
		QUrl					_url;
		QNetworkAccessManager	_manager;
		int						_id = 0;
	};

	/// Reply which is not finished
	class EventStream
	{
	public:
		explicit EventStream(QNetworkReply* pReply): _pReply(pReply) {}

		/// @return Next message, empty if there is none
		const QJsonObject next(int timeout=3000)
		{
			QElapsedTimer timer;
			timer.start();
			do
			{
				_buffer += _pReply->readAll();
				const qsizetype end = _buffer.indexOf("\n\n");
				if (end>=0)
				{
					const QByteArray message = _buffer.left(end);
					_buffer.remove(0, end+2);
					if (message.startsWith("data: "))
					{
						return QJsonDocument::fromJson(message.mid(6)).object();
					}
					continue;
				}
				WindowBench::wait(5);
			}
			while (timer.elapsed()<timeout);
			return QJsonObject();
		}

		QNetworkReply* get() const {return _pReply.get();}
		void close() {_pReply->abort();}

	private:
		std::unique_ptr<QNetworkReply>	_pReply;
		QByteArray						_buffer;
	};
}

TEST(mcpevents, "the assistant waits until something happens")
{
	ToolBench bench;
	CHECK(bench.refuse("wait_for", QJsonObject{{"events", QJsonArray({"unknown"})}}).contains("exercise_finished"));
	CHECK(bench.refuse("wait_for", QJsonObject{{"events", "exercise_finished"}}).contains("list"));
	CHECK(bench.refuse("wait_for", QJsonObject{{"timeout_s", 3600}}).contains("50"));
	CHECK(bench.refuse("wait_for", QJsonObject{{"after", 12}}).contains("started again"));
	CHECK(bench.refuse("wait_for", QJsonObject{{"after", "0"}}).contains("number"));
	CHECK_EQUAL(bench.use("wait_for", QJsonObject{{"timeout_s", 0}})["events"].toArray().size(), 0);

	// The answer comes with the click
	const QJsonObject changes{{"changes", QJsonObject{{"buffer_ms", 7}}}, {"reason", "Test"}};
	const QJsonObject asked = bench.use("change_settings", changes);
	CHECK(asked.contains("last_event"));
	QTimer::singleShot(300, qApp, [&bench]() {bench.answer(true);});
	QElapsedTimer timer;
	timer.start();
	const QJsonObject answer = bench.use("wait_for", QJsonObject{{"events", QJsonArray({"change_answered"})}, {"after", asked["last_event"]}});
	CHECK(timer.elapsed()>=250 && timer.elapsed()<2000);
	CHECK_EQUAL(answer["events"][0]["change_id"].toInt(), asked["change_id"].toInt());
	CHECK_EQUAL(answer["events"][0]["state"].toString().toStdString(), "accepted");

	// It has happened before the call
	CHECK_EQUAL(bench.use("wait_for", QJsonObject{{"after", asked["last_event"]}})["events"].toArray().size(), 1);
	CHECK_EQUAL(bench.use("wait_for", QJsonObject{{"after", asked["last_event"]}, {"events", QJsonArray({"song_finished"})}, {"timeout_s", 0}})["events"].toArray().size(), 0);

	// Nothing: the state is given
	const QJsonObject nothing = bench.use("wait_for", QJsonObject{{"timeout_s", 1}});
	CHECK_EQUAL(nothing["events"].toArray().size(), 0);
	CHECK_EQUAL(nothing["exercise_state"].toString().toStdString(), "no exercise");
	CHECK_EQUAL(nothing["changes"].toArray().size(), 1);

	// An exercise, played or only opened
	FakeAudioOutput::Installer installer;
	selectExercise(bench, 0);
	CHECK_EQUAL(bench.use("get_state")["last_event"].toInt(), 1);
	const QJsonObject played = bench.use("play_exercise", QJsonObject{{"tempo", 240}, {"times", 1}});
	QTimer::singleShot(200, qApp, [&bench]() {bench.rExercises.getPlayer().stop();});
	const QJsonObject finished = bench.use("wait_for", QJsonObject{{"events", QJsonArray({"exercise_finished"})}, {"after", played["last_event"]}});
	CHECK_EQUAL(finished["events"][0]["hits_compared"].toBool(true), false); // Stopped during the count
	CHECK(!finished["events"][0]["exercise"].toString().isEmpty());
	const QJsonObject opened = bench.use("open_exercise", QJsonObject{{"name", "Hi-hat: closed and open"}});
	CHECK(!opened["instructions"].toString().isEmpty() && !opened["notes_each_time"].toObject().isEmpty());

	// The session is written when the drum kit is stopped
	bench.send(0x99, NOTE_HIHAT_EDGE, 100);
	bench.wait(50);
	QTimer::singleShot(200, qApp, [&bench]() {bench.use("stop_drum_kit");});
	const QJsonObject recorded = bench.use("wait_for", QJsonObject{{"events", QJsonArray({"session_recorded"})}})["events"][0].toObject();
	CHECK_EQUAL(recorded["hits"].toInt(), 1);
	CHECK_EQUAL(bench.use("read_session", QJsonObject{{"file", recorded["file"]}})["hits_for_each_10_s"][0].toInt(), 1);

	// The assistant does not wait anymore
	{
		ModernClient other(bench.rExercises.getServer().getAddress());
		const std::unique_ptr<QNetworkReply> pReply(other.send("tools/call", QJsonObject{{"name", "wait_for"}, {"arguments", QJsonObject()}}, 1));
		bench.wait(200);
		pReply->abort();
		bench.wait(100);
	}
	bench.use("change_settings", QJsonObject{{"changes", QJsonObject{{"buffer_ms", 9}}}, {"reason", "Test"}});
	bench.answer(false);
	CHECK_EQUAL(bench.getLastChange().toStdString(), "rejected");
}

TEST(mcpevents, "the version 2026-07-28 of the protocol has no session")
{
	ToolBench bench;
	ModernClient client(bench.rExercises.getServer().getAddress());
	const QJsonObject info = client.call("server/discover")["result"].toObject();
	CHECK_EQUAL(info["resultType"].toString().toStdString(), "complete");
	CHECK_EQUAL(info["supportedVersions"][0].toString().toStdString(), "2026-07-28");
	CHECK(info["capabilities"]["resources"]["subscribe"].toBool());
	CHECK(info["capabilities"]["extensions"].toObject().contains("io.modelcontextprotocol/events"));
	CHECK_EQUAL(info["_meta"]["io.modelcontextprotocol/serverInfo"]["name"].toString().toStdString(), "eProDrums");
	CHECK(!info["instructions"].toString().isEmpty() && info.contains("ttlMs") && info.contains("cacheScope"));
	const QJsonObject prompt = client.call("prompts/get", QJsonObject{{"name", "tune_hihat"}})["result"].toObject();
	CHECK(prompt["resultType"]=="complete" && prompt["messages"].toArray().size()==1);
	CHECK_EQUAL(client.call("prompts/get", QJsonObject{{"name", "tune_hihat"}}, {{"Mcp-Name", "check_flams"}})["status"].toInt(), 400);
	for (const char* pMethod : {"tools/list", "prompts/list", "resources/list", "resources/templates/list"})
	{
		const QJsonObject list = client.call(pMethod)["result"].toObject();
		CHECK(list["resultType"]=="complete" && list["ttlMs"].isDouble() && list["cacheScope"].isString());
	}
	const QJsonObject tool{{"name", "get_state"}, {"arguments", QJsonObject()}};
	CHECK_EQUAL(client.call("tools/call", tool)["result"]["isError"].toBool(true), false);
	CHECK_EQUAL(client.call("tools/call", tool, {{"Mcp-Name", "=?base64?Z2V0X3N0YXRl?="}})["status"].toInt(), 200);
	const QJsonObject resource = client.call("resources/read", QJsonObject{{"uri", "eprodrums://settings"}})["result"].toObject();
	CHECK(resource["contents"][0]["text"].toString().contains("hihat.position.threshold"));
	CHECK_EQUAL(resource["ttlMs"].toInt(-1), 0);
	CHECK_EQUAL(client.call("resources/read", QJsonObject{{"uri", "eprodrums://nothing"}})["error"]["data"]["uri"].toString().toStdString(), "eprodrums://nothing");

	// The headers must be the same as the request
	const std::map<QByteArray, QByteArray> wrongs[] = {{{"Mcp-Name", "stop_drum_kit"}}, {{"Mcp-Name", QByteArray()}}, {{"Mcp-Method", "tools/list"}}, {{"Mcp-Method", QByteArray()}},
			{{"MCP-Protocol-Version", "2025-06-18"}}, {{"MCP-Protocol-Version", QByteArray()}}};
	for (const auto& wrong : wrongs)
	{
		const QJsonObject reply = client.call("tools/call", tool, wrong);
		CHECK_EQUAL(reply["status"].toInt(), 400);
		CHECK_EQUAL(reply["error"]["code"].toInt(), -32020);
	}
	QJsonObject future = tool;
	future["_meta"] = QJsonObject{{"io.modelcontextprotocol/protocolVersion", "2030-01-01"}};
	const QJsonObject unsupported = client.call("tools/call", future, {{"MCP-Protocol-Version", "2030-01-01"}});
	CHECK_EQUAL(unsupported["status"].toInt(), 400);
	CHECK_EQUAL(unsupported["error"]["code"].toInt(), -32022);
	CHECK_EQUAL(unsupported["error"]["data"]["requested"].toString().toStdString(), "2030-01-01");
	CHECK(unsupported["error"]["data"]["supported"].toArray().contains("2025-06-18"));
	for (const char* pMethod : {"initialize", "ping", "events/unknown"})
	{
		const QJsonObject reply = client.call(pMethod);
		CHECK_EQUAL(reply["status"].toInt(), 404);
		CHECK_EQUAL(reply["error"]["code"].toInt(), -32601);
	}
}

TEST(mcpevents, "the assistant follows the resources")
{
	const char* const SUBSCRIPTION = "io.modelcontextprotocol/subscriptionId";
	ToolBench bench;
	bench.wait(700); // The devices are open
	McpServer& rServer = bench.rExercises.getServer();
	ModernClient client(rServer.getAddress());
	const auto listen = [&client](const QJsonArray& uris, const QJsonValue& id)
	{
		return client.send("subscriptions/listen", QJsonObject{{"notifications", QJsonObject{{"toolsListChanged", true}, {"resourceSubscriptions", uris}}}}, id);
	};
	EventStream state(listen({"eprodrums://state", "eprodrums://nothing"}, "first"));
	EventStream settings(listen({"eprodrums://settings", "eprodrums://sessions"}, 2));
	const QJsonObject accepted = state.next();
	CHECK(state.get()->header(QNetworkRequest::ContentTypeHeader).toString().startsWith("text/event-stream"));
	CHECK_EQUAL(accepted["method"].toString().toStdString(), "notifications/subscriptions/acknowledged");
	CHECK_EQUAL(accepted["params"]["_meta"][SUBSCRIPTION].toString().toStdString(), "first");
	CHECK(accepted["params"]["notifications"].toObject()==(QJsonObject{{"resourceSubscriptions", QJsonArray({"eprodrums://state"})}}));
	CHECK_EQUAL(settings.next()["params"]["_meta"][SUBSCRIPTION].toInt(), 2);

	// Nothing without a change, and only what is followed
	CHECK(state.next(1300).isEmpty());
	bench.use("change_settings", QJsonObject{{"changes", QJsonObject{{"metronome.tempo", 133}}}, {"reason", "Test"}});
	const QJsonObject updated = state.next();
	CHECK_EQUAL(updated["method"].toString().toStdString(), "notifications/resources/updated");
	CHECK_EQUAL(updated["params"]["uri"].toString().toStdString(), "eprodrums://state");
	CHECK_EQUAL(updated["params"]["_meta"][SUBSCRIPTION].toString().toStdString(), "first");
	CHECK_EQUAL(settings.next()["params"]["uri"].toString().toStdString(), "eprodrums://settings");
	bench.send(0x99, NOTE_HIHAT_EDGE, 100);
	CHECK(state.next(1300).isEmpty()); // Not for a hit

	bench.use("stop_drum_kit");
	CHECK_EQUAL(settings.next()["params"]["uri"].toString().toStdString(), "eprodrums://sessions");
	CHECK_EQUAL(state.next()["params"]["uri"].toString().toStdString(), "eprodrums://state");

	// One of them leaves
	CHECK(rServer.isFollowed("eprodrums://settings"));
	settings.close();
	bench.wait(100);
	CHECK(!rServer.isFollowed("eprodrums://settings") && rServer.isFollowed("eprodrums://state"));

	// Normal end
	rServer.stop();
	const QJsonObject end = state.next();
	CHECK_EQUAL(end["id"].toString().toStdString(), "first");
	CHECK_EQUAL(end["result"]["resultType"].toString().toStdString(), "complete");
	bench.wait(100);
	CHECK(state.get()->isFinished() && state.get()->error()==QNetworkReply::NoError);
}

TEST(mcpevents, "the assistant receives the events")
{
	ToolBench bench;
	McpServer& rServer = bench.rExercises.getServer();
	ModernClient client(rServer.getAddress());
	{
		SongResult result;
		result.noteCount = 10;
		result.rightCount = 9;
		const int last = bench.use("wait_for", QJsonObject{{"timeout_s", 0}})["last_event"].toInt();
		CHECK(!bench.use("get_state").contains("last_result_in_yarg"));
		emit bench.pWindow->findChild<YargListener*>()->signalResult(result);
		const QJsonArray events = bench.use("wait_for", QJsonObject{{"after", last}, {"events", QJsonArray({"song_result"})}, {"timeout_s", 0}})["events"].toArray();
		CHECK_EQUAL(events.size(), 1);
		CHECK_EQUAL(events[0]["right_notes"].toInt(), 9);
	}
	const QJsonArray types = client.call("events/list")["result"]["events"].toArray();
	CHECK_EQUAL(types.size(), 8);
	for (const QJsonValue& type : types)
	{
		CHECK(type["delivery"].toArray()==QJsonArray({"push", "poll"}));
		CHECK(!type["description"].toString().isEmpty() && type["inputSchema"].isObject() && type["payloadSchema"].isObject());
	}
	const auto answerOne = [&bench](int buffer)
	{
		bench.use("change_settings", QJsonObject{{"changes", QJsonObject{{"buffer_ms", buffer}}}, {"reason", "Test"}});
		bench.answer(false);
		bench.wait(650); // The buttons are disabled after an answer
	};
	const auto poll = [&client](const QJsonValue& cursor, const QJsonObject& more=QJsonObject())
	{
		QJsonObject params = more;
		params["name"] = "change_answered";
		params["cursor"] = cursor;
		return client.call("events/poll", params)["result"].toObject();
	};
	answerOne(11);
	const QJsonObject begin = poll(QJsonValue());
	CHECK(begin["events"].toArray().isEmpty() && !begin["truncated"].toBool(true) && !begin["hasMore"].toBool(true));
	CHECK(begin["nextPollMs"].toInt()>=1000 && begin["cursor"].isString());

	EventStream stream(client.send("events/stream", QJsonObject{{"name", "change_answered"}, {"cursor", QJsonValue()}, {"heartbeatMs", 100}}, 77));
	const QJsonObject active = stream.next();
	CHECK_EQUAL(active["method"].toString().toStdString(), "notifications/events/active");
	CHECK_EQUAL(active["params"]["heartbeatMs"].toInt(), 5000);
	CHECK_EQUAL(active["params"]["_meta"]["io.modelcontextprotocol/subscriptionId"].toInt(), 77);
	answerOne(12);
	answerOne(13);
	const QJsonObject first = stream.next();
	const QJsonObject second = stream.next();
	CHECK_EQUAL(first["method"].toString().toStdString(), "notifications/events/event");
	CHECK_EQUAL(first["params"]["data"]["state"].toString().toStdString(), "rejected");
	CHECK(QDateTime::fromString(first["params"]["timestamp"].toString(), Qt::ISODateWithMs).isValid());
	CHECK(first["params"]["eventId"]!=second["params"]["eventId"]);

	// The same ones with the cursor
	const QJsonObject both = poll(begin["cursor"]);
	CHECK_EQUAL(both["events"].toArray().size(), 2);
	CHECK(both["events"][0]["eventId"]==first["params"]["eventId"]);
	CHECK(both["cursor"]==second["params"]["cursor"]);
	const QJsonObject one = poll(begin["cursor"], QJsonObject{{"maxEvents", 1}});
	CHECK(one["events"].toArray().size()==1 && one["hasMore"].toBool() && one["cursor"]==first["params"]["cursor"]);
	CHECK(poll(both["cursor"])["events"].toArray().isEmpty());
	const QJsonObject old = poll(begin["cursor"], QJsonObject{{"maxAgeMs", 1}});
	CHECK(old["events"].toArray().isEmpty() && old["truncated"].toBool());
	CHECK(poll("another.3")["truncated"].toBool()); // eProDrums has started again
	EventStream again(client.send("events/stream", QJsonObject{{"name", "change_answered"}, {"cursor", first["params"]["cursor"]}}, 78));
	CHECK_EQUAL(again.next()["params"]["cursor"].toString().toStdString(), first["params"]["cursor"].toString().toStdString());
	CHECK(again.next()["params"]["eventId"]==second["params"]["eventId"]);

	// The connection still works
	const QJsonObject heartbeat = stream.next(6500);
	CHECK_EQUAL(heartbeat["method"].toString().toStdString(), "notifications/events/heartbeat");
	CHECK(heartbeat["params"]["cursor"]==second["params"]["cursor"]);

	CHECK_EQUAL(client.call("events/poll", QJsonObject{{"name", "unknown"}})["error"]["code"].toInt(), -32023);
	CHECK_EQUAL(client.call("events/stream", QJsonObject{{"name", "song_finished"}, {"arguments", QJsonObject{{"name", "x"}}}})["error"]["code"].toInt(), -32602);
	CHECK_EQUAL(client.call("events/subscribe", QJsonObject{{"name", "song_finished"}})["error"]["code"].toInt(), -32026);
}

TEST(mcpwindow, "the server started by the command line is not kept in the settings")
{
	WindowBench bench;
	int port = 0;
	{
		QTcpServer free;
		CHECK(free.listen(QHostAddress::LocalHost));
		port = free.serverPort();
	}
	QToolButton* pButton = bench.pWindow->findChild<QToolButton*>("buttonAssistant");
	McpServer& rServer = bench.pWindow->findChild<Exercises*>()->getServer();
	CHECK(pButton->isHidden());
	bench.pWindow->startMcpServer(port);
	CHECK(!pButton->isHidden() && pButton->toolTip().contains(QString::number(port)));
	CHECK_EQUAL(rServer.getAddress().toStdString(), "http://127.0.0.1:"+std::to_string(port)+"/mcp");
	CHECK(!McpClient(rServer.getAddress()).useTool("get_state", QJsonObject()).isEmpty());
	CHECK(!QSettings().value("ExerciseAssistant", false).toBool());

	// The page of the settings keeps this port
	Test::isDialogExpected() = true;
	onNextWindow([&rServer, port](QWidget* pDialog)
	{
		QCheckBox* pCheckBox = pDialog->findChild<QCheckBox*>("checkBoxAssistant");
		QCheckBox* pDirect = pDialog->findChild<QCheckBox*>("checkBoxAssistantDirect");
		QLabel* pAddress = pDialog->findChild<QLabel*>("labelAddress");
		CHECK(pCheckBox->isVisible() && pCheckBox->isChecked() && pDirect->isEnabled());
		CHECK_EQUAL(pAddress->text().toStdString(), rServer.getAddress().toStdString());
		pCheckBox->click();
		CHECK(!rServer.isRunning() && !pCheckBox->isChecked() && !pAddress->isVisible() && !pDirect->isEnabled());
		QTcpServer other;
		CHECK(other.listen(QHostAddress::LocalHost, quint16(port)));
		pCheckBox->click(); // The port is used
		CHECK(!pCheckBox->isChecked() && pDialog->findChild<QLabel*>("labelAssistantError")->text().contains(QString::number(port)));
		other.close();
		pCheckBox->click();
		CHECK(rServer.getAddress().contains(QString::number(port)) && pAddress->isVisible());
		CHECK(QSettings().value("ExerciseAssistant", false).toBool());
		pDirect->click();
		CHECK(QSettings().value("ExerciseAssistantDirect", false).toBool());
		pCheckBox->click();
		CHECK(!QSettings().value("ExerciseAssistant", false).toBool());
		static_cast<QDialog*>(pDialog)->reject();
	});
	pButton->click();
	Test::isDialogExpected() = false;
	CHECK(pButton->isHidden());
}

namespace
{
	/// Independent of ZipWriter: reads the directory at the end of the archive, then the files
	std::map<QString, QByteArray> readZip(const QByteArray& zip)
	{
		std::map<QString, QByteArray> files;
		const auto get = [&zip](qsizetype position, int size)
		{
			quint32 value = 0;
			for (int i=size-1; i>=0; --i)
			{
				value = value<<8 | quint8(zip.at(position+i));
			}
			return value;
		};
		const qsizetype end = zip.size()-22;
		if (end<0 || zip.mid(end, 4)!=QByteArray("PK\x05\x06", 4))
		{
			return files;
		}
		qsizetype position = get(end+16, 4);
		CHECK_EQUAL(position+qsizetype(get(end+12, 4)), end);
		for (int i=int(get(end+10, 2)); i>0; --i)
		{
			CHECK(zip.mid(position, 4)==QByteArray("PK\x01\x02", 4));
			const int nameSize = int(get(position+28, 2));
			const QByteArray name = zip.mid(position+46, nameSize);
			const qsizetype local = get(position+42, 4);
			CHECK(zip.mid(local, 4)==QByteArray("PK\x03\x04", 4));
			CHECK(zip.mid(local+4, 26)==zip.mid(position+6, 26));
			CHECK(zip.mid(local+30, nameSize)==name);
			std::string data = zip.mid(local+30+nameSize, get(position+20, 4)).toStdString();
			if (get(position+10, 2)==8)
			{
				boost::iostreams::zlib_params params;
				params.noheader = true;
				std::string content;
				boost::iostreams::filtering_istream stream;
				stream.push(boost::iostreams::zlib_decompressor(params));
				stream.push(boost::iostreams::array_source(data.data(), data.size()));
				boost::iostreams::copy(stream, boost::iostreams::back_inserter(content));
				data = content;
			}
			CHECK_EQUAL(quint32(data.size()), get(position+24, 4));
			files[QString::fromUtf8(name)] = QByteArray::fromStdString(data);
			position += 46+nameSize;
		}
		CHECK_EQUAL(position, end);
		return files;
	}

	void writeFile(const QString& path, const QByteArray& data, const QDateTime& date)
	{
		QFile file(path);
		CHECK(file.open(QIODevice::WriteOnly) && file.write(data)==data.size());
		file.flush();
		CHECK(file.setFileTime(date, QFileDevice::FileModificationTime));
	}

	QByteArray createSession(int hitCount, const QByteArray& song=QByteArray())
	{
		QByteArray data("time_ms,status,data1,data2\n");
		if (!song.isEmpty())
		{
			data += "900,249,0,0,"+song+"\n";
		}
		for (int i=0; i<hitCount; ++i)
		{
			data += QString("%1,153,%2,100\n").arg(1000+i*500).arg(inputNote(Pad::SNARE)).toLatin1();
		}
		return data;
	}
}

TEST(export, "the archive can be read")
{
	QByteArray noise; // Can't be compressed
	quint32 value = 1;
	for (int i=0; i<5000; ++i)
	{
		value = value*1664525u+1013904223u;
		noise.append(char(value>>24));
	}
	const QByteArray text = QByteArray("Snare, snare, snare. ").repeated(5000);
	ZipWriter zip;
	const QDateTime date(QDate(2026, 12, 28), QTime(21, 30, 6));
	zip.add("empty.txt", QByteArray(), date);
	zip.add(QString::fromUtf8("Sessions/caf\xc3\xa9.csv"), text, date);
	zip.add("noise", noise, date);
	zip.add("check", "123456789", date);
	const QByteArray data = zip.finish();
	CHECK(data.size()<noise.size()+text.size()/10);
	const std::map<QString, QByteArray> files = readZip(data);
	CHECK_EQUAL(int(files.size()), 4);
	CHECK(files.at("empty.txt").isEmpty());
	CHECK(files.at(QString::fromUtf8("Sessions/caf\xc3\xa9.csv"))==text);
	CHECK(files.at("noise")==noise);
	CHECK(data.contains(QByteArray("\x26\x39\xf4\xcb", 4))); // Known checksum of 123456789
	CHECK(data.contains(QByteArray("\xc3\xab\x9c\x5d", 4))); // 21:30:06, 2026-12-28
	CHECK(readZip(ZipWriter().finish()).empty());
}

TEST(export, "the last sessions and results are selected")
{
	QTemporaryDir recordings, saved, exercises;
	const QDateTime now = QDateTime::currentDateTime();
	const auto getPath = [](const QTemporaryDir& dir, const QString& name) {return dir.filePath(name);};
	writeFile(getPath(recordings, "auto-20261228-200000.csv"), createSession(3, "Still Into You"), now.addSecs(-3600));
	writeFile(getPath(recordings, "auto-20261228-210000.csv"), createSession(130), now.addSecs(-1800));
	writeFile(getPath(recordings, "auto-20261201-210000.csv"), createSession(5), now.addDays(-20));
	writeFile(getPath(recordings, "auto-20261201-210000-ligneD.csv"), createSession(6), now.addDays(-20));
	writeFile(getPath(saved, "ouverture.csv"), createSession(3, "Still Into You"), now.addSecs(-60)); // Same as the first one
	writeFile(getPath(saved, "auto-20261228-210000.csv"), createSession(7), now.addSecs(-7200)); // Same name
	writeFile(getPath(saved, "accounts.csv"), "date,amount\n1,2\n", now);
	SongResult songResult;
	songResult.percent = 96;
	songResult.rightCount = 96;
	songResult.noteCount = 100;
	const QByteArray first = "2500,249,1,0,"+songResult.toString().toUtf8()+"\n2501,249,0,0,Still Into You\n";
	songResult.percent = 100;
	songResult.rightCount = 100;
	songResult.song = "Alone - Band";
	const QByteArray second = "2502,249,1,0,"+songResult.toString().toUtf8()+"\n";
	writeFile(getPath(saved, "results.csv"), createSession(3, "Still Into You")+first+second, now.addSecs(-30));
	writeFile(getPath(saved, "unnamed.csv"), createSession(3)+second, now.addSecs(-20));
	const QByteArray result = createResult();
	writeFile(getPath(exercises, "old.exercise"), result, now.addDays(-3));
	writeFile(getPath(exercises, "damaged.exercise"), "{", now);

	const auto getText = [](const Export::List& items)
	{
		QStringList texts;
		for (const Export::Item& item : items)
		{
			texts << QString("%1%2: %3").arg(item.bSelected ? "+" : "-", item.name, item.text);
		}
		return texts.join("\n").toStdString();
	};
	const QStringList dirs{recordings.path(), saved.path(), recordings.path(), QString()};
	const Export::List items = Export::find(dirs, exercises.path(), {{"My: result?", result+" "}, {"Same as the file", result}}, now);
	CHECK_EQUAL(getText(items), std::string("+Exercises/My- result-.exercise: result of an exercise\n"
			"+Sessions/unnamed.csv: 0:01, 3 hits, Alone - Band (100 %)\n"
			"+Sessions/results.csv: 0:01, 3 hits, Still Into You (96 %, 100 %)\n"
			"+Sessions/ouverture.csv: 0:01, 3 hits, Still Into You\n"
			"+Sessions/auto-20261228-210000.csv: 1:04, 130 hits\n"
			"+Sessions/auto-20261228-210000 (2).csv: 0:03, 7 hits\n"
			"-Exercises/old.exercise: result of an exercise\n"
			"-Sessions/auto-20261201-210000-ligneD.csv: 0:02, 6 hits\n"
			"-Sessions/auto-20261201-210000.csv: 0:02, 5 hits"));

	// Days later, only the last session
	const Export::List later = Export::find(dirs, QString(), {}, now.addDays(3));
	CHECK_EQUAL(int(std::count_if(later.begin(), later.end(), [](const Export::Item& item) {return item.bSelected;})), 1);
	CHECK(later.front().bSelected);
	CHECK(Export::find({QString()}, QString(), {}, now).empty());
	CHECK(!Export::write(saved.filePath("nothing/export.zip"), {}, items).isEmpty());
}

TEST(export, "the songs played in YARG are exported with their replays and their notes")
{
	QTemporaryDir dir;
	const QString yarg = dir.filePath("yarg");
	YargListener::defaultDirectory = yarg;
	const QString songs(TEST_SONGS_DIR);
	const QDateTime now = QDateTime::currentDateTime();
	Scores scores(yarg+"/release", true);
	const auto add = [&](const QDateTime& date, const QString& name, const QString& song, const QString& replayPath)
	{
		YargReplay replay;
		CHECK(YargReplay::read(replayPath, replay));
		const YargReplay::Player& player = replay.players[0];
		scores.addSong(date, name, song, replayPath, QString("%1, %2, %3, 3, %4, %5, 0, 0, 0.7").arg(player.instrument).arg(player.difficulty).arg(player.score).arg(player.rightCount).arg(player.noteCount-player.rightCount));
	};
	scores.addSong(now.addDays(-3), "Mine", songs+"/chart", "", "21, 5, 10, 1, 5, 20, 0, 0, 0.2"); // A previous attempt
	add(now.addSecs(-900), "Mine", songs+"/chart", songs+"/chart/prodrums-expertplus-1.replay");
	add(now.addSecs(-600), "Packed", songs+"/package/song_rb3con", songs+"/package/prodrums-expert-0.replay");
	add(now.addSecs(-300), "Other", songs+"/four lanes", songs+"/four lanes/prodrums-expert-0.replay"); // Not in the session
	scores.addSong(now.addSecs(-200), "Lost", songs+"/chart", "", "21, 4, 77, 1, 5, 20, 0, 0, 0.2"); // Its replay was not kept
	const auto save = [&now](const QString& path, const QByteArray& data)
	{
		CHECK(QDir().mkpath(QFileInfo(path).path()));
		writeFile(path, data, now);
	};
	save(yarg+"/release/settings.json", QJsonDocument(QJsonObject{{"SongFolders", QJsonArray{songs}}}).toJson());

	const std::vector<SongResult> all = SongResult::readAll({yarg});
	CHECK_EQUAL(int(all.size()), 5);
	QByteArray session = createSession(3, "Mine - Band");
	for (size_t i : {size_t(1), size_t(2), size_t(4)})
	{
		session += "2500,249,1,0,"+all[i].toString().toUtf8()+"\n";
	}
	SongResult unknown = all[1];
	unknown.score += 1;
	session += "2600,249,1,0,"+unknown.toString().toUtf8()+"\n"; // Not in the scores of YARG

	CHECK(YargExport::findPlays({createSession(3, "Mine - Band")}, {yarg}).empty());
	const std::vector<SongResult> plays = YargExport::findPlays({session, session}, {yarg});
	CHECK_EQUAL(int(plays.size()), 3);
	std::vector<YargExport::Song> exported;
	const Export::Files files = YargExport::create(plays, nullptr, exported);
	QStringList names;
	for (const auto& file : files)
	{
		names << file.first;
		save(dir.filePath("other computer/"+file.first), file.second);
	}
	names.sort();
	CHECK_EQUAL(names.join("|").toStdString(), std::string("Yarg/release/scores/replays/Mine.replay|Yarg/release/scores/replays/Packed.replay|Yarg/release/scores/scores.db|Yarg/release/settings.json"
		"|Yarg/release/songs/Mine - Band/notes.chart|Yarg/release/songs/Mine - Band/song.ini|Yarg/release/songs/Packed - Band/notes.mid|Yarg/release/songs/Packed - Band/song.ini"));
	CHECK_EQUAL(int(exported.size()), 3);
	CHECK(exported[0].bReplay && exported[0].bNotes && exported[1].bReplay && exported[1].bNotes);
	CHECK(exported[2].name=="Lost - Band" && !exported[2].bReplay && !exported[2].bNotes);

	// On another computer: the same reports, with only the folder of the export
	const std::vector<SongResult> copies = SongResult::readAll({dir.filePath("other computer/Yarg")});
	CHECK_EQUAL(int(copies.size()), 4); // With the previous attempt, without the song which is not in the session
	CHECK(std::none_of(copies.begin(), copies.end(), [](const SongResult& result) {return result.song.startsWith("Other");}));
	for (size_t i : {size_t(1), size_t(2)})
	{
		const SongReport expected = SongReport::create(all[i], QString());
		const SongReport report = SongReport::create(copies[i], QString());
		CHECK_EQUAL(report.problem.toStdString(), std::string());
		CHECK(report.bDetailed && expected.bDetailed);
		CHECK(report.songPath.startsWith(dir.filePath("other computer/Yarg/release/songs/")));
		CHECK_EQUAL(report.longestStreak, expected.longestStreak);
		CHECK_EQUAL(report.result.extraHitCount, expected.result.extraHitCount);
	}
	CHECK(!SongReport::create(copies[3], QString()).bDetailed);

	// Nothing is exported without the scores of YARG
	std::vector<SongResult> moved = plays;
	for (SongResult& rPlay : moved)
	{
		rPlay.editionDirectory = dir.filePath("missing");
	}
	CHECK(YargExport::create(moved, nullptr, exported).empty());
	CHECK_EQUAL(int(exported.size()), 3);

	// With the window
	ToolBench bench;
	save(QSettings().value("RecordingDir").toString()+"/auto-20261229-210000.csv", session);
	const QString path = dir.filePath("export.zip");
	const QJsonObject reply = bench.use("export_everything", QJsonObject{{"path", path}});
	const QJsonArray yargSongs = reply["yarg_songs"].toArray();
	CHECK_EQUAL(yargSongs.size(), 3);
	CHECK(yargSongs[1]["song"].toString()=="Packed - Band" && yargSongs[1]["replay"].toBool() && yargSongs[1]["notes"].toBool());
	CHECK(!yargSongs[2]["replay"].toBool());
	const std::map<QString, QByteArray> zip = readZip(readFile(path));
	for (const auto& file : files)
	{
		CHECK(zip.count(file.first)==1 && (file.first.endsWith(".db") || zip.at(file.first)==file.second));
	}
	const QString without = dir.filePath("without.zip");
	CHECK(!bench.use("export_everything", QJsonObject{{"path", without}, {"yarg_songs", false}}).contains("yarg_songs"));
	const std::map<QString, QByteArray> settingsOnly = readZip(readFile(without));
	CHECK(std::none_of(settingsOnly.begin(), settingsOnly.end(), [](const std::pair<const QString, QByteArray>& file) {return file.first.startsWith("Yarg/");}));
	CHECK_EQUAL(int(settingsOnly.size())+int(files.size()), int(zip.size()));

	// The export of this computer has nothing new for its history: nothing is asked, nothing is copied
	Songs& rSongs = *bench.pWindow->findChild<Songs*>();
	const QString imported = rSongs.getHistory().getImportDirectory();
	CHECK(imported==QFileInfo(QSettings().value("SongHistoryFile").toString()).dir().filePath("imported") && !QFileInfo::exists(imported));
	QJsonObject found = bench.use("import_history", QJsonObject{{"path", path}});
	CHECK(found["nothing_new"].toBool() && found["new_songs_played"].toInt()==0 && found["songs_already_here"].toInt()==4 && found["new_attempts"].toInt()==0);
	CHECK(found["summary"].toString().contains("its 4 songs are already here") && !QFileInfo::exists(imported));
	CHECK(bench.refuse("import_history", QJsonObject{{"path", dir.filePath("missing.zip")}}).contains("complete path"));
	CHECK(!bench.refuse("import_history", QJsonObject{{"path", songs+"/chart/notes.chart"}}).isEmpty());

	// On another computer, which has no score of YARG: the songs of the export are added after the agreement of the user
	YargListener::defaultDirectory = dir.filePath("empty");
	found = bench.use("import_history", QJsonObject{{"path", path}, {"preview", true}});
	CHECK(!found["nothing_new"].toBool() && found["new_songs_played"].toInt()==4 && found["songs_already_here"].toInt()==0 && !QFileInfo::exists(imported));
	CHECK(bench.use("import_history", QJsonObject{{"path", path}, {"reason", "Played at home"}})["state"].toString().startsWith("waiting"));
	CHECK(!QFileInfo::exists(imported));
	bench.answer(true);
	CHECK(QFileInfo::exists(imported+"/export/release/scores/scores.db") && QFileInfo::exists(imported+"/export/release/songs/Mine - Band/notes.chart"));
	CHECK_EQUAL(int(SongResult::readAll(bench.pWindow->findChild<YargListener*>()->getSavedDirectories()).size()), 4);
	const QJsonObject played = bench.use("list_songs");
	CHECK_EQUAL(played["count"].toInt(), 2); // "Lost" is another play of the chart of "Mine"
	CHECK(!rSongs.getEdition().startsWith(imported)); // Nothing is ever sent to YARG there

	// The same export again, then with the scores of YARG back: each song is read once
	CHECK(bench.use("import_history", QJsonObject{{"path", path}})["nothing_new"].toBool());
	CHECK_EQUAL(QDir(imported).entryList(QDir::Dirs|QDir::NoDotAndDotDot).size(), 1);
	YargListener::defaultDirectory = yarg;
	CHECK_EQUAL(int(SongResult::readAll(bench.pWindow->findChild<YargListener*>()->getSavedDirectories()).size()), 5);
	CHECK(rSongs.getEdition().isEmpty() || !rSongs.getEdition().startsWith(imported));
	CHECK(QDir(imported).removeRecursively());
}

TEST(export, "everything is in one file")
{
	QTemporaryDir dir;
	const QString resultPath = dir.filePath("evening.exercise");
	const QByteArray result = createResult();
	writeFile(resultPath, result, QDateTime::currentDateTime());
	ToolBench bench;
	QSettings().setValue("ExerciseAssistantDirect", true);
	const int threshold = bench.getSlot(0)->getPads()[Pad::SNARE]->flamCancelDuringRoll->get()+7;
	bench.use("change_settings", QJsonObject{{"changes", QJsonObject{{"snare.flam.cancel_in_roll", threshold}, {"metronome.sounds.b.file", ""}}}, {"reason", "Not saved in the file"}});
	bench.use("open_exercise", QJsonObject{{"path", resultPath}});
	bench.send(0x99, inputNote(Pad::SNARE), 100);
	bench.wait(50);
	bench.send(0x99, inputNote(Pad::SNARE), 100);
	bench.wait(50);

	const QString path = dir.filePath("export.zip");
	bench.refuse("export_everything", QJsonObject{{"path", dir.filePath("export.csv")}});
	CHECK(bench.refuse("export_everything", QJsonObject{{"path", path}, {"files", QJsonArray({"Sessions/x.csv"})}}).contains("x.csv"));
	CHECK(!QFile::exists(path));
	const QJsonObject reply = bench.use("export_everything", QJsonObject{{"path", path}});
	CHECK_EQUAL(reply["files"].toArray().size(), 2);
	CHECK(reply["not_exported"].toArray().isEmpty());
	bench.refuse("export_everything", QJsonObject{{"path", path}}); // Nothing is replaced

	const std::map<QString, QByteArray> files = readZip(readFile(path));
	CHECK_EQUAL(int(files.size()), 7);
	CHECK(files.count("pad-history.json")==1); // The pads of the session which has just been recorded
	CHECK(files.at("Exercises/evening.exercise")==result);
	QString session;
	for (const auto& file : files)
	{
		session = file.first.startsWith("Sessions/auto-") ? file.first : session;
		writeFile(dir.filePath(QFileInfo(file.first).fileName()), file.second, QDateTime::currentDateTime());
	}
	MidiSession played;
	CHECK_EQUAL(played.load(dir.filePath(QFileInfo(session).fileName())).toStdString(), "");
	CHECK_EQUAL(int(played.getHitCount()), 2);

	// The settings of the window, even if they are not saved
	UserSettings _userSettings;
	{
		std::istringstream stream(files.at("test.epd").toStdString());
		boost::archive::xml_iarchive ia(stream);
		ia >> BOOST_SERIALIZATION_NVP(_userSettings);
	}
	CHECK_EQUAL(int(_userSettings.configSlots.size()), 2);
	CHECK_EQUAL(_userSettings.configSlots[0]->getPads()[Pad::SNARE]->flamCancelDuringRoll->get(), threshold);
	TriggerConfig triggers;
	CHECK_EQUAL(triggers.load(dir.filePath("test.triggers")).toStdString(), "");
	CHECK(triggers.hasInputNotes());
	CHECK_EQUAL(bench.use("change_kit", QJsonObject{{"open_kit", dir.filePath("test.kit")}, {"reason", "Test"}})["state"].toString().toStdString(), "waiting for the user");

	const QJsonObject settings = QJsonDocument::fromJson(files.at("settings.json")).object();
	CHECK_EQUAL(settings["state"]["configuration_file"].toString().toStdString(), "test.epd");
	CHECK_EQUAL(settings["drum_kit"]["kit_file"].toString().toStdString(), "test.kit");
	CHECK(settings["settings"]["metronome.tempo"].isDouble() && settings["settings"]["yarg.beat_offset_ms"].isDouble());
	CHECK(!files.at("settings.json").contains(QFileInfo(QSettings().value("RecordingDir").toString()).path().toUtf8()));

	const QString only = dir.filePath("settings-only.zip");
	CHECK_EQUAL(bench.use("export_everything", QJsonObject{{"path", only}, {"files", QJsonArray()}})["not_exported"].toArray().size(), 2);
	CHECK_EQUAL(int(readZip(readFile(only)).size()), 5);
	QSettings().remove("ExerciseDir");
}

TEST(export, "the user chooses what is exported")
{
	WindowBench bench;
	bench.send(0x99, inputNote(Pad::SNARE), 100);
	bench.wait(50);
	int count = -1;
	onNextWindow([&count](QWidget* pDialog)
	{
		const QTreeWidget* pTree = pDialog->findChild<QTreeWidget*>("treeExport");
		count = pTree && pTree->topLevelItem(0)->checkState(0)==Qt::Checked ? pTree->topLevelItemCount() : 0;
	});
	Test::isDialogExpected() = true;
	bench.pWindow->findChild<QAction*>("actionExport")->trigger();
	Test::isDialogExpected() = false;
	CHECK_EQUAL(count, 1);

	ExportDlg dialog({Export::Item{"Sessions/a.csv", "a", QDateTime::currentDateTime(), "1", true}, Export::Item{"Sessions/b.csv", "b", QDateTime::currentDateTime(), "2", false}}, "settings");
	QTreeWidget* pTree = dialog.findChild<QTreeWidget*>("treeExport");
	CHECK_EQUAL(pTree->topLevelItem(1)->text(0).toStdString(), "b.csv");
	pTree->topLevelItem(0)->setCheckState(0, Qt::Unchecked);
	pTree->topLevelItem(1)->setCheckState(0, Qt::Checked);
	CHECK(!dialog.getItems()[0].bSelected && dialog.getItems()[1].bSelected);
	CHECK_EQUAL(ExportDlg({}, "settings").getItems().size(), size_t(0));
}

TEST(export, "an archive is read, and not a damaged or a dangerous one")
{
	const QDateTime now = QDateTime::currentDateTime();
	const QByteArray big(20000, 'x');
	ZipWriter writer;
	writer.add("a.txt", "hello", now);
	writer.add(QString::fromUtf8("Sessions/\xc3\xa9t\xc3\xa9.csv"), big, now);
	writer.add("empty", "", now);
	const QByteArray zip = writer.finish();
	CHECK(zip.size()<big.size()/10);
	ZipReader::Files files;
	CHECK_EQUAL(ZipReader::read(zip, files).toStdString(), "");
	CHECK_EQUAL(int(files.size()), 3);
	CHECK(files[0].first=="a.txt" && files[0].second=="hello");
	CHECK(files[1].first==QString::fromUtf8("Sessions/\xc3\xa9t\xc3\xa9.csv") && files[1].second==big);
	CHECK(files[2].first=="empty" && files[2].second.isEmpty());
	CHECK_EQUAL(ZipReader::read(ZipWriter().finish(), files).toStdString(), "");
	CHECK(files.empty());

	// A file which would be written out of the folder of the copy
	for (const char* szName : {"../a.txt", "/a.txt", "C:/a.txt", "a\\b.txt", "a/../b.txt", "a//b.txt", "a./b.txt", "a/b "})
	{
		ZipWriter other;
		other.add("good.txt", "1", now);
		other.add(szName, "2", now);
		CHECK(ZipReader::read(other.finish(), files).contains("not allowed"));
		CHECK(files.empty());
	}

	// Damaged, cut, too big for the caller, or something else
	QByteArray damaged = zip;
	damaged[damaged.indexOf("hello")] = 'j';
	CHECK(ZipReader::read(damaged, files).contains("a.txt"));
	damaged = zip;
	const qsizetype packed = damaged.indexOf(QString::fromUtf8("\xc3\xa9t\xc3\xa9.csv").toUtf8())+12;
	damaged[packed] = char(damaged[packed]^0x55);
	CHECK(!ZipReader::read(damaged, files).isEmpty() && files.empty());
	for (qsizetype size : {zip.size()-1, zip.size()-30, zip.size()/2, qsizetype(10), qsizetype(0)})
	{
		CHECK(!ZipReader::read(zip.left(size), files).isEmpty());
	}
	CHECK(!ZipReader::read(zip, files, 1000).isEmpty());
	CHECK_EQUAL(ZipReader::read(zip, files, 20005).toStdString(), "");
	CHECK(!ZipReader::read("time_ms,status,data1,data2\n1,2,3,4\n", files).isEmpty());
}

TEST(export, "an export is opened in its own eProDrums, and the settings of the user are not changed")
{
	QTemporaryDir dir;
	const QDateTime now = QDateTime::currentDateTime();
	const QString path = dir.filePath("export.zip");
	const QString other = dir.filePath("accounts.zip");
	{
		ZipWriter writer;
		writer.add("accounts.csv", "date,amount\n1,2\n", now);
		writeFile(other, writer.finish(), now);
	}
	QString slotName;
	{
		ToolBench bench;
		QSettings().setValue("ExerciseAssistantDirect", true);
		bench.use("change_settings", QJsonObject{{"changes", QJsonObject{{"yarg.beat_offset_ms", 33}}}, {"reason", "As on the other computer"}});
		bench.pSlots->setCurrentIndex(bench.pSlots->model()->index(1, 0));
		slotName = bench.getSlot(1)->getName();
		for (int i=0; i<3; ++i)
		{
			bench.send(0x99, inputNote(Pad::SNARE), 100);
			bench.wait(50);
		}
		bench.use("export_everything", QJsonObject{{"path", path}});

		// Another program is started only for an export
		CHECK(bench.refuse("open_export", QJsonObject{{"path", dir.filePath("missing.zip")}}).contains("complete path"));
		CHECK(bench.refuse("open_export", QJsonObject{{"path", other}}).contains("Export Everything"));
		const int port = QUrl(bench.rExercises.getServer().getAddress()).port();
		CHECK(bench.refuse("open_export", QJsonObject{{"path", path}, {"mcp_port", port}}).contains("another port"));
		CHECK(!ExportVisit::start(dir.filePath("missing.zip")).isEmpty());
		CHECK_EQUAL(ExportVisit::check(path).toStdString(), "");
	}

	// The settings of the user of this computer
	QSettings().setValue("BeatOffset", 7);
	QSettings().setValue("ExerciseAssistant", true);
	QSettings().setValue("ExerciseList/File", dir.filePath("mine.exercisepack"));
	QSettings().setValue("ExerciseList/Modified", false);
	QSettings().setValue("GraphLanes", true);
	QSettings().setValue("LastSelectedSlotIndex", 0); // Not the slot of the export
	QSettings().sync();
	const QString userFile = QSettings().fileName();
	const QString userDir = QFileInfo(QFileInfo(userFile).path()).path();
	const QByteArray userSettings = readFile(userFile);
	const QString yargDirectory = YargListener::defaultDirectory;

	CHECK(!ExportVisit::isActive());
	CHECK(ExportVisit::open(other, dir.filePath("refused")).contains("Export Everything"));
	CHECK(!ExportVisit::isActive() && QSettings().fileName()==userFile);
	const QString copy = dir.filePath("copy");
	CHECK(QDir().mkpath(copy));
	CHECK_EQUAL(ExportVisit::open(path, copy).toStdString(), "");
	CHECK(ExportVisit::isActive());
	CHECK_EQUAL(ExportVisit::getName().toStdString(), "export.zip");
	{
		const QSettings visit;
		CHECK(visit.fileName().startsWith(copy+"/visit/"));
		CHECK(visit.value("GraphLanes").toBool()); // The display of the user
		CHECK_EQUAL(visit.value("UserSettingsFile").toString().toStdString(), (copy+"/export/test.epd").toStdString());
		CHECK_EQUAL(visit.value("DrumKitConfigFile").toString().toStdString(), (copy+"/export/test.kit").toStdString());
		CHECK(QFileInfo(visit.value("TriggersConfigFile").toString()).isFile());
		CHECK(visit.value("RecordingDir").toString()==copy+"/export/Sessions" && visit.value("StatisticsFile").toString().startsWith(copy));
		CHECK(visit.value("MidiIn").toString().isEmpty() && visit.value("MidiOut").toString().isEmpty());
		CHECK(!visit.contains("ExerciseAssistant") && !visit.contains("ExerciseList/File") && visit.value("ExerciseList/Copy").toString().startsWith(copy+"/visit/"));
		CHECK_EQUAL(YargListener::defaultDirectory.toStdString(), (copy+"/export/Yarg").toStdString());
		CHECK(QFileInfo(ExportVisit::getLastSession()).isFile());
	}
	{
		FakePortMidi::input.clear();
		MainWindow window;
		window.show();
		window.showExportVisit();
		WindowBench::wait(100);
		CHECK(window.windowTitle().contains("Export export.zip") && window.windowTitle().contains("test.epd"));
		CHECK(window.findChild<QLabel*>("labelExportVisit")!=nullptr);
		Exercises* pExercises = window.findChild<Exercises*>();
		CHECK(!pExercises->getServer().isRunning()); // Not the one of the user
		CHECK_EQUAL(pExercises->getServer().start(0).toStdString(), "");
		McpClient client(pExercises->getServer().getAddress());
		const QJsonObject state = client.useTool("get_state", QJsonObject());
		CHECK_EQUAL(state["slot"].toString().toStdString(), slotName.toStdString());
		CHECK_EQUAL(state["hits_played_or_opened"].toInt(), 3);
		CHECK(state["session_in_graph"].toString().startsWith("auto-"));
		CHECK(!state["drum_kit_started"].toBool());
		CHECK_EQUAL(client.useTool("list_settings", QJsonObject())["application_values"].toObject()["yarg.beat_offset_ms"].toInt(), 33);
		CHECK(state["exercise_pack"].toObject()["file"].toString().isEmpty());

		// The hits of the drum kit are for the usual eProDrums
		FakePortMidi::input.push_back(FakePortMidi::Message{0, 0x99, inputNote(Pad::SNARE), 100});
		WindowBench::wait(50);
		CHECK_EQUAL(client.useTool("get_state", QJsonObject())["hits_played_or_opened"].toInt(), 3);
		FakePortMidi::input.clear();
	}

	// Back to the usual program for the next tests: nothing has changed for the user
	ExportVisit::close();
	QSettings::setPath(QSettings::IniFormat, QSettings::UserScope, userDir);
	YargListener::defaultDirectory = yargDirectory;
	CHECK(!ExportVisit::isActive());
	CHECK_EQUAL(QSettings().fileName().toStdString(), userFile.toStdString());
	CHECK(readFile(userFile)==userSettings);
	CHECK_EQUAL(QSettings().value("BeatOffset").toInt(), 7);
	for (const char* szKey : {"BeatOffset", "ExerciseAssistant", "ExerciseList/File", "ExerciseList/Modified", "GraphLanes", "ExerciseAssistantDirect"})
	{
		QSettings().remove(szKey);
	}
}

TEST(exercisewindow, "all the scores of a folder are drawn in advance")
{
	QTemporaryDir cache; // Nothing is drawn
	const QVariant oldCache = QSettings().value("ExerciseList/Cache");
	QSettings().setValue("ExerciseList/Cache", cache.path());
	{
		ToolBench bench;
		Exercises& rExercises = bench.rExercises;
		const ExerciseList& list = rExercises.getList();
		QWidget* pDrawing = bench.pWindow->findChild<QWidget*>("widgetDrawing");
		QLabel* pLabel = bench.pWindow->findChild<QLabel*>("labelDrawing");
		QProgressBar* pProgress = bench.pWindow->findChild<QProgressBar*>("progressDrawing");
		QPushButton* pButton = bench.pWindow->findChild<QPushButton*>("buttonCancelDrawing");
		const auto isDrawing = [&rExercises]() {return rExercises.getState().contains("scores_being_drawn");};
		const auto wait = [&]() {for (int i=0; i<500 && isDrawing(); ++i) {bench.wait(20);} return !isDrawing();};
		const auto getCount = [&cache]() {return int(QDir(cache.path()).entryList(QDir::Files).size());};
		CHECK(pDrawing->isHidden());

		// One folder, another exercise is opened meanwhile
		emit bench.pWindow->findChild<ExercisesWidget*>()->signalDrawFolder(findId(list, "Level 1: first steps"));
		CHECK(isDrawing() && !pDrawing->isHidden() && !pProgress->isHidden());
		CHECK_EQUAL(pProgress->maximum(), 12);
		CHECK_EQUAL(pProgress->value(), 0);
		CHECK_EQUAL(pButton->text().toStdString(), "Cancel");
		CHECK(!rExercises.isDrawing() && bench.pWindow->findChild<ExerciseTree*>("treeExercises")->isEnabled());
		bench.use("open_exercise", {{"name", "Rolls"}});
		CHECK(rExercises.getPlayer().getState()==ExercisePlayer::READY);
		CHECK(wait());
		CHECK_EQUAL(getCount(), 13);
		CHECK_EQUAL(pLabel->text().toStdString(), "Scores ready: 12.");
		CHECK(pProgress->isHidden() && pButton->text()=="Close");
		pButton->click();
		CHECK(pDrawing->isHidden());

		// It waits while the user plays
		bench.use("edit_exercise_pack", {{"action", "draw_folder"}, {"folder", findId(list, "Level 2: beginner")}});
		CHECK(isDrawing());
		bench.use("play_exercise");
		bench.wait(500); // The current one is finished
		const int played = getCount();
		CHECK(played<=14 && isDrawing() && pLabel->text().contains("finished to play"));
		bench.wait(200);
		CHECK_EQUAL(getCount(), played);
		bench.use("stop_exercise");
		CHECK(wait());
		CHECK_EQUAL(getCount(), 25);

		// Cancelled, then the whole list: only the missing ones
		bench.pWindow->findChild<QMenu*>("menuProvidedLists")->actions()[3]->trigger();
		bench.pWindow->findChild<QAction*>("actionDrawAll")->trigger();
		CHECK_EQUAL(pProgress->maximum(), 19);
		for (int i=0; i<200 && getCount()<27; ++i)
		{
			bench.wait(10);
		}
		pButton->click();
		CHECK(!isDrawing() && pDrawing->isHidden());
		const int cancelled = getCount();
		bench.wait(300);
		CHECK_EQUAL(getCount(), cancelled);
		CHECK(cancelled<44);
		bench.use("edit_exercise_pack", {{"action", "draw_folder"}});
		const int done = rExercises.getState()["scores_being_drawn"].toObject()["done"].toInt(); // The next ones may already be drawn
		CHECK(done>=cancelled-25 && done<=19);
		CHECK(wait());
		CHECK_EQUAL(getCount(), 44);

		// The ones which can't be drawn. Another list stops everything
		QTemporaryDir dir;
		ExerciseList mine;
		for (const char* pSource : {"sn4 error", "sn4 #(system \"dir\")", "sn4 sn sn"})
		{
			ExerciseList::Node::Ptr pNode(new ExerciseList::Node);
			pNode->name = QString(pSource).mid(4, 6).trimmed();
			pNode->score.source = pSource;
			CHECK(mine.add(std::move(pNode)).isEmpty());
		}
		CHECK(mine.write(dir.filePath("mine.exercisepack")).isEmpty() && rExercises.openList(dir.filePath("mine.exercisepack")).isEmpty());
		CHECK(rExercises.drawFolder(ExerciseList::ROOT).isEmpty() && wait());
		CHECK_EQUAL(pLabel->text().toStdString(), "Scores ready: 1. Not drawn, open them to see why: error, #(syst");
		CHECK(!pDrawing->isHidden());
		CHECK_EQUAL(getCount(), 45);
		CHECK(rExercises.openProvidedList("Rock and metal").isEmpty() && pDrawing->isHidden());
		CHECK(rExercises.drawFolder(ExerciseList::ROOT).isEmpty() && isDrawing());
		CHECK(rExercises.newList().isEmpty() && !isDrawing());
		CHECK(!rExercises.drawFolder(ExerciseList::ROOT).isEmpty() && !rExercises.drawFolder(-5).isEmpty()); // Empty
		bench.refuse("edit_exercise_pack", {{"action", "draw_folder"}, {"folder", 99999}});
	}
	QSettings().setValue("ExerciseList/Cache", oldCache);
	ScoreCache::setDirectory(oldCache.toString());
}

namespace
{
	/// Plays all the notes on time, and stops at the end of the exercise
	/// @param wrongFrom Moments of the wrong notes: they are not played
	/// @param extraPad Hit with each note, where the score has nothing: extra hits
	void playExercise(WindowBench& bench, double wrongFrom=1000, double wrongTo=1000, int extraPad=Pad::UNKNOWN)
	{
		ExercisePlayer& rPlayer = bench.pWindow->findChild<Exercises*>()->getPlayer();
		CHECK(rPlayer.isPlaying());
		FakeAudioOutput::pInstance.load()->play(48000*20, PortMidiLibrary::now()-static_cast<long long>(230e9/rPlayer.getTake().tempo)); // Nearly all the count is already done
		const std::vector<Score::Note>& notes = rPlayer.getScore().getNotes();
		std::vector<size_t> waiting;
		int pass = -1;
		QElapsedTimer timer;
		timer.start();
		while (rPlayer.isPlaying() && timer.elapsed()<20000)
		{
			const ExercisePlayer::Position position = rPlayer.getPosition();
			if (position.count==0)
			{
				if (position.pass!=pass)
				{
					pass = position.pass;
					waiting.clear();
					for (size_t i=0; i<notes.size(); ++i)
					{
						if (notes[i].padType!=Pad::UNKNOWN && rPlayer.getTake().contains(notes[i]) && (notes[i].moment<wrongFrom || notes[i].moment>=wrongTo)) {waiting.push_back(i);}
					}
				}
				while (!waiting.empty() && notes[waiting.front()].moment<=position.moment)
				{
					bench.send(0x99, inputNote(notes[waiting.front()].padType), 100);
					if (extraPad!=Pad::UNKNOWN)
					{
						bench.send(0x99, inputNote(extraPad), 100);
					}
					waiting.erase(waiting.begin());
				}
			}
			bench.wait(1);
		}
		CHECK(rPlayer.getState()==ExercisePlayer::FINISHED);
		bench.wait(60); // The report
	}

	QTreeWidgetItem* getExerciseItem(WindowBench& bench)
	{
		return bench.pWindow->findChild<ExerciseTree*>("treeExercises")->findItem(bench.pWindow->findChild<Exercises*>()->getCurrent());
	}
}

TEST(analysis, "the pads of each recorded session are kept, and compared in the tab Analysis")
{
	// Two older sessions of the same drum kit, and one of another drum kit
	const QString path = QSettings().value("PadHistoryFile").toString();
	QFile::remove(path);
	const Trigger::List kitTriggers = createKit().getTriggers();
	const auto getName = [&kitTriggers](int padType)
	{
		const auto it = std::find_if(kitTriggers.begin(), kitTriggers.end(), [padType](const Trigger& trigger) {return trigger.padType==padType;});
		return it==kitTriggers.end() ? QString() : it->name;
	};
	const QString snare = getName(Pad::SNARE);
	CHECK(!snare.isEmpty());
	{
		PadHistory older;
		CHECK(older.open(path).isEmpty());
		for (int i=0; i<3; ++i)
		{
			PadHistory::Session session;
			session.id = QString("auto-2026120%1-200000.csv").arg(i+1);
			session.date = QDateTime(QDate(2026, 12, i+1), QTime(20, 0));
			session.kit = i==2 ? "Other kit" : "test";
			session.duration = 600;
			session.pads.push_back(PadHistory::Pad{snare, 300, 0, 0, i==2 ? 250 : 1});
			session.pads.push_back(PadHistory::Pad{getName(Pad::BASS_DRUM), 300, 0, 0, 0});
			CHECK(older.record(session).isEmpty());
		}
	}

	QTemporaryDir dir;
	{
		ToolBench bench;
		QLabel* pLabel = bench.pWindow->findChild<QLabel*>("labelPadHistory");
		CHECK(pLabel!=nullptr);
		QLabel* pTable = bench.pWindow->findChild<QLabel*>("labelPadHistoryTable");
		CHECK(pTable!=nullptr);
		CHECK(pLabel->text().startsWith("The pads of &quot;test&quot; are compared after 3 sessions with this drum kit: 2 for now."));
		CHECK(pTable->text().contains("<table") && pTable->text().contains(snare.toHtmlEscaped()) && !pLabel->text().contains("<table"));
		CHECK(bench.pWindow->findChildren<ChartView*>("chartPadHistory").isEmpty()); // Nothing is compared yet

		// A session where the snare is nearly always at the maximum
		CHECK(bench.use("start_drum_kit")["started"].toBool());
		for (int i=0; i<60; ++i)
		{
			bench.send(0x99, inputNote(Pad::SNARE), i%6 ? 127 : 100);
			bench.send(0x99, inputNote(Pad::BASS_DRUM), 100);
			bench.send(0x99, inputNote(Pad::TOM1), 90);
			bench.send(0x99, inputNote(Pad::RIGHT_CRASH), 110);
			bench.wait(2);
		}
		bench.wait(50);
		bench.use("stop_drum_kit");
		bench.wait(50);
		const QString text = pLabel->text();
		CHECK(text.startsWith("&quot;test&quot;: the last session, compared with the 2 sessions before."));
		CHECK(text.contains("Worse") && text.contains(snare.toHtmlEscaped()+": ") && text.contains("hits at the maximum velocity for 1000 hits in the last session"));
		CHECK(!text.contains("Better"));

		// Its curve: the two sessions before and this one, which is far above what is usual
		const QList<ChartView*> charts = bench.pWindow->findChildren<ChartView*>("chartPadHistory");
		CHECK_EQUAL(int(charts.size()), 1);
		if (charts.size()==1)
		{
			const ChartView::Chart& chart = charts[0]->getChart();
			CHECK(chart.kind==ChartView::LINES && chart.title.startsWith(snare+": hits at the maximum velocity"));
			CHECK_EQUAL(int(chart.labels.size()), 3);
			CHECK_EQUAL(int(chart.series[0].values.size()), 3);
			CHECK(chart.series[0].endState==ChartView::BAD && chart.series[0].endLabel.startsWith("Worse: "));
			CHECK(chart.series[0].values[2]>100*chart.reference && chart.referenceLabel.startsWith("Usually ") && chart.referenceLabel.endsWith(" for 1000 hits"));
			CHECK(chart.tips[2].contains("for 1000 hits"));
			CHECK(!charts[0]->grab().toImage().isNull());
		}

		// An assistant
		const QJsonObject json = bench.use("get_pad_history");
		CHECK_EQUAL(json["drum_kit"].toString().toStdString(), std::string("test"));
		CHECK_EQUAL(json["sessions"].toInt(), 3);
		CHECK_EQUAL(json["sessions_recorded"].toInt(), 4);
		CHECK_EQUAL(json["drum_kits"].toArray().size(), 2);
		CHECK_EQUAL(json["changes"].toArray().size(), 1);
		const QJsonObject change = json["changes"].toArray()[0].toObject();
		CHECK_EQUAL(change["trigger"].toString().toStdString(), snare.toStdString());
		CHECK_EQUAL(change["count_in_last_session"].toInt(), 50);
		CHECK_EQUAL(change["change"].toString().toStdString(), std::string("worse"));
		CHECK_EQUAL(change["history"].toArray().size(), 3);
		CHECK_EQUAL(change["history"].toArray()[2].toObject()["per_1000_hits"].toDouble(), change["per_1000_hits"].toDouble());
		CHECK_EQUAL(json["pads_of_last_session"].toArray().size(), 4);
		CHECK_EQUAL(bench.use("get_pad_history", QJsonObject{{"kit", "Other kit"}})["sessions"].toInt(), 1);
		CHECK(bench.use("get_pad_history", QJsonObject{{"kit", "Unknown"}})["summary"].toString().contains("No session of the drum kit"));

		// The drum kit is started again: another session. It is recorded by the export, then again when the drum kit is stopped: it is counted once
		bench.use("start_drum_kit");
		for (int i=0; i<10; ++i)
		{
			bench.send(0x99, inputNote(Pad::SNARE), 127);
			bench.wait(2);
		}
		bench.wait(50);
		bench.use("export_everything", QJsonObject{{"path", dir.filePath("export.zip")}});
		CHECK_EQUAL(bench.use("get_pad_history")["sessions_recorded"].toInt(), 5);
		CHECK(readZip(readFile(dir.filePath("export.zip"))).at("pad-history.json").contains("\"clipped\": 50"));
		for (int i=0; i<10; ++i)
		{
			bench.send(0x99, inputNote(Pad::SNARE), 127);
			bench.wait(2);
		}
		bench.wait(50);
		bench.use("stop_drum_kit");
		bench.wait(50);

		// Too short to be compared: the last long session is still the one which is displayed
		const QJsonObject again = bench.use("get_pad_history");
		CHECK_EQUAL(again["sessions_recorded"].toInt(), 5);
		CHECK_EQUAL(again["sessions"].toInt(), 3);
		CHECK_EQUAL(again["changes"].toArray()[0].toObject()["count_in_last_session"].toInt(), 50);
	}

	// Kept for the next time
	PadHistory kept;
	CHECK(kept.open(path).isEmpty());
	CHECK_EQUAL(int(kept.getSessions().size()), 5);
	CHECK_EQUAL(kept.getSessions().back().kit.toStdString(), std::string("test"));
	CHECK(kept.getSessions().back().pads.size()==1 && kept.getSessions().back().pads[0].hits==20 && kept.getSessions().back().pads[0].clipped==20);
	CHECK(kept.getSessions().back().id.startsWith("auto-") && kept.getSessions().back().id.endsWith(".csv"));
	QFile::remove(path);
}

TEST(reportwindow, "a report at the end of an exercise, and the color of the exercise in the list")
{
	FakeAudioOutput::Installer installer;
	const int ROLLS = 4;
	std::string firstText;
	{
		WindowBench bench;
		Exercises& rExercises = *bench.pWindow->findChild<Exercises*>();
		ScoreView* pView = bench.pWindow->findChild<ScoreView*>();
		ExerciseReportView* pReport = pView->getReportView();
		const auto isVisible = [pReport](const char* pName) {return !pReport->findChild<QWidget*>(pName)->isHidden();};
		selectExercise(bench, ROLLS);
		CHECK(!pView->isReportVisible());
		const Score& score = rExercises.getPlayer().getScore();
		const int barCount = score.getMeasureCount();
		CHECK(barCount>=2);
		CHECK_EQUAL(getExerciseItem(bench)->text(1).toStdString(), "");
		CHECK(getExerciseItem(bench)->parent()->text(1).startsWith("0 / "));

		// The last bar is missing
		rExercises.play(300, 1);
		CHECK(!pView->isReportVisible());
		playExercise(bench, (barCount-1)*score.getMeasures().front().length);
		CHECK(pView->isReportVisible() && pReport->isVisible());
		const ExerciseReport& report = pReport->getReport();
		CHECK(report.isComplete());
		CHECK_EQUAL(report.bars.back().right, 0);
		CHECK_EQUAL(report.bars.front().right, report.bars.front().count);
		CHECK_EQUAL(report.lastWorkBar, barCount-1);
		CHECK(isVisible("buttonReportWork") && isVisible("buttonReportNext"));
		CHECK(pReport->geometry().bottom()<pView->height() && pView->viewport()->height()+pReport->height()<=pView->height());
		const Statistics& statistics = rExercises.getStatistics();
		CHECK_EQUAL(int(statistics.getAttempts().size()), 1);
		CHECK_EQUAL(statistics.getAttempts()[0].played.right, report.played.right);
		CHECK_EQUAL(statistics.getAttempts()[0].kit.toStdString(), "test");
		CHECK_EQUAL(getExerciseItem(bench)->text(1).toStdString(), std::to_string(report.played.getPercent())+" % at 300");
		CHECK(!getExerciseItem(bench)->icon(1).isNull());

		// Only the wrong bars: the state of the exercise does not change
		const int workTempo = report.workTempo;
		CHECK_EQUAL(workTempo, 255);
		pReport->findChild<QPushButton*>("buttonReportWork")->click();
		const ExerciseTake& take = rExercises.getPlayer().getTake();
		CHECK(rExercises.getPlayer().isPractice() && take.lastMeasure==barCount-1 && take.firstMeasure>=barCount-2 && take.tempo==workTempo);
		CHECK(!pView->isReportVisible());
		bench.wait(30); // The bars are drawn
		playExercise(bench);
		CHECK(pReport->getReport().bPractice && pReport->getReport().grade==ExerciseReport::DONE);
		CHECK(rExercises.getProgress(*rExercises.getList().find(rExercises.getCurrent())).grade!=ExerciseReport::DONE);
		CHECK(statistics.getAttempts().size()==2 && statistics.getAttempts()[1].isPractice());

		// Without an error
		rExercises.play(300, 1);
		playExercise(bench);
		CHECK(pReport->getReport().grade==ExerciseReport::DONE && pReport->getReport().next==ExerciseReport::NEXT_EXERCISE);
		CHECK_EQUAL(getExerciseItem(bench)->text(1).toStdString(), "100 % at 300");
		CHECK(getExerciseItem(bench)->parent()->text(1).startsWith("1 / "));
		CHECK_EQUAL(rExercises.getProgress(*rExercises.getList().find(rExercises.getCurrent())).attemptCount, 2);

		// Stopped: the best attempt gives the color
		rExercises.play(300, 1);
		FakeAudioOutput::pInstance.load()->play(48000*20, PortMidiLibrary::now());
		while (rExercises.getPlayer().getPosition().count>0) {bench.wait(1);}
		bench.send(0x99, inputNote(Pad::SNARE), 100);
		bench.wait(100);
		rExercises.getPlayer().stop();
		CHECK(!pReport->getReport().isComplete());
		CHECK_EQUAL(getExerciseItem(bench)->text(1).toStdString(), "100 % at 300");

		// Closed by the user, until the next result
		pReport->findChild<QToolButton*>("buttonCloseReport")->click();
		CHECK(!pView->isReportVisible() && pView->viewport()->height()>pReport->height());
		firstText = getExerciseItem(bench)->text(1).toStdString();
	}

	// Another day
	WindowBench bench(QKeySequence(), false, false, true);
	selectExercise(bench, ROLLS);
	CHECK_EQUAL(getExerciseItem(bench)->text(1).toStdString(), firstText);
}

TEST(reportpads, "the list of the report is used with four pads")
{
	typedef ReportActions::Commands Commands;
	FakeAudioOutput::Installer installer;
	ToolBench bench;
	Exercises& rExercises = *bench.pWindow->findChild<Exercises*>();
	ExercisePlayer& rPlayer = rExercises.getPlayer();
	ScoreView* pView = bench.pWindow->findChild<ScoreView*>();
	ExerciseReportView* pReport = pView->getReportView();
	ReportActions* pActions = pReport->getActions();
	bool bActive = true;
	rExercises.setActiveFunction([&bActive]() {return bActive;});
	const auto hit = [&bench](Pad::Type type) {bench.send(0x99, inputNote(type), 100); bench.wait(80);};
	const auto hitAgain = [&bench, hit](Pad::Type type) {bench.wait(50); hit(type);};
	const auto hitLater = [&bench, hit](Pad::Type type) {bench.wait(320); hit(type);}; // Not the same movement as the last hit
	const auto waitReady = [&bench, pActions]()
	{
		for (int i=0; i<200 && pActions->getCommands().state!=Commands::READY; ++i) {bench.wait(20);}
		CHECK_EQUAL(int(pActions->getCommands().state), int(Commands::READY));
	};
	const auto getText = [pReport](const char* pName) {return pReport->findChild<QPushButton*>(pName)->text();};

	selectExercise(bench, 4);
	const int first = rExercises.getCurrent();
	hit(Pad::TOM3);
	CHECK(!rPlayer.isPlaying() && rExercises.getCurrent()==first); // Not without a report
	rExercises.practice(0, 0, 300, 1);
	playExercise(bench);
	CHECK(pView->isReportVisible());
	CHECK_EQUAL(int(pActions->getCommands().state), int(Commands::WAITING));
	CHECK(pActions->getCommands().seconds>=1 && pActions->getCommands().seconds<=2);
	CHECK_EQUAL(pActions->getCommands().up.name.toStdString(), "Tom 1");
	CHECK_EQUAL(pActions->getCommands().down.name.toStdString(), "Tom 2");
	CHECK_EQUAL(pActions->getCommands().choose.name.toStdString(), "Tom 3");
	CHECK_EQUAL(pActions->getCommands().cancel.name.toStdString(), "Snare");
	pReport->grab();

	// Too early: the user goes on playing, but they do not wait forever
	QElapsedTimer time;
	time.start();
	const ReportActions::Action best = pActions->getSelected();
	while (pActions->getCommands().state==Commands::WAITING && time.elapsed()<8000)
	{
		hit(Pad::TOM2);
		hit(Pad::LEFT_CRASH);
	}
	CHECK(time.elapsed()>3000 && time.elapsed()<6000);
	CHECK_EQUAL(int(pActions->getSelected()), int(best));

	// In the game
	waitReady();
	bActive = false;
	hitLater(Pad::TOM3);
	CHECK(!rPlayer.isPlaying());
	bench.wait(150);
	CHECK_EQUAL(int(pActions->getCommands().state), int(Commands::INACTIVE));
	bActive = true;
	waitReady();

	// Up and down, then back to the first one
	hitLater(Pad::LEFT_CRASH);
	CHECK_EQUAL(int(pActions->getSelected()), int(best));
	hitLater(Pad::TOM2);
	const ReportActions::Action second = pActions->getSelected();
	CHECK(second!=best && !rPlayer.isPlaying());
	hitAgain(Pad::TOM2); // The same pad can be hit quickly
	CHECK(pActions->getSelected()!=second);
	hitAgain(Pad::TOM1); // Not another one
	CHECK(pActions->getSelected()!=second);
	hitLater(Pad::TOM1);
	CHECK_EQUAL(int(pActions->getSelected()), int(second));
	hitLater(Pad::TOM1);
	CHECK_EQUAL(int(pActions->getSelected()), int(best));
	pReport->grab();
	for (int i=0; i<ReportActions::ACTION_COUNT && pActions->getSelected()!=ReportActions::AGAIN; ++i) {hitLater(Pad::TOM2);}
	hitLater(Pad::TOM3);
	CHECK(rPlayer.isPlaying() && !rPlayer.isPractice());
	CHECK_EQUAL(int(pActions->getCommands().state), int(Commands::OFF));
	hitLater(Pad::SNARE); // Nothing while playing
	CHECK(rPlayer.isPlaying());
	rPlayer.stop();
	waitReady();

	// Next exercise: its goal is displayed, then back to the first one
	for (int i=0; i<ReportActions::ACTION_COUNT && pActions->getSelected()!=ReportActions::NEXT; ++i) {hitLater(Pad::TOM2);}
	hitLater(Pad::TOM3);
	CHECK_EQUAL(rExercises.getCurrent(), rExercises.getList().getExercises()[5]->id);
	CHECK(pView->isReportVisible() && rPlayer.getState()==ExercisePlayer::READY);
	CHECK(getText("buttonReportAgain").startsWith("Play at ") && pReport->findChild<QPushButton*>("buttonReportWork")->isHidden());
	CHECK_EQUAL(int(pActions->getSelected()), int(ReportActions::AGAIN));
	waitReady();
	// A pad stays the same command if its element is another one: here a second snare
	for (const QJsonValue& trigger : bench.use("get_kit")["triggers"].toArray())
	{
		if (trigger["pad"]=="Tom 3")
		{
			bench.use("change_kit", QJsonObject{{"triggers", QJsonArray({QJsonObject{{"trigger", trigger["trigger"]}, {"element", "Snare"}}})}, {"reason", "Test"}});
			bench.answer(true);
			CHECK_EQUAL(bench.getLastChange().toStdString(), "accepted");
		}
	}
	waitReady();
	hitLater(Pad::TOM1); // The last one
	CHECK_EQUAL(int(pActions->getSelected()), int(ReportActions::PREVIOUS));
	hitLater(Pad::TOM3);
	CHECK_EQUAL(rExercises.getCurrent(), first);
	waitReady();

	// Closed, then opened again
	hitLater(Pad::SNARE);
	CHECK(!pView->isReportVisible());
	bench.wait(150);
	CHECK(pView->getHint().contains("Tom 3"));
	pView->viewport()->grab();
	hitLater(Pad::TOM2);
	CHECK(!pView->isReportVisible() && !rPlayer.isPlaying());
	hitLater(Pad::TOM3);
	CHECK(pView->isReportVisible() && !rPlayer.isPlaying());
	CHECK(pView->getHint().isEmpty());

	// Other pads
	rExercises.setPad(Exercises::COMMAND_CHOOSE, Pad::RIDE);
	hitLater(Pad::TOM3);
	CHECK(!rPlayer.isPlaying());
	hitLater(Pad::RIDE);
	CHECK(rPlayer.isPlaying());
	rPlayer.stop();
	bench.wait(50);

	// Not if the user does not want it
	QCheckBox* pCheckBox = bench.pWindow->findChild<QCheckBox*>("checkBoxDrumCommands");
	CHECK(pCheckBox->isChecked());
	pCheckBox->click();
	CHECK_EQUAL(int(pActions->getCommands().state), int(Commands::OFF));
	bench.wait(700);
	hit(Pad::RIDE);
	CHECK(!rPlayer.isPlaying());
	pCheckBox->click();
	CHECK(pActions->getCommands().state!=Commands::OFF);
}

TEST(reportpads, "a soft hit is a command, not a vibration")
{
	FakeAudioOutput::Installer installer;
	WindowBench bench;
	Exercises& rExercises = *bench.pWindow->findChild<Exercises*>();
	ReportActions* pActions = bench.pWindow->findChild<ScoreView*>()->getReportView()->getActions();
	rExercises.setActiveFunction([]() {return true;});
	const auto hit = [&bench](Pad::Type type, int velocity) {bench.send(0x99, inputNote(type), velocity);};
	const auto isMoved = [&bench, pActions](ReportActions::Action before)
	{
		bench.wait(80);
		return pActions->getSelected()!=before;
	};
	selectExercise(bench, 4);
	rExercises.practice(0, 0, 300, 1);
	playExercise(bench);
	for (int i=0; i<200 && pActions->getCommands().state!=ReportActions::Commands::READY; ++i) {bench.wait(20);}
	bench.wait(320);

	for (const int velocity : {1, 8, 19, 40, 60})
	{
		const ReportActions::Action before = pActions->getSelected();
		hit(Pad::TOM2, velocity);
		CHECK(isMoved(before));
		bench.wait(320);
	}

	// The pad vibrates or the stick rebounds: only one command
	ReportActions::Action before = pActions->getSelected();
	hit(Pad::TOM2, 100);
	CHECK(isMoved(before));
	bench.wait(50);
	before = pActions->getSelected();
	hit(Pad::TOM2, 20);
	hit(Pad::TOM1, 10);
	CHECK(!isMoved(before));

	// The vibration does not prevent the next hit
	hit(Pad::TOM2, 90);
	CHECK(isMoved(before));
	bench.wait(320);

	// It can be received before its hit: down only
	hit(Pad::TOM2, 100);
	bench.wait(400);
	before = pActions->getSelected();
	hit(Pad::TOM1, 5);
	hit(Pad::TOM2, 100);
	CHECK(isMoved(before));
	const ReportActions::Action after = pActions->getSelected();
	bench.wait(320);
	hit(Pad::TOM1, 30);
	CHECK(isMoved(after));
	CHECK_EQUAL(int(pActions->getSelected()), int(before));

	// The vibration of a pad which is not a command
	bench.wait(320);
	hit(Pad::LEFT_CRASH, 120);
	hit(Pad::TOM2, 15);
	CHECK(!isMoved(before));
}

TEST(reportsettings, "the user plays faster if the exercise is too easy")
{
	WindowBench bench;
	Exercises& rExercises = *bench.pWindow->findChild<Exercises*>();
	ExercisePlayer& rPlayer = rExercises.getPlayer();
	ExerciseReportView* pReport = bench.pWindow->findChild<ScoreView*>()->getReportView();
	QPushButton* pFaster = pReport->findChild<QPushButton*>("buttonReportFaster");
	selectExercise(bench, 4);
	ExerciseReport report;
	report.bHits = true;
	report.grade = ExerciseReport::DONE;
	report.next = ExerciseReport::NEXT_EXERCISE;
	report.goal.tempo = 90;
	report.played.tempo = 90;
	report.played.count = report.played.right = 10;
	report.played.passCount = 1;
	report.againTempo = 90;
	pReport->showReport(report, {}, ExerciseReportView::Neighbor(), {"Flams", "10 / 12", QString()});
	CHECK(pFaster->isHidden());
	report.fasterTempo = 95;
	pReport->showReport(report, {}, ExerciseReportView::Neighbor(), {"Flams", "10 / 12", QString()});
	CHECK(!pFaster->isHidden());
	CHECK_EQUAL(pFaster->text().toStdString(), "Play Faster at 95 bpm");
	CHECK_EQUAL(int(pReport->getActions()->getSelected()), int(ReportActions::NEXT)); // Only if the user wants it
	pFaster->click();
	CHECK(rPlayer.isPlaying() && !rPlayer.isPractice());
	CHECK_EQUAL(rPlayer.getTake().tempo, 95.);
	CHECK_EQUAL(bench.pWindow->findChild<QSpinBox*>("spinBoxTempo")->value(), 95);
	rPlayer.stop();
}

TEST(windowsongs, "the tab Progress tells what was done in a week, a month, a year or since the beginning, with its charts")
{
	const QTemporaryDir dir;
	YargListener::defaultDirectory = dir.path();
	ToolBench bench;
	Songs& rSongs = *bench.pWindow->findChild<Songs*>();
	WeekWidget* pWidget = bench.pWindow->findChild<WeekWidget*>();
	QDockWidget* pDock = bench.pWindow->findChild<QDockWidget*>("dockWidgetWeek");
	CHECK(pWidget && pDock);
	const auto getText = [pWidget](const char* pName) {return pWidget->findChild<QLabel*>(pName)->text().toStdString();};
	const auto waitFor = [&bench](const std::function<bool()>& condition)
	{
		for (int i=0; i<500 && !condition(); ++i)
		{
			bench.wait(10);
		}
		CHECK(condition());
	};

	// The songs of YARG are only read when the tab is displayed
	CHECK(!rSongs.getHistory().isRead() && !rSongs.getHistory().isReading());
	CHECK_EQUAL(pDock->windowTitle().toStdString(), std::string("Progress"));
	bench.use("show_view", QJsonObject{{"tab", "progress"}});
	bench.wait(50);
	CHECK(pWidget->isVisible());
	waitFor([&]() {return rSongs.getHistory().isRead() && !rSongs.getHistory().isReading();});
	bench.wait(50);
	CHECK_EQUAL(getText("labelWeekMessage"), std::string("Nothing was played in these seven days."));
	CHECK_EQUAL(getText("labelWeekSongs"), std::string("0"));
	CHECK(!pWidget->findChild<QComboBox*>("comboBoxWeekKit")->isVisibleTo(pWidget));
	CHECK(!pWidget->findChild<QToolButton*>("buttonWeekNext")->isEnabled());
	ChartView* pChartTime = pWidget->findChild<ChartView*>("chartWeekTime");
	ChartView* pChartResult = pWidget->findChild<ChartView*>("chartWeekResult");
	ChartView* pChartDifficulty = pWidget->findChild<ChartView*>("chartWeekDifficulty");
	ChartView* pChartPatterns = pWidget->findChild<ChartView*>("chartWeekPatterns");
	CHECK(pChartTime && pChartResult && pChartDifficulty && pChartPatterns);
	{
		// The same value everywhere: the scale is under it, not above 100 %
		ChartView chart;
		ChartView::Chart same;
		same.kind = ChartView::LINES;
		same.bFromZero = false;
		same.unit = " %";
		same.labels = QStringList{"a", "b"};
		same.tips = QStringList{"", ""};
		same.series.resize(1);
		same.series[0].values = {100, 100};
		chart.setChart(same);
		CHECK_EQUAL(chart.getTickTexts().join(" ").toStdString(), "90 95 100 %");
		same.series[0].values = {0, 0};
		same.unit.clear();
		chart.setChart(same);
		const QStringList ticks = chart.getTickTexts();
		CHECK_EQUAL(ticks.size(), 3);
		CHECK_EQUAL(ticks.join(" ").toStdString(), QString("%1 %2 %3").arg(QLocale().toString(0., 'f', 1), QLocale().toString(0.5, 'f', 1), QLocale().toString(1., 'f', 1)).toStdString());
	}
	CHECK(!pChartTime->isVisibleTo(pWidget) && !pChartResult->isVisibleTo(pWidget) && !pChartPatterns->isVisibleTo(pWidget)); // Nothing to draw
	CHECK(pWidget->findChild<QPushButton*>("buttonPeriodWeek")->isChecked());

	// An invented history: a record, a new song and a first full combo in the week
	FakeHistory history;
	history.today = QDate::currentDate();
	for (const char* szTitle : {"A", "B", "C"})
	{
		history.addSong(szTitle, "Rock", 3, 120);
	}
	history.addPlay("A", 20, 80);
	history.addPlay("B", 9, 90).kit = "Other";
	history.addPlay("A", 2, 85).kit = "Mine";
	history.addPlay("B", 1, 100).kit = "Mine";
	history.addPlay("C", 0, 60).kit = "Mine";
	rSongs.getHistory().setData(history.data);
	bench.wait(50);
	CHECK(pWidget->findChild<QLabel*>("labelWeekMessage")->isHidden());
	CHECK_EQUAL(getText("labelWeekSongs"), std::string("3"));
	CHECK_EQUAL(getText("labelWeekSongsDetail"), std::string("3 different ones. Seven days before: 1"));
	CHECK_EQUAL(getText("labelWeekDaysDetail"), std::string("Seven days before: 1"));
	CHECK_EQUAL(getText("labelWeekRecords"), std::string("2"));
	CHECK_EQUAL(getText("labelWeekRecordsDetail"), std::string("First full combos: 1"));
	CHECK_EQUAL(getText("labelWeekDays"), std::string("3 of 7"));
	CHECK_EQUAL(getText("labelWeekExercises"), std::string("0 min"));
	CHECK(pWidget->findChild<QLabel*>("labelWeekPeriod")->text().startsWith("Last seven days: "));
	QLabel* pLists = pWidget->findChild<QLabel*>("labelWeekLists");
	const QString lists = QTextDocumentFragment::fromHtml(pLists->text()).toPlainText();
	CHECK(lists.contains("Records beaten") && lists.contains("B - Band: 100 %, 90 % before") && lists.contains("A - Band: 85 %, 80 % before"));
	CHECK(lists.contains("New songs") && lists.contains("C - Band: 60 %") && lists.contains("First full combos"));
	CHECK(lists.indexOf("B - Band: 100 %")<lists.indexOf("A - Band: 85 %"));

	// The names of the songs are links, with what can be done with the song
	CHECK(pLists->text().contains("<a href=\"song:B\">B - Band</a>: 100 %"));
	{
		const QStringList actions = useMenu([pLists]() {emit pLists->linkActivated("song:B");}, "actionShowInSongs");
		CHECK(actions.contains("actionSongScore") && actions.contains("actionSongObjective") && actions.contains("actionShowInSongs"));
		CHECK_EQUAL(rSongs.getSelection().join(',').toStdString(), std::string("B"));
		CHECK(rSongs.getWidget()->isVisibleTo(bench.pWindow.get()));
	}

	// The charts: the seven days, after the seven days before
	{
		CHECK(pChartTime->isVisibleTo(pWidget) && pChartResult->isVisibleTo(pWidget) && pChartDifficulty->isVisibleTo(pWidget));
		CHECK(!pChartPatterns->isVisibleTo(pWidget)); // Not in a week
		const ChartView::Chart& time = pChartTime->getChart();
		CHECK_EQUAL(time.title.toStdString(), std::string("Minutes played each day"));
		CHECK(time.kind==ChartView::COLUMNS && time.separator==7);
		CHECK_EQUAL(int(time.labels.size()), 14);
		CHECK_EQUAL(int(time.series.size()), 2);
		CHECK_EQUAL(time.series[0].name.toStdString(), std::string("Songs in YARG"));
		CHECK(std::abs(time.series[0].values[13]-200/60.)<1e-9 && time.series[0].values[10]==0 && time.series[1].values[13]==0);
		CHECK(time.tips[13].contains("Songs in YARG: 3 min") && time.tips[10].isEmpty());
		const ChartView::Chart& result = pChartResult->getChart();
		CHECK(result.kind==ChartView::LINES && !result.bFromZero);
		CHECK(result.series[0].values[13]==60 && result.series[0].values[12]==100 && result.series[0].values[4]==90 && !ChartView::isValue(result.series[0].values[10]));
		CHECK_EQUAL(result.series[0].endLabel.toStdString(), QString("%1 %").arg(QLocale().toString(60., 'f', 1)).toStdString());
		CHECK_EQUAL(pChartDifficulty->getChart().series[0].values[13], 3.);

		// The place of a column, for its tool tip
		pWidget->resize(700, pWidget->sizeHint().height());
		bench.wait(30);
		CHECK_EQUAL(pChartTime->getLabelAt(QPoint(pChartTime->width()-14, pChartTime->height()/2)), 13);
		CHECK_EQUAL(pChartTime->getLabelAt(QPoint(1, pChartTime->height()/2)), -1); // The scale
		CHECK(!pChartTime->grab().toImage().isNull());
	}

	// A month, a year, everything
	const auto choose = [pWidget](const char* pName) {pWidget->findChild<QPushButton*>(pName)->click();};
	choose("buttonPeriodMonth");
	CHECK(pWidget->getReport().period==WeekReport::MONTH && pWidget->findChild<QPushButton*>("buttonPeriodMonth")->isChecked());
	CHECK(pWidget->findChild<QLabel*>("labelWeekPeriod")->text().startsWith("Last 30 days: "));
	CHECK_EQUAL(getText("labelWeekSongs"), std::string("5"));
	CHECK_EQUAL(getText("labelWeekSongsDetail"), std::string("3 different ones. 30 days before: 0"));
	CHECK_EQUAL(getText("labelWeekDays"), std::string("5 of 30"));
	CHECK_EQUAL(int(pChartTime->getChart().labels.size()), 30);
	CHECK_EQUAL(pChartTime->getChart().separator, 0);
	choose("buttonPeriodYear");
	CHECK(pWidget->getReport().period==WeekReport::YEAR);
	CHECK(pWidget->findChild<QLabel*>("labelWeekPeriod")->text().startsWith("Last 12 months: "));
	CHECK_EQUAL(int(pChartTime->getChart().labels.size()), 12);
	CHECK_EQUAL(pChartTime->getChart().title.toStdString(), std::string("Hours played each month"));
	CHECK_EQUAL(getText("labelWeekSongs"), std::string("5"));
	pWidget->findChild<QToolButton*>("buttonWeekPrevious")->click();
	CHECK(pWidget->getReport().ago==1 && pWidget->getReport().period==WeekReport::YEAR);
	CHECK_EQUAL(getText("labelWeekSongs"), std::string("0"));
	choose("buttonPeriodAll");
	CHECK(pWidget->getReport().period==WeekReport::ALL && pWidget->getReport().ago==0);
	CHECK(pWidget->findChild<QLabel*>("labelWeekPeriod")->text().startsWith("Everything since "));
	CHECK(!pWidget->findChild<QToolButton*>("buttonWeekPrevious")->isEnabled() && !pWidget->findChild<QToolButton*>("buttonWeekNext")->isEnabled());
	CHECK_EQUAL(getText("labelWeekSongsDetail"), std::string("3 different ones")); // Nothing before
	CHECK_EQUAL(getText("labelWeekDaysDetail"), std::string());
	CHECK(pChartTime->getChart().labels.size()>=1 && pChartTime->getChart().labels.size()<=2); // One month, two if the month has just begun
	choose("buttonPeriodWeek");
	CHECK(pWidget->getReport().period==WeekReport::WEEK && pWidget->findChild<QToolButton*>("buttonWeekPrevious")->isEnabled());

	// The seven days before, and back
	QToolButton* pPrevious = pWidget->findChild<QToolButton*>("buttonWeekPrevious");
	QToolButton* pNext = pWidget->findChild<QToolButton*>("buttonWeekNext");
	pPrevious->click();
	CHECK_EQUAL(pWidget->getReport().ago, 1);
	CHECK_EQUAL(getText("labelWeekSongs"), std::string("1"));
	CHECK(!pWidget->findChild<QLabel*>("labelWeekPeriod")->text().startsWith("Last"));
	CHECK(pNext->isEnabled());
	pNext->click();
	CHECK(pWidget->getReport().ago==0 && !pNext->isEnabled());

	// Two drum kits: the choice is there
	QComboBox* pKits = pWidget->findChild<QComboBox*>("comboBoxWeekKit");
	CHECK(pKits->isVisibleTo(pWidget));
	CHECK_EQUAL(pKits->count(), 3);
	pKits->setCurrentIndex(pKits->findData("Other"));
	emit pKits->activated(pKits->currentIndex());
	CHECK_EQUAL(pWidget->getReport().kit.toStdString(), std::string("Other"));
	CHECK_EQUAL(getText("labelWeekSongs"), std::string("0"));
	CHECK_EQUAL(pKits->currentData().toString().toStdString(), std::string("Other"));
	pKits->setCurrentIndex(0);
	emit pKits->activated(0);
	CHECK_EQUAL(getText("labelWeekSongs"), std::string("3"));

	// An exercise is played: the tab follows. In the tests, all the tabs are visible together
	selectExercise(bench, 4);
	bench.wait(30);
	bench.rExercises.play(300, 1);
	playExercise(bench);
	bench.use("show_view", QJsonObject{{"tab", "progress"}});
	bench.wait(50);
	CHECK_EQUAL(pWidget->getReport().week.attemptCount, 1);
	CHECK(getText("labelWeekExercisesDetail").rfind("1 attempts.", 0)==0);
	CHECK(pChartTime->getChart().series[1].values[13]>0); // The exercise of today
	CHECK(pWidget->findChild<QLabel*>("labelWeekLists")->text().contains("Exercises: goal reached for the first time"));

	// An assistant
	const QJsonObject json = bench.use("get_progress_report");
	CHECK_EQUAL(json["period"].toString().toStdString(), std::string("week"));
	CHECK_EQUAL(json["this_period"].toObject()["songs_played"].toInt(), 3);
	CHECK_EQUAL(json["this_period"].toObject()["exercise_attempts"].toInt(), 1);
	CHECK_EQUAL(json["records_beaten"].toArray().size(), 2);
	CHECK_EQUAL(json["drum_kits"].toArray().size(), 3); // With the one of the exercises
	CHECK_EQUAL(json["chart"].toArray().size(), 3); // The days where something was played
	CHECK_EQUAL(json["chart"].toArray()[2].toObject()["average_result_percent"].toDouble(), 60.);
	CHECK(json["chart"].toArray()[2].toObject()["exercise_minutes"].toInt()>=0);
	CHECK_EQUAL(bench.use("get_progress_report", QJsonObject{{"ago", 1}, {"kit", "Other"}})["this_period"].toObject()["songs_played"].toInt(), 1);
	const QJsonObject month = bench.use("get_progress_report", QJsonObject{{"period", "month"}});
	CHECK_EQUAL(month["this_period"].toObject()["songs_played"].toInt(), 5);
	CHECK_EQUAL(month["days"].toInt(), 30);
	CHECK_EQUAL(month["chart"].toArray().size(), 5);
	CHECK(!bench.use("get_progress_report", QJsonObject{{"period", "all"}}).contains("same_time_before"));
	CHECK(bench.refuse("get_progress_report", QJsonObject{{"ago", -1}}).contains("0 or more"));
	CHECK(bench.refuse("get_progress_report", QJsonObject{{"period", "decade"}}).contains("week, month, year or all"));
	CHECK(!bench.use("take_screenshot", QJsonObject{{"part", "progress"}}).contains("error"));
}

TEST(objectives, "the objectives and the fastest tempo of each technique are in the tab Progress")
{
	const QTemporaryDir dir;
	YargListener::defaultDirectory = dir.path();
	ToolBench bench;
	Songs& rSongs = *bench.pWindow->findChild<Songs*>();
	WeekWidget* pWidget = bench.pWindow->findChild<WeekWidget*>();
	bench.use("show_view", QJsonObject{{"tab", "progress"}});
	for (int i=0; i<500 && !(rSongs.getHistory().isRead() && !rSongs.getHistory().isReading()); ++i)
	{
		bench.wait(10);
	}
	bench.wait(50);
	PadBarsView* pObjectives = pWidget->findChild<PadBarsView*>("barsWeekObjectives");
	PadBarsView* pSpeeds = pWidget->findChild<PadBarsView*>("barsWeekSpeeds");
	ChartView* pChartSpeeds = pWidget->findChild<ChartView*>("chartWeekSpeeds");
	QLabel* pHelp = pWidget->findChild<QLabel*>("labelWeekObjectivesHelp");
	CHECK(pObjectives->isHidden() && !pHelp->isHidden() && pHelp->text().startsWith("None yet."));
	CHECK(pSpeeds->isHidden() && pChartSpeeds->isHidden() && pWidget->findChild<QLabel*>("labelWeekSpeeds")->isHidden() && pWidget->findChild<QLabel*>("labelWeekSpeedSongs")->isHidden());
	const auto getObjectives = [&bench]() {return bench.use("get_progress_report")["objectives"].toArray();};
	CHECK(getObjectives().isEmpty());

	// The snare: sixteenth notes at 120 which are right, sextuplets which are not. A song with sixteenth notes at 140 was never played
	FakeHistory history;
	history.today = QDate::currentDate();
	history.addSong("A", "Rock", 3, 120);
	history.addSong("B", "Rock", 3, 140);
	SongBeats faster;
	SongBeats::Row row;
	row.pattern = "0.1 12.1 24.1 36.1";
	row.count = 30;
	row.noteCount = 120;
	row.tempo = 140;
	faster.rows.push_back(row);
	history.data.songs["B"].beats = faster;
	history.data.songs["A"].beats = faster;
	history.data.songs["A"].beats.rows[0].tempo = 120;
	{
		SongHistory::Play& rPlay = history.addPlay("A", 0, 96); // Not some days ago: it can be another month, which makes a curve
		history.addRow(rPlay, "0.1 12.1 24.1 36.1", SongBeats::FAST, 30, {0, 0, 0, 0});
		history.addRow(rPlay, "0.1 8.1 16.1 24.1 32.1 40.1", SongBeats::VERY_FAST, 20, {0.5, 0.5, 0.5, 0.5, 0.5, 0.5});
	}
	rSongs.getHistory().setData(history.data);
	bench.wait(50);
	CHECK(!pSpeeds->isHidden() && pChartSpeeds->isHidden()); // A week has no curve
	CHECK_EQUAL(int(pSpeeds->getRows().size()), int(TechniqueSpeed::COUNT));
	const PadBarsView::Row snare = pSpeeds->getRows()[TechniqueSpeed::SNARE];
	CHECK_EQUAL(snare.name.toStdString(), std::string("Snare"));
	CHECK_EQUAL(snare.value.toStdString(), std::string("120 bpm"));
	CHECK(snare.percent>0 && snare.target>snare.percent && snare.detail.endsWith(" % at 180") && snare.tip.contains("Right up to 120 bpm"));
	const PadBarsView::Row kick = pSpeeds->getRows()[TechniqueSpeed::KICK];
	CHECK(kick.value=="-" && kick.percent==0 && kick.target<0 && kick.detail=="No note yet.");
	CHECK(pWidget->findChild<QLabel*>("labelWeekSpeedsHelp")->text().startsWith("The tempo at which its notes would be sixteenth notes, with 90 % of right notes or more."));
	CHECK(pWidget->findChild<QLabel*>("labelWeekSpeedSongs")->text().contains("<a href=\"song:B\">B - Band</a>"));
	const QString songs = QTextDocumentFragment::fromHtml(pWidget->findChild<QLabel*>("labelWeekSpeedSongs")->text()).toPlainText();
	CHECK(songs.contains("Songs a little faster, to try") && songs.contains("Snare") && songs.contains("B - Band (140 bpm)") && !songs.contains("A - Band"));
	const QJsonObject speeds = bench.use("get_progress_report")["technique_speeds"].toObject();
	const QJsonObject snareJson = speeds["techniques"].toArray().at(TechniqueSpeed::SNARE).toObject();
	CHECK(snareJson["technique"]=="snare" && snareJson["right_up_to_bpm"]==120 && snareJson["too_fast_bpm"]==180);
	CHECK_EQUAL(snareJson["songs_a_little_faster"].toArray().at(0)["name"].toString().toStdString(), std::string("B - Band"));

	// A year: a point for each month where it is known. One month is not a curve
	pWidget->findChild<QPushButton*>("buttonPeriodYear")->click();
	bench.wait(30);
	CHECK(pChartSpeeds->isHidden() && !pSpeeds->isHidden());
	{
		SongHistory::Play& rPlay = history.addPlay("A", 100, 90);
		history.addRow(rPlay, "0.1 16.1 32.1", SongBeats::MEDIUM, 40, {0, 0, 0}); // Triplets: 90 bpm
		std::rotate(history.data.plays.begin(), history.data.plays.end()-1, history.data.plays.end()); // The oldest one first
	}
	rSongs.getHistory().setData(history.data);
	bench.wait(50);
	CHECK(!pChartSpeeds->isHidden());
	const ChartView::Chart chart = pChartSpeeds->getChart();
	CHECK_EQUAL(int(chart.series.size()), 1);
	CHECK(chart.series[0].name=="Snare" && chart.series[0].color==TechniqueSpeed::SNARE && chart.series[0].endLabel=="120 bpm" && chart.kind==ChartView::LINES);
	CHECK_EQUAL(chart.unit.toStdString(), std::string(" bpm"));
	CHECK(std::count(chart.series[0].values.begin(), chart.series[0].values.end(), 90.)>=1 && chart.series[0].values.back()==120.);
	pWidget->findChild<QPushButton*>("buttonPeriodWeek")->click();
	bench.wait(30);

	// A song: 97 % of right notes. 96 % until now
	CHECK(bench.refuse("edit_objectives", QJsonObject{{"action", "add_song"}, {"song_id", "A"}}).contains("not both"));
	CHECK(bench.refuse("edit_objectives", QJsonObject{{"action", "add_song"}, {"song_id", "A"}, {"full_combo", true}, {"right_notes_percent", 97}}).contains("not both"));
	CHECK(bench.refuse("edit_objectives", QJsonObject{{"action", "add_song"}, {"song_id", "A"}, {"right_notes_percent", 30}}).contains("between 50 and 100"));
	CHECK(bench.refuse("edit_objectives", QJsonObject{{"action", "add_song"}, {"song_id", "Z"}, {"full_combo", true}}).contains("list_songs"));
	CHECK(bench.refuse("edit_objectives", QJsonObject{{"action", "forget"}}).contains("add_song"));
	QJsonArray objectives = bench.use("edit_objectives", QJsonObject{{"action", "add_song"}, {"song_id", "A"}, {"right_notes_percent", 97}})["objectives"].toArray();
	CHECK_EQUAL(int(objectives.size()), 1);
	const QString percentText = QLocale().toString(96., 'f', 1)+" %";
	CHECK(objectives.at(0)["name"]=="A - Band" && objectives.at(0)["kind"]=="song" && objectives.at(0)["objective"]=="97 % of right notes" && !objectives.at(0)["reached"].toBool());
	CHECK_EQUAL(objectives.at(0)["now"].toString().toStdString(), percentText.toStdString());
	CHECK(objectives.at(0)["right_notes_percent"]==97 && !objectives.at(0)["full_combo"].toBool() && !objectives.at(0).toObject().contains("reached_on"));
	CHECK(bench.refuse("edit_objectives", QJsonObject{{"action", "add_song"}, {"song_id", "A"}, {"right_notes_percent", 97}}).contains("already"));
	bench.wait(30);
	CHECK(!pObjectives->isHidden() && pHelp->isHidden());
	CHECK_EQUAL(int(pObjectives->getRows().size()), 1);
	PadBarsView::Row song = pObjectives->getRows()[0];
	CHECK(song.name=="A - Band" && song.percent==96 && song.target==97 && !song.bDone && song.value==percentText && song.detail=="objective: 97 %" && song.tip.contains("Your best result"));

	// A full combo of a song which was never played
	objectives = bench.use("edit_objectives", QJsonObject{{"action", "add_song"}, {"song_id", "B"}, {"full_combo", true}})["objectives"].toArray();
	CHECK_EQUAL(int(objectives.size()), 2);
	CHECK(objectives.at(1)["objective"]=="full combo" && objectives.at(1)["full_combo"].toBool() && objectives.at(1)["text"]=="objective: full combo, not played yet");
	bench.wait(30);
	CHECK(pObjectives->getRows()[1].target==100 && pObjectives->getRows()[1].percent==0 && pObjectives->getRows()[1].value=="-");

	// The dialog of the songs
	{
		ObjectiveDlg dialog("A - Band", percentText, 97);
		QSpinBox* pPercent = dialog.findChild<QSpinBox*>("spinObjectivePercent");
		CHECK(dialog.getPercent()==97 && pPercent->isEnabled() && pPercent->minimum()==50 && pPercent->maximum()==100);
		CHECK(dialog.findChild<QLabel*>("labelObjectiveBest")->text()=="Your best result: "+percentText);
		dialog.findChild<QRadioButton*>("radioObjectiveFullCombo")->setChecked(true);
		CHECK(dialog.getPercent()==Objective::FULL_COMBO && !pPercent->isEnabled());
		CHECK(ObjectiveDlg("B - Band", QString(), 90).findChild<QLabel*>("labelObjectiveBest")->text()=="You have not played it yet.");
	}

	// 98 % today: reached, and it stays reached with a slower play or without this play
	history.addPlay("A", 0, 98);
	history.addPlay("A", 0, 50).result.speed = 0.5;
	rSongs.getHistory().setData(history.data);
	bench.wait(50);
	song = pObjectives->getRows()[0];
	const QString reached = "reached on "+QLocale().toString(QDate::currentDate(), QLocale::ShortFormat);
	CHECK(song.bDone && song.percent==98 && song.detail==reached);
	CHECK(pObjectives->getRows()[0].bLink);
	CHECK(useMenu([&]() {clickOn(pObjectives, pObjectives->getNameRect(0).center());}).contains("actionSongScore"));
	objectives = getObjectives();
	CHECK(objectives.at(0)["reached"].toBool() && objectives.at(0)["reached_on"]==QDate::currentDate().toString(Qt::ISODate) && !objectives.at(1)["reached"].toBool());
	history.data.plays.pop_back();
	history.data.plays.pop_back();
	rSongs.getHistory().setData(history.data);
	bench.wait(50);
	CHECK(pObjectives->getRows()[0].bDone && pObjectives->getRows()[0].percent==96 && pObjectives->getRows()[0].detail==reached);

	// The exercises of a folder, from the menu of the list
	selectExercise(bench, 4);
	bench.wait(30);
	const int id = bench.rExercises.getCurrent();
	ExerciseTree* pTree = bench.pWindow->findChild<ExerciseTree*>("treeExercises");
	QTreeWidgetItem* pFolder = pTree->findItem(id)->parent();
	const int folder = pTree->getFolderId(pFolder);
	Objective::Item item;
	CHECK(bench.rExercises.createObjective({folder}, item).isEmpty());
	const int count = int(item.exercises.size());
	CHECK(count>1 && item.name==pFolder->text(0) && item.kind==Objective::EXERCISES);
	emit bench.pWindow->findChild<ExercisesWidget*>()->signalObjective({folder});
	bench.wait(30);
	CHECK_EQUAL(int(pObjectives->getRows().size()), 3);
	PadBarsView::Row exercises = pObjectives->getRows()[2];
	CHECK(exercises.name==item.name && exercises.percent==0 && exercises.target<0 && !exercises.bDone && exercises.detail=="exercises done");
	CHECK_EQUAL(exercises.value.toStdString(), QString("0 / %1").arg(count).toStdString());
	CHECK(bench.refuse("edit_objectives", QJsonObject{{"action", "add_exercises"}, {"ids", QJsonArray{folder}}}).contains("already"));
	CHECK(bench.refuse("edit_objectives", QJsonObject{{"action", "add_exercises"}, {"ids", QJsonArray{987654}}}).contains("list_exercises"));
	CHECK(bench.refuse("edit_objectives", QJsonObject{{"action", "add_exercises"}}).contains("no exercise"));

	// One exercise alone, done when it is played
	objectives = bench.use("edit_objectives", QJsonObject{{"action", "add_exercises"}, {"ids", QJsonArray{id}}})["objectives"].toArray();
	CHECK_EQUAL(int(objectives.size()), 4);
	CHECK(objectives.at(3)["kind"]=="exercises" && objectives.at(3)["exercises"]==1 && objectives.at(3)["now"]=="0 / 1" && objectives.at(3)["objective"]=="exercise done");
	CHECK_EQUAL(objectives.at(3)["name"].toString().toStdString(), bench.rExercises.getCurrentNode()->name.toStdString());
	bench.rExercises.play(300, 1);
	playExercise(bench);
	bench.use("show_view", QJsonObject{{"tab", "progress"}});
	bench.wait(50);
	CHECK(pObjectives->getRows()[3].bDone && pObjectives->getRows()[3].value=="1 / 1" && pObjectives->getRows()[3].detail==reached);
	exercises = pObjectives->getRows()[2];
	CHECK(!exercises.bDone && exercises.percent==100/count && exercises.value==QString("1 / %1").arg(count));

	// A click on an objective displays its exercise, or the next one which is not done
	QDockWidget* pDockExercises = bench.pWindow->findChild<QDockWidget*>("dockWidgetExercises");
	clickOn(pObjectives, pObjectives->getNameRect(2).center());
	bench.wait(50);
	CHECK(bench.rExercises.getCurrent()!=id && pTree->getFolderId(pTree->findItem(bench.rExercises.getCurrent())->parent())==folder);
	CHECK(!pDockExercises->visibleRegion().isEmpty());
	clickOn(pObjectives, pObjectives->getNameRect(3).center());
	bench.wait(50);
	CHECK_EQUAL(bench.rExercises.getCurrent(), id);

	// The same one by the title of its score, as in the tab Analysis, and in the list of the goals
	const QString key = bench.rExercises.getCurrentNode()->getKey();
	CHECK(!bench.rExercises.getPlayedTakes().empty());
	CHECK_EQUAL(bench.rExercises.findKey(bench.rExercises.getPlayedTakes().back().first).toStdString(), key.toStdString());
	CHECK(bench.rExercises.findKey("Nothing").isEmpty() && bench.rExercises.findNext(QStringList("Nothing"))==ExerciseList::ROOT);
	{
		// The same bars of two songs have the same title: the one which was played
		const QString title = "Bars 5 to 8: slow";
		QStringList keys;
		for (const QString& songName : {QString("First song"), QString("Second song")})
		{
			std::vector<int> ids;
			CHECK_EQUAL(bench.rExercises.addSong(songName, "Bars 5 to 8", {SongPassage::Exercise{"1. Slow", "% "+songName+"\n\\header { title = \""+title+"\" }\n", 100, 1}}, Exercises::Callback(), &ids).toStdString(), "");
			CHECK(ids.size()==1 && bench.rExercises.getList().find(ids[0])->score.title==title);
			keys << bench.rExercises.getList().find(ids[0])->getKey();
		}
		CHECK(keys[0]!=keys[1]);
		const ExerciseTake take = bench.rExercises.getPlayedTakes().back().second;
		for (int i : {1, 0})
		{
			bench.rExercises.addPlayedTake(title, take, keys[i]);
			CHECK_EQUAL(bench.rExercises.findKey(title).toStdString(), keys[i].toStdString());
		}
	}
	selectExercise(bench, 0);
	QLabel* pLists = pWidget->findChild<QLabel*>("labelWeekLists");
	CHECK(pLists->text().contains("<a href=\"exercise:"+key+"\">"));
	emit pLists->linkActivated("exercise:"+key);
	bench.wait(50);
	CHECK_EQUAL(bench.rExercises.getCurrent(), id);
	bench.use("show_view", QJsonObject{{"tab", "progress"}});
	bench.wait(50);
	CHECK(!pSpeeds->getRows()[TechniqueSpeed::SNARE].value.isEmpty()); // The exercise is read with the songs

	// Removed from the tab, or by the assistant. They are kept with the statistics
	CHECK_EQUAL(int(bench.rExercises.getStatistics().getObjectives().size()), 4);
	pWidget->removeObjective(1);
	bench.wait(30);
	CHECK_EQUAL(int(pObjectives->getRows().size()), 3);
	CHECK(pObjectives->getRows()[1].name==item.name);
	const qint64 last = getObjectives().at(2)["id"].toInteger();
	CHECK(bench.refuse("edit_objectives", QJsonObject{{"action", "remove"}, {"objective_id", 987654}}).contains("does not exist"));
	CHECK_EQUAL(int(bench.use("edit_objectives", QJsonObject{{"action", "remove"}, {"objective_id", last}})["objectives"].toArray().size()), 2);
	bench.wait(30);
	CHECK_EQUAL(int(pObjectives->getRows().size()), 2);
	CHECK_EQUAL(int(bench.rExercises.getStatistics().getObjectives().size()), 2);
	CHECK(!bench.use("take_screenshot", QJsonObject{{"part", "progress"}}).contains("error"));
}

TEST(reportsettings, "the wheel only changes the field where the user has clicked")
{
	WindowBench bench;
	selectExercise(bench, 0);
	bench.wait(30);
	QSpinBox* pTempo = bench.pWindow->findChild<QSpinBox*>("spinBoxTempo");
	QSpinBox* pRepeat = bench.pWindow->findChild<QSpinBox*>("spinBoxRepeat");
	QComboBox* pState = bench.pWindow->findChild<QComboBox*>("comboBoxState");
	const auto turnWheel = [](QWidget* pWidget, int delta)
	{
		const QPointF position(5, 5);
		QWheelEvent event(position, pWidget->mapToGlobal(position), QPoint(), QPoint(0, delta), Qt::NoButton, Qt::NoModifier, Qt::NoScrollPhase, false);
		QApplication::sendEvent(pWidget, &event);
	};
	const auto click = [](QWidget* pWidget)
	{
		QWidget* pEdit = pWidget->findChild<QLineEdit*>();
		const QPointF position(5, 5);
		QMouseEvent event(QEvent::MouseButtonPress, position, pEdit->mapToGlobal(position), Qt::LeftButton, Qt::LeftButton, Qt::NoModifier);
		QApplication::sendEvent(pEdit, &event);
	};
	const int tempo = pTempo->value();
	turnWheel(pTempo, 120);
	CHECK_EQUAL(pTempo->value(), tempo);
	click(pTempo);
	turnWheel(pTempo, 120); // Forward: faster
	CHECK_EQUAL(pTempo->value(), tempo+1);
	turnWheel(pTempo, -120);
	CHECK_EQUAL(pTempo->value(), tempo);
	turnWheel(pRepeat, 120);
	CHECK_EQUAL(pRepeat->value(), 1);
	const int state = pState->currentIndex();
	turnWheel(pState, -120);
	CHECK_EQUAL(pState->currentIndex(), state);
	CHECK(pState->focusPolicy()==Qt::StrongFocus); // Not the wheel

	// Another application, then back. Then another field
	const auto leave = [pTempo](Qt::FocusReason reason)
	{
		QFocusEvent event(QEvent::FocusOut, reason);
		QApplication::sendEvent(pTempo, &event);
	};
	leave(Qt::ActiveWindowFocusReason);
	turnWheel(pTempo, 120);
	CHECK_EQUAL(pTempo->value(), tempo+1);
	leave(Qt::MouseFocusReason);
	turnWheel(pTempo, 120);
	CHECK_EQUAL(pTempo->value(), tempo+1);

	// Click while the exercise is played: the field is disabled
	pTempo->setEnabled(false);
	click(pTempo);
	pTempo->setEnabled(true);
	turnWheel(pTempo, 120);
	CHECK_EQUAL(pTempo->value(), tempo+1);

	// -5 and +5, in the tab and on the full screen
	bench.pWindow->findChild<QPushButton*>("buttonFasterExercise")->click();
	CHECK_EQUAL(pTempo->value(), tempo+6);
	bench.pWindow->findChild<QPushButton*>("buttonSlowerFullScreen")->click();
	CHECK_EQUAL(pTempo->value(), tempo+1);
	bench.pWindow->findChild<QPushButton*>("buttonFasterFullScreen")->click();
	CHECK_EQUAL(pTempo->value(), tempo+6);

	// Space plays the exercise, also from the tempo, but it is a character in a text
	const auto isTaken = [](QWidget* pWidget)
	{
		QKeyEvent event(QEvent::ShortcutOverride, Qt::Key_Space, Qt::NoModifier, " ");
		event.ignore();
		QApplication::sendEvent(pWidget, &event);
		return event.isAccepted();
	};
	CHECK(!isTaken(pTempo) && !isTaken(pState) && !isTaken(bench.pWindow->findChild<QCheckBox*>("checkBoxColors")));
	CHECK(isTaken(bench.pWindow->findChild<QLineEdit*>("editSearch")));
	ScoreView* pView = bench.pWindow->findChild<ScoreView*>();
	QShortcut* pShortcut = pView->findChild<QShortcut*>(QString(), Qt::FindDirectChildrenOnly);
	CHECK(pShortcut && pShortcut->key()==QKeySequence(Qt::Key_Space) && !pShortcut->autoRepeat());
	ExercisePlayer& rPlayer = bench.pWindow->findChild<Exercises*>()->getPlayer();
	emit pShortcut->activated();
	CHECK(rPlayer.isPlaying());
	CHECK(!bench.pWindow->findChild<QPushButton*>("buttonFasterExercise")->isEnabled() && !bench.pWindow->findChild<QPushButton*>("buttonSlowerFullScreen")->isEnabled());
	emit pShortcut->activated();
	CHECK(!rPlayer.isPlaying());
}

TEST(reportsettings, "the pads of the report are chosen by the user or by an assistant")
{
	{
		ToolBench bench;
		Exercises& rExercises = bench.rExercises;
		const auto getPad = [&rExercises](Exercises::DrumCommand command) {return Exercises::getCommandPadName(rExercises.getPad(command)).toStdString();};
		bool bDone = false;
		Test::isDialogExpected() = true;
		onNextWindow([&bDone, getPad](QWidget* pWindow)
		{
			QComboBox* pUp = pWindow->findChild<QComboBox*>("comboBoxUp");
			CHECK(pUp && pUp->currentText()=="Tom 1");
			CHECK_EQUAL(pWindow->findChild<QComboBox*>("comboBoxCancel")->currentText().toStdString(), "Snare");
			pUp->setCurrentIndex(pUp->findText("Tom 2")); // They are exchanged
			emit pUp->activated(pUp->currentIndex());
			CHECK_EQUAL(getPad(Exercises::COMMAND_UP), "Tom 2");
			CHECK_EQUAL(pWindow->findChild<QComboBox*>("comboBoxDown")->currentText().toStdString(), "Tom 1");
			bDone = true;
			pWindow->close();
		});
		bench.pWindow->findChild<QPushButton*>("buttonCommandPads")->click();
		Test::isDialogExpected() = false;
		CHECK(bDone);
		bench.use("change_settings", QJsonObject{{"changes", QJsonObject{{"exercises.pads.close", "Crash"}}}, {"reason", "Test"}});
		CHECK_EQUAL(getPad(Exercises::COMMAND_CANCEL), "Crash");
		CHECK(!bench.refuse("change_settings", QJsonObject{{"changes", QJsonObject{{"exercises.pads.close", "Cowbell"}}}, {"reason", "Test"}}).isEmpty());
	}

	// Another day
	WindowBench bench(QKeySequence(), false, false, true);
	const Exercises& exercises = *bench.pWindow->findChild<Exercises*>();
	CHECK_EQUAL(exercises.getPad(Exercises::COMMAND_UP), int(Pad::TOM2));
	CHECK_EQUAL(exercises.getPad(Exercises::COMMAND_DOWN), int(Pad::TOM1));
	CHECK_EQUAL(exercises.getPad(Exercises::COMMAND_CHOOSE), int(Pad::TOM3));
	CHECK_EQUAL(Exercises::getCommandPadName(exercises.getPad(Exercises::COMMAND_CANCEL)).toStdString(), "Crash");
}

TEST(reportsettings, "the check of the force is kept")
{
	{
		ToolBench bench;
		const ScoreMatcher::ForceCheck& check = bench.rExercises.getPlayer().getForceCheck();
		CHECK(check==ScoreMatcher::ForceCheck());
		bench.use("change_settings", QJsonObject{{"changes", QJsonObject{{"exercises.check_force", false}, {"exercises.accent_percent", 35}}}, {"reason", "Test"}});
		CHECK(!check.bChecked);
		CHECK_EQUAL(check.accentPercent, 35);
		QSpinBox* pGhosts = bench.pWindow->findChild<QSpinBox*>("spinBoxGhosts");
		CHECK(!pGhosts->isEnabled());
		bench.use("change_settings", QJsonObject{{"changes", QJsonObject{{"exercises.check_force", true}}}, {"reason", "Test"}});
		CHECK(pGhosts->isEnabled());
		pGhosts->setValue(48);
		CHECK_EQUAL(check.ghostLimit, 48);
		CHECK_EQUAL(bench.getValue("exercises.ghost_limit").toInt(), 48);
		QWheelEvent wheel(QPointF(5, 5), pGhosts->mapToGlobal(QPointF(5, 5)), QPoint(), QPoint(0, 120), Qt::NoButton, Qt::NoModifier, Qt::NoScrollPhase, false);
		QApplication::sendEvent(pGhosts, &wheel);
		CHECK_EQUAL(pGhosts->value(), 48);
		CHECK(!bench.refuse("change_settings", QJsonObject{{"changes", QJsonObject{{"exercises.ghost_limit", 200}}}, {"reason", "Test"}}).isEmpty());
		bench.pWindow->findChild<QCheckBox*>("checkBoxForce")->setChecked(false);
	}
	WindowBench bench(QKeySequence(), false, false, true);
	const ScoreMatcher::ForceCheck& check = bench.pWindow->findChild<Exercises*>()->getPlayer().getForceCheck();
	CHECK(!check.bChecked);
	CHECK_EQUAL(check.ghostLimit, 48);
	CHECK_EQUAL(check.accentPercent, 35);
	CHECK(!bench.pWindow->findChild<QCheckBox*>("checkBoxForce")->isChecked());
	CHECK_EQUAL(bench.pWindow->findChild<QSpinBox*>("spinBoxAccents")->value(), 35);
	CHECK(!bench.pWindow->findChild<QPushButton*>("buttonLearnForce")->isEnabled());
}

TEST(reportsettings, "the precise timing of YARG is an option which is kept, and the last result follows it")
{
	{
		ToolBench bench;
		ExercisePlayer& rPlayer = bench.rExercises.getPlayer();
		QCheckBox* pCheckBox = bench.pWindow->findChild<QCheckBox*>("checkBoxPreciseTime");
		CHECK(pCheckBox && !pCheckBox->isChecked() && !rPlayer.isPreciseTime());
		CHECK(pCheckBox->toolTip().contains("70 ms") && pCheckBox->toolTip().contains("65 ms") && pCheckBox->toolTip().contains("25 ms"));
		CHECK(!bench.getValue("exercises.precise_timing").toBool());

		// An exercise where the first hit is 67 ms late
		ExerciseTake take;
		const Score original = FakeLilypond::read(FakeLilypond::getFiles()[4]);
		CHECK_EQUAL(take.score.load(original.getSvg(), original.toJson()["notes"].toString().toUtf8()).toStdString(), "");
		take.tempo = 40;
		take.begin = 1000;
		const double WHOLE = 6000;
		std::vector<ScoreMatcher::Hit> hits;
		for (const Score::Note& note : take.score.getNotes())
		{
			take.expected.push_back(ScoreMatcher::Expected{1000+(note.moment+take.score.getOffset())*WHOLE, note.padType, note.hiHat, note.bGrace, note.force, 0});
			if (note.padType>=0)
			{
				hits.push_back(ScoreMatcher::Hit());
				hits.back().time = int(take.expected.back().time)+(hits.size()==1 ? 67 : 0);
				hits.back().padType = note.padType;
				hits.back().hiHat = note.hiHat;
				hits.back().velocity = 100;
			}
		}
		take.end = int(1000+take.score.getDuration(40)*1000);
		rPlayer.setTake(take, hits);
		const int right = rPlayer.getReport().all.right;
		CHECK(rPlayer.getReport().notes[0].hit==0 && rPlayer.getReport().notes[0].difference==67);

		pCheckBox->click();
		CHECK(rPlayer.isPreciseTime() && rPlayer.getTake().bPrecise);
		CHECK(rPlayer.getReport().notes[0].status==ScoreMatcher::MISSING);
		CHECK_EQUAL(rPlayer.getReport().all.right, right-1);
		CHECK(bench.getValue("exercises.precise_timing").toBool());
		bench.use("change_settings", QJsonObject{{"changes", QJsonObject{{"exercises.precise_timing", false}}}, {"reason", "Test"}});
		CHECK(!pCheckBox->isChecked() && !rPlayer.isPreciseTime());
		CHECK_EQUAL(rPlayer.getReport().all.right, right);
		bench.use("change_settings", QJsonObject{{"changes", QJsonObject{{"exercises.precise_timing", true}}}, {"reason", "Test"}});
		CHECK(pCheckBox->isChecked());
	}
	WindowBench bench(QKeySequence(), false, false, true);
	CHECK(bench.pWindow->findChild<Exercises*>()->getPlayer().isPreciseTime());
	CHECK(bench.pWindow->findChild<QCheckBox*>("checkBoxPreciseTime")->isChecked());
}

TEST(reportsettings, "the sounds which are not in the triggers are told, the other ones are checked")
{
	ToolBench bench;
	ExercisePlayer& rPlayer = bench.rExercises.getPlayer();
	const QLabel* pLabel = bench.pWindow->findChild<QLabel*>("labelKitLimits");
	const auto change = [&bench](const char* szZone, const char* szElement)
	{
		bench.use("change_kit", QJsonObject{{"triggers", QJsonArray({QJsonObject{{"trigger", "Test"}, {"pad", "Snare"}, {"element", szElement}, {"notes", QJsonArray({QJsonObject{{"note", 99}, {"zone", szZone}}})}}})}, {"reason", "Test"}});
		bench.answer(true);
		CHECK_EQUAL(bench.getLastChange().toStdString(), "accepted");
	};
	change("none", "Snare");

	ExerciseTake take;
	CHECK_EQUAL(take.score.load("<svg/>", "music\nwritten 0.0 1 0.0 0 snare rimshot\nwritten 0.25 2 0.0 0 sidestick\nwritten 0.5 3 0.0 0 bassdrum\nlength 1.0\nscore\nsignature 0.0 4 4\nnote 1 0.0\nnote 2 0.25\nnote 3 0.5\n").toStdString(), "");
	rPlayer.setScore(take.score);
	const QString both = pLabel->text();
	CHECK(!pLabel->isHidden() && both.contains("No rimshot in your triggers") && both.contains("No cross-stick in your triggers") && !both.contains("China"));
	change("rimshot", "Snare");
	CHECK(!pLabel->text().contains("rimshot") && pLabel->text().contains("No cross-stick in your triggers"));

	take.tempo = 60;
	take.begin = 1000;
	take.end = 5000;
	take.missingSounds = rPlayer.getMissingSounds();
	std::map<QString, int> inputNotes; // The first ones: the head of the snare
	for (const QJsonValue& trigger : bench.use("get_kit")["triggers"].toArray())
	{
		inputNotes.emplace(trigger["pad"].toString(), trigger["notes"][0]["note"].toInt());
	}
	for (const Score::Note& note : take.score.getNotes())
	{
		take.expected.push_back(ScoreMatcher::Expected{1000+note.moment*4000, note.padType, note.hiHat, note.bGrace, note.force, 0, note.sound});
		take.messages.push_back(MidiSession::Message{int(take.expected.back().time), 0x99, inputNotes[Pad::DICT_NAMES[note.padType]], 100, QString()});
	}
	Settings settings; // Same drum kit
	settings.reloadDrumKitMidiMap();
	const Slot::Ptr pSlot = bench.pWindow->findChild<SlotListView*>("listViewSlots")->model()->index(0, 0).data(SlotItemModel::SLOT_ROLE).value<Slot::Ptr>();
	rPlayer.setTake(take, take.play(*settings.getDrumKitMidiMap(), *pSlot, 0));
	const QJsonObject result = bench.use("get_result");
	const std::string text = QJsonDocument(result).toJson(QJsonDocument::Compact).toStdString();
	CHECK_EQUAL(rPlayer.getReport().all.right, 2);
	CHECK(text.find("wrong sound")!=std::string::npos); // Rimshot on the head
	CHECK( text.find("\"expected_sound\":\"rimshot\"")!=std::string::npos && text.find("sounds_not_in_the_triggers\":[\"cross-stick\"]")!=std::string::npos);
}

TEST(reportsettings, "what the drum kit can't do with its hi-hat pedal is not checked")
{
	ToolBench bench;
	ExercisePlayer& rPlayer = bench.rExercises.getPlayer();
	QLabel* pLabel = bench.pWindow->findChild<QLabel*>("labelKitLimits");
	CHECK(pLabel && pLabel->isHidden() && !rPlayer.isNoHiHatPedal() && !rPlayer.isNoHiHatControl());
	const QJsonObject kit = bench.use("get_kit");
	CHECK_EQUAL(kit["hihat_control_cc"].toInt(), 4);
	CHECK(kit["hihat_pedal_trigger"].toBool());
	QString pedalTrigger;
	for (const QJsonValue& trigger : kit["triggers"].toArray())
	{
		pedalTrigger = trigger["pad"].toString()=="Hi-hat pedal" ? trigger["trigger"].toString() : pedalTrigger;
	}
	CHECK(!pedalTrigger.isEmpty());
	const auto changeKit = [&bench](const QJsonObject& change)
	{
		QJsonObject arguments(change);
		arguments["reason"] = "Test";
		bench.use("change_kit", arguments);
		bench.answer(true);
		CHECK_EQUAL(bench.getLastChange().toStdString(), "accepted");
	};

	// The open hi-hat, then the foot: the user hits a closed hi-hat for each note of the hands
	for (int file=0; file<2; ++file)
	{
		ExerciseTake take;
		const Score original = FakeLilypond::read(FakeLilypond::getFiles()[file]);
		CHECK_EQUAL(take.score.load(original.getSvg(), original.toJson()["notes"].toString().toUtf8()).toStdString(), "");
		take.tempo = 40;
		take.begin = 1000;
		const double WHOLE = 6000;
		std::vector<ScoreMatcher::Hit> hits;
		int pedalCount = 0, openCount = 0;
		for (const Score::Note& note : take.score.getNotes())
		{
			take.expected.push_back(ScoreMatcher::Expected{1000+(note.moment+take.score.getOffset())*WHOLE, note.padType, note.hiHat, note.bGrace, note.force, 0});
			pedalCount += note.padType==Pad::HIHAT_PEDAL ? 1 : 0;
			openCount += note.padType==Pad::HIHAT && note.hiHat==Score::HIHAT_OPEN ? 1 : 0;
			if (note.padType>=0 && note.padType!=Pad::HIHAT_PEDAL)
			{
				hits.push_back(ScoreMatcher::Hit());
				hits.back().time = int(take.expected.back().time);
				hits.back().padType = note.padType;
				hits.back().hiHat = note.padType==Pad::HIHAT ? Score::HIHAT_CLOSED : Score::HIHAT_ANY;
				hits.back().velocity = 100;
			}
		}
		take.end = int(1000+take.score.getDuration(40)*1000);
		CHECK(file==0 ? openCount>0 : pedalCount>0);
		rPlayer.setTake(take, hits);
		const int count = rPlayer.getReport().all.count;
		const int wrongCount = file==0 ? openCount : 0; // From the second exercise, the drum kit has no controller
		CHECK_EQUAL(rPlayer.getReport().all.right, count-pedalCount-wrongCount);
		CHECK_EQUAL(rPlayer.getReport().counts[ScoreMatcher::WRONG_HIHAT], wrongCount);

		if (file==0)
		{
			// No controller: the state of the hi-hat is not known. The last result follows the drum kit
			changeKit(QJsonObject{{"hihat_control_cc", -1}});
			CHECK_EQUAL(bench.use("get_kit")["hihat_control_cc"].toInt(), -1);
			CHECK(rPlayer.isNoHiHatControl() && !rPlayer.isNoHiHatPedal() && rPlayer.getTake().bNoControl);
			CHECK(!pLabel->isHidden() && pLabel->text().contains("no controller") && !pLabel->text().contains("not counted"));
			CHECK_EQUAL(rPlayer.getReport().all.count, count);
			CHECK_EQUAL(rPlayer.getReport().all.right, count-pedalCount);
			CHECK_EQUAL(rPlayer.getReport().counts[ScoreMatcher::WRONG_HIHAT], 0);
			CHECK(!bench.use("get_result")["hihat_state_checked"].toBool() && bench.use("get_result")["hihat_pedal_notes_counted"].toBool());
		}
		else
		{
			// No trigger for the pedal either: its notes are not counted
			changeKit(QJsonObject{{"remove_triggers", QJsonArray{pedalTrigger}}});
			CHECK(!bench.use("get_kit")["hihat_pedal_trigger"].toBool());
			CHECK(rPlayer.isNoHiHatControl() && rPlayer.isNoHiHatPedal());
			CHECK(pLabel->text().contains("no hi-hat pedal") && pLabel->text().contains("not counted"));
			CHECK_EQUAL(rPlayer.getReport().all.count, count-pedalCount);
			CHECK_EQUAL(rPlayer.getReport().all.right, count-pedalCount);
			CHECK(!bench.use("get_result")["hihat_pedal_notes_counted"].toBool());
		}
	}

	// The assistant of the hi-hat has nothing to learn without the controller, and the settings propose the usual number
	CHECK(bench.refuse("open_window", QJsonObject{{"window", "learn_hihat"}}).contains("no controller"));
	bool bMessage = false;
	Test::isDialogExpected() = true;
	onNextWindow([&](QWidget* pWindow)
	{
		bMessage = qobject_cast<QMessageBox*>(pWindow) && qobject_cast<QMessageBox*>(pWindow)->text().contains("no controller");
		pWindow->close();
	});
	bench.pWindow->findChild<QPushButton*>("pushButtonLearnHiHat")->click();
	Test::isDialogExpected() = false;
	CHECK(bMessage);
	Test::isDialogExpected() = true;
	onNextWindow([&](QWidget* pWindow)
	{
		QCheckBox* pControl = pWindow->findChild<QCheckBox*>("checkBoxCC");
		QSpinBox* pNumber = pWindow->findChild<QSpinBox*>("spinBoxCC");
		CHECK(pControl && pNumber && !pControl->isChecked() && !pNumber->isEnabled());
		if (pNumber) {CHECK_EQUAL(pNumber->value(), 4);}
		pWindow->close();
	});
	bench.use("open_window", QJsonObject{{"window", "settings_triggers"}});
	bench.wait(300);
	Test::isDialogExpected() = false;

	// The controller comes back
	changeKit(QJsonObject{{"hihat_control_cc", 7}});
	CHECK_EQUAL(bench.use("get_kit")["hihat_control_cc"].toInt(), 7);
	CHECK(!rPlayer.isNoHiHatControl() && rPlayer.isNoHiHatPedal());
	CHECK(pLabel->text().contains("No trigger") && !pLabel->text().contains("open or closed"));

	// The next exercise of an objective is one that this drum kit can play
	const auto& exercises = bench.rExercises.getList().getExercises();
	const auto itOut = std::find_if(exercises.begin(), exercises.end(), [&bench](const ExerciseList::Node* pNode) {return bench.rExercises.isOutOfReach(*pNode);});
	const auto itIn = std::find_if(exercises.begin(), exercises.end(), [&bench](const ExerciseList::Node* pNode) {return !bench.rExercises.isOutOfReach(*pNode);});
	CHECK(itOut!=exercises.end() && itIn!=exercises.end());
	if (itOut!=exercises.end() && itIn!=exercises.end())
	{
		CHECK_EQUAL(bench.rExercises.findNext({(*itOut)->getKey(), (*itIn)->getKey()}), (*itIn)->id);
		CHECK_EQUAL(bench.rExercises.findNext({(*itOut)->getKey()}), (*itOut)->id);
	}
}

TEST(reportsettings, "two crashes together are a hi-hat and a crash on a drum kit which has only one crash")
{
	ToolBench bench;
	ExercisePlayer& rPlayer = bench.rExercises.getPlayer();
	const QLabel* pLabel = bench.pWindow->findChild<QLabel*>("labelKitLimits");
	ExerciseTake take;
	const QStringList& files = FakeLilypond::getFiles();
	const auto it = std::find_if(files.begin(), files.end(), [](const QString& file) {return file.contains("7-crashes");});
	CHECK(it!=files.end());
	const Score original = FakeLilypond::read(*it);
	CHECK_EQUAL(take.score.load(original.getSvg(), original.toJson()["notes"].toString().toUtf8()).toStdString(), "");
	take.tempo = 80;
	take.begin = 1000;
	take.end = int(1000+take.score.getDuration(80)*1000);

	// The hi-hat replaces the second crash
	std::vector<ScoreMatcher::Hit> hits;
	std::set<std::pair<int, int>> done;
	int replacedCount = 0;
	for (const Score::Note& note : take.score.getNotes())
	{
		take.expected.push_back(ScoreMatcher::Expected{1000+note.moment*3000, note.padType, note.hiHat, note.bGrace, note.force, 0});
		ScoreMatcher::Hit hit = ScoreMatcher::Hit();
		hit.time = int(take.expected.back().time);
		hit.padType = ScoreMatcher::getInstrument(note.padType);
		hit.hiHat = note.hiHat;
		hit.velocity = 100;
		hit.padType = done.insert(std::make_pair(hit.time, hit.padType)).second ? hit.padType : int(Pad::HIHAT);
		replacedCount += hit.padType!=ScoreMatcher::getInstrument(note.padType) ? 1 : 0;
		hits.push_back(hit);
	}
	const int count = int(take.expected.size());
	CHECK_EQUAL(replacedCount, 8);
	rPlayer.setTake(take, hits);
	CHECK(rPlayer.getReport().all.count==count && rPlayer.getReport().all.right==count-replacedCount);
	CHECK(!pLabel->text().contains("only one crash") && !bench.use("get_result")["two_crashes_together_on_hihat_and_crash"].toBool());

	QJsonArray removed;
	bool bFound = false;
	for (const QJsonValue& trigger : bench.use("get_kit")["triggers"].toArray())
	{
		const bool bCrash = trigger["pad"].toString().contains("crash", Qt::CaseInsensitive);
		if (bCrash && bFound) {removed.append(trigger["trigger"]);}
		bFound |= bCrash;
	}
	CHECK(!removed.isEmpty());
	bench.use("change_kit", QJsonObject{{"remove_triggers", removed}, {"reason", "Test"}});
	bench.answer(true);
	CHECK_EQUAL(bench.getLastChange().toStdString(), "accepted");
	CHECK(rPlayer.isOneCrash() && rPlayer.getReport().bOneCrash);
	CHECK(rPlayer.getReport().all.count==count && rPlayer.getReport().all.right==count); // The last result follows the drum kit
	CHECK(!pLabel->isHidden() && pLabel->text().contains("only one crash"));
	CHECK(bench.use("get_result")["two_crashes_together_on_hihat_and_crash"].toBool());
}

TEST(reportsettings, "an exercise about the hi-hat pedal is skipped by a drum kit which has none")
{
	ToolBench bench;
	Exercises& rExercises = bench.rExercises;
	const ExerciseList& list = rExercises.getList();
	QLabel* pLabel = bench.pWindow->findChild<QLabel*>("labelKitLimits");
	const int closedOpen = findId(list, "Hi-hat: closed and open");
	const int foot = findId(list, "Hi-hat: foot");
	const int halfOpen = findId(list, "Hi-hat: closed, half-open, open");
	const int allPads = findId(list, "All the pads");
	const int signs = findId(list, "The signs of the hi-hat");
	const int rolls = findId(list, "Rolls");
	CHECK(rolls!=ExerciseList::ROOT && closedOpen!=ExerciseList::ROOT && foot!=ExerciseList::ROOT && halfOpen!=ExerciseList::ROOT && allPads!=ExerciseList::ROOT && signs!=ExerciseList::ROOT);
	const auto changeKit = [&bench](const QJsonObject& change)
	{
		QJsonObject arguments(change);
		arguments["reason"] = "Test";
		bench.use("change_kit", arguments);
		bench.answer(true);
		CHECK_EQUAL(bench.getLastChange().toStdString(), "accepted");
	};
	const auto findItem = [&bench](int id)
	{
		QTreeWidgetItem* pFound = nullptr;
		for (ExerciseTree* pTree : bench.pWindow->findChildren<ExerciseTree*>())
		{
			for (QTreeWidgetItemIterator it(pTree); *it; ++it)
			{
				pFound = (*it)->data(0, Qt::UserRole).toInt()==id ? *it : pFound;
			}
		}
		return pFound;
	};
	const auto isGray = [&findItem](int id) {return findItem(id) && findItem(id)->data(0, Qt::ForegroundRole).isValid();};
	const auto getSkipped = [&bench]()
	{
		QStringList names;
		std::vector<QJsonArray> folders = {bench.use("list_exercises")["tree"].toArray()};
		while (!folders.empty())
		{
			const QJsonArray folder = folders.back();
			folders.pop_back();
			for (const QJsonValue& item : folder)
			{
				if (item["skipped_with_this_drum_kit"].toBool())
				{
					names << item["exercise"].toString();
				}
				if (item["items"].isArray())
				{
					folders.push_back(item["items"].toArray());
				}
			}
		}
		names.sort();
		return names.join('|').toStdString();
	};
	QString pedalTrigger;
	for (const QJsonValue& trigger : bench.use("get_kit")["triggers"].toArray())
	{
		pedalTrigger = trigger["pad"].toString()=="Hi-hat pedal" ? trigger["trigger"].toString() : pedalTrigger;
	}

	// A complete drum kit plays them all
	const int count = bench.use("list_exercises")["exercise_count"].toInt();
	CHECK(rExercises.select(closedOpen).isEmpty());
	CHECK(rExercises.getNext()==foot && !isGray(foot) && pLabel->isHidden());
	CHECK_EQUAL(getSkipped(), "");

	// No trigger for the pedal: the exercise of the foot is skipped, gray in the list and not counted
	changeKit(QJsonObject{{"remove_triggers", QJsonArray{pedalTrigger}}});
	CHECK(rExercises.getNext()==halfOpen && isGray(foot) && !isGray(closedOpen) && !isGray(halfOpen));
	CHECK(findItem(foot) && findItem(foot)->toolTip(0).contains("can't play this exercise") && !findItem(halfOpen)->toolTip(0).contains("can't play"));
	CHECK_EQUAL(getSkipped(), "Hi-hat: foot");
	CHECK_EQUAL(bench.use("list_exercises")["exercise_count"].toInt(), count-1);
	CHECK(!pLabel->isHidden() && !pLabel->text().contains("skips"));
	CHECK(rExercises.select(halfOpen).isEmpty());
	CHECK(rExercises.getPrevious()==closedOpen);

	// The user can still open it: they are told
	CHECK(rExercises.select(foot).isEmpty());
	CHECK(pLabel->text().contains("Next Exercise skips it") && rExercises.getNext()==halfOpen && rExercises.getPrevious()==closedOpen);
	CHECK(rExercises.select(halfOpen).isEmpty());
	CHECK(!pLabel->text().contains("skips"));

	// No controller either: the exercises about the open hi-hat too
	changeKit(QJsonObject{{"hihat_control_cc", -1}});
	CHECK_EQUAL(getSkipped(), "Hi-hat: closed and open|Hi-hat: closed, half-open, open|Hi-hat: foot|The signs of the hi-hat");
	CHECK_EQUAL(bench.use("list_exercises")["exercise_count"].toInt(), count-4);
	CHECK(isGray(closedOpen) && isGray(halfOpen) && isGray(signs) && !isGray(allPads) && pLabel->text().contains("skips"));
	CHECK(rExercises.getNext()==rolls && rExercises.getPrevious()==allPads);
	CHECK(rExercises.select(rolls).isEmpty());
	CHECK(rExercises.getPrevious()==allPads && !pLabel->text().contains("skips"));

	// The controller comes back
	changeKit(QJsonObject{{"hihat_control_cc", 4}});
	CHECK_EQUAL(getSkipped(), "Hi-hat: foot");
	CHECK(!isGray(closedOpen) && isGray(foot) && rExercises.getPrevious()==halfOpen);
}

TEST(reportsettings, "the assistants have a small score")
{
	for (const LearnScore::Drawing& drawing : LearnScore::getDrawings())
	{
		QFile file(":/lilypond/assistants/"+drawing.name+".svg");
		CHECK(file.open(QIODevice::ReadOnly));
		CHECK(QSvgRenderer(file.readAll()).isValid());
	}
	LearnScore score(nullptr);
	const auto getName = [&score](LearnScore::Pattern pattern, int padType)
	{
		score.setPattern(pattern, padType);
		CHECK_EQUAL(score.isHidden(), score.getName().isEmpty());
		return score.getName().toStdString();
	};
	for (int padType=0; padType<Pad::TYPE_COUNT; ++padType)
	{
		const bool bFoot = padType==Pad::BASS_DRUM || padType==Pad::HIHAT_PEDAL;
		CHECK(!getName(LearnScore::QUARTERS, padType).empty());
		CHECK(!getName(bFoot ? LearnScore::DOUBLE_STROKES : LearnScore::ROLL, padType).empty());
		CHECK_EQUAL(getName(LearnScore::FLAMS, padType).empty(), bFoot);
	}
	CHECK_EQUAL(getName(LearnScore::OPEN_FOURTH, Pad::HIHAT), "open-fourth-hhc");

	// The cursor goes from a beat to the next one, and stops on it
	for (LearnScore::Pattern pattern : {LearnScore::QUARTERS, LearnScore::FLAMS, LearnScore::ACCENTS, LearnScore::GHOST_NOTES})
	{
		score.setPattern(pattern, Pad::SNARE);
		CHECK(score.getCursor()<0);
		double last = 0;
		for (int beat=0; beat<4; ++beat)
		{
			score.setBeat(beat, 0);
			CHECK(score.getCursor()>last+5);
			last = score.getCursor();
		}
		score.setBeat(3, 1);
		QThread::msleep(5);
		CHECK(score.getCursor()>last+5 && score.getCursor()<LearnScore::WIDTH+5);
	}
	score.setPattern(LearnScore::DOUBLE_STROKES, Pad::BASS_DRUM);
	score.setBeat(0, 0); // There is no note on each beat
	CHECK(score.getCursor()<0);
	CHECK_EQUAL(getName(LearnScore::QUARTERS, Pad::NEXT_SLOT), "");
	CHECK_EQUAL(getName(LearnScore::QUARTERS, Pad::TOM2), "quarters-tomml");
	score.clear();
	CHECK(score.isHidden());
}

TEST(reportsettings, "the force of the accents and of the ghost notes is learned")
{
	ToolBench bench;
	QPushButton* pButton = bench.pWindow->findChild<QPushButton*>("buttonLearnForce");
	const ScoreMatcher::ForceCheck& check = bench.rExercises.getPlayer().getForceCheck();
	bench.pWindow->findChild<ExercisesWidget*>()->setForceCheck(ScoreMatcher::ForceCheck());
	const auto learn = [&](const std::function<void(ForceLearnDlg&)>& use)
	{
		bool bUsed = false;
		Test::isDialogExpected() = true;
		onNextWindow([&](QWidget* pWindow)
		{
			if (ForceLearnDlg* pDialog = qobject_cast<ForceLearnDlg*>(pWindow))
			{
				use(*pDialog);
				bUsed = true;
			}
			pWindow->close();
		});
		pButton->click();
		Test::isDialogExpected() = false;
		return bUsed;
	};
	bench.use("stop_drum_kit");
	CHECK(!learn([](ForceLearnDlg&) {})); // The drum kit is not started: only a message

	bench.use("start_drum_kit");
	Metronome* pMetronome = bench.pWindow->findChild<Metronome*>();
	const double bpm = pMetronome->getRhythm().bpm;
	int time = 0;
	const auto hit = [&time](ForceLearnDlg& rDialog, int velocity, int padType=Pad::SNARE, MidiMessage::IgnoreReason reason=MidiMessage::NOT_IGNORED)
	{
		MidiMessage message(time+20, 0x99, 38, velocity);
		message.padType = padType;
		message.inputPadType = padType;
		if (reason!=MidiMessage::NOT_IGNORED) {message.ignore(reason);}
		rDialog.onHit(message);
	};
	const auto click = [&time](ForceLearnDlg& rDialog, bool bBeat)
	{
		time += 300;
		rDialog.onBeat(time, bBeat ? MidiSession::BEAT_STRONG : MidiSession::BEAT_WEAK, MidiSession::SOURCE_METRONOME);
	};
	const auto count = [&](ForceLearnDlg& rDialog, int beats)
	{
		const ForceLearnDlg::Step step = rDialog.getStep();
		for (int i=0; i<beats; ++i)
		{
			click(rDialog, true);
			if (i==1) {hit(rDialog, 100);} // Not used
			if (i+1<beats) {click(rDialog, false);}
		}
		CHECK_EQUAL(int(rDialog.getStep()), int(step));
		QElapsedTimer timer;
		timer.start();
		while (rDialog.getStep()==step && timer.elapsed()<2000) {bench.wait(10);}
		click(rDialog, false);
	};
	std::set<int> beats; // Places of the cursor
	const auto play = [&](ForceLearnDlg& rDialog, int onBeat, int between, MidiMessage::IgnoreReason reason=MidiMessage::NOT_IGNORED)
	{
		for (int i=0; i<ForceLearnDlg::HIT_COUNT; ++i)
		{
			click(rDialog, i%2==0);
			if (i%2==0) {beats.insert(int(rDialog.findChild<LearnScore*>()->getCursor()));}
			hit(rDialog, i%2 ? between : onBeat, Pad::SNARE, i%2 ? reason : MidiMessage::NOT_IGNORED);
		}
	};
	const auto getText = [](const ForceLearnDlg& dialog, const char* szName) {return dialog.findChild<QLabel*>(szName)->text().toStdString();};

	CHECK(learn([&](ForceLearnDlg& dialog)
	{
		CHECK_EQUAL(int(dialog.getStep()), int(ForceLearnDlg::STEP_READY));
		dialog.findChild<QDoubleSpinBox*>("spinBoxTempo")->setValue(100);
		dialog.findChild<QPushButton*>("pushButtonStart")->click();
		CHECK_EQUAL(int(dialog.getStep()), int(ForceLearnDlg::STEP_COUNT_ACCENTS));
		CHECK_EQUAL(pMetronome->getRhythm().bpm, 100.);
		CHECK_EQUAL(dialog.findChild<LearnScore*>()->getName().toStdString(), "accents-sn");
		count(dialog, 4);
		CHECK_EQUAL(int(dialog.getStep()), int(ForceLearnDlg::STEP_ACCENTS));
		hit(dialog, 100, Pad::TOM1);
		CHECK_EQUAL(getText(dialog, "labelHint"), "You hit Tom 1, play on Snare.");
		hit(dialog, 5, Pad::SNARE, MidiMessage::IGNORED_BECAUSE_RETRIG);
		CHECK_EQUAL(dialog.findChild<QProgressBar*>("progress")->value(), 0);
		play(dialog, 110, 80);
		CHECK_EQUAL(int(dialog.getStep()), int(ForceLearnDlg::STEP_COUNT_GHOSTS));
		CHECK_EQUAL(dialog.findChild<LearnScore*>()->getName().toStdString(), "ghost-notes-sn");
		count(dialog, 8);
		CHECK_EQUAL(int(dialog.getStep()), int(ForceLearnDlg::STEP_GHOSTS));
		play(dialog, 80, 30);
		CHECK_EQUAL(int(dialog.getStep()), int(ForceLearnDlg::STEP_RESULT));
		CHECK(beats.size()>=4 && beats.size()<=16);
		CHECK(!pMetronome->isRunning());
		CHECK_EQUAL(getText(dialog, "labelTitle"), "Accents +19 %, ghost notes under 55");
		CHECK(check==ScoreMatcher::ForceCheck()); // Before Apply
		dialog.findChild<QPushButton*>("pushButtonApply")->click();
	}));
	CHECK_EQUAL(check.accentPercent, 19);
	CHECK_EQUAL(check.ghostLimit, 55);
	CHECK_EQUAL(bench.getValue("exercises.accent_percent").toInt(), 19);
	CHECK_EQUAL(bench.pWindow->findChild<QSpinBox*>("spinBoxGhosts")->value(), 55);
	CHECK_EQUAL(pMetronome->getRhythm().bpm, bpm);

	// Without a sound card there is no count. The hits really come from the drum kit
	CHECK(learn([&](ForceLearnDlg& dialog)
	{
		dialog.findChild<QPushButton*>("pushButtonStart")->click();
		pMetronome->setRunning(false);
		bench.wait(20);
		CHECK_EQUAL(int(dialog.getStep()), int(ForceLearnDlg::STEP_ACCENTS));
		FakePortMidi::input.push_back(FakePortMidi::Message{0, 0x99, inputNote(Pad::SNARE), 90});
		QElapsedTimer timer;
		timer.start();
		while (dialog.findChild<QProgressBar*>("progress")->value()==0 && timer.elapsed()<2000) {bench.wait(10);}
		CHECK_EQUAL(dialog.findChild<QProgressBar*>("progress")->value(), 1);
		dialog.findChild<QPushButton*>("pushButtonNext")->click();
		dialog.findChild<QPushButton*>("pushButtonNext")->click();
		CHECK_EQUAL(int(dialog.getStep()), int(ForceLearnDlg::STEP_RESULT));
		CHECK_EQUAL(getText(dialog, "labelTitle"), "Nothing found");
		CHECK(!dialog.findChild<QPushButton*>("pushButtonApply")->isEnabled());
	}));
	CHECK_EQUAL(check.ghostLimit, 55);
}

TEST(metronomewindow, "the sound delay is learned at two tempos")
{
	ToolBench bench;
	QPushButton* pButton = bench.pWindow->findChild<QPushButton*>("pushButtonLearnDelay");
	QSpinBox* pDelay = bench.pWindow->findChild<QSpinBox*>("spinBoxDelay");
	pDelay->setValue(10);
	const auto learn = [&](const std::function<void(SoundDelayLearnDlg&)>& use, bool bTool=false)
	{
		bool bUsed = false;
		Test::isDialogExpected() = true;
		onNextWindow([&](QWidget* pWindow)
		{
			if (SoundDelayLearnDlg* pDialog = qobject_cast<SoundDelayLearnDlg*>(pWindow))
			{
				use(*pDialog);
				bUsed = true;
			}
			pWindow->close();
		});
		if (bTool)
		{
			bench.use("open_window", QJsonObject{{"window", "learn_sound_delay"}});
			bench.wait(400);
		}
		else
		{
			pButton->click();
		}
		Test::isDialogExpected() = false;
		return bUsed;
	};
	bench.use("stop_drum_kit");
	CHECK(!learn([](SoundDelayLearnDlg&) {})); // The drum kit is not started: only a message
	CHECK(bench.refuse("open_window", QJsonObject{{"window", "learn_sound_delay"}}).contains("start_drum_kit"));

	bench.use("start_drum_kit");
	Metronome* pMetronome = bench.pWindow->findChild<Metronome*>();
	const double bpm = pMetronome->getRhythm().bpm;
	int time = 0;
	const auto hit = [](SoundDelayLearnDlg& rDialog, int hitTime, MidiMessage::IgnoreReason reason=MidiMessage::NOT_IGNORED)
	{
		MidiMessage message(hitTime, 0x99, 48, 100); // Any pad
		message.padType = Pad::TOM1;
		message.inputPadType = Pad::TOM1;
		if (reason!=MidiMessage::NOT_IGNORED) {message.ignore(reason);}
		rDialog.onHit(message);
	};
	const auto count = [&](SoundDelayLearnDlg& rDialog, int beats, int interval)
	{
		const SoundDelayLearnDlg::Step step = rDialog.getStep();
		for (int i=0; i<beats; ++i)
		{
			time += interval;
			rDialog.onBeat(time, MidiSession::BEAT_STRONG, MidiSession::SOURCE_METRONOME);
			rDialog.onBeat(time+interval/2, MidiSession::BEAT_WEAK, MidiSession::SOURCE_METRONOME);
			if (i==1) {hit(rDialog, time+30);} // Not used
		}
		CHECK_EQUAL(int(rDialog.getStep()), int(step));
		QElapsedTimer timer;
		timer.start();
		while (rDialog.getStep()==step && timer.elapsed()<2000) {bench.wait(10);}
	};
	const auto play = [&](SoundDelayLearnDlg& rDialog, int interval, int late, int hitCount=SoundDelayLearnDlg::HIT_COUNT)
	{
		for (int i=0; i<=SoundDelayLearnDlg::HIT_COUNT; ++i)
		{
			time += interval;
			rDialog.onBeat(time, MidiSession::BEAT_STRONG, MidiSession::SOURCE_METRONOME);
			rDialog.onBeat(time+interval/2, MidiSession::BEAT_WEAK, MidiSession::SOURCE_METRONOME);
			if (i<hitCount)
			{
				hit(rDialog, time+late+(i%2 ? 6 : -6));
				hit(rDialog, time+late+90, MidiMessage::IGNORED_BECAUSE_RETRIG); // A double hit which is removed
			}
		}
	};
	const auto getText = [](const SoundDelayLearnDlg& dialog, const char* szName) {return dialog.findChild<QLabel*>(szName)->text();};

	CHECK(learn([&](SoundDelayLearnDlg& dialog)
	{
		CHECK_EQUAL(int(dialog.getStep()), int(SoundDelayLearnDlg::STEP_READY));
		CHECK(getText(dialog, "labelText").contains("80 bpm") && getText(dialog, "labelText").contains("120 bpm"));
		CHECK(dialog.findChild<QPushButton*>("pushButtonApply")->isHidden());
		dialog.findChild<QPushButton*>("pushButtonStart")->click();
		CHECK_EQUAL(int(dialog.getStep()), int(SoundDelayLearnDlg::STEP_COUNT_SLOW));
		CHECK_EQUAL(pMetronome->getRhythm().bpm, 80.);
		CHECK_EQUAL(dialog.findChild<LearnScore*>()->getName().toStdString(), "quarters-sn");
		count(dialog, 4, 750);
		CHECK_EQUAL(int(dialog.getStep()), int(SoundDelayLearnDlg::STEP_SLOW));
		CHECK_EQUAL(dialog.findChild<QProgressBar*>("progress")->value(), 0);
		play(dialog, 750, 46);
		CHECK_EQUAL(int(dialog.getStep()), int(SoundDelayLearnDlg::STEP_COUNT_FAST));
		CHECK_EQUAL(pMetronome->getRhythm().bpm, 120.);
		CHECK(pMetronome->isRunning());
		CHECK_EQUAL(getText(dialog, "labelTitle").toStdString(), "Stop, 120 bpm is next");
		count(dialog, 8, 500);
		CHECK_EQUAL(int(dialog.getStep()), int(SoundDelayLearnDlg::STEP_FAST));
		play(dialog, 500, 44, 5);
		CHECK_EQUAL(dialog.getResult().parts[SoundDelayLearner::PART_FAST].count, 5);
		CHECK(dialog.findChild<QProgressBar*>("progress")->isHidden());
		CHECK_EQUAL(int(dialog.getStep()), int(SoundDelayLearnDlg::STEP_RESULT));
		CHECK(!pMetronome->isRunning());
		CHECK_EQUAL(getText(dialog, "labelTitle").toStdString(), "Nothing found");
		CHECK(getText(dialog, "labelText").contains("80 bpm: 46 ms after the clicks on average") && getText(dialog, "labelText").contains("120 bpm: only 5 hits of 16"));
		CHECK(!dialog.findChild<QPushButton*>("pushButtonApply")->isEnabled());

		// Again, with all the hits
		CHECK_EQUAL(dialog.findChild<QPushButton*>("pushButtonStart")->text().toStdString(), "Retry");
		dialog.findChild<QPushButton*>("pushButtonStart")->click();
		CHECK(pMetronome->isRunning());
		count(dialog, 4, 750);
		play(dialog, 750, 46);
		count(dialog, 8, 500);
		play(dialog, 500, 44);
		CHECK_EQUAL(int(dialog.getStep()), int(SoundDelayLearnDlg::STEP_RESULT));
		CHECK(dialog.getResult().bFound && !dialog.getResult().bTempo);
		CHECK_EQUAL(getText(dialog, "labelTitle").toStdString(), "Sound delay: 45 ms");
		CHECK(getText(dialog, "labelText").contains("The value of the metronome is 10 ms now."));
		CHECK_EQUAL(getText(dialog, "labelHint").trimmed().toStdString(), "");
		CHECK_EQUAL(pDelay->value(), 10); // Before Apply
		dialog.findChild<QPushButton*>("pushButtonApply")->click();
	}));
	CHECK_EQUAL(pDelay->value(), 45);
	CHECK_EQUAL(bench.getValue("metronome.sound_delay_ms").toInt(), 45);
	CHECK_EQUAL(QSettings().value("Metronome/Delay").toInt(), 45);
	CHECK_EQUAL(pMetronome->getRhythm().bpm, bpm);

	// Opened by an agent. The averages of the two tempos are too different, then the metronome stops by itself
	CHECK(learn([&](SoundDelayLearnDlg& dialog)
	{
		dialog.findChild<QPushButton*>("pushButtonStart")->click();
		count(dialog, 4, 750);
		play(dialog, 750, 70);
		count(dialog, 8, 500);
		play(dialog, 500, 30);
		CHECK(dialog.getResult().bFound && dialog.getResult().bTempo);
		CHECK_EQUAL(getText(dialog, "labelTitle").toStdString(), "Sound delay: 50 ms");
		CHECK(getText(dialog, "labelHint").contains("40 ms apart"));
		CHECK(dialog.findChild<QPushButton*>("pushButtonApply")->isEnabled());

		dialog.findChild<QPushButton*>("pushButtonStart")->click();
		count(dialog, 4, 750);
		pMetronome->setRunning(false);
		bench.wait(20);
		CHECK_EQUAL(int(dialog.getStep()), int(SoundDelayLearnDlg::STEP_READY));
		CHECK_EQUAL(getText(dialog, "labelTitle").toStdString(), "The metronome stopped");
		CHECK(dialog.findChild<QPushButton*>("pushButtonApply")->isHidden());
	}, true));
	CHECK_EQUAL(pDelay->value(), 45); // Closed without Apply
}

TEST(reportmcp, "an assistant reads the report and the statistics")
{
	ToolBench bench;
	Exercises& rExercises = bench.rExercises;
	selectExercise(bench, 4);
	const int id = rExercises.getCurrent();
	CHECK(bench.refuse("play_exercise", QJsonObject{{"first_bar", 99}}).contains("bars"));
	CHECK(bench.refuse("play_exercise", QJsonObject{{"first_bar", 2}, {"last_bar", 1}}).contains("bars"));
	CHECK(bench.use("play_exercise", QJsonObject{{"tempo", 300}, {"times", 1}, {"first_bar", 2}})["playing"].toBool());
	CHECK(rExercises.getPlayer().getTake().firstMeasure==1 && rExercises.getPlayer().getTake().lastMeasure==1);
	playExercise(bench);
	CHECK(bench.use("get_result")["report"]["only_some_bars"].toBool());
	bench.use("play_exercise", QJsonObject{{"tempo", 300}, {"times", 1}});
	playExercise(bench);
	const QJsonObject report = bench.use("get_result")["report"].toObject();
	CHECK_EQUAL(report["state"].toString().toStdString(), "done");
	CHECK_EQUAL(report["percent"].toInt(), 100);
	CHECK(report["bars"].toArray().size()>=2 && !report["advice"].toArray().isEmpty());

	const QJsonObject list = bench.use("list_exercises");
	CHECK_EQUAL(list["done_count"].toInt(), 1);
	CHECK(QJsonDocument(list["tree"].toArray()).toJson(QJsonDocument::Compact).contains("\"state\":\"done\""));
	const QJsonObject statistics = bench.use("get_statistics", QJsonObject{{"exercise_id", id}});
	CHECK_EQUAL(statistics["attempts"].toArray().size(), 2);
	CHECK(statistics["attempts"][0]["only_some_bars"].toBool() && !statistics["attempts"][1].toObject().contains("only_some_bars"));
	CHECK(!statistics["pads"].toArray().isEmpty());
	CHECK_EQUAL(bench.use("get_statistics")["days"][0]["attempts"].toInt(), 2);
	bench.refuse("get_statistics", QJsonObject{{"exercise_id", 123456}});

	// Also in the export
	QTemporaryDir dir;
	bench.use("export_everything", QJsonObject{{"path", dir.filePath("export.zip")}});
	CHECK(readZip(readFile(dir.filePath("export.zip"))).at("statistics.db").startsWith("SQLite format 3"));
}

namespace
{
	/// Names of the visible exercises
	QStringList getVisible(ExerciseTree* pTree)
	{
		QStringList names;
		for (QTreeWidgetItemIterator it(pTree); *it; ++it)
		{
			bool bVisible = !ExerciseTree::isFolder(*it);
			for (const QTreeWidgetItem* p=*it; p; p=p->parent()) {bVisible = bVisible && !p->isHidden() && (!p->parent() || p->parent()->isExpanded());}
			if (bVisible)
			{
				names << (*it)->text(0);
			}
		}
		return names;
	}

	void press(QWidget* pWidget, int key, Qt::KeyboardModifiers modifiers=Qt::NoModifier)
	{
		QKeyEvent event(QEvent::KeyPress, key, modifiers);
		QApplication::sendEvent(pWidget, &event);
	}
}

TEST(exercisepack, "undo and redo in the list")
{
	WindowBench bench;
	Exercises& rExercises = *bench.pWindow->findChild<Exercises*>();
	const ExerciseList& list = rExercises.getList();
	ExerciseTree* pTree = bench.pWindow->findChild<ExerciseTree*>("treeExercises");
	QAction* pUndo = bench.pWindow->findChild<QAction*>("actionUndoList");
	QAction* pRedo = bench.pWindow->findChild<QAction*>("actionRedoList");
	const std::string before = toText(list.getRoot());
	CHECK(!pUndo->isEnabled() && !pRedo->isEnabled());

	// A folder comes back at its place, with everything in it
	const int level = findId(list, "Level 1: first steps");
	const int rests = findId(list, "Rests");
	CHECK(rExercises.select(rests).isEmpty());
	CHECK(rExercises.remove({level}).isEmpty());
	CHECK(!list.find(level) && rExercises.getCurrent()==ExerciseList::ROOT && rExercises.isListModified());
	CHECK(pUndo->isEnabled() && pUndo->text().contains("Level 1"));
	press(pTree, Qt::Key_Z, Qt::ControlModifier);
	CHECK_EQUAL(toText(list.getRoot()), before);
	CHECK_EQUAL(findId(list, "Rests"), rests);
	CHECK(!rExercises.isListModified() && !pUndo->isEnabled() && pRedo->isEnabled());
	press(pTree, Qt::Key_Y, Qt::ControlModifier);
	CHECK(!list.find(level));
	CHECK(rExercises.undo().isEmpty());

	// Several changes
	int folder = 0;
	CHECK(rExercises.addFolder("Mine", ExerciseList::ROOT, 0, &folder).isEmpty());
	CHECK(rExercises.rename(folder, "Mine 2").isEmpty());
	CHECK(rExercises.move({rests, findId(list, "Find the beat")}, folder).isEmpty());
	const std::string after = toText(list.getRoot());
	rExercises.setDescription("Other");
	CHECK_EQUAL(list.description.toStdString(), "Other");
	for (int i=0; i<4; ++i) {CHECK(rExercises.undo().isEmpty());}
	CHECK_EQUAL(toText(list.getRoot()), before);
	CHECK(list.description.contains("# Drum lessons") && !rExercises.isListModified());
	CHECK(!rExercises.undo().isEmpty());
	for (int i=0; i<4; ++i) {CHECK(rExercises.redo().isEmpty());}
	CHECK_EQUAL(toText(list.getRoot()), after);
	CHECK_EQUAL(list.description.toStdString(), "Other");

	// The slots have their own undo, and another pack has another history
	CHECK_EQUAL(bench.pWindow->findChild<QUndoStack*>()->count(), 0);
	CHECK(rExercises.openProvidedList("Double pedal").isEmpty());
	CHECK(!pUndo->isEnabled() && !pRedo->isEnabled());
}

TEST(exercisepack, "exercises marked as done, and results which are reset")
{
	WindowBench bench;
	Exercises& rExercises = *bench.pWindow->findChild<Exercises*>();
	const ExerciseList& list = rExercises.getList();
	ExerciseTree* pTree = bench.pWindow->findChild<ExerciseTree*>("treeExercises");
	const auto getGrade = [&](const char* pName) {return rExercises.getProgress(*list.find(findId(list, pName))).grade;};
	const auto getSelection = [&]() {return pTree->getSelection();};
	const int read = findId(list, "Read a drum score");
	pTree->setCurrentItem(pTree->findItem(read));
	CHECK(getSelection().count==8 && getSelection().bNotDone && !getSelection().bMarked && !getSelection().bResult);
	CHECK(rExercises.setDone({read}, true).isEmpty());
	CHECK(getSelection().bMarked && !getSelection().bNotDone && getSelection().bResult);
	CHECK(getGrade("The measure and the beat")==ExerciseReport::DONE && rExercises.getProgress(*list.find(findId(list, "You can read"))).bMarked);
	CHECK(!rExercises.isListModified()); // It is not in the pack
	CHECK(rExercises.undo().isEmpty());
	CHECK(getGrade("You can read")==ExerciseReport::NOT_PLAYED);
	CHECK(rExercises.redo().isEmpty());

	// Kept, also in another pack with the same exercise
	CHECK(rExercises.newList().isEmpty() && rExercises.addProvided("Drum lessons").isEmpty());
	CHECK(getGrade("You can read")==ExerciseReport::DONE);
	CHECK(rExercises.setDone({findId(list, "You can read")}, false).isEmpty());
	CHECK(getGrade("You can read")==ExerciseReport::NOT_PLAYED);

	// An exercise which is played
	FakeAudioOutput::Installer installer;
	selectExercise(bench, 0);
	rExercises.play(300, 1);
	playExercise(bench);
	const ExerciseReport::Grade grade = rExercises.getProgress(*rExercises.getCurrentNode()).grade;
	CHECK(grade!=ExerciseReport::NOT_PLAYED);
	CHECK(rExercises.resetResults({rExercises.getCurrent()}).isEmpty());
	CHECK(rExercises.getProgress(*rExercises.getCurrentNode()).grade==ExerciseReport::NOT_PLAYED);
	CHECK_EQUAL(int(rExercises.getStatistics().getAttempts().size()), 1); // Nothing is lost
	CHECK(rExercises.undo().isEmpty());
	CHECK(rExercises.getProgress(*rExercises.getCurrentNode()).grade==grade);
	CHECK(rExercises.redo().isEmpty());
	CHECK(rExercises.getProgress(*rExercises.getCurrentNode()).attemptCount==0);
}

TEST(exercisepack, "the search and the state of the exercises")
{
	WindowBench bench;
	Exercises& rExercises = *bench.pWindow->findChild<Exercises*>();
	const ExerciseList& list = rExercises.getList();
	ExerciseTree* pTree = bench.pWindow->findChild<ExerciseTree*>("treeExercises");
	QLineEdit* pSearch = bench.pWindow->findChild<QLineEdit*>("editSearch");
	QComboBox* pState = bench.pWindow->findChild<QComboBox*>("comboBoxState");
	QLabel* pNothing = bench.pWindow->findChild<QLabel*>("labelNoExercise");
	const QStringList visible = getVisible(pTree);
	CHECK_EQUAL(visible.join('|').toStdString(), "Where are the drums?|The measure and the beat|Count the eighth notes|Rests: do not play|Two notes together|The signs of the hi-hat|Repeat bars|You can read");

	// Name, folder and instructions, in any order
	pSearch->setText(QString("  FOOT answ%1rs first").arg(QChar(0xC9)));
	CHECK_EQUAL(getVisible(pTree).join('|').toStdString(), "The foot answers");
	CHECK(!pTree->dragEnabled());
	pSearch->setText("styles");
	CHECK_EQUAL(getVisible(pTree).size(), 4);
	pSearch->setText("nothing like that");
	CHECK(getVisible(pTree).isEmpty() && !pNothing->isHidden());
	press(pSearch, Qt::Key_Escape);
	CHECK(pSearch->text().isEmpty() && pNothing->isHidden() && pTree->dragEnabled());
	CHECK(getVisible(pTree)==visible); // The folders are closed again
	CHECK(!rExercises.isListModified());

	// Next and Previous follow the visible exercises
	pSearch->setText("styles");
	CHECK(rExercises.select(findId(list, "Swing")).isEmpty());
	CHECK(rExercises.getNext()==findId(list, "Funk") && rExercises.getPrevious()==findId(list, "Shuffle"));

	// States
	pSearch->clear();
	CHECK(rExercises.setDone({findId(list, "Shuffle")}, true).isEmpty());
	pState->setCurrentIndex(3);
	CHECK_EQUAL(getVisible(pTree).join('|').toStdString(), "Shuffle");
	pState->setCurrentIndex(1);
	CHECK(getVisible(pTree).isEmpty());
	pState->setCurrentIndex(2);
	CHECK_EQUAL(getVisible(pTree).size(), 75);
	CHECK(rExercises.setDone({findId(list, "Swing")}, true).isEmpty());
	CHECK(getVisible(pTree).contains("Swing")); // The current one does not disappear under the mouse

	// Another exercise is opened: it must be visible
	CHECK(rExercises.select(findId(list, "Shuffle")).isEmpty());
	CHECK_EQUAL(pState->currentIndex(), 0);
	CHECK(pTree->currentItem() && pTree->currentItem()->text(0)=="Shuffle");
}

TEST(exercisepack, "next and previous exercise")
{
	WindowBench bench;
	Exercises& rExercises = *bench.pWindow->findChild<Exercises*>();
	const ExerciseList& list = rExercises.getList();
	QPushButton* pNext = bench.pWindow->findChild<QPushButton*>("buttonNextExercise");
	QPushButton* pPrevious = bench.pWindow->findChild<QPushButton*>("buttonPreviousExercise");
	CHECK(rExercises.select(list.getExercises().front()->id).isEmpty());
	CHECK(pNext->isEnabled() && !pPrevious->isEnabled());
	const QString second = list.getExercises()[1]->name;
	CHECK_EQUAL(pNext->toolTip().toStdString(), second.toHtmlEscaped().toStdString());
	pNext->click();
	CHECK_EQUAL(rExercises.getCurrentNode()->name.toStdString(), second.toStdString());
	CHECK(pPrevious->isEnabled());
	pPrevious->click();
	CHECK_EQUAL(rExercises.getCurrent(), list.getExercises().front()->id);
	CHECK(rExercises.select(list.getExercises().back()->id).isEmpty());
	CHECK(!pNext->isEnabled() && pPrevious->isEnabled());
}

TEST(exercisepack, "the scores of the user have their own tab, and the pack does not change")
{
	QTemporaryDir dir;
	QStringList paths;
	for (int i=0; i<2; ++i)
	{
		paths << dir.filePath(QString("Song %1.exercise").arg(i+1));
		QFile file(paths.back());
		CHECK(file.open(QIODevice::WriteOnly));
		file.write(createResult(i));
	}
	const char* const SCORES = "Dropped scores[Song 1, Song 2]";
	{
		WindowBench bench;
		Exercises& rExercises = *bench.pWindow->findChild<Exercises*>();
		const ExerciseList& list = rExercises.getList();
		ExercisesWidget* pWidget = bench.pWindow->findChild<ExercisesWidget*>();
		QTabBar* pTabs = bench.pWindow->findChild<QTabBar*>("tabsLists");
		ExerciseTree* pPack = bench.pWindow->findChild<ExerciseTree*>("treeExercises");
		ExerciseTree* pScores = bench.pWindow->findChild<ExerciseTree*>("treeScores");
		QWidget* pTitle = bench.pWindow->findChild<QWidget*>("widgetPack");
		QAction* pRemove = bench.pWindow->findChild<QAction*>("actionRemoveExercise");
		const auto getTitle = [&bench]() {return bench.pWindow->findChild<QLabel*>("labelList")->text().toStdString();};
		CHECK_EQUAL(pTabs->count(), 2);
		CHECK(!pWidget->isScores() && pTabs->tabText(1)=="My Scores" && !pTabs->tabIcon(1).isNull() && !pTitle->isHidden() && list.getScores().children.empty());
		CHECK_EQUAL(pRemove->text().toStdString(), "Remove from the Pack");
		CHECK_EQUAL(pScores->topLevelItemCount(), 0);

		// A file dropped on the window: in "My Scores", which is displayed
		rExercises.open({paths[0]});
		CHECK_EQUAL(toText(list.getScores()), "Dropped scores[Song 1]");
		CHECK(pWidget->isScores() && pTabs->tabText(1)=="My Scores (1)" && pTitle->isHidden());
		CHECK_EQUAL(pRemove->text().toStdString(), "Remove from My Scores");
		CHECK(pScores->findItem(rExercises.getCurrent()) && !pPack->findItem(rExercises.getCurrent()));
		CHECK(pScores->findItem(rExercises.getCurrent())->font(0).bold());
		CHECK(!rExercises.isListModified());
		CHECK_EQUAL(getTitle(), "Drum lessons");
		CHECK_EQUAL(pPack->topLevelItemCount(), 6);
		CHECK(rExercises.getState()["in_my_scores"].toBool());

		// The next exercise is never in the other list
		rExercises.open({paths[1]});
		CHECK_EQUAL(toText(list.getScores()), SCORES);
		const int song1 = findId(list, "Song 1");
		const int song2 = findId(list, "Song 2");
		CHECK(rExercises.getCurrent()==song2 && rExercises.getPrevious()==song1 && rExercises.getNext()==ExerciseList::ROOT);
		const int last = list.getExercises()[list.getExercises().size()-3]->id;
		CHECK(pPack->findItem(last) && rExercises.select(last).isEmpty());
		CHECK(!pWidget->isScores() && rExercises.getNext()==ExerciseList::ROOT && rExercises.getPrevious()!=ExerciseList::ROOT);
		CHECK(!rExercises.getState().contains("in_my_scores"));

		// A folder in the list which is displayed, and Undo shows what it changes
		pTabs->setCurrentIndex(1);
		pScores->setCurrentItem(nullptr);
		CHECK_EQUAL(pWidget->getSelectedFolder(), int(ExerciseList::SCORES));
		emit pWidget->signalAddFolder(pWidget->getSelectedFolder());
		CHECK_EQUAL(toText(list.getScores()), std::string(SCORES)+", New folder[]");
		CHECK(!rExercises.isListModified());
		CHECK(rExercises.getCurrent()==last && pWidget->isScores()); // The user looks at the other list: it stays
		pTabs->setCurrentIndex(0);
		CHECK(rExercises.undo().isEmpty());
		CHECK_EQUAL(toText(list.getScores()), SCORES);
		CHECK(pWidget->isScores() && !rExercises.isListModified());

		// Only a change of the pack is to save in its file
		CHECK(rExercises.addFolder("Mine", ExerciseList::ROOT).isEmpty());
		CHECK_EQUAL(getTitle(), "Drum lessons *");
		CHECK(rExercises.undo().isEmpty());
		CHECK(!pWidget->isScores() && !rExercises.isListModified());
		CHECK(rExercises.move({song2}, ExerciseList::SCORES, 0).isEmpty());
		CHECK_EQUAL(toText(list.getScores()), "Song 2, Dropped scores[Song 1]");
		CHECK(!rExercises.isListModified());
		CHECK(rExercises.undo().isEmpty());

		// The first level is not an item
		CHECK(!rExercises.rename(ExerciseList::SCORES, "Other").isEmpty() && !rExercises.remove({ExerciseList::SCORES}).isEmpty());

		// Another pack: the scores stay, even the one which is displayed
		CHECK(rExercises.select(song2).isEmpty());
		CHECK(rExercises.newList().isEmpty());
		CHECK_EQUAL(toText(list.getScores()), SCORES);
		CHECK(rExercises.getCurrent()==song2 && list.getRoot().children.empty());
		CHECK(rExercises.getPlayer().getScore().title=="My result");
		CHECK(rExercises.openProvidedList("Rock and metal").isEmpty());
		CHECK_EQUAL(toText(list.getScores()), SCORES);
		CHECK(rExercises.getCurrent()==song2 && !rExercises.isListModified());
	}

	// Closed, then opened again: they are in their own file
	CHECK(QFileInfo::exists(WindowBench::getScoresPath()));
	{
		WindowBench bench(QKeySequence(), false, false, true);
		Exercises& rExercises = *bench.pWindow->findChild<Exercises*>();
		const ExerciseList& list = rExercises.getList();
		CHECK_EQUAL(toText(list.getScores()), SCORES);
		CHECK_EQUAL(bench.pWindow->findChild<QLabel*>("labelList")->text().toStdString(), "Rock and metal");
		CHECK_EQUAL(bench.pWindow->findChild<QTabBar*>("tabsLists")->tabText(1).toStdString(), "My Scores (2)");
		CHECK(rExercises.select(findId(list, "Song 1")).isEmpty());
		CHECK(rExercises.getPlayer().getScore().title=="My result" && bench.pWindow->findChild<ExercisesWidget*>()->isScores());
	}
}

TEST(exercisepack, "the songs added to the pack by the previous versions go to the scores of the user")
{
	const QString copyPath = QSettings().value("ExerciseList/Copy").toString();
	const auto add = [](ExerciseList& rList, const char* pName, bool bFolder, int folder)
	{
		ExerciseList::Node::Ptr pNode(new ExerciseList::Node);
		pNode->bFolder = bFolder;
		pNode->name = pName;
		pNode->score.title = pName;
		pNode->score.source = bFolder ? QString() : QString("sn4 sn sn sn");
		const int id = pNode->id;
		CHECK(rList.add(std::move(pNode), folder).isEmpty());
		return id;
	};
	for (const bool bOwnFolder : {false, true})
	{
		{
			WindowBench bench; // Nothing from the other tests
		}
		ExerciseList old;
		CHECK(old.readProvidedList("Drum lessons").isEmpty());
		add(old, "Full score", false, add(old, "Song A", true, add(old, "My Songs", true, ExerciseList::ROOT)));
		add(old, "Shown", false, add(old, "Assistant", true, ExerciseList::ROOT));
		if (bOwnFolder)
		{
			add(old, "Mine", true, ExerciseList::ROOT);
		}
		CHECK(old.write(copyPath).isEmpty());
		QFile::remove(WindowBench::getScoresPath());
		QSettings().setValue("ExerciseList/File", QString());
		QSettings().setValue("ExerciseList/Modified", true);
		{
			WindowBench bench(QKeySequence(), false, false, true);
			Exercises& rExercises = *bench.pWindow->findChild<Exercises*>();
			const ExerciseList& list = rExercises.getList();
			CHECK_EQUAL(toText(list.getScores()), "My Songs[Song A[Full score]], Assistant[Shown]");
			CHECK_EQUAL(int(list.getRoot().children.size()), bOwnFolder ? 7 : 6);
			CHECK_EQUAL(rExercises.isListModified(), bOwnFolder); // The pack is as eProDrums gives it, except if the user has changed something else
			CHECK_EQUAL(bench.pWindow->findChild<QLabel*>("labelList")->text().toStdString(), bOwnFolder ? "Drum lessons *" : "Drum lessons");
			CHECK_EQUAL(bench.pWindow->findChild<QTabBar*>("tabsLists")->tabText(1).toStdString(), "My Scores (2)");

			// Only the first time: a folder with this name can be in a pack
			CHECK(rExercises.addFolder("My Songs", ExerciseList::ROOT).isEmpty());
		}
		CHECK(QFileInfo::exists(WindowBench::getScoresPath()));
		WindowBench bench(QKeySequence(), false, false, true);
		const ExerciseList& list = bench.pWindow->findChild<Exercises*>()->getList();
		CHECK_EQUAL(toText(list.getScores()), "My Songs[Song A[Full score]], Assistant[Shown]");
		CHECK_EQUAL(list.getRoot().children.back()->name.toStdString(), "My Songs");
	}
}

TEST(exercisepack, "the scores are exported as LilyPond texts or as PDF documents")
{
	QTemporaryDir dir;
	QTemporaryDir cache; // Nothing is drawn
	const QVariant oldCache = QSettings().value("ExerciseList/Cache");
	QSettings().setValue("ExerciseList/Cache", cache.path());
	{
		ToolBench bench;
		Exercises& rExercises = bench.rExercises;
		const ExerciseList& list = rExercises.getList();
		const int folder = findId(list, "Level 1: first steps");
		const ExerciseList::Node& first = *list.find(folder)->children[0];
		const auto isBusy = [&rExercises]() {return rExercises.isExporting() || rExercises.getState().contains("scores_being_drawn");};
		const auto wait = [&]() {for (int i=0; i<500 && isBusy(); ++i) {bench.wait(20);} return !isBusy();};
		const auto getFiles = [](const QString& path) {return QDir(path).entryList(QDir::Files, QDir::Name);};

		// The files have the names of the exercises, a folder is a sub-folder, and an exercise is never written twice
		const std::vector<Exercises::ExportedScore> files = rExercises.getExportedScores({folder, first.id, folder}, dir.filePath("out"), Exercises::LILYPOND_FORMAT);
		CHECK_EQUAL(int(files.size()), 12);
		CHECK(files[0].id==first.id && files[0].path.startsWith(dir.filePath("out/Level 1- first steps/")) && files[0].path.endsWith(".ly"));
		CHECK_EQUAL(int(rExercises.getExportedScores({first.id, list.find(folder)->children[1]->id}, dir.path(), Exercises::PDF_FORMAT).size()), 2);
		CHECK_EQUAL(QFileInfo(rExercises.getExportedScores({first.id}, dir.path(), Exercises::PDF_FORMAT)[0].path).dir().path().toStdString(), QDir(dir.path()).path().toStdString());
		CHECK(rExercises.getExportedScores({-5, 999999}, dir.path(), Exercises::PDF_FORMAT).empty());

		// Two scores of the user with the same name, and a name which can't be the one of a file
		const QString result = dir.filePath("CON.exercise");
		QFile file(result);
		CHECK(file.open(QIODevice::WriteOnly));
		file.write(createResult(0));
		file.close();
		rExercises.open({result, result});
		const int dropped = findId(list, "Dropped scores");
		const std::vector<Exercises::ExportedScore> same = rExercises.getExportedScores({ExerciseList::SCORES}, dir.filePath("mine"), Exercises::LILYPOND_FORMAT);
		CHECK_EQUAL(int(same.size()), 2);
		CHECK_EQUAL(same[0].path.toStdString(), dir.filePath("mine/Dropped scores/_CON.ly").toStdString());
		CHECK_EQUAL(same[1].path.toStdString(), dir.filePath("mine/Dropped scores/_CON (2).ly").toStdString());

		// The first level of "My Scores" is not a folder that an assistant marks, removes or resets
		for (const char* pAction : {"mark_done", "remove_mark", "remove", "reset_result", "rename", "draw_again"})
		{
			CHECK(bench.refuse("edit_exercise_pack", {{"action", pAction}, {"id", int(ExerciseList::SCORES)}, {"name", "x"}}).contains("does not exist"));
		}
		CHECK_EQUAL(bench.use("list_exercises")["my_scores"].toObject()["exercises_done"].toInt(), 0);

		// LilyPond texts: at once, and they can be opened again
		const QJsonObject lilypond = bench.use("export_scores", {{"ids", QJsonArray{folder, dropped}}, {"folder", dir.filePath("ly")}, {"format", "ly"}});
		CHECK_EQUAL(lilypond["state"].toString().toStdString(), "done");
		CHECK_EQUAL(lilypond["written"].toInt(), 14);
		CHECK(!lilypond.contains("not_written"));
		CHECK_EQUAL(int(getFiles(dir.filePath("ly/Level 1- first steps")).size()), 12);
		CHECK_EQUAL(getFiles(dir.filePath("ly/Dropped scores")).join(", ").toStdString(), "_CON (2).ly, _CON.ly");
		QFile written(dir.filePath("ly/Level 1- first steps/"+getFiles(dir.filePath("ly/Level 1- first steps"))[0]));
		CHECK(written.open(QIODevice::ReadOnly));
		Score score;
		score.source = QString::fromUtf8(written.readAll());
		score.readTexts();
		CHECK(score.source.contains("\\drummode") && !score.title.isEmpty() && !score.instructions.isEmpty());
		QFile own(dir.filePath("ly/Dropped scores/_CON.ly"));
		CHECK(own.open(QIODevice::ReadOnly));
		CHECK(own.readAll().startsWith("%% title: My result\n%% eProDrums: beginning of the settings")); // Its title is not in its text

		// An existing file is never replaced by an assistant, and the folder is a real one
		CHECK(bench.refuse("export_scores", {{"ids", QJsonArray{first.id}}, {"folder", dir.filePath("ly/Level 1- first steps")}, {"format", "ly"}}).contains("already exist"));
		CHECK(bench.refuse("export_scores", {{"ids", QJsonArray{first.id}}, {"folder", "relative"}, {"format", "ly"}}).contains("complete path"));
		CHECK(bench.refuse("export_scores", {{"ids", QJsonArray{first.id}}, {"folder", dir.filePath("x")}, {"format", "doc"}}).contains("format"));
		CHECK(bench.refuse("export_scores", {{"ids", QJsonArray{999999}}, {"folder", dir.filePath("x")}, {"format", "ly"}}).contains("no exercise"));
		CHECK(!QFileInfo::exists(dir.filePath("x")));

		// PDF documents: LilyPond writes them, one after the other
		const QJsonObject pdf = bench.use("export_scores", {{"ids", QJsonArray{folder}}, {"folder", dir.filePath("pdf")}, {"format", "pdf"}});
		CHECK_EQUAL(pdf["state"].toString().toStdString(), "exporting");
		CHECK_EQUAL(pdf["files"].toInt(), 12);
		CHECK(rExercises.isExporting() && rExercises.getState()["export_in_progress"].toBool());
		CHECK(!rExercises.exportScores(files, Exercises::PDF_FORMAT, Exercises::ExportCallback()).isEmpty()); // One at a time
		CHECK(wait());
		const QString pdfDir = dir.filePath("pdf/Level 1- first steps");
		CHECK_EQUAL(int(getFiles(pdfDir).size()), 12);
		for (const QString& name : getFiles(pdfDir))
		{
			QFile document(QDir(pdfDir).filePath(name));
			CHECK(name.endsWith(".pdf") && document.open(QIODevice::ReadOnly) && document.size()>2000 && document.read(5)=="%PDF-");
		}
		CHECK_EQUAL(bench.pWindow->findChild<QLabel*>("labelDrawing")->text().toStdString(), "PDF documents written: 12.");
		CHECK_EQUAL(rExercises.getState()["last_export"].toObject()["written"].toInt(), 12);
		CHECK(!rExercises.getState()["last_export"].toObject().contains("not_written") && !rExercises.getState().contains("export_in_progress"));

		// A file chosen by the user: LilyPond receives the title, the instructions, and pages to print
		QString error = "?";
		int count = -1;
		CHECK(rExercises.exportScores({Exercises::ExportedScore{first.id, dir.filePath("one.pdf")}}, Exercises::PDF_FORMAT, [&](const QString& e, int c) {error = e; count = c;}).isEmpty());
		CHECK(count==-1 && wait());
		CHECK(error.isEmpty() && count==1);
		QFile one(dir.filePath("one.pdf"));
		CHECK(one.open(QIODevice::ReadOnly));
		const QByteArray document = one.readAll();
		CHECK(document.contains("\\drummode") && document.contains("title = \""+first.getTexts().title.toUtf8()+"\"") && document.contains("paper-width = 210"));
		CHECK(document.contains("page-breaking = #ly:one-page-breaking") && document.indexOf("#ly:optimal-breaking")>document.indexOf("#ly:one-page-breaking") && document.contains("autoBreaksOff = \\autoLineBreaksOff"));

		// A file which can't be replaced is in the answer, with the name of the exercise
		CHECK(rExercises.exportScores({Exercises::ExportedScore{first.id, dir.filePath("one.pdf")}}, Exercises::PDF_FORMAT, [&](const QString& e, int c) {error = e; count = c;}).isEmpty());
		CHECK(wait());
#ifdef Q_OS_WIN
		CHECK(count==0 && error.startsWith(first.name+": ") && rExercises.getState()["last_export"].toObject()["not_written"].toString()==error);
#endif
		one.close();

		// The file is replaced
		CHECK(rExercises.exportScores({Exercises::ExportedScore{first.id, dir.filePath("one.pdf")}, Exercises::ExportedScore{findId(list, "_CON"), dir.filePath("two.pdf")}}, Exercises::PDF_FORMAT, [&](const QString& e, int c) {error = e; count = c;}).isEmpty());
		CHECK(wait());
		CHECK_EQUAL(count, int(QFileInfo::exists(dir.filePath("two.pdf")))+1);
		CHECK_EQUAL(error.isEmpty(), QFileInfo::exists(dir.filePath("two.pdf")));

		// Cancelled: nothing is written
		const int next = findId(list, "Level 2: beginner");
		CHECK(rExercises.exportScores(rExercises.getExportedScores({next}, dir.filePath("cancelled"), Exercises::PDF_FORMAT), Exercises::PDF_FORMAT, [&](const QString& e, int c) {error = e; count = c;}).isEmpty());
		CHECK(rExercises.isExporting());
		bench.pWindow->findChild<QPushButton*>("buttonCancelDrawing")->click();
		CHECK(!rExercises.isExporting() && count==0 && !error.isEmpty() && !QFileInfo::exists(dir.filePath("cancelled")));

		// Nothing to write: the answer comes at once, and the next documents are not refused
		error = "?";
		count = -1;
		CHECK(rExercises.exportScores({Exercises::ExportedScore{999999, dir.filePath("none.pdf")}}, Exercises::PDF_FORMAT, [&](const QString& e, int c) {error = e; count = c;}).isEmpty());
		CHECK(!rExercises.isExporting() && count==0 && error.contains("does not exist") && !rExercises.getState().contains("export_in_progress"));
		CHECK(rExercises.exportScores({Exercises::ExportedScore{first.id, dir.filePath("after.pdf")}}, Exercises::PDF_FORMAT, [&](const QString& e, int c) {error = e; count = c;}).isEmpty());
		CHECK(wait() && count==1 && error.isEmpty());

		// The menu of the list
		ExerciseTree* pTree = bench.pWindow->findChild<ExerciseTree*>("treeExercises");
		bench.pWindow->findChild<QTabBar*>("tabsLists")->setCurrentIndex(0);
		pTree->setCurrentItem(pTree->findItem(folder));
		bool bMenu = false;
		QTimer::singleShot(50, [&bMenu]()
		{
			QMenu* pMenu = qobject_cast<QMenu*>(QApplication::activePopupWidget());
			QMenu* pExport = pMenu ? pMenu->findChild<QMenu*>("menuExportScores") : nullptr;
			bMenu = pExport && pExport->isEnabled() && pExport->title()=="Export the 12 Scores" && pExport->findChild<QAction*>("actionExportLilypond") && pExport->findChild<QAction*>("actionExportPdf")
					&& !pExport->findChild<QAction*>("actionExportLilypond")->icon().isNull() && !pExport->findChild<QAction*>("actionExportPdf")->icon().isNull();
			if (pMenu)
			{
				pMenu->close();
			}
		});
		emit pTree->customContextMenuRequested(pTree->visualItemRect(pTree->findItem(folder)).center());
		CHECK(bMenu);

		// The pack of someone else, with a program in a score: LilyPond does not read it for an assistant
		{
			ExerciseList other;
			for (const char* pName : {"Program", "Plain"})
			{
				ExerciseList::Node::Ptr pNode(new ExerciseList::Node);
				pNode->name = pName;
				pNode->score.title = pName;
				pNode->score.source = QString(pName)=="Program" ? "sn4 #(system \"dir\")" : "sn4 sn sn";
				CHECK(other.add(std::move(pNode)).isEmpty());
			}
			CHECK(other.write(dir.filePath("friend.exercisepack")).isEmpty());
		}
		CHECK(rExercises.openList(dir.filePath("friend.exercisepack")).isEmpty());
		const QJsonObject both = bench.use("export_scores", {{"ids", QJsonArray{int(ExerciseList::ROOT)}}, {"folder", dir.filePath("friend")}, {"format", "pdf"}});
		CHECK_EQUAL(both["state"].toString().toStdString(), "exporting");
		CHECK(wait());
		CHECK_EQUAL(getFiles(dir.filePath("friend")).join(", ").toStdString(), "Plain.pdf");
		CHECK_EQUAL(rExercises.getState()["last_export"].toObject()["written"].toInt(), 1);
		CHECK(rExercises.getState()["last_export"].toObject()["not_written"].toString().startsWith("Program: its score contains a program"));
		const QJsonObject alone = bench.use("export_scores", {{"ids", QJsonArray{findId(list, "Program")}}, {"folder", dir.filePath("alone")}, {"format", "pdf"}});
		CHECK(alone["state"].toString()=="done" && alone["written"].toInt()==0 && alone["not_written"].toString().contains("only the user can accept it") && !rExercises.isExporting());

		// The user is asked, as when the score is drawn
		const std::vector<Exercises::ExportedScore> asked = rExercises.getExportedScores({ExerciseList::ROOT}, dir.filePath("asked"), Exercises::PDF_FORMAT);
		CHECK(rExercises.acceptPrograms({asked[1]})); // No question for the other score
		Test::isDialogExpected() = true;
		onNextWindow([](QWidget* pDialog)
		{
			QMessageBox* pBox = static_cast<QMessageBox*>(pDialog);
			CHECK(pBox->text().contains("\n\nProgram\n\n") && pBox->text().contains("someone you trust") && !pBox->text().contains("Plain"));
			pBox->button(QMessageBox::Cancel)->click();
		});
		CHECK(!rExercises.acceptPrograms(asked));
		onNextWindow([](QWidget* pDialog)
		{
			for (QAbstractButton* pButton : static_cast<QMessageBox*>(pDialog)->buttons())
			{
				if (pButton->text()=="Export")
				{
					pButton->click();
				}
			}
		});
		CHECK(rExercises.acceptPrograms(asked));
		Test::isDialogExpected() = false;
		CHECK(rExercises.exportScores(asked, Exercises::PDF_FORMAT, [&](const QString& e, int c) {error = e; count = c;}).isEmpty());
		CHECK(wait() && count==2 && error.isEmpty());
		CHECK_EQUAL(getFiles(dir.filePath("asked")).join(", ").toStdString(), "Plain.pdf, Program.pdf");
	}
	QSettings().setValue("ExerciseList/Cache", oldCache);
}

TEST(exercisepack, "an exported LilyPond text is complete, and it is opened again without its settings")
{
	QTemporaryDir dir;
	QTemporaryDir cache; // LilyPond draws
	const QVariant oldCache = QSettings().value("ExerciseList/Cache");
	QSettings().setValue("ExerciseList/Cache", cache.path());
	{
		ToolBench bench;
		Exercises& rExercises = bench.rExercises;
		const ExerciseList& list = rExercises.getList();
		const auto waitFor = [&](const std::function<bool()>& isReady) {for (int i=0; i<300 && !isReady(); ++i) {bench.wait(20);} return isReady();};
		const auto getSources = [&list]()
		{
			QStringList sources;
			for (const ExerciseList::Node* pNode : list.getExercises())
			{
				if (ExerciseList::isScore(*pNode))
				{
					sources << pNode->getTexts().source;
				}
			}
			return sources;
		};

		// A score of an assistant, with a ghost note: its title and its instructions are not in its text
		const QJsonObject shown = bench.use("show_exercise", {{"title", "Ghosts"}, {"instructions", "Softly"}, {"lilypond", "sn4 \\ghost sn sn sn"}, {"tempo", 90}});
		CHECK(!shown.contains("error"));
		const QStringList before = getSources();
		CHECK_EQUAL(int(before.size()), 1);
		const QJsonObject exported = bench.use("export_scores", {{"ids", QJsonArray{int(ExerciseList::SCORES)}}, {"folder", dir.filePath("out")}, {"format", "ly"}});
		CHECK_EQUAL(exported["written"].toInt(), 1);
		const QString path = dir.filePath("out/Assistant/Ghosts.ly");
		QFile file(path);
		CHECK(file.open(QIODevice::ReadOnly));
		const QString text = QString::fromUtf8(file.readAll());
		file.close();

		// LilyPond reads it alone: the notation, the legend, the title and the instructions are before the score
		CHECK(text.startsWith("%% title: Ghosts\n%% instructions: Softly\n%% eProDrums: beginning of the settings"));
		CHECK(text.endsWith("%% eProDrums: end of the settings\n\n"+before[0]));
		CHECK(text.contains("\nghost = #(define-music-function") && text.contains("(define (epd-create-legend)") && text.contains("\\header { title = \"Ghosts\" }") && text.contains("#(set! epd-instructions \"Softly\")"));

		// Opened again by the user: nothing is asked for the program of the settings, which are not kept
		rExercises.open({path});
		CHECK(waitFor([&]() {return !rExercises.isDrawing() && getSources().size()==2;}));
		const QStringList after = getSources();
		CHECK_EQUAL(int(after.size()), 2);
		for (const QString& source : after)
		{
			CHECK(!source.contains("epd-") && source.contains("\\ghost sn"));
		}
		CHECK(after.contains("%% title: Ghosts\n%% instructions: Softly\n"+before[0]));

		// The file of a score of a song begins with the name of the song, then its folders: its name alone does not tell what it is
		int songs = ExerciseList::ROOT;
		int song = ExerciseList::ROOT;
		int bars = ExerciseList::ROOT;
		CHECK(rExercises.addFolder("My Songs", ExerciseList::SCORES, ExerciseList::END, &songs).isEmpty());
		CHECK(rExercises.addFolder("Loud: The Band", songs, ExerciseList::END, &song).isEmpty());
		CHECK(rExercises.addFolder("Bars 5 to 8 (Verse 1)", song, ExerciseList::END, &bars).isEmpty());
		CHECK(!bench.use("show_exercise", {{"title", "Full score (Expert)"}, {"instructions", "Play"}, {"lilypond", "sn4 sn sn bd"}, {"tempo", 90}, {"folder", song}}).contains("error"));
		CHECK(!bench.use("show_exercise", {{"title", "1. Hands only"}, {"instructions", "Play"}, {"lilypond", "sn4 sn bd bd"}, {"tempo", 90}, {"folder", bars}}).contains("error"));
		CHECK(!bench.use("show_exercise", {{"title", "Alone"}, {"instructions", "Play"}, {"lilypond", "sn4 bd bd bd"}, {"tempo", 90}, {"folder", songs}}).contains("error"));
		const int full = findId(list, "Full score (Expert)");
		const int hands = findId(list, "1. Hands only");
		CHECK_EQUAL(rExercises.getExportName(full).toStdString(), "Loud- The Band - Full score (Expert)");
		CHECK_EQUAL(rExercises.getExportName(hands).toStdString(), "Loud- The Band - Bars 5 to 8 (Verse 1) - 1. Hands only");
		CHECK_EQUAL(rExercises.getExportName(findId(list, "Alone")).toStdString(), "Alone"); // No song
		CHECK_EQUAL(rExercises.getExportName(findId(list, "Ghosts")).toStdString(), "Ghosts"); // Only the songs
		CHECK_EQUAL(rExercises.getExportName(list.getExercises().front()->id).toStdString(), list.getExercises().front()->name.toStdString()); // And not the pack
		CHECK(rExercises.getExportName(song).isEmpty() && rExercises.getExportName(999999).isEmpty() && rExercises.getExportName(ExerciseList::SCORES).isEmpty());
		const std::vector<Exercises::ExportedScore> ofSong = rExercises.getExportedScores({song}, dir.filePath("song"), Exercises::PDF_FORMAT);
		CHECK_EQUAL(int(ofSong.size()), 2);
		CHECK_EQUAL(ofSong[0].path.toStdString(), dir.filePath("song/Loud- The Band/Bars 5 to 8 (Verse 1)/Loud- The Band - Bars 5 to 8 (Verse 1) - 1. Hands only.pdf").toStdString());
		CHECK_EQUAL(ofSong[1].path.toStdString(), dir.filePath("song/Loud- The Band/Loud- The Band - Full score (Expert).pdf").toStdString());
		CHECK_EQUAL(rExercises.getExportedScores({full}, dir.filePath("one"), Exercises::LILYPOND_FORMAT)[0].path.toStdString(), dir.filePath("one/Loud- The Band - Full score (Expert).ly").toStdString());

		// The two formats have their icon in the menu
		CHECK(Icons::get(Icons::SCORE_TEXT).pixmap(16, 16).toImage()!=Icons::get(Icons::SCORE_PDF).pixmap(16, 16).toImage());

		// And given again by an assistant
		const QJsonObject again = bench.use("show_score", {{"lilypond", text}});
		CHECK(!again.contains("error") && rExercises.isTemporary());
		CHECK(!rExercises.getPlayer().getScore().source.contains("epd-"));
	}
	QSettings().setValue("ExerciseList/Cache", oldCache);
}

TEST(exercisepack, "a score whose folder was removed meanwhile does not go to the pack")
{
	QTemporaryDir cache; // LilyPond draws
	const QVariant oldCache = QSettings().value("ExerciseList/Cache");
	QSettings().setValue("ExerciseList/Cache", cache.path());
	{
		ToolBench bench;
		Exercises& rExercises = bench.rExercises;
		const ExerciseList& list = rExercises.getList();
		const size_t packCount = list.getRoot().children.size();
		int folder = ExerciseList::ROOT;
		CHECK(rExercises.addFolder("Gone", ExerciseList::SCORES, ExerciseList::END, &folder).isEmpty());
		bool bRemoved = false;
		QTimer timer;
		QObject::connect(&timer, &QTimer::timeout, [&]()
		{
			if (rExercises.isDrawing()) // The folder exists when the assistant asks
			{
				timer.stop();
				bRemoved = rExercises.remove({folder}).isEmpty();
			}
		});
		timer.start(2);
		const QJsonObject shown = bench.use("show_exercise", {{"title", "Kept"}, {"instructions", "Play"}, {"lilypond", "sn4 sn sn sn"}, {"tempo", 90}, {"folder", folder}});
		timer.stop();
		CHECK(bRemoved && !shown.contains("error"));
		CHECK_EQUAL(toText(list.getScores()), "Kept");
		CHECK(list.getRoot().children.size()==packCount && !rExercises.isListModified());
	}
	QSettings().setValue("ExerciseList/Cache", oldCache);
}

TEST(exercisepack, "a file of the scores of the user which can't be read is kept")
{
	{
		WindowBench bench; // Nothing from the other tests
	}
	const QString path = WindowBench::getScoresPath();
	const QDir dir = QFileInfo(path).dir();
	const QStringList kept = {"my-scores.unreadable.exercisepack", "my-scores.unreadable-2.exercisepack"};
	const auto read = [&dir](const QString& name)
	{
		QFile file(dir.filePath(name));
		return file.open(QIODevice::ReadOnly) ? file.readAll().toStdString() : std::string("no file");
	};
	for (const QString& name : kept) {QFile::remove(dir.filePath(name));}

	// Damaged, or written by a newer version: the empty list of this time does not replace it
	for (const char* pContent : {"first", "second"})
	{
		QFile file(path);
		CHECK(file.open(QIODevice::WriteOnly));
		file.write(pContent);
		file.close();
		WindowBench bench(QKeySequence(), false, false, true);
		Exercises& rExercises = *bench.pWindow->findChild<Exercises*>();
		CHECK(rExercises.getList().getScores().children.empty());
		CHECK(rExercises.addFolder(pContent, ExerciseList::SCORES).isEmpty());
	}
	CHECK_EQUAL(read(kept[0]), "first");
	CHECK_EQUAL(read(kept[1]), "second");

	// The scores of this time are written as usual
	{
		WindowBench bench(QKeySequence(), false, false, true);
		CHECK_EQUAL(toText(bench.pWindow->findChild<Exercises*>()->getList().getScores()), "second[]");
	}
	for (const QString& name : kept) {QFile::remove(dir.filePath(name));}
}

TEST(exercisepack, "the description is written in Markdown")
{
	WindowBench bench;
	Exercises& rExercises = *bench.pWindow->findChild<Exercises*>();
	QTextBrowser* pView = bench.pWindow->findChild<QTextBrowser*>("viewDescription");
	QPlainTextEdit* pEdit = bench.pWindow->findChild<QPlainTextEdit*>("editDescription");
	QToolButton* pPencil = bench.pWindow->findChild<QToolButton*>("buttonEditDescription");
	CHECK(pView->toPlainText().contains("15 minutes each day are better") && !pView->toPlainText().contains("**"));
	CHECK(pEdit->isHidden() && !pView->isHidden());

	pPencil->click();
	CHECK(!pEdit->isHidden() && pView->isHidden() && pEdit->toPlainText().contains("**15 minutes each day**"));
	pEdit->setPlainText("First\nSecond **bold** <b>html</b> ![x](file:///c:/x.png)");
	pPencil->click();
	CHECK(pEdit->isHidden());
	CHECK(pView->toPlainText().startsWith("First\nSecond bold"));
	CHECK(!pView->loadResource(QTextDocument::ImageResource, QUrl("file:///c:/x.png")).isValid());
	CHECK(rExercises.isListModified());
	CHECK(rExercises.undo().isEmpty()); // Everything written in one time
	CHECK(rExercises.getList().description.contains("# Drum lessons") && !rExercises.isListModified());
	CHECK(pView->toPlainText().contains("15 minutes"));
}

TEST(exercisepack, "an assistant shows a score without changing the pack")
{
	ToolBench bench;
	const ExerciseList& list = bench.rExercises.getList();
	const size_t count = list.getExercises().size();
	QWidget* pBanner = bench.pWindow->findChild<QWidget*>("frameAddToPack");
	const QJsonObject shown = bench.use("show_score", {{"lilypond", "sn4 sn sn sn"}});
	CHECK(shown["not_in_pack"].toBool());
	CHECK(bench.rExercises.isTemporary() && !pBanner->isHidden() && !bench.rExercises.isListModified());
	CHECK_EQUAL(int(list.getExercises().size()), int(count));
	CHECK(!bench.pWindow->findChild<ExerciseTree*>("treeExercises")->currentItem());
	CHECK(bench.use("get_state")["exercise_pack"].isObject());

	// Lost when another one is opened
	CHECK(bench.rExercises.select(findId(list, "Rests")).isEmpty());
	CHECK(!bench.rExercises.isTemporary() && pBanner->isHidden());

	bench.use("show_score", {{"lilypond", "sn4 sn sn sn"}, {"title", "Shown"}, {"tempo", 120}});
	bench.pWindow->findChild<QPushButton*>("buttonAddToPack")->click();
	CHECK(!bench.rExercises.isTemporary() && pBanner->isHidden() && !bench.rExercises.isListModified()); // In "My Scores": the pack has no change
	CHECK_EQUAL(int(list.getExercises().size()), int(count)+1);
	CHECK_EQUAL(bench.rExercises.getCurrentNode()->name.toStdString(), "Shown");
	CHECK_EQUAL(toText(list.getScores()), "Assistant[Shown]");
	bench.refuse("edit_exercise_pack", {{"action", "add_shown"}});
	bench.use("show_score", {{"lilypond", "sn4 sn sn sn"}, {"title", "Again"}});
	bench.use("edit_exercise_pack", {{"action", "add_shown"}});
	CHECK(findId(list, "Again")!=-1);
	bench.use("edit_exercise_pack", {{"action", "undo"}});
	CHECK_EQUAL(findId(list, "Again"), -1);
	bench.use("edit_exercise_pack", {{"action", "mark_done"}, {"id", findId(list, "Rests")}});
	CHECK_EQUAL(bench.rExercises.getProgress(*list.find(findId(list, "Rests"))).bMarked, true);
	CHECK(!bench.refuse("show_score", {{"lilypond", "sn4 #(system \"dir\")"}}).isEmpty());
}

namespace
{
	void sendMouse(QWidget* pWidget, QEvent::Type type, const QPointF& position, Qt::KeyboardModifiers modifiers=Qt::NoModifier)
	{
		const Qt::MouseButton button = type==QEvent::MouseMove ? Qt::NoButton : Qt::LeftButton;
		QMouseEvent event(type, position, pWidget->mapToGlobal(position), button, type==QEvent::MouseButtonRelease ? Qt::NoButton : Qt::LeftButton, modifiers);
		QApplication::sendEvent(pWidget, &event);
	}

	void clickBar(ScoreView* pView, int bar, Qt::KeyboardModifiers modifiers=Qt::NoModifier)
	{
		const QPointF center = pView->getBarRect(bar).center();
		sendMouse(pView->viewport(), QEvent::MouseButtonPress, center, modifiers);
		sendMouse(pView->viewport(), QEvent::MouseButtonRelease, center, modifiers);
	}

	void raiseDock(WindowBench& bench, const char* pName)
	{
		QDockWidget* pDock = bench.pWindow->findChild<QDockWidget*>(pName);
		pDock->show();
		pDock->raise();
		bench.wait(40);
	}
}

TEST(tempoladder, "the tempo rises by itself after an attempt which is right")
{
	const int oldPause = Exercises::ladderPause;
	Exercises::ladderPause = 400;
	{
		ToolBench bench;
		Exercises& rExercises = bench.rExercises;
		ExercisePlayer& rPlayer = rExercises.getPlayer();
		ScoreView* pView = bench.pWindow->findChild<ScoreView*>();
		QToolButton* pLadder = bench.pWindow->findChild<QToolButton*>("buttonTempoLadder");
		QSpinBox* pTempo = bench.pWindow->findChild<QSpinBox*>("spinBoxTempo");
		QPushButton* pPlay = bench.pWindow->findChild<QPushButton*>("buttonPlayExercise");
		const Statistics& statistics = rExercises.getStatistics();
		const auto waitForPlay = [&]()
		{
			for (int i=0; i<300 && !rPlayer.isPlaying(); ++i)
			{
				bench.wait(10);
			}
			CHECK(rPlayer.isPlaying());
		};
		const auto getLastTempo = [&statistics]() {return statistics.getAttempts().empty() ? 0 : qRound(statistics.getAttempts().back().played.tempo);};
		CHECK(!pLadder->isChecked() && !rExercises.isTempoLadder());
		bench.pWindow->findChild<QCheckBox*>("checkBoxForce")->setChecked(false); // The score of the tests has ghost notes
		CHECK(!bench.use("show_exercise", {{"title", "Ladder"}, {"instructions", "Goal: 90 % at 300 bpm"}, {"lilypond", "sn4 bd sn bd"}, {"tempo", 300}}).contains("error"));
		CHECK_EQUAL(pTempo->value(), 300);
		bench.pWindow->findChild<QSpinBox*>("spinBoxRepeat")->setValue(1); // A short test
		const ExerciseList::Node* pNode = rExercises.getCurrentNode();
		CHECK(pNode!=nullptr);

		// Never played: it begins at 70 % of the tempo of the goal
		pLadder->click();
		CHECK(rExercises.isTempoLadder() && QSettings().value("ExerciseTempoLadder").toBool());
		CHECK_EQUAL(pTempo->value(), 210);
		CHECK(bench.use("get_state")["tempo_ladder"].toObject()["enabled"].toBool());

		// Right: 5 bpm faster by itself, without the report, until the goal
		pTempo->setValue(295);
		pPlay->click();
		CHECK(rPlayer.isPlaying() && rExercises.isLadderRunning() && !rExercises.isLadderWaiting());
		playExercise(bench);
		CHECK(rExercises.isLadderRunning() && rExercises.isLadderWaiting() && !pView->isReportVisible());
		CHECK(pView->getHint().endsWith(" % at 295 bpm: now faster, 300 bpm")); // 100 %, or a little less if the computer of the tests was busy during a note
		CHECK(pView->getHint().startsWith("100 %") || pView->getHint().startsWith("9"));
		CHECK_EQUAL(pPlay->text().toStdString(), "Stop");
		CHECK_EQUAL(bench.use("get_state")["tempo_ladder"].toObject()["next_tempo"].toInt(), 300);
		CHECK(bench.refuse("open_exercise", {{"id", pNode->id}}).contains("playing"));
		waitForPlay();
		CHECK(!rPlayer.isPractice());
		CHECK_EQUAL(rPlayer.getTake().tempo, 300.);
		CHECK_EQUAL(pTempo->value(), 300);
		playExercise(bench);
		CHECK(!rExercises.isLadderRunning() && !rExercises.isLadderWaiting() && pView->isReportVisible() && pView->getHint().isEmpty());
		CHECK(pView->getReportView()->getReport().grade==ExerciseReport::DONE);
		CHECK_EQUAL(int(statistics.getAttempts().size()), 2);
		CHECK_EQUAL(getLastTempo(), 300);
		CHECK_EQUAL(pPlay->text().toStdString(), "Play the Exercise");
		CHECK_EQUAL(rExercises.getLadderTempo(*pNode), 300); // The next time: after the last attempt

		// The other cases with two bars only, which are short: they also get faster, until the tempo of the goal
		clickBar(pView, 1);
		clickBar(pView, 2, Qt::ShiftModifier);
		CHECK(pView->getFirstBar()==1 && pView->getLastBar()==2);
		pTempo->setValue(290);
		pPlay->click();
		CHECK(rPlayer.isPlaying() && rPlayer.isPractice() && rExercises.isLadderRunning());

		// Not right: the same tempo once more, then slower
		std::vector<double> moments;
		for (const Score::Note& note : rPlayer.getScore().getNotes())
		{
			if (note.padType!=Pad::UNKNOWN && rPlayer.getTake().contains(note))
			{
				moments.push_back(note.moment);
			}
		}
		std::sort(moments.begin(), moments.end());
		CHECK(moments.size()>=4);
		const size_t missed = std::max<size_t>(1, moments.size()/5);
		const double wrongFrom = moments[moments.size()-missed];
		playExercise(bench, wrongFrom);
		const int percent = statistics.getAttempts().back().played.getPercent(); // The report is not shown
		CHECK(percent>=70 && percent<90);
		CHECK(statistics.getAttempts().back().isPractice());
		CHECK(rExercises.isLadderWaiting());
		CHECK_EQUAL(pView->getHint().toStdString(), QString("%1 % at 290 bpm: once more").arg(percent).toStdString());
		waitForPlay();
		CHECK(rPlayer.isPractice() && rPlayer.getTake().firstMeasure==1 && rPlayer.getTake().lastMeasure==2);
		CHECK_EQUAL(rPlayer.getTake().tempo, 290.);
		playExercise(bench, wrongFrom);
		CHECK_EQUAL(pView->getHint().toStdString(), QString("%1 % at 290 bpm: now slower, 285 bpm").arg(percent).toStdString());
		waitForPlay();
		CHECK_EQUAL(rPlayer.getTake().tempo, 285.);

		// Stopped by the user while playing: no other attempt
		pPlay->click();
		CHECK(!rPlayer.isPlaying() && !rExercises.isLadderRunning() && !rExercises.isLadderWaiting());
		bench.wait(Exercises::ladderPause+100);
		CHECK(!rPlayer.isPlaying());

		// Right at the tempo of the goal: the bars are finished
		pTempo->setValue(295);
		pPlay->click();
		playExercise(bench);
		CHECK(rExercises.isLadderWaiting() && !pView->isReportVisible());
		waitForPlay();
		CHECK_EQUAL(rPlayer.getTake().tempo, 300.);
		playExercise(bench);
		CHECK(!rExercises.isLadderRunning() && !rExercises.isLadderWaiting() && pView->isReportVisible());

		// Stopped between two attempts: the report of the last one
		pTempo->setValue(290);
		pPlay->click();
		playExercise(bench);
		CHECK(rExercises.isLadderWaiting() && !pView->isReportVisible());
		pPlay->click();
		CHECK(!rPlayer.isPlaying() && !rExercises.isLadderRunning() && !rExercises.isLadderWaiting() && pView->isReportVisible());
		bench.wait(Exercises::ladderPause+100);
		CHECK(!rPlayer.isPlaying());
		CHECK_EQUAL(getLastTempo(), 290);

		// Nothing is played during one attempt: it ends
		const size_t count = statistics.getAttempts().size();
		pPlay->click();
		playExercise(bench, 0);
		CHECK(!rExercises.isLadderRunning() && !rExercises.isLadderWaiting() && pView->isReportVisible());
		CHECK_EQUAL(statistics.getAttempts().size(), count);

		// "Until Stop" has no end: the tempo does not change
		rExercises.play(290, 0);
		CHECK(rPlayer.isPlaying() && !rExercises.isLadderRunning());
		rExercises.stop();

		// By an assistant
		QJsonObject played = bench.use("play_exercise", {{"tempo", 295}, {"times", 1}, {"tempo_ladder", true}});
		CHECK(played["playing"].toBool() && played["tempo_ladder"].toBool());
		playExercise(bench);
		CHECK(rExercises.isLadderWaiting());
		const QJsonObject stopped = bench.use("stop_exercise");
		CHECK(!rExercises.isLadderWaiting() && !rExercises.isLadderRunning() && !stopped["tempo_ladder"].toObject().contains("next_tempo"));
		played = bench.use("play_exercise", {{"tempo", 295}, {"times", 1}, {"tempo_ladder", false}});
		CHECK(played["playing"].toBool() && !played["tempo_ladder"].toBool() && !pLadder->isChecked());
		playExercise(bench);
		CHECK(!rExercises.isLadderWaiting() && pView->isReportVisible());

		// Unchecked between two attempts
		pLadder->click();
		pTempo->setValue(290);
		pPlay->click();
		playExercise(bench);
		CHECK(rExercises.isLadderWaiting());
		pLadder->click();
		CHECK(!rExercises.isLadderWaiting() && !rExercises.isLadderRunning() && pView->isReportVisible());

		// Right at the tempo of the goal, with too many extra hits: it is not done, and the same attempt would come again for ever. It ends, the report says why
		pView->setSelection(-1, -1);
		pLadder->click();
		pTempo->setValue(300);
		pPlay->click();
		CHECK(rPlayer.isPlaying() && !rPlayer.isPractice() && rExercises.isLadderRunning());
		playExercise(bench, 1000, 1000, Pad::TOM1);
		const ExerciseReport extras = pView->getReportView()->getReport();
		CHECK(extras.grade==ExerciseReport::ALMOST && extras.played.getPercent()>=90 && extras.played.extraCount>3);
		CHECK(!rExercises.isLadderRunning() && !rExercises.isLadderWaiting() && pView->isReportVisible());
		pLadder->click();
		CHECK(!rExercises.isTempoLadder());
		bench.pWindow->findChild<QCheckBox*>("checkBoxForce")->setChecked(true);
	}
	Exercises::ladderPause = oldPause;
	QSettings().remove("ExerciseTempoLadder");
}

TEST(exerciseflow, "the first bar is chosen with a click on the score")
{
	FakeAudioOutput::Installer installer;
	ToolBench bench;
	Exercises& rExercises = *bench.pWindow->findChild<Exercises*>();
	ExercisePlayer& rPlayer = rExercises.getPlayer();
	ScoreView* pView = bench.pWindow->findChild<ScoreView*>();
	QPushButton* pPlay = bench.pWindow->findChild<QPushButton*>("buttonPlayExercise");
	selectExercise(bench, 4);
	bench.wait(30);
	const int barCount = rPlayer.getScore().getMeasureCount();
	CHECK(barCount>=4);

	// Until the end
	clickBar(pView, 1);
	CHECK(pView->getFirstBar()==1 && pView->getLastBar()==-1);
	CHECK(pPlay->text().startsWith("Play from Bar 2"));
	CHECK_EQUAL(rExercises.getState()["marked_bars"].toObject()["from_bar"].toInt(), 2);
	pView->viewport()->grab(); // The mark is drawn
	rExercises.play(300, 1);
	CHECK(rPlayer.isPlaying() && rPlayer.isPractice());
	CHECK(rPlayer.getTake().firstMeasure==1 && rPlayer.getTake().lastMeasure==barCount-1);
	clickBar(pView, 2); // Not while playing
	CHECK_EQUAL(pView->getFirstBar(), 1);
	playExercise(bench);
	const int id = rExercises.getCurrent();
	CHECK(rExercises.getProgress(*rExercises.getList().find(id)).grade==ExerciseReport::NOT_PLAYED); // Only a part
	CHECK(pPlay->text().startsWith("Play from Bar 2")); // It stays
	CHECK(pView->getReportView()->findChild<QPushButton*>("buttonReportAgain")->text().startsWith("Play from Bar 2"));

	// A passage, with Shift or with the mouse
	clickBar(pView, 2, Qt::ShiftModifier);
	CHECK(pView->getFirstBar()==1 && pView->getLastBar()==2);
	CHECK(pPlay->text().startsWith("Play Bars 2-3"));
	clickBar(pView, 1); // The mark is removed
	CHECK(pView->getFirstBar()==-1 && pPlay->text().startsWith("Play the Exercise"));
	sendMouse(pView->viewport(), QEvent::MouseButtonPress, pView->getBarRect(2).center());
	QMouseEvent move(QEvent::MouseMove, pView->getBarRect(1).center(), pView->viewport()->mapToGlobal(pView->getBarRect(1).center()), Qt::NoButton, Qt::LeftButton, Qt::NoModifier);
	QApplication::sendEvent(pView->viewport(), &move);
	sendMouse(pView->viewport(), QEvent::MouseButtonRelease, pView->getBarRect(1).center());
	CHECK(pView->getFirstBar()==1 && pView->getLastBar()==2);
	rExercises.play(300, 2);
	CHECK(rPlayer.getTake().firstMeasure==1 && rPlayer.getTake().lastMeasure==2);
	rPlayer.stop();

	// A double click is one click
	pView->setSelection(-1, -1);
	const QPointF center = pView->getBarRect(1).center();
	for (const QEvent::Type type : {QEvent::MouseButtonPress, QEvent::MouseButtonRelease, QEvent::MouseButtonDblClick, QEvent::MouseButtonRelease})
	{
		sendMouse(pView->viewport(), type, center);
	}
	CHECK_EQUAL(pView->getFirstBar(), 1);

	// Another exercise, and an assistant
	selectExercise(bench, 5);
	CHECK(pView->getFirstBar()==-1 && pPlay->text().startsWith("Play the Exercise"));
	bench.use("show_view", {{"from_bar", 2}, {"to_bar", 3}});
	CHECK(pView->getFirstBar()==1 && pView->getLastBar()==2);
	const int lastBar = int(rPlayer.getScore().getDrawnMeasures().size());
	bench.use("show_view", {{"from_bar", lastBar}});
	CHECK(pView->viewport()->rect().contains(pView->getBarRect(lastBar-1).center().toPoint())); // It is visible
	const double top = pView->getBarRect(lastBar-1).top()/pView->viewport()->height();
	bench.pWindow->resize(bench.pWindow->width()+300, bench.pWindow->height());
	bench.wait(30);
	CHECK(pView->getBarRect(lastBar-1).top()<pView->viewport()->height() && top<1);
	bench.refuse("show_view", {{"from_bar", 9999}});
	bench.refuse("show_view", {{"from_bar", 3}, {"to_bar", 2}});
	bench.use("show_view", {{"from_bar", -1}});
	CHECK_EQUAL(pView->getFirstBar(), -1);
	clickBar(pView, 0); // From the first bar until the end: the whole exercise
	rExercises.play(300, 1);
	CHECK(!rPlayer.isPractice());
	rPlayer.stop();
}

TEST(exerciseflow, "the buttons are not twice in the window, and the bar of the full screen follows the mouse")
{
	FakeAudioOutput::Installer installer;
	WindowBench bench;
	Exercises& rExercises = *bench.pWindow->findChild<Exercises*>();
	ScoreView* pView = bench.pWindow->findChild<ScoreView*>();
	ExerciseReportView* pReport = pView->getReportView();
	QPushButton* pPlay = bench.pWindow->findChild<QPushButton*>("buttonPlayExercise");
	QPushButton* pNext = bench.pWindow->findChild<QPushButton*>("buttonNextExercise");
	QLabel* pResult = bench.pWindow->findChild<QLabel*>("labelResult");
	const auto isHidden = [pReport](const char* pName) {return pReport->findChild<QWidget*>(pName)->isHidden();};
	raiseDock(bench, "dockWidgetExercises");
	selectExercise(bench, 4);
	CHECK(pResult->text().startsWith("Goal: "));

	// With the pads, the report has the whole list
	QCheckBox* pCommands = bench.pWindow->findChild<QCheckBox*>("checkBoxDrumCommands");
	pNext->click();
	bench.wait(30);
	CHECK(pView->isReportVisible() && !isHidden("buttonReportNext") && !isHidden("buttonReportPrevious"));
	pCommands->click();
	CHECK(!pView->isReportVisible());
	rExercises.play(300, 1);
	playExercise(bench);
	CHECK(pView->isReportVisible() && isHidden("buttonReportNext") && isHidden("buttonReportPrevious"));
	CHECK(pResult->text().contains("% right") && !pResult->text().contains("Goal"));
	CHECK_EQUAL(pNext->font().bold(), pReport->getReport().next==ExerciseReport::NEXT_EXERCISE);

	// Play Again: only if it is not what the tab does
	const int againTempo = pReport->getReport().againTempo;
	QSpinBox* pTempo = bench.pWindow->findChild<QSpinBox*>("spinBoxTempo");
	CHECK(againTempo>0);
	pTempo->setValue(againTempo);
	CHECK(isHidden("buttonReportAgain"));
	pTempo->setValue(againTempo-10);
	CHECK(!isHidden("buttonReportAgain"));
	pCommands->click();
	CHECK(!isHidden("buttonReportAgain") && !isHidden("buttonReportNext"));
	pCommands->click();
	CHECK(isHidden("buttonReportNext"));

	// Another tab: the report has all its buttons
	bench.pWindow->findChild<QDockWidget*>("dockWidgetExercises")->hide();
	bench.wait(30);
	CHECK(!isHidden("buttonReportNext") && !isHidden("buttonReportAgain"));
	raiseDock(bench, "dockWidgetExercises");
	CHECK(isHidden("buttonReportNext"));

	// Full screen: only the score and its report, then the bar without the buttons of the report
	bench.pWindow->findChild<QAction*>("actionFullScreenScore")->trigger();
	bench.wait(30);
	QWidget* pWindow = bench.pWindow->findChild<QWidget*>("scoreWindow");
	QWidget* pBar = pWindow->findChild<QWidget*>("barFullScreen");
	const auto isBarButtonHidden = [pWindow](const char* pName) {return pWindow->findChild<QWidget*>(pName)->isHidden();};
	CHECK(pBar->isHidden() && pWindow->cursor().shape()==Qt::BlankCursor);
	CHECK(pView->isReportVisible() && !isHidden("buttonReportNext"));
	const QRect viewRect = pView->geometry();
	sendMouse(pView->viewport(), QEvent::MouseMove, QPointF(60, 50));
	sendMouse(pView->viewport(), QEvent::MouseMove, QPointF(80, 50));
	CHECK(!pBar->isHidden() && pWindow->cursor().shape()!=Qt::BlankCursor);
	CHECK(isBarButtonHidden("buttonPlayFullScreen") && isBarButtonHidden("buttonNextFullScreen") && !isBarButtonHidden("buttonPreviousFullScreen"));
	CHECK(pView->geometry()==viewRect); // Over the score
	CHECK(pBar->geometry().bottom()<=pReport->mapTo(pWindow, QPoint(0, 0)).y());
	bench.wait(2200);
	CHECK(pBar->isHidden());
	sendMouse(pView->viewport(), QEvent::MouseMove, QPointF(80, 50)); // Not a move
	CHECK(pBar->isHidden());

	// While playing, only Stop
	rExercises.play(200, 1);
	CHECK(!pView->isReportVisible());
	sendMouse(pView->viewport(), QEvent::MouseMove, QPointF(90, 50));
	QPushButton* pStop = pWindow->findChild<QPushButton*>("buttonPlayFullScreen");
	CHECK(!pBar->isHidden() && !pStop->isHidden() && pStop->text()=="Stop");
	pStop->click();
	bench.wait(20);
	CHECK(pView->isReportVisible());
	pReport->findChild<QToolButton*>("buttonCloseReport")->click(); // The bar has the buttons then
	CHECK(!pView->isReportVisible() && !pStop->isHidden() && !isBarButtonHidden("buttonNextFullScreen"));

	// No margin around the paper
	const QImage image = pView->viewport()->grab().toImage();
	for (const QPoint& point : {QPoint(0, 0), QPoint(image.width()-1, 0), QPoint(0, image.height()-1), QPoint(image.width()-1, image.height()-1)})
	{
		CHECK(image.pixelColor(point)==QColor(Qt::white));
	}
	pWindow->close();
	bench.wait(30);
	CHECK(pWindow->isHidden() && pView->isVisible());
}

TEST(exerciseflow, "a score is in the list before the end of its drawing")
{
	const QVariant oldCache = QSettings().value("ExerciseList/Cache");
	const QTemporaryDir dir;
	QSettings().setValue("ExerciseList/Cache", dir.filePath("cache"));
	const auto write = [&dir](const char* pName, const char* pSource)
	{
		QFile file(dir.filePath(pName));
		CHECK(file.open(QIODevice::WriteOnly));
		file.write(pSource);
		return file.fileName();
	};
	{
		WindowBench bench;
		Exercises& rExercises = *bench.pWindow->findChild<Exercises*>();
		ExercisePlayer& rPlayer = rExercises.getPlayer();
		const ExerciseList& list = rExercises.getList();
		ScoreView* pView = bench.pWindow->findChild<ScoreView*>();
		QWidget* pProgress = bench.pWindow->findChild<QWidget*>("frameDrawingScore");
		QLabel* pText = bench.pWindow->findChild<QLabel*>("labelDrawingScore");
		QPushButton* pButton = bench.pWindow->findChild<QPushButton*>("buttonScoreMessage");
		ExerciseTree* pTree = bench.pWindow->findChild<ExerciseTree*>("treeExercises");
		const auto waitFor = [&](const std::function<bool()>& isReady) {for (int i=0; i<300 && !isReady(); ++i) {bench.wait(20);} return isReady();};

		// At once in the list, and the tree can be used
		rExercises.open({write("Long song.ly", "sn4 sn sn sn")});
		const int song = findId(list, "Long song");
		CHECK(song!=ExerciseList::ROOT && rExercises.getCurrent()==song);
		CHECK_EQUAL(rExercises.getState()["exercise_state"].toString().toStdString(), "being drawn");
		CHECK(!pProgress->isHidden() && pText->text()=="Drawing \"Long song\"..." && pTree->isEnabled());

		// Another exercise meanwhile: the song is drawn in the background
		CHECK(rExercises.select(findId(list, "Rolls")).isEmpty());
		CHECK(waitFor([&]() {return ScoreCache::contains(list.find(song)->getTexts());}));
		CHECK(rExercises.getCurrent()!=song);
		CHECK(waitFor([&]() {return pProgress->isHidden();})); // The other one can also be drawn
		CHECK(rPlayer.getState()==ExercisePlayer::READY && rPlayer.getScore().title=="Rolls");
		CHECK(rExercises.select(song).isEmpty() && rPlayer.getState()==ExercisePlayer::READY);

		// The user comes back before the end
		rExercises.open({write("Second.ly", "sn4 sn sn bd")});
		const int second = findId(list, "Second");
		CHECK(rExercises.select(song).isEmpty());
		bench.wait(1);
		CHECK(rExercises.select(second).isEmpty());
		CHECK(!pProgress->isHidden());
		CHECK(waitFor([&]() {return rPlayer.getState()==ExercisePlayer::READY && rPlayer.getScore().title=="Second";}));
		CHECK(pProgress->isHidden());

		// Cancelled, then drawn
		rExercises.open({write("Third.ly", "sn4 bd sn bd")});
		bench.pWindow->findChild<QPushButton*>("buttonCancelScore")->click();
		CHECK(pProgress->isHidden() && !pButton->isHidden() && pButton->text()=="Draw This Score");
		CHECK_EQUAL(rExercises.getState()["exercise_state"].toString().toStdString(), "not drawn");
		bench.wait(100);
		CHECK(rPlayer.getState()==ExercisePlayer::EMPTY);
		pButton->click();
		CHECK(waitFor([&]() {return rPlayer.getState()==ExercisePlayer::READY;}));

		// An error is in the place of the score, and the corrected file is read again
		const QString wrongPath = write("Wrong.ly", "sn4 error");
		rExercises.open({wrongPath});
		CHECK(waitFor([&]() {return !pButton->isHidden();}));
		CHECK_EQUAL(pButton->text().toStdString(), "Try Again");
		CHECK(rExercises.getState()["message_to_user"].toString().contains("this is not music"));
		write("Wrong.ly", "sn4 sn bd bd");
		pButton->click();
		CHECK(waitFor([&]() {return rPlayer.getState()==ExercisePlayer::READY;}));
		CHECK(rPlayer.getScore().source.contains("sn4 sn bd bd"));

		// Several files: all of them in the list, the last one is displayed
		rExercises.open({write("A1.ly", "bd4 bd bd bd"), write("A2.ly", "bd4 bd bd sn"), write("A3.ly", "bd4 bd sn sn")});
		const int first = findId(list, "A1");
		CHECK(first!=ExerciseList::ROOT && findId(list, "A2")!=ExerciseList::ROOT && rExercises.getCurrent()==findId(list, "A3"));
		CHECK(rExercises.remove({findId(list, "A2")}).isEmpty());
		CHECK(waitFor([&]() {return ScoreCache::contains(list.find(first)->getTexts()) && rPlayer.getState()==ExercisePlayer::READY;}));
		CHECK_EQUAL(rPlayer.getScore().title.toStdString(), "A3");
		CHECK(pView->isVisible());

		// Nothing is left when the window is closed during a drawing
		rExercises.open({write("Last.ly", "bd4 sn bd sn")});
	}
	QSettings().setValue("ExerciseList/Cache", oldCache);
	ScoreCache::setDirectory(oldCache.toString());
}

TEST(exerciseflow, "the metronome shows the tempo of the exercise")
{
	FakeAudioOutput::Installer installer;
	WindowBench bench;
	Exercises& rExercises = *bench.pWindow->findChild<Exercises*>();
	Metronome* pMetronome = bench.pWindow->findChild<Metronome*>();
	MetronomeWidget* pWidget = bench.pWindow->findChild<MetronomeWidget*>();
	QDoubleSpinBox* pTempo = pWidget->findChild<QDoubleSpinBox*>("spinBoxBpm");
	QSpinBox* pBeatCount = pWidget->findChild<QSpinBox*>("spinBoxBeatCount");
	CHECK(pTempo && pBeatCount);
	Rhythm rhythm = pMetronome->getUserRhythm();
	rhythm.bpm = 123;
	rhythm.beatCount = 3;
	pWidget->setRhythm(rhythm);
	selectExercise(bench, 4);
	const int beatCount = rExercises.getPlayer().getScore().getMeasures().front().beatCount;
	rExercises.play(65, 1);
	bench.wait(20);
	CHECK(pTempo->value()==65 && !pTempo->isEnabled() && pBeatCount->value()==beatCount && !pBeatCount->isEnabled());

	// The clicks can be changed: they are heard, and they are kept
	ClickPatternWidget* pPattern = pWidget->findChild<ClickPatternWidget*>("clickPattern");
	CHECK(pPattern->isEnabled());
	QLineEdit* pText = pWidget->findChild<QLineEdit*>("lineEditPattern");
	pText->setText("ACBC");
	emit pText->editingFinished();
	CHECK_EQUAL(pWidget->getPattern(beatCount, 4).toStdString(), "ACBC");
	CHECK_EQUAL(pMetronome->getRhythm().getPattern().toString(), std::string("ACBC"));
	CHECK(pMetronome->getUserRhythm().bpm==123 && pMetronome->getUserRhythm().beatCount==3);

	rExercises.getPlayer().stop();
	CHECK(pTempo->value()==123 && pTempo->isEnabled() && pBeatCount->value()==3 && pBeatCount->isEnabled());
	CHECK_EQUAL(pPattern->getPattern().toString(), std::string("ABB"));
	CHECK_EQUAL(pWidget->getPattern(beatCount, 4).toStdString(), "ACBC");
}

TEST(exerciseflow, "a session of another drum kit, and the views of the graph")
{
	ToolBench bench;
	const QTemporaryDir dir;
	const auto open = [&](int note)
	{
		QFile file(dir.filePath(QString("Session %1.csv").arg(note)));
		CHECK(file.open(QIODevice::WriteOnly));
		file.write("time_ms,status,data1,data2\n");
		for (int i=0; i<10; ++i) {file.write(QString("%1,153,%2,100\n").arg(10+i*200).arg(i<6 ? note : int(inputNote(Pad::RIDE))).toUtf8());}
		file.close();
		bench.use("open_session", {{"file", file.fileName()}});
		bench.wait(30);
	};
	QWidget* pMessage = bench.pWindow->findChild<QWidget*>("widgetOtherKit");
	CHECK(pMessage->isHidden());
	open(119);
	CHECK(!pMessage->isHidden() && bench.pWindow->findChild<QLabel*>("labelOtherKit")->text().startsWith("6 of the 10 hits"));
	open(inputNote(Pad::SNARE));
	CHECK(pMessage->isHidden());

	CHECK_EQUAL(bench.use("show_view", {{"center", "lanes"}})["center"].toString().toStdString(), "lanes");
	CHECK_EQUAL(bench.use("show_view", {{"center", "classic"}})["center"].toString().toStdString(), "classic");
	CHECK(bench.pWindow->findChild<QPushButton*>("buttonClassic")->isChecked());
	bench.use("show_view", {{"center", "lanes"}});
	bench.refuse("show_view", {{"center", "other"}});

	// Nothing to undo: no window (it would stop the test)
	emit bench.pWindow->findChild<ExercisesWidget*>()->signalUndo();
	emit bench.pWindow->findChild<ExercisesWidget*>()->signalRedo();
}

TEST(exerciseflow, "the bars with the sign % have their own colors")
{
	FakeAudioOutput::Installer installer;
	WindowBench bench;
	Exercises& rExercises = *bench.pWindow->findChild<Exercises*>();
	ExercisePlayer& rPlayer = rExercises.getPlayer();
	ScoreView* pView = bench.pWindow->findChild<ScoreView*>();
	selectExercise(bench, 4);

	// Four notes, then two signs % of one bar
	QString svg = "<svg xmlns=\"http://www.w3.org/2000/svg\" viewBox=\"0 0 100 40\"><g id=\"staff\"><rect x=\"5\" y=\"16\" width=\"90\" height=\"8\" fill=\"none\" stroke=\"black\" stroke-width=\"0.1\"/></g>";
	QString text = "music\n";
	QString drawn;
	for (int i=0; i<4; ++i)
	{
		svg += QString("<g id=\"%1\"><rect x=\"%2\" y=\"%3\" width=\"2\" height=\"2\"/></g>").arg(Score::getNoteId(i+1)).arg(12+i*7).arg(i%2 ? 17 : 21);
		for (int bar=0; bar<3; ++bar) {text += QString("written %1 %2 %3 0 %4\n").arg(bar+i*0.25).arg(i+1).arg(bar).arg(i%2 ? "snare" : "bassdrum");}
		drawn += QString("note %1 %2\n").arg(i+1).arg(i*0.25);
	}
	for (int bar=1; bar<4; ++bar) {svg += QString("<g id=\"bar%1\"><rect x=\"%2\" y=\"16\" width=\"0.2\" height=\"8\"/></g>").arg(bar).arg(bar==1 ? 40 : bar==2 ? 67 : 94.8);}
	Score score;
	CHECK_EQUAL(score.load((svg+"</svg>").toUtf8(), (text+"length 3.0\nscore\nsignature 0.0 4 4\ntempo 0.0 120\n"+drawn).toUtf8()).toStdString(), "");
	CHECK_EQUAL(int(score.getNotes().size()), 12);
	rPlayer.setScore(score);
	bench.wait(30);
	const std::vector<Score::Note>& notes = rPlayer.getScore().getNotes();
	for (int i=0; i<int(notes.size()); ++i)
	{
		const QRectF rect = pView->getNoteRect(i);
		CHECK(!rect.isEmpty() && pView->getBarRect(int(notes[i].moment)).contains(rect.center()));
		CHECK(std::abs(rect.center().y()-pView->getNoteRect(i%4).center().y())<1); // Same line of the staff
	}

	// From the second bar: the notes of the first one are not played, they keep their color
	const auto getColor = [&](int note)
	{
		const QImage image = pView->viewport()->grab().toImage();
		return image.pixelColor((pView->getNoteRect(note).center()*image.devicePixelRatio()).toPoint());
	};
	clickBar(pView, 1);
	CHECK_EQUAL(pView->getFirstBar(), 1);
	rExercises.play(300, 1);
	playExercise(bench, 2, 3); // Nothing in the third bar
	pView->setReportVisible(false);
	bench.wait(20);
	for (int i=0; i<4; ++i) {CHECK(getColor(i)==QColor(Qt::black));}
	for (int i=4; i<8; ++i) {CHECK(getColor(i).green()>getColor(i).red()+50);} // Right
	for (int i=8; i<12; ++i) {CHECK(getColor(i).red()>getColor(i).green()+50);} // No hit

	// The tooltip is the one of this bar
	QHelpEvent help(QEvent::ToolTip, pView->getNoteRect(10).center().toPoint(), pView->viewport()->mapToGlobal(pView->getNoteRect(10).center().toPoint()));
	QApplication::sendEvent(pView->viewport(), &help);
	CHECK(QToolTip::text().contains("no hit"));
	QToolTip::hideText();
}

namespace
{
	/// The bars 1 and 2 are repeated, then the bar 3 with other notes
	Score createRepeatedScore()
	{
		const Score original = FakeLilypond::read(FakeLilypond::getFiles()[0]);
		Score score;
		CHECK_EQUAL(score.load(original.getSvg(), original.toJson()["notes"].toString().toUtf8()+"repeat 0.0 start 2\nrepeat 2.0 end 1\n").toStdString(), "");
		score.title = "Repeats";
		CHECK_EQUAL(score.getMeasureCount(), original.getMeasureCount()+2);
		return score;
	}
}

TEST(scoreview, "the cursor stops at the repeat bar, with the number of times")
{
	WindowBench bench;
	ExercisePlayer& rPlayer = bench.pWindow->findChild<Exercises*>()->getPlayer();
	ScoreView* pView = bench.pWindow->findChild<ScoreView*>();
	const Score score = createRepeatedScore();
	rPlayer.setScore(score);
	const auto getX = [pView](double moment) {return pView->getPlayedCursor(moment).x1();};

	CHECK_EQUAL(score.getPassageEnd(0.5), 2.);
	CHECK_EQUAL(score.getPassageEnd(2.5), score.getDrawnMeasures().back().begin+score.getDrawnMeasures().back().length);
	const double bar = pView->getCursor(2-1e-3, 2).x1(); // Nearly on the bar line
	const double nextNote = pView->getCursor(2).x1();
	CHECK(bar+0.5<nextNote);
	CHECK(getX(1.999)<=bar+0.1 && getX(1.999)>getX(1.9)); // First time, then the bar 1
	CHECK(getX(2)<getX(1.999));
	CHECK(getX(3.999)>bar+0.1 && getX(3.999)<=nextNote); // The second time, the next bar is played
	for (double moment=0; moment<2; moment+=0.01)
	{
		CHECK(getX(moment)<=bar+0.1);
	}

	const auto getCounters = [pView](int pass, double moment) {return pView->getCounters(ExercisePlayer::Position{0, pass, moment});};
	rPlayer.start(100, 1);
	CHECK(getCounters(0, 0.5)==std::make_pair(QString(), QString("1/2")));
	CHECK(getCounters(0, 3.5)==std::make_pair(QString(), QString("2/2")));
	CHECK(getCounters(0, 4.5)==std::make_pair(QString(), QString()));
	rPlayer.stop();
	rPlayer.start(100, 3);
	CHECK(getCounters(1, 0.5)==std::make_pair(QString("2/3"), QString("1/2")));
	CHECK(getCounters(2, 4.5)==std::make_pair(QString("3/3"), QString()));
	rPlayer.stop();
	rPlayer.start(100, 0);
	CHECK(getCounters(4, 4.5)==std::make_pair(QString("5"), QString()));
	rPlayer.stop();

	// Only the bar 1 in a loop: the cursor does not go to the bar 2, and the repeat of the score is not played
	rPlayer.start(100, 4, 0, 0);
	const double firstBar = pView->getCursor(1-1e-3, 1).x1();
	CHECK(firstBar+0.5<pView->getCursor(1).x1());
	CHECK(getX(0.999)<=firstBar+0.1);
	CHECK(getCounters(1, 0.5)==std::make_pair(QString("2/4"), QString()));
	CHECK(!pView->grab().isNull());
	rPlayer.stop();
}

TEST(scoreview, "both hits of a double stroke are on the same note")
{
	WindowBench bench;
	ExercisePlayer& rPlayer = bench.pWindow->findChild<Exercises*>()->getPlayer();
	const Score original = FakeLilypond::read(FakeLilypond::getFiles()[4]);
	QStringList lines = original.toJson()["notes"].toString().split('\n');
	const int line = int(lines.indexOf(QRegularExpression("^written 0\\.0 1 .*")));
	CHECK(line>=0);
	lines.insert(line+1, "written 0.0625 1 0.0 0 snare second-hit ");
	Score score;
	CHECK_EQUAL(score.load(original.getSvg(), lines.join('\n').toUtf8()).toStdString(), "");
	const std::vector<Score::Note>& notes = score.getNotes();
	CHECK_EQUAL(notes.size(), original.getNotes().size()+1);
	CHECK(notes[1].bSecond);

	// The first hit is right, the second one is missing: the note is not green
	ExerciseTake take;
	take.score = score;
	take.tempo = 100;
	take.begin = 1000;
	take.end = 60000;
	std::vector<ScoreMatcher::Hit> hits;
	for (const Score::Note& note : notes)
	{
		take.expected.push_back(ScoreMatcher::Expected{1000+note.moment*2400, note.padType, note.hiHat, note.bGrace, note.force, 0});
	}
	hits.push_back(ScoreMatcher::Hit());
	hits.back().time = 1000;
	hits.back().padType = Pad::SNARE;
	rPlayer.setTake(take, hits);
	ScoreView* pView = bench.pWindow->findChild<ScoreView*>();
	raiseDock(bench, "dockWidgetExercises");
	pView->resize(1000, 700);
	CHECK(!pView->getNoteRect(0).isEmpty());
	CHECK(pView->getNoteRect(1)==pView->getNoteRect(0));
	CHECK(rPlayer.getReport().notes[0].status==ScoreMatcher::RIGHT);
	CHECK(rPlayer.getReport().notes[1].status==ScoreMatcher::MISSING);
	pView->verticalScrollBar()->setValue(0);
	const QImage image = pView->viewport()->grab().toImage();
	const QColor color = image.pixelColor((pView->getNoteRect(0).center()*image.devicePixelRatio()).toPoint());
	CHECK(color.red()>color.green() && color.green()>color.blue()); // Orange
}

TEST(scoreview, "a wrong force is purple, and a hit on a rest has a red cross")
{
	WindowBench bench;
	Exercises& rExercises = *bench.pWindow->findChild<Exercises*>();
	ExercisePlayer& rPlayer = rExercises.getPlayer();
	const Score original = FakeLilypond::read(FakeLilypond::getFiles()[4]);
	QStringList lines = original.toJson()["notes"].toString().split('\n');
	const int line = int(lines.indexOf(QRegularExpression("^written 0\\.0 1 .*")));
	lines[line] = "written 0.0 1 0.0 0 snare ghost ";
	ExerciseTake take;
	CHECK_EQUAL(take.score.load(original.getSvg(), lines.join('\n').toUtf8()).toStdString(), "");
	take.tempo = 40;
	take.begin = 1000;
	const double WHOLE = 6000;
	const std::vector<Score::Note>& notes = take.score.getNotes();
	std::vector<ScoreMatcher::Hit> hits;
	const auto addHit = [&hits](double time, int padType)
	{
		hits.push_back(ScoreMatcher::Hit());
		hits.back().time = int(time);
		hits.back().padType = padType;
		hits.back().velocity = 100;
	};
	for (const Score::Note& note : notes)
	{
		take.expected.push_back(ScoreMatcher::Expected{1000+(note.moment+take.score.getOffset())*WHOLE, note.padType, note.hiHat, note.bGrace, note.force, 0});
		if (note.padType>=0) {addHit(take.expected.back().time, note.padType);}
	}
	take.end = int(1000+take.score.getDuration(40)*1000);
	const double REST = 1./32; // 187 ms after the first note
	addHit(1000+REST*WHOLE, Pad::SNARE);
	addHit(1000+REST*WHOLE+100, Pad::TOM1);
	rPlayer.setTake(take, hits);
	ScoreView* pView = bench.pWindow->findChild<ScoreView*>();
	raiseDock(bench, "dockWidgetExercises");
	pView->resize(1000, 700);
	pView->setReportVisible(false);
	pView->verticalScrollBar()->setValue(0);
	CHECK(rPlayer.getReport().notes[0].status==ScoreMatcher::TOO_LOUD);
	const std::vector<ExercisePlayer::RestHit> restHits = rPlayer.getLastRestHits();
	CHECK_EQUAL(int(restHits.size()), 2);
	CHECK(std::abs(restHits[0].moment-REST)<0.001);

	const auto getColor = [pView](const QPointF& point)
	{
		const QImage image = pView->viewport()->grab().toImage();
		return image.pixelColor((point*image.devicePixelRatio()).toPoint());
	};
	getColor(QPointF(0, 0)); // The first drawing computes the layout
	const QPointF first = pView->getNoteRect(0).center();
	const QColor purple = getColor(first);
	CHECK(purple.blue()>purple.red() && purple.red()>purple.green());
	const QRectF cross = pView->getRestHitRect(restHits[0]);
	CHECK(cross.center().x()>first.x() && std::abs(cross.center().y()-first.y())<1); // At the height of its pad
	CHECK(pView->getRestHitRect(restHits[1]).center().y()<cross.center().y()); // The tom 1 is above the snare
	const QColor red = getColor(cross.center());
	CHECK(red.red()>200 && red.green()<60 && red.blue()<60);
	const auto getToolTip = [pView](const QPointF& point)
	{
		QHelpEvent help(QEvent::ToolTip, point.toPoint(), pView->viewport()->mapToGlobal(point.toPoint()));
		QApplication::sendEvent(pView->viewport(), &help);
		const QString text = QToolTip::text();
		QToolTip::hideText();
		return text;
	};
	CHECK(getToolTip(first).contains("too loud"));
	CHECK(getToolTip(cross.center()).contains("rest"));

	// The user does not want this check
	QCheckBox* pCheckBox = bench.pWindow->findChild<QCheckBox*>("checkBoxForce");
	CHECK(pCheckBox->isChecked());
	pCheckBox->click();
	CHECK(rPlayer.getReport().notes[0].status==ScoreMatcher::RIGHT);
	CHECK_EQUAL(int(rPlayer.getLastRestHits().size()), 2);
	pCheckBox->click();
	CHECK(rPlayer.getReport().notes[0].status==ScoreMatcher::TOO_LOUD);
}

TEST(scoreview, "the number of the exercise is the one of its folder")
{
	WindowBench bench;
	const Exercises& exercises = *bench.pWindow->findChild<Exercises*>();
	const ScoreView* pView = bench.pWindow->findChild<ScoreView*>();
	selectExercise(bench, 1);
	const ExerciseList::Node* pNode = exercises.getCurrentNode();
	int count = 0;
	int number = 0;
	for (const ExerciseList::Node::Ptr& pChild : pNode->pParent->children)
	{
		count += pChild->bFolder ? 0 : 1;
		number = pChild.get()==pNode ? count : number;
	}
	CHECK(count>1);
	CHECK_EQUAL(pView->getNumber().toStdString(), QString("%1 / %2").arg(number).arg(count).toStdString());
}

TEST(scoreview, "each pad of the report has its line on the full screen")
{
	WindowBench bench;
	ScoreView* pView = bench.pWindow->findChild<ScoreView*>();
	ExerciseReportView* pReport = pView->getReportView();
	bench.pWindow->findChild<Exercises*>()->getPlayer().setScore(createRepeatedScore());
	bench.pWindow->findChild<QCheckBox*>("checkBoxDrumCommands")->setChecked(false); // The test chooses the state of the pads
	ExerciseReport report;
	report.bHits = true;
	report.title = "Study";
	report.verdict = "Good! Now a little faster, up to 90 bpm";
	report.advice << "Snare: 22 ms late. Think of it a little earlier.";
	report.errors << "Missing: 12" << "Another pad: 3";
	for (int i=0; i<19; ++i)
	{
		report.bars.push_back(ExerciseReport::Bar());
		report.bars.back().number = i+1;
		report.bars.back().count = 16;
		report.bars.back().right = 15;
	}
	for (const int pad : {Pad::SNARE, Pad::BASS_DRUM, Pad::HIHAT, Pad::RIDE, Pad::RIGHT_CRASH, Pad::TOM3})
	{
		ScoreMatcher::Stats stats;
		stats.count = 32;
		stats.right = 30;
		report.pads.push_back(std::make_pair(pad, stats));
	}
	report.goal.tempo = 100;
	report.played.count = 100;
	report.played.right = 93;
	report.played.tempo = 80;
	report.played.passCount = 1;
	report.grade = ExerciseReport::ALMOST;
	report.next = ExerciseReport::NEXT_AGAIN;
	report.againTempo = 85;
	report.fasterTempo = 90;
	report.workTempo = 60;
	report.firstWorkBar = report.lastWorkBar = 17;
	ReportActions::Commands commands[4];
	for (int i=1; i<4; ++i)
	{
		commands[i].state = ReportActions::Commands::State(i);
		commands[i].seconds = i==ReportActions::Commands::WAITING ? 2 : 0;
		commands[i].up = {"Tom 1", QColor(Pad::getDefaultColor(Pad::TOM1))};
		commands[i].down = {"Tom 2", QColor(Pad::getDefaultColor(Pad::TOM2))};
		commands[i].choose = {"Tom 3", QColor(Pad::getDefaultColor(Pad::TOM3))};
		commands[i].cancel = {"Snare", QColor(Pad::getDefaultColor(Pad::SNARE))};
	}
	pView->setFullScreen(true);
	QWidget window; // As large as a real screen
	QWidget* pParent = pView->parentWidget();
	pView->setParent(&window);
	window.show();
	pView->show();
	for (const int height : {1400, 1050, 800, 700})
	{
		window.resize(1600, height);
		pView->resize(1600, height);
		for (int i=0; i<4; ++i) // The next ones replace the labels
		{
			pView->setReportVisible(i>=2); // The same report can be updated while it is visible
			bench.wait(30);
			pReport->showReport(report, std::vector<Statistics::Attempt>(i%2==0 ? 3 : 0), {"Rolls", "8 / 12", "one tempo left: 85 bpm"}, {"Flams", "10 / 12", QString()});
			pReport->setCommands(commands[i]);
			pView->setReportVisible(true);
			bench.wait(30);
			std::vector<QRect> rects;
			int lineHeight = 0;
			for (const QLabel* pLabel : pReport->findChildren<QLabel*>())
			{
				if (pLabel->isVisible() && (pLabel->text()=="30 / 32" || pLabel->text()=="Right"))
				{
					rects.push_back(pLabel->geometry());
					lineHeight = pLabel->fontMetrics().height();
				}
			}
			CHECK(rects.empty() || rects.size()==7);
			CHECK(height<1400 || !rects.empty());
			std::sort(rects.begin(), rects.end(), [](const QRect& a, const QRect& b) {return a.top()<b.top();});
			for (size_t row=0; row<rects.size(); ++row)
			{
				CHECK(rects[row].height()>=lineHeight);
				CHECK(row==0 || rects[row].top()>=rects[row-1].top()+lineHeight);
			}
			if (std::getenv("REPORT_IMAGE"))
			{
				window.grab().save(QString("%1-%2-%3.png").arg(std::getenv("REPORT_IMAGE")).arg(height).arg(i));
			}
		}
	}

	// Narrow: the actions are under the result, and nothing is cut
	for (const int width : {500, 700, 900})
	{
		window.resize(width, 1000);
		pView->resize(width, 1000);
		pReport->setCommands(commands[ReportActions::Commands::READY]);
		pView->setReportVisible(true);
		bench.wait(30);
		CHECK(pReport->geometry().bottom()<pView->height() && pReport->getActions()->isVisible());
		CHECK(pReport->rect().contains(QRect(pReport->getActions()->mapTo(pReport, QPoint(0, 0)), pReport->getActions()->size())));
		CHECK(pReport->getActions()->height()>=pReport->getActions()->layout()->totalHeightForWidth(pReport->getActions()->width()));
		if (std::getenv("REPORT_IMAGE"))
		{
			window.grab().save(QString("%1-w%2.png").arg(std::getenv("REPORT_IMAGE")).arg(width));
		}
	}
	pView->hide();
	pView->setParent(pParent);
	pView->setFullScreen(false);
}

TEST(exercisestats, "the statistics of an exercise are in the list, in a window and given to an assistant")
{
	ToolBench bench;
	Exercises& rExercises = bench.rExercises;
	ExercisePlayer& rPlayer = rExercises.getPlayer();
	ExerciseTree* pTree = bench.pWindow->findChild<ExerciseTree*>("treeExercises");
	QComboBox* pState = bench.pWindow->findChild<QComboBox*>("comboBoxState");
	selectExercise(bench, 4);
	const int id = rExercises.getCurrent();
	const QString name = rExercises.getCurrentNode()->name;
	const auto getTip = [&]() {return pTree->findItem(id)->toolTip(0);};
	const auto getFolderTip = [&]() {return pTree->findItem(id)->parent()->toolTip(0);};
	CHECK(!getTip().contains("Attempts:") && !getFolderTip().contains("Attempts:") && getFolderTip().contains("Exercises done: 0 of "));

	// Never played
	const QJsonObject none = bench.use("get_exercise_statistics");
	CHECK(none["exercise_id"].toInt()==id && none["exercise"].toString()==name);
	CHECK(none["attempts"].toInt()==0 && none["state"].toString()=="not played" && !none["stuck"].toBool());
	CHECK(!none.contains("last_whole_attempts") && !none.contains("best") && none["history"].toArray().isEmpty());
	CHECK(bench.refuse("get_exercise_statistics", QJsonObject{{"exercise_id", 123456}}).contains("list_exercises"));

	// The window is not modal: the exercises are still chosen and played
	CHECK(rExercises.getStatisticsWindow()==nullptr && !bench.use("show_view")["exercise_statistics"].toBool());
	emit bench.pWindow->findChild<ExercisesWidget*>()->signalStatistics();
	QWidget* pStatsWindow = rExercises.getStatisticsWindow();
	CHECK(pStatsWindow && pStatsWindow->isVisible() && !pStatsWindow->isModal() && rExercises.isStatisticsVisible());
	const auto getLabel = [&](const char* pName) {return pStatsWindow->findChild<QLabel*>(pName);};
	ChartView* pChartTempo = pStatsWindow->findChild<ChartView*>("chartStatsTempo");
	ChartView* pChartPercent = pStatsWindow->findChild<ChartView*>("chartStatsPercent");
	PadBarsView* pPadBars = pStatsWindow->findChild<PadBarsView*>("barsStatsPads");
	SongBarStrip* pStrip = pStatsWindow->findChild<SongBarStrip*>("stripStatsBars");
	QPushButton* pPractice = pStatsWindow->findChild<QPushButton*>("buttonStatsPractice");
	CHECK_EQUAL(getLabel("labelStatsName")->text().toStdString(), name.toStdString());
	CHECK(getLabel("labelStatsMessage")->text().startsWith("This exercise was not played yet. Goal: "));
	CHECK(!getLabel("labelStatsTime")->isVisible() && !pChartTempo->isVisible() && !pPadBars->isVisible() && !pStrip->isVisible() && !getLabel("labelStatsAdvice")->isVisible());

	// Four attempts without the second and the third bars: the first one is the best, the next ones are not better
	const Score& score = rPlayer.getScore();
	const double bar = score.getMeasures().front().length;
	const int number = ExerciseReport::getBarNumber(score, 1);
	for (int i=0; i<4; ++i)
	{
		CHECK(bench.use("play_exercise", QJsonObject{{"tempo", 300}, {"times", 1}})["playing"].toBool());
		CHECK(!pPractice->isEnabled());
		playExercise(bench, bar, 3*bar);
	}
	const QJsonObject stats = bench.use("get_exercise_statistics", QJsonObject{{"exercise_id", id}});
	CHECK(stats["attempts"].toInt()==4 && stats["whole_attempts"].toInt()==4 && stats["days_played"].toInt()==1 && stats["days_since_last"].toInt()==0);
	CHECK(stats["state"].toString()!="done" && stats["stuck"].toBool() && stats["attempts_without_progress"].toInt()==3 && !stats["to_play_again"].toBool());
	CHECK(stats["history"].toArray().size()==4 && stats["history"][0]["tempo"].toDouble()==300 && stats["best"]["percent"].toInt()==stats["history"][0]["percent"].toInt());
	CHECK(stats["advice"].toString().startsWith("Stuck at 300 bpm"));
	const QJsonObject details = stats["last_whole_attempts"].toObject();
	CHECK_EQUAL(details["attempts_read"].toInt(), 4);
	CHECK(details["work_on"]["first_bar"].toInt()==number && details["work_on"]["last_bar"].toInt()==number+1);
	bool bFound = false;
	for (const QJsonValue& value : details["bars"].toArray())
	{
		CHECK_EQUAL(value["attempts_with_errors"].toInt(), value["bar"].toInt()==number || value["bar"].toInt()==number+1 ? 4 : 0);
		bFound = bFound || value["bar"].toInt()==number;
	}
	CHECK(bFound && !details["pads"].toArray().isEmpty());

	// In the list: tooltip of the exercise, totals of its folder, and the filter
	CHECK(getTip().contains("Attempts: 4, in less than 1 min") && getTip().contains("Days played: 1, the last time on ") && getTip().contains("Best: ") && getTip().contains("Stuck: the last 3 attempts"));
	CHECK(getFolderTip().contains("Attempts: 4, in ") && getFolderTip().contains("Days played: 1") && !getFolderTip().contains("Stuck"));
	const QByteArray tree = QJsonDocument(bench.use("list_exercises")["tree"].toArray()).toJson(QJsonDocument::Compact);
	CHECK(tree.contains("\"stuck\":true") && tree.contains("\"minutes\":") && !tree.contains("to_play_again"));
	CHECK(pState->findData(int(ExerciseTree::STUCK))>=0 && pState->findData(int(ExerciseTree::PLAY_AGAIN))>=0);
	pState->setCurrentIndex(pState->findData(int(ExerciseTree::STUCK)));
	CHECK_EQUAL(getVisible(pTree).join('|').toStdString(), name.toStdString());
	pState->setCurrentIndex(pState->findData(int(ExerciseTree::PLAY_AGAIN)));
	CHECK(getVisible(pTree).isEmpty());
	pState->setCurrentIndex(0);
	CHECK(getVisible(pTree).size()>1);
	pTree->setCurrentItem(pTree->findItem(id));
	bench.wait(30);

	// The window has followed
	CHECK(!getLabel("labelStatsMessage")->isVisible() && getLabel("labelStatsTime")->isVisible());
	CHECK_EQUAL(getLabel("labelStatsAttempts")->text().toStdString(), "4");
	CHECK_EQUAL(getLabel("labelStatsAttemptsDetail")->text().toStdString(), "Whole exercise: 4");
	CHECK(getLabel("labelStatsBest")->text().endsWith(" % at 300 bpm") && getLabel("labelStatsBestDetail")->text().startsWith("Goal: "));
	CHECK_EQUAL(getLabel("labelStatsLastDetail")->text().toStdString(), "Today");
	CHECK(getLabel("labelStatsAdvice")->isVisible() && getLabel("labelStatsAdvice")->text().startsWith("Stuck at 300 bpm"));
	CHECK(pChartTempo->isVisible() && pChartTempo->getChart().kind==ChartView::LINES && pChartTempo->getChart().series[0].values==std::vector<double>(4, 300.));
	CHECK(pChartTempo->getChart().labels==QStringList({"1", "2", "3", "4"}) && pChartTempo->getChart().tips[3].startsWith("Attempt 4, "));
	CHECK(pChartPercent->isVisible() && pChartPercent->getChart().series[0].values.size()==4 && pChartPercent->getChart().referenceLabel.startsWith("Goal: "));
	CHECK(pPadBars->isVisible() && !pPadBars->getRows().empty() && pPadBars->getRows().front().percent<=pPadBars->getRows().back().percent);
	CHECK(pStrip->isVisible() && pStrip->getHardSpots().attemptCount==4 && pStrip->getHardSpots().getCount(number+1)==4 && pStrip->getHardSpots().getCount(number+2)==0);
	CHECK(getLabel("labelStatsBars")->text().startsWith(QString("Bars %1 to %2: errors in most").arg(number).arg(number+1)));
	CHECK(!bench.use("take_screenshot", QJsonObject{{"part", "exercise_statistics"}}).contains("error"));

	// The bars which are missed are played alone, then the window counts this attempt
	CHECK(pPractice->isVisible() && pPractice->isEnabled());
	pPractice->click();
	CHECK(rPlayer.isPlaying() && rPlayer.getTake().firstMeasure==1 && rPlayer.getTake().lastMeasure==2 && !pPractice->isEnabled());
	playExercise(bench);
	CHECK(pPractice->isEnabled());
	CHECK_EQUAL(getLabel("labelStatsAttempts")->text().toStdString(), "5");
	CHECK_EQUAL(getLabel("labelStatsAttemptsDetail")->text().toStdString(), "Whole exercise: 4");
	CHECK(rExercises.getStats(*rExercises.getCurrentNode(), false).bStuck); // Bars alone are not a result

	// Another exercise, then no result anymore
	selectExercise(bench, 0);
	bench.wait(30);
	CHECK(getLabel("labelStatsName")->text()!=name && getLabel("labelStatsMessage")->isVisible() && !pChartTempo->isVisible() && !pStrip->isVisible());
	CHECK_EQUAL(rExercises.resetResults({id}).toStdString(), "");
	CHECK(!getTip().contains("Attempts:") && !getFolderTip().contains("Attempts:"));
	CHECK_EQUAL(bench.use("get_exercise_statistics", QJsonObject{{"exercise_id", id}})["attempts"].toInt(), 0);

	// Closed by an assistant, and its place is kept
	const QRect geometry = pStatsWindow->geometry();
	CHECK(!bench.use("show_view", QJsonObject{{"exercise_statistics", false}})["exercise_statistics"].toBool());
	CHECK(pStatsWindow->isHidden() && !rExercises.isStatisticsVisible());
	CHECK(bench.use("show_view", QJsonObject{{"exercise_statistics", true}})["exercise_statistics"].toBool());
	CHECK(pStatsWindow->isVisible() && pStatsWindow->size()==geometry.size());
	bench.use("show_view", QJsonObject{{"exercise_statistics", false}});
}

TEST(exercisestats, "the attempts of an export are added to the statistics, and a copy of the statistics can be restored")
{
	QTemporaryDir dir;
	ToolBench bench;
	selectExercise(bench, 4);
	const auto getAttempts = [&bench]() {return bench.use("get_exercise_statistics")["attempts"].toInt();};
	const auto getCopies = [&bench]() {return bench.use("statistics_backup")["copies"].toArray();};
	const QString folder = bench.use("statistics_backup")["folder"].toString();
	CHECK_EQUAL(QDir::fromNativeSeparators(folder).toStdString(), QFileInfo(QSettings().value("StatisticsFile").toString()).dir().filePath("backups").toStdString());
	const int oldCount = int(getCopies().size());

	// One attempt, a copy, then another attempt and an export
	bench.rExercises.play(300, 1);
	playExercise(bench);
	const QJsonObject copied = bench.use("statistics_backup", QJsonObject{{"action", "copy"}});
	const QString name = copied["copied"].toString();
	CHECK(name.startsWith("statistics-") && copied["copies"].toArray().at(0)["name"].toString()==name && int(getCopies().size())==oldCount+1);
	CHECK(!bench.use("statistics_backup", QJsonObject{{"action", "copy"}})["copied"].toBool() && int(getCopies().size())==oldCount+1); // Nothing was played since
	bench.rExercises.play(300, 1);
	playExercise(bench);
	CHECK_EQUAL(getAttempts(), 2);
	const QString path = dir.filePath("evening.zip");
	bench.use("export_everything", QJsonObject{{"path", path}, {"yarg_songs", false}});

	// The copy takes the place of the statistics after the agreement of the user. The statistics before it are copied too
	CHECK(bench.refuse("statistics_backup", QJsonObject{{"action", "restore"}, {"name", "statistics-20000101-000000.db"}}).contains("list"));
	CHECK(bench.refuse("statistics_backup", QJsonObject{{"action", "delete"}}).contains("restore"));
	CHECK(bench.use("statistics_backup", QJsonObject{{"action", "restore"}, {"name", name}, {"reason", "Test"}})["state"].toString().startsWith("waiting"));
	CHECK_EQUAL(getAttempts(), 2);
	bench.answer(true);
	CHECK_EQUAL(getAttempts(), 1);
	CHECK_EQUAL(int(getCopies().size()), oldCount+2);
	ExerciseTree* pTree = bench.pWindow->findChild<ExerciseTree*>("treeExercises");
	CHECK(pTree->findItem(bench.rExercises.getCurrent())->toolTip(0).contains("Attempts: 1,"));

	// The export has the two attempts: one is new here
	QJsonObject found = bench.use("import_history", QJsonObject{{"path", path}, {"preview", true}});
	CHECK(found["export"].toString()=="evening.zip" && found["new_attempts"].toInt()==1 && found["attempts_already_here"].toInt()==1 && found["exercises"].toInt()==1 && !found["nothing_new"].toBool());
	CHECK_EQUAL(getAttempts(), 1);
	CHECK(bench.use("import_history", QJsonObject{{"path", path}})["state"].toString().startsWith("waiting"));
	bench.answer(false);
	CHECK_EQUAL(getAttempts(), 1);
	bench.use("import_history", QJsonObject{{"path", path}});
	bench.answer(true);
	CHECK_EQUAL(getAttempts(), 2);
	CHECK(pTree->findItem(bench.rExercises.getCurrent())->toolTip(0).contains("Attempts: 2,"));
	found = bench.use("import_history", QJsonObject{{"path", path}});
	CHECK(found["nothing_new"].toBool() && found["attempts_already_here"].toInt()==2);

	// The next attempt is a new one, and the speeds of its notes are kept
	bench.rExercises.play(300, 1);
	playExercise(bench);
	CHECK_EQUAL(getAttempts(), 3);
	CHECK_EQUAL(int(bench.rExercises.getStatistics().getAttemptsWithoutSpeeds().size()), 0);

	// With the dialog of the menu File
	QString chosen = path;
	int questions = 0;
	bool bAnswer = false;
	HistoryDlg::Actions actions;
	actions.getBackups = [&bench]() {return bench.rExercises.getStatistics().getBackups();};
	actions.backup = [&bench](QString* pPath) {return bench.rExercises.backupStatistics(pPath);};
	actions.restore = [&bench](const QString& copy) {return bench.rExercises.restoreStatistics(copy);};
	actions.import = [&bench](const QString& archive, HistoryImport::Result& rResult, bool bWrite, const Statistics::PlayerMap& players) {return bench.pWindow->importHistory(archive, rResult, bWrite, players);};
	actions.hasPlayers = [](const HistoryImport::Result&) {return false;};
	actions.openFolder = []() {};
	actions.chooseExport = [&chosen]() {return chosen;};
	actions.confirm = [&](const QString&, const QString&, const QString&) {++questions; return bAnswer;};
	HistoryDlg dialog(actions, bench.pWindow.get());
	QTreeWidget* pCopies = dialog.findChild<QTreeWidget*>("treeBackups");
	const int copyCount = int(getCopies().size());
	CHECK_EQUAL(pCopies->topLevelItemCount(), copyCount);
	dialog.findChild<QPushButton*>("buttonBackupNow")->click();
	CHECK(pCopies->topLevelItemCount()==copyCount+1 && dialog.getMessage().startsWith("Copied: "));
	dialog.findChild<QPushButton*>("buttonBackupNow")->click();
	CHECK(pCopies->topLevelItemCount()==copyCount+1 && dialog.getMessage()=="Nothing has changed since the last copy.");
	dialog.findChild<QPushButton*>("buttonImportHistory")->click();
	CHECK(questions==0 && dialog.getMessage().startsWith("evening.zip: nothing to add.")); // Already here: no question

	// The oldest copy has one attempt: asked first, restored after a yes
	pCopies->setCurrentItem(pCopies->topLevelItem(pCopies->topLevelItemCount()-1-oldCount));
	dialog.findChild<QPushButton*>("buttonRestoreBackup")->click();
	CHECK(questions==1 && getAttempts()==3);
	bAnswer = true;
	dialog.findChild<QPushButton*>("buttonRestoreBackup")->click();
	CHECK(questions==2 && getAttempts()==1 && dialog.getMessage().startsWith("Your statistics are now the ones of "));
	dialog.findChild<QPushButton*>("buttonImportHistory")->click();
	CHECK(questions==3 && getAttempts()==2 && dialog.getMessage().startsWith("evening.zip is added to your history."));
	chosen = dir.filePath("missing.zip");
	dialog.findChild<QPushButton*>("buttonImportHistory")->click();
	CHECK(questions==3 && getAttempts()==2 && dialog.getMessage().contains("missing.zip"));
	chosen.clear();
	dialog.findChild<QPushButton*>("buttonImportHistory")->click();
	CHECK_EQUAL(questions, 3);
}

TEST(exercisestats, "each pad has its name in the statistics, even with many pads")
{
	const QStringList NAMES = {"Left Chameleon Crash", "Right Crash", "Hi-hat pedal", "Hi-hat", "Snare", "Tom 1", "Tom 2", "Tom 3", "Ride", "Bass Drum"};
	ExerciseStats stats;
	stats.attemptCount = 3;
	stats.detailIds = {1, 2, 3};
	for (int i=0; i<NAMES.size(); ++i)
	{
		stats.pads.push_back(Statistics::PadStats{NAMES[i], 20, 10+i, i==0 ? 14.4 : i==1 ? -12.6 : 3., 5.});
	}
	stats.pads.push_back(Statistics::PadStats{"Never asked", 0, 0, 0, 0});
	ExerciseStatsWidget widget; // Not shown: the screen of the tests is small. And wide: their font has very wide letters
	widget.resize(1400, 900);
	widget.setStats("Fill with all the pads", stats);
	widget.layout()->activate();
	PadBarsView* pBars = widget.findChild<PadBarsView*>("barsStatsPads");
	CHECK(pBars!=nullptr && !pBars->isHidden() && pBars->width()>1300);
	const std::vector<PadBarsView::Row>& rows = pBars->getRows();
	CHECK_EQUAL(int(rows.size()), int(NAMES.size()));
	CHECK(pBars->height()>=int(rows.size())*pBars->fontMetrics().height());
	for (int i=0; i<int(rows.size()); ++i)
	{
		// A row for each pad, high enough for its name
		CHECK(rows[size_t(i)].name==NAMES[i] && rows[size_t(i)].percent==50+5*i);
		const QRect name = pBars->getNameRect(i);
		CHECK(name.width()>=pBars->fontMetrics().horizontalAdvance(NAMES[i]) && name.height()>=pBars->fontMetrics().height() && pBars->rect().contains(name));
		CHECK_EQUAL(pBars->getRowAt(name.center()), i);
	}
	CHECK_EQUAL(rows[0].detail.toStdString(), "14 ms late");
	CHECK_EQUAL(rows[1].detail.toStdString(), "13 ms early");
	CHECK(rows[2].detail.isEmpty() && rows[2].tip=="Hi-hat pedal\nRight notes: 12 of 20\nOn average: 3 ms late");
	CHECK_EQUAL(pBars->getRowAt(QPoint(5, pBars->height()+50)), -1);

	// The name is drawn, and the bar of the best pad is longer than the one of the worst
	const QImage image = pBars->grab().toImage();
	const QColor back = image.pixelColor(pBars->getNameRect(0).right()+3, 1);
	const auto countInk = [&](const QRect& rect)
	{
		int count = 0;
		for (int y=rect.top(); y<=rect.bottom(); ++y)
		{
			for (int x=rect.left(); x<=rect.right(); ++x)
			{
				count += image.pixelColor(x, y)!=back ? 1 : 0;
			}
		}
		return count;
	};
	for (int i=0; i<int(rows.size()); ++i)
	{
		CHECK(countInk(pBars->getNameRect(i))>20);
	}
	const QColor color = ChartView::getColor(0, pBars->palette().color(QPalette::Window).lightness()<128);
	const auto getBarLength = [&](int row)
	{
		const int y = pBars->getNameRect(row).center().y();
		int length = 0;
		for (int x=0; x<image.width(); ++x)
		{
			length += image.pixelColor(x, y)==color ? 1 : 0;
		}
		return length;
	};
	CHECK(getBarLength(0)>40 && getBarLength(9)>getBarLength(0)*3/2);
}

TEST(exercisestats, "the place of the window of the statistics is kept when eProDrums is closed")
{
	QSettings().remove("ExerciseStatisticsGeometry");
	QByteArray geometry;
	{
		WindowBench bench;
		Exercises& rExercises = *bench.pWindow->findChild<Exercises*>();
		rExercises.showStatistics(true);
		rExercises.getStatisticsWindow()->resize(200, 150); // The screen of the tests is small
		bench.wait(30);
		geometry = rExercises.getStatisticsWindow()->saveGeometry();
		bench.pWindow->close(); // The window of the statistics is still open
	}
	CHECK(!geometry.isEmpty() && QSettings().value("ExerciseStatisticsGeometry").toByteArray()==geometry);
	{
		WindowBench bench;
		Exercises& rExercises = *bench.pWindow->findChild<Exercises*>();
		rExercises.showStatistics(true);
		bench.wait(30);
		CHECK(rExercises.getStatisticsWindow()->size()==QSize(200, 150));
		rExercises.showStatistics(false);
	}
	QSettings().remove("ExerciseStatisticsGeometry");
}

TEST(exercisestats, "Practice is ready again when the tempo ladder is stopped during its pause")
{
	const int oldPause = Exercises::ladderPause;
	Exercises::ladderPause = 5000;
	{
		ToolBench bench;
		Exercises& rExercises = bench.rExercises;
		ExercisePlayer& rPlayer = rExercises.getPlayer();
		QToolButton* pLadder = bench.pWindow->findChild<QToolButton*>("buttonTempoLadder");
		QPushButton* pPlay = bench.pWindow->findChild<QPushButton*>("buttonPlayExercise");
		bench.pWindow->findChild<QCheckBox*>("checkBoxForce")->setChecked(false); // The score of the tests has ghost notes
		CHECK(!bench.use("show_exercise", {{"title", "Ladder"}, {"instructions", "Goal: 90 % at 300 bpm"}, {"lilypond", "sn4 bd sn bd"}, {"tempo", 300}}).contains("error"));
		bench.pWindow->findChild<QSpinBox*>("spinBoxRepeat")->setValue(1);
		rExercises.showStatistics(true);
		QPushButton* pPractice = rExercises.getStatisticsWindow()->findChild<QPushButton*>("buttonStatsPractice");
		CHECK(pPractice->isEnabled());
		pLadder->setChecked(true);
		bench.pWindow->findChild<QSpinBox*>("spinBoxTempo")->setValue(290);
		pPlay->click();
		CHECK(rPlayer.isPlaying() && !pPractice->isEnabled());
		playExercise(bench);
		CHECK(rExercises.isLadderWaiting() && !pPractice->isEnabled());

		// The next attempt does not start: nothing is played anymore
		pPlay->click();
		CHECK(!rExercises.isLadderWaiting() && !rPlayer.isPlaying());
		CHECK(pPractice->isEnabled());

		// Same thing when the ladder is unchecked during the pause
		pPlay->click();
		playExercise(bench);
		CHECK(rExercises.isLadderWaiting() && !pPractice->isEnabled());
		pLadder->setChecked(false);
		CHECK(!rExercises.isLadderWaiting() && pPractice->isEnabled());
		rExercises.showStatistics(false);
	}
	Exercises::ladderPause = oldPause;
	QSettings().remove("ExerciseTempoLadder");
}

namespace
{
	/// The guides of a test are written in a folder of their own, and their marks do not move
	struct GuideSandbox
	{
		GuideSandbox() {Guide::setDirectory(dir.path()); GuideMarker::setAnimated(false); GuideBubble::setScreen(QRect(0, 0, 1920, 1080));}
		~GuideSandbox() {Guide::setDirectory(QString()); GuideMarker::setAnimated(true); GuideBubble::setScreen(QRect());}

		QTemporaryDir dir;
	};

	QString getGuideError(const char* szJson)
	{
		Guide::Document document;
		return Guide::Document::fromJson(QJsonDocument::fromJson(szJson).object(), document);
	}

	Guide::Document readGuide(const char* szJson)
	{
		Guide::Document document;
		CHECK_EQUAL(Guide::Document::fromJson(QJsonDocument::fromJson(szJson).object(), document).toStdString(), std::string());
		return document;
	}

	/// A click of the user in the window of the guide
	void clickInGuide(QWidget* pHost, const QPointF& position)
	{
		QWidget* pChild = pHost->childAt(position.toPoint());
		QWidget* pTarget = pChild ? pChild : pHost;
		const QPointF local = pTarget->mapFrom(pHost, position.toPoint());
		for (QEvent::Type type : {QEvent::MouseButtonPress, QEvent::MouseButtonRelease})
		{
			QMouseEvent event(type, local, pTarget->mapToGlobal(local), Qt::LeftButton, type==QEvent::MouseButtonPress ? Qt::LeftButton : Qt::NoButton, Qt::NoModifier);
			QApplication::sendEvent(pTarget, &event);
		}
		WindowBench::wait(30);
	}

	QPushButton* findGuideAnswer(Guide* pGuide, const QString& text)
	{
		for (QPushButton* pButton : pGuide->getBubble()->findChildren<QPushButton*>("buttonGuideAnswer"))
		{
			if (pButton->text()==text && !pButton->isHidden())
			{
				return pButton;
			}
		}
		return nullptr;
	}

	void pressEscape(QWidget* pWidget)
	{
		QKeyEvent event(QEvent::KeyPress, Qt::Key_Escape, Qt::NoModifier);
		QApplication::sendEvent(pWidget, &event);
		WindowBench::wait(20);
	}
}

/**
 * Guide: bubbles which show something in the window, one place or a series of steps.
 */
TEST(guide, "a tab which is under the arrows of a narrow bar")
{
	GuideSandbox sandbox;
	WindowBench bench;
	Guide* pGuide = bench.pWindow->getGuide();
	QTabBar* pBar = bench.pWindow->findChild<QTabBar*>("tabBarPadSettings");
	pBar->setFixedWidth(pBar->tabRect(0).width()+pBar->tabRect(1).width()+pBar->tabRect(2).width()/2);
	bench.wait(30);
	const auto start = [&](const QString& text)
	{
		CHECK_EQUAL(pGuide->start(readGuide(QString("{\"title\": \"Tabs\", \"steps\": [{\"text\": \"Click\", \"target\": {\"text\": \"%1\", \"in\": \"pad_settings\"}, \"advance\": \"click\"}, {\"text\": \"End\"}]}").arg(text).toUtf8().constData())).toStdString(), std::string());
		bench.wait(300); // The tab stays at its place at the next checks
		CHECK(pGuide->getPlace().isFound());
		return pGuide->getPlace().getBounds();
	};
	int width = 0;
	for (const char* szText : {"Flams", "Hi-hat", "Foot splash", "Crashes", "Flams"})
	{
		// The whole tab is between the arrows, and a click in the frame opens it
		const QRectF tab = start(szText);
		const QRectF bar(pBar->mapTo(bench.pWindow.get(), QPoint(0, 0)), pBar->size());
		int index = 0;
		while (pBar->tabText(index)!=szText) {++index;}
		CHECK(bar.contains(tab));
		CHECK_EQUAL(int(tab.width()), pBar->tabRect(index).width());
		for (const QPointF& point : {tab.center(), tab.topLeft()+QPointF(3, 5), tab.topRight()+QPointF(-3, 5)})
		{
			CHECK(bench.pWindow->childAt(point.toPoint())==pBar);
		}
		clickInGuide(bench.pWindow.get(), tab.center());
		CHECK_EQUAL(pBar->currentIndex(), index);
		CHECK_EQUAL(pGuide->getStep(), 1);
		width += int(tab.width());
		pGuide->stop();
	}
	CHECK(width>pBar->width());

	// No room for a whole tab: only what is visible
	pBar->setFixedWidth(pBar->tabRect(3).width());
	bench.wait(30);
	const QRectF tab = start("Foot splash");
	CHECK(tab.width()>0 && tab.width()<pBar->width());
	CHECK(bench.pWindow->childAt(tab.center().toPoint())==pBar);
	pGuide->stop();

	// A button of a hidden panel: its place once it is displayed
	const QPushButton* pButton = bench.pWindow->findChild<QPushButton*>("pushButtonLearnHiHat");
	QDockWidget* pDock = bench.pWindow->findChild<QDockWidget*>("dockWidgetPadSettings");
	pBar->setCurrentIndex(0);
	pDock->hide();
	bench.wait(30);
	bench.pWindow->resize(bench.pWindow->width()+200, bench.pWindow->height());
	const QRectF button = start(pButton->text());
	CHECK(!pDock->isHidden() && button==QRectF(pButton->mapTo(bench.pWindow.get(), QPoint(0, 0)), pButton->size()));
	pGuide->stop();
}

TEST(guide, "what a step shows")
{
	GuideSandbox sandbox;
	WindowBench bench;
	Guide* pGuide = bench.pWindow->getGuide();
	GuideBubble* pBubble = pGuide->getBubble();
	CHECK(!pGuide->isRunning() && pBubble->isHidden() && !pGuide->getMarker());

	// A guide which is wrong is refused, with what to change
	CHECK(getGuideError("{\"steps\": [{\"text\": \"a\"}]}").contains("title"));
	CHECK(getGuideError("{\"title\": \"A\", \"steps\": []}").contains("1 to 40 steps"));
	CHECK(getGuideError("{\"title\": \"A\", \"steps\": [{\"text\": \"a\"}, {\"target\": {\"text\": \"Flams\"}}]}").startsWith("Step 2: it has no text"));
	CHECK(getGuideError("{\"title\": \"A\", \"steps\": [{\"text\": \"a\", \"target\": {\"text\": \"Flams\", \"panel\": \"slots\"}}]}").startsWith("Step 1: "));
	CHECK(getGuideError("{\"title\": \"A\", \"steps\": [{\"text\": \"a\", \"target\": {\"point\": [0.5]}}]}").startsWith("Step 1: "));
	CHECK(getGuideError("{\"title\": \"A\", \"steps\": [{\"text\": \"a\", \"style\": \"red\"}]}").contains("info, success, warning, error"));
	CHECK(getGuideError("{\"title\": \"A\", \"steps\": [{\"text\": \"a\", \"icon\": \"unknown\"}]}").contains("metronome"));
	CHECK(getGuideError("{\"title\": \"A\", \"steps\": [{\"text\": \"a\", \"advance\": \"auto\"}]}").contains("click or next"));
	CHECK(getGuideError("{\"title\": \"A\", \"steps\": [{\"text\": \"a\", \"go_to\": \"nowhere\"}]}").contains("go_to \"nowhere\""));
	CHECK(getGuideError("{\"title\": \"A\", \"steps\": [{\"text\": \"a\", \"go_to\": 3}]}").contains("from 1 to 1"));
	CHECK(getGuideError("{\"title\": \"A\", \"steps\": [{\"text\": \"a\", \"id\": \"end\"}]}").contains("id"));
	CHECK(getGuideError("{\"title\": \"A\", \"steps\": [{\"text\": \"a\", \"answers\": [\"1\", \"2\", \"3\", \"4\", \"5\", \"6\", \"7\"]}]}").contains("1 to 6"));

	// The text of a bubble: a few marks, never html
	CHECK_EQUAL(GuideBubble::toHtml("**Open** the *tab* <b>").toStdString(), std::string("<b>Open</b> the <i>tab</i> &lt;b&gt;"));
	CHECK(GuideBubble::toHtml("Do this:\n- one\n- two\nthen").contains("<li>one</li><li>two</li></ul>then"));

	const Guide::Document document = readGuide("{\"title\": \"Targets\", \"steps\": ["
		"{\"title\": \"Tab\", \"text\": \"The tab of the flams\", \"target\": {\"text\": \"Flams\"}},"
		"{\"text\": \"A whole panel\", \"target\": {\"panel\": \"exercises\"}, \"style\": \"warning\"},"
		"{\"text\": \"A line of a list\", \"target\": {\"item\": \"Open by speed\", \"in\": \"pad_settings\"}, \"icon\": \"drum\"},"
		"{\"text\": \"A point\", \"target\": {\"point\": [0.25, 0.5]}, \"style\": \"error\"},"
		"{\"text\": \"An area\", \"target\": {\"area\": [0.1, 0.2, 0.3, 0.4], \"in\": \"center\"}},"
		"{\"text\": \"A button by its name\", \"target\": {\"object\": \"pushButtonRun\"}, \"advance\": \"next\"},"
		"{\"text\": \"Nothing with this text\", \"target\": {\"text\": \"No such text\"}, \"advance\": \"click\"},"
		"{\"text\": \"The end, without target\", \"side\": \"corner\"}]}");
	CHECK(!document.hasBranches());
	CHECK(pGuide->start(document, 8).contains("8 steps"));
	CHECK_EQUAL(pGuide->start(document).toStdString(), std::string());
	bench.wait(30);

	// A tab: a frame in the main window, and the bubble beside it
	CHECK(pGuide->isRunning() && pBubble->isVisible());
	CHECK_EQUAL(pGuide->getStep(), 0);
	CHECK(pGuide->getPlace().isFound() && pGuide->getPlace().pHost==bench.pWindow.get());
	CHECK_EQUAL(int(pGuide->getPlace().shape), int(GuideTarget::FRAME));
	CHECK(pGuide->getMarker() && pGuide->getMarker()->parentWidget()==bench.pWindow.get() && pGuide->getMarker()->testAttribute(Qt::WA_TransparentForMouseEvents));
	CHECK(pBubble->getSide()!=GuideBubble::CORNER);
	CHECK_EQUAL(pBubble->findChild<QLabel*>("labelGuideTitle")->text().toStdString(), std::string("Tab"));
	CHECK_EQUAL(pBubble->findChild<QLabel*>("labelGuideCounter")->text().toStdString(), std::string("Step 1 of 8"));
	CHECK(pBubble->findChild<QPushButton*>("buttonGuideBack")->isHidden() && pBubble->findChild<QLabel*>("labelGuideIcon")->isHidden());
	CHECK_EQUAL(pBubble->findChild<QPushButton*>("buttonGuideNext")->text().toStdString(), std::string("Next"));
	const QRectF tab = pGuide->getPlace().getBounds();
	CHECK(tab.width()>20 && tab.width()<160 && tab.height()<60);
	CHECK(!pGuide->grab().isNull());

	// A click on the target does its work, then the guide goes on: the panel of the next step is behind another one, and it is shown
	QDockWidget* pExercises = nullptr;
	for (QDockWidget* pDock : bench.pWindow->findChildren<QDockWidget*>())
	{
		pExercises = pDock->windowTitle()=="Exercises" ? pDock : pExercises;
	}
	CHECK(pExercises && pExercises->visibleRegion().isEmpty());
	int stepCount = 0;
	QObject::connect(pGuide, &Guide::signalStep, pGuide, [&stepCount]() {++stepCount;});
	clickInGuide(bench.pWindow.get(), tab.center());
	CHECK_EQUAL(pGuide->getStep(), 1);
	CHECK_EQUAL(stepCount, 1);
	CHECK_EQUAL(bench.pWindow->findChild<QTabBar*>("tabBarPadSettings")->currentIndex(), 3); // The tab is open
	bench.wait(150);
	CHECK(!pExercises->visibleRegion().isEmpty());
	CHECK_EQUAL(int(pGuide->getPlace().shape), int(GuideTarget::PANEL));
	CHECK(pGuide->getPlace().getBounds().contains(QRectF(pExercises->geometry()).center()));
	CHECK_EQUAL(pBubble->getContent().style.toStdString(), std::string("warning"));
	CHECK(!pBubble->findChild<QLabel*>("labelGuideIcon")->isHidden() && !pBubble->findChild<QPushButton*>("buttonGuideBack")->isHidden());
	CHECK(GuideMarker::getStyleColor("warning", false)!=GuideMarker::getStyleColor("", false) && GuideMarker::getStyleColor("error", false)!=GuideMarker::getStyleColor("success", false));

	// Next and Back
	pBubble->findChild<QPushButton*>("buttonGuideNext")->click();
	bench.wait(150);
	CHECK_EQUAL(pGuide->getStep(), 2);
	CHECK_EQUAL(int(pGuide->getPlace().shape), int(GuideTarget::FRAME)); // The line is in the tab Hi-hat, shown again
	CHECK(pGuide->getPlace().isFound() && pGuide->getPlace().getBounds().height()<40);
	pBubble->findChild<QPushButton*>("buttonGuideBack")->click();
	CHECK_EQUAL(pGuide->getStep(), 1);
	pBubble->findChild<QPushButton*>("buttonGuideNext")->click();
	pBubble->findChild<QPushButton*>("buttonGuideNext")->click();
	bench.wait(150);

	// A point of the window has its own mark, an area a frame
	CHECK_EQUAL(pGuide->getStep(), 3);
	CHECK_EQUAL(int(pGuide->getPlace().shape), int(GuideTarget::POINT));
	CHECK(std::abs(pGuide->getPlace().getBounds().center().x()-0.25*bench.pWindow->width())<2 && std::abs(pGuide->getPlace().getBounds().center().y()-0.5*bench.pWindow->height())<2);
	clickInGuide(bench.pWindow.get(), pGuide->getPlace().getBounds().center()); // Nothing to click on: the step stays
	CHECK_EQUAL(pGuide->getStep(), 3);
	pGuide->next();
	bench.wait(150);
	CHECK_EQUAL(int(pGuide->getPlace().shape), int(GuideTarget::FRAME));
	const QWidget* pCenter = pGuide->getContext().pCenter;
	const QRectF center(pCenter->mapTo(bench.pWindow.get(), QPoint(0, 0)), pCenter->size());
	CHECK(std::abs(pGuide->getPlace().getBounds().width()-0.3*center.width())<3 && center.contains(pGuide->getPlace().getBounds()));

	// "next": a click on the button of the window does not change the step
	pGuide->next();
	bench.wait(150);
	CHECK_EQUAL(pGuide->getStep(), 5);
	QPushButton* pRun = bench.pWindow->findChild<QPushButton*>("pushButtonRun");
	CHECK(pGuide->getPlace().getBounds().contains(QRectF(pRun->mapTo(bench.pWindow.get(), QPoint(0, 0)), pRun->size()).center()));
	int clicks = 0;
	QObject::connect(pRun, &QPushButton::clicked, pRun, [&clicks]() {++clicks;});
	clickInGuide(bench.pWindow.get(), pGuide->getPlace().getBounds().center());
	CHECK_EQUAL(pGuide->getStep(), 5);
	CHECK_EQUAL(clicks, 1); // But the button has worked: the marks of the guide do not take the mouse

	// A target which does not exist: the bubble waits in the corner of the window, with a way to go on
	pGuide->next();
	bench.wait(30);
	CHECK_EQUAL(pGuide->getStep(), 6);
	CHECK(pBubble->getContent().next.isEmpty()); // "click": the user has to do it
	bench.wait(800);
	CHECK(!pGuide->getPlace().isFound() && !pGuide->getMarker() && pGuide->getPlace().error.contains("No such text"));
	CHECK_EQUAL(int(pBubble->getSide()), int(GuideBubble::CORNER));
	CHECK_EQUAL(pBubble->getContent().next.toStdString(), std::string("Skip"));
	const QRect window(bench.pWindow->mapToGlobal(QPoint(0, 0)), bench.pWindow->size());
	CHECK(window.contains(pBubble->frameGeometry()) && pBubble->frameGeometry().center().x()>window.center().x() && pBubble->frameGeometry().center().y()>window.center().y());
	pBubble->findChild<QPushButton*>("buttonGuideNext")->click();
	bench.wait(30);

	// The last step, without target: in the corner at once, and Done closes the guide
	CHECK_EQUAL(pGuide->getStep(), 7);
	CHECK_EQUAL(int(pBubble->getSide()), int(GuideBubble::CORNER));
	CHECK_EQUAL(pBubble->getContent().next.toStdString(), std::string("Done"));
	QString reason;
	QObject::connect(pGuide, &Guide::signalFinished, pGuide, [&reason](const QString& text) {reason = text;});
	pBubble->findChild<QPushButton*>("buttonGuideNext")->click();
	CHECK(!pGuide->isRunning() && pBubble->isHidden() && !pGuide->getMarker());
	CHECK_EQUAL(reason.toStdString(), std::string("done"));
	CHECK(pGuide->grab().isNull());

	// Esc and the cross close it too; a second guide replaces the first one
	CHECK_EQUAL(pGuide->start(document, 2).toStdString(), std::string());
	bench.wait(30);
	pressEscape(bench.pWindow.get());
	CHECK(!pGuide->isRunning());
	CHECK_EQUAL(reason.toStdString(), std::string("closed"));
	pGuide->start(document);
	pGuide->start(readGuide("{\"title\": \"One bubble\", \"steps\": [{\"text\": \"Here\", \"target\": {\"panel\": \"slots\"}}]}"));
	CHECK_EQUAL(reason.toStdString(), std::string("replaced"));
	bench.wait(30);
	CHECK(pBubble->getContent().next.isEmpty() && pBubble->getContent().counter.isEmpty()); // A single bubble has no button
	pBubble->findChild<QAbstractButton*>("buttonGuideClose")->click();
	CHECK(!pGuide->isRunning());
	CHECK_EQUAL(reason.toStdString(), std::string("closed"));

	// The last guides are in the menu of the help, the most recent first, each one once
	const Guide::Documents recent = Guide::getRecent();
	CHECK_EQUAL(int(recent.size()), 2);
	CHECK_EQUAL(recent.front().title.toStdString(), std::string("One bubble"));
	QMenu* pRecent = bench.pWindow->findChild<QMenu*>("menuRecentGuides");
	CHECK(!pRecent->icon().isNull()); // Shown in the menu "?", like Help and About
	emit pRecent->aboutToShow();
	CHECK_EQUAL(int(pRecent->actions().size()), 2);
	CHECK_EQUAL(pRecent->actions()[1]->text().toStdString(), std::string("Targets"));
	CHECK(!pRecent->actions()[1]->icon().isNull());
	pRecent->actions()[1]->trigger();
	CHECK(pGuide->isRunning());
	CHECK_EQUAL(pGuide->getDocument().title.toStdString(), std::string("Targets"));
	CHECK_EQUAL(Guide::getRecent().front().title.toStdString(), std::string("Targets"));
	pGuide->stop();
	CHECK_EQUAL(reason.toStdString(), std::string("stopped"));

	// The guides provided with eProDrums are right, and they are in the menu
	const Guide::Documents& provided = Guide::getProvided();
	CHECK(int(provided.size())>50);
	QMenu* pGuides = bench.pWindow->findChild<QMenu*>("menuGuides");
	emit pGuides->aboutToShow();
	emit pGuides->aboutToShow(); // The categories are not added twice
	const QList<QMenu*> categories = pGuides->findChildren<QMenu*>(QString(), Qt::FindDirectChildrenOnly);
	CHECK(pGuides->actions()[0]->text()=="Search a Guide..." && pGuides->actions()[1]->isSeparator() && pGuides->actions().size()==categories.size()+2);
	QStringList inMenu;
	for (const QMenu* pCategory : categories)
	{
		CHECK(!pCategory->title().isEmpty() && !pCategory->icon().isNull() && !pCategory->actions().isEmpty());
		for (const QAction* pAction : pCategory->actions())
		{
			inMenu << pAction->text();
			CHECK(!pAction->icon().isNull());
		}
	}
	CHECK_EQUAL(int(inMenu.size()), int(provided.size()));

	// Each guide has an icon in the menu: its own one, or the one of the guides
	const auto draw = [](const QIcon& icon) {return icon.pixmap(32, 32).toImage();};
	const QImage signpost = draw(Icons::get(Icons::GUIDE));
	Guide::Document flams;
	CHECK(draw(Guide::Document().getIcon())==signpost);
	CHECK(Guide::find("flams", flams) && flams.icon=="pad_settings" && draw(flams.getIcon())==draw(Icons::get(Icons::PAD_SETTINGS)));
	Guide::Document read;
	const QJsonObject withIcon{{"title", "Mine"}, {"icon", "drum"}, {"keywords", QJsonArray({"ride", "bell"})}, {"steps", QJsonArray({QJsonObject{{"text", "Here"}}})}};
	CHECK(Guide::Document::fromJson(withIcon, read).isEmpty() && read.toJson()["icon"].toString()=="drum" && read.keywords.size()==2 && read.toJson()["keywords"]==withIcon["keywords"]);
	CHECK(Guide::Document::fromJson(QJsonObject{{"title", "Mine"}, {"icon", "unknown"}, {"steps", withIcon["steps"]}}, read).contains("icon"));

	for (const Guide::Document& one : provided)
	{
		CHECK(!one.name.isEmpty() && !one.description.isEmpty() && !one.icon.isEmpty() && !one.keywords.isEmpty());
		CHECK(!one.category.isEmpty()); // Listed in index.json
		for (const Guide::Step& step : one.steps)
		{
			// The other guides which are named in the text
			static const QRegularExpression named("guide \\*\\*(.+?)\\*\\*");
			for (const QRegularExpressionMatch& match : named.globalMatch(step.text))
			{
				CHECK(std::any_of(provided.begin(), provided.end(), [&match](const Guide::Document& other) {return other.title==match.captured(1);}));
			}
			// What opens a menu or is changed by the user must not take the bubble away
			CHECK(!step.isAdvancedByClick() || !step.text.startsWith("**Right-click**") || one.name=="first-slot");
		}
		CHECK_EQUAL(int(std::count_if(provided.begin(), provided.end(), [&one](const Guide::Document& other) {return other.title==one.title;})), 1);
		Guide::Document found;
		CHECK(Guide::find(one.name, found) && found.title==one.title && Guide::find(one.title, found));
	}
}

TEST(guide, "questions and branches")
{
	GuideSandbox sandbox;
	WindowBench bench;
	Guide* pGuide = bench.pWindow->getGuide();
	GuideBubble* pBubble = pGuide->getBubble();
	const Guide::Document document = readGuide("{\"title\": \"Lesson\", \"steps\": ["
		"{\"text\": \"What do you want to work on?\", \"answers\": [{\"text\": \"Fills\", \"go_to\": \"fills\"}, {\"text\": \"Tempo\", \"go_to\": 4}, \"Nothing\"]},"
		"{\"text\": \"Bye\", \"go_to\": \"end\"},"
		"{\"id\": \"fills\", \"text\": \"The exercises of fills are here\", \"target\": {\"panel\": \"exercises\"}, \"go_to\": \"last\"},"
		"{\"text\": \"The tempo is set here\", \"target\": {\"object\": \"buttonMetronome\"}, \"advance\": \"next\"},"
		"{\"id\": \"last\", \"text\": \"How was it?\", \"input\": true, \"answers\": [{\"text\": \"Again\", \"go_to\": 1}]}]}");
	CHECK(document.hasBranches());
	CHECK_EQUAL(document.findStep("fills"), 2);
	CHECK_EQUAL(document.findStep("4"), 3);
	CHECK_EQUAL(document.findStep("end"), 5);
	CHECK_EQUAL(document.findStep("6"), -1);
	const QJsonObject json = document.toJson();
	Guide::Document copy;
	CHECK(Guide::Document::fromJson(json, copy).isEmpty() && copy.toJson()==json);
	CHECK_EQUAL(json["steps"][0]["answers"][1]["go_to"].toString().toStdString(), std::string("4"));

	QStringList answers;
	QObject::connect(pGuide, &Guide::signalAnswered, pGuide, [&answers](int step, const QString& answer, const QString& text) {answers << QString("%1:%2:%3").arg(step).arg(answer, text);});
	QString reason;
	QObject::connect(pGuide, &Guide::signalFinished, pGuide, [&reason](const QString& text) {reason = text;});
	pGuide->start(document);
	bench.wait(30);

	// A question: one button for each answer, no Next and no number of step
	CHECK_EQUAL(int(pBubble->getSide()), int(GuideBubble::CORNER));
	CHECK(pBubble->getContent().next.isEmpty() && pBubble->getContent().counter.isEmpty());
	CHECK(!pBubble->findChild<QPushButton*>("buttonGuideNext")->isVisible() && !pBubble->findChild<QLineEdit*>("editGuideAnswer")->isVisible());
	CHECK(findGuideAnswer(pGuide, "Fills") && findGuideAnswer(pGuide, "Tempo") && findGuideAnswer(pGuide, "Nothing"));

	// An answer goes to its step, by its id
	findGuideAnswer(pGuide, "Fills")->click();
	bench.wait(150);
	CHECK_EQUAL(pGuide->getStep(), 2);
	CHECK_EQUAL(answers.join("|").toStdString(), std::string("0:Fills:"));
	CHECK_EQUAL(int(pGuide->getPlace().shape), int(GuideTarget::PANEL));
	CHECK_EQUAL(pBubble->getContent().next.toStdString(), std::string("Next"));

	// Then the step goes where it says, and Back follows the way of the user
	pBubble->findChild<QPushButton*>("buttonGuideNext")->click();
	bench.wait(30);
	CHECK_EQUAL(pGuide->getStep(), 4);
	pBubble->findChild<QPushButton*>("buttonGuideBack")->click();
	CHECK_EQUAL(pGuide->getStep(), 2);
	pBubble->findChild<QPushButton*>("buttonGuideBack")->click();
	CHECK_EQUAL(pGuide->getStep(), 0);
	CHECK(pBubble->findChild<QPushButton*>("buttonGuideBack")->isHidden());

	// By its number
	findGuideAnswer(pGuide, "Tempo")->click();
	bench.wait(150);
	CHECK_EQUAL(pGuide->getStep(), 3);
	CHECK(pGuide->getPlace().isFound());
	pGuide->next();
	bench.wait(30);

	// A text typed by the user
	CHECK_EQUAL(pGuide->getStep(), 4);
	QLineEdit* pEdit = pBubble->findChild<QLineEdit*>("editGuideAnswer");
	CHECK(pEdit->isVisible() && findGuideAnswer(pGuide, "Again"));
	// The bubble which takes the keyboard still belongs to the window: it stays over it
	CHECK(pBubble->windowHandle() && pBubble->windowHandle()->transientParent()==bench.pWindow->windowHandle());
	pEdit->setText("  Too fast for me ");
	pBubble->findChild<QPushButton*>("buttonGuideSend")->click();
	CHECK_EQUAL(answers.last().toStdString(), std::string("4::Too fast for me"));
	CHECK(!pGuide->isRunning()); // After the last step
	CHECK_EQUAL(reason.toStdString(), std::string("done"));

	// An answer without go_to shows the following step, which ends the guide
	pGuide->start(document);
	bench.wait(30);
	findGuideAnswer(pGuide, "Nothing")->click();
	CHECK_EQUAL(pGuide->getStep(), 1);
	CHECK_EQUAL(pBubble->getContent().next.toStdString(), std::string("Done"));
	pGuide->next();
	CHECK(!pGuide->isRunning());

	// A loop: the answer comes back to the first step
	pGuide->start(document, 4);
	bench.wait(30);
	findGuideAnswer(pGuide, "Again")->click();
	CHECK_EQUAL(pGuide->getStep(), 0);
	pGuide->stop();
}

TEST(guide, "menus and windows that the user must answer")
{
	GuideSandbox sandbox;
	WindowBench bench;
	Guide* pGuide = bench.pWindow->getGuide();
	GuideBubble* pBubble = pGuide->getBubble();

	// The action of a menu which is closed: the menu to open is shown
	pGuide->start(readGuide("{\"title\": \"Export\", \"steps\": [{\"text\": \"Click here\", \"target\": {\"menu\": [\"File\", \"Export Everything\"]}}, {\"text\": \"Done\"}]}"));
	bench.wait(30);
	QMenuBar* pBar = bench.pWindow->menuBar();
	QMenu* pFile = bench.pWindow->findChild<QMenu*>("menuFile");
	CHECK(pGuide->getPlace().isFound() && pGuide->getPlace().pHost==bench.pWindow.get());
	const QRect inBar = pBar->actionGeometry(pFile->menuAction());
	CHECK(pGuide->getPlace().getBounds().contains(QRectF(pBar->mapTo(bench.pWindow.get(), inBar.topLeft()), inBar.size()).center()));

	// Open: the frame is on the action, in the menu, and the bubble beside the menu
	pFile->popup(bench.pWindow->mapToGlobal(QPoint(0, 30)));
	bench.wait(200);
	CHECK(pGuide->getPlace().pHost==pFile);
	QAction* pExport = bench.pWindow->findChild<QAction*>("actionExport");
	CHECK(pExport && pGuide->getPlace().getBounds().contains(QRectF(pFile->actionGeometry(pExport)).center()));
	CHECK(pGuide->getMarker() && pGuide->getMarker()->parentWidget()==pFile);
	CHECK_EQUAL(int(pBubble->getSide()), int(GuideBubble::RIGHT));
	CHECK(pBubble->isVisible() && !pBubble->frameGeometry().intersects(QRect(pFile->mapToGlobal(QPoint(0, 0)), pFile->size())));
	pressEscape(pFile); // Esc closes the menu first, not the guide
	pFile->hide();
	bench.wait(200);
	CHECK(pGuide->isRunning() && pGuide->getPlace().pHost==bench.pWindow.get());

	// An unknown menu
	pGuide->start(readGuide("{\"title\": \"Menu\", \"steps\": [{\"text\": \"Click here\", \"target\": {\"menu\": [\"File\", \"No such action\"]}}]}"));
	bench.wait(30);
	CHECK(pGuide->getPlace().isFound()); // The menu File is shown: the action may appear in it
	pGuide->start(readGuide("{\"title\": \"Menu\", \"steps\": [{\"text\": \"Click here\", \"target\": {\"menu\": [\"No such menu\"]}}]}"));
	bench.wait(700);
	CHECK(!pGuide->getPlace().isFound() && pBubble->getSide()==GuideBubble::CORNER);
	pGuide->stop();

	// The window of the settings is open: the guide works in it, and only in it
	bool bChecked = false;
	Test::isDialogExpected() = true;
	onNextWindow([&](QWidget* pDialog)
	{
		pGuide->start(readGuide("{\"title\": \"Settings\", \"steps\": ["
			"{\"text\": \"The button which closes\", \"target\": {\"text\": \"OK\"}, \"advance\": \"next\"},"
			"{\"text\": \"Hidden by the window\", \"target\": {\"object\": \"pushButtonRun\"}}]}"));
		bench.wait(100);
		CHECK(pGuide->getPlace().isFound() && pGuide->getPlace().pHost==pDialog);
		CHECK(pGuide->getMarker() && pGuide->getMarker()->parentWidget()==pDialog);
		CHECK(pBubble->isVisible() && pBubble->windowHandle()->transientParent()==pDialog->windowHandle());
		const QJsonObject targets = GuideTarget::list(pGuide->getContext(), QString());
		CHECK(targets["modal"].toBool() && !targets.contains("panels"));
		pGuide->next();
		bench.wait(700);
		CHECK(!pGuide->getPlace().isFound() && pBubble->getSide()==GuideBubble::CORNER);
		const QRect window(pDialog->mapToGlobal(QPoint(0, 0)), pDialog->size());
		const auto getBox = [pBubble]() {return pBubble->geometry().adjusted(16, 16, -16, -16);}; // Without the shadow
		CHECK(!window.intersects(getBox())); // Beside the window which is used: its buttons are in the corner
		for (const QRect& room : {QRect(window.topLeft()-QPoint(600, 20), window.bottomRight()+QPoint(20, 20)), QRect(window.topLeft()-QPoint(20, 20), window.bottomRight()+QPoint(200, 500)), QRect(window.topLeft()-QPoint(20, 500), window.bottomRight()+QPoint(200, 20))})
		{
			GuideBubble::setScreen(room);
			pGuide->refresh();
			bench.wait(700);
			CHECK(!window.intersects(getBox()) && room.contains(getBox()));
		}
		GuideBubble::setScreen(window.adjusted(-20, -20, 20, 20)); // No room: at its top, not on its buttons
		bench.wait(200);
		CHECK(window.contains(getBox().center()) && getBox().bottom()<window.center().y());
		GuideBubble::setScreen(QRect(0, 0, 1920, 1080));

		// A file window of the system is not where Qt believes: no bubble over it, and it comes back after it
		QDialog system(pDialog);
		system.setAttribute(Qt::WA_DontShowOnScreen);
		system.open();
		bench.wait(200);
		CHECK(QApplication::activeModalWidget()==&system && !pBubble->isVisible() && pGuide->isRunning());
		system.reject();
		bench.wait(200);
		CHECK(pBubble->isVisible());

		// Esc closes the guide and leaves the window
		pressEscape(pDialog);
		CHECK(!pGuide->isRunning() && pDialog->isVisible());
		bChecked = true;
	});
	bench.pWindow->findChild<QAction*>("actionSettings")->trigger();
	Test::isDialogExpected() = false;
	CHECK(bChecked);

	// Back in the main window
	pGuide->start(readGuide("{\"title\": \"Run\", \"steps\": [{\"text\": \"Start\", \"target\": {\"object\": \"pushButtonRun\"}}]}"));
	bench.wait(30);
	CHECK(pGuide->getPlace().isFound() && pGuide->getPlace().pHost==bench.pWindow.get());
	const QJsonObject targets = GuideTarget::list(pGuide->getContext(), QString());
	CHECK(!targets["modal"].toBool() && targets["panels"].toArray().size()>=8 && targets["menus"].toArray().size()==4);
	CHECK(!QJsonDocument(targets).toJson().contains("buttonGuide")); // The bubble is not a target
	CHECK(GuideTarget::list(pGuide->getContext(), "pad_settings")["objects"].toArray().size()>3);
	CHECK(GuideTarget::list(pGuide->getContext(), "unknown").isEmpty());
	pGuide->stop();
}

TEST(guide, "hits of the graph and notes of a score")
{
	GuideSandbox sandbox;
	ToolBench bench;
	Guide* pGuide = bench.pWindow->getGuide();
	const auto show = [&](const QJsonObject& target)
	{
		const QJsonObject state = bench.use("show_guide", QJsonObject{{"title", "Remark"}, {"steps", QJsonArray({QJsonObject{{"text", "Look at this"}, {"target", target}}})}});
		bench.wait(30);
		return state;
	};

	// Three hits of the snare, then one of a tom
	QPushButton* pRun = bench.pWindow->findChild<QPushButton*>("pushButtonRun");
	if (pRun->text()=="Start")
	{
		pRun->click();
		bench.wait(30);
	}
	for (int i=0; i<3; ++i)
	{
		bench.send(0x99, inputNote(Pad::SNARE), 100);
		bench.wait(150);
	}
	bench.send(0x99, inputNote(Pad::TOM1), 100);
	bench.wait(100);
	pRun->click();
	bench.wait(50);
	const QwtPlotCurve* pSnare = bench.getCurve("Snare");
	CHECK_EQUAL(int(pSnare->dataSize()), 3);
	const int first = int(pSnare->sample(0).x());
	const int last = int(pSnare->sample(2).x());
	const GraphSubWindow* pGraph = pGuide->getContext().pGraph;
	const QRectF graph(pGraph->mapTo(bench.pWindow.get(), QPoint(0, 0)), pGraph->size());

	// A part of the graph: a band over all the lanes
	CHECK(show(QJsonObject{{"graph", QJsonObject{{"from_ms", first-20}, {"to_ms", last+20}}}})["target_displayed"].toBool());
	CHECK_EQUAL(int(pGuide->getPlace().shape), int(GuideTarget::ZONE));
	CHECK(pGuide->getPlace().pHost==bench.pWindow.get());
	const QRectF zone = pGuide->getPlace().getBounds();
	CHECK(graph.contains(zone) && zone.width()>5 && zone.height()>0.5*graph.height());

	// The hits of some pads in it: one frame around them, and nothing on each hit
	CHECK(show(QJsonObject{{"graph", QJsonObject{{"from_ms", first-20}, {"to_ms", last+20}, {"pads", QJsonArray({"Snare"})}}}})["target_displayed"].toBool());
	CHECK_EQUAL(int(pGuide->getPlace().shape), int(GuideTarget::FRAME));
	CHECK_EQUAL(int(pGuide->getPlace().rects.size()), 1);
	const QRectF frame = pGuide->getPlace().getBounds();
	CHECK(zone.contains(frame.center()) && frame.height()<0.3*zone.height() && std::abs(frame.width()-zone.width())<2);

	// Some hits: a ring on each one which is displayed
	const QJsonArray points({QJsonObject{{"time_ms", first}, {"pad", "Snare"}}, QJsonObject{{"time_ms", last+5}, {"pad", "Snare"}}, QJsonObject{{"time_ms", first}, {"pad", "Tom 1"}}});
	CHECK(show(QJsonObject{{"graph", QJsonObject{{"points", points}}}})["target_displayed"].toBool());
	CHECK_EQUAL(int(pGuide->getPlace().shape), int(GuideTarget::RINGS));
	CHECK_EQUAL(int(pGuide->getPlace().rects.size()), 2); // The tom was not hit at this time
	CHECK(frame.adjusted(-6, -6, 6, 6).contains(pGuide->getPlace().rects[0].center()) && frame.adjusted(-6, -6, 6, 6).contains(pGuide->getPlace().rects[1].center()));
	CHECK(pGuide->getPlace().rects[0].center().x()<pGuide->getPlace().rects[1].center().x());
	const QJsonObject none = show(QJsonObject{{"graph", QJsonObject{{"points", QJsonArray({QJsonObject{{"time_ms", first+5000000}, {"pad", "Snare"}}})}}}});
	CHECK(!none["target_displayed"].toBool() && none["problem"].toString().contains("None of these points"));
	CHECK(bench.refuse("show_guide", QJsonObject{{"title", "A"}, {"steps", QJsonArray({QJsonObject{{"text", "a"}, {"target", QJsonObject{{"graph", QJsonObject{{"points", QJsonArray({QJsonObject{{"time_ms", 1}, {"pad", "Cowbell"}}})}}}}}}})}}).startsWith("Step 1: "));

	// The score of an exercise takes the place of the graph: the guide shows the graph again
	FakeAudioOutput::Installer installer;
	selectExercise(bench, 4);
	bench.wait(50);
	ScoreView* pView = bench.pWindow->findChild<ScoreView*>();
	CHECK(bench.pWindow->findChild<QPushButton*>("buttonScore")->isChecked());
	CHECK(show(QJsonObject{{"graph", QJsonObject{{"from_ms", first-20}, {"to_ms", last+20}}}})["target_displayed"].toBool());
	CHECK(!bench.pWindow->findChild<QPushButton*>("buttonScore")->isChecked());

	// Bars of the score: one frame, dark on the white page
	const QJsonObject bars = show(QJsonObject{{"score", QJsonObject{{"from_bar", 1}, {"to_bar", 2}}}});
	CHECK(bars["target_displayed"].toBool());
	CHECK(bench.pWindow->findChild<QPushButton*>("buttonScore")->isChecked());
	CHECK_EQUAL(int(pGuide->getPlace().shape), int(GuideTarget::FRAME));
	CHECK(pGuide->getPlace().bPaper && pGuide->getPlace().rects.size()==1);
	const auto toWindow = [&](const QRectF& rect) {return QRectF(pView->viewport()->mapTo(bench.pWindow.get(), rect.topLeft().toPoint()), rect.size());};
	CHECK(pGuide->getPlace().getBounds().adjusted(-2, -2, 2, 2).contains(toWindow(pView->getBarRect(0))) && pGuide->getPlace().getBounds().adjusted(-2, -2, 2, 2).contains(toWindow(pView->getBarRect(1))));
	CHECK(!pGuide->getPlace().getBounds().contains(toWindow(pView->getBarRect(2)).center()));
	CHECK(GuideMarker::getStyleColor("", true).lightness()<128 && GuideMarker::getStyleColor("error", true)!=GuideMarker::getStyleColor("", true));

	// Bars at the end of a line and at the beginning of the next one: one frame for each line
	CHECK(pView->getBarRect(1).bottom()<pView->getBarRect(2).top());
	CHECK(show(QJsonObject{{"score", QJsonObject{{"from_bar", 2}, {"to_bar", 3}}}})["target_displayed"].toBool());
	CHECK_EQUAL(int(pGuide->getPlace().shape), int(GuideTarget::FRAMES));
	CHECK(pGuide->getPlace().rects.size()==2 && pGuide->getPlace().rects[0].bottom()<pGuide->getPlace().rects[1].top());
	CHECK(pGuide->getPlace().rects[0].contains(toWindow(pView->getBarRect(1)).center()) && !pGuide->getPlace().rects[0].contains(toWindow(pView->getBarRect(0)).center()));

	// Notes which follow each other: one frame; notes here and there: a ring on each one
	CHECK(show(QJsonObject{{"score", QJsonObject{{"from_note", 0}, {"to_note", 3}}}})["target_displayed"].toBool());
	CHECK_EQUAL(int(pGuide->getPlace().shape), int(GuideTarget::FRAME));
	CHECK(pGuide->getPlace().rects.size()==1 && pGuide->getPlace().getBounds().contains(toWindow(pView->getNoteRect(2)).center()));
	CHECK(show(QJsonObject{{"score", QJsonObject{{"notes", QJsonArray({0, 3, 100000})}}}})["target_displayed"].toBool());
	CHECK_EQUAL(int(pGuide->getPlace().shape), int(GuideTarget::RINGS));
	CHECK_EQUAL(int(pGuide->getPlace().rects.size()), 2); // The last one does not exist
	CHECK(pGuide->getPlace().rects[1].contains(toWindow(pView->getNoteRect(3)).center()));
	const QJsonObject missing = show(QJsonObject{{"score", QJsonObject{{"from_bar", 5000}}}});
	CHECK(!missing["target_displayed"].toBool() && missing["problem"].toString().contains("These bars are not displayed"));

	// The score on the full screen: its notes are shown there, and what is in the main window behind it is not on the screen
	CHECK(bench.use("show_view", QJsonObject{{"full_screen", true}})["full_screen"].toBool());
	CHECK(show(QJsonObject{{"score", QJsonObject{{"notes", QJsonArray({QJsonValue(0)})}}}})["target_displayed"].toBool());
	CHECK(pGuide->getPlace().pHost==bench.pWindow->findChild<ScoreWindow*>());
	const QJsonObject behind = show(QJsonObject{{"panel", "metronome"}});
	CHECK(!behind["target_displayed"].toBool() && behind["problem"].toString().contains("full screen"));
	CHECK(!show(QJsonObject{{"text", "Settings"}})["target_displayed"].toBool());
	CHECK(!bench.use("show_view", QJsonObject{{"full_screen", false}})["full_screen"].toBool());
	CHECK(show(QJsonObject{{"panel", "metronome"}})["target_displayed"].toBool());
	bench.use("stop_guide");
}

TEST(guide, "tools of the assistant, saved guides and dropped files")
{
	GuideSandbox sandbox;
	ToolBench bench;
	Guide* pGuide = bench.pWindow->getGuide();
	GuideBubble* pBubble = pGuide->getBubble();

	// What exists, and what is refused
	const QJsonObject list = bench.use("list_guides");
	CHECK_EQUAL(int(list["provided"].toArray().size()), int(Guide::getProvided().size()));
	CHECK_EQUAL(list["provided"][0]["category"].toString().toStdString(), std::string("First steps"));
	const QJsonArray searched = bench.use("list_guides", QJsonObject{{"search", "double hits"}})["found"].toArray();
	CHECK(!searched.isEmpty() && searched[0]["name"].toString()=="double-hits" && !searched[0].toObject().contains("found_in_step"));
	CHECK(bench.use("list_guides", QJsonObject{{"search", "nothinglikethis"}})["found"].toArray().isEmpty());
	CHECK(list["saved"].toArray().isEmpty() && list["recent"].toArray().isEmpty() && !list.contains("displayed"));
	const int tourSteps = int(bench.use("list_guides", QJsonObject{{"guide", "tour"}})["steps"].toArray().size());
	CHECK(tourSteps>6);
	CHECK(bench.refuse("list_guides", QJsonObject{{"guide", "unknown"}}).contains("no guide"));
	CHECK(bench.refuse("show_guide", QJsonObject{{"guide", "unknown"}}).contains("list_guides"));
	CHECK(bench.refuse("show_guide", QJsonObject{{"title", "A"}}).contains("1 to 40 steps"));
	CHECK(bench.refuse("show_guide", QJsonObject{{"guide", "tour"}, {"step", tourSteps+1}}).contains(QString("%1 steps").arg(tourSteps)));
	CHECK(bench.refuse("show_guide", QJsonObject{{"title", "A"}, {"steps", QJsonArray({QJsonObject{{"text", "a"}, {"target", QJsonObject{{"unknown", 1}}}}})}}).startsWith("Step 1: "));
	CHECK(bench.refuse("take_screenshot", QJsonObject{{"part", "guide"}}).contains("show_guide"));
	CHECK(bench.refuse("list_guide_targets", QJsonObject{{"in", "unknown"}}).contains("not a panel"));
	CHECK(!bench.use("get_state").contains("guide"));
	CHECK(!bench.use("stop_guide")["stopped"].toBool());
	const QJsonObject targets = bench.use("list_guide_targets");
	CHECK(targets["panels"].toArray().size()>=8 && targets["objects"].toArray().size()>10 && targets["menus"][3]["actions"].toArray().contains("Recent Guides"));

	// A provided guide, from one of its steps
	const QJsonObject tour = bench.use("show_guide", QJsonObject{{"guide", "tour"}, {"step", 2}});
	CHECK_EQUAL(tour["guide"].toString().toStdString(), std::string("A tour of the window"));
	CHECK(tour["step"].toInt()==2 && tour["steps"].toInt()==tourSteps && tour["target_displayed"].toBool() && !tour.contains("problem"));
	CHECK(bench.use("take_screenshot", QJsonObject{{"part", "guide"}})["width"].toInt()>0);
	CHECK_EQUAL(bench.use("get_state")["guide"]["step"].toInt(), 2);
	CHECK_EQUAL(bench.use("list_guides")["displayed"]["guide"].toString().toStdString(), std::string("A tour of the window"));

	// A question of a teacher, with four short answers side by side; the assistant waits for the answer
	const int before = bench.use("get_state")["last_event"].toInt();
	const QJsonArray steps({
		QJsonObject{{"title", "Your fills"}, {"text", "Which one is **the hardest**?"}, {"style", "info"},
			{"answers", QJsonArray({QJsonObject{{"text", "A"}, {"go_to", "a"}}, "B", QJsonObject{{"text", "C"}, {"go_to", "c"}}, "D"})}},
		QJsonObject{{"text", "B or D"}, {"go_to", "end"}},
		QJsonObject{{"id", "a"}, {"text", "A"}, {"go_to", "end"}},
		QJsonObject{{"id", "c"}, {"text", "The metronome helps for this one"}, {"target", QJsonObject{{"object", "buttonMetronome"}}}, {"style", "success"}, {"advance", "next"}}});
	const QJsonObject lesson = bench.use("show_guide", QJsonObject{{"title", "Lesson"}, {"steps", steps}});
	bench.wait(30);
	CHECK(lesson["step"].toInt()==1 && !lesson["target_displayed"].toBool() && !lesson.contains("problem"));
	const QList<QPushButton*> buttons = pBubble->findChildren<QPushButton*>("buttonGuideAnswer");
	CHECK_EQUAL(int(buttons.size()), 4);
	CHECK(buttons[0]->y()==buttons[3]->y() && buttons[0]->x()<buttons[1]->x() && buttons[2]->x()<buttons[3]->x());
	CHECK(pBubble->findChild<QLabel*>("labelGuideText")->text().contains("<b>the hardest</b>"));
	QTimer::singleShot(250, qApp, [pGuide]() {findGuideAnswer(pGuide, "C")->click();});
	const QJsonObject answered = bench.use("wait_for", QJsonObject{{"events", QJsonArray({"guide_answered"})}, {"after", before}});
	CHECK_EQUAL(answered["events"][0]["answer"].toString().toStdString(), std::string("C"));
	CHECK(answered["events"][0]["step"].toInt()==1 && answered["events"][0]["guide"].toString()=="Lesson");
	bench.wait(150);
	CHECK(bench.use("get_state")["guide"]["step"].toInt()==4 && bench.use("get_state")["guide"]["target_displayed"].toBool());
	CHECK(bench.use("stop_guide")["stopped"].toBool());
	QStringList events;
	for (const QJsonValue& event : bench.use("wait_for", QJsonObject{{"after", before}, {"timeout_s", 0}})["events"].toArray())
	{
		events << event["event"].toString()+(event.toObject().contains("reason") ? " "+event["reason"].toString() : " "+QString::number(event["step"].toInt()));
	}
	CHECK_EQUAL(events.join(", ").toStdString(), std::string("guide_finished replaced, guide_step 1, guide_answered 1, guide_step 4, guide_finished stopped"));

	// Six long answers: one under the other; a seventh is refused
	QJsonArray choices;
	for (int i=0; i<6; ++i)
	{
		choices.append(QString("The choice number %1 of this long list").arg(i+1));
	}
	bench.use("show_guide", QJsonObject{{"title", "Choices"}, {"steps", QJsonArray({QJsonObject{{"text", "Choose"}, {"answers", choices}}})}});
	bench.wait(30);
	const QList<QPushButton*> lines = pBubble->findChildren<QPushButton*>("buttonGuideAnswer");
	CHECK_EQUAL(int(lines.size()), 6);
	CHECK(lines[0]->x()==lines[5]->x() && lines[0]->y()<lines[1]->y() && lines[4]->y()<lines[5]->y() && lines[0]->width()==lines[5]->width());
	const QRect window(bench.pWindow->mapToGlobal(QPoint(0, 0)), bench.pWindow->size());
	CHECK(window.contains(pBubble->frameGeometry()));
	choices.append("One more");
	CHECK(bench.refuse("show_guide", QJsonObject{{"title", "Choices"}, {"steps", QJsonArray({QJsonObject{{"text", "Choose"}, {"answers", choices}}})}}).contains("1 to 6"));
	bench.use("show_guide", QJsonObject{{"title", "Choices"}, {"steps", QJsonArray({QJsonObject{{"text", "Choose"}, {"answers", QJsonArray({"Yes", "No"})}, {"answers_as_list", true}}})}});
	bench.wait(30);
	const QList<QPushButton*> two = pBubble->findChildren<QPushButton*>("buttonGuideAnswer");
	CHECK(two.size()==2 && two[0]->x()==two[1]->x() && two[0]->y()<two[1]->y());
	findGuideAnswer(pGuide, "No")->click(); // The only step: the guide is done
	CHECK(!pGuide->isRunning());

	// A guide kept for the user: in its folder, in the list and in the menu
	const QJsonObject saved = bench.use("save_guide", QJsonObject{{"title", "My Kit: the Ride!"}, {"description", "Where the ride is set"}, {"steps", QJsonArray({QJsonObject{{"text", "Here"}, {"target", QJsonObject{{"panel", "pad_settings"}}}}})}});
	CHECK_EQUAL(saved["saved"].toString().toStdString(), std::string("my-kit-the-ride"));
	CHECK(QFile::exists(sandbox.dir.filePath("my-kit-the-ride.guide.json")));
	bench.use("save_guide", QJsonObject{{"title", "My Kit: the Ride!"}, {"steps", QJsonArray({QJsonObject{{"text", "Here"}}, QJsonObject{{"text", "There"}}})}}); // Replaced
	CHECK(bench.refuse("save_guide", QJsonObject{{"title", "!!!"}, {"steps", QJsonArray({QJsonObject{{"text", "Here"}}})}}).contains("letters or digits"));
	const QJsonArray kept = bench.use("list_guides")["saved"].toArray();
	CHECK_EQUAL(int(kept.size()), 1);
	CHECK(kept[0]["name"].toString()=="my-kit-the-ride" && kept[0]["steps"].toInt()==2);
	CHECK_EQUAL(bench.use("show_guide", QJsonObject{{"guide", "my-kit-the-ride"}})["guide"].toString().toStdString(), std::string("My Kit: the Ride!"));
	bench.use("stop_guide");
	QMenu* pGuides = bench.pWindow->findChild<QMenu*>("menuGuides");
	emit pGuides->aboutToShow();
	CHECK_EQUAL(pGuides->actions().last()->text().toStdString(), std::string("My Kit: the Ride!"));
	CHECK_EQUAL(int(Guide::getRecent().size()), 4);

	// While the user must answer a window, a guide is shown but nothing is saved
	bool bChecked = false;
	Test::isDialogExpected() = true;
	onNextWindow([&](QWidget* pDialog)
	{
		const QJsonObject inWindow = bench.use("show_guide", QJsonObject{{"title", "Window"}, {"steps", QJsonArray({QJsonObject{{"text", "Close with this button"}, {"target", QJsonObject{{"text", "Cancel"}}}}})}});
		bench.wait(50);
		CHECK(inWindow["target_displayed"].toBool() && pGuide->getPlace().pHost==pDialog);
		CHECK(bench.use("list_guide_targets")["modal"].toBool());
		CHECK(bench.use("take_screenshot", QJsonObject{{"part", "guide"}})["width"].toInt()>0);
		CHECK(!bench.refuse("save_guide", QJsonObject{{"title", "Other"}, {"steps", QJsonArray({QJsonObject{{"text", "Here"}}})}}).isEmpty());
		bench.use("stop_guide");
		bChecked = true;
	});
	bench.pWindow->findChild<QAction*>("actionSettings")->trigger();
	CHECK(bChecked);

	// A file of guide dropped on the window is shown at once, and it is not copied
	const QTemporaryDir dir;
	const auto write = [&dir](const QString& name, const QByteArray& content)
	{
		QFile file(dir.filePath(name));
		CHECK(file.open(QIODevice::WriteOnly));
		file.write(content);
		return file.fileName();
	};
	const auto drop = [&bench](const QStringList& paths)
	{
		QMimeData data;
		QList<QUrl> urls;
		for (const QString& path : paths)
		{
			urls << QUrl::fromLocalFile(path);
		}
		data.setUrls(urls);
		QDragEnterEvent enter(QPoint(10, 10), Qt::CopyAction|Qt::MoveAction, &data, Qt::LeftButton, Qt::NoModifier);
		enter.ignore();
		QApplication::sendEvent(bench.pWindow.get(), &enter);
		if (enter.isAccepted())
		{
			QDropEvent event(QPointF(10, 10), Qt::CopyAction|Qt::MoveAction, &data, Qt::LeftButton, Qt::NoModifier);
			QApplication::sendEvent(bench.pWindow.get(), &event);
		}
		return enter.isAccepted();
	};
	Guide::Document tourDocument;
	CHECK(Guide::find("flams", tourDocument));
	tourDocument.title = "Dropped guide";
	const QString path = write("from-a-friend.guide.json", QJsonDocument(tourDocument.toJson()).toJson());
	Guide::Document read;
	CHECK(Guide::isGuideFile(path) && !Guide::isGuideFile(dir.filePath("guide.json")) && Guide::read(path, read).isEmpty() && read.steps.size()==tourDocument.steps.size());
	CHECK(!drop({write("notes.txt", "text")}));
	CHECK(drop({write("notes.txt", "text"), path}));
	bench.wait(100);
	CHECK(pGuide->isRunning());
	CHECK_EQUAL(pGuide->getDocument().title.toStdString(), std::string("Dropped guide"));
	CHECK_EQUAL(pGuide->getStep(), 0);
	CHECK_EQUAL(bench.use("list_guides")["saved"].toArray().size(), 1);
	CHECK_EQUAL(Guide::getRecent().front().title.toStdString(), std::string("Dropped guide"));
	pGuide->stop();

	// A file which is not a guide: a message tells why, and nothing is shown
	QString message;
	for (const QString& wrong : {write("empty.guide.json", "{\"title\": \"Nothing\"}"), write("text.guide.json", "not json")})
	{
		onNextWindow([&message](QWidget* pDialog) {message = static_cast<QMessageBox*>(pDialog)->text();});
		CHECK(drop({wrong}));
		bench.wait(400);
		CHECK(message.contains("is not a guide") && !pGuide->isRunning());
		message.clear();
	}
	Test::isDialogExpected() = false;
	CHECK(!Guide::read(dir.filePath("missing.guide.json"), read).isEmpty());
}

TEST(guide, "a double click, Esc before the shortcuts and a line far in a long list")
{
	GuideSandbox sandbox;
	WindowBench bench;
	Guide* pGuide = bench.pWindow->getGuide();

	// The second click of a double click does not skip the following step, whose target is not there yet
	pGuide->start(readGuide("{\"title\": \"Clicks\", \"steps\": [{\"text\": \"Open the flams\", \"target\": {\"text\": \"Flams\"}},"
		"{\"text\": \"Then this\", \"target\": {\"object\": \"buttonWhichComesLater\"}}, {\"text\": \"The end\"}]}"));
	bench.wait(200);
	CHECK(pGuide->getPlace().isFound());
	const QPointF tab = pGuide->getPlace().getBounds().center();
	QWidget* pHost = pGuide->getPlace().pHost;
	clickInGuide(pHost, tab);
	CHECK_EQUAL(pGuide->getStep(), 1);
	clickInGuide(pHost, tab);
	CHECK_EQUAL(pGuide->getStep(), 1);
	CHECK(!pGuide->getPlace().isFound());

	// Esc closes the guide before a shortcut of the window does something else: the key is asked as a key, then it closes the guide
	QKeyEvent override(QEvent::ShortcutOverride, Qt::Key_Escape, Qt::NoModifier);
	override.ignore();
	QApplication::sendEvent(bench.pWindow.get(), &override);
	CHECK(override.isAccepted() && pGuide->isRunning());
	pressEscape(bench.pWindow.get());
	CHECK(!pGuide->isRunning());
	QKeyEvent other(QEvent::ShortcutOverride, Qt::Key_Escape, Qt::NoModifier);
	other.ignore();
	QApplication::sendEvent(bench.pWindow.get(), &other);
	CHECK(!other.isAccepted()); // Without a guide, the key is the one of the window

	// A line far in a long list is found, shown and framed
	QListWidget* pList = new QListWidget(bench.pWindow.get());
	pList->setObjectName("listGuideLong");
	pList->setGeometry(10, 60, 220, 200);
	pList->setUniformItemSizes(true);
	for (int i=0; i<15000; ++i)
	{
		pList->addItem(QString("Line %1").arg(i));
	}
	pList->show();
	pList->raise();
	bench.wait(50);
	pGuide->start(readGuide("{\"title\": \"Far\", \"steps\": [{\"text\": \"Here\", \"target\": {\"item\": \"Line 14000\", \"in\": \"listGuideLong\"}}]}"));
	bench.wait(300);
	CHECK(pGuide->getPlace().isFound());
	CHECK_EQUAL(pGuide->getPlace().error.toStdString(), std::string());
	CHECK(pList->visualItemRect(pList->item(14000)).intersects(pList->viewport()->rect()));

	// The checks of the guide do not read the whole list again and again: a line which is not there is looked for again one second later
	const GuideTarget::Context context = pGuide->getContext();
	const QJsonObject absent{{"item", "Line which comes later"}, {"in", "listGuideLong"}};
	CHECK(!GuideTarget::find(context, absent, false).isFound());
	pList->insertItem(14001, "Line which comes later");
	CHECK(!GuideTarget::find(context, absent, false).isFound());
	bench.wait(1100);
	CHECK(GuideTarget::find(context, absent, false).isFound());
	// And a line which was found is not kept when its text changes
	pList->item(14001)->setText("Another text");
	CHECK(!GuideTarget::find(context, absent, false).isFound());
	CHECK(pGuide->getPlace().isFound());
	pGuide->stop();

	// The id of a step is not a number, and two steps or two answers are not the same
	CHECK(!getGuideError("{\"title\": \"T\", \"steps\": [{\"text\": \"a\", \"id\": \"0\"}]}").isEmpty());
	CHECK(!getGuideError("{\"title\": \"T\", \"steps\": [{\"text\": \"a\", \"id\": \"x\"}, {\"text\": \"b\", \"id\": \"x\"}]}").isEmpty());
	CHECK(!getGuideError("{\"title\": \"T\", \"steps\": [{\"text\": \"a\", \"answers\": [\"Yes\", \"yes\"]}]}").isEmpty());
	CHECK(getGuideError("{\"title\": \"T\", \"steps\": [{\"text\": \"a\", \"id\": \"x\", \"answers\": [\"Yes\", \"No\"]}]}").isEmpty());
}

/**
 * The button which only shows where to play, and the drums of the score.
 */
TEST(music, "a score can be followed without a result, and its drums are heard")
{
	const auto clean = []()
	{
		for (const char* pKey : {"ExerciseFollowing", "ExerciseDrums", "ExerciseDrumsVolume", "ExerciseTempoLadder", "TrainingSongs/Sounds"}) {QSettings().remove(pKey);}
	};
	clean();
	{
		ToolBench bench;
		const ExercisePlayer& rPlayer = bench.rExercises.getPlayer();
		QPushButton* pPlay = bench.pWindow->findChild<QPushButton*>("buttonPlayExercise");
		QMenu* pMenuPlay = bench.pWindow->findChild<QMenu*>("menuPlay");
		QToolButton* pDrums = bench.pWindow->findChild<QToolButton*>("buttonHearDrums");
		QSlider* pVolume = bench.pWindow->findChild<QSlider*>("sliderDrumsVolume");
		QToolButton* pLadder = bench.pWindow->findChild<QToolButton*>("buttonTempoLadder");
		const QLabel* pWarning = bench.pWindow->findChild<QLabel*>("labelDrumsWarning");
		const QLabel* pResult = bench.pWindow->findChild<QLabel*>("labelResult");
		CHECK(pPlay && pMenuPlay && pDrums && pVolume && pLadder && pWarning && pResult);
		CHECK(!bench.getValue("exercises.follow_score").toBool() && !bench.getValue("exercises.hear_drums").toBool());
		CHECK_EQUAL(bench.getValue("exercises.drums_volume").toInt(), 80);
		CHECK_EQUAL(bench.getValue("exercises.drum_sounds").toString().toStdString(), std::string("yarg"));
		const QJsonArray names = bench.use("list_exercises")["exercises"].toArray();
		bench.use("open_exercise", QJsonObject{{"name", names[1]}});
		const std::string follow = "Follow the Score";
		CHECK_EQUAL(pPlay->text().toStdString(), std::string("Play the Exercise"));

		// The sounds of YARG are not on this computer: the simple ones are heard, and the user is told
		CHECK(!rPlayer.hasDrumSamples() && !pVolume->isEnabled());

		// Their solo in the mixer is enough, also in the middle of an exercise: the sounds are read, and the button does not change
		bench.use("play_exercise", QJsonObject{{"follow", true}});
		CHECK(rPlayer.isPlaying() && rPlayer.getDrumsVolume()==0);
		bench.pWindow->findChild<SoundMixer*>()->setSolo(SoundMixer::SCORE, true);
		for (int i=0; i<200 && !rPlayer.hasDrumSamples(); ++i) {bench.wait(20);}
		CHECK(rPlayer.hasDrumSamples() && rPlayer.getDrumsVolume()>0 && !pDrums->isChecked());
		bench.pWindow->findChild<SoundMixer*>()->setSolo(SoundMixer::SCORE, false);
		CHECK(rPlayer.getDrumsVolume()==0);
		bench.use("stop_exercise", QJsonObject());
		pDrums->click();
		for (int i=0; i<200 && !rPlayer.hasDrumSamples(); ++i) {bench.wait(20);}
		CHECK(rPlayer.hasDrumSamples() && pVolume->isEnabled());
		CHECK(!pWarning->isHidden() && pWarning->text().contains("YARG are not found") && pWarning->text().contains("simple sounds"));
		CHECK(std::abs(rPlayer.getDrumsVolume()-0.64)<1e-6);
		QMenu* pSounds = bench.pWindow->findChild<QMenu*>("menuDrumSounds");
		CHECK(pSounds && pDrums->menu()->actions().contains(pSounds->menuAction()));
		CHECK(pSounds->findChild<QAction*>("actionSoundsYarg")->isChecked() && pSounds->findChild<QAction*>("actionSoundsShowYarg")->isVisible());
		{
			// A file is added to the folder of the user, which is chosen again or not
			const QTemporaryDir dir;
			DrumSoundsMenu& rMenu = *bench.rExercises.getSoundsMenu();
			const auto addSound = [&dir](const QString& name)
			{
				QFile file(dir.filePath(name));
				CHECK(file.open(QIODevice::WriteOnly));
				file.write(OpusFile::write(std::vector<float>(9600, 0.1f), 64000, ""));
			};
			const auto waitCount = [&](int count)
			{
				for (int i=0; i<200 && rMenu.getSounds().fileCount!=count; ++i) {bench.wait(20);}
				CHECK_EQUAL(rMenu.getSounds().fileCount, count);
			};
			addSound("kick.opus");
			rMenu.setSounds(dir.path());
			waitCount(1);
			addSound("snare.opus");
			rMenu.setSounds(dir.path());
			waitCount(2);
			addSound("hihat open.opus");
			rMenu.load();
			waitCount(3);

			// While a score is played, a volume of the mixer does not read the sounds again: the ones of a plugin would be recorded
			bench.use("play_exercise", QJsonObject{{"follow", true}});
			CHECK(rPlayer.isPlaying());
			addSound("crash.opus");
			SoundMixer* pMixer = bench.pWindow->findChild<SoundMixer*>();
			pMixer->setLine(SoundMixer::GUITAR, SoundMixer::Line{-3, false, SoundMixer::SAME});
			pMixer->setLine(SoundMixer::GUITAR, SoundMixer::Line{0, false, SoundMixer::SAME});
			bench.wait(300);
			CHECK_EQUAL(rMenu.getSounds().fileCount, 3);
			bench.use("stop_exercise", QJsonObject());
			rMenu.load();
			waitCount(4);
		}
		pSounds->findChild<QAction*>("actionSoundsSimple")->trigger();
		for (int i=0; i<200 && rPlayer.hasDrumSamples() && bench.rExercises.getSoundsMenu()->getSounds().source!=Songs::ExerciseSounds::SIMPLE; ++i) {bench.wait(20);}
		CHECK(pWarning->isHidden());
		CHECK(pSounds->findChild<QAction*>("actionSoundsSimple")->isChecked() && !pSounds->findChild<QAction*>("actionSoundsShowYarg")->isVisible());
		CHECK_EQUAL(bench.getValue("exercises.drum_sounds").toString().toStdString(), std::string("simple"));
		CHECK(bench.use("change_settings", QJsonObject{{"changes", QJsonObject{{"exercises.drum_sounds", "user"}}}, {"reason", "Test"}})["display_and_metronome"].toString().contains("Only the user"));
		CHECK_EQUAL(bench.getValue("exercises.drum_sounds").toString().toStdString(), std::string("simple"));
		CHECK(!bench.refuse("change_settings", QJsonObject{{"changes", QJsonObject{{"exercises.drum_sounds", "other"}}}, {"reason", "Test"}}).isEmpty());

		// The menu beside the button starts it, and the button keeps it. The drum kit is already started
		bench.use("change_settings", QJsonObject{{"changes", QJsonObject{{"exercises.drums_volume", 50}}}, {"reason", "Test"}});
		CHECK_EQUAL(pVolume->value(), 50);
		CHECK(rPlayer.isEngineRunning());
		emit pMenuPlay->aboutToShow();
		CHECK(pMenuPlay->defaultAction()==pMenuPlay->findChild<QAction*>("actionPlayHere"));
		QAction* pFollow = pMenuPlay->findChild<QAction*>("actionFollowScore");
		CHECK(pFollow->text().startsWith(QString::fromStdString(follow)) && pFollow->isEnabled());
		CHECK(!bench.rExercises.isScreenAwake());
		pFollow->trigger();
		CHECK(rPlayer.isPlaying() && rPlayer.isFollowed() && !rPlayer.isCompared());
		CHECK(bench.rExercises.isScreenAwake());
		CHECK(pResult->text().contains("nothing is checked"));
		CHECK(bench.use("get_state")["exercise_state"].toString().contains("followed"));
		pPlay->click();
		CHECK(!rPlayer.isPlaying() && !bench.rExercises.isScreenAwake());
		CHECK_EQUAL(pPlay->text().toStdString(), follow);
		CHECK(!pLadder->isEnabled());
		CHECK(!bench.pWindow->findChild<ScoreView*>()->isReportVisible());
		CHECK(bench.getValue("exercises.follow_score").toBool());
		emit pMenuPlay->aboutToShow();
		CHECK(pMenuPlay->defaultAction()==pFollow);

		// Until its end: no result, no report, nothing in the statistics, and the tempo does not rise
		bench.rExercises.setTempoLadder(true);
		const int attempts = bench.use("get_statistics")["days"].toArray().size();
		QJsonObject played = bench.use("play_exercise", QJsonObject{{"tempo", 300}, {"times", 1}, {"first_bar", 1}});
		CHECK(played["playing"].toBool() && played["followed"].toBool() && !played["hits_compared"].toBool() && !played["tempo_ladder"].toBool());
		FakeAudioOutput::pInstance.load()->play(48000, PortMidiLibrary::now()-2000000LL);
		bench.send(0x99, 38, 100);
		for (int i=0; i<200 && rPlayer.isPlaying(); ++i) {bench.wait(20);}
		CHECK(!rPlayer.isPlaying() && rPlayer.getState()==ExercisePlayer::READY);
		const QJsonObject event = bench.use("wait_for", QJsonObject{{"events", QJsonArray{"exercise_finished"}}, {"after", played["last_event"]}, {"timeout_s", 5}})["events"][0].toObject();
		CHECK(event["followed"].toBool() && !event["hits_compared"].toBool(true));
		CHECK(!bench.rExercises.isLadderWaiting() && !bench.pWindow->findChild<ScoreView*>()->isReportVisible());
		CHECK_EQUAL(int(bench.use("get_statistics")["days"].toArray().size()), attempts);
		bench.rExercises.setTempoLadder(false);

		// Some bars, and the full screen: no panel hides the score between two times
		bench.pWindow->findChild<ScoreView*>()->setSelection(1, -1);
		CHECK_EQUAL(pPlay->text().toStdString(), std::string("Follow from Bar 2"));
		bench.pWindow->findChild<QAction*>("actionFullScreenScore")->trigger();
		QWidget* pFull = bench.pWindow->findChild<QWidget*>("scoreWindow");
		QPushButton* pFullPlay = pFull->findChild<QPushButton*>("buttonPlayFullScreen");
		CHECK(!pFull->findChild<ScoreView*>()->isReportVisible() && !pFullPlay->isHidden());
		CHECK_EQUAL(pFullPlay->text().toStdString(), std::string("Follow from Bar 2"));
		pFullPlay->click();
		CHECK(rPlayer.isPlaying() && rPlayer.isFollowed());
		pFullPlay->click();
		CHECK(!rPlayer.isPlaying() && !pFull->findChild<ScoreView*>()->isReportVisible());
		pFull->findChild<QPushButton*>("buttonLeaveFullScreen")->click();
		bench.pWindow->findChild<ScoreView*>()->setSelection(-1, -1);

		// The drum kit stops and starts: the clicks do not begin again, also when the metronome follows the midi clock of this drum kit. 48000 samples are one second
		for (const QString& clock : {QString::fromStdString(bench.pWindow->findChild<MidiDevicesWidget*>()->getMidiInString()), QString()})
		{
			bench.use("change_settings", QJsonObject{{"changes", QJsonObject{{"metronome.midi_clock", clock}}}, {"reason", "Test"}});
			CHECK(bench.getValue("metronome.midi_clock").toString()==clock);
			bench.use("play_exercise", QJsonObject{{"tempo", 60}, {"times", 1}});
			FakeAudioOutput* pOutput = FakeAudioOutput::pInstance.load();
			const int countLength = int(48000*rPlayer.getScore().getDuration(0, 60));
			pOutput->play(countLength+9600, PortMidiLibrary::now()-(long long)(countLength+9600)*1000000000LL/48000); // The first beat is at 0.1 s
			bench.wait(300); // Its beats are received
			CHECK_EQUAL(rPlayer.getPosition().count, 0);
			QPushButton* pRun = bench.pWindow->findChild<QPushButton*>("pushButtonRun");
			pRun->click();
			CHECK(!rPlayer.isEngineRunning() && rPlayer.isPlaying());
			int beats = 0;
			const QMetaObject::Connection connection = QObject::connect(bench.pWindow->findChild<Metronome*>(), &Metronome::signalBeat, [&beats]() {++beats;});
			pOutput->play(24000, PortMidiLibrary::now()-500000000LL); // No beat here: the next one is at 1 s
			bench.wait(200);
			CHECK_EQUAL(beats, 0);
			pRun->click();
			CHECK(rPlayer.isEngineRunning() && rPlayer.isPlaying());
			pOutput->play(9600, PortMidiLibrary::now()-200000000LL);
			bench.wait(200);
			CHECK_EQUAL(beats, 0);
			pOutput->play(19200, PortMidiLibrary::now()-400000000LL);
			bench.wait(200);
			CHECK_EQUAL(beats, 1); // On time
			QObject::disconnect(connection);
			bench.use("stop_exercise");
			bench.wait(50);
			CHECK_EQUAL(bench.pWindow->findChild<Metronome*>()->isClockMode(), !clock.isEmpty());
		}

		// The errors of an attempt are not displayed again after the score was followed, also the ones of some bars
		for (const bool bBars : {false, true})
		{
			QJsonObject arguments{{"tempo", 300}, {"times", 1}, {"follow", false}};
			if (bBars)
			{
				arguments["first_bar"] = 1;
			}
			bench.use("play_exercise", arguments);
			playExercise(bench);
			ScoreView* pView = bench.pWindow->findChild<ScoreView*>();
			CHECK(rPlayer.getState()==ExercisePlayer::FINISHED && rPlayer.getReport().all.right>0 && pView->isReportVisible());
			const int attemptCount = bench.use("get_statistics")["days"][0]["attempts"].toInt();
			for (int i=0; i<2; ++i)
			{
				pPlay->click();
				CHECK(rPlayer.isFollowed() && rPlayer.isPlaying() && rPlayer.getReport().all.count==0);
				pPlay->click();
				bench.wait(50);
				CHECK(rPlayer.getState()==ExercisePlayer::READY);
				CHECK_EQUAL(rPlayer.getReport().all.count, 0);
				CHECK(!pView->isReportVisible());
				CHECK(pView->getReportView()->getActions()->getCommands().state==ReportActions::Commands::OFF); // No pad chooses a button which is not seen
				CHECK(!bench.pWindow->findChild<QToolButton*>("buttonSaveResult")->isEnabled());
			}
			CHECK_EQUAL(bench.use("get_statistics")["days"][0]["attempts"].toInt(), attemptCount); // The attempt is still there
		}

		// The drum kit is stopped: the metronome of the user does not come back alone
		{
			Metronome* pMetronome = bench.pWindow->findChild<Metronome*>();
			QPushButton* pRun = bench.pWindow->findChild<QPushButton*>("pushButtonRun");
			for (const bool bStopped : {false, true})
			{
				pMetronome->setRunning(true);
				pPlay->click();
				CHECK(rPlayer.isFollowed() && rPlayer.isPlaying());
				if (bStopped)
				{
					pRun->click();
				}
				bench.rExercises.stop();
				bench.wait(50);
				CHECK_EQUAL(pMetronome->isRunning(), !bStopped);
				pMetronome->setRunning(false);
			}
			pRun->click();
			CHECK(rPlayer.isEngineRunning());
		}

		// The ladder needs a result, and begins at its own tempo
		{
			QSpinBox* pTempo = bench.pWindow->findChild<QSpinBox*>("spinBoxTempo");
			pTempo->setValue(222);
			played = bench.use("play_exercise", QJsonObject{{"tempo_ladder", true}});
			CHECK(!played["followed"].toBool() && played["tempo_ladder"].toBool());
			CHECK(pTempo->value()!=222);
			bench.use("stop_exercise");
			bench.rExercises.setTempoLadder(false);
			CHECK_EQUAL(pPlay->text().toStdString(), follow);
		}

		// An assistant can choose for one time, the button does not change
		played = bench.use("play_exercise", QJsonObject{{"tempo", 100}, {"follow", false}});
		CHECK(played["hits_compared"].toBool() && !played["followed"].toBool());
		bench.use("stop_exercise");
		CHECK_EQUAL(pPlay->text().toStdString(), follow);
	}
	{
		// The choices are kept
		WindowBench bench(QKeySequence(), false, false, true);
		CHECK_EQUAL(bench.pWindow->findChild<QSlider*>("sliderDrumsVolume")->value(), 50);
		CHECK(bench.pWindow->findChild<QToolButton*>("buttonHearDrums")->isChecked());
		CHECK_EQUAL(bench.pWindow->findChild<QPushButton*>("buttonPlayExercise")->text().toStdString(), std::string("Follow the Score"));
		CHECK(!bench.pWindow->findChild<QToolButton*>("buttonTempoLadder")->isEnabled());
	}
	clean();
}

/**
 * The music of a song behind its exercises: the option, the two volumes, and what an assistant sees.
 */
TEST(music, "the music of a song is an option of its exercises, with the volume of its drums")
{
	// Two songs with a short sound: the second one has no file for its drums
	const QTemporaryDir dir;
	const auto writeSound = [&](const QString& name)
	{
		QDir().mkpath(QFileInfo(dir.filePath(name)).path());
		QFile file(dir.filePath(name));
		CHECK(file.open(QIODevice::WriteOnly));
		const int SAMPLE_COUNT = 48000*20;
		QDataStream stream(&file);
		stream.setByteOrder(QDataStream::LittleEndian);
		file.write("RIFF");
		stream << quint32(36+SAMPLE_COUNT*2);
		file.write("WAVEfmt ");
		stream << quint32(16) << quint16(1) << quint16(1) << quint32(48000) << quint32(96000) << quint16(2) << quint16(16);
		file.write("data");
		stream << quint32(SAMPLE_COUNT*2);
		for (int i=0; i<SAMPLE_COUNT; ++i)
		{
			stream << qint16(i%96<48 ? 8000 : -8000);
		}
	};
	writeSound("first/song.wav");
	writeSound("first/drums.wav");
	writeSound("second/song.wav");
	SongReport first;
	first.result.song = "Mine - Band";
	first.songPath = dir.filePath("first");
	SongReport second;
	second.result.song = "Other - Band";
	second.songPath = dir.filePath("second");

	{
		ToolBench bench;
		const QWidget* pMusic = bench.pWindow->findChild<QWidget*>("buttonMusic");
		const QToolButton* pCheckBox = bench.pWindow->findChild<QToolButton*>("buttonMusic");
		const QSlider* pVolume = bench.pWindow->findChild<QSlider*>("sliderMusicVolume");
		const QSlider* pDrums = bench.pWindow->findChild<QSlider*>("sliderSongDrumsVolume");
		const ExercisePlayer& rPlayer = bench.rExercises.getPlayer();
		CHECK(pMusic && pCheckBox && pVolume && pDrums);
		CHECK(bench.getValue("exercises.music").toBool());
		CHECK_EQUAL(bench.getValue("exercises.music_volume").toInt(), 70);
		CHECK_EQUAL(bench.getValue("exercises.song_drums_volume").toInt(), 0);

		// An exercise of the pack has no song
		const QJsonArray names = bench.use("list_exercises")["exercises"].toArray();
		{
			// Without an exercise, the arrow beside Play does not propose the whole pack
			CHECK(!bench.rExercises.getCurrentNode());
			QMenu* pMenuPlay = bench.pWindow->findChild<QMenu*>("menuPlay");
			emit pMenuPlay->aboutToShow();
			CHECK(!pMenuPlay->findChild<QAction*>("actionPlayCurrentInYarg")->isEnabled());
		}
		bench.use("open_exercise", QJsonObject{{"name", names[1]}});
		CHECK(pMusic->isHidden());
		CHECK(!bench.use("get_state").contains("song_music"));
		const QString source = rPlayer.getScore().source;

		// An exercise made from a song knows the times of its bars in the song
		const int measureCount = FakeLilypond::read(FakeLilypond::getFiles().back()).getMeasureCount();
		const auto add = [&](const SongReport& report)
		{
			Score::Song song;
			song.id = SongPassage::getSongId(report);
			song.tempo = 100;
			for (int i=0; i<=measureCount; ++i)
			{
				song.times.push_back(1+2.4*i);
			}
			std::vector<int> ids;
			CHECK_EQUAL(bench.rExercises.addSong(report.result.song, QString(), {SongPassage::Exercise{"Bars", song.write()+"% "+report.result.song+"\n"+source, 100, 1}}, Exercises::Callback(), &ids).toStdString(), "");
			for (int i=0; i<200 && rPlayer.getScore().getSong().isEmpty(); ++i)
			{
				bench.wait(25); // It is drawn
			}
			CHECK_EQUAL(rPlayer.getScore().getSong().id.toStdString(), song.id.toStdString());
			CHECK_EQUAL(int(ids.size()), 1);
			return ids.empty() ? 0 : ids[0];
		};

		// Its sound files are not on this computer: the option tells it
		QDir(dir.path()).rename("first/song.wav", "first/song.later");
		const int firstId = add(first);
		const ExerciseTree* pTreeScores = bench.pWindow->findChild<ExerciseTree*>("treeScores");
		CHECK(!pTreeScores->hasSound(firstId));
		CHECK(pMusic->isVisibleTo(pMusic->window()));
		CHECK(!pCheckBox->isEnabled() && pCheckBox->toolTip().contains("not found"));
		CHECK(!pVolume->isEnabled() && pDrums->isHidden());
		QJsonObject state = bench.use("get_state")["song_music"].toObject();
		CHECK(!state["sound_files_found"].toBool() && !state["playing"].toBool());
		CHECK_EQUAL(state["tempo_of_the_song"].toDouble(), 100.);
		bench.use("play_exercise", QJsonObject{{"tempo", 100}, {"times", 1}});
		CHECK(rPlayer.isPlaying() && !rPlayer.isMusicPlaying());
		bench.use("stop_exercise");

		// The same controls are on the full screen
		QCheckBox* pFullMusic = nullptr;
		{
			bench.pWindow->findChild<QAction*>("actionFullScreenScore")->trigger();
			const QWidget* pFull = bench.pWindow->findChild<QWidget*>("scoreWindow");
			CHECK(pFull);
			pFullMusic = pFull ? pFull->findChild<QCheckBox*>("checkBoxMusicFullScreen") : nullptr;
			CHECK(pFullMusic && !pFullMusic->isEnabled() && !pFull->findChild<QWidget*>("widgetMusicFullScreen")->isHidden());
		}

		// They are found when the songs are known
		Songs* pSongs = bench.pWindow->findChild<Songs*>();
		pSongs->rememberSongPath(first);
		pSongs->rememberSongPath(second);
		emit pSongs->signalChanged();
		CHECK(!pTreeScores->hasSound(firstId) && !pCheckBox->isEnabled()); // The place of the song is known, but not all its files are there yet
		CHECK(QDir(dir.path()).rename("first/song.later", "first/song.wav"));
		emit pSongs->signalChanged();
		CHECK(pCheckBox->isEnabled() && pCheckBox->isChecked());
		CHECK_EQUAL(bench.pWindow->findChild<QLabel*>("labelMusic")->text().toStdString(), std::string("Music of the song"));
		CHECK(pTreeScores->hasSound(firstId));
		CHECK(pTreeScores->findItem(firstId)->toolTip(0).contains("Played with the music of its song"));
		CHECK_EQUAL(bench.pWindow->findChild<ExerciseTree*>("treeExercises")->hasSound(bench.rExercises.getList().getExercises().front()->id), false);
		CHECK(QJsonDocument(bench.use("list_exercises")).toJson().contains("song_music"));
		CHECK(pVolume->isEnabled() && pDrums->isEnabled() && !pDrums->isHidden());
		{
			QWidget* pFull = bench.pWindow->findChild<QWidget*>("scoreWindow");
			QSlider* pFullVolume = pFull->findChild<QSlider*>("sliderMusicVolumeFullScreen");
			QSlider* pFullDrums = pFull->findChild<QSlider*>("sliderSongDrumsVolumeFullScreen");
			CHECK(pFullMusic->isEnabled() && pFullMusic->isChecked() && pFullVolume->isEnabled() && !pFullDrums->isHidden());
			CHECK_EQUAL(pFullVolume->value(), 70);
			pFullVolume->setValue(55);
			pFullDrums->setValue(20);
			CHECK_EQUAL(bench.getValue("exercises.music_volume").toInt(), 55);
			CHECK_EQUAL(bench.getValue("exercises.song_drums_volume").toInt(), 20);
			bench.pWindow->findChild<QSlider*>("sliderMusicVolume")->setValue(70);
			bench.pWindow->findChild<QSlider*>("sliderSongDrumsVolume")->setValue(0);
			CHECK(pFullVolume->value()==70 && pFullDrums->value()==0);
			pFullMusic->setChecked(false);
			CHECK(!pCheckBox->isChecked() && !pFullVolume->isEnabled());
			pFullMusic->setChecked(true);
			CHECK(pCheckBox->isChecked());

			// On a small screen the buttons keep their size: the title is left out
			QWidget* pBar = pFull->findChild<QWidget*>("barFullScreen");
			const QLabel* pTitle = pFull->findChild<QLabel*>("labelTitleFullScreen");
			pFull->showNormal();
			pBar->show();
			pFull->resize(4000, 700);
			bench.wait(50);
			CHECK(!pTitle->text().isEmpty());
			const int enough = pBar->minimumSizeHint().width(); // It depends on the font
			for (const int width : {enough, enough-20, enough})
			{
				pFull->resize(width, 700);
				bench.wait(50);
				CHECK_EQUAL(pBar->width(), width);
				CHECK(pBar->minimumSizeHint().width()<=width);
				CHECK_EQUAL(pTitle->text().isEmpty(), width<enough);
			}
			pFull->findChild<QPushButton*>("buttonLeaveFullScreen")->click();
		}

		// The arrow beside Play: here or in YARG
		{
			QMenu* pMenuPlay = bench.pWindow->findChild<QMenu*>("menuPlay");
			emit pMenuPlay->aboutToShow();
			CHECK(pMenuPlay->findChild<QAction*>("actionPlayHere")->isEnabled() && pMenuPlay->findChild<QAction*>("actionPlayCurrentInYarg")->isEnabled());
		}
		CHECK_EQUAL(pVolume->value(), 70);
		CHECK_EQUAL(pDrums->value(), 0);
		state = bench.use("get_state")["song_music"].toObject();
		CHECK(state["sound_files_found"].toBool() && state["drums_in_their_own_files"].toBool() && !state["playing"].toBool());

		// It is played with the exercise. Everything can change while playing
		bench.use("play_exercise", QJsonObject{{"tempo", 80}, {"times", 1}});
		CHECK(rPlayer.isPlaying() && rPlayer.isMusicPlaying());
		CHECK(bench.use("get_state")["song_music"].toObject()["playing"].toBool());
		CHECK(pCheckBox->isEnabled() && pVolume->isEnabled() && pDrums->isEnabled());
		bench.pWindow->findChild<QToolButton*>("buttonMusic")->click();
		CHECK(rPlayer.isPlaying() && !rPlayer.isMusicPlaying() && !bench.getValue("exercises.music").toBool());
		bench.pWindow->findChild<QToolButton*>("buttonMusic")->click();
		CHECK(rPlayer.isPlaying() && rPlayer.isMusicPlaying() && bench.getValue("exercises.music").toBool());
		bench.use("stop_exercise");
		CHECK(!rPlayer.isMusicPlaying());
		CHECK(pCheckBox->isEnabled());
		bench.use("change_settings", QJsonObject{{"changes", QJsonObject{{"exercises.music_volume", 40}, {"exercises.song_drums_volume", 55}}}, {"reason", "Test"}});
		CHECK_EQUAL(pVolume->value(), 40);
		CHECK_EQUAL(pDrums->value(), 55);
		CHECK(!bench.refuse("change_settings", QJsonObject{{"changes", QJsonObject{{"exercises.music_volume", 150}}}, {"reason", "Test"}}).isEmpty());

		// A song with one sound file keeps its drums
		const int secondId = add(second);
		CHECK(secondId!=firstId);
		CHECK(pCheckBox->isEnabled());
		CHECK_EQUAL(bench.pWindow->findChild<QLabel*>("labelMusic")->text().toStdString(), std::string("Music of the song, with its drums"));
		CHECK(pCheckBox->toolTip().contains("can't be removed"));
		CHECK(pDrums->isHidden());
		CHECK(!bench.use("get_state")["song_music"].toObject()["drums_in_their_own_files"].toBool());

		// Without the option, the exercise is played as before
		bench.use("change_settings", QJsonObject{{"changes", QJsonObject{{"exercises.music", false}}}, {"reason", "Test"}});
		CHECK(!pCheckBox->isChecked() && !pVolume->isEnabled());
		bench.use("play_exercise", QJsonObject{{"tempo", 100}, {"times", 1}});
		CHECK(rPlayer.isPlaying() && !rPlayer.isMusicPlaying());
		bench.use("stop_exercise");
	}

	// The option and the volumes are kept
	WindowBench bench(QKeySequence(), false, false, true);
	CHECK(!bench.pWindow->findChild<QToolButton*>("buttonMusic")->isChecked());
	CHECK_EQUAL(bench.pWindow->findChild<QSlider*>("sliderMusicVolume")->value(), 40);
	CHECK_EQUAL(bench.pWindow->findChild<QSlider*>("sliderSongDrumsVolume")->value(), 55);
}

namespace
{
	/// The songs of two profiles of YARG
	SongHistory::Data createFamilyHistory()
	{
		FakeHistory history;
		history.today = QDate::currentDate();
		history.addSong("A", "Rock", 3, 120);
		history.addSong("B", "Rock", 3, 120);
		const auto add = [&history](const char* szProfile, const char* szName, const QString& song, int daysAgo, double percent)
		{
			SongHistory::Play& rPlay = history.addPlay(song, daysAgo, percent);
			rPlay.result.profile = szProfile;
			rPlay.result.profileName = szName;
		};
		add("1", "Alex", "A", 3, 80);
		add("1", "Alex", "B", 2, 70);
		add("2", "Sam", "A", 1, 92);
		add("1", "Alex", "A", 0, 88);
		return history.data;
	}

	int getSongCount(Songs& rSongs) {return int(rSongs.getHistory().getData().plays.size());}

	/// A song in the scores of YARG for each profile. @return Content of the file of the scores
	/// @param name The same one for all the profiles. Empty: "Name " and the profile
	QByteArray writeScores(const QString& directory, int day, const QStringList& profiles, const QString& name=QString())
	{
		{
			Scores scores(directory, true);
			for (const QString& profile : profiles)
			{
				scores.add(QDateTime(QDate(2026, 5, day), QTime(20, 0)), "Song "+profile, {"21, 4, 1000, 5, 90, 10, 0, 0, 0.9"});
				scores.setProfile(profile, name.isEmpty() ? "Name "+profile : name);
			}
		}
		QFile file(directory+"/scores/scores.db");
		CHECK(file.open(QIODevice::ReadOnly));
		return file.readAll();
	}

	/// File of Export Everything of another computer. @param statistics Empty if no exercise was played there
	QString writeExport(const QString& path, const QByteArray& scores, const QByteArray& statistics=QByteArray())
	{
		ZipWriter zip;
		const QDateTime now = QDateTime::currentDateTime();
		zip.add("Other.epd", "configuration", now);
		zip.add("Yarg/release/scores/scores.db", scores, now);
		if (!statistics.isEmpty())
		{
			zip.add("statistics.db", statistics, now);
		}
		QFile file(path);
		CHECK(file.open(QIODevice::WriteOnly) && file.write(zip.finish())>0);
		return path;
	}

	/// Two players of another computer, each one with a profile
	/// @param bSongs false: Tom has never played YARG
	QByteArray createFamilyStatistics(const QTemporaryDir& dir, const QString& name, bool bSongs=true)
	{
		Statistics statistics;
		CHECK_EQUAL(statistics.open(dir.filePath(name+"/statistics.db")).toStdString(), "");
		QSettings settings(dir.filePath(name+".ini"), QSettings::IniFormat);
		Players players(&settings, statistics);
		qint64 tom = 0;
		CHECK(players.rename(1, "Alex").isEmpty() && players.add("Tom", &tom).isEmpty());
		CHECK(players.setAllProfiles({{1, {{"a", "Name a"}}}, {tom, bSongs ? std::vector<Players::Profile>{{"t", "Name t"}} : std::vector<Players::Profile>()}}).isEmpty());
		return statistics.getContent(players.getExported({1, tom}));
	}

	void waitSongs(WindowBench& bench)
	{
		SongHistory& rHistory = bench.pWindow->findChild<Songs*>()->getHistory();
		QElapsedTimer timer;
		timer.start();
		while (timer.elapsed()<5000 && (!rHistory.isRead() || rHistory.isReading())) {bench.wait(10);}
	}
}

TEST(playerswindow, "several profiles of YARG: who are they? Then each one has their songs")
{
	const QTemporaryDir dir;
	YargListener::defaultDirectory = dir.path();
	ToolBench bench;
	Songs& rSongs = *bench.pWindow->findChild<Songs*>();
	Players& rPlayers = bench.rExercises.getPlayers();
	QToolButton* pButton = bench.pWindow->findChild<QToolButton*>("buttonPlayer");
	CHECK(pButton && !pButton->isVisible() && !bench.use("get_state").contains("player"));
	bench.use("get_players"); // YARG is read: nothing
	rSongs.getHistory().setData(createFamilyHistory());
	bench.wait(50);
	CHECK_EQUAL(getSongCount(rSongs), 4); // The only player has everything

	// Later: asked again the next time only
	ProfilesDlg* pDialog = bench.pWindow->findChild<ProfilesDlg*>();
	CHECK(pDialog && pDialog->isVisible() && !pDialog->isModal());
	CHECK_EQUAL(pDialog->findChild<QComboBox*>("comboBoxProfile0")->currentText().toStdString(), "Alex"); // The one who has played the most
	CHECK_EQUAL(pDialog->findChild<QComboBox*>("comboBoxProfile1")->currentText().toStdString(), "Sam");
	pDialog->findChild<QPushButton*>("buttonProfilesOk")->click();
	bench.wait(50);
	CHECK(!bench.pWindow->findChild<ProfilesDlg*>() && rPlayers.isQuestionAnswered());
	CHECK(rPlayers.isSeveral() && rPlayers.getCurrentName()=="Alex" && pButton->isVisible() && pButton->text()=="Alex");
	CHECK_EQUAL(getSongCount(rSongs), 3);
	CHECK_EQUAL(bench.use("get_state")["player"].toString().toStdString(), "Alex");

	// The menu of the button
	const qint64 sam = rPlayers.find("sam")->id;
	QMenu* pMenu = pButton->menu();
	emit pMenu->aboutToShow();
	CHECK(pMenu->findChild<QAction*>("actionPlayer1")->isChecked() && pMenu->findChild<QAction*>("actionPlayers"));
	pMenu->findChild<QAction*>(QString("actionPlayer%1").arg(sam))->trigger();
	CHECK(rPlayers.getCurrent()==sam && getSongCount(rSongs)==1 && pButton->text()=="Sam");
	emit pMenu->aboutToShow();
	pMenu->findChild<QAction*>("actionPlayer0")->trigger();
	CHECK(rPlayers.isGuest() && getSongCount(rSongs)==0 && pButton->text()=="Guest");

	// Tools
	QJsonObject players = bench.use("get_players");
	CHECK(players["current"]=="guest" && players["players"].toArray().size()==2 && players["players"][0]["songs_played"]==3 && players["yarg_profiles"][1]["player"]=="Sam");
	CHECK(bench.refuse("edit_players", QJsonObject{{"action", "select"}, {"player", "Tom"}}).contains("get_players"));
	bench.use("edit_players", QJsonObject{{"action", "select"}, {"player", "alex"}});
	CHECK_EQUAL(rPlayers.getCurrentName().toStdString(), "Alex");
	players = bench.use("edit_players", QJsonObject{{"action", "add"}, {"player", "Tom"}, {"picture", "robot"}});
	CHECK(players["players"].toArray().size()==3 && players["players"][2]["picture"]=="robot");
	CHECK(bench.refuse("edit_players", QJsonObject{{"action", "add"}, {"player", "TOM"}}).contains("already"));
	CHECK(bench.refuse("edit_players", QJsonObject{{"action", "change"}, {"player", "Tom"}, {"picture", "nothing"}}).contains("pictures"));
	CHECK(bench.refuse("edit_players", QJsonObject{{"action", "change"}, {"player", "Tom"}, {"profiles", QJsonArray{"Nobody"}}}).contains("Nobody"));
	players = bench.use("edit_players", QJsonObject{{"action", "change"}, {"player", "Tom"}, {"name", "Tim"}, {"profiles", QJsonArray{"Sam"}}});
	CHECK(players["players"][2]["name"]=="Tim" && players["players"][2]["songs_played"]==1 && players["players"][1]["songs_played"]==0);
	bench.use("edit_players", QJsonObject{{"action", "change"}, {"player", "Sam"}, {"profiles", QJsonArray{"Sam"}}});

	// The user must accept the removal
	CHECK(bench.refuse("edit_players", QJsonObject{{"action", "remove"}, {"player", "Tim"}}).contains("give_to"));
	bench.use("edit_players", QJsonObject{{"action", "remove"}, {"player", "Tim"}, {"give_to", "Alex"}});
	CHECK(rPlayers.find("Tim"));
	bench.answer(true);
	CHECK(!rPlayers.find("Tim") && rPlayers.getPlayers().size()==2 && getSongCount(rSongs)==3);

	// The ranking
	const QJsonObject ranking = bench.use("get_ranking");
	CHECK(ranking["players"][0]["player"]=="Alex" && ranking["players"][0]["points"]==4 && ranking["players"][0]["records_beaten"]==1 && ranking["players"][1]["points"]==1);
	CHECK(ranking["songs_of_several_players"][0]["best_results"][0]["player"]=="Sam" && ranking["songs_of_several_players"].toArray().size()==1);
	bench.use("show_view", QJsonObject{{"tab", "progress"}});
	bench.wait(50);
	CHECK_EQUAL(getSongCount(rSongs), 3);
	WeekWidget* pWeek = bench.pWindow->findChild<WeekWidget*>();
	QPushButton* pRanking = pWeek->findChild<QPushButton*>("buttonRanking");
	CHECK(pRanking->isVisibleTo(pWeek) && pWeek->getRankingWidget()->isHidden());
	pRanking->click();
	bench.wait(50);
	CHECK(pWeek->isRankingShown() && pWeek->getRankingWidget()->isVisible() && !pWeek->findChild<QLabel*>("labelWeekSongs")->isVisible());
	CHECK(pWeek->getRankingWidget()->findChild<QWidget*>("viewPodium") && pWeek->findChild<QPushButton*>("buttonPeriodMonth")->isVisible());
	QWidget* pComparison = pWeek->getRankingWidget()->findChild<QWidget*>("viewComparison");
	CHECK(pComparison && useMenu([&]() {clickOn(pComparison, QPoint(20, 12));}).contains("actionSongScore"));
	bench.use("edit_players", QJsonObject{{"action", "options"}, {"ranking", false}});
	bench.wait(50);
	CHECK(!pWeek->isRankingShown() && !pRanking->isVisibleTo(pWeek) && pWeek->findChild<QLabel*>("labelWeekSongs")->isVisible());
	CHECK(!bench.refuse("get_ranking").isEmpty());
}

TEST(playerswindow, "the exercises are counted for the player, and the slot and the hand of each one come back")
{
	ToolBench bench;
	Players& rPlayers = bench.rExercises.getPlayers();
	const Statistics& statistics = bench.rExercises.getStatistics();
	CHECK(rPlayers.rename(1, "Alex").isEmpty());
	qint64 sam = 0;
	CHECK(rPlayers.add("Sam", &sam).isEmpty());
	rPlayers.setAsk(false);
	selectExercise(bench, 4);
	bench.rExercises.play(300, 1);
	CHECK(!rPlayers.select(sam).isEmpty()); // Not during an exercise
	playExercise(bench);
	CHECK(statistics.getAttempts(1).size()==1 && statistics.getAttempts(sam).empty());

	// Another slot, the left hand and an option of the exercises for Sam
	bench.pSlots->selectionModel()->setCurrentIndex(bench.pSlots->model()->index(0, 0), QItemSelectionModel::ClearAndSelect);
	const auto getState = [&bench](const char* szKey) {return bench.use("get_state")[szKey].toString();};
	const auto getHand = [&bench]() {return bench.use("get_kit")["hand"].toString();};
	const QString slot = getState("slot");
	const QString hand = getHand();
	CHECK(rPlayers.select(sam).isEmpty());
	CHECK(bench.use("get_exercise_statistics")["attempts"].toInt()==0 && getState("slot")==slot && getHand()==hand); // The settings of the player before
	bench.pSlots->selectionModel()->setCurrentIndex(bench.pSlots->model()->index(1, 0), QItemSelectionModel::ClearAndSelect);
	CHECK(rPlayers.select(1).isEmpty());
	CHECK(getState("slot")==slot && bench.use("get_exercise_statistics")["attempts"].toInt()==1);
	CHECK(rPlayers.select(sam).isEmpty());
	CHECK(getState("slot")!=slot);

	// The guest: a report, but nothing is written
	CHECK(rPlayers.select(Players::GUEST).isEmpty());
	bench.rExercises.play(300, 1);
	playExercise(bench);
	CHECK(statistics.getAttempts(1).size()==1 && statistics.getAttempts(sam).empty() && bench.rExercises.getPlayer().getState()==ExercisePlayer::FINISHED);

	// It was Sam: the result is counted for them, and they are the player now
	CHECK(bench.pWindow->findChild<QWidget*>("buttonReportPlayer") && !bench.pWindow->findChild<QWidget*>("buttonReportPlayer")->isHidden());
	CHECK_EQUAL(bench.rExercises.setPlayedBy(sam).toStdString(), "");
	CHECK(rPlayers.getCurrent()==sam && statistics.getAttempts(sam).size()==1);
	bench.use("edit_players", QJsonObject{{"action", "played_by"}, {"player", "Alex"}});
	CHECK(rPlayers.getCurrent()==1 && statistics.getAttempts(sam).empty() && statistics.getAttempts(1).size()==2);

	// Sessions given to another player
	const QJsonArray sessions = bench.use("get_players", QJsonObject{{"sessions_of", "Alex"}})["sessions"].toArray();
	CHECK(sessions.size()==1 && sessions[0]["attempts"]==2);
	CHECK(bench.refuse("edit_players", QJsonObject{{"action", "give_attempts"}, {"player", "Alex"}, {"give_to", "Alex"}, {"sessions", QJsonArray{sessions[0]["session"]}}}).contains("another"));
	bench.use("edit_players", QJsonObject{{"action", "give_attempts"}, {"player", "Alex"}, {"give_to", "Sam"}, {"sessions", QJsonArray{sessions[0]["session"]}}});
	bench.answer(true);
	CHECK(statistics.getAttempts(1).empty() && statistics.getAttempts(sam).size()==2);
	CHECK_EQUAL(bench.use("get_exercise_statistics")["attempts"].toInt(), 0);
}

TEST(playersresults, "a result stays the one of its player with the settings of another one")
{
	ToolBench bench;
	Players& rPlayers = bench.rExercises.getPlayers();
	const Statistics& statistics = bench.rExercises.getStatistics();
	ExercisesWidget* pWidget = bench.pWindow->findChild<ExercisesWidget*>();
	QWidget* pButton = bench.pWindow->findChild<QWidget*>("buttonReportPlayer");
	CHECK(rPlayers.rename(1, "Alex").isEmpty());
	qint64 sam = 0;
	CHECK(rPlayers.add("Sam", &sam).isEmpty());
	rPlayers.setAsk(false);
	selectExercise(bench, 4);
	ScoreMatcher::ForceCheck check = pWidget->getForceCheck();

	// Sam: every note must be a ghost note or an accent, nothing is right. Then Alex, without this option
	CHECK(rPlayers.select(sam).isEmpty());
	bench.rExercises.play(300, 1);
	playExercise(bench);
	CHECK_EQUAL(int(statistics.getAttempts(sam).size()), 1);
	Statistics::Attempt attempt = statistics.getAttempts(sam).front();
	const int right = attempt.played.right;
	CHECK(rPlayers.select(1).isEmpty());
	attempt.played.right = 1; // As if the options of Sam were harder
	CHECK(const_cast<Statistics&>(statistics).write(attempt, {}).isEmpty() && right>1);
	const auto getRight = [&]()
	{
		const std::vector<Statistics::Attempt>& attempts = statistics.getAttempts(sam);
		return attempts.size()==1 ? attempts.front().played.right : -1;
	};
	CHECK_EQUAL(getRight(), 1);
	CHECK(rPlayers.select(sam).isEmpty() && bench.rExercises.getPlayer().getState()==ExercisePlayer::FINISHED);
	CHECK_EQUAL(getRight(), 1); // Nothing was played
	CHECK(pWidget->getForceCheck()==check && !pButton->isHidden());

	// The results of an export are the ones of its players
	const auto countResults = [&bench](qint64 player)
	{
		const std::vector<Export::Result> results = bench.rExercises.getResults();
		return int(std::count_if(results.begin(), results.end(), [player](const Export::Result& result) {return result.player==player;}));
	};
	CHECK(countResults(sam)==1 && countResults(1)==0);
	const QTemporaryDir dir;
	const auto getResultCount = [&](const QString& player)
	{
		const QString path = dir.filePath(player+".zip");
		int count = 0;
		for (const QJsonValue& file : bench.use("export_everything", QJsonObject{{"path", path}, {"yarg_songs", false}, {"players", QJsonArray{player}}})["files"].toArray())
		{
			count += file["file"].toString().startsWith("Exercises/");
		}
		return count;
	};
	CHECK_EQUAL(getResultCount("Sam"), 1);
	CHECK_EQUAL(getResultCount("Alex"), 0);

	// A result whose attempt is not known anymore can't be given: it would be played twice
	const QString copy = dir.filePath("copy.db");
	CHECK_EQUAL(bench.rExercises.backupStatistics(nullptr).toStdString(), "");
	const std::vector<Statistics::Backup> backups = statistics.getBackups();
	CHECK(!backups.empty() && bench.rExercises.restoreStatistics(backups.front().path).isEmpty());
	CHECK(pButton->isHidden() && !bench.rExercises.setPlayedBy(1).isEmpty());
	CHECK(statistics.getAttempts(1).empty() && statistics.getAttempts(sam).size()==1);
}

TEST(playersresults, "the hand of a player is not the one of the file, and the guest leaves no settings")
{
	qint64 sam = 0;
	QString slot, rightHand;
	{
		ToolBench bench;
		Players& rPlayers = bench.rExercises.getPlayers();
		const auto getHand = [&bench]() {return bench.use("get_kit")["hand"].toString();};
		const auto closeSettings = [&bench](bool bAccepted, const std::function<void()>& function=std::function<void()>())
		{
			bool bOpened = false;
			Test::isDialogExpected() = true;
			QTimer timer; // Several times: the window can take some time to open
			QObject::connect(&timer, &QTimer::timeout, [&]()
			{
				if (SettingsDlg* pDialog = qobject_cast<SettingsDlg*>(QApplication::activeModalWidget()))
				{
					timer.stop();
					Test::isDialogExpected() = false;
					bOpened = true;
					if (function) {function();}
					bAccepted ? pDialog->accept() : pDialog->reject();
				}
			});
			timer.start(20);
			bench.pWindow->findChild<QAction*>("actionSettings")->trigger();
			Test::isDialogExpected() = false;
			CHECK(bOpened);
		};
		CHECK(rPlayers.rename(1, "Alex").isEmpty() && rPlayers.add("Sam", &sam).isEmpty());
		rPlayers.setAsk(false);
		rightHand = getHand();
		slot = bench.use("get_state")["slot"].toString();

		// Sam is left-handed, but the file of the drum kit is written by Alex
		CHECK(rPlayers.select(sam).isEmpty());
		const QString leftHand = rightHand=="Left Handed" ? "Right Handed" : "Left Handed";
		bench.use("change_kit", QJsonObject{{"hand", leftHand}, {"reason", "Sam is left-handed"}});
		bench.answer(true);
		CHECK_EQUAL(getHand().toStdString(), leftHand.toStdString());
		CHECK(rPlayers.select(1).isEmpty() && getHand()==rightHand);
		closeSettings(true); // The file has the hand of Alex
		CHECK(rPlayers.select(sam).isEmpty() && getHand()==leftHand);
		closeSettings(true);
		CHECK_EQUAL(getHand().toStdString(), leftHand.toStdString());
		CHECK(rPlayers.select(1).isEmpty() && getHand()==rightHand);
		closeSettings(false);
		CHECK_EQUAL(getHand().toStdString(), rightHand.toStdString());

		// Another player while the settings are open, then Cancel
		closeSettings(false, [&]() {CHECK(rPlayers.select(sam).isEmpty());});
		CHECK_EQUAL(getHand().toStdString(), leftHand.toStdString());
		closeSettings(false, [&]() {CHECK(rPlayers.select(1).isEmpty());});
		CHECK_EQUAL(getHand().toStdString(), rightHand.toStdString());

		// What is changed in this window stays
		closeSettings(false, [&]()
		{
			SettingsDlg* pDialog = qobject_cast<SettingsDlg*>(QApplication::activeModalWidget());
			QAbstractItemModel* pTriggers = pDialog->findChild<QTableView*>("tableViewTriggers")->model();
			QSpinBox* pControl = pDialog->findChild<QSpinBox*>("spinBoxCC");
			pDialog->findChild<QCheckBox*>("checkBoxCC")->setChecked(true);
			pControl->setValue(77);
			CHECK(pTriggers->setData(pTriggers->index(0, 0), "Changed"));
			const bool bRight = pDialog->findChild<QRadioButton*>("radioButtonRightHanded")->isChecked();
			CHECK(rPlayers.select(sam).isEmpty());
			CHECK(pDialog->findChild<QRadioButton*>("radioButtonRightHanded")->isChecked()!=bRight);
			CHECK_EQUAL(pControl->value(), 77);
			CHECK_EQUAL(pTriggers->index(0, 0).data().toString().toStdString(), "Changed");
			CHECK(rPlayers.select(1).isEmpty());
		});
		CHECK_EQUAL(getHand().toStdString(), rightHand.toStdString());

		// The guest has another slot when eProDrums is closed
		CHECK_EQUAL(bench.use("get_state")["slot"].toString().toStdString(), slot.toStdString());
		CHECK(rPlayers.select(Players::GUEST).isEmpty());
		bench.pSlots->selectionModel()->setCurrentIndex(bench.pSlots->model()->index(1, 0), QItemSelectionModel::ClearAndSelect);
		CHECK(bench.use("get_state")["slot"].toString()!=slot);

		// The next window reads the same files
		rPlayers.saveSettings();
		bench.pWindow.reset();
		bench.pWindow.reset(new MainWindow());
		Exercises& rExercises = *bench.pWindow->findChild<Exercises*>();
		CHECK_EQUAL(rExercises.getPlayers().getCurrentName().toStdString(), "Alex");
		QListView* pSlots = bench.pWindow->findChild<QListView*>("listViewSlots");
		CHECK_EQUAL(pSlots->selectionModel()->selectedIndexes().front().data().toString().toStdString(), slot.toStdString());
	}
}

TEST(playersimport, "the export of another computer: my songs stay mine")
{
	const QTemporaryDir dir;
	const QString yarg = dir.filePath("yarg");
	writeScores(yarg+"/release", 2, {"me"});
	const QString both = writeExport(dir.filePath("both.zip"), writeScores(dir.filePath("other"), 3, {"a", "t"}), createFamilyStatistics(dir, "family"));
	const QString songs = writeExport(dir.filePath("songs.zip"), writeScores(dir.filePath("third"), 4, {"x", "y"}));
	QString imported;
	for (const bool bNew : {true, false})
	{
		YargListener::defaultDirectory = yarg;
		ToolBench bench;
		Songs& rSongs = *bench.pWindow->findChild<Songs*>();
		Players& rPlayers = bench.rExercises.getPlayers();
		imported = rSongs.getHistory().getImportDirectory();
		QDir(imported).removeRecursively();
		bench.use("get_players");
		waitSongs(bench);
		CHECK_EQUAL(getSongCount(rSongs), 1);

		// Alex is me. Tom is a new player, or nobody
		HistoryImport::Result result;
		CHECK_EQUAL(bench.pWindow->importHistory(both, result, false).toStdString(), "");
		CHECK(result.exercises.players.size()==2 && result.localProfiles.size()==1);
		Statistics::PlayerMap map;
		map[1].id = 1;
		if (bNew)
		{
			map[result.exercises.players[1].id] = rPlayers.createRow(result.exercises.players[1]);
		}
		CHECK_EQUAL(bench.pWindow->importHistory(both, result, true, map).toStdString(), "");
		waitSongs(bench);
		CHECK_EQUAL(rPlayers.isSeveral(), bNew);
		CHECK_EQUAL(getSongCount(rSongs), 2); // The one of this computer and the one of Alex
		CHECK(rPlayers.find(1)->hasProfile("me") && rPlayers.find(1)->hasProfile("a") && !rPlayers.find(1)->hasProfile("t"));
		bench.wait(50);
		CHECK(!bench.pWindow->findChild<ProfilesDlg*>()); // The user has just answered

		// Only songs: the user says who has played each profile
		CHECK(bench.pWindow->importHistory(songs, result, false).isEmpty());
		CHECK(result.exercises.players.size()==2 && ImportPlayersDlg::isNeeded(rPlayers, result.exercises));
		const QJsonObject found = bench.use("import_history", QJsonObject{{"path", songs}, {"preview", true}});
		CHECK_EQUAL(found["players"].toArray().size(), 2);
		for (const QJsonValue& player : found["players"].toArray()) {CHECK(player["name"].toString().startsWith("Name ") && player["here"]=="new");}
		bench.use("import_history", QJsonObject{{"path", songs}, {"players", QJsonObject{{"Name x", rPlayers.getName(1)}, {"Name y", "new"}}}});
		bench.answer(true);
		waitSongs(bench);
		CHECK_EQUAL(getSongCount(rSongs), 3);
		CHECK(rPlayers.find(1)->hasProfile("x") && rPlayers.find("Name y") && rPlayers.find("Name y")->hasProfile("y"));
	}
	QDir(imported).removeRecursively();
}

TEST(playersimport, "somebody who is nobody in an import never changes whose songs are counted")
{
	const QTemporaryDir dir;
	const QString yarg = dir.filePath("yarg");
	const QString songs = writeExport(dir.filePath("songs.zip"), writeScores(dir.filePath("other"), 3, {"a", "t"}), createFamilyStatistics(dir, "family"));
	const QString noSong = writeExport(dir.filePath("none.zip"), writeScores(dir.filePath("third"), 4, {"a"}), createFamilyStatistics(dir, "exercises", false));
	QString imported;
	for (const bool bSeveral : {true, false})
	{
		CHECK(QDir().mkpath(yarg));
		YargListener::defaultDirectory = yarg;
		ToolBench bench;
		Songs& rSongs = *bench.pWindow->findChild<Songs*>();
		Players& rPlayers = bench.rExercises.getPlayers();
		imported = rSongs.getHistory().getImportDirectory();
		QDir(imported).removeRecursively();
		qint64 tom = 0;
		if (bSeveral)
		{
			CHECK(rPlayers.rename(1, "Me").isEmpty() && rPlayers.add("Tom", &tom).isEmpty());
		}
		bench.use("get_players");
		waitSongs(bench);
		CHECK_EQUAL(getSongCount(rSongs), 0);

		// The first player here is nobody there: with several ones, Tom has their song and Alex is ignored. Alone, Tom is ignored but has no song
		HistoryImport::Result result;
		const QString path = bSeveral ? songs : noSong;
		CHECK_EQUAL(bench.pWindow->importHistory(path, result, false).toStdString(), "");
		CHECK_EQUAL(int(result.exercises.players.size()), 2);
		Statistics::PlayerMap map;
		map[result.exercises.players[bSeveral ? 1 : 0].id].id = bSeveral ? tom : qint64(1);
		CHECK_EQUAL(bench.pWindow->importHistory(path, result, true, map).toStdString(), "");
		waitSongs(bench);
		CHECK_EQUAL(getSongCount(rSongs), bSeveral ? 0 : 1);
		SongResult next;
		next.profile = "a";
		CHECK_EQUAL(rPlayers.getOwner(next), bSeveral ? qint64(Players::GUEST) : qint64(1));
		next.profile = "new"; // My first song, or another profile of the only player
		CHECK_EQUAL(rPlayers.getOwner(next), qint64(1));
		if (bSeveral)
		{
			CHECK(rPlayers.find(tom)->hasProfile("t") && rSongs.getHistory().getPlays(tom).size()==1);
		}
	}
	QDir(imported).removeRecursively();
}

TEST(playersimport, "an export which is added again, or which can't be copied: each one has their songs")
{
	const QTemporaryDir dir;
	const QString yarg = dir.filePath("yarg");
	writeScores(yarg+"/release", 2, {"me"});
	const QString both = writeExport(dir.filePath("both.zip"), writeScores(dir.filePath("other"), 3, {"a", "t"}), createFamilyStatistics(dir, "family"));
	const QString drums = writeExport(dir.filePath("drums.zip"), writeScores(dir.filePath("third"), 4, {"x", "y"}, "Drums"));
	enum {NEW, NOBODY, FAILURE};
	QString imported;
	for (const int mode : {NEW, NOBODY, FAILURE})
	{
		YargListener::defaultDirectory = yarg;
		ToolBench bench;
		Songs& rSongs = *bench.pWindow->findChild<Songs*>();
		Players& rPlayers = bench.rExercises.getPlayers();
		imported = rSongs.getHistory().getImportDirectory();
		QDir(imported).removeRecursively();
		bench.use("get_players");
		waitSongs(bench);
		HistoryImport::Result result;
		if (mode!=FAILURE)
		{
			CHECK(bench.pWindow->importHistory(both, result, true).isEmpty()); // Everything is mine
			waitSongs(bench);
			CHECK_EQUAL(getSongCount(rSongs), 3);
		}
		CHECK(bench.pWindow->importHistory(both, result, false).isEmpty());
		Statistics::PlayerMap map;
		map[1].id = 1;
		if (mode!=NOBODY)
		{
			map[result.exercises.players[1].id] = rPlayers.createRow(result.exercises.players[1]);
		}
		if (mode==FAILURE)
		{
			QFile file(imported); // A file in place of the folder
			CHECK(file.open(QIODevice::WriteOnly));
			file.close();
			CHECK(!bench.pWindow->importHistory(both, result, true, map).isEmpty());
			CHECK(QFile::remove(imported));
		}
		else
		{
			CHECK_EQUAL(bench.pWindow->importHistory(both, result, true, map).toStdString(), "");
		}
		waitSongs(bench);
		CHECK_EQUAL(rPlayers.isSeveral(), mode!=NOBODY);
		CHECK_EQUAL(getSongCount(rSongs), mode==FAILURE ? 1 : 2);
		CHECK(rPlayers.find(1)->hasProfile("me") && !rPlayers.find(1)->hasProfile("t"));
		if (mode!=NOBODY)
		{
			CHECK(rPlayers.find("Tom") && rPlayers.find("Tom")->hasProfile("t"));
		}

		// Two profiles with the same name are two players
		const QJsonArray found = bench.use("import_history", QJsonObject{{"path", drums}, {"preview", true}})["players"].toArray();
		CHECK_EQUAL(found.size(), 2);
		CHECK(found[0]["name"]=="Drums" && found[1]["name"]=="Drums 2");
		bench.use("import_history", QJsonObject{{"path", drums}, {"players", QJsonObject{{"Drums", "new"}, {"Drums 2", "new"}}}});
		bench.answer(true);
		waitSongs(bench);
		for (const char* szName : {"Drums", "Drums 2"})
		{
			CHECK(rPlayers.find(szName) && rSongs.getHistory().getPlays(rPlayers.find(szName)->id).size()==1);
		}
	}
	QDir(imported).removeRecursively();
}

TEST(playersresults, "an assistant does not lose a profile with the same name as another one")
{
	const QTemporaryDir dir;
	YargListener::defaultDirectory = dir.path();
	ToolBench bench;
	Songs& rSongs = *bench.pWindow->findChild<Songs*>();
	Players& rPlayers = bench.rExercises.getPlayers();
	bench.use("get_players");
	SongHistory::Data data = createFamilyHistory();
	data.plays[1].result.profile = "3"; // Alex, in another edition of YARG
	rSongs.getHistory().setData(data);
	qint64 sam = 0;
	CHECK(rPlayers.rename(1, "Alex").isEmpty() && rPlayers.add("Sam", &sam).isEmpty());
	const auto setProfiles = [&bench](const char* szPlayer, const QJsonArray& profiles) {return bench.use("edit_players", QJsonObject{{"action", "change"}, {"player", szPlayer}, {"profiles", profiles}});};
	setProfiles("Alex", {"Alex", "Alex", "Sam"});
	CHECK(rPlayers.find(1)->profiles.size()==3 && getSongCount(rSongs)==4);
	const QJsonObject players = setProfiles("Sam", {"3"});
	CHECK(rPlayers.find(sam)->profiles.size()==1 && rPlayers.find(sam)->hasProfile("3") && getSongCount(rSongs)==3);
	const QJsonArray known = players["yarg_profiles"].toArray();
	CHECK(std::any_of(known.begin(), known.end(), [](const QJsonValue& profile) {return profile["id"]=="3" && profile["player"]=="Sam";}));
	setProfiles("Alex", {"Alex"}); // The other one is of Sam
	CHECK(rPlayers.find(1)->profiles.size()==1 && rPlayers.find(1)->hasProfile("1") && rPlayers.find(sam)->hasProfile("3"));
}

TEST(playersresults, "a removed player: their songs are not mine, their last results are exported with the one who receives them")
{
	const QTemporaryDir dir;
	const QString yarg = dir.filePath("yarg");
	writeScores(yarg+"/release", 2, {"me"});
	YargListener::defaultDirectory = yarg;
	ToolBench bench;
	Songs& rSongs = *bench.pWindow->findChild<Songs*>();
	Players& rPlayers = bench.rExercises.getPlayers();
	qint64 sam = 0;
	CHECK(rPlayers.rename(1, "Alex").isEmpty() && rPlayers.add("Sam", &sam).isEmpty());
	rPlayers.setAsk(false);
	const auto countResults = [&bench](qint64 player)
	{
		const std::vector<Export::Result> results = bench.rExercises.getResults();
		return int(std::count_if(results.begin(), results.end(), [player](const Export::Result& result) {return result.player==player;}));
	};
	selectExercise(bench, 4);
	bench.rExercises.play(300, 1);
	playExercise(bench);
	CHECK(countResults(1)==1 && countResults(sam)==0);

	// The songs of YARG are not read: whose ones are deleted?
	CHECK(!rSongs.getHistory().isRead());
	CHECK(rSongs.removePlayer(1, Players::GUEST).contains("still being read") && rPlayers.isSeveral());
	waitSongs(bench);
	CHECK_EQUAL(getSongCount(rSongs), 1);

	// The current player, then another one
	qint64 tom = 0;
	CHECK(rPlayers.add("Tom", &tom).isEmpty() && rPlayers.select(tom).isEmpty());
	bench.rExercises.play(300, 1);
	playExercise(bench);
	CHECK(countResults(1)==1 && countResults(tom)==1);
	CHECK(rSongs.removePlayer(tom, sam).isEmpty() && rPlayers.getCurrent()==sam);
	CHECK(countResults(tom)==0 && countResults(sam)==1);
	CHECK(rSongs.removePlayer(1, Players::GUEST).isEmpty());
	CHECK(!rPlayers.isSeveral() && getSongCount(rSongs)==0 && countResults(1)==0 && countResults(sam)==1);
}

TEST(playersresults, "the last results of the exercises follow the attempts which are given")
{
	ToolBench bench;
	Players& rPlayers = bench.rExercises.getPlayers();
	const Statistics& statistics = bench.rExercises.getStatistics();
	qint64 sam = 0;
	qint64 tom = 0;
	CHECK(rPlayers.rename(1, "Alex").isEmpty() && rPlayers.add("Sam", &sam).isEmpty() && rPlayers.add("Tom", &tom).isEmpty());
	rPlayers.setAsk(false);
	const auto countResults = [&bench](qint64 player)
	{
		const std::vector<Export::Result> results = bench.rExercises.getResults();
		return int(std::count_if(results.begin(), results.end(), [player](const Export::Result& result) {return result.player==player;}));
	};
	const auto play = [&]()
	{
		bench.rExercises.play(300, 1);
		playExercise(bench);
	};
	const auto give = [&](qint64 from, qint64 to) {return rPlayers.giveAttempts({statistics.getAttempts(from).back().id}, to);};
	selectExercise(bench, 4);

	// Of the current player, then of another one
	play();
	CHECK(countResults(1)==1 && give(1, sam).isEmpty());
	CHECK(countResults(1)==0 && countResults(sam)==1);
	play();
	CHECK(rPlayers.select(tom).isEmpty() && countResults(1)==1);
	CHECK(give(1, sam).isEmpty() && countResults(1)==0 && countResults(sam)==2 && countResults(tom)==0);
	CHECK(give(sam, 1).isEmpty() && countResults(1)==1 && countResults(sam)==1);

	// "Played by": the last one of the receiver stays too
	play();
	CHECK(rPlayers.select(1).isEmpty() && countResults(tom)==1);
	play();
	CHECK(countResults(1)==2 && bench.rExercises.setPlayedBy(tom).isEmpty());
	CHECK(countResults(tom)==2 && countResults(1)==1 && countResults(sam)==1);
	CHECK(statistics.getAttempts(tom).size()==2 && statistics.getAttempts(1).size()==1);

	// Not counted anymore
	CHECK(give(tom, Players::GUEST).isEmpty() && countResults(tom)==1 && countResults(Players::GUEST)==0);
}

TEST(playersresults, "a proposal of an assistant which is accepted later never changes another player")
{
	const QTemporaryDir dir;
	YargListener::defaultDirectory = dir.filePath("yarg"); // Without the scores of the other computer
	const QString both = writeExport(dir.filePath("both.zip"), writeScores(dir.filePath("other"), 3, {"a", "t"}), createFamilyStatistics(dir, "family"));
	ToolBench bench;
	Players& rPlayers = bench.rExercises.getPlayers();
	const Statistics& statistics = bench.rExercises.getStatistics();
	qint64 sam = 0;
	qint64 tom = 0;
	CHECK(rPlayers.rename(1, "Alex").isEmpty() && rPlayers.add("Sam", &sam).isEmpty() && rPlayers.add("Tom", &tom).isEmpty());
	rPlayers.setAsk(false);
	selectExercise(bench, 4);
	const int exercise = bench.rExercises.getCurrent();
	const auto play = [&]()
	{
		bench.rExercises.play(300, 1);
		playExercise(bench);
	};
	play();
	CHECK(rPlayers.select(sam).isEmpty());
	play();
	const auto isPlayed = [&]() {return bench.rExercises.getProgress(*bench.rExercises.getList().find(exercise)).pBest!=nullptr;};

	// The result of Sam, but Alex plays when the user accepts
	const auto acceptTooLate = [&bench](const QString& text)
	{
		Test::isDialogExpected() = true;
		onNextWindow([text](QWidget* pDialog) {CHECK(qobject_cast<QMessageBox*>(pDialog) && qobject_cast<QMessageBox*>(pDialog)->text().contains(text));});
		bench.answer(true);
		Test::isDialogExpected() = false;
		CHECK_EQUAL(bench.getLastChange().left(22).toStdString(), "accepted, but not done");
	};
	const QJsonObject reset{{"action", "reset_result"}, {"id", exercise}};
	bench.use("edit_exercise_pack", reset);
	CHECK(rPlayers.select(1).isEmpty());
	acceptTooLate("another player");
	CHECK(isPlayed());
	CHECK(rPlayers.select(sam).isEmpty() && isPlayed());
	bench.use("edit_exercise_pack", reset);
	bench.answer(true);
	CHECK(!isPlayed());

	// The attempts of Alex, given to Tom meanwhile
	const QJsonArray sessions = bench.use("get_players", QJsonObject{{"sessions_of", "Alex"}})["sessions"].toArray();
	bench.use("edit_players", QJsonObject{{"action", "give_attempts"}, {"player", "Alex"}, {"give_to", "Sam"}, {"sessions", QJsonArray{sessions[0]["session"]}}});
	CHECK(rPlayers.giveAttempts({statistics.getAttempts(1).front().id}, tom).isEmpty());
	acceptTooLate("do not belong");
	CHECK(statistics.getAttempts(tom).size()==1 && statistics.getAttempts(sam).size()==1);

	// The displayed result was the one of the guest, but it is given to Tom meanwhile
	play();
	bench.use("edit_players", QJsonObject{{"action", "played_by"}, {"player", "guest"}});
	CHECK(bench.rExercises.setPlayedBy(tom).isEmpty() && statistics.getAttempts(tom).size()==2);
	acceptTooLate("not displayed anymore");
	CHECK(statistics.getAttempts(tom).size()==2 && rPlayers.getCurrent()==tom);
	CHECK(rPlayers.giveAttempts({statistics.getAttempts(tom).back().id}, Players::GUEST).isEmpty() && rPlayers.select(sam).isEmpty());

	// An export for a player who is removed meanwhile
	QDir(bench.pWindow->findChild<Songs*>()->getHistory().getImportDirectory()).removeRecursively(); // Of the other tests
	const QJsonObject proposal = bench.use("import_history", QJsonObject{{"path", both}, {"players", QJsonObject{{"Alex", "Alex"}, {"Tom", "Tom"}}}});
	CHECK_EQUAL(proposal["state"].toString().toStdString(), "waiting for the user");
	CHECK_EQUAL(rPlayers.remove(tom, sam).toStdString(), "");
	acceptTooLate("The players have changed");
	CHECK_EQUAL(int(rPlayers.getPlayers().size()), 2);
}

TEST(playerschange, "the changes of the list are undone after a change of player, with the results of each one")
{
	ToolBench bench;
	Players& rPlayers = bench.rExercises.getPlayers();
	const Statistics& statistics = bench.rExercises.getStatistics();
	const ExerciseList& list = bench.rExercises.getList();
	qint64 sam = 0;
	CHECK(rPlayers.rename(1, "Alex").isEmpty() && rPlayers.add("Sam", &sam).isEmpty());
	rPlayers.setAsk(false);
	selectExercise(bench, 4);
	const int id = bench.rExercises.getCurrent();
	bench.rExercises.play(300, 1);
	playExercise(bench);
	const size_t count = list.getExercises().size();
	bench.use("edit_exercise_pack", QJsonObject{{"action", "reset_result"}, {"id", id}});
	bench.answer(true);
	bench.rExercises.play(300, 1);
	playExercise(bench);
	CHECK(bench.rExercises.rename(id, "Other name").isEmpty() && bench.rExercises.remove({id}).isEmpty() && list.getExercises().size()==count-1);

	// Sam plays, and the removed exercise comes back without the result of Alex
	CHECK(rPlayers.select(sam).isEmpty());
	CHECK_EQUAL(bench.rExercises.undo().toStdString(), "");
	CHECK(list.getExercises().size()==count && list.find(id) && list.find(id)->name=="Other name" && list.find(id)->take.isEmpty());
	CHECK(bench.rExercises.undo().isEmpty() && list.find(id)->name!="Other name");
	CHECK(!bench.rExercises.undo().isEmpty()); // The reset of the other player is forgotten
	CHECK(rPlayers.select(1).isEmpty() && !list.find(id)->take.isEmpty());
	CHECK(bench.rExercises.redo().isEmpty() && list.find(id)->name=="Other name" && bench.rExercises.redo().isEmpty() && !list.find(id));
	CHECK(rPlayers.select(sam).isEmpty() && rPlayers.select(1).isEmpty() && bench.rExercises.undo().isEmpty() && !list.find(id)->take.isEmpty());
	CHECK(statistics.getAttempts(1).size()==2 && statistics.getAttempts(sam).empty());
}

TEST(playerschange, "a player who comes back with another slot: their result does not change")
{
	ToolBench bench;
	Players& rPlayers = bench.rExercises.getPlayers();
	Statistics& rStatistics = const_cast<Statistics&>(bench.rExercises.getStatistics());
	const auto setSlot = [&bench](int row) {bench.pSlots->selectionModel()->setCurrentIndex(bench.pSlots->model()->index(row, 0), QItemSelectionModel::ClearAndSelect);};
	qint64 sam = 0;
	CHECK(rPlayers.rename(1, "Alex").isEmpty() && rPlayers.add("Sam", &sam).isEmpty());
	rPlayers.setAsk(false);
	selectExercise(bench, 4);
	setSlot(1);
	CHECK(rPlayers.select(sam).isEmpty());
	setSlot(0);
	bench.rExercises.play(300, 1);
	playExercise(bench);
	bench.wait(200);
	Statistics::Attempt attempt = rStatistics.getAttempts(sam).front();
	CHECK(attempt.played.right>1);
	attempt.played.right = 1; // As if the options of Sam were harder
	CHECK(rStatistics.write(attempt, {}).isEmpty() && rPlayers.select(1).isEmpty());
	bench.wait(200);
	CHECK(rPlayers.select(sam).isEmpty());
	bench.wait(300); // The replay after a change of slot is done later
	CHECK(rStatistics.getAttempts(sam).size()==1 && rStatistics.getAttempts(sam).front().played.right==1);

	// The slots which are changed by the user still improve it
	setSlot(1);
	setSlot(0);
	bench.wait(300);
	CHECK(rStatistics.getAttempts(sam).front().played.right>1 && rStatistics.getAttempts(1).empty());
}

TEST(playerschange, "a copy of the statistics without the current player")
{
	ToolBench bench;
	Players& rPlayers = bench.rExercises.getPlayers();
	const Statistics& statistics = bench.rExercises.getStatistics();
	const auto setSlot = [&bench](int row) {bench.pSlots->selectionModel()->setCurrentIndex(bench.pSlots->model()->index(row, 0), QItemSelectionModel::ClearAndSelect);};
	CHECK(rPlayers.rename(1, "Alex").isEmpty());
	selectExercise(bench, 5);
	bench.rExercises.play(300, 1);
	playExercise(bench);
	QString copy;
	CHECK_EQUAL(bench.rExercises.backupStatistics(&copy).toStdString(), "");
	qint64 sam = 0;
	CHECK(rPlayers.add("Sam", &sam).isEmpty());
	rPlayers.setAsk(false);
	selectExercise(bench, 4);
	const int id = bench.rExercises.getCurrent();
	setSlot(1);
	const QString slot = bench.use("get_state")["slot"].toString();
	CHECK(rPlayers.select(sam).isEmpty());
	setSlot(0);
	bench.rExercises.play(300, 1);
	playExercise(bench);
	CHECK(statistics.getAttempts(sam).size()==1 && bench.use("get_state")["slot"].toString()!=slot);

	CHECK_EQUAL(bench.rExercises.restoreStatistics(copy).toStdString(), "");
	CHECK(rPlayers.getCurrent()==1 && !rPlayers.isSeveral());
	CHECK_EQUAL(bench.use("get_state")["slot"].toString().toStdString(), slot.toStdString());
	CHECK(bench.rExercises.getPlayer().getState()!=ExercisePlayer::FINISHED);
	setSlot(0);
	bench.wait(200);
	CHECK(statistics.getAttempts(1).size()==1 && bench.rExercises.getList().find(id)->take.isEmpty());
}

TEST(playerschange, "a result which is given with Played by: the previous one of the receiver stays, and the user decides for the guest")
{
	ToolBench bench;
	Players& rPlayers = bench.rExercises.getPlayers();
	const Statistics& statistics = bench.rExercises.getStatistics();
	ExercisesWidget* pWidget = bench.pWindow->findChild<ExercisesWidget*>();
	qint64 sam = 0;
	CHECK(rPlayers.rename(1, "Alex").isEmpty() && rPlayers.add("Sam", &sam).isEmpty());
	rPlayers.setAsk(false);
	selectExercise(bench, 4);
	const auto countResults = [&bench](qint64 player)
	{
		const std::vector<Export::Result> results = bench.rExercises.getResults();
		return int(std::count_if(results.begin(), results.end(), [player](const Export::Result& result) {return result.player==player;}));
	};
	CHECK(rPlayers.select(sam).isEmpty());
	bench.rExercises.play(300, 1);
	playExercise(bench);
	ScoreMatcher::ForceCheck check = pWidget->getForceCheck();
	check.bChecked = !check.bChecked;
	pWidget->setForceCheck(check);
	emit pWidget->signalForceCheck();
	CHECK(rPlayers.select(1).isEmpty());
	check.bChecked = !check.bChecked; // Another choice than Sam
	pWidget->setForceCheck(check);
	emit pWidget->signalForceCheck();
	bench.rExercises.play(300, 1);
	playExercise(bench);
	CHECK(countResults(sam)==1 && countResults(1)==1);
	CHECK_EQUAL(bench.rExercises.setPlayedBy(sam).toStdString(), "");
	CHECK(countResults(sam)==2 && countResults(1)==0 && statistics.getAttempts(sam).size()==2);

	// The guest: the attempt is deleted, only if the user accepts
	const QJsonObject guest{{"action", "played_by"}, {"player", "guest"}};
	bench.use("edit_players", guest);
	CHECK(statistics.getAttempts(sam).size()==2 && !rPlayers.isGuest());
	bench.answer(false);
	CHECK(statistics.getAttempts(sam).size()==2 && !rPlayers.isGuest());
	bench.use("edit_players", guest);
	bench.answer(true);
	CHECK(statistics.getAttempts(sam).size()==1 && rPlayers.isGuest());
}

TEST(playersimport, "an export which is accepted after a change of player is refused")
{
	const QTemporaryDir dir;
	YargListener::defaultDirectory = dir.filePath("yarg");
	const QString path = dir.filePath("mine.zip");
	{
		Statistics statistics;
		CHECK_EQUAL(statistics.open(dir.filePath("mine/statistics.db")).toStdString(), "");
		Statistics::Attempt attempt;
		attempt.exercise = attempt.name = "a";
		attempt.date = QDateTime::currentDateTime().addDays(-1);
		attempt.duration = 60;
		attempt.played.count = attempt.played.right = 10;
		attempt.played.tempo = 100;
		attempt.played.passCount = 1;
		CHECK(statistics.write(attempt, {}).isEmpty());
		ZipWriter zip;
		zip.add("Other.epd", "configuration", attempt.date);
		zip.add("statistics.db", statistics.getContent(statistics.getPlayers()), attempt.date);
		QFile file(path);
		CHECK(file.open(QIODevice::WriteOnly) && file.write(zip.finish())>0);
	}
	ToolBench bench;
	Players& rPlayers = bench.rExercises.getPlayers();
	const Statistics& statistics = bench.rExercises.getStatistics();
	CHECK(rPlayers.rename(1, "Alex").isEmpty());
	CHECK_EQUAL(bench.use("import_history", QJsonObject{{"path", path}})["state"].toString().toStdString(), "waiting for the user");
	qint64 sam = 0;
	CHECK(rPlayers.add("Sam", &sam).isEmpty() && rPlayers.select(sam).isEmpty());
	Test::isDialogExpected() = true;
	onNextWindow([](QWidget* pDialog) {CHECK(qobject_cast<QMessageBox*>(pDialog) && qobject_cast<QMessageBox*>(pDialog)->text().contains("players have changed"));});
	bench.answer(true);
	Test::isDialogExpected() = false;
	CHECK(statistics.getAttempts(sam).empty() && statistics.getAttempts(1).empty());

	// Alone, it is accepted
	CHECK(bench.pWindow->findChild<Songs*>()->removePlayer(sam, 1).isEmpty());
	bench.use("import_history", QJsonObject{{"path", path}});
	bench.answer(true);
	CHECK_EQUAL(int(statistics.getAttempts(1).size()), 1);
}

TEST(playersimport, "a new computer: my first song is mine after the import of the family")
{
	const QTemporaryDir dir;
	const QString yarg = dir.filePath("yarg");
	CHECK(QDir().mkpath(yarg));
	YargListener::defaultDirectory = yarg;
	const QString both = writeExport(dir.filePath("both.zip"), writeScores(dir.filePath("other"), 3, {"a", "t"}), createFamilyStatistics(dir, "family"));
	ToolBench bench;
	Songs& rSongs = *bench.pWindow->findChild<Songs*>();
	Players& rPlayers = bench.rExercises.getPlayers();
	const QString imported = rSongs.getHistory().getImportDirectory();
	QDir(imported).removeRecursively();
	bench.use("get_players");
	waitSongs(bench);
	HistoryImport::Result result;
	CHECK_EQUAL(bench.pWindow->importHistory(both, result, false).toStdString(), "");
	Statistics::PlayerMap map;
	map[1].id = 1;
	map[result.exercises.players[1].id] = rPlayers.createRow(result.exercises.players[1]);
	CHECK_EQUAL(bench.pWindow->importHistory(both, result, true, map).toStdString(), "");
	waitSongs(bench);
	bench.wait(50);
	CHECK(rPlayers.isSeveral() && getSongCount(rSongs)==1 && rPlayers.find(1)->hasProfile("a"));
	SongResult next;
	next.profile = "new";
	CHECK_EQUAL(rPlayers.getOwner(next), qint64(1));
	next.profile = "t";
	CHECK(rPlayers.getOwner(next)!=1);

	// The song is played: its profile is known, and the ones after it are not
	std::vector<Players::Profile> known = Songs::toProfiles(rSongs.getHistory().getProfiles());
	known.push_back({"new", "Alex here"});
	rPlayers.resolveProfiles(known, {{"new", "Alex here"}});
	CHECK(rPlayers.find(1)->hasProfile("new") && !rPlayers.find(1)->bOthers);
	QDir(imported).removeRecursively();
}

TEST(playersimport, "a new computer: my own history first, then somebody else, then my first song")
{
	const QTemporaryDir dir;
	const QString yarg = dir.filePath("yarg");
	CHECK(QDir().mkpath(yarg));
	YargListener::defaultDirectory = yarg;
	const QString own = writeExport(dir.filePath("own.zip"), writeScores(dir.filePath("other"), 3, {"old"}));
	const QString both = writeExport(dir.filePath("both.zip"), writeScores(dir.filePath("family"), 4, {"a", "t"}), createFamilyStatistics(dir, "family"));
	for (const bool bImport : {false, true}) // The other player is added in the settings, or by a second import
	{
		ToolBench bench;
		Songs& rSongs = *bench.pWindow->findChild<Songs*>();
		Players& rPlayers = bench.rExercises.getPlayers();
		const QString imported = rSongs.getHistory().getImportDirectory();
		QDir(imported).removeRecursively();
		bench.use("get_players");
		waitSongs(bench);
		HistoryImport::Result result;
		CHECK_EQUAL(bench.pWindow->importHistory(own, result, true).toStdString(), "");
		waitSongs(bench);
		CHECK(rPlayers.hasAllProfiles() && getSongCount(rSongs)==1);
		if (bImport)
		{
			CHECK_EQUAL(bench.pWindow->importHistory(both, result, false).toStdString(), "");
			CHECK(result.localProfiles.size()==1 && result.playedProfiles.empty());
			Statistics::PlayerMap map;
			map[1].id = 1;
			map[result.exercises.players[1].id] = rPlayers.createRow(result.exercises.players[1]);
			CHECK_EQUAL(bench.pWindow->importHistory(both, result, true, map).toStdString(), "");
			waitSongs(bench);
		}
		else
		{
			CHECK(rPlayers.add("Sam").isEmpty());
		}
		bench.wait(50);
		CHECK(rPlayers.isSeveral() && rPlayers.find(1)->hasProfile("old"));

		// Played here
		writeScores(yarg+(bImport ? "/second" : "/first"), 5, {"new"});
		rSongs.onDirectoryChanged();
		waitSongs(bench);
		bench.wait(50);
		SongResult next;
		next.profile = "new";
		CHECK(rPlayers.getOwner(next)==1 && rPlayers.find(1)->hasProfile("new"));
		next.profile = "somebody";
		CHECK_EQUAL(rPlayers.getOwner(next), qint64(Players::GUEST));
		QDir(imported).removeRecursively();
		QDir(yarg+"/first").removeRecursively();
	}
}

TEST(playerschange, "the same score twice: the result comes back to the exercise which was played")
{
	const QTemporaryDir dir;
	const QString path = dir.filePath("Twice.exercise");
	QFile file(path);
	CHECK(file.open(QIODevice::WriteOnly));
	file.write(createResult(0));
	file.close();
	ToolBench bench;
	Players& rPlayers = bench.rExercises.getPlayers();
	const ExerciseList& list = bench.rExercises.getList();
	qint64 sam = 0;
	CHECK(rPlayers.rename(1, "Alex").isEmpty() && rPlayers.add("Sam", &sam).isEmpty());
	rPlayers.setAsk(false);
	bench.rExercises.open({path, path});
	const int second = bench.rExercises.getCurrent();
	std::vector<int> ids;
	for (const ExerciseList::Node* pNode : list.getExercises())
	{
		if (pNode->getKey()==list.find(second)->getKey()) {ids.push_back(pNode->id);}
	}
	CHECK(ids.size()==2 && ids[1]==second);
	bench.use("edit_exercise_pack", QJsonObject{{"action", "reset_result"}, {"id", second}});
	bench.answer(true);
	CHECK(list.find(ids[0])->take.isEmpty() && list.find(second)->take.isEmpty());
	bench.rExercises.play(300, 1);
	playExercise(bench);
	const qint64 attempt = list.find(second)->attemptId;
	const size_t count = bench.rExercises.getResults().size();
	CHECK(attempt>0 && bench.rExercises.getRecordedId()==attempt && list.find(ids[0])->take.isEmpty());
	CHECK(rPlayers.select(sam).isEmpty());
	CHECK(list.find(ids[0])->take.isEmpty() && list.find(second)->take.isEmpty() && bench.rExercises.getResults().size()==count);
	CHECK(rPlayers.select(1).isEmpty());
	CHECK(list.find(ids[0])->take.isEmpty() && !list.find(second)->take.isEmpty() && list.find(second)->attemptId==attempt);
	CHECK(bench.rExercises.getPlayer().getState()==ExercisePlayer::FINISHED && bench.rExercises.getRecordedId()==attempt && bench.rExercises.getResults().size()==count);
}

TEST(playerschange, "a profile which is nobody in the first question, although one person is left")
{
	const QTemporaryDir dir;
	YargListener::defaultDirectory = dir.path();
	ToolBench bench;
	Songs& rSongs = *bench.pWindow->findChild<Songs*>();
	Players& rPlayers = bench.rExercises.getPlayers();
	bench.use("get_players");
	rSongs.getHistory().setData(createFamilyHistory());
	bench.wait(50);
	ProfilesDlg* pDialog = bench.pWindow->findChild<ProfilesDlg*>();
	CHECK(pDialog);
	QComboBox* pFriend = pDialog->findChild<QComboBox*>("comboBoxProfile1");
	pFriend->setCurrentIndex(pFriend->count()-1);
	pDialog->findChild<QPushButton*>("buttonProfilesOk")->click();
	bench.wait(50);
	CHECK(rPlayers.isQuestionAnswered() && !rPlayers.isSeveral() && getSongCount(rSongs)==3);
	SongResult next;
	next.profile = "next";
	CHECK_EQUAL(rPlayers.getOwner(next), qint64(1));
}

TEST(playerschange, "Esc answers the question of the player, not the shortcut of the full screen")
{
	ToolBench bench;
	Players& rPlayers = bench.rExercises.getPlayers();
	CHECK(rPlayers.add("Sam").isEmpty());
	QWidget window;
	window.resize(800, 600);
	bool bLeft = false;
	QObject::connect(new QShortcut(QKeySequence(Qt::Key_Escape), &window), &QShortcut::activated, [&bLeft]() {bLeft = true;});
	PlayerChoice* pChoice = new PlayerChoice(rPlayers, {}, &window);
	qint64 chosen = -1;
	QObject::connect(pChoice, &PlayerChoice::signalChosen, [&chosen](qint64 player) {chosen = player;});
	QKeyEvent override(QEvent::ShortcutOverride, Qt::Key_Escape, Qt::NoModifier);
	override.ignore();
	QApplication::sendEvent(pChoice, &override);
	CHECK(override.isAccepted()); // Then Qt sends it as a key
	QKeyEvent press(QEvent::KeyPress, Qt::Key_Escape, Qt::NoModifier);
	QApplication::sendEvent(pChoice, &press);
	CHECK(chosen==rPlayers.getCurrent() && !bLeft);
	QKeyEvent other(QEvent::ShortcutOverride, Qt::Key_F11, Qt::NoModifier);
	other.ignore();
	QApplication::sendEvent(pChoice, &other);
	CHECK(!other.isAccepted());
}

TEST(playersresults, "several profiles are checked in the menu, and the first question closes")
{
	const QTemporaryDir dir;
	YargListener::defaultDirectory = dir.path();
	ToolBench bench;
	Songs& rSongs = *bench.pWindow->findChild<Songs*>();
	Players& rPlayers = bench.rExercises.getPlayers();
	bench.use("get_players");
	rSongs.getHistory().setData(createFamilyHistory());
	bench.wait(50);
	QPointer<ProfilesDlg> pDialog = bench.pWindow->findChild<ProfilesDlg*>();
	CHECK(pDialog);
	PlayersPage page(rSongs);
	page.show();
	qint64 sam = 0;
	CHECK(rPlayers.add("Sam", &sam).isEmpty()); // In the settings: the question is behind
	bench.wait(50);
	CHECK(!pDialog);

	QPointer<QPushButton> pProfiles = page.findChild<QPushButton*>("buttonProfiles1");
	QPointer<QMenu> pMenu = pProfiles->menu();
	pMenu->popup(QPoint(10, 10));
	CHECK(pMenu->isVisible() && pMenu->actions().size()==2);
	pMenu->actions()[0]->trigger();
	bench.wait(50);
	CHECK(pMenu && pMenu->isVisible());
	pMenu->actions()[1]->trigger();
	bench.wait(50);
	CHECK(pMenu && pMenu->isVisible() && rPlayers.find(sam)->profiles.size()==2);
	pMenu->hide();
	bench.wait(50);
	CHECK(!pMenu && page.findChild<QPushButton*>("buttonProfiles1")->text().contains("Alex") && page.findChild<QPushButton*>("buttonProfiles0")->text()=="None");
}

TEST(playersresults, "the setlist of the one who has played, and the objectives of each player")
{
	const QTemporaryDir dir;
	YargListener::defaultDirectory = dir.path();
	ToolBench bench;
	Songs& rSongs = *bench.pWindow->findChild<Songs*>();
	SongHistory& rHistory = rSongs.getHistory();
	Players& rPlayers = bench.rExercises.getPlayers();
	bench.use("get_players");
	SongHistory::Data data = createFamilyHistory();
	for (SongHistory::Play& rPlay : data.plays)
	{
		rPlay.songId = SongHistory::getSongId(rPlay.result);
		rPlay.result.editionDirectory = "D:/YARG/release";
	}
	rHistory.setData(data);
	qint64 sam = 0;
	CHECK(rPlayers.rename(1, "Alex").isEmpty() && rPlayers.add("Sam", &sam).isEmpty());
	CHECK(rPlayers.setAllProfiles({{1, {{"1", "Alex"}}}, {sam, {{"2", "Sam"}}}}).isEmpty());
	CHECK(rSongs.getEdition()=="D:/YARG/release" && rPlayers.select(Players::GUEST).isEmpty() && rSongs.getEdition()=="D:/YARG/release"); // Also for somebody without any song

	// Sam has started the setlist, Alex is in the button
	const SongResult& played = data.plays[2].result;
	SongHistory::Setlist setlist;
	setlist.id = "s";
	setlist.name = "Evening";
	for (const auto& song : {std::make_pair(QString("first"), QString("First")), std::make_pair(data.plays[2].songId, QString("Played")), std::make_pair(QString("third"), QString("Third"))})
	{
		SongHistory::Setlist::Item item;
		item.songId = song.first;
		item.title = song.second;
		setlist.items.push_back(item);
	}
	CHECK(rPlayers.select(sam).isEmpty());
	setlist.bStarted = true;
	setlist.items[0].percent = 90;
	rHistory.setSetlist(setlist);
	CHECK(rPlayers.select(1).isEmpty());
	QString text;
	QObject::connect(&rSongs, &Songs::signalSetlist, [&text](const QString& message) {text = message;});
	emit bench.pWindow->findChild<YargListener*>()->signalResult(played);
	CHECK(text.contains("Third"));

	// 85 % is reached by Sam (92 %), not by Alex in this history, when the tab Progress is visible
	bench.use("show_view", QJsonObject{{"tab", "progress"}});
	bench.wait(50);
	data.plays.pop_back(); // Alex: 80 %
	rHistory.setData(data);
	Objective::Item objective;
	objective.kind = Objective::SONG;
	objective.songId = data.plays[2].songId;
	objective.name = "A";
	objective.percent = 85;
	CHECK_EQUAL(bench.rExercises.addObjective(objective).toStdString(), "");
	CHECK(rPlayers.select(sam).isEmpty() && rPlayers.select(1).isEmpty());
	bench.wait(50);
	CHECK(bench.rExercises.getObjectives().size()==1 && !bench.rExercises.getObjectives()[0].reached.isValid());
}

TEST(playerswindow, "who plays is asked before an exercise, after a pause")
{
	ToolBench bench;
	Players& rPlayers = bench.rExercises.getPlayers();
	ExercisePlayer& rPlayer = bench.rExercises.getPlayer();
	selectExercise(bench, 4);
	bench.rExercises.play(300, 1);
	CHECK(rPlayer.isPlaying() && !bench.rExercises.isPlayerAsked()); // One player: never asked
	rPlayer.stop();
	CHECK(rPlayers.rename(1, "Alex").isEmpty());
	qint64 sam = 0;
	CHECK(rPlayers.add("Sam", &sam).isEmpty());
	bench.rExercises.play(300, 1);
	CHECK(rPlayer.isPlaying() && !bench.rExercises.isPlayerAsked()); // Just after the other exercise
	rPlayer.stop();

	const QDateTime later = QDateTime::currentDateTime().addSecs(21*60);
	const auto getNow = Exercises::getNow;
	Exercises::getNow = [later]() {return later;};
	bench.rExercises.play(300, 1);
	CHECK(!rPlayer.isPlaying() && bench.rExercises.isPlayerAsked());
	PlayerChoice* pChoice = bench.rExercises.getPlayerChoice();
	CHECK(pChoice && pChoice->isVisible());
	pChoice->choose(1);
	bench.wait(20);
	CHECK(rPlayers.getCurrent()==sam && rPlayer.isPlaying() && !bench.rExercises.isPlayerAsked());
	CHECK_EQUAL(rPlayer.getTake().tempo, 300.);
	rPlayer.stop();

	// The tempo rises for the one who has this option, not for the one who played before
	bench.rExercises.setTempoLadder(true);
	CHECK(rPlayers.select(1).isEmpty());
	bench.rExercises.setTempoLadder(false);
	int hours = 0;
	for (const qint64 player : {sam, qint64(1)})
	{
		Exercises::getNow = [later, &hours]() {return later.addSecs(600*hours);};
		bench.rExercises.skipPlayerQuestion();
		hours += 3;
		bench.rExercises.play(300, 1);
		CHECK(bench.rExercises.isPlayerAsked());
		bench.rExercises.getPlayerChoice()->choose(player==sam ? 1 : 0);
		bench.wait(20);
		CHECK(rPlayer.isPlaying() && rPlayers.getCurrent()==player);
		CHECK_EQUAL(bench.rExercises.isLadderRunning(), player==sam);
		const int tempo = bench.pWindow->findChild<ExercisesWidget*>()->getTempo();
		CHECK(tempo<300); // Their own one, not the one of the player before
		CHECK_EQUAL(rPlayer.getTake().tempo, double(tempo));
		bench.rExercises.stop();
	}

	// Nothing is kept when a score is only followed: no question, and the next exercise still asks it
	Exercises::getNow = [later]() {return later.addSecs(6000);};
	CHECK(bench.use("play_exercise", QJsonObject{{"tempo", 300}, {"follow", true}})["playing"].toBool());
	rPlayer.stop();
	bench.wait(20);
	bench.rExercises.play(300, 1);
	CHECK(!rPlayer.isPlaying() && bench.rExercises.isPlayerAsked());

	// An assistant knows who plays, and the user can refuse the question
	CHECK(bench.use("play_exercise", QJsonObject{{"tempo", 300}})["playing"].toBool());
	rPlayer.stop();
	Exercises::getNow = [later]() {return later.addSecs(9000);};
	rPlayers.setAsk(false);
	bench.rExercises.play(300, 1);
	CHECK(rPlayer.isPlaying());
	rPlayer.stop();
	Exercises::getNow = getNow;
}

TEST(playerswindow, "the page of the settings, the export of some players and their import")
{
	const QTemporaryDir dir;
	ToolBench bench;
	Players& rPlayers = bench.rExercises.getPlayers();
	const Statistics& statistics = bench.rExercises.getStatistics();
	PlayersPage page(*bench.pWindow->findChild<Songs*>());
	page.show();
	QTableWidget* pTable = page.findChild<QTableWidget*>("tablePlayers");
	CHECK(pTable->rowCount()==1 && !page.findChild<QPushButton*>("buttonPlayerRemove")->isEnabled() && !page.findChild<QCheckBox*>("checkBoxRanking")->isEnabled());
	page.findChild<QPushButton*>("buttonPlayerAdd")->click();
	bench.wait(30);
	CHECK(pTable->rowCount()==2 && page.findChild<QPushButton*>("buttonPlayerRemove")->isEnabled() && page.findChild<QPushButton*>("buttonPlayerGive")->isEnabled());
	QLineEdit* pName = page.findChild<QLineEdit*>("lineEditPlayer1");
	pName->setText("Sam");
	pName->setModified(true);
	emit pName->editingFinished();
	bench.wait(30);
	CHECK(rPlayers.find("Sam") && rPlayers.rename(1, "Alex").isEmpty());
	const qint64 sam = rPlayers.find("Sam")->id;
	rPlayers.setAsk(false);
	selectExercise(bench, 4);
	bench.rExercises.play(300, 1);
	playExercise(bench);
	CHECK(rPlayers.select(sam).isEmpty());
	bench.rExercises.play(300, 1);
	playExercise(bench);
	CHECK(statistics.getAttempts(1).size()==1 && statistics.getAttempts(sam).size()==1);

	// Sam only, by default the current player, then both
	const QString one = dir.filePath("one.zip");
	const QString both = dir.filePath("both.zip");
	bench.use("export_everything", QJsonObject{{"path", one}, {"yarg_songs", false}});
	bench.use("export_everything", QJsonObject{{"path", both}, {"yarg_songs", false}, {"players", QJsonArray{"Alex", "Sam"}}});
	CHECK(bench.refuse("export_everything", QJsonObject{{"path", dir.filePath("no.zip")}, {"players", QJsonArray{"Tom"}}}).contains("Tom"));

	// Sam is removed with their results, then comes back with the file
	CHECK(bench.pWindow->findChild<Songs*>()->removePlayer(sam, Players::GUEST).isEmpty());
	CHECK(!rPlayers.isSeveral() && statistics.getAttempts(1).size()==1 && rPlayers.getCurrent()==1);
	QJsonObject found = bench.use("import_history", QJsonObject{{"path", both}, {"preview", true}});
	CHECK(found["new_attempts"]==1 && found["players"].toArray().size()==2);
	CHECK(found["players"][0]["here"]=="Alex" && found["players"][1]["here"]=="new");
	CHECK(bench.refuse("import_history", QJsonObject{{"path", both}, {"players", QJsonObject{{"Tom", "new"}}}}).contains("Tom"));
	CHECK(bench.refuse("import_history", QJsonObject{{"path", both}, {"players", QJsonObject{{"Sam", "nobody"}, {"Alex", "nobody"}}}}).contains("nobody"));
	bench.use("import_history", QJsonObject{{"path", both}});
	bench.answer(true);
	CHECK(rPlayers.isSeveral() && rPlayers.find("Sam") && statistics.getAttempts(rPlayers.find("Sam")->id).size()==1 && statistics.getAttempts(1).size()==1);

	// The window of the import
	HistoryImport::Result result;
	CHECK(bench.pWindow->importHistory(one, result, false).isEmpty());
	CHECK(result.exercises.players.size()==1 && ImportPlayersDlg::isNeeded(rPlayers, result.exercises));
	ImportPlayersDlg dialog(rPlayers, result.exercises, result.getLines());
	QComboBox* pCombo = dialog.findChild<QComboBox*>("comboBoxImported0");
	QPushButton* pAdd = dialog.findChild<QPushButton*>("buttonAddImported");
	CHECK_EQUAL(pCombo->currentText().toStdString(), "Sam");
	CHECK(dialog.getPlayers().size()==1 && dialog.getPlayers().begin()->second.id==rPlayers.find("Sam")->id);
	pCombo->setCurrentIndex(pCombo->count()-1); // Nobody
	CHECK(dialog.getPlayers().empty() && !pAdd->isEnabled());
}

TEST(playerswindow, "alone with several profiles, or not now")
{
	const QTemporaryDir dir;
	YargListener::defaultDirectory = dir.path();
	{
		ToolBench bench;
		Songs& rSongs = *bench.pWindow->findChild<Songs*>();
		Players& rPlayers = bench.rExercises.getPlayers();
		bench.use("get_players");
		rSongs.getHistory().setData(createFamilyHistory());
		bench.wait(50);
		ProfilesDlg* pDialog = bench.pWindow->findChild<ProfilesDlg*>();
		CHECK(pDialog);
		pDialog->findChild<QPushButton*>("buttonLater")->click();
		bench.wait(50);
		CHECK(!bench.pWindow->findChild<ProfilesDlg*>() && !rPlayers.isQuestionAnswered() && !rPlayers.isSeveral());
		rSongs.getHistory().setData(createFamilyHistory());
		bench.wait(50);
		CHECK(!bench.pWindow->findChild<ProfilesDlg*>()); // Not twice in the same day of work
	}
	ToolBench bench;
	Songs& rSongs = *bench.pWindow->findChild<Songs*>();
	Players& rPlayers = bench.rExercises.getPlayers();
	bench.use("get_players");
	rSongs.getHistory().setData(createFamilyHistory());
	bench.wait(50);
	ProfilesDlg* pDialog = bench.pWindow->findChild<ProfilesDlg*>();
	CHECK(pDialog);
	pDialog->findChild<QPushButton*>("buttonAlone")->click();
	bench.wait(50);
	CHECK(rPlayers.isQuestionAnswered() && !rPlayers.isSeveral() && getSongCount(rSongs)==4);
	CHECK(!bench.pWindow->findChild<QToolButton*>("buttonPlayer")->isVisible());

	// Also the profile of somebody who was removed, with this button or with OK
	for (const char* pButton : {"buttonAlone", "buttonProfilesOk"})
	{
		qint64 sam = 0;
		CHECK(rPlayers.add("Sam", &sam).isEmpty() && rPlayers.setProfiles(sam, {{"2", "Sam"}}).isEmpty());
		CHECK(rSongs.removePlayer(sam, Players::GUEST).isEmpty() && getSongCount(rSongs)==3);
		ProfilesDlg dialog(rPlayers, rSongs.getHistory().getProfiles());
		dialog.findChild<QComboBox*>("comboBoxProfile1")->setCurrentIndex(0);
		dialog.findChild<QPushButton*>(pButton)->click();
		CHECK(rPlayers.hasAllProfiles() && getSongCount(rSongs)==4);
	}
}

TEST(playerswindow, "a song of somebody else: the tab Song tells it, with the ranking of the song")
{
	const QTemporaryDir dir;
	YargListener::defaultDirectory = dir.path();
	ToolBench bench;
	Songs& rSongs = *bench.pWindow->findChild<Songs*>();
	Players& rPlayers = bench.rExercises.getPlayers();
	SongTab* pTab = bench.pWindow->findChild<SongTab*>();
	bench.pWindow->findChild<QDockWidget*>("dockWidgetSong")->raise();
	bench.use("get_players");
	SongHistory::Data data = createFamilyHistory();
	for (SongHistory::Play& rPlay : data.plays)
	{
		rPlay.songId = SongHistory::getSongId(rPlay.result); // As when YARG is read
	}
	rSongs.getHistory().setData(data);
	bench.wait(50);
	QWidget* pBanner = pTab->findChild<QWidget*>("bannerPlayer");
	QWidget* pRanking = pTab->findChild<QWidget*>("rankingSong");
	SongReport report;
	report.result = data.plays[2].result;
	bench.pWindow->findChild<SongWidget*>()->setReport(report, -1);
	bench.wait(50);
	CHECK(pBanner->isHidden() && pRanking->isHidden()); // One player

	bench.pWindow->findChild<ProfilesDlg*>()->findChild<QPushButton*>("buttonProfilesOk")->click();
	bench.wait(50);
	CHECK(!pBanner->isHidden() && pTab->findChild<QLabel*>("labelSongPlayer")->text().contains("Sam"));
	CHECK(!pRanking->isHidden());
	pTab->findChild<QPushButton*>("buttonSongPlayer")->click();
	bench.wait(50);
	CHECK(rPlayers.getCurrentName()=="Sam" && pBanner->isHidden() && !pRanking->isHidden());
	rPlayers.setRanking(false);
	bench.wait(50);
	CHECK(pRanking->isHidden());
}

TEST(playerswindow, "windows of the players: remove, give attempts, export, pictures")
{
	const QTemporaryDir dir;
	ToolBench bench;
	Players& rPlayers = bench.rExercises.getPlayers();
	CHECK(rPlayers.rename(1, "Alex").isEmpty());
	qint64 sam = 0;
	CHECK(rPlayers.add("Sam", &sam).isEmpty());
	rPlayers.setAsk(false);
	selectExercise(bench, 4);
	bench.rExercises.play(300, 1);
	playExercise(bench);

	RemovePlayerDlg removal(rPlayers, sam, 3, 4);
	CHECK_EQUAL(removal.getGiveTo(), qint64(1));
	removal.findChild<QRadioButton*>("radioButtonDelete")->setChecked(true);
	CHECK_EQUAL(removal.getGiveTo(), qint64(Players::GUEST));

	GiveAttemptsDlg give(rPlayers, 1, bench.rExercises.getStatistics());
	QTreeWidget* pTree = give.findChild<QTreeWidget*>("treeSessions");
	QPushButton* pGive = give.findChild<QPushButton*>("buttonGiveAttempts");
	CHECK(pTree->topLevelItemCount()==1 && !pGive->isEnabled() && give.getAttempts().empty());
	pTree->topLevelItem(0)->setCheckState(0, Qt::Checked);
	CHECK(pGive->isEnabled() && give.getAttempts().size()==1 && give.getPlayer()==sam);

	ExportDlg alone({}, QString());
	CHECK(!alone.findChild<QCheckBox*>("checkBoxExportPlayer0"));
	ExportDlg exportation({}, QString());
	exportation.setPlayers(rPlayers, [](qint64) {return QString();});
	QCheckBox* pAlex = exportation.findChild<QCheckBox*>("checkBoxExportPlayer0");
	QCheckBox* pSam = exportation.findChild<QCheckBox*>("checkBoxExportPlayer1");
	CHECK(pAlex->isChecked() && !pSam->isChecked() && exportation.getPlayers()==std::vector<qint64>{1});
	pAlex->setChecked(false);
	CHECK(exportation.getPlayers().empty());
	pSam->setChecked(true);
	CHECK(exportation.getPlayers()==std::vector<qint64>{sam});

	// The window opens on the picture of the player
	PictureDlg picture(rPlayers, sam);
	CHECK(picture.getPicture()==rPlayers.find(sam)->picture);
	{
		// An assistant chooses a drawing: the photo is kept for later
		QImage photo(100, 100, QImage::Format_RGB32);
		photo.fill(Qt::red);
		CHECK(photo.save(dir.filePath("photo.png")));
		bench.use("edit_players", QJsonObject{{"action", "change"}, {"player", "Alex"}, {"picture", dir.filePath("photo.png")}});
		const Players::Picture own = rPlayers.find(1)->picture;
		CHECK(own.key==Players::Picture::OWN && !rPlayers.readPicture(own.file).isNull());
		bench.use("edit_players", QJsonObject{{"action", "change"}, {"player", "Alex"}, {"picture", "fox"}});
		CHECK(rPlayers.find(1)->picture.key=="fox" && rPlayers.find(1)->picture.file==own.file && !rPlayers.readPicture(own.file).isNull());
	}
	picture.findChild<QAbstractButton*>("picture_robot")->click();
	CHECK_EQUAL(picture.getPicture().key.toStdString(), "robot");

	// An image which is not one, then a wide one: the biggest square in its middle, then a smaller one
	QFile text(dir.filePath("text.png"));
	CHECK(text.open(QIODevice::WriteOnly) && text.write("not an image")>0);
	text.close();
	QImage wide(400, 200, QImage::Format_RGB32);
	wide.fill(Qt::blue);
	CHECK(wide.save(dir.filePath("wide.png")));
	PictureCropDlg crop(rPlayers, "Sam", Players::Picture());
	CHECK(!crop.open(text.fileName()).isEmpty());
	CHECK_EQUAL(crop.open(dir.filePath("wide.png")).toStdString(), "");
	const Players::Picture biggest = crop.getPicture();
	CHECK(biggest.key==Players::Picture::OWN && !biggest.file.isEmpty());
	CHECK(qAbs(biggest.crop.width()-0.5)<0.01 && qAbs(biggest.crop.height()-1)<0.01 && qAbs(biggest.crop.center().x()-0.5)<0.01);
	crop.findChild<QSlider*>("sliderCrop")->setValue(50);
	const QRectF smaller = crop.getPicture().crop;
	CHECK(smaller.width()<0.45 && qAbs(smaller.width()*2-smaller.height())<0.01 && qAbs(smaller.center().x()-0.5)<0.01);
	rPlayers.removeUnusedPictures(); // Only tried
	CHECK(QDir(rPlayers.getDirectory()).entryList(QDir::Files).filter(biggest.file).isEmpty());
}

namespace
{
	/// Nothing is chosen in the mixer, before and after
	struct MixerSettings
	{
		MixerSettings() {QSettings().remove("Mixer");}
		~MixerSettings() {QSettings().remove("Mixer");}
	};
}

TEST(exercisewindow, "the exercise which is chosen is below the list, with its result and its options on demand")
{
	const FakeAudioOutput::Installer installer;
	WindowBench bench;
	ExercisesWidget* pWidget = bench.pWindow->findChild<ExercisesWidget*>();
	raiseDock(bench, "dockWidgetExercises");
	const auto isShown = [pWidget](const char* szName) {return pWidget->findChild<QWidget*>(szName)->isVisibleTo(pWidget);};
	const QWidget* pName = pWidget->findChild<QWidget*>("widgetExerciseName");
	CHECK(!isShown("widgetResultDetails") && !isShown("buttonSaveResult") && !isShown("buttonResultDetails"));

	// Its name, and its folder in the tip
	selectExercise(bench, 2);
	const QTreeWidgetItem* pItem = bench.pWindow->findChild<ExerciseTree*>("treeExercises")->currentItem();
	CHECK(isShown("widgetExerciseName") && !isShown("buttonSaveResult"));
	CHECK_EQUAL(pName->accessibleName().toStdString(), pItem->text(0).toStdString());
	CHECK(pName->toolTip().contains(pItem->parent()->text(0).toHtmlEscaped()));

	// The details of the result are on demand, and the choice is kept
	pWidget->findChild<QCheckBox*>("checkBoxForce")->setChecked(false); // The score of the tests has ghost notes
	bench.pWindow->findChild<Exercises*>()->play(300, 1);
	playExercise(bench);
	CHECK(isShown("buttonSaveResult") && isShown("buttonResultDetails") && !isShown("widgetResultDetails"));
	QToolButton* pDetails = pWidget->findChild<QToolButton*>("buttonResultDetails");
	pDetails->click();
	CHECK(isShown("widgetResultDetails") && isShown("buttonFindSettings"));
	CHECK(QSettings().value("ExerciseResultDetails").toBool());
	pDetails->click();
	CHECK(!isShown("widgetResultDetails") && !QSettings().value("ExerciseResultDetails").toBool());
	selectExercise(bench, 3);
	CHECK(!isShown("buttonSaveResult") && !isShown("buttonResultDetails"));

	// The options are in a menu, which is closed before a window is opened
	QMenu* pOptions = pWidget->findChild<QMenu*>("menuExerciseOptions");
	pOptions->popup(QPoint(0, 0)); // The button would wait until it is closed
	CHECK(pOptions->isVisible());
	for (const char* szName : {"checkBoxColors", "checkBoxForce", "spinBoxAccents", "spinBoxGhosts", "buttonLearnForce", "checkBoxPreciseTime", "checkBoxDrumCommands", "buttonCommandPads"})
	{
		CHECK(pOptions->findChild<QWidget*>(szName) && pOptions->findChild<QWidget*>(szName)->isVisible());
	}
	pWidget->findChild<QCheckBox*>("checkBoxColors")->click();
	CHECK(pOptions->isVisible());
	pWidget->findChild<QCheckBox*>("checkBoxColors")->click();
	bool bClosed = false;
	pWidget->disconnect(SIGNAL(signalCommandPads()));
	QObject::connect(pWidget, &ExercisesWidget::signalCommandPads, pWidget, [&]() {bClosed = !pOptions->isVisible();});
	pWidget->findChild<QPushButton*>("buttonCommandPads")->click();
	CHECK(bClosed);

	// Everything can be reached in a narrow tab
	const QWidget* pFrame = pWidget->findChild<QWidget*>("framePlay");
	pWidget->resize(pWidget->minimumSizeHint().width(), 900);
	pWidget->layout()->activate();
	QRect previous;
	for (const char* szName : {"buttonPlayExercise", "buttonPreviousExercise", "buttonNextExercise", "spinBoxTempo", "buttonTempoLadder", "buttonHearDrums", "buttonExerciseOptions"})
	{
		const QWidget* pChild = pWidget->findChild<QWidget*>(szName);
		CHECK(pChild);
		if (pChild)
		{
			const QRect rect(pChild->mapTo(pFrame, QPoint()), pChild->size());
			CHECK(pFrame->rect().contains(rect));
			CHECK(!rect.intersects(previous));
			previous = rect;
		}
	}

	// In a low tab, the list gives its place to the button to play. Otherwise it has all the height which is left
	QWidget* pList = pWidget->findChild<QWidget*>("frameList");
	QScrollArea* pArea = qobject_cast<QScrollArea*>(pWidget->parentWidget()->parentWidget());
	CHECK(pArea);
	if (pArea)
	{
		QDockWidget* pDock = bench.pWindow->findChild<QDockWidget*>("dockWidgetExercises");
		pDock->setFloating(true);
		for (int height : {480, 900})
		{
			pDock->resize(400, height);
			bench.wait(50);
			CHECK_EQUAL(pArea->verticalScrollBar()->maximum(), 0);
			CHECK(pFrame->geometry().bottom()<=pArea->viewport()->height());
		}
		CHECK(pList->height()>2*pFrame->height());
		pDock->setFloating(false);
	}
	QSettings().remove("ExerciseResultDetails");
}

TEST(mixerwindow, "the volumes are the ones of the other tabs")
{
	const MixerSettings settings;
	ToolBench bench;
	QDockWidget* pDock = bench.pWindow->findChild<QDockWidget*>("dockWidgetMixer");
	CHECK(pDock!=nullptr);
	pDock->show();
	pDock->raise();
	bench.wait(50);
	const auto getSlider = [&](const char* szName) {return pDock->findChild<QSlider*>(szName);};
	CHECK(!pDock->findChild<QWidget*>("frameMixerKit")->isVisible()); // Without the sound program there is no plugin
	CHECK(!pDock->findChild<QComboBox*>("comboBoxOutputMusic")->isVisible());

	Metronome* pMetronome = bench.pWindow->findChild<Metronome*>();
	getSlider("sliderMixerClick")->setValue(-20);
	CHECK_EQUAL(pMetronome->getUserRhythm().volume, -20);
	CHECK_EQUAL(pDock->findChild<QLabel*>("labelMixerClick")->text().toStdString(), std::string("-20 dB"));
	pDock->findChild<QToolButton*>("buttonMuteClick")->click();
	CHECK(!pMetronome->getUserRhythm().bSound);
	CHECK_EQUAL(getSlider("sliderMixerClick")->value(), -20);
	getSlider("sliderMixerClick")->setValue(-10); // Heard at once
	CHECK(pMetronome->getUserRhythm().bSound);
	bench.use("change_settings", QJsonObject{{"changes", QJsonObject{{"metronome.volume_db", -6}}}, {"reason", "Test"}});
	CHECK_EQUAL(getSlider("sliderMixerClick")->value(), -6);

	ExercisesWidget* pExercises = bench.pWindow->findChild<Exercises*>()->getWidget();
	getSlider("sliderMixerMusic")->setValue(-12);
	CHECK_EQUAL(pExercises->getMusicVolume(), 50);
	pExercises->setMusicVolume(100);
	CHECK_EQUAL(getSlider("sliderMixerMusic")->value(), 0);
	pExercises->setSongDrumsVolume(50);
	CHECK_EQUAL(getSlider("sliderMixerDrums")->value(), -12);

	// The notes of a score have their own line: the button and the slider of the tab Exercises
	pExercises->setDrums(false);
	pExercises->setDrumsVolume(50);
	CHECK_EQUAL(getSlider("sliderMixerScore")->value(), -12);
	CHECK_EQUAL(pDock->findChild<QLabel*>("labelMixerScore")->text().toStdString(), std::string("Muted"));
	getSlider("sliderMixerScore")->setValue(0); // Heard at once
	CHECK(pExercises->isDrums());
	CHECK_EQUAL(pExercises->getDrumsVolume(), 100);
	CHECK(bench.pWindow->findChild<Exercises*>()->getPlayer().getDrumsVolume()==1);
	pDock->findChild<QToolButton*>("buttonMuteScore")->click();
	CHECK(!pExercises->isDrums() && bench.pWindow->findChild<Exercises*>()->getPlayer().getDrumsVolume()==0);
	pDock->findChild<QToolButton*>("buttonSoloScore")->click();
	CHECK(!pExercises->isDrums() && bench.pWindow->findChild<Exercises*>()->getPlayer().getDrumsVolume()==1);
	pDock->findChild<QToolButton*>("buttonSoloScore")->click();
	CHECK(bench.pWindow->findChild<Exercises*>()->getPlayer().getDrumsVolume()==0);

	// The parts of the drums are only shown on demand
	CHECK(!getSlider("sliderMixerKick")->isVisible() && !pDock->findChild<QWidget*>("iconMixerKick")->isVisible());
	pDock->findChild<QToolButton*>("buttonMixerDrums")->click();
	CHECK(getSlider("sliderMixerKick")->isVisible() && pDock->findChild<QWidget*>("iconMixerKick")->isVisible());

	// Each line has its own icon
	QSet<QByteArray> icons;
	for (int i=0; i<SoundMixer::CHANNEL_COUNT; ++i)
	{
		QString key = SoundMixer::getKey(i);
		key[0] = key[0].toUpper();
		const QImage icon = pDock->findChild<QWidget*>("iconMixer"+key)->grab().toImage();
		icons.insert(QByteArray(reinterpret_cast<const char*>(icon.constBits()), icon.sizeInBytes()));
	}
	CHECK_EQUAL(int(icons.size()), int(SoundMixer::CHANNEL_COUNT));

	// Solo: the other lines are gray, and the clicks which are muted are heard without changing the setting
	const auto isGray = [&](const char* szName) {return pDock->findChild<VolumeField*>(szName)->isSilenced();};
	pDock->findChild<QToolButton*>("buttonMuteClick")->click();
	CHECK(!pMetronome->getRhythm().bSound);
	pDock->findChild<QToolButton*>("buttonSoloClick")->click();
	CHECK(pMetronome->getRhythm().bSound && !pMetronome->getUserRhythm().bSound);
	CHECK_EQUAL(pDock->findChild<QLabel*>("labelMixerClick")->text().toStdString(), std::string("-6 dB"));
	CHECK(!isGray("labelMixerClick") && isGray("labelMixerMusic") && isGray("labelMixerGuitar"));
	pDock->findChild<QToolButton*>("buttonSoloClick")->click();
	CHECK(!pMetronome->getRhythm().bSound && !isGray("labelMixerGuitar"));
	pDock->findChild<QToolButton*>("buttonMuteClick")->click();

	// The music of the song too, and a solo is never hidden
	const ExercisePlayer& rPlayer = bench.pWindow->findChild<Exercises*>()->getPlayer();
	pExercises->setMusic(false);
	CHECK(!rPlayer.isMusic());
	pDock->findChild<QToolButton*>("buttonMixerDrums")->click();
	bench.use("set_mixer", QJsonObject{{"sounds", QJsonArray{QJsonObject{{"sound", "kick"}, {"solo", true}}}}});
	CHECK(rPlayer.isMusic() && !pExercises->isMusic());
	CHECK(getSlider("sliderMixerKick")->isVisible());
	CHECK(!isGray("labelMixerKick") && !isGray("labelMixerDrums") && !isGray("labelMixerMusic") && isGray("labelMixerSnare") && isGray("labelMixerClick"));
	CHECK(bench.use("get_mixer")["sounds"][SoundMixer::KICK]["solo"].toBool());
	bench.use("set_mixer", QJsonObject{{"sounds", QJsonArray{QJsonObject{{"sound", "kick"}, {"solo", false}}}}});
	CHECK(!rPlayer.isMusic() && !isGray("labelMixerSnare"));
	pExercises->setMusic(true);

	// All the instruments but the drums at once
	CHECK(getSlider("sliderMixerVocals")->isVisible());
	pDock->findChild<QToolButton*>("buttonMixerBand")->click();
	CHECK(!getSlider("sliderMixerVocals")->isVisible() && getSlider("sliderMixerBand")->isVisible());
	pDock->findChild<QToolButton*>("buttonSoloBand")->click();
	CHECK(!isGray("labelMixerBand") && !isGray("labelMixerVocals") && !isGray("labelMixerMusic") && isGray("labelMixerDrums"));
	CHECK(!getSlider("sliderMixerVocals")->isVisible());
	pDock->findChild<QToolButton*>("buttonSoloBand")->click();
	pDock->findChild<QToolButton*>("buttonMixerBand")->click();

	// The volume can be typed, on its number or on the slider
	const auto press = [](QWidget* pWidget, int key, const QString& text=QString())
	{
		QKeyEvent event(QEvent::KeyPress, key, Qt::NoModifier, text);
		QApplication::sendEvent(pWidget, &event);
	};
	const auto getEditor = [&]() {return pDock->findChild<QLineEdit*>("labelMixerBassEditor");};
	QSlider* pBass = getSlider("sliderMixerBass");
	VolumeField* pBassVolume = pDock->findChild<VolumeField*>("labelMixerBass");
	pDock->findChild<QToolButton*>("buttonMuteBass")->click();
	if (pBassVolume->text()!="Muted") {pDock->findChild<QToolButton*>("buttonMuteBass")->click();}
	press(pBass, Qt::Key_Minus, "-");
	CHECK(getEditor() && getEditor()->text()=="-");
	getEditor()->insert("15");
	press(getEditor(), Qt::Key_Return);
	CHECK_EQUAL(pBass->value(), -15);
	CHECK_EQUAL(pBassVolume->text().toStdString(), std::string("-15 dB")); // Heard at once
	bench.wait(20);
	CHECK(!getEditor());
	QMouseEvent volumeClick(QEvent::MouseButtonPress, QPointF(5, 5), pBassVolume->mapToGlobal(QPointF(5, 5)), Qt::LeftButton, Qt::LeftButton, Qt::NoModifier);
	QApplication::sendEvent(pBassVolume, &volumeClick);
	CHECK(getEditor() && getEditor()->selectedText()=="-15");
	getEditor()->setText("3");
	press(getEditor(), Qt::Key_Escape);
	CHECK_EQUAL(pBass->value(), -15);
	bench.wait(20);
	CHECK(!getEditor());
	press(pBass, Qt::Key_3, "3");
	press(getEditor(), Qt::Key_Return);
	CHECK_EQUAL(pBass->value(), 3);
	CHECK_EQUAL(VolumeField::parse("-4,6 dB", -40, 6).value_or(99), -5);
	CHECK_EQUAL(VolumeField::parse("12", -40, 6).value_or(99), -12);
	CHECK_EQUAL(VolumeField::parse("+12", -40, 6).value_or(99), 6);
	CHECK_EQUAL(VolumeField::parse("6", -40, 0).value_or(99), -6);
	CHECK_EQUAL(VolumeField::parse("-90", -40, 6).value_or(99), -40);
	CHECK(!VolumeField::parse("", -40, 6) && !VolumeField::parse("Muted", -40, 6) && !VolumeField::parse("nan", -40, 6));

	// From a volume to another one: the second editor stays, and the slider only takes the focus after Enter
	bench.pWindow->activateWindow();
	bench.wait(50);
	VolumeField* pGuitarVolume = pDock->findChild<VolumeField*>("labelMixerGuitar");
	const auto getGuitarEditor = [&]() {return pDock->findChild<QLineEdit*>("labelMixerGuitarEditor");};
	const auto clickVolume = [](VolumeField* pVolume)
	{
		QMouseEvent event(QEvent::MouseButtonPress, QPointF(5, 5), pVolume->mapToGlobal(QPointF(5, 5)), Qt::LeftButton, Qt::LeftButton, Qt::NoModifier);
		QApplication::sendEvent(pVolume, &event);
	};
	clickVolume(pGuitarVolume);
	CHECK(getGuitarEditor() && getGuitarEditor()->hasFocus());
	getGuitarEditor()->setText("-7");
	clickVolume(pBassVolume);
	bench.wait(20);
	CHECK_EQUAL(getSlider("sliderMixerGuitar")->value(), -7);
	CHECK(!getGuitarEditor() && getEditor() && getEditor()->hasFocus());
	press(getEditor(), Qt::Key_Return);
	CHECK(pBass->hasFocus());

	// Nothing is typed: nothing changes. A sound can be muted and shown with its volume, by a solo
	pDock->findChild<QToolButton*>("buttonMuteBass")->click();
	pDock->findChild<QToolButton*>("buttonSoloBass")->click();
	CHECK_EQUAL(pBassVolume->text().toStdString(), std::string("+3 dB"));
	clickVolume(pBassVolume);
	CHECK(getEditor());
	getSlider("sliderMixerGuitar")->setFocus();
	bench.wait(20);
	CHECK(!getEditor());
	pDock->findChild<QToolButton*>("buttonSoloBass")->click();
	CHECK_EQUAL(pBassVolume->text().toStdString(), std::string("Muted"));
	pDock->findChild<QToolButton*>("buttonMuteBass")->click();

	// The editor goes with its line
	clickVolume(pBassVolume);
	const QPoint place = getEditor()->pos()-pBassVolume->pos();
	pBassVolume->move(pBassVolume->pos()+QPoint(0, 15));
	CHECK(getEditor()->pos()-pBassVolume->pos()==place);
	pDock->findChild<QToolButton*>("buttonMixerBand")->click();
	bench.wait(20);
	CHECK(!getEditor());
	pDock->findChild<QToolButton*>("buttonMixerBand")->click();

	// Each dB of the music can be reached with the arrows, even if its tab has less percents
	for (const char* szName : {"sliderMixerMusic", "sliderMixerDrums"})
	{
		getSlider(szName)->setValue(-34);
		for (int volume=-35; volume>=-39; --volume)
		{
			press(getSlider(szName), Qt::Key_Left);
			CHECK_EQUAL(getSlider(szName)->value(), volume);
		}
	}
	pExercises->setMusicVolume(50);
	CHECK_EQUAL(getSlider("sliderMixerMusic")->value(), -12);

	// YARG is closed during a song: its situation does not stay
	SoundProgram* pSoundProgram = bench.pWindow->findChild<SoundProgram*>();
	YargListener* pYarg = bench.pWindow->findChild<YargListener*>();
	QByteArray datagram(66, 0);
	datagram.replace(0, 4, "GRAY");
	datagram[4] = 5;
	datagram[6] = 2;
	datagram[7] = 1;
	datagram[40] = 9;
	pYarg->processDatagram(datagram, QHostAddress::LocalHost, 1000);
	emit pYarg->signalSong("My Song");
	CHECK_EQUAL(int(pSoundProgram->getSituation()), int(SoundProgram::IN_YARG));
	bench.wait(4300);
	CHECK_EQUAL(int(pSoundProgram->getSituation()), int(SoundProgram::ELSEWHERE));
	pYarg->processDatagram(datagram, QHostAddress::LocalHost, 6000); // It was only very slow
	bench.wait(1100);
	CHECK_EQUAL(int(pSoundProgram->getSituation()), int(SoundProgram::IN_YARG));
	datagram[6] = 1;
	pYarg->processDatagram(datagram, QHostAddress::LocalHost, 7000);
	CHECK_EQUAL(int(pSoundProgram->getSituation()), int(SoundProgram::ELSEWHERE));

	// The level of the output, without the sound program. Too loud: it is shown until a volume is changed, or a click
	OutputMeter* pMeter = pDock->findChild<OutputMeter*>("meterOutput1");
	CHECK(pMeter->isVisible() && !pDock->findChild<OutputMeter*>("meterOutput2")->isVisible());
	const auto play = [&bench](float peak)
	{
		AudioOutput::peaks[0] = AudioOutput::peaks[1] = peak;
		bench.wait(150);
	};
	play(0);
	CHECK(pMeter->getText().isEmpty() && !pMeter->isClipped());
	play(0.5f);
	CHECK_EQUAL(pMeter->getText().toStdString(), std::string("-7 dB")); // Never more than what it is
	play(1);
	CHECK_EQUAL(pMeter->getText().toStdString(), std::string("0 dB"));
	play(1.5f);
	play(0.1f);
	CHECK_EQUAL(pMeter->getText().toStdString(), std::string("Clip +4 dB"));
	QJsonObject level = bench.use("get_mixer")["levels"][0].toObject();
	CHECK(level["clipped"].toBool() && level["loudest_db"].toDouble()==3.5);
	getSlider("sliderMixerGuitar")->setValue(-3);
	bench.wait(150);
	CHECK(!pMeter->isClipped());
	play(1.5f);
	QMouseEvent click(QEvent::MouseButtonPress, QPointF(5, 5), pMeter->mapToGlobal(QPointF(5, 5)), Qt::LeftButton, Qt::LeftButton, Qt::NoModifier);
	QApplication::sendEvent(pMeter, &click);
	bench.wait(150);
	CHECK(!pMeter->isClipped());

	// Each sound has its level, which goes away with the same click
	SoundMixer* pMixer = bench.pWindow->findChild<SoundMixer*>();
	OutputMeter* pGuitar = pDock->findChild<OutputMeter*>("meterGuitar");
	CHECK(pGuitar->isVisible() && !pGuitar->isMoving());
	pMixer->getLevels()->addPeak(SoundMixer::GUITAR, 1.2f);
	bench.wait(150);
	CHECK(pGuitar->isMoving() && pGuitar->isClipped() && !pDock->findChild<OutputMeter*>("meterBass")->isMoving());
	CHECK_EQUAL(bench.use("get_mixer")["sounds"][SoundMixer::GUITAR]["loudest_db"].toDouble(), 1.6);
	QApplication::sendEvent(pGuitar, &click);
	bench.wait(150);
	CHECK(!pGuitar->isClipped());

	// Nothing is done while the tab is not seen, but what was too loud is still shown later
	QTimer* pMeterTimer = nullptr;
	for (QTimer* pTimer : pDock->findChildren<QTimer*>())
	{
		pMeterTimer = pTimer->parent()->inherits("MixerWidget") ? pTimer : pMeterTimer;
	}
	CHECK(pMeterTimer && pMeterTimer->isActive());
	bench.pWindow->findChild<QDockWidget*>("dockWidgetMetronome")->raise();
	for (int i=0; i<100 && pMeterTimer->isActive(); ++i) {bench.wait(100);}
	CHECK(!pMeterTimer->isActive());
	play(1.5f);
	pDock->raise();
	bench.wait(300);
	CHECK(pMeterTimer->isActive() && pMeter->isClipped());
	bench.use("try_mixer", QJsonObject{{"action", "reset_loudest"}});
	level = bench.use("get_mixer")["levels"][0].toObject();
	CHECK(!level["clipped"].toBool() && !level.contains("loudest_db"));

	// A double click anywhere on a slider: 0 dB
	for (const char* szName : {"sliderMixerBass", "sliderMixerMusic"})
	{
		QSlider* pSlider = getSlider(szName);
		pSlider->setValue(-20);
		const QPointF place(3, pSlider->height()/2.);
		for (QEvent::Type type : {QEvent::MouseButtonPress, QEvent::MouseButtonRelease, QEvent::MouseButtonDblClick, QEvent::MouseButtonRelease})
		{
			QMouseEvent event(type, place, pSlider->mapToGlobal(place), Qt::LeftButton, type==QEvent::MouseButtonRelease ? Qt::NoButton : Qt::LeftButton, Qt::NoModifier);
			QApplication::sendEvent(pSlider, &event);
		}
		CHECK_EQUAL(pSlider->value(), 0);
	}
	CHECK_EQUAL(pExercises->getMusicVolume(), 100);

	// The slider at its lowest place does not jump
	getSlider("sliderMixerDrums")->setValue(-30);
	getSlider("sliderMixerDrums")->setValue(-40);
	CHECK_EQUAL(pExercises->getSongDrumsVolume(), 0);
	CHECK(getSlider("sliderMixerDrums")->value()<=-30);

	// An assistant does the same, and nothing is changed by a wrong value
	bench.use("set_mixer", QJsonObject{{"sounds", QJsonArray{QJsonObject{{"sound", "guitar"}, {"volume_db", -12}}, QJsonObject{{"sound", "bass"}, {"muted", true}}}}});
	CHECK_EQUAL(getSlider("sliderMixerGuitar")->value(), -12);
	CHECK_EQUAL(pDock->findChild<QLabel*>("labelMixerBass")->text().toStdString(), std::string("Muted"));
	CHECK(bench.refuse("set_mixer", QJsonObject{{"sounds", QJsonArray{QJsonObject{{"sound", "guitar"}, {"volume_db", -3}}, QJsonObject{{"sound", "click"}, {"volume_db", 5}}}}}).contains("between"));
	CHECK_EQUAL(getSlider("sliderMixerGuitar")->value(), -12);
	CHECK(bench.refuse("set_mixer", QJsonObject{{"plugin", "Kit"}}).contains("Windows"));
	CHECK(bench.refuse("try_mixer", QJsonObject{{"action", "play_note"}}).contains("Windows"));
	CHECK(!bench.use("get_mixer")["plugins_possible"].toBool(true));

	// The volume of a muted sound can be changed, it stays muted
	const auto change = [&bench](const QJsonObject& sound) {bench.use("set_mixer", QJsonObject{{"sounds", QJsonArray{sound}}});};
	for (const QString& sound : {"click", "score", "music", "drums"})
	{
		const SoundMixer* pMixer = bench.pWindow->findChild<SoundMixer*>();
		const int channel = sound=="click" ? SoundMixer::CLICK : sound=="score" ? SoundMixer::SCORE : sound=="music" ? SoundMixer::MUSIC : SoundMixer::DRUMS;
		change(QJsonObject{{"sound", sound}, {"volume_db", -3}, {"muted", false}});
		change(QJsonObject{{"sound", sound}, {"volume_db", -10}, {"muted", true}});
		CHECK(pMixer->getLine(channel).bMuted);
		CHECK_EQUAL(pMixer->getLine(channel).volume, -10);
		change(QJsonObject{{"sound", sound}, {"volume_db", -12}});
		CHECK(pMixer->getLine(channel).bMuted);
		change(QJsonObject{{"sound", sound}, {"muted", false}});
		CHECK(!pMixer->getLine(channel).bMuted);
		CHECK_EQUAL(pMixer->getLine(channel).volume, -12);
	}
}

/// Of Qt, for its own tests: a click as the system sends it. Qt then remembers where the mouse is
Q_GUI_EXPORT void qt_handleMouseEvent(QWindow* pWindow, const QPointF& local, const QPointF& global, Qt::MouseButtons buttons, Qt::MouseButton button, QEvent::Type type, Qt::KeyboardModifiers modifiers, int timestamp);

TEST(exercisewindow, "the menus with fields have the size of their content, and only close when the user wants it")
{
	const FakeAudioOutput::Installer installer;
	WindowBench bench;
	ExercisesWidget* pWidget = bench.pWindow->findChild<ExercisesWidget*>();
	raiseDock(bench, "dockWidgetExercises");
	selectExercise(bench, 2);
	QMenu* pOptions = pWidget->findChild<QMenu*>("menuExerciseOptions");
	QMenu* pMusic = pWidget->findChild<QMenu*>("menuExerciseMusic");
	const auto getPanel = [](QMenu* pMenu) {return qobject_cast<QWidgetAction*>(pMenu->actions().front())->defaultWidget();};
	const auto getHeight = [&](QMenu* pMenu) // Of the menu, and not of the small screen of the tests
	{
		pMenu->popup(QPoint(0, 0));
		const int height = pMenu->sizeHint().height();
		CHECK(height>=getPanel(pMenu)->sizeHint().height());
		pMenu->close();
		return height;
	};

	// What is shown in it changes between two openings
	pWidget->setMusicState(true, true, false);
	const int oneVolume = getHeight(pMusic);
	pWidget->setMusicState(true, true, true);
	CHECK(getHeight(pMusic)>oneVolume);
	pWidget->setMusicState(true, true, false);
	CHECK_EQUAL(getHeight(pMusic), oneVolume);
	pWidget->setKitLimits(false, false, false, QStringList());
	const int noLimit = getHeight(pOptions);
	pWidget->setKitLimits(true, true, true, QStringList("A sound that this drum kit does not have"));
	CHECK(getHeight(pOptions)>noLimit);

	// A click beside a box, on a title or on a field which is disabled
	const auto click = [](QWidget* pTarget, const QPoint& position)
	{
		for (const QEvent::Type type : {QEvent::MouseButtonPress, QEvent::MouseButtonRelease})
		{
			QMouseEvent event(type, position, pTarget->mapToGlobal(position), Qt::LeftButton, type==QEvent::MouseButtonPress ? Qt::LeftButton : Qt::NoButton, Qt::NoModifier);
			QApplication::sendEvent(pTarget, &event);
		}
	};
	pWidget->findChild<QCheckBox*>("checkBoxForce")->setChecked(false);
	pWidget->setMusic(false);
	for (QWidget* pTarget : std::initializer_list<QWidget*>{getPanel(pOptions), getPanel(pOptions)->findChild<QLabel*>(), pWidget->findChild<QSpinBox*>("spinBoxGhosts"), pWidget->findChild<QSlider*>("sliderMusicVolume")})
	{
		QMenu* pMenu = pMusic->isAncestorOf(pTarget) ? pMusic : pOptions;
		pMenu->popup(QPoint(0, 0));
		bench.wait(50);
		click(pTarget, QPoint(2, 2));
		bench.wait(200);
		CHECK(pMenu->isVisible());
		pMenu->close();
	}

	// A second click on the button closes its menu, as the other ones. With a real mouse, Qt then does not send this click to the button which owns the menu: another one would open it again
	pWidget->setKitLimits(false, false, false, QStringList()); // Small enough to be below the button on the screen of the tests
	QToolButton* pButton = pWidget->findChild<QToolButton*>("buttonExerciseOptions");
	CHECK(pButton->menu()==pOptions && pButton->popupMode()==QToolButton::InstantPopup);
	qobject_cast<QScrollArea*>(pWidget->parentWidget()->parentWidget())->ensureWidgetVisible(pButton);
	bench.pWindow->move(QPoint(100, 20)-pButton->mapTo(pButton->window(), QPoint()));
	bench.wait(QApplication::doubleClickInterval()+50);
	const auto sendAt = [pButton](QEvent::Type type, const QPointF& position) // As the system does: to the menu when it is open
	{
		QWidget* pPopup = QApplication::activePopupWidget();
		QWindow* pTarget = (pPopup ? pPopup : pButton->window())->windowHandle();
		qt_handleMouseEvent(pTarget, pTarget->mapFromGlobal(position), position, type==QEvent::MouseButtonPress ? Qt::LeftButton : Qt::NoButton, Qt::LeftButton, type, Qt::NoModifier, 0);
		QCoreApplication::processEvents();
	};
	const auto send = [&](QEvent::Type type) {sendAt(type, pButton->mapToGlobal(QPointF(pButton->rect().center())));};
	bench.pWindow->activateWindow(); // Qt only sends the click again to an active window
	bench.wait(50);
	CHECK(QApplication::activeWindow());
	pOptions->popup(QPoint(0, 0)); // This click is for nothing: Qt would send the next one again, because this test has closed menus by itself
	for (const QEvent::Type type : {QEvent::MouseButtonPress, QEvent::MouseButtonRelease}) {sendAt(type, QPointF(-5000, -5000));}
	CHECK(!pOptions->isVisible());
	bench.wait(QApplication::doubleClickInterval()+50);
	bool bOpened = false;
	QTimer::singleShot(100, pButton, [&]()
	{
		send(QEvent::MouseButtonRelease);
		bOpened = pOptions->isVisible();
		CHECK(!pOptions->geometry().contains(pButton->mapToGlobal(pButton->rect().center())));
		send(QEvent::MouseButtonPress);
	});
	send(QEvent::MouseButtonPress);
	bench.wait(150); // If the button does not wait for its menu
	CHECK(bOpened && !pOptions->isVisible());
	send(QEvent::MouseButtonRelease);
	bench.wait(50);
	CHECK(!pOptions->isVisible());
	pOptions->close();
}

TEST(mixerwindow, "the sliders are vertical when the tab is wider than high")
{
	const MixerSettings settings;
	ToolBench bench;
	QDockWidget* pDock = bench.pWindow->findChild<QDockWidget*>("dockWidgetMixer");
	MixerWidget* pWidget = pDock->findChild<MixerWidget*>();
	pDock->show();
	pDock->raise();
	pDock->setFloating(true);
	const auto getPlace = [pDock, pWidget](const char* szName)
	{
		const QWidget* pChild = pDock->findChild<QWidget*>(szName);
		CHECK(pChild && pChild->isVisible());
		return pChild ? QRect(pChild->mapTo(pWidget, QPoint()), pChild->size()) : QRect();
	};
	const auto resize = [&](int width, int height)
	{
		pDock->resize(width, height);
		bench.wait(50);
	};

	resize(420, 800);
	CHECK(!pWidget->isVertical());
	const QRect click = getPlace("sliderMixerClick");
	CHECK(click.width()>click.height() && getPlace("meterClick").top()>=click.bottom());
	CHECK(getPlace("sliderMixerMusic").top()>click.bottom());
	bench.pWindow->findChild<SoundMixer*>()->setLine(SoundMixer::BASS, SoundMixer::Line{-9, false, SoundMixer::SAME});

	// A wide one: strips from left to right, with everything in the height of the tab
	for (int height : {500, 290})
	{
		resize(1250, height);
		CHECK(pWidget->isVertical());
		int right = -1;
		for (const char* szName : {"Click", "Score", "Music", "Drums", "Band", "Guitar", "Bass", "Keys", "Vocals", "Others"})
		{
			const QString name = szName;
			const QRect slider = getPlace(("sliderMixer"+name).toLatin1());
			const QRect meter = getPlace(("meter"+name).toLatin1());
			CHECK(slider.height()>slider.width() && slider.left()>right);
			CHECK(meter.left()>=slider.right() && meter.top()==slider.top() && meter.height()==slider.height());
			CHECK(getPlace(("iconMixer"+name).toLatin1()).bottom()<slider.top() && getPlace(("buttonSolo"+name).toLatin1()).bottom()<=slider.top());
			CHECK(getPlace(("labelMixer"+name).toLatin1()).top()>=slider.bottom());
			CHECK(pDock->widget()->rect().contains(getPlace(("labelMixer"+name).toLatin1())));
			right = meter.right();
		}
		CHECK(getPlace("meterOutput1").height()>getPlace("meterOutput1").width()/2 && getPlace("meterOutput1").left()>right);
		CHECK(getPlace("backMixerBand").contains(getPlace("sliderMixerGuitar")) && getPlace("backMixerBand").contains(getPlace("sliderMixerOthers")));
		CHECK(!getPlace("backMixerBand").intersects(getPlace("sliderMixerBand")));
	}
	CHECK_EQUAL(pDock->findChild<QSlider*>("sliderMixerBass")->value(), -9);

	// The groups and the volumes are used in the same way
	pDock->findChild<QToolButton*>("buttonMixerBand")->click();
	CHECK(!pDock->findChild<QWidget*>("sliderMixerBass")->isVisible() && !pDock->findChild<QWidget*>("backMixerBand")->isVisible());
	CHECK(!pDock->findChild<QWidget*>("backMixerDrums")->isVisible());
	pDock->findChild<QToolButton*>("buttonMixerDrums")->click();
	CHECK(pDock->findChild<QWidget*>("backMixerDrums")->isVisible() && pDock->findChild<QWidget*>("sliderMixerKick")->isVisible());
	QSlider* pKick = pDock->findChild<QSlider*>("sliderMixerKick");
	pKick->setValue(-5);
	CHECK_EQUAL(pDock->findChild<VolumeField*>("labelMixerKick")->text().toStdString(), std::string("-5 dB"));
	QMouseEvent doubleClick(QEvent::MouseButtonDblClick, QPointF(5, 5), pKick->mapToGlobal(QPointF(5, 5)), Qt::LeftButton, Qt::LeftButton, Qt::NoModifier);
	QApplication::sendEvent(pKick, &doubleClick);
	CHECK_EQUAL(pKick->value(), 0);

	// Small, it is a list again, with the same groups
	resize(600, 400);
	CHECK(!pWidget->isVertical());
	CHECK(getPlace("sliderMixerKick").width()>getPlace("sliderMixerKick").height());
	CHECK(!pDock->findChild<QWidget*>("backMixerDrums")->isVisible() && !pDock->findChild<QWidget*>("sliderMixerBass")->isVisible());
	CHECK(getPlace("sliderMixerSnare").top()>getPlace("sliderMixerKick").bottom());
}

TEST(mixerwindow, "the volume of the muted drums is found again at the next start")
{
	const MixerSettings settings;
	{
		ToolBench bench;
		SoundMixer* pMixer = bench.pWindow->findChild<SoundMixer*>();
		pMixer->setLine(SoundMixer::DRUMS, SoundMixer::Line{-12, false, SoundMixer::SAME});
		pMixer->setLine(SoundMixer::DRUMS, SoundMixer::Line{-12, true, SoundMixer::SAME});
	}
	ToolBench bench;
	SoundMixer* pMixer = bench.pWindow->findChild<SoundMixer*>();
	CHECK(pMixer->getLine(SoundMixer::DRUMS).bMuted);
	CHECK_EQUAL(pMixer->getLine(SoundMixer::DRUMS).volume, -12);
	bench.pWindow->findChild<QToolButton*>("buttonMuteDrums")->click();
	ExercisesWidget* pExercises = bench.pWindow->findChild<Exercises*>()->getWidget();
	CHECK_EQUAL(pExercises->getSongDrumsVolume(), 50);
	pExercises->setSongDrumsVolume(0); // As in the other tests
}

#ifdef SOUND_PROGRAM
TEST(mixerwindow, "the plugin and the sound card are chosen in the tab, or by an assistant")
{
	const MixerSettings settings;
	RealSoundProgram program;
	QDir(program.dir.path()).mkpath("VST3");
	CHECK(QFile::copy(TEST_PLUGIN, program.dir.filePath("VST3/Kit.vst3")));
	ToolBench bench;
	const auto waitFor = [&bench](const std::function<bool()>& condition)
	{
		for (int i=0; i<1000 && !condition(); ++i)
		{
			bench.wait(10);
		}
		CHECK(condition());
	};
	QDockWidget* pDock = bench.pWindow->findChild<QDockWidget*>("dockWidgetMixer");
	pDock->show();
	pDock->raise();
	SoundProgram* pProgram = bench.pWindow->findChild<SoundProgram*>();
	QComboBox* pPlugins = pDock->findChild<QComboBox*>("comboBoxPlugin");
	waitFor([&]() {return pPlugins->findText("eProDrums Test Kit")==1 && !pProgram->isSearching();}); // Searched when the tab is shown
	CHECK_EQUAL(pPlugins->currentIndex(), 0);
	CHECK(!pDock->findChild<QPushButton*>("buttonOpenPlugin")->isEnabled());
	const auto choose = [](QComboBox* pComboBox, int index)
	{
		pComboBox->setCurrentIndex(index);
		emit pComboBox->activated(index);
	};
	choose(pPlugins, 1);
	waitFor([&]() {return pDock->findChild<QPushButton*>("buttonOpenPlugin")->isEnabled();});

	// A hit of the drum kit is heard
	pProgram->takePeak();
	bench.send(0x99, NOTE_HIHAT_EDGE, 100);
	bench.wait(60);
	CHECK(pProgram->takePeak()>0.1f);
	CHECK(bench.use("try_mixer", QJsonObject{{"action", "play_note"}, {"note", 38}})["peak"].toDouble()>0.1);

	CHECK(bench.use("get_mixer")["levels"][0]["loudest_db"].toDouble()>-20);

	// It is silent while another sound is solo
	pDock->findChild<QToolButton*>("buttonSoloGuitar")->click();
	bench.wait(60);
	CHECK_EQUAL(bench.use("try_mixer", QJsonObject{{"action", "play_note"}, {"note", 38}})["peak"].toDouble(), 0.);
	pDock->findChild<QToolButton*>("buttonSoloKit")->click();
	CHECK(bench.use("try_mixer", QJsonObject{{"action", "play_note"}, {"note", 38}})["peak"].toDouble()>0.1);
	pDock->findChild<QToolButton*>("buttonSoloKit")->click();
	pDock->findChild<QToolButton*>("buttonSoloGuitar")->click();

	// Settings of the plugin
	Test::isDialogExpected() = true;
	onNextWindow([&](QWidget* pDialog)
	{
		CHECK_EQUAL(pDialog->objectName().toStdString(), std::string("dialogPlugin"));
		for (QRadioButton* pButton : pDialog->findChildren<QRadioButton*>())
		{
			CHECK_EQUAL(pButton->isChecked(), pButton->objectName()=="radioNotesSame");
		}
		pDialog->findChild<QRadioButton*>("radioNotesGeneral")->click();
		pDialog->findChild<QCheckBox*>("checkBoxHeardElsewhere")->click();
		qobject_cast<QDialog*>(pDialog)->accept();
	});
	pDock->findChild<QPushButton*>("buttonPluginSettings")->click();
	CHECK_EQUAL(int(pProgram->getNoteMode()), int(KitNotes::GENERAL_MIDI));
	CHECK(!pProgram->isHeard(SoundProgram::ELSEWHERE) && pProgram->isHeard(SoundProgram::IN_YARG));

	// The own notes of another drum kit are kept
	pProgram->setNotes(KitNotes::CUSTOM, {{3, 77}});
	int ownNote = -1;
	onNextWindow([&](QWidget* pDialog)
	{
		ownNote = pDialog->findChild<QTableWidget*>("tablePluginNotes")->item(0, 1)->text().toInt();
		pDialog->findChild<QSpinBox*>("spinBoxNote0")->setValue(50);
		qobject_cast<QDialog*>(pDialog)->accept();
	});
	pDock->findChild<QPushButton*>("buttonPluginSettings")->click();
	CHECK(pProgram->getCustomNotes()==(QMap<int, int>{{3, 77}, {ownNote, 50}}));
	const QJsonObject plugin = bench.use("set_mixer", QJsonObject{{"notes", "kit"}, {"heard", QJsonObject{{"elsewhere", true}}}})["plugin"].toObject();
	CHECK_EQUAL(plugin["name"].toString().toStdString(), std::string("eProDrums Test Kit"));
	CHECK(plugin["heard"]["elsewhere"].toBool() && plugin["notes"]=="kit");

	// Sound card: its outputs can have names, then they are in the tab
	onNextWindow([&](QWidget* pDialog)
	{
		CHECK_EQUAL(pDialog->objectName().toStdString(), std::string("dialogSoundCard"));
		qobject_cast<QDialog*>(pDialog)->accept();
	});
	pDock->findChild<QPushButton*>("buttonSoundCard")->click();
	Test::isDialogExpected() = false;
	pProgram->setCard(SoundProgram::Card{false, "6"});
	waitFor([&]() {return pProgram->getPairCount()==3;});
	QComboBox* pOutput = pDock->findChild<QComboBox*>("comboBoxOutputGuitar");
	CHECK(pOutput->isVisible());
	CHECK_EQUAL(pOutput->count(), 4); // And the same as the song
	bench.use("set_mixer", QJsonObject{{"output_names", QJsonArray{QJsonObject{{"output", 2}, {"name", "Headphones"}}}}, {"sounds", QJsonArray{QJsonObject{{"sound", "guitar"}, {"output", 2}}}}});
	CHECK_EQUAL(pOutput->currentText().toStdString(), std::string("3-4 Headphones"));
	choose(pOutput, 0);
	CHECK_EQUAL(bench.use("get_mixer")["sounds"][SoundMixer::GUITAR]["output"].toString().toStdString(), std::string("same"));
	CHECK(bench.refuse("set_mixer", QJsonObject{{"sounds", QJsonArray{QJsonObject{{"sound", "click"}, {"output", 4}}}}}).contains("1 to 3"));
	bench.refuse("set_mixer", QJsonObject{{"plugin", "Unknown"}});
	bench.refuse("set_mixer", QJsonObject{{"sound_card", "Unknown"}});

	// The same drum kit for the score and for the exercises
	DrumSoundsMenu* pMenu = bench.pWindow->findChild<DrumSoundsMenu*>();
	const QString sounds = QSettings().value("TrainingSongs/Sounds").toString();
	emit pMenu->aboutToShow();
	QAction* pAction = pMenu->findChild<QAction*>("actionSoundsPlugin");
	CHECK(pAction->isVisible() && pAction->isEnabled());
	CHECK_EQUAL(pAction->text().toStdString(), std::string("Drum Kit of eProDrums Test Kit"));
	pAction->trigger();
	waitFor([&]() {return pMenu->getSounds().source==Songs::ExerciseSounds::PLUGIN;});
	CHECK(pMenu->getSounds().bFound && pMenu->getSounds().missing.isEmpty() && pMenu->getWarning().isEmpty());
	CHECK_EQUAL(bench.getValue("exercises.drum_sounds").toString().toStdString(), std::string("plugin"));

	// Without a plugin: the user knows why they hear something else
	choose(pPlugins, 0);
	waitFor([&]() {return !pProgram->getState().bPluginReady;});
	pMenu->load();
	waitFor([&]() {return !pMenu->getWarning().isEmpty();});
	CHECK(pMenu->getWarning().contains("No drum plugin"));

	// This can be long with a real one: not tried again at each exercise, only if the user asks for it
	int readCount = 0;
	QObject::connect(pMenu, &DrumSoundsMenu::signalLoaded, bench.pWindow.get(), [&readCount]() {++readCount;});
	pMenu->load();
	bench.wait(200);
	CHECK_EQUAL(readCount, 0);
	pMenu->load(true);
	pMenu->load(true); // Already being read
	bench.wait(200);
	CHECK_EQUAL(readCount, 1);
	QSettings().setValue("TrainingSongs/Sounds", sounds);
}
#endif

/**
 * The tabs which are wider than high, for example at the bottom of the window.
 */
namespace
{
	/// The platform of the tests draws each character as a square: smaller ones have the usual width
	struct SmallFont
	{
		explicit SmallFont(int size=7): old(QApplication::font())
		{
			QFont font = old;
			font.setPixelSize(size);
			QApplication::setFont(font);
		}

		~SmallFont() {QApplication::setFont(old);}

		const QFont old;
	};

	struct WideTab
	{
		WideTab(WindowBench& rBench, const char* pName):
			rBench(rBench),
			pDock(rBench.pWindow->findChild<QDockWidget*>(pName))
		{
			pDock->show();
			pDock->raise();
			pDock->setFloating(true);
		}

		~WideTab() {pDock->setFloating(false);}

		void resize(int width, int height)
		{
			pDock->resize(width, height);
			rBench.wait(60);
			if (const QScrollArea* pArea = qobject_cast<QScrollArea*>(pDock->widget()))
			{
				CHECK(pArea->widget()->width()<=pArea->viewport()->width()); // Nothing is cut on the right
			}
		}

		QRect getPlace(const QWidget* pWidget) const
		{
			CHECK(pWidget && pWidget->isVisible());
			return pWidget ? QRect(pWidget->mapTo(pDock->widget(), QPoint()), pWidget->size()) : QRect();
		}

		QRect getPlace(const char* pName) const {return getPlace(pDock->findChild<QWidget*>(pName));}

		WindowBench&	rBench;
		QDockWidget*	pDock;
	};
}

TEST(columnswindow, "the color of the links follows the theme, also for the texts which are already displayed")
{
	WindowBench bench;
	QLabel label;
	label.setTextFormat(Qt::RichText);
	QString clicked;
	Songs::connectLinks(&label, [&clicked](const QString& id) {clicked = id;});
	const QString text = Songs::toLink("7", "MMMMMMMM", "MMMMMMMM");
	label.setText(text);
	label.show();
	const auto count = [&label](const QColor& color)
	{
		const QImage image = label.grab().toImage();
		int result = 0;
		for (int y=0; y<image.height(); ++y)
		{
			for (int x=0; x<image.width(); ++x)
			{
				result += image.pixelColor(x, y)==color;
			}
		}
		return result;
	};
	for (const QColor& color : {QColor(255, 0, 0), QColor(0, 255, 0)})
	{
		QPalette palette = QApplication::palette();
		palette.setColor(QPalette::Link, color);
		QApplication::setPalette(palette);
		for (int i=0; i<40 && count(color)==0; ++i) // The computer can be busy
		{
			bench.wait(50);
		}
		CHECK(count(color)>0);
	}
	CHECK_EQUAL(count(QColor(255, 0, 0)), 0);
	CHECK_EQUAL(label.text().toStdString(), text.toStdString());
	emit label.linkActivated("song:7");
	CHECK_EQUAL(clicked.toStdString(), std::string("7"));
	QApplication::setPalette(QPalette());
	bench.wait(20);
}

TEST(columnswindow, "the groups of the metronome are side by side in a wide tab")
{
	const SmallFont font;
	WindowBench bench;
	WideTab tab(bench, "dockWidgetMetronome");
	const auto isStacked = [&tab]()
	{
		const QRect play = tab.getPlace("frameMetronomePlay"), rhythm = tab.getPlace("frameMetronomeRhythm"), sound = tab.getPlace("frameMetronomeSound");
		return rhythm.top()>play.bottom() && sound.top()>rhythm.bottom() && play.left()==rhythm.left() && play.left()==sound.left();
	};
	tab.resize(420, 800);
	CHECK(isStacked());
	tab.resize(1250, 320);
	const QRect play = tab.getPlace("frameMetronomePlay"), rhythm = tab.getPlace("frameMetronomeRhythm"), sound = tab.getPlace("frameMetronomeSound");
	CHECK(rhythm.left()>play.right() && sound.left()>rhythm.right() && play.top()==rhythm.top() && play.top()==sound.top());
	tab.resize(720, 320);
	tab.resize(420, 800);
	CHECK(isStacked());
}

TEST(columnswindow, "in a wide tab, the player of the exercises is beside the list")
{
	const SmallFont font;
	WindowBench bench;
	WideTab tab(bench, "dockWidgetExercises");
	selectExercise(bench, 0);
	tab.resize(420, 800);
	CHECK(tab.getPlace("framePlay").top()>tab.getPlace("frameList").bottom());
	for (const QSize& size : {QSize(1250, 320), QSize(820, 380), QSize(720, 340)})
	{
		tab.resize(size.width(), size.height());
		const QRect list = tab.getPlace("frameList"), play = tab.getPlace("framePlay");
		CHECK(play.left()>list.right() && play.top()==list.top() && list.width()>play.width());
		CHECK(tab.getPlace("frameList").contains(tab.getPlace("treeExercises")));
		CHECK(tab.pDock->widget()->rect().contains(tab.getPlace("buttonPlayExercise")));
	}
	tab.resize(420, 800);
	CHECK(tab.getPlace("framePlay").top()>tab.getPlace("frameList").bottom() && tab.getPlace("frameList").width()==tab.getPlace("framePlay").width());
}

TEST(columnswindow, "in a wide tab, the table of the timing is beside the distribution")
{
	const SmallFont font;
	WindowBench bench;
	WideTab tab(bench, "dockWidgetTiming");
	const auto getDistribution = [&tab]() {return tab.getPlace(tab.pDock->findChild<TimingDistribution*>());};
	tab.resize(420, 800);
	const QRect before = tab.getPlace("treeTiming");
	CHECK(before.top()>getDistribution().bottom() && getDistribution().height()==100);
	tab.resize(1250, 320);
	const QRect tree = tab.getPlace("treeTiming");
	CHECK(tree.left()>getDistribution().right() && tree.top()<getDistribution().top() && getDistribution().height()>100);
	CHECK(tree.left()>tab.getPlace("pushButtonTimingClear").right() && tab.getPlace("pushButtonTimingClear").top()>getDistribution().bottom());
	tab.resize(420, 800);
	CHECK(tab.getPlace("treeTiming")==before && getDistribution().height()==100);
}

TEST(columnswindow, "in a wide tab, the button of the hi-hat is on the line of its tabs")
{
	const SmallFont font;
	WindowBench bench;
	WideTab tab(bench, "dockWidgetPadSettings");
	tab.resize(420, 800);
	const QRect before = tab.getPlace("treeViewPadSettings");
	CHECK(tab.getPlace("pushButtonLearnHiHat").top()>tab.getPlace("tabBarPadSettings").bottom() && tab.getPlace("pushButtonLearnHiHat").width()==before.width());
	tab.resize(1250, 320);
	const QRect button = tab.getPlace("pushButtonLearnHiHat");
	CHECK(button.left()>tab.getPlace("tabBarPadSettings").left() && button.top()<tab.getPlace("tabBarPadSettings").bottom());

	// The groups are in three trees, each one in only one of them, with its editors
	const std::vector<const char*> names = {"treeViewPadSettings", "treeViewPadSettings2", "treeViewPadSettings3"};
	const auto checkGroups = [&](int columns)
	{
		const QAbstractItemModel* pModel = tab.pDock->findChild<TreeViewParameters*>(names[0])->model();
		int last = 0;
		for (int i=0; i<pModel->rowCount(); ++i)
		{
			int column = -1;
			for (int j=0; j<3; ++j)
			{
				const TreeViewParameters* pTree = tab.pDock->findChild<TreeViewParameters*>(names[size_t(j)]);
				CHECK_EQUAL(pTree->isVisible(), j<columns);
				if (pTree->isVisible() && !pTree->isRowHidden(i, QModelIndex()))
				{
					CHECK(column<0);
					column = j;
					const QModelIndex& group = pModel->index(i, 0);
					CHECK(pModel->rowCount(group)==0 || pTree->indexWidget(pModel->index(0, 1, group)));
				}
			}
			CHECK(column>=last);
			last = column;
		}
		CHECK_EQUAL(last, columns-1);
	};
	checkGroups(3);
	CHECK(tab.getPlace(names[0]).top()<before.top() && tab.getPlace(names[1]).left()>tab.getPlace(names[0]).right() && tab.getPlace(names[2]).left()>tab.getPlace(names[1]).right());
	CHECK(std::abs(tab.getPlace(names[2]).width()-tab.getPlace(names[0]).width())<=1);

	// A setting of the last tree is changed there, and a hit which is ignored because of it finds it
	TreeViewParameters* pLast = tab.pDock->findChild<TreeViewParameters*>(names[2]);
	const QAbstractItemModel* pModel = pLast->model();
	const int lastRow = pModel->rowCount()-1;
	const auto getProperty = [&]() {return pModel->index(lastRow, 1).data(Qt::EditRole).value<Parameter>().getProperty();};
	TreeViewParameters* pFirst = tab.pDock->findChild<TreeViewParameters*>(names[0]);
	CHECK(pFirst->selectProperty(getProperty()));
	CHECK(pFirst->currentIndex().row()==lastRow && pLast->currentIndex().row()==lastRow && pLast->selectionModel()->isSelected(pLast->currentIndex()));
	QCheckBox* pSwitch = pLast->indexWidget(pModel->index(lastRow, 1))->findChild<QCheckBox*>();
	CHECK(pSwitch);
	const bool bBefore = pLast->isExpanded(pModel->index(lastRow, 0));
	pSwitch->click();
	bench.wait(60);
	CHECK(pLast->isExpanded(pModel->index(lastRow, 0))!=bBefore);
	pLast->indexWidget(pModel->index(lastRow, 1))->findChild<QCheckBox*>()->click();
	bench.wait(60);

	// Each tab, without the button of the hi-hat in the other ones
	QTabBar* pTabs = tab.pDock->findChild<QTabBar*>("tabBarPadSettings");
	for (int i=1; i<pTabs->count(); ++i)
	{
		pTabs->setCurrentIndex(i);
		bench.wait(60);
		CHECK(!tab.pDock->findChild<QPushButton*>("pushButtonLearnHiHat")->isVisible());
		checkGroups(3);
	}
	tab.resize(720, 340);
	checkGroups(2);
	tab.resize(420, 800);
	checkGroups(1);
	pTabs->setCurrentIndex(0);
	bench.wait(60);
	checkGroups(1);
	CHECK(tab.getPlace(names[0])==before);
}

TEST(columnswindow, "the suggestions of the analysis are side by side in a wide tab")
{
	const SmallFont font;
	WindowBench bench;
	WideTab tab(bench, "dockWidgetAnalysis");
	AnalysisWidget* pWidget = tab.pDock->findChild<AnalysisWidget*>();
	SessionAnalysis analysis;
	analysis.number = 1;
	for (int i=0; i<5; ++i)
	{
		SessionAdvisor::Suggestion suggestion;
		suggestion.id = QString::number(i);
		suggestion.title = QString("Suggestion %1").arg(i);
		suggestion.evidence = QString("Some hits are not as they should be. ").repeated(3);
		suggestion.group = i<3 ? SessionAdvisor::SETTINGS : SessionAdvisor::PLAYING;
		suggestion.bIgnored = i==4;
		analysis.result.suggestions.push_back(suggestion);
	}
	analysis.result.hitCount = 100;
	analysis.result.suggestions[0].sources = QStringList({"A <song>", "An exercise"});
	analysis.result.references.push_back({"A <song>", 0, 10, 5, 8, true});
	analysis.result.songNames << "A <song>";
	const auto getCards = [&]()
	{
		std::vector<QRect> places;
		for (int i=0; i<5; ++i)
		{
			for (const QFrame* pCard : pWidget->findChildren<QFrame*>("analysisCard"))
			{
				if (pCard->property("suggestion").toString()==QString::number(i) && !pCard->isHidden())
				{
					places.push_back(tab.getPlace(pCard));
				}
			}
		}
		CHECK_EQUAL(int(places.size()), 5);
		places.push_back(tab.getPlace("labelPadHistoryTitle")); // Always after the cards
		return places;
	};
	const auto check = [&](bool bWide)
	{
		const std::vector<QRect>& places = getCards();
		int columns = 1;
		for (size_t i=1; i<places.size(); ++i)
		{
			const bool bNext = places[i].left()>places[i-1].right();
			columns += bNext;
			CHECK(bNext || places[i].top()>places[i-1].bottom());
		}
		CHECK(bWide ? columns==3 : columns==1);
	};
	tab.resize(440, 800);
	pWidget->setAnalyses({analysis}, 0);
	bench.wait(60);
	check(false);
	QLabel* pTitle = pWidget->findChild<QLabel*>("labelSuggestionTitle");
	CHECK(pTitle->text().contains("<a href=\"song:A &lt;song&gt;\">A &lt;song&gt;</a>, <a href=\"exercise:An exercise\">An exercise</a></small>"));
	CHECK(pWidget->findChild<QLabel*>("labelAnalysisResults")->text().contains("<a href=\"song:A &lt;song&gt;\">"));
	CHECK_EQUAL(useMenu([pTitle]() {emit pTitle->linkActivated("song:A <song>");}).join(',').toStdString(), std::string("This song is not in the folders of YARG."));
	tab.resize(1250, 320);
	check(true);

	// Another analysis while there are several columns: the cards are replaced
	analysis.result.suggestions[1].title = "Something else";
	pWidget->setAnalyses({analysis, analysis}, 1);
	bench.wait(60);
	check(true);
	CHECK(pWidget->findChild<QComboBox*>("comboAnalyses")->isVisible());
	tab.resize(440, 800);
	check(false);
	pWidget->setAnalyses({}, -1);
	tab.resize(1250, 320);
	for (const QFrame* pCard : pWidget->findChildren<QFrame*>("analysisCard")) {CHECK(pCard->isHidden());} // Deleted later
	CHECK(tab.getPlace("labelAnalysisMessage").top()>tab.getPlace("buttonAnalyze").bottom());
}

TEST(columnswindow, "the progress and the report of a song are in several columns in a wide tab")
{
	const QTemporaryDir dir;
	YargListener::defaultDirectory = dir.path();
	const SmallFont font;
	WindowBench bench;
	{
		WideTab tab(bench, "dockWidgetWeek");
		tab.resize(420, 800);
		CHECK(tab.getPlace("buttonWeekPrevious").top()>tab.getPlace("buttonPeriodWeek").bottom());
		CHECK(tab.getPlace("labelWeekObjectives").left()==tab.getPlace(tab.pDock->findChild<QLabel*>("labelWeekSongs")->parentWidget()).left());
		tab.resize(1250, 320);
		CHECK(tab.getPlace("buttonWeekPrevious").left()>tab.getPlace("buttonPeriodAll").right() && tab.getPlace("buttonWeekPrevious").top()<tab.getPlace("buttonPeriodAll").bottom());
		CHECK(tab.getPlace("labelWeekObjectivesHelp").left()==tab.getPlace("labelWeekObjectives").left());
		CHECK(tab.getPlace("labelWeekObjectives").left()>tab.getPlace("labelWeekExercises").right());
		tab.resize(720, 340);
		tab.resize(420, 800);
		CHECK(tab.getPlace("labelWeekObjectives").top()>tab.getPlace("labelWeekRecords").bottom());
	}
	{
		WideTab tab(bench, "dockWidgetSong");
		SongReport report;
		report.result.song = "A Song";
		report.result.noteCount = 100;
		SongResult::Attempt attempt{};
		attempt.key = "first";
		for (int i=0; i<3; ++i)
		{
			report.result.attempts.push_back(attempt);
		}
		bench.pWindow->findChild<SongWidget*>()->setReport(report, -1);
		for (const QSize& size : {QSize(420, 800), QSize(1250, 320), QSize(820, 380), QSize(720, 340), QSize(1900, 300), QSize(420, 800)})
		{
			tab.resize(size.width(), size.height());
			CHECK(tab.getPlace("buttonThisSong").bottom()<tab.getPlace("labelSongName").top());
		}
		bench.pWindow->findChild<QPushButton*>("buttonAllSongs")->click();
		for (const QSize& size : {QSize(420, 800), QSize(1250, 320), QSize(820, 380), QSize(420, 800)})
		{
			tab.resize(size.width(), size.height());
		}
	}
}

TEST(columnswindow, "with large characters, nothing is cut in a wide tab")
{
	const QTemporaryDir dir;
	YargListener::defaultDirectory = dir.path();
	for (int size : {12, 20})
	{
		const SmallFont font(size);
		WindowBench bench;
		for (const char* pName : {"dockWidgetExercises", "dockWidgetMetronome", "dockWidgetWeek", "dockWidgetAnalysis"})
		{
			WideTab tab(bench, pName);
			bench.wait(60); // Its content can be written when it is displayed
			const QWidget* pContent = qobject_cast<QScrollArea*>(tab.pDock->widget())->widget();
			const int minimum = pContent->minimumSizeHint().width()+50; // One thing below the other
			for (int width : {1250, 760, 1900, 820})
			{
				if (width>minimum)
				{
					tab.resize(width, 340);
				}
			}
		}
	}
}

TEST(columnswindow, "a tab which is moved to the bottom of the window, then back to the left")
{
	const SmallFont font;
	WindowBench bench;
	bench.pWindow->resize(1400, 900);
	for (const char* pName : {"dockWidgetMetronome", "dockWidgetExercises", "dockWidgetPadSettings", "dockWidgetWeek", "dockWidgetTiming"})
	{
		QDockWidget* pDock = bench.pWindow->findChild<QDockWidget*>(pName);
		const auto move = [&](Qt::DockWidgetArea area, const QSize& size)
		{
			bench.pWindow->addDockWidget(area, pDock);
			pDock->show();
			pDock->raise();
			bench.pWindow->resizeDocks({pDock}, {size.width()}, Qt::Horizontal);
			bench.pWindow->resizeDocks({pDock}, {size.height()}, Qt::Vertical);
			bench.wait(80);
			return TabShape::isWide(pDock->widget());
		};
		CHECK(move(Qt::BottomDockWidgetArea, QSize(1400, 300)));
		CHECK(pDock->height()<400); // The content does not push the other ones
		if (pDock->findChild<QWidget*>("framePlay"))
		{
			CHECK(pDock->findChild<QWidget*>("framePlay")->y()==pDock->findChild<QWidget*>("frameList")->y());
		}
		if (pDock->findChild<QWidget*>("treeViewPadSettings2"))
		{
			CHECK(pDock->findChild<QWidget*>("treeViewPadSettings2")->isVisible());
		}
		CHECK(!move(Qt::LeftDockWidgetArea, QSize(400, 800)));
		if (pDock->findChild<QWidget*>("framePlay"))
		{
			CHECK(pDock->findChild<QWidget*>("framePlay")->y()>pDock->findChild<QWidget*>("frameList")->y());
		}
		if (pDock->findChild<QWidget*>("treeViewPadSettings2"))
		{
			CHECK(!pDock->findChild<QWidget*>("treeViewPadSettings2")->isVisible());
		}
	}
}

TEST(columnswindow, "a guide finds each pad setting, in any column")
{
	const SmallFont font;
	WindowBench bench;
	WideTab tab(bench, "dockWidgetPadSettings");
	GuideTarget::Context context;
	context.pWindow = bench.pWindow.get();
	context.panels["pad_settings"] = tab.pDock;
	QStringList narrow;
	for (const QSize& size : {QSize(400, 800), QSize(1250, 320)})
	{
		tab.resize(size.width(), size.height());
		for (const char* pItem : {"Open becomes", "Open by speed", "Maximum position"})
		{
			CHECK_EQUAL(GuideTarget::find(context, QJsonObject{{"item", pItem}, {"in", "pad_settings"}}, true).error.toStdString(), std::string());
		}
		// Each setting is listed once
		QStringList items;
		for (const QJsonValue& object : GuideTarget::list(context, "pad_settings")["objects"].toArray())
		{
			for (const QJsonValue& item : object["items"].toArray()) {items << item.toString();}
		}
		CHECK(items.size()>10);
		CHECK(narrow.isEmpty() || narrow==items);
		narrow = items;
	}
}

TEST(guide, "the search in the guides, and their window")
{
	GuideSandbox sandbox;
	WindowBench bench;
	Guide* pGuide = bench.pWindow->getGuide();
	const Guide::Documents& provided = Guide::getProvided();
	const auto getNames = [&provided](const QString& text)
	{
		QStringList names;
		for (const Guide::Found& found : Guide::search(provided, text))
		{
			names << provided[size_t(found.index)].name;
		}
		return names;
	};

	// What a drummer types, and the guide which answers
	const std::vector<std::pair<const char*, const char*>> questions =
	{
		{"double hits", "double-hits"}, {"DOUBLE  hit", "double-hits"}, {"hihat learn", "learn-hi-hat"}, {"hi-hat learn", "learn-hi-hat"}, {"Hi Hat half open", "hi-hat-settings"}, {"chameleon", "crashes"}, {"buffer", "crashes"},
		{"loopmidi", "first-start"}, {"bluetooth", "sound-delay"}, {"vst", "drum-plugin"}, {"asio", "sound-card"}, {"pdf", "print-score"}, {"full screen", "full-screen"}, {"acoustic", "follow-score"}, {"playlist", "setlists"},
		{"family", "players"}, {"backup", "backups"}, {"mcp", "assistant"}, {"dark", "window"}, {"undo", "configuration"}, {"flam", "flams"}, {"cross stick", "drum-zones"}, {"tap", "find-tempo"}, {"mute", "silent-measures"},
		{"cymbals", "drum-zones"}, {"how to save", "configuration"}, {"remove the double hits", "double-hits"}, {"metronomes", "metronome"}, {"objectives", "objectives"},
		{"solo", "mixer"}, {"ghost notes", "exercise-options"}, {"udp", "yarg"}, {"full combo", "objectives"}, {"statistics", "exercise-statistics"}, {"podium", "ranking"}, {"highway", "yarg-exercise"}
	};
	for (const auto& question : questions)
	{
		const QStringList names = getNames(question.first);
		const int rank = int(names.indexOf(question.second));
		if (rank<0 || rank>2)
		{
			std::cerr << "  " << question.first << ": " << names.mid(0, 4).join(", ").toStdString() << std::endl;
		}
		CHECK(rank>=0 && rank<=2);
	}
	CHECK(!getNames("toms").isEmpty() && !getNames("how to").isEmpty() && !getNames("bass").isEmpty());
	CHECK(getNames("").isEmpty() && getNames(" - ").isEmpty() && getNames("double nothinglikethis").isEmpty());
	CHECK(!getNames("at").contains("learn-hi-hat")); // The beginning of a word, not the middle of "hat"

	Guide::Documents accents(1);
	accents[0].title = QString::fromUtf8("R\xc3\xa9gler la caisse");
	accents[0].steps.resize(3);
	accents[0].steps[0].text = "Open the tab";
	accents[0].steps[1].text = "Nothing";
	accents[0].steps[2].title = "The snare";
	accents[0].steps[2].text = "**Hit** it";
	CHECK(Guide::search(accents, "regler").size()==1 && Guide::search(accents, QString::fromUtf8("R\xc3\x89GLER"))[0].step==-1);
	CHECK(Guide::search(accents, "snare hit")[0].step==2 && Guide::search(accents, "regler snare")[0].step==2);

	// The window: by category, then only what is searched
	Guide::Document mine = accents[0];
	CHECK(Guide::save(mine).isEmpty());
	bool bChecked = false;
	Test::isDialogExpected() = true;
	onNextWindow([&](QWidget* pDialog)
	{
		CHECK_EQUAL(pDialog->objectName().toStdString(), std::string("dialogGuides"));
		QTreeWidget* pTree = pDialog->findChild<QTreeWidget*>("treeGuides");
		QLineEdit* pEdit = pDialog->findChild<QLineEdit*>("editGuideSearch");
		QPushButton* pStart = pDialog->findChild<QPushButton*>("buttonStartGuide");
		QLabel* pDetails = pDialog->findChild<QLabel*>("labelGuideDetails");
		CHECK(pEdit->hasFocus());
		int count = 0;
		for (int i=0; i<pTree->topLevelItemCount(); ++i)
		{
			CHECK(pTree->topLevelItem(i)->isExpanded() && !(pTree->topLevelItem(i)->flags() & Qt::ItemIsSelectable));
			count += pTree->topLevelItem(i)->childCount();
		}
		CHECK_EQUAL(count, int(provided.size())+1);
		CHECK_EQUAL(pTree->topLevelItem(pTree->topLevelItemCount()-1)->text(0).toStdString(), std::string("My guides"));
		CHECK(pDialog->findChild<QLabel*>("labelGuideCount")->text()==QString("%1 guides").arg(count));
		CHECK(pTree->currentItem() && pStart->isEnabled() && pDetails->text().contains(provided[0].title));

		// The arrows go from one guide to the next one, never on a category
		for (QWidget* pFocus : {static_cast<QWidget*>(pEdit), static_cast<QWidget*>(pTree)})
		{
			for (int key : {Qt::Key_Down, Qt::Key_Up})
			{
				int moves = 0;
				for (QTreeWidgetItem* pBefore = nullptr; pBefore!=pTree->currentItem() && moves<200; ++moves)
				{
					pBefore = pTree->currentItem();
					QKeyEvent event(QEvent::KeyPress, key, Qt::NoModifier);
					QApplication::sendEvent(pFocus, &event);
					CHECK(pStart->isEnabled());
				}
				CHECK_EQUAL(moves, count);
			}
			CHECK(pDetails->text().contains(provided[0].title));
			for (int key : {Qt::Key_PageDown, Qt::Key_PageDown, Qt::Key_PageDown, Qt::Key_PageDown, Qt::Key_PageUp, Qt::Key_PageUp, Qt::Key_PageUp, Qt::Key_PageUp, Qt::Key_PageUp, Qt::Key_PageUp})
			{
				QKeyEvent event(QEvent::KeyPress, key, Qt::NoModifier);
				QApplication::sendEvent(pFocus, &event);
				CHECK(pStart->isEnabled());
			}
			CHECK(pDetails->text().contains(provided[0].title));
		}

		pEdit->setText("double hits");
		CHECK(pTree->topLevelItemCount()<count && pTree->currentItem()==pTree->topLevelItem(0) && pTree->topLevelItem(0)->text(0)=="Remove the double hits");
		pEdit->setText("loud click late"); // Only in the text of a step
		CHECK(pTree->topLevelItemCount()>0);
		pEdit->setText("nothinglikethis");
		CHECK(pTree->topLevelItemCount()==0 && !pStart->isEnabled() && pDetails->text().contains("help") && pDialog->findChild<QLabel*>("labelGuideCount")->text().startsWith("No guide"));
		pStart->click();
		CHECK(pDialog->isVisible());

		// The arrows choose a guide while the focus stays in the search, and Enter starts it
		pEdit->setText("metronome");
		CHECK(pTree->topLevelItemCount()>2);
		QKeyEvent down(QEvent::KeyPress, Qt::Key_Down, Qt::NoModifier);
		QApplication::sendEvent(pEdit, &down);
		CHECK(pTree->currentItem()==pTree->topLevelItem(1));
		const QString title = pTree->currentItem()->text(0);
		QKeyEvent enter(QEvent::KeyPress, Qt::Key_Return, Qt::NoModifier);
		QApplication::sendEvent(pEdit, &enter);
		CHECK(!pDialog->isVisible());
		bChecked = true;
		QTimer::singleShot(0, qApp, [&, title]() {CHECK(pGuide->isRunning() && pGuide->getDocument().title==title);});
	});
	emit bench.pWindow->findChild<QMenu*>("menuGuides")->aboutToShow();
	bench.pWindow->findChild<QAction*>("actionSearchGuide")->trigger();
	bench.wait(50);
	CHECK(bChecked && pGuide->isRunning());
	pGuide->stop();

	// Closed without a choice: no guide
	onNextWindow([](QWidget*) {});
	bench.pWindow->findChild<QAction*>("actionSearchGuide")->trigger();
	CHECK(!pGuide->isRunning());
	Test::isDialogExpected() = false;
}

namespace
{
	/// Follows a guide as a user: clicks on what each step shows, answers its questions, closes the windows at the end
	class GuideWalker
	{
	public:
		GuideWalker(WindowBench& rBench): _rBench(rBench), _pGuide(rBench.pWindow->getGuide()) {}

		/// @return Steps whose target was never on the screen: "guide step: target"
		QStringList walk(const Guide::Document& document, int step=0)
		{
			_missing.clear();
			_step = -1;
			++_run;
			CHECK(_pGuide->start(document, step).isEmpty());
			tick(_run);
			QElapsedTimer clock;
			clock.start();
			while ((_pGuide->isRunning() || QApplication::activeModalWidget() || QApplication::activePopupWidget()) && clock.elapsed()<20000)
			{
				_rBench.wait(5);
			}
			CHECK(!_pGuide->isRunning() && !QApplication::activeModalWidget());
			_pGuide->stop();
			return _missing;
		}

		int getAssistantCount() const {return _assistants;}

	private:
		void closePopups()
		{
			while (QWidget* pPopup = QApplication::activePopupWidget())
			{
				pPopup->close();
			}
		}

		/// A window opened by a click keeps the caller busy until it is closed: the next tick is asked first
		void tick(int run)
		{
			QTimer::singleShot(15, qApp, [this, run]()
			{
				if (run!=_run)
				{
					return;
				}
				if (!_pGuide->isRunning())
				{
					closePopups();
					if (QDialog* pDialog = qobject_cast<QDialog*>(QApplication::activeModalWidget()))
					{
						tick(run);
						pDialog->reject();
					}
					return;
				}
				tick(run);
				follow();
			});
		}

		/// The assistant that a step shows is opened: the bubble, which waits for its target, must not be on its buttons
		void openAssistant(const GuideTarget::Place& place)
		{
			_bAssistant = true;
			QWidget* pBefore = QApplication::activeModalWidget();
			QTimer::singleShot(800, qApp, [this, pBefore]()
			{
				QDialog* pDialog = qobject_cast<QDialog*>(QApplication::activeModalWidget());
				CHECK(pDialog && pDialog!=pBefore);
				if (pDialog && pDialog!=pBefore)
				{
					const GuideBubble* pBubble = _pGuide->getBubble();
					CHECK(pBubble->isVisible());
					const QRect box = pBubble->geometry().adjusted(16, 16, -16, -16);
					for (const QAbstractButton* pButton : pDialog->findChildren<QAbstractButton*>())
					{
						CHECK(!pButton->isVisible() || !box.intersects(QRect(pButton->mapToGlobal(QPoint(0, 0)), pButton->size())));
					}
					++_assistants;
					pDialog->reject();
				}
				_bAssistant = false;
			});
			clickInGuide(place.pHost, place.getBounds().center());
		}

		void follow()
		{
			if (_bAssistant)
			{
				return;
			}
			const int index = _pGuide->getStep();
			const Guide::Step step = _pGuide->getDocument().steps[size_t(index)];
			if (index!=_step)
			{
				_step = index;
				_waits = 0;
				_clicks = 0;
				if (!step.target.contains("menu"))
				{
					closePopups();
				}
			}
			_pGuide->refresh();
			const GuideTarget::Place place = _pGuide->getPlace();
			if (!place.isFound() && !step.target.isEmpty() && ++_waits<12)
			{
				return;
			}
			if (!step.target.isEmpty() && !place.isFound())
			{
				_missing << QString("%1 %2: %3").arg(_pGuide->getDocument().name).arg(index+1).arg(QString(QJsonDocument(step.target).toJson(QJsonDocument::Compact)));
				_pGuide->next();
			}
			else if (step.target["object"].toString().startsWith("pushButtonLearn") && !_clicks++)
			{
				openAssistant(place);
			}
			else if (!step.answers.empty())
			{
				findGuideAnswer(_pGuide, step.answers[0].text)->click();
			}
			else if (step.text.contains("**Right-click**", Qt::CaseInsensitive) && !_clicks++)
			{
				QWidget* pHost = place.pHost;
				const QPoint position = place.getBounds().center().toPoint();
				QWidget* pChild = pHost->childAt(position);
				pChild = pChild ? pChild : pHost;
				QContextMenuEvent event(QContextMenuEvent::Mouse, pChild->mapFrom(pHost, position), pHost->mapToGlobal(position));
				QApplication::sendEvent(pChild, &event);
			}
			else if (step.isAdvancedByClick() && _clicks++<4)
			{
				if (QMenu* pMenu = qobject_cast<QMenu*>(place.pHost))
				{
					// The mouse has not moved since the menu is open: Qt would ignore the click
					const QPointF position(10, place.getBounds().center().y()); // The screen of the tests is narrower than a menu
					QAction* pAction = pMenu->actionAt(position.toPoint());
					CHECK(pAction!=nullptr);
					if (place.bOnTheWay)
					{
						pMenu->setActiveAction(pAction);
						return;
					}
					QMouseEvent event(QEvent::MouseButtonPress, position, pMenu->mapToGlobal(position), Qt::LeftButton, Qt::LeftButton, Qt::NoModifier);
					QApplication::sendEvent(pMenu, &event);
					closePopups();
					pAction->trigger();
					return;
				}
				clickInGuide(place.pHost, place.getBounds().center());
			}
			else
			{
				_pGuide->next();
			}
		}

		WindowBench&	_rBench;
		Guide*			_pGuide;
		QStringList		_missing;
		int				_run = 0;
		int				_step = -1;
		int				_waits = 0;
		int				_clicks = 0;
		int				_assistants = 0;
		bool			_bAssistant = false;
	};
}

/**
 * The guides speak about the real buttons: each one is followed until its end, and everything that it shows must be on the screen.
 */
TEST(guidesteps, "each provided guide can be followed in the window")
{
	GuideSandbox sandbox;
	const QTemporaryDir dir;
	const QString yargBefore = YargListener::defaultDirectory;
	YargListener::defaultDirectory = dir.path();
	{
#ifdef SOUND_PROGRAM
		const MixerSettings settings;
		RealSoundProgram program; // The plugin and the sound card are in the mixer
#endif
		ToolBench bench;
		Songs& rSongs = *bench.pWindow->findChild<Songs*>();
		bench.pWindow->findChild<QPushButton*>("buttonSongs")->click();
		for (int i=0; i<500 && !(rSongs.getHistory().isRead() && !rSongs.getHistory().isReading()); ++i)
		{
			bench.wait(10);
		}
		FakeHistory history;
		history.today = QDate::currentDate();
		for (int song=0; song<6; ++song)
		{
			const QString title = QString("Song %1").arg(song+1);
			history.addSong(title, song<4 ? "Rock" : "Metal", 3, 100+20*song);
			for (int day : {20, 10, 2})
			{
				SongHistory::Play& rPlay = history.addPlay(title, day+song, song==5 ? 99.6 : 80+song*3);
				history.addRow(rPlay, "0.0 0.5 24.5", SongBeats::MEDIUM, 100, {0.03, 0.03, 0.03});
				if (song<4)
				{
					history.addRow(rPlay, "0.0 0.5 24.5 36.0", SongBeats::MEDIUM, 25, {0.1, 0.05, 0.05, 0.7});
				}
			}
		}
		rSongs.getHistory().setData(history.data);
		selectExercise(bench, 0);
		bench.send(0x99, inputNote(Pad::SNARE), 100); // A session to replay
		bench.wait(100);

		// What is only there after a song, or with two players: the guide says it, and these widgets exist
		const QStringList later = {"songAdvice", "songCurve", "comboBoxSongCompare", "songHardSpots", "buttonSongScore", "buttonPlayer", "buttonRanking", "buttonMusic", "widgetBand"};
#ifdef SOUND_PROGRAM
		const QStringList mixer;
#else
		const QStringList mixer = {"comboBoxPlugin", "buttonOpenPlugin", "buttonPluginSettings", "sliderMixerKit", "buttonSoundCard", "radioWindows", "radioAsio", "tableOutputs", "Close"};
#endif
		for (const QString& name : later)
		{
			CHECK(bench.pWindow->findChild<QWidget*>(name)!=nullptr);
		}
		Test::isDialogExpected() = true;
		GuideWalker walker(bench);
		for (const Guide::Document& document : Guide::getProvided())
		{
			bench.pWindow->findChild<QTabBar*>("tabsLists")->setCurrentIndex(0); // My Scores is empty here
			const bool bStopped = document.name=="first-start"; // The devices are only there when eProDrums is stopped, as the guide says
			if (bStopped)
			{
				bench.clickOnRun("Running");
			}
			if (document.name=="exercise-report") // It tells to play an exercise first
			{
				selectExercise(bench, 0);
				bench.pWindow->findChild<QSpinBox*>("spinBoxTempo")->setValue(290);
				bench.pWindow->findChild<QPushButton*>("buttonPlayExercise")->click();
				playExercise(bench);
			}
			if (document.name=="yarg-career") // With songs that the game can find
			{
				SongHistory::Data data = rSongs.getHistory().getData();
				for (auto& rSong : data.songs)
				{
					rSong.second.path = "songs/"+rSong.first;
					rSong.second.checksum = QCryptographicHash::hash(rSong.first.toUtf8(), QCryptographicHash::Sha1);
				}
				rSongs.getHistory().setData(data);
			}
			QStringList missing = walker.walk(document);
			for (size_t i=0; i<document.steps.size(); ++i)
			{
				// The other answers of the questions
				if (!document.steps[i].id.isEmpty())
				{
					missing << walker.walk(document, int(i));
				}
			}
			// As the next guide expects the window: no exercise which plays, and the drum kit is started
			bench.pWindow->findChild<Exercises*>()->stop();
			if (!bench.pWindow->findChild<QWidget*>("scoreWindow")->isHidden())
			{
				bench.pWindow->findChild<QPushButton*>("buttonLeaveFullScreen")->click();
			}
			if (bench.pWindow->findChild<QPushButton*>("pushButtonRun")->text()=="Start")
			{
				bench.clickOnRun("Start");
			}
			missing.removeDuplicates();
			for (const QString& step : missing)
			{
				const QString name = step.section("\"", 3, 3);
				const bool bLater = later.contains(name) || mixer.contains(name);
				if (!bLater)
				{
					std::cerr << "  not displayed: " << step.toStdString() << std::endl;
				}
				CHECK(bLater);
			}
		}
		CHECK(walker.getAssistantCount()>=5); // Double hits, min velocity, hi-hat in two guides, sound delay
		Test::isDialogExpected() = false;
	}
	YargListener::defaultDirectory = yargBefore;
}

/**
 * The careers for YARG: the list, one career, its criteria, then YARG and the assistant.
 */
TEST(windowcareers, "careers for YARG")
{
	const QTemporaryDir dir;
	const QString yargBefore = YargListener::defaultDirectory;
	YargListener::defaultDirectory = dir.path();
	const QString edition = dir.filePath("release");
	QDir().mkpath(edition+"/custom");
	ToolBench bench;
	Songs& rSongs = *bench.pWindow->findChild<Songs*>();
	YargCareers& rCareers = rSongs.getYargCareers();
	YargCareersWidget* pCareers = bench.pWindow->findChild<YargCareersWidget*>();
	QTabWidget* pTabs = bench.pWindow->findChild<QTabWidget*>("tabSongs");
	bench.pWindow->resize(1300, 850);
	bench.pWindow->findChild<QPushButton*>("buttonSongs")->click();
	pTabs->setCurrentWidget(pCareers);
	for (int i=0; i<500 && (!rSongs.getHistory().isRead() || rSongs.getHistory().isReading()); ++i) {bench.wait(10);}

	FakeHistory history;
	history.today = QDate::currentDate();
	for (int i=0; i<80; ++i)
	{
		const QString title = QString("Song %1").arg(i, 2, 10, QChar('0'));
		history.addSong(title, i%2 ? "Rock" : "Metal", i%7, 90+i, 150+i);
		SongHistory::Song& rSong = history.data.songs[title];
		rSong.artist = QString("Artist %1").arg(i);
		rSong.path = dir.filePath(title);
		rSong.checksum = QByteArray::number(1000+i);
		for (int technique=0; technique<SongTechniques::COUNT; ++technique) {rSong.techniques.set(technique, 0);}
		rSong.techniques.set(SongTechniques::TRIPLETS, i%3==0 ? 80 : 0);
	}
	history.addPlay("Song 01", 3, 97).result.editionDirectory = edition;
	rSongs.getHistory().setData(history.data);
	{
		// Only the explanation, in the whole frame
		const QLabel* pEmpty = pCareers->findChild<QLabel*>("labelNoCareer");
		const QWidget* pHeader = pCareers->findChild<QWidget*>("headerCareers");
		CHECK(pEmpty->isVisible() && !pHeader->isVisible());
		CHECK(pEmpty->height()>pEmpty->parentWidget()->height()/2);
	}
	CHECK(!pCareers->findChild<QPushButton*>("buttonOpenCareer")->isEnabled());

	// A career with one click
	const auto click = [&](const char* szName, int index=0)
	{
		QList<QPushButton*> buttons = pCareers->findChildren<QPushButton*>(szName);
		buttons.removeIf([](const QPushButton* pButton) {return !pButton->isVisible();});
		CHECK(index<buttons.size());
		if (index<buttons.size()) {buttons[index]->click();}
		bench.wait(20);
	};
	const auto getCareer = [&](size_t index=0) -> const YargCareer& {return rCareers.getCareers()[index];};
	click("buttonNewCareer");
	CHECK_EQUAL(int(pCareers->getPage()), int(YargCareersWidget::PAGE_NEW));
	click("buttonCancelCareer");
	CHECK(rCareers.getCareers().empty() && pCareers->getPage()==YargCareersWidget::PAGE_LIST);
	click("buttonNewCareer");
	click("buttonCreateCareer");
	CHECK_EQUAL(int(rCareers.getCareers().size()), 1);
	CHECK_EQUAL(int(pCareers->getPage()), int(YargCareersWidget::PAGE_CAREER));
	CHECK_EQUAL(getCareer().getSongCount(), 30);
	const auto getVisible = [&](const char* szName)
	{
		QStringList texts;
		for (const QLabel* pLabel : pCareers->findChildren<QLabel*>(szName))
		{
			if (pLabel->isVisible()) {texts << pLabel->text();}
		}
		return texts;
	};
	CHECK(getVisible("labelTierName")==QStringList({"Warm-up", "Steady", "Faster", "Solid", "Hard", "Final"}));
	CHECK_EQUAL(int(getVisible("labelCareerSong").size()), 5); // Only the first tier is open
	CHECK_EQUAL(getVisible("labelTileValue")[0].toStdString(), std::string("30"));

	// Another song, a song less, then one more
	const QString first = getCareer().tiers[0].songs[0].songId;
	const QString second = getCareer().tiers[0].songs[1].songId;
	click("buttonAnotherSong");
	CHECK(!getCareer().contains(first) && getCareer().tiers[0].songs[0].bChosen);
	const QString chosen = getCareer().tiers[0].songs[0].songId;
	click("buttonRemoveSong", 1);
	CHECK(!getCareer().contains(second));
	CHECK_EQUAL(getCareer().getSongCount(), 29);
	click("buttonCareerAdd");
	QLineEdit* pEdit = pCareers->findChild<QLineEdit*>("editCareerSong");
	CHECK(pEdit && pEdit->isVisible());
	pEdit->setText(second);
	bench.wait(20);
	click("buttonAddSong");
	CHECK(getCareer().contains(second) && getCareer().tiers[0].songs.back().songId==second);

	// The settings choose other songs, without the ones of the user
	QSpinBox* pTiers = pCareers->findChild<QSpinBox*>("spinCareerTiers");
	pTiers->setValue(4);
	bench.wait(20);
	CHECK_EQUAL(int(getCareer().tiers.size()), 4);
	CHECK(getCareer().contains(chosen) && getCareer().contains(second));
	pCareers->findChild<QRadioButton*>("radioCareerSongs")->click();
	bench.wait(20);
	CHECK_EQUAL(getCareer().unlock, int(YargCareer::FINISHED_SONGS));
	CHECK(getVisible("labelTierOpens")[1].contains("finished songs"));
	pCareers->findChild<QRadioButton*>("radioCareerStars")->click();
	bench.wait(20);

	// The songs are not read yet: nothing is lost
	{
		const QJsonObject before = getCareer().toJson();
		rSongs.getHistory().setData(SongHistory::Data());
		pTiers->setValue(7);
		bench.wait(50);
		CHECK(getCareer().toJson()==before);
		CHECK_EQUAL(pTiers->value(), 4);
		CHECK(getVisible("labelCareerNotice").join(" ").contains("Nothing has changed"));
		rSongs.getHistory().setData(history.data);
		bench.wait(20);
		CHECK(getVisible("labelCareerNotice").isEmpty());

		// The page of the criteria follows the songs too
		const QString oldCount = (click("buttonCareerCriteria"), pCareers->findChild<QLabel*>("labelCriteriaCount")->text());
		rSongs.getHistory().setData(SongHistory::Data());
		CHECK(pCareers->findChild<QLabel*>("labelCriteriaCount")->text().contains("0 songs are possible"));
		CHECK(!pCareers->findChild<QPushButton*>("buttonCriteriaChoose")->isEnabled());
		rSongs.getHistory().setData(history.data);
		CHECK_EQUAL(pCareers->findChild<QLabel*>("labelCriteriaCount")->text().toStdString(), oldCount.toStdString());
		CHECK(pCareers->findChild<QPushButton*>("buttonCriteriaChoose")->isEnabled());

		// A long name does not change the size of the window
		click("buttonCriteriaCancel");
		const QString oldName = getCareer().name;
		const int oldWidth = pCareers->minimumSizeHint().width();
		rCareers.rename(getCareer().id, QString("Wonderful WOMBAT ").repeated(5));
		click("buttonCareerCriteria");
		pCareers->showCareer(getCareer().id);
		bench.wait(20);
		CHECK_EQUAL(pCareers->minimumSizeHint().width(), oldWidth);
		for (int i=0; i<20; ++i) // Shortened after a letter, or after a space: it is still found
		{
			rCareers.rename(getCareer().id, QString("x").repeated(i)+QString(" long name").repeated(10));
			CHECK(rCareers.findByName(getCareer().name)==&getCareer());
		}
		rCareers.rename(getCareer().id, oldName);
		bench.wait(20);
	}

	// The criteria: nothing changes before the last button
	click("buttonCareerCriteria");
	CHECK_EQUAL(int(pCareers->getPage()), int(YargCareersWidget::PAGE_CRITERIA));
	YargCareerParts::WishControl* pWish = nullptr;
	for (QWidget* pWidget : pCareers->findChildren<QWidget*>("wish_triplets")) {pWish = dynamic_cast<YargCareerParts::WishControl*>(pWidget);}
	CHECK(pWish);
	const auto avoid = [&]()
	{
		for (int i=0; i<2; ++i)
		{
			QKeyEvent event(QEvent::KeyPress, Qt::Key_Right, Qt::NoModifier);
			QApplication::sendEvent(pWish, &event);
		}
	};
	avoid();
	CHECK_EQUAL(pWish->getWish(), int(YargCareer::AVOID));
	CHECK(pCareers->findChild<QLabel*>("labelCriteriaCount")->text().contains("53 songs are possible, 20 are needed"));
	rCareers.addRefusal({QString(), QString(), "Artist 1"});
	CHECK(pCareers->findChild<QLabel*>("labelCriteriaCount")->text().contains("52 songs"));
	click("buttonRefusal");
	CHECK(rCareers.getRefusals().empty());
	click("buttonCriteriaCancel");
	CHECK(getCareer().criteria.isEmpty());
	click("buttonCareerCriteria");
	CHECK_EQUAL(pWish->getWish(), int(YargCareer::ANY));
	avoid();
	click("buttonCriteriaChoose");
	CHECK_EQUAL(int(pCareers->getPage()), int(YargCareersWidget::PAGE_CAREER));
	CHECK(pCareers->findChild<QLabel*>("labelCareerCriteria")->text().contains("Avoid: Triplets"));
	for (const YargCareer::Tier& tier : getCareer().tiers)
	{
		for (const YargCareer::Song& song : tier.songs) {CHECK(song.bChosen || song.songId.mid(5).toInt()%3!=0);}
	}

	// Not enough songs
	{
		const YargCareer before = getCareer();
		YargCareer career = before;
		career.tiers.back().songs.clear();
		rCareers.set(career);
		CHECK(getVisible("labelCareerNotice").join(" ").contains("not enough songs"));
		rCareers.set(before);
		CHECK(getVisible("labelCareerNotice").isEmpty());
	}

	// In YARG, then its progress
	pCareers->findChild<QAbstractButton*>("switchCareerInYarg")->click();
	bench.wait(20);
	CHECK_EQUAL(getCareer().edition.toStdString(), edition.toStdString());
	const QStringList paths = YargCareerFile::find(edition, getCareer());
	CHECK_EQUAL(int(paths.size()), 1);
	rCareers.rename(getCareer().id, "Road to the stage");
	CHECK(YargCareerFile::isUpToDate(edition, getCareer()) && YargCareerFile::find(edition, getCareer())!=paths);
	CHECK(QFile::remove(YargCareerFile::find(edition, getCareer())[0]));
	pCareers->showCareer(getCareer().id);
	CHECK(getVisible("labelCareerNotice").join(" ").contains("last changes"));
	click("buttonCareerSend");
	CHECK(rCareers.isUpToDate(getCareer()) && getVisible("labelCareerNotice").isEmpty());
	{
		Scores scores(edition, true);
		scores.addCareerTables();
		const QDateTime now = QDateTime::currentDateTime();
		scores.addCareerSave(1, getCareer().id, {"me"}, now.addDays(-1), now, false);
		for (int i : {0, 1})
		{
			scores.add(now, getCareer().tiers[0].songs[size_t(i)].title, {QString("21, 3, 1, 4, 9%1, 10, 0, 0, 0.9%1").arg(i)});
			scores.setProfile("me", "Me");
			scores.addCompletion(1, getCareer().id, getCareer().tiers[0].songs[size_t(i)].getYargId(), 4, now);
		}
		scores.addCareerSave(2, getCareer().id, {"me", "somebody"}, now, now, false);
		scores.addCompletion(2, getCareer().id, getCareer().tiers[1].songs[0].getYargId(), 5, now);
	}
	pCareers->showCareer(getCareer().id);
	CHECK_EQUAL(getVisible("labelTileValue")[0].toStdString(), std::string("2 / 20"));
	CHECK(getVisible("labelCareerNotice").join(" ").contains("7 more stars open"));
	const QString finished = getCareer().tiers[0].songs[0].songId;
	click("buttonCareerPractice");
	CHECK(rSongs.getSelection()==QStringList(finished));
	click("buttonCareerChange");
	const QString other = getCareer().tiers[1].songs[0].songId;
	for (int i=0; i<3; ++i)
	{
		click("buttonCareerChoose");
		CHECK(getCareer().contains(finished) && getCareer().contains(other)); // Already finished in the game, also with another player: they stay
	}
	click("buttonCareerProgress");
	CHECK_EQUAL(getVisible("labelTileValue")[0].toStdString(), std::string("2 / 20"));

	// The profile of YARG belongs to somebody else, then to the player again
	{
		Players& rPlayers = rSongs.getPlayers();
		CHECK_EQUAL(rCareers.getProgress(getCareer()).finishedCount, 2);
		CHECK_EQUAL(rPlayers.setProfiles(rPlayers.getCurrent(), {Players::Profile{"nobody", "Nobody"}}).toStdString(), std::string());
		CHECK_EQUAL(rCareers.getProgress(getCareer()).finishedCount, 0);
		CHECK_EQUAL(rPlayers.setProfiles(rPlayers.getCurrent(), {Players::Profile{"me", "Me"}}).toStdString(), std::string());
		CHECK_EQUAL(rCareers.getProgress(getCareer()).finishedCount, 2);
		bench.wait(20);
	}

	// Several careers
	click("buttonCareerBack");
	QListWidget* pList = pCareers->findChild<QListWidget*>("listCareers");
	CHECK_EQUAL(pList->count(), 1);
	CHECK(getVisible("labelCareerProgress").join(" ").startsWith("2 / 20 songs"));
	click("buttonDuplicateCareer");
	CHECK_EQUAL(pList->count(), 2);
	CHECK_EQUAL(getCareer(1).name.toStdString(), std::string("Road to the stage (2)"));
	CHECK(getCareer(1).edition.isEmpty() && getCareer(1).tiers[0].id!=getCareer(0).tiers[0].id);
	CHECK(getVisible("labelCareerProgress")[1]=="Not in YARG");
	YargCareers reread(&rSongs);
	CHECK_EQUAL(int(reread.getCareers().size()), 2);
	CHECK(reread.getCareers()[0].toJson()==getCareer().toJson());

	// The assistant
	CHECK_EQUAL(int(bench.use("edit_yarg_career")["careers"].toArray().size()), 2);
	QJsonObject career = bench.use("edit_yarg_career", QJsonObject{{"action", "create"}, {"name", "Triplets"}, {"tiers", 3}, {"songs_in_each_tier", 4}, {"work_on", QJsonArray{"triplets"}}, {"no_styles", QJsonArray{"metal"}}, {"last_difficulty", 3}});
	CHECK_EQUAL(int(career["tiers"].toArray().size()), 3);
	CHECK_EQUAL(career["contents"].toObject()["songs"].toInt(), 12);
	CHECK(career["contents"].toObject()["songs_to_work_on"].toInt()>=6);
	CHECK(career["contents"].toObject()["styles"].toArray()==QJsonArray{"Rock"});
	const QString song = career["tiers"].toArray()[0].toObject()["songs"].toArray()[0].toObject()["id"].toString();
	career = bench.use("edit_yarg_career", QJsonObject{{"action", "another_song"}, {"name", "triplets"}, {"songs", QJsonArray{song}}});
	CHECK(!rCareers.findByName("Triplets")->contains(song));
	bench.use("edit_yarg_career", QJsonObject{{"action", "add"}, {"name", "Triplets"}, {"songs", QJsonArray{song}}, {"tier", 2}});
	CHECK_EQUAL(rCareers.findByName("Triplets")->tiers[1].songs.back().songId.toStdString(), song.toStdString());
	CHECK(bench.refuse("edit_yarg_career", QJsonObject{{"action", "add"}, {"name", "Triplets"}, {"songs", QJsonArray{song}}, {"tier", 1}}).contains("already"));
	bench.use("edit_yarg_career", QJsonObject{{"action", "remove"}, {"name", "Triplets"}, {"songs", QJsonArray{song}}});
	CHECK(!rCareers.findByName("Triplets")->contains(song));
	{
		// A song whose folder is deleted: it can be removed, and not added
		const QString lost = rCareers.findByName("Triplets")->tiers[0].songs[0].songId;
		SongHistory::Data data = history.data;
		data.songs[lost].path.clear();
		rSongs.getHistory().setData(data);
		data.songs.erase(lost);
		rSongs.getHistory().setData(data);
		bench.use("edit_yarg_career", QJsonObject{{"action", "remove"}, {"name", "Triplets"}, {"songs", QJsonArray{lost}}});
		CHECK(!rCareers.findByName("Triplets")->contains(lost));
		data.songs[lost] = history.data.songs[lost];
		data.songs[lost].path.clear();
		rSongs.getHistory().setData(data);
		CHECK(bench.refuse("edit_yarg_career", QJsonObject{{"action", "add"}, {"name", "Triplets"}, {"songs", QJsonArray{lost}}, {"tier", 1}}).contains("can not find"));
		rSongs.getHistory().setData(history.data);
	}
	const QJsonObject before = rCareers.findByName("Triplets")->toJson()["tiers"].toArray()[0].toObject();
	career = bench.use("edit_yarg_career", QJsonObject{{"action", "set"}, {"name", "Triplets"}, {"opens_with", "finished_songs"}, {"needed", 2}});
	CHECK_EQUAL(career["tiers"].toArray()[2].toObject()["opens_with"].toInt(), 4);
	CHECK(rCareers.findByName("Triplets")->toJson()["tiers"].toArray()[0].toObject()==before); // The same songs
	bench.use("edit_yarg_career", QJsonObject{{"action", "rename_tier"}, {"name", "Triplets"}, {"tier", 1}, {"new_name", "Garage"}});
	CHECK_EQUAL(rCareers.findByName("Triplets")->getTierName(0).toStdString(), std::string("Garage"));
	CHECK(bench.refuse("edit_yarg_career", QJsonObject{{"action", "set"}, {"name", "Triplets"}, {"no_styles", QJsonArray{"Polka"}}}).contains("Rock"));
	CHECK(bench.refuse("edit_yarg_career", QJsonObject{{"action", "set"}, {"name", "Triplets"}, {"which", "any"}}).contains("not_played"));
	CHECK(bench.refuse("edit_yarg_career", QJsonObject{{"action", "set"}, {"name", "Triplets"}, {"tiers", 50}}).contains("tiers"));
	CHECK(bench.refuse("edit_yarg_career", QJsonObject{{"action", "set"}, {"name", "Triplets"}, {"min_bpm", 200}, {"max_bpm", 100}}).contains("minimum"));
	CHECK(bench.refuse("edit_yarg_career", QJsonObject{{"action", "show"}, {"name", "Nothing"}}).contains("does not exist"));
	CHECK_EQUAL(int(bench.use("edit_yarg_career", QJsonObject{{"action", "never_choose"}, {"songs", QJsonArray{song}}, {"artists", QJsonArray{"Artist 7"}}})["never_artists"].toArray().size()), 1);
	CHECK_EQUAL(int(rCareers.getRefusals().size()), 2);
	bench.use("edit_yarg_career", QJsonObject{{"action", "accept_again"}, {"songs", QJsonArray{song}}, {"artists", QJsonArray{"artist 7"}}});
	CHECK(rCareers.getRefusals().empty());
	CHECK(bench.use("edit_yarg_career", QJsonObject{{"action", "weak_techniques"}})["techniques"].toArray().isEmpty());

	// What is written in YARG waits for the user
	bench.use("edit_yarg_career", QJsonObject{{"action", "send_to_yarg"}, {"name", "Triplets"}});
	CHECK(rCareers.findByName("Triplets")->edition.isEmpty());
	bench.answer(true);
	CHECK(!rCareers.findByName("Triplets")->edition.isEmpty());
	CHECK_EQUAL(int(YargCareerFile::find(edition, *rCareers.findByName("Triplets")).size()), 1);
	const YargCareer removed = *rCareers.findByName("Triplets");
	bench.wait(700); // As a user who reads the next question
	bench.use("edit_yarg_career", QJsonObject{{"action", "delete"}, {"name", "Triplets"}});
	CHECK(rCareers.findByName("Triplets"));
	bench.answer(true);
	CHECK(!rCareers.findByName("Triplets") && YargCareerFile::find(edition, removed).isEmpty());
	bench.wait(50);
	CHECK_EQUAL(int(pCareers->getPage()), int(YargCareersWidget::PAGE_LIST)); // The page of a deleted career is closed
	YargListener::defaultDirectory = yargBefore;
}

/**
 * What the career knows about the user: their own difficulty, what to practice, songs which change after an easy tier, and what YARG shows.
 */
TEST(windowcareers, "a career which follows the user")
{
	const QTemporaryDir dir;
	const QString yargBefore = YargListener::defaultDirectory;
	YargListener::defaultDirectory = dir.path();
	const QString edition = dir.filePath("release");
	QDir().mkpath(edition+"/custom");
	ToolBench bench;
	Songs& rSongs = *bench.pWindow->findChild<Songs*>();
	YargCareers& rCareers = rSongs.getYargCareers();
	YargCareersWidget* pCareers = bench.pWindow->findChild<YargCareersWidget*>();
	bench.pWindow->resize(1500, 950);
	bench.pWindow->findChild<QPushButton*>("buttonSongs")->click();
	bench.pWindow->findChild<QTabWidget*>("tabSongs")->setCurrentWidget(pCareers);
	for (int i=0; i<500 && (!rSongs.getHistory().isRead() || rSongs.getHistory().isReading()); ++i) {bench.wait(10);}

	FakeHistory history;
	history.today = QDate::currentDate();
	for (int i=0; i<160; ++i)
	{
		const QString title = QString("Song %1").arg(i, 3, 10, QChar('0'));
		history.addSong(title, i%2 ? "Rock" : "Metal", i%7, 90+i%60, 150+i);
		SongHistory::Song& rSong = history.data.songs[title];
		rSong.artist = i<14 ? QString("The Regulars") : QString("Artist %1").arg(i);
		rSong.year = QString::number(1970+i%50);
		rSong.path = dir.filePath(title);
		rSong.checksum = QByteArray::number(1000+i);
		for (int technique=0; technique<SongTechniques::COUNT; ++technique) {rSong.techniques.set(technique, 0);}
		for (const char* szPattern : {"0.5 24.5", "0.5 24.5 36.0"}) // The second one is missed by the user
		{
			if (rSong.beats.rows.empty() || i%4<2)
			{
				SongBeats::Row row;
				row.pattern = szPattern;
				row.speed = SongBeats::MEDIUM;
				row.count = rSong.beats.rows.empty() ? 300 : 64;
				row.noteCount = row.count*(rSong.beats.rows.empty() ? 2 : 3);
				row.tempo = 120;
				row.bar = 7;
				rSong.beats.rows.push_back(row);
			}
		}
		if (i<16)
		{
			SongHistory::Play& rPlay = history.addPlay(title, 20-i, 96);
			rPlay.result.editionDirectory = edition;
			history.addRow(rPlay, "0.5 24.5", SongBeats::MEDIUM, 200, {0.02, 0.02});
			if (i%4<2) {history.addRow(rPlay, "0.5 24.5 36.0", SongBeats::MEDIUM, 80, {0.02, 0.02, 0.5});}
		}
	}
	rSongs.getHistory().setData(history.data);
	CHECK(rCareers.getLevels().isValid());
	const auto getButtons = [&](const char* szName)
	{
		QList<QPushButton*> buttons = pCareers->findChildren<QPushButton*>(szName);
		buttons.removeIf([](const QPushButton* pButton) {return !pButton->isVisible();});
		return buttons;
	};
	const auto click = [&](const char* szName, int index=0)
	{
		const QList<QPushButton*> buttons = getButtons(szName);
		CHECK(index<buttons.size());
		if (index<buttons.size()) {buttons[index]->click();}
		bench.wait(20);
	};
	const auto getVisible = [&](const char* szName)
	{
		QStringList texts;
		for (const QLabel* pLabel : pCareers->findChildren<QLabel*>(szName))
		{
			if (pLabel->isVisible()) {texts << pLabel->text();}
		}
		return texts;
	};
	const auto getCareer = [&]() -> const YargCareer& {return rCareers.getCareers().back();};
	const auto setCombo = [&](const char* szName, int index)
	{
		QComboBox* pCombo = pCareers->findChild<QComboBox*>(szName);
		CHECK(pCombo && index<pCombo->count());
		pCombo->setCurrentIndex(index);
		emit pCombo->activated(index);
		bench.wait(20);
	};
	const auto countSongs = [](const YargCareer& career, const std::function<bool(const QString&)>& match)
	{
		int count = 0;
		for (const YargCareer::Tier& tier : career.tiers) {count += int(std::count_if(tier.songs.begin(), tier.songs.end(), [&match](const YargCareer::Song& song) {return match(song.songId);}));}
		return count;
	};

	// What it is made with
	SongHistory::Setlist setlist;
	setlist.id = SongHistory::createSetlistId();
	setlist.name = "Tonight";
	for (const char* szSong : {"Song 003", "Song 002", "Song 020", "Song 021", "Song 034"})
	{
		SongHistory::Setlist::Item item;
		item.songId = item.title = szSong;
		setlist.items.push_back(item);
	}
	rSongs.getHistory().setSetlist(setlist);
	click("buttonNewCareer");
	CHECK(pCareers->findChild<QLabel*>("labelThemeYears")->text().contains("5 tiers: 40, 30, 30, 30 and 30 possible songs"));
	setCombo("comboLastYears", 0);
	CHECK(pCareers->findChild<QRadioButton*>(QString("radioTheme%1").arg(int(YargTheme::YEARS)))->isChecked());
	CHECK(pCareers->findChild<QLabel*>("labelThemeYears")->text().startsWith("1 tier"));
	setCombo("comboLastYears", 2);
	click("buttonCreateCareer");
	CHECK(getCareer().bForMe && getCareer().tiers.size()==3 && getCareer().getTierName(1)=="1980s" && getCareer().getSongCount()==15);
	click("buttonCareerBack");
	click("buttonNewCareer");
	setCombo("comboThemeArtist", 0);
	click("buttonCreateCareer");
	CHECK_EQUAL(getCareer().name.toStdString(), std::string("The Regulars"));
	CHECK(getCareer().getSongCount()>=12 && countSongs(getCareer(), [](const QString& id) {return id<"Song 014";})==getCareer().getSongCount());
	click("buttonCareerBack");
	click("buttonNewCareer");
	setCombo("comboThemeSetlist", 0);
	click("buttonCreateCareer");
	CHECK(getCareer().name=="Tonight" && getCareer().getSongCount()==5 && getCareer().tiers.size()==2);
	CHECK(!pCareers->findChild<QSpinBox*>("spinCareerSongs")->isEnabled() && !pCareers->findChild<QPushButton*>("buttonCareerCriteria")->isEnabled());
	setCombo("comboCareerBonus", YargCareer::FAVORITES);
	CHECK_EQUAL(getCareer().getSongCount(), 8);
	{
		const QJsonObject before = getCareer().toJson(); // Nothing is lost when the songs are not read yet
		rSongs.getHistory().setData(SongHistory::Data());
		pCareers->findChild<QSpinBox*>("spinCareerTiers")->setValue(1);
		bench.wait(50);
		CHECK(getCareer().toJson()==before);
		setCombo("comboCareerBonus", YargCareer::CHALLENGE);
		bench.wait(20);
		CHECK(getCareer().toJson()==before && pCareers->findChild<QComboBox*>("comboCareerBonus")->currentIndex()==YargCareer::FAVORITES);
		CHECK(getVisible("labelCareerNotice").join(" ").contains("Nothing has changed"));
		rCareers.rename(getCareer().id, "Tomorrow");
		CHECK(getCareer().tiers.back().usualMessage==YargCareer::fromJson(before).tiers.back().usualMessage);
		rCareers.rename(getCareer().id, "Tonight");
		rSongs.getHistory().setData(history.data);
		bench.wait(20);
	}
	click("buttonCareerBack");
	click("buttonNewCareer");
	setCombo("comboThemeStyle", 0);
	click("buttonCreateCareer");
	CHECK(getCareer().getSongCount()==30 && countSongs(getCareer(), [&](const QString& id) {return history.data.songs[id].style==getCareer().name;})==30);
	click("buttonCareerCriteria");
	click("buttonOnly");
	click("buttonCriteriaChoose");
	CHECK(getCareer().criteria.onlyStyle.isEmpty());

	// Its own difficulty, or the written one
	while (!rCareers.getCareers().empty()) {rCareers.remove(rCareers.getCareers()[0].id);}
	bench.wait(20);
	click("buttonNewCareer");
	pCareers->findChild<QRadioButton*>(QString("radioTheme%1").arg(int(YargTheme::ALL)))->click();
	click("buttonCreateCareer");
	CHECK(getVisible("labelSongMissed").join(" ").contains("about"));
	YargCareerParts::ChoiceControl* pChoice = nullptr;
	for (QWidget* pWidget : pCareers->findChildren<QWidget*>("choiceCareerDifficulty")) {pChoice = dynamic_cast<YargCareerParts::ChoiceControl*>(pWidget);}
	CHECK(pChoice && pChoice->getChoice()==0);
	QKeyEvent right(QEvent::KeyPress, Qt::Key_Right, Qt::NoModifier);
	QApplication::sendEvent(pChoice, &right);
	bench.wait(20);
	CHECK(!getCareer().bForMe && getVisible("labelSongSurprise").isEmpty());
	QKeyEvent left(QEvent::KeyPress, Qt::Key_Left, Qt::NoModifier);
	QApplication::sendEvent(pChoice, &left);
	bench.wait(20);
	CHECK(getCareer().bForMe);

	// The bonus
	const YargCareer before = getCareer();
	setCombo("comboCareerBonus", YargCareer::CHALLENGE);
	CHECK(getCareer().tiers.size()==7 && getCareer().tiers.back().songs.size()==3 && getCareer().tiers[3].songs[2].songId==before.tiers[3].songs[2].songId);
	CHECK_EQUAL(getVisible("labelTileValue")[0].toStdString(), std::string("30 + 3 bonus"));
	CHECK(getVisible("labelTierOpens").last().contains("do not count"));
	{
		// The songs of the user stay with another bonus, or without it
		const YargCareer career = getCareer();
		CHECK(rCareers.replaceSong(career.id, 6, 0));
		const QString mine = getCareer().tiers[6].songs[0].songId;
		setCombo("comboCareerBonus", YargCareer::FAVORITES);
		CHECK(getCareer().tiers.size()==7 && getCareer().tiers[6].id==career.tiers[6].id && getCareer().tiers[6].songs.size()==3 && getCareer().contains(mine));
		setCombo("comboCareerBonus", YargCareer::NO_BONUS);
		CHECK(getCareer().tiers.size()==6 && getCareer().tiers[5].songs.size()==6 && getCareer().contains(mine));
		rCareers.set(career);
		bench.wait(20);
	}

	// In the game: the focus stays in the message while the page is updated
	click("buttonCareerGame");
	QList<QLineEdit*> messages = pCareers->findChildren<QLineEdit*>("editGameMessage");
	CHECK_EQUAL(int(messages.size()), 6);
	CHECK(!messages[0]->text().isEmpty() && messages[0]->text()==rCareers.getMessage(getCareer(), 1));
	const auto press = [&](int key, const QString& text=QString())
	{
		QKeyEvent event(QEvent::KeyPress, key, Qt::NoModifier, text);
		QApplication::sendEvent(messages[0], &event);
	};
	messages[0]->setFocus();
	messages[0]->selectAll();
	press(0, "Louder");
	rCareers.rename(getCareer().id, "Follow me");
	CHECK_EQUAL(messages[0]->text().toStdString(), std::string("Louder"));
	press(Qt::Key_Return);
	CHECK(getCareer().tiers[1].message=="Louder" && getVisible("labelGameMessage")==QStringList("Louder"));
	messages[0]->selectAll();
	press(Qt::Key_Delete);
	press(Qt::Key_Return);
	CHECK(getCareer().tiers[1].message.isEmpty() && !messages[0]->text().isEmpty());
	QList<QComboBox*> places = pCareers->findChildren<QComboBox*>("comboGameVenue");
	CHECK_EQUAL(int(places.size()), 7);
	places[2]->setCurrentIndex(YargCareer::CHURCH);
	emit places[2]->activated(YargCareer::CHURCH);
	CHECK_EQUAL(getCareer().getVenue(2), int(YargCareer::CHURCH));
	pCareers->findChild<QAbstractButton*>("switchCareerVenues")->click();
	CHECK(!getCareer().bVenues && !places[2]->isEnabled());
	pCareers->findChild<QAbstractButton*>("switchCareerVenues")->click();
	click("buttonCareerChange");
	CHECK(pCareers->findChild<QSpinBox*>("spinCareerTiers")->isVisible());

	// In YARG, the first tier is played very well
	pCareers->findChild<QAbstractButton*>("switchCareerInYarg")->click();
	bench.wait(20);
	CHECK(rCareers.isUpToDate(getCareer()));
	rCareers.getPictures().wait();
	CHECK(!QDir(YargCareerFile::getPictureFolder(edition, getCareer())).entryList({"eProDrums-*.jpg"}).isEmpty());
	Scores scores(edition, true);
	scores.addCareerTables();
	const QDateTime now = QDateTime::currentDateTime();
	scores.addCareerSave(1, getCareer().id, {"me"}, now.addDays(-1), now, false);
	const auto play = [&](int tier, int song, const char* szPercent)
	{
		const YargCareer::Song& item = getCareer().tiers[size_t(tier)].songs[size_t(song)];
		scores.add(now, item.title, {QString("21, 3, 1, 5, 995, 5, 0, 0, %1").arg(szPercent)});
		scores.setProfile("me", "Me");
		scores.addCompletion(1, getCareer().id, item.getYargId(), 5, now);
	};
	for (int i=0; i<4; ++i) {play(0, i, "0.995");}
	pCareers->showCareer(getCareer().id);
	bench.wait(20);
	CHECK(rCareers.getAdaptation(getCareer()).direction==0);
	CHECK(getVisible("labelTraining").size()==1 && getVisible("labelTraining")[0].startsWith("Get ready for"));
	CHECK(getVisible("labelTrainingHardest").size()==1);
	CHECK_EQUAL(int(getButtons("buttonTrainingBars").size()), 1);
	play(0, 4, "0.995");
	pCareers->showCareer(getCareer().id);
	bench.wait(20);
	const YargCareers::Adaptation adaptation = rCareers.getAdaptation(getCareer());
	CHECK(adaptation.direction==1 && adaptation.changes.size()>=2 && adaptation.bFiveStars);
	CHECK(getVisible("labelTraining").isEmpty() && getVisible("labelAdaptation").size()==1 && getVisible("labelAdaptation")[0].contains("harder"));
	const YargCareer old = getCareer();
	const QString kept = old.tiers[adaptation.changes[0].tier].songs[adaptation.changes[0].song].songId;
	const QString replaced = old.tiers[adaptation.changes[1].tier].songs[adaptation.changes[1].song].songId;
	click("buttonCareerUndo");
	CHECK_EQUAL(getButtons("buttonCareerUndo")[0]->text().toStdString(), std::string("Change"));

	// A refused song is not proposed any more, and the proposal comes back with it
	{
		const YargCareer::Song& proposed = adaptation.changes[0].newSong;
		const QString proposedId = proposed.songId;
		const YargRefusal refusal = {proposed.songId, proposed.title, proposed.artist};
		const auto isProposed = [&]()
		{
			const std::vector<YargCareers::Adaptation::Change>& changes = rCareers.getAdaptation(getCareer()).changes;
			return std::any_of(changes.begin(), changes.end(), [&proposedId](const YargCareers::Adaptation::Change& change) {return change.newSong.songId==proposedId;});
		};
		CHECK(isProposed());
		rCareers.addRefusal(refusal);
		CHECK(!isProposed());
		rCareers.removeRefusal(refusal);
		CHECK(isProposed());
	}

	// The assistant sees the same proposal, and nothing changes before its answer
	QJsonObject shown = bench.use("edit_yarg_career", QJsonObject{{"action", "show"}, {"name", "follow me"}});
	CHECK_EQUAL(int(shown["proposal"].toObject()["changes"].toArray().size()), int(adaptation.changes.size()));
	CHECK(shown["get_ready"].toObject()["tier"].toInt()>1 && shown["bonus"]=="challenge" && shown["difficulty"]=="for_me");
	CHECK(getCareer().toJson()==old.toJson());
	click("buttonCareerAdapt");
	CHECK(getCareer().contains(kept) && !getCareer().contains(replaced));
	CHECK(rCareers.getAdaptation(getCareer()).direction==0 && rCareers.isUpToDate(getCareer()));
	for (size_t i=0; i<5; ++i) {CHECK(getCareer().tiers[0].songs[i].songId==old.tiers[0].songs[i].songId);}
	CHECK(getCareer().getTarget(3)>old.getTarget(3));
	CHECK(bench.refuse("edit_yarg_career", QJsonObject{{"action", "adapt"}, {"name", "Follow me"}}).contains("no proposal"));

	// The other things of the assistant
	shown = bench.use("edit_yarg_career", QJsonObject{{"action", "create"}, {"made_with", "years"}, {"min_year", 1984}, {"max_year", 2001}, {"name", "Old and new"}, {"songs_in_each_tier", 3}, {"bonus", "favorites"}, {"difficulty", "written"}});
	CHECK(shown["tiers"].toArray().size()==4 && shown["order"]=="years" && shown["difficulty"]=="written" && shown["tiers"].toArray()[2].toObject()["name"]=="2000s");
	CHECK(shown["tiers"].toArray()[3].toObject()["bonus"].toBool());
	CHECK(bench.refuse("edit_yarg_career", QJsonObject{{"action", "create"}, {"made_with", "artist"}}).contains("made_with_name"));
	shown = bench.use("edit_yarg_career", QJsonObject{{"action", "set_tier"}, {"name", "Old and new"}, {"tier", 2}, {"message", "Hello"}, {"place", "church"}});
	CHECK(shown["tiers"].toArray()[1].toObject()["message"]=="Hello" && shown["tiers"].toArray()[1].toObject()["place"]=="church");
	CHECK(bench.refuse("edit_yarg_career", QJsonObject{{"action", "set_tier"}, {"name", "Old and new"}, {"tier", 1}, {"message", "Hello"}}).contains("always open"));
	CHECK(bench.refuse("edit_yarg_career", QJsonObject{{"action", "set_tier"}, {"name", "Old and new"}, {"tier", 2}, {"place", "moon"}}).contains("festival"));
	CHECK(bench.refuse("edit_yarg_career", QJsonObject{{"action", "create"}, {"made_with", "setlist"}, {"made_with_name", "None"}}).contains("setlist"));
	CHECK_EQUAL(bench.use("edit_yarg_career", QJsonObject{{"action", "create"}, {"made_with", "setlist"}, {"made_with_name", "tonight"}})["contents"].toObject()["songs"].toInt(), 5);
	CHECK(bench.refuse("edit_yarg_career", QJsonObject{{"action", "set"}, {"name", "Tonight"}, {"min_bpm", 100}}).contains("setlist"));
	CHECK(bench.refuse("edit_yarg_career", QJsonObject{{"action", "create"}, {"made_with", "setlist"}, {"made_with_name", "tonight"}, {"min_bpm", 100}}).contains("no criteria"));
	const int careerCount = int(rCareers.getCareers().size());
	CHECK(bench.refuse("edit_yarg_career", QJsonObject{{"action", "create"}, {"made_with", "style"}, {"made_with_name", "metal"}, {"min_year", 2099}}).contains("No song"));
	CHECK_EQUAL(int(rCareers.getCareers().size()), careerCount);
	CHECK_EQUAL(bench.use("edit_yarg_career", QJsonObject{{"action", "create"}, {"made_with", "style"}, {"made_with_name", "metal"}, {"min_year", 1985}})["criteria"].toObject()["min_year"].toInt(), 1985);
	CHECK(bench.use("edit_yarg_career", QJsonObject{{"action", "set"}, {"name", "Old and new"}, {"bonus", "none"}})["tiers"].toArray().size()==3);
	rCareers.getPictures().wait();
	YargListener::defaultDirectory = yargBefore;
}
