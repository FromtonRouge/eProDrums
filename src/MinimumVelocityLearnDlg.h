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

#include "LearnMetronome.h"
#include "Metronome.h"
#include "MinimumVelocityLearner.h"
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
 * The user plays normal hits on the beats of the metronome and very soft ones between them, then everything but this trigger: its minimum velocity is computed.
 * Everything can be done with the sticks in the hands, nothing is changed before a click on Apply.
 */
class MinimumVelocityLearnDlg : public QDialog
{
	Q_OBJECT

public:
	enum Step
	{
		STEP_READY,
		STEP_COUNT_HITS,	///< Measure before the hits
		STEP_HITS,
		STEP_COUNT_OTHERS,	///< Two measures to read the text, the hits are ignored
		STEP_OTHERS,		///< The trigger is not played
		STEP_RESULT
	};

	static const int HIT_COUNT = 16;		///< Half of them are soft
	static const int OTHER_BEATS = 12;
	static const int BEAT_COUNT = LearnMetronome::BEAT_COUNT;

	/**
	 * @param trigger Index in the list
	 * @param color Color of its pad
	 * @param pMetronome Its tempo and its state are restored at the end. Without it, or without its sound, the user plays without the clicks
	 */
	MinimumVelocityLearnDlg(const Trigger::List& triggers, int trigger, const QColor& color, Metronome* pMetronome, QWidget* pParent);
	virtual ~MinimumVelocityLearnDlg();

	Step getStep() const {return _step;}
	const MinimumVelocityLearner::Result& getResult() const {return _result;}

public slots:
	/// Hits of the drum kit, before any processing
	void onMidiIn(const MidiMessage& midiMessage);

	/// @param time Same clock as the hits, see MidiEngine::signalBeat
	void onBeat(int time, int type, int source);

private slots:
	void onStart();
	void onNext();
	void onSilence();
	void onTick();
	void onCountEnd();
	void onMetronomeRunning(bool state);

private:
	void setStep(Step step);
	void showInstructions();
	void showProgress();
	void showPoints();
	void showResult();

private:
	Metronome*						_pMetronome;
	LearnMetronome					_learnMetronome;
	bool							_bClicks;		///< The metronome tells when to hit
	const Trigger::List				_triggers;
	const int						_trigger;
	const QString					_name;
	const bool						_bFoot;
	Step							_step;
	int								_beat;			///< Beats or seconds since the beginning of the step
	int								_lastTime;		///< Of the last hit of the trigger, -1 if there is none
	int								_otherCount;	///< Hits of the other triggers in STEP_OTHERS
	QString							_otherTrigger;	///< Last trigger hit by mistake
	bool							_bPlayed;		///< The trigger was hit by mistake in STEP_OTHERS
	MinimumVelocityLearner			_learner;
	MinimumVelocityLearner::Result	_result;
	QTimer							_silenceTimer;	///< The last group of hits is finished
	QTimer							_secondTimer;	///< Instead of the clicks
	QTimer							_startTimer;	///< Between the last click of a count and the next step

	QLabel*							_pLabelTitle;
	QLabel*							_pLabelText;
	QLabel*							_pLabelHint;
	LearnScore*						_pScore;
	QProgressBar*					_pProgress;
	QDoubleSpinBox*					_pSpinBoxTempo;
	QwtPlot*						_pPlot;
	QwtPlotShapeItem*				_pZone;
	QwtPlotCurve*					_pReal;
	QwtPlotCurve*					_pFalse;
	QPushButton*					_pButtonStart;
	QPushButton*					_pButtonNext;
	QPushButton*					_pButtonApply;
};
