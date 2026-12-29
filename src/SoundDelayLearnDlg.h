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
#include "SoundDelayLearner.h"

#include <QtCore/QString>
#include <QtCore/QTimer>
#include <QtWidgets/QDialog>

class LearnScore;
class MidiMessage;
class QLabel;
class QProgressBar;
class QPushButton;
class QwtPlot;
class QwtPlotCurve;

/**
 * The user plays one hit on each click of the metronome, at a slow tempo then at a fast one: the sound delay of the metronome is computed.
 * Everything can be done with the sticks in the hands, nothing is changed before a click on Apply.
 */
class SoundDelayLearnDlg : public QDialog
{
	Q_OBJECT

public:
	enum Step
	{
		STEP_READY,
		STEP_COUNT_SLOW,	///< Measure before the slow tempo
		STEP_SLOW,
		STEP_COUNT_FAST,	///< Measures before the fast tempo
		STEP_FAST,
		STEP_RESULT
	};

	static const int SLOW_TEMPO = 80;
	static const int FAST_TEMPO = 120;
	static const int BEAT_COUNT = LearnMetronome::BEAT_COUNT;
	static const int HIT_COUNT = SoundDelayLearner::BEAT_COUNT; ///< Of each tempo

	/**
	 * @param pMetronome Its tempo and its state are restored at the end
	 * @param current Sound delay in ms: it is only displayed, the clicks are given without it
	 */
	SoundDelayLearnDlg(Metronome* pMetronome, int current, QWidget* pParent);
	virtual ~SoundDelayLearnDlg();

	Step getStep() const {return _step;}
	const SoundDelayLearner::Result& getResult() const {return _result;}

public slots:
	/// Hits sent by the engine, on any pad
	void onHit(const MidiMessage& midiMessage);

	/// @param time Same clock as the hits, see MidiEngine::signalBeat
	void onBeat(int time, int type, int source);

private slots:
	void onStart();
	void onCountEnd();
	void onMetronomeRunning(bool state);

private:
	bool isCounting() const {return _step==STEP_COUNT_SLOW || _step==STEP_COUNT_FAST;}
	bool isPlaying() const {return _step==STEP_SLOW || _step==STEP_FAST;}
	SoundDelayLearner::Part getPart() const {return _step==STEP_COUNT_FAST || _step==STEP_FAST ? SoundDelayLearner::PART_FAST : SoundDelayLearner::PART_SLOW;}
	void setStep(Step step);
	void showInstructions();
	void showProgress();
	void showPoints();
	void showResult();

private:
	Metronome*					_pMetronome;
	LearnMetronome				_learnMetronome;

	const int					_current;
	Step						_step;
	int							_beat;		///< Beats since the beginning of the step
	bool						_bStopped;	///< The metronome stopped by itself: there is no click to follow
	SoundDelayLearner			_learner;
	SoundDelayLearner::Result	_result;
	QTimer						_startTimer;	///< Between the last click of a count and the next step

	QLabel*						_pLabelTitle;
	QLabel*						_pLabelText;
	QLabel*						_pLabelHint;
	LearnScore*					_pScore;
	QProgressBar*				_pProgress;
	QwtPlot*					_pPlot;
	QwtPlotCurve*				_pPoints[SoundDelayLearner::PART_COUNT];
	QwtPlotCurve*				_pAverages[SoundDelayLearner::PART_COUNT];
	QwtPlotCurve*				_pUnused;
	QPushButton*				_pButtonStart;
	QPushButton*				_pButtonApply;
};
