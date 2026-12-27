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

#include <portmidi.h>

#include <QtCore/QObject>
#include <QtCore/QString>
#include <QtCore/QTimer>

/**
 * Reads the clock of a midi device that is not the drum kit.
 */
class MidiClockInput : public QObject
{
	Q_OBJECT

signals:
	/// @param time Reception in nanoseconds (std::chrono::steady_clock)
	void signalClock(int status, int data1, int data2, qint64 time);

public:
	MidiClockInput(QObject* pParent=NULL);
	virtual ~MidiClockInput();

	/// @return Error message, empty if the device is opened
	QString open(const QString& deviceName);
	bool isOpened() const {return _pStream!=NULL;}
	const QString& getDeviceName() const {return _deviceName;}

public slots:
	void close();

private slots:
	void poll();

private:
	PmStream*	_pStream;
	QString		_deviceName;
	QTimer		_pollTimer;
};
