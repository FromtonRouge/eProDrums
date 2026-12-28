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
#include "ExerciseTree.h"
#include "Exercises.h"
#include "Icons.h"

#include <QtCore/QMimeData>
#include <QtCore/QSignalBlocker>
#include <QtCore/QTimer>
#include <QtCore/QUrl>
#include <QtGui/QDragEnterEvent>
#include <QtGui/QDragMoveEvent>
#include <QtGui/QDropEvent>
#include <QtWidgets/QHeaderView>
#include <QtWidgets/QScrollBar>
#include <QtWidgets/QTreeWidgetItemIterator>

namespace
{
	enum Role {ROLE_ID = Qt::UserRole, ROLE_FOLDER};

	/// @return Exercises of another program, for example the file explorer
	QStringList getFiles(const QMimeData* pData)
	{
		QStringList paths;
		for (const QUrl& url : pData->urls())
		{
			if (url.isLocalFile() && Exercises::isExerciseFile(url.toLocalFile()))
			{
				paths << url.toLocalFile();
			}
		}
		return paths;
	}
}

ExerciseTree::ExerciseTree(QWidget* pParent): QTreeWidget(pParent),
	_current(ExerciseList::ROOT)
{
	header()->hide();
	setSelectionMode(QAbstractItemView::ExtendedSelection);
	setEditTriggers(QAbstractItemView::NoEditTriggers);
	setDragDropMode(QAbstractItemView::InternalMove);
	setUniformRowHeights(true);
	setIndentation(fontMetrics().height()+2);
}

ExerciseTree::~ExerciseTree()
{
}

int ExerciseTree::getId(const QTreeWidgetItem* pItem)
{
	return pItem ? pItem->data(0, ROLE_ID).toInt() : ExerciseList::ROOT;
}

bool ExerciseTree::isFolder(const QTreeWidgetItem* pItem)
{
	return !pItem || pItem->data(0, ROLE_FOLDER).toBool();
}

QTreeWidgetItem* ExerciseTree::findItem(int id) const
{
	for (QTreeWidgetItemIterator it(const_cast<ExerciseTree*>(this)); *it; ++it)
	{
		if (getId(*it)==id)
		{
			return *it;
		}
	}
	return nullptr;
}

std::vector<int> ExerciseTree::getSelectedIds() const
{
	std::vector<int> ids;
	for (QTreeWidgetItemIterator it(const_cast<ExerciseTree*>(this)); *it; ++it)
	{
		bool bInside = false;
		for (const QTreeWidgetItem* pParent=(*it)->parent(); pParent; pParent=pParent->parent())
		{
			bInside = bInside || pParent->isSelected();
		}
		if ((*it)->isSelected() && !bInside)
		{
			ids.push_back(getId(*it));
		}
	}
	return ids;
}

void ExerciseTree::setList(const ExerciseList& list)
{
	const QSignalBlocker blocker(this);
	const int current = getId(currentItem());
	const std::vector<int> selection = getSelectedIds();
	const int scroll = verticalScrollBar()->value();
	clear();
	addItems(invisibleRootItem(), list.getRoot());
	if (QTreeWidgetItem* pItem = findItem(current))
	{
		setCurrentItem(pItem, 0, QItemSelectionModel::NoUpdate);
	}
	for (int id : selection)
	{
		if (QTreeWidgetItem* pItem = findItem(id))
		{
			pItem->setSelected(true);
		}
	}
	updateFonts();
	doItemsLayout();
	verticalScrollBar()->setValue(scroll);
}

void ExerciseTree::addItems(QTreeWidgetItem* pParent, const ExerciseList::Node& folder)
{
	for (const ExerciseList::Node::Ptr& pNode : folder.children)
	{
		QTreeWidgetItem* pItem = new QTreeWidgetItem(pParent, QStringList(pNode->name));
		pItem->setData(0, ROLE_ID, pNode->id);
		pItem->setData(0, ROLE_FOLDER, pNode->bFolder);
		pItem->setIcon(0, Icons::get(pNode->bFolder ? Icons::OPEN : pNode->provided.isEmpty() ? Icons::TEMPLATE : Icons::DRUM));
		pItem->setToolTip(0, (pNode->path.isEmpty() ? pNode->name : pNode->name+"\n"+QDir::toNativeSeparators(pNode->path)).toHtmlEscaped().replace('\n', "<br>").prepend("<p>").append("</p>"));
		pItem->setFlags(Qt::ItemIsEnabled | Qt::ItemIsSelectable | Qt::ItemIsEditable | Qt::ItemIsDragEnabled | (pNode->bFolder ? Qt::ItemIsDropEnabled : Qt::NoItemFlags));
		addItems(pItem, *pNode);
		pItem->setExpanded(pNode->bExpanded); // After its children
	}
}

void ExerciseTree::setCurrentExercise(int id)
{
	const QSignalBlocker blocker(this);
	_current = id;
	QTreeWidgetItem* pItem = findItem(id);
	if (pItem && pItem!=currentItem())
	{
		setCurrentItem(pItem);
		scrollToItem(pItem);
	}
	updateFonts();
}

void ExerciseTree::updateFonts()
{
	const QSignalBlocker blocker(this);
	for (QTreeWidgetItemIterator it(this); *it; ++it)
	{
		const bool bCurrent = _current!=ExerciseList::ROOT && getId(*it)==_current;
		if ((*it)->font(0).bold()!=bCurrent)
		{
			QFont newFont = font();
			newFont.setBold(bCurrent);
			(*it)->setFont(0, newFont);
		}
	}
}

void ExerciseTree::dragEnterEvent(QDragEnterEvent* pEvent)
{
	if (pEvent->source()==this)
	{
		QTreeWidget::dragEnterEvent(pEvent);
	}
	else if (!getFiles(pEvent->mimeData()).isEmpty())
	{
		pEvent->setDropAction(Qt::CopyAction); // The file is not moved
		pEvent->accept();
	}
	else
	{
		pEvent->ignore();
	}
}

void ExerciseTree::dragMoveEvent(QDragMoveEvent* pEvent)
{
	if (pEvent->source()==this)
	{
		QTreeWidget::dragMoveEvent(pEvent);
	}
	else
	{
		pEvent->setDropAction(Qt::CopyAction);
		pEvent->accept();
	}
}

void ExerciseTree::dropEvent(QDropEvent* pEvent)
{
	const bool bInside = pEvent->source()==this;
	QTreeWidgetItem* pItem = itemAt(pEvent->position().toPoint());
	QTreeWidgetItem* pFolder = pItem;
	int position = ExerciseList::END;
	const DropIndicatorPosition indicator = bInside ? dropIndicatorPosition() : OnItem; // Qt has no indicator for the files
	if (pItem && (indicator!=OnItem || !isFolder(pItem)))
	{
		pFolder = pItem->parent();
		position = (pFolder ? pFolder : invisibleRootItem())->indexOfChild(pItem)+(indicator==AboveItem ? 0 : 1);
	}

	const int folder = getId(pFolder);
	const std::vector<int> ids = bInside ? getSelectedIds() : std::vector<int>();
	const QStringList paths = bInside ? QStringList() : getFiles(pEvent->mimeData());
	pEvent->setDropAction(Qt::CopyAction); // Qt must not remove the items: the owner changes the list
	pEvent->accept();
	stopAutoScroll();
	setState(NoState);
	viewport()->update();
	QTimer::singleShot(0, this, [this, ids, paths, folder, position]() // The other program waits for the end of this function
	{
		if (!ids.empty())
		{
			emit signalMoved(ids, folder, position);
		}
		else if (!paths.isEmpty())
		{
			emit signalFilesDropped(paths, folder, position);
		}
	});
}
