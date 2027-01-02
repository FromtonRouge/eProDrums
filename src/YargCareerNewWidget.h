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

#include "YargCareers.h"

#include <QtWidgets/QWidget>

class QButtonGroup;
class QComboBox;
class QHBoxLayout;
class QLabel;
class QPushButton;
class QRadioButton;
class QVBoxLayout;
class Songs;

/**
 * What a new career for YARG is made with: all the songs, the years, a style, an artist or a setlist.
 */
class YargCareerNewWidget : public QWidget
{
	Q_OBJECT

signals:
	void signalAccepted();
	void signalCancelled();

public:
	YargCareerNewWidget(Songs* pSongs, QWidget* pParent);

	/// Before it is displayed: the styles, the artists and the setlists
	void updateChoices();

	YargTheme getTheme() const;

protected:
	bool eventFilter(QObject* pObject, QEvent* pEvent) override;

private:
	/// @param kind See YargTheme. @return Line for its settings
	QHBoxLayout* addCard(QVBoxLayout* pLayout, int kind, const QString& name, const QString& text);
	QComboBox* addCombo(QHBoxLayout* pLayout, int kind, const char* szName, const QString& text);
	void updateYears();

private:
	Songs*					_pSongs;
	QButtonGroup*			_pKinds;
	QComboBox*				_pComboFirst;
	QComboBox*				_pComboLast;
	QLabel*					_pLabelYears;
	QComboBox*				_pComboStyle;
	QComboBox*				_pComboArtist;
	QComboBox*				_pComboSetlist;
	QPushButton*			_pButtonCreate;
	std::map<int, int>		_years;		///< Possible songs for each year
};
