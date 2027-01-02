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
#include "ScreenAwake.h"

#include <QtCore/QCoreApplication>
#include <QtCore/QProcess>
#include <QtCore/QStandardPaths>

#if defined(Q_OS_WIN)
#include <qt_windows.h>
#endif

ScreenAwake::ScreenAwake(QObject* pParent): QObject(pParent),
	_bActive(false),
	_pProcess(nullptr)
{
#if defined(Q_OS_LINUX)
	_timer.setInterval(30000);
	connect(&_timer, &QTimer::timeout, this, &ScreenAwake::restartDelay);
#endif
}

ScreenAwake::~ScreenAwake()
{
	setActive(false);
}

void ScreenAwake::restartDelay()
{
#if defined(Q_OS_WIN)
	SetThreadExecutionState(ES_DISPLAY_REQUIRED|ES_SYSTEM_REQUIRED);
#elif defined(Q_OS_MACOS)
	QProcess::startDetached("/usr/bin/caffeinate", {"-u", "-t", "1"});
#else
	const QString program = QStandardPaths::findExecutable("xdg-screensaver");
	if (!program.isEmpty())
	{
		QProcess::startDetached(program, {"reset"});
	}
#endif
}

void ScreenAwake::setActive(bool state)
{
	if (state==_bActive)
	{
		return;
	}
	_bActive = state;
#if defined(Q_OS_WIN)
	SetThreadExecutionState(state ? ES_CONTINUOUS|ES_DISPLAY_REQUIRED|ES_SYSTEM_REQUIRED : ES_CONTINUOUS);
#elif defined(Q_OS_MACOS)
	if (state)
	{
		_pProcess = new QProcess(this);
		_pProcess->start("/usr/bin/caffeinate", {"-d", "-w", QString::number(QCoreApplication::applicationPid())}); // It also ends with eProDrums
	}
	else
	{
		_pProcess->kill();
		_pProcess->waitForFinished(1000);
		delete _pProcess;
		_pProcess = nullptr;
	}
#else
	if (state)
	{
		_timer.start();
	}
	else
	{
		_timer.stop();
	}
#endif
	restartDelay(); // At the end, the user has not touched the mouse for a long time: the screen must not go off with the last note
}
