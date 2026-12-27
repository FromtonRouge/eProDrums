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

#include "ParamItemProxyModel.h"

ParamItemProxyModel::ParamItemProxyModel(QObject* pParent)
	: QSortFilterProxyModel(pParent)
	, _padSettingsType(0)
{
}

bool ParamItemProxyModel::filterAcceptsRow(int sourceRow, const QModelIndex & sourceParent) const
{
	if (sourceParent.isValid())
	{
		return true;
	}

	// The groups are created in this order, see MainWindow::onSlotChanged()
	const int FIRST_CRASH(7);
	const int FIRST_FOOT_CANCEL(11);
	const int FIRST_FLAM(14);
	const int ghostNotes = sourceModel()->rowCount(sourceParent)-1;
	switch (_padSettingsType)
	{
	case TYPE_HIHAT:		return sourceRow<FIRST_CRASH;
	case TYPE_CRASHES:		return sourceRow>=FIRST_CRASH && sourceRow<FIRST_FOOT_CANCEL;
	case TYPE_FOOT_CANCEL:	return sourceRow>=FIRST_FOOT_CANCEL && sourceRow<FIRST_FLAM;
	case TYPE_FLAMS:		return sourceRow>=FIRST_FLAM && sourceRow<ghostNotes;
	case TYPE_GHOST_NOTES:	return sourceRow==ghostNotes;
	default:				return true;
	}
}
