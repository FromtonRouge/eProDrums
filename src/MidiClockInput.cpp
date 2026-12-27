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
#include "MidiClockInput.h"
#include "MidiClock.h"
#include "PortMidiLibrary.h"

MidiClockInput::MidiClockInput(QObject* pParent): QObject(pParent),
	_pStream(NULL)
{
	_pollTimer.setTimerType(Qt::PreciseTimer);
	_pollTimer.setInterval(5);
	connect(&_pollTimer, SIGNAL(timeout()), this, SLOT(poll()));
}

MidiClockInput::~MidiClockInput()
{
	close();
}

QString MidiClockInput::open(const QString& deviceName)
{
	close();
	PortMidiLibrary::acquire();

	int id = -1;
	for (int i=0; i<Pm_CountDevices() && id<0; ++i)
	{
		const PmDeviceInfo* pInfo = Pm_GetDeviceInfo(i);
		if (pInfo && pInfo->input && pInfo->name && QString::fromUtf8(pInfo->name)==deviceName)
		{
			id = i;
		}
	}

	const PmError error = id<0 ? pmInvalidDeviceId : Pm_OpenInput(&_pStream, id, NULL, 0, &PortMidiLibrary::getTime, NULL);
	if (error!=pmNoError)
	{
		_pStream = NULL;
		PortMidiLibrary::release();
		return id<0 ? tr("Device not found") : tr("Device already used by another program");
	}

	Pm_SetFilter(_pStream, PM_FILT_ACTIVE|PM_FILT_SYSEX|PM_FILT_RESET);
	_deviceName = deviceName;
	_pollTimer.start();
	return QString();
}

void MidiClockInput::close()
{
	if (_pStream)
	{
		_pollTimer.stop();
		Pm_Close(_pStream);
		_pStream = NULL;
		_deviceName.clear();
		PortMidiLibrary::release();
	}
}

void MidiClockInput::poll()
{
	PmEvent events[32];
	int count = 0;
	while (_pStream && (count = Pm_Read(_pStream, events, 32))>0)
	{
		for (int i=0; i<count; ++i)
		{
			const int status = Pm_MessageStatus(events[i].message);
			if (MidiClock::isClockMessage(status))
			{
				emit signalClock(status, Pm_MessageData1(events[i].message), Pm_MessageData2(events[i].message), PortMidiLibrary::toNanoseconds(events[i].timestamp));
			}
		}
	}
}
