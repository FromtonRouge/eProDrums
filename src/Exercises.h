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

#include "ExercisePlayer.h"
#include "ExerciseReportView.h"
#include "ExerciseStats.h"
#include "Export.h"
#include "Lilypond.h"
#include "ExerciseList.h"
#include "McpServer.h"
#include "ScreenAwake.h"
#include "SettingsProposal.h"
#include "SongPassage.h"
#include "SongSections.h"
#include "Statistics.h"
#include "Objective.h"

#include <QtCore/QElapsedTimer>
#include <QtCore/QObject>
#include <QtCore/QPointer>
#include <QtCore/QTimer>
#include <QtGui/QUndoStack>

#include <functional>
#include <map>
#include <set>
#include <utility>
#include <vector>

class DrumSoundsMenu;
class SoundMixer;
class ExerciseStatsWidget;
class PlayerChoice;
class Players;
class ExercisesWidget;
class ProposalBanner;
class ScoreView;
class QDialog;
class QMenu;
class QSettings;
class Songs;

/**
 * The exercises: provided ones, scores of the user and the ones of an assistant (see McpServer).
 * Their list is kept when eProDrums is closed, even if the user has not saved it.
 */
class Exercises : public QObject
{
	Q_OBJECT

signals:
	/// The user wants an exercise for YARG with these exercises and folders of the list
	void signalPlayInYarg(const std::vector<int>& ids);

	/// The score must be visible
	void signalShown();

	/// The user wants the full score of a song to be written again, see updateScore()
	void signalUpdateScore(int id);

	/// The same for all the ones of a folder, see updateScores()
	void signalUpdateScores(int folder);

	/// The user must answer in the banner
	void signalProposed();

	/// The server for an assistant is started or stopped
	void signalAssistantChanged();

	/// An attempt is written in the statistics
	void signalAttemptRecorded();

	/// One was added or removed, see Objective
	void signalObjectivesChanged();

	/// Key of the music or key of the song, see MusicKey
	void signalKeyChanged(const QString& songId);

public:
	/// What the exercises need from the application
	struct Environment
	{
		QSettings*												pSettings;
		std::function<Slot::Ptr()>								getSlot;
		std::function<DrumKitMidiMap&()>						getKit;
		std::function<int()>									getBuffer;
		std::function<int()>									getMetronomeDelay;
		ExercisePlayer::PatternFunction							getPattern;		///< Clicks of the metronome
		std::function<QString()>								getKitName;		///< For the statistics
		std::function<QString(const QString&)>					findSongPath;	///< Folder of a song from its id, for the music of its exercises. Can be empty
		std::function<Songs*()>									getSongs;		///< For the sounds of the drums. Can be empty, or return null
		std::function<bool()>									isActive;		///< The user looks at eProDrums, not at the game
		std::function<void(const Slot::Ptr&, const std::vector<std::pair<AnyProperty::Ptr, AnyProperty::Value>>&)> applySettings; ///< With an undo
	};

	Exercises(const Environment& environment, Metronome* pMetronome, MidiEngine* pEngine, QWidget* pParent);
	virtual ~Exercises();

	ExercisePlayer& getPlayer() {return _player;}
	DrumSoundsMenu* getSoundsMenu() const {return _pMenuSounds;}

	/// The volumes of the music are also in the mixer
	void setMixer(SoundMixer* pMixer);

	/// Key of the music of a song, in semitones from the original one
	int getMusicKey(const QString& songId) const;
	void setMusicKey(int semitones);	///< Of the song which is displayed

	/// Key in which a song is written, as the user has told it. @return MusicKey::UNKNOWN if they have not
	int getSongKey(const QString& songId) const;
	void setSongKey(const QString& songId, int key);

	/// The song of a rehearsal: its key is the one of the setlist
	struct RehearsedSong
	{
		QString	songId;	///< Empty without a rehearsal
		int		key = 0;
	};
	void setRehearsal(const RehearsedSong& song);
	void onPluginSaved(); ///< The user has perhaps chosen another drum kit in it
	bool isScreenAwake() const {return _screen.isActive();}

	ExercisesWidget* getWidget() const {return _pWidget;}
	ScoreView* getView() const {return _pView;}
	ProposalBanner* getBanner() const {return _pBanner;}
	McpServer& getServer() {return _server;}

	/// Provided by eProDrums: ":/lilypond/exercises"
	static QStringList getProvidedFiles();

	/// @return true if the file is a score, a saved result or a list
	static bool isExerciseFile(const QString& path);

	/// Starts the server for an assistant if the user has checked the box. All the tools must be added before
	void startSavedServer();

	/// Choices of the user in the settings
	/// @return Error message, empty if they are applied
	QString setAssistant(bool bEnabled, bool bDirect);
	bool isAssistant() const {return _server.isRunning();}

	/// Starts the server for an assistant on this port, only for this time: it is not written in the settings
	void startServer(int port);

	static const int DROPPED = -3;		///< Folder "Dropped scores" of "My Scores", created when it is needed

	/// The scores are added to a list, or the pack is opened. The errors are shown to the user
	/// @param folder See ExerciseList. The pack is only changed if it is one of its folders
	void open(const QStringList& paths, int folder=DROPPED, int position=ExerciseList::END);

	/// LilyPond draws a new score: the list must not be replaced. The score of the selected exercise does not count
	bool isDrawing() const {return (_lilypond.isRunning() && _drawnId==ExerciseList::ROOT) || _bOpening;}

	const ExerciseList& getList() const {return _list;}		///< The pack and "My Scores"
	const QString& getListPath() const {return _listPath;}	///< Empty if the list has no file
	bool isListModified() const {return _bListModified;}	///< The last changes are not in the file

	QStringList getNames() const;							///< All the exercises, in the order of the list
	int getCurrent() const {return _current;}				///< Id in the list, ExerciseList::ROOT if there is none

	/// @return Exercise which is displayed, null if there is none. It is not always in the list, see isTemporary()
	const ExerciseList::Node* getCurrentNode() const;

	/// The score shown by the assistant is not in the list: its results are not recorded
	bool isTemporary() const {return _pTemporary && _pTemporary->id==_current;}

	bool isFolder(int id) const;							///< true for ExerciseList::ROOT

	/// @param error Empty if the score is shown
	typedef std::function<void(const QString& error)> Callback;

	/// All these functions return an error message, empty if it is done
	/// @param callback The score is shown, or it can't be: LilyPond needs some seconds the first time. Not used if select() returns an error
	QString select(int id, const Callback& callback=Callback());
	QString addFolder(const QString& name, int folder, int position=ExerciseList::END, int* pId=nullptr);
	QString rename(int id, const QString& name);
	QString move(const std::vector<int>& ids, int folder, int position=ExerciseList::END);
	QString remove(const std::vector<int>& ids);
	QString addTemporary();									///< See isTemporary()

	/**
	 * In the folder "My Songs" of "My Scores", with one folder for the song and another one for the bars. The exercises which are already there are not added again.
	 * The first one is shown.
	 * @param pIds Exercises of these bars
	 */
	QString addSong(const QString& song, const QString& bars, const std::vector<SongPassage::Exercise>& exercises, const Callback& callback=Callback(), std::vector<int>* pIds=nullptr);

	/**
	 * Only shows the score of some bars of a song, see isTemporary(): the list does not change, except if the user adds it. Then it goes in the same folder as with addSong().
	 * If this score is already in the list, it is displayed.
	 */
	QString showSong(const QString& song, const QString& bars, const SongPassage::Exercise& exercise, const Callback& callback=Callback());

	/// Same thing in the folder "My Patterns"
	/// @param bSelect false if the first exercise must not be displayed
	QString addPattern(const QString& name, const std::vector<SongPassage::Exercise>& exercises, const Callback& callback=Callback(), std::vector<int>* pIds=nullptr, bool bSelect=true);

	/// Same thing as showSong() for an exercise of addPattern()
	QString showPattern(const QString& name, const SongPassage::Exercise& exercise, const Callback& callback=Callback());

	/// @param key See ExerciseList::Node::getKey(). @return Null if it is not in the list anymore
	const ExerciseList::Node* find(const QString& key) const;

	/// @return Key of the exercise with this name or this title, the last played one if there are several. Empty if there is none
	QString findKey(const QString& name) const;

	/// @return Id of the first of these exercises which is not done and that the drum kit can play, or of the first one. ExerciseList::ROOT if none is in the list
	int findNext(const QStringList& keys) const;

	/// Also for an exercise which was removed from the list: its results are kept
	bool isDone(const SongPassage::Exercise& exercise) const;

	/// The exercises are green, even if they are not played. The folders are accepted
	QString setDone(const std::vector<int>& ids, bool bDone);

	/// The exercises are not played anymore: their previous attempts do not count. The folders are accepted
	QString resetResults(const std::vector<int>& ids);

	/// Changes of the list, of its description, and of the state of the exercises
	QString undo();
	QString redo();
	QString addProvided(const QString& title);
	/// The same full score, written by this version of eProDrums with the files of the song as they are now. Its results stay if its notes are the same
	QString updateScore(int id, const SongPassage::Exercise& exercise, const Callback& callback);
	/// Writes a full score again, from the files of its song: set by the main window. @return The error
	std::function<QString(int id, SongPassage::Exercise& rExercise)> writeFullScore;
	/// The same for all the full scores of a folder, one after the other. Nothing is written while the user plays. The ones which change are drawn in the background
	QString updateScores(int folder);
	bool hasFullScores(int folder) const;
	bool isSameMusic(int id, const SongPassage::Exercise& exercise) const;
	QString drawAgain(int id);								///< The errors of LilyPond are shown to the user
	QString drawFolder(int id);								///< In the background, with a progress bar: the scores which are not drawn yet, ExerciseList::ROOT for the whole list
	QString openList(const QString& path);					///< The current list is lost if it is not saved
	QString saveList(const QString& path);
	QString openProvidedList(const QString& title);				///< See ExerciseList::getProvidedLists(). The current list is lost if it is not saved
	QString newList();											///< The current list is lost if it is not saved

	/// @param bTyping The user writes: Undo cancels everything since they have begun
	void setDescription(const QString& text, bool bTyping=false);

	/// Stops drawFolder(), the scores already drawn are kept
	void cancelDrawing();

	/// @return false if it is not on this computer and if the user does not want to install it
	bool findLilypond();

	/// The user can replace the LilyPond which is used, for example if it is too old
	/// @return false if they keep it
	bool changeLilypond();

	/// The drum kit has changed. What it can't do with its hi-hat pedal is not checked in the exercises: see ScoreMatcher::Options
	void updateKit();

	/// What can be heard with the exercise which is shown: the sound files of its song are searched
	void updateMusic();

	/// The songs of the user are known, or have changed
	void updateSongs();

	/// Parts of the song which is displayed, empty if its chart is not found
	const std::vector<SongSections::Section>& getSections() const;

	/// All the commands to play use this part, until the user chooses other bars
	/// @param index In getSections(), -1 for the whole song
	void selectSection(int index);
	int getSelectedSection() const {return _section;}

	/// Of the performance, chosen on the score or with selectSection(). -1 if everything is played
	std::pair<int, int> getSelectedMeasures() const;

	/// Scores which are not in the list, drawn in the background: they are then displayed at once
	void prepareScores(const std::vector<SongPassage::Exercise>& exercises);

	/// Used in the place of the button to play during a rehearsal. @param bLoop Until Stop. @return true if it has done something
	std::function<bool(bool bLoop)> playInstead;

	/// @return true if this exercise comes from a song whose sound files are found
	bool hasSound(const ExerciseList::Node& node) const;

	/// Sound files of a song, empty if they are not found
	SongAudio::Files findMusic(const QString& songId) const;

	/// @return true if Next Exercise skips it: an exercise of the pack which is about what the drum kit can't do
	bool isOutOfReach(const ExerciseList::Node& node) const;

	/// While another window uses the hits of the user, the pads are not buttons
	void suspendDrumCommands(bool state) {_bCommandsSuspended = state;}
	bool hasLilypond() const {return !_lilypond.getProgram().isEmpty();}

	/// @return true if the LilyPond file of the current exercise is not the one which was drawn
	bool isSourceChanged() const;

	/// Only from the bar chosen by the user if there is one, see ScoreView::setSelection()
	/// @param bFollow The score is only followed, see ExercisePlayer::setFollowing()
	void play(int tempo, int repeatCount, bool bFollow=false);

	/// Only some measures of the performance, several times
	void practice(int firstMeasure, int lastMeasure, int tempo, int repeatCount=PRACTICE_COUNT, bool bFollow=false);

	static const int PRACTICE_COUNT = 4;

	/**
	 * Tempo ladder: after each attempt played until its end, the same thing starts again by itself at the tempo of ExerciseReport::getNextTempo(),
	 * until the goal is reached. It stops when the user stops the exercise, or plays nothing during one attempt.
	 */
	void setTempoLadder(bool state);
	bool isTempoLadder() const {return _bLadder;}

	/// @return true from the first attempt of a ladder to its end: between two attempts too
	bool isLadderRunning() const {return _bLadderRunning;}

	/// @return true between two attempts of a ladder: the next one starts by itself
	bool isLadderWaiting() const {return _timerLadder.isActive();}

	/// Time between two attempts of a ladder, in ms. Only changed by the tests
	static int ladderPause;

	/// Stops the exercise, and its tempo ladder
	void stop();

	/// @return Tempo where the tempo ladder begins this exercise: ExerciseReport::getLadderStart() the first time, then the step after its last attempt. 0 if it is not known
	int getLadderTempo(const ExerciseList::Node& node) const;

	/// Tempo of the exercise if it is played now: the one of the field is not the one of the tempo ladder when the button follows the score
	int getPlayTempo() const;

	/// Next and previous exercises of the list, without the ones which are hidden by the search
	/// @return ExerciseList::ROOT if there is none
	int getNext() const {return getNeighbor(1);}
	int getPrevious() const {return getNeighbor(-1);}

	/// Report of the last result of the current exercise
	ExerciseReport getReport() const;

	/// For the assistant
	static QJsonObject toJson(const ExerciseReport& report);

	/// For the tests: their windows are never active
	void setActiveFunction(const std::function<bool()>& isActive) {_environment.isActive = isActive;}

	/// All the attempts of the players
	const Statistics& getStatistics() const {return _statistics;}

	/// Who plays on this drum kit: what is displayed is the one of the current player
	Players& getPlayers() const {return *_pPlayers;}

	/// The options of the exercises which each player finds again, see Players::setSettingFunctions()
	QJsonObject getPlayerSettings() const;
	void applyPlayerSettings(const QJsonObject& settings);

	/**
	 * Somebody else has played the exercise which is displayed: its result is counted for them, and they become the current player.
	 * @param player Players::GUEST: it is not counted
	 * @return Error message, empty if it is done
	 */
	QString setPlayedBy(qint64 player);

	/// @return Id of the attempt which is displayed, 0 if it is not in the statistics
	qint64 getRecordedId() const {return _recordedId;}

	/// @return true while the exercise waits for the answer to "Who plays?"
	bool isPlayerAsked() const {return _pPlayerChoice!=nullptr;}
	PlayerChoice* getPlayerChoice() const {return _pPlayerChoice;}

	/// The next exercise starts without the question: the player is known
	void skipPlayerQuestion();

	/// Time now, changed by the tests of the pause
	static std::function<QDateTime()> getNow;

	/// Copy of the statistics, see Statistics::backup(). @param pPath Receives the path of the copy, empty if the last copy is the same file
	QString backupStatistics(QString* pPath=nullptr);

	/// What the user wants to reach, the oldest one first
	std::vector<Objective::Item> getObjectives() const;

	/// @param[in,out] rItem Receives its id and its date. @return Error message for the user
	QString addObjective(Objective::Item& rItem);
	QString removeObjective(qint64 id);

	/// The first time that it is reached
	void setObjectiveReached(qint64 id, const QDate& day);

	/// The exercises of these folders and these exercises to do, without the ones that the drum kit can't play. @return Error message
	QString createObjective(const std::vector<int>& ids, Objective::Item& rItem) const;

	/// @param keys See ExerciseList::Node::getKey(). @return How many of them have reached their goal or are marked as done
	int countDone(const QStringList& keys) const;

	/// A copy takes the place of the statistics: the results of the list are read again. @return Error message
	QString restoreStatistics(const QString& backupPath);

	/// The attempts of another computer are added, see Statistics::import()
	QString importStatistics(const QString& path, Statistics::Import& rImport, bool bWrite=true, const Statistics::PlayerMap& players=Statistics::PlayerMap());

	/// Best attempt of an exercise
	struct Progress
	{
		ExerciseReport::Grade		grade;
		const Statistics::Attempt*	pBest;		///< Null if it is not played yet
		int							attemptCount;
		bool						bMarked;	///< "Mark as Done"
	};
	Progress getProgress(const ExerciseList::Node& node) const;
	ExerciseGoal getGoal(const ExerciseList::Node& node) const;

	/**
	 * What was done with an exercise: time, attempts, progress. The attempts before "Reset the Result" do not count.
	 * @param bDetails With the bars and the pads of its last whole attempts, read in the file of the statistics
	 */
	ExerciseStats getStats(const ExerciseList::Node& node, bool bDetails) const;

	/// @return The statistics of an exercise of the list as they are in its tooltip, without the details. Null if it was never played
	const ExerciseStats* findListStats(int id) const;

	/// An exercise of the list which can be written for YARG
	struct ListedExercise
	{
		int		id;
		QString	name;
		QString	path;	///< Its folders: "Snare alone > Sixteenth notes"
		double	tempo;	///< The best one of the user, 0 if the exercise was never played until its end
	};

	/**
	 * @param ids Exercises and folders, with everything in them
	 * @param pFullScores Receives how many full scores of songs are left out: these songs are already in YARG
	 * @return In the order of the list
	 */
	std::vector<ListedExercise> getListedExercises(const std::vector<int>& ids, int* pFullScores=nullptr) const;

	/// @return true for the full score of a song
	bool isFullScore(int id) const;

	/**
	 * The score of an exercise of the list, for another window: LilyPond draws it if it is not drawn yet. One score after the other.
	 * @param pContext The callback is not called if this object is deleted before the end
	 */
	void requestScore(int id, QObject* pContext, const Lilypond::Callback& callback);

	/// Same thing for a score which is not in the list: only its source, its title and its instructions are needed
	void requestScore(const Score& texts, QObject* pContext, const Lilypond::Callback& callback);

	/// Window with the statistics of the exercise which is displayed: it follows the selection
	void showStatistics(bool state);
	bool isStatisticsVisible() const;
	QWidget* getStatisticsWindow() const;	///< Null if it was never shown

	/**
	 * Plays alone some bars of the exercise which is displayed, at the tempo of the tab.
	 * @param firstBar Number written on the score
	 * @return Message for the user, empty if they are played
	 */
	QString practiceBars(int firstBar, int lastBar);

	/// Things to do from the drum kit, when no exercise is played
	enum DrumCommand
	{
		COMMAND_UP,
		COMMAND_DOWN,
		COMMAND_CHOOSE,
		COMMAND_CANCEL,		///< Closes the report
		COMMAND_COUNT
	};

	/// @return Pads which can be used, in the order of a list. The crashes are only one instrument
	static const std::vector<int>& getCommandPads();
	static QString getCommandPadName(int padType);
	static int getDefaultPad(DrumCommand command);	///< Same pads as in the menus of Rock Band

	int getPad(DrumCommand command) const {return _commandPads[command];}

	/// If another command has this pad, they are exchanged
	void setPad(DrumCommand command, int padType);

	/// @return Error message, empty if the last result is saved
	QString save(const QString& path);

	enum ScoreFormat
	{
		LILYPOND_FORMAT,	///< Text of the score (.ly)
		PDF_FORMAT			///< Document to print, made by LilyPond
	};
	static const char* getSuffix(ScoreFormat format);	///< Without the dot

	/// File of the score of an exercise
	struct ExportedScore
	{
		int		id;
		QString	path;
	};

	/**
	 * A score of a song has the name of the song first, then its folders: "Song - Artist - Bars 5 to 8 - 1. Hands only". Its name alone
	 * ("Full score") does not tell what it is when the file is out of its folder.
	 * @return Name of the file of an exercise without its suffix, empty if it does not exist
	 */
	QString getExportName(int id) const;

	/**
	 * @param ids Exercises, and folders with everything in them
	 * @return Files to write in this folder of the computer: they have the names of getExportName(), and each folder of the list is a sub-folder
	 */
	std::vector<ExportedScore> getExportedScores(const std::vector<int>& ids, const QString& directory, ScoreFormat format) const;

	/// @param error Empty if all the files are written. @param count Files which are written
	typedef std::function<void(const QString& error, int count)> ExportCallback;

	/**
	 * Writes the scores of some exercises. The PDF documents are made by LilyPond, one after the other, in the background.
	 * The existing files are replaced.
	 * @param callback Everything is finished: at once for the LilyPond texts
	 * @return Error message, empty if it is started
	 */
	QString exportScores(const std::vector<ExportedScore>& files, ScoreFormat format, const ExportCallback& callback);

	/**
	 * LilyPond reads a score to write its PDF document: the user is asked before, if some scores contain a program that they have not accepted yet.
	 * Without it, these scores are not written.
	 * @return false if the user does not want to export them
	 */
	bool acceptPrograms(const std::vector<ExportedScore>& files);

	/// @return true if LilyPond writes the documents of exportScores()
	bool isExporting() const {return bool(_pExport);}

	/// @return Last result of each exercise and of each player, same content as the files of save()
	std::vector<::Export::Result> getResults() const;

	/// Folder of the last opened exercise or of the last saved result, empty if there is none
	QString getDirectory() const;

	/// For the assistant
	QJsonObject getState() const;

	/// Notes, instructions and duration of the current exercise
	QJsonObject getScoreSummary() const;

	/// Folder of the LilyPond file, which can include other ones. Empty if it is not on this computer
	static QString getIncludeDir(const ExerciseList::Node& node);

	static QJsonObject createSchema(const QJsonObject& properties, const QStringList& required=QStringList());

	/// The assistant can change the settings without asking
	bool isDirect() const;

	/// @return Error message, empty if the changes are done
	typedef std::function<QString()> Apply;

	/**
	 * The user must accept a change of the assistant. The changes wait one after the other.
	 * @param text Rich text
	 * @param bAlways Asks even if the user has accepted all the changes of the settings: a file is replaced...
	 * @return Number and state of the change for the assistant, see getState()
	 */
	QJsonObject ask(const QString& title, const QString& text, bool bAlways, const Apply& apply);

	/// @return false if this change does not wait for the user anymore
	bool cancelChange(int id);

	/// Changes of a proposal, with an undo
	void apply(const SettingsProposal& proposal);

	/// @return Changes for the slot, empty if nothing is better with the hits of the last result
	SettingsProposal findHiHatSettings();

	/// The last exercises played with the drum kit, with their names: what should have been played is known, for the analysis of the session
	const std::vector<std::pair<QString, ExerciseTake>>& getPlayedTakes() const {return _playedTakes;}
	void addPlayedTake(const QString& name, const ExerciseTake& take, const QString& key=QString());

	/// The user sees the buttons of the Exercises tab: the report does not need the same ones
	void setTabVisible(bool state);

	/// The settings of the slot have changed: the hits of the last result are converted again
	/// @param bRecordBetter A better result with the present settings replaces the one of the statistics
	void refresh(bool bRecordBetter=true);

private:
	/// Where a new score is added
	struct Target
	{
		int		folder;
		int		position;
		int		replacedId;	///< Exercise drawn again, ExerciseList::ROOT for a new one
		QString	path;		///< LilyPond file, empty if there is none
		QString	digest;
	};

	struct File
	{
		QString	path;
		Target	target;
	};

	/// Score to draw in advance
	struct Drawing
	{
		QString	name;
		Score	texts;
		QString	includeDir;
		bool	bTrusted;
		int		id;
		bool	bOpened;	///< The user has opened this file, and looks at another exercise meanwhile
		QString	pdfPath;	///< Document to write in the place of the drawing, see exportScores()
	};

	/// Asked to the user, who has accepted it or not
	struct Change
	{
		int		id;			///< For the assistant, 0 for "Find Hi-hat Settings"
		QString	title;
		QString	text;		///< Rich text
		Apply	apply;
		QString	state;		///< For the assistant
	};

	/// Attempts of each exercise until the end, by key
	typedef std::map<QString, std::vector<const Statistics::Attempt*>> Attempts;
	Attempts getAttempts() const;
	Progress getProgress(const ExerciseList::Node& node, const Attempts& attempts) const;

	/// All the attempts of each exercise, by key: also the bars played alone and the attempts stopped before the end
	Attempts getRecordedAttempts() const;
	ExerciseStats getStats(const ExerciseList::Node& node, const Attempts& recorded) const;
	void updateStatistics();	///< The window of the statistics, if it is visible
	void onStatisticsReplaced();	///< After a restore or an import
	void computeSpeeds();		///< Of the attempts written before the speeds were kept
	void updatePracticeButton();	///< Of this window: not while an exercise is played, or while the tempo ladder waits

	/// @param folders From the first level, they are created if they do not exist
	static ExerciseList::Node::Ptr createNode(const SongPassage::Exercise& exercise);
	QString showWritten(const QStringList& folders, const SongPassage::Exercise& exercise, const Callback& callback);
	QString addWritten(const QStringList& folders, const std::vector<SongPassage::Exercise>& exercises, const Callback& callback, std::vector<int>* pIds, bool bSelect=true);

	/// What Undo restores
	struct ListState
	{
		ExerciseList::Shape	shape;		///< Of the pack
		ExerciseList::Shape	scores;		///< Of "My Scores"
		QString				description;
		int					current;
		int					revision;	///< Another one after each change
	};
	class ListCommand;
	class MarkCommand;

	ListState getListState() const;
	void applyListState(const ListState& state);
	void push(const QString& text, const ListState& before, int descriptionSession=0);
	QString applyMarks(const Statistics::Marks& marks, const std::vector<int>& resetIds, bool bReset);
	QString pushMarks(const QString& text, const Statistics::Marks& marks, const std::vector<int>& resetIds);
	std::vector<ExerciseList::Node*> getExercises(const std::vector<int>& ids) const;
	void resetDialog(const std::vector<int>& ids);
	void updateUndo();
	void updateNeighbors();
	void updateKitLimits();
	void showModified();
	void clearUndo();
	void clearMarkUndo();
	std::vector<ExerciseList::Node*> getResultNodes() const;
	int getNeighbor(int step) const;
	void goTo(int id);
	ExerciseList::Node* findNode(int id) const;
	ExerciseList::Node* getNode() const {return findNode(_current);}
	void removeCurrent(const QString& reason);
	void display(const ExerciseList::Node& node);

	void updateList();
	void updateResults();
	void updateReport(bool bScroll=true);
	void updateSelection();
	void createMusicKeys();
	void updateKey();
	void fillSections(QMenu* pMenu);
	void updateCommands();

	bool isTabVisible() const;
	void recordAttempt(const ExerciseReport& report, qint64 id);
	void openStatistics();
	void work();
	void playAgain();
	void playFaster();	///< The exercise is too easy at this tempo
	void start(int tempo, int repeatCount, int firstMeasure, int lastMeasure, bool bFollow=false);
	void createDrums();
	void updateDrums();
	bool isDrumsHeard() const;
	bool continueLadder(const ExerciseReport& report);	///< @return true if another attempt follows
	void playLadderStep();
	void stopLadder();
	void showLadderTempo();								///< In the tab, for the exercise which is displayed
	ExerciseReportView::Neighbor describeNeighbor(int id) const;
	QString getNumber(const ExerciseList::Node* pNode) const;
	void closeReport(bool state);

	/// @param wait Before the first hit, in ms
	void setDrumCommands(bool state, int wait=DEFAULT_WAIT);
	bool isDrumCommandsUsable() const;
	ReportActions::Commands getDrumCommands() const;
	void useCommand(DrumCommand command);
	void onDrumHit(const MidiMessage& message);
	void onPlayerChanged();
	void swapTakes();
	void forgetGivenTakes();
	void updatePlayer();
	bool isPlayerQuestionNeeded() const;
	void askPlayer(const std::function<void()>& start);
	void moveResults(qint64 removed, qint64 giveTo);
	void closePlayerChoice();
	void onForceCheck();
	void learnForce();
	void showProgress(const QString& name);
	void setMessage(const QString& text, const QString& button=QString(), const std::function<void()>& action=std::function<void()>(),
			const QString& otherButton=QString(), const std::function<void()>& otherAction=std::function<void()>());
	void finishSelection(const QString& error);
	void cancelSelection(const QString& reason, bool bContinue=false);
	void drawCurrent();
	void onDrawn(const Score& score, const QString& error);
	void drawLater(const ExerciseList::Node& node);
	void cancelScore();
	void updateSounds();
	void updateDrawn();
	bool isTrusted(const ExerciseList::Node& node) const;

	/// @return true if the score of the current exercise is being drawn
	bool isCurrentDrawn() const;
	bool isDrawnInBackground(int id) const;
	void setListModified(bool state=true);
	QString add(ExerciseList::Node::Ptr pNode, int folder, int position);
	int getAssistantFolder();
	int getFolder(const QString& name, int parent=ExerciseList::ROOT);	///< Created if it does not exist
	QString getStatisticsName(const ExerciseList::Node& node) const;
	void keepResult(const ExerciseTake& take, qint64 player, qint64 attemptId);
	void keepResults(const ExerciseList::Node& node);
	void restoreList();
	void restorePack();
	void exportDialog(const std::vector<int>& ids, ScoreFormat format);
	void finishExport(bool bCancelled);
	QString getScoresPath() const;
	void setModified(const ExerciseList::Node& node);
	void saveCopy();
	QString getCopyPath() const;
	void addRecentList(const QString& path);
	bool isReplacementAccepted();
	void openListDialog();
	bool saveListDialog(bool bNewFile);
	void removeDialog(const std::vector<int>& ids);
	void showError(const QString& title, const QString& error);
	void openNext();
	void openFile(const File& file, const Callback& callback);
	void drawNext();
	void draw(const QString& source, const QString& title, const QString& instructions, const QString& includeDir, int tempo, int repeatCount, const Target& target, const Callback& callback);
	void openDialog(int folder);
	void print();
	void saveDialog();
	void onStateChanged();
	void emitAnswer(const Change& change);
	void findHiHat();
	void updateProposal(bool bAnswered=false);
	void removeHiHatProposal();
	void answerProposal(bool bAccepted);
	QString enableServer(bool bEnabled, bool bShowError);

	void addTools();
	void drawForAssistant(const QJsonObject& arguments, bool bTemporary, const McpServer::Reply& reply);
	QJsonObject getResult(const ExerciseTake& take, const Slot& slot, int buffer, bool bDetails) const;
	void trySettings(const QJsonObject& arguments, const McpServer::Reply& reply);

private:
	Environment			_environment;
	RehearsedSong		_rehearsal;
	mutable QString		_sectionsSource;	///< Score whose parts are known
	mutable std::vector<SongSections::Section>	_sections;
	int					_section;			///< See selectSection()
	bool				_bSelectingSection;
	Lilypond			_lilypond;
	Lilypond			_folderLilypond;	///< Only for drawFolder(): the user can open another exercise meanwhile
	Lilypond			_requestLilypond;	///< Only for requestScore()

	struct Request
	{
		Score				texts;
		QString				includeDir;
		QString				error;		///< Why it can not be drawn
		QPointer<QObject>	pContext;
		Lilypond::Callback	callback;
	};
	std::vector<Request>	_requests;	///< The first one is being drawn
	void drawRequest();
	std::vector<Drawing> _drawings;			///< Of drawFolder(), empty if it is finished
	size_t				_drawingIndex;

	/// PDF documents that LilyPond writes, they are in _drawings
	struct Export
	{
		ExportCallback	callback;
		int				written;
		QStringList		errors;
	};
	std::unique_ptr<Export>	_pExport;
	QJsonObject			_lastExport;			///< Result of the last documents, for an assistant which has not waited
	QStringList			_notDrawn;

	/// Full scores to write again, see updateScores()
	struct Update
	{
		std::vector<int>	ids;
		size_t				index;		///< Of the next one
		std::vector<int>	changed;
		int					sameCount;	///< They are already as this version writes them
		QStringList			played;		///< Songs: their last result is shown on their notes
		QJsonObject			errors;		///< Of the other songs
	};
	std::unique_ptr<Update>	_pUpdate;
	QString				_updateText;		///< What was done, shown until the end of the drawings
	bool				_bUpdateRight;		///< All of them
	QJsonObject			_lastUpdate;		///< For an assistant
	QString rewriteScore(int id, const SongPassage::Exercise& exercise, bool* pChanged=nullptr);
	void updateNext();
	void finishUpdate();

	bool				_bSkipped;				///< The current one of these scores is cancelled
	std::set<int>		_trustedIds;			///< Scores with a program, accepted by the user
	ExercisePlayer		_player;
	McpServer			_server;
	int					_port;
	ExercisesWidget*	_pWidget;
	ScoreView*			_pView;
	ProposalBanner*		_pBanner;
	QWidget*			_pParent;
	ExerciseList		_list;
	bool				_bUndoBlocked = false;	///< The list is not changed by its commands, see clearMarkUndo()
	ExerciseList::Nodes	_removed;		///< They can come back with Undo
	ExerciseList::Node::Ptr _pTemporary;
	mutable std::map<QString, std::pair<QString, bool>>	_sounds;	///< By id of song: its place, and whether it has sound files
	QStringList				_temporaryFolders;		///< Where it goes if the user adds it, in "My Scores". Empty: with the scores of the assistant
	QUndoStack			_undoStack;
	int					_descriptionSession;	///< From 1
	int					_revision;		///< See ListState
	int					_lastRevision;
	int					_savedRevision;	///< In the file, -1 if it is lost
	QString				_listPath;
	bool				_bListModified;
	bool				_bCopyNeeded;	///< The copy of the list is older than the list
	bool				_bScoresFileKept;	///< The file of "My Scores" can't be read, and it can't be put aside: it is never replaced
	QTimer				_timerCopy;
	int					_current;
	int					_drawnId;		///< Selected exercise which is being drawn, ExerciseList::ROOT if there is none
	Callback			_selectionCallback;
	QString				_message;		///< In the place of the score
	std::function<void()> _messageAction;
	std::function<void()> _otherAction;

	/// For Export Everything, see keepResult()
	struct OldResult
	{
		qint64			player;
		ExerciseTake	take;
		qint64			attemptId;	///< 0 if it is not in the statistics: the player does not change
	};
	std::vector<OldResult>	_oldResults;	///< Of the exercises which are not in the list anymore, and the ones which are replaced
	std::vector<std::pair<QString, ExerciseTake>> _playedTakes;	///< See getPlayedTakes()
	std::map<QString, QString> _playedKeys;	///< By name, see findKey(): the same bars of two songs have the same title
	std::vector<File>	_files;			///< Not opened yet
	QStringList			_fileErrors;
	bool				_bOpening;
	std::vector<Change>	_changes;		///< The first one which waits is displayed
	int					_lastChangeId;
	bool				_bDialog;
	bool				_bPlaying;
	MidiEngine*			_pEngine;
	Metronome*			_pMetronome;
	Statistics			_statistics;
	Players*			_pPlayers;

	/// Last results of an exercise for another player
	struct OtherTake
	{
		QString			key;		///< Of the exercise
		int				exercise;	///< Id of its node: the same score can be twice in the list
		ExerciseTake	take;
		qint64			attemptId;
	};
	std::map<qint64, std::vector<OtherTake>>	_otherTakes;	///< By player
	qint64				_takesPlayer;		///< Whose results are in the list
	qint64				_recordedId;		///< Attempt of the result which is displayed, also for some bars. 0 if it is not written
	bool				_bKeepDisplay;		///< The result which is displayed is given to another player
	PlayerChoice*		_pPlayerChoice;		///< Null if nothing is asked
	QElapsedTimer		_choiceTime;		///< Since it is displayed
	QDateTime			_lastPlayed;		///< Last time that the player was known, not valid at the beginning
	mutable std::map<QString, ExerciseGoal> _providedGoals;	///< Of the exercises of eProDrums
	bool				_bReportClosed;		///< By the user
	bool				_bRecordBetter;		///< The same hits with better settings replace the result
	mutable QString				_musicId;		///< Song of _musicFiles
	mutable SongAudio::Files	_musicFiles;	///< Only kept when they are found
	bool				_bTabVisible;
	bool				_bReady;			///< The user has asked for the next exercise: it is not played yet

	/// Next attempt of the tempo ladder
	struct LadderStep
	{
		int	exercise;
		int	tempo;
		int	repeatCount;
		int	firstMeasure;
		int	lastMeasure;	///< -1 for the whole exercise
	};
	SoundMixer*			_pMixer = nullptr;
	int					_heardDrumsVolume = 0;	///< In percent, before they were muted in the mixer
	DrumSoundsMenu*		_pMenuSounds = nullptr;	///< Sounds of the drums of the score
	ScreenAwake			_screen;

	bool				_bLadder;			///< Choice of the user
	bool				_bLadderRunning;
	int					_ladderStuck;		///< Attempts in a row at the same tempo which are not right
	LadderStep			_ladderStep;
	QString				_ladderText;		///< Displayed on the score
	QTimer				_timerLadder;		///< Before the next attempt
	std::map<int, ExerciseStats> _listStats;	///< Of the exercises which were played, see updateResults()
	QDialog*			_pStatsWindow = nullptr;	///< See showStatistics()
	ExerciseStatsWidget* _pStatsWidget = nullptr;
	static const int DEFAULT_WAIT = 1500;
	int					_commandPads[COMMAND_COUNT];
	bool				_bCommands;			///< The pads can be used as buttons
	bool				_bCommandsSuspended;	///< See suspendDrumCommands()
	QTimer				_timerCommands;		///< Displays their state
	QElapsedTimer		_commandsTime;		///< From the end of the exercise
	int					_commandsWait;		///< The hits before this time are not commands
	QElapsedTimer		_lastHit;
	int					_lastPad;
	int					_lastVelocity;
	DrumCommand			_softCommand;
	QTimer				_timerSoftCommand;	///< A soft hit is a command if no stronger one follows
};
