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

#include "YargExerciseDlg.h"
#include "BorderFrame.h"
#include "Exercises.h"
#include "Icons.h"
#include "PatternView.h"
#include "SoundPlayer.h"
#include "YargExerciseViews.h"
#include "YargExercisesPage.h"

#include <QtCore/QDir>
#include <QtCore/QRandomGenerator>
#include <QtCore/QTimer>
#include <QtCore/QUrl>
#include <QtGui/QDesktopServices>
#include <QtGui/QKeyEvent>
#include <QtGui/QPainter>
#include <QtSvg/QSvgRenderer>
#include <QtWidgets/QCheckBox>
#include <QtWidgets/QComboBox>
#include <QtWidgets/QDialogButtonBox>
#include <QtWidgets/QFileDialog>
#include <QtWidgets/QFormLayout>
#include <QtWidgets/QFrame>
#include <QtWidgets/QGroupBox>
#include <QtWidgets/QHBoxLayout>
#include <QtWidgets/QLabel>
#include <QtWidgets/QLineEdit>
#include <QtWidgets/QListWidget>
#include <QtWidgets/QMenu>
#include <QtWidgets/QPushButton>
#include <QtWidgets/QRadioButton>
#include <QtWidgets/QScrollArea>
#include <QtWidgets/QScrollBar>
#include <QtWidgets/QSpinBox>
#include <QtWidgets/QTabWidget>
#include <QtWidgets/QToolButton>
#include <QtWidgets/QTreeWidget>
#include <QtWidgets/QVBoxLayout>

#include <algorithm>
#include <cmath>
#include <functional>
#include <map>
#include <memory>

namespace
{
	const int ROW_HEIGHT = 78;		// px, of a part
	const int OTHER_FILLS = 4;		// Proposed each time
	const int LINK_BARS[] = {1, 2, 4};
	const QColor COLOR_GOOD(60, 170, 90);

	QLabel* createHint(const QString& text, QWidget* pParent)
	{
		QLabel* pLabel = new QLabel(text, pParent);
		pLabel->setWordWrap(true);
		pLabel->setTextFormat(Qt::PlainText);
		pLabel->setForegroundRole(QPalette::PlaceholderText);
		return pLabel;
	}

	QString getBarText(const YargExercise::Part& part)
	{
		return part.bars.size()==1 ? YargExerciseDlg::tr("1 bar") : YargExerciseDlg::tr("%1 bars").arg(part.bars.size());
	}

	/// Staff, name and origin of a part
	QHBoxLayout* createPartLayout(const YargExercise::Part& part, QWidget* pParent)
	{
		QHBoxLayout* pLayout = new QHBoxLayout();
		YargPartView* pView = new YargPartView(pParent);
		pView->setPart(part);
		pView->setAttribute(Qt::WA_TransparentForMouseEvents); // The row is moved with the mouse
		pLayout->addWidget(pView);
		QVBoxLayout* pLayoutTexts = new QVBoxLayout();
		pLayoutTexts->setSpacing(1);
		QLabel* pLabelName = new QLabel(part.name, pParent);
		pLabelName->setTextFormat(Qt::PlainText);
		QFont font = pLabelName->font();
		font.setBold(true);
		pLabelName->setFont(font);
		pLabelName->setAttribute(Qt::WA_TransparentForMouseEvents);
		QLabel* pLabelDetail = createHint(part.detail, pParent);
		pLabelDetail->setAttribute(Qt::WA_TransparentForMouseEvents);
		pLabelDetail->setAlignment(Qt::AlignLeft|Qt::AlignTop);
		pLayoutTexts->addStretch(1);
		pLayoutTexts->addWidget(pLabelName);
		pLayoutTexts->addWidget(pLabelDetail);
		pLayoutTexts->addStretch(1);
		pLayout->addLayout(pLayoutTexts, 1);
		return pLayout;
	}

	/**
	 * Score drawn by LilyPond, on white paper.
	 */
	class ScorePage : public QWidget
	{
	public:
		ScorePage(const QByteArray& svg, QWidget* pParent):QWidget(pParent),
			_renderer(svg)
		{
			const int WIDTH = 900;
			const QSize size = _renderer.defaultSize();
			setFixedSize(WIDTH, size.width()>0 ? WIDTH*size.height()/size.width() : WIDTH);
		}

	protected:
		void paintEvent(QPaintEvent*) override
		{
			QPainter painter(this);
			painter.fillRect(rect(), Qt::white);
			_renderer.render(&painter, QRectF(rect()));
		}

	private:
		QSvgRenderer _renderer;
	};

	/// Enter and the down arrow in the search field go to the tree: Enter must not close the window
	class SearchKeys : public QObject
	{
	public:
		SearchKeys(QWidget* pTree, QObject* pParent):QObject(pParent), _pTree(pTree) {}

		bool eventFilter(QObject* pObject, QEvent* pEvent) override
		{
			if (pEvent->type()==QEvent::KeyPress)
			{
				const int key = static_cast<QKeyEvent*>(pEvent)->key();
				if (key==Qt::Key_Return || key==Qt::Key_Enter || key==Qt::Key_Down)
				{
					_pTree->setFocus();
					return true;
				}
			}
			return QObject::eventFilter(pObject, pEvent);
		}

	private:
		QWidget* _pTree;
	};

	void addNodes(const ExerciseList::Node& node, QTreeWidgetItem* pParent, const Exercises& exercises)
	{
		for (const ExerciseList::Node::Ptr& pChild : node.children)
		{
			QTreeWidgetItem* pItem = new QTreeWidgetItem(pParent, QStringList(pChild->name));
			pItem->setData(0, Qt::UserRole, pChild->id);
			pItem->setIcon(0, Icons::get(pChild->bFolder ? Icons::OPEN : !pChild->provided.isEmpty() ? Icons::DRUM : Icons::TEMPLATE)); // As in the list of the exercises
			if (pChild->bFolder)
			{
				addNodes(*pChild, pItem, exercises);
			}
			else if (exercises.isFullScore(pChild->id))
			{
				pItem->setDisabled(true);
				pItem->setToolTip(0, YargExerciseDlg::tr("This song is already in YARG"));
			}
		}
	}
}

YargExerciseDlg::YargExerciseDlg(Songs* pSongs, QWidget* pParent):QDialog(pParent),
	_pSongs(pSongs),
	_bFromList(false),
	_pendingCount(0),
	_minTempo(0),
	_maxTempo(0),
	_fillNumber(0),
	_bUpdating(false),
	_bWriting(false),
	_bDrawing(false),
	_bSoundsLoaded(false),
	_soundsRun(0)
{
	setWindowTitle(tr("Exercise for YARG"));
	_pPlayer = new SoundPlayer(this);
	QVBoxLayout* pLayout = new QVBoxLayout(this);
	_pTabs = new QTabWidget(this);
	_pTabs->setObjectName("tabsYargExercise");
	pLayout->addWidget(_pTabs, 1);

	// ----- New exercise
	QWidget* pPage = new QWidget(_pTabs);
	QVBoxLayout* pLayoutPage = new QVBoxLayout(pPage);
	_pLabelContext = new QLabel(pPage);
	_pLabelContext->setObjectName("labelYargContext");
	_pLabelContext->setWordWrap(true);
	_pLabelContext->setTextFormat(Qt::PlainText);
	pLayoutPage->addWidget(_pLabelContext);
	QScrollArea* pArea = new QScrollArea(pPage);
	pArea->setObjectName("scrollYargExercise");
	pArea->setWidgetResizable(true);
	pArea->setFrameShape(QFrame::NoFrame);
	pArea->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
	QWidget* pContent = new QWidget(pArea);
	QVBoxLayout* pLayoutContent = new QVBoxLayout(pContent);
	pLayoutContent->setContentsMargins(0, 0, 4, 0);
	pLayoutContent->addWidget(createPartsGroup());
	pLayoutContent->addWidget(createPlayGroup());
	pLayoutContent->addWidget(createYargGroup());
	pLayoutContent->addStretch(1);
	pArea->setWidget(pContent);
	pLayoutPage->addWidget(pArea, 1);

	_pLabelSummary = new QLabel(pPage);
	_pLabelSummary->setObjectName("labelYargSummary");
	_pLabelSummary->setWordWrap(true);
	_pLabelSummary->setTextFormat(Qt::RichText);
	pLayoutPage->addWidget(_pLabelSummary);
	QHBoxLayout* pLayoutFit = new QHBoxLayout();
	pLayoutFit->addWidget(new QLabel(tr("Fit in about"), pPage));
	_pSpinFit = new QSpinBox(pPage);
	_pSpinFit->setObjectName("spinYargFit");
	_pSpinFit->setRange(1, YargExercise::MAX_MINUTES);
	_pSpinFit->setValue(3);
	_pSpinFit->setSuffix(tr(" min"));
	_pSpinFit->setFocusPolicy(Qt::StrongFocus);
	pLayoutFit->addWidget(_pSpinFit);
	_pButtonFit = new QPushButton(tr("Adjust the Repetitions"), pPage);
	_pButtonFit->setObjectName("buttonYargFit");
	_pButtonFit->setToolTip(tr("Changes how many times each part is played, to be as near as possible to this length"));
	pLayoutFit->addWidget(_pButtonFit);
	pLayoutFit->addStretch(1);
	pLayoutPage->addLayout(pLayoutFit);
	_pTimeline = new YargTimelineView(pPage);
	_pTimeline->setObjectName("timelineYarg");
	pLayoutPage->addWidget(_pTimeline);
	_pLabelLegend = new QLabel(pPage);
	_pLabelLegend->setTextFormat(Qt::RichText);
	_pLabelLegend->setWordWrap(true);
	pLayoutPage->addWidget(_pLabelLegend);
	_pLabelState = new QLabel(pPage);
	_pLabelState->setObjectName("labelYargState");
	_pLabelState->setWordWrap(true);
	_pLabelState->setTextFormat(Qt::PlainText);
	pLayoutPage->addWidget(_pLabelState);
	QHBoxLayout* pLayoutButtons = new QHBoxLayout();
	_pButtonScore = new QPushButton(Icons::get(Icons::SCORE_TEXT), tr("Show the Score"), pPage);
	_pButtonScore->setObjectName("buttonYargScore");
	_pButtonScore->setToolTip(tr("The whole exercise as a score, drawn by LilyPond"));
	_pButtonOpen = new QPushButton(Icons::get(Icons::OPEN), tr("Open the Folder"), pPage);
	_pButtonOpen->hide();
	_pButtonWrite = new QPushButton(Icons::get(Icons::GAME), tr("Write This Exercise for YARG"), pPage);
	_pButtonWrite->setObjectName("buttonYargWrite");
	_pButtonWrite->setDefault(true);
	pLayoutButtons->addWidget(_pButtonScore);
	pLayoutButtons->addStretch(1);
	pLayoutButtons->addWidget(_pButtonOpen);
	pLayoutButtons->addWidget(_pButtonWrite);
	pLayoutPage->addLayout(pLayoutButtons);
	_pTabs->addTab(pPage, tr("New exercise"));

	// ----- Exercises which are written
	_pManager = new YargExercisesPage(_pSongs, _pTabs);
	_pTabs->addTab(_pManager, QString());
	const auto setCount = [this](int count) {_pTabs->setTabText(TAB_MANAGER, tr("My exercises (%1)").arg(count));};
	setCount(_pManager->getCount());
	connect(_pManager, &YargExercisesPage::signalCountChanged, this, setCount);
	connect(_pManager, &YargExercisesPage::signalEdit, this, [this](const YargExercise::Info& info) {edit(info);});
	connect(_pManager, &YargExercisesPage::signalNext, this, [this](const YargExercise::Recipe& recipe, const QString& title)
	{
		YargExercise::Recipe next = recipe;
		next.title = _pSongs->getNewExerciseTitle();
		setRecipe(next, tr("The parts of \"%1\" where you are under %2 %.").arg(title).arg(int(YargExercise::GOOD_PERCENT)));
	});
	connect(_pManager, &YargExercisesPage::signalScore, this, [this](const YargExercise::Recipe& recipe) {showScore(recipe);});

	QDialogButtonBox* pButtons = new QDialogButtonBox(QDialogButtonBox::Close, this);
	connect(pButtons, &QDialogButtonBox::rejected, this, &QDialog::reject);
	pLayout->addWidget(pButtons);

	connect(_pButtonFit, &QPushButton::clicked, this, [this]() {fit();});
	connect(_pButtonScore, &QPushButton::clicked, this, [this]() {showScore(getRecipe());});
	connect(_pButtonWrite, &QPushButton::clicked, this, [this]() {write();});
	connect(_pButtonOpen, &QPushButton::clicked, this, [this]() {QDesktopServices::openUrl(QUrl::fromLocalFile(_directory));});
	connect(_pPlayer, &SoundPlayer::signalFinished, this, [this]() {updateWidgets();});
	resize(820, 860);
	reset(YargExercise::Recipe());
	loadSounds();
}

YargExerciseDlg::~YargExerciseDlg()
{
}

QWidget* YargExerciseDlg::createPartsGroup()
{
	QGroupBox* pGroup = new QGroupBox(tr("1. What you play"), this);
	QVBoxLayout* pLayout = new QVBoxLayout(pGroup);
	_pRadioOne = new QRadioButton(pGroup);
	_pRadioOne->setObjectName("radioYargOne");
	_pRadioOne->setChecked(true);
	_pRadioSeparate = new QRadioButton(pGroup);
	_pRadioSeparate->setObjectName("radioYargSeparate");
	pLayout->addWidget(_pRadioOne);
	pLayout->addWidget(_pRadioSeparate);
	connect(_pRadioOne, &QRadioButton::toggled, this, [this]() {updateSummary();});

	_pListParts = new QListWidget(pGroup);
	_pListParts->setObjectName("listYargParts");
	_pListParts->setDragDropMode(QAbstractItemView::InternalMove);
	_pListParts->setDefaultDropAction(Qt::MoveAction);
	_pListParts->setSelectionMode(QAbstractItemView::SingleSelection);
	_pListParts->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
	_pListParts->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
	_pListParts->setToolTip(tr("Drag a part to move it"));
	pLayout->addWidget(_pListParts);
	const auto changed = [this]()
	{
		if (!_bUpdating)
		{
			QTimer::singleShot(0, this, [this]() {readOrder();}); // After the end of the move
		}
	};
	connect(_pListParts->model(), &QAbstractItemModel::rowsMoved, this, changed);
	connect(_pListParts->model(), &QAbstractItemModel::rowsInserted, this, changed);
	connect(_pListParts->model(), &QAbstractItemModel::rowsRemoved, this, changed);
	_pLabelNoPart = createHint(tr("Nothing to play yet: add a part."), pGroup);
	pLayout->addWidget(_pLabelNoPart);

	QLabel* pLabelAdd = new QLabel(tr("Add a part"), pGroup);
	QFont font = pLabelAdd->font();
	font.setBold(true);
	pLabelAdd->setFont(font);
	pLayout->addWidget(pLabelAdd);
	_pOthers = new QWidget(pGroup);
	_pLayoutOthers = new QVBoxLayout(_pOthers);
	_pLayoutOthers->setContentsMargins(0, 0, 0, 0);
	pLayout->addWidget(_pOthers);
	QHBoxLayout* pLayoutFills = new QHBoxLayout();
	QPushButton* pButtonFills = new QPushButton(tr("Other Fills"), pGroup);
	pButtonFills->setObjectName("buttonYargOtherFills");
	pLayoutFills->addWidget(pButtonFills);
	pLayoutFills->addWidget(createHint(tr("Invented by eProDrums, with the pads that you mix up."), pGroup), 1);
	pLayout->addLayout(pLayoutFills);
	QHBoxLayout* pLayoutChoose = new QHBoxLayout();
	QPushButton* pButtonChoose = new QPushButton(tr("Choose..."), pGroup);
	pButtonChoose->setObjectName("buttonYargChoose");
	pLayoutChoose->addWidget(pButtonChoose);
	pLayoutChoose->addWidget(createHint(tr("An exercise of my list: any exercise of the tree, except the full score of a song."), pGroup), 1);
	pLayout->addLayout(pLayoutChoose);
	connect(pButtonFills, &QPushButton::clicked, this, [this]() {createOtherFills();});
	connect(pButtonChoose, &QPushButton::clicked, this, [this]() {chooseExercises();});
	return pGroup;
}

QWidget* YargExerciseDlg::createPlayGroup()
{
	QGroupBox* pGroup = new QGroupBox(tr("2. How it is played"), this);
	QVBoxLayout* pLayout = new QVBoxLayout(pGroup);
	const auto changed = [this]() {updateSummary();};

	QHBoxLayout* pLayoutLink = new QHBoxLayout();
	pLayoutLink->addWidget(new QLabel(tr("Between the parts"), pGroup));
	_pComboLink = new QComboBox(pGroup);
	_pComboLink->setObjectName("comboYargLink");
	_pComboLink->addItems({tr("A count \"1, 2, 3, 4\""), tr("A silence"), tr("A groove to play"), tr("Nothing")});
	_pComboLink->setFocusPolicy(Qt::StrongFocus);
	pLayoutLink->addWidget(_pComboLink);
	_pComboLinkBars = new QComboBox(pGroup);
	_pComboLinkBars->setObjectName("comboYargLinkBars");
	_pComboLinkBars->addItems({tr("1 bar"), tr("2 bars"), tr("4 bars")});
	_pComboLinkBars->setFocusPolicy(Qt::StrongFocus);
	pLayoutLink->addWidget(_pComboLinkBars);
	_pLabelLink = createHint(QString(), pGroup);
	pLayoutLink->addWidget(_pLabelLink, 1);
	pLayout->addLayout(pLayoutLink);
	connect(_pComboLink, &QComboBox::currentIndexChanged, this, changed);
	connect(_pComboLinkBars, &QComboBox::currentIndexChanged, this, changed);

	QHBoxLayout* pLayoutRepeat = new QHBoxLayout();
	pLayoutRepeat->addWidget(new QLabel(tr("Play everything"), pGroup));
	_pSpinRepeat = new QSpinBox(pGroup);
	_pSpinRepeat->setObjectName("spinYargRepeat");
	_pSpinRepeat->setRange(1, YargExercise::MAX_REPEATS);
	_pSpinRepeat->setFocusPolicy(Qt::StrongFocus);
	pLayoutRepeat->addWidget(_pSpinRepeat);
	pLayoutRepeat->addWidget(new QLabel(tr("times, in the same order"), pGroup));
	pLayoutRepeat->addStretch(1);
	pLayout->addLayout(pLayoutRepeat);
	connect(_pSpinRepeat, &QSpinBox::valueChanged, this, changed);

	QHBoxLayout* pLayoutRandom = new QHBoxLayout();
	_pCheckRandom = new QCheckBox(tr("Add a random part at the end"), pGroup);
	_pCheckRandom->setObjectName("checkYargRandom");
	pLayoutRandom->addWidget(_pCheckRandom);
	_pSpinRandom = new QSpinBox(pGroup);
	_pSpinRandom->setObjectName("spinYargRandom");
	_pSpinRandom->setRange(1, YargExercise::MAX_RANDOM);
	_pSpinRandom->setPrefix(QString("%1 ").arg(QChar(0xD7)));
	_pSpinRandom->setFocusPolicy(Qt::StrongFocus);
	pLayoutRandom->addWidget(_pSpinRandom);
	pLayoutRandom->addWidget(createHint(tr("Each part comes back once, in an order drawn by eProDrums: a new order each time."), pGroup), 1);
	pLayout->addLayout(pLayoutRandom);
	connect(_pCheckRandom, &QCheckBox::toggled, this, changed);
	connect(_pSpinRandom, &QSpinBox::valueChanged, this, changed);

	QHBoxLayout* pLayoutSolos = new QHBoxLayout();
	_pCheckSolos = new QCheckBox(tr("Show my percentage after each part"), pGroup);
	_pCheckSolos->setObjectName("checkYargSolos");
	pLayoutSolos->addWidget(_pCheckSolos);
	pLayoutSolos->addWidget(createHint(tr("YARG shows it as a solo."), pGroup), 1);
	pLayout->addLayout(pLayoutSolos);
	connect(_pCheckSolos, &QCheckBox::toggled, this, changed);

	QHBoxLayout* pLayoutFaster = new QHBoxLayout();
	_pCheckFaster = new QCheckBox(tr("Faster each time"), pGroup);
	_pCheckFaster->setObjectName("checkYargFaster");
	pLayoutFaster->addWidget(_pCheckFaster);
	_pSpinFaster = new QSpinBox(pGroup);
	_pSpinFaster->setObjectName("spinYargFaster");
	_pSpinFaster->setRange(1, YargExercise::MAX_TEMPO_STEP);
	_pSpinFaster->setValue(4);
	_pSpinFaster->setPrefix("+");
	_pSpinFaster->setSuffix(tr(" bpm"));
	_pSpinFaster->setFocusPolicy(Qt::StrongFocus);
	pLayoutFaster->addWidget(_pSpinFaster);
	_pLabelFaster = createHint(QString(), pGroup);
	pLayoutFaster->addWidget(_pLabelFaster, 1);
	pLayout->addLayout(pLayoutFaster);
	connect(_pCheckFaster, &QCheckBox::toggled, this, changed);
	connect(_pSpinFaster, &QSpinBox::valueChanged, this, changed);

	QHBoxLayout* pLayoutListen = new QHBoxLayout();
	_pCheckListen = new QCheckBox(tr("Listen first"), pGroup);
	_pCheckListen->setObjectName("checkYargListen");
	pLayoutListen->addWidget(_pCheckListen);
	pLayoutListen->addWidget(createHint(tr("You hear each part once, with nothing to play, then you play it."), pGroup), 1);
	pLayout->addLayout(pLayoutListen);
	connect(_pCheckListen, &QCheckBox::toggled, this, changed);
	return pGroup;
}

QWidget* YargExerciseDlg::createYargGroup()
{
	QGroupBox* pGroup = new QGroupBox(tr("3. In YARG"), this);
	QFormLayout* pForm = new QFormLayout(pGroup);
	_pEditTitle = new QLineEdit(pGroup);
	_pEditTitle->setObjectName("editYargTitle");
	pForm->addRow(tr("Title"), _pEditTitle);
	QHBoxLayout* pLayoutTempo = new QHBoxLayout();
	_pSpinTempo = new QSpinBox(pGroup);
	_pSpinTempo->setObjectName("spinYargTempo");
	_pSpinTempo->setRange(YargExercise::MIN_TEMPO, YargExercise::MAX_TEMPO);
	_pSpinTempo->setSuffix(tr(" bpm"));
	_pSpinTempo->setFocusPolicy(Qt::StrongFocus);
	pLayoutTempo->addWidget(_pSpinTempo);
	_pLabelTempo = createHint(QString(), pGroup);
	pLayoutTempo->addWidget(_pLabelTempo, 1);
	pForm->addRow(tr("Tempo"), pLayoutTempo);
	connect(_pSpinTempo, &QSpinBox::valueChanged, this, [this]() {updateSummary();});

	QVBoxLayout* pLayoutSounds = new QVBoxLayout();
	QHBoxLayout* pLayoutCombo = new QHBoxLayout();
	_pComboSounds = new QComboBox(pGroup);
	_pComboSounds->setObjectName("comboYargSounds");
	_pComboSounds->addItems({tr("Drums of YARG"), tr("Simple sounds"), tr("My sounds")});
	const QString plugin = _pSongs->getPluginSounds().name;
	if (!plugin.isEmpty() || _pSongs->getExerciseSounds()==Songs::PLUGIN_SOUNDS)
	{
		_pComboSounds->addItem(plugin.isEmpty() ? tr("Drum plugin") : tr("Drum kit of %1").arg(plugin));
	}
	_pComboSounds->setFocusPolicy(Qt::StrongFocus);
	pLayoutCombo->addWidget(_pComboSounds);
	_pButtonListen = new QPushButton(pGroup);
	_pButtonListen->setObjectName("buttonYargListen");
	_pButtonListen->setToolTip(tr("Two bars with all the pads, as they will sound in the exercise"));
	pLayoutCombo->addWidget(_pButtonListen);
	pLayoutCombo->addStretch(1);
	pLayoutSounds->addLayout(pLayoutCombo);
	_pLabelSounds = new QLabel(pGroup);
	_pLabelSounds->setObjectName("labelYargSounds");
	_pLabelSounds->setWordWrap(true);
	_pLabelSounds->setTextFormat(Qt::RichText);
	pLayoutSounds->addWidget(_pLabelSounds);
	_pButtonFill = new QPushButton(tr("Take Them from YARG"), pGroup);
	_pButtonFill->setObjectName("buttonYargFill");
	pLayoutSounds->addWidget(_pButtonFill, 0, Qt::AlignLeft);

	// Nothing is written with other sounds than the chosen ones before the user says so
	_pFrameSounds = new BorderFrame(pGroup, QColor(), PatternView::COLOR_MISSED);
	_pFrameSounds->setObjectName("frameYargSounds");
	QVBoxLayout* pLayoutWarning = new QVBoxLayout(_pFrameSounds);
	_pLabelWarning = new QLabel(_pFrameSounds);
	_pLabelWarning->setObjectName("labelYargWarning");
	_pLabelWarning->setWordWrap(true);
	_pLabelWarning->setTextFormat(Qt::PlainText);
	pLayoutWarning->addWidget(_pLabelWarning);
	QHBoxLayout* pLayoutWarningButtons = new QHBoxLayout();
	_pButtonShowYarg = new QPushButton(tr("Show Where YARG Is..."), _pFrameSounds);
	_pButtonShowYarg->setObjectName("buttonYargShow");
	_pButtonUseMine = new QPushButton(tr("Use My Sounds..."), _pFrameSounds);
	_pButtonUseMine->setObjectName("buttonYargUseMine");
	QMenu* pMenu = new QMenu(_pButtonUseMine);
	pMenu->addAction(tr("Folder with a file for each pad (kick.wav, snare.wav, tom1.wav...)..."), this, [this]() {chooseSounds(true);});
	pMenu->addAction(tr("One file with a hit every 4 seconds..."), this, [this]() {chooseSounds(false);});
	_pButtonUseMine->setMenu(pMenu);
	_pButtonKeepSimple = new QPushButton(tr("Keep the Simple Sounds"), _pFrameSounds);
	_pButtonKeepSimple->setObjectName("buttonYargKeepSimple");
	pLayoutWarningButtons->addWidget(_pButtonShowYarg);
	pLayoutWarningButtons->addWidget(_pButtonUseMine);
	pLayoutWarningButtons->addWidget(_pButtonKeepSimple);
	pLayoutWarningButtons->addStretch(1);
	pLayoutWarning->addLayout(pLayoutWarningButtons);
	pLayoutSounds->addWidget(_pFrameSounds);
	pForm->addRow(tr("Sounds"), pLayoutSounds);
	connect(_pComboSounds, &QComboBox::activated, this, [this](int index)
	{
		if (index==SOUNDS_USER)
		{
			const QString sounds = _pSongs->getExerciseSounds();
			if (sounds.isEmpty() || sounds==Songs::SIMPLE_SOUNDS || sounds==Songs::PLUGIN_SOUNDS)
			{
				_pButtonUseMine->menu()->exec(_pComboSounds->mapToGlobal(QPoint(0, _pComboSounds->height())));
				updateWidgets(); // Nothing is chosen: the list shows the sounds which are used
				return;
			}
		}
		else
		{
			setSounds(index==SOUNDS_YARG ? QString() : QString(index==SOUNDS_PLUGIN ? Songs::PLUGIN_SOUNDS : Songs::SIMPLE_SOUNDS));
		}
	});
	connect(_pButtonListen, &QPushButton::clicked, this, [this]() {listen();});
	connect(_pButtonKeepSimple, &QPushButton::clicked, this, [this]() {setSounds(Songs::SIMPLE_SOUNDS);});
	connect(_pButtonShowYarg, &QPushButton::clicked, this, [this]()
	{
		const QString directory = QFileDialog::getExistingDirectory(this, tr("Folder of YARG, or of its sounds"), _pSongs->getYargFolder());
		if (!directory.isEmpty())
		{
			_pSongs->setYargFolder(directory);
			loadSounds();
		}
	});
	connect(_pButtonFill, &QPushButton::clicked, this, [this]()
	{
		_pSongs->setFilledWithYarg(true);
		loadSounds();
	});

	QVBoxLayout* pLayoutFolder = new QVBoxLayout();
	QHBoxLayout* pLayoutDirectory = new QHBoxLayout();
	_pEditDirectory = new QLineEdit(QDir::toNativeSeparators(_pSongs->getExerciseDirectory()), pGroup);
	_pEditDirectory->setObjectName("editYargDirectory");
	QPushButton* pButtonDirectory = new QPushButton(tr("Browse..."), pGroup);
	pLayoutDirectory->addWidget(_pEditDirectory, 1);
	pLayoutDirectory->addWidget(pButtonDirectory);
	pLayoutFolder->addLayout(pLayoutDirectory);
	_pLabelDirectory = new QLabel(pGroup);
	_pLabelDirectory->setObjectName("labelYargDirectory");
	_pLabelDirectory->setWordWrap(true);
	_pLabelDirectory->setTextFormat(Qt::RichText);
	pLayoutFolder->addWidget(_pLabelDirectory);
	pForm->addRow(tr("Folder"), pLayoutFolder);
	const auto setDirectory = [this]()
	{
		const QString directory = QDir::fromNativeSeparators(_pEditDirectory->text().trimmed());
		if (!directory.isEmpty() && directory!=_pSongs->getExerciseDirectory())
		{
			_pSongs->setExerciseDirectory(directory); // The list of the exercises is read again
			updateWidgets();
		}
	};
	connect(_pEditDirectory, &QLineEdit::editingFinished, this, setDirectory);
	connect(pButtonDirectory, &QPushButton::clicked, this, [this, setDirectory]()
	{
		const QString path = QFileDialog::getExistingDirectory(this, tr("Folder of the exercises for YARG"), _pEditDirectory->text());
		if (!path.isEmpty())
		{
			_pEditDirectory->setText(QDir::toNativeSeparators(path));
			setDirectory();
		}
	});
	return pGroup;
}

void YargExerciseDlg::setContext(const QString& text)
{
	_pLabelContext->setText(text);
	_pLabelContext->setVisible(!text.isEmpty());
}

/**
 * Another exercise in the window: what was proposed is kept.
 */
void YargExerciseDlg::reset(const YargExercise::Recipe& recipe)
{
	_bUpdating = true;
	_recipe = recipe;
	_replaced.clear();
	_bFromList = false;
	_problems.clear();
	_directories.clear();
	_tempoHint.clear();
	_pRadioOne->setChecked(true);
	_pEditTitle->setText(recipe.title);
	_pSpinTempo->setValue(recipe.tempo);
	_pComboLink->setCurrentIndex(recipe.link);
	_pComboLinkBars->setCurrentIndex(recipe.linkBars>=4 ? 2 : recipe.linkBars==2 ? 1 : 0);
	_pSpinRepeat->setValue(recipe.repeatCount);
	_pCheckRandom->setChecked(recipe.randomCount>0);
	_pSpinRandom->setValue(std::max(1, recipe.randomCount));
	_pCheckSolos->setChecked(recipe.bSolos);
	_pCheckFaster->setChecked(recipe.tempoStep>0);
	if (recipe.tempoStep>0)
	{
		_pSpinFaster->setValue(recipe.tempoStep);
	}
	_pCheckListen->setChecked(recipe.bListen);
	_pLabelState->clear();
	_pButtonOpen->hide();
	_bUpdating = false;
	// The parts which leave the exercise are not lost
	_others.erase(std::remove_if(_others.begin(), _others.end(), [this](const YargExercise::Part& part) {return hasPart(part.key);}), _others.end());
	updateParts();
	updateOthers();
	_pTabs->setCurrentIndex(TAB_NEW);
}

bool YargExerciseDlg::hasPart(const QString& key) const
{
	return std::any_of(_recipe.parts.begin(), _recipe.parts.end(), [&key](const YargExercise::Part& part) {return part.key==key;});
}

void YargExerciseDlg::addProposals(const Songs::ExerciseProposal& proposal, bool bInExercise)
{
	_minTempo = proposal.minTempo;
	_maxTempo = proposal.maxTempo;
	const auto isKnown = [this](const QString& key)
	{
		return hasPart(key) || std::any_of(_others.begin(), _others.end(), [&key](const YargExercise::Part& part) {return part.key==key;});
	};
	for (const YargExercise::Part& part : proposal.recipe.parts)
	{
		if (!isKnown(part.key))
		{
			(bInExercise ? _recipe.parts : _others).push_back(part);
		}
	}
	for (const YargExercise::Part& part : proposal.others)
	{
		if (!isKnown(part.key))
		{
			_others.push_back(part);
		}
	}
	for (const std::vector<YargExercise::Part>* pParts : {&proposal.recipe.parts, &proposal.others})
	{
		_fillNumber += int(std::count_if(pParts->begin(), pParts->end(), [](const YargExercise::Part& part) {return part.kind==YargExercise::Part::FILL;}));
	}
	for (const QString& problem : proposal.problems)
	{
		if (!_problems.contains(problem))
		{
			_problems << problem;
		}
	}
	updateParts();
	updateOthers();
}

void YargExerciseDlg::prepare()
{
	// What is known at once, then the real bars of the songs when they are read
	const Songs::ExerciseProposal& idea = _pSongs->getExerciseIdea();
	_others.clear();
	_fillNumber = 0;
	reset(idea.recipe);
	_fillNumber = 0;
	addProposals(idea, true);
	_fillNumber = int(std::count_if(_recipe.parts.begin(), _recipe.parts.end(), [](const YargExercise::Part& part) {return part.kind==YargExercise::Part::FILL;})
		+std::count_if(_others.begin(), _others.end(), [](const YargExercise::Part& part) {return part.kind==YargExercise::Part::FILL;}));
	setContext(idea.recipe.parts.empty() ? tr("Play some songs in YARG first: eProDrums will propose what you miss the most. You can already add exercises of your list.")
		: tr("With what you miss the most in your songs. Drums and metronome only, no music."));
	++_pendingCount;
	updateWidgets();
	const std::vector<YargExercise::Part> before = _recipe.parts;
	_pSongs->prepareExercise(this, [this, before](const Songs::ExerciseProposal& proposal)
	{
		--_pendingCount;
		// If the user has already changed the parts, the bars of the songs are only proposed
		const bool bSame = before.size()==_recipe.parts.size() && std::equal(before.begin(), before.end(), _recipe.parts.begin(), [](const YargExercise::Part& a, const YargExercise::Part& b)
		{
			return a.key==b.key && a.repeatCount==b.repeatCount;
		});
		const int fillNumber = _fillNumber;
		if (bSame && _replaced.isEmpty() && !_bFromList)
		{
			_recipe.parts.clear();
			_others.erase(std::remove_if(_others.begin(), _others.end(), [](const YargExercise::Part& part) {return part.kind==YargExercise::Part::FILL;}), _others.end());
			addProposals(proposal, true);
		}
		else
		{
			addProposals(proposal, false);
		}
		_fillNumber = fillNumber;
		updateWidgets();
	});
}

void YargExerciseDlg::setExercises(const std::vector<int>& ids)
{
	YargExercise::Recipe recipe;
	recipe.title = _pSongs->getNewExerciseTitle();
	recipe.seed = QRandomGenerator::global()->generate();
	reset(recipe);
	_bFromList = true;
	setContext(tr("From your list of exercises. A count before each one, to read it."));
	addExercises(ids);

	// What the user misses in their songs is proposed, but not added
	++_pendingCount;
	_pSongs->prepareExercise(this, [this](const Songs::ExerciseProposal& proposal)
	{
		--_pendingCount;
		const int minTempo = _minTempo;
		const int maxTempo = _maxTempo;
		addProposals(proposal, false);
		_minTempo = minTempo;
		_maxTempo = maxTempo;
		updateWidgets();
	});
	updateWidgets();
}

void YargExerciseDlg::edit(const YargExercise::Info& info)
{
	reset(info.recipe);
	_replaced = info.directory;
	_pEditTitle->setText(info.title);
	setContext(tr("You change the exercise \"%1\": it is written again in the same place, and the previous one goes to the recycle bin. Your scores of the previous one stay in YARG.").arg(info.title));
	updateWidgets();
}

void YargExerciseDlg::setRecipe(const YargExercise::Recipe& recipe, const QString& text)
{
	reset(recipe);
	setContext(text);
	updateWidgets();
}

void YargExerciseDlg::showManager()
{
	_pTabs->setCurrentIndex(TAB_MANAGER);
}

void YargExerciseDlg::addExercises(const std::vector<int>& ids)
{
	Exercises& rExercises = _pSongs->getExercises();
	int fullScores = 0;
	std::vector<Exercises::ListedExercise> exercises = rExercises.getListedExercises(ids, &fullScores);
	if (fullScores>0)
	{
		_problems << (fullScores==1 ? tr("The full score of a song is left out: this song is already in YARG.") : tr("%1 full scores of songs are left out: these songs are already in YARG.").arg(fullScores));
	}
	// Only the ones which still fit: the score of the other ones is not even drawn
	const size_t room = size_t(YargExercise::MAX_PARTS)-std::min(size_t(YargExercise::MAX_PARTS), _recipe.parts.size());
	if (exercises.size()>room)
	{
		const size_t leftOut = exercises.size()-room;
		_problems << (leftOut==1 ? tr("1 exercise is left out: an exercise for YARG has %1 parts at most.").arg(int(YargExercise::MAX_PARTS))
			: tr("%1 exercises are left out: an exercise for YARG has %2 parts at most.").arg(leftOut).arg(int(YargExercise::MAX_PARTS)));
		exercises.resize(room);
	}
	for (const Exercises::ListedExercise& exercise : exercises)
	{
		++_pendingCount;
		rExercises.requestScore(exercise.id, this, [this, exercise](const Score& score, const QString& error)
		{
			--_pendingCount;
			YargExercise::Part part;
			if (!error.isEmpty())
			{
				_problems << error;
			}
			else if (!YargExercise::createScorePart(score, exercise.name, part))
			{
				_problems << tr("\"%1\" has no note that YARG can show.").arg(exercise.name);
			}
			else if (!hasPart(part.key) && _recipe.parts.size()>=size_t(YargExercise::MAX_PARTS))
			{
				_problems << tr("\"%1\" is left out: an exercise for YARG has %2 parts at most.").arg(exercise.name).arg(int(YargExercise::MAX_PARTS));
			}
			else if (!hasPart(part.key))
			{
				// A short exercise is played several times
				const int MIN_BARS = 4;
				part.repeatCount = std::max(1, MIN_BARS/int(std::max<size_t>(1, part.bars.size())));
				part.tempo = exercise.tempo>0 ? exercise.tempo : score.getTempo();
				const QString tempo = part.tempo<=0 ? QString() : exercise.tempo>0 ? tr(" Your best tempo: %1 bpm.").arg(qRound(part.tempo)) : tr(" Written at %1 bpm.").arg(qRound(part.tempo));
				part.detail = (exercise.path.isEmpty() ? tr("From your list of exercises.") : tr("From your list of exercises: %1.").arg(exercise.path))+tempo;
				_others.erase(std::remove_if(_others.begin(), _others.end(), [&part](const YargExercise::Part& other) {return other.key==part.key;}), _others.end());
				_recipe.parts.push_back(part);
				if (_bFromList)
				{
					// One tempo for all of them: the slowest one
					double tempo = 0;
					for (const YargExercise::Part& other : _recipe.parts)
					{
						if (other.kind==YargExercise::Part::EXERCISE && other.tempo>0)
						{
							tempo = tempo>0 ? std::min(tempo, other.tempo) : other.tempo;
						}
					}
					if (tempo>0)
					{
						_pSpinTempo->setValue(qRound(tempo));
					}
					const size_t count = std::count_if(_recipe.parts.begin(), _recipe.parts.end(), [](const YargExercise::Part& other) {return other.kind==YargExercise::Part::EXERCISE;});
					_tempoHint = count>1 ? tr("the slowest of your %1 exercises").arg(count) : exercise.tempo>0 ? tr("your best tempo in this exercise") : tr("the tempo of this exercise");
					if (count==1 && _recipe.parts.size()==1)
					{
						_pEditTitle->setText(part.name);
					}
					else if (count==2)
					{
						_pEditTitle->setText(_pSongs->getNewExerciseTitle());
					}
				}
				updateParts();
				updateOthers();
			}
			updateWidgets();
		});
	}
	if (_pendingCount==0 && !_bWriting && !_bDrawing)
	{
		_pLabelState->setText(_problems.join(' ')); // Nothing to read: what is left out is told at once
	}
	updateWidgets();
}

void YargExerciseDlg::chooseExercises()
{
	QDialog dialog(this);
	dialog.setWindowTitle(tr("Exercises of my list"));
	QVBoxLayout* pLayout = new QVBoxLayout(&dialog);
	QLineEdit* pSearch = new QLineEdit(&dialog);
	pSearch->setObjectName("editYargChooseSearch");
	pSearch->setPlaceholderText(tr("Search..."));
	pSearch->setClearButtonEnabled(true);
	pSearch->setToolTip(tr("Words of the name or of the folder, in any order"));
	pLayout->addWidget(pSearch);
	QTreeWidget* pTree = new QTreeWidget(&dialog);
	pTree->setObjectName("treeYargChoose");
	pTree->setHeaderHidden(true);
	pTree->setSelectionMode(QAbstractItemView::ExtendedSelection);
	const Exercises& exercises = _pSongs->getExercises();
	QTreeWidgetItem* pPack = new QTreeWidgetItem(pTree, QStringList(tr("Exercises")));
	pPack->setData(0, Qt::UserRole, -1);
	pPack->setIcon(0, Icons::get(Icons::OPEN));
	addNodes(exercises.getList().getRoot(), pPack, exercises);
	QTreeWidgetItem* pScores = new QTreeWidgetItem(pTree, QStringList(tr("My Scores")));
	pScores->setData(0, Qt::UserRole, -1);
	pScores->setIcon(0, Icons::get(Icons::OPEN));
	addNodes(exercises.getList().getScores(), pScores, exercises);
	pPack->setExpanded(true);
	pScores->setExpanded(true);

	// The folders opened by a search are closed again when the field is cleared
	const std::shared_ptr<std::map<QTreeWidgetItem*, bool>> pExpanded = std::make_shared<std::map<QTreeWidgetItem*, bool>>();
	connect(pSearch, &QLineEdit::textChanged, pTree, [pTree, pExpanded](const QString& text)
	{
		const QStringList words = text.simplified().split(' ', Qt::SkipEmptyParts);
		if (words.isEmpty())
		{
			for (const auto& state : *pExpanded)
			{
				state.first->setExpanded(state.second);
			}
			pExpanded->clear();
		}
		// @return true if the item or one of its children is shown. An exercise has the names of its folders
		const std::function<bool(QTreeWidgetItem*, const QString&)> filter = [&](QTreeWidgetItem* pItem, const QString& folders)
		{
			const QString name = folders+'/'+pItem->text(0);
			bool bShown = pItem->childCount()==0 && std::all_of(words.begin(), words.end(), [&name](const QString& word) {return name.contains(word, Qt::CaseInsensitive);});
			for (int i=0; i<pItem->childCount(); ++i)
			{
				bShown = filter(pItem->child(i), name) || bShown;
			}
			pItem->setHidden(!words.isEmpty() && !bShown);
			if (!words.isEmpty() && bShown && pItem->childCount()>0)
			{
				pExpanded->insert({pItem, pItem->isExpanded()}); // Only the first time
				pItem->setExpanded(true);
			}
			return bShown;
		};
		for (int i=0; i<pTree->topLevelItemCount(); ++i)
		{
			filter(pTree->topLevelItem(i), QString());
		}
	});
	pSearch->installEventFilter(new SearchKeys(pTree, pSearch));
	pSearch->setFocus();
	pLayout->addWidget(pTree, 1);
	pLayout->addWidget(createHint(tr("A folder adds all its exercises, or the ones found by the search. The full score of a song can't be chosen: this song is already in YARG."), &dialog));
	QDialogButtonBox* pButtons = new QDialogButtonBox(QDialogButtonBox::Ok|QDialogButtonBox::Cancel, &dialog);
	connect(pButtons, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
	connect(pButtons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
	pLayout->addWidget(pButtons);
	dialog.resize(420, 520);
	if (dialog.exec()!=QDialog::Accepted)
	{
		return;
	}
	// During a search, a folder only adds the exercises that are shown
	const bool bSearch = !pSearch->text().simplified().isEmpty();
	std::vector<int> ids;
	const std::function<void(const QTreeWidgetItem*)> add = [&](const QTreeWidgetItem* pItem)
	{
		const int id = pItem->data(0, Qt::UserRole).toInt();
		if (id>=0 && bSearch && pItem->childCount()>0)
		{
			for (int i=0; i<pItem->childCount(); ++i)
			{
				if (!pItem->child(i)->isHidden())
				{
					add(pItem->child(i));
				}
			}
		}
		else if (id>=0)
		{
			ids.push_back(id);
		}
	};
	for (const QTreeWidgetItem* pItem : pTree->selectedItems())
	{
		add(pItem);
	}
	addExercises(ids);
}

void YargExerciseDlg::addOther(size_t index)
{
	if (index<_others.size() && _recipe.parts.size()<size_t(YargExercise::MAX_PARTS))
	{
		_recipe.parts.push_back(_others[index]);
		_others.erase(_others.begin()+qsizetype(index));
		updateParts();
		updateOthers();
	}
}

void YargExerciseDlg::removePart(size_t index)
{
	if (index<_recipe.parts.size())
	{
		_others.insert(_others.begin(), _recipe.parts[index]); // It can come back
		_recipe.parts.erase(_recipe.parts.begin()+qsizetype(index));
		updateParts();
		updateOthers();
	}
}

void YargExerciseDlg::createOtherFills()
{
	_others.erase(std::remove_if(_others.begin(), _others.end(), [](const YargExercise::Part& part) {return part.kind==YargExercise::Part::FILL;}), _others.end());
	for (const YargExercise::Part& fill : _pSongs->createFills(OTHER_FILLS, QRandomGenerator::global()->generate(), _fillNumber+1))
	{
		if (!hasPart(fill.key))
		{
			_others.push_back(fill);
		}
	}
	_fillNumber += OTHER_FILLS;
	updateOthers();
}

void YargExerciseDlg::movePart(int from, int to)
{
	if (from>=0 && to>=0 && from<int(_recipe.parts.size()) && to<int(_recipe.parts.size()) && from!=to)
	{
		const YargExercise::Part part = _recipe.parts[size_t(from)];
		_recipe.parts.erase(_recipe.parts.begin()+from);
		_recipe.parts.insert(_recipe.parts.begin()+to, part);
		updateParts();
	}
}

/**
 * The user has moved a row with the mouse: the rows tell the new order.
 */
void YargExerciseDlg::readOrder()
{
	std::vector<int> order;
	for (int i=0; i<_pListParts->count(); ++i)
	{
		order.push_back(_pListParts->item(i)->data(Qt::UserRole).toInt());
	}
	std::vector<int> sorted = order;
	std::sort(sorted.begin(), sorted.end());
	bool bRight = order.size()==_recipe.parts.size();
	for (size_t i=0; bRight && i<sorted.size(); ++i)
	{
		bRight = sorted[i]==int(i);
	}
	if (bRight)
	{
		std::vector<YargExercise::Part> parts;
		for (int index : order)
		{
			parts.push_back(_recipe.parts[size_t(index)]);
		}
		_recipe.parts = parts;
	}
	updateParts();
}

void YargExerciseDlg::updateParts()
{
	_bUpdating = true;
	_pListParts->clear();
	for (size_t i=0; i<_recipe.parts.size(); ++i)
	{
		const YargExercise::Part& part = _recipe.parts[i];
		QListWidgetItem* pItem = new QListWidgetItem(_pListParts);
		pItem->setData(Qt::UserRole, int(i));
		pItem->setSizeHint(QSize(0, ROW_HEIGHT));
		QWidget* pRow = new QWidget(_pListParts);
		QHBoxLayout* pLayout = createPartLayout(part, pRow);
		pLayout->setContentsMargins(6, 2, 6, 2);
		pRow->setLayout(pLayout);
		QSpinBox* pSpin = new QSpinBox(pRow);
		pSpin->setObjectName("spinYargPartRepeat");
		pSpin->setRange(1, YargExercise::MAX_REPEATS);
		pSpin->setValue(part.repeatCount);
		pSpin->setPrefix(QString("%1 ").arg(QChar(0xD7)));
		pSpin->setToolTip(tr("How many times this part is played before the next one"));
		pSpin->setFocusPolicy(Qt::StrongFocus);
		pLayout->addWidget(pSpin);
		QLabel* pLabelBars = createHint(getBarText(part), pRow);
		pLabelBars->setWordWrap(false);
		pLabelBars->setMinimumWidth(fontMetrics().horizontalAdvance(tr("%1 bars").arg(88)));
		pLayout->addWidget(pLabelBars);
		QToolButton* pButton = new QToolButton(pRow);
		pButton->setObjectName("buttonYargRemovePart");
		pButton->setIcon(Icons::get(Icons::REMOVE));
		pButton->setAutoRaise(true);
		pButton->setToolTip(tr("Remove this part from the exercise"));
		pLayout->addWidget(pButton);
		_pListParts->setItemWidget(pItem, pRow);
		connect(pSpin, &QSpinBox::valueChanged, this, [this, i](int value)
		{
			if (i<_recipe.parts.size())
			{
				_recipe.parts[i].repeatCount = value;
				updateSummary();
			}
		});
		connect(pButton, &QToolButton::clicked, this, [this, i]() {QTimer::singleShot(0, this, [this, i]() {removePart(i);});});
	}
	_pListParts->setFixedHeight(int(_recipe.parts.size())*ROW_HEIGHT+2*_pListParts->frameWidth());
	_pListParts->setVisible(!_recipe.parts.empty());
	_pLabelNoPart->setVisible(_recipe.parts.empty() && _pendingCount==0);
	_bUpdating = false;
	updateSummary();
}

void YargExerciseDlg::updateOthers()
{
	while (QLayoutItem* pItem = _pLayoutOthers->takeAt(0))
	{
		delete pItem->widget();
		delete pItem;
	}
	for (size_t i=0; i<_others.size(); ++i)
	{
		QWidget* pRow = new QWidget(_pOthers);
		QHBoxLayout* pLayout = createPartLayout(_others[i], pRow);
		pLayout->setContentsMargins(6, 0, 6, 0);
		pRow->setLayout(pLayout);
		QPushButton* pButton = new QPushButton(Icons::get(Icons::ADD), tr("Add"), pRow);
		pButton->setObjectName("buttonYargAdd");
		pLayout->addWidget(pButton);
		_pLayoutOthers->addWidget(pRow);
		connect(pButton, &QPushButton::clicked, this, [this, i]() {QTimer::singleShot(0, this, [this, i]() {addOther(i);});});
	}
	_pOthers->setVisible(!_others.empty());
}

YargExercise::Recipe YargExerciseDlg::getRecipe() const
{
	YargExercise::Recipe recipe = _recipe;
	recipe.title = _pEditTitle->text().trimmed();
	recipe.tempo = _pSpinTempo->value();
	recipe.link = _pComboLink->currentIndex();
	recipe.linkBars = LINK_BARS[std::max(0, std::min(2, _pComboLinkBars->currentIndex()))];
	recipe.repeatCount = _pSpinRepeat->value();
	recipe.randomCount = _pCheckRandom->isChecked() ? _pSpinRandom->value() : 0;
	recipe.bSolos = _pCheckSolos->isChecked();
	recipe.tempoStep = _pCheckFaster->isChecked() ? _pSpinFaster->value() : 0;
	recipe.bListen = _pCheckListen->isChecked();
	return recipe;
}

void YargExerciseDlg::updateSummary()
{
	if (_bUpdating)
	{
		return;
	}
	const YargExercise::Recipe& recipe = getRecipe();
	const YargExercise::Layout& layout = YargExercise::createLayout(recipe);
	const bool bSeparate = !_pRadioSeparate->isHidden() && _pRadioSeparate->isChecked();
	QString text;
	if (bSeparate && !recipe.parts.empty())
	{
		double length = 0;
		for (const YargExercise::Part& part : recipe.parts)
		{
			YargExercise::Recipe one = recipe;
			one.parts = {part};
			one.tempo = part.tempo>0 ? std::max(int(YargExercise::MIN_TEMPO), std::min(int(YargExercise::MAX_TEMPO), qRound(part.tempo))) : recipe.tempo;
			length += YargExercise::createLayout(one).length;
		}
		text = tr("%1 exercises for YARG, each one with its name and its tempo: about %2 in all.").arg(recipe.parts.size()).arg(YargExercise::getLengthText(length));
	}
	else
	{
		text = YargExercise::getSummary(recipe, layout);
	}
	text = "<b>"+text.toHtmlEscaped()+"</b>";
	if (!bSeparate && layout.length>YargExercise::MAX_MINUTES*60)
	{
		text += " "+QString("<span style=\"color:%1\">%2</span>").arg(PatternView::COLOR_MISSED.name(), tr("It is too long: %1 minutes at most.").arg(int(YargExercise::MAX_MINUTES)).toHtmlEscaped());
	}

	// What the four lanes of YARG can't show as on a score
	YargExercise::Changes changes;
	for (const YargExercise::Part& part : recipe.parts)
	{
		YargExercise::Changes partChanges;
		YargExercise::toLanes(part, &partChanges);
		changes.add(partChanges);
	}
	const QStringList& changeTexts = changes.getTexts();
	if (!changeTexts.isEmpty())
	{
		text += "<br>"+tr("On the four lanes of YARG: %1 The Elite Drums have them as they are written.").arg(changeTexts.join(' ')).toHtmlEscaped();
	}
	_pLabelSummary->setText(text);
	_pTimeline->setExercise(recipe, layout);
	_pTimeline->setVisible(!recipe.parts.empty() && !bSeparate);
	QStringList legend;
	for (int role : _pTimeline->getRoles())
	{
		legend << QString("<span style=\"color:%1\">&#9632;</span> %2").arg(YargTimelineView::getColor(role).name(), YargTimelineView::getRoleText(role).toHtmlEscaped());
	}
	_pLabelLegend->setText(legend.join("&nbsp;&nbsp;&nbsp;"));
	_pLabelLegend->setVisible(!_pTimeline->isHidden() && !legend.isEmpty());

	const int link = recipe.link;
	_pComboLinkBars->setEnabled(link!=YargExercise::LINK_NOTHING);
	_pLabelLink->setText(link==YargExercise::LINK_NOTHING ? tr("The parts follow each other: only one empty bar at the beginning.")
		: link==YargExercise::LINK_GROOVE ? tr("Also before the first part, as a count.") : tr("Also before the first part."));
	_pSpinRandom->setEnabled(_pCheckRandom->isChecked());
	_pSpinFaster->setEnabled(_pCheckFaster->isChecked());
	const int step = _pSpinFaster->value();
	_pLabelFaster->setText(tr("At each repetition of a part: %1, %2 then %3 bpm.").arg(recipe.tempo).arg(std::min(int(YargExercise::MAX_TEMPO), recipe.tempo+step)).arg(std::min(int(YargExercise::MAX_TEMPO), recipe.tempo+2*step)));
	updateWidgets();
}

void YargExerciseDlg::updateWidgets()
{
	if (_bUpdating)
	{
		return;
	}
	const size_t listed = std::count_if(_recipe.parts.begin(), _recipe.parts.end(), [](const YargExercise::Part& part) {return part.kind==YargExercise::Part::EXERCISE;});
	const bool bChoice = _bFromList && _recipe.parts.size()>1 && listed==_recipe.parts.size() && _replaced.isEmpty();
	_pRadioOne->setVisible(bChoice);
	_pRadioSeparate->setVisible(bChoice);
	_pRadioOne->setText(tr("One exercise for YARG, with these %1 parts").arg(_recipe.parts.size()));
	_pRadioSeparate->setText(tr("%1 exercises for YARG, one for each").arg(_recipe.parts.size()));
	const bool bSeparate = bChoice && _pRadioSeparate->isChecked();
	_pEditTitle->setEnabled(!bSeparate);
	_pSpinTempo->setEnabled(!bSeparate);
	_pLabelTempo->setText(bSeparate ? tr("each exercise has its name and its tempo") : !_tempoHint.isEmpty() ? _tempoHint
		: _minTempo>0 && _minTempo!=_maxTempo ? tr("your songs: %1 to %2 bpm where you miss these patterns").arg(_minTempo).arg(_maxTempo)
		: _minTempo>0 ? tr("your songs: %1 bpm where you miss these patterns").arg(_minTempo) : tr("YARG can also change the speed of the exercise"));

	// Sounds
	const QString check = QString("<span style=\"color:%1\">&#10003;</span> ").arg(COLOR_GOOD.name());
	const bool bMissing = _bSoundsLoaded && !_sounds.bFound;
	const QString sounds = _pSongs->getExerciseSounds();
	_pComboSounds->setCurrentIndex(sounds.isEmpty() ? SOUNDS_YARG : sounds==Songs::SIMPLE_SOUNDS ? SOUNDS_SIMPLE : sounds==Songs::PLUGIN_SOUNDS ? SOUNDS_PLUGIN : SOUNDS_USER);
	if (!_bSoundsLoaded)
	{
		_pLabelSounds->setText((sounds==Songs::PLUGIN_SOUNDS ? tr("The plugin plays each pad once: some seconds the first time...") : tr("The sounds are being read...")).toHtmlEscaped());
	}
	else if (bMissing)
	{
		_pLabelSounds->clear();
		_pLabelWarning->setText(_sounds.source==Songs::ExerciseSounds::YARG
			? tr("The sounds of YARG are not found on this computer. Nothing is written before you choose: show where YARG is installed, use your own sounds, or keep the simple sounds of eProDrums.")
			: tr("%1 Nothing is written before you choose other sounds.").arg(_sounds.error));
	}
	else
	{
		QString text = _sounds.getText().toHtmlEscaped();
		if (_sounds.source!=Songs::ExerciseSounds::SIMPLE)
		{
			text = (_sounds.missing.isEmpty() ? check : QString())+text+(_sounds.directory.isEmpty() ? QString() : "<br>"+QDir::toNativeSeparators(_sounds.directory).toHtmlEscaped());
			if (!_sounds.missing.isEmpty())
			{
				text += "<br>"+(_pSongs->isFilledWithYarg() && _sounds.canBeFilled() ? tr("The sounds of YARG are not found for them: they have the simple sounds.") : tr("They have the simple sounds.")).toHtmlEscaped();
			}
		}
		_pLabelSounds->setText(text);
	}
	_pLabelSounds->setVisible(!bMissing);
	_pFrameSounds->setVisible(bMissing);
	_pButtonShowYarg->setVisible(_sounds.source==Songs::ExerciseSounds::YARG);
	_pButtonFill->setVisible(_bSoundsLoaded && !bMissing && _sounds.canBeFilled() && !_sounds.missing.isEmpty() && !_pSongs->isFilledWithYarg());
	_pButtonListen->setEnabled(_bSoundsLoaded && !bMissing);
	_pButtonListen->setText(_pPlayer->isPlaying() ? tr("Stop") : tr("Listen"));
	_pButtonListen->setIcon(Icons::get(_pPlayer->isPlaying() ? Icons::STOP : Icons::PLAY));

	const QString directory = QDir::fromNativeSeparators(_pEditDirectory->text().trimmed());
	_pLabelDirectory->setText(_pSongs->isKnownByYarg(directory) ? check+tr("YARG reads this folder").toHtmlEscaped()
		: tr("YARG does not read this folder yet. Only once: add it in the settings of YARG, then scan the songs.").toHtmlEscaped());

	const YargExercise::Layout& layout = YargExercise::createLayout(getRecipe());
	const bool bReady = !_recipe.parts.empty() && !_bWriting && _pendingCount==0;
	_pButtonWrite->setEnabled(bReady && _bSoundsLoaded && !bMissing && (bSeparate || layout.length<=YargExercise::MAX_MINUTES*60));
	_pButtonWrite->setText(bSeparate ? tr("Write These %1 Exercises for YARG").arg(_recipe.parts.size()) : _replaced.isEmpty() ? tr("Write This Exercise for YARG") : tr("Write This Exercise Again"));
	_pButtonScore->setEnabled(bReady && !_bDrawing);
	_pButtonFit->setEnabled(bReady && !bSeparate);
	_pSpinFit->setEnabled(bReady && !bSeparate);
	_pLabelNoPart->setVisible(_recipe.parts.empty() && _pendingCount==0);
	if (!_bWriting && !_bDrawing)
	{
		if (_pendingCount>0)
		{
			_pLabelState->setText(tr("Your songs and your exercises are being read..."));
		}
		else if (_pLabelState->text()==tr("Your songs and your exercises are being read..."))
		{
			_pLabelState->setText(_problems.join(' '));
		}
	}
}

void YargExerciseDlg::setSounds(const QString& sounds)
{
	_pSongs->setExerciseSounds(sounds);
	_pSongs->setFilledWithYarg(false);
	loadSounds();
}

void YargExerciseDlg::chooseSounds(bool bFolder)
{
	const QString sounds = _pSongs->getExerciseSounds();
	const QString previous = sounds==Songs::SIMPLE_SOUNDS || sounds==Songs::PLUGIN_SOUNDS ? QString() : sounds;
	const QString path = bFolder ? QFileDialog::getExistingDirectory(this, tr("Drum sounds"), previous)
		: QFileDialog::getOpenFileName(this, tr("Drum sounds"), previous, tr("Sounds (*.wav *.flac *.mp3 *.opus)"));
	if (!path.isEmpty())
	{
		setSounds(path);
	}
}

void YargExerciseDlg::loadSounds()
{
	_pPlayer->stop();
	_bSoundsLoaded = false;
	const int run = ++_soundsRun;
	updateWidgets();
	_pSongs->loadSounds(this, [this, run](const Songs::ExerciseSounds& sounds)
	{
		if (run==_soundsRun)
		{
			_sounds = sounds;
			_bSoundsLoaded = true;
			updateWidgets();
		}
	});
}

void YargExerciseDlg::listen()
{
	if (_pPlayer->isPlaying())
	{
		_pPlayer->stop();
	}
	else if (_bSoundsLoaded && _sounds.pSamples)
	{
		_pPlayer->play(YargExercise::renderDemo(*_sounds.pSamples, _pSpinTempo->value()));
	}
	updateWidgets();
}

void YargExerciseDlg::fit()
{
	YargExercise::Recipe recipe = getRecipe();
	if (YargExercise::fit(recipe, _pSpinFit->value()*60))
	{
		_recipe.parts = recipe.parts;
		updateParts();
		_pLabelState->clear();
	}
	else
	{
		_pLabelState->setText(tr("The repetitions are already the nearest ones to this length."));
	}
}

void YargExerciseDlg::showScore(const YargExercise::Recipe& recipe)
{
	QString error;
	Score texts;
	texts.source = YargExercise::createScore(recipe, &error);
	if (texts.source.isEmpty())
	{
		_pLabelState->setText(error);
		return;
	}
	texts.title = recipe.title.isEmpty() ? tr("Drum Exercise") : recipe.title;
	texts.instructions = tr("Exercise for YARG, at %1 bpm.").arg(recipe.tempo);
	_bDrawing = true;
	_pLabelState->setText(tr("LilyPond draws the score..."));
	updateWidgets();
	_pSongs->getExercises().requestScore(texts, this, [this](const Score& score, const QString& drawError)
	{
		_bDrawing = false;
		_pLabelState->setText(drawError);
		updateWidgets();
		if (!drawError.isEmpty())
		{
			return;
		}
		QDialog dialog(this);
		dialog.setObjectName("dialogYargScore");
		dialog.setWindowTitle(score.title);
		QVBoxLayout* pLayout = new QVBoxLayout(&dialog);
		QScrollArea* pArea = new QScrollArea(&dialog);
		pArea->setAlignment(Qt::AlignHCenter|Qt::AlignTop);
		ScorePage* pPage = new ScorePage(score.getSvg(), pArea);
		pArea->setWidget(pPage);
		pLayout->addWidget(pArea, 1);
		QDialogButtonBox* pButtons = new QDialogButtonBox(QDialogButtonBox::Close, &dialog);
		connect(pButtons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
		pLayout->addWidget(pButtons);
		dialog.resize(pPage->width()+pArea->verticalScrollBar()->sizeHint().width()+40, 760);
		dialog.exec();
	});
}

void YargExerciseDlg::write()
{
	if (_bWriting)
	{
		return;
	}
	const YargExercise::Recipe& recipe = getRecipe();
	_queue.clear();
	_written.clear();
	if (!_pRadioSeparate->isHidden() && _pRadioSeparate->isChecked())
	{
		// The last one first in the queue: it is read from its end
		for (auto it=recipe.parts.rbegin(); it!=recipe.parts.rend(); ++it)
		{
			YargExercise::Recipe one = recipe;
			one.parts = {*it};
			one.title = it->name;
			one.tempo = it->tempo>0 ? std::max(int(YargExercise::MIN_TEMPO), std::min(int(YargExercise::MAX_TEMPO), qRound(it->tempo))) : recipe.tempo;
			_queue.push_back(one);
		}
	}
	else
	{
		_queue.push_back(recipe);
	}
	_pPlayer->stop();
	_bWriting = true;
	_pButtonOpen->hide();
	writeNext();
}

void YargExerciseDlg::writeNext()
{
	const bool bSeparate = _queue.size()+size_t(_written.size())>1;
	if (_queue.empty())
	{
		_bWriting = false;
		updateWidgets();
		return;
	}
	const YargExercise::Recipe recipe = _queue.back();
	_queue.pop_back();
	const QString key = recipe.parts.empty() ? QString() : recipe.parts[0].key;
	QString replaced = bSeparate ? _directories[key] : _replaced;
	if (!replaced.isEmpty() && !QFileInfo(replaced).isDir())
	{
		replaced.clear(); // Removed since then, in the list of the exercises for example
	}
	_pLabelState->setText(bSeparate ? tr("The exercise \"%1\" is being written...").arg(recipe.title) : tr("The exercise is being written..."));
	updateWidgets();
	_pSongs->writeExercise(recipe, replaced, this, [this, bSeparate, key](const QString& error, const QString& text, const YargExercise::Result& result)
	{
		if (!error.isEmpty())
		{
			_queue.clear();
			_bWriting = false;
			_pLabelState->setText(error);
			updateWidgets();
			return;
		}
		_directory = result.directory;
		_written << result.title;
		_pButtonOpen->show();
		if (bSeparate)
		{
			_directories[key] = result.directory;
			const QString directory = QDir::fromNativeSeparators(_pEditDirectory->text().trimmed());
			_pLabelState->setText(tr("%1 exercises are written: %2.").arg(_written.size()).arg(_written.join(", "))+" "
				+(_pSongs->isKnownByYarg(directory) ? tr("Scan the songs in YARG to see them.") : tr("Only once: add the folder %1 in the settings of YARG, then scan the songs.").arg(QDir::toNativeSeparators(directory))));
		}
		else
		{
			// The window goes on with this exercise: it is written again if the user changes it
			_replaced = result.directory;
			_pEditTitle->setText(result.title);
			_pLabelState->setText(text);
		}
		writeNext();
	});
}
