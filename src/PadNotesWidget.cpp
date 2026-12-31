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

#include "PadNotesWidget.h"
#include "AddMidiNote.h"
#include "Icons.h"

PadNotesWidget::PadNotesWidget(QWidget* pParent): QWidget(pParent)
{
	setupUi(this);
	pushButtonAdd->setIcon(Icons::get(Icons::ADD));
	pushButtonRemove->setIcon(Icons::get(Icons::REMOVE));
}

PadNotesWidget::~PadNotesWidget()
{
}

void PadNotesWidget::on_pushButtonAdd_clicked(bool)
{
	AddMidiNote dlg(_padDescription);
	dlg.setWindowTitle(_title);
	connect(this, SIGNAL(onMidiIn(const MidiMessage&)), &dlg, SLOT(onMidiNoteOn(const MidiMessage&)));

	if (dlg.exec())
	{
		_padDescription.inputNotes = dlg.getNotes();
		updateList();
		emit editFinished(this);
	}
}

void PadNotesWidget::updateList()
{
	const int currentRow = listWidgetNotes->currentRow();
	listWidgetNotes->clear();
	const DrumNotes& notes = _padDescription.inputNotes;
	for (size_t i=0; i<notes.size(); ++i)
	{
		const int note = notes.at(i).midiNote;
		const QString& zone = DrumNote::getZoneName(notes.at(i).hitZone).toLower();
		QListWidgetItem* pItem = new QListWidgetItem(zone.isEmpty()?QString::number(note):QString("%1 %2").arg(note).arg(zone), listWidgetNotes);
		pItem->setData(Qt::UserRole, note);
		const std::map<int, QString>::const_iterator it = _conflicts.find(note);
		if (it!=_conflicts.end())
		{
			pItem->setForeground(QColor(220, 60, 60));
			pItem->setToolTip(tr("Already used by \"%1\", this note has no effect here").arg(it->second));
		}
	}

	if (currentRow<listWidgetNotes->count())
	{
		listWidgetNotes->setCurrentRow(currentRow);
	}
}

void PadNotesWidget::setNotes(const QString& title, Pad::Type padType, const DrumNotes& notes, const std::map<int, QString>& conflicts)
{
	_title = title;
	_padDescription.type = padType;
	_padDescription.inputNotes = notes;
	_conflicts = conflicts;
	updateList();
}

void PadNotesWidget::on_pushButtonRemove_clicked(bool)
{
	if (listWidgetNotes->count())
	{
		QListWidgetItem* pCurrent = listWidgetNotes->takeItem(listWidgetNotes->currentRow());
		if (!pCurrent)
		{
			pCurrent = listWidgetNotes->takeItem(0);
		}

		if (pCurrent)
		{
			int note = pCurrent->data(Qt::UserRole).toInt();
			_padDescription.inputNotes.eraseMidiNote(note);

			emit editFinished(this);
		}
	}
}
