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

#include "MidiEngine.h"
#include "Pad.h"
#include "StreamSink.h"
#include "GraphSubWindow.h"
#include "Export.h"
#include "YargExport.h"
#include "UserSettings.h"
#include "SlotItemModel.h"
#include "AnalysisWidget.h"
#include "HitSearch.h"
#include "Ranking.h"
#include "WeekReport.h"
#include "HistoryImport.h"
#include "Objective.h"
#include "TechniqueSpeed.h"

#include "ui_MainWindow.h"

#include <QtWidgets/QMainWindow>
#include <QtCore/QElapsedTimer>
#include <QtCore/QPointer>
#include <QtCore/QProcess>

#include <boost/iostreams/stream_buffer.hpp>

#include <functional>
#include <map>
#include <memory>
#include <set>
#include <vector>

class ParamItemProxyModel;
class Metronome;
class MetronomeWidget;
class Songs;
class WeekWidget;
class SongWidget;
struct SongReport;
class TimingWidget;
class ApplicationTools;
class Guide;
class QMenu;
namespace GuideTarget {struct Context;}
class Exercises;
class ScoreWindow;
class MixerWidget;
class SoundMixer;
class Rehearsal;
class SoundProgram;
class MidiClockInput;
class Settings;
class HitHistory;
class MidiSession;
class YargListener;
class GlobalShortcuts;
class SlotOverlay;
class TimeBar;
class ActivityBar;
class QTimer;
class MidiDevicesWidget;
class QSpinBox;
class QToolButton;
class QLabel;
class QUndoStack;

class MainWindow : public QMainWindow, private Ui::MainWindow
{
    Q_OBJECT

	friend class ApplicationTools; ///< It does what the user can do

public:
	static int maxMenuDelay; ///< In ms. If the songs are read later, their menu does not open: the user does something else

	typedef boost::recursive_mutex Mutex;

public:
	mutable Mutex _mutex;

public:
	/// Position and size of the window at the first start: small screens are smaller than the default size
	static QRect getFirstGeometry(const QSize& size, const QRect& available);

    MainWindow();
    ~MainWindow();

	/// Until eProDrums is closed: the choice of the user in the tab Exercises is not changed
	void startMcpServer(int port);

	/// When this eProDrums is the one of an export: its settings, its slot and its last session. See ExportVisit
	void showExportVisit();

	/// Bubbles which show something in the windows
	Guide* getGuide() const {return _pGuide;}

	/**
	 * Opens a file written by Export Everything in another eProDrums: nothing is changed here.
	 * @param mcpPort For an assistant in the other eProDrums, 0 without it
	 * @return Error message, empty if it is started
	 */
	QString openExport(const QString& filePath, int mcpPort=0);
	QString importHistory(const QString& archive, HistoryImport::Result& rResult, bool bWrite, const Statistics::PlayerMap& players=Statistics::PlayerMap());

signals:
	void signalLog(const QString&);

private slots:
	void on_actionOpen_triggered();
	void on_actionSave_triggered();
	void on_actionSave_As_triggered();
	void on_actionOpen_Session_triggered();
	void on_actionSave_Session_triggered();
	void on_actionShow_Recordings_triggered();
	void on_actionExport_triggered();
	void on_actionOpen_Export_triggered();
	void on_actionHistory_triggered();
	void on_actionReplay_Session_triggered();
	void on_actionQuit_triggered();
	void on_actionAssistant_triggered();
	void on_actionAbout_triggered();
	void on_actionSettings_triggered();
	void on_tabBarPadSettings_currentChanged(int index);
	void on_pushButtonClearLogs_clicked(bool checked=false);

	void onInputBufferChanged(int);
	void onMidiEngineStarted();
	void onMidiEngineStopped();
	void onReplayTimeout();
	void onSlotRequested(int offset);
	void onIgnoredHitClicked(const MidiMessage& midiMessage);
	void onSlotChanged(const Slot::Ptr&);

protected:
	void closeEvent(QCloseEvent*);

	/// A session or a score can be dropped on the window
	virtual void dragEnterEvent(QDragEnterEvent* pEvent);
	virtual void dropEvent(QDropEvent* pEvent);

private:
	void toLog(const std::string&);

	/// The errors are shown to the user
	void saveUserSettings(const std::string& szFilePath);
	bool loadUserSettings(const std::string& szFilePath); ///< @return false if nothing is loaded

	/**
	 * @param bCopy The current configuration stays the same
	 * @return Error message, empty if the file is written
	 */
	QString writeUserSettings(const std::string& szFilePath, bool bCopy=false);

	/// @return Error message, the current configuration does not change if the file can't be read
	QString readUserSettings(const std::string& szFilePath);
	void saveGraphCurves();

	Slot::Ptr	createDefaultSlot(const QString& szSlotName = QString("default"));
	Slot::Ptr	getSelectedSlot() const;
	int			getSelectedSlotRow() const;
	void		selectLastSlot();
	void		openSession(const QString& filePath);

	/// "eProDrums - [file]", with the name of the export if there is one
	void		updateTitle(const QString& fileName);
	void		showSession(const QString& szName);
	void updateSessionLabel();
	void saveRecording();

	/// @return Error message, empty if everything which was played is in the list
	QString		findExportItems(Export::List& rItems);

	/// @param pSongs If it is given: the songs played in YARG in the exported sessions are written too, see YargExport
	/// @return Error message, empty if the file is written. See Export
	/// @param players Whose results are exported, the current player if it is empty
	QString		writeExport(const QString& filePath, const Export::List& items, std::vector<YargExport::Song>* pSongs=nullptr, const std::vector<qint64>& players=std::vector<qint64>());
	std::vector<qint64>	getExportPlayers(const std::vector<qint64>& chosen) const;
	void		scheduleReplay();
	QString		updateSlotShortcut(int id);
	void		updateMetronomeClock();
	void		onEngineClock();
	void		updateMetronomeButtons();
	void		resetLayout();			///< Default one of the activity
	void		restoreLayout();		///< As the user left it in this activity, if it was saved
	void		saveLayout();
	QVariant	getLayoutSetting(const QString& name) const;
	QStringList	getDefaultPanels() const; ///< Of the activity, the first one is in front
	void		updateChosenPanels();
	void		showPanel(QDockWidget* pDock);
	void		raisePanel(QDockWidget* pDock);
	void		createActivityBar();
	void		selectActivity(int activity); ///< See ActivityBar::Type. Only asked by the user: the application never changes it
	QString		getActivity() const;
	void		showActivityCenter();
	/// @param page See SettingsDlg::SettingIndex, -1 for the default one
	void		openSettings(const MidiMessage* pHit = nullptr, int page = -1);
	void		learnFlams(const AnyProperty::Ptr& pProperty);
	void		learnHiHat();
	void		learnSoundDelay();
	void		applySettings(const Slot::Ptr& pSlot, const std::vector<std::pair<AnyProperty::Ptr, AnyProperty::Value>>& changes);
	void		showScore(bool state);	///< Or the graph
	void		showSongs();			///< List of the songs played in the center, and the panel of their results
	void		showSongList();			///< Only the center
	QString		getCenterName() const;	///< songs, score or graph
	bool		isSongsVisible() const;
	QString		updateSongScore(int id, const std::function<void(const QString&)>& callback=std::function<void(const QString&)>()); ///< Full score of the list
	QString		updateSongScores(int folder); ///< All the full scores of this folder, when the songs of YARG are read
	QString		createSongScore(int id, SongPassage::Exercise& rExercise); ///< Full score of the list, written by this version
	void		useSongs(const std::function<void()>& action); ///< As soon as the songs of YARG are read. Only the last action
	QString		showSongScore(const SongReport& report, const std::function<void(const QString&)>& callback=std::function<void(const QString&)>(), std::vector<int>* pIds=nullptr);
	QString		showSongBars(const SongReport& report, int firstBar, int lastBar, const std::function<void(const QString&)>& callback=std::function<void(const QString&)>());
	QString		practiceSong(const SongReport& report, int firstBar, int lastBar, const std::function<void(const QString&)>& callback=std::function<void(const QString&)>(), std::vector<int>* pIds=nullptr);
	void		updateYargDirectory();		///< The folder of the settings can have changed
	void setGraphLanes(bool state);	///< The pads on separate lines, or all together
	void		showFullScreenScore(bool state, bool bEmpty=false);
	void		createRehearsal();
	QString		startRehearsal(const QString& setlistId, int index, bool bFullScreen=true);
	QString		createRehearsalSheet(const SongHistory::Setlist& setlist) const;
	bool		isFullScreenScore() const;
	void		createSlotModel(const Slot::Ptr& pSlot);
	void		showPadSetting(int padSettingsType, const AnyProperty::Ptr& pProperty);

	// The players, see MainWindowPlayers.cpp
	void		createPlayers();
	void		updatePlayerButton();
	void		selectPlayer(qint64 player);
	void		askProfiles();		///< Several profiles of YARG have played: once
	void		selectHand(int hand);
	QJsonObject	getPlayerSettings() const;
	void		applyPlayerSettings(const QJsonObject& settings);
	/// @param period See WeekReport::Period
	Ranking		createRanking(int period, int ago) const;

	// Report of the week, see MainWindowWeek.cpp
	void		createWeekTab();

	/// What can be done with a song whose name is clicked in a tab. The songs are read if they are not known yet
	/// @param name See SongHistory::Song::getName(), if the song has no such id
	void		showSongMenu(const QString& songId, const QString& name);
	void		openSongMenu();

	/// An exercise is clicked in a tab: it is displayed, or the next one to play if there are several
	/// @param name If the keys are not known
	void		showExercise(const QStringList& keys, const QString& name);
	void		createMixerTab();
	void		updateWeek();
	/// @param period See WeekReport::Period
	WeekReport	createWeekReport(int period, int ago, const QString& kit) const;

	/// Fastest tempo of each technique in the songs and in the exercises, for the days of this report
	TechniqueSpeed::Report createSpeedReport(const WeekReport& report) const;

	/// Where the user is for each objective. The ones which are reached for the first time are written
	std::vector<Objective::State> getObjectiveStates();

	/// @param percent See Objective::Item. @param pItem Receives the new objective. @return Error message
	QString addSongObjective(const QString& songId, int percent, Objective::Item* pItem=nullptr);
	void chooseSongObjective(const QString& songId);
	QStringList	getWeekKits() const;		///< Drum kits of the songs and of the exercises

	// Analysis of the session, see MainWindowAnalysis.cpp
	void		createAnalysisTab();
	/// The pads of the session which has just been recorded are counted, with the drum kit and the settings of now
	void		recordPads(const QString& recordingPath);
	QString		getKitName() const;			///< Name of the file of the drum kit
	/// @param kit Empty: the drum kit which is used now
	PadHistory::State getPadState(const QString& kit=QString()) const;
	/// @return Why there is no new analysis, empty if it is displayed
	QString		analyzeSession(bool bWhole);
	SessionAdvisor::Result runAdvisor(const SessionAnalysis& analysis, int begin, int end);
	/// The songs of YARG of a part of the session which have a replay and their notes
	std::vector<SessionAdvisor::Song> findAnalysisSongs(int begin, int end);
	/// The replay and the notes of a play, in any thread. @return Without any hit if they can't be read
	static SessionAdvisor::Song readPlayedSong(const SongReport& report);

	// Search of hits in the session, see MainWindowHits.cpp
	typedef std::function<void(const HitSearch::Items& items, const QString& message)> FoundHits;	///< message: what is missing
	void		createHitSearch();
	void		updateHitSearch();
	void		showFoundHits(const FoundHits& answer=FoundHits());
	void		showFoundHit(int index);
	/// Search of an assistant: it is displayed in the form
	void		searchHits(const HitSearch::Query& query, const FoundHits& answer);
	void		refreshFoundHits(bool bNew);
	std::vector<HitSearch::Song> getUnreadSongs() const;
	/// To be called after updateHitSearch(). The errors of YARG can be known later, the other hits are given at once
	void		findHits(const HitSearch::Query& query, const FoundHits& answer);
	void		findErrors(const HitSearch::Query& query, const FoundHits& answer);
	/// @param id Empty: all the suggestions which are waiting. @return Error message, empty if the settings are changed
	QString		applyAdvice(const QString& id);
	QString		revertAdvice(const QString& id);
	void		ignoreAdvice(const QString& id, bool bIgnored);
	void		showAdvice(const QString& id);
	/// Another analysis: the hits of a suggestion are not displayed anymore
	void		hideAdvice();
	void		selectAnalysis(int index);
	void		updateAnalyses();
	QString		applyChanges(const SessionAdvisor::Changes& changes, const Slot::Ptr& pSlot);
	SessionAnalysis* getAnalysis();	///< The one which is displayed, nullptr if there is none
	QString		getSessionId() const;	///< Empty if there is no session
	/// What a guide can show: the panels, the graph and the score
	GuideTarget::Context getGuideContext() const;
	/// @param bRecent The last guides which were shown, or else the provided and the saved ones
	void		fillGuideMenu(QMenu* pMenu, bool bRecent);
	/// The window of all the guides: the one which is chosen is started
	/// @param search Words of its search field
	void		chooseGuide(const QString& search=QString());
	/// @param bNew A new session begins. Otherwise the analyses are kept if the session is still the same one
	void		forgetAnalyses(bool bNew);

private:
	boost::iostreams::stream_buffer<StreamSink> _streamBuffer;
	std::streambuf*			_pOldStreambuf;

	MidiEngine				_midiEngine;

	std::unique_ptr<Settings> _pSettings;
	UserSettings			_userSettings;

	SlotItemModel*			_pSlotItemModel;
	GraphSubWindow*			_pGrapSubWindow;
	QProcess*				_pProcessAssistant;
	MidiDevicesWidget*		_pMidiDevicesWidget;
	HitHistory*				_pHitHistory;
	MidiSession*			_pSession;
	YargListener*			_pYargListener;
	Metronome*				_pMetronome;
	MetronomeWidget*		_pMetronomeWidget;
	TimingWidget*			_pTimingWidget;
	SongWidget*				_pSongWidget;
	Songs*					_pSongs;
	QPointer<QObject>		_pScoreRequest;		///< A full score is written again when the songs of YARG are read
	Exercises*				_pExercises;
	ScoreWindow*			_pScoreWindow;
	ApplicationTools*		_pTools;			///< For an assistant
	Guide*					_pGuide;			///< Bubbles which show something in the windows
	SoundMixer*				_pSoundMixer = nullptr;
	Rehearsal*				_pRehearsal = nullptr;
	bool					_bRehearsing = false;
	SoundProgram*			_pSoundProgram = nullptr;	///< Plugin played by the hits, sound card
	MixerWidget*			_pMixerWidget = nullptr;
	MidiClockInput*			_pClockInput;		///< Midi clock of the metronome, if it is not the one of the drum kit
	QString					_szSessionName;			///< Empty if no session is replayed
	QLabel*					_pLabelSession;
	QWidget*				_pWidgetOtherKit;	///< The session was played on another drum kit
	QLabel*					_pLabelOtherKit;
	QToolButton*			_pButtonAssistant;	///< Visible if an assistant can connect
	QMetaObject::Connection	_followedClock;		///< See onEngineClock()
	bool					_bMetronomeToStop = false;	///< The drum kit was stopped while a score was followed
	QTimer*					_pTimerReplay;
	bool					_bOnlySession = false;	///< The next replay is not for the exercise: see applyPlayerSettings()
	TimeBar*				_pTimeBar;
	GlobalShortcuts*		_pGlobalShortcuts;
	std::unique_ptr<SlotOverlay> _pSlotOverlay;
	QSpinBox*				_pSpinBoxInputBuffer;
	QLabel*					_pLabelLatency;
	QToolButton*			_pButtonMetronome;		///< Tempo and time signature, a click shows the dock
	QToolButton*			_pButtonMetronomePlay;
	static const int		LAYOUT_VERSION = 1;	///< To change when a saved layout would hide the new one
	ActivityBar*			_pActivityBar;
	int						_activity;			///< See ActivityBar::Type
	std::set<const QDockWidget*>	_chosenPanels;	///< Opened by the user in this activity, not by another command
	QDockWidget*			_pFrontPanel = nullptr;	///< Last tab in front which is one of them, null if it is not known
	std::map<int, std::pair<QString, int>>	_activityCenters;	///< Left by the user: what is displayed, and the page of the songs
	QToolButton*			_pButtonPlayer;			///< Who plays, only visible with several players
	QAction*				_pActionPlayer;
	bool					_bProfilesAsked = false;
	QUndoStack*				_pUndoStack;
	ParamItemProxyModel*	_pProxyModel;

	WeekWidget*				_pWeekWidget;
	int						_weekPeriod;		///< Displayed in the tab Progress, see WeekReport::Period
	int						_weeksAgo;			///< 0 for the last period
	QString					_weekKit;			///< Empty for all the drum kits
	std::pair<QString, QString>	_clickedSong;	///< Id and name, see showSongMenu()
	QElapsedTimer			_clickTimer;		///< Since this click
	bool					_bWeekDirty;		///< Something was played since the tab Progress was computed
	int								_weekRevision = -1;		///< Of the plays, see SongHistory::getRevision()
	mutable int						_speedRevision = -1;	///< Of the plays, for the speeds of the songs which were played
	mutable int						_speedSongsRevision = -1;	///< For the speeds of each song
	mutable TechniqueSpeed::Plays	_songSpeedPlays;		///< Speeds of the songs which were played
	mutable std::map<QString, TechniqueSpeed::SongSpeeds>	_songSpeeds;	///< Speeds of each song, by id

	AnalysisWidget*			_pAnalysisWidget;
	PadHistory				_padHistory;		///< Pads of each recorded session
	std::vector<SessionAnalysis> _analyses;		///< Of the session
	int						_currentAnalysis;	///< Displayed, -1 if there is none
	int						_analysisCount;		///< Number of the last one
	int						_analysisSerial;	///< See SessionAnalysis::serial
	QString					_analysisSession;	///< First message of the session of the analyses: another session has its own ones
	QStringList				_ignoredAdvice;		///< Suggestions that the user does not want, see SessionAdvisor::Suggestion::id
	HitSearch				_hitSearch;			///< Session of the last search
	QString					_searchSession;		///< See getSessionId()
	int						_searchSerial = 0;	///< Of the results which are displayed
	std::map<int, SessionAdvisor::Song> _searchSongs;	///< Replays of the session, by time of their result. Without any hit if it can't be read
	std::vector<SongReport>	_songReports;		///< The last songs played in YARG: their replays say what YARG has received
	std::map<QString, SessionAdvisor::Song> _analysisSongs;	///< Already read, by replay
};
