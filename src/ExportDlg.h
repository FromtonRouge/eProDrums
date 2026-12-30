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

#include "Export.h"

#include <QtWidgets/QDialog>

class QCheckBox;
class QTreeWidget;

/**
 * The user chooses the sessions and the results to export.
 */
class ExportDlg : public QDialog
{
	Q_OBJECT

public:
	/// @param settings What is always exported, for the user
	ExportDlg(const Export::List& items, const QString& settings, QWidget* pParent=nullptr);

	/// @return All the items, with the choice of the user
	Export::List getItems() const;

	/// @return true to export also the songs played in YARG in these sessions, see YargExport
	bool isYargSongs() const;

private:
	Export::List	_items;
	QTreeWidget*	_pTree;
	QCheckBox*		_pCheckBoxYarg;
};
