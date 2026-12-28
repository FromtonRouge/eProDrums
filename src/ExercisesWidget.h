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
#include "SettingsProposal.h"

#include <QtCore/QTimer>
#include <QtWidgets/QWidget>

#include <map>
#include <vector>

class QAction;
class QCheckBox;
class QGroupBox;
class QLabel;
class QMenu;
class QPlainTextEdit;
class QProgressBar;
class QPushButton;
class QSpinBox;
class QTableWidget;

/**
 * Tab of the exercises: list in folders, tempo, result, settings proposed for the last result, and connection of an assistant.
 */
class ExercisesWidget : public QWidget
{
	Q_OBJECT

signals:
	void signalExerciseChosen(int id);
	void signalOpen();
	void signalAddFiles(int folder);
	void signalFilesDropped(const QStringList& paths, int folder, int position);
	void signalAddFolder(int folder);
	void signalRenamed(int id, const QString& name);
	void signalMoved(const std::vector<int>& ids, int folder, int position);
	void signalRemove(const std::vector<int>& ids);
	void signalExpanded(int id, bool bExpanded);
	void signalDescriptionChanged(const QString& text);
	void signalDrawAgain(int id);
	void signalDrawFolder(int folder);	///< ExerciseList::ROOT for the whole list
	void signalCancelDrawing();
	void signalNewList();
	void signalOpenList();
	void signalOpenRecentList(const QString& path);
	void signalSaveList();
	void signalSaveListAs();
	void signalAddProvided(const QString& title);
	void signalOpenProvidedList(const QString& title);
	void signalPrint();
	void signalSave();
	void signalPlay(int tempo, int repeatCount);
	void signalTempoChanged(int tempo);
	void signalFindSettings();
	void signalProposal(bool bAccepted);
	void signalLiveColors(bool);
	void signalDrumCommands(bool);
	void signalAssistant(bool);
	void signalAssistantDirect(bool);

public:
	explicit ExercisesWidget(ExercisePlayer* pPlayer, QWidget* pParent=nullptr);
	virtual ~ExercisesWidget();

	void setList(const ExerciseList& list);
	void setDescription(const QString& text);

	/// @param id ExerciseList::ROOT if there is none
	void setCurrentExercise(int id);

	/// The user writes the name of this folder
	void editName(int id);

	/// @param path Empty if the list has no file
	void setListFile(const QString& path, const QString& title, bool bModified);
	void setRecentLists(const QStringList& paths);

	/// @return Folder which is selected, or the first level
	int getSelectedFolder() const;

	/// The file of the current exercise has changed since it was drawn
	/// @param fileName Empty to hide the message
	void showSourceChanged(const QString& fileName);

	/// Best attempts, by id
	void setResults(const std::map<int, ExerciseTree::Result>& results);

	/// Some pads are used as buttons at the end of an exercise
	void setDrumCommands(bool state);
	bool isDrumCommands() const;

	void setLiveColors(bool state);
	bool isLiveColors() const;
	void setRepeatCount(int count);	///< 0: until Stop
	void setTempo(int tempo);
	int getTempo() const;
	int getRepeatCount() const;

	/// @return Rich text, empty if there is no result
	QString getResultText() const;

	/// @param message Empty if nothing is in progress
	void setProgress(const QString& message);

	/// Scores drawn in advance, with a progress bar. The other buttons can be used
	void showDrawing(const QString& text, int done, int count);

	/// @param bHide The text disappears after some seconds
	void showDrawingResult(const QString& text, bool bHide);
	void hideDrawing();

	/// Replaces the previous one
	/// @param text Rich text
	/// @param bWait The buttons wait a little: a double click on the previous proposal must not accept this one
	void showProposal(const QString& title, const QString& text, bool bWait=false);
	void hideProposal();

	/// @param address Empty if the server is stopped
	void setAssistant(bool bEnabled, const QString& address);

	/// The assistant can change the settings without asking
	void setAssistantDirect(bool state);

	virtual bool eventFilter(QObject* pObject, QEvent* pEvent);	///< The wheel never changes a value

public slots:
	/// Starts or stops the exercise
	void togglePlay();

private:
	void createList();
	void showListMenu(const QPoint& position);
	void updateDescriptionHeight();
	void onScoreChanged();
	void onStateChanged();
	void updateReport();

private:
	ExercisePlayer*	_pPlayer;
	ExerciseTree*	_pTree;
	QLabel*			_pLabelList;
	QPushButton*	_pButtonFolder;
	QPushButton*	_pButtonList;
	QPlainTextEdit*	_pEditDescription;
	QMenu*			_pMenuRecent;
	QMenu*	_pMenuAddProvided;	///< Lists of eProDrums
	QAction*		_pActionRename;
	QAction*		_pActionRemove;
	QWidget*		_pSourceChanged;
	QLabel*			_pLabelSourceChanged;
	int				_current;
	QLabel*			_pLabelProgress;
	QWidget*		_pDrawing;
	QLabel*			_pLabelDrawing;
	QProgressBar*	_pProgressDrawing;
	QPushButton*	_pButtonDrawing;
	QTimer			_timerDrawing;		///< Hides the result
	QPushButton*	_pButtonPrint;
	QSpinBox*		_pSpinBoxTempo;
	QSpinBox*		_pSpinBoxRepeat;
	QCheckBox*		_pCheckBoxColors;
	QCheckBox*		_pCheckBoxCommands;
	QPushButton*	_pButtonPlay;
	QLabel*			_pLabelResult;
	QTableWidget*	_pTable;
	QPushButton*	_pButtonFind;
	QPushButton*	_pButtonSave;
	QGroupBox*		_pGroupProposal;
	QLabel*			_pLabelProposal;
	QCheckBox*		_pCheckBoxAssistant;
	QCheckBox*		_pCheckBoxDirect;
	QLabel*			_pLabelAddress;
	QPushButton*	_pButtonCopy;
	bool			_bBusy;
};
