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

#include "Icons.h"

#include <QtCore/QObject>
#include <QtCore/QPointer>
#include <QtCore/QTimer>
#include <QtGui/QIcon>

#include <map>
#include <vector>

class QDockWidget;
class QMainWindow;
class QStyle;

/**
 * Icons of the panels of the main window: in their title bar and on their tab. Qt draws only a text there.
 * When there is no room for the names of all the tabs, only the selected one keeps its name: a cut name does not help, several panels begin with an S.
 * The text of a tab never changes, it is only not drawn: Qt, the guides and the tools of the agents find a panel with it.
 */
class DockIcons : public QObject
{
	Q_OBJECT

public:
	typedef std::vector<std::pair<QDockWidget*, Icons::Type>> Docks;

	DockIcons(QMainWindow* pWindow, const Docks& docks);
	~DockIcons() override;

	bool eventFilter(QObject* pObject, QEvent* pEvent) override;

	/// @return True if only the selected tab shows its name
	static bool hasIconsOnly(const QWidget* pTabBar);

	/// @return The icon of a panel, null for another widget. The pointer is only compared
	QIcon getIcon(const void* pDock) const;

	/// The tabs made by Qt since the last time get their icon, if there is room for it
	void updateTabs();

private:
	/// The title bars are drawn with the style of the application, and the icon. @param bNewColors The style is made again
	void updateStyle(bool bNewColors = false);

private:
	QMainWindow*					_pWindow;
	std::map<const void*, QIcon>	_icons;
	std::vector<QPointer<QDockWidget>>	_docks;	///< The window deletes its panels before this object
	QStyle*							_pStyle;
	QString							_styleName;
	QTimer							_timer;		///< The tabs are created by Qt after the events of the layout
	bool							_bNewColors;	///< The theme has changed: the style of the titles is made again
};
