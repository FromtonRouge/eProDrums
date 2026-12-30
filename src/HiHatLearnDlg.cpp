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
#include "HiHatLearnDlg.h"
#include "EProPlot.h"
#include "HiHatPedalElement.h"
#include "Icons.h"
#include "LearnScore.h"
#include "MidiMessage.h"
#include "MidiSession.h"
#include "PadLabel.h"

#include <qwt_legend.h>
#include <qwt_plot.h>
#include <qwt_plot_curve.h>
#include <qwt_plot_grid.h>
#include <qwt_plot_marker.h>
#include <qwt_plot_shapeitem.h>
#include <qwt_symbol.h>
#include <qwt_text.h>

#include <QtGui/QPainterPath>
#include <QtWidgets/QApplication>
#include <QtWidgets/QCheckBox>
#include <QtWidgets/QDoubleSpinBox>
#include <QtWidgets/QHBoxLayout>
#include <QtWidgets/QLabel>
#include <QtWidgets/QProgressBar>
#include <QtWidgets/QPushButton>
#include <QtWidgets/QVBoxLayout>

#include <algorithm>
#include <cmath>

namespace
{
	const double DEFAULT_TEMPO(120);
	const int PEDAL_CC(4);				// Same number for all the drum kits after the engine
	const int START_TIME(2000);			// ms before the first count, to take the sticks
	const int REST_TIME(4000);			// ms before the other ones, to read the text and to move the foot
	const int MIN_INTERVAL(150);		// ms between two hits, a double hit is counted once
	const int DISPLAY_PERIOD(50);		// ms
	const double MEASURE_END(0.75);		// Beats after the last one: the next measure is not begun
	const double FIRST_BEAT(0.5);		// Of the plot
	const double LAST_BEAT(5);

	const QColor COLOR_CLOSED(240, 230, 90);
	const QColor COLOR_OPEN(110, 165, 250);
	const QColor COLOR_WRONG(255, 100, 100);
	const QColor COLOR_PEDAL(150, 160, 175);

	QwtPlotCurve* createPoints(const QString& title, QwtSymbol::Style style, const QColor& color, int size, QwtPlot* pPlot)
	{
		QwtPlotCurve* pCurve = new QwtPlotCurve(title);
		pCurve->setStyle(QwtPlotCurve::NoCurve);
		pCurve->setSymbol(new QwtSymbol(style, style==QwtSymbol::Ellipse ? QBrush(color) : QBrush(Qt::NoBrush), QPen(color, 2), QSize(size, size)));
		pCurve->setLegendAttribute(QwtPlotCurve::LegendShowSymbol);
		pCurve->setRenderHint(QwtPlotItem::RenderAntialiased);
		pCurve->setZ(40);
		pCurve->attach(pPlot);
		return pCurve;
	}
}

HiHatLearnDlg::HiHatLearnDlg(const Slot::Ptr& pSlot, Metronome* pMetronome, int position, bool bOtherSlots, QWidget* pParent): QDialog(pParent),
	_pSlot(pSlot),
	_pMetronome(pMetronome),
	_learnMetronome(pMetronome),
	_pLearner(new HiHatLearner(position)),
	_step(STEP_READY),
	_position(position),
	_measure(0),
	_beat(0),
	_lastTime(-MIN_INTERVAL)
{
	setWindowTitle(tr("Learn the hi-hat: %1").arg(pSlot->getName()));
	resize(620, 680);
	QVBoxLayout* pLayout = new QVBoxLayout(this);
	const Pad::Ptr pPad = pSlot->getPads()[Pad::HIHAT];
	pLayout->addWidget(new PadLabel(pPad->getName(), QColor(pPad->color->get()), this));

	_pLabelTitle = new QLabel(this);
	_pLabelTitle->setObjectName("labelTitle");
	QFont font = _pLabelTitle->font();
	font.setPointSizeF(font.pointSizeF()*1.8);
	font.setBold(true);
	_pLabelTitle->setFont(font);
	_pLabelTitle->setWordWrap(true);
	pLayout->addWidget(_pLabelTitle);

	_pLabelText = new QLabel(this);
	_pLabelText->setObjectName("labelText");
	_pLabelText->setWordWrap(true);
	_pLabelText->setAlignment(Qt::AlignTop|Qt::AlignLeft);
	_pLabelText->setMinimumHeight(5*fontMetrics().lineSpacing()); // The plot does not move
	pLayout->addWidget(_pLabelText);
	_pScore = new LearnScore(this);
	pLayout->addWidget(_pScore);

	_pProgress = new QProgressBar(this);
	_pProgress->setObjectName("progress");
	pLayout->addWidget(_pProgress);

	_pLabelHint = new QLabel(" ", this);
	_pLabelHint->setObjectName("labelHint");
	_pLabelHint->setWordWrap(true);
	pLayout->addWidget(_pLabelHint);

	_pPlot = new QwtPlot(this);
	_pPlot->setCanvasBackground(EProPlot::COLOR_BACKGROUND);
	_pPlot->setAxisScale(QwtPlot::xBottom, FIRST_BEAT, LAST_BEAT, 1);
	_pPlot->setAxisScaleDiv(QwtPlot::xBottom, QwtScaleDiv(FIRST_BEAT, LAST_BEAT, QList<double>(), QList<double>(), QList<double>() << 1 << 2 << 3 << 4));
	_pPlot->setAxisScale(QwtPlot::yLeft, 0, 130, 20);
	_pPlot->setAxisTitle(QwtPlot::xBottom, tr("Beat"));
	_pPlot->setAxisTitle(QwtPlot::yLeft, tr("Position of the pedal"));
	_pPlot->insertLegend(new QwtLegend(_pPlot), QwtPlot::BottomLegend);
	_pPlot->setMinimumHeight(240);
	QwtPlotGrid* pGrid = new QwtPlotGrid;
	pGrid->setMajorPen(QPen(Qt::gray, 0, Qt::DotLine));
	pGrid->attach(_pPlot);

	_pSecured = new QwtPlotShapeItem(tr("Always closed"));
	QColor zone(COLOR_CLOSED);
	zone.setAlpha(60);
	_pSecured->setBrush(zone);
	_pSecured->setPen(QPen(COLOR_CLOSED));
	_pSecured->setItemAttribute(QwtPlotItem::Legend, true);
	_pSecured->setLegendMode(QwtPlotShapeItem::LegendColor);
	_pSecured->attach(_pPlot);
	_pControl = new QwtPlotMarker(tr("Control position"));
	_pControl->setLineStyle(QwtPlotMarker::HLine);
	_pControl->setLinePen(COLOR_OPEN, 1, Qt::DashLine);
	QwtText label(tr("Always open above"));
	label.setColor(COLOR_OPEN);
	_pControl->setLabel(label);
	_pControl->setLabelAlignment(Qt::AlignLeft|Qt::AlignTop);
	_pControl->setVisible(false);
	_pControl->attach(_pPlot);
	_pClosedHits = createPoints(tr("Closed hits"), QwtSymbol::Ellipse, COLOR_CLOSED, 8, _pPlot);
	_pOpenHits = createPoints(tr("Open hits"), QwtSymbol::Ellipse, COLOR_OPEN, 8, _pPlot);
	_pWrongHits = createPoints(tr("Wrong state"), QwtSymbol::XCross, COLOR_WRONG, 13, _pPlot);
	pLayout->addWidget(_pPlot, 1);

	_pCheckBoxAllSlots = new QCheckBox(tr("Also find the settings of the other slots"), this);
	_pCheckBoxAllSlots->setObjectName("checkBoxAllSlots");
	_pCheckBoxAllSlots->setToolTip(tr("The pedal and the foot are the same in all the slots. Each slot keeps its own detections, only their values are changed"));
	_pCheckBoxAllSlots->setVisible(bOtherSlots);
	pLayout->addWidget(_pCheckBoxAllSlots);

	QHBoxLayout* pButtons = new QHBoxLayout;
	pButtons->addWidget(new QLabel(tr("Tempo"), this));
	_pSpinBoxTempo = new QDoubleSpinBox(this);
	_pSpinBoxTempo->setObjectName("spinBoxTempo");
	_pSpinBoxTempo->setDecimals(0);
	_pSpinBoxTempo->setRange(60, 200);
	_pSpinBoxTempo->setValue(DEFAULT_TEMPO);
	_pSpinBoxTempo->setSuffix(tr(" bpm"));
	_pSpinBoxTempo->setKeyboardTracking(false);
	connect(_pSpinBoxTempo, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, [this](double tempo) {_learnMetronome.setTempo(tempo);});
	pButtons->addWidget(_pSpinBoxTempo);
	pButtons->addStretch();
	_pButtonStart = new QPushButton(this);
	_pButtonStart->setObjectName("pushButtonStart");
	_pButtonStart->setIcon(Icons::get(Icons::PLAY));
	pButtons->addWidget(_pButtonStart);
	_pButtonNext = new QPushButton(tr("Finish now"), this);
	_pButtonNext->setObjectName("pushButtonNext");
	pButtons->addWidget(_pButtonNext);
	_pButtonApply = new QPushButton(tr("Apply"), this);
	_pButtonApply->setObjectName("pushButtonApply");
	pButtons->addWidget(_pButtonApply);
	QPushButton* pButtonCancel = new QPushButton(tr("Cancel"), this);
	pButtonCancel->setObjectName("pushButtonCancel");
	pButtons->addWidget(pButtonCancel);
	pLayout->addLayout(pButtons);

	_startTimer.setSingleShot(true);
	_measureTimer.setSingleShot(true);
	_displayTimer.setSingleShot(true);
	_displayTimer.setInterval(DISPLAY_PERIOD);
	connect(&_startTimer, &QTimer::timeout, this, &HiHatLearnDlg::onCountEnd);
	connect(&_measureTimer, &QTimer::timeout, this, &HiHatLearnDlg::onMeasureEnd);
	connect(&_displayTimer, &QTimer::timeout, this, [this]() {showPedal();});
	connect(_pButtonStart, &QPushButton::clicked, this, &HiHatLearnDlg::onStart);
	connect(_pButtonNext, &QPushButton::clicked, this, [this]() {setStep(STEP_RESULT);});
	connect(_pButtonApply, &QPushButton::clicked, this, &QDialog::accept);
	connect(pButtonCancel, &QPushButton::clicked, this, &QDialog::reject);
	connect(_pCheckBoxAllSlots, &QCheckBox::toggled, this, [this]() {updateApply();});
	connect(_pMetronome, &Metronome::signalRunning, this, &HiHatLearnDlg::onMetronomeRunning);
	setStep(STEP_READY);
}

HiHatLearnDlg::~HiHatLearnDlg()
{
	disconnect(_pMetronome, nullptr, this, nullptr);
}

bool HiHatLearnDlg::isForAllSlots() const
{
	return _pCheckBoxAllSlots->isChecked();
}

void HiHatLearnDlg::onStart()
{
	_pLearner.reset(new HiHatLearner(_position));
	_result = HiHatLearner::Result();
	_measures.clear();
	_lastTime = -MIN_INTERVAL;
	setStep(STEP_COUNT_CLOSED);
	_learnMetronome.start(_pSpinBoxTempo->value());
}

/**
 * The expected state of a hit is only known with the metronome.
 */
void HiHatLearnDlg::onMetronomeRunning(bool state)
{
	if (!state)
	{
		// Also received when the previous rhythm is stopped at the beginning
		QTimer::singleShot(0, this, [this]()
		{
			if (!_pMetronome->isRunning() && _step!=STEP_READY && _step!=STEP_RESULT)
			{
				setStep(STEP_READY);
				_hint = tr("The metronome is stopped: click on Start to begin again.");
				showProgress();
			}
		});
	}
}

void HiHatLearnDlg::onBeat(int time, int type, int source)
{
	if (MidiSession::getBeatType(type)==MidiSession::BEAT_WEAK || source!=MidiSession::SOURCE_METRONOME || _step==STEP_READY || _step==STEP_RESULT)
	{
		return;
	}

	if (MidiSession::getBeatType(type)==MidiSession::BEAT_MEASURE)
	{
		if (_measureTimer.isActive())
		{
			_measureTimer.stop();
			onMeasureEnd();
			if (_step==STEP_RESULT)
			{
				return;
			}
		}
		++_measure;
		_beat = 0;
		_beats.clear();
	}
	else if (_measure>0)
	{
		++_beat;
	}
	else
	{
		return; // The step begins with the next measure
	}
	_beats.push_back(time);

	if (isCount(_step))
	{
		if (_measure>getRestMeasures() && _beat==BEAT_COUNT-1)
		{
			_startTimer.start(_learnMetronome.getHalfBeat());
		}
	}
	else
	{
		_pScore->setBeat(_beat, 2*_learnMetronome.getHalfBeat());
		if (_step==STEP_RHYTHM && int(_beats.size())==BEAT_COUNT)
		{
			_measureTimer.start(int(2*MEASURE_END*_learnMetronome.getHalfBeat()));
		}
	}
	showInstructions();
	_displayTimer.start();
}

/// @return Measures without anything to play before a count
int HiHatLearnDlg::getRestMeasures() const
{
	return int(std::ceil((_step==STEP_COUNT_CLOSED ? START_TIME : REST_TIME)/(2.*BEAT_COUNT*_learnMetronome.getHalfBeat())));
}

/**
 * The user plays from the next click.
 */
void HiHatLearnDlg::onCountEnd()
{
	setStep(Step(_step+1));
}

void HiHatLearnDlg::onMeasureEnd()
{
	if (_step!=STEP_RHYTHM || int(_beats.size())!=BEAT_COUNT)
	{
		return;
	}
	switch (_pLearner->addMeasure(_beats))
	{
	case HiHatLearner::MEASURE_OK:
		{
			_hint.clear();
			_measures.push_back(_beats);
			break;
		}
	case HiHatLearner::MEASURE_MISSING_HIT:
		{
			_hint = tr("This measure is not counted, a hit is missing: play one hit on each beat, the loud clicks.");
			break;
		}
	case HiHatLearner::MEASURE_TOO_MANY_HITS:
		{
			_hint = tr("This measure is not counted, there are too many hits: play only one on each beat, the loud clicks.");
			break;
		}
	case HiHatLearner::MEASURE_NOT_OPEN:
		{
			_hint = tr("This measure is not counted: open the hi-hat on the hit 4.");
			break;
		}
	case HiHatLearner::MEASURE_NOT_CLOSED:
		{
			_hint = tr("This measure is not counted: the hi-hat must be closed on the hits 1, 2 and 3.");
			break;
		}
	}
	if (int(_measures.size())>=MEASURE_COUNT)
	{
		setStep(STEP_RESULT);
		return;
	}
	_pButtonNext->setVisible(int(_measures.size())>=MIN_MEASURES);
	showProgress();
	showPedal();
}

void HiHatLearnDlg::onMessage(const MidiMessage& midiMessage)
{
	const int time = midiMessage.getTimestamp();
	if (midiMessage.isControllerMsg() && midiMessage.getOutputNote()==PEDAL_CC)
	{
		_position = 127-midiMessage.getValue();
		if (_step!=STEP_READY && _step!=STEP_RESULT)
		{
			_pLearner->addPedal(time, _position);
			if (!_displayTimer.isActive()) {_displayTimer.start();}
		}
		return;
	}
	if (!midiMessage.isNoteOnMsg() || midiMessage.getValue()==0 || _step==STEP_READY || _step==STEP_RESULT)
	{
		return;
	}
	if (midiMessage.isIgnored() && midiMessage.getIgnoreReason()!=MidiMessage::IGNORED_BECAUSE_GHOST)
	{
		return; // Double hit, or noise of the pedal
	}

	if (midiMessage.inputPadType!=Pad::HIHAT)
	{
		const std::map<int, QString>::const_iterator it = Pad::DICT_NAMES.find(midiMessage.inputPadType);
		if (!isCount(_step) && midiMessage.inputPadType!=Pad::HIHAT_PEDAL && it!=Pad::DICT_NAMES.end())
		{
			_hint = tr("You hit %1, play on the hi-hat.").arg(it->second);
			showProgress();
		}
		return;
	}
	onHit(time, midiMessage.getValue());
}

void HiHatLearnDlg::onHit(int time, int velocity)
{
	if (_step==STEP_RHYTHM)
	{
		if (time!=_lastTime) // A ghost note is ignored, then sent if it is the beginning of a flam
		{
			_pLearner->addHit(time, velocity);
		}
		_lastTime = time;
		return;
	}
	if ((_step!=STEP_CLOSED && _step!=STEP_OPEN) || time-_lastTime<MIN_INTERVAL)
	{
		return;
	}
	_lastTime = time;

	if (_step==STEP_CLOSED)
	{
		_hint.clear();
		_pLearner->addClosedHit(time);
		if (_pLearner->getClosedHitCount()>=STILL_COUNT)
		{
			setStep(STEP_COUNT_OPEN);
			return;
		}
	}
	else if (_pLearner->addOpenHit(time))
	{
		_hint.clear();
		if (_pLearner->getOpenHitCount()>=STILL_COUNT)
		{
			setStep(STEP_COUNT_RHYTHM);
			return;
		}
	}
	else
	{
		_hint = tr("The pedal is not higher than before: open the hi-hat. If it is open, check the Hi-Hat control CC# in Settings, page Triggers.");
	}
	showProgress();
}

void HiHatLearnDlg::setStep(Step step)
{
	_step = step;
	_measure = 0;
	_beat = 0;
	_beats.clear();
	_hint.clear();
	_startTimer.stop();
	_measureTimer.stop();
	if (step==STEP_RESULT)
	{
		_pMetronome->setRunning(false);
		QApplication::setOverrideCursor(Qt::WaitCursor);
		_result = _pLearner->compute(*_pSlot);
		QApplication::restoreOverrideCursor();
	}

	_pButtonStart->setText(step==STEP_READY ? tr("Start") : tr("Retry")); // Also while playing
	_pButtonNext->setVisible(false);
	_pButtonApply->setVisible(step==STEP_RESULT);
	_pCheckBoxAllSlots->setEnabled(step==STEP_RESULT && _result.bFound);
	updateApply();
	_pButtonStart->setDefault(step==STEP_READY);
	if (step==STEP_RESULT)
	{
		_pScore->clear();
	}
	else
	{
		_pScore->setPattern(step==STEP_COUNT_RHYTHM || step==STEP_RHYTHM ? LearnScore::OPEN_FOURTH : LearnScore::QUARTERS, step==STEP_COUNT_OPEN || step==STEP_OPEN ? Pad::OPEN_HIHAT : Pad::HIHAT);
	}
	if (isCount(step) || (step!=STEP_READY && _pMetronome->isRunning()))
	{
		_pScore->setBeat(0, 0); // The first note to play
	}
	showInstructions();
	showProgress();
	showPedal();
	if (step==STEP_RESULT)
	{
		showResult();
	}
}

void HiHatLearnDlg::updateApply()
{
	const bool bEnabled = _result.bFound && (!_result.bUnchanged || isForAllSlots());
	_pButtonApply->setEnabled(bEnabled);
	_pButtonApply->setDefault(_step==STEP_RESULT && bEnabled);
}

void HiHatLearnDlg::showInstructions()
{
	const bool bNumber = isCount(_step) && _measure>getRestMeasures();
	const int number = BEAT_COUNT-_beat; // 4, 3, 2, 1, then the user plays
	switch (_step)
	{
	case STEP_READY:
		{
			_pLabelTitle->setText(tr("Play, eProDrums finds the settings"));
			_pLabelText->setText(tr("With the metronome, one hit on each beat (the loud clicks):\n"
				"1. The hi-hat closed.\n"
				"2. The hi-hat open.\n"
				"3. A rhythm: closed, closed, closed, open.\n"
				"Keep your sticks, the steps follow each other. Nothing changes before you click on Apply."));
			break;
		}
	case STEP_COUNT_CLOSED:
		{
			_pLabelTitle->setText(bNumber ? tr("Closed hi-hat: %1").arg(number) : tr("Get ready..."));
			_pLabelText->setText(tr("After the count, play one hit on each beat with the hi-hat closed. Press the pedal as in your songs, not harder."));
			break;
		}
	case STEP_CLOSED:
		{
			_pLabelTitle->setText(tr("Closed, one hit on each beat"));
			_pLabelText->setText(tr("Press the pedal as in your songs, not harder."));
			break;
		}
	case STEP_COUNT_OPEN:
		{
			_pLabelTitle->setText(bNumber ? tr("Open hi-hat: %1").arg(number) : tr("Well done! Open the hi-hat"));
			_pLabelText->setText(tr("After the count, play one hit on each beat with the hi-hat open, and keep it open."));
			break;
		}
	case STEP_OPEN:
		{
			_pLabelTitle->setText(tr("Open, one hit on each beat"));
			_pLabelText->setText(tr("Keep the hi-hat open as in your songs."));
			break;
		}
	case STEP_COUNT_RHYTHM:
		{
			_pLabelTitle->setText(bNumber ? tr("Closed, closed, closed, open: %1").arg(number) : tr("Well done! Close the hi-hat"));
			_pLabelText->setText(tr("After the count, one hit on each beat: three hits closed, the fourth one open, and again. Close the hi-hat just before the next hit, as in your songs."));
			break;
		}
	case STEP_RHYTHM:
		{
			QStringList words;
			for (int i=0; i<BEAT_COUNT; ++i)
			{
				const QString word = i==BEAT_COUNT-1 ? tr("OPEN") : tr("closed");
				words << (_measure>0 && i==_beat ? QString("<u>%1</u>").arg(word) : QString("<span style=\"color:gray\">%1</span>").arg(word));
			}
			_pLabelTitle->setText(words.join("&nbsp;&nbsp; "));
			_pLabelText->setText(tr("One hit on each beat, the fourth one is open."));
			break;
		}
	default:
		{
			break;
		}
	}
}

void HiHatLearnDlg::showProgress()
{
	const bool bRhythm = _step==STEP_RHYTHM || _step==STEP_COUNT_RHYTHM;
	const bool bOpen = _step==STEP_OPEN || _step==STEP_COUNT_OPEN;
	_pProgress->setRange(0, bRhythm ? MEASURE_COUNT : STILL_COUNT);
	_pProgress->setValue(bRhythm ? int(_measures.size()) : (bOpen ? _pLearner->getOpenHitCount() : _pLearner->getClosedHitCount()));
	_pProgress->setFormat(bRhythm ? tr("%v / %m measures") : tr("%v / %m hits"));
	_pProgress->setVisible(_step!=STEP_RESULT);
	_pLabelHint->setText(_hint.isEmpty() ? QString(" ") : _hint);
}

void HiHatLearnDlg::clearPedalCurves()
{
	for (QwtPlotCurve* pCurve : _pedalCurves) {delete pCurve;}
	_pedalCurves.clear();
}

QwtPlotCurve* HiHatLearnDlg::createPedalCurve(int begin, double beatLength, int end)
{
	QPolygonF points;
	const auto add = [&](int time, int position) {points.push_back(QPointF(1+(time-begin)/beatLength, position));};
	const int first = begin-int((1-FIRST_BEAT)*beatLength);
	add(first, _pLearner->getPosition(first));
	for (const HiHatLearner::Point& point : _pLearner->getPedal())
	{
		if (point.time>first && point.time<=end)
		{
			if (point.time-first>beatLength/10)
			{
				add(point.time-1, int(points.back().y())); // The pedal did not move before
			}
			add(point.time, point.position);
		}
	}
	add(end, _pLearner->getPosition(end));

	QwtPlotCurve* pCurve = new QwtPlotCurve(tr("Pedal"));
	pCurve->setPen(COLOR_PEDAL, 1);
	pCurve->setRenderHint(QwtPlotItem::RenderAntialiased);
	pCurve->setItemAttribute(QwtPlotItem::Legend, _pedalCurves.empty());
	pCurve->setSamples(points);
	pCurve->attach(_pPlot);
	_pedalCurves.push_back(pCurve);
	return pCurve;
}

/**
 * The current measure while playing, all the measures at the end.
 */
void HiHatLearnDlg::showPedal()
{
	clearPedalCurves();
	const bool bResult = _step==STEP_RESULT && _result.bFound;
	QPolygonF closed;
	QPolygonF open;
	QPolygonF wrong;
	QPainterPath secured;
	if (bResult)
	{
		const std::vector<int>& hits = _pLearner->getRhythmHits();
		const std::vector<bool>& states = _pLearner->getOpenHits(*_pSlot, _result);
		for (size_t i=0; i<_measures.size(); ++i)
		{
			const std::vector<int>& beats = _measures[i];
			const double beatLength = double(beats.back()-beats.front())/(BEAT_COUNT-1);
			createPedalCurve(beats.front(), beatLength, beats.back()+int(beatLength*(LAST_BEAT-BEAT_COUNT)));
			for (size_t j=i*BEAT_COUNT; j<(i+1)*BEAT_COUNT && j<hits.size(); ++j)
			{
				const QPointF point(1+(hits[j]-beats.front())/beatLength, _pLearner->getPosition(hits[j]));
				(states[j] ? open : closed).push_back(point);
				if (states[j]!=(j%BEAT_COUNT==BEAT_COUNT-1)) {wrong.push_back(point);}
			}
		}
		secured.addRect(QRectF(QPointF(FIRST_BEAT, 0), QPointF(LAST_BEAT, _result.settings.securityPosition)));
		_pControl->setYValue(_result.settings.controlPosition);
	}
	else if (!_beats.empty())
	{
		const double beatLength = 2.*_learnMetronome.getHalfBeat();
		createPedalCurve(_beats.front(), beatLength, std::max(_beats.back(), _pLearner->getPedal().back().time));
	}
	_pClosedHits->setSamples(closed);
	_pOpenHits->setSamples(open);
	_pWrongHits->setSamples(wrong);
	_pSecured->setShape(secured);
	_pControl->setVisible(bResult && _result.bPositionUsed);
	_pPlot->replot();
}

void HiHatLearnDlg::showResult()
{
	if (!_result.bFound)
	{
		_pLabelTitle->setText(tr("Not enough hits"));
		_pLabelText->setText(tr("Click on Retry to begin again."));
		return;
	}

	if (_result.bUnchanged)
	{
		_pLabelTitle->setText(tr("Your settings are already right"));
		_pLabelText->setText(tr("%1 hits of %2 have the right state with the settings of this slot, there is nothing to change.").arg(_result.rightCount).arg(_result.hitCount));
	}
	else
	{
		_pLabelTitle->setText(tr("%1 hits of %2 in the right state").arg(_result.rightCount).arg(_result.hitCount));
		QStringList settings(tr("Secured close position: %1").arg(_result.settings.securityPosition));
		if (_result.bPositionUsed)
		{
			settings << tr("Control position: %1").arg(_result.settings.controlPosition);
		}
		if (_result.bSpeedUsed)
		{
			settings << tr("Open speed: %1").arg(_result.settings.openSpeed) << tr("Close speed: %1").arg(_result.settings.closeSpeed);
		}
		QString text = tr("With the current settings of this slot: %1 of %2.").arg(_result.previousRightCount).arg(_result.hitCount)+"\n"+settings.join(", ")+".";
		if (_result.previousRightCount==_result.rightCount)
		{
			text += "\n"+tr("The new settings are safer: they also accept hits a bit earlier or a bit later, and slower movements of the foot.");
		}
		_pLabelText->setText(text);
	}

	if (_result.lateCount*4>=int(_measures.size()))
	{
		_pLabelHint->setText(tr("%1 open hits were played before the pedal moved, they can't be open for the game: open the hi-hat a bit earlier.").arg(_result.lateCount));
	}
	else if (_result.rightCount*10<_result.hitCount*9)
	{
		_pLabelHint->setText(tr("Several hits are still wrong: try again with a slower tempo, with clear movements of the foot."));
	}
}
