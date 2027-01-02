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

#include "Songs.h"
#include "YargExercise.h"

#include <QtWidgets/QDialog>

#include <map>
#include <vector>

class QCheckBox;
class QComboBox;
class QFrame;
class QLabel;
class QLineEdit;
class QListWidget;
class QPushButton;
class QRadioButton;
class QSpinBox;
class QTabWidget;
class QVBoxLayout;
class SoundPlayer;
class YargExercisesPage;
class YargTimelineView;

/**
 * To write an exercise that the user plays in YARG, and to manage the ones which are already written.
 */
class YargExerciseDlg : public QDialog
{
	Q_OBJECT

public:
	YargExerciseDlg(Songs* pSongs, QWidget* pParent);
	virtual ~YargExerciseDlg();

	/// A new exercise with what the user misses the most in their songs
	void prepare();

	/// A new exercise with exercises and folders of the list: what the user misses is only proposed
	void setExercises(const std::vector<int>& ids);

	/// The exercise is written again in its folder
	void edit(const YargExercise::Info& info);

	/// A new exercise with a recipe which is already known. @param text Where it comes from, for the user
	void setRecipe(const YargExercise::Recipe& recipe, const QString& text);

	/// The tab of the exercises which are already written
	void showManager();

	/// With the values of the window
	YargExercise::Recipe getRecipe() const;

	/// As the user does with the mouse. @param to Index after the move
	void movePart(int from, int to);

	/// See Songs::setExerciseSounds()
	void setSounds(const QString& sounds);

	bool isBusy() const {return _bWriting || _pendingCount>0 || !_bSoundsLoaded;}

private:
	enum Tab
	{
		TAB_NEW,
		TAB_MANAGER
	};

	enum Sounds
	{
		SOUNDS_YARG,
		SOUNDS_SIMPLE,
		SOUNDS_USER,
		SOUNDS_PLUGIN ///< Only if a plugin is chosen
	};

	QWidget* createPartsGroup();
	QWidget* createPlayGroup();
	QWidget* createYargGroup();
	void setContext(const QString& text);
	void reset(const YargExercise::Recipe& recipe);
	void addProposals(const Songs::ExerciseProposal& proposal, bool bInExercise);
	void addExercises(const std::vector<int>& ids);
	void chooseExercises();
	void addOther(size_t index);
	void removePart(size_t index);
	void createOtherFills();
	void readOrder();
	void updateParts();
	void updateOthers();
	void updateSummary();
	void updateWidgets();
	void loadSounds();
	void chooseSounds(bool bFolder);
	void listen();
	void fit();
	void showScore(const YargExercise::Recipe& recipe);
	void write();
	void writeNext();
	bool hasPart(const QString& key) const;

private:
	Songs*						_pSongs;
	YargExercise::Recipe		_recipe;		///< The parts, the other values are in the widgets
	std::vector<YargExercise::Part> _others;	///< Proposed, but not in the exercise
	QString						_replaced;		///< Folder of the exercise which is written again
	bool						_bFromList;		///< The parts come from the list of exercises
	int							_pendingCount;	///< Scores of the list which are not drawn yet
	QStringList					_problems;		///< Exercises and songs which can not be read
	int							_minTempo;		///< Of the songs of the user, 0 if it is not known
	int							_maxTempo;
	QString						_tempoHint;
	int							_fillNumber;	///< Of the last fill
	bool						_bUpdating;
	bool						_bWriting;
	bool						_bDrawing;		///< The score of the exercise
	bool						_bSoundsLoaded;
	int							_soundsRun;
	Songs::ExerciseSounds		_sounds;
	SoundPlayer*				_pPlayer;
	std::vector<YargExercise::Recipe> _queue;	///< To write
	QStringList					_written;		///< Titles
	std::map<QString, QString>	_directories;	///< Of the exercises written one for each part, by key of the part
	QString						_directory;		///< Of the last exercise written

	QTabWidget*			_pTabs;
	YargExercisesPage*	_pManager;
	QLabel*				_pLabelContext;
	QRadioButton*		_pRadioOne;
	QRadioButton*		_pRadioSeparate;
	QListWidget*		_pListParts;
	QLabel*				_pLabelNoPart;
	QWidget*			_pOthers;
	QVBoxLayout*		_pLayoutOthers;
	QComboBox*			_pComboLink;
	QComboBox*			_pComboLinkBars;
	QLabel*				_pLabelLink;
	QSpinBox*			_pSpinRepeat;
	QCheckBox*			_pCheckRandom;
	QSpinBox*			_pSpinRandom;
	QCheckBox*			_pCheckSolos;
	QCheckBox*			_pCheckFaster;
	QSpinBox*			_pSpinFaster;
	QLabel*				_pLabelFaster;
	QCheckBox*			_pCheckListen;
	QLineEdit*			_pEditTitle;
	QSpinBox*			_pSpinTempo;
	QLabel*				_pLabelTempo;
	QComboBox*			_pComboSounds;
	QPushButton*		_pButtonListen;
	QLabel*				_pLabelSounds;
	QFrame*				_pFrameSounds;
	QLabel*				_pLabelWarning;
	QPushButton*		_pButtonShowYarg;
	QPushButton*		_pButtonUseMine;
	QPushButton*		_pButtonKeepSimple;
	QPushButton*		_pButtonFill;
	QLineEdit*			_pEditDirectory;
	QLabel*				_pLabelDirectory;
	QLabel*				_pLabelSummary;
	QSpinBox*			_pSpinFit;
	QPushButton*		_pButtonFit;
	YargTimelineView*	_pTimeline;
	QLabel*				_pLabelLegend;
	QLabel*				_pLabelState;
	QPushButton*		_pButtonScore;
	QPushButton*		_pButtonWrite;
	QPushButton*		_pButtonOpen;
};
