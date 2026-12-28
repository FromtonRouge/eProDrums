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

#include "ExerciseReport.h"
#include "Statistics.h"

#include <QtGui/QColor>
#include <QtWidgets/QFrame>

#include <vector>

class QGridLayout;
class QLabel;
class QPushButton;

/**
 * What the user has just played, under the score: result, errors, last attempts, and the next thing to do. It can be read from the drum kit.
 */
class ExerciseReportView : public QFrame
{
	Q_OBJECT

signals:
	void signalWork();		///< Only some bars
	void signalAgain();		///< The whole exercise
	void signalNext();
	void signalClosed();

public:
	/// Pads which can be hit instead of a click on the buttons, empty: only the mouse
	struct Commands
	{
		QString	work;
		QString	again;
		QString	next;
	};

	explicit ExerciseReportView(QWidget* pParent=nullptr);
	virtual ~ExerciseReportView();

	/// @param attempts Of this exercise, the oldest one first
	/// @param nextTitle Next exercise of the list, empty if there is none
	void showReport(const ExerciseReport& report, const std::vector<Statistics::Attempt>& attempts, const QString& nextTitle);

	/// The exercise is not played yet
	void showReady(const QString& title, const ExerciseGoal& goal, const QString& nextTitle);

	void setCommands(const Commands& commands);
	const Commands& getCommands() const {return _commands;}

	/// The Exercises tab is visible: it has the same buttons for the next exercise and to play again
	/// @param tempo Chosen in the tab: to play again at this tempo, the button of the tab is enough
	void setTab(bool bVisible, int tempo);

	/// @param text Of the button to play when the user has chosen some bars, empty for the whole exercise
	void setPlayText(const QString& text);

	/// @return false if this button is only in the tab
	bool isAgainVisible() const;

	/// Only the most useful things if the place is small
	/// @return Height
	int updateHeight(int width, int maxHeight);

	const ExerciseReport& getReport() const {return _report;}

	static QColor getColor(ExerciseReport::Grade grade);
	static QPixmap createIcon(ExerciseReport::Grade grade, int size, double ratio);

protected:
	virtual void changeEvent(QEvent* pEvent);	///< The size of the font changes on the full screen

private:
	class BarStrip;
	class AttemptChart;

	void updateButtons();
	void setSections(bool bPads, bool bBars, bool bAdvice);

private:
	ExerciseReport	_report;
	bool			_bReady;		///< See showReady()
	QString			_nextTitle;
	Commands		_commands;
	bool			_bTab;			///< See setTab()
	int				_tabTempo;
	QString			_playText;
	QLabel*			_pLabelPercent;
	QLabel*			_pLabelVerdict;
	QLabel*			_pLabelText;
	QWidget*		_pBars;			///< Section
	BarStrip*		_pBarStrip;
	QWidget*		_pDetails;		///< Section
	QGridLayout*	_pPads;
	QLabel*			_pLabelErrors;
	QWidget*		_pAttempts;
	AttemptChart*	_pAttemptChart;
	QLabel*			_pLabelAdvice;
	QPushButton*	_pButtonWork;
	QPushButton*	_pButtonAgain;
	QPushButton*	_pButtonNext;
};
