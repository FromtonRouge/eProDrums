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

#include "HiHatLearner.h"
#include "LearnMetronome.h"
#include "Slot.h"

#include <QtCore/QString>
#include <QtCore/QTimer>
#include <QtWidgets/QDialog>

#include <memory>
#include <vector>

class LearnScore;
class MidiMessage;
class QCheckBox;
class QDoubleSpinBox;
class QLabel;
class QProgressBar;
class QPushButton;
class QwtPlot;
class QwtPlotCurve;
class QwtPlotMarker;
class QwtPlotShapeItem;

/**
 * The user plays the hi-hat with the metronome, closed, then open, then both: the settings of the pedal are computed.
 * Everything can be done with the sticks in the hands, nothing is changed before a click on Apply.
 */
class HiHatLearnDlg : public QDialog
{
	Q_OBJECT

public:
	enum Step
	{
		STEP_READY,
		STEP_COUNT_CLOSED,
		STEP_CLOSED,
		STEP_COUNT_OPEN,
		STEP_OPEN,
		STEP_COUNT_RHYTHM,
		STEP_RHYTHM,
		STEP_RESULT
	};

	static constexpr int STILL_COUNT = 8;	///< Closed hits, then open hits
	static constexpr int MEASURE_COUNT = 8;
	static constexpr int MIN_MEASURES = 4;	///< Enough for a result
	static constexpr int BEAT_COUNT = LearnMetronome::BEAT_COUNT;

	/**
	 * @param pSlot Its detections are used, it is not changed
	 * @param pMetronome Its tempo and its state are restored at the end
	 * @param position Current position of the pedal: a still pedal sends nothing
	 * @param bOtherSlots The settings can also be used in other slots
	 */
	HiHatLearnDlg(const Slot::Ptr& pSlot, Metronome* pMetronome, int position, bool bOtherSlots, QWidget* pParent);
	virtual ~HiHatLearnDlg();

	Step getStep() const {return _step;}
	const HiHatLearner::Result& getResult() const {return _result;}

	/// To compute the settings of the other slots
	const HiHatLearner& getLearner() const {return *_pLearner;}
	bool isForAllSlots() const;

public slots:
	/// Messages sent and hits ignored by the engine, the pedal included
	void onMessage(const MidiMessage& midiMessage);

	/// @param time Same clock as the hits, see MidiEngine::signalBeat
	void onBeat(int time, int type, int source);

private slots:
	void onStart();
	void onCountEnd();
	void onMeasureEnd();
	void onMetronomeRunning(bool state);

private:
	static bool isCount(Step step) {return step==STEP_COUNT_CLOSED || step==STEP_COUNT_OPEN || step==STEP_COUNT_RHYTHM;}
	void setStep(Step step);
	int getRestMeasures() const;
	void onHit(int time, int velocity);
	void showInstructions();
	void showProgress();
	void showPedal();
	void showResult();
	void updateApply();

	/// Position of the pedal in a measure, begin is the time of its first beat
	QwtPlotCurve* createPedalCurve(int begin, double beatLength, int end);
	void clearPedalCurves();

private:
	const Slot::Ptr				_pSlot;
	Metronome*					_pMetronome;
	LearnMetronome				_learnMetronome;
	std::unique_ptr<HiHatLearner> _pLearner;
	HiHatLearner::Result		_result;
	Step						_step;
	int							_position;		///< Last one of the pedal
	int							_measure;		///< Since the beginning of the step, 0 before the first one
	int							_beat;			///< In the measure
	int							_lastTime;		///< Of the last hit
	std::vector<int>			_beats;			///< Times of the current measure
	std::vector<std::vector<int>> _measures;	///< Beats of the accepted measures
	QString						_hint;
	QTimer						_startTimer;	///< Between the last click of a count and the next step
	QTimer						_measureTimer;	///< The last hit of the measure can be late
	QTimer						_displayTimer;

	QLabel*						_pLabelTitle;
	QLabel*						_pLabelText;
	QLabel*						_pLabelHint;
	LearnScore*					_pScore;
	QProgressBar*				_pProgress;
	QCheckBox*					_pCheckBoxAllSlots;
	QDoubleSpinBox*				_pSpinBoxTempo;
	QwtPlot*					_pPlot;
	QwtPlotShapeItem*			_pSecured;
	QwtPlotMarker*				_pControl;
	std::vector<QwtPlotCurve*>	_pedalCurves;	///< One per measure
	QwtPlotCurve*				_pClosedHits;
	QwtPlotCurve*				_pOpenHits;
	QwtPlotCurve*				_pWrongHits;
	QPushButton*				_pButtonStart;
	QPushButton*				_pButtonNext;
	QPushButton*				_pButtonApply;
};
