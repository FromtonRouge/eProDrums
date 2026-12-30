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
#include "DoubleHitLearnDlg.h"
#include "EProPlot.h"
#include "HitFilter.h"
#include "Icons.h"
#include "LearnScore.h"
#include "MidiMessage.h"
#include "MidiSession.h"
#include "PadLabel.h"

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
	const double DEFAULT_TEMPO(60);
	const double MAX_TIME(300);			// Of the plot, in ms
	const double MAX_LEVEL(120);		// Of the plot, in %, the stronger hits are drawn at the top
	const int GROUP_END(550);			// ms, more than DoubleHitLearner::MAX_FALSE_TIME
	const int ROLL_END(2000);			// ms, the roll is finished before ROLL_COUNT
	const int DOUBLES_END(3000);		// ms, there is a pause between the double strokes
	const int MIN_ROLL(8);				// Hits
	const int CROSSTALK_TIME(60);		// ms, the other pads also vibrate
	const int SOFT_VELOCITY(70);

	const QColor COLOR_FALSE(255, 100, 100);
	const QColor COLOR_ROLL(85, 205, 120);
	const QColor COLOR_ZONE(255, 214, 90);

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

	/// @return NULL if its clicks can't be heard
	Metronome* getAudible(Metronome* pMetronome)
	{
		return pMetronome && pMetronome->getRhythm().bSound && pMetronome->getRhythm().volume>Rhythm::MIN_VOLUME ? pMetronome : nullptr;
	}

	QPointF createPoint(const DoubleHitLearner::Hit& first, const DoubleHitLearner::Hit& second)
	{
		return QPointF(second.time-first.time, std::min(MAX_LEVEL-2, 100.*second.velocity/std::max(1, first.velocity)));
	}
}

DoubleHitLearnDlg::DoubleHitLearnDlg(const Trigger::List& triggers, int trigger, const QColor& color, Metronome* pMetronome, QWidget* pParent): QDialog(pParent),
	_pMetronome(getAudible(pMetronome)),
	_learnMetronome(_pMetronome),
	_bClicks(_pMetronome!=nullptr),
	_triggers(triggers),
	_trigger(trigger),
	_name(triggers[trigger].name),
	_bFoot(triggers[trigger].padType==Pad::BASS_DRUM || triggers[trigger].padType==Pad::HIHAT_PEDAL),
	_step(STEP_READY),
	_beat(0),
	_count(0),
	_lastTime(-1),
	_bWaiting(false),
	_bSoft(false)
{
	setWindowTitle(tr("Learn the double hits: %1").arg(_name));
	resize(620, 660);
	QVBoxLayout* pLayout = new QVBoxLayout(this);
	pLayout->addWidget(new PadLabel(_name, color, this));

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
	_pPlot->setAxisScale(QwtPlot::xBottom, 0, MAX_TIME, 50);
	_pPlot->setAxisScale(QwtPlot::yLeft, 0, MAX_LEVEL, 20);
	_pPlot->setAxisTitle(QwtPlot::xBottom, tr("Time since the previous hit (ms)"));
	_pPlot->setAxisTitle(QwtPlot::yLeft, tr("Strength (%)"));
	_pPlot->insertLegend(new QwtLegend(_pPlot), QwtPlot::BottomLegend);
	_pPlot->setMinimumHeight(240);
	QwtPlotGrid* pGrid = new QwtPlotGrid;
	pGrid->setMajorPen(QPen(Qt::gray, 0, Qt::DotLine));
	pGrid->attach(_pPlot);
	_pZone = new QwtPlotShapeItem(tr("Ignored"));
	QColor zone(COLOR_ZONE);
	zone.setAlpha(60);
	_pZone->setBrush(zone);
	_pZone->setPen(QPen(COLOR_ZONE));
	_pZone->setItemAttribute(QwtPlotItem::Legend, true);
	_pZone->setLegendMode(QwtPlotShapeItem::LegendColor);
	_pZone->attach(_pPlot);
	_pRoll = createPoints(_bFoot ? tr("Your double strokes") : tr("Your roll"), QwtSymbol::Ellipse, COLOR_ROLL, _pPlot);
	_pFalse = createPoints(tr("False hits"), QwtSymbol::XCross, COLOR_FALSE, _pPlot);
	pLayout->addWidget(_pPlot, 1);

	QHBoxLayout* pButtons = new QHBoxLayout;
	_pLabelTempo = new QLabel(tr("Tempo"), this);
	_pLabelTempo->setVisible(_pMetronome!=nullptr);
	pButtons->addWidget(_pLabelTempo);
	_pSpinBoxTempo = new QDoubleSpinBox(this);
	_pSpinBoxTempo->setObjectName("spinBoxTempo");
	_pSpinBoxTempo->setDecimals(0);
	_pSpinBoxTempo->setRange(40, 70); // The vibration must be finished before the next hit
	_pSpinBoxTempo->setValue(DEFAULT_TEMPO);
	_pSpinBoxTempo->setSuffix(tr(" bpm"));
	_pSpinBoxTempo->setKeyboardTracking(false);
	connect(_pSpinBoxTempo, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, [this](double tempo) {_learnMetronome.setTempo(tempo);});
	_pSpinBoxTempo->setVisible(_pMetronome!=nullptr);
	pButtons->addWidget(_pSpinBoxTempo);
	pButtons->addStretch();
	_pButtonStart = new QPushButton(this);
	_pButtonStart->setObjectName("pushButtonStart");
	_pButtonStart->setIcon(Icons::get(Icons::PLAY));
	pButtons->addWidget(_pButtonStart);
	_pButtonNext = new QPushButton(_bFoot ? tr("Skip the double strokes") : tr("Skip the roll"), this);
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
	_startTimer.setSingleShot(true);
	_countTimer.setInterval(1000);
	connect(&_silenceTimer, &QTimer::timeout, this, &DoubleHitLearnDlg::onSilence);
	connect(&_startTimer, &QTimer::timeout, this, &DoubleHitLearnDlg::onCountEnd);
	connect(&_countTimer, &QTimer::timeout, this, &DoubleHitLearnDlg::onCount);
	connect(_pButtonStart, &QPushButton::clicked, this, &DoubleHitLearnDlg::onStart);
	connect(_pButtonNext, &QPushButton::clicked, this, &DoubleHitLearnDlg::onNext);
	connect(_pButtonApply, &QPushButton::clicked, this, &QDialog::accept);
	connect(pButtonCancel, &QPushButton::clicked, this, &QDialog::reject);
	if (_pMetronome)
	{
		connect(_pMetronome, &Metronome::signalRunning, this, &DoubleHitLearnDlg::onMetronomeRunning);
	}
	setStep(STEP_READY);
}

DoubleHitLearnDlg::~DoubleHitLearnDlg()
{
	if (_pMetronome)
	{
		disconnect(_pMetronome, nullptr, this, nullptr);
	}
}

int DoubleHitLearnDlg::findTrigger(int note) const
{
	for (size_t i=0; i<_triggers.size(); ++i)
	{
		if (_triggers[i].inputNotes.findMidiNote(note)!=_triggers[i].inputNotes.endMidiNote())
		{
			return int(i);
		}
	}
	return -1;
}

void DoubleHitLearnDlg::onStart()
{
	_learner = DoubleHitLearner(_bFoot);
	_result = DoubleHitLearner::Result();
	_lastTime = -1;
	_bClicks = _pMetronome!=nullptr;
	setStep(_bClicks ? STEP_COUNT_HITS : STEP_HITS);
	if (_bClicks)
	{
		_learnMetronome.start(_pSpinBoxTempo->value());
	}
}

/**
 * The window continues without the metronome: there is no sound, or the user has stopped it.
 */
void DoubleHitLearnDlg::onMetronomeRunning(bool state)
{
	if (!state)
	{
		// Also received when the previous rhythm is stopped at the beginning
		QTimer::singleShot(0, this, [this]()
		{
			if (_bClicks && !_pMetronome->isRunning())
			{
				stopUsingClicks();
			}
		});
	}
}

void DoubleHitLearnDlg::stopUsingClicks()
{
	switch (_step)
	{
	case STEP_COUNT_HITS:
		{
			_bClicks = false;
			setStep(STEP_HITS);
			break;
		}
	case STEP_HITS:
		{
			_bClicks = false;
			showInstructions();
			break;
		}
	case STEP_COUNT_ROLL:
		{
			_bClicks = false;
			_startTimer.stop();
			_count = std::min<int>(_count, BEAT_COUNT);
			_countTimer.start();
			showInstructions();
			break;
		}
	default:
		{
			break; // Not needed anymore
		}
	}
}

void DoubleHitLearnDlg::onBeat(int, int type, int source)
{
	const bool bBeat = _bClicks && MidiSession::getBeatType(type)!=MidiSession::BEAT_WEAK && source==MidiSession::SOURCE_METRONOME;
	if (bBeat && _step==STEP_HITS)
	{
		_pScore->setBeat(_beat++%BEAT_COUNT, 2*_learnMetronome.getHalfBeat());
	}
	else if (bBeat && (_step==STEP_COUNT_HITS || _step==STEP_COUNT_ROLL) && _count>1)
	{
		if (--_count==1)
		{
			_startTimer.start(_learnMetronome.getHalfBeat());
		}
		showInstructions();
	}
}

/**
 * The user plays from the next click.
 */
void DoubleHitLearnDlg::onCountEnd()
{
	setStep(_step==STEP_COUNT_HITS ? STEP_HITS : STEP_ROLL);
}

void DoubleHitLearnDlg::onNext()
{
	setStep(STEP_RESULT);
}

void DoubleHitLearnDlg::onMidiIn(const MidiMessage& midiMessage)
{
	if (!midiMessage.isNoteOnMsg() || midiMessage.getValue()==0 || (_step!=STEP_HITS && _step!=STEP_ROLL))
	{
		return;
	}

	const int time = midiMessage.getTimestamp();
	const int velocity = midiMessage.getValue();
	const int trigger = findTrigger(midiMessage.getOriginalNote());
	if (trigger!=_trigger)
	{
		if (_lastTime<0 || time-_lastTime>CROSSTALK_TIME)
		{
			_otherTrigger = trigger>=0 ? _triggers[trigger].name : tr("an unknown element (note %1)").arg(midiMessage.getOriginalNote());
			showProgress();
		}
		return;
	}
	if (velocity<_triggers[_trigger].minimumVelocity)
	{
		return; // Already corrected
	}
	_lastTime = time;
	_otherTrigger.clear();

	if (_step==STEP_HITS)
	{
		if (!_bWaiting)
		{
			_bWaiting = true;
			_bSoft = velocity<SOFT_VELOCITY;
			showInstructions();
		}
		_learner.addSingleHit(time, velocity);
		_silenceTimer.start(GROUP_END);
	}
	else
	{
		_learner.addRollHit(time, velocity);
		_silenceTimer.start(_bFoot ? DOUBLES_END : ROLL_END);
		if (int(_learner.getRoll().size())>=getRollCount())
		{
			setStep(STEP_RESULT);
			return;
		}
	}
	showProgress();
	showPoints();
}

void DoubleHitLearnDlg::onSilence()
{
	if (_step==STEP_HITS)
	{
		_learner.endGroup();
		_bWaiting = false;
		if (int(_learner.getGroups().size())>=HIT_COUNT)
		{
			// A good drum does not need the roll
			setStep(_learner.getFalseCount()>0 ? STEP_COUNT_ROLL : STEP_RESULT);
			return;
		}
		showInstructions();
		showProgress();
		showPoints();
	}
	else if (_step==STEP_ROLL && int(_learner.getRoll().size())>=MIN_ROLL)
	{
		setStep(STEP_RESULT);
	}
}

void DoubleHitLearnDlg::onCount()
{
	if (--_count<=0)
	{
		onCountEnd();
	}
	else
	{
		showInstructions();
	}
}

void DoubleHitLearnDlg::setStep(Step step)
{
	_step = step;
	_bWaiting = false;
	_bSoft = false;
	_otherTrigger.clear();
	_silenceTimer.stop();
	_startTimer.stop();
	_countTimer.stop();
	if (step==STEP_COUNT_ROLL && !_bClicks)
	{
		_count = BEAT_COUNT;
		_countTimer.start();
	}
	else if (step==STEP_COUNT_HITS || step==STEP_COUNT_ROLL)
	{
		_count = BEAT_COUNT+1; // Decreased by the first click
	}
	else if (step==STEP_RESULT)
	{
		_result = _learner.compute();
	}
	if (_bClicks && (step==STEP_ROLL || step==STEP_RESULT))
	{
		_pMetronome->setRunning(false); // The roll has its own speed
	}

	_pButtonStart->setText(step==STEP_READY ? tr("Start") : tr("Retry")); // Also while playing
	_pButtonNext->setVisible(step==STEP_COUNT_ROLL || step==STEP_ROLL);
	_pButtonApply->setVisible(step==STEP_RESULT);
	_pButtonApply->setEnabled(_result.bFound);
	_pButtonApply->setDefault(step==STEP_RESULT && _result.bFound);
	_pButtonStart->setDefault(step==STEP_READY);
	if (step==STEP_RESULT || (!_bClicks && step!=STEP_COUNT_ROLL && step!=STEP_ROLL)) // Without the clicks, the hits have no rhythm
	{
		_pScore->clear();
	}
	else
	{
		_pScore->setPattern(step!=STEP_COUNT_ROLL && step!=STEP_ROLL ? LearnScore::QUARTERS : _bFoot ? LearnScore::DOUBLE_STROKES : LearnScore::ROLL, _triggers[_trigger].padType);
	}
	if (step==STEP_COUNT_HITS || (step==STEP_HITS && _bClicks)) // The roll has its own speed
	{
		_beat = 0;
		_pScore->setBeat(0, 0); // The first note to play
	}
	showInstructions();
	showProgress();
	showPoints();
	if (step==STEP_RESULT)
	{
		(_result.bFound ? _pButtonApply : _pButtonStart)->setFocus();
		showResult();
	}
}

void DoubleHitLearnDlg::showInstructions()
{
	switch (_step)
	{
	case STEP_READY:
		{
			_pLabelTitle->setText(tr("Play, eProDrums finds the settings"));
			_pLabelText->setText((_pMetronome ? tr("1. After a count of 4 beats, play one strong hit on each beat (the loud clicks): everything received after your hit is a false hit.")
				: tr("1. Play a strong hit, only once each time: everything received after your hit is a false hit."))+"\n"
				+(_bFoot ? tr("2. Then play some double strokes: two quick hits, a pause, and again. They must not be ignored.") : tr("2. Then play a fast roll: its hits must not be ignored."))+"\n"
				+tr("Keep your sticks, the steps follow each other. Nothing changes before you click on Apply."));
			break;
		}
	case STEP_COUNT_HITS:
		{
			_pLabelTitle->setText(_count<=BEAT_COUNT ? tr("Get ready: %1").arg(_count) : tr("Get ready..."));
			_pLabelText->setText(tr("After the count, play one strong hit on each beat, as strong as in your songs. The soft clicks are between the beats."));
			break;
		}
	case STEP_HITS:
		{
			if (_bClicks)
			{
				_pLabelTitle->setText(tr("One strong hit on each beat"));
				_pLabelText->setText(tr("Only one hit, as strong as in your songs. Let it vibrate."));
				break;
			}
			_pLabelTitle->setText(_bWaiting ? tr("Wait...") : tr("Hit!"));
			_pLabelText->setText(tr("One strong hit each time \"Hit!\" is displayed, as strong as in your songs."));
			break;
		}
	case STEP_COUNT_ROLL:
		{
			const QString title = _bFoot ? tr("Well done! Stop, double strokes are next") : tr("Well done! Stop, a roll is next");
			_pLabelTitle->setText(_count<=BEAT_COUNT ? QString("%1: %2").arg(title).arg(_count) : title);
			_pLabelText->setText(_bFoot ? tr("After the count, play two quick hits, as fast as in your songs, then a pause, and again until the bar is full.")
				: tr("After the count, play a regular roll, as fast as in your songs, until the bar is full."));
			break;
		}
	case STEP_ROLL:
		{
			_pLabelTitle->setText(_bFoot ? tr("Two quick hits, a pause, and again") : tr("Play a fast roll"));
			_pLabelText->setText(_bFoot ? tr("As fast as in your songs, until the bar is full.") : tr("Regular, as fast as in your songs, until the bar is full."));
			break;
		}
	default:
		{
			break;
		}
	}
}

void DoubleHitLearnDlg::showProgress()
{
	const bool bRoll = _step==STEP_ROLL;
	const int maximum = bRoll ? getRollCount() : HIT_COUNT;
	_pProgress->setRange(0, maximum);
	_pProgress->setValue(std::min(maximum, int(bRoll ? _learner.getRoll().size() : _learner.getGroups().size())));
	_pProgress->setFormat(tr("%v / %m hits"));
	_pProgress->setVisible(_step!=STEP_RESULT);

	QString hint;
	if (!_otherTrigger.isEmpty())
	{
		hint = tr("You hit %1, play on %2.").arg(_otherTrigger, _name);
	}
	else if (_step==STEP_HITS && _bSoft)
	{
		hint = tr("Hit harder: the false hits mostly come after the strong hits.");
	}
	else if (_step==STEP_HITS && _learner.getPlayedTwiceCount()>=2)
	{
		hint = _bClicks ? tr("Two real hits are received: hit only once on each beat.") : tr("Two real hits are received: hit only once, then wait for \"Hit!\".");
	}
	_pLabelHint->setText(hint.isEmpty() ? QString(" ") : hint);
}

void DoubleHitLearnDlg::showPoints()
{
	QPolygonF falseHits;
	for (const DoubleHitLearner::Hits& group : _learner.getGroups())
	{
		for (size_t i=1; i<group.size(); ++i)
		{
			falseHits.push_back(createPoint(group[0], group[i]));
		}
	}
	_pFalse->setSamples(falseHits);

	QPolygonF roll;
	Trigger trigger; // With the learned settings, a hit is compared to the last one that is not ignored
	trigger.inputNotes.insert(DrumNote(0));
	trigger.maskTime = _result.maskTime;
	trigger.retrigWindow = _result.retrigWindow;
	trigger.retrigLevel = _result.retrigLevel;
	HitFilter filter;
	filter.setTriggers(Trigger::List(1, trigger));
	DoubleHitLearner::Hit last = {0, 0};
	for (const DoubleHitLearner::Hit& hit : _learner.getRoll())
	{
		if (last.velocity>0)
		{
			roll.push_back(createPoint(last, hit));
		}
		if (filter.onNoteOn(0, 0, hit.velocity, hit.time).result==HitFilter::KEPT)
		{
			last = hit;
		}
	}
	_pRoll->setSamples(roll);

	QPainterPath path;
	if (_result.bFound)
	{
		if (_result.maskTime>0)
		{
			path.addRect(QRectF(0, 0, _result.maskTime, MAX_LEVEL));
		}
		if (_result.retrigLevel>0)
		{
			QPainterPath retrig;
			retrig.addPolygon(QPolygonF() << QPointF(0, 0) << QPointF(0, _result.retrigLevel) << QPointF(_result.retrigWindow, 0));
			retrig.closeSubpath();
			path = path.united(retrig);
		}
	}
	_pZone->setShape(path);
	_pPlot->replot();
}

void DoubleHitLearnDlg::showResult()
{
	_pLabelHint->setText(" ");
	if (_result.hitCount==0)
	{
		_pLabelTitle->setText(tr("No hit received"));
		_pLabelText->setText(tr("Check that eProDrums receives the hits of %1, then try again.").arg(_name));
		return;
	}
	if (!_result.bFound)
	{
		_pLabelTitle->setText(tr("No false hit, nothing to correct"));
		_pLabelText->setText(tr("%1 hits played, %1 hits received. The settings of %2 do not change.\n"
			"If you still have double hits in your songs, try again with stronger hits.").arg(_result.hitCount).arg(_name));
		return;
	}

	_pLabelTitle->setText(tr("%1 false hits of %2 ignored").arg(_result.removedCount).arg(_result.falseCount));
	QString text;
	if (_result.retrigLevel>0)
	{
		text = tr("Retrig window: %1 ms, Retrig level: %2%.").arg(_result.retrigWindow).arg(_result.retrigLevel);
	}
	if (_result.maskTime>0)
	{
		text += (text.isEmpty() ? QString() : QString(" "))+tr("Mask time: %1 ms.").arg(_result.maskTime);
	}
	if (_result.rollCount>0)
	{
		text += "\n"+(_bFoot ? tr("In the double strokes: %1 hits received, %2 false hits ignored.") : tr("In the roll: %1 hits received, %2 false hits ignored.")).arg(_result.rollCount).arg(_result.rollIgnoredCount-_result.rollLostCount);
	}
	_pLabelText->setText(text);

	if (_result.rollLostCount>0)
	{
		_pLabelHint->setText(tr("%1 real hits are also ignored: the false hits are too strong or too late. First reduce the sensitivity of this element in your drum module, then try again.").arg(_result.rollLostCount));
	}
	else if (_result.removedCount<_result.falseCount)
	{
		_pLabelHint->setText(tr("Some false hits look like your real hits. First reduce the sensitivity of this element in your drum module, then try again."));
	}
}
