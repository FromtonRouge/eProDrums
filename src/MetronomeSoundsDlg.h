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

#include "MetronomeSounds.h"

#include <QtWidgets/QDialog>

class QComboBox;
class QLabel;
class QLineEdit;
class QPushButton;
class QSpinBox;

/**
 * Sounds of the letters of the pattern. The changes are heard at once.
 */
class MetronomeSoundsDlg : public QDialog
{
	Q_OBJECT

signals:
	void signalChanged(const MetronomeSounds&);

public:
	MetronomeSoundsDlg(const MetronomeSounds& sounds, QWidget* pParent);

	/// The wheel never changes a value
	virtual bool eventFilter(QObject* pObject, QEvent* pEvent);

	/// @param path Empty to use the frequency
	void setFile(int sound, const QString& path);

private:
	void updateControls();
	void onChanged();
	void browse(int sound);

private:
	struct Row
	{
		QSpinBox*		pGain;
		QSpinBox*		pFrequency;
		QLineEdit*		pFile;
		QPushButton*	pRemove;
	};

	MetronomeSounds	_sounds;
	Row				_rows[MetronomeSounds::COUNT];
	QComboBox*		_pComboBoxShape;
	QSpinBox*		_pSpinBoxLength;
	QLabel*			_pLabelError;
	bool			_bUpdating;
};
