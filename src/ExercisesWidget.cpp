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
#include "ExercisesWidget.h"
#include "Icons.h"
#include "Pad.h"
#include "ScoreView.h"

#include <QtCore/QEvent>
#include <QtCore/QTimer>
#include <QtGui/QClipboard>
#include <QtGui/QGuiApplication>
#include <QtWidgets/QCheckBox>
#include <QtWidgets/QGridLayout>
#include <QtWidgets/QGroupBox>
#include <QtWidgets/QHBoxLayout>
#include <QtWidgets/QHeaderView>
#include <QtWidgets/QLabel>
#include <QtWidgets/QListWidget>
#include <QtWidgets/QPushButton>
#include <QtWidgets/QSpinBox>
#include <QtWidgets/QTableWidget>
#include <QtWidgets/QVBoxLayout>

namespace
{
	const int DEFAULT_TEMPO(90);
	const int MAX_REPEATS(99);
	const int WAIT_PROPOSAL(600);	///< In ms
	enum Column {COLUMN_PAD, COLUMN_RIGHT, COLUMN_AVERAGE, COLUMN_DEVIATION, COLUMN_COUNT};
}

ExercisesWidget::ExercisesWidget(ExercisePlayer* pPlayer, QWidget* pParent): QWidget(pParent),
	_pPlayer(pPlayer),
	_bBusy(false)
{
	QVBoxLayout* pLayout = new QVBoxLayout(this);

	// The most useful things first: the dock is often small
	_pGroupProposal = new QGroupBox(this);
	_pGroupProposal->setObjectName("groupProposal");
	QVBoxLayout* pProposal = new QVBoxLayout(_pGroupProposal);
	_pLabelProposal = new QLabel(this);
	_pLabelProposal->setObjectName("labelProposal");
	_pLabelProposal->setTextFormat(Qt::RichText);
	_pLabelProposal->setWordWrap(true);
	_pLabelProposal->setOpenExternalLinks(false);
	pProposal->addWidget(_pLabelProposal);
	QHBoxLayout* pChoice = new QHBoxLayout;
	QPushButton* pButtonApply = new QPushButton(tr("Apply"), this);
	pButtonApply->setObjectName("buttonApplyProposal");
	pButtonApply->setToolTip(tr("Edit > Undo cancels the changes of a slot"));
	QPushButton* pButtonReject = new QPushButton(tr("Do Not Change"), this);
	pButtonReject->setObjectName("buttonRejectProposal");
	connect(pButtonApply, &QPushButton::clicked, this, [this]() {emit signalProposal(true);});
	connect(pButtonReject, &QPushButton::clicked, this, [this]() {emit signalProposal(false);});
	pChoice->addWidget(pButtonApply);
	pChoice->addWidget(pButtonReject);
	pChoice->addStretch(1);
	pProposal->addLayout(pChoice);
	_pGroupProposal->hide();
	pLayout->addWidget(_pGroupProposal);

	QGridLayout* pGrid = new QGridLayout;
	_pSpinBoxTempo = new QSpinBox(this);
	_pSpinBoxTempo->setObjectName("spinBoxTempo");
	_pSpinBoxTempo->setRange(ExercisePlayer::MIN_TEMPO, ExercisePlayer::MAX_TEMPO);
	_pSpinBoxTempo->setValue(DEFAULT_TEMPO);
	_pSpinBoxTempo->setSuffix(tr(" bpm"));
	_pSpinBoxTempo->setToolTip(tr("Tempo of the exercise. Your metronome keeps its own tempo"));
	pGrid->addWidget(_pSpinBoxTempo, 0, 1);
	_pSpinBoxRepeat = new QSpinBox(this);
	_pSpinBoxRepeat->setObjectName("spinBoxRepeat");
	_pSpinBoxRepeat->setRange(0, MAX_REPEATS);
	_pSpinBoxRepeat->setSpecialValueText(tr("Until Stop"));
	_pSpinBoxRepeat->setPrefix(tr("x "));
	_pSpinBoxRepeat->setValue(1);
	_pSpinBoxRepeat->setToolTip(tr("How many times the whole score is played, without a pause"));
	pGrid->addWidget(_pSpinBoxRepeat, 0, 2);
	pGrid->setColumnStretch(0, 1);
	pLayout->addLayout(pGrid);
	for (QSpinBox* pSpinBox : {_pSpinBoxTempo, _pSpinBoxRepeat})
	{
		pSpinBox->setFocusPolicy(Qt::StrongFocus);
		pSpinBox->installEventFilter(this);
	}

	_pButtonPlay = new QPushButton(this);
	_pButtonPlay->setObjectName("buttonPlayExercise");
	connect(_pButtonPlay, &QPushButton::clicked, this, &ExercisesWidget::togglePlay);
	connect(_pSpinBoxTempo, &QSpinBox::valueChanged, this, &ExercisesWidget::signalTempoChanged);
	pGrid->addWidget(_pButtonPlay, 0, 0);

	_pLabelProgress = new QLabel(this);
	_pLabelProgress->setObjectName("labelProgress");
	_pLabelProgress->setWordWrap(true);
	_pLabelProgress->hide();
	pLayout->addWidget(_pLabelProgress);

	_pLabelResult = new QLabel(this);
	_pLabelResult->setObjectName("labelResult");
	_pLabelResult->setWordWrap(true);
	pLayout->addWidget(_pLabelResult);
	_pList = new QListWidget(this);
	_pList->setObjectName("listExercises");
	_pList->setMinimumHeight(6*fontMetrics().lineSpacing());
	pLayout->addWidget(_pList, 2);
	connect(_pList, &QListWidget::currentRowChanged, this, [this](int row)
	{
		if (row>=0)
		{
			emit signalExerciseChosen(row);
		}
	});

	QHBoxLayout* pFiles = new QHBoxLayout;
	QPushButton* pButtonOpen = new QPushButton(Icons::get(Icons::OPEN), tr("Open..."), this);
	pButtonOpen->setObjectName("buttonOpenExercise");
	pButtonOpen->setToolTip(tr("Open a drum score of LilyPond (.ly) or a saved result (.exercise). It can also be dropped on the window"));
	connect(pButtonOpen, &QPushButton::clicked, this, &ExercisesWidget::signalOpen);
	pFiles->addWidget(pButtonOpen);
	_pButtonPrint = new QPushButton(Icons::get(Icons::TEMPLATE), tr("Print..."), this);
	_pButtonPrint->setObjectName("buttonPrint");
	_pButtonPrint->setToolTip(tr("Print the score, or save it as a PDF file"));
	connect(_pButtonPrint, &QPushButton::clicked, this, &ExercisesWidget::signalPrint);
	pFiles->addWidget(_pButtonPrint);
	pFiles->addStretch(1);
	pLayout->addLayout(pFiles);

	QHBoxLayout* pResult = new QHBoxLayout;
	_pButtonFind = new QPushButton(Icons::get(Icons::SETTINGS), tr("Find Hi-hat Settings"), this);
	_pButtonFind->setObjectName("buttonFindSettings");
	_pButtonFind->setToolTip(tr("Try other hi-hat settings with the hits of this result. Nothing is changed without your agreement"));
	connect(_pButtonFind, &QPushButton::clicked, this, &ExercisesWidget::signalFindSettings);
	pResult->addWidget(_pButtonFind);
	_pButtonSave = new QPushButton(Icons::get(Icons::SAVE), tr("Save Result..."), this);
	_pButtonSave->setObjectName("buttonSaveResult");
	_pButtonSave->setToolTip(tr("Save the score and your hits in one file, to open it later or on another computer"));
	connect(_pButtonSave, &QPushButton::clicked, this, &ExercisesWidget::signalSave);
	pResult->addWidget(_pButtonSave);
	pResult->addStretch(1);
	pLayout->addLayout(pResult);

	_pCheckBoxColors = new QCheckBox(tr("Colors while playing"), this);
	_pCheckBoxColors->setObjectName("checkBoxColors");
	_pCheckBoxColors->setToolTip(tr("Color of each note just after the hit: green right, red wrong, orange no hit.\nThe colors are always visible at the end of the exercise"));
	connect(_pCheckBoxColors, &QCheckBox::toggled, this, &ExercisesWidget::signalLiveColors);
	pLayout->addWidget(_pCheckBoxColors);

	_pTable = new QTableWidget(0, COLUMN_COUNT, this);
	_pTable->setObjectName("tableResult");
	_pTable->setHorizontalHeaderLabels({tr("Pad"), tr("Right"), tr("Average"), tr("Spread")});
	_pTable->horizontalHeaderItem(COLUMN_AVERAGE)->setToolTip(tr("Average time between the note and the hit, in ms.\nPositive: late, negative: early"));
	_pTable->horizontalHeaderItem(COLUMN_DEVIATION)->setToolTip(tr("Spread of the hits around the average, in ms.\nSmall: regular hits"));
	_pTable->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
	_pTable->verticalHeader()->hide();
	_pTable->verticalHeader()->setDefaultSectionSize(fontMetrics().height()+6);
	_pTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
	_pTable->setSelectionMode(QAbstractItemView::NoSelection);
	_pTable->setMinimumHeight(6*fontMetrics().lineSpacing());
	pLayout->addWidget(_pTable, 1);

	QHBoxLayout* pAssistant = new QHBoxLayout;
	_pCheckBoxAssistant = new QCheckBox(tr("Connect an assistant"), this);
	_pCheckBoxAssistant->setObjectName("checkBoxAssistant");
	_pCheckBoxAssistant->setToolTip(tr("An assistant on this computer (Claude, Gemini...) can use eProDrums with the MCP protocol: exercises, sessions, metronome, settings...\n"
			"It can't change your settings or your files without your agreement"));
	connect(_pCheckBoxAssistant, &QCheckBox::clicked, this, &ExercisesWidget::signalAssistant);
	pAssistant->addWidget(_pCheckBoxAssistant);
	pAssistant->addStretch(1);
	_pButtonCopy = new QPushButton(Icons::get(Icons::COPY), tr("Copy Address"), this);
	_pButtonCopy->setObjectName("buttonCopyAddress");
	connect(_pButtonCopy, &QPushButton::clicked, this, [this]() {QGuiApplication::clipboard()->setText(_pLabelAddress->text());});
	pAssistant->addWidget(_pButtonCopy);
	pLayout->addLayout(pAssistant);
	_pLabelAddress = new QLabel(this);
	_pLabelAddress->setObjectName("labelAddress");
	_pLabelAddress->setTextInteractionFlags(Qt::TextSelectableByMouse);
	pLayout->addWidget(_pLabelAddress);
	_pCheckBoxDirect = new QCheckBox(tr("It can change the settings without asking"), this);
	_pCheckBoxDirect->setObjectName("checkBoxAssistantDirect");
	_pCheckBoxDirect->setToolTip(tr("Unchecked: you accept or reject each change.\n"
			"Checked: the settings are changed at once. eProDrums still asks before it replaces a file or the drum kit"));
	connect(_pCheckBoxDirect, &QCheckBox::clicked, this, &ExercisesWidget::signalAssistantDirect);
	pLayout->addWidget(_pCheckBoxDirect);
	setAssistant(false, QString());

	connect(pPlayer, &ExercisePlayer::signalScoreChanged, this, &ExercisesWidget::onScoreChanged);
	connect(pPlayer, &ExercisePlayer::signalStateChanged, this, &ExercisesWidget::onStateChanged);
	connect(pPlayer, &ExercisePlayer::signalReportChanged, this, &ExercisesWidget::updateReport);
	onStateChanged();
	updateReport();
}

ExercisesWidget::~ExercisesWidget()
{
}

void ExercisesWidget::setExercises(const QStringList& names, int providedCount)
{
	const QSignalBlocker blocker(_pList);
	const int row = _pList->currentRow();
	_pList->clear();
	for (int i=0; i<names.size(); ++i)
	{
		QListWidgetItem* pItem = new QListWidgetItem(Icons::get(i<providedCount ? Icons::DRUM : Icons::OPEN), names[i], _pList);
		pItem->setToolTip(names[i]);
	}
	_pList->setCurrentRow(row);
}

void ExercisesWidget::setCurrentExercise(int index)
{
	const QSignalBlocker blocker(_pList);
	_pList->setCurrentRow(index);
}

void ExercisesWidget::setLiveColors(bool state)
{
	_pCheckBoxColors->setChecked(state);
}

bool ExercisesWidget::isLiveColors() const
{
	return _pCheckBoxColors->isChecked();
}

void ExercisesWidget::setRepeatCount(int count)
{
	_pSpinBoxRepeat->setValue(count);
}

void ExercisesWidget::setTempo(int tempo)
{
	_pSpinBoxTempo->setValue(tempo);
}

int ExercisesWidget::getTempo() const
{
	return _pSpinBoxTempo->value();
}

int ExercisesWidget::getRepeatCount() const
{
	return _pSpinBoxRepeat->value();
}

QString ExercisesWidget::getResultText() const
{
	return _pLabelResult->text();
}

void ExercisesWidget::togglePlay()
{
	if (_pPlayer->isPlaying())
	{
		_pPlayer->stop();
	}
	else if (_pButtonPlay->isEnabled())
	{
		emit signalPlay(_pSpinBoxTempo->value(), _pSpinBoxRepeat->value());
	}
}

void ExercisesWidget::setProgress(const QString& message)
{
	_bBusy = !message.isEmpty();
	_pLabelProgress->setText(message);
	_pLabelProgress->setVisible(_bBusy);
	onStateChanged();
}

void ExercisesWidget::setAssistant(bool bEnabled, const QString& address)
{
	_pCheckBoxAssistant->setChecked(bEnabled);
	_pLabelAddress->setText(address);
	_pLabelAddress->setVisible(!address.isEmpty());
	_pButtonCopy->setVisible(!address.isEmpty());
	_pCheckBoxDirect->setVisible(!address.isEmpty());
}

void ExercisesWidget::setAssistantDirect(bool state)
{
	_pCheckBoxDirect->setChecked(state);
}

bool ExercisesWidget::eventFilter(QObject* pObject, QEvent* pEvent)
{
	if (pEvent->type()==QEvent::Wheel)
	{
		pEvent->ignore();
		return true;
	}
	return QWidget::eventFilter(pObject, pEvent);
}

void ExercisesWidget::onScoreChanged()
{
	const Score& score = _pPlayer->getScore();
	if (_pPlayer->getTake().tempo>0)
	{
		setTempo(qRound(_pPlayer->getTake().tempo));
	}
	else if (score.getTempo()>0)
	{
		setTempo(qRound(score.getTempo()));
	}
}

void ExercisesWidget::onStateChanged()
{
	const bool bPlaying = _pPlayer->isPlaying();
	_pButtonPlay->setText(bPlaying ? tr("Stop") : tr("Play the Exercise"));
	_pButtonPlay->setIcon(Icons::get(bPlaying ? Icons::STOP : Icons::PLAY));
	_pButtonPlay->setEnabled(_pPlayer->getState()!=ExercisePlayer::EMPTY && !_bBusy);
	_pButtonPrint->setEnabled(_pPlayer->getState()!=ExercisePlayer::EMPTY);
	_pList->setEnabled(!bPlaying && !_bBusy);
	_pSpinBoxTempo->setEnabled(!bPlaying);
	_pSpinBoxRepeat->setEnabled(!bPlaying);
	_pButtonSave->setEnabled(_pPlayer->getState()==ExercisePlayer::FINISHED);
	_pButtonFind->setEnabled(_pPlayer->getState()==ExercisePlayer::FINISHED && _pPlayer->getReport().pads.count(Pad::HIHAT)>0);
}

void ExercisesWidget::updateReport()
{
	const ScoreMatcher::Report& report = _pPlayer->getReport();
	if (report.all.count==0)
	{
		_pLabelResult->setText(_pPlayer->isPlaying() && !_pPlayer->isCompared() ? tr("Click on Start to compare your hits with the score.") : QString());
	}
	else
	{
		QStringList errors;
		const auto addError = [&errors](int count, const QString& text)
		{
			if (count>0)
			{
				errors << text.arg(count);
			}
		};
		addError(report.counts[ScoreMatcher::WRONG_HIHAT], tr("open/closed: %1"));
		addError(report.counts[ScoreMatcher::WRONG_PAD], tr("other pad: %1"));
		addError(report.counts[ScoreMatcher::REMOVED], tr("removed by the settings: %1"));
		addError(report.counts[ScoreMatcher::MISSING], tr("no hit: %1"));
		addError(int(report.extraHits.size()), tr("extra hits: %1"));
		_pLabelResult->setText(tr("<b>%1 % right</b> (%2 of %3)").arg(100.*report.all.right/report.all.count, 0, 'f', 0).arg(report.all.right).arg(report.all.count)
				+(errors.isEmpty() ? QString() : "<br>"+errors.join(", ")));
	}

	_pTable->setRowCount(int(report.pads.size()));
	int row = 0;
	for (const auto& pad : report.pads)
	{
		const ScoreMatcher::Stats& stats = pad.second;
		const QStringList texts = {Pad::DICT_NAMES[pad.first], QString("%1 / %2").arg(stats.right).arg(stats.count),
				QString("%1%2").arg(qRound(stats.average)>0 ? "+" : "").arg(qRound(stats.average)), QString::number(qRound(stats.deviation))};
		for (int column=0; column<COLUMN_COUNT; ++column)
		{
			QTableWidgetItem* pItem = _pTable->item(row, column);
			if (!pItem)
			{
				pItem = new QTableWidgetItem;
				pItem->setTextAlignment(column==COLUMN_PAD ? Qt::AlignLeft | Qt::AlignVCenter : Qt::AlignCenter);
				_pTable->setItem(row, column, pItem);
			}
			pItem->setText(texts[column]);
		}
		++row;
	}
}

void ExercisesWidget::showProposal(const QString& title, const QString& text, bool bWait)
{
	if (bWait)
	{
		_pGroupProposal->setEnabled(false);
		QTimer::singleShot(WAIT_PROPOSAL, _pGroupProposal, [this]() {_pGroupProposal->setEnabled(true);});
	}
	_pGroupProposal->setTitle(title);
	_pLabelProposal->setText(text);
	_pGroupProposal->show();
}

void ExercisesWidget::hideProposal()
{
	_pGroupProposal->hide();
}
