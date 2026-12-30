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

#include "DoubleHitLearner.h"
#include "LearnMetronome.h"
#include "Trigger.h"

#include <QtCore/QString>
#include <QtCore/QTimer>
#include <QtGui/QColor>
#include <QtWidgets/QDialog>

class LearnScore;
class MidiMessage;
class QDoubleSpinBox;
class QLabel;
class QProgressBar;
class QPushButton;
class QwtPlot;
class QwtPlotCurve;
class QwtPlotShapeItem;

/**
 * The user plays a strong hit on each beat of the metronome, then a roll (some double strokes with the foot): the correction of the double hits of the trigger is computed.
 * Everything can be done with the sticks in the hands, nothing is changed before a click on Apply.
 */
class DoubleHitLearnDlg : public QDialog
{
	Q_OBJECT

public:
	enum Step
	{
		STEP_READY,
		STEP_COUNT_HITS,	///< Measure before the hits
		STEP_HITS,
		STEP_COUNT_ROLL,	///< Time to read the text before the roll, the hits are ignored
		STEP_ROLL,
		STEP_RESULT
	};

	static const int HIT_COUNT = 12;
	static const int ROLL_COUNT = 32;
	static const int DOUBLE_COUNT = 16; ///< Hits of the double strokes, instead of the roll

	static const int BEAT_COUNT = LearnMetronome::BEAT_COUNT;

	/**
	 * @param trigger Index in the list
	 * @param color Color of its pad
	 * @param pMetronome Its tempo and its state are restored at the end. Without it, or without its sound, the window tells when to hit
	 */
	DoubleHitLearnDlg(const Trigger::List& triggers, int trigger, const QColor& color, Metronome* pMetronome, QWidget* pParent);
	virtual ~DoubleHitLearnDlg();

	Step getStep() const {return _step;}
	const DoubleHitLearner::Result& getResult() const {return _result;}

public slots:
	/// Hits of the drum kit, before any processing
	void onMidiIn(const MidiMessage& midiMessage);

	/// @param time Same clock as the hits, see MidiEngine::signalBeat
	void onBeat(int time, int type, int source);

private slots:
	void onStart();
	void onNext();
	void onSilence();
	void onCount();
	void onCountEnd();
	void onMetronomeRunning(bool state);

private:
	int getRollCount() const {return _bFoot ? DOUBLE_COUNT : ROLL_COUNT;}

	/// @return index of the trigger of a note, like the engine: the first one. -1 if there is none
	int findTrigger(int note) const;
	void setStep(Step step);
	void stopUsingClicks();
	void showInstructions();
	void showProgress();
	void showPoints();
	void showResult();

private:
	Metronome*					_pMetronome;
	LearnMetronome				_learnMetronome;
	bool						_bClicks;		///< The metronome tells when to hit
	const Trigger::List			_triggers;
	const int					_trigger;
	const QString				_name;
	const bool					_bFoot;			///< Played with the foot: double strokes instead of a roll
	Step						_step;
	int							_beat;			///< Beats since the beginning of the hits
	int							_count;			///< Beats or seconds before the hits or the roll, more than BEAT_COUNT if it is not started
	int							_lastTime;		///< Of the last hit of the trigger, -1 if there is none
	bool						_bWaiting;		///< The pad still vibrates
	bool						_bSoft;			///< The hits are not strong enough
	QString						_otherTrigger;	///< Last trigger hit by mistake
	DoubleHitLearner			_learner;
	DoubleHitLearner::Result	_result;
	QTimer						_silenceTimer;	///< Nothing is played anymore
	QTimer						_countTimer;
	QTimer						_startTimer;	///< Between the last click of a count and the next step

	QLabel*						_pLabelTitle;
	QLabel*						_pLabelText;
	QLabel*						_pLabelHint;
	LearnScore*					_pScore;
	QProgressBar*				_pProgress;
	QLabel*						_pLabelTempo;
	QDoubleSpinBox*				_pSpinBoxTempo;
	QwtPlot*					_pPlot;
	QwtPlotShapeItem*			_pZone;
	QwtPlotCurve*				_pFalse;
	QwtPlotCurve*				_pRoll;
	QPushButton*				_pButtonStart;
	QPushButton*				_pButtonNext;
	QPushButton*				_pButtonApply;
};
