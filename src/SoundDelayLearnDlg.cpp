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
#include "SoundDelayLearnDlg.h"

#include "EProPlot.h"
#include "Icons.h"
#include "LearnScore.h"
#include "MidiMessage.h"
#include "MidiSession.h"
#include "Pad.h"

#include <qwt_legend.h>
#include <qwt_plot.h>
#include <qwt_plot_curve.h>
#include <qwt_plot_grid.h>
#include <qwt_symbol.h>

#include <QtWidgets/QHBoxLayout>
#include <QtWidgets/QLabel>
#include <QtWidgets/QProgressBar>
#include <QtWidgets/QPushButton>
#include <QtWidgets/QVBoxLayout>

#include <algorithm>
#include <cmath>

namespace
{
	const int MIN_RANGE(60); // ms around the hits in the plot

	const QColor COLOR_SLOW(90, 180, 255);
	const QColor COLOR_FAST(255, 170, 60);
	const QColor COLOR_UNUSED(140, 140, 140);

	QwtPlotCurve* createPoints(const QString& title, const QColor& color, QwtPlot* pPlot)
	{
		QwtPlotCurve* pCurve = new QwtPlotCurve(title);
		pCurve->setStyle(QwtPlotCurve::NoCurve);
		pCurve->setSymbol(new QwtSymbol(QwtSymbol::Ellipse, QBrush(color), QPen(color), QSize(8, 8)));
		pCurve->setLegendAttribute(QwtPlotCurve::LegendShowSymbol);
		pCurve->setRenderHint(QwtPlotItem::RenderAntialiased);
		pCurve->attach(pPlot);
		return pCurve;
	}

	QwtPlotCurve* createLine(const QColor& color, QwtPlot* pPlot)
	{
		QwtPlotCurve* pCurve = new QwtPlotCurve;
		pCurve->setPen(QPen(color, 2, Qt::DashLine));
		pCurve->setItemAttribute(QwtPlotItem::Legend, false);
		pCurve->attach(pPlot);
		return pCurve;
	}
}

SoundDelayLearnDlg::SoundDelayLearnDlg(Metronome* pMetronome, int current, QWidget* pParent): QDialog(pParent),
	_pMetronome(pMetronome),
	_learnMetronome(pMetronome),
	_current(current),
	_step(STEP_READY),
	_beat(0),
	_bStopped(false)
{
	setWindowTitle(tr("Learn the sound delay of the metronome"));
	resize(620, 640);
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
	_pLabelText->setMinimumHeight(5*fontMetrics().lineSpacing()); // The plot does not move
	pLayout->addWidget(_pLabelText);
	_pScore = new LearnScore(this);
	pLayout->addWidget(_pScore);

	_pProgress = new QProgressBar(this);
	_pProgress->setObjectName("progress");
	_pProgress->setRange(0, HIT_COUNT);
	_pProgress->setFormat(tr("%v / %m hits"));
	pLayout->addWidget(_pProgress);

	_pLabelHint = new QLabel(" ", this);
	_pLabelHint->setObjectName("labelHint");
	_pLabelHint->setWordWrap(true);
	pLayout->addWidget(_pLabelHint);

	_pPlot = new QwtPlot(this);
	_pPlot->setCanvasBackground(EProPlot::COLOR_BACKGROUND);
	_pPlot->setAxisScale(QwtPlot::xBottom, 0, 2*HIT_COUNT+1, 8);
	_pPlot->setAxisTitle(QwtPlot::xBottom, tr("Hits"));
	_pPlot->setAxisTitle(QwtPlot::yLeft, tr("After the click (ms)"));
	_pPlot->insertLegend(new QwtLegend(_pPlot), QwtPlot::BottomLegend);
	_pPlot->setMinimumHeight(240);
	QwtPlotGrid* pGrid = new QwtPlotGrid;
	pGrid->enableX(false);
	pGrid->setMajorPen(QPen(Qt::gray, 0, Qt::DotLine));
	pGrid->attach(_pPlot);
	_pPoints[SoundDelayLearner::PART_SLOW] = createPoints(tr("%1 bpm").arg(int(SLOW_TEMPO)), COLOR_SLOW, _pPlot);
	_pPoints[SoundDelayLearner::PART_FAST] = createPoints(tr("%1 bpm").arg(int(FAST_TEMPO)), COLOR_FAST, _pPlot);
	_pUnused = createPoints(tr("Not used"), COLOR_UNUSED, _pPlot);
	_pAverages[SoundDelayLearner::PART_SLOW] = createLine(COLOR_SLOW, _pPlot);
	_pAverages[SoundDelayLearner::PART_FAST] = createLine(COLOR_FAST, _pPlot);
	pLayout->addWidget(_pPlot, 1);

	QHBoxLayout* pButtons = new QHBoxLayout;
	pButtons->addStretch();
	_pButtonStart = new QPushButton(this);
	_pButtonStart->setObjectName("pushButtonStart");
	_pButtonStart->setIcon(Icons::get(Icons::PLAY));
	pButtons->addWidget(_pButtonStart);
	_pButtonApply = new QPushButton(tr("Apply"), this);
	_pButtonApply->setObjectName("pushButtonApply");
	pButtons->addWidget(_pButtonApply);
	QPushButton* pButtonCancel = new QPushButton(tr("Cancel"), this);
	pButtonCancel->setObjectName("pushButtonCancel");
	pButtons->addWidget(pButtonCancel);
	pLayout->addLayout(pButtons);

	_startTimer.setSingleShot(true);
	connect(&_startTimer, &QTimer::timeout, this, &SoundDelayLearnDlg::onCountEnd);
	connect(_pButtonStart, &QPushButton::clicked, this, &SoundDelayLearnDlg::onStart);
	connect(_pButtonApply, &QPushButton::clicked, this, &QDialog::accept);
	connect(pButtonCancel, &QPushButton::clicked, this, &QDialog::reject);
	connect(_pMetronome, &Metronome::signalRunning, this, &SoundDelayLearnDlg::onMetronomeRunning);
	setStep(STEP_READY);
}

SoundDelayLearnDlg::~SoundDelayLearnDlg()
{
	disconnect(_pMetronome, nullptr, this, nullptr);
}

void SoundDelayLearnDlg::onStart()
{
	_learner = SoundDelayLearner();
	_result = SoundDelayLearner::Result();
	_bStopped = false;
	setStep(STEP_COUNT_SLOW);
	_learnMetronome.start(SLOW_TEMPO);
}

/**
 * Without the clicks there is nothing to compare the hits with.
 */
void SoundDelayLearnDlg::onMetronomeRunning(bool state)
{
	if (!state && (isCounting() || isPlaying()))
	{
		// Also received when the metronome starts again at the other tempo
		QTimer::singleShot(0, this, [this]()
		{
			if (!_pMetronome->isRunning() && (isCounting() || isPlaying()))
			{
				_bStopped = true;
				setStep(STEP_READY);
			}
		});
	}
}

void SoundDelayLearnDlg::onBeat(int time, int type, int source)
{
	if (source!=MidiSession::SOURCE_METRONOME || MidiSession::getBeatType(type)==MidiSession::BEAT_WEAK || (!isCounting() && !isPlaying()))
	{
		return;
	}
	if (isPlaying())
	{
		const SoundDelayLearner::Part part = getPart();
		_learner.addBeat(part, time);
		if (_learner.getBeatCount(part)>HIT_COUNT) // The click after the last hit
		{
			setStep(_step==STEP_SLOW ? STEP_COUNT_FAST : STEP_RESULT);
			return;
		}
		_pScore->setBeat(_beat++%BEAT_COUNT, 2*_learnMetronome.getHalfBeat());
		showProgress();
		showPoints(); // The last hit can belong to this click
	}
	else
	{
		++_beat;
		const int count = _step==STEP_COUNT_SLOW ? BEAT_COUNT : 2*BEAT_COUNT; // More time to read the text
		if (_beat==count)
		{
			_startTimer.start(_learnMetronome.getHalfBeat());
		}
		showInstructions();
	}
}

/**
 * The user plays from the next click.
 */
void SoundDelayLearnDlg::onCountEnd()
{
	setStep(_step==STEP_COUNT_SLOW ? STEP_SLOW : STEP_FAST);
}

void SoundDelayLearnDlg::onHit(const MidiMessage& midiMessage)
{
	if (!isPlaying() || !midiMessage.isNoteOnMsg() || midiMessage.getValue()==0 || midiMessage.isIgnored())
	{
		return; // Not a real hit
	}
	_learner.addHit(getPart(), int(midiMessage.getTimestamp()));
	showProgress();
	showPoints();
}

void SoundDelayLearnDlg::setStep(Step step)
{
	const Step previous = _step;
	_step = step;
	_beat = 0;
	_startTimer.stop();
	if (step==STEP_RESULT)
	{
		_pMetronome->setRunning(false);
		_result = _learner.compute();
	}
	else if (step==STEP_COUNT_FAST && previous!=step)
	{
		_learnMetronome.start(FAST_TEMPO);
	}

	_pButtonStart->setText(step==STEP_READY && !_bStopped ? tr("Start") : tr("Retry")); // Also while playing
	_pButtonApply->setVisible(step==STEP_RESULT);
	_pButtonApply->setDefault(step==STEP_RESULT);
	_pButtonStart->setDefault(step==STEP_READY);
	if (step==STEP_RESULT)
	{
		_pScore->clear();
	}
	else
	{
		_pScore->setPattern(LearnScore::QUARTERS, Pad::SNARE);
	}
	if (isCounting() || (isPlaying() && _pMetronome->isRunning()))
	{
		_pScore->setBeat(0, 0); // The first note to play
	}
	showInstructions();
	showProgress();
	showPoints();
	if (step==STEP_RESULT)
	{
		showResult();
	}
}

void SoundDelayLearnDlg::showInstructions()
{
	const QString count = QString::number(BEAT_COUNT-(_beat+BEAT_COUNT-1)%BEAT_COUNT); // 4, 3, 2, 1, then the user plays
	const int tempo = getPart()==SoundDelayLearner::PART_SLOW ? SLOW_TEMPO : FAST_TEMPO;
	switch (_step)
	{
	case STEP_READY:
		{
			_pLabelTitle->setText(_bStopped ? tr("The metronome stopped") : tr("Play, eProDrums finds the delay"));
			_pLabelText->setText(_bStopped ? tr("The clicks are needed: check the sound of the metronome, then try again.")
				: tr("1. After a count of 4 beats, hit a pad exactly on each loud click that you hear, for 4 measures at %1 bpm.\n"
				"2. Then the same thing at %2 bpm.\n"
				"Use the pad that you want, and the headphones or the speakers of your sessions. Keep your sticks, the steps follow each other. "
				"Nothing changes before you click on Apply.").arg(int(SLOW_TEMPO)).arg(int(FAST_TEMPO)));
			break;
		}
	case STEP_COUNT_SLOW:
		{
			_pLabelTitle->setText(_beat ? tr("Get ready: %1").arg(count) : tr("Get ready..."));
			_pLabelText->setText(tr("After the count, hit a pad on each loud click."));
			break;
		}
	case STEP_COUNT_FAST:
		{
			_pLabelTitle->setText(_beat<=BEAT_COUNT ? tr("Stop, %1 bpm is next").arg(tempo) : tr("Get ready for %1 bpm: %2").arg(tempo).arg(count));
			_pLabelText->setText(tr("After the count, hit a pad on each loud click, like before."));
			break;
		}
	case STEP_SLOW:
	case STEP_FAST:
		{
			_pLabelTitle->setText(tr("One hit on each loud click"));
			_pLabelText->setText(tr("%1 bpm. Play exactly on the clicks that you hear, not before them.").arg(tempo));
			break;
		}
	default:
		{
			break;
		}
	}
}

void SoundDelayLearnDlg::showProgress()
{
	_pProgress->setValue(std::min(int(HIT_COUNT), int(_learner.getHits(getPart()).size())));
	_pProgress->setVisible(_step!=STEP_RESULT);
	if (_step!=STEP_RESULT)
	{
		_pLabelHint->setText(" ");
	}
}

/**
 * The slow tempo on the left, the fast one on the right.
 */
void SoundDelayLearnDlg::showPoints()
{
	QPolygonF unused;
	double lowest = 0, highest = 0;
	bool bFirst = true;
	for (int part=0; part<SoundDelayLearner::PART_COUNT; ++part)
	{
		QPolygonF points, average;
		const double first = part*HIT_COUNT+1;
		for (const SoundDelayLearner::Hit& hit : _learner.getHits(SoundDelayLearner::Part(part)))
		{
			(hit.bUsed ? points : unused).push_back(QPointF(first+hit.beat, hit.difference));
			lowest = bFirst ? hit.difference : std::min<double>(lowest, hit.difference);
			highest = bFirst ? hit.difference : std::max<double>(highest, hit.difference);
			bFirst = false;
		}
		const SoundDelayLearner::Stats& stats = _result.parts[part];
		if (_step==STEP_RESULT && stats.isFound())
		{
			average << QPointF(first-0.5, stats.average) << QPointF(first+HIT_COUNT-0.5, stats.average);
		}
		_pPoints[part]->setSamples(points);
		_pAverages[part]->setSamples(average);
	}
	_pUnused->setSamples(unused);

	// Always the same step, around the hits
	const double center = std::round((lowest+highest)/20)*10;
	const double range = std::max<double>(MIN_RANGE, std::ceil((highest-lowest)/20+1)*10);
	_pPlot->setAxisScale(QwtPlot::yLeft, center-range, center+range, range>MIN_RANGE ? 0 : 20);
	_pPlot->replot();
}

void SoundDelayLearnDlg::showResult()
{
	_pButtonApply->setEnabled(_result.bFound);
	const SoundDelayLearner::Stats& slow = _result.parts[SoundDelayLearner::PART_SLOW];
	const SoundDelayLearner::Stats& fast = _result.parts[SoundDelayLearner::PART_FAST];
	if (slow.count+fast.count==0)
	{
		_pLabelTitle->setText(tr("No hit received"));
		_pLabelText->setText(tr("Check that eProDrums receives the hits of your drum kit, then try again."));
		return;
	}

	const auto describe = [](int tempo, const SoundDelayLearner::Stats& stats)
	{
		const int average = int(std::lround(stats.average));
		const QString place = average<0 ? tr("%1 ms before the clicks").arg(-average) : tr("%1 ms after the clicks").arg(average);
		return !stats.isEnough() ? tr("%1 bpm: only %2 hits of %3 are near each other. Play one hit on each loud click.").arg(tempo).arg(stats.usedCount).arg(int(HIT_COUNT))
			: !stats.isRegular() ? tr("%1 bpm: your hits are %2 on average, but they are spread over \xC2\xB1 %3 ms. It is too much to find the delay.").arg(tempo).arg(place).arg(qRound(stats.deviation))
			: tr("%1 bpm: %2 on average, \xC2\xB1 %3 ms, with %4 hits.").arg(tempo).arg(place).arg(qRound(stats.deviation)).arg(stats.usedCount);
	};
	QStringList lines, hints;
	lines << describe(SLOW_TEMPO, slow) << describe(FAST_TEMPO, fast);
	if (_result.bFound)
	{
		_pLabelTitle->setText(tr("Sound delay: %1 ms").arg(_result.delay));
		lines << (_result.delay==_current ? tr("It is already the value of the metronome.") : tr("The value of the metronome is %1 ms now.").arg(_current));
		if (_result.bTempo)
		{
			hints << tr("Your averages are %1 ms apart at the two tempos. The delay of a sound card does not change with the tempo: a part of this value is your own playing. Try again, or keep it in mind.")
				.arg(qRound(std::abs(slow.average-fast.average)));
		}
		if (_result.bLimited)
		{
			hints << tr("Your average is out of the limits of this setting, from %1 to %2 ms.").arg(int(SoundDelayLearner::MIN_DELAY)).arg(int(SoundDelayLearner::MAX_DELAY));
		}
		else if (_result.delay<0)
		{
			hints << tr("You play before the clicks: it is not the sound card, which can only be late.");
		}
	}
	else
	{
		_pLabelTitle->setText(tr("Nothing found"));
		lines << tr("Try again: the value of the metronome stays at %1 ms.").arg(_current);
	}
	_pLabelText->setText(lines.join('\n'));
	_pLabelHint->setText(hints.isEmpty() ? QString(" ") : hints.join('\n'));
}
