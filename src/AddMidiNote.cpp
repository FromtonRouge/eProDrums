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

#include "AddMidiNote.h"
#include "DrumNoteItemModel.h"
#include "DrumNoteItemDelegate.h"
#include "MidiMessage.h"
#include <QtWidgets/QGridLayout>
#include <QtWidgets/QDialogButtonBox>
#include <QtWidgets/QSpinBox>
#include <QtWidgets/QTableWidgetItem>
#include <QtWidgets/QMenu>
#include <algorithm>
#include <boost/lexical_cast.hpp>

AddMidiNote::AddMidiNote(const Pad::MidiDescription& padDescription):
	_pDrumNoteItemModel(new DrumNoteItemModel()),
	_pDrumNoteItemDelegate(new DrumNoteItemDelegate(padDescription.type)),
	_prevNextState(0)
{
	setupUi(this);

	_pMenu = new QMenu(this);
	_pActionAdd = _pMenu->addAction(tr("Add"));
	connect(_pActionAdd, SIGNAL(triggered(bool)), this, SLOT(onActionAddTriggered(bool)));
	_pActionRemove = _pMenu->addAction(tr("Remove"));
	connect(_pActionRemove, SIGNAL(triggered(bool)), this, SLOT(onActionRemoveTriggered(bool)));
	_pMenu->addSeparator();
	_pActionClear = _pMenu->addAction(tr("Clear"));
	connect(_pActionClear, SIGNAL(triggered(bool)), this, SLOT(onActionClearTriggered(bool)));
	_pActionRemove->setShortcut(QKeySequence::Delete);
	_pActionRemove->setShortcutContext(Qt::WidgetWithChildrenShortcut);
	addAction(_pActionRemove);

	connect(tableViewNotes, SIGNAL(customContextMenuRequested(const QPoint&)), this, SLOT(onCustomContextMenuRequested(const QPoint&)));
	tableViewNotes->setContextMenuPolicy(Qt::CustomContextMenu);

	tableViewNotes->verticalHeader()->hide();
	tableViewNotes->horizontalHeader()->setStretchLastSection(true);
	tableViewNotes->setSelectionBehavior(QAbstractItemView::SelectRows);
	tableViewNotes->setEditTriggers(QAbstractItemView::DoubleClicked);
	tableViewNotes->setModel(_pDrumNoteItemModel.get());
	tableViewNotes->setItemDelegate(_pDrumNoteItemDelegate.get());

	connect(tableViewNotes->selectionModel(), SIGNAL(selectionChanged(QItemSelection,QItemSelection)),
		this, SLOT(updateContextMenuActions()));
	updateContextMenuActions();

	setPadDescription(padDescription);

	pushButtonPrev->hide();
	pushButtonNext->hide();
}

AddMidiNote::~AddMidiNote()
{
}

void AddMidiNote::onCustomContextMenuRequested(const QPoint&)
{
	updateContextMenuActions();
	_pMenu->exec(QCursor::pos());
}

void AddMidiNote::updateContextMenuActions()
{
	QItemSelectionModel* pItemSelectionModel = tableViewNotes->selectionModel();
	if (pItemSelectionModel)
	{
		const bool hasSelection = pItemSelectionModel->hasSelection();
		_pActionAdd->setEnabled(!hasSelection);
		_pActionRemove->setEnabled(hasSelection);
	}
	_pActionClear->setEnabled(_pDrumNoteItemModel->rowCount() > 0);
}

void AddMidiNote::onActionAddTriggered(bool)
{
	int row = _pDrumNoteItemModel->add();
	tableViewNotes->openPersistentEditor(_pDrumNoteItemModel->index(row, 1));
	updateContextMenuActions();
}

void AddMidiNote::onActionRemoveTriggered(bool)
{
	QItemSelectionModel* pItemSelectionModel = tableViewNotes->selectionModel();
	if (!pItemSelectionModel || !pItemSelectionModel->hasSelection())
		return;

	QModelIndexList selected = pItemSelectionModel->selectedRows();
	if (selected.isEmpty())
		return;

	QList<int> rows;
	for (const QModelIndex& idx : selected)
		rows.append(idx.row());
	std::sort(rows.begin(), rows.end());
	rows.erase(std::unique(rows.begin(), rows.end()), rows.end());

	const int firstRemoved = rows.first();

	for (int i = rows.size() - 1; i >= 0; --i)
		_pDrumNoteItemModel->removeRow(rows[i]);

	const int rowCount = _pDrumNoteItemModel->rowCount();
	if (rowCount > 0)
	{
		const int rowToSelect = qMin(firstRemoved, rowCount - 1);
		const QModelIndex index = _pDrumNoteItemModel->index(rowToSelect, 0);
		pItemSelectionModel->select(index, QItemSelectionModel::ClearAndSelect | QItemSelectionModel::Rows);
		tableViewNotes->setCurrentIndex(index);
	}

	updateContextMenuActions();
}

void AddMidiNote::onActionClearTriggered(bool)
{
	const int rowCount = _pDrumNoteItemModel->rowCount();
	if (rowCount == 0)
		return;

	for (int i = 0; i < rowCount; ++i)
		tableViewNotes->closePersistentEditor(_pDrumNoteItemModel->index(i, 1));

	_pDrumNoteItemModel->removeRows(0, rowCount);

	QItemSelectionModel* pItemSelectionModel = tableViewNotes->selectionModel();
	if (pItemSelectionModel)
		pItemSelectionModel->clearSelection();

	updateContextMenuActions();
}

DrumNotes AddMidiNote::getNotes() const
{
	return _pDrumNoteItemModel->getDrumNotes();
}

void AddMidiNote::onMidiNoteOn(const MidiMessage& midiMessage)
{
	// The other messages are not hits (hi-hat position, cymbal choke...)
	if (midiMessage.isNoteOnMsg() && midiMessage.getValue())
	{
		int row = _pDrumNoteItemModel->add(midiMessage.getOriginalNote());
		tableViewNotes->openPersistentEditor(_pDrumNoteItemModel->index(row, 1));
		updateContextMenuActions();
	}
}

void AddMidiNote::clear()
{
	_prevNextState = 0;
	_pDrumNoteItemModel->removeRows(0, _pDrumNoteItemModel->rowCount());
	buttonBox->setFocus(Qt::OtherFocusReason);
}

void AddMidiNote::showPrevNextButtons()
{
	pushButtonPrev->show();
	pushButtonNext->show();
}

void AddMidiNote::on_pushButtonPrev_clicked(bool)
{
	_prevNextState = -1;
	accept();
}

void AddMidiNote::on_pushButtonNext_clicked(bool)
{
	_prevNextState = 1;
	accept();
}

void AddMidiNote::setPadDescription(const Pad::MidiDescription& padDescription)
{
	_pDrumNoteItemDelegate->setType(padDescription.type);
	_pDrumNoteItemModel->setDrumNotes(padDescription.inputNotes);
	for(int i=0;i<_pDrumNoteItemModel->rowCount();++i)
	{
		tableViewNotes->openPersistentEditor(_pDrumNoteItemModel->index(i, 1));
	}
	tableViewNotes->resizeColumnToContents(0);
}
