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

#include <QtCore/QPoint>
#include <QtCore/QPointer>
#include <QtCore/QTimer>
#include <QtWidgets/QWidget>

class ExercisePlayer;
class ExercisesWidget;
class KeyControl;
class QCheckBox;
class QFrame;
class QLabel;
class QPushButton;
class QSlider;
class QSpinBox;
class QVBoxLayout;
class ScoreView;

/**
 * The score on the whole screen, to read it from the drum kit. The view comes from the main window and goes back to it.
 * The buttons are over the score, only when the mouse moves.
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

	/// Time without a move of the mouse before the buttons disappear, in ms
	static const int BAR_TIME = 2000;

	virtual bool eventFilter(QObject* pObject, QEvent* pEvent);

protected:
	virtual void closeEvent(QCloseEvent* pEvent);
	virtual void hideEvent(QHideEvent* pEvent);
	virtual void resizeEvent(QResizeEvent* pEvent);

private:
	void updateControls();
	void updateMusic();
	void placeBar();
	void showBar();
	void hideBar();
	void onBarTimeout();

private:
	ExercisePlayer*		_pPlayer;
	ExercisesWidget*	_pWidget;
	QPointer<ScoreView>	_pView;			///< Null if the window is not visible
	QVBoxLayout*		_pLayout;
	QFrame*				_pBar;
	QTimer				_timerBar;
	QPoint				_mouse;			///< On the screen
	QPushButton*		_pButtonPlay;
	QPushButton*		_pButtonPlayMenu;
	QPushButton*		_pButtonPrevious;
	QPushButton*		_pButtonNext;
	QSpinBox*			_pSpinBoxTempo;
	QPushButton*			_pButtonSlower;
	QPushButton*			_pButtonFaster;
	QWidget*			_pMusic;		///< Same volumes as in the tab, only with an exercise which comes from a song
	QCheckBox*			_pCheckBoxMusic;
	QSlider*			_pSliderMusic;
	QLabel*				_pLabelDrums;
	QSlider*			_pSliderDrums;
	KeyControl*			_pKey;
	QLabel*				_pLabelTitle;
	QLabel*				_pLabelResult;
};
