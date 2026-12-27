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

#include "GlobalShortcuts.h"

#include <QtCore/QCoreApplication>

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>

/**
 * @return Windows key code, 0 if the key can't be used
 */
static UINT getVirtualKey(Qt::Key key)
{
	if ((key>=Qt::Key_A && key<=Qt::Key_Z) || (key>=Qt::Key_0 && key<=Qt::Key_9))
	{
		return key; // Same codes
	}
	if (key>=Qt::Key_F1 && key<=Qt::Key_F24)
	{
		return VK_F1+(key-Qt::Key_F1);
	}

	switch (key)
	{
	case Qt::Key_PageUp:	return VK_PRIOR;
	case Qt::Key_PageDown:	return VK_NEXT;
	case Qt::Key_Home:		return VK_HOME;
	case Qt::Key_End:		return VK_END;
	case Qt::Key_Insert:	return VK_INSERT;
	case Qt::Key_Delete:	return VK_DELETE;
	case Qt::Key_Left:		return VK_LEFT;
	case Qt::Key_Right:		return VK_RIGHT;
	case Qt::Key_Up:		return VK_UP;
	case Qt::Key_Down:		return VK_DOWN;
	case Qt::Key_Space:		return VK_SPACE;
	default:				return 0;
	}
}
#endif

GlobalShortcuts::GlobalShortcuts(QObject* pParent): QObject(pParent)
{
	QCoreApplication::instance()->installNativeEventFilter(this);
}

GlobalShortcuts::~GlobalShortcuts()
{
	while (!_shortcuts.empty())
	{
		unregister(_shortcuts.begin()->first);
	}
	if (QCoreApplication::instance())
	{
		QCoreApplication::instance()->removeNativeEventFilter(this);
	}
}

void GlobalShortcuts::unregister(int id)
{
#ifdef _WIN32
	UnregisterHotKey(NULL, id);
#endif
	_shortcuts.erase(id);
}

QString GlobalShortcuts::setShortcut(int id, const QKeySequence& shortcut)
{
	const std::map<int, QKeySequence>::const_iterator it = _shortcuts.find(id);
	if (it!=_shortcuts.end())
	{
		if (it->second==shortcut)
		{
			return QString();
		}
		unregister(id);
	}

	if (shortcut.isEmpty())
	{
		return QString();
	}

#ifdef _WIN32
	const Qt::KeyboardModifiers modifiers = shortcut[0].keyboardModifiers();
	const UINT virtualKey = getVirtualKey(shortcut[0].key());
	if (!virtualKey)
	{
		return tr("This key can't be used, choose a letter, a digit, a function key or an arrow for example");
	}

	// The shortcut is taken from all the other applications
	const bool bFunctionKey = virtualKey>=VK_F1 && virtualKey<=VK_F24;
	if (!bFunctionKey && !(modifiers & (Qt::ControlModifier|Qt::AltModifier)))
	{
		return tr("Add Ctrl or Alt, otherwise this key would not work anymore in the other applications");
	}

	const UINT flags = MOD_NOREPEAT
		| (modifiers & Qt::ControlModifier ? MOD_CONTROL : 0)
		| (modifiers & Qt::AltModifier ? MOD_ALT : 0)
		| (modifiers & Qt::ShiftModifier ? MOD_SHIFT : 0);
	if (!RegisterHotKey(NULL, id, flags, virtualKey))
	{
		return tr("This shortcut is already used by another application");
	}
	_shortcuts[id] = shortcut;
	return QString();
#else
	return tr("Not available on this system");
#endif
}

bool GlobalShortcuts::nativeEventFilter(const QByteArray&, void* pMessage, qintptr*)
{
#ifdef _WIN32
	const MSG* pMsg = static_cast<const MSG*>(pMessage);
	if (pMsg->message==WM_HOTKEY && _shortcuts.count(static_cast<int>(pMsg->wParam)))
	{
		emit activated(static_cast<int>(pMsg->wParam));
		return true;
	}
#else
	Q_UNUSED(pMessage);
#endif
	return false;
}
