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
#include "ReportActions.h"
#include "Statistics.h"

#include <QtGui/QColor>
#include <QtWidgets/QFrame>

#include <vector>

class QBoxLayout;
class QGridLayout;
class QLabel;
class QToolButton;

/**
 * What the user has just played, under the score: result, errors, last attempts, and the next thing to do. It can be read from the drum kit.
 */
class ExerciseReportView : public QFrame
{
	Q_OBJECT

signals:
	void signalWork();		///< Only some bars
	void signalAgain();		///< The whole exercise
	void signalFaster();	///< Same thing, at ExerciseReport::fasterTempo
	void signalNext();
	void signalPrevious();
	void signalClosed();

public:
	/// Another exercise of the list, empty if there is none
	struct Neighbor
	{
		QString title;
		QString number;	///< In its folder: "3 / 7"
		QString state;	///< Tempos left
	};

	explicit ExerciseReportView(QWidget* pParent=nullptr);
	virtual ~ExerciseReportView();

	/// @param attempts Of this exercise, the oldest one first
	void showReport(const ExerciseReport& report, const std::vector<Statistics::Attempt>& attempts, const Neighbor& previous, const Neighbor& next);

	/// The exercise is not played yet
	void showReady(const QString& title, const ExerciseGoal& goal, const Neighbor& previous, const Neighbor& next);

	/// @return Tempos left after this one until the goal, empty if there is no goal
	static QString getTempoText(int tempo, const ExerciseGoal& goal);

	void setCommands(const ReportActions::Commands& commands);
	const ReportActions::Commands& getCommands() const {return _pActions->getCommands();}
	ReportActions* getActions() const {return _pActions;}

	/// Who has played, hidden by default. Its menu is filled by the owner of the view
	QToolButton* getPlayerButton() const {return _pButtonPlayer;}

	/// The Exercises tab is visible: it has the same buttons for the next exercise and to play again. They are only repeated here for the pads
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
	class TempoSteps;

	void updateButtons();
	void setSections(bool bPads, bool bBars, bool bAdvice);

private:
	ExerciseReport	_report;
	bool			_bReady;		///< See showReady()
	Neighbor		_previous;
	Neighbor		_next;
	bool			_bAttempts;
	bool			_bReached;		///< The goal, in one of the attempts
	bool			_bTab;			///< See setTab()
	int				_tabTempo;
	QString			_playText;
	QBoxLayout*		_pMain;			///< The result, then the actions: beside it or under it
	QBoxLayout*		_pVerdict;		///< Its text, then the tempos: beside it or under it
	TempoSteps*		_pTempoSteps;
	QToolButton*	_pButtonPlayer;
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
	ReportActions*	_pActions;
};
