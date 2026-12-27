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

#include "SlotListView.h"
#include "SlotItemModel.h"

#include <QtWidgets/QStyledItemDelegate>
#include <QtWidgets/QMenu>
#include <QtWidgets/QMessageBox>
#include <QtGui/QClipboard>
#include <QtGui/QGuiApplication>
#include <QtGui/QContextMenuEvent>

SlotListView::SlotListView(QWidget* pParent)
	: QListView(pParent)
{
	setItemDelegate(new QStyledItemDelegate(this));

	_pActionAdd = createAction(":/icons/blue-document--plus.png", tr("Add"), SLOT(onAddSlot()), QKeySequence(Qt::CTRL | Qt::Key_N));

	_pMenuTemplates = new QMenu(tr("Add From Template"), this);
	_pMenuTemplates->setIcon(QIcon(":/icons/blue-document-template.png"));
	_pMenuTemplates->setToolTipsVisible(true);
	for (int type=SlotTemplate::EMPTY+1; type<SlotTemplate::TYPE_COUNT; ++type)
	{
		QAction* pAction = _pMenuTemplates->addAction(SlotTemplate::getName(SlotTemplate::Type(type)));
		pAction->setToolTip(SlotTemplate::getDescription(SlotTemplate::Type(type)));
		pAction->setData(type);
	}
	connect(_pMenuTemplates, SIGNAL(triggered(QAction*)), this, SLOT(onAddSlotTemplate(QAction*)));

	_pActionCopy = createAction(":/icons/blue-documents.png", tr("Copy"), SLOT(onCopySlot()), QKeySequence::Copy);
	_pActionPaste = createAction(":/icons/clipboard-paste.png", tr("Paste"), SLOT(onPasteSlot()), QKeySequence::Paste);
	_pActionMoveUp = createAction(":/icons/arrow-090.png", tr("Move Up"), SLOT(onMoveSlotUp()), QKeySequence(Qt::CTRL | Qt::Key_Up));
	_pActionMoveDown = createAction(":/icons/arrow-270.png", tr("Move Down"), SLOT(onMoveSlotDown()), QKeySequence(Qt::CTRL | Qt::Key_Down));
	_pActionRemove = createAction(":/icons/blue-document--minus.png", tr("Remove"), SLOT(onRemoveSlot()), QKeySequence::Delete);
}

SlotListView::~SlotListView()
{
}

/**
 * The shortcuts only work when the list has the focus, not when a slot is being renamed.
 */
QAction* SlotListView::createAction(const QString& szIcon, const QString& szText, const char* szSlot, const QKeySequence& shortcut)
{
	QAction* pAction = new QAction(QIcon(szIcon), szText, this);
	pAction->setShortcut(shortcut);
	pAction->setShortcutContext(Qt::WidgetShortcut);
	pAction->setShortcutVisibleInContextMenu(true);
	connect(pAction, SIGNAL(triggered(bool)), this, szSlot);
	addAction(pAction);
	return pAction;
}

void SlotListView::contextMenuEvent(QContextMenuEvent* pEvent)
{
	const QModelIndexList& selected = selectedIndexes();
	const bool bSelected = !selected.isEmpty();
	const int row = bSelected?selected.front().row():-1;
	const QMimeData* pMimeData = QGuiApplication::clipboard()->mimeData();

	QMenu menu(this);
	menu.addAction(_pActionAdd);
	menu.addMenu(_pMenuTemplates);
	menu.addSeparator();
	menu.addAction(_pActionCopy);
	menu.addAction(_pActionPaste);
	menu.addSeparator();
	menu.addAction(_pActionMoveUp);
	menu.addAction(_pActionMoveDown);
	menu.addSeparator();
	menu.addAction(_pActionRemove);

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

void SlotListView::onAddSlot()
{
	addSlot(SlotTemplate::EMPTY);
}

void SlotListView::onAddSlotTemplate(QAction* pAction)
{
	addSlot(static_cast<SlotTemplate::Type>(pAction->data().toInt()));
}

bool SlotListView::selectNextSlot(int offset)
{
	const int count = model()->rowCount();
	const QModelIndexList& selected = selectedIndexes();
	if (count<2 || selected.isEmpty())
	{
		return false;
	}

	setCurrentIndex(model()->index((selected.front().row()+offset+count)%count, 0));
	return true;
}

void SlotListView::addSlot(SlotTemplate::Type type)
{
	SlotItemModel* pSlotItemModel = static_cast<SlotItemModel*>(model());
	const QModelIndex& newIndex = pSlotItemModel->addSlot(type);
	if (newIndex.isValid())
	{
		setCurrentIndex(newIndex);
	}
}

void SlotListView::onRemoveSlot()
{
	SlotItemModel* pSlotItemModel = static_cast<SlotItemModel*>(model());
	const QModelIndexList& selected = selectedIndexes();
	if (!selected.isEmpty())
	{
		pSlotItemModel->removeRow(selected.front().row(), selected.front().parent());
	}
}

void SlotListView::onCopySlot()
{
	QMimeData* pMimeData = model()->mimeData(selectedIndexes());
	if (pMimeData)
	{
		QGuiApplication::clipboard()->setMimeData(pMimeData);
	}
}

/**
 * Paste below the selected slot, or at the end of the list if there is no selection.
 */
void SlotListView::onPasteSlot()
{
	SlotItemModel* pSlotItemModel = static_cast<SlotItemModel*>(model());
	const QMimeData* pMimeData = QGuiApplication::clipboard()->mimeData();
	if (!pMimeData || !pMimeData->hasFormat(pSlotItemModel->mimeTypes().front()))
	{
		return;
	}

	const QModelIndexList& selected = selectedIndexes();
	const int row = selected.isEmpty()?pSlotItemModel->rowCount():selected.front().row()+1;
	const QModelIndex& newIndex = pSlotItemModel->pasteSlot(pMimeData, row);
	if (newIndex.isValid())
	{
		setCurrentIndex(newIndex);
	}
	else
	{
		QMessageBox::warning(this, tr("Paste"), tr("The copied slot can't be read by this version of eProDrums"));
	}
}

void SlotListView::onMoveSlotUp()
{
	moveSelectedSlot(-1);
}

void SlotListView::onMoveSlotDown()
{
	moveSelectedSlot(1);
}

void SlotListView::moveSelectedSlot(int offset)
{
	const QModelIndexList& selected = selectedIndexes();
	if (!selected.isEmpty())
	{
		const int row = selected.front().row();
		static_cast<SlotItemModel*>(model())->moveSlot(row, row+offset);
		scrollTo(currentIndex());
	}
}

void SlotListView::selectionChanged(const QItemSelection& selected, const QItemSelection& deselected)
{
	const QModelIndexList& selectedIndexes = selected.indexes();
	if (!selectedIndexes.isEmpty())
	{
		const QModelIndex& firstSelected = selectedIndexes.front();
		const Slot::Ptr& pSelectedSlot = firstSelected.data(SlotItemModel::SLOT_ROLE).value<Slot::Ptr>();
		emit signalSlotChanged(pSelectedSlot);
	}

	QListView::selectionChanged(selected, deselected);
}

/* TODO
// Rename
void MainWindow::on_listWidgetSlots_itemChanged(QListWidgetItem* pItem)
{
	Mutex::scoped_lock lock(_mutex);
	const QVariant& variant = pItem->data(Qt::UserRole);
	if (!variant.isNull())
	{
		const Slot::Ptr& pSlot = variant.value<Slot::Ptr>();

		const QString& szNewName = pItem->text();
		QString szOldName = pSlot->getName().c_str();
		if (szNewName != szOldName)
		{
			// Find the orignal slot with szOldName
			Slot::List::iterator it = std::find_if(_userSettings.configSlots.begin(), _userSettings.configSlots.end(), boost::bind(&Slot::getName, _1) == szOldName.toStdString());
			if (it!=_userSettings.configSlots.end())
			{
				// Found, we rename the slot
				const Slot::Ptr& pSlotToRename = *(it);
				pSlotToRename->setName(createNewSlotName(szNewName).toStdString());

				listWidgetSlots->blockSignals(true);
				pItem->setText(pSlotToRename->getName().c_str());
				QVariant variant;
				variant.setValue(pSlotToRename);
				pItem->setData(Qt::UserRole, variant);
				listWidgetSlots->blockSignals(false);
			}
		}
	}
}
*/
