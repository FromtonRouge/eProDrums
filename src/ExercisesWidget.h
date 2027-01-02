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
#include "ExerciseTree.h"
#include "Icons.h"

#include <QtCore/QTimer>
#include <QtWidgets/QWidget>

#include <functional>
#include <map>
#include <set>
#include <vector>

class QAction;
class KeyControl;
class MarkdownView;
class QCheckBox;
class QComboBox;
class QLabel;
class QLineEdit;
class QMenu;
class QPlainTextEdit;
class QProgressBar;
class QSlider;
class QPushButton;
class QSpinBox;
class QStackedWidget;
class QTabBar;
class QVBoxLayout;
class QTableWidget;
class QToolButton;
class WrapLayout;

/**
 * Tab of the exercises: list in folders with its description and its search, and below it the exercise which is chosen, as in a music player.
 */
class ExercisesWidget : public QWidget
{
	Q_OBJECT

signals:
	void signalExerciseChosen(int id);
	void signalOpen();
	void signalAddFiles(int folder);
	void signalFilesDropped(const QStringList& paths, int folder, int position);	///< In "My Scores"
	void signalDropped(const QStringList& paths);	///< On the pack: they go to "My Scores"
	void signalAddFolder(int folder);
	void signalRenamed(int id, const QString& name);
	void signalMoved(const std::vector<int>& ids, int folder, int position);
	void signalRemove(const std::vector<int>& ids);
	void signalExpanded(int id, bool bExpanded);
	void signalMarkDone(const std::vector<int>& ids, bool bDone);
	void signalReset(const std::vector<int>& ids);

	/// These exercises, or the ones of these folders, are an objective of the user
	void signalObjective(const std::vector<int>& ids);
	void signalUndo();
	void signalRedo();
	void signalNext();
	void signalPrevious();
	void signalNeighborsChanged();
	void signalPlayTextChanged();
	void signalFilterChanged();
	void signalDescriptionChanged(const QString& text);	///< While the user writes
	void signalDescriptionFinished();
	void signalDescriptionFolded(bool bFolded);
	void signalDetailsVisible(bool);
	void signalDrawAgain(int id);
	void signalDrawFolder(int folder);	///< ExerciseList::ROOT for the whole list
	void signalCancelDrawing();
	void signalPlayInYarg(const std::vector<int>& ids);			///< An exercise for YARG is wanted with these exercises and folders
	void signalExport(const std::vector<int>& ids, bool bPdf);	///< Scores of these exercises and folders, as LilyPond files or as PDF files
	void signalNewList();
	void signalOpenList();
	void signalOpenRecentList(const QString& path);
	void signalSaveList();
	void signalSaveListAs();
	void signalAddProvided(const QString& title);
	void signalOpenProvidedList(const QString& title);
	void signalPrint();
	void signalPrintExercise(int id);
	void signalUpdateScore(int id);
	void signalUpdateScores(int folder);	///< All the full scores of this folder
	void signalExerciseStatistics(int id);
	void signalStatistics();	///< The window with the statistics of the exercise is asked
	void signalSave();
	void signalPlay(int tempo, int repeatCount);
	void signalPlayLoop(int tempo);	///< Until Stop: the number of times of the exercise does not change
	void signalStop();			///< While the next attempt of the tempo ladder is awaited, see setChaining()
	void signalTempoLadder(bool);
	void signalTempoChanged(int tempo);
	void signalFindSettings();
	void signalLiveColors(bool);
	void signalForceCheck();	///< Changed by the user, see getForceCheck()
	void signalLearnForce();
	void signalPreciseTime(bool);
	void signalMusic(bool);
	void signalMusicVolume(int percent);
	void signalSongDrumsVolume(int percent);
	void signalMusicKey(int semitones);		///< By the user
	void signalSongKey(int key);			///< By the user, see MusicKey
	void signalGap(int barCount);
	void signalFollowing(bool);
	void signalDrums(bool);
	void signalDrumsVolume(int percent);
	void signalMusicStateChanged();		///< See getMusicState()
	void signalDrumCommands(bool);
	void signalCommandPads();

public:
	static const int TEMPO_STEP = 5;

	/// @return Button beside the tempo, to change it by this step
	static QPushButton* createTempoButton(QSpinBox* pTempo, int step);

	explicit ExercisesWidget(ExercisePlayer* pPlayer, QWidget* pParent=nullptr);
	virtual ~ExercisesWidget();

	void setList(const ExerciseList& list);
	void setDescription(const QString& text);

	/// @return true if these exercises and folders of the list have something to write for YARG: the full score of a song is already there
	std::function<bool(const std::vector<int>&)> canPlayInYarg;

	/// Parts of the song which is displayed
	std::function<void(QMenu*)> fillSections;

	/// All the ways to play, also on the full screen
	QMenu* getPlayMenu() const;
	std::function<bool(int id)> isFullScore;	///< Full score of a song: it can be written again
	std::function<bool(int folder)> hasFullScores;

	void setDescriptionFolded(bool bFolded);

	/// The result of each pad is shown below the result
	void setDetailsVisible(bool state);

	/// Texts of the commands, empty if there is nothing to undo or to redo
	void setUndo(const QString& undoText, const QString& redoText);

	/// Names of the exercises around the current one, empty if there is none
	void setNeighbors(const QString& previous, const QString& next);
	const QString& getPreviousName() const {return _previousName;}
	const QString& getNextName() const {return _nextName;}

	/// When the user has chosen some bars, empty for the whole exercise
	/// @param followText When the score is only followed
	/// @param loopText Same bars, see playLoop()
	void setPlayText(const QString& text, const QString& followText, const QString& loopText);

	/// @return Text of the button to play, see setFollowing()
	QString getPlayText() const;

	/// The button to play only shows where to play, nothing is checked: for an acoustic drum kit, or to read a score
	void setFollowing(bool state);
	bool isFollowing() const {return _bFollowing;}

	/// eProDrums plays the notes of the score. The volume is in percent
	void setDrums(bool state);
	bool isDrums() const;
	void setDrumsVolume(int percent);
	int getDrumsVolume() const;

	/// @param pMenu To choose the sounds of the drums
	void setSoundsMenu(QMenu* pMenu);

	/// @param text Empty if the sounds of the drums are the ones that the user has chosen
	void setDrumsWarning(const QString& text);

	/// Best thing to do now
	void setBest(bool bPlay, bool bNext);

	/// In the place of the result when there is none
	void setGoal(const QString& text);

	/// Exercises whose score is being drawn, or waits for it
	void setDrawnExercises(const std::set<int>& ids);
	void setSounds(const std::set<int>& ids);	///< See ExerciseTree::setSounds()

	/// @return false if the search hides this exercise
	bool isListed(int id) const;

	/// The tab of "My Scores" is displayed, or the one of the pack
	void showScores(bool state);
	bool isScores() const;
	void clearFilter();

	/// @param id ExerciseList::ROOT if there is none
	void setCurrentExercise(int id);

	/// The user writes the name of this folder
	void editName(int id);

	/// @param path Empty if the list has no file
	void setListFile(const QString& path, const QString& title, bool bModified);
	void setRecentLists(const QStringList& paths);

	/// @return Folder which is selected in the list which is displayed, or its first level
	int getSelectedFolder() const;

	/// The file of the current exercise has changed since it was drawn
	/// @param fileName Empty to hide the message
	void showSourceChanged(const QString& fileName);

	/// Best attempts, by id
	void setResults(const std::map<int, ExerciseTree::Result>& results);

	/// What was played of each exercise, by id. Before setResults()
	void setStats(const std::map<int, ExerciseTree::Stats>& stats);

	/// Some pads are used as buttons at the end of an exercise
	void setDrumCommands(bool state);
	bool isDrumCommands() const;

	/// The accents and the ghost notes must have the right force
	void setForceCheck(const ScoreMatcher::ForceCheck& check);
	ScoreMatcher::ForceCheck getForceCheck() const;

	/// The time allowed around each note is the one of the profile "Precision" of YARG
	void setPreciseTime(bool state);
	bool isPreciseTime() const;

	/// The music of the song is played with an exercise which comes from a song
	void setMusic(bool state);
	bool isMusic() const;

	/// In percent. The drums of the song have their own volume
	void setMusicVolume(int percent);
	int getMusicVolume() const;
	void setSongDrumsVolume(int percent);
	int getSongDrumsVolume() const;

	/// Key of the music of this song, in semitones from the original one
	void setMusicKey(int semitones);
	int getMusicKey() const;

	/// Key in which the song is written, MusicKey::UNKNOWN if the user has not told it
	void setSongKey(int key);
	int getSongKey() const;

	/// Bars of clicks between two repetitions
	void setGap(int barCount);
	int getGap() const {return _gap;}

	/**
	 * What can be heard with the exercise which is shown. Nothing is shown about the music if it does not come from a song.
	 * @param bSong The exercise comes from a song
	 * @param bFound The sound files of the song are found
	 * @param bDrums The drums have their own files
	 */
	void setMusicState(bool bSong, bool bFound, bool bDrums);

	/// For the same controls on the full screen
	struct MusicState
	{
		bool	bSong;			///< The exercise comes from a song: the controls are visible
		bool	bDrums;			///< The drums have their own volume
		bool	bCanChange;		///< The box can be checked
		bool	bVolumes;		///< The volumes can be changed
		QString	tip;			///< Of the box
	};
	MusicState getMusicState() const;

	/// What the drum kit can't do is not checked: the user is told
	/// @param bNoPedal No trigger is the hi-hat pedal
	/// @param bNoControl The hi-hat pedal has no midi controller
	/// @param bSkipped The exercise which is shown is about it: see setSkipped()
	/// @param limits Other sentences about the exercise which is shown
	void setKitLimits(bool bNoPedal, bool bNoControl, bool bSkipped, const QStringList& limits);

	/// Exercises of the pack that the drum kit can't play, see ExerciseList::isOutOfReach(). Before setResults()
	void setSkipped(const std::set<int>& ids);

	void setLiveColors(bool state);
	bool isLiveColors() const;

	/// The exercise starts again by itself at another tempo after each attempt, see Exercises::setTempoLadder()
	void setTempoLadder(bool state);
	bool isTempoLadder() const;

	/// Between two attempts of the tempo ladder: the button to play stops it
	void setChaining(bool state);
	void setRepeatCount(int count);	///< 0: until Stop
	void setTempo(int tempo);
	int getTempo() const;
	int getRepeatCount() const;

	/// @return Rich text, empty if there is no result
	QString getResultText() const;

	/// The assistant shows a score, or a score is drawn again
	/// @param message Empty if nothing is in progress
	void setProgress(const QString& message);

	/// Scores drawn in advance, with a progress bar. The other buttons can be used
	void showDrawing(const QString& text, int done, int count);

	/// @param bHide The text disappears after some seconds
	void showDrawingResult(const QString& text, bool bHide);
	void hideDrawing();

	virtual bool eventFilter(QObject* pObject, QEvent* pEvent);	///< The wheel never changes a value, and keys of the search

protected:
	void changeEvent(QEvent* pEvent) override;

public slots:
	/// Starts or stops the exercise
	void togglePlay();

	/// The bars which are chosen on the score, or all of them, again and again until Stop
	void playLoop();

private:
	QString getPlayText(bool bFollowing) const;
	void playAs(bool bFollowing);
	void updateDrums();
	void createPlayer(QVBoxLayout* pLayout);
	QToolButton* createSwitch(WrapLayout* pLayout, const char* szName, Icons::Type icon, const QString& text, QMenu* pMenu);
	void createSounds(WrapLayout* pLayout);
	void addPanel(QMenu* pMenu, QWidget* pPanel);
	void createResult(QVBoxLayout* pLayout);
	void createOptions(QMenu* pMenu);
	void updateResult();
	void updateName();
	void updateColors();
	void createList(QVBoxLayout* pLayout);
	ExerciseTree* createTree(const char* pName);
	ExerciseTree* getTree() const;		///< The one which is displayed
	ExerciseTree* findTree(int id) const;
	void updateTab();
	void createDescription(QVBoxLayout* pParentLayout);
	void createFilter(QVBoxLayout* pParentLayout);
	void updateFilter();
	void editDescription(bool state);
	void updateNeighbors();
	void updatePlay();
	void showListMenu(const QPoint& position);
	void updateDescriptionHeight();
	void onScoreChanged();
	void onStateChanged();
	void updateReport();

private:
	void updateForce();
	void updateMusic();

private:
	ExercisePlayer*	_pPlayer;
	QTabBar*		_pTabs;
	QWidget*		_pPack;				///< Name, menu and description of the pack
	QStackedWidget*	_pStack;
	ExerciseTree*	_pTree;				///< Pack
	ExerciseTree*	_pTreeScores;		///< "My Scores"
	QLabel*			_pLabelScores;		///< What "My Scores" is
	QLabel*			_pLabelList;
	QPushButton*	_pButtonList;
	QToolButton*	_pButtonFold;
	QWidget*		_pDescription;
	MarkdownView*	_pViewDescription;
	QPlainTextEdit*	_pEditDescription;	///< Markdown text
	QToolButton*	_pButtonEdit;
	QLineEdit*		_pEditSearch;
	QComboBox*		_pComboBoxState;
	QLabel*			_pLabelNoExercise;
	QMenu*			_pMenuRecent;
	QMenu*	_pMenuAddProvided;	///< Lists of eProDrums
	QAction*		_pActionRename;
	QAction*		_pActionRemove;
	QAction*		_pActionUndo;
	QAction*		_pActionRedo;
	QPushButton*	_pButtonPrevious;
	QPushButton*	_pButtonNext;
	QString			_previousName;
	QString			_nextName;
	QString			_playText;
	QString			_followText;
	QString			_loopText = tr("Play in a Loop");
	bool			_bFollowing;
	bool			_bPlayBest;
	bool			_bNextBest;
	QString			_goal;
	QString			_resultText;
	QWidget*		_pSourceChanged;
	QLabel*			_pLabelSourceChanged;
	int				_current;
	QLabel*			_pLabelProgress;
	QWidget*		_pDrawing;
	QLabel*			_pLabelDrawing;
	QProgressBar*	_pProgressDrawing;
	QPushButton*	_pButtonDrawing;
	QTimer			_timerDrawing;		///< Hides the result
	QSpinBox*		_pSpinBoxTempo;
	QPushButton*	_pButtonSlower;
	QPushButton*	_pButtonFaster;
	QSpinBox*		_pSpinBoxRepeat;
	QToolButton*	_pButtonLadder;
	bool			_bChaining;			///< See setChaining()
	QCheckBox*		_pCheckBoxColors;
	QCheckBox*		_pCheckBoxForce;
	QCheckBox*		_pCheckBoxPrecise;
	QToolButton*	_pButtonMusic;		///< Only with an exercise which comes from a song
	QLabel*			_pLabelMusic;
	QSlider*		_pSliderMusic;
	QLabel*			_pLabelSongDrums;
	QSlider*		_pSliderSongDrums;
	KeyControl*		_pKey;
	QComboBox*		_pComboBoxSongKey;
	int				_gap;
	bool			_bMusicFound;
	bool			_bSongDrums;
	QToolButton*	_pButtonDrums;		///< The notes of the score are heard
	QMenu*			_pMenuDrums;
	QSlider*		_pSliderDrums;
	QLabel*			_pLabelDrums;		///< See setDrumsWarning()
	QLabel*			_pLabelKitLimits;
	QSpinBox*		_pSpinBoxGhosts;
	QSpinBox*		_pSpinBoxAccents;
	QPushButton*	_pButtonLearnForce;
	QCheckBox*		_pCheckBoxCommands;
	QPushButton*	_pButtonPlay = nullptr;
	QPushButton*	_pButtonPlayMenu;	///< Beside it: here or in YARG
	QWidget*		_pName;				///< Name of the exercise, above its result
	QWidget*		_pResult;
	QLabel*			_pLabelResult;
	QToolButton*	_pButtonDetails;	///< Shows the result of each pad
	QToolButton*	_pButtonSave;
	QWidget*		_pDetails;
	QTableWidget*	_pTable;
	QPushButton*	_pButtonFind;
	bool			_bBusy;
};
