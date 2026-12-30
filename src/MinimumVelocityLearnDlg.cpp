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
#include "MinimumVelocityLearnDlg.h"
#include "EProPlot.h"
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
	const int MAX_VELOCITY(127);
	const int SILENCE(300);			// ms, more than MinimumVelocityLearner::GROUP_TIME
	const int HALF_SECOND(500);
	const int CROSSTALK_TIME(60);	// ms, the other pads also vibrate
	const int MANY_HITS(6);
	const int SOFT_VELOCITY(60);	// The user forgets to play softly

	const QColor COLOR_FALSE(255, 100, 100);
	const QColor COLOR_REAL(85, 205, 120);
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
}

MinimumVelocityLearnDlg::MinimumVelocityLearnDlg(const Trigger::List& triggers, int trigger, const QColor& color, Metronome* pMetronome, QWidget* pParent): QDialog(pParent),
	_pMetronome(getAudible(pMetronome)),
	_learnMetronome(_pMetronome),
	_bClicks(_pMetronome!=nullptr),
	_triggers(triggers),
	_trigger(trigger),
	_name(triggers[trigger].name),
	_bFoot(triggers[trigger].padType==Pad::BASS_DRUM || triggers[trigger].padType==Pad::HIHAT_PEDAL),
	_step(STEP_READY),
	_beat(0),
	_lastTime(-1),
	_otherCount(0),
	_bPlayed(false),
	_learner(triggers[trigger])
{
	setWindowTitle(tr("Learn the minimum velocity: %1").arg(_name));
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
	_pPlot->setAxisScale(QwtPlot::yLeft, 0, MAX_VELOCITY+3, 20);
	_pPlot->setAxisTitle(QwtPlot::xBottom, tr("Hits"));
	_pPlot->setAxisTitle(QwtPlot::yLeft, tr("Velocity"));
	_pPlot->insertLegend(new QwtLegend(_pPlot), QwtPlot::BottomLegend);
	_pPlot->setMinimumHeight(240);
	QwtPlotGrid* pGrid = new QwtPlotGrid;
	pGrid->enableX(false);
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
	_pReal = createPoints(tr("Your hits"), QwtSymbol::Ellipse, COLOR_REAL, _pPlot);
	_pFalse = createPoints(tr("False hits"), QwtSymbol::XCross, COLOR_FALSE, _pPlot);
	pLayout->addWidget(_pPlot, 1);

	QHBoxLayout* pButtons = new QHBoxLayout;
	QLabel* pLabelTempo = new QLabel(tr("Tempo"), this);
	pLabelTempo->setVisible(_pMetronome!=nullptr);
	pButtons->addWidget(pLabelTempo);
	_pSpinBoxTempo = new QDoubleSpinBox(this);
	_pSpinBoxTempo->setObjectName("spinBoxTempo");
	_pSpinBoxTempo->setDecimals(0);
	_pSpinBoxTempo->setRange(40, 70); // Enough time between two hits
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
	_pButtonNext = new QPushButton(tr("Skip"), this);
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
	_secondTimer.setInterval(2*HALF_SECOND);
	connect(&_silenceTimer, &QTimer::timeout, this, &MinimumVelocityLearnDlg::onSilence);
	connect(&_startTimer, &QTimer::timeout, this, &MinimumVelocityLearnDlg::onCountEnd);
	connect(&_secondTimer, &QTimer::timeout, this, &MinimumVelocityLearnDlg::onTick);
	connect(_pButtonStart, &QPushButton::clicked, this, &MinimumVelocityLearnDlg::onStart);
	connect(_pButtonNext, &QPushButton::clicked, this, &MinimumVelocityLearnDlg::onNext);
	connect(_pButtonApply, &QPushButton::clicked, this, &QDialog::accept);
	connect(pButtonCancel, &QPushButton::clicked, this, &QDialog::reject);
	if (_pMetronome)
	{
		connect(_pMetronome, &Metronome::signalRunning, this, &MinimumVelocityLearnDlg::onMetronomeRunning);
	}
	setStep(STEP_READY);
}

MinimumVelocityLearnDlg::~MinimumVelocityLearnDlg()
{
	if (_pMetronome)
	{
		disconnect(_pMetronome, nullptr, this, nullptr);
	}
}

void MinimumVelocityLearnDlg::onStart()
{
	_learner = MinimumVelocityLearner(_triggers[_trigger]);
	_result = MinimumVelocityLearner::Result();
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
void MinimumVelocityLearnDlg::onMetronomeRunning(bool state)
{
	if (state)
	{
		return;
	}
	// Also received when the previous rhythm is stopped at the beginning
	QTimer::singleShot(0, this, [this]()
	{
		if (!_bClicks || _pMetronome->isRunning() || _step==STEP_READY || _step==STEP_RESULT)
		{
			return;
		}
		_bClicks = false;
		_learner.forgetClicks();
		if (_step==STEP_COUNT_HITS)
		{
			setStep(STEP_HITS);
			return;
		}
		if (_step!=STEP_HITS)
		{
			_secondTimer.start();
		}
		_pScore->clear();
		showInstructions();
	});
}

void MinimumVelocityLearnDlg::onBeat(int time, int type, int source)
{
	if (_bClicks && source==MidiSession::SOURCE_METRONOME && _step!=STEP_READY && _step!=STEP_RESULT)
	{
		_learner.addClick(time);
		if (MidiSession::getBeatType(type)!=MidiSession::BEAT_WEAK)
		{
			onTick();
		}
	}
}

/**
 * A beat, or a second without the metronome.
 */
void MinimumVelocityLearnDlg::onTick()
{
	++_beat;
	switch (_step)
	{
	case STEP_COUNT_HITS:
	case STEP_COUNT_OTHERS:
		{
			if (_beat==(_step==STEP_COUNT_HITS ? BEAT_COUNT : 2*BEAT_COUNT))
			{
				_startTimer.start(_bClicks ? _learnMetronome.getHalfBeat() : HALF_SECOND);
			}
			showInstructions();
			break;
		}
	case STEP_HITS:
		{
			_pScore->setBeat((_beat-1)%BEAT_COUNT, 2*_learnMetronome.getHalfBeat());
			break;
		}
	case STEP_OTHERS:
		{
			if (_beat>OTHER_BEATS)
			{
				setStep(STEP_RESULT);
				return;
			}
			showProgress();
			break;
		}
	default:
		{
			break;
		}
	}
}

/**
 * The user plays from the next click.
 */
void MinimumVelocityLearnDlg::onCountEnd()
{
	if (_step==STEP_COUNT_HITS || _step==STEP_COUNT_OTHERS)
	{
		setStep(_step==STEP_COUNT_HITS ? STEP_HITS : STEP_OTHERS);
	}
}

void MinimumVelocityLearnDlg::onNext()
{
	setStep(_step==STEP_COUNT_HITS || _step==STEP_HITS ? STEP_COUNT_OTHERS : STEP_RESULT);
}

void MinimumVelocityLearnDlg::onMidiIn(const MidiMessage& midiMessage)
{
	if (!midiMessage.isNoteOnMsg() || midiMessage.getValue()==0 || (_step!=STEP_HITS && _step!=STEP_OTHERS))
	{
		return;
	}

	const int time = midiMessage.getTimestamp();
	const int velocity = midiMessage.getValue();
	const int note = midiMessage.getOriginalNote();
	const Trigger::List::const_iterator it = std::find_if(_triggers.begin(), _triggers.end(), [note](const Trigger& trigger)
	{
		return trigger.inputNotes.findMidiNote(note)!=trigger.inputNotes.endMidiNote(); // The first one, like the engine
	});
	const bool bThisOne = it-_triggers.begin()==_trigger;
	if (_step==STEP_OTHERS)
	{
		if (bThisOne)
		{
			_learner.addFalseHit(time, velocity);
			_bPlayed = _bPlayed || velocity>=std::max(SOFT_VELOCITY, _learner.compute().softest);
			showPoints();
		}
		else
		{
			++_otherCount;
		}
		showProgress();
		return;
	}

	if (!bThisOne)
	{
		if (_lastTime<0 || time-_lastTime>CROSSTALK_TIME)
		{
			_otherTrigger = it!=_triggers.end() ? it->name : tr("an unknown element (note %1)").arg(note);
			showProgress();
		}
		return;
	}
	_lastTime = time;
	_otherTrigger.clear();
	_learner.addHit(time, velocity);
	_silenceTimer.start(SILENCE);
	showProgress();
	showPoints();
}

/**
 * The click of an early hit is received now.
 */
void MinimumVelocityLearnDlg::onSilence()
{
	if (_step!=STEP_HITS)
	{
		return;
	}
	if (_learner.getHitCount()>=HIT_COUNT)
	{
		setStep(STEP_COUNT_OTHERS);
		return;
	}
	showProgress();
	showPoints();
}

void MinimumVelocityLearnDlg::setStep(Step step)
{
	_step = step;
	_beat = 0;
	_otherCount = 0;
	_bPlayed = false;
	_otherTrigger.clear();
	_silenceTimer.stop();
	_startTimer.stop();
	_secondTimer.stop();
	if (!_bClicks && (step==STEP_COUNT_OTHERS || step==STEP_OTHERS))
	{
		_secondTimer.start();
	}
	if (step==STEP_RESULT)
	{
		_result = _learner.compute();
		if (_bClicks)
		{
			_pMetronome->setRunning(false);
		}
	}

	_pButtonStart->setText(step==STEP_READY ? tr("Start") : tr("Retry")); // Also while playing
	_pButtonNext->setVisible(step!=STEP_READY && step!=STEP_RESULT);
	_pButtonApply->setVisible(step==STEP_RESULT);
	_pButtonApply->setEnabled(_result.bFound);
	_pButtonApply->setDefault(step==STEP_RESULT && _result.bFound);
	_pButtonStart->setDefault(step==STEP_READY);
	if (_bClicks && (step==STEP_READY || step==STEP_COUNT_HITS || step==STEP_HITS))
	{
		_pScore->setPattern(LearnScore::GHOST_NOTES, _triggers[_trigger].padType);
		if (step!=STEP_READY)
		{
			_pScore->setBeat(0, 0); // The first note to play
		}
	}
	else
	{
		_pScore->clear();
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

void MinimumVelocityLearnDlg::showInstructions()
{
	const QString others = _bFoot ? tr("Hit the drums and the cymbals as strongly as in your songs, and move your foot on the pedal without playing.")
			: tr("Hit all the other drums and cymbals as strongly as in your songs, above all the nearest ones.");
	const int count = BEAT_COUNT-(_beat+BEAT_COUNT-1)%BEAT_COUNT; // 4, 3, 2, 1, then the user plays
	switch (_step)
	{
	case STEP_READY:
		{
			_pLabelTitle->setText(tr("Play, eProDrums finds the setting"));
			_pLabelText->setText((_pMetronome ? tr("1. After a count of 4 beats, play a normal hit on the loud clicks, and on the soft ones the softest hit that must not be ignored.")
					: tr("1. Play in turn a normal hit and the softest hit that must not be ignored, slowly."))+"\n"
					+tr("2. Then play everything except %1: all that it sends is false.").arg(_name)+"\n"
					+tr("Keep your sticks, the steps follow each other. Nothing changes before you click on Apply."));
			break;
		}
	case STEP_COUNT_HITS:
		{
			_pLabelTitle->setText(_beat ? tr("Get ready: %1").arg(count) : tr("Get ready..."));
			_pLabelText->setText(tr("After the count, play a normal hit on the loud clicks, and on the soft ones the softest hit that must not be ignored."));
			break;
		}
	case STEP_HITS:
		{
			_pLabelTitle->setText(tr("Normal, soft, normal, soft..."));
			_pLabelText->setText(_bClicks ? tr("A normal hit on the loud clicks, the softest useful one on the soft clicks.") : tr("Slowly: a normal hit, then the softest useful one, and again."));
			break;
		}
	case STEP_COUNT_OTHERS:
		{
			_pLabelTitle->setText(_beat<=BEAT_COUNT ? tr("Well done! Stop, the other drums are next") : tr("Get ready for the other drums: %1").arg(count));
			_pLabelText->setText(tr("After the count, do not play %1 anymore.").arg(_name)+" "+others);
			break;
		}
	case STEP_OTHERS:
		{
			_pLabelTitle->setText(tr("Everything except %1").arg(_name));
			_pLabelText->setText(others);
			break;
		}
	default:
		{
			break;
		}
	}
}

void MinimumVelocityLearnDlg::showProgress()
{
	const bool bOthers = _step==STEP_COUNT_OTHERS || _step==STEP_OTHERS;
	const int maximum = bOthers ? OTHER_BEATS : HIT_COUNT;
	const int hitCount = _learner.getHitCount();
	_pProgress->setRange(0, maximum);
	_pProgress->setValue(std::min(maximum, bOthers ? (_step==STEP_OTHERS ? _beat : 0) : hitCount));
	_pProgress->setFormat(!bOthers ? tr("%v / %m hits") : _bClicks ? tr("%v / %m beats") : tr("%v / %m s"));
	_pProgress->setVisible(_step!=STEP_RESULT);

	QString hint;
	if (!_otherTrigger.isEmpty())
	{
		hint = tr("You hit %1, play on %2.").arg(_otherTrigger, _name);
	}
	else if (_bPlayed)
	{
		hint = tr("Do not play %1 now. If it was a mistake, click on Retry.").arg(_name);
	}
	else if (_step==STEP_OTHERS && _otherCount==0 && _beat>BEAT_COUNT)
	{
		hint = tr("Play the other drums, to know if they make %1 vibrate.").arg(_name);
	}
	else if (_step==STEP_HITS && hitCount>=MANY_HITS)
	{
		const std::vector<MinimumVelocityLearner::Group>& groups = _learner.getGroups();
		const bool bSoft = std::any_of(groups.begin(), groups.end(), [](const MinimumVelocityLearner::Group& group) {return group.real>=0 && group.hits[group.real].velocity<=SOFT_VELOCITY;});
		hint = bSoft ? QString() : _bClicks ? tr("Play softer on the soft clicks: as softly as in your songs.") : tr("Play every second hit softer: as softly as in your songs.");
	}
	_pLabelHint->setText(hint.isEmpty() ? QString(" ") : hint);
}

/**
 * The false hits are at the same place as the real one.
 */
void MinimumVelocityLearnDlg::showPoints()
{
	QPolygonF realHits, falseHits;
	double x = 0;
	for (const MinimumVelocityLearner::Group& group : _learner.getGroups())
	{
		++x;
		for (size_t i=0; i<group.hits.size(); ++i)
		{
			(int(i)==group.real ? realHits : falseHits).push_back(QPointF(x, group.hits[i].velocity));
		}
	}
	for (const MinimumVelocityLearner::Hit& hit : _learner.getFalseHits())
	{
		falseHits.push_back(QPointF(++x, hit.velocity));
	}
	const double maximum = std::max<double>(HIT_COUNT, x)+1;
	_pReal->setSamples(realHits);
	_pFalse->setSamples(falseHits);
	_pPlot->setAxisScale(QwtPlot::xBottom, 0, maximum);

	QPainterPath path;
	if (_result.bFound)
	{
		path.addRect(QRectF(0, 0, maximum, _result.minimumVelocity));
	}
	_pZone->setShape(path);
	_pPlot->replot();
}

void MinimumVelocityLearnDlg::showResult()
{
	_pLabelHint->setText(" ");
	if (_result.hitCount==0)
	{
		_pLabelTitle->setText(tr("No hit received"));
		_pLabelText->setText(tr("Check that eProDrums receives the hits of %1, then try again.").arg(_name));
		return;
	}
	if (_result.falseCount==0)
	{
		_pLabelTitle->setText(tr("No false hit, nothing to correct"));
		_pLabelText->setText(tr("The minimum velocity of %1 does not change.").arg(_name));
		return;
	}

	const QString velocities = tr("Your softest hit: %1. The strongest false hit: %2.").arg(_result.softest).arg(_result.strongestFalse);
	const QString advice = tr("The other false hits are as strong as your soft hits: they can't be told from their velocity. If they come just after your hits, use \"Learn Double Hits...\". "
			"Otherwise change the sensitivity or the crosstalk of this element in your drum module.");
	if (!_result.bFound)
	{
		_pLabelTitle->setText(tr("The false hits are too strong"));
		_pLabelText->setText(velocities+"\n"+advice);
		return;
	}
	_pLabelTitle->setText(tr("Minimum velocity: %1").arg(_result.minimumVelocity));
	_pLabelText->setText(velocities+"\n"+tr("%1 false hits of %2 are ignored, and none of your hits.").arg(_result.removedCount).arg(_result.falseCount));
	if (_result.removedCount<_result.falseCount)
	{
		_pLabelHint->setText(advice);
	}
}
