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

#include <QtCore/QAbstractNativeEventFilter>
#include <QtCore/QObject>
#include <QtGui/QKeySequence>

#include <map>

/**
 * Keyboard shortcuts which also work when another application (the game) has the focus. Windows only.
 */
class GlobalShortcuts : public QObject, public QAbstractNativeEventFilter
{
	Q_OBJECT

signals:
	void activated(int id);

public:
	GlobalShortcuts(QObject* pParent=NULL);
	virtual ~GlobalShortcuts();

	/**
	 * Replace the shortcut of an id.
	 * @param shortcut Empty to disable it
	 * @return error message, empty if there is no error
	 */
	QString setShortcut(int id, const QKeySequence& shortcut);

	virtual bool nativeEventFilter(const QByteArray& eventType, void* pMessage, qintptr* pResult);

private:
	void unregister(int id);

private:
	std::map<int, QKeySequence> _shortcuts;	///< Registered shortcuts
};
