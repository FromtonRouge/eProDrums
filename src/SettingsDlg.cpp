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
#include "PadNotesWidget.h"
#include "Settings.h"
#include "MidiMessage.h"

#include <QtWidgets/QFileDialog>
#include <QtWidgets/QMessageBox>

#include <boost/bind.hpp>

namespace fs = boost::filesystem;

SettingsDlg::SettingsDlg(Settings* pSettings, QWidget* pParent):QDialog(pParent),
	_pSettings(pSettings),
	_pDrumKitItemModel(new DrumKitItemModel()),
	_pDrumKitItemDelegate(new DrumKitItemDelegate())
{
	setupUi(this);

	// Setting item index data
	for (int i=0;i<treeWidget->topLevelItemCount();++i)
	{
		QTreeWidgetItem* p =treeWidget->topLevelItem(i);
		p->setData(0, Qt::UserRole, i);
	}

	// boost connections
	_connectionToSettings = _pSettings->signalKitDefined.connect(boost::bind(&SettingsDlg::onDrumKitLoaded, this, _1, _2));

	// Qt connections
	connect(this, SIGNAL(onMidiIn(const MidiMessage&)), _pDrumKitItemDelegate.get(), SIGNAL(onMidiIn(const MidiMessage&)));

	// Building drum kit view
	tableViewDrumKit->setModel(_pDrumKitItemModel.get());
	tableViewDrumKit->setItemDelegate(_pDrumKitItemDelegate.get());
	tableViewDrumKit->horizontalHeader()->setStretchLastSection(true);
	tableViewDrumKit->verticalHeader()->hide();

	// Set the default stacked widget
	treeWidget->topLevelItem(0)->setSelected(true);
	on_stackedWidget_currentChanged(SETTING_DRUM_KIT);

	// Load the drumkit
	_pSettings->loadDrumKitMidiMap(_pSettings->getDrumKitConfigPath());
}

SettingsDlg::~SettingsDlg()
{
	_connectionToSettings.disconnect();
}

void SettingsDlg::forwardMidiIn(const MidiMessage& msg)
{
	emit onMidiIn(msg);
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
	case SETTING_DRUM_KIT:
		{
			break;
		}
	case SETTING_CURVE:
		{
			spinBoxRefreshPeriod->setValue(_pSettings->getRedrawPeriod());
			spinBoxCurveWindowLength->setValue(_pSettings->getCurveWindowLength());
			break;
		}
	default:
		{
			break;
		}
	}
}

void SettingsDlg::on_pushButtonSetupDrumKit_clicked(bool)
{
	AddMidiNote dlg;
	dlg.showPrevNextButtons();
	connect(this, SIGNAL(onMidiIn(const MidiMessage&)), &dlg, SLOT(onMidiNoteOn(const MidiMessage&)));

	DrumKitMidiMap* pDrumKit = _pSettings->getDrumKitMidiMap();
	DrumKitMidiMap::Description& rDescription = pDrumKit->getDescription();
	DrumKitMidiMap::Description::Pads& rPads = rDescription.pads;
	for (size_t i=0;i<rPads.size();)
	{
		Pad::MidiDescription& padDescription = rPads[i];

		// Clear the dialog first and set pad info
		dlg.clear();
		dlg.setWindowTitle(Pad::getName(padDescription.type));
		dlg.setPadDescription(padDescription);

		if (dlg.exec())
		{
			// Get the result
			padDescription.inputNotes = dlg.getNotes();

			// Save the result in the data model
			QVariant variant;
			variant.setValue(padDescription);
			_pDrumKitItemModel->setData(_pDrumKitItemModel->index(i, 3), variant);

			// Go to the next or previous pad
			int state = dlg.getPrevNextState();
			if (state>=0)
			{
				++i;
			}
			else if (state<0)
			{
				// Prev
				if (i>0)
				{
					--i;
				}
			}
		}
		else
		{
			// Cancel
			break;
		}
	}
}

void SettingsDlg::on_pushButtonClearDrumKit_clicked(bool)
{
	if (QMessageBox::question(this, tr("Clear Drum Kit"),
			tr("Clear all input note mappings for every pad?"),
			QMessageBox::Yes | QMessageBox::No, QMessageBox::No) != QMessageBox::Yes)
		return;

	_pDrumKitItemModel->clearAllInputNotes();

	const DrumKitMidiMap::Description& description = _pDrumKitItemModel->getDrumKit().getDescription();
	for (int i = 0; i < _pDrumKitItemModel->rowCount(); ++i)
	{
		const QModelIndex idx = _pDrumKitItemModel->index(i, 3);
		PadNotesWidget* pWidget = qobject_cast<PadNotesWidget*>(tableViewDrumKit->indexWidget(idx));
		if (pWidget)
			pWidget->setPadDescription(description.pads[i]);
	}
}

void SettingsDlg::on_pushButtonOpen_clicked(bool)
{
	const QString& filePath = QFileDialog::getOpenFileName(this, "Open drum kit mapping", _pSettings->getDrumKitConfigPath().string().c_str(), "Drum Kit Mapping (*.kit)");
	if (filePath.isNull())
	{
		return;
	}

	_pSettings->loadDrumKitMidiMap(fs::path(filePath.toStdString()));
}

void SettingsDlg::on_pushButtonSave_clicked(bool)
{
	QFileDialog fileDlg(this, tr( "Save drum kit mapping"), _pSettings->getDrumKitConfigPath().string().c_str(),  "Drum Kit Mapping (*.kit)");
	fileDlg.setDefaultSuffix("kit");
	fileDlg.setAcceptMode(QFileDialog::AcceptSave);
	if (fileDlg.exec())
	{
		DrumKitMidiMap drumKitMidiMap(_pDrumKitItemModel->getDrumKit());
		drumKitMidiMap.setHiHatControlCC(spinBoxCC->value());
		_pSettings->setDrumKitMidiMap(drumKitMidiMap);

		const QStringList& files = fileDlg.selectedFiles();
		_pSettings->saveDrumKitMidiMap(fs::path(files[0].toStdString()));
		lineEditPath->setText(files[0]);
	}
}

void SettingsDlg::onDrumKitLoaded(DrumKitMidiMap* pDrumKit, const fs::path& pathConfig)
{
	spinBoxCC->setValue(pDrumKit->getHiHatControlCC());
	_pDrumKitItemModel->setDrumKit(*pDrumKit);

	// Open persistent editor
	for (int i=0; i<_pDrumKitItemModel->rowCount(); ++i)
	{
		tableViewDrumKit->openPersistentEditor(_pDrumKitItemModel->index(i, 3));
	}

	tableViewDrumKit->resizeColumnToContents(0);
	tableViewDrumKit->resizeColumnToContents(1);
	tableViewDrumKit->resizeColumnToContents(2);
	tableViewDrumKit->resizeRowsToContents();
	if (!pathConfig.empty())
	{
		lineEditPath->setText(pathConfig.generic_string().c_str());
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
}

void SettingsDlg::accept()
{
	// Accept settings
	DrumKitMidiMap drumKitMidiMap(_pDrumKitItemModel->getDrumKit());
	drumKitMidiMap.setHiHatControlCC(spinBoxCC->value());
	_pSettings->setDrumKitMidiMap(drumKitMidiMap);

	if (fs::exists(_pSettings->getDrumKitConfigPath()))
	{
		// Be sure to save the drum map before leaving
		_pSettings->saveDrumKitMidiMap(_pSettings->getDrumKitConfigPath());
		QDialog::accept();
	}
	else
	{
		// Ask the user to save the drum map
		on_pushButtonSave_clicked();

		// Drum map saved properly ?
		if (fs::exists(_pSettings->getDrumKitConfigPath()))
		{
			QDialog::accept();
		}
	}
}

void SettingsDlg::on_spinBoxRefreshPeriod_valueChanged(int value)
{
	_pSettings->setRedrawPeriod(value);
}

void SettingsDlg::on_spinBoxCurveWindowLength_valueChanged(int value)
{
	_pSettings->setCurveWindowLength(value);
}

void SettingsDlg::on_radioButtonRightHanded_toggled(bool checked)
{
	if (checked)
	{
		DrumKitMidiMap* pDrumKit = _pSettings->getDrumKitMidiMap();
		pDrumKit->select(0);
		onDrumKitLoaded(pDrumKit);
	}
}

void SettingsDlg::on_radioButtonLeftHanded_toggled(bool checked)
{
	if (checked)
	{
		DrumKitMidiMap* pDrumKit = _pSettings->getDrumKitMidiMap();
		pDrumKit->select(1);
		onDrumKitLoaded(pDrumKit);
	}
}

void SettingsDlg::on_radioButtonCustom_toggled(bool checked)
{
	if (checked)
	{
		DrumKitMidiMap* pDrumKit = _pSettings->getDrumKitMidiMap();
		pDrumKit->select(2);
		onDrumKitLoaded(pDrumKit);
	}

	// Open persistent editor
	for (int i=0; i<_pDrumKitItemModel->rowCount(); ++i)
	{
		if (checked)
		{
			tableViewDrumKit->openPersistentEditor(_pDrumKitItemModel->index(i, 1));
			tableViewDrumKit->openPersistentEditor(_pDrumKitItemModel->index(i, 2));
		}
		else
		{
			tableViewDrumKit->closePersistentEditor(_pDrumKitItemModel->index(i, 1));
			tableViewDrumKit->closePersistentEditor(_pDrumKitItemModel->index(i, 2));
		}
	}
}
