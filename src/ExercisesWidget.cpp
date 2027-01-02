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
#include "ExerciseReportView.h"
#include "ExerciseStats.h"
#include "GroupFrame.h"
#include "MusicKey.h"
#include "Icons.h"
#include "MarkdownView.h"
#include "Pad.h"
#include "ScoreView.h"
#include "TabShape.h"
#include "WrapLayout.h"

#include <QtCore/QDir>
#include <QtCore/QEvent>
#include <QtCore/QFileInfo>
#include <QtCore/QSignalBlocker>
#include <QtCore/QTimer>
#include <QtGui/QAbstractTextDocumentLayout>
#include <QtGui/QAction>
#include <QtGui/QFocusEvent>
#include <QtGui/QKeyEvent>
#include <QtGui/QMouseEvent>
#include <QtGui/QPainter>
#include <QtGui/QShortcut>
#include <QtWidgets/QCheckBox>
#include <QtWidgets/QComboBox>
#include <QtWidgets/QGridLayout>
#include <QtWidgets/QHBoxLayout>
#include <QtWidgets/QHeaderView>
#include <QtWidgets/QLabel>
#include <QtWidgets/QLineEdit>
#include <QtWidgets/QMenu>
#include <QtWidgets/QPlainTextEdit>
#include <QtWidgets/QProgressBar>
#include <QtWidgets/QPushButton>
#include <QtWidgets/QSlider>
#include <QtWidgets/QSpinBox>
#include <QtWidgets/QStackedWidget>
#include <QtWidgets/QStyleOptionToolButton>
#include <QtWidgets/QTabBar>
#include <QtWidgets/QTableWidget>
#include <QtWidgets/QToolButton>
#include <QtWidgets/QVBoxLayout>
#include <QtWidgets/QWidgetAction>

#include <algorithm>
#include <functional>
#include <initializer_list>

namespace
{
	const int DEFAULT_TEMPO(90);
	const int MAX_REPEATS(99);
	enum Tab {PACK_TAB, SCORES_TAB};
	const int MAX_DESCRIPTION_LINES(4);		///< The exercises stay visible in a small window
	const int MAX_EDITED_LINES(12);
	const int RESULT_DELAY(5000);	///< In ms
	const int PLAY_MENU_WIDTH(26);
	const int SLIDER_WIDTH(160);
	const int LIMITS_WIDTH(300);	///< Of the text in the menu of the options
	enum Column {COLUMN_PAD, COLUMN_RIGHT, COLUMN_AVERAGE, COLUMN_DEVIATION, COLUMN_COUNT};

	/// Name of the exercise, then its folder in gray. They are cut if the tab is narrow
	class ExerciseName : public QWidget
	{
	public:
		explicit ExerciseName(QWidget* pParent): QWidget(pParent) {setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Fixed);}

		void setNames(const QString& name, const QString& folder)
		{
			if (name!=_name || folder!=_folder)
			{
				_name = name;
				_folder = folder;
				setToolTip(folder.isEmpty() ? name.toHtmlEscaped() : (folder+"<br>"+name.toHtmlEscaped()));
				setAccessibleName(name);
				update();
			}
		}
		QSize sizeHint() const override {return QSize(0, QFontMetrics(getBold()).height()+2);}

	protected:
		void paintEvent(QPaintEvent*) override
		{
			QPainter painter(this);
			painter.setFont(getBold());
			const QString name = painter.fontMetrics().elidedText(_name, Qt::ElideRight, width());
			painter.drawText(rect(), Qt::AlignLeft | Qt::AlignVCenter, name);
			const int left = painter.fontMetrics().horizontalAdvance(name)+FOLDER_SPACE;
			if (width()-left>MIN_FOLDER_WIDTH)
			{
				painter.setFont(font());
				painter.setPen(palette().color(QPalette::Disabled, QPalette::WindowText));
				painter.drawText(rect().adjusted(left, 0, 0, 0), Qt::AlignLeft | Qt::AlignVCenter, painter.fontMetrics().elidedText(_folder, Qt::ElideRight, width()-left));
			}
		}

	private:
		static const int FOLDER_SPACE = 8;
		static const int MIN_FOLDER_WIDTH = 30;

		QFont getBold() const
		{
			QFont bold = font();
			bold.setBold(true);
			return bold;
		}

		QString	_name;
		QString	_folder;
	};

	/// A button which opens a menu, without the arrow: its text already ends with "..."
	class MenuButton : public QToolButton
	{
	public:
		MenuButton(QMenu* pMenu, QWidget* pParent): QToolButton(pParent)
		{
			setPopupMode(QToolButton::InstantPopup); // A second click closes the menu
			setMenu(pMenu);
		}

	protected:
		void initStyleOption(QStyleOptionToolButton* pOption) const override
		{
			QToolButton::initStyleOption(pOption);
			pOption->features &= ~QStyleOptionToolButton::ToolButtonFeatures(QStyleOptionToolButton::HasMenu);
		}
	};

	/// Widgets in a menu. The clicks beside them, or on a disabled one, are not for the menu: it would be closed
	class MenuPanel : public QWidget
	{
	public:
		using QWidget::QWidget;

	protected:
		void mousePressEvent(QMouseEvent* pEvent) override {pEvent->accept();}
		void mouseReleaseEvent(QMouseEvent* pEvent) override {pEvent->accept();}
		void mouseDoubleClickEvent(QMouseEvent* pEvent) override {pEvent->accept();}
	};
}

ExercisesWidget::ExercisesWidget(ExercisePlayer* pPlayer, QWidget* pParent): QWidget(pParent),
	_pPlayer(pPlayer),
	_bFollowing(false),
	_gap(0),
	_bPlayBest(false),
	_bNextBest(false),
	_current(ExerciseList::ROOT),
	_bChaining(false),
	_bBusy(false)
{
	QVBoxLayout* pLayout = new QVBoxLayout(this);
	pLayout->setContentsMargins(4, 4, 4, 4); // The frames have their own margins

	// The list has all the height which is left
	createList(GroupFrame::add(pLayout, "frameList", QString(), 1));
	QVBoxLayout* pSide = new QVBoxLayout;
	pLayout->addLayout(pSide);
	_pLabelProgress = new QLabel(this);
	_pLabelProgress->setObjectName("labelProgress");
	_pLabelProgress->setWordWrap(true);
	_pLabelProgress->hide();
	pSide->addWidget(_pLabelProgress);

	_pDrawing = new QWidget(this);
	_pDrawing->setObjectName("widgetDrawing");
	QGridLayout* pDrawing = new QGridLayout(_pDrawing);
	pDrawing->setContentsMargins(0, 0, 0, 0);
	_pLabelDrawing = new QLabel(this);
	_pLabelDrawing->setObjectName("labelDrawing");
	_pLabelDrawing->setTextFormat(Qt::PlainText);
	_pLabelDrawing->setWordWrap(true);
	pDrawing->addWidget(_pLabelDrawing, 0, 0);
	_pProgressDrawing = new QProgressBar(this);
	_pProgressDrawing->setObjectName("progressDrawing");
	_pProgressDrawing->setFormat("%v / %m");
	_pProgressDrawing->setAlignment(Qt::AlignCenter);
	pDrawing->addWidget(_pProgressDrawing, 1, 0);
	_pButtonDrawing = new QPushButton(this);
	_pButtonDrawing->setObjectName("buttonCancelDrawing");
	connect(_pButtonDrawing, &QPushButton::clicked, this, &ExercisesWidget::signalCancelDrawing);
	pDrawing->addWidget(_pButtonDrawing, 0, 1, 2, 1, Qt::AlignBottom);
	pDrawing->setColumnStretch(0, 1);
	_pDrawing->hide();
	pSide->addWidget(_pDrawing);
	_timerDrawing.setSingleShot(true);
	_timerDrawing.setInterval(RESULT_DELAY);
	connect(&_timerDrawing, &QTimer::timeout, this, &ExercisesWidget::hideDrawing);

	createPlayer(GroupFrame::add(pSide, "framePlay"));
	pSide->addSpacerItem(new QSpacerItem(0, 0, QSizePolicy::Minimum, QSizePolicy::Minimum));
	new TabShape(this, 2, [pLayout, pSide](int columns)
	{
		const bool bWide = columns>1;
		// In a low tab, both are visible only if they are side by side
		pLayout->setDirection(bWide ? QBoxLayout::LeftToRight : QBoxLayout::TopToBottom);
		pLayout->setStretch(0, bWide ? 3 : 1);
		pLayout->setStretch(1, bWide ? 2 : 0);
		pSide->setStretch(pSide->count()-1, bWide ? 1 : 0);
	});

	connect(pPlayer, &ExercisePlayer::signalScoreChanged, this, &ExercisesWidget::onScoreChanged);
	connect(pPlayer, &ExercisePlayer::signalStateChanged, this, &ExercisesWidget::onStateChanged);
	connect(pPlayer, &ExercisePlayer::signalReportChanged, this, &ExercisesWidget::updateReport);
	onStateChanged();
	updateReport();
}

/// Below the list: the exercise which is chosen, its result, and what is needed to play it
void ExercisesWidget::createPlayer(QVBoxLayout* pLayout)
{
	ExerciseName* pName = new ExerciseName(this);
	pName->setObjectName("widgetExerciseName");
	pName->hide();
	_pName = pName;
	pLayout->addWidget(_pName);
	createResult(pLayout);

	// One button with two parts
	_pButtonPlay = new QPushButton(this);
	_pButtonPlay->setObjectName("buttonPlayExercise");
	_pButtonPlay->setToolTip(tr("Space when the score is visible"));
	connect(_pButtonPlay, &QPushButton::clicked, this, &ExercisesWidget::togglePlay);
	_pButtonPlayMenu = new QPushButton(this);
	_pButtonPlayMenu->setObjectName("buttonPlayMenu");
	_pButtonPlayMenu->setToolTip(tr("Play it here, only follow the score, or play it in YARG"));
	_pButtonPlayMenu->setAccessibleName(_pButtonPlayMenu->toolTip());
	QMenu* pMenuPlay = new QMenu(_pButtonPlayMenu);
	pMenuPlay->setObjectName("menuPlay");
	QAction* pActionPlay = pMenuPlay->addAction(Icons::get(Icons::PLAY), QString(), this, [this]() {playAs(false);});
	pActionPlay->setObjectName("actionPlayHere");
	QAction* pActionFollow = pMenuPlay->addAction(Icons::get(Icons::SESSION_REPLAY), QString(), this, [this]() {playAs(true);});
	pActionFollow->setObjectName("actionFollowScore");
	QAction* pActionLoop = pMenuPlay->addAction(Icons::get(Icons::REDO), QString(), this, &ExercisesWidget::playLoop);
	pActionLoop->setObjectName("actionPlayLoop");
	pActionLoop->setToolTip(tr("Again and again until Stop. Click on the first bar of the score, then hold Shift and click on the last one to choose them.\nIt is checked or only followed, as the button to play"));
	QMenu* pMenuGap = new QMenu(tr("Clicks between Two Repetitions"), pMenuPlay);
	pMenuGap->setObjectName("menuGap");
	for (int i=0; i<=ExercisePlayer::MAX_GAP; ++i)
	{
		QAction* pActionGap = pMenuGap->addAction(i==0 ? tr("None") : i==1 ? tr("1 Bar") : tr("%1 Bars").arg(i), this, [this, i]() {setGap(i); emit signalGap(i);});
		pActionGap->setObjectName(QString("actionGap%1").arg(i));
		pActionGap->setCheckable(true);
	}
	connect(pMenuGap, &QMenu::aboutToShow, this, [this, pMenuGap]()
	{
		const QList<QAction*> actions = pMenuGap->actions();
		for (int i=0; i<actions.size(); ++i) {actions[i]->setChecked(i==_gap);}
	});
	pMenuPlay->setToolTipsVisible(true);
	pActionFollow->setToolTip(tr("The cursor and the clicks, but nothing is checked and there is no result:\nto read a score, or to play it on an acoustic drum kit"));
	QAction* pActionYarg = pMenuPlay->addAction(Icons::get(Icons::GAME), tr("Play in YARG..."), this, [this]() {emit signalPlayInYarg({_current});});
	pActionYarg->setObjectName("actionPlayCurrentInYarg");
	connect(pMenuPlay, &QMenu::aboutToShow, this, [this, pMenuPlay, pActionPlay, pActionFollow, pActionLoop, pActionYarg]()
	{
		pActionPlay->setText(getPlayText(false));
		pActionFollow->setText(getPlayText(true)+"\t"+tr("nothing is checked"));
		pActionLoop->setText(_loopText+"\t"+(_gap==0 ? tr("until Stop") : _gap==1 ? tr("1 bar of clicks between") : tr("%1 bars of clicks between").arg(_gap)));
		pActionLoop->setEnabled(_pButtonPlay->isEnabled());
		pMenuPlay->setDefaultAction(_bFollowing ? pActionFollow : pActionPlay); // The one of the button
		pActionPlay->setEnabled(_pButtonPlay->isEnabled());
		pActionFollow->setEnabled(_pButtonPlay->isEnabled());
		pActionYarg->setEnabled(_current!=ExerciseList::ROOT && canPlayInYarg && canPlayInYarg({_current})); // Not a score which is only shown, and not the whole pack
	});
	QMenu* pMenuSections = new QMenu(tr("Choose a Part of the Song"), pMenuPlay);
	pMenuSections->setObjectName("menuSections");
	connect(pMenuSections, &QMenu::aboutToShow, this, [this, pMenuSections]()
	{
		pMenuSections->clear();
		if (fillSections)
		{
			fillSections(pMenuSections);
		}
	});
	connect(pMenuPlay, &QMenu::aboutToShow, this, [this, pMenuSections]() {pMenuSections->menuAction()->setVisible(getMusicState().bSong);});
	pMenuPlay->addSeparator();
	pMenuPlay->addMenu(pMenuSections);
	pMenuPlay->addMenu(pMenuGap);
	_pButtonPlayMenu->setMenu(pMenuPlay);
	_pButtonPlayMenu->setFixedWidth(PLAY_MENU_WIDTH);
	QWidget* pPlayButtons = new QWidget(this);
	QHBoxLayout* pPlay = new QHBoxLayout(pPlayButtons);
	pPlay->setContentsMargins(0, 0, 0, 0);
	pPlay->setSpacing(1);
	pPlay->addWidget(_pButtonPlay, 1);
	pPlay->addWidget(_pButtonPlayMenu);
	pPlayButtons->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
	for (QPushButton* pButton : {_pButtonPlay, _pButtonPlayMenu}) {pButton->setSizePolicy(pButton->sizePolicy().horizontalPolicy(), QSizePolicy::Expanding);}
	_pButtonPrevious = new QPushButton(Icons::get(Icons::PREVIOUS), QString(), this);
	_pButtonPrevious->setObjectName("buttonPreviousExercise");
	_pButtonPrevious->setAccessibleName(tr("Previous"));
	connect(_pButtonPrevious, &QPushButton::clicked, this, &ExercisesWidget::signalPrevious);
	_pButtonNext = new QPushButton(Icons::get(Icons::NEXT), QString(), this);
	_pButtonNext->setObjectName("buttonNextExercise");
	_pButtonNext->setAccessibleName(tr("Next"));
	connect(_pButtonNext, &QPushButton::clicked, this, &ExercisesWidget::signalNext);

	QWidget* pTempoFields = new QWidget(this);
	QHBoxLayout* pTempo = new QHBoxLayout(pTempoFields);
	pTempo->setContentsMargins(0, 0, 0, 0);
	pTempo->setSpacing(2);
	_pSpinBoxTempo = new QSpinBox(this);
	_pSpinBoxTempo->setObjectName("spinBoxTempo");
	_pSpinBoxTempo->setRange(ExercisePlayer::MIN_TEMPO, ExercisePlayer::MAX_TEMPO);
	_pSpinBoxTempo->setValue(DEFAULT_TEMPO);
	_pSpinBoxTempo->setSuffix(tr(" bpm"));
	_pSpinBoxTempo->setToolTip(tr("Tempo of the exercise. Your metronome keeps its own tempo"));
	_pButtonSlower = createTempoButton(_pSpinBoxTempo, -TEMPO_STEP);
	_pButtonSlower->setObjectName("buttonSlowerExercise");
	_pButtonFaster = createTempoButton(_pSpinBoxTempo, TEMPO_STEP);
	_pButtonFaster->setObjectName("buttonFasterExercise");
	_pSpinBoxRepeat = new QSpinBox(this);
	_pSpinBoxRepeat->setObjectName("spinBoxRepeat");
	_pSpinBoxRepeat->setRange(0, MAX_REPEATS);
	_pSpinBoxRepeat->setSpecialValueText(tr("Until Stop"));
	_pSpinBoxRepeat->setPrefix(tr("x "));
	_pSpinBoxRepeat->setValue(1);
	_pSpinBoxRepeat->setToolTip(tr("How many times the whole score is played, without a pause"));
	for (QWidget* pWidget : std::initializer_list<QWidget*>{_pButtonSlower, _pSpinBoxTempo, _pButtonFaster}) {pTempo->addWidget(pWidget);}
	pTempo->addSpacing(6);
	pTempo->addWidget(_pSpinBoxRepeat);
	connect(_pSpinBoxTempo, &QSpinBox::valueChanged, this, &ExercisesWidget::signalTempoChanged);

	WrapLayout* pCommands = new WrapLayout;
	for (QWidget* pWidget : std::initializer_list<QWidget*>{pPlayButtons, _pButtonPrevious, _pButtonNext, pTempoFields}) {pCommands->addWidget(pWidget);}
	pLayout->addLayout(pCommands);

	WrapLayout* pChoices = new WrapLayout;
	_pButtonLadder = createSwitch(pChoices, "buttonTempoLadder", Icons::PROGRESS, tr("Raise tempo"), nullptr);
	_pButtonLadder->setToolTip(tr("Raise the tempo by itself. After each attempt, the exercise starts again: %1 bpm faster when it is right, slower when it is not, until its goal.\n"
			"The first time, it begins at %2 % of the tempo of the goal. Then it goes on from your last attempt.\n"
			"To stop it: Stop, or play nothing during one attempt").arg(TEMPO_STEP).arg(ExerciseReport::LADDER_START_PERCENT));
	connect(_pButtonLadder, &QToolButton::toggled, this, &ExercisesWidget::signalTempoLadder);
	createSounds(pChoices);
	pChoices->addStretch();
	QMenu* pMenuOptions = new QMenu(this);
	pMenuOptions->setObjectName("menuExerciseOptions");
	createOptions(pMenuOptions);
	QToolButton* pButtonOptions = new MenuButton(pMenuOptions, this);
	pButtonOptions->setObjectName("buttonExerciseOptions");
	pButtonOptions->setAutoRaise(true);
	pButtonOptions->setIcon(Icons::get(Icons::SETTINGS));
	pButtonOptions->setText(tr("Options..."));
	pButtonOptions->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
	pButtonOptions->setToolTip(tr("What is checked while you play, and the commands from the drum kit"));
	pChoices->addWidget(pButtonOptions);
	pLayout->addLayout(pChoices);

	_pLabelDrums = new QLabel(this);
	_pLabelDrums->setObjectName("labelDrumsWarning");
	_pLabelDrums->setTextFormat(Qt::PlainText);
	_pLabelDrums->setWordWrap(true);
	_pLabelDrums->hide();
	pLayout->addWidget(_pLabelDrums);
	updateDrums();
}

/// @param pMenu Settings of this choice, can be null
QToolButton* ExercisesWidget::createSwitch(WrapLayout* pLayout, const char* szName, Icons::Type icon, const QString& text, QMenu* pMenu)
{
	QToolButton* pButton = new QToolButton(this);
	pButton->setObjectName(szName);
	pButton->setCheckable(true);
	pButton->setAutoRaise(true);
	pButton->setIcon(Icons::get(icon));
	pButton->setText(text);
	pButton->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
	if (pMenu)
	{
		pButton->setPopupMode(QToolButton::MenuButtonPopup);
		pButton->setMenu(pMenu);
	}
	pLayout->addWidget(pButton);
	return pButton;
}

/// The music of the song, and the drums of the score
void ExercisesWidget::createSounds(WrapLayout* pLayout)
{
	const auto createSlider = [](QWidget* pPanel, const char* szName)
	{
		QSlider* pSlider = new QSlider(Qt::Horizontal, pPanel);
		pSlider->setObjectName(szName);
		pSlider->setRange(0, 100);
		pSlider->setMinimumWidth(SLIDER_WIDTH);
		return pSlider;
	};
	QMenu* pMenuMusic = new QMenu(this);
	pMenuMusic->setObjectName("menuExerciseMusic");
	QWidget* pMusic = new MenuPanel(pMenuMusic);
	QGridLayout* pMusicLayout = new QGridLayout(pMusic);
	_pSliderMusic = createSlider(pMusic, "sliderMusicVolume");
	_pSliderMusic->setToolTip(tr("Volume of the music"));
	_pLabelSongDrums = new QLabel(tr("Drums of the song"), pMusic);
	_pLabelSongDrums->setObjectName("labelSongDrums");
	_pSliderSongDrums = createSlider(pMusic, "sliderSongDrumsVolume");
	const QString drumsTip = tr("Volume of the drums of the song.\nAt the left: the music without its drums. Higher: you hear what the drummer plays.");
	_pLabelSongDrums->setToolTip(drumsTip);
	_pSliderSongDrums->setToolTip(drumsTip);
	_pLabelMusic = new QLabel(tr("Music of the song"), pMusic);
	_pLabelMusic->setObjectName("labelMusic");
	pMusicLayout->addWidget(_pLabelMusic, 0, 0);
	pMusicLayout->addWidget(_pSliderMusic, 0, 1);
	pMusicLayout->addWidget(_pLabelSongDrums, 1, 0);
	pMusicLayout->addWidget(_pSliderSongDrums, 1, 1);
	addPanel(pMenuMusic, pMusic);
	_pButtonMusic = createSwitch(pLayout, "buttonMusic", Icons::SONG, tr("Music"), pMenuMusic);
	_bMusicFound = false;
	_bSongDrums = false;
	connect(_pButtonMusic, &QToolButton::toggled, this, [this](bool state)
	{
		updateMusic();
		emit signalMusic(state);
	});
	connect(_pSliderMusic, &QSlider::valueChanged, this, &ExercisesWidget::signalMusicVolume);
	connect(_pSliderSongDrums, &QSlider::valueChanged, this, &ExercisesWidget::signalSongDrumsVolume);
	_pButtonMusic->hide();

	QLabel* pLabelKey = new QLabel(tr("Key of the music"), pMusic);
	pLabelKey->setToolTip(tr("Lower or higher for the singer, by semitones, as the capo of a guitar: the speed and the score do not change.\nIt is kept for this song"));
	_pKey = new KeyControl("Music", pMusic);
	connect(_pKey, &KeyControl::signalChanged, this, &ExercisesWidget::signalMusicKey);
	pMusicLayout->addWidget(pLabelKey, 2, 0);
	pMusicLayout->addWidget(_pKey, 2, 1);
	pMusicLayout->addWidget(new QLabel(tr("Key of the song"), pMusic), 3, 0);
	_pComboBoxSongKey = KeyControl::createSongKeys(pMusic);
	_pComboBoxSongKey->setObjectName("comboSongKey");
	connect(_pComboBoxSongKey, &QComboBox::activated, this, [this]()
	{
		_pKey->setSongKey(getSongKey());
		emit signalSongKey(getSongKey());
	});
	pMusicLayout->addWidget(_pComboBoxSongKey, 3, 1);

	_pMenuDrums = new QMenu(this);
	_pMenuDrums->setObjectName("menuExerciseDrums");
	QWidget* pDrums = new MenuPanel(_pMenuDrums);
	QHBoxLayout* pDrumsLayout = new QHBoxLayout(pDrums);
	_pSliderDrums = createSlider(pDrums, "sliderDrumsVolume");
	_pSliderDrums->setToolTip(tr("Volume of the drums"));
	pDrumsLayout->addWidget(new QLabel(tr("Volume"), pDrums));
	pDrumsLayout->addWidget(_pSliderDrums, 1);
	addPanel(_pMenuDrums, pDrums);
	_pButtonDrums = createSwitch(pLayout, "buttonHearDrums", Icons::DRUM, tr("Drums"), _pMenuDrums);
	_pButtonDrums->setToolTip(tr("Hear the drums: eProDrums plays the notes of the score, with the clicks of the metronome, to know how it sounds before you play it.\nIt is only heard, nothing is sent to the game.\nThe arrow: their volume and their sounds"));
	connect(_pButtonDrums, &QToolButton::toggled, this, [this](bool state)
	{
		updateDrums();
		emit signalDrums(state);
	});
	connect(_pSliderDrums, &QSlider::valueChanged, this, &ExercisesWidget::signalDrumsVolume);
}

/// The widgets of a menu: it stays open while they are used
void ExercisesWidget::addPanel(QMenu* pMenu, QWidget* pPanel)
{
	QWidgetAction* pAction = new QWidgetAction(pMenu);
	pAction->setDefaultWidget(pPanel);
	pMenu->addAction(pAction);
	connect(pMenu, &QMenu::aboutToShow, pAction, [pAction, pPanel]() {pAction->setData(pPanel->sizeHint());}); // A menu only computes its size again when one of its actions has changed
}

/// Only visible if there is something to tell. The details are on demand: the report beside the score already shows the errors
void ExercisesWidget::createResult(QVBoxLayout* pLayout)
{
	_pResult = new QWidget(this);
	_pResult->setObjectName("widgetResult");
	QHBoxLayout* pResult = new QHBoxLayout(_pResult);
	pResult->setContentsMargins(0, 0, 0, 0);
	_pLabelResult = new QLabel(this);
	_pLabelResult->setObjectName("labelResult");
	_pLabelResult->setWordWrap(true);
	pResult->addWidget(_pLabelResult, 1);
	_pButtonDetails = new QToolButton(this);
	_pButtonDetails->setObjectName("buttonResultDetails");
	_pButtonDetails->setAutoRaise(true);
	_pButtonDetails->setText(tr("Details"));
	_pButtonDetails->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
	_pButtonDetails->setArrowType(Qt::RightArrow);
	_pButtonDetails->setToolTip(tr("The result of each pad"));
	connect(_pButtonDetails, &QToolButton::clicked, this, [this]()
	{
		setDetailsVisible(_pButtonDetails->arrowType()==Qt::RightArrow);
		emit signalDetailsVisible(_pButtonDetails->arrowType()==Qt::DownArrow);
	});
	pResult->addWidget(_pButtonDetails, 0, Qt::AlignTop);
	_pButtonSave = new QToolButton(this);
	_pButtonSave->setObjectName("buttonSaveResult");
	_pButtonSave->setAutoRaise(true);
	_pButtonSave->setIcon(Icons::get(Icons::SAVE));
	_pButtonSave->setText(tr("Save..."));
	_pButtonSave->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
	_pButtonSave->setToolTip(tr("Save the score and your hits in one file, to open it later or on another computer"));
	connect(_pButtonSave, &QToolButton::clicked, this, &ExercisesWidget::signalSave);
	pResult->addWidget(_pButtonSave, 0, Qt::AlignTop);
	pLayout->addWidget(_pResult);

	_pDetails = new QWidget(this);
	_pDetails->setObjectName("widgetResultDetails");
	QVBoxLayout* pDetails = new QVBoxLayout(_pDetails);
	pDetails->setContentsMargins(0, 0, 0, 0);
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
	_pTable->setSizeAdjustPolicy(QAbstractScrollArea::AdjustToContents);
	pDetails->addWidget(_pTable);
	_pButtonFind = new QPushButton(Icons::get(Icons::SETTINGS), tr("Find Hi-hat Settings"), this);
	_pButtonFind->setObjectName("buttonFindSettings");
	_pButtonFind->setToolTip(tr("Try other hi-hat settings with the hits of this result. Nothing is changed without your agreement"));
	connect(_pButtonFind, &QPushButton::clicked, this, &ExercisesWidget::signalFindSettings);
	pDetails->addWidget(_pButtonFind, 0, Qt::AlignRight);
	pLayout->addWidget(_pDetails);
}

void ExercisesWidget::setDetailsVisible(bool state)
{
	_pButtonDetails->setArrowType(state ? Qt::DownArrow : Qt::RightArrow);
	updateResult();
}

void ExercisesWidget::updateResult()
{
	const QString& text = _resultText.isEmpty() ? _goal : _resultText;
	const bool bResult = !_pPlayer->getReport().pads.empty();
	_pLabelResult->setText(text);
	_pResult->setVisible(!text.isEmpty());
	_pButtonDetails->setVisible(bResult);
	_pButtonSave->setVisible(_pPlayer->getState()==ExercisePlayer::FINISHED);
	_pDetails->setVisible(bResult && _pButtonDetails->arrowType()==Qt::DownArrow);
}

/// What is rarely changed
void ExercisesWidget::createOptions(QMenu* pMenu)
{
	QWidget* pPanel = new MenuPanel(pMenu);
	QVBoxLayout* pChecked = new QVBoxLayout(pPanel);
	const int boxWidth = style()->pixelMetric(QStyle::PM_IndicatorWidth)+style()->pixelMetric(QStyle::PM_CheckBoxLabelSpacing); // To put a line below the text of a box
	const auto addTitle = [pPanel, pChecked](const QString& text)
	{
		QLabel* pTitle = new QLabel(text, pPanel);
		QFont font = pTitle->font();
		font.setBold(true);
		pTitle->setFont(font);
		pChecked->addWidget(pTitle);
	};
	addTitle(tr("What is checked"));
	_pCheckBoxColors = new QCheckBox(tr("Colors while playing"), this);
	_pCheckBoxColors->setObjectName("checkBoxColors");
	_pCheckBoxColors->setToolTip(tr("Color of each note just after the hit: green right, red wrong, orange no hit, purple wrong force.\nThe colors are always visible at the end of the exercise"));
	connect(_pCheckBoxColors, &QCheckBox::toggled, this, &ExercisesWidget::signalLiveColors);
	pChecked->addWidget(_pCheckBoxColors);
	_pCheckBoxForce = new QCheckBox(tr("Accents and ghost notes"), this);
	_pCheckBoxForce->setObjectName("checkBoxForce");
	_pCheckBoxForce->setToolTip(tr("An accent must be louder than the notes around it, and a ghost note must be soft: otherwise the note is purple.\nThe force of the other notes is never checked"));
	_pCheckBoxForce->setChecked(true);
	_pButtonLearnForce = new QPushButton(tr("Learn..."), this);
	_pButtonLearnForce->setObjectName("buttonLearnForce");
	_pButtonLearnForce->setToolTip(tr("Find the two values below while you play"));
	connect(_pButtonLearnForce, &QPushButton::clicked, this, [this, pMenu]()
	{
		pMenu->close(); // It opens a window
		emit signalLearnForce();
	});
	QHBoxLayout* pCheck = new QHBoxLayout;
	pCheck->addWidget(_pCheckBoxForce);
	pCheck->addStretch(1);
	pCheck->addWidget(_pButtonLearnForce);
	pChecked->addLayout(pCheck);
	QHBoxLayout* pForce = new QHBoxLayout;
	pForce->setContentsMargins(boxWidth, 0, 0, 0);
	const ScoreMatcher::ForceCheck defaultCheck;
	_pSpinBoxAccents = new QSpinBox(this);
	_pSpinBoxAccents->setObjectName("spinBoxAccents");
	_pSpinBoxAccents->setRange(ScoreMatcher::ForceCheck::MIN_ACCENT_PERCENT, ScoreMatcher::ForceCheck::MAX_ACCENT_PERCENT);
	_pSpinBoxAccents->setValue(defaultCheck.accentPercent);
	_pSpinBoxAccents->setPrefix("+");
	_pSpinBoxAccents->setSuffix(tr(" %"));
	_pSpinBoxAccents->setToolTip(tr("An accent must be louder than your hits around it on the same pad, at least by this percentage"));
	_pSpinBoxGhosts = new QSpinBox(this);
	_pSpinBoxGhosts->setObjectName("spinBoxGhosts");
	_pSpinBoxGhosts->setRange(ScoreMatcher::ForceCheck::MIN_GHOST_LIMIT, ScoreMatcher::ForceCheck::MAX_GHOST_LIMIT);
	_pSpinBoxGhosts->setValue(defaultCheck.ghostLimit);
	_pSpinBoxGhosts->setPrefix("< ");
	_pSpinBoxGhosts->setToolTip(tr("The velocity of a ghost note must be under this value (the maximum of a hit is 127)"));
	for (const std::pair<QString, QSpinBox*>& value : {std::make_pair(tr("Accents"), _pSpinBoxAccents), std::make_pair(tr("Ghosts"), _pSpinBoxGhosts)})
	{
		pForce->addWidget(new QLabel(value.first, this));
		pForce->addWidget(value.second);
		value.second->setKeyboardTracking(false);
		connect(value.second, &QSpinBox::valueChanged, this, &ExercisesWidget::updateForce);
	}
	pForce->addStretch(1);
	pChecked->addLayout(pForce);
	connect(_pCheckBoxForce, &QCheckBox::toggled, this, &ExercisesWidget::updateForce);
	_pCheckBoxPrecise = new QCheckBox(tr("Precise timing"), this);
	_pCheckBoxPrecise->setObjectName("checkBoxPreciseTime");
	_pCheckBoxPrecise->setToolTip(tr("Not checked: a hit is right at most %1 ms before or after its note, as in the default profile of YARG.\n"
			"Checked: as the Precision profile of YARG, at most %2 ms when the notes are far from each other, down to %3 ms when they are near")
			.arg(ScoreMatcher::WINDOW).arg(ScoreMatcher::PRECISE_MAX_WINDOW/2).arg(ScoreMatcher::PRECISE_MIN_WINDOW/2));
	connect(_pCheckBoxPrecise, &QCheckBox::toggled, this, &ExercisesWidget::signalPreciseTime);
	pChecked->addWidget(_pCheckBoxPrecise);
	_pLabelKitLimits = new QLabel(this);
	_pLabelKitLimits->setObjectName("labelKitLimits");
	_pLabelKitLimits->setWordWrap(true);
	_pLabelKitLimits->setToolTip(tr("What your drum kit can't do is not checked. It comes from the settings, page Triggers:\n"
			"the controller of the hi-hat pedal, the trigger of the pedal with its note, the elements and the zones of the notes"));
	_pLabelKitLimits->hide();
	pChecked->addWidget(_pLabelKitLimits);
	pChecked->addWidget(new GroupLine(pPanel));
	addTitle(tr("After an exercise"));
	_pCheckBoxCommands = new QCheckBox(tr("Commands from the drum kit"), this);
	_pCheckBoxCommands->setObjectName("checkBoxDrumCommands");
	_pCheckBoxCommands->setToolTip(tr("At the end of an exercise, choose what to do next in the report with your pads.\n"
			"The report shows these pads, and when they are ready"));
	connect(_pCheckBoxCommands, &QCheckBox::toggled, this, &ExercisesWidget::signalDrumCommands);
	QHBoxLayout* pCommands = new QHBoxLayout;
	pCommands->addWidget(_pCheckBoxCommands);
	QPushButton* pButtonPads = new QPushButton(tr("Pads..."), this);
	pButtonPads->setObjectName("buttonCommandPads");
	pButtonPads->setToolTip(tr("Choose the pads which are used in the report"));
	connect(pButtonPads, &QPushButton::clicked, this, [this, pMenu]()
	{
		pMenu->close();
		emit signalCommandPads();
	});
	pCommands->addStretch(1);
	pCommands->addWidget(pButtonPads);
	pChecked->addLayout(pCommands);
	addPanel(pMenu, pPanel);
}

ExercisesWidget::~ExercisesWidget()
{
}

/**
 * The pack with its name, its menu and its description, and "My Scores": one tab and one tree for each of them.
 */
void ExercisesWidget::createList(QVBoxLayout* pLayout)
{
	_pSourceChanged = new QWidget(this);
	_pSourceChanged->setObjectName("widgetSourceChanged");
	QHBoxLayout* pChanged = new QHBoxLayout(_pSourceChanged);
	pChanged->setContentsMargins(0, 0, 0, 0);
	_pLabelSourceChanged = new QLabel(this);
	_pLabelSourceChanged->setTextFormat(Qt::PlainText);
	_pLabelSourceChanged->setWordWrap(true);
	pChanged->addWidget(_pLabelSourceChanged, 1);
	QPushButton* pButtonDraw = new QPushButton(Icons::get(Icons::SESSION_REPLAY), tr("Draw Again"), this);
	pButtonDraw->setObjectName("buttonDrawAgain");
	connect(pButtonDraw, &QPushButton::clicked, this, [this]() {emit signalDrawAgain(_current);});
	pChanged->addWidget(pButtonDraw);
	_pSourceChanged->hide();
	pLayout->addWidget(_pSourceChanged);

	_pTabs = new QTabBar(this);
	_pTabs->setObjectName("tabsLists");
	_pTabs->setExpanding(false);
	_pTabs->addTab(Icons::get(Icons::PACK), tr("Exercise Pack"));
	_pTabs->addTab(Icons::get(Icons::TEMPLATE), tr("My Scores")); // The icon of the scores which are not the ones of eProDrums, in the list
	_pTabs->setTabToolTip(PACK_TAB, tr("Lessons in a file, which can be given to someone else"));
	_pTabs->setTabToolTip(SCORES_TAB, tr("Your songs, your patterns and the scores that you drop on the window. They are in no pack: they stay when you open another one"));
	QHBoxLayout* pTabs = new QHBoxLayout;
	pTabs->addWidget(_pTabs, 1);
	QPushButton* pButtonAdd = new QPushButton(Icons::get(Icons::ADD), tr("Add"), this);
	pButtonAdd->setObjectName("buttonAddExercise");
	pButtonAdd->setToolTip(tr("Add something to the list which is displayed, in the selected folder"));
	QMenu* pMenuAdd = new QMenu(pButtonAdd);
	pMenuAdd->setObjectName("menuAddExercise");
	pMenuAdd->setToolTipsVisible(true);
	QAction* pActionScores = pMenuAdd->addAction(Icons::get(Icons::OPEN), tr("Add Scores..."), this, &ExercisesWidget::signalOpen);
	pActionScores->setObjectName("actionAddScores");
	pActionScores->setToolTip(tr("Drum scores of LilyPond (.ly) or saved results (.exercise). The ones dropped on the window go to My Scores"));
	pMenuAdd->addAction(Icons::get(Icons::ADD), tr("New Folder"), this, [this]() {emit signalAddFolder(getSelectedFolder());})->setObjectName("actionAddFolder");
	pButtonAdd->setMenu(pMenuAdd);
	pTabs->addWidget(pButtonAdd);
	pLayout->addLayout(pTabs);

	_pPack = new QWidget(this);
	_pPack->setObjectName("widgetPack");
	QVBoxLayout* pPack = new QVBoxLayout(_pPack);
	pPack->setContentsMargins(0, 0, 0, 0);
	QHBoxLayout* pTitle = new QHBoxLayout;
	_pButtonFold = new QToolButton(this);
	_pButtonFold->setObjectName("buttonFoldDescription");
	_pButtonFold->setAutoRaise(true);
	_pButtonFold->setToolTip(tr("Show or hide the description"));
	connect(_pButtonFold, &QToolButton::clicked, this, [this]()
	{
		setDescriptionFolded(!_pDescription->isHidden());
		emit signalDescriptionFolded(_pDescription->isHidden());
	});
	pTitle->addWidget(_pButtonFold);
	_pLabelList = new QLabel(this);
	_pLabelList->setObjectName("labelList");
	_pLabelList->setTextFormat(Qt::PlainText);
	_pLabelList->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Preferred); // A long name must not make the dock wider
	QFont font = _pLabelList->font();
	font.setBold(true);
	_pLabelList->setFont(font);
	pTitle->addWidget(_pLabelList, 1);
	_pButtonList = new QPushButton(Icons::get(Icons::PACK), tr("Exercise Pack"), this);
	_pButtonList->setObjectName("buttonList");
	_pButtonList->setToolTip(tr("Open or save a pack of exercises, with its folders and its scores"));
	QMenu* pMenu = new QMenu(_pButtonList);
	pMenu->setObjectName("menuList");
	const auto addAction = [this, pMenu](Icons::Type icon, const QString& text, const char* pName, void (ExercisesWidget::*pSignal)())
	{
		QAction* pAction = pMenu->addAction(Icons::get(icon), text, this, pSignal);
		pAction->setObjectName(pName);
		return pAction;
	};
	addAction(Icons::ADD, tr("New Pack"), "actionNewList", &ExercisesWidget::signalNewList);
	addAction(Icons::OPEN, tr("Open Pack..."), "actionOpenList", &ExercisesWidget::signalOpenList);
	_pMenuRecent = pMenu->addMenu(tr("Recent Packs"));
	_pMenuRecent->setObjectName("menuRecentLists");
	pMenu->addSeparator();
	addAction(Icons::SAVE, tr("Save Pack"), "actionSaveList", &ExercisesWidget::signalSaveList);
	addAction(Icons::SAVE_AS, tr("Save Pack As..."), "actionSaveListAs", &ExercisesWidget::signalSaveListAs);
	pMenu->addSeparator();
	_pActionUndo = pMenu->addAction(Icons::get(Icons::UNDO), tr("Undo"), this, &ExercisesWidget::signalUndo);
	_pActionUndo->setObjectName("actionUndoList");
	_pActionUndo->setShortcut(QKeySequence::Undo);
	_pActionRedo = pMenu->addAction(Icons::get(Icons::REDO), tr("Redo"), this, &ExercisesWidget::signalRedo);
	_pActionRedo->setObjectName("actionRedoList");
	_pActionRedo->setShortcut(QKeySequence(Qt::CTRL | Qt::Key_Y));
	for (QAction* pAction : {_pActionUndo, _pActionRedo})
	{
		pAction->setShortcutContext(Qt::WidgetShortcut); // Only written in the menu, see ExerciseTree
	}
	pMenu->addSeparator();
	QAction* pActionDraw = pMenu->addAction(Icons::get(Icons::SESSION_REPLAY), tr("Draw All the Scores"), this, [this]() {emit signalDrawFolder(ExerciseList::ROOT);});
	pActionDraw->setObjectName("actionDrawAll");
	pActionDraw->setToolTip(tr("LilyPond draws each score the first time that you open it. This draws them all now"));
	pMenu->setToolTipsVisible(true);
	pMenu->addSeparator();
	QMenu* pMenuProvided = pMenu->addMenu(Icons::get(Icons::DRUM), tr("eProDrums Packs"));
	pMenuProvided->setObjectName("menuProvidedLists");
	_pMenuAddProvided = pMenu->addMenu(tr("Add to This Pack"));
	_pMenuAddProvided->setObjectName("menuAddProvided");
	for (const QString& title : ExerciseList::getProvidedLists())
	{
		pMenuProvided->addAction(title, this, [this, title]() {emit signalOpenProvidedList(title);});
		_pMenuAddProvided->addAction(title, this, [this, title]() {emit signalAddProvided(title);});
	}
	_pButtonList->setMenu(pMenu);
	pTitle->addWidget(_pButtonList);
	pPack->addLayout(pTitle);
	createDescription(pPack);
	pLayout->addWidget(_pPack);
	createFilter(pLayout);

	_pTree = createTree("treeExercises");
	_pTreeScores = createTree("treeScores");
	connect(_pTree, &ExerciseTree::signalFilesDropped, this, [this](const QStringList& paths) {emit signalDropped(paths);}); // Not in the pack
	connect(_pTreeScores, &ExerciseTree::signalFilesDropped, this, &ExercisesWidget::signalFilesDropped);
	_pStack = new QStackedWidget(this);
	_pStack->setObjectName("stackExercises");
	_pStack->addWidget(_pTree);
	_pStack->addWidget(_pTreeScores);
	pLayout->addWidget(_pStack, 2);
	pLayout->addWidget(_pLabelNoExercise);
	_pLabelScores = new QLabel(tr("Drop .ly files on the window: they stay here, whatever the pack."), this);
	_pLabelScores->setObjectName("labelScores");
	_pLabelScores->setWordWrap(true);
	_pLabelScores->setEnabled(false); // Grey
	pLayout->addWidget(_pLabelScores);

	_pActionRename = new QAction(tr("Rename"), this);
	_pActionRename->setObjectName("actionRenameExercise");
	_pActionRename->setShortcut(QKeySequence(Qt::Key_F2));
	connect(_pActionRename, &QAction::triggered, this, [this]() {editName(ExerciseTree::getId(getTree()->currentItem()));});
	_pActionRemove = new QAction(Icons::get(Icons::TRASH), QString(), this);
	_pActionRemove->setObjectName("actionRemoveExercise");
	_pActionRemove->setShortcut(QKeySequence(Qt::Key_Delete));
	connect(_pActionRemove, &QAction::triggered, this, [this]()
	{
		const std::vector<int> ids = getTree()->getSelectedIds();
		if (!ids.empty())
		{
			emit signalRemove(ids);
		}
	});
	for (QAction* pAction : {_pActionRename, _pActionRemove})
	{
		pAction->setShortcutContext(Qt::WidgetShortcut);
		_pTree->addAction(pAction);
		_pTreeScores->addAction(pAction);
	}
	connect(_pTabs, &QTabBar::currentChanged, this, &ExercisesWidget::updateTab);
	updateTab();
}

void ExercisesWidget::updateTab()
{
	const bool bScores = isScores();
	_pPack->setVisible(!bScores);
	_pStack->setCurrentWidget(getTree());
	_pLabelScores->setVisible(bScores && _pTreeScores->topLevelItemCount()==0); // Then the user knows
	_pActionRemove->setText(bScores ? tr("Remove from My Scores") : tr("Remove from the Pack"));
	_pLabelNoExercise->setVisible(getTree()->isFiltered() && getTree()->isEmpty());
}

bool ExercisesWidget::isScores() const
{
	return _pTabs->currentIndex()==SCORES_TAB;
}

void ExercisesWidget::showScores(bool state)
{
	_pTabs->setCurrentIndex(state ? SCORES_TAB : PACK_TAB);
}

ExerciseTree* ExercisesWidget::getTree() const
{
	return isScores() ? _pTreeScores : _pTree;
}

/// @return The one which has this exercise or this folder, null if it is in no list
ExerciseTree* ExercisesWidget::findTree(int id) const
{
	return _pTree->findItem(id) ? _pTree : _pTreeScores->findItem(id) ? _pTreeScores : nullptr;
}

ExerciseTree* ExercisesWidget::createTree(const char* pName)
{
	ExerciseTree* pTree = new ExerciseTree(this);
	pTree->setObjectName(pName);
	pTree->setMinimumHeight(3*fontMetrics().lineSpacing()); // In a small window, the button to play is more useful
	pTree->setContextMenuPolicy(Qt::CustomContextMenu);
	connect(pTree, &QTreeWidget::currentItemChanged, this, [this](QTreeWidgetItem* pItem)
	{
		if (pItem && !ExerciseTree::isFolder(pItem))
		{
			emit signalExerciseChosen(ExerciseTree::getId(pItem));
		}
	});
	connect(pTree, &QTreeWidget::itemChanged, this, [this](QTreeWidgetItem* pItem, int column) // Queued: the editor is still open
	{
		if (column!=0)
		{
			return;
		}
		const int id = ExerciseTree::getId(pItem);
		const QString name = pItem->text(0);
		QTimer::singleShot(0, this, [this, id, name]() {emit signalRenamed(id, name);});
	});
	for (const bool bExpanded : {true, false})
	{
		connect(pTree, bExpanded ? &QTreeWidget::itemExpanded : &QTreeWidget::itemCollapsed, this, [this, pTree, bExpanded](QTreeWidgetItem* pItem)
		{
			if (!pTree->isFiltered()) // The search opens all the folders
			{
				emit signalExpanded(ExerciseTree::getId(pItem), bExpanded);
			}
		});
	}
	connect(pTree, &ExerciseTree::signalMoved, this, &ExercisesWidget::signalMoved);
	connect(pTree, &ExerciseTree::signalUndo, this, &ExercisesWidget::signalUndo);
	connect(pTree, &ExerciseTree::signalRedo, this, &ExercisesWidget::signalRedo);
	connect(pTree, &QWidget::customContextMenuRequested, this, &ExercisesWidget::showListMenu);
	return pTree;
}

/**
 * Formatted text, replaced by its Markdown text when the user clicks on the pencil.
 */
void ExercisesWidget::createDescription(QVBoxLayout* pParentLayout)
{
	_pDescription = new QWidget(this);
	_pDescription->setObjectName("widgetDescription");
	QHBoxLayout* pLayout = new QHBoxLayout(_pDescription);
	pLayout->setContentsMargins(0, 0, 0, 0);
	_pViewDescription = new MarkdownView(MAX_DESCRIPTION_LINES, this);
	_pViewDescription->setObjectName("viewDescription");
	_pViewDescription->setPlaceholderText(tr("Description of the pack: goal, instructions..."));
	pLayout->addWidget(_pViewDescription, 1);
	_pEditDescription = new QPlainTextEdit(this);
	_pEditDescription->setObjectName("editDescription");
	_pEditDescription->setPlaceholderText(tr("**bold**, *italic*, # title, - list, [link](https://...)"));
	_pEditDescription->setTabChangesFocus(true);
	_pEditDescription->setVerticalScrollBarPolicy(Qt::ScrollBarAsNeeded);
	_pEditDescription->installEventFilter(this);
	_pEditDescription->hide();
	connect(_pEditDescription, &QPlainTextEdit::textChanged, this, [this]() {emit signalDescriptionChanged(_pEditDescription->toPlainText());});
	connect(_pEditDescription->document()->documentLayout(), &QAbstractTextDocumentLayout::documentSizeChanged, this, &ExercisesWidget::updateDescriptionHeight);
	pLayout->addWidget(_pEditDescription, 1);
	_pButtonEdit = new QToolButton(this);
	_pButtonEdit->setObjectName("buttonEditDescription");
	_pButtonEdit->setAutoRaise(true);
	_pButtonEdit->setIcon(Icons::get(Icons::EDIT));
	_pButtonEdit->setToolTip(tr("Write the description, in Markdown"));
	_pButtonEdit->setFocusPolicy(Qt::NoFocus); // A second click ends the edition
	connect(_pButtonEdit, &QToolButton::clicked, this, [this]() {editDescription(_pEditDescription->isHidden());});
	pLayout->addWidget(_pButtonEdit, 0, Qt::AlignTop);
	pParentLayout->addWidget(_pDescription);
	updateDescriptionHeight();
	setDescriptionFolded(false);
}

void ExercisesWidget::setDescriptionFolded(bool bFolded)
{
	_pButtonFold->setArrowType(bFolded ? Qt::RightArrow : Qt::DownArrow);
	_pDescription->setHidden(bFolded);
}

void ExercisesWidget::editDescription(bool state)
{
	if (state!=_pEditDescription->isHidden())
	{
		return;
	}
	_pViewDescription->setVisible(!state);
	_pEditDescription->setVisible(state);
	if (state)
	{
		updateDescriptionHeight();
		_pEditDescription->setFocus();
	}
	else
	{
		_pViewDescription->setText(_pEditDescription->toPlainText());
		emit signalDescriptionFinished();
	}
}

void ExercisesWidget::createFilter(QVBoxLayout* pParentLayout)
{
	QHBoxLayout* pLayout = new QHBoxLayout;
	_pEditSearch = new QLineEdit(this);
	_pEditSearch->setObjectName("editSearch");
	_pEditSearch->setPlaceholderText(tr("Search (Ctrl+F)"));
	_pEditSearch->setClearButtonEnabled(true);
	_pEditSearch->setToolTip(tr("Words of the name, of the folder or of the instructions, in any order"));
	_pEditSearch->installEventFilter(this);
	connect(_pEditSearch, &QLineEdit::textChanged, this, &ExercisesWidget::updateFilter);
	pLayout->addWidget(_pEditSearch, 1);
	_pComboBoxState = new QComboBox(this);
	_pComboBoxState->setObjectName("comboBoxState");
	_pComboBoxState->addItem(Icons::get(Icons::DRUM), tr("All"), int(ExerciseTree::ALL));
	const auto addState = [this](const QString& text, ExerciseReport::Grade grade, ExerciseTree::StateFilter filter)
	{
		_pComboBoxState->addItem(QIcon(ExerciseReportView::createIcon(grade, 16, devicePixelRatioF())), text, int(filter));
	};
	addState(tr("To work on"), ExerciseReport::ALMOST, ExerciseTree::TO_WORK_ON);
	addState(tr("Not played yet"), ExerciseReport::NOT_PLAYED, ExerciseTree::NOT_PLAYED);
	addState(tr("Done"), ExerciseReport::DONE, ExerciseTree::DONE);
	addState(tr("Stuck"), ExerciseReport::TO_WORK_ON, ExerciseTree::STUCK);
	_pComboBoxState->addItem(Icons::get(Icons::SESSION_REPLAY), tr("To play again"), int(ExerciseTree::PLAY_AGAIN));
	_pComboBoxState->setToolTip(tr("State of the exercises. To work on: red or orange.\nStuck: not done, and your last %1 whole attempts are not better than before.\nTo play again: done, and not played for %2 days")
		.arg(int(ExerciseStats::STUCK_ATTEMPTS)).arg(int(ExerciseStats::AGAIN_DAYS)));
	connect(_pComboBoxState, &QComboBox::currentIndexChanged, this, &ExercisesWidget::updateFilter);
	pLayout->addWidget(_pComboBoxState);
	pParentLayout->addLayout(pLayout);
	_pLabelNoExercise = new QLabel(tr("No exercise found."), this);
	_pLabelNoExercise->setObjectName("labelNoExercise");
	_pLabelNoExercise->hide();
	QShortcut* pShortcut = new QShortcut(QKeySequence::Find, this);
	connect(pShortcut, &QShortcut::activated, this, [this]()
	{
		_pEditSearch->setFocus(Qt::ShortcutFocusReason);
		_pEditSearch->selectAll();
	});
}

void ExercisesWidget::updateFilter()
{
	for (ExerciseTree* pTree : {_pTree, _pTreeScores})
	{
		pTree->setFilter(_pEditSearch->text(), ExerciseTree::StateFilter(_pComboBoxState->currentData().toInt()));
	}
	_pLabelNoExercise->setVisible(getTree()->isFiltered() && getTree()->isEmpty());
	emit signalFilterChanged();
}

void ExercisesWidget::clearFilter()
{
	if (_pTree->isFiltered())
	{
		const QSignalBlocker blockerSearch(_pEditSearch);
		const QSignalBlocker blockerState(_pComboBoxState);
		_pEditSearch->clear();
		_pComboBoxState->setCurrentIndex(0);
		updateFilter();
	}
}

void ExercisesWidget::setUndo(const QString& undoText, const QString& redoText)
{
	const auto update = [](QAction* pAction, const QString& name, const QString& text)
	{
		pAction->setText(text.isEmpty() ? name : name+" "+QString(text).replace('&', "&&"));
		pAction->setEnabled(!text.isEmpty());
	};
	update(_pActionUndo, tr("Undo"), undoText);
	update(_pActionRedo, tr("Redo"), redoText);
}

void ExercisesWidget::setNeighbors(const QString& previous, const QString& next)
{
	_previousName = previous;
	_nextName = next;
	updateNeighbors();
}

void ExercisesWidget::setPlayText(const QString& text, const QString& followText, const QString& loopText)
{
	_loopText = loopText.isEmpty() ? tr("Play in a Loop") : loopText;
	_playText = text;
	_followText = followText;
	updatePlay();
	emit signalPlayTextChanged();
}

QString ExercisesWidget::getPlayText() const
{
	return getPlayText(_bFollowing);
}

QString ExercisesWidget::getPlayText(bool bFollowing) const
{
	return bFollowing ? (_followText.isEmpty() ? tr("Follow the Score") : _followText) : _playText.isEmpty() ? tr("Play the Exercise") : _playText;
}

void ExercisesWidget::setFollowing(bool state)
{
	if (state!=_bFollowing)
	{
		_bFollowing = state;
		updatePlay();
		emit signalFollowing(state);
		emit signalPlayTextChanged();
	}
}

/// The button to play does the same thing the next times
void ExercisesWidget::playAs(bool bFollowing)
{
	setFollowing(bFollowing);
	togglePlay();
}

void ExercisesWidget::setDrums(bool state) {_pButtonDrums->setChecked(state);}
bool ExercisesWidget::isDrums() const {return _pButtonDrums->isChecked();}
void ExercisesWidget::setDrumsVolume(int percent) {_pSliderDrums->setValue(percent);}
int ExercisesWidget::getDrumsVolume() const {return _pSliderDrums->value();}

void ExercisesWidget::setSoundsMenu(QMenu* pMenu)
{
	pMenu->setTitle(tr("Sounds"));
	_pMenuDrums->addMenu(pMenu);
}

void ExercisesWidget::setDrumsWarning(const QString& text)
{
	_pLabelDrums->setText(text);
	updateDrums();
}

void ExercisesWidget::updateDrums()
{
	_pSliderDrums->setEnabled(_pButtonDrums->isChecked());
	_pLabelDrums->setVisible(_pButtonDrums->isChecked() && !_pLabelDrums->text().isEmpty());
}

void ExercisesWidget::setBest(bool bPlay, bool bNext)
{
	if (bPlay!=_bPlayBest || bNext!=_bNextBest)
	{
		_bPlayBest = bPlay;
		_bNextBest = bNext;
		updatePlay();
	}
}

void ExercisesWidget::updatePlay()
{
	const auto setButton = [this](QPushButton* pButton, const QString& text, bool bBest)
	{
		pButton->setText(text);
		QFont buttonFont = font();
		buttonFont.setBold(bBest);
		pButton->setFont(buttonFont);
	};
	const bool bPlaying = _pPlayer->isPlaying() || _bChaining;
	setButton(_pButtonPlay, bPlaying ? tr("Stop") : getPlayText(), _bPlayBest && !bPlaying);
	_pButtonPlay->setIcon(Icons::get(bPlaying ? Icons::STOP : Icons::PLAY));
	_pButtonPlay->setEnabled(_pPlayer->getState()!=ExercisePlayer::EMPTY && !_bBusy);
	const bool bNext = _bNextBest && !bPlaying;
	setButton(_pButtonNext, bNext ? tr("Next") : QString(), bNext);
	_pButtonLadder->setEnabled(!_bFollowing); // There is no result to change the tempo
	updateColors();
}

/// Green to play, red to stop. The color of the text is written because a style sheet keeps the one of the previous theme
void ExercisesWidget::updateColors()
{
	const bool bPlaying = _pPlayer->isPlaying() || _bChaining;
	for (QPushButton* pButton : {_pButtonPlay, _pButtonPlayMenu})
	{
		const bool bEnabled = pButton->isEnabled();
		const QString style = QString("QPushButton {color: %1; background-color: rgba(%2); border: none; border-radius: 4px; padding: 6px 4px;}"
				"QPushButton:hover {background-color: rgba(%3);}"
				"QPushButton::menu-indicator {subcontrol-origin: padding; subcontrol-position: center;}")
			.arg(palette().color(bEnabled ? QPalette::Active : QPalette::Disabled, QPalette::WindowText).name(),
				!bEnabled ? "128, 128, 128, 40" : bPlaying ? "239, 68, 68, 70" : "34, 197, 94, 70", !bEnabled ? "128, 128, 128, 40" : bPlaying ? "239, 68, 68, 110" : "34, 197, 94, 110");
		if (pButton->styleSheet()!=style)
		{
			pButton->setStyleSheet(style);
		}
	}
}

void ExercisesWidget::changeEvent(QEvent* pEvent)
{
	if (pEvent->type()==QEvent::PaletteChange && _pButtonPlay)
	{
		updateColors();
	}
	QWidget::changeEvent(pEvent);
}

void ExercisesWidget::setGoal(const QString& text)
{
	_goal = text;
	updateResult();
}

/// The one of the list, or the one of a score which is only shown
void ExercisesWidget::updateName()
{
	const ExerciseTree* pTree = _current!=ExerciseList::ROOT ? findTree(_current) : nullptr;
	const QTreeWidgetItem* pItem = pTree ? pTree->findItem(_current) : nullptr;
	const QString name = pItem ? pItem->text(0) : _pPlayer->getScore().title;
	static_cast<ExerciseName*>(_pName)->setNames(name, pItem && pItem->parent() ? pItem->parent()->text(0) : QString());
	_pName->setVisible(!name.isEmpty());
}

void ExercisesWidget::updateNeighbors()
{
	const bool bEnabled = !_pPlayer->isPlaying() && !_bChaining;
	_pButtonPrevious->setEnabled(bEnabled && !_previousName.isEmpty());
	_pButtonPrevious->setToolTip(_previousName.toHtmlEscaped());
	_pButtonNext->setEnabled(bEnabled && !_nextName.isEmpty());
	_pButtonNext->setToolTip(_nextName.toHtmlEscaped());
	emit signalNeighborsChanged();
}

void ExercisesWidget::showListMenu(const QPoint& position)
{
	ExerciseTree* pTree = getTree();
	const int root = pTree->getRoot();
	const QTreeWidgetItem* pItem = pTree->itemAt(position);
	const int folder = pTree->getFolderId(pItem && !ExerciseTree::isFolder(pItem) ? pItem->parent() : pItem);
	QMenu menu(this);
	menu.addAction(Icons::get(Icons::OPEN), tr("Add Scores Here..."), this, [this, folder]() {emit signalAddFiles(folder);});
	menu.addAction(Icons::get(Icons::ADD), tr("New Folder"), this, [this, folder]() {emit signalAddFolder(folder);});
	if (pItem && !pItem->parent() && ExerciseTree::isFolder(pItem)) // The empty part of a long list is hard to reach
	{
		menu.addAction(Icons::get(Icons::ADD), tr("New Root Folder"), this, [this, root]() {emit signalAddFolder(root);});
	}
	if (folder!=root)
	{
		menu.addAction(Icons::get(Icons::SESSION_REPLAY), tr("Draw the Scores of This Folder"), this, [this, folder]() {emit signalDrawFolder(folder);})->setObjectName("actionDrawFolder");
	}
	menu.addAction(Icons::get(Icons::SESSION_REPLAY), tr("Draw All the Scores"), this, [this, root]() {emit signalDrawFolder(root);})->setObjectName("actionDrawAll");
	if ((!pItem || ExerciseTree::isFolder(pItem)) && hasFullScores && hasFullScores(folder))
	{
		QAction* pUpdate = menu.addAction(Icons::get(Icons::SONG), folder==root ? tr("Write All the Full Scores Again from the Songs") : tr("Write the Full Scores of This Folder Again from the Songs"), this,
			[this, folder]() {emit signalUpdateScores(folder);});
		pUpdate->setObjectName("actionUpdateScores");
		pUpdate->setEnabled(!_pPlayer->isPlaying());
	}
	if (pItem)
	{
		const std::vector<int> ids = pTree->getSelectedIds();
		const ExerciseTree::Selection selection = pTree->getSelection();
		menu.addSeparator();
		const auto addAction = [this, &menu](const QIcon& icon, const QString& text, const char* pName, bool bEnabled, const std::function<void()>& action)
		{
			QAction* pAction = menu.addAction(icon, text, this, action);
			pAction->setObjectName(pName);
			pAction->setEnabled(bEnabled);
		};
		if (selection.bMarked && !selection.bNotDone)
		{
			addAction(QIcon(), tr("Remove the Mark"), "actionRemoveMark", true, [this, ids]() {emit signalMarkDone(ids, false);});
		}
		else
		{
			addAction(QIcon(ExerciseReportView::createIcon(ExerciseReport::DONE, 16, devicePixelRatioF())), tr("Mark as Done"), "actionMarkDone", selection.bNotDone, [this, ids]() {emit signalMarkDone(ids, true);});
		}
		addAction(QIcon(), selection.count>1 ? tr("Reset the Results...") : tr("Reset the Result"), "actionResetResult", selection.bResult, [this, ids]() {emit signalReset(ids);});
		addAction(QIcon(), selection.count>1 ? tr("Set These %1 Exercises as an Objective").arg(selection.count) : tr("Set as an Objective"), "actionSetObjective", selection.count>0,
			[this, ids]() {emit signalObjective(ids);});
		const bool bForYarg = canPlayInYarg && canPlayInYarg(ids);
		addAction(Icons::get(Icons::GAME), selection.count>0 && !bForYarg ? tr("Play in YARG: This Song Is Already in YARG") : tr("Play in YARG..."), "actionPlayInYarg", bForYarg,
			[this, ids]() {emit signalPlayInYarg(ids);});
		const bool bOne = ids.size()==1 && !ExerciseTree::isFolder(pItem);
		addAction(Icons::get(Icons::GRAPH), tr("Statistics..."), "actionExerciseStatistics", bOne, [this, ids]() {emit signalExerciseStatistics(ids[0]);});
		menu.addSeparator();
		if (bOne && isFullScore && isFullScore(ids[0]))
		{
			addAction(Icons::get(Icons::SONG), tr("Write This Score Again from the Song"), "actionUpdateScore", !_pPlayer->isPlaying(), [this, ids]() {emit signalUpdateScore(ids[0]);});
		}
		addAction(Icons::get(Icons::TEMPLATE), tr("Print..."), "actionPrintExercise", bOne, [this, ids]() {emit signalPrintExercise(ids[0]);});
		QMenu* pExport = menu.addMenu(Icons::get(Icons::SAVE_AS), selection.count>1 ? tr("Export the %1 Scores").arg(selection.count) : tr("Export the Score"));
		pExport->setObjectName("menuExportScores");
		pExport->setEnabled(selection.count>0);
		pExport->addAction(Icons::get(Icons::SCORE_TEXT), tr("LilyPond Text (.ly)..."), this, [this, ids]() {emit signalExport(ids, false);})->setObjectName("actionExportLilypond");
		pExport->addAction(Icons::get(Icons::SCORE_PDF), tr("PDF Document..."), this, [this, ids]() {emit signalExport(ids, true);})->setObjectName("actionExportPdf");
		menu.addSeparator();
		menu.addAction(_pActionRename);
		menu.addAction(_pActionRemove);
	}
	menu.addSeparator();
	menu.addAction(_pActionUndo);
	menu.addAction(_pActionRedo);
	menu.exec(pTree->viewport()->mapToGlobal(position));
}

/**
 * Of the Markdown text: two lines at least.
 */
void ExercisesWidget::updateDescriptionHeight()
{
	const int lineCount = std::clamp(int(_pEditDescription->document()->size().height()), 2, MAX_EDITED_LINES); // In lines, for a plain text
	const int height = lineCount*_pEditDescription->fontMetrics().lineSpacing()+int(2*_pEditDescription->document()->documentMargin())+2*_pEditDescription->frameWidth()+2;
	_pEditDescription->setFixedHeight(height);
}

void ExercisesWidget::setList(const ExerciseList& list)
{
	_pTree->setList(list.getRoot());
	_pTreeScores->setList(list.getScores());
	int count = 0;
	for (const ExerciseList::Node* pNode : list.getExercises())
	{
		count += ExerciseList::isScore(*pNode) ? 1 : 0;
	}
	_pTabs->setTabText(SCORES_TAB, count>0 ? tr("My Scores (%1)").arg(count) : tr("My Scores")); // A number alone looks like a warning
	for (QAction* pAction : _pMenuAddProvided->actions())
	{
		pAction->setEnabled(!list.hasAllProvided(pAction->text()));
	}
	setDescription(list.description);
	updateTab();
	updateName();
}

void ExercisesWidget::setDescription(const QString& text)
{
	if (_pEditDescription->toPlainText()!=text) // The cursor of the user does not move
	{
		const QSignalBlocker blocker(_pEditDescription);
		_pEditDescription->setPlainText(text);
	}
	if (_pEditDescription->isHidden())
	{
		_pViewDescription->setText(text);
	}
}

void ExercisesWidget::setDrawnExercises(const std::set<int>& ids)
{
	_pTree->setDrawnExercises(ids);
	_pTreeScores->setDrawnExercises(ids);
}

void ExercisesWidget::setSounds(const std::set<int>& ids)
{
	_pTree->setSounds(ids);
	_pTreeScores->setSounds(ids);
}

bool ExercisesWidget::isListed(int id) const
{
	return _pTree->isListed(id) || _pTreeScores->isListed(id);
}

void ExercisesWidget::setStats(const std::map<int, ExerciseTree::Stats>& stats)
{
	_pTree->setStats(stats);
	_pTreeScores->setStats(stats);
}

void ExercisesWidget::setResults(const std::map<int, ExerciseTree::Result>& results)
{
	_pTree->setResults(results);
	_pTreeScores->setResults(results);
	_pLabelNoExercise->setVisible(getTree()->isFiltered() && getTree()->isEmpty());
}

void ExercisesWidget::setDrumCommands(bool state)
{
	_pCheckBoxCommands->setChecked(state);
}

bool ExercisesWidget::isDrumCommands() const
{
	return _pCheckBoxCommands->isChecked();
}

void ExercisesWidget::setCurrentExercise(int id)
{
	ExerciseTree* pTree = id!=_current && id!=ExerciseList::ROOT ? findTree(id) : nullptr;
	if (pTree && !pTree->isListed(id))
	{
		clearFilter(); // It must be visible
	}
	if (pTree)
	{
		showScores(pTree==_pTreeScores); // Only when another exercise is chosen: the user can look at the other list meanwhile
	}
	_current = id;
	_pTree->setCurrentExercise(id);
	_pTreeScores->setCurrentExercise(id);
	updateName();
}

void ExercisesWidget::editName(int id)
{
	if (ExerciseTree* pTree = findTree(id))
	{
		showScores(pTree==_pTreeScores);
		QTreeWidgetItem* pItem = pTree->findItem(id);
		pTree->scrollToItem(pItem);
		pTree->editItem(pItem);
	}
}

void ExercisesWidget::setListFile(const QString& path, const QString& title, bool bModified)
{
	const QString name = path.isEmpty() ? (title.isEmpty() ? tr("New pack") : title) : QFileInfo(path).completeBaseName();
	_pLabelList->setText(bModified ? name+" *" : name);
	_pLabelList->setToolTip(QString("<p>%1%2</p>").arg(path.isEmpty() ? tr("This pack has no file yet") : QDir::toNativeSeparators(path).toHtmlEscaped(),
			bModified ? "<br>"+tr("The last changes are not in the file. They are not lost if you close eProDrums") : QString()));
}

void ExercisesWidget::setRecentLists(const QStringList& paths)
{
	_pMenuRecent->clear();
	for (const QString& path : paths)
	{
		QAction* pAction = _pMenuRecent->addAction(QFileInfo(path).completeBaseName().replace('&', "&&"), this, [this, path]() {emit signalOpenRecentList(path);});
		pAction->setToolTip(QDir::toNativeSeparators(path));
	}
	_pMenuRecent->setToolTipsVisible(true);
	_pMenuRecent->setEnabled(!paths.isEmpty());
}

int ExercisesWidget::getSelectedFolder() const
{
	const QTreeWidgetItem* pItem = getTree()->currentItem();
	return pItem && pItem->isSelected() && ExerciseTree::isFolder(pItem) ? ExerciseTree::getId(pItem) : getTree()->getRoot();
}

void ExercisesWidget::showSourceChanged(const QString& fileName)
{
	_pLabelSourceChanged->setText(tr("The file %1 has changed since this score was drawn.").arg(fileName));
	_pSourceChanged->setVisible(!fileName.isEmpty());
}

/// Only one signal, even if everything is changed
void ExercisesWidget::setForceCheck(const ScoreMatcher::ForceCheck& check)
{
	{
		const QSignalBlocker blockers[] = {QSignalBlocker(_pCheckBoxForce), QSignalBlocker(_pSpinBoxGhosts), QSignalBlocker(_pSpinBoxAccents)};
		_pCheckBoxForce->setChecked(check.bChecked);
		_pSpinBoxGhosts->setValue(check.ghostLimit);
		_pSpinBoxAccents->setValue(check.accentPercent);
	}
	updateForce();
}

ScoreMatcher::ForceCheck ExercisesWidget::getForceCheck() const
{
	ScoreMatcher::ForceCheck check;
	check.bChecked = _pCheckBoxForce->isChecked();
	check.ghostLimit = _pSpinBoxGhosts->value();
	check.accentPercent = _pSpinBoxAccents->value();
	return check;
}

void ExercisesWidget::updateForce()
{
	const bool bChecked = _pCheckBoxForce->isChecked();
	_pSpinBoxGhosts->setEnabled(bChecked);
	_pSpinBoxAccents->setEnabled(bChecked);
	_pButtonLearnForce->setEnabled(bChecked && !_pPlayer->isPlaying());
	emit signalForceCheck();
}

void ExercisesWidget::setPreciseTime(bool state)
{
	_pCheckBoxPrecise->setChecked(state);
}

bool ExercisesWidget::isPreciseTime() const
{
	return _pCheckBoxPrecise->isChecked();
}

void ExercisesWidget::setMusic(bool state) {_pButtonMusic->setChecked(state);}
bool ExercisesWidget::isMusic() const {return _pButtonMusic->isChecked();}
void ExercisesWidget::setMusicVolume(int percent) {_pSliderMusic->setValue(percent);}
int ExercisesWidget::getMusicVolume() const {return _pSliderMusic->value();}
void ExercisesWidget::setSongDrumsVolume(int percent) {_pSliderSongDrums->setValue(percent);}
int ExercisesWidget::getSongDrumsVolume() const {return _pSliderSongDrums->value();}
int ExercisesWidget::getMusicKey() const {return _pKey->getValue();}
int ExercisesWidget::getSongKey() const {return _pComboBoxSongKey->currentData().toInt();}
void ExercisesWidget::setGap(int barCount) {_gap = std::clamp(barCount, 0, int(ExercisePlayer::MAX_GAP));}

void ExercisesWidget::setMusicKey(int semitones)
{
	_pKey->setValue(semitones);
	emit signalMusicStateChanged();
}

void ExercisesWidget::setSongKey(int key)
{
	_pComboBoxSongKey->setCurrentIndex(std::max(0, _pComboBoxSongKey->findData(key)));
	_pKey->setSongKey(key);
	emit signalMusicStateChanged();
}

void ExercisesWidget::setMusicState(bool bSong, bool bFound, bool bDrums)
{
	_bMusicFound = bFound;
	_bSongDrums = bFound && bDrums;
	_pLabelMusic->setText(bFound && !bDrums ? tr("Music of the song, with its drums") : tr("Music of the song"));
	_pButtonMusic->setToolTip(!bFound ? tr("The sound files of this song are not found on this computer")
			: tr("The song is heard with the exercise, at its tempo: slower or faster, it keeps its pitch.\nThe clicks of the metronome follow the song.")
				+(bDrums ? QString() : "\n"+tr("This song has no separate file for its drums: they can't be removed.")));
	_pButtonMusic->setVisible(bSong);
	updateMusic();
}

/// Everything can be changed while playing
void ExercisesWidget::updateMusic()
{
	const bool bMusic = _bMusicFound && _pButtonMusic->isChecked();
	_pButtonMusic->setEnabled(_bMusicFound);
	_pSliderMusic->setEnabled(bMusic);
	_pLabelSongDrums->setVisible(_bSongDrums);
	_pSliderSongDrums->setVisible(_bSongDrums);
	_pSliderSongDrums->setEnabled(bMusic);
	_pKey->setEnabled(bMusic);
	emit signalMusicStateChanged();
}

ExercisesWidget::MusicState ExercisesWidget::getMusicState() const
{
	return MusicState{!_pButtonMusic->isHidden(), _bSongDrums, _bMusicFound, _pSliderMusic->isEnabled(), _pButtonMusic->toolTip()};
}

void ExercisesWidget::setKitLimits(bool bNoPedal, bool bNoControl, bool bSkipped, const QStringList& limits)
{
	QString text = bNoPedal && bNoControl ? tr("Your drum kit has no hi-hat pedal: open or closed, a hit on the hi-hat is right, and the notes of the pedal are not counted.")
		: bNoControl ? tr("Your hi-hat pedal has no controller: open or closed, a hit on the hi-hat is right.")
		: bNoPedal ? tr("No trigger of your drum kit is the hi-hat pedal: its notes are not counted.") : QString();
	text += bSkipped ? " "+tr("This exercise is about it: Next Exercise skips it.") : QString();
	_pLabelKitLimits->setText((QStringList(limits) << text).join("\n").trimmed());
	_pLabelKitLimits->setFixedSize(LIMITS_WIDTH, _pLabelKitLimits->heightForWidth(LIMITS_WIDTH)); // A menu does not ask the height for its width
	_pLabelKitLimits->setVisible(!_pLabelKitLimits->text().isEmpty());
}

void ExercisesWidget::setSkipped(const std::set<int>& ids)
{
	const QString reason = tr("Your drum kit can't play this exercise, which is about the hi-hat pedal: Next Exercise skips it.");
	_pTree->setSkipped(ids, reason);
	_pTreeScores->setSkipped(ids, reason);
}

void ExercisesWidget::setLiveColors(bool state)
{
	_pCheckBoxColors->setChecked(state);
}

bool ExercisesWidget::isLiveColors() const
{
	return _pCheckBoxColors->isChecked();
}

void ExercisesWidget::setTempoLadder(bool state)
{
	_pButtonLadder->setChecked(state);
}

bool ExercisesWidget::isTempoLadder() const
{
	return _pButtonLadder->isChecked();
}

void ExercisesWidget::setChaining(bool state)
{
	if (state!=_bChaining)
	{
		_bChaining = state;
		onStateChanged();
	}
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
	return _resultText;
}

QPushButton* ExercisesWidget::createTempoButton(QSpinBox* pTempo, int step)
{
	QPushButton* pButton = new QPushButton((step>0 ? "+" : "-")+QString::number(std::abs(step)), pTempo->parentWidget());
	pButton->setAutoRepeat(true);
	pButton->setFocusPolicy(Qt::NoFocus);
	pButton->setFixedWidth(pButton->fontMetrics().horizontalAdvance("+55")+14);
	connect(pButton, &QPushButton::clicked, pTempo, [pTempo, step]() {pTempo->setValue(pTempo->value()+step);});
	return pButton;
}

QMenu* ExercisesWidget::getPlayMenu() const {return _pButtonPlayMenu->menu();}

void ExercisesWidget::togglePlay()
{
	if (_bChaining)
	{
		emit signalStop();
	}
	else if (_pPlayer->isPlaying())
	{
		_pPlayer->stop();
	}
	else if (_pButtonPlay->isEnabled())
	{
		emit signalPlay(_pSpinBoxTempo->value(), _pSpinBoxRepeat->value());
	}
}

void ExercisesWidget::playLoop()
{
	if (!_bChaining && !_pPlayer->isPlaying() && _pButtonPlay->isEnabled())
	{
		emit signalPlayLoop(_pSpinBoxTempo->value());
	}
}

void ExercisesWidget::setProgress(const QString& message)
{
	_bBusy = !message.isEmpty();
	_pLabelProgress->setText(message);
	_pLabelProgress->setVisible(_bBusy);
	onStateChanged();
}

void ExercisesWidget::showDrawing(const QString& text, int done, int count)
{
	_timerDrawing.stop();
	_pLabelDrawing->setText(text);
	_pProgressDrawing->setRange(0, count);
	_pProgressDrawing->setValue(done);
	_pProgressDrawing->show();
	_pButtonDrawing->setText(tr("Cancel"));
	_pDrawing->show();
}

void ExercisesWidget::showDrawingResult(const QString& text, bool bHide)
{
	_pLabelDrawing->setText(text);
	_pProgressDrawing->hide();
	_pButtonDrawing->setText(tr("Close"));
	_pDrawing->show();
	if (bHide)
	{
		_timerDrawing.start();
	}
}

void ExercisesWidget::hideDrawing()
{
	_timerDrawing.stop();
	_pDrawing->hide();
}

bool ExercisesWidget::eventFilter(QObject* pObject, QEvent* pEvent)
{
	if (pObject==_pEditDescription)
	{
		if (pEvent->type()==QEvent::FocusOut && static_cast<QFocusEvent*>(pEvent)->reason()!=Qt::PopupFocusReason && static_cast<QFocusEvent*>(pEvent)->reason()!=Qt::ActiveWindowFocusReason)
		{
			QTimer::singleShot(0, this, [this]() {editDescription(false);}); // The editor must have received it
		}
		return QWidget::eventFilter(pObject, pEvent);
	}
	if (pObject==_pEditSearch && pEvent->type()==QEvent::KeyPress)
	{
		const int key = static_cast<QKeyEvent*>(pEvent)->key();
		if (key==Qt::Key_Escape)
		{
			clearFilter();
			return true;
		}
		if (key==Qt::Key_Down)
		{
			getTree()->setFocus();
			return true;
		}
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
	updateName();
}

void ExercisesWidget::onStateChanged()
{
	const bool bPlaying = _pPlayer->isPlaying() || _bChaining; // Nothing else can be chosen between two attempts
	updatePlay();
	_pButtonPlayMenu->setEnabled(!bPlaying);
	updateColors();
	for (QWidget* pWidget : std::initializer_list<QWidget*>{_pTree, _pTreeScores, _pButtonEdit, _pEditSearch, _pComboBoxState})
	{
		pWidget->setEnabled(!bPlaying); // The user can do something else while a score is drawn
	}
	for (QWidget* pWidget : std::initializer_list<QWidget*>{_pButtonList, _pSourceChanged})
	{
		pWidget->setEnabled(!bPlaying && !_bBusy);
	}
	updateNeighbors();
	_pSpinBoxTempo->setEnabled(!bPlaying);
	_pButtonSlower->setEnabled(!bPlaying);
	_pButtonFaster->setEnabled(!bPlaying);
	_pSpinBoxRepeat->setEnabled(!bPlaying);
	_pButtonSave->setEnabled(_pPlayer->getState()==ExercisePlayer::FINISHED);
	_pButtonLearnForce->setEnabled(_pCheckBoxForce->isChecked() && !bPlaying);
	updateMusic();
	updateResult();
	_pButtonFind->setEnabled(_pPlayer->getState()==ExercisePlayer::FINISHED && _pPlayer->getReport().pads.count(Pad::HIHAT)>0);
}

void ExercisesWidget::updateReport()
{
	const ScoreMatcher::Report& report = _pPlayer->getReport();
	if (report.all.count==0)
	{
		_resultText = _pPlayer->isPlaying() && _pPlayer->isFollowed() ? tr("You follow the score: nothing is checked, and nothing is kept in your statistics.")
			: _pPlayer->isPlaying() && !_pPlayer->isCompared() ? tr("Click on Start to compare your hits with the score.") : QString();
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
		for (const ScoreMatcher::SoundError& error : report.soundErrors) {errors << error.getText();}
		addError(report.counts[ScoreMatcher::WRONG_PAD], tr("other pad: %1"));
		addError(report.counts[ScoreMatcher::REMOVED], tr("removed by the settings: %1"));
		addError(report.counts[ScoreMatcher::MISSING], tr("no hit: %1"));
		addError(report.counts[ScoreMatcher::TOO_LOUD], tr("too loud: %1"));
		addError(report.counts[ScoreMatcher::TOO_SOFT], tr("not loud enough: %1"));
		addError(int(report.restHits.size()), tr("on a rest: %1"));
		addError(int(report.extraHits.size()-report.restHits.size()), tr("extra hits: %1"));
		_resultText = tr("<b>%1 % right</b> (%2 of %3)").arg(report.getPercent(), 0, 'f', 0).arg(report.all.right).arg(report.all.count)
				+(errors.isEmpty() ? QString() : "<br>"+errors.join(", "));
	}
	setGoal(_goal);

	_pTable->setRowCount(int(report.pads.size()));
	const int height = _pTable->horizontalHeader()->sizeHint().height()+_pTable->verticalHeader()->length()+2*_pTable->frameWidth();
	_pTable->setMinimumHeight(std::min(height, 6*fontMetrics().lineSpacing()));
	_pTable->setMaximumHeight(height); // The exercises have the height which is left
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
