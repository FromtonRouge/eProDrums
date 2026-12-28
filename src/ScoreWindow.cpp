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

#include "ScoreWindow.h"
#include "ExercisePlayer.h"
#include "ExercisesWidget.h"
#include "Icons.h"
#include "ScoreView.h"

#include <QtGui/QCloseEvent>
#include <QtGui/QScreen>
#include <QtGui/QShortcut>
#include <QtWidgets/QHBoxLayout>
#include <QtWidgets/QLabel>
#include <QtWidgets/QPushButton>
#include <QtWidgets/QSpinBox>
#include <QtWidgets/QVBoxLayout>

ScoreWindow::ScoreWindow(ExercisePlayer* pPlayer, ExercisesWidget* pWidget, QWidget* pParent): QWidget(pParent, Qt::Window),
	_pPlayer(pPlayer),
	_pWidget(pWidget)
{
	setObjectName("scoreWindow");
	setWindowTitle(tr("Score"));
	_pLayout = new QVBoxLayout(this);
	_pLayout->setContentsMargins(0, 0, 0, 0);
	_pLayout->setSpacing(0);

	QHBoxLayout* pBar = new QHBoxLayout;
	pBar->setContentsMargins(8, 6, 8, 6);
	_pButtonPlay = new QPushButton(this);
	_pButtonPlay->setObjectName("buttonPlayFullScreen");
	_pButtonPlay->setToolTip(tr("Space"));
	_pButtonPlay->setFocusPolicy(Qt::NoFocus); // The keys are for the window
	connect(_pButtonPlay, &QPushButton::clicked, pWidget, &ExercisesWidget::togglePlay);
	pBar->addWidget(_pButtonPlay);
	_pButtonPrevious = new QPushButton(Icons::get(Icons::PREVIOUS), tr("Previous"), this);
	_pButtonPrevious->setObjectName("buttonPreviousFullScreen");
	connect(_pButtonPrevious, &QPushButton::clicked, pWidget, &ExercisesWidget::signalPrevious);
	_pButtonNext = new QPushButton(Icons::get(Icons::NEXT), tr("Next"), this);
	_pButtonNext->setObjectName("buttonNextFullScreen");
	connect(_pButtonNext, &QPushButton::clicked, pWidget, &ExercisesWidget::signalNext);
	for (QPushButton* pButton : {_pButtonPrevious, _pButtonNext})
	{
		pButton->setFocusPolicy(Qt::NoFocus);
		pBar->addWidget(pButton);
	}
	connect(pWidget, &ExercisesWidget::signalNeighborsChanged, this, &ScoreWindow::updateControls);

	_pSpinBoxTempo = new QSpinBox(this);
	_pSpinBoxTempo->setObjectName("spinBoxTempoFullScreen");
	_pSpinBoxTempo->setRange(ExercisePlayer::MIN_TEMPO, ExercisePlayer::MAX_TEMPO);
	_pSpinBoxTempo->setSuffix(tr(" bpm"));
	_pSpinBoxTempo->setFocusPolicy(Qt::ClickFocus);
	_pSpinBoxTempo->installEventFilter(pWidget); // The wheel never changes a value
	connect(_pSpinBoxTempo, &QSpinBox::valueChanged, pWidget, &ExercisesWidget::setTempo);
	connect(pWidget, &ExercisesWidget::signalTempoChanged, _pSpinBoxTempo, &QSpinBox::setValue);
	pBar->addWidget(_pSpinBoxTempo);

	_pLabelTitle = new QLabel(this);
	pBar->addSpacing(12);
	pBar->addWidget(_pLabelTitle);
	_pLabelResult = new QLabel(this);
	_pLabelResult->setObjectName("labelResultFullScreen");
	_pLabelResult->setAlignment(Qt::AlignCenter);
	pBar->addWidget(_pLabelResult, 1);

	QPushButton* pButtonLeave = new QPushButton(Icons::get(Icons::CLOSE), tr("Leave Full Screen (Esc)"), this);
	pButtonLeave->setObjectName("buttonLeaveFullScreen");
	pButtonLeave->setFocusPolicy(Qt::NoFocus);
	connect(pButtonLeave, &QPushButton::clicked, this, &ScoreWindow::signalLeft);
	pBar->addWidget(pButtonLeave);
	_pLayout->addLayout(pBar);

	for (const int key : {int(Qt::Key_Escape), int(Qt::Key_F11)})
	{
		connect(new QShortcut(QKeySequence(key), this), &QShortcut::activated, this, &ScoreWindow::signalLeft);
	}
	connect(new QShortcut(QKeySequence(Qt::Key_Space), this), &QShortcut::activated, _pButtonPlay, [this]() {_pButtonPlay->click();});

	connect(pPlayer, &ExercisePlayer::signalScoreChanged, this, &ScoreWindow::updateControls);
	connect(pPlayer, &ExercisePlayer::signalStateChanged, this, &ScoreWindow::updateControls);
	connect(pPlayer, &ExercisePlayer::signalReportChanged, this, &ScoreWindow::updateControls);
}

ScoreWindow::~ScoreWindow()
{
}

void ScoreWindow::open(ScoreView* pView)
{
	_pLayout->insertWidget(0, pView, 1);
	pView->setFullScreen(true);
	pView->show();
	_pSpinBoxTempo->setValue(_pWidget->getTempo());
	updateControls();
	setGeometry(parentWidget()->screen()->geometry());
	showFullScreen();
	activateWindow();
	pView->setFocus();
}

void ScoreWindow::updateControls()
{
	const bool bPlaying = _pPlayer->isPlaying();
	_pButtonPlay->setText(bPlaying ? tr("Stop") : tr("Play the Exercise"));
	_pButtonPlay->setIcon(Icons::get(bPlaying ? Icons::STOP : Icons::PLAY));
	_pButtonPlay->setEnabled(_pPlayer->getState()!=ExercisePlayer::EMPTY);
	_pSpinBoxTempo->setEnabled(!bPlaying);
	_pButtonPrevious->setEnabled(!bPlaying && !_pWidget->getPreviousName().isEmpty());
	_pButtonPrevious->setToolTip(_pWidget->getPreviousName().toHtmlEscaped());
	_pButtonNext->setEnabled(!bPlaying && !_pWidget->getNextName().isEmpty());
	_pButtonNext->setToolTip(_pWidget->getNextName().toHtmlEscaped());
	_pLabelTitle->setText(_pPlayer->getScore().title.toHtmlEscaped());
	_pLabelResult->setText(_pWidget->getResultText().replace("<br>", " - "));
}

void ScoreWindow::closeEvent(QCloseEvent* pEvent)
{
	pEvent->ignore(); // The view must go back to the main window
	emit signalLeft();
}
