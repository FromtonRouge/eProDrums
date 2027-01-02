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

#include "KitNotes.h"

#include <QtWidgets/QDialog>

class QButtonGroup;
class QTableWidget;
class SoundProgram;

/**
 * Notes sent to the plugin, and when it is heard. Everything is used at once: the user hits a pad to hear it.
 */
class PluginDlg : public QDialog
{
	Q_OBJECT

public:
	PluginDlg(SoundProgram* pProgram, QWidget* pParent=nullptr);

private:
	void fillTable();

	/// The other notes are kept, also the ones of another drum kit
	void save(int note, int sent);

private:
	SoundProgram*	_pProgram;
	QButtonGroup*	_pModes;
	QTableWidget*	_pTable;
};
