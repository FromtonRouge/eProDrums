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

#include <QtCore/QObject>
#include <QtCore/QTimer>

class QProcess;

/**
 * The screen stays on while a score is played: behind a drum kit, nobody touches the mouse or the keyboard.
 */
class ScreenAwake : public QObject
{
public:
	explicit ScreenAwake(QObject* pParent=nullptr);
	virtual ~ScreenAwake();

	void setActive(bool state);
	bool isActive() const {return _bActive;}

private:
	static void restartDelay();	///< As if the user had moved the mouse

	bool		_bActive;
	QTimer		_timer;		///< Linux: the delay of the screen saver begins again
	QProcess*	_pProcess;	///< macOS: the screen stays on as long as it runs
};
