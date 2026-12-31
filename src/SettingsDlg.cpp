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

#include "SettingsDlg.h"
#include "DrumKitItemModel.h"
#include "DrumKitItemDelegate.h"
#include "AddMidiNote.h"
#include "DoubleHitLearnDlg.h"
#include "MinimumVelocityLearnDlg.h"
#include "HitHistoryItemModel.h"
#include "TriggerItemDelegate.h"
#include "TriggerItemModel.h"
#include "Settings.h"
#include "Icons.h"
#include "MidiMessage.h"
#include "YargListener.h"

#include <QtConcurrent/QtConcurrentRun>
#include <QtCore/QDir>
#include <QtCore/QFile>
#include <QtWidgets/QFileDialog>
#include <QtWidgets/QMessageBox>
#include <QtWidgets/QScrollBar>
#include <QtCore/QTimer>
#include <QtGui/QClipboard>
#include <QtGui/QGuiApplication>
#include <QtGui/QScreen>
#include <QtWidgets/QCheckBox>
#include <QtWidgets/QHBoxLayout>
#include <QtWidgets/QLabel>
#include <QtWidgets/QPushButton>
#include <QtWidgets/QVBoxLayout>
#include <QtWidgets/QToolTip>

#include <boost/archive/xml_oarchive.hpp>
#include <boost/bind.hpp>

#include <sstream>

namespace fs = boost::filesystem;

SettingsDlg::SettingsDlg(Settings* pSettings, HitHistory* pHitHistory, QWidget* pParent):QDialog(pParent),
	_pSettings(pSettings),
	_pDrumKitItemModel(new DrumKitItemModel()),
	_pDrumKitItemDelegate(new DrumKitItemDelegate()),
	_pHitHistory(pHitHistory),
	_pMetronome(NULL),
	_bHitsReceived(true),
	_pTriggerItemModel(new TriggerItemModel()),
	_pTriggerItemDelegate(new TriggerItemDelegate()),
	_pHitHistoryItemModel(new HitHistoryItemModel()),
	_pTimerHits(new QTimer(this)),
	_pTimerYargDir(new QTimer(this)),
	_yargDirCheck(0),
	_bNewHits(true),
	_bListAtEnd(true),
	_bKitApplied(false)
{
	setupUi(this);
	new QTreeWidgetItem(treeWidget, QStringList(tr("Players")));
	stackedWidget->addWidget(new QWidget(this)); // See setPlayersPage()
	createAssistantPage();

	// Setting item index data, same order as SettingIndex
	const Icons::Type icons[] = {Icons::TRIGGER, Icons::DRUM, Icons::GRAPH, Icons::SLOTS, Icons::GAME, Icons::PLAYERS, Icons::ASSISTANT};
	treeWidget->setRootIsDecorated(false); // No child
	treeWidget->setIconSize(QSize(18, 18));
	for (int i=0;i<treeWidget->topLevelItemCount();++i)
	{
		QTreeWidgetItem* p =treeWidget->topLevelItem(i);
		p->setData(0, Qt::UserRole, i);
		if (i<int(std::size(icons)))
		{
			p->setIcon(0, Icons::get(icons[i]));
		}
	}

	// boost connections
	_connectionToSettings = _pSettings->signalKitDefined.connect(boost::bind(&SettingsDlg::onKitDefined, this, _1, _2));

	// Qt connections
	connect(this, SIGNAL(onMidiIn(const MidiMessage&)), _pTriggerItemDelegate.get(), SIGNAL(onMidiIn(const MidiMessage&)));

	// Building drum kit view
	tableViewDrumKit->setModel(_pDrumKitItemModel.get());
	tableViewDrumKit->setItemDelegate(_pDrumKitItemDelegate.get());
	tableViewDrumKit->horizontalHeader()->setStretchLastSection(true);
	tableViewDrumKit->verticalHeader()->hide();
	tableViewDrumKit->verticalHeader()->setDefaultSectionSize(28);

	// Building the trigger view
	tableViewTriggers->setModel(_pTriggerItemModel.get());
	tableViewTriggers->setItemDelegate(_pTriggerItemDelegate.get());
	tableViewTriggers->setColumnWidth(TriggerItemModel::COLUMN_ELEMENT, 118);
	tableViewTriggers->setColumnWidth(TriggerItemModel::COLUMN_PAD, 144);
	for (int column : {TriggerItemModel::COLUMN_MINIMUM_VELOCITY, TriggerItemModel::COLUMN_MASK_TIME, TriggerItemModel::COLUMN_RETRIG_LEVEL})
	{
		tableViewTriggers->setColumnWidth(column, 82); // More space for the notes
	}
	tableViewTriggers->setColumnWidth(TriggerItemModel::COLUMN_RETRIG_WINDOW, 106);
	tableViewTriggers->setColumnWidth(TriggerItemModel::COLUMN_IGNORED, 70);
	tableViewTriggers->horizontalHeader()->setSectionResizeMode(TriggerItemModel::COLUMN_NOTES, QHeaderView::Fixed); // See TriggerTableView::updateNotesWidth()
	connect(_pTriggerItemModel.get(), SIGNAL(triggersChanged()), this, SLOT(onTriggersChanged()));
	connect(tableViewTriggers->selectionModel(), SIGNAL(currentRowChanged(const QModelIndex&, const QModelIndex&)), this, SLOT(updateHits()));
	connect(tableViewTriggers, &TriggerTableView::learnRequested, this, [this]() {on_pushButtonLearn_clicked();});
	connect(tableViewTriggers, &TriggerTableView::learnMinimumRequested, this, [this]() {on_pushButtonLearnMinimum_clicked();});
	pushButtonLearn->setIcon(Icons::get(Icons::TRIGGER));
	pushButtonLearnMinimum->setIcon(Icons::get(Icons::TRIGGER));
	connect(widgetGraph, SIGNAL(hitClicked(int)), this, SLOT(onHitClicked(int)));

	// Building the hit view, not updated for each hit
	tableViewHits->setModel(_pHitHistoryItemModel.get());
	tableViewHits->setSelectionBehavior(QAbstractItemView::SelectRows);
	tableViewHits->verticalHeader()->hide();
	tableViewHits->verticalHeader()->setDefaultSectionSize(tableViewHits->fontMetrics().height()+6);
	tableViewHits->horizontalHeader()->setStretchLastSection(true);
	tableViewHits->setColumnWidth(HitHistoryItemModel::COLUMN_TRIGGER, 180);
	_pTimerHits->setSingleShot(true);
	_pTimerHits->setInterval(50);
	connect(_pTimerHits, SIGNAL(timeout()), this, SLOT(updateHits()));
	connect(_pHitHistory, &HitHistory::changed, this, [this]()
	{
		_bNewHits = true;
		if (!_pTimerHits->isActive())
		{
			_pTimerHits->start();
		}
	});

	connect(tabWidgetHits, &QTabWidget::currentChanged, this, [this]()
	{
		if (_bListAtEnd)
		{
			tableViewHits->scrollToBottom();
		}
	});

	_pTimerYargDir->setSingleShot(true);
	_pTimerYargDir->setInterval(300);
	connect(_pTimerYargDir, SIGNAL(timeout()), this, SLOT(checkYargDir()));

	// The pads have the same color in both views
	connect(_pDrumKitItemModel.get(), &QAbstractItemModel::dataChanged, this, [this](const QModelIndex& topLeft)
	{
		if (topLeft.column()<=1)
		{
			_pTriggerItemModel->setPads(_pDrumKitItemModel->getDrumKit().getDescription().pads);
		}
	});

	splitterTriggers->setStretchFactor(0, 1);
	splitterTriggers->setStretchFactor(1, 1);
	splitterTriggers->setSizes(QList<int>() << 370 << 370);

	// Set the default stacked widget
	treeWidget->topLevelItem(0)->setSelected(true);
	on_stackedWidget_currentChanged(SETTING_TRIGGERS);

	// Load the drumkit
	_pSettings->loadDrumKitMidiMap(_pSettings->getDrumKitConfigPath());
	setTriggersFile(_pSettings->getTriggersConfigFile());
	resize(size().boundedTo(screen()->availableSize())); // Small screens, or a high scale of the display
	_savedTriggers = getTriggerConfig().toXml();
	connect(_pDrumKitItemModel.get(), &QAbstractItemModel::dataChanged, this, &SettingsDlg::updateSaveButtons);
	connect(spinBoxCC, SIGNAL(valueChanged(int)), this, SLOT(updateSaveButtons()));
	connect(checkBoxCC, &QCheckBox::toggled, this, [this](bool state)
	{
		spinBoxCC->setEnabled(state);
		updateSaveButtons();
	});
	updateSaveButtons();
}

SettingsDlg::~SettingsDlg()
{
	_connectionToSettings.disconnect();
}

void SettingsDlg::createAssistantPage()
{
	new QTreeWidgetItem(treeWidget, QStringList(tr("Assistant")));
	QWidget* pPage = new QWidget(this);
	pPage->setObjectName("pageAssistant");
	QVBoxLayout* pLayout = new QVBoxLayout(pPage);
	QLabel* pLabel = new QLabel(tr("An assistant on this computer (Claude, ChatGPT, Gemini...) can use eProDrums with the MCP protocol: exercises, sessions, metronome, settings... "
			"It can't change your settings or your files without your agreement."), this);
	pLabel->setWordWrap(true);
	pLayout->addWidget(pLabel);
	_pCheckBoxAssistant = new QCheckBox(tr("Connect an assistant"), this);
	_pCheckBoxAssistant->setObjectName("checkBoxAssistant");
	pLayout->addWidget(_pCheckBoxAssistant);

	_pAddress = new QWidget(this);
	QHBoxLayout* pAddress = new QHBoxLayout(_pAddress);
	pAddress->addWidget(new QLabel(tr("Address:"), this));
	_pLabelAddress = new QLabel(this);
	_pLabelAddress->setObjectName("labelAddress");
	_pLabelAddress->setTextInteractionFlags(Qt::TextSelectableByMouse);
	pAddress->addWidget(_pLabelAddress);
	QPushButton* pButtonCopy = new QPushButton(Icons::get(Icons::COPY), tr("Copy Address"), this);
	pButtonCopy->setObjectName("buttonCopyAddress");
	pButtonCopy->setAutoDefault(false);
	connect(pButtonCopy, &QPushButton::clicked, this, [this]() {QGuiApplication::clipboard()->setText(_pLabelAddress->text());});
	pAddress->addWidget(pButtonCopy);
	pAddress->addStretch(1);
	pLayout->addWidget(_pAddress);

	_pCheckBoxDirect = new QCheckBox(tr("It can change the settings without asking"), this);
	_pCheckBoxDirect->setObjectName("checkBoxAssistantDirect");
	_pCheckBoxDirect->setToolTip(tr("Unchecked: you accept or reject each change, at the top of the main window.\n"
			"Checked: the settings are changed at once. eProDrums still asks before it replaces a file or the drum kit"));
	pLayout->addWidget(_pCheckBoxDirect);
	_pLabelAssistantError = new QLabel(this);
	_pLabelAssistantError->setObjectName("labelAssistantError");
	_pLabelAssistantError->setTextFormat(Qt::PlainText);
	_pLabelAssistantError->setWordWrap(true);
	pLayout->addWidget(_pLabelAssistantError);
	pLayout->addStretch(1);
	stackedWidget->addWidget(pPage);
	for (QCheckBox* pCheckBox : {_pCheckBoxAssistant, _pCheckBoxDirect})
	{
		connect(pCheckBox, &QCheckBox::clicked, this, [this]() {emit signalAssistant(_pCheckBoxAssistant->isChecked(), _pCheckBoxDirect->isChecked());});
	}
	setAssistant(QString(), false);
}

void SettingsDlg::setAssistant(const QString& address, bool bDirect, const QString& error)
{
	const bool bEnabled = !address.isEmpty();
	_pCheckBoxAssistant->setChecked(bEnabled);
	_pCheckBoxDirect->setChecked(bDirect);
	_pCheckBoxDirect->setEnabled(bEnabled);
	_pLabelAddress->setText(address);
	_pAddress->setVisible(bEnabled);
	_pLabelAssistantError->setText(error);
	_pLabelAssistantError->setVisible(!error.isEmpty());
}

void SettingsDlg::forwardMidiIn(const MidiMessage& msg)
{
	emit onMidiIn(msg);
}

void SettingsDlg::setPlayersPage(QWidget* pPage)
{
	QWidget* pPrevious = stackedWidget->widget(SETTING_PLAYERS);
	stackedWidget->insertWidget(SETTING_PLAYERS, pPage);
	stackedWidget->removeWidget(pPrevious);
	delete pPrevious;
}

void SettingsDlg::showPage(SettingIndex page)
{
	treeWidget->setCurrentItem(treeWidget->topLevelItem(page));
}

void SettingsDlg::on_treeWidget_itemSelectionChanged()
{
	// Select the correct stacked widget index
	const QList<QTreeWidgetItem*>& selected = treeWidget->selectedItems();
	if (!selected.empty())
	{
		QTreeWidgetItem* pItem = selected[0];
		const QVariant& variant = pItem->data(0, Qt::UserRole);
		stackedWidget->setCurrentIndex(variant.toInt());
	}
}

void SettingsDlg::on_stackedWidget_currentChanged(int index)
{
	switch (index)
	{
	case SETTING_TRIGGERS:
		{
			updateHits(); // The colors of the pads can be different
			break;
		}
	case SETTING_DRUM_KIT:
		{
			break;
		}
	case SETTING_CURVE:
		{
			spinBoxRefreshPeriod->setValue(_pSettings->getRedrawPeriod());
			spinBoxCurveWindowLength->setValue(_pSettings->getCurveWindowLength());
			comboBoxScrolling->setCurrentIndex(_pSettings->isContinuousScrolling() ? 1 : 0);
			break;
		}
	case SETTING_SLOTS:
		{
			keySequenceEditNextSlot->setKeySequence(_pSettings->getSlotShortcut(Settings::SHORTCUT_NEXT_SLOT));
			keySequenceEditPreviousSlot->setKeySequence(_pSettings->getSlotShortcut(Settings::SHORTCUT_PREVIOUS_SLOT));
			break;
		}
	case SETTING_YARG:
		{
			spinBoxBeatOffset->setValue(_pSettings->getBeatOffset());
			checkBoxSongRhythms->setChecked(_pSettings->isSongRhythms());
			checkBoxSongSections->setChecked(_pSettings->isSongSections());
			checkBoxSongTab->setChecked(_pSettings->isSongTabShown());
			lineEditYargDir->setText(QDir::toNativeSeparators(_pSettings->getYargDir()));
			checkYargDir();
			break;
		}
	default:
		{
			break;
		}
	}
}

void SettingsDlg::on_lineEditYargDir_textChanged(const QString& text)
{
	// "Copy as path" in the explorer adds quotes
	_pSettings->setYargDir(QDir::fromNativeSeparators(text.trimmed().remove('"')));
	++_yargDirCheck;
	labelYargDirResult->setText(QString());
	_pTimerYargDir->start();
}

void SettingsDlg::on_checkBoxSongRhythms_clicked(bool state)
{
	_pSettings->setSongRhythms(state);
}

void SettingsDlg::on_checkBoxSongSections_clicked(bool state)
{
	_pSettings->setSongSections(state);
}

void SettingsDlg::on_checkBoxSongTab_clicked(bool state)
{
	_pSettings->setSongTabShown(state);
}

void SettingsDlg::on_spinBoxBeatOffset_valueChanged(int value)
{
	_pSettings->setBeatOffset(value);
}

void SettingsDlg::on_pushButtonBeatOffset_clicked(bool)
{
	emit signalBeatOffsetRequested();
}

void SettingsDlg::setBeatOffset(int offset)
{
	const int previous = spinBoxBeatOffset->value();
	spinBoxBeatOffset->setValue(offset);
	showBeatOffsetMessage(spinBoxBeatOffset->value()==previous ? tr("Your average is already 0, the offset does not change") : tr("Beat offset: %1 ms instead of %2 ms").arg(spinBoxBeatOffset->value()).arg(previous));
}

void SettingsDlg::showBeatOffsetMessage(const QString& text)
{
	QToolTip::showText(pushButtonBeatOffset->mapToGlobal(QPoint(0, pushButtonBeatOffset->height())), text, pushButtonBeatOffset, QRect(), 5000);
}

void SettingsDlg::on_pushButtonBrowseYargDir_clicked(bool)
{
	const QString& current = _pSettings->getYargDir();
	const QString& dir = QFileDialog::getExistingDirectory(this, tr("Folder of YARG"), current.isEmpty() ? YargListener::defaultDirectory : current);
	if (!dir.isEmpty())
	{
		lineEditYargDir->setText(QDir::toNativeSeparators(dir));
	}
}

/**
 * In another thread: a shared folder can be slow, or its computer can be off.
 */
void SettingsDlg::checkYargDir()
{
	_pTimerYargDir->stop();
	const QString& dir = _pSettings->getYargDir();
	const QString usedDir = dir.isEmpty() ? YargListener::defaultDirectory : dir;
	const int check = ++_yargDirCheck;
	labelYargDirResult->setText(tr("Checking %1...").arg(QDir::toNativeSeparators(usedDir)));
	QtConcurrent::run(&YargListener::readSongFile, usedDir).then(this, [this, check, usedDir](const YargListener::SongFile& file)
	{
		if (check!=_yargDirCheck)
		{
			return;
		}

		QString result = tr("YARG found, no song is playing.");
		if (!file.bFound)
		{
			result = tr("No file currentSong.txt found. YARG creates it when it starts.");
		}
		else if (!file.name.isEmpty())
		{
			result = tr("YARG found, current song: %1").arg(file.name);
		}
		labelYargDirResult->setText(result+"\n"+QDir::toNativeSeparators(usedDir));
	});
}

void SettingsDlg::onTriggersChanged()
{
	_pDrumKitItemModel->setTriggers(_pTriggerItemModel->getTriggers());
	updateHits();
	updateSaveButtons();
}

void SettingsDlg::updateHits()
{
	_pTimerHits->stop();
	const int selectedTrigger = tableViewTriggers->getSelectedRow();

	// Stay on the last hit. An older one stays visible until the user plays again
	QScrollBar* pScrollBar = tableViewHits->verticalScrollBar();
	const int position = pScrollBar->value();
	const bool bNewHits = _bNewHits;
	if (tableViewHits->isVisible()) // Otherwise its size is not known
	{
		_bListAtEnd = position==pScrollBar->maximum();
	}
	_bListAtEnd = _bListAtEnd || bNewHits;
	_bNewHits = false;

	_pHitHistoryItemModel->update(_pHitHistory->getHits(), *_pTriggerItemModel, checkBoxSelectedTrigger->isChecked()?selectedTrigger:-1);
	widgetGraph->update(*_pHitHistoryItemModel, *_pTriggerItemModel, selectedTrigger, bNewHits);
	_pTriggerItemModel->setStatistics(_pHitHistoryItemModel->getStatistics());

	if (_bListAtEnd)
	{
		tableViewHits->scrollToBottom();
	}
	else
	{
		pScrollBar->setValue(position);
	}

	pushButtonLearn->setEnabled(selectedTrigger>=0 && _pTriggerItemModel->getTriggers()[selectedTrigger].inputNotes.size()>0);
	pushButtonLearnMinimum->setEnabled(pushButtonLearn->isEnabled());
	const bool bHits = !_pHitHistory->getHits().empty();
	pushButtonSaveHits->setEnabled(bHits);
	pushButtonClearHits->setEnabled(bHits);
}

/**
 * Select the trigger of a hit and show this hit in the list.
 */
void SettingsDlg::onHitClicked(int row)
{
	const int trigger = _pHitHistoryItemModel->getRows()[row].result.trigger;
	if (trigger>=0)
	{
		tableViewTriggers->selectRow(trigger); // The hits are updated
	}
	tableViewHits->selectRow(row);
}

void SettingsDlg::showHit(const HitHistory::Hit& hit)
{
	// Like the engine: the first trigger having this note
	const Trigger::List& triggers = _pTriggerItemModel->getTriggers();
	for (size_t i=0; i<triggers.size(); ++i)
	{
		if (triggers[i].inputNotes.findMidiNote(hit.note)!=triggers[i].inputNotes.endMidiNote())
		{
			tableViewTriggers->selectRow(static_cast<int>(i)); // The hits are updated
			break;
		}
	}

	// The hit can be too old to be still in the history
	const HitHistoryItemModel::Rows& rows = _pHitHistoryItemModel->getRows();
	for (int row=static_cast<int>(rows.size())-1; row>=0; --row)
	{
		const HitHistory::Hit& other = rows[row].hit;
		if (other.time==hit.time && other.channel==hit.channel && other.note==hit.note && other.velocity==hit.velocity)
		{
			_bListAtEnd = false;
			tableViewHits->selectRow(row);
			tableViewHits->scrollTo(_pHitHistoryItemModel->index(row, 0), QAbstractItemView::PositionAtCenter);
			widgetGraph->showHit(hit.time);
			break;
		}
	}
}

void SettingsDlg::on_pushButtonSetupNotes_clicked(bool)
{
	AddMidiNote dlg;
	dlg.showPrevNextButtons();
	connect(this, SIGNAL(onMidiIn(const MidiMessage&)), &dlg, SLOT(onMidiNoteOn(const MidiMessage&)));

	for (int row=0; row<_pTriggerItemModel->rowCount();)
	{
		const Trigger trigger = _pTriggerItemModel->getTriggers()[row];
		tableViewTriggers->selectRow(row);

		// Clear the dialog first and set trigger info
		Pad::MidiDescription padDescription(trigger.getZonePadType());
		padDescription.inputNotes = trigger.inputNotes;
		dlg.clear();
		dlg.setWindowTitle(trigger.name);
		dlg.setPadDescription(padDescription);

		if (!dlg.exec())
		{
			// Cancel
			break;
		}
		_pTriggerItemModel->setNotes(row, dlg.getNotes());

		// Go to the next or previous trigger
		if (dlg.getPrevNextState()>=0)
		{
			++row;
		}
		else if (row>0)
		{
			--row;
		}
	}
}

void SettingsDlg::on_pushButtonClearNotes_clicked(bool)
{
	if (QMessageBox::question(this, tr("Clear Notes"),
			tr("Clear the input notes of all the triggers?"),
			QMessageBox::Yes | QMessageBox::No, QMessageBox::No) == QMessageBox::Yes)
	{
		_pTriggerItemModel->clearAllNotes();
	}
}

void SettingsDlg::on_checkBoxSelectedTrigger_toggled(bool)
{
	updateHits();
}

/**
 * The user plays on the selected trigger: the correction of its double hits is computed.
 */
void SettingsDlg::on_pushButtonLearn_clicked(bool)
{
	const int row = tableViewTriggers->getSelectedRow();
	if (row<0 || _pTriggerItemModel->getTriggers()[row].inputNotes.size()==0)
	{
		return;
	}

	if (!_bHitsReceived)
	{
		QMessageBox::information(this, tr("Learn Double Hits"), tr("eProDrums does not receive your drum kit: close the settings and click on Start first."));
		return;
	}

	const Trigger::List& triggers = _pTriggerItemModel->getTriggers();
	DoubleHitLearnDlg dialog(triggers, row, _pTriggerItemModel->getPadColor(triggers[row].padType), _pMetronome, this);
	connect(this, &SettingsDlg::onMidiIn, &dialog, &DoubleHitLearnDlg::onMidiIn);
	connect(this, &SettingsDlg::onBeat, &dialog, &DoubleHitLearnDlg::onBeat);
	if (dialog.exec()==QDialog::Accepted && dialog.getResult().bFound)
	{
		const DoubleHitLearner::Result& result = dialog.getResult();
		_pTriggerItemModel->setCorrection(row, result.maskTime, result.retrigWindow, result.retrigLevel);
	}
}

void SettingsDlg::on_pushButtonLearnMinimum_clicked(bool)
{
	const int row = tableViewTriggers->getSelectedRow();
	const Trigger::List& triggers = _pTriggerItemModel->getTriggers();
	if (row<0 || triggers[row].inputNotes.size()==0)
	{
		return;
	}

	if (!_bHitsReceived)
	{
		QMessageBox::information(this, tr("Learn Min Velocity"), tr("eProDrums does not receive your drum kit: close the settings and click on Start first."));
		return;
	}

	MinimumVelocityLearnDlg dialog(triggers, row, _pTriggerItemModel->getPadColor(triggers[row].padType), _pMetronome, this);
	connect(this, &SettingsDlg::onMidiIn, &dialog, &MinimumVelocityLearnDlg::onMidiIn);
	connect(this, &SettingsDlg::onBeat, &dialog, &MinimumVelocityLearnDlg::onBeat);
	if (dialog.exec()==QDialog::Accepted && dialog.getResult().bFound)
	{
		_pTriggerItemModel->setMinimumVelocity(row, dialog.getResult().minimumVelocity);
	}
}

void SettingsDlg::on_pushButtonLoadHits_clicked(bool)
{
	if (_pHitHistory->isModified() && QMessageBox::question(this, tr("Load Hits"),
			tr("The last hits are not saved. Replace them?"),
			QMessageBox::Yes | QMessageBox::No, QMessageBox::No) != QMessageBox::Yes)
	{
		return;
	}

	const QString& filePath = QFileDialog::getOpenFileName(this, tr("Load hits"), QString(), tr("Hit recording (*.csv)"));
	if (!filePath.isEmpty())
	{
		const QString& error = _pHitHistory->load(filePath);
		if (!error.isEmpty())
		{
			QMessageBox::critical(this, tr("Load Hits"), error);
		}
	}
}

void SettingsDlg::on_pushButtonSaveHits_clicked(bool)
{
	const QString& filePath = QFileDialog::getSaveFileName(this, tr("Save hits"), "hits.csv", tr("Hit recording (*.csv)"));
	if (!filePath.isEmpty())
	{
		const QString& error = _pHitHistory->save(filePath);
		if (!error.isEmpty())
		{
			QMessageBox::critical(this, tr("Save Hits"), error);
		}
	}
}

void SettingsDlg::on_pushButtonClearHits_clicked(bool)
{
	_pHitHistory->clear();
}

void SettingsDlg::on_pushButtonOpen_clicked(bool)
{
	const QString& filePath = QFileDialog::getOpenFileName(this, "Open drum kit mapping", _pSettings->getDrumKitConfigPath().string().c_str(), "Drum Kit Mapping (*.kit)");
	if (filePath.isNull())
	{
		return;
	}

	openDrumKit(filePath);
}

/**
 * The triggers do not change, they depend on the physical drum kit. But a kit from an older version can be the only one
 * having the input notes.
 */
void SettingsDlg::openDrumKit(const QString& filePath)
{
	const TriggerConfig triggerConfig = getTriggerConfig();
	_pSettings->loadDrumKitMidiMap(fs::path(filePath.toStdString()));
	if (triggerConfig.hasInputNotes() || !getTriggerConfig().hasInputNotes())
	{
		setTriggerConfig(triggerConfig);
	}
}

TriggerConfig SettingsDlg::getTriggerConfig() const
{
	return TriggerConfig(getControlCC(), _pTriggerItemModel->getTriggers());
}

unsigned short SettingsDlg::getControlCC() const
{
	return checkBoxCC->isChecked() ? static_cast<unsigned short>(spinBoxCC->value()) : DrumKitMidiMap::NO_HIHAT_CONTROL;
}

void SettingsDlg::setTriggerConfig(const TriggerConfig& triggerConfig)
{
	DrumKitMidiMap drumKit(_pDrumKitItemModel->getDrumKit());
	triggerConfig.applyTo(drumKit);
	onDrumKitLoaded(&drumKit);
}

void SettingsDlg::setTriggersFile(const QString& filePath)
{
	_triggersFile = filePath;
	lineEditTriggersPath->setText(filePath);
	updateSaveButtons();
}

bool SettingsDlg::isTriggerConfigModified() const
{
	return getTriggerConfig().toXml()!=_savedTriggers;
}

/**
 * @return false if the user cancels
 */
bool SettingsDlg::confirmTriggersSaved()
{
	if (!isTriggerConfigModified())
	{
		return true;
	}

	const QMessageBox::StandardButton answer = QMessageBox::question(this, tr("Triggers"),
		tr("The current triggers are modified. Save them before opening other triggers?"),
		QMessageBox::Save | QMessageBox::Discard | QMessageBox::Cancel, QMessageBox::Save);
	if (answer==QMessageBox::Save)
	{
		on_pushButtonSaveTriggers_clicked();
		return !isTriggerConfigModified();
	}
	return answer==QMessageBox::Discard;
}

bool SettingsDlg::openTriggers(const QString& filePath)
{
	TriggerConfig triggerConfig;
	const QString& error = triggerConfig.load(filePath);
	if (!error.isEmpty())
	{
		QMessageBox::critical(this, tr("Open Triggers"), error);
		return false;
	}

	setTriggerConfig(triggerConfig);
	if (TriggerConfig::isDrumKitFile(filePath))
	{
		setTriggersFile(TriggerConfig::createFileName(filePath));
		_savedTriggers.clear(); // Not saved yet
	}
	else
	{
		setTriggersFile(filePath);
		_savedTriggers = getTriggerConfig().toXml();
	}
	updateSaveButtons();
	return true;
}

bool SettingsDlg::saveTriggers(const QString& filePath)
{
	const TriggerConfig triggerConfig = getTriggerConfig();
	const QString& error = triggerConfig.save(filePath);
	if (!error.isEmpty())
	{
		QMessageBox::critical(this, tr("Save Triggers"), QString("%1\n%2").arg(filePath, error));
		return false;
	}

	_savedTriggers = triggerConfig.toXml();
	setTriggersFile(filePath);
	if (filePath==_pSettings->getTriggersConfigFile())
	{
		_bKitApplied = true; // The engine must read this file again, even after Cancel
	}
	return true;
}

void SettingsDlg::on_pushButtonOpenTriggers_clicked(bool)
{
	if (!confirmTriggersSaved())
	{
		return;
	}

	const QString& directory = _triggersFile.isEmpty()?QString::fromStdString(_pSettings->getDrumKitConfigPath().string()):_triggersFile;
	const QString& filePath = QFileDialog::getOpenFileName(this, tr("Open triggers"), directory,
		tr("Triggers (*.triggers);;Input notes of a drum kit mapping (*.kit)"));
	if (!filePath.isEmpty())
	{
		openTriggers(filePath);
	}
}

void SettingsDlg::on_pushButtonSaveTriggers_clicked(bool)
{
	if (_triggersFile.isEmpty())
	{
		on_pushButtonSaveTriggersAs_clicked();
	}
	else
	{
		saveTriggers(_triggersFile);
	}
}

void SettingsDlg::on_pushButtonSaveTriggersAs_clicked(bool)
{
	const QString& directory = _triggersFile.isEmpty()?QString::fromStdString(_pSettings->getDrumKitConfigPath().parent_path().string()):_triggersFile;
	QFileDialog fileDlg(this, tr("Save triggers"), directory, tr("Triggers (*.triggers)"));
	fileDlg.setDefaultSuffix(TriggerConfig::FILE_SUFFIX);
	fileDlg.setAcceptMode(QFileDialog::AcceptSave);
	if (fileDlg.exec())
	{
		saveTriggers(fileDlg.selectedFiles().front());
	}
}

/**
 * The Save buttons are only enabled if there is something to save.
 */
void SettingsDlg::updateSaveButtons()
{
	pushButtonSaveTriggers->setEnabled(isTriggerConfigModified() || !QFile::exists(_triggersFile));
	pushButtonSave->setEnabled(getDrumKitXml()!=_savedDrumKit || !fs::is_regular_file(_pSettings->getDrumKitConfigPath()));
}

/**
 * Without the triggers: they are in their own file.
 */
QByteArray SettingsDlg::getDrumKitXml() const
{
	DrumKitMidiMap drumKit(_pDrumKitItemModel->getDrumKit());
	TriggerConfig().applyTo(drumKit);
	std::ostringstream oss;
	{
		boost::archive::xml_oarchive oa(oss);
		const DrumKitMidiMap& constDrumKit = drumKit;
		oa << boost::serialization::make_nvp("drumKit", constDrumKit);
	} // The end of the archive is written by the destructor
	return QByteArray::fromStdString(oss.str());
}

void SettingsDlg::saveDrumKit(const QString& filePath)
{
	DrumKitMidiMap drumKitMidiMap(_pDrumKitItemModel->getDrumKit());
	drumKitMidiMap.setHiHatControlCC(getControlCC());
	_pSettings->setDrumKitMidiMap(drumKitMidiMap);
	_pSettings->saveDrumKitMidiMap(fs::path(filePath.toStdString()));
	lineEditPath->setText(filePath);
	_bKitApplied = true;
}

void SettingsDlg::on_pushButtonSave_clicked(bool)
{
	const fs::path& path = _pSettings->getDrumKitConfigPath();
	if (fs::is_regular_file(path))
	{
		saveDrumKit(QString::fromStdString(path.generic_string()));
	}
	else
	{
		on_pushButtonSaveAs_clicked();
	}
}

void SettingsDlg::on_pushButtonSaveAs_clicked(bool)
{
	QFileDialog fileDlg(this, tr( "Save drum kit mapping"), _pSettings->getDrumKitConfigPath().string().c_str(),  "Drum Kit Mapping (*.kit)");
	fileDlg.setDefaultSuffix("kit");
	fileDlg.setAcceptMode(QFileDialog::AcceptSave);
	if (fileDlg.exec())
	{
		saveDrumKit(fileDlg.selectedFiles().front());
	}
}

void SettingsDlg::onKitDefined(DrumKitMidiMap* pDrumKit, const fs::path& pathConfig)
{
	if (!_pSettings->isHandChange())
	{
		onDrumKitLoaded(pDrumKit, pathConfig);
		return;
	}

	// Another player: what is changed in this window stays, it is only saved by the user
	const bool bSaved = getDrumKitXml()==_savedDrumKit;
	selectDescription(pDrumKit->getSelectedId());
	if (bSaved)
	{
		_savedDrumKit = getDrumKitXml();
		updateSaveButtons();
	}
}

void SettingsDlg::onDrumKitLoaded(DrumKitMidiMap* pDrumKit, const fs::path& pathConfig)
{
	checkBoxCC->setChecked(pDrumKit->hasHiHatControl());
	spinBoxCC->setValue(pDrumKit->hasHiHatControl() ? int(pDrumKit->getHiHatControlCC()) : int(DrumKitMidiMap::DEFAULT_HIHAT_CONTROL)); // The usual number, if the box is checked again
	spinBoxCC->setEnabled(pDrumKit->hasHiHatControl());
	_pDrumKitItemModel->setDrumKit(*pDrumKit);

	// Open persistent editors
	for (int i=0; i<_pDrumKitItemModel->rowCount(); ++i)
	{
		tableViewDrumKit->openPersistentEditor(_pDrumKitItemModel->index(i, 1));
		tableViewDrumKit->openPersistentEditor(_pDrumKitItemModel->index(i, 2));
	}

	_pTriggerItemModel->setPads(pDrumKit->getDescription().pads);
	_pTriggerItemModel->setTriggers(pDrumKit->getTriggers());
	tableViewTriggers->openEditors();
	tableViewTriggers->selectRow(0);
	tableViewTriggers->resizeColumnToContents(TriggerItemModel::COLUMN_NAME);
	updateHits();

	tableViewDrumKit->resizeColumnToContents(0);
	tableViewDrumKit->resizeColumnToContents(1);
	tableViewDrumKit->resizeColumnToContents(2);
	if (!pathConfig.empty())
	{
		lineEditPath->setText(pathConfig.generic_string().c_str());
		_savedDrumKit = getDrumKitXml();
	}

	switch (pDrumKit->getSelectedId())
	{
	case 0:
		{
			radioButtonRightHanded->setChecked(true);
			break;
		}
	case 1:
		{
			radioButtonLeftHanded->setChecked(true);
			break;
		}
	case 2:
		{
			radioButtonCustom->setChecked(true);
			break;
		}
	default:
		{
			break;
		}
	}
	updateSaveButtons();
}

void SettingsDlg::accept()
{
	// Accept settings
	DrumKitMidiMap drumKitMidiMap(_pDrumKitItemModel->getDrumKit());
	drumKitMidiMap.setHiHatControlCC(getControlCC());
	_pSettings->setDrumKitMidiMap(drumKitMidiMap);
	_bKitApplied = true;

	if (fs::exists(_pSettings->getDrumKitConfigPath()))
	{
		// Be sure to save the drum map before leaving
		_pSettings->saveDrumKitMidiMap(_pSettings->getDrumKitConfigPath());
	}
	else
	{
		// Ask the user to save the drum map
		on_pushButtonSaveAs_clicked();
	}

	// Drum map saved properly ?
	const fs::path& drumKitPath = _pSettings->getDrumKitConfigPath();
	if (!fs::exists(drumKitPath))
	{
		return;
	}

	// The triggers are saved next to the drum map if the user has not chosen a file
	const QString& triggersFile = _triggersFile.isEmpty()?TriggerConfig::createFileName(QString::fromStdString(drumKitPath.string())):_triggersFile;
	if ((isTriggerConfigModified() || !QFile::exists(triggersFile)) && !saveTriggers(triggersFile))
	{
		return;
	}
	_pSettings->setTriggersConfigFile(triggersFile);
	QDialog::accept();
}

void SettingsDlg::reject()
{
	if (_bKitApplied)
	{
		// The saved kit is kept, but not the triggers of this dialog
		_pSettings->reloadDrumKitMidiMap();
	}
	QDialog::reject();
}

void SettingsDlg::on_spinBoxRefreshPeriod_valueChanged(int value)
{
	_pSettings->setRedrawPeriod(value);
}

void SettingsDlg::on_keySequenceEditNextSlot_keySequenceChanged(const QKeySequence& shortcut)
{
	labelErrorNextSlot->setText(_pSettings->setSlotShortcut(Settings::SHORTCUT_NEXT_SLOT, shortcut));
}

void SettingsDlg::on_keySequenceEditPreviousSlot_keySequenceChanged(const QKeySequence& shortcut)
{
	labelErrorPreviousSlot->setText(_pSettings->setSlotShortcut(Settings::SHORTCUT_PREVIOUS_SLOT, shortcut));
}

void SettingsDlg::on_spinBoxCurveWindowLength_valueChanged(int value)
{
	_pSettings->setCurveWindowLength(value);
}

/// Same order as in the .ui file: page by page, continuous
void SettingsDlg::on_comboBoxScrolling_activated(int index)
{
	_pSettings->setContinuousScrolling(index==1);
}

/**
 * Show another description of the kit. The current changes are kept, they are applied by accept().
 */
void SettingsDlg::selectDescription(size_t id)
{
	DrumKitMidiMap drumKit(_pDrumKitItemModel->getDrumKit());
	if (drumKit.getSelectedId()!=id)
	{
		drumKit.setHiHatControlCC(getControlCC());
		drumKit.select(id);
		onDrumKitLoaded(&drumKit);
	}
}

void SettingsDlg::on_radioButtonRightHanded_toggled(bool checked)
{
	if (checked)
	{
		selectDescription(0);
	}
}

void SettingsDlg::on_radioButtonLeftHanded_toggled(bool checked)
{
	if (checked)
	{
		selectDescription(1);
	}
}

void SettingsDlg::on_radioButtonCustom_toggled(bool checked)
{
	if (checked)
	{
		selectDescription(2);
	}
}
