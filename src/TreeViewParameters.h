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

#pragma once

#include "AnyProperty.h"

#include <QtWidgets/QTreeView>

#include <vector>

class TreeNode;
class QUndoStack;

/**
 * TreeView displaying parameters.
 */
class TreeViewParameters : public QTreeView
{
	Q_OBJECT

signals:
	/// In any column
	void signalLearn(const AnyProperty::Ptr& pProperty);

public:
	TreeViewParameters(QWidget* pParent);

	/**
	 * To be called after setModel(). In a wide tab, the groups are shared between this tree and other ones, which are beside it.
	 * @return The other trees, hidden
	 */
	const std::vector<TreeViewParameters*>& createColumns(int count);

	/// @param count 1: everything is in this tree
	void setColumnCount(int count);

	/**
	 * Keep an editor opened on each value, and hide the settings of the disabled groups.
	 * Must be called when the rows change: the editors are deleted with the rows.
	 */
	void openEditors();

	/**
	 * Select the parameter or the group having this property, and give the focus to its tree.
	 * @return false if it is not displayed
	 */
	bool selectProperty(const AnyProperty::Ptr& pProperty, const QModelIndex& parent=QModelIndex());

	/// The settings of a group are displayed when it is enabled
	virtual void dataChanged(const QModelIndex& topLeft, const QModelIndex& bottomRight, const QList<int>& roles=QList<int>()) override;

private:
	void openEditors(const QModelIndex& parent);

	/// The groups from first to last-1 are in this tree
	void showGroups(int first, int last);
	static int countRows(const QAbstractItemModel& model, const QModelIndex& parent);

	/// @param valueIndex Second column of a group
	void updateExpanded(const QModelIndex& valueIndex);

private:
	std::vector<TreeViewParameters*>	_columns;		///< The other ones
	int									_columnCount;	///< With this one
};
