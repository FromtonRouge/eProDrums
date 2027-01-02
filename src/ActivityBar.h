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
#pragma once

#include <QtWidgets/QWidget>

#include <vector>

class QMenuBar;
class QPushButton;

/**
 * What the user does now: one button for each display of the main window, see MainWindow::selectActivity().
 * At the right of the menus. When there is no room for the names, only the active one keeps its name.
 */
class ActivityBar : public QWidget
{
	Q_OBJECT

public:
	enum Type
	{
		DRUM_KIT,
		PRACTICE,
		YARG,
		REHEARSAL,
		EVERYTHING,	///< All the panels, as before the other displays
		TYPE_COUNT
	};

	/// @param pMenuBar Where it is placed, null if the bar is somewhere else
	explicit ActivityBar(QMenuBar* pMenuBar, QWidget* pParent = nullptr);

	/// Name in the settings and for the assistants
	static QString getKey(Type type);

	/// @return TYPE_COUNT if it does not exist
	static Type findKey(const QString& key);

	void setActivity(Type type);

	bool eventFilter(QObject* pObject, QEvent* pEvent) override;

signals:
	void signalActivity(int type);

private:
	void updateNames();

private:
	QMenuBar*					_pMenuBar;
	std::vector<QPushButton*>	_buttons;	///< By type
};
