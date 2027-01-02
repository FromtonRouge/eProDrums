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

#include "TreeViewParameters.h"
#include "ColumnFlow.h"
#include "ParamItemModel.h"
#include "ParamItemDelegate.h"
#include "Parameter.h"

#include <algorithm>

TreeViewParameters::TreeViewParameters(	QWidget* pParent)
	: QTreeView(pParent)
	, _columnCount(1)
{
	ParamItemDelegate* pDelegate = new ParamItemDelegate(this);
	connect(pDelegate, &ParamItemDelegate::signalLearn, this, &TreeViewParameters::signalLearn);
	setItemDelegate(pDelegate);
	setEditTriggers(NoEditTriggers); // The editors are always opened, see openEditors()
	setHeaderHidden(true);
	setAnimated(false); // The editors do not follow
}

const std::vector<TreeViewParameters*>& TreeViewParameters::createColumns(int count)
{
	for (int i=0; i<count; ++i)
	{
		TreeViewParameters* pColumn = new TreeViewParameters(parentWidget());
		pColumn->setObjectName(QString("%1%2").arg(objectName()).arg(i+2));
		pColumn->setModel(model());
		QItemSelectionModel* pOwnSelection = pColumn->selectionModel();
		pColumn->setSelectionModel(selectionModel()); // Only one setting is selected
		delete pOwnSelection;
		pColumn->hide();
		connect(pColumn, &TreeViewParameters::signalLearn, this, &TreeViewParameters::signalLearn);
		_columns.push_back(pColumn);
	}
	return _columns;
}

void TreeViewParameters::setColumnCount(int count)
{
	_columnCount = count;
	openEditors();
}

int TreeViewParameters::countRows(const QAbstractItemModel& model, const QModelIndex& parent)
{
	int count = 1;
	for (int i=0; i<model.rowCount(parent); ++i)
	{
		count += countRows(model, model.index(i, 0, parent));
	}
	return count;
}

void TreeViewParameters::openEditors()
{
	// As if all the groups were expanded: a group does not change of column when it is enabled
	std::vector<int> heights;
	for (int i=0; i<model()->rowCount(); ++i)
	{
		heights.push_back(countRows(*model(), model()->index(i, 0)));
	}
	const std::vector<int> starts = ColumnFlow::balance(heights, 0, _columnCount);
	const auto getStart = [&](size_t column) {return column<starts.size() ? starts[column] : int(heights.size());};
	showGroups(0, getStart(1));
	for (size_t i=0; i<_columns.size(); ++i)
	{
		_columns[i]->showGroups(getStart(i+1), getStart(i+2));
		_columns[i]->setVisible(i+1<starts.size());
	}
}

void TreeViewParameters::showGroups(int first, int last)
{
	expandAll();
	for (int i=0; i<model()->rowCount(); ++i)
	{
		const bool bShown = i>=first && i<last;
		setRowHidden(i, QModelIndex(), !bShown);
		if (bShown)
		{
			const QModelIndex& valueIndex = model()->index(i, 1);
			if (!valueIndex.data(Qt::EditRole).value<Parameter>().getValue().empty()) // Some groups have no value
			{
				openPersistentEditor(valueIndex);
			}
			openEditors(model()->index(i, 0));
		}
	}

	// The width does not change when a group is expanded
	resizeColumnToContents(0);

	for (int i=first; i<last; ++i)
	{
		updateExpanded(model()->index(i, 1));
	}
}

void TreeViewParameters::updateExpanded(const QModelIndex& valueIndex)
{
	const Parameter& parameter = valueIndex.data(Qt::EditRole).value<Parameter>();
	const AnyProperty::Value& value = parameter.getValue();
	if (value.type()==typeid(bool)) // Some groups can't be disabled
	{
		setExpanded(valueIndex.siblingAtColumn(0), boost::any_cast<bool>(value));
	}
}

void TreeViewParameters::dataChanged(const QModelIndex& topLeft, const QModelIndex& bottomRight, const QList<int>& roles)
{
	QTreeView::dataChanged(topLeft, bottomRight, roles);

	// Only for the group that has just been changed, not when the whole model is updated
	if (topLeft==bottomRight && topLeft.column()==1 && !topLeft.parent().isValid())
	{
		updateExpanded(topLeft);
		viewport()->update(); // The name is grayed when it is disabled
	}
}

bool TreeViewParameters::selectProperty(const AnyProperty::Ptr& pProperty, const QModelIndex& parent)
{
	for (int i=0; i<model()->rowCount(parent); ++i)
	{
		const QModelIndex& index = model()->index(i, 0, parent);
		if (index.sibling(i, 1).data(Qt::EditRole).value<Parameter>().getProperty()==pProperty)
		{
			setCurrentIndex(index);
			QModelIndex group = index;
			while (group.parent().isValid())
			{
				group = group.parent();
			}
			TreeViewParameters* pTree = this;
			for (TreeViewParameters* pColumn : _columns)
			{
				pTree = pColumn->isRowHidden(group.row(), QModelIndex()) ? pTree : pColumn;
			}
			pTree->scrollTo(index, PositionAtCenter);
			pTree->setFocus();
			return true;
		}

		if (selectProperty(pProperty, index))
		{
			return true;
		}
	}
	return false;
}

void TreeViewParameters::openEditors(const QModelIndex& parent)
{
	for (int i=0; i<model()->rowCount(parent); ++i)
	{
		const QModelIndex& valueIndex = model()->index(i, 1, parent);
		if (!valueIndex.data(Qt::EditRole).value<Parameter>().getValue().empty()) // Some groups have no value
		{
			openPersistentEditor(valueIndex);
		}
		openEditors(model()->index(i, 0, parent));
	}
}
