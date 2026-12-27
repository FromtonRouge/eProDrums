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
#include "ParamItemModel.h"
#include "ParamItemDelegate.h"
#include "Parameter.h"

TreeViewParameters::TreeViewParameters(	QWidget* pParent)
	: QTreeView(pParent)
{
	setItemDelegate(new ParamItemDelegate(this));
	setEditTriggers(NoEditTriggers); // The editors are always opened, see openEditors()
	//setIndentation(0);
	//setRootIsDecorated(false);
}

void TreeViewParameters::openEditors()
{
	expandAll();
	openEditors(QModelIndex());
}

bool TreeViewParameters::selectProperty(const AnyProperty::Ptr& pProperty, const QModelIndex& parent)
{
	for (int i=0; i<model()->rowCount(parent); ++i)
	{
		const QModelIndex& index = model()->index(i, 0, parent);
		if (index.sibling(i, 1).data(Qt::EditRole).value<Parameter>().getProperty()==pProperty)
		{
			setCurrentIndex(index);
			scrollTo(index, PositionAtCenter);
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
