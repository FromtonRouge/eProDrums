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

#include <QtCore/QDir>
#include <QtCore/QEvent>
#include <QtCore/QFileInfo>
#include <QtCore/QSignalBlocker>
#include <QtCore/QTimer>
#include <QtGui/QAbstractTextDocumentLayout>
#include <QtGui/QAction>
#include <QtGui/QClipboard>
#include <QtGui/QGuiApplication>
#include <QtWidgets/QCheckBox>
#include <QtWidgets/QGridLayout>
#include <QtWidgets/QGroupBox>
#include <QtWidgets/QHBoxLayout>
#include <QtWidgets/QHeaderView>
#include <QtWidgets/QLabel>
#include <QtWidgets/QMenu>
#include <QtWidgets/QPlainTextEdit>
#include <QtWidgets/QProgressBar>
#include <QtWidgets/QPushButton>
#include <QtWidgets/QSpinBox>
#include <QtWidgets/QTableWidget>
#include <QtWidgets/QVBoxLayout>

#include <algorithm>
#include <initializer_list>

namespace
{
	const int DEFAULT_TEMPO(90);
	const int MAX_REPEATS(99);
	const int MAX_DESCRIPTION_LINES(5);
	const int WAIT_PROPOSAL(600);	///< In ms
	const int RESULT_DELAY(5000);	///< In ms
	enum Column {COLUMN_PAD, COLUMN_RIGHT, COLUMN_AVERAGE, COLUMN_DEVIATION, COLUMN_COUNT};
}

ExercisesWidget::ExercisesWidget(ExercisePlayer* pPlayer, QWidget* pParent): QWidget(pParent),
	_pPlayer(pPlayer),
	_current(ExerciseList::ROOT),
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
	pLayout->addWidget(_pDrawing);
	_timerDrawing.setSingleShot(true);
	_timerDrawing.setInterval(RESULT_DELAY);
	connect(&_timerDrawing, &QTimer::timeout, this, &ExercisesWidget::hideDrawing);

	_pLabelResult = new QLabel(this);
	_pLabelResult->setObjectName("labelResult");
	_pLabelResult->setWordWrap(true);
	pLayout->addWidget(_pLabelResult);
	createList();

	QHBoxLayout* pFiles = new QHBoxLayout;
	QPushButton* pButtonOpen = new QPushButton(Icons::get(Icons::OPEN), tr("Open..."), this);
	pButtonOpen->setObjectName("buttonOpenExercise");
	pButtonOpen->setToolTip(tr("Add drum scores of LilyPond (.ly) or saved results (.exercise) to the list, in the selected folder. They can also be dropped on the window"));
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
	_pCheckBoxCommands = new QCheckBox(tr("Commands from the drum kit"), this);
	_pCheckBoxCommands->setObjectName("checkBoxDrumCommands");
	_pCheckBoxCommands->setToolTip(tr("At the end of an exercise, hit a pad instead of a button: play again, next exercise...\n"
			"Wait two seconds after your last hit. The buttons show the pads as long as they can be used"));
	connect(_pCheckBoxCommands, &QCheckBox::toggled, this, &ExercisesWidget::signalDrumCommands);
	pLayout->addWidget(_pCheckBoxCommands);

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

/**
 * Name of the list and its menu, description and tree.
 */
void ExercisesWidget::createList()
{
	QVBoxLayout* pLayout = static_cast<QVBoxLayout*>(layout());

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

	QHBoxLayout* pTitle = new QHBoxLayout;
	_pLabelList = new QLabel(this);
	_pLabelList->setObjectName("labelList");
	_pLabelList->setTextFormat(Qt::PlainText);
	_pLabelList->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Preferred); // A long name must not make the dock wider
	QFont font = _pLabelList->font();
	font.setBold(true);
	_pLabelList->setFont(font);
	pTitle->addWidget(_pLabelList, 1);
	_pButtonFolder = new QPushButton(Icons::get(Icons::ADD), tr("New Folder"), this);
	_pButtonFolder->setObjectName("buttonNewFolder");
	_pButtonFolder->setToolTip(tr("Add a folder in the selected folder. Drag the exercises to move them"));
	connect(_pButtonFolder, &QPushButton::clicked, this, [this]() {emit signalAddFolder(getSelectedFolder());});
	pTitle->addWidget(_pButtonFolder);
	_pButtonList = new QPushButton(tr("List"), this);
	_pButtonList->setObjectName("buttonList");
	_pButtonList->setToolTip(tr("Open or save a list of exercises, with its folders and its scores"));
	QMenu* pMenu = new QMenu(_pButtonList);
	pMenu->setObjectName("menuList");
	const auto addAction = [this, pMenu](Icons::Type icon, const QString& text, const char* pName, void (ExercisesWidget::*pSignal)())
	{
		QAction* pAction = pMenu->addAction(Icons::get(icon), text, this, pSignal);
		pAction->setObjectName(pName);
		return pAction;
	};
	addAction(Icons::ADD, tr("New List"), "actionNewList", &ExercisesWidget::signalNewList);
	addAction(Icons::OPEN, tr("Open List..."), "actionOpenList", &ExercisesWidget::signalOpenList);
	_pMenuRecent = pMenu->addMenu(tr("Recent Lists"));
	_pMenuRecent->setObjectName("menuRecentLists");
	pMenu->addSeparator();
	addAction(Icons::SAVE, tr("Save List"), "actionSaveList", &ExercisesWidget::signalSaveList);
	addAction(Icons::SAVE_AS, tr("Save List As..."), "actionSaveListAs", &ExercisesWidget::signalSaveListAs);
	pMenu->addSeparator();
	QAction* pActionDraw = pMenu->addAction(Icons::get(Icons::SESSION_REPLAY), tr("Draw All the Scores"), this, [this]() {emit signalDrawFolder(ExerciseList::ROOT);});
	pActionDraw->setObjectName("actionDrawAll");
	pActionDraw->setToolTip(tr("LilyPond draws each score the first time that you open it. This draws them all now"));
	pMenu->setToolTipsVisible(true);
	pMenu->addSeparator();
	QMenu* pMenuProvided = pMenu->addMenu(Icons::get(Icons::DRUM), tr("eProDrums Lists"));
	pMenuProvided->setObjectName("menuProvidedLists");
	_pMenuAddProvided = pMenu->addMenu(tr("Add to This List"));
	_pMenuAddProvided->setObjectName("menuAddProvided");
	for (const QString& title : ExerciseList::getProvidedLists())
	{
		pMenuProvided->addAction(title, this, [this, title]() {emit signalOpenProvidedList(title);});
		_pMenuAddProvided->addAction(title, this, [this, title]() {emit signalAddProvided(title);});
	}
	_pButtonList->setMenu(pMenu);
	pTitle->addWidget(_pButtonList);
	pLayout->addLayout(pTitle);

	_pEditDescription = new QPlainTextEdit(this);
	_pEditDescription->setObjectName("editDescription");
	_pEditDescription->setPlaceholderText(tr("Description of the list: goal, instructions..."));
	_pEditDescription->setTabChangesFocus(true);
	_pEditDescription->setVerticalScrollBarPolicy(Qt::ScrollBarAsNeeded);
	connect(_pEditDescription, &QPlainTextEdit::textChanged, this, [this]() {emit signalDescriptionChanged(_pEditDescription->toPlainText());});
	connect(_pEditDescription->document()->documentLayout(), &QAbstractTextDocumentLayout::documentSizeChanged, this, &ExercisesWidget::updateDescriptionHeight);
	pLayout->addWidget(_pEditDescription);
	updateDescriptionHeight();

	_pTree = new ExerciseTree(this);
	_pTree->setObjectName("treeExercises");
	_pTree->setMinimumHeight(8*fontMetrics().lineSpacing());
	_pTree->setContextMenuPolicy(Qt::CustomContextMenu);
	pLayout->addWidget(_pTree, 2);
	connect(_pTree, &QTreeWidget::currentItemChanged, this, [this](QTreeWidgetItem* pItem)
	{
		if (pItem && !ExerciseTree::isFolder(pItem))
		{
			emit signalExerciseChosen(ExerciseTree::getId(pItem));
		}
	});
	connect(_pTree, &QTreeWidget::itemChanged, this, [this](QTreeWidgetItem* pItem, int column) // Queued: the editor is still open
	{
		if (column!=0)
		{
			return;
		}
		const int id = ExerciseTree::getId(pItem);
		const QString name = pItem->text(0);
		QTimer::singleShot(0, this, [this, id, name]() {emit signalRenamed(id, name);});
	});
	connect(_pTree, &QTreeWidget::itemExpanded, this, [this](QTreeWidgetItem* pItem) {emit signalExpanded(ExerciseTree::getId(pItem), true);});
	connect(_pTree, &QTreeWidget::itemCollapsed, this, [this](QTreeWidgetItem* pItem) {emit signalExpanded(ExerciseTree::getId(pItem), false);});
	connect(_pTree, &ExerciseTree::signalMoved, this, &ExercisesWidget::signalMoved);
	connect(_pTree, &ExerciseTree::signalFilesDropped, this, &ExercisesWidget::signalFilesDropped);
	connect(_pTree, &QWidget::customContextMenuRequested, this, &ExercisesWidget::showListMenu);

	_pActionRename = new QAction(tr("Rename"), this);
	_pActionRename->setObjectName("actionRenameExercise");
	_pActionRename->setShortcut(QKeySequence(Qt::Key_F2));
	connect(_pActionRename, &QAction::triggered, this, [this]() {editName(ExerciseTree::getId(_pTree->currentItem()));});
	_pActionRemove = new QAction(Icons::get(Icons::TRASH), tr("Remove from the List"), this);
	_pActionRemove->setObjectName("actionRemoveExercise");
	_pActionRemove->setShortcut(QKeySequence(Qt::Key_Delete));
	connect(_pActionRemove, &QAction::triggered, this, [this]()
	{
		const std::vector<int> ids = _pTree->getSelectedIds();
		if (!ids.empty())
		{
			emit signalRemove(ids);
		}
	});
	for (QAction* pAction : {_pActionRename, _pActionRemove})
	{
		pAction->setShortcutContext(Qt::WidgetShortcut);
		_pTree->addAction(pAction);
	}
}

void ExercisesWidget::showListMenu(const QPoint& position)
{
	const QTreeWidgetItem* pItem = _pTree->itemAt(position);
	const int folder = ExerciseTree::getId(pItem && !ExerciseTree::isFolder(pItem) ? pItem->parent() : pItem);
	QMenu menu(this);
	menu.addAction(Icons::get(Icons::OPEN), tr("Add Scores Here..."), this, [this, folder]() {emit signalAddFiles(folder);});
	menu.addAction(Icons::get(Icons::ADD), tr("New Folder"), this, [this, folder]() {emit signalAddFolder(folder);});
	menu.addAction(Icons::get(Icons::SESSION_REPLAY), folder==ExerciseList::ROOT ? tr("Draw All the Scores") : tr("Draw the Scores of This Folder"), this, [this, folder]() {emit signalDrawFolder(folder);})
			->setObjectName("actionDrawFolder");
	if (pItem)
	{
		menu.addSeparator();
		menu.addAction(_pActionRename);
		menu.addAction(_pActionRemove);
	}
	menu.exec(_pTree->viewport()->mapToGlobal(position));
}

/**
 * One line if it is empty, five lines at most.
 */
void ExercisesWidget::updateDescriptionHeight()
{
	const int lineCount = std::clamp(int(_pEditDescription->document()->size().height()), 1, MAX_DESCRIPTION_LINES); // In lines, for a plain text
	const int height = lineCount*_pEditDescription->fontMetrics().lineSpacing()+int(2*_pEditDescription->document()->documentMargin())+2*_pEditDescription->frameWidth()+2;
	_pEditDescription->setFixedHeight(height);
}

void ExercisesWidget::setList(const ExerciseList& list)
{
	_pTree->setList(list);
	for (QAction* pAction : _pMenuAddProvided->actions())
	{
		pAction->setEnabled(!list.hasAllProvided(pAction->text()));
	}
	setDescription(list.description);
}

void ExercisesWidget::setDescription(const QString& text)
{
	if (_pEditDescription->toPlainText()!=text) // The cursor of the user does not move
	{
		const QSignalBlocker blocker(_pEditDescription);
		_pEditDescription->setPlainText(text);
	}
}

void ExercisesWidget::setResults(const std::map<int, ExerciseTree::Result>& results)
{
	_pTree->setResults(results);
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
	_current = id;
	_pTree->setCurrentExercise(id);
}

void ExercisesWidget::editName(int id)
{
	if (QTreeWidgetItem* pItem = _pTree->findItem(id))
	{
		_pTree->scrollToItem(pItem);
		_pTree->editItem(pItem);
	}
}

void ExercisesWidget::setListFile(const QString& path, const QString& title, bool bModified)
{
	const QString name = path.isEmpty() ? (title.isEmpty() ? tr("New list") : title) : QFileInfo(path).completeBaseName();
	_pLabelList->setText(bModified ? name+" *" : name);
	_pLabelList->setToolTip(QString("<p>%1%2</p>").arg(path.isEmpty() ? tr("This list has no file yet") : QDir::toNativeSeparators(path).toHtmlEscaped(),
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
	const QTreeWidgetItem* pItem = _pTree->currentItem();
	return pItem && pItem->isSelected() && ExerciseTree::isFolder(pItem) ? ExerciseTree::getId(pItem) : ExerciseList::ROOT;
}

void ExercisesWidget::showSourceChanged(const QString& fileName)
{
	_pLabelSourceChanged->setText(tr("The file %1 has changed since this score was drawn.").arg(fileName));
	_pSourceChanged->setVisible(!fileName.isEmpty());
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
	for (QWidget* pWidget : std::initializer_list<QWidget*>{_pTree, _pButtonFolder, _pButtonList, _pSourceChanged})
	{
		pWidget->setEnabled(!bPlaying && !_bBusy);
	}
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
