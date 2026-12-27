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
#include "FlamLearnDlg.h"
#include "EProPlot.h"
#include "Icons.h"
#include "MidiMessage.h"
#include "MidiSession.h"
#include "Pad.h"

#include <qwt_legend.h>
#include <qwt_plot.h>
#include <qwt_plot_curve.h>
#include <qwt_plot_grid.h>
#include <qwt_plot_shapeitem.h>
#include <qwt_symbol.h>

#include <QtGui/QPainterPath>
#include <QtWidgets/QDoubleSpinBox>
#include <QtWidgets/QHBoxLayout>
#include <QtWidgets/QLabel>
#include <QtWidgets/QProgressBar>
#include <QtWidgets/QPushButton>
#include <QtWidgets/QVBoxLayout>

#include <algorithm>

namespace
{
	const double DEFAULT_TEMPO(70);
	const double MAX_FACTOR(3);			// Of the plot, the stronger hits are drawn at the top
	const int GROUP_END(300);			// ms, more than FlamLearner::MAX_FLAM_TIME
	const int ROLL_END(2000);			// ms, the roll is finished before ROLL_COUNT
	const int MIN_ROLL(8);				// Hits
	const int START_DELAY(150);			// ms after the last beat of the count

	const QColor COLOR_FLAM(255, 214, 90);
	const QColor COLOR_ROLL(255, 100, 100);
	const QColor COLOR_ZONE(85, 205, 120);

	QwtPlotCurve* createPoints(const QString& title, QwtSymbol::Style style, const QColor& color, QwtPlot* pPlot)
	{
		QwtPlotCurve* pCurve = new QwtPlotCurve(title);
		pCurve->setStyle(QwtPlotCurve::NoCurve);
		pCurve->setSymbol(new QwtSymbol(style, style==QwtSymbol::Ellipse ? QBrush(color) : QBrush(Qt::NoBrush), QPen(color, 1.5), QSize(8, 8)));
		pCurve->setLegendAttribute(QwtPlotCurve::LegendShowSymbol);
		pCurve->setRenderHint(QwtPlotItem::RenderAntialiased);
		pCurve->attach(pPlot);
		return pCurve;
	}

	QPointF createPoint(int time, int first, int second)
	{
		return QPointF(time, std::min(MAX_FACTOR-0.05, double(second)/std::max(1, first)));
	}
}

FlamLearnDlg::FlamLearnDlg(Metronome* pMetronome, int padType, const QString& padName, int roll, QWidget* pParent): QDialog(pParent),
	_pMetronome(pMetronome),
	_bPreviousRunning(false),
	_bPreviousClock(false),
	_bMetronomeUsed(false),
	_padType(padType),
	_padName(padName),
	_currentRoll(roll),
	_step(STEP_READY),
	_beat(0),
	_startTime(0),
	_lastTime(0)
{
	setWindowTitle(tr("Learn the flams: %1").arg(padName));
	resize(620, 560);
	QVBoxLayout* pLayout = new QVBoxLayout(this);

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
	_pLabelText->setMinimumHeight(4*fontMetrics().lineSpacing()); // The plot does not move
	pLayout->addWidget(_pLabelText);

	_pProgress = new QProgressBar(this);
	_pProgress->setObjectName("progress");
	pLayout->addWidget(_pProgress);

	_pLabelHint = new QLabel(" ", this);
	_pLabelHint->setObjectName("labelHint");
	_pLabelHint->setWordWrap(true);
	pLayout->addWidget(_pLabelHint);

	_pPlot = new QwtPlot(this);
	_pPlot->setCanvasBackground(EProPlot::COLOR_BACKGROUND);
	_pPlot->setAxisScale(QwtPlot::xBottom, 0, FlamLearner::MAX_FLAM_TIME);
	_pPlot->setAxisScale(QwtPlot::yLeft, 0, MAX_FACTOR, 0.5);
	_pPlot->setAxisTitle(QwtPlot::xBottom, tr("Time between 2 hits (ms)"));
	_pPlot->setAxisTitle(QwtPlot::yLeft, tr("Velocity factor"));
	_pPlot->insertLegend(new QwtLegend(_pPlot), QwtPlot::BottomLegend);
	_pPlot->setMinimumHeight(240);
	QwtPlotGrid* pGrid = new QwtPlotGrid;
	pGrid->setMajorPen(QPen(Qt::gray, 0, Qt::DotLine));
	pGrid->attach(_pPlot);
	_pZone = new QwtPlotShapeItem(tr("Converted"));
	QColor zone(COLOR_ZONE);
	zone.setAlpha(60);
	_pZone->setBrush(zone);
	_pZone->setPen(QPen(COLOR_ZONE));
	_pZone->setItemAttribute(QwtPlotItem::Legend, true);
	_pZone->setLegendMode(QwtPlotShapeItem::LegendColor);
	_pZone->attach(_pPlot);
	_pFlams = createPoints(tr("Your flams"), QwtSymbol::Ellipse, COLOR_FLAM, _pPlot);
	_pRoll = createPoints(tr("Your roll"), QwtSymbol::XCross, COLOR_ROLL, _pPlot);
	pLayout->addWidget(_pPlot, 1);

	QHBoxLayout* pButtons = new QHBoxLayout;
	pButtons->addWidget(new QLabel(tr("Tempo"), this));
	_pSpinBoxTempo = new QDoubleSpinBox(this);
	_pSpinBoxTempo->setObjectName("spinBoxTempo");
	_pSpinBoxTempo->setDecimals(0);
	_pSpinBoxTempo->setRange(40, 120); // Enough time between the flams
	_pSpinBoxTempo->setValue(DEFAULT_TEMPO);
	_pSpinBoxTempo->setSuffix(tr(" bpm"));
	pButtons->addWidget(_pSpinBoxTempo);
	pButtons->addStretch();
	_pButtonStart = new QPushButton(this);
	_pButtonStart->setObjectName("pushButtonStart");
	_pButtonStart->setIcon(Icons::get(Icons::PLAY));
	pButtons->addWidget(_pButtonStart);
	_pButtonNext = new QPushButton(this);
	_pButtonNext->setObjectName("pushButtonNext");
	pButtons->addWidget(_pButtonNext);
	_pButtonApply = new QPushButton(tr("Apply"), this);
	_pButtonApply->setObjectName("pushButtonApply");
	pButtons->addWidget(_pButtonApply);
	QPushButton* pButtonCancel = new QPushButton(tr("Cancel"), this);
	pButtonCancel->setObjectName("pushButtonCancel");
	pButtons->addWidget(pButtonCancel);
	pLayout->addLayout(pButtons);

	_silenceTimer.setSingleShot(true);
	connect(&_silenceTimer, &QTimer::timeout, this, &FlamLearnDlg::onSilence);
	connect(_pButtonStart, &QPushButton::clicked, this, &FlamLearnDlg::onStart);
	connect(_pButtonNext, &QPushButton::clicked, this, &FlamLearnDlg::onNext);
	connect(_pButtonApply, &QPushButton::clicked, this, &QDialog::accept);
	connect(pButtonCancel, &QPushButton::clicked, this, &QDialog::reject);
	connect(_pMetronome, &Metronome::signalRunning, this, &FlamLearnDlg::onMetronomeRunning);
	setStep(STEP_READY);
}

FlamLearnDlg::~FlamLearnDlg()
{
	restoreMetronome();
}

void FlamLearnDlg::startMetronome()
{
	if (!_bMetronomeUsed)
	{
		_bMetronomeUsed = true;
		_previousRhythm = _pMetronome->getRhythm();
		_bPreviousRunning = _pMetronome->isRunning();
		_bPreviousClock = _pMetronome->isClockMode();
	}

	_pMetronome->setClockMode(false);
	_pMetronome->setRunning(false);
	Rhythm rhythm; // 4/4, without silent measures
	rhythm.bpm = _pSpinBoxTempo->value();
	rhythm.beatCount = BEAT_COUNT;
	rhythm.volume = _previousRhythm.volume;
	_pMetronome->setRhythm(rhythm);
	_pMetronome->setRunning(true);
}

void FlamLearnDlg::restoreMetronome()
{
	if (_bMetronomeUsed)
	{
		_bMetronomeUsed = false;
		disconnect(_pMetronome, nullptr, this, nullptr);
		_pMetronome->setRunning(false);
		_pMetronome->setRhythm(_previousRhythm);
		_pMetronome->setClockMode(_bPreviousClock);
		if (!_bPreviousClock) // Otherwise the other device starts it
		{
			_pMetronome->setRunning(_bPreviousRunning);
		}
	}
}

void FlamLearnDlg::onStart()
{
	_learner = FlamLearner();
	_result = FlamLearner::Result();
	_otherPad.clear();
	_lastTime = -1;
	setStep(STEP_COUNT_FLAMS);
	startMetronome();
}

void FlamLearnDlg::onNext()
{
	if (_step==STEP_FLAMS)
	{
		_learner.endGroup();
		setStep(STEP_COUNT_ROLL);
	}
	else
	{
		setStep(STEP_RESULT);
	}
}

/**
 * Without the sound of the metronome, there is no count: the hits are used at once.
 */
void FlamLearnDlg::onMetronomeRunning(bool state)
{
	if (!state && (_step==STEP_COUNT_FLAMS || _step==STEP_COUNT_ROLL) && !_pMetronome->isClockMode())
	{
		// Also received when startMetronome() stops the previous rhythm
		QTimer::singleShot(0, this, [this]()
		{
			if (!_pMetronome->isRunning() && (_step==STEP_COUNT_FLAMS || _step==STEP_COUNT_ROLL))
			{
				_startTime = _lastTime+1;
				setStep(_step==STEP_COUNT_FLAMS ? STEP_FLAMS : STEP_ROLL);
			}
		});
	}
}

void FlamLearnDlg::onBeat(int time, int, int source)
{
	if (source!=MidiSession::SOURCE_METRONOME || (_step!=STEP_COUNT_FLAMS && _step!=STEP_COUNT_ROLL))
	{
		return;
	}

	++_beat;
	const int count = _step==STEP_COUNT_FLAMS ? BEAT_COUNT : 2*BEAT_COUNT; // More time to read the text
	if (_beat>=count)
	{
		_startTime = time+START_DELAY;
		setStep(_step==STEP_COUNT_FLAMS ? STEP_FLAMS : STEP_ROLL);
	}
	else
	{
		showInstructions();
	}
}

void FlamLearnDlg::onHit(const MidiMessage& midiMessage)
{
	const int time = midiMessage.getTimestamp();
	if (!midiMessage.isNoteOnMsg() || midiMessage.getValue()==0 || time<_startTime)
	{
		return;
	}
	if (midiMessage.getIgnoreReason()==MidiMessage::IGNORED_BECAUSE_MASK_TIME || midiMessage.getIgnoreReason()==MidiMessage::IGNORED_BECAUSE_RETRIG)
	{
		return; // Not a real hit
	}

	if (midiMessage.inputPadType!=_padType)
	{
		if (_step==STEP_FLAMS || _step==STEP_ROLL)
		{
			const std::map<int, QString>::const_iterator it = Pad::DICT_NAMES.find(midiMessage.inputPadType);
			_otherPad = it!=Pad::DICT_NAMES.end() ? it->second : QString();
			showProgress();
		}
		return;
	}
	if (time==_lastTime)
	{
		return; // A ghost note is ignored, then sent if it is the beginning of a flam
	}
	_lastTime = time;
	_otherPad.clear();

	if (_step==STEP_FLAMS)
	{
		_learner.addFlamHit(time, midiMessage.getValue());
		_silenceTimer.start(GROUP_END);
		showProgress();
		showPoints();
	}
	else if (_step==STEP_ROLL)
	{
		_learner.addRollHit(time, midiMessage.getValue());
		_silenceTimer.start(ROLL_END);
		showProgress();
		showPoints();
		if (int(_learner.getRoll().size())>=ROLL_COUNT)
		{
			setStep(STEP_RESULT);
		}
	}
}

void FlamLearnDlg::onSilence()
{
	if (_step==STEP_FLAMS)
	{
		_learner.endGroup();
		showProgress();
		showPoints();
		if (int(_learner.getFlams().size())>=FLAM_COUNT)
		{
			setStep(STEP_COUNT_ROLL);
		}
	}
	else if (_step==STEP_ROLL && int(_learner.getRoll().size())>=MIN_ROLL)
	{
		setStep(STEP_RESULT);
	}
}

void FlamLearnDlg::setStep(Step step)
{
	_step = step;
	_beat = 0;
	_silenceTimer.stop();
	if (step==STEP_RESULT)
	{
		_pMetronome->setRunning(false);
		_result = _learner.compute(_currentRoll);
	}

	const bool bPlaying = step!=STEP_READY && step!=STEP_RESULT;
	_pButtonStart->setVisible(!bPlaying);
	_pButtonStart->setText(step==STEP_RESULT ? tr("Again") : tr("Start"));
	_pButtonNext->setVisible(step==STEP_COUNT_ROLL || step==STEP_ROLL);
	_pButtonNext->setText(tr("Skip the roll"));
	_pButtonApply->setVisible(step==STEP_RESULT);
	_pButtonApply->setDefault(step==STEP_RESULT);
	_pButtonStart->setDefault(step==STEP_READY);
	_pSpinBoxTempo->setEnabled(!bPlaying);
	showInstructions();
	showProgress();
	showPoints();
	if (step==STEP_RESULT)
	{
		showResult();
	}
}

void FlamLearnDlg::showInstructions()
{
	const QString count = QString::number(_beat%BEAT_COUNT);
	switch (_step)
	{
	case STEP_READY:
		{
			_pLabelTitle->setText(tr("Play, eProDrums finds the settings"));
			_pLabelText->setText(tr("1. After 4 clicks of the metronome, play one flam on each click, like in your songs.\n"
				"2. Then play a fast roll: it must not be taken for flams.\n"
				"Keep your sticks, the steps follow each other. Nothing changes before you click on Apply."));
			break;
		}
	case STEP_COUNT_FLAMS:
		{
			_pLabelTitle->setText(_beat ? tr("Get ready: %1").arg(count) : tr("Get ready..."));
			_pLabelText->setText(tr("After 4 clicks, play one flam on each click on the pad %1: a soft hit immediately followed by a strong one.").arg(_padName));
			break;
		}
	case STEP_FLAMS:
		{
			_pLabelTitle->setText(tr("One flam on each click"));
			_pLabelText->setText(tr("Pad %1. A soft hit immediately followed by a strong one, like in your songs.").arg(_padName));
			break;
		}
	case STEP_COUNT_ROLL:
		{
			_pLabelTitle->setText(_beat<=BEAT_COUNT ? tr("Well done! Stop, a roll is next") : tr("Get ready for the roll: %1").arg(count));
			_pLabelText->setText(tr("After the count, play a roll on the pad %1, as fast as in your songs, until the bar is full. The clicks do not matter.").arg(_padName));
			break;
		}
	case STEP_ROLL:
		{
			_pLabelTitle->setText(tr("Play a fast roll"));
			_pLabelText->setText(tr("Pad %1. Until the bar is full, the clicks do not matter.").arg(_padName));
			break;
		}
	default:
		{
			break;
		}
	}
}

void FlamLearnDlg::showProgress()
{
	const bool bRoll = _step==STEP_ROLL;
	const int maximum = bRoll ? ROLL_COUNT : FLAM_COUNT;
	const int value = bRoll ? int(_learner.getRoll().size()) : std::min(maximum, int(_learner.getFlams().size()));
	_pProgress->setRange(0, maximum);
	_pProgress->setValue(value);
	_pProgress->setFormat(bRoll ? tr("%v / %m hits") : tr("%v / %m flams"));
	_pProgress->setVisible(_step!=STEP_RESULT);

	QString hint;
	if (!_otherPad.isEmpty())
	{
		hint = tr("You hit %1, play on %2.").arg(_otherPad, _padName);
	}
	else if (_step==STEP_FLAMS && _learner.getSingleCount()>=3 && _learner.getSingleCount()>=int(_learner.getFlams().size()))
	{
		hint = tr("Only one hit is received: play the first one a bit louder, or look at the sensitivity and the double hit settings of this trigger.");
	}
	else if (_step==STEP_FLAMS && _learner.getMultipleCount()>=3 && _learner.getMultipleCount()>=int(_learner.getFlams().size()))
	{
		hint = tr("More than two hits are received for each flam: remove the double hits first, with \"Learn Double Hits...\" in Settings, page Triggers.");
	}
	_pLabelHint->setText(hint.isEmpty() ? QString(" ") : hint);
}

void FlamLearnDlg::showPoints()
{
	QPolygonF flams;
	for (const FlamLearner::Flam& flam : _learner.getFlams())
	{
		flams.push_back(createPoint(flam.time, flam.first, flam.second));
	}
	_pFlams->setSamples(flams);

	QPolygonF roll;
	const std::vector<FlamLearner::Hit>& hits = _learner.getRoll();
	for (size_t i=1; i<hits.size(); ++i)
	{
		const int time = hits[i].time-hits[i-1].time;
		if (time<=FlamLearner::MAX_FLAM_TIME)
		{
			roll.push_back(createPoint(time, hits[i-1].velocity, hits[i].velocity));
		}
	}
	_pRoll->setSamples(roll);

	QPainterPath path;
	const QPolygonF& curve = _result.curve;
	if (!curve.isEmpty())
	{
		QPolygonF zone(curve);
		zone.push_back(QPointF(curve.back().x(), MAX_FACTOR));
		zone.push_back(QPointF(curve.front().x(), MAX_FACTOR));
		path.addPolygon(zone);
		path.closeSubpath();
	}
	_pZone->setShape(path);
	_pPlot->replot();
}

void FlamLearnDlg::showResult()
{
	const bool bOk = !_result.curve.isEmpty();
	_pButtonApply->setEnabled(bOk);
	if (!bOk)
	{
		_pLabelTitle->setText(tr("No flam received"));
		_pLabelText->setText(tr("Check that eProDrums receives the hits of the pad %1, then try again.").arg(_padName));
		return;
	}

	_pLabelTitle->setText(tr("%1 flams of %2 recognized").arg(_result.recognizedCount).arg(_result.flamCount));
	QString text = tr("The second hit must arrive within %1 ms, with at least %2% of the strength of the first one.\nCancel in a roll: %3 ms.")
		.arg(_result.curve.back().x()).arg(qRound(100*_result.curve.back().y())).arg(_result.roll);
	if (_result.rollCount>0)
	{
		text += "\n"+tr("Hits of the roll converted by mistake: %1 of %2.").arg(_result.convertedCount).arg(_result.rollCount);
	}
	_pLabelText->setText(text);

	if (_result.recognizedCount*4<_result.flamCount*3)
	{
		_pLabelHint->setText(tr("Your flams are very different from each other: try again with more regular ones."));
	}
	else if (_result.convertedCount*10>_result.rollCount)
	{
		_pLabelHint->setText(tr("Your roll looks like your flams: play the first hit of the flams softer, and closer to the second one."));
	}
	else
	{
		_pLabelHint->setText(" ");
	}
}
