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
#include "MusicKey.h"
#include "ScoreView.h"

#include <QtGui/QCloseEvent>
#include <QtGui/QCursor>
#include <QtGui/QMouseEvent>
#include <QtGui/QScreen>
#include <QtGui/QShortcut>
#include <QtWidgets/QApplication>
#include <QtWidgets/QCheckBox>
#include <QtWidgets/QFrame>
#include <QtWidgets/QHBoxLayout>
#include <QtWidgets/QLabel>
#include <QtWidgets/QPushButton>
#include <QtWidgets/QSlider>
#include <QtWidgets/QSpinBox>
#include <QtWidgets/QVBoxLayout>

namespace
{
	const int VOLUME_WIDTH = 100;

	/// Between two groups of buttons
	QFrame* createLine(QWidget* pParent)
	{
		QFrame* pLine = new QFrame(pParent);
		pLine->setFrameShape(QFrame::VLine);
		pLine->setFrameShadow(QFrame::Sunken);
		return pLine;
	}
}

ScoreWindow::ScoreWindow(ExercisePlayer* pPlayer, ExercisesWidget* pWidget, QWidget* pParent): QWidget(pParent, Qt::Window),
	_pPlayer(pPlayer),
	_pWidget(pWidget)
{
	setObjectName("scoreWindow");
	setWindowTitle(tr("Score"));
	_pLayout = new QVBoxLayout(this);
	_pLayout->setContentsMargins(0, 0, 0, 0);
	_pLayout->setSpacing(0);

	_pBar = new QFrame(this);
	_pBar->setObjectName("barFullScreen");
	_pBar->setFrameShape(QFrame::StyledPanel);
	_pBar->setAutoFillBackground(true);
	QHBoxLayout* pBar = new QHBoxLayout(_pBar);
	pBar->setContentsMargins(8, 6, 8, 6);
	_pButtonPlay = new QPushButton(this);
	_pButtonPlay->setObjectName("buttonPlayFullScreen");
	_pButtonPlay->setToolTip(tr("Space"));
	_pButtonPlay->setFocusPolicy(Qt::NoFocus); // The keys are for the window
	connect(_pButtonPlay, &QPushButton::clicked, pWidget, &ExercisesWidget::togglePlay);
	pBar->addWidget(_pButtonPlay);
	_pButtonPlayMenu = new QPushButton(this); // In a loop, a part of the song...
	_pButtonPlayMenu->setObjectName("buttonPlayMenuFullScreen");
	_pButtonPlayMenu->setToolTip(tr("In a loop, a part of the song..."));
	_pButtonPlayMenu->setAccessibleName(_pButtonPlayMenu->toolTip());
	_pButtonPlayMenu->setFocusPolicy(Qt::NoFocus);
	_pButtonPlayMenu->setMenu(pWidget->getPlayMenu());
	_pButtonPlayMenu->setMaximumWidth(24);
	pBar->addWidget(_pButtonPlayMenu);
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
	connect(pWidget, &ExercisesWidget::signalPlayTextChanged, this, &ScoreWindow::updateControls);

	_pSpinBoxTempo = new QSpinBox(this);
	_pSpinBoxTempo->setObjectName("spinBoxTempoFullScreen");
	_pSpinBoxTempo->setRange(ExercisePlayer::MIN_TEMPO, ExercisePlayer::MAX_TEMPO);
	_pSpinBoxTempo->setSuffix(tr(" bpm"));
	_pSpinBoxTempo->setFocusPolicy(Qt::ClickFocus);
	connect(_pSpinBoxTempo, &QSpinBox::valueChanged, pWidget, &ExercisesWidget::setTempo);
	connect(pWidget, &ExercisesWidget::signalTempoChanged, _pSpinBoxTempo, &QSpinBox::setValue);
	_pButtonSlower = ExercisesWidget::createTempoButton(_pSpinBoxTempo, -ExercisesWidget::TEMPO_STEP);
	_pButtonSlower->setObjectName("buttonSlowerFullScreen");
	_pButtonFaster = ExercisesWidget::createTempoButton(_pSpinBoxTempo, ExercisesWidget::TEMPO_STEP);
	_pButtonFaster->setObjectName("buttonFasterFullScreen");
	pBar->addWidget(createLine(this));
	for (QWidget* pTempo : std::initializer_list<QWidget*>{_pButtonSlower, _pSpinBoxTempo, _pButtonFaster}) {pBar->addWidget(pTempo);}

	_pMusic = new QWidget(this);
	_pMusic->setObjectName("widgetMusicFullScreen");
	QHBoxLayout* pMusic = new QHBoxLayout(_pMusic);
	pMusic->setContentsMargins(0, 0, 0, 0);
	pMusic->addWidget(createLine(_pMusic));
	_pCheckBoxMusic = new QCheckBox(tr("Music"), _pMusic);
	_pCheckBoxMusic->setObjectName("checkBoxMusicFullScreen");
	_pCheckBoxMusic->setIcon(Icons::get(Icons::SONG));
	_pCheckBoxMusic->setFocusPolicy(Qt::NoFocus);
	connect(_pCheckBoxMusic, &QCheckBox::toggled, pWidget, &ExercisesWidget::setMusic);
	pMusic->addWidget(_pCheckBoxMusic);
	const auto createVolume = [this](const char* pName)
	{
		QSlider* pSlider = new QSlider(Qt::Horizontal, _pMusic);
		pSlider->setObjectName(pName);
		pSlider->setRange(0, 100);
		pSlider->setFixedWidth(VOLUME_WIDTH);
		pSlider->setFocusPolicy(Qt::NoFocus);
		return pSlider;
	};
	_pSliderMusic = createVolume("sliderMusicVolumeFullScreen");
	_pSliderMusic->setToolTip(tr("Volume of the music"));
	connect(_pSliderMusic, &QSlider::valueChanged, pWidget, &ExercisesWidget::setMusicVolume);
	connect(pWidget, &ExercisesWidget::signalMusicVolume, _pSliderMusic, &QSlider::setValue);
	pMusic->addWidget(_pSliderMusic);
	_pLabelDrums = new QLabel(tr("Drums"), _pMusic);
	pMusic->addWidget(_pLabelDrums);
	_pSliderDrums = createVolume("sliderSongDrumsVolumeFullScreen");
	_pSliderDrums->setToolTip(tr("Volume of the drums of the song"));
	connect(_pSliderDrums, &QSlider::valueChanged, pWidget, &ExercisesWidget::setSongDrumsVolume);
	connect(pWidget, &ExercisesWidget::signalSongDrumsVolume, _pSliderDrums, &QSlider::setValue);
	pMusic->addWidget(_pSliderDrums);
	_pKey = new KeyControl("FullScreen", _pMusic);
	_pKey->setShort(true); // No room for the names of the keys
	connect(_pKey, &KeyControl::signalChanged, pWidget, &ExercisesWidget::signalMusicKey);
	pMusic->addWidget(_pKey);
	pBar->addWidget(_pMusic);
	connect(pWidget, &ExercisesWidget::signalMusicStateChanged, this, &ScoreWindow::updateMusic);

	_pLabelTitle = new QLabel(this);
	_pLabelTitle->setObjectName("labelTitleFullScreen");
	pBar->addWidget(createLine(this));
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
	_pBar->hide();
	updateMusic();
	_timerBar.setSingleShot(true);
	_timerBar.setInterval(BAR_TIME);
	connect(&_timerBar, &QTimer::timeout, this, &ScoreWindow::onBarTimeout);
	connect(_pSpinBoxTempo, &QSpinBox::textChanged, this, [this]() // The user is writing
	{
		if (!_pBar->isHidden())
		{
			_timerBar.start();
		}
	});

	for (const int key : {int(Qt::Key_Escape), int(Qt::Key_F11)})
	{
		connect(new QShortcut(QKeySequence(key), this), &QShortcut::activated, this, &ScoreWindow::signalLeft);
	}

	connect(pPlayer, &ExercisePlayer::signalScoreChanged, this, &ScoreWindow::updateControls);
	connect(pPlayer, &ExercisePlayer::signalStateChanged, this, &ScoreWindow::updateControls);
	connect(pPlayer, &ExercisePlayer::signalReportChanged, this, &ScoreWindow::updateControls);
}

ScoreWindow::~ScoreWindow()
{
}

void ScoreWindow::open(ScoreView* pView)
{
	_pView = pView;
	connect(pView, &ScoreView::signalReportChanged, this, &ScoreWindow::updateControls);
	_pLayout->insertWidget(0, pView, 1);
	pView->setFullScreen(true);
	pView->show();
	_pSpinBoxTempo->setValue(_pWidget->getTempo());
	updateControls();
	setGeometry(parentWidget()->screen()->geometry());
	showFullScreen();
	activateWindow();
	_mouse = QCursor::pos();
	qApp->installEventFilter(this);
	hideBar(); // Only the score
}

/// The mouse can be over any widget of the window
bool ScoreWindow::eventFilter(QObject* pObject, QEvent* pEvent)
{
	if (pEvent->type()==QEvent::MouseMove)
	{
		const QPoint position = static_cast<QMouseEvent*>(pEvent)->globalPosition().toPoint();
		if (position!=_mouse && _pView && geometry().contains(position)) // Windows also sends this event without a move
		{
			_mouse = position;
			showBar();
		}
	}
	return QWidget::eventFilter(pObject, pEvent);
}

void ScoreWindow::placeBar()
{
	// On a small screen the buttons come first: the title is also on the score
	_pLabelTitle->setText(_pPlayer->getScore().title.toHtmlEscaped());
	_pLabelResult->setText(_pWidget->getResultText().replace("<br>", " - "));
	for (QLabel* pLabel : {_pLabelTitle, _pLabelResult})
	{
		if (_pBar->minimumSizeHint().width()>width())
		{
			pLabel->clear();
		}
	}
	const int barHeight = _pBar->sizeHint().height();
	_pBar->setGeometry(0, height()-(_pView ? _pView->getReportHeight() : 0)-barHeight, width(), barHeight);
}

void ScoreWindow::showBar()
{
	if (_pBar->isHidden())
	{
		unsetCursor();
		_pView->setMouseHidden(false);
		placeBar();
		_pBar->show();
		_pBar->raise();
	}
	_timerBar.start();
}

void ScoreWindow::hideBar()
{
	_timerBar.stop();
	if (_pView)
	{
		_pView->setFocus(); // Not in the tempo anymore
		_pView->setMouseHidden(true);
	}
	_pBar->hide();
	setCursor(Qt::BlankCursor);
}

void ScoreWindow::onBarTimeout()
{
	if (mapFromGlobal(_mouse).y()>=_pBar->y()) // The user looks for a button, also in the report
	{
		_timerBar.start();
		return;
	}
	hideBar();
}

void ScoreWindow::updateControls()
{
	const bool bPlaying = _pPlayer->isPlaying();
	const bool bReport = _pView && _pView->isReportVisible(); // It has its own buttons to play and for the next exercise
	_pButtonPlay->setVisible(bPlaying || !bReport);
	_pButtonNext->setVisible(bPlaying || !bReport);
	_pButtonPlayMenu->setVisible(bPlaying || !bReport);
	_pButtonPlayMenu->setEnabled(!bPlaying && _pPlayer->getState()!=ExercisePlayer::EMPTY);
	_pButtonPlay->setText(bPlaying ? tr("Stop") : _pWidget->getPlayText());
	_pButtonPlay->setIcon(Icons::get(bPlaying ? Icons::STOP : Icons::PLAY));
	_pButtonPlay->setEnabled(_pPlayer->getState()!=ExercisePlayer::EMPTY);
	_pSpinBoxTempo->setEnabled(!bPlaying);
	_pButtonSlower->setEnabled(!bPlaying);
	_pButtonFaster->setEnabled(!bPlaying);
	_pButtonPrevious->setEnabled(!bPlaying && !_pWidget->getPreviousName().isEmpty());
	_pButtonPrevious->setToolTip(_pWidget->getPreviousName().toHtmlEscaped());
	_pButtonNext->setEnabled(!bPlaying && !_pWidget->getNextName().isEmpty());
	_pButtonNext->setToolTip(_pWidget->getNextName().toHtmlEscaped());
	placeBar();
}

void ScoreWindow::updateMusic()
{
	const ExercisesWidget::MusicState state = _pWidget->getMusicState();
	_pMusic->setVisible(state.bSong);
	_pCheckBoxMusic->setChecked(_pWidget->isMusic());
	_pCheckBoxMusic->setEnabled(state.bCanChange);
	_pCheckBoxMusic->setToolTip(state.tip);
	_pSliderMusic->setValue(_pWidget->getMusicVolume());
	_pSliderMusic->setEnabled(state.bVolumes);
	_pLabelDrums->setVisible(state.bDrums);
	_pSliderDrums->setVisible(state.bDrums);
	_pSliderDrums->setValue(_pWidget->getSongDrumsVolume());
	_pSliderDrums->setEnabled(state.bVolumes);
	_pKey->setSongKey(_pWidget->getSongKey());
	_pKey->setValue(_pWidget->getMusicKey());
	_pKey->setEnabled(state.bVolumes);
	placeBar(); // More or less room for the texts
}

void ScoreWindow::resizeEvent(QResizeEvent* pEvent)
{
	QWidget::resizeEvent(pEvent);
	placeBar();
}

void ScoreWindow::hideEvent(QHideEvent* pEvent)
{
	QWidget::hideEvent(pEvent);
	if (!pEvent->spontaneous() && _pView)
	{
		qApp->removeEventFilter(this);
		_pView->disconnect(this);
		_pView = nullptr;
		_timerBar.stop();
		_pBar->hide();
		unsetCursor();
	}
}

void ScoreWindow::closeEvent(QCloseEvent* pEvent)
{
	pEvent->ignore(); // The view must go back to the main window
	emit signalLeft();
}
