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

class QComboBox;
class QLabel;
class QPushButton;
class QRadioButton;
class QTableWidget;
class SoundProgram;

/**
 * Sound card, and names of its outputs. Everything is used at once.
 */
class SoundCardDlg : public QDialog
{
	Q_OBJECT

public:
	SoundCardDlg(SoundProgram* pProgram, QWidget* pParent=nullptr);
	~SoundCardDlg() override;

private:
	void updateDevices();
	void updateState();
	void updateOutputs();

private:
	SoundProgram*	_pProgram;
	QRadioButton*	_pRadioWindows;
	QRadioButton*	_pRadioAsio;
	QComboBox*		_pComboBoxDevice;
	QPushButton*	_pButtonPanel;
	QTableWidget*	_pTable;
	QLabel*			_pLabelDelay;
	QLabel*			_pLabelWarning;
};
