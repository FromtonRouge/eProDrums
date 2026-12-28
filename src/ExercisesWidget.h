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
#include "SettingsProposal.h"

#include <QtWidgets/QWidget>

class QCheckBox;
class QGroupBox;
class QLabel;
class QListWidget;
class QPushButton;
class QSpinBox;
class QTableWidget;

/**
 * Tab of the exercises: list, tempo, result, settings proposed for the last result, and connection of an assistant.
 */
class ExercisesWidget : public QWidget
{
	Q_OBJECT

signals:
	void signalExerciseChosen(int index);
	void signalOpen();
	void signalPrint();
	void signalSave();
	void signalPlay(int tempo, int repeatCount);
	void signalTempoChanged(int tempo);
	void signalFindSettings();
	void signalProposal(bool bAccepted);
	void signalLiveColors(bool);
	void signalAssistant(bool);
	void signalAssistantDirect(bool);

public:
	explicit ExercisesWidget(ExercisePlayer* pPlayer, QWidget* pParent=nullptr);
	virtual ~ExercisesWidget();

	/// The first ones are provided by eProDrums
	void setExercises(const QStringList& names, int providedCount);
	void setCurrentExercise(int index);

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
	void onScoreChanged();
	void onStateChanged();
	void updateReport();

private:
	ExercisePlayer*	_pPlayer;
	QListWidget*	_pList;
	QLabel*			_pLabelProgress;
	QPushButton*	_pButtonPrint;
	QSpinBox*		_pSpinBoxTempo;
	QSpinBox*		_pSpinBoxRepeat;
	QCheckBox*		_pCheckBoxColors;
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
