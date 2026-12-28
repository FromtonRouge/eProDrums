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

#include "FlamLearner.h"
#include "LearnMetronome.h"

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
 * The user plays flams with the metronome, then a roll: the settings of the flams are computed.
 * Everything can be done with the sticks in the hands, nothing is changed before a click on Apply.
 */
class FlamLearnDlg : public QDialog
{
	Q_OBJECT

public:
	enum Step
	{
		STEP_READY,
		STEP_COUNT_FLAMS,	///< Measure before the flams
		STEP_FLAMS,
		STEP_COUNT_ROLL,	///< Measures before the roll
		STEP_ROLL,
		STEP_RESULT
	};

	static constexpr int FLAM_COUNT = 12;
	static constexpr int ROLL_COUNT = 32;
	static const int BEAT_COUNT = LearnMetronome::BEAT_COUNT;

	/**
	 * @param pMetronome Its tempo and its state are restored at the end
	 * @param color Color of the pad
	 * @param roll Current value of "Cancel in a roll"
	 */
	FlamLearnDlg(Metronome* pMetronome, int padType, const QString& padName, const QColor& color, int roll, QWidget* pParent);
	virtual ~FlamLearnDlg();

	Step getStep() const {return _step;}
	const FlamLearner::Result& getResult() const {return _result;}

public slots:
	/// Hits sent and ignored by the engine
	void onHit(const MidiMessage& midiMessage);

	/// @param time Same clock as the hits, see MidiEngine::signalBeat
	void onBeat(int time, int type, int source);

private slots:
	void onStart();
	void onNext();
	void onSilence();
	void onCountEnd();
	void onMetronomeRunning(bool state);

private:
	void setStep(Step step);
	void showInstructions();
	void showProgress();
	void showPoints();
	void showResult();

private:
	Metronome*			_pMetronome;
	LearnMetronome		_learnMetronome;

	const int			_padType;
	const QString		_padName;
	const int			_currentRoll;
	Step				_step;
	int					_beat;				///< Beats since the beginning of the step
	int					_lastTime;			///< Of the last hit
	QString				_otherPad;			///< Last pad hit by mistake
	FlamLearner			_learner;
	FlamLearner::Result	_result;
	QTimer				_silenceTimer;		///< Nothing is played anymore
	QTimer				_startTimer;		///< Between the last click of a count and the next step

	QLabel*				_pLabelTitle;
	QLabel*				_pLabelText;
	QLabel*				_pLabelHint;
	LearnScore*			_pScore;
	QProgressBar*		_pProgress;
	QDoubleSpinBox*		_pSpinBoxTempo;
	QwtPlot*			_pPlot;
	QwtPlotShapeItem*	_pZone;
	QwtPlotCurve*		_pFlams;
	QwtPlotCurve*		_pRoll;
	QPushButton*		_pButtonStart;
	QPushButton*		_pButtonNext;
	QPushButton*		_pButtonApply;
};
