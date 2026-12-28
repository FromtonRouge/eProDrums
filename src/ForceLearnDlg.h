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

#include "ForceLearner.h"
#include "LearnMetronome.h"

#include <QtCore/QString>
#include <QtCore/QTimer>
#include <QtWidgets/QDialog>

class LearnScore;
class MidiMessage;
class QDoubleSpinBox;
class QLabel;
class QProgressBar;
class QPushButton;
class QwtPlot;
class QwtPlotCurve;

/**
 * The user plays accents, then ghost notes on the snare with the metronome: the values which check them in the exercises are computed.
 * Everything can be done with the sticks in the hands, nothing is changed before a click on Apply.
 */
class ForceLearnDlg : public QDialog
{
	Q_OBJECT

public:
	enum Step
	{
		STEP_READY,
		STEP_COUNT_ACCENTS,	///< Measure before the accents
		STEP_ACCENTS,
		STEP_COUNT_GHOSTS,	///< Measures before the ghost notes
		STEP_GHOSTS,
		STEP_RESULT
	};

	static constexpr int HIT_COUNT = 32; ///< Of each part, on the beats and between them
	static const int BEAT_COUNT = LearnMetronome::BEAT_COUNT;

	/**
	 * @param pMetronome Its tempo and its state are restored at the end
	 * @param current The values which are not found are kept
	 */
	ForceLearnDlg(Metronome* pMetronome, const ScoreMatcher::ForceCheck& current, QWidget* pParent);
	virtual ~ForceLearnDlg();

	Step getStep() const {return _step;}
	const ForceLearner::Result& getResult() const {return _result;}

public slots:
	/// Hits sent and ignored by the engine
	void onHit(const MidiMessage& midiMessage);

	/// @param time Same clock as the hits, see MidiEngine::signalBeat
	void onBeat(int time, int type, int source);

private slots:
	void onStart();
	void onNext();
	void onCountEnd();
	void onMetronomeRunning(bool state);

private:
	bool isCounting() const {return _step==STEP_COUNT_ACCENTS || _step==STEP_COUNT_GHOSTS;}
	bool isPlaying() const {return _step==STEP_ACCENTS || _step==STEP_GHOSTS;}
	void setStep(Step step);
	void showInstructions();
	void showProgress();
	void showPoints();
	void showResult();

private:
	Metronome*				_pMetronome;
	LearnMetronome			_learnMetronome;

	const ScoreMatcher::ForceCheck _current;
	Step					_step;
	int						_beat;			///< Beats since the beginning of the step
	int						_lastTime;		///< Of the last hit
	int						_removedCount;	///< Ghost notes removed by the settings of the pad
	QString					_otherPad;		///< Last pad hit by mistake
	ForceLearner			_learner;
	ForceLearner::Result	_result;
	QTimer					_startTimer;	///< Between the last click of a count and the next step

	QLabel*					_pLabelTitle;
	QLabel*					_pLabelText;
	QLabel*					_pLabelHint;
	LearnScore*				_pScore;
	QProgressBar*			_pProgress;
	QDoubleSpinBox*			_pSpinBoxTempo;
	QwtPlot*				_pPlot;
	QwtPlotCurve*			_pNormals;
	QwtPlotCurve*			_pAccents;
	QwtPlotCurve*			_pGhosts;
	QwtPlotCurve*			_pAccentLimit;
	QwtPlotCurve*			_pGhostLimit;
	QPushButton*			_pButtonStart;
	QPushButton*			_pButtonNext;
	QPushButton*			_pButtonApply;
};
