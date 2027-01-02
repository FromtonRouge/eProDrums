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

#include "MainWindow.h"
#include "ArchiveFile.h"
#include "DockIcons.h"
#include "FieldFilter.h"
#include "ProposalBanner.h"
#include "ApplicationTools.h"
#include "Icons.h"
#include "Guide.h"
#include "GuideListDlg.h"
#include "ExerciseReport.h"
#include "Theme.h"
#include "TimeBar.h"
#include "DialogAbout.h"
#include "Settings.h"
#include "SettingsDlg.h"
#include "HitHistory.h"
#include "MidiSession.h"
#include "GlobalShortcuts.h"
#include "SlotOverlay.h"
#include "MidiDevicesWidget.h"
#include "TreeViewParameters.h"
#include "TreeNode.h"
#include "GroupData.h"
#include "ParameterData.h"
#include "Parameter.h"
#include "ParamItemModel.h"
#include "ParamItemProxyModel.h"

#include "Pad.h"
#include "HiHatPedalElement.h"
#include "HiHatPositionCurve.h"
#include "HiHatDiagram.h"
#include "Metronome.h"
#include "MetronomeWidget.h"
#include "PatternsWidget.h"
#include "Songs.h"
#include "SongsWidget.h"
#include "SongWidget.h"
#include "SoundProgram.h"
#include "TabShape.h"
#include "TimingWidget.h"
#include "TriggerConfig.h"
#include "Exercises.h"
#include "ExportDlg.h"
#include "PlayerDialogs.h"
#include "Players.h"
#include "PlayersPage.h"
#include "ExportVisit.h"
#include "ExercisesWidget.h"
#include "ScoreView.h"
#include "ScoreWindow.h"
#include "LyricsWindow.h"
#include "Rehearsal.h"
#include "SongScore.h"
#include "MidiClockInput.h"
#include "FlamLearnDlg.h"
#include "HiHatLearnDlg.h"
#include "SoundDelayLearnDlg.h"
#include "ParamItemDelegate.h"
#include "YargListener.h"

#include <QtWidgets/QToolButton>
#include <QtWidgets/QApplication>
#include <QtWidgets/QMessageBox>
#include <QtWidgets/QScrollArea>
#include <QtWidgets/QScrollBar>
#include <QtWidgets/QFileDialog>
#include <QtWidgets/QHBoxLayout>
#include <QtWidgets/QSpinBox>
#include <QtWidgets/QDoubleSpinBox>
#include <QUndoStack>
#include <QtCore/QItemSelectionModel>
#include <QtCore/QDateTime>
#include <QtCore/QDir>
#include <QtCore/QMimeData>
#include <QtCore/QUrl>
#include <QtGui/QDropEvent>
#include <QtGui/QDesktopServices>
#include <QtCore/QFileInfo>
#include <QtCore/QJsonDocument>
#include <QtCore/QSettings>
#include <QtCore/QStandardPaths>
#include <QtCore/QTimer>
#include <QtGui/QActionGroup>
#include <QtGui/QScreen>
#include <QtGui/QStyleHints>

#include <chrono>

#include <boost/filesystem.hpp>
#include <boost/bind.hpp>
#include <boost/format.hpp>
#include <boost/algorithm/string/trim.hpp>
namespace fs = boost::filesystem;

#include <sstream>
#include <exception>
#include <algorithm>
#include <limits>
#include <iostream>
#include <set>

BOOST_CLASS_EXPORT(HiHatPedalElement); 

namespace
{
	/// To change when a saved layout would hide the new one
	const int LAYOUT_VERSION(1);

	/// A session comes from another drum kit if more than one hit out of 5 has no pad
	const int MIN_OTHER_KIT(5);
}

void MainWindow::toLog(const std::string& szText)
{
	emit signalLog(boost::algorithm::trim_copy_if(szText, boost::is_any_of("\n")).c_str());
}

MainWindow::MainWindow():
	_pOldStreambuf(std::cout.rdbuf()),
	_pSettings(new Settings()),
	_pSongs(nullptr),
	_pExercises(nullptr),
	_pTools(nullptr),
	_pGuide(nullptr)
{
	qRegisterMetaType<Slot::Ptr>();
	qRegisterMetaType<MidiMessage>();

	setupUi(this);
	new FieldFilter(this);
	setAcceptDrops(true);
	updateTitle(QString());
	setWindowIcon(Icons::getApplication());

	// Proxy model for Pad Settings
	_pProxyModel = new ParamItemProxyModel(this);
	treeViewPadSettings->setModel(_pProxyModel);
	pushButtonLearnHiHat->setIcon(Icons::get(Icons::METRONOME));
	connect(pushButtonLearnHiHat, &QPushButton::clicked, this, &MainWindow::learnHiHat);
	tabBarPadSettings->setDrawBase(false);
	tabBarPadSettings->setExpanding(false);
	QHBoxLayout* pLayoutPadSettings = new QHBoxLayout;
	pLayoutPadSettings->addWidget(treeViewPadSettings);
	for (TreeViewParameters* pColumn : treeViewPadSettings->createColumns(2))
	{
		pLayoutPadSettings->addWidget(pColumn);
	}
	gridLayout_4->addLayout(pLayoutPadSettings, 2, 0, 1, 2);
	gridLayout_4->addWidget(pushButtonLearnHiHat, 1, 0, 1, 2);
	new TabShape(dockWidgetPadSettings->widget(), 3, [this](int columns)
	{
		// The button is on the line of the tabs: one more setting is visible
		gridLayout_4->addWidget(pushButtonLearnHiHat, columns>1 ? 0 : 1, columns>1 ? 1 : 0, 1, columns>1 ? 1 : 2);
		gridLayout_4->setColumnStretch(0, columns>1 ? 1 : 0);
		treeViewPadSettings->setColumnCount(columns);
	});
	{
		// Same order as ParamItemProxyModel::PadSettingsType
		const QSignalBlocker blocker(tabBarPadSettings);
		tabBarPadSettings->addTab(Icons::get(Icons::HI_HAT), tr("Hi-hat"));
		tabBarPadSettings->addTab(Icons::get(Icons::CRASHES), tr("Crashes"));
		tabBarPadSettings->addTab(Icons::get(Icons::FOOT_SPLASH), tr("Foot splash"));
		tabBarPadSettings->addTab(Icons::get(Icons::FLAMS), tr("Flams"));
	}

	new DockIcons(this, {{dockWidgetSlots, Icons::SLOTS}, {dockWidgetPadSettings, Icons::PAD_SETTINGS}, {dockWidgetMetronome, Icons::METRONOME}, {dockWidgetMixer, Icons::MIXER}, {dockWidgetTiming, Icons::TIMING},
		{dockWidgetExercises, Icons::DRUM}, {dockWidgetSong, Icons::SONG}, {dockWidgetAnalysis, Icons::ANALYSIS}, {dockWidgetWeek, Icons::PROGRESS}, {dockWidgetUndo, Icons::UNDO},
		{dockWidgetLogs, Icons::LOGS}});
	actionOpen->setIcon(Icons::get(Icons::OPEN));
	actionSave->setIcon(Icons::get(Icons::SAVE));
	actionSave_As->setIcon(Icons::get(Icons::SAVE_AS));
	actionOpen_Session->setIcon(Icons::get(Icons::SESSION_OPEN));
	actionSave_Session->setIcon(Icons::get(Icons::SESSION_SAVE));
	actionReplay_Session->setIcon(Icons::get(Icons::SESSION_REPLAY));
	actionShow_Recordings->setIcon(Icons::get(Icons::OPEN));
	actionExport->setIcon(Icons::get(Icons::EXPORT));
	actionOpen_Export->setIcon(Icons::get(Icons::OPEN));
	actionHistory->setIcon(Icons::get(Icons::COPY));
	actionHistory->setEnabled(!ExportVisit::isActive()); // The history of an export is a temporary copy: nothing would be kept
	actionQuit->setIcon(Icons::get(Icons::CLOSE));
	actionAbout->setIcon(Icons::get(Icons::ABOUT));
	actionAssistant->setIcon(Icons::get(Icons::HELP));

	// Guides: bubbles which show how to do something
	_pGuide = new Guide([this]() {return getGuideContext();}, this);
	for (bool bRecent : {false, true})
	{
		QMenu* pMenu = new QMenu(bRecent ? tr("Recent Guides") : tr("Guides"), this);
		pMenu->setObjectName(bRecent ? "menuRecentGuides" : "menuGuides");
		pMenu->setIcon(Icons::get(bRecent ? Icons::RECENT_GUIDES : Icons::GUIDE));
		pMenu->setToolTipsVisible(true);
		menuHelp->insertMenu(actionAbout, pMenu);
		connect(pMenu, &QMenu::aboutToShow, this, [this, pMenu, bRecent]() {fillGuideMenu(pMenu, bRecent);});
		fillGuideMenu(pMenu, bRecent);
	}
	actionSettings->setIcon(Icons::get(Icons::SETTINGS));

	// Undo stack creation
	_pUndoStack = new QUndoStack(this);
	listViewUndo->setStack(_pUndoStack);

	// Setup std::cout redirection
	_streamBuffer.open(StreamSink(boost::bind(&MainWindow::toLog, this, _1)));
	std::cout.rdbuf(&_streamBuffer);
	connect(this, SIGNAL(signalLog(const QString&)), textEditLog, SLOT(append(const QString&)));

	// Building the first toolbar
	toolBar->setWindowTitle(tr("Main toolbar"));
	toolBar->setIconSize(QSize(20, 20));
	toolBar->setMovable(false);
	_pMidiDevicesWidget = new MidiDevicesWidget(this);
	_pClockInput = new MidiClockInput(this);
	connect(_pMidiDevicesWidget, SIGNAL(signalStart(QString,QString,int,int)), _pClockInput, SLOT(close())); // First: it can be the same device, and the list of the devices must be updated
	connect(_pMidiDevicesWidget, SIGNAL(signalStart(QString,QString,int,int)), &_midiEngine, SLOT(start(QString,QString,int,int)));
	connect(_pMidiDevicesWidget, SIGNAL(signalStop()), &_midiEngine, SLOT(stop()));
	connect(&_midiEngine, SIGNAL(signalStarted()), _pMidiDevicesWidget, SLOT(onEngineStarted()));
	connect(&_midiEngine, SIGNAL(signalStartFailed()), _pMidiDevicesWidget, SLOT(onEngineStartFailed()));
	connect(&_midiEngine, SIGNAL(signalStopped()), _pMidiDevicesWidget, SLOT(onEngineStopped()));
	toolBar->addWidget(_pMidiDevicesWidget);

	QWidget* pBufferWidget = new QWidget(this);
	QHBoxLayout* pLayout = new QHBoxLayout;
	pLayout->setContentsMargins(12, 0, 4, 0);
	pLayout->setSpacing(8);

	pLayout->addWidget(new QLabel(tr("Buffer")));
	_pSpinBoxInputBuffer = new QSpinBox(this);
	_pSpinBoxInputBuffer->setObjectName("spinBoxInputBuffer");
	_pSpinBoxInputBuffer->setToolTip(tr("Midi input buffer in milliseconds, improve specific features (Chameleon cymbal), affects the latency"));
	_pSpinBoxInputBuffer->setMaximum(300);
	connect(_pSpinBoxInputBuffer, SIGNAL(valueChanged(int)), this, SLOT(onInputBufferChanged(int)));
	_pSpinBoxInputBuffer->setSuffix(tr(" ms"));
	pLayout->addWidget(_pSpinBoxInputBuffer);

	_pLabelLatency = new QLabel(this);
	_pLabelLatency->setObjectName("labelLatency");
	_pLabelLatency->setToolTip(tr("Average time spent in eProDrums by a hit, with the buffer"));
	const auto showLatency = [this](double latency) {_pLabelLatency->setText(tr("Latency %1 ms").arg(latency, 0, 'f', 1));};
	showLatency(188.8);
	_pLabelLatency->setMinimumWidth(_pLabelLatency->sizeHint().width()); // The other widgets do not move
	showLatency(0);
	connect(&_midiEngine, &MidiEngine::signalAverageLatency, this, showLatency);
	pLayout->addWidget(_pLabelLatency);
	pBufferWidget->setLayout(pLayout);
	toolBar->addWidget(pBufferWidget);

	QWidget* pSpacer = new QWidget(this);
	pSpacer->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
	toolBar->addWidget(pSpacer);

	// Always visible, even if the dock is behind another one
	_pButtonPlayer = new QToolButton(this);
	_pActionPlayer = toolBar->addWidget(_pButtonPlayer);
	_pActionPlayer->setVisible(false); // See createPlayers()
	_pButtonMetronome = new QToolButton(this);
	_pButtonMetronome->setObjectName("buttonMetronome");
	_pButtonMetronome->setIcon(Icons::get(Icons::METRONOME));
	_pButtonMetronome->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
	_pButtonMetronome->setToolTip(tr("Show the settings of the metronome"));
	connect(_pButtonMetronome, &QToolButton::clicked, this, [this]()
	{
		dockWidgetMetronome->show();
		dockWidgetMetronome->raise();
	});
	toolBar->addWidget(_pButtonMetronome);
	_pButtonMetronomePlay = new QToolButton(this);
	_pButtonMetronomePlay->setObjectName("buttonMetronomePlay");
	connect(_pButtonMetronomePlay, &QToolButton::clicked, this, [this]() {_pMetronome->setRunning(!_pMetronome->isRunning());});
	toolBar->addWidget(_pButtonMetronomePlay);
	toolBar->addSeparator();

	toolBar->addAction(actionSettings);
	qobject_cast<QToolButton*>(toolBar->widgetForAction(actionSettings))->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);

	// The hits are always recorded
	_pHitHistory = new HitHistory(this);
	connect(&_midiEngine, SIGNAL(signalMidiIn(const MidiMessage&)), _pHitHistory, SLOT(onMidiIn(const MidiMessage&)));

	_pSession = new MidiSession(this);
	connect(&_midiEngine, SIGNAL(signalStarted()), _pSession, SLOT(onStarted()));
	connect(&_midiEngine, SIGNAL(signalMidiIn(const MidiMessage&)), _pSession, SLOT(onMidiIn(const MidiMessage&)));

	_pLabelSession = new QLabel(this);
	_pLabelSession->hide();
	statusbar->addPermanentWidget(_pLabelSession);
	_pButtonAssistant = new QToolButton(this);
	_pButtonAssistant->setObjectName("buttonAssistant");
	_pButtonAssistant->setAutoRaise(true);
	_pButtonAssistant->setIcon(Icons::get(Icons::ASSISTANT));
	_pButtonAssistant->setText(tr("Assistant"));
	_pButtonAssistant->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
	_pButtonAssistant->hide();
	connect(_pButtonAssistant, &QToolButton::clicked, this, [this]() {openSettings(nullptr, SettingsDlg::SETTING_ASSISTANT);});

	// When a setting changes the session is replayed after a short idle time
	_pTimerReplay = new QTimer(this);
	_pTimerReplay->setSingleShot(true);
	_pTimerReplay->setInterval(100);
	connect(_pTimerReplay, SIGNAL(timeout()), this, SLOT(onReplayTimeout()));
	connect(_pUndoStack, &QUndoStack::indexChanged, this, [this]() {scheduleReplay();});
	connect(_pSpinBoxInputBuffer, QOverload<int>::of(&QSpinBox::valueChanged), this, [this]() {scheduleReplay();});
	connect(listViewSlots, &SlotListView::signalSlotChanged, this, [this]() {scheduleReplay();});
	_pSettings->signalKitDefined.connect([this](DrumKitMidiMap*, const fs::path&) {scheduleReplay();});

	// The slot can be changed from the game: the engine is not in the middle of a message when the slot changes
	_pSlotOverlay.reset(new SlotOverlay());
	connect(&_midiEngine, SIGNAL(signalSlotRequested(int)), this, SLOT(onSlotRequested(int)), Qt::QueuedConnection);
	_pGlobalShortcuts = new GlobalShortcuts(this);
	connect(_pGlobalShortcuts, &GlobalShortcuts::activated, this, [this](int id) {onSlotRequested(id==Settings::SHORTCUT_NEXT_SLOT?1:-1);});
	_pSettings->signalSlotShortcutChanged.connect([this](Settings::SlotShortcut id) {return updateSlotShortcut(id);});
	for (int id=0; id<Settings::SHORTCUT_COUNT; ++id)
	{
		const QString& error = updateSlotShortcut(id);
		if (!error.isEmpty() && !ExportVisit::isActive())
		{
			std::cout << QString("%1: %2").arg(_pSettings->getSlotShortcut(Settings::SlotShortcut(id)).toString(), error).toStdString() << std::endl;
		}
	}

	// Building the time bar, under the graph
	_pTimeBar = new TimeBar(this);
	connect(&_midiEngine, &MidiEngine::signalMidiOut, _pTimeBar, [this](const MidiMessage& midiMessage)
	{
		if (_midiEngine.isRunning()) // Not during a replay
		{
			_pTimeBar->onMidiOut(midiMessage);
		}
	});

	// Process "assistant" for help
	_pProcessAssistant = new QProcess(this);

	// Building the graph
	_pGrapSubWindow = new GraphSubWindow(&_userSettings, this);
	connect(_pTimeBar, SIGNAL(signalTimeChanged(int)), _pGrapSubWindow, SLOT(onTimeChange(int)));
	connect(_pGrapSubWindow, SIGNAL(signalTimeOffset(int)), _pTimeBar, SLOT(onTimeOffset(int)));
	_pTimeBar->setLanes(_pSettings->isGraphLanes());
	_pGrapSubWindow->setLaneOrder(_pSettings->getGraphLaneOrder());
	_pGrapSubWindow->setLanesVisible(_pSettings->isGraphLanes());
	_pGrapSubWindow->setPadsVisible(_pSettings->isGraphPads());
	connect(_pTimeBar, &TimeBar::signalLanesChanged, this, &MainWindow::setGraphLanes);
	connect(_pGrapSubWindow, &GraphSubWindow::signalLaneOrderChanged, this, [this](const QStringList& keys) {_pSettings->setGraphLaneOrder(keys);});
	connect(_pGrapSubWindow, &GraphSubWindow::signalPadsVisible, this, [this](bool state) {_pSettings->setGraphPads(state);});

	_pSettings->signalKitDefined.connect(boost::bind(&GraphSubWindow::onDrumKitLoaded, _pGrapSubWindow, _1, _2));
	_pSettings->signalKitDefined.connect(boost::bind(&MidiEngine::onDrumKitLoaded, &_midiEngine, _1, _2));
	connect(&_midiEngine, SIGNAL(signalHiHatStartMoving(int, int, int)), _pGrapSubWindow, SLOT(onHiHatStartMoving(int, int, int)));
	connect(&_midiEngine, SIGNAL(signalHiHatState(int)), _pGrapSubWindow, SLOT(onHiHatState(int)));
	connect(&_midiEngine, SIGNAL(signalFootCancelStarted(int, int, int)), _pGrapSubWindow, SLOT(onFootCancelStarted(int, int, int)));
	connect(&_midiEngine, SIGNAL(signalMidiOut(const MidiMessage&)), _pGrapSubWindow, SLOT(onUpdatePlot(const MidiMessage&)));
	connect(&_midiEngine, SIGNAL(signalHitIgnored(const MidiMessage&)), _pGrapSubWindow, SLOT(onHitIgnored(const MidiMessage&)));

	// The network is only used when the beats are displayed
	_pYargListener = new YargListener(this);
	_pYargListener->setDirectory(_pSettings->getYargDir());
	if (!ExportVisit::isActive()) // An export is not played: the usual eProDrums listens to YARG
	{
		connect(_pGrapSubWindow, SIGNAL(signalBeatsVisible(bool)), _pYargListener, SLOT(setEnabled(bool)));
	}
	connect(_pYargListener, SIGNAL(signalBeat(int)), &_midiEngine, SLOT(onBeat(int)));
	connect(&_midiEngine, SIGNAL(signalBeat(int, int, int)), _pGrapSubWindow, SLOT(onBeat(int, int, int)));
	connect(_pYargListener, &YargListener::signalSection, &_midiEngine, &MidiEngine::onSection);
	connect(&_midiEngine, &MidiEngine::signalSection, _pGrapSubWindow, &GraphSubWindow::onSection);
	connect(&_midiEngine, &MidiEngine::signalSection, _pSession, [this](int time, int type)
	{
		if (_midiEngine.isRunning())
		{
			_pSession->onSection(time, type);
		}
	});
	connect(_pYargListener, &YargListener::signalMeasure, &_midiEngine, &MidiEngine::onMeasure);
	connect(&_midiEngine, &MidiEngine::signalRhythm, _pGrapSubWindow, &GraphSubWindow::onRhythm);
	connect(&_midiEngine, &MidiEngine::signalRhythm, _pSession, [this](int time, const SongRhythm& rhythm)
	{
		if (_midiEngine.isRunning())
		{
			_pSession->onRhythm(time, rhythm);
		}
	});
	connect(_pYargListener, &YargListener::signalResult, &_midiEngine, &MidiEngine::onResult);
	const auto getResultText = [this](const SongResult& result)
	{
		const QString timing = _pTimingWidget->getSongText(); // Computed again in a replay, with the current offset
		return timing.isEmpty() ? result.getText() : result.getText()+", "+timing;
	};
	connect(_pYargListener, &YargListener::signalResult, this, [this, getResultText](const SongResult& result) {statusbar->showMessage(QString("%1: %2").arg(result.song, getResultText(result)));});
	connect(&_midiEngine, &MidiEngine::signalResult, _pGrapSubWindow, [this, getResultText](int time, const SongResult& result) {_pGrapSubWindow->onResult(time, getResultText(result));});
	connect(&_midiEngine, &MidiEngine::signalResult, _pSession, [this](int time, const SongResult& result)
	{
		if (_midiEngine.isRunning())
		{
			_pSession->onResult(time, result);
		}
	});
	connect(_pYargListener, SIGNAL(signalSong(const QString&)), &_midiEngine, SLOT(onSong(const QString&)));
	connect(&_midiEngine, SIGNAL(signalSong(int, const QString&)), _pGrapSubWindow, SLOT(onSong(int, const QString&)));
	connect(&_midiEngine, SIGNAL(signalStarted()), _pYargListener, SLOT(repeatSong()), Qt::QueuedConnection); // After the graph is cleared
	connect(&_midiEngine, &MidiEngine::signalSong, _pSession, [this](int time, const QString& name)
	{
		if (_midiEngine.isRunning())
		{
			_pSession->onSong(time, name);
		}
	});
	connect(&_midiEngine, &MidiEngine::signalBeat, _pSession, [this](int time, int type, int source)
	{
		if (_midiEngine.isRunning()) // Not during a replay
		{
			_pSession->onBeat(time, type, source);
		}
	});

	// Metronome
	_pMetronome = new Metronome(this);
	_pMetronome->setRhythm(_pSettings->getMetronomeRhythm());
	_pMetronome->setSounds(_pSettings->getMetronomeSounds());
	_pMetronomeWidget = new MetronomeWidget(_pMetronome, this);
	delete dockWidgetMetronome->widget();
	_pMetronomeWidget->setPatterns(_pSettings->getMetronomePatterns());
	_pMetronomeWidget->setTapOptions(_pSettings->isMetronomeTapExact(), _pSettings->getMetronomeTapPause());
	_pMetronomeWidget->setOptions(_pSettings->getMetronomeDelay(), _pSettings->isMetronomeStopped());
	connect(_pMetronomeWidget, &MetronomeWidget::signalOptionsChanged, this, [this](int delay, bool bStopWithDrums)
	{
		_pSettings->setMetronomeDelay(delay);
		_pSettings->setMetronomeStopped(bStopWithDrums);
	});
	QScrollArea* pScrollArea = new QScrollArea(dockWidgetMetronome); // The docks on the same side stay small
	pScrollArea->setFrameShape(QFrame::NoFrame);
	pScrollArea->setWidgetResizable(true);
	pScrollArea->setWidget(_pMetronomeWidget);
	pScrollArea->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
	pScrollArea->setMinimumWidth(_pMetronomeWidget->minimumSizeHint().width()+style()->pixelMetric(QStyle::PM_ScrollBarExtent));
	dockWidgetMetronome->setWidget(pScrollArea);

	// Timing of the hits, live or in a replay
	_pTimingWidget = new TimingWidget(this);
	delete dockWidgetTiming->widget();
	dockWidgetTiming->setWidget(_pTimingWidget);
	connect(&_midiEngine, &MidiEngine::signalMidiOut, _pTimingWidget, &TimingWidget::onHit);
	connect(&_midiEngine, &MidiEngine::signalBeat, _pTimingWidget, &TimingWidget::onBeat);
	connect(&_midiEngine, &MidiEngine::signalSong, _pTimingWidget, &TimingWidget::onSong);
	_pSettings->signalKitDefined.connect([this](DrumKitMidiMap* pKit, const fs::path&)
	{
		std::map<int, QColor> colors;
		for (const Pad::MidiDescription& description : pKit->getDescription().pads)
		{
			colors[description.type] = QColor(description.color);
		}
		_pTimingWidget->setPadColors(colors);
	});

	// Report of the songs played in YARG
	_pSongWidget = new SongWidget(this);
	delete dockWidgetSong->widget();
	QScrollArea* pScrollSong = new QScrollArea(dockWidgetSong);
	pScrollSong->setFrameShape(QFrame::NoFrame);
	pScrollSong->setWidgetResizable(true);
	pScrollSong->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
	dockWidgetSong->setWidget(pScrollSong); // Its content needs the exercises
	connect(_pYargListener, &YargListener::signalReport, _pSongWidget, &SongWidget::setReport);
	connect(_pYargListener, &YargListener::signalReport, this, [this](const SongReport& report, int play)
	{
		// The song which has just been played, not an older one asked by the user
		if (play<0 && report.isValid() && _pSettings->isSongTabShown())
		{
			dockWidgetSong->show();
			dockWidgetSong->raise();
		}
	});
	connect(_pSongWidget, &SongWidget::signalReportRequested, _pYargListener, [this](int play) {_pYargListener->requestReport(play);});
	connect(_pSongWidget, &SongWidget::signalResultRequested, _pYargListener, [this](const SongResult& result) {_pYargListener->requestReport(result);});
	connect(_pSongWidget, &SongWidget::signalComparisonRequested, _pYargListener, [this](const QString& key)
	{
		_pYargListener->requestReport(key, [this, key](const SongReport& before) {_pSongWidget->setComparison(before, key);});
	});
	connect(_pSongWidget, &SongWidget::signalHardSpotsRequested, _pYargListener, [this](const QStringList& keys, const QString& songPath)
	{
		const QString key = _pSongWidget->getReport().result.getKey();
		_pYargListener->requestReports(keys, songPath, [this, key](const std::vector<SongReport>& older) {_pSongWidget->setHardSpots(older, key);});
	});
	connect(_pYargListener, &YargListener::signalSong, _pSongWidget, [this](const QString& name)
	{
		if (!name.isEmpty()) // Empty at the end of a song
		{
			_pSongWidget->onSong();
		}
	});
	connect(&_midiEngine, &MidiEngine::signalHitIgnored, _pSongWidget, &SongWidget::onHitIgnored);
	connect(_pSongWidget, &SongWidget::signalPractice, this, [this](int firstBar, int lastBar)
	{
		const QString& error = practiceSong(_pSongWidget->getReport(), firstBar, lastBar);
		if (!error.isEmpty())
		{
			QMessageBox::warning(this, tr("Practice"), error);
		}
	});
	connect(_pSongWidget, &SongWidget::signalBars, this, [this](int firstBar, int lastBar)
	{
		const QString& error = showSongBars(_pSongWidget->getReport(), firstBar, lastBar);
		if (!error.isEmpty())
		{
			QMessageBox::warning(this, tr("Show Score"), error);
		}
	});
	connect(_pSongWidget, &SongWidget::signalScore, this, [this]()
	{
		const QString& error = showSongScore(_pSongWidget->getReport());
		if (!error.isEmpty())
		{
			QMessageBox::warning(this, tr("Full Score"), error);
		}
	});

	connect(_pMetronomeWidget, &MetronomeWidget::signalAverageRequested, this, [this]()
	{
		double average = 0;
		if (_pTimingWidget->getMetronomeAverage(average))
		{
			_pMetronomeWidget->addDelay(qRound(average));
		}
		else
		{
			_pMetronomeWidget->showDelayMessage(tr("Click on Start, then play at least %1 hits with the metronome").arg(int(TimingWidget::MIN_DELAY_HITS)));
		}
	});

	connect(_pMetronomeWidget, &MetronomeWidget::signalLearnRequested, this, &MainWindow::learnSoundDelay);

	// Not the shortcut of the button: it must work when the dock is behind another one
	QAction* pActionMetronome = new QAction(tr("Metronome"), this);
	pActionMetronome->setObjectName("actionMetronome");
	pActionMetronome->setShortcut(tr("Ctrl+M"));
	connect(pActionMetronome, &QAction::triggered, _pMetronome, [this]() {_pMetronome->setRunning(!_pMetronome->isRunning());});
	addAction(pActionMetronome);
	connect(_pMetronomeWidget, &MetronomeWidget::signalRhythmChanged, this, [this](const Rhythm& rhythm) 
	{
		_pSettings->setMetronomeRhythm(rhythm);
		updateMetronomeButtons();
	});
	connect(_pYargListener, &YargListener::signalSong, _pMetronomeWidget, &MetronomeWidget::setSongName); // Even if the drum kit is not started
	connect(_pYargListener, &YargListener::signalRhythm, _pMetronomeWidget, &MetronomeWidget::setSongRhythm);
	connect(_pMetronome, &Metronome::signalRunning, this, &MainWindow::updateMetronomeButtons);
	connect(_pMetronome, &Metronome::signalTempo, this, &MainWindow::updateMetronomeButtons);
	updateMetronomeButtons();
	connect(treeViewPadSettings, &TreeViewParameters::signalLearn, this, [this](const AnyProperty::Ptr& pProperty)
	{
		// The editor can be deleted while the dialog is opened, for example if the slot changes
		QTimer::singleShot(0, this, [this, pProperty]() {learnFlams(pProperty);});
	});
	connect(_pMetronomeWidget, &MetronomeWidget::signalSoundsChanged, this, [this](const MetronomeSounds& sounds) {_pSettings->setMetronomeSounds(sounds);});
	connect(_pMetronomeWidget, &MetronomeWidget::signalPatternsChanged, this, [this](const QVariantMap& patterns) {_pSettings->setMetronomePatterns(patterns);});
	connect(&_midiEngine, &MidiEngine::signalMidiOut, _pMetronomeWidget, [this](const MidiMessage& message)
	{
		if (_midiEngine.isRunning() && message.isNoteOnMsg() && message.getValue()>0) // Not during a replay
		{
			_pMetronomeWidget->onPadHit(int(message.getTimestamp()));
		}
	});
	connect(&_midiEngine, &MidiEngine::signalStarted, _pMetronomeWidget, [this]() {_pMetronomeWidget->setPadsAvailable(true);});
	connect(&_midiEngine, &MidiEngine::signalStopped, _pMetronomeWidget, [this]() {_pMetronomeWidget->setPadsAvailable(false);});
	connect(_pMetronomeWidget, &MetronomeWidget::signalTapOptionsChanged, this, [this](bool bExact, int pause) {_pSettings->setMetronomeTapOptions(bExact, pause);});
	connect(_pMetronome, &Metronome::signalError, this, [this](const QString& error) {QMessageBox::critical(this, tr("Metronome"), error);});
	connect(_pMetronome, &Metronome::signalBeat, &_midiEngine, [this](qint64 time, int type)
	{
		const qint64 now = std::chrono::duration_cast<std::chrono::nanoseconds>(std::chrono::steady_clock::now().time_since_epoch()).count();
		_midiEngine.onMetronomeBeat(type, qRound((time-now)/1e6));
	});
	connect(_pClockInput, SIGNAL(signalClock(int, int, int, qint64)), _pMetronome, SLOT(onClock(int, int, int, qint64)));
	connect(&_midiEngine, SIGNAL(signalClock(int, int, int, qint64)), _pMetronome, SLOT(onClock(int, int, int, qint64)));
	connect(_pMetronomeWidget, &MetronomeWidget::signalClockChanged, this, [this](const QString& deviceName)
	{
		_pSettings->setMetronomeClock(deviceName);
		updateMetronomeClock();
	});
	connect(&_midiEngine, &MidiEngine::signalStarted, this, &MainWindow::onEngineClock);
	connect(&_midiEngine, &MidiEngine::signalStartFailed, this, &MainWindow::onEngineClock);
	connect(&_midiEngine, &MidiEngine::signalStopped, this, &MainWindow::onEngineClock);

	// A dialog can be opened: the graph must have finished to process the click
	connect(_pGrapSubWindow, SIGNAL(signalIgnoredHitClicked(const MidiMessage&)), this, SLOT(onIgnoredHitClicked(const MidiMessage&)), Qt::QueuedConnection);
	connect(&_midiEngine, SIGNAL(signalStarted()), this, SLOT(onMidiEngineStarted()));
	connect(&_midiEngine, SIGNAL(signalStopped()), this, SLOT(onMidiEngineStopped()));
	connect(listViewSlots, SIGNAL(signalSlotChanged(const Slot::Ptr&)), this, SLOT(onSlotChanged(const Slot::Ptr&)));
	connect(listViewSlots, SIGNAL(signalSlotChanged(const Slot::Ptr&)), &_midiEngine, SLOT(onSlotChanged(const Slot::Ptr&)));
	connect(_pSpinBoxInputBuffer, SIGNAL(valueChanged(int)), &_midiEngine, SLOT(onInputBufferChanged(int)));

	// Exercises: the score takes the place of the graph
	Exercises::Environment environment;
	environment.pSettings = _pSettings->getQSettings();
	environment.getSlot = [this]() {return getSelectedSlot();};
	environment.getKit = [this]() -> DrumKitMidiMap& {return *_pSettings->getDrumKitMidiMap();};
	environment.getBuffer = [this]() {return _pSpinBoxInputBuffer->value();};
	environment.getMetronomeDelay = [this]() {return _pSettings->getMetronomeDelay();};
	environment.getPattern = [this](int beatCount, int beatUnit) {return _pMetronomeWidget->getPattern(beatCount, beatUnit);};
	environment.getKitName = [this]() {return QFileInfo(QString::fromStdString(_pSettings->getDrumKitConfigPath().generic_string())).completeBaseName();};
	environment.getSongs = [this]() {return _pSongs;};
	environment.isActive = []() {return QGuiApplication::applicationState()==Qt::ApplicationActive;};
	environment.findSongPath = [this](const QString& songId) {return _pSongs ? _pSongs->findSongPath(songId) : QString();};
	environment.applySettings = [this](const Slot::Ptr& pSlot, const std::vector<std::pair<AnyProperty::Ptr, AnyProperty::Value>>& changes) {applySettings(pSlot, changes);};
	_pExercises = new Exercises(environment, _pMetronome, &_midiEngine, this);
	delete dockWidgetExercises->widget();
	QScrollArea* pScrollExercises = new QScrollArea(dockWidgetExercises);
	pScrollExercises->setFrameShape(QFrame::NoFrame);
	pScrollExercises->setWidgetResizable(true);
	pScrollExercises->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
	pScrollExercises->setWidget(_pExercises->getWidget());
	pScrollExercises->setMinimumWidth(_pExercises->getWidget()->minimumSizeHint().width()+style()->pixelMetric(QStyle::PM_ScrollBarExtent));
	dockWidgetExercises->setWidget(pScrollExercises);
	connect(&_midiEngine, &MidiEngine::signalMidiIn, &_pExercises->getPlayer(), &ExercisePlayer::onMidiIn);
	connect(&_midiEngine, &MidiEngine::signalMidiOut, &_pExercises->getPlayer(), &ExercisePlayer::onMessage);
	connect(&_midiEngine, &MidiEngine::signalHitIgnored, &_pExercises->getPlayer(), &ExercisePlayer::onMessage);
	connect(dockWidgetExercises, &QDockWidget::visibilityChanged, _pExercises, &Exercises::setTabVisible); // Also if another tab is in front of it
	createAnalysisTab();
	connect(_pExercises, &Exercises::signalShown, this, [this]() {showScore(true);});
	connect(_pExercises, &Exercises::signalUpdateScore, this, [this](int id)
	{
		const auto update = [this, id]()
		{
			const QString& error = updateSongScore(id);
			if (!error.isEmpty() && _pExercises->getPlayer().isPlaying()) // The songs were read during an exercise
			{
				statusbar->showMessage(error);
			}
			else if (!error.isEmpty())
			{
				QMessageBox::information(this, tr("Exercises"), error);
			}
		};
		const ExerciseList::Node* pNode = _pExercises->getList().find(id);
		if (!pNode || !pNode->pParent || _pSongs->getHistory().isRead() || !_pSongs->findReports(Score::Song::readId(pNode->score.source), pNode->pParent->name).empty())
		{
			delete _pScoreRequest;
			update();
			return;
		}
		useSongs(update); // An old score only has the name of its song: it is found when the songs of YARG are read
	});
	_pExercises->writeFullScore = [this](int id, SongPassage::Exercise& rExercise) {return createSongScore(id, rExercise);};
	connect(_pExercises, &Exercises::signalUpdateScores, this, [this](int folder)
	{
		const QString& error = updateSongScores(folder);
		if (!error.isEmpty())
		{
			QMessageBox::information(this, tr("Exercises"), error);
		}
	});
	connect(_pExercises, &Exercises::signalProposed, this, [this]() {showFullScreenScore(false);}); // The banner is in the main window
	connect(_pExercises, &Exercises::signalAssistantChanged, this, [this]()
	{
		statusbar->removeWidget(_pButtonAssistant); // Even hidden, it would make the status bar higher
		if (_pExercises->isAssistant())
		{
			statusbar->addPermanentWidget(_pButtonAssistant);
			_pButtonAssistant->show();
		}
		_pButtonAssistant->setToolTip(tr("An assistant can use eProDrums: %1").arg(_pExercises->getServer().getAddress()));
	});
	connect(_pTimeBar, &TimeBar::signalScoreChanged, this, &MainWindow::showScore);
	for (auto pSignal : {&ExercisePlayer::signalStateChanged, &ExercisePlayer::signalRhythmChanged})
	{
		connect(&_pExercises->getPlayer(), pSignal, this, [this]() // Same tempo everywhere during an exercise
		{
			const ExercisePlayer& player = _pExercises->getPlayer();
			_pMetronomeWidget->showExercise(player.isPlaying() ? &player.getRhythm() : nullptr);
			updateMetronomeButtons();
		});
	}
	_pScoreWindow = new ScoreWindow(&_pExercises->getPlayer(), _pExercises->getWidget(), this);
	connect(_pTimeBar, &TimeBar::signalFullScreen, this, [this]() {showFullScreenScore(true);});
	connect(_pScoreWindow, &ScoreWindow::signalLeft, this, [this]() {showFullScreenScore(false);});

	layoutGraph->addWidget(_pExercises->getBanner());
	_pWidgetOtherKit = new QWidget(this);
	_pWidgetOtherKit->setObjectName("widgetOtherKit");
	QHBoxLayout* pOtherKit = new QHBoxLayout(_pWidgetOtherKit);
	pOtherKit->setContentsMargins(6, 2, 6, 2);
	_pLabelOtherKit = new QLabel(this);
	_pLabelOtherKit->setObjectName("labelOtherKit");
	_pLabelOtherKit->setWordWrap(true);
	pOtherKit->addWidget(_pLabelOtherKit, 1);
	QPushButton* pButtonTriggers = new QPushButton(Icons::get(Icons::TRIGGER), tr("Triggers..."), this);
	pButtonTriggers->setObjectName("buttonOtherKit");
	connect(pButtonTriggers, &QPushButton::clicked, this, [this]() {openSettings(nullptr, SettingsDlg::SETTING_TRIGGERS);});
	pOtherKit->addWidget(pButtonTriggers);
	_pWidgetOtherKit->hide();
	layoutGraph->addWidget(_pWidgetOtherKit);
	layoutGraph->addWidget(_pGrapSubWindow, 1);
	layoutGraph->addWidget(_pExercises->getView(), 1);
	_pExercises->getView()->hide();
	_pSettings->signalKitDefined.connect([this](DrumKitMidiMap*, const fs::path&) {_pExercises->updateKit();});
	_pSongs = new Songs(_pYargListener, _pExercises, _pSongWidget, environment.getKitName, this);
	pScrollSong->setWidget(_pSongs->getTab());
	layoutGraph->addWidget(_pSongs->getWidget(), 1);
	_pSongs->getWidget()->hide();
	createWeekTab();
	createMixerTab();
	createRehearsal();
	connect(_pTimeBar, &TimeBar::signalSongs, this, &MainWindow::showSongs);
	connect(_pSongs, &Songs::signalSetlist, this, [this](const QString& text) {statusbar->showMessage(text);});
	connect(_pSongs, &Songs::signalChanged, _pExercises, &Exercises::updateSongs); // The songs are read after the exercises: the sound files are found now
	_pExercises->updateSongs(); // The songs of the last time are already known, and the other ones are only read when they are needed
	connect(_pSongs, &Songs::signalScore, this, [this](const QString& songId)
	{
		const QString& error = showSongScore(_pSongs->createReport(songId));
		if (!error.isEmpty())
		{
			QMessageBox::warning(this, tr("Full Score"), error);
		}
	});
	connect(_pSongs, &Songs::signalBars, this, [this](const QString& songId, int firstBar, int lastBar, bool bPractice)
	{
		SongReport report = _pSongs->createReport(songId);
		const SongHistory::Song* pSong = _pSongs->getHistory().getData().find(songId);
		report.length = pSong ? pSong->length : 0;
		const auto show = [&](int last) {return bPractice ? practiceSong(report, firstBar, last) : showSongBars(report, firstBar, last);};
		QString error = show(lastBar);
		if (!error.isEmpty() && lastBar>firstBar) // The song can stop after its hardest bar
		{
			error = show(firstBar);
		}
		if (!error.isEmpty())
		{
			QMessageBox::warning(this, bPractice ? tr("Practice") : tr("Show Score"), error);
		}
	});
	connect(_pSongs, &Songs::signalPractice, this, [this]()
	{
		dockWidgetExercises->show();
		dockWidgetExercises->raise();
	});
	layoutGraph->addWidget(_pTimeBar);

	// Create the slot model
	_pSlotItemModel = new SlotItemModel(_pSettings.get(), NULL, this);
	_pSlotItemModel->setUndoStack(_pUndoStack);

	// The editors show the colors of the kit (connected after the slot model, which updates these colors)
	_pSettings->signalKitDefined.connect([this](DrumKitMidiMap*, const fs::path&)
	{
		if (ParamItemModel* pModel = qobject_cast<ParamItemModel*>(_pProxyModel->sourceModel()))
		{
			pModel->update();
		}
	});

	listViewSlots->setModel(_pSlotItemModel);
	connect(_pSlotItemModel, &SlotItemModel::rowsMoved, this, [this]()
	{
		// The selected slot can have a new index
		_pSettings->setLastSelectedSlotIndex(getSelectedSlotRow());
	});

	// Loading last user settings
	loadUserSettings(_pSettings->getUserSettingsFile().generic_string());

	// The last displayed curves, even if the configuration was not saved
	_userSettings.restoreCurveVisibility(_pSettings->getGraphCurves().toStdString());
	_pGrapSubWindow->loadCurveVisibility();
	connect(_pGrapSubWindow, &GraphSubWindow::signalCurveVisibilityChanged, this, &MainWindow::saveGraphCurves);

	// Building the default config if empty
	if (_userSettings.configSlots.empty())
	{
		_userSettings.configSlots.push_back(createDefaultSlot());
	}

	_pSlotItemModel->setSlots(&_userSettings.configSlots);

	selectLastSlot();

	// Filling midi devices
	_pMidiDevicesWidget->setMidiInDevices(_midiEngine.getMidiInDevices());
	QStringList clockDevices;
	for (const MidiDevice& device : _midiEngine.getMidiInDevices())
	{
		clockDevices << QString::fromUtf8(device.szName.c_str());
	}
	_pMetronomeWidget->setClockDevices(clockDevices, _pSettings->getMetronomeClock());
	_pMidiDevicesWidget->setMidiOutDevices(_midiEngine.getMidiOutDevices());
	if (!ExportVisit::isActive() && _pMidiDevicesWidget->setMidiIn(_pSettings->getMidiIn()) && _pMidiDevicesWidget->setMidiOut(_pSettings->getMidiOut()))
	{
		_pMidiDevicesWidget->onMidiStart();
	}

	// Settings connections
	_pSettings->signalRedrawPeriodChanged.connect(boost::bind(&GraphSubWindow::onRedrawPeriodChanged, _pGrapSubWindow, _1));
	_pSettings->signalCurveWindowLengthChanged.connect(boost::bind(&GraphSubWindow::onCurveWindowLengthChanged, _pGrapSubWindow, _1));
	_pSettings->signalContinuousScrollingChanged.connect(boost::bind(&GraphSubWindow::onContinuousScrollingChanged, _pGrapSubWindow, _1));
	_pSettings->signalBeatOffsetChanged.connect(boost::bind(&GraphSubWindow::onBeatOffsetChanged, _pGrapSubWindow, _1));
	_pSettings->signalBeatOffsetChanged.connect(boost::bind(&TimingWidget::setSongOffset, _pTimingWidget, _1));
	_pTimingWidget->setSongOffset(_pSettings->getBeatOffset());
	_pSettings->signalMetronomeDelayChanged.connect(boost::bind(&GraphSubWindow::onMetronomeDelayChanged, _pGrapSubWindow, _1));
	_pSettings->signalMetronomeDelayChanged.connect(boost::bind(&TimingWidget::setMetronomeOffset, _pTimingWidget, _1));
	_pTimingWidget->setMetronomeOffset(_pSettings->getMetronomeDelay());
	_pGrapSubWindow->onMetronomeDelayChanged(_pSettings->getMetronomeDelay());
	_pSettings->signalSongRhythmsChanged.connect(boost::bind(&GraphSubWindow::onSongRhythmsChanged, _pGrapSubWindow, _1));
	_pSettings->signalSongSectionsChanged.connect(boost::bind(&GraphSubWindow::onSongSectionsChanged, _pGrapSubWindow, _1));
	_pGrapSubWindow->onSongRhythmsChanged(_pSettings->isSongRhythms());
	_pGrapSubWindow->onSongSectionsChanged(_pSettings->isSongSections());
	_pGrapSubWindow->onRedrawPeriodChanged(_pSettings->getRedrawPeriod());
	_pGrapSubWindow->onBeatOffsetChanged(_pSettings->getBeatOffset());
	_pGrapSubWindow->onCurveWindowLengthChanged(_pSettings->getCurveWindowLength());
	_pGrapSubWindow->onContinuousScrollingChanged(_pSettings->isContinuousScrolling());

	// Restore saved docks, toolbars, geometry etc.
	QSettings* pSettings = _pSettings->getQSettings();
	if (!restoreGeometry(pSettings->value("geometry").toByteArray()))
	{
		const QRect& geometry = getFirstGeometry(size(), screen()->availableGeometry());
		resize(geometry.size());
		move(geometry.topLeft());
	}
	resetLayout();
	restoreLayout();
	updateMetronomeClock();

	createPlayers();
	_pTools = new ApplicationTools(this);
	_pExercises->startSavedServer(); // Not before: an assistant must find all the tools

	// Create redo/undo actions and add them to the main menu
	QAction* pUndoAction = _pUndoStack->createUndoAction(this);
	pUndoAction->setIcon(Icons::get(Icons::UNDO));
	pUndoAction->setShortcut(tr("Ctrl+z"));
	menuEdit->insertAction(actionSettings, pUndoAction);
	QAction* pRedoAction = _pUndoStack->createRedoAction(this);
	pRedoAction->setIcon(Icons::get(Icons::REDO));
	pRedoAction->setShortcut(tr("Ctrl+y"));
	menuEdit->insertAction(actionSettings, pRedoAction);
	QAction* pSeparator = new QAction(this);
	pSeparator->setSeparator(true);
	menuEdit->insertAction(actionSettings, pSeparator);

	// Add the docks and toolbars menu to the main menu
	QMenu* pDocksMenu = createPopupMenu();
	pDocksMenu->setTitle(tr("Docks and Toolbars"));
	pDocksMenu->setIcon(Icons::get(Icons::LAYOUT));
	menuWindows->addMenu(pDocksMenu);
	QAction* pActionLayout = menuWindows->addAction(tr("Default Layout"), this, &MainWindow::resetLayout);
	pActionLayout->setObjectName("actionDefaultLayout");

	QAction* pActionFullScreen = menuWindows->addAction(Icons::get(Icons::ZOOM_RESET), tr("Score on the Full Screen"), this, [this]() {showFullScreenScore(true);});
	pActionFullScreen->setObjectName("actionFullScreenScore");
	pActionFullScreen->setShortcut(QKeySequence(Qt::Key_F11));
	pActionFullScreen->setEnabled(false);
	QAction* pActionLyrics = menuWindows->addAction(Icons::get(Icons::VOCALS), tr("Lyrics for the Singer"), this, [this]() {_pRehearsal->getLyricsWindow()->isVisible() ? _pRehearsal->getLyricsWindow()->hide() : _pRehearsal->getLyricsWindow()->open();});
	pActionLyrics->setObjectName("actionLyrics");
	pActionLyrics->setCheckable(true);
	connect(menuWindows, &QMenu::aboutToShow, pActionLyrics, [this, pActionLyrics]() {pActionLyrics->setChecked(_pRehearsal->getLyricsWindow()->isVisible());});
	connect(&_pExercises->getPlayer(), &ExercisePlayer::signalScoreChanged, this, [this, pActionFullScreen]()
	{
		const bool bScore = _pExercises->getPlayer().getState()!=ExercisePlayer::EMPTY;
		pActionFullScreen->setEnabled(bScore);
		_pTimeBar->setFullScreenEnabled(bScore);
	});

	QMenu* pThemeMenu = menuWindows->addMenu(Icons::get(Icons::THEME), tr("Theme"));
	pThemeMenu->setObjectName("menuTheme");
	QActionGroup* pThemes = new QActionGroup(this);
	for (int i=0; i<Theme::TYPE_COUNT; ++i)
	{
		QAction* pAction = pThemeMenu->addAction(Theme::getName(Theme::Type(i)));
		pAction->setCheckable(true);
		pAction->setChecked(i==Theme::getSelected());
		pThemes->addAction(pAction);
		connect(pAction, &QAction::triggered, this, [i]() {Theme::select(Theme::Type(i));});
	}

	// Qt keeps the icons of the previous theme in the title of the docks (queued: the style must be up to date)
	connect(QGuiApplication::styleHints(), &QStyleHints::colorSchemeChanged, this, [this]()
	{
		for (QDockWidget* pDock : findChildren<QDockWidget*>())
		{
			const QDockWidget::DockWidgetFeatures features = pDock->features();
			pDock->setFeatures(features & ~QDockWidget::DockWidgetFloatable);
			pDock->setFeatures(features);
		}
	}, Qt::QueuedConnection);
}

MainWindow::~MainWindow()
{
	// Not during the destruction, some members are already deleted
	_midiEngine.disconnect(this);

	// File > Quit does not close the window
	saveRecording();
	showFullScreenScore(false);

	_pExercises->getPlayers().saveSettings();

	delete _pSoundProgram; // It saves the plugin

	// Before the metronome and the engine
	delete _pTools;
	delete _pSongs;
	delete _pExercises;
	_pExercises = nullptr;

	// The views are deleted after the members: a last change of their size must not read the slots
	listViewSlots->setModel(nullptr);

	// Restoring the std::cout streambuf
	std::cout.rdbuf(_pOldStreambuf);
}

void MainWindow::onMidiEngineStarted()
{
	_pSettings->setMidiIn(_pMidiDevicesWidget->getMidiInString());
	_pSettings->setMidiOut(_pMidiDevicesWidget->getMidiOutString());

	// Back to the drum kit
	_szSessionName.clear();
	_pLabelSession->hide();
	_pWidgetOtherKit->hide();
	_pTimerReplay->stop();

	_pGrapSubWindow->clearPlots();
	_pGrapSubWindow->replot();
	_pTimingWidget->clear();
	forgetAnalyses(true);
	refreshFoundHits(true);
}

void MainWindow::onMidiEngineStopped()
{
	saveRecording();
	const ExercisePlayer& player = _pExercises->getPlayer();
	const bool bFollowed = player.isPlaying() && player.isFollowed(); // It does not need the drum kit
	if (_pSettings->isMetronomeStopped() && _pMetronome->isRunning())
	{
		_bMetronomeToStop = bFollowed; // The one of the user comes back after the score, see onEngineClock()
		if (!bFollowed)
		{
			_pMetronome->setRunning(false);
		}
	}
}

void MainWindow::on_actionSave_As_triggered()
{
	fs::path pathDefaultConfig(_pSettings->getUserSettingsFile());
	QString qszDefaultDir(".\\default.epd");
	if (pathDefaultConfig.has_parent_path())
	{
		qszDefaultDir = pathDefaultConfig.parent_path().generic_string().c_str();
	}

	QFileDialog fileDlg(this, tr("Save configuration file"), qszDefaultDir, "Rock Band Pro Drums (*.epd)");
	fileDlg.setDefaultSuffix("epd");
	fileDlg.setAcceptMode(QFileDialog::AcceptSave);
	if (fileDlg.exec())
	{
		const QStringList& files = fileDlg.selectedFiles();
		saveUserSettings(files[0].toStdString());
	}
}

void MainWindow::selectLastSlot()
{
	QItemSelectionModel* pSelectionModel = listViewSlots->selectionModel();
	if (pSelectionModel)
	{
		int slotIndex = _pSettings->getLastSelectedSlotIndex();
		const QModelIndex& index = _pSlotItemModel->index(slotIndex, 0);
		pSelectionModel->setCurrentIndex(index.isValid() ? index : _pSlotItemModel->index(0, 0), QItemSelectionModel::ClearAndSelect);
	}
}

void MainWindow::on_actionOpen_triggered()
{
	fs::path pathDefaultConfig(_pSettings->getUserSettingsFile());
	QString qszDefaultDir(".\\");
	if (pathDefaultConfig.has_parent_path() && fs::exists(pathDefaultConfig.parent_path()))
	{
		qszDefaultDir = pathDefaultConfig.parent_path().generic_string().c_str();
	}

	QString filePath = QFileDialog::getOpenFileName(this, "Open configuration file", qszDefaultDir, "eProDrums Config File (*.epd)");
	if (filePath.isNull())
	{
		return;
	}

	if (loadUserSettings(filePath.toStdString()))
	{
		saveGraphCurves();
		selectLastSlot();
	}
}

void MainWindow::saveGraphCurves()
{
	_pSettings->setGraphCurves(QString::fromStdString(_userSettings.curveVisibility.to_string()));
}

bool MainWindow::loadUserSettings(const std::string& szFilePath)
{
	if (!fs::is_regular_file(szFilePath))
	{
		return false;
	}

	const QString& error = readUserSettings(szFilePath);
	if (!error.isEmpty())
	{
		// The current configuration and its file have not changed
		if (_userSettings.filePath.empty())
		{
			_pSettings->setUserSettingsFile("./");
		}
		QMessageBox::critical(this, tr("Error while loading configuration"), tr("Error while loading the configuration.\n%1\n%2").arg(QString::fromStdString(szFilePath), error));
	}
	return error.isEmpty();
}

QString MainWindow::readUserSettings(const std::string& szFilePath)
{
	Mutex::scoped_lock lock(_mutex);

	const fs::path pathConfig(szFilePath);
	UserSettings userSettings(_userSettings);
	const QString& error = ArchiveFile::read(QString::fromStdString(szFilePath), "_userSettings", userSettings);
	if (!error.isEmpty())
	{
		return error;
	}
	if (userSettings.configSlots.empty())
	{
		userSettings.configSlots.push_back(createDefaultSlot());
	}

	try
	{
		_pUndoStack->clear(); // The changes of the slots which are not here anymore
		_userSettings = userSettings;
		_userSettings.filePath = pathConfig.generic_string();

		_pSlotItemModel->setSlots(&_userSettings.configSlots);

		// Global settings and all slots are connected, we can reload/load the drum kit map
		_pSettings->reloadDrumKitMidiMap();
		_pSettings->setUserSettingsFile(pathConfig.generic_string());

		updateTitle(pathConfig.filename().string().c_str());
		_pSpinBoxInputBuffer->setValue(_userSettings.bufferLength);

		// Set curve visibility
		_pGrapSubWindow->loadCurveVisibility();
	}
	catch (const std::exception& e)
	{
		return e.what();
	}
	return QString();
}

void MainWindow::saveUserSettings(const std::string& szFilePath)
{
	const QString& error = writeUserSettings(szFilePath);
	if (!error.isEmpty())
	{
		QMessageBox::critical(this, "Error while saving configuration", QString("Error while saving configuration. Reason : %1").arg(error));
	}
}

QString MainWindow::writeUserSettings(const std::string& szFilePath, bool bCopy)
{
	_pGrapSubWindow->saveCurveVisibility();

	const QString& error = ArchiveFile::write(QString::fromStdString(szFilePath), "_userSettings", _userSettings);
	if (error.isEmpty() && !bCopy)
	{
		const fs::path pathConfig(szFilePath);
		_userSettings.filePath = pathConfig.generic_string();
		_pSettings->setUserSettingsFile(pathConfig.generic_string());
		updateTitle(pathConfig.filename().string().c_str());
	}
	return error;
}

void MainWindow::on_actionSave_triggered()
{
	if (fs::exists(_userSettings.filePath) && !fs::is_directory(_userSettings.filePath))
	{
		saveUserSettings(_userSettings.filePath);
	}
	else
	{
		on_actionSave_As_triggered();
	}
}

void MainWindow::on_actionOpen_Session_triggered()
{
	const QString& filePath = QFileDialog::getOpenFileName(this, tr("Open session"), _pSettings->getOpenedSessionDir(), tr("Session or hit recording (*.csv)"));
	if (!filePath.isEmpty())
	{
		openSession(filePath);
	}
}

void MainWindow::openSession(const QString& filePath)
{
	// Only modified if it can't be recorded
	saveRecording();
	if (_pSession->isModified() && _pSession->getHitCount()>0 && QMessageBox::question(this, tr("Open Session"),
			tr("The last session is not saved. Replace it?"),
			QMessageBox::Yes | QMessageBox::No, QMessageBox::No) != QMessageBox::Yes)
	{
		return;
	}

	const QString& error = _pSession->load(filePath);
	if (!error.isEmpty())
	{
		QMessageBox::critical(this, tr("Open Session"), error);
		return;
	}

	_pSettings->setOpenedSessionDir(QFileInfo(filePath).absolutePath());
	_midiEngine.stop();
	_pHitHistory->setHits(*_pSession);
	showSession(QFileInfo(filePath).fileName());
}

void MainWindow::on_actionSave_Session_triggered()
{
	if (_pSession->getMessages().empty())
	{
		QMessageBox::information(this, tr("Save Session"), tr("The drum kit has sent nothing since the last start."));
		return;
	}

	const QString szDefaultName = QDateTime::currentDateTime().toString("'session-'yyyyMMdd-HHmm'.csv'");
	const QString& filePath = QFileDialog::getSaveFileName(this, tr("Save session"), QDir(_pSettings->getSessionDir()).filePath(szDefaultName), tr("Session (*.csv)"));
	if (!filePath.isEmpty())
	{
		const QString& error = _pSession->save(filePath);
		if (!error.isEmpty())
		{
			QMessageBox::critical(this, tr("Save Session"), error);
			return;
		}
		_pSettings->setSessionDir(QFileInfo(filePath).absolutePath());
	}
}

void MainWindow::on_actionShow_Recordings_triggered()
{
	saveRecording();
	const QString& directory = _pSettings->getRecordingDir();
	QDir().mkpath(directory);
	QDesktopServices::openUrl(QUrl::fromLocalFile(directory));
}

/**
 * The session is never lost, even if the user forgets to save it.
 */
void MainWindow::saveRecording()
{
	const QString& error = _pSession->saveRecording(_pSettings->getRecordingDir());
	if (!error.isEmpty())
	{
		statusbar->showMessage(tr("The session is not recorded: %1").arg(error));
	}
}

QString MainWindow::findExportItems(Export::List& rItems)
{
	saveRecording();
	if (_pSession->isModified() && _pSession->getHitCount()>0)
	{
		return tr("The last session can't be recorded. Save it first with File, Save Session.");
	}
	const QStringList dirs = {_pSettings->getRecordingDir(), _pSettings->getSessionDir(), _pSettings->getOpenedSessionDir()};
	rItems = Export::find(dirs, _pExercises->getDirectory(), _pExercises->getResults(), QDateTime::currentDateTime());
	return QString();
}

/// @param chosen Empty: the current player
std::vector<qint64> MainWindow::getExportPlayers(const std::vector<qint64>& chosen) const
{
	const Players& players = _pExercises->getPlayers();
	return chosen.empty() ? std::vector<qint64>{players.isGuest() ? players.getLast() : players.getCurrent()} : chosen;
}

QString MainWindow::writeExport(const QString& filePath, const Export::List& allItems, std::vector<YargExport::Song>* pSongs, const std::vector<qint64>& chosen)
{
	const Players& allPlayers = _pExercises->getPlayers();
	const std::vector<qint64> players = getExportPlayers(chosen);
	Export::List items = allItems;
	Export::keepPlayers(items, players);
	const auto getName = [](const fs::path& path, const QString& defaultName, const QString& suffix)
	{
		const QString& name = QFileInfo(QString::fromStdString(path.generic_string())).completeBaseName();
		return (name.isEmpty() ? defaultName : name)+suffix;
	};

	// What is displayed, even if it is not saved
	Export::Files files;
	try
	{
		_pGrapSubWindow->saveCurveVisibility();
		std::ostringstream configuration;
		{
			boost::archive::xml_oarchive oa(configuration);
			oa << BOOST_SERIALIZATION_NVP(_userSettings);
		} // The end of the archive is written by the destructor
		files.push_back(std::make_pair(getName(_userSettings.filePath, "Configuration", ".epd"), QByteArray::fromStdString(configuration.str())));

		const DrumKitMidiMap& drumKit = *_pSettings->getDrumKitMidiMap();
		std::ostringstream kit;
		{
			boost::archive::xml_oarchive oa(kit);
			oa << boost::serialization::make_nvp("_drumKitMidiMap", drumKit);
		}
		files.push_back(std::make_pair(getName(_pSettings->getDrumKitConfigPath(), "Drum kit", ".kit"), QByteArray::fromStdString(kit.str())));
		files.push_back(std::make_pair(getName(_pSettings->getTriggersConfigFile().toStdString(), "Triggers", QString(".")+TriggerConfig::FILE_SUFFIX), TriggerConfig(drumKit).toXml()));
	}
	catch (const std::exception& e)
	{
		return e.what();
	}
	files.push_back(std::make_pair(QString("settings.json"), QJsonDocument(_pTools->getReport()).toJson()));
	const QByteArray& statistics = _pExercises->getStatistics().getContent(allPlayers.getExported(players));
	if (!statistics.isEmpty())
	{
		files.push_back(std::make_pair(QString("statistics.db"), statistics));
	}
	const QByteArray& pads = _padHistory.getContent();
	if (!pads.isEmpty())
	{
		files.push_back(std::make_pair(QString("pad-history.json"), pads));
	}
	if (pSongs)
	{
		std::vector<QByteArray> sessions;
		for (const Export::Item& item : items)
		{
			if (item.bSelected && item.name.endsWith(".csv"))
			{
				sessions.push_back(item.data);
			}
		}
		QApplication::setOverrideCursor(Qt::WaitCursor);
		const auto isExported = [&](const SongResult& play)
		{
			return allPlayers.hasAllProfiles() || std::find(players.begin(), players.end(), allPlayers.getOwner(play))!=players.end();
		};
		std::vector<SongResult> plays = YargExport::findPlays(sessions, _pYargListener->getSavedDirectories());
		plays.erase(std::remove_if(plays.begin(), plays.end(), [&isExported](const SongResult& play) {return !isExported(play);}), plays.end());
		const Export::Files& songs = YargExport::create(plays, [this](const SongResult& play)
		{
			// Known since the song was played, or by the list of the songs
			for (const SongReport& report : _songReports)
			{
				if (report.result.song==play.song && !report.songPath.isEmpty())
				{
					return report.songPath;
				}
			}
			const SongHistory::Song* pSong = _pSongs->getHistory().getData().find(SongHistory::getSongId(play));
			return pSong ? pSong->path : QString();
		}, *pSongs, !allPlayers.hasAllProfiles() ? std::function<bool(const SongResult&)>(isExported) : std::function<bool(const SongResult&)>());
		QApplication::restoreOverrideCursor();
		files.insert(files.end(), songs.begin(), songs.end());
	}
	return Export::write(filePath, files, items);
}

void MainWindow::updateTitle(const QString& fileName)
{
	QString title = QApplication::applicationName();
	if (ExportVisit::isActive())
	{
		title += " - "+tr("Export %1").arg(ExportVisit::getName());
	}
	setWindowTitle(fileName.isEmpty() ? title : QString("%1 - [%2]").arg(title, fileName));
}

void MainWindow::on_actionOpen_Export_triggered()
{
	QSettings* pSettings = _pSettings->getQSettings();
	const QString& directory = pSettings->value("ExportDir", QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation)).toString();
	const QString& filePath = QFileDialog::getOpenFileName(this, tr("Open an export"), directory, tr("Archive (*.zip)"));
	if (filePath.isEmpty())
	{
		return;
	}
	const QString& error = openExport(filePath);
	if (!error.isEmpty())
	{
		QMessageBox::critical(this, tr("Open Export"), error);
		return;
	}
	pSettings->setValue("ExportDir", QFileInfo(filePath).absolutePath());
}

QString MainWindow::openExport(const QString& filePath, int mcpPort)
{
	QApplication::setOverrideCursor(Qt::WaitCursor);
	const QString& error = ExportVisit::start(filePath, mcpPort);
	QApplication::restoreOverrideCursor();
	if (error.isEmpty())
	{
		statusbar->showMessage(tr("%1 is opened in another eProDrums: nothing is changed here").arg(QDir::toNativeSeparators(filePath)));
	}
	return error;
}

void MainWindow::showExportVisit()
{
	if (!ExportVisit::isActive())
	{
		return;
	}

	// The other settings of the export. Its folders and its devices are not in it
	const QJsonObject& settings = ExportVisit::getSettings();
	for (const ApplicationTools::Parameter& parameter : _pTools->getParameters())
	{
		const QJsonValue& value = settings[parameter.key];
		if (!value.isUndefined() && parameter.key!="metronome.midi_clock" && parameter.key!="yarg.folder" && parameter.check(value).isEmpty() && parameter.get()!=value)
		{
			parameter.set(value); // What can not be set here keeps the value of this computer
		}
	}
	const Slot::List& configSlots = _userSettings.configSlots;
	const auto itSlot = std::find_if(configSlots.begin(), configSlots.end(), [](const Slot::Ptr& pSlot) {return pSlot->getName()==ExportVisit::getSlotName();});
	if (itSlot!=configSlots.end() && listViewSlots->selectionModel())
	{
		listViewSlots->selectionModel()->setCurrentIndex(_pSlotItemModel->index(int(itSlot-configSlots.begin()), 0), QItemSelectionModel::ClearAndSelect);
	}
	_pUndoStack->clear();

	QLabel* pLabel = new QLabel(tr("Export %1: your settings and your files are not changed").arg(ExportVisit::getName()), this);
	pLabel->setObjectName("labelExportVisit");
	statusbar->insertPermanentWidget(0, pLabel);
	if (!ExportVisit::getLastSession().isEmpty())
	{
		openSession(ExportVisit::getLastSession());
	}
}

void MainWindow::on_actionExport_triggered()
{
	Export::List items;
	const QString& findError = findExportItems(items);
	if (!findError.isEmpty())
	{
		QMessageBox::critical(this, tr("Export Everything"), findError);
		return;
	}

	ExportDlg dialog(items, tr("the configuration with all the slots, the drum kit, its triggers and the other settings"), this);
	const auto getPlayed = [this](qint64 id) {return PlayerDialogs::getPlayedText(int(_pSongs->getHistory().getPlays(id).size()), int(_pExercises->getStatistics().getAttempts(id).size()));};
	dialog.setPlayers(_pExercises->getPlayers(), getPlayed);
	if (dialog.exec()!=QDialog::Accepted)
	{
		return;
	}

	QSettings* pSettings = _pSettings->getQSettings();
	const QString& directory = pSettings->value("ExportDir", QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation)).toString();
	const QString& defaultName = QDateTime::currentDateTime().toString("'eprodrums-'yyyyMMdd-HHmm'.zip'");
	const QString& filePath = QFileDialog::getSaveFileName(this, tr("Export everything"), QDir(directory).filePath(defaultName), tr("Archive (*.zip)"));
	if (filePath.isEmpty())
	{
		return;
	}
	std::vector<YargExport::Song> songs;
	const QString& error = writeExport(filePath, dialog.getItems(), dialog.isYargSongs() ? &songs : nullptr, dialog.getPlayers());
	if (!error.isEmpty())
	{
		QMessageBox::critical(this, tr("Export Everything"), error);
		return;
	}
	pSettings->setValue("ExportDir", QFileInfo(filePath).absolutePath());
	const int complete = int(std::count_if(songs.begin(), songs.end(), [](const YargExport::Song& song) {return song.bReplay && song.bNotes;}));
	statusbar->showMessage(songs.empty() ? tr("Exported: %1").arg(QDir::toNativeSeparators(filePath))
		: tr("Exported: %1, with the replay and the notes of %2 of the %3 songs played in YARG").arg(QDir::toNativeSeparators(filePath)).arg(complete).arg(songs.size()));
}

void MainWindow::on_actionReplay_Session_triggered()
{
	if (_pSession->getMessages().empty())
	{
		QMessageBox::information(this, tr("Replay Session"), tr("There is no session: play something or open a session first."));
		return;
	}

	_midiEngine.stop();
	showSession(_szSessionName.isEmpty() ? tr("last session") : _szSessionName);
}

/**
 * Display the start of the session.
 */
void MainWindow::showSession(const QString& szName)
{
	const MidiSession::List& messages = _pSession->getMessages();
	const int start = messages.front().time;

	_szSessionName = szName;
	updateSessionLabel();
	showScore(false);
	forgetAnalyses(false);
	if (getSessionId()!=_searchSession)
	{
		refreshFoundHits(true);
	}

	_pTimerReplay->stop();
	_pTimeBar->setTimes(start, messages.back().time);
	_pGrapSubWindow->beginReplay();
	_pTimingWidget->clear();
	_midiEngine.replay(messages);
	_pGrapSubWindow->endReplay(std::max(0, start-500));
	refreshFoundHits(false);
}

void MainWindow::updateSessionLabel()
{
	const MidiSession::List& messages = _pSession->getMessages();
	const int seconds = (messages.back().time-messages.front().time)/1000;
	_pLabelSession->setText(tr("Session: %1 (%2:%3, %4 hits). Click on Start to go back to the drum kit").arg(_szSessionName)
			.arg(seconds/60).arg(seconds%60, 2, 10, QChar('0')).arg(_pSession->getHitCount()));
	_pLabelSession->show();

	// Played on another drum kit: the graph would be empty without a reason
	std::set<int> knownNotes;
	for (const Trigger& trigger : _pSettings->getDrumKitMidiMap()->getTriggers())
	{
		for (size_t i=0; i<trigger.inputNotes.size(); ++i) {knownNotes.insert(trigger.inputNotes.at(i).midiNote);}
	}
	const int unknownCount = int(std::count_if(messages.begin(), messages.end(), [&knownNotes](const MidiSession::Message& message)
	{
		return MidiSession::isHit(message) && knownNotes.count(message.data1)==0;
	}));
	const int count = int(_pSession->getHitCount());
	_pWidgetOtherKit->setVisible(unknownCount>=std::max(1, count/MIN_OTHER_KIT));
	_pLabelOtherKit->setText(tr("%1 of the %2 hits of this session have no pad: it was probably played on another drum kit. Open the triggers of this drum kit in the settings to see them.").arg(unknownCount).arg(count));
}

QString MainWindow::updateSlotShortcut(int id)
{
	if (ExportVisit::isActive())
	{
		return QString(); // The keys stay to the usual eProDrums
	}
	return _pGlobalShortcuts->setShortcut(id, _pSettings->getSlotShortcut(static_cast<Settings::SlotShortcut>(id)));
}

/**
 * Change the slot without leaving the game.
 * @param offset 1 for the next slot, -1 for the previous one
 */
void MainWindow::onSlotRequested(int offset)
{
	// The hits played while a dialog is opened are for this dialog
	if (!QApplication::activeModalWidget() && listViewSlots->selectNextSlot(offset))
	{
		_pSlotOverlay->showText(listViewSlots->currentIndex().data().toString());
	}
}

void MainWindow::scheduleReplay()
{
	_bOnlySession = false;
	if (!_szSessionName.isEmpty() || (_pExercises && _pExercises->getPlayer().getState()==ExercisePlayer::FINISHED))
	{
		_pTimerReplay->start();
	}
}

/**
 * A setting has changed: same zone of the session with the new settings.
 */
void MainWindow::onReplayTimeout()
{
	if (!_bOnlySession)
	{
		_pExercises->refresh();
	}
	_bOnlySession = false;
	if (_szSessionName.isEmpty())
	{
		return;
	}
	updateSessionLabel(); // The drum kit can be another one
	_pGrapSubWindow->beginReplay();
	_pTimingWidget->clear();
	_midiEngine.replay(_pSession->getMessages());
	_pGrapSubWindow->endReplay(-1);
	refreshFoundHits(false);
}

void MainWindow::on_actionQuit_triggered()
{
	QApplication::exit();
}

void MainWindow::onInputBufferChanged(int value)
{
	_userSettings.bufferLength = value;
}

Slot::Ptr MainWindow::createDefaultSlot(const QString& szSlotName)
{
	Slot::Ptr pDefaultSlot(new Slot());
	pDefaultSlot->setName(szSlotName);

	// Snare
	const Pad::Ptr& pElSnare = Pad::Ptr(new Pad(Pad::SNARE, Pad::NOTE_SNARE));
	pElSnare->typeFlam->set(Pad::TOM1);
	pDefaultSlot->getPads().push_back(pElSnare);

	// Hi Hat
	const Pad::Ptr& pElHihat = Pad::Ptr(new Pad(Pad::HIHAT, Pad::NOTE_HIHAT)); 
	pElHihat->typeFlam->set(Pad::SNARE);
	pDefaultSlot->getPads().push_back(pElHihat);

	// Hi Hat Pedal
	const HiHatPedalElement::Ptr& pElHihatPedal = HiHatPedalElement::Ptr(new HiHatPedalElement());
	pDefaultSlot->getPads().push_back(pElHihatPedal);

	const Pad::Ptr& pElTom1 = Pad::Ptr(new Pad(Pad::TOM1, Pad::NOTE_TOM1)); 
	pElTom1->typeFlam->set(Pad::TOM2);
	pDefaultSlot->getPads().push_back(pElTom1);

	const Pad::Ptr& pElTom2 = Pad::Ptr(new Pad(Pad::TOM2, Pad::NOTE_TOM2)); 
	pElTom2->typeFlam->set(Pad::TOM3);
	pDefaultSlot->getPads().push_back(pElTom2);

	const Pad::Ptr& pElTom3 = Pad::Ptr(new Pad(Pad::TOM3, Pad::NOTE_TOM3)); 
	pElTom3->typeFlam->set(Pad::TOM2);
	pDefaultSlot->getPads().push_back(pElTom3);

	const Pad::Ptr& pElCrash1 = Pad::Ptr(new Pad(Pad::LEFT_CHAMELEON_CRASH, Pad::NOTE_LEFT_CHAMELEON_CRASH)); 
	pElCrash1->typeFlam->set(Pad::RIDE);
	pDefaultSlot->getPads().push_back(pElCrash1);

	const Pad::Ptr& pElCrash2 = Pad::Ptr(new Pad(Pad::RIGHT_CRASH, Pad::NOTE_RIGHT_CRASH)); 
	pElCrash2->typeFlam->set(Pad::RIDE);
	pDefaultSlot->getPads().push_back(pElCrash2);

	const Pad::Ptr& pElRide = Pad::Ptr(new Pad(Pad::RIDE, Pad::NOTE_RIDE)); 
	pElRide->typeFlam->set(Pad::RIGHT_CRASH);
	pDefaultSlot->getPads().push_back(pElRide);

	const Pad::Ptr& pElBassDrum = Pad::Ptr(new Pad(Pad::BASS_DRUM, Pad::NOTE_BASS_DRUM)); 
	pDefaultSlot->getPads().push_back(pElBassDrum);

	pDefaultSlot->updatePads();

	return pDefaultSlot;
}

void MainWindow::startMcpServer(int port)
{
	_pExercises->startServer(port);
}

void MainWindow::on_actionAssistant_triggered()
{
	QString applicationPath(QApplication::applicationDirPath());
	std::vector<QFileInfo> collections;
	collections.push_back(QFileInfo(applicationPath + "/doc/collection.qhc"));
	collections.push_back(QFileInfo(applicationPath + "/../doc/collection.qhc"));
	QString collectionPath;
	for (size_t i=0; i<collections.size(); ++i)
	{
		if (collections[i].exists())
		{
			collectionPath = collections[i].filePath();
			break;
		}
	}

	if (!collectionPath.isEmpty())
	{
#ifdef _WIN32
		QFileInfo program(applicationPath + "/assistant.exe");
#else
		QFileInfo program(applicationPath + "/assistant");
#endif
		if (program.exists())
		{
			QStringList arguments;
			arguments << "-collectionFile" << collectionPath;
			_pProcessAssistant->start(program.filePath(), arguments);
		}
		else
		{
			QMessageBox::critical(this, tr("Error can't find assistant"), tr("Can't find the binary \"%1\"").arg(program.filePath()));
		}
	}
}

void MainWindow::on_actionAbout_triggered()
{
	boost::format fmtMsg("%s (beta) %s");
	fmtMsg%QApplication::applicationName().toStdString()%QApplication::applicationVersion().toStdString();
	DialogAbout dlgAbout(this, fmtMsg.str(), "FromtonRouge");
	dlgAbout.exec();
}

void MainWindow::on_pushButtonClearLogs_clicked(bool)
{
	textEditLog->clear();
}

void MainWindow::on_tabBarPadSettings_currentChanged(int index)
{
	switch(index)
	{
	case ParamItemProxyModel::TYPE_HIHAT:
		{
			_pGrapSubWindow->showHiHatLayers(true);
			_pGrapSubWindow->showFootCancelLayers(false);
			_pGrapSubWindow->showHiHatPedalMaskLayer(false);
			break;
		}
	case ParamItemProxyModel::TYPE_FOOT_CANCEL:
		{
			_pGrapSubWindow->showHiHatLayers(false);
			_pGrapSubWindow->showFootCancelLayers(true);
			_pGrapSubWindow->showHiHatPedalMaskLayer(true);
			break;
		}
	default:
		{
			break;
		}
	}

	pushButtonLearnHiHat->setVisible(index==ParamItemProxyModel::TYPE_HIHAT);
	_pProxyModel->setPadSettingsType(index);
	_pProxyModel->invalidate();
	treeViewPadSettings->openEditors();
}

void MainWindow::on_actionSettings_triggered()
{
	openSettings();
}

/**
 * Show the setting that ignored this hit: a trigger in the settings, or a pad setting of the current slot.
 */
void MainWindow::onIgnoredHitClicked(const MidiMessage& midiMessage)
{
	const MidiMessage::IgnoreReason reason = midiMessage.getIgnoreReason();
	if (midiMessage.isFalseHit())
	{
		openSettings(&midiMessage);
		return;
	}

	const Slot::Ptr& pSlot = getSelectedSlot();
	if (!pSlot.get())
	{
		return;
	}

	const Pad::List& pads = pSlot->getPads();
	const HiHatPedalElement::Ptr& pPedal = boost::dynamic_pointer_cast<HiHatPedalElement>(pads[Pad::HIHAT_PEDAL]);
	switch (reason)
	{
	case MidiMessage::IGNORED_BECAUSE_FOOT_CANCEL:
		{
			showPadSetting(ParamItemProxyModel::TYPE_FOOT_CANCEL, pPedal->isFootCancel);
			break;
		}
	case MidiMessage::IGNORED_BECAUSE_PEDAL_HIT:
		{
			showPadSetting(ParamItemProxyModel::TYPE_FOOT_CANCEL, pPedal->isFootCancelAfterPedalHit);
			break;
		}
	case MidiMessage::IGNORED_BECAUSE_OPEN:
		{
			showPadSetting(ParamItemProxyModel::TYPE_FOOT_CANCEL, pPedal->isCancelHitWhileOpen);
			break;
		}
	default:
		{
			break;
		}
	}
}

void MainWindow::showPadSetting(int padSettingsType, const AnyProperty::Ptr& pProperty)
{
	dockWidgetPadSettings->show();
	dockWidgetPadSettings->raise();
	tabBarPadSettings->setCurrentIndex(padSettingsType);
	treeViewPadSettings->selectProperty(pProperty);
}

/// @return false if the property is not in this model
static bool setParameter(ParamItemModel& rModel, const AnyProperty::Ptr& pProperty, const AnyProperty::Value& value, const QModelIndex& parent=QModelIndex())
{
	for (int i=0; i<rModel.rowCount(parent); ++i)
	{
		const QModelIndex& index = rModel.index(i, 1, parent);
		Parameter parameter = index.data(Qt::EditRole).value<Parameter>();
		if (parameter.getProperty()==pProperty)
		{
			parameter.setValue(value);
			return rModel.setData(index, QVariant::fromValue(parameter), Qt::EditRole);
		}
		if (setParameter(rModel, pProperty, value, rModel.index(i, 0, parent)))
		{
			return true;
		}
	}
	return false;
}

/**
 * Find the settings of the flams from what the user plays.
 * @param pProperty Function of the flams of a pad of the selected slot
 */
void MainWindow::learnFlams(const AnyProperty::Ptr& pProperty)
{
	const Slot::Ptr pSlot = getSelectedSlot(); // The slot can be changed from the drum kit in the meantime
	if (!pSlot || !pSlot->model)
	{
		return;
	}
	const Pad::List& pads = pSlot->getPads();
	const Pad::List::const_iterator it = std::find_if(pads.begin(), pads.end(), [&](const Pad::Ptr& p) {return p->funcFlams==pProperty;});
	if (it==pads.end())
	{
		return;
	}
	if (!_midiEngine.isRunning())
	{
		QMessageBox::information(this, tr("Learn the flams"), tr("eProDrums does not receive your drum kit: click on Start first."));
		return;
	}

	const Pad::Ptr pPad = *it;
	bool bAccepted = false;
	FlamLearner::Result result;
	{
		FlamLearnDlg dialog(_pMetronome, pPad->type->get(), pPad->getName(), QColor(pPad->color->get()), pPad->flamCancelDuringRoll->get(), this);
		connect(&_midiEngine, &MidiEngine::signalMidiOut, &dialog, &FlamLearnDlg::onHit);
		connect(&_midiEngine, &MidiEngine::signalHitIgnored, &dialog, &FlamLearnDlg::onHit);
		connect(&_midiEngine, &MidiEngine::signalBeat, &dialog, &FlamLearnDlg::onBeat);
		bAccepted = dialog.exec()==QDialog::Accepted;
		result = dialog.getResult();
	}
	updateMetronomeButtons(); // The tempo has been restored

	if (bAccepted && !result.curve.isEmpty())
	{
		pSlot->model->beginUndoMacro(tr("Flams learned: %1").arg(pPad->getName()));
		setParameter(*pSlot->model, pPad->isFlamActivated, true);
		setParameter(*pSlot->model, pPad->funcFlams, result.curve);
		setParameter(*pSlot->model, pPad->flamCancelDuringRoll, result.roll);
		pSlot->model->endUndoMacro();
	}
}

/**
 * Find the settings of the hi-hat pedal from what the user plays.
 */
void MainWindow::applySettings(const Slot::Ptr& pSlot, const std::vector<std::pair<AnyProperty::Ptr, AnyProperty::Value>>& changes)
{
	createSlotModel(pSlot);
	if (pSlot->model)
	{
		_pUndoStack->beginMacro(tr("Proposed settings"));
		for (const std::pair<AnyProperty::Ptr, AnyProperty::Value>& change : changes)
		{
			setParameter(*pSlot->model, change.first, change.second);
		}
		_pUndoStack->endMacro();
	}
}

void MainWindow::setGraphLanes(bool state)
{
	_pSettings->setGraphLanes(state);
	_pGrapSubWindow->setLanesVisible(state);
}

/**
 * @param firstBar From 1
 * @param pIds Exercises of these bars
 * @return Error message, empty if the first exercise is shown
 */
QString MainWindow::practiceSong(const SongReport& report, int firstBar, int lastBar, const std::function<void(const QString&)>& callback, std::vector<int>* pIds)
{
	QString error;
	const std::vector<SongPassage::Exercise>& exercises = SongPassage::createExercises(report, firstBar, lastBar, &error);
	if (exercises.empty())
	{
		return error;
	}
	dockWidgetExercises->show();
	dockWidgetExercises->raise();
	_pSongs->rememberSongPath(report);
	return _pExercises->addSong(report.result.song, SongPassage::getBarsText(report, firstBar, lastBar), exercises, callback, pIds);
}

/// Only to read these bars: nothing is added to the list, and the tab of the song stays in front
QString MainWindow::showSongBars(const SongReport& report, int firstBar, int lastBar, const std::function<void(const QString&)>& callback)
{
	QString error;
	const std::vector<SongPassage::Exercise>& scores = SongPassage::createScore(report, firstBar, lastBar, &error);
	if (scores.empty())
	{
		return error;
	}
	_pSongs->rememberSongPath(report);
	return _pExercises->showSong(report.result.song, SongPassage::getBarsText(report, firstBar, lastBar), scores[0], callback);
}

/// All the song, with its repeats
QString MainWindow::showSongScore(const SongReport& report, const std::function<void(const QString&)>& callback, std::vector<int>* pIds)
{
	QString error;
	const std::vector<SongPassage::Exercise>& exercises = SongScore::createExercises(report, &error);
	if (exercises.empty())
	{
		return error;
	}
	dockWidgetExercises->show();
	dockWidgetExercises->raise();
	_pSongs->rememberSongPath(report);
	return _pExercises->addSong(report.result.song, QString(), exercises, callback, pIds);
}

void MainWindow::useSongs(const std::function<void()>& action)
{
	delete _pScoreRequest;
	statusbar->showMessage(tr("The songs of YARG are being read..."));
	QObject* pWaiting = new QObject(this);
	_pScoreRequest = pWaiting;
	connect(_pSongs, &Songs::signalChanged, pWaiting, [this, pWaiting, action]()
	{
		if (_pSongs->getHistory().isRead())
		{
			_pSongs->disconnect(pWaiting);
			pWaiting->deleteLater();
			statusbar->clearMessage();
			QTimer::singleShot(0, this, action);
		}
	});
	_pSongs->use();
}

QString MainWindow::updateSongScores(int folder)
{
	if (!_pExercises->hasFullScores(folder))
	{
		return tr("There is no full score of a song in this folder.");
	}
	if (_pSongs->getHistory().isRead())
	{
		return _pExercises->updateScores(folder);
	}
	useSongs([this, folder]()
	{
		const QString& error = _pExercises->updateScores(folder);
		if (!error.isEmpty()) // Nobody waits for the answer anymore
		{
			statusbar->showMessage(error);
		}
	});
	return QString();
}

/// The score of the list can be older than the accents, the album... which eProDrums writes now
QString MainWindow::updateSongScore(int id, const std::function<void(const QString&)>& callback)
{
	SongPassage::Exercise exercise;
	const QString& error = createSongScore(id, exercise);
	return error.isEmpty() ? _pExercises->updateScore(id, exercise, callback) : error;
}

QString MainWindow::createSongScore(int id, SongPassage::Exercise& rExercise)
{
	const ExerciseList::Node* pNode = _pExercises->getList().find(id);
	if (!pNode || !_pExercises->isFullScore(id))
	{
		return tr("This is not the full score of a song.");
	}
	std::vector<SongReport> reports = _pSongs->findReports(Score::Song::readId(pNode->score.source), pNode->pParent->name);
	if (reports.empty())
	{
		if (!_pSongs->getHistory().isRead())
		{
			_pSongs->use();
			return tr("The songs of YARG are still being read. Try again in a moment.");
		}
		return tr("The song \"%1\" is not found in the folders of YARG.").arg(pNode->pParent->name);
	}
	// The instrument and the difficulty of this score: in its name, or in its instructions if the user has changed its name
	const QString name = pNode->name.section('(', 1).section(')', 0, 0);
	QString mode;
	int modeInstrument = 0;
	int modeDifficulty = 0;
	for (int instrument=SongResult::FOUR_LANE_DRUMS; instrument<=SongResult::ELITE_DRUMS; ++instrument)
	{
		for (int difficulty=SongChart::EASY; difficulty<=SongChart::EXPERT_PLUS; ++difficulty)
		{
			SongResult result = reports[0].result;
			result.instrument = instrument;
			result.difficulty = difficulty;
			const QString text = result.getModeText();
			const bool bFound = text==name || (mode!=name && text.size()>mode.size() && pNode->score.instructions.contains(text+".")); // "Drums Expert" is also in "Pro Drums Expert"
			mode = bFound ? text : mode;
			modeInstrument = bFound ? instrument : modeInstrument;
			modeDifficulty = bFound ? difficulty : modeDifficulty;
		}
	}
	QString error;
	for (SongReport& rReport : reports)
	{
		if (!mode.isEmpty())
		{
			rReport.result.instrument = modeInstrument;
			rReport.result.difficulty = modeDifficulty;
			rReport.mode = modeInstrument==SongResult::FIVE_LANE_DRUMS ? SongChart::FIVE_LANES : SongChart::PRO;
		}
		const std::vector<SongPassage::Exercise>& exercises = SongScore::createExercises(rReport, &error);
		if (!exercises.empty() && (reports.size()==1 || _pExercises->isSameMusic(id, exercises[0])))
		{
			_pSongs->rememberSongPath(rReport);
			rExercise = exercises[0];
			return QString();
		}
	}
	return reports.size()==1 ? error : tr("Several songs of YARG have the name \"%1\", and none of them has exactly these notes. Choose the right one in the tab Songs, then click on Full Score.").arg(pNode->pParent->name);
}

void MainWindow::showScore(bool state)
{
	if (state)
	{
		_pTimeBar->setScore();
	}
	else if (isFullScreenScore())
	{
		showFullScreenScore(false);
	}
	if (!state)
	{
		_pTimeBar->setLanes(_pSettings->isGraphLanes());
	}
	_pSongs->getWidget()->hide();
	_pGrapSubWindow->setVisible(!state);
	_pExercises->getView()->setVisible(state);
}

void MainWindow::showSongs()
{
	showFullScreenScore(false);
	_pTimeBar->setSongs();
	_pGrapSubWindow->hide();
	_pExercises->getView()->hide();
	_pSongs->getWidget()->show();
	dockWidgetSong->show();
	dockWidgetSong->raise();
}

bool MainWindow::isSongsVisible() const {return !_pSongs->getWidget()->isHidden();}

GuideTarget::Context MainWindow::getGuideContext() const
{
	MainWindow* pThis = const_cast<MainWindow*>(this);
	GuideTarget::Context context;
	context.pWindow = isFullScreenScore() ? static_cast<QWidget*>(_pScoreWindow) : pThis;
	context.pCovered = isFullScreenScore() ? pThis : nullptr;
	context.panels = {{"slots", dockWidgetSlots}, {"pad_settings", dockWidgetPadSettings}, {"metronome", dockWidgetMetronome}, {"mixer", dockWidgetMixer}, {"timing", dockWidgetTiming}, {"song", dockWidgetSong},
		{"exercises", dockWidgetExercises}, {"analysis", dockWidgetAnalysis}, {"progress", dockWidgetWeek}, {"undo", dockWidgetUndo}, {"logs", dockWidgetLogs}};
	context.pCenter = isSongsVisible() ? static_cast<QWidget*>(_pSongs->getWidget()) : _pGrapSubWindow->isHidden() ? static_cast<QWidget*>(_pExercises->getView()) : _pGrapSubWindow;
	context.pGraph = _pGrapSubWindow;
	context.pScore = _pExercises->getView();
	const Score& score = _pExercises->getPlayer().getScore();
	context.firstBar = score.isEmpty() ? 1 : ExerciseReport::getBarNumber(score, 0);
	context.showCenter = [pThis](bool bScore) {pThis->showScore(bScore);};
	return context;
}

void MainWindow::fillGuideMenu(QMenu* pMenu, bool bRecent)
{
	pMenu->clear();
	qDeleteAll(pMenu->findChildren<QMenu*>(QString(), Qt::FindDirectChildrenOnly)); // The categories: clear() keeps them
	const auto addOne = [this](QMenu* pParent, const Guide::Document& document)
	{
		QString title = document.title;
		QAction* pAction = pParent->addAction(document.getIcon(), title.replace("&", "&&"));
		pAction->setToolTip(document.description);
		connect(pAction, &QAction::triggered, this, [this, document]() {_pGuide->start(document);});
	};
	const auto add = [pMenu, &addOne](const Guide::Documents& documents)
	{
		for (const Guide::Document& document : documents)
		{
			addOne(pMenu, document);
		}
	};
	if (bRecent)
	{
		add(Guide::getRecent());
	}
	else
	{
		QAction* pSearch = pMenu->addAction(Icons::get(Icons::GUIDE), tr("Search a Guide..."));
		pSearch->setObjectName("actionSearchGuide");
		connect(pSearch, &QAction::triggered, this, [this]() {chooseGuide();});
		pMenu->addSeparator();
		QMenu* pCategory = nullptr;
		for (const Guide::Document& document : Guide::getProvided())
		{
			if (!pCategory || pCategory->title()!=document.category)
			{
				pCategory = pMenu->addMenu(document.category);
				pCategory->setToolTipsVisible(true);
				pCategory->setIcon(document.getIcon());
			}
			addOne(pCategory, document);
		}
		const Guide::Documents saved = Guide::getSaved();
		if (!saved.empty())
		{
			pMenu->addSection(tr("My guides"));
			add(saved);
		}
	}
	if (pMenu->isEmpty())
	{
		pMenu->addAction(tr("No guide was shown yet"))->setEnabled(false);
	}
}

void MainWindow::chooseGuide(const QString& search)
{
	GuideListDlg dlg(Guide::getProvided(), Guide::getSaved(), this);
	dlg.setSearch(search);
	if (dlg.exec()==QDialog::Accepted)
	{
		_pGuide->start(dlg.getDocument());
	}
}

bool MainWindow::isFullScreenScore() const
{
	return !_pScoreWindow->isHidden();
}

/// @param bEmpty Also without a score: the one of a rehearsal is perhaps being drawn
void MainWindow::showFullScreenScore(bool state, bool bEmpty)
{
	if (state==isFullScreenScore() || (state && !bEmpty && _pExercises->getPlayer().getState()==ExercisePlayer::EMPTY))
	{
		return;
	}
	ScoreView* pView = _pExercises->getView();
	if (state)
	{
		showScore(true);
		_pScoreWindow->open(pView);
	}
	else
	{
		layoutGraph->insertWidget(layoutGraph->indexOf(_pTimeBar), pView, 1);
		pView->setFullScreen(false);
		pView->show();
		_pScoreWindow->hide();
		activateWindow();
	}
}

/**
 * The user plays on the clicks of the metronome: its sound delay is found.
 */
void MainWindow::learnSoundDelay()
{
	const QString title = tr("Learn the sound delay of the metronome");
	if (!_midiEngine.isRunning())
	{
		QMessageBox::information(this, title, tr("eProDrums does not receive your drum kit: click on Start first."));
		return;
	}
	if (_pExercises->getPlayer().isPlaying())
	{
		QMessageBox::information(this, title, tr("The metronome is used by the exercise: stop it first."));
		return;
	}

	bool bAccepted = false;
	int delay = 0;
	_pExercises->suspendDrumCommands(true); // The hits of the user are for the assistant
	{
		SoundDelayLearnDlg dialog(_pMetronome, _pSettings->getMetronomeDelay(), this);
		connect(&dialog, &QObject::destroyed, this, [this]() {updateMetronomeButtons();}); // The tempo has been restored
		connect(&_midiEngine, &MidiEngine::signalMidiOut, &dialog, &SoundDelayLearnDlg::onHit);
		connect(&_midiEngine, &MidiEngine::signalBeat, &dialog, &SoundDelayLearnDlg::onBeat);
		bAccepted = dialog.exec()==QDialog::Accepted && dialog.getResult().bFound;
		delay = dialog.getResult().delay;
	}
	_pExercises->suspendDrumCommands(false);
	if (bAccepted)
	{
		_pMetronomeWidget->setOptions(delay, _pSettings->isMetronomeStopped());
		_pSettings->setMetronomeDelay(delay);
	}
}

void MainWindow::learnHiHat()
{
	const Slot::Ptr pSlot = getSelectedSlot(); // The slot can be changed from the drum kit in the meantime
	if (!pSlot || !pSlot->model)
	{
		return;
	}
	if (!_midiEngine.isRunning())
	{
		QMessageBox::information(this, tr("Learn the hi-hat"), tr("eProDrums does not receive your drum kit: click on Start first."));
		return;
	}
	if (!_pSettings->getDrumKitMidiMap()->hasHiHatControl())
	{
		QMessageBox::information(this, tr("Learn the hi-hat"), tr("Your drum kit has no controller for the hi-hat pedal: there is nothing to find.\n"
				"If you have a pedal, check \"Hi-Hat control CC#\" in the settings, page Triggers."));
		return;
	}

	const HiHatPedalElement& pedal = *boost::dynamic_pointer_cast<HiHatPedalElement>(pSlot->getPads()[Pad::HIHAT_PEDAL]);
	const QAbstractItemModel* pSlots = listViewSlots->model();
	HiHatLearnDlg dialog(pSlot, _pMetronome, pedal.getCurrentControlPos(), pSlots->rowCount()>1, this);
	connect(&dialog, &QObject::destroyed, this, [this]() {updateMetronomeButtons();}); // The tempo has been restored
	connect(&_midiEngine, &MidiEngine::signalMidiOut, &dialog, &HiHatLearnDlg::onMessage);
	connect(&_midiEngine, &MidiEngine::signalHitIgnored, &dialog, &HiHatLearnDlg::onMessage);
	connect(&_midiEngine, &MidiEngine::signalBeat, &dialog, &HiHatLearnDlg::onBeat);
	if (dialog.exec()!=QDialog::Accepted || !dialog.getResult().bFound)
	{
		return;
	}

	// The detections are not the same ones in each slot
	QApplication::setOverrideCursor(Qt::WaitCursor);
	std::vector<std::pair<Slot::Ptr, HiHatLearner::Result>> changes(1, std::make_pair(pSlot, dialog.getResult()));
	for (int i=0; i<pSlots->rowCount() && dialog.isForAllSlots(); ++i)
	{
		const Slot::Ptr pOther = pSlots->index(i, 0).data(SlotItemModel::SLOT_ROLE).value<Slot::Ptr>();
		if (pOther && pOther!=pSlot)
		{
			changes.push_back(std::make_pair(pOther, dialog.getLearner().compute(*pOther)));
			createSlotModel(pOther); // It does not exist if the slot was never selected
		}
	}
	changes.erase(std::remove_if(changes.begin(), changes.end(), [](const std::pair<Slot::Ptr, HiHatLearner::Result>& change)
	{
		return !change.second.bFound || change.second.bUnchanged || !change.first->model;
	}), changes.end());

	if (!changes.empty())
	{
		_pUndoStack->beginMacro(tr("Hi-hat learned"));
		for (const std::pair<Slot::Ptr, HiHatLearner::Result>& change : changes)
		{
			const HiHatLearner::Result& result = change.second;
			const HiHatPedalElement& changedPedal = *boost::dynamic_pointer_cast<HiHatPedalElement>(change.first->getPads()[Pad::HIHAT_PEDAL]);
			ParamItemModel& rModel = *change.first->model;
			setParameter(rModel, changedPedal.securityPosition, result.settings.securityPosition);
			if (result.bPositionUsed)
			{
				setParameter(rModel, changedPedal.controlPosThreshold, result.settings.controlPosition);
			}
			if (result.bSpeedUsed)
			{
				setParameter(rModel, changedPedal.isBlueDetectionBySpeed, true);
				setParameter(rModel, changedPedal.openSpeed, result.settings.openSpeed);
				setParameter(rModel, changedPedal.closeSpeed, result.settings.closeSpeed);
			}
		}
		_pUndoStack->endMacro();
	}
	QApplication::restoreOverrideCursor();
}

/**
 * @param pHit Hit to show, optional
 */
void MainWindow::openSettings(const MidiMessage* pHit, int page)
{
	SettingsDlg settings(_pSettings.get(), _pHitHistory);
	settings.setPlayersPage(new PlayersPage(*_pSongs, &settings));
	connect(&_midiEngine, SIGNAL(signalMidiIn(const MidiMessage&)), &settings, SLOT(forwardMidiIn(const MidiMessage&)));
	connect(&_midiEngine, &MidiEngine::signalBeat, &settings, &SettingsDlg::onBeat);
	settings.setMetronome(_pMetronome);
	settings.setHitsReceived(_midiEngine.isRunning());
	const auto showAssistant = [this, &settings](const QString& error)
	{
		settings.setAssistant(_pExercises->isAssistant() ? _pExercises->getServer().getAddress() : QString(), _pExercises->isDirect(), error);
	};
	showAssistant(QString());
	connect(&settings, &SettingsDlg::signalAssistant, this, [this, showAssistant](bool bEnabled, bool bDirect) {showAssistant(_pExercises->setAssistant(bEnabled, bDirect));});
	connect(&settings, &SettingsDlg::signalBeatOffsetRequested, this, [this, &settings]()
	{
		int offset = 0;
		if (_pTimingWidget->findSongOffset(offset))
		{
			settings.setBeatOffset(offset);
		}
		else
		{
			settings.showBeatOffsetMessage(tr("Play a song of YARG first, at least %1 hits, or open its session").arg(int(TimingWidget::MIN_DELAY_HITS)));
		}
	});
	if (page>=0)
	{
		settings.showPage(SettingsDlg::SettingIndex(page));
	}
	if (pHit)
	{
		// When the dialog is visible, otherwise the lists can't scroll
		const HitHistory::Hit hit = _pHitHistory->createHit(*pHit);
		QTimer::singleShot(0, &settings, [&settings, hit]() {settings.showHit(hit);});
	}
	settings.exec();
	updateMetronomeButtons(); // The tempo can have been changed, then restored
	updateYargDirectory();
}

void MainWindow::updateYargDirectory()
{
	if (_pYargListener->setDirectory(_pSettings->getYargDir()))
	{
		_pSongs->onDirectoryChanged();
	}
}

/**
 * @return -1 if there is no slot
 */
int MainWindow::getSelectedSlotRow() const
{
	// Not the current index: it is updated after the selection
	const QModelIndexList& selected = listViewSlots->selectionModel()->selectedIndexes();
	return selected.isEmpty() ? -1 : selected.front().row();
}

Slot::Ptr MainWindow::getSelectedSlot() const
{
	return _pSlotItemModel->index(getSelectedSlotRow(), 0).data(SlotItemModel::SLOT_ROLE).value<Slot::Ptr>();
}

/// The drum kit starts or stops
void MainWindow::onEngineClock()
{
	const ExercisePlayer& player = _pExercises->getPlayer();
	if (!player.isPlaying() || !player.isFollowed())
	{
		updateMetronomeClock();
		return;
	}

	// A score which is only followed goes on without the drum kit: its clicks must not begin again. The clock is read after its end
	disconnect(_followedClock);
	_followedClock = connect(&player, &ExercisePlayer::signalStateChanged, this, [this]()
	{
		if (!_pExercises->getPlayer().isPlaying())
		{
			disconnect(_followedClock);
			updateMetronomeClock();
			if (_bMetronomeToStop && !_midiEngine.isRunning() && _pMetronome->isRunning())
			{
				_pMetronome->setRunning(false);
			}
			_bMetronomeToStop = false;
		}
	}, Qt::QueuedConnection);
}

/**
 * Listen to the midi clock selected in the metronome. The drum kit is already opened by the engine.
 */
void MainWindow::updateMetronomeClock()
{
	const QString& deviceName = _pSettings->getMetronomeClock();
	const bool bClock = !deviceName.isEmpty();
	const bool bDrumKit = bClock && _midiEngine.isRunning() && deviceName==QString::fromStdString(_pMidiDevicesWidget->getMidiInString());
	_midiEngine.setClockEnabled(bDrumKit);

	QString error;
	if (!bClock || bDrumKit)
	{
		_pClockInput->close();
		_pMetronome->resetClock();
	}
	else if (!_pClockInput->isOpened() || _pClockInput->getDeviceName()!=deviceName)
	{
		error = _pClockInput->open(deviceName);
		_pMetronome->resetClock(); // Some messages are lost: wait for the next start
	}
	_pMetronome->setClockMode(bClock);
	updateMetronomeButtons();
	_pMetronomeWidget->setClockError(error);
}

/**
 * Tempo of the metronome or of its midi clock.
 */
void MainWindow::updateMetronomeButtons()
{
	const Rhythm rhythm = _pMetronomeWidget->isExercise() ? _pMetronomeWidget->readRhythm() : _pMetronome->getUserRhythm();
	const bool bRunning = _pMetronome->isRunning();
	const QString tempo = _pMetronome->isClockMode() ? tr("Midi clock") : tr("%1 bpm").arg(rhythm.bpm);
	_pButtonMetronome->setText(QString("%1  %2/%3").arg(tempo).arg(rhythm.beatCount).arg(rhythm.beatUnit));
	_pButtonMetronomePlay->setIcon(Icons::get(bRunning ? Icons::STOP : Icons::PLAY));
	_pButtonMetronomePlay->setToolTip(bRunning ? tr("Stop the metronome (Ctrl+M)") : tr("Play the metronome (Ctrl+M)"));
}

/**
 * @param available Part of the screen without the taskbar
 * @return centered position with the frame, and size without the frame
 */
QRect MainWindow::getFirstGeometry(const QSize& size, const QRect& available)
{
	const QSize FRAME(16, 40); // Title and borders, not known before the window is displayed
	const QSize result = size.boundedTo(available.size()-FRAME);
	const QSize margins = (available.size()-FRAME-result)/2;
	return QRect(available.topLeft()+QPoint(margins.width(), margins.height()), result);
}

/**
 * The graph uses the full height, the slots and the settings are on the right.
 */
void MainWindow::resetLayout()
{
	setCorner(Qt::BottomRightCorner, Qt::RightDockWidgetArea);
	setTabPosition(Qt::RightDockWidgetArea, QTabWidget::North);
	for (QDockWidget* pDock : {dockWidgetSlots, dockWidgetMetronome, dockWidgetMixer, dockWidgetTiming, dockWidgetSong, dockWidgetExercises, dockWidgetAnalysis, dockWidgetWeek, dockWidgetUndo, dockWidgetPadSettings, dockWidgetLogs})
	{
		pDock->setFloating(false);
	}
	addDockWidget(Qt::RightDockWidgetArea, dockWidgetSlots);
	addDockWidget(Qt::RightDockWidgetArea, dockWidgetPadSettings);
	splitDockWidget(dockWidgetSlots, dockWidgetPadSettings, Qt::Vertical);
	tabifyDockWidget(dockWidgetSlots, dockWidgetMetronome);
	tabifyDockWidget(dockWidgetMetronome, dockWidgetMixer);
	tabifyDockWidget(dockWidgetMixer, dockWidgetTiming);
	tabifyDockWidget(dockWidgetTiming, dockWidgetSong);
	tabifyDockWidget(dockWidgetSong, dockWidgetExercises);
	tabifyDockWidget(dockWidgetExercises, dockWidgetAnalysis);
	tabifyDockWidget(dockWidgetAnalysis, dockWidgetWeek);
	tabifyDockWidget(dockWidgetWeek, dockWidgetUndo);
	addDockWidget(Qt::BottomDockWidgetArea, dockWidgetLogs);
	addToolBar(Qt::TopToolBarArea, toolBar);

	toolBar->show();
	dockWidgetSlots->show();
	dockWidgetMetronome->show();
	dockWidgetMixer->show();
	dockWidgetTiming->show();
	dockWidgetSong->show();
	dockWidgetExercises->show();
	dockWidgetAnalysis->show();
	dockWidgetWeek->show();
	dockWidgetPadSettings->show();
	dockWidgetUndo->hide();
	dockWidgetLogs->hide();
	dockWidgetSlots->raise();
	resizeDocks({dockWidgetSlots, dockWidgetPadSettings}, {300, 400}, Qt::Vertical);
	resizeDocks({dockWidgetPadSettings}, {400}, Qt::Horizontal);
}

/**
 * Layout of the last time. A dock which did not exist yet is added next to the others.
 */
void MainWindow::restoreLayout()
{
	QSettings* pSettings = _pSettings->getQSettings();
	const QByteArray& state = pSettings->value("windowState").toByteArray();
	const QStringList& savedDocks = pSettings->value("windowDocks").toStringList();
	QList<QDockWidget*> newDocks;
	for (QDockWidget* pDock : {dockWidgetMixer, dockWidgetTiming, dockWidgetSong, dockWidgetExercises, dockWidgetAnalysis, dockWidgetWeek})
	{
		if (!savedDocks.contains(pDock->objectName()))
		{
			newDocks << pDock;
		}
	}
	if (newDocks.isEmpty())
	{
		restoreState(state, LAYOUT_VERSION); // Does nothing with the layout of an older version
		return;
	}

	// Removed before: Qt keeps a deleted item for a dock which is not in the state
	for (QDockWidget* pDock : newDocks)
	{
		removeDockWidget(pDock);
	}
	if (!restoreState(state, LAYOUT_VERSION))
	{
		resetLayout();
		return;
	}

	QDockWidget* pNeighbor = nullptr;
	for (QDockWidget* pDock : {dockWidgetMetronome, dockWidgetSlots, dockWidgetPadSettings})
	{
		if (!pNeighbor && !pDock->isHidden() && !pDock->isFloating())
		{
			pNeighbor = pDock;
		}
	}
	if (!pNeighbor)
	{
		for (QDockWidget* pDock : newDocks)
		{
			addDockWidget(Qt::RightDockWidgetArea, pDock);
			pDock->show();
		}
		return;
	}

	// The same tab stays selected. The tabs of the default layout are not deleted yet: the last ones are the right ones
	QDockWidget* pSelected = pNeighbor;
	QList<QDockWidget*> tabs = tabifiedDockWidgets(pNeighbor);
	tabs << pNeighbor;
	for (const QTabBar* pTabBar : findChildren<QTabBar*>(QString(), Qt::FindDirectChildrenOnly))
	{
		for (QDockWidget* pTab : tabs)
		{
			if (pTab->windowTitle()==pTabBar->tabText(pTabBar->currentIndex()))
			{
				pSelected = pTab;
			}
		}
	}
	for (QDockWidget* pDock : newDocks)
	{
		tabifyDockWidget(pNeighbor, pDock);
		pDock->show();
	}
	pSelected->raise();

	// As a click on its tab: raise() does nothing if this dock is already the last child of the window
	for (QTabBar* pTabBar : findChildren<QTabBar*>(QString(), Qt::FindDirectChildrenOnly))
	{
		for (int i=0; i<pTabBar->count(); ++i)
		{
			if (pTabBar->tabText(i)==pSelected->windowTitle())
			{
				pTabBar->setCurrentIndex(i);
			}
		}
	}
}

/// @return First guide, session or export, or all the exercises of the dragged files, empty if there is none
static QStringList getDroppedFiles(const QMimeData* pData)
{
	QStringList paths;
	for (const QUrl& url : pData->urls())
	{
		const QString path = url.toLocalFile();
		if (url.isLocalFile() && (path.endsWith(".csv", Qt::CaseInsensitive) || path.endsWith(".zip", Qt::CaseInsensitive) || Guide::isGuideFile(path)))
		{
			return {path};
		}
		if (url.isLocalFile() && Exercises::isExerciseFile(path))
		{
			paths << path;
		}
	}
	return paths;
}

void MainWindow::dragEnterEvent(QDragEnterEvent* pEvent)
{
	if (!getDroppedFiles(pEvent->mimeData()).isEmpty())
	{
		pEvent->setDropAction(Qt::CopyAction); // The file is not moved
		pEvent->accept();
	}
}

void MainWindow::dropEvent(QDropEvent* pEvent)
{
	const QStringList filePaths = getDroppedFiles(pEvent->mimeData());
	if (!filePaths.isEmpty())
	{
		pEvent->setDropAction(Qt::CopyAction);
		pEvent->accept();
		QTimer::singleShot(0, this, [this, filePaths]() // The file explorer waits for the end of this function
		{
			if (Guide::isGuideFile(filePaths.front()))
			{
				// A guide is shown at once
				Guide::Document document;
				QString error = Guide::read(filePaths.front(), document);
				error = error.isEmpty() ? _pGuide->start(document) : error;
				if (!error.isEmpty())
				{
					QMessageBox::warning(this, tr("Guide"), error);
				}
			}
			else if (Exercises::isExerciseFile(filePaths.front()))
			{
				_pExercises->open(filePaths);
			}
			else if (filePaths.front().endsWith(".zip", Qt::CaseInsensitive))
			{
				const QString& error = openExport(filePaths.front());
				if (!error.isEmpty())
				{
					QMessageBox::critical(this, tr("Open Export"), error);
				}
			}
			else
			{
				openSession(filePaths.front());
			}
		});
	}
}

void MainWindow::closeEvent(QCloseEvent* pEvent)
{
	_pRehearsal->stop(); // The settings of the exercises come back
	_pRehearsal->getLyricsWindow()->hide();
	showFullScreenScore(false); // The application is closed with its last window
	QSettings* pSettings = _pSettings->getQSettings();
    pSettings->setValue("geometry", saveGeometry());
    pSettings->setValue("windowState", saveState(LAYOUT_VERSION));
	QStringList docks;
	for (const QDockWidget* pDock : findChildren<QDockWidget*>())
	{
		docks << pDock->objectName();
	}
	pSettings->setValue("windowDocks", docks);
	saveRecording();
    QMainWindow::closeEvent(pEvent);
}

/**
 * Parameters of the slot displayed in Pad Settings.
 */
void MainWindow::createSlotModel(const Slot::Ptr& pSlot)
{
	// If the ParamItemModel does not exist we create it
	if (!pSlot->model && !pSlot->getPads().empty())
	{
		pSlot->model.reset(new ParamItemModel());
		pSlot->model->setUndoStack(_pUndoStack);

		std::vector<QColor> groupColors;
		groupColors.push_back(QColor(150, 150, 250));
		groupColors.push_back(QColor(150, 250, 150));
		groupColors.push_back(QColor(250, 150, 150));
		groupColors.push_back(QColor(250, 250, 150));
		groupColors.push_back(QColor(150, 250, 250));
		groupColors.push_back(QColor(250, 150, 250));
		groupColors.push_back(QColor(180, 180, 220));

		const Pad::List& pads = pSlot->getPads();

		const HiHatPedalElement::Ptr& pElHihatPedal = boost::dynamic_pointer_cast<HiHatPedalElement>(pads[Pad::HIHAT_PEDAL]);

		// Build the new root
		TreeNode* pRoot = pSlot->model->getRoot();

		Parameter::DictEnumColors padColors;
		for (const Pad::Ptr& pPad : pads)
		{
			padColors[pPad->type->get()] = pPad->color;
		}

		TreeNode* pGroupHiHat = pRoot->addChild(new GroupData(tr("Conversion")));
		{
			Parameter::DictEnums targets = Pad::DICT_NAMES;
			targets.erase(Pad::HIHAT_PEDAL);

			Parameter* pOpen = new Parameter(	tr("Open becomes"),
												tr("The hi-hat hits in open color are converted to this pad.\nRide for Rock Band, Open Hi-hat for YARG Elite Drums"),
												pElHihatPedal->typeOpen, 0, Pad::TYPE_COUNT, targets);
			pOpen->setEnumColors(padColors);
			pGroupHiHat->addChild(new ParameterData(pOpen));

			Parameter* pHalfOpen = new Parameter(	tr("Half-open becomes"),
													tr("The hi-hat hits in half-open mode are converted to this pad, [Half-open mode] must be checked.\nKeep Hi-hat for Rock Band"),
													pElHihatPedal->typeHalfOpen, 0, Pad::TYPE_COUNT, targets);
			pHalfOpen->setEnumColors(padColors);
			pGroupHiHat->addChild(new ParameterData(pHalfOpen));
		}

		TreeNode* pGroup1 = pRoot->addChild(new GroupData(tr("Secured positions"),
											HiHatDiagram::createToolTip(HiHatDiagram::ZONES, tr("The pedal has 3 zones.\nUnder the secured close position: always closed, it wins over all the detections below.\nAbove the control position (detection by position): open.\nBetween them: the speed and the acceleration decide. Without a clear movement the state does not change"))));
		{
			pGroup1->addChild(new ParameterData(new Parameter(	tr("Secured close position"),
																tr("Under this position the hi-hat is always in close color.\nSet it a little under the control position: a slow closing movement ends here"),
																pElHihatPedal->securityPosition, 0, 127)));
			pGroup1->addChild(new ParameterData(new Parameter(	tr("Bow always closed"),
																tr("If checked, bow hits are always in close color"),
																pElHihatPedal->isBowAlwaysYellow)));
		}

		TreeNode* pGroup2 = pRoot->addChild(new GroupData(tr("Open by position"),
											HiHatDiagram::createToolTip(HiHatDiagram::POSITION, tr("Open above the control position, it wins over the speed and the acceleration.\nUnder it the speed and the acceleration decide if they are checked, otherwise the hi-hat is closed")), pElHihatPedal->isBlueDetectionByPosition));
		{
			pGroup2->addChild(new ParameterData(new Parameter(	tr("Control position"),
																tr("Above this position the hi-hat is converted to open color"),
																pElHihatPedal->controlPosThreshold, 0, 127)));
			pGroup2->addChild(new ParameterData(new Parameter(	tr("Delay time (ms)"),
																tr("Time above the control position before switching to open color, to ignore a very short opening.\nThere is no delay to close, and none with the speed and the acceleration. Keep 0 for YARG Elite Drums"),
																pElHihatPedal->controlPosDelayTime, 0, 5000)));
		}

		TreeNode* pGroup3 = pRoot->addChild(new GroupData(tr("Open by speed"),
											HiHatDiagram::createToolTip(HiHatDiagram::SPEED, tr("Opens and closes the hi-hat from the speed of the pedal, between the secured close position and the control position.\nIt wins over the acceleration")), pElHihatPedal->isBlueDetectionBySpeed));
		{
			pGroup3->addChild(new ParameterData(new Parameter(	tr("Open speed"),
																tr("Above this speed the hi-hat is converted to open color"),
																pElHihatPedal->openSpeed, 0, 5000, false, true)));
			pGroup3->addChild(new ParameterData(new Parameter(	tr("Close speed"),
																tr("Under this speed the hi-hat is converted to close color"),
																pElHihatPedal->closeSpeed, -5000, 0)));
		}

		TreeNode* pGroup4 = pRoot->addChild(new GroupData(tr("Open by acceleration"),
											HiHatDiagram::createToolTip(HiHatDiagram::ACCELERATION, tr("Opens and closes the hi-hat from the acceleration of the pedal, between the secured close position and the control position.\nThe speed wins if they disagree")), pElHihatPedal->isBlueDetectionByAcceleration));
		{
			pGroup4->addChild(new ParameterData(new Parameter(	tr("Open acceleration"),
																tr("Above this acceleration the hi-hat is converted to open color"),
																pElHihatPedal->openAcceleration, 0, 50000, false, true)));
			pGroup4->addChild(new ParameterData(new Parameter(	tr("Open position delta"),
																tr("Minimum open delta position"),
																pElHihatPedal->openPositionDelta, 0, 127)));
			pGroup4->addChild(new ParameterData(new Parameter(	tr("Close acceleration"),
																tr("Under this acceleration the hi-hat is converted to close color"),
																pElHihatPedal->closeAcceleration, -50000, 0, true, false)));
			pGroup4->addChild(new ParameterData(new Parameter(	tr("Close position delta"),
																tr("Minimum close delta position"),
																pElHihatPedal->closePositionDelta, -127, 0)));
		}

		TreeNode* pGroup5 = pRoot->addChild(new GroupData(tr("Half-open mode"),
											HiHatDiagram::createToolTip(HiHatDiagram::HALF_OPEN, tr("To play closed (yellow) notes in Rock Band while the hi-hat is half-open or open.\nOnce active, the detections by position, speed and acceleration are ignored until the hi-hat is closed.\nNot needed for YARG Elite Drums")), pElHihatPedal->isHalfOpenModeEnabled));
		{
			pGroup5->addChild(new ParameterData(new Parameter(	tr("Maximum position"),
																tr("Half open detection algorithm starts between [Secured close position] and this position"),
																pElHihatPedal->halfOpenMaximumPosition, 0, 127)));
			pGroup5->addChild(new ParameterData(new Parameter(	tr("Detection time (ms)"),
																tr("Afters the specified time (ms), if the hi-hat is still in close color, it goes in half open mode. It will leave this mode if the control position go back under [Secured close position]"),
																pElHihatPedal->halfOpenActivationTime, 0, 5000)));
			pGroup5->addChild(new ParameterData(new Parameter(	tr("Open above the maximum"),
																tr("If checked, the hi-hat is open above [Maximum position] and goes back in half-open mode under it.\nIf not checked, the hi-hat stays in half-open mode until it is closed"),
																pElHihatPedal->isOpenAboveHalfOpen)));
		}

		TreeNode* pGroup6 = pRoot->addChild(new GroupData(tr("Open on edge accent"),
											HiHatDiagram::createToolTip(HiHatDiagram::ACCENT, tr("Tested last, when the hi-hat is hit on the edge, only if it is neither open nor half-open.\nThe pedal state does not change, only this hit is in open color")), pElHihatPedal->isBlueDetectionByAccent));
		{
			LinearFunction::Description::Ptr pFuncDesc(new LinearFunction::Description());
			pFuncDesc->szLabelX = tr("Hi-hat position (unit)");
			pFuncDesc->szLabelY = tr("Velocity (unit)");
			pGroup6->addChild(new ParameterData(new Parameter(	tr("Parameters"),
																tr("List of linear functions used to determine when to convert an accented hi-hat note to open color"),
																pElHihatPedal->funcBlueAccent,
																pFuncDesc)));
			pGroup6->addChild(new ParameterData(new Parameter(	tr("Override secured position"),
																tr("If checked, edge accented hits are converted to open color even under the secured close position"),
																pElHihatPedal->isBlueAccentOverride)));
		}

		// Chameleon crashes
		Pad::List::const_iterator it = pads.begin();
		while (it!=pads.end())
		{
			const Pad::Ptr& pPad = *(it++);
			if (!Pad::isCrash(pPad->type->get()))
			{
				continue;
			}

			TreeNode* pGroup = pRoot->addChild(new GroupData(	pPad->getName(),
																tr("This crash is converted to another pad if one of the checked pads is hit at the same time"),
																pPad->isChameleon));

			Parameter::DictEnums targets = Pad::DICT_NAMES;
			targets.erase(Pad::HIHAT_PEDAL);
			targets.erase(pPad->type->get());
			Parameter* pTarget = new Parameter(	tr("Becomes"),
												tr("The crash is converted to this pad"),
												pPad->typeChameleon, 0, Pad::TYPE_COUNT, targets);
			pTarget->setEnumColors(padColors);
			pGroup->addChild(new ParameterData(pTarget));
			pGroup->addChild(new ParameterData(new Parameter(	tr("Time window (ms)"),
																tr("Timing window used to detect simultaneous hits"),
																pPad->chameleonTimeWindow, 0, 100)));

			for (const Pad::Ptr& pTrigger : pads)
			{
				Pad::ChameleonTriggers::const_iterator itTrigger = pPad->chameleonTriggers.find(pTrigger->type->get());
				if (itTrigger!=pPad->chameleonTriggers.end())
				{
					pGroup->addChild(new ParameterData(new Parameter(	tr("With %1").arg(pTrigger->getName()),
																		tr("The crash is converted if this pad is hit at the same time"),
																		itTrigger->second)));
				}
			}
		}

		TreeNode* pGroup8 = pRoot->addChild(new GroupData(tr("Cancel from the pedal speed"), tr("A hi-hat mask window is created if conditions below are met"), pElHihatPedal->isFootCancel));
		// TODO: pElHihatPedal->connectFootCancelActivated(boost::bind(&GraphSubWindow::onFootCancelActivated, _pGrapSubWindow, _1));
		{
			pGroup8->addChild(new ParameterData(new Parameter(	tr("Control speed"),
																tr("Under this speed the mask window can start if other conditions are met"),
																pElHihatPedal->footCancelClosingSpeed, HiHatPedalElement::MIN_FOOT_SPEED, 0)));
			pGroup8->addChild(new ParameterData(new Parameter(	tr("Maximum position"),
																tr("Under this position the mask window can start if other conditions are met"),
																pElHihatPedal->footCancelPos, 0, 127)));
			pGroup8->addChild(new ParameterData(new Parameter(	tr("Control position delta"),
																tr("The delta must be greater than the entered value to activate the mask window.\nThe delta position is between the beginning of the close movement (the green point on the curve) and the current position."),
																pElHihatPedal->footCancelPosDiff, 0, 127)));
			pGroup8->addChild(new ParameterData(new Parameter(	tr("Mask time (ms)"),
																tr("Time length of the mask window (ms)"),
																pElHihatPedal->footCancelMaskTime, 0, 200)));
			// TODO: pElHihatPedal->connectFootCancelMaskTime(boost::bind(&GraphSubWindow::onFootCancelMaskTime, _pGrapSubWindow, _1));

			pGroup8->addChild(new ParameterData(new Parameter(	tr("Velocity to ignore"),
																tr("Height of the mask window. All hi-hat hits under this velocity are ignored"),
																pElHihatPedal->footCancelVelocity, 0, 127)));
			// TODO: pElHihatPedal->connectFootCancelVelocity(boost::bind(&GraphSubWindow::onFootCancelVelocity, _pGrapSubWindow, _1));
		}

		TreeNode* pGroup9 = pRoot->addChild(new GroupData(tr("Cancel after a pedal hit"), tr("A hi-hat mask window is created when a hi-hat pedal hit is detected"), pElHihatPedal->isFootCancelAfterPedalHit));
		// TODO: pElHihatPedal->connectFootCancelAfterPedalHitActivated(boost::bind(&GraphSubWindow::onFootCancelAfterPedalHitActivated, _pGrapSubWindow, _1));
		{
			pGroup9->addChild(new ParameterData(new Parameter(	tr("Mask time (ms)"),
																tr("Time length of the mask window (ms)"),
																pElHihatPedal->footCancelAfterPedalHitMaskTime, 0, 200)));
			// TODO: pElHihatPedal->connectFootCancelAfterPedalHitMaskTime(boost::bind(&GraphSubWindow::onFootCancelAfterPedalHitMaskTime, _pGrapSubWindow, _1));

			pGroup9->addChild(new ParameterData(new Parameter(	tr("Velocity to ignore"),
																tr("Height of the mask window. All hi-hat hits under this velocity are ignored"),
																pElHihatPedal->footCancelAfterPedalHitVelocity, 0, 127)));
			// TODO: pElHihatPedal->connectFootCancelAfterPedalHitVelocity(boost::bind(&GraphSubWindow::onFootCancelAfterPedalHitVelocity, _pGrapSubWindow, _1));
		}

		TreeNode* pGroup10 = pRoot->addChild(new GroupData(tr("Cancel while open"), tr(""), pElHihatPedal->isCancelHitWhileOpen));
		{
			pGroup10->addChild(new ParameterData(new Parameter(	tr("Control position"),
																tr("If the current control pos is >= [Position] and hi-hat hit is < [Velocity] the hi-hat hit is ignored"),
																pElHihatPedal->cancelOpenHitThreshold, 0, 127)));
			pGroup10->addChild(new ParameterData(new Parameter(	tr("Velocity"),
																tr("If the current control pos is >= [Position] and hi-hat hit is < [Velocity] the hi-hat hit is ignored"),
																pElHihatPedal->cancelOpenHitVelocity, 0, 127)));
		}

		// Flams
		it = pads.begin();
		while (it!=pads.end())
		{
			const Pad::Ptr& pPad = *(it++);
			if (pPad->type->get()==Pad::HIHAT_PEDAL)
			{
				continue;
			}
			TreeNode* pGroup = pRoot->addChild(new GroupData(pPad->getName(), tr(""), pPad->isFlamActivated));
			// TODO: pPad->getColor()

			Parameter* pFlam = new Parameter(	tr("Second hit becomes"),
												tr("Specify the Pad type of the second hit of the flam"),
												pPad->typeFlam, 0, Pad::TYPE_COUNT, Pad::DICT_NAMES);
			pFlam->setEnumColors(padColors);
			pGroup->addChild(new ParameterData(pFlam));

			LinearFunction::Description::Ptr pFuncDesc(new LinearFunction::Description());
			pFuncDesc->szLabelX = tr("Time between 2 hits (ms)");
			pFuncDesc->szLabelY = tr("Velocity factor");
			pFuncDesc->xMin = 0;
			pFuncDesc->xMax = 150;
			pFuncDesc->yMin = 0;
			pFuncDesc->yMax = 2;
			pFuncDesc->x1Default = 0;
			pFuncDesc->x2Default = 30;
			pFuncDesc->y1Default = 1.0f;
			pFuncDesc->y2Default = 1.0f;
			pFuncDesc->yStep = 0.01f;
			pFuncDesc->aStep = 0.001f;
			pFuncDesc->bStep = 0.01f;
			pFuncDesc->aDecimals = 3;
			pFuncDesc->bLearn = true;

			pGroup->addChild(new ParameterData(new Parameter(	tr("Parameters"),
																tr("List of linear functions used to determine when to convert a flam in 2 different colors"),
																pPad->funcFlams, pFuncDesc)));

			pGroup->addChild(new ParameterData(new Parameter(	tr("Cancel in a roll (ms)"),
																tr("If the previous hit before the flam is under this value the flam is cancelled"),
																pPad->flamCancelDuringRoll, 0, 250)));
		}
	}
}

void MainWindow::onSlotChanged(const Slot::Ptr& pSlot)
{
	// Save last selected slot
	QItemSelectionModel* pSelectionModel = listViewSlots->selectionModel();
	if (pSelectionModel)
	{
		const int row = getSelectedSlotRow();
		if (row>=0)
		{
			_pSettings->setLastSelectedSlotIndex(row);

			// Hi Hat Curve default states
			on_tabBarPadSettings_currentChanged(tabBarPadSettings->currentIndex());
		}
	}

	createSlotModel(pSlot);
	_pProxyModel->setSourceModel(pSlot->model.get());

	_pProxyModel->setPadSettingsType(tabBarPadSettings->currentIndex());
	_pProxyModel->invalidate();
	treeViewPadSettings->openEditors();
}
