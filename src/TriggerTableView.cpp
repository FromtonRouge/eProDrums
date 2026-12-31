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

#include "TriggerTableView.h"
#include "TriggerItemModel.h"

#include <QtCore/QMimeData>
#include <QtGui/QAction>
#include <QtGui/QClipboard>
#include <QtGui/QContextMenuEvent>
#include <QtGui/QGuiApplication>
#include <QtWidgets/QHeaderView>
#include <QtWidgets/QLineEdit>
#include <QtWidgets/QMenu>
#include <QtWidgets/QMessageBox>
#include <QtWidgets/QSpinBox>

#include <algorithm>

TriggerTableView::TriggerTableView(QWidget* pParent): QTableView(pParent)
{
	setSelectionBehavior(QAbstractItemView::SelectRows);
	setSelectionMode(QAbstractItemView::SingleSelection);
	verticalHeader()->hide();
	verticalHeader()->setDefaultSectionSize(28);
	connect(horizontalHeader(), &QHeaderView::sectionResized, this, [this](int column)
	{
		if (column!=TriggerItemModel::COLUMN_NOTES)
		{
			updateNotesWidth();
		}
	});

	_pActionLearn = new QAction(Icons::get(Icons::TRIGGER), tr("Learn Double Hits..."), this);
	connect(_pActionLearn, &QAction::triggered, this, &TriggerTableView::learnRequested);
	_pActionLearnMinimum = new QAction(Icons::get(Icons::TRIGGER), tr("Learn Min Velocity..."), this);
	connect(_pActionLearnMinimum, &QAction::triggered, this, &TriggerTableView::learnMinimumRequested);
	_pActionAdd = createAction(Icons::ADD, tr("Add"), SLOT(onAdd()), QKeySequence(Qt::CTRL | Qt::Key_N));
	_pActionCopy = createAction(Icons::COPY, tr("Copy"), SLOT(onCopy()), QKeySequence::Copy);
	_pActionPaste = createAction(Icons::PASTE, tr("Paste"), SLOT(onPaste()), QKeySequence::Paste);
	_pActionMoveUp = createAction(Icons::MOVE_UP, tr("Move Up"), SLOT(onMoveUp()), QKeySequence(Qt::CTRL | Qt::Key_Up));
	_pActionMoveDown = createAction(Icons::MOVE_DOWN, tr("Move Down"), SLOT(onMoveDown()), QKeySequence(Qt::CTRL | Qt::Key_Down));
	_pActionRemove = createAction(Icons::TRASH, tr("Remove"), SLOT(onRemove()), QKeySequence::Delete);
}

TriggerTableView::~TriggerTableView()
{
}

/**
 * The shortcuts only work when the list has the focus, not when a value is being edited.
 */
QAction* TriggerTableView::createAction(Icons::Type icon, const QString& text, const char* szSlot, const QKeySequence& shortcut)
{
	QAction* pAction = new QAction(Icons::get(icon), text, this);
	pAction->setShortcut(shortcut);
	pAction->setShortcutContext(Qt::WidgetShortcut);
	pAction->setShortcutVisibleInContextMenu(true);
	connect(pAction, SIGNAL(triggered(bool)), this, szSlot);
	addAction(pAction);
	return pAction;
}

TriggerItemModel* TriggerTableView::getTriggerModel() const
{
	return static_cast<TriggerItemModel*>(model());
}

int TriggerTableView::getSelectedRow() const
{
	return currentIndex().row();
}

void TriggerTableView::openEditors()
{
	for (int row=0; row<model()->rowCount(); ++row)
	{
		for (int column=TriggerItemModel::COLUMN_ELEMENT; column<=TriggerItemModel::COLUMN_RETRIG_LEVEL; ++column)
		{
			const QModelIndex& index = model()->index(row, column);
			if (isPersistentEditorOpen(index))
			{
				continue;
			}
			openPersistentEditor(index);

			// The view selects the text of the editors when it opens them
			if (QSpinBox* pSpinBox = qobject_cast<QSpinBox*>(indexWidget(index)))
			{
				pSpinBox->findChild<QLineEdit*>()->deselect();
			}
		}
	}
}

void TriggerTableView::resizeEvent(QResizeEvent* pEvent)
{
	QTableView::resizeEvent(pEvent);
	updateNotesWidth();
}

void TriggerTableView::updateNotesWidth()
{
	const int MINIMUM_WIDTH = 290;
	if (model())
	{
		const int others = horizontalHeader()->length()-columnWidth(TriggerItemModel::COLUMN_NOTES);
		setColumnWidth(TriggerItemModel::COLUMN_NOTES, std::max(MINIMUM_WIDTH, viewport()->width()-others));
	}
}

void TriggerTableView::contextMenuEvent(QContextMenuEvent* pEvent)
{
	// The click can be on an editor
	const QModelIndex& clicked = indexAt(viewport()->mapFromGlobal(pEvent->globalPos()));
	if (clicked.isValid())
	{
		setCurrentIndex(clicked);
	}

	const int row = getSelectedRow();
	const bool bSelected = row>=0;

	QMenu menu(this);
	menu.addAction(_pActionLearn);
	menu.addAction(_pActionLearnMinimum);
	menu.addSeparator();
	menu.addAction(_pActionAdd);
	menu.addSeparator();
	menu.addAction(_pActionCopy);
	menu.addAction(_pActionPaste);
	menu.addSeparator();
	menu.addAction(_pActionMoveUp);
	menu.addAction(_pActionMoveDown);
	menu.addSeparator();
	menu.addAction(_pActionRemove);

	const QMimeData* pMimeData = QGuiApplication::clipboard()->mimeData();
	_pActionLearn->setEnabled(bSelected && getTriggerModel()->getTriggers()[row].inputNotes.size()>0);
	_pActionLearnMinimum->setEnabled(_pActionLearn->isEnabled());
	_pActionCopy->setEnabled(bSelected);
	_pActionPaste->setEnabled(pMimeData && pMimeData->hasFormat(model()->mimeTypes().front()));
	_pActionMoveUp->setEnabled(row>0);
	_pActionMoveDown->setEnabled(bSelected && row<model()->rowCount()-1);
	_pActionRemove->setEnabled(bSelected);

	menu.exec(pEvent->globalPos());

	// A disabled action has no shortcut, the slots check the selection and the clipboard
	for (QAction* pAction : actions())
	{
		pAction->setEnabled(true);
	}
}

void TriggerTableView::onAdd()
{
	const int row = getTriggerModel()->addTrigger(getSelectedRow());
	openEditors();

	// Let the user type the name
	const QModelIndex& index = model()->index(row, TriggerItemModel::COLUMN_NAME);
	setFocus();
	setCurrentIndex(index);
	edit(index);
}

void TriggerTableView::onCopy()
{
	QMimeData* pMimeData = model()->mimeData(QModelIndexList() << currentIndex());
	if (pMimeData)
	{
		QGuiApplication::clipboard()->setMimeData(pMimeData);
	}
}

/**
 * Paste below the selected trigger, or at the end of the list if there is no selection.
 */
void TriggerTableView::onPaste()
{
	const QMimeData* pMimeData = QGuiApplication::clipboard()->mimeData();
	if (!pMimeData || !pMimeData->hasFormat(model()->mimeTypes().front()))
	{
		return;
	}

	const int row = getTriggerModel()->pasteTrigger(pMimeData, getSelectedRow());
	if (row>=0)
	{
		openEditors();
		setCurrentIndex(model()->index(row, TriggerItemModel::COLUMN_NAME));
	}
	else
	{
		QMessageBox::warning(this, tr("Paste"), tr("The copied trigger can't be read by this version of eProDrums"));
	}
}

void TriggerTableView::onMoveUp()
{
	moveSelected(-1);
}

void TriggerTableView::onMoveDown()
{
	moveSelected(1);
}

void TriggerTableView::moveSelected(int offset)
{
	const int row = getSelectedRow();
	if (row>=0)
	{
		getTriggerModel()->moveTrigger(row, row+offset);
		scrollTo(currentIndex());
	}
}

void TriggerTableView::onRemove()
{
	const int row = getSelectedRow();
	if (row<0)
	{
		return;
	}

	const Trigger& trigger = getTriggerModel()->getTriggers()[row];
	if (trigger.inputNotes.size() && QMessageBox::question(this, tr("Remove Trigger"),
			tr("Remove the trigger \"%1\" and its input notes?").arg(trigger.name),
			QMessageBox::Yes | QMessageBox::No, QMessageBox::No) != QMessageBox::Yes)
	{
		return;
	}
	getTriggerModel()->removeTrigger(row);
}
