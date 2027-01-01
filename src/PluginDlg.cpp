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
#include "PluginDlg.h"

#include "GroupFrame.h"
#include "SoundProgram.h"

#include <QtCore/QSignalBlocker>
#include <QtWidgets/QButtonGroup>
#include <QtWidgets/QCheckBox>
#include <QtWidgets/QDialogButtonBox>
#include <QtWidgets/QHeaderView>
#include <QtWidgets/QRadioButton>
#include <QtWidgets/QSpinBox>
#include <QtWidgets/QTableWidget>
#include <QtWidgets/QVBoxLayout>

PluginDlg::PluginDlg(SoundProgram* pProgram, QWidget* pParent):QDialog(pParent),
	_pProgram(pProgram)
{
	setObjectName("dialogPlugin");
	setWindowTitle(tr("Settings of %1").arg(pProgram->getPlugin().name));
	QVBoxLayout* pLayout = new QVBoxLayout(this);

	QVBoxLayout* pNotes = GroupFrame::add(pLayout, "framePluginNotes", tr("Notes sent to the plugin"), 1);
	_pModes = new QButtonGroup(this);
	const QStringList texts{tr("The ones of my drum kit (choose its model in the plugin)"), tr("General MIDI"), tr("My own notes")};
	const QStringList names{"radioNotesSame", "radioNotesGeneral", "radioNotesCustom"};
	for (int i=0; i<KitNotes::MODE_COUNT; ++i)
	{
		QRadioButton* pButton = new QRadioButton(texts[i], this);
		pButton->setObjectName(names[i]);
		pButton->setChecked(i==pProgram->getNoteMode());
		_pModes->addButton(pButton, i);
		pNotes->addWidget(pButton);
	}
	_pTable = new QTableWidget(0, 3, this);
	_pTable->setObjectName("tablePluginNotes");
	_pTable->setHorizontalHeaderLabels({tr("Trigger"), tr("Note of the kit"), tr("Note sent")});
	_pTable->verticalHeader()->hide();
	_pTable->horizontalHeader()->setSectionResizeMode(0, QHeaderView::Stretch);
	_pTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
	_pTable->setSelectionMode(QAbstractItemView::NoSelection);
	_pTable->setMinimumSize(380, 260);
	pNotes->addWidget(_pTable, 1);

	QVBoxLayout* pHeard = GroupFrame::add(pLayout, "framePluginHeard", tr("When is it heard?"));
	const QStringList situations{tr("In YARG (set the volume of its drums to 0)"), tr("In the exercises and the songs of eProDrums"), tr("The rest of the time")};
	const QStringList situationNames{"checkBoxHeardInYarg", "checkBoxHeardInExercises", "checkBoxHeardElsewhere"};
	for (int i=0; i<SoundProgram::SITUATION_COUNT; ++i)
	{
		QCheckBox* pCheckBox = new QCheckBox(situations[i], this);
		pCheckBox->setObjectName(situationNames[i]);
		pCheckBox->setChecked(pProgram->isHeard(SoundProgram::Situation(i)));
		connect(pCheckBox, &QCheckBox::toggled, this, [this, i](bool state) {_pProgram->setHeard(SoundProgram::Situation(i), state);});
		pHeard->addWidget(pCheckBox);
	}

	QDialogButtonBox* pButtons = new QDialogButtonBox(QDialogButtonBox::Close, this);
	connect(pButtons, &QDialogButtonBox::rejected, this, &QDialog::reject);
	pLayout->addWidget(pButtons);

	connect(_pModes, &QButtonGroup::idToggled, this, [this](int mode, bool state)
	{
		if (state)
		{
			_pProgram->setNotes(KitNotes::Mode(mode), _pProgram->getCustomNotes());
			fillTable();
		}
	});
	fillTable();
}

/// The notes are always shown, they can only be changed with the last choice
void PluginDlg::fillTable()
{
	const KitNotes::Mode mode = _pProgram->getNoteMode();
	_pTable->setRowCount(0);
	for (const Trigger& trigger : _pProgram->getTriggers())
	{
		for (size_t i=0; i<trigger.inputNotes.size(); ++i)
		{
			const DrumNote& note = trigger.inputNotes.at(i);
			const int row = _pTable->rowCount();
			_pTable->insertRow(row);
			const QString zone = DrumNote::getZoneName(note.hitZone);
			_pTable->setItem(row, 0, new QTableWidgetItem(zone.isEmpty() ? trigger.name : tr("%1, %2").arg(trigger.name, zone.toLower())));
			_pTable->setItem(row, 1, new QTableWidgetItem(QString::number(note.midiNote)));
			const int general = KitNotes::getGeneralMidi(trigger, note.hitZone, false);
			if (mode==KitNotes::CUSTOM)
			{
				QSpinBox* pSpinBox = new QSpinBox(_pTable);
				pSpinBox->setRange(0, 127);
				pSpinBox->setValue(_pProgram->getCustomNotes().value(note.midiNote, note.midiNote));
				pSpinBox->setObjectName(QString("spinBoxNote%1").arg(row));
				connect(pSpinBox, &QSpinBox::valueChanged, this, [this, note = int(note.midiNote)](int sent) {save(note, sent);});
				_pTable->setCellWidget(row, 2, pSpinBox);
			}
			else
			{
				QString text = QString::number(mode==KitNotes::GENERAL_MIDI && general>=0 ? general : note.midiNote);
				if (mode==KitNotes::GENERAL_MIDI && trigger.element==Trigger::HIHAT)
				{
					text = tr("%1, open: %2").arg(general).arg(KitNotes::getGeneralMidi(trigger, note.hitZone, true));
				}
				_pTable->setItem(row, 2, new QTableWidgetItem(text));
			}
		}
	}
	_pTable->resizeRowsToContents();
}

void PluginDlg::save(int note, int sent)
{
	QMap<int, int> notes = _pProgram->getCustomNotes();
	notes[note] = sent;
	for (int row=0; row<_pTable->rowCount(); ++row) // The same note can be in several triggers
	{
		QSpinBox* pSpinBox = qobject_cast<QSpinBox*>(_pTable->cellWidget(row, 2));
		if (pSpinBox && _pTable->item(row, 1)->text().toInt()==note)
		{
			const QSignalBlocker blocker(pSpinBox);
			pSpinBox->setValue(sent);
		}
	}
	_pProgram->setNotes(KitNotes::CUSTOM, notes);
}
