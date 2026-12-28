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

#include <QtWidgets/QWidget>

class ExercisePlayer;
class ExercisesWidget;
class QLabel;
class QPushButton;
class QSpinBox;
class QVBoxLayout;
class ScoreView;

/**
 * The score on the whole screen, to read it from the drum kit. The view comes from the main window and goes back to it.
 */
class ScoreWindow : public QWidget
{
	Q_OBJECT

signals:
	/// The user wants to go back to the main window
	void signalLeft();

public:
	/// @param pWidget Tab of the exercises: it has the same buttons
	ScoreWindow(ExercisePlayer* pPlayer, ExercisesWidget* pWidget, QWidget* pParent);
	virtual ~ScoreWindow();

	/// On the screen of the main window
	void open(ScoreView* pView);

protected:
	virtual void closeEvent(QCloseEvent* pEvent);

private:
	void updateControls();

private:
	ExercisePlayer*		_pPlayer;
	ExercisesWidget*	_pWidget;
	QVBoxLayout*		_pLayout;
	QPushButton*		_pButtonPlay;
	QPushButton*		_pButtonPrevious;
	QPushButton*		_pButtonNext;
	QSpinBox*			_pSpinBoxTempo;
	QLabel*				_pLabelTitle;
	QLabel*				_pLabelResult;
};
