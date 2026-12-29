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

class QCheckBox;
class QComboBox;
class QLabel;
class QLineEdit;
class QPushButton;
class QSpinBox;
class Songs;

/**
 * To make a song for YARG with the patterns that the user misses.
 */
class TrainingSongDlg : public QDialog
{
	Q_OBJECT

public:
	TrainingSongDlg(Songs* pSongs, QWidget* pParent);

private:
	enum Sounds
	{
		SOUNDS_YARG,
		SOUNDS_SIMPLE,
		SOUNDS_USER
	};

	void updateWidgets();
	void create();

private:
	Songs*			_pSongs;
	QLineEdit*		_pEditTitle;
	QSpinBox*		_pSpinTempo;
	QCheckBox*		_pCheckPatterns;
	QSpinBox*		_pSpinFills;
	QComboBox*		_pComboSounds;
	QLineEdit*		_pEditSounds;
	QPushButton*	_pButtonSounds;
	QLineEdit*		_pEditDirectory;
	QLabel*			_pLabelState;
	QPushButton*	_pButtonCreate;
	QPushButton*	_pButtonOpen;
	QString			_directory;		///< Of the last song
};
