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
#include "ForceLearnDlg.h"
#include "EProPlot.h"
#include "Icons.h"
#include "LearnScore.h"
#include "MidiMessage.h"
#include "MidiSession.h"
#include "Pad.h"
#include "PadLabel.h"

#include <qwt_legend.h>
#include <qwt_plot.h>
#include <qwt_plot_curve.h>
#include <qwt_plot_grid.h>
#include <qwt_symbol.h>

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
	const int MAX_VELOCITY(127);
	const int PAD(Pad::SNARE);
	const int MANY_HITS(12);	// Enough to see that the user has not understood

	const QColor COLOR_NORMAL(200, 200, 200);
	const QColor COLOR_ACCENT(255, 170, 60);
	const QColor COLOR_GHOST(90, 180, 255);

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

	QwtPlotCurve* createLimit(const QColor& color, QwtPlot* pPlot)
	{
		QwtPlotCurve* pCurve = new QwtPlotCurve;
		pCurve->setPen(QPen(color, 2, Qt::DashLine));
		pCurve->setItemAttribute(QwtPlotItem::Legend, false);
		pCurve->attach(pPlot);
		return pCurve;
	}
}

ForceLearnDlg::ForceLearnDlg(Metronome* pMetronome, const ScoreMatcher::ForceCheck& current, QWidget* pParent): QDialog(pParent),
	_pMetronome(pMetronome),
	_learnMetronome(pMetronome),
	_current(current),
	_step(STEP_READY),
	_beat(0),
	_lastTime(-1),
	_removedCount(0)
{
	setWindowTitle(tr("Learn the accents and the ghost notes"));
	resize(620, 660);
	QVBoxLayout* pLayout = new QVBoxLayout(this);
	pLayout->addWidget(new PadLabel(Pad::DICT_NAMES[PAD], Pad::getDefaultColor(Pad::Type(PAD)), this));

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
	_pPlot->setAxisScale(QwtPlot::yLeft, 0, MAX_VELOCITY+3, 20);
	_pPlot->setAxisTitle(QwtPlot::xBottom, tr("Hits"));
	_pPlot->setAxisTitle(QwtPlot::yLeft, tr("Velocity"));
	_pPlot->insertLegend(new QwtLegend(_pPlot), QwtPlot::BottomLegend);
	_pPlot->setMinimumHeight(240);
	QwtPlotGrid* pGrid = new QwtPlotGrid;
	pGrid->enableX(false);
	pGrid->setMajorPen(QPen(Qt::gray, 0, Qt::DotLine));
	pGrid->attach(_pPlot);
	_pAccents = createPoints(tr("Accents"), COLOR_ACCENT, _pPlot);
	_pNormals = createPoints(tr("Normal hits"), COLOR_NORMAL, _pPlot);
	_pGhosts = createPoints(tr("Ghost notes"), COLOR_GHOST, _pPlot);
	_pAccentLimit = createLimit(COLOR_ACCENT, _pPlot);
	_pGhostLimit = createLimit(COLOR_GHOST, _pPlot);
	pLayout->addWidget(_pPlot, 1);

	QHBoxLayout* pButtons = new QHBoxLayout;
	pButtons->addWidget(new QLabel(tr("Tempo"), this));
	_pSpinBoxTempo = new QDoubleSpinBox(this);
	_pSpinBoxTempo->setObjectName("spinBoxTempo");
	_pSpinBoxTempo->setDecimals(0);
	_pSpinBoxTempo->setRange(40, 100); // Enough time between two hits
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

	_startTimer.setSingleShot(true);
	connect(&_startTimer, &QTimer::timeout, this, &ForceLearnDlg::onCountEnd);
	connect(_pButtonStart, &QPushButton::clicked, this, &ForceLearnDlg::onStart);
	connect(_pButtonNext, &QPushButton::clicked, this, &ForceLearnDlg::onNext);
	connect(_pButtonApply, &QPushButton::clicked, this, &QDialog::accept);
	connect(pButtonCancel, &QPushButton::clicked, this, &QDialog::reject);
	connect(_pMetronome, &Metronome::signalRunning, this, &ForceLearnDlg::onMetronomeRunning);
	setStep(STEP_READY);
}

ForceLearnDlg::~ForceLearnDlg()
{
	disconnect(_pMetronome, nullptr, this, nullptr);
}

void ForceLearnDlg::onStart()
{
	_learner = ForceLearner();
	_result = ForceLearner::Result();
	_otherPad.clear();
	_lastTime = -1;
	_removedCount = 0;
	setStep(STEP_COUNT_ACCENTS);
	_learnMetronome.start(_pSpinBoxTempo->value());
}

void ForceLearnDlg::onNext()
{
	setStep(_step==STEP_COUNT_ACCENTS || _step==STEP_ACCENTS ? STEP_COUNT_GHOSTS : STEP_RESULT);
}

/**
 * Without the sound of the metronome, there is no count: the hits are used at once.
 */
void ForceLearnDlg::onMetronomeRunning(bool state)
{
	if (!state && isCounting() && !_pMetronome->isClockMode())
	{
		// Also received when startMetronome() stops the previous rhythm
		QTimer::singleShot(0, this, [this]()
		{
			if (!_pMetronome->isRunning() && isCounting())
			{
				onCountEnd();
			}
		});
	}
}

void ForceLearnDlg::onBeat(int time, int type, int source)
{
	if (source!=MidiSession::SOURCE_METRONOME || (!isCounting() && !isPlaying()))
	{
		return;
	}
	const bool bBeat = MidiSession::getBeatType(type)!=MidiSession::BEAT_WEAK;
	_learner.addBeat(time, bBeat);
	if (isPlaying())
	{
		if (bBeat)
		{
			_pScore->setBeat(_beat++%BEAT_COUNT, 2*_learnMetronome.getHalfBeat());
		}
		showPoints(); // The last hit can belong to this beat
	}
	else if (bBeat)
	{
		++_beat;
		const int count = _step==STEP_COUNT_ACCENTS ? BEAT_COUNT : 2*BEAT_COUNT; // More time to read the text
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
void ForceLearnDlg::onCountEnd()
{
	setStep(_step==STEP_COUNT_ACCENTS ? STEP_ACCENTS : STEP_GHOSTS);
}

void ForceLearnDlg::onHit(const MidiMessage& midiMessage)
{
	const int time = midiMessage.getTimestamp();
	if (!isPlaying() || !midiMessage.isNoteOnMsg() || midiMessage.getValue()==0)
	{
		return;
	}
	if (midiMessage.getIgnoreReason()==MidiMessage::IGNORED_BECAUSE_MASK_TIME || midiMessage.getIgnoreReason()==MidiMessage::IGNORED_BECAUSE_RETRIG)
	{
		return; // Not a real hit
	}

	if (midiMessage.inputPadType!=PAD)
	{
		const std::map<int, QString>::const_iterator it = Pad::DICT_NAMES.find(midiMessage.inputPadType);
		_otherPad = it!=Pad::DICT_NAMES.end() ? it->second : QString();
		showProgress();
		return;
	}
	if (time==_lastTime)
	{
		return; // A ghost note is ignored, then sent if it is the beginning of a flam
	}
	_lastTime = time;
	_otherPad.clear();
	if (midiMessage.getIgnoreReason()==MidiMessage::IGNORED_BECAUSE_GHOST)
	{
		++_removedCount;
	}

	const ForceLearner::Part part = _step==STEP_ACCENTS ? ForceLearner::PART_ACCENTS : ForceLearner::PART_GHOSTS;
	_learner.addHit(part, time, midiMessage.getValue());
	showProgress();
	showPoints();
	if (_learner.getHitCount(part)>=HIT_COUNT)
	{
		setStep(_step==STEP_ACCENTS ? STEP_COUNT_GHOSTS : STEP_RESULT);
	}
}

void ForceLearnDlg::setStep(Step step)
{
	_step = step;
	_beat = 0;
	_startTimer.stop();
	if (step==STEP_RESULT)
	{
		_pMetronome->setRunning(false);
		_result = _learner.compute(_current);
	}

	_pButtonStart->setText(step==STEP_READY ? tr("Start") : tr("Retry")); // Also while playing
	_pButtonNext->setVisible(isCounting() || isPlaying());
	_pButtonNext->setText(step==STEP_COUNT_ACCENTS || step==STEP_ACCENTS ? tr("Skip the accents") : tr("Skip the ghost notes"));
	_pButtonApply->setVisible(step==STEP_RESULT);
	_pButtonApply->setDefault(step==STEP_RESULT);
	_pButtonStart->setDefault(step==STEP_READY);
	if (step==STEP_RESULT)
	{
		_pScore->clear();
	}
	else
	{
		_pScore->setPattern(step==STEP_COUNT_GHOSTS || step==STEP_GHOSTS ? LearnScore::GHOST_NOTES : LearnScore::ACCENTS, PAD);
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

void ForceLearnDlg::showInstructions()
{
	const QString count = QString::number(BEAT_COUNT-(_beat+BEAT_COUNT-1)%BEAT_COUNT); // 4, 3, 2, 1, then the user plays
	switch (_step)
	{
	case STEP_READY:
		{
			_pLabelTitle->setText(tr("Play, eProDrums finds the settings"));
			_pLabelText->setText(tr("1. After a count of 4 beats, play the snare on all the clicks: an accent on the loud ones, a normal hit on the soft ones.\n"
				"2. Then a normal hit on the loud clicks, a ghost note on the soft ones.\n"
				"Play like in your exercises. Keep your sticks, the steps follow each other. Nothing changes before you click on Apply."));
			break;
		}
	case STEP_COUNT_ACCENTS:
		{
			_pLabelTitle->setText(_beat ? tr("Get ready: %1").arg(count) : tr("Get ready..."));
			_pLabelText->setText(tr("After the count, play an accent on the loud clicks, and a normal hit on the soft ones."));
			break;
		}
	case STEP_ACCENTS:
		{
			_pLabelTitle->setText(tr("ACCENT, normal, ACCENT, normal..."));
			_pLabelText->setText(tr("An accent on the loud clicks, a normal hit on the soft ones."));
			break;
		}
	case STEP_COUNT_GHOSTS:
		{
			_pLabelTitle->setText(_beat<=BEAT_COUNT ? tr("Stop, the ghost notes are next") : tr("Get ready for the ghost notes: %1").arg(count));
			_pLabelText->setText(tr("After the count, play a normal hit on the loud clicks, and a ghost note on the soft ones."));
			break;
		}
	case STEP_GHOSTS:
		{
			_pLabelTitle->setText(tr("Normal, ghost, normal, ghost..."));
			_pLabelText->setText(tr("A normal hit on the loud clicks, a ghost note on the soft ones."));
			break;
		}
	default:
		{
			break;
		}
	}
}

void ForceLearnDlg::showProgress()
{
	const ForceLearner::Part part = _step==STEP_COUNT_GHOSTS || _step==STEP_GHOSTS ? ForceLearner::PART_GHOSTS : ForceLearner::PART_ACCENTS;
	_pProgress->setValue(std::min(int(HIT_COUNT), _learner.getHitCount(part)));
	_pProgress->setVisible(_step!=STEP_RESULT);

	QString hint;
	if (!_otherPad.isEmpty())
	{
		hint = tr("You hit %1, play on %2.").arg(_otherPad, Pad::DICT_NAMES[PAD]);
	}
	else if (isPlaying())
	{
		const std::vector<ForceLearner::Hit> hits = _learner.getHits(part);
		const int beatCount = int(std::count_if(hits.begin(), hits.end(), [](const ForceLearner::Hit& hit) {return hit.bBeat;}));
		if (int(hits.size())>=MANY_HITS && beatCount*4>int(hits.size())*3)
		{
			hint = tr("Play also on the soft clicks, between the beats.");
		}
	}
	_pLabelHint->setText(hint.isEmpty() ? QString(" ") : hint);
}

/**
 * The accents on the left, the ghost notes on the right.
 */
void ForceLearnDlg::showPoints()
{
	QPolygonF normals, accents, ghosts;
	for (ForceLearner::Part part : {ForceLearner::PART_ACCENTS, ForceLearner::PART_GHOSTS})
	{
		double x = part==ForceLearner::PART_ACCENTS ? 1 : HIT_COUNT+1;
		for (const ForceLearner::Hit& hit : _learner.getHits(part))
		{
			QPolygonF& rPoints = hit.bBeat==(part==ForceLearner::PART_GHOSTS) ? normals : hit.bBeat ? accents : ghosts;
			rPoints.push_back(QPointF(x++, hit.velocity));
		}
	}
	_pNormals->setSamples(normals);
	_pAccents->setSamples(accents);
	_pGhosts->setSamples(ghosts);

	QPolygonF accentLimit, ghostLimit;
	if (_step==STEP_RESULT && _result.bAccents)
	{
		const double y = _result.check.getAccentLimit(_result.normalVelocity);
		accentLimit << QPointF(0, y) << QPointF(HIT_COUNT+0.5, y);
	}
	if (_step==STEP_RESULT && _result.bGhosts)
	{
		ghostLimit << QPointF(HIT_COUNT+0.5, _result.check.ghostLimit) << QPointF(2*HIT_COUNT+1, _result.check.ghostLimit);
	}
	_pAccentLimit->setSamples(accentLimit);
	_pGhostLimit->setSamples(ghostLimit);
	_pPlot->replot();
}

void ForceLearnDlg::showResult()
{
	_pButtonApply->setEnabled(_result.bAccents || _result.bGhosts);
	if (_learner.getHitCount(ForceLearner::PART_ACCENTS)+_learner.getHitCount(ForceLearner::PART_GHOSTS)==0)
	{
		_pLabelTitle->setText(tr("No hit received"));
		_pLabelText->setText(tr("Check that eProDrums receives the hits of the pad %1, then try again.").arg(Pad::DICT_NAMES[PAD]));
		return;
	}

	_pLabelTitle->setText(_result.bAccents && _result.bGhosts ? tr("Accents +%1 %, ghost notes under %2").arg(_result.check.accentPercent).arg(_result.check.ghostLimit)
		: _result.bAccents ? tr("Accents +%1 %").arg(_result.check.accentPercent)
		: _result.bGhosts ? tr("Ghost notes under %1").arg(_result.check.ghostLimit) : tr("Nothing found"));
	QStringList lines, hints;
	if (_result.bAccents)
	{
		lines << tr("%1 accents of %2 are loud enough with this value.").arg(_result.rightAccents).arg(_result.accentCount);
	}
	else if (_learner.getHitCount(ForceLearner::PART_ACCENTS)>0)
	{
		lines << tr("Accents: they are not louder than your normal hits, the value stays at +%1 %.").arg(_current.accentPercent);
	}
	if (_result.bGhosts)
	{
		lines << tr("%1 ghost notes of %2 are soft enough with this value.").arg(_result.rightGhosts).arg(_result.ghostCount);
	}
	else if (_learner.getHitCount(ForceLearner::PART_GHOSTS)>0)
	{
		lines << tr("Ghost notes: they are not softer than your normal hits, the value stays at %1.").arg(_current.ghostLimit);
	}
	if (_result.bTooLoud)
	{
		hints << tr("Your normal hits have a velocity of %1, and the maximum is 127: there is almost no room for the accents. Lower the gain of the snare in your drum module until a normal hit is around 80 or 90, then try again.")
			.arg(_result.normalVelocity);
	}
	if (_removedCount>0)
	{
		hints << tr("The limit of the ghost notes in the settings of the snare removes %1 of these hits: the exercises will not count them.").arg(_removedCount);
	}
	_pLabelText->setText(lines.join('\n'));
	_pLabelHint->setText(hints.isEmpty() ? QString(" ") : hints.join('\n'));
}
