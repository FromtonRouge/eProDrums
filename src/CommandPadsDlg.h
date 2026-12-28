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

#include <QtWidgets/QDialog>

#include <vector>

class Exercises;
class QComboBox;

/**
 * Pads which are used as buttons at the end of an exercise. The changes are used at once.
 */
class CommandPadsDlg : public QDialog
{
	Q_OBJECT

public:
	CommandPadsDlg(Exercises& rExercises, QWidget* pParent);

	/// The wheel never changes a value
	virtual bool eventFilter(QObject* pObject, QEvent* pEvent);

private:
	void updateControls();

private:
	Exercises&				_rExercises;
	std::vector<QComboBox*>	_comboBoxes;	///< By Exercises::DrumCommand
};
