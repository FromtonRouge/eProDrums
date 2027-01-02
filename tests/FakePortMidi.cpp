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

#include "FakePortMidi.h"

#include <portmidi.h>

std::deque<FakePortMidi::Message> FakePortMidi::input;
std::deque<FakePortMidi::Message> FakePortMidi::clockInput;
int FakePortMidi::openedCount = 0;
std::vector<FakePortMidi::Message> FakePortMidi::output;
int FakePortMidi::now = 0;

static PmDeviceInfo createDevice(const char* name, int input, int output)
{
	PmDeviceInfo info = PmDeviceInfo();
	info.structVersion = 1;
	info.interf = "fake";
	info.name = const_cast<char*>(name);
	info.input = input;
	info.output = output;
	return info;
}

static PmDeviceInfo devices[] = {createDevice("in", 1, 0), createDevice("out", 0, 1), createDevice("clock", 1, 0)};

struct Stream
{
	std::deque<FakePortMidi::Message>* pMessages;
	int32_t filters;
	PmTimeProcPtr getTime;
	bool bOpened;
};
static Stream streams[] = {{&FakePortMidi::input}, {nullptr}, {&FakePortMidi::clockInput}};

static PmError open(PortMidiStream** ppStream, PmDeviceID id, PmTimeProcPtr getTime)
{
	if (streams[id].bOpened) // Same rule as the real library
	{
		return pmInvalidDeviceId;
	}
	streams[id].filters = 0;
	streams[id].getTime = getTime;
	streams[id].bOpened = true;
	*ppStream = &streams[id];
	++FakePortMidi::openedCount;
	return pmNoError;
}

/// Removes the filtered messages
static bool hasMessage(Stream& rStream)
{
	std::deque<FakePortMidi::Message>& rMessages = *rStream.pMessages;
	while (!rMessages.empty() && rMessages.front().status>=0xF0 && (rStream.filters & (1<<(rMessages.front().status & 0x0F))))
	{
		rMessages.pop_front();
	}
	return !rMessages.empty();
}

void FakePortMidi::setDeviceNames(const char* inputName, const char* outputName)
{
	devices[0].name = const_cast<char*>(inputName);
	devices[1].name = const_cast<char*>(outputName);
}

extern "C"
{

PmError Pm_Initialize(void) {return pmNoError;}
PmError Pm_Terminate(void) {return pmNoError;}
int Pm_CountDevices(void) {return 3;}
const PmDeviceInfo* Pm_GetDeviceInfo(PmDeviceID id) {return id>=0 && id<3?&devices[id]:nullptr;}
const char* Pm_GetErrorText(PmError) {return "";}
PmError Pm_SetFilter(PortMidiStream* pStream, int32_t filters) {static_cast<Stream*>(pStream)->filters = filters; return pmNoError;}

PmError Pm_Close(PortMidiStream* pStream)
{
	static_cast<Stream*>(pStream)->bOpened = false;
	--FakePortMidi::openedCount;
	return pmNoError;
}

PmError Pm_OpenInput(PortMidiStream** ppStream, PmDeviceID id, void*, int32_t, PmTimeProcPtr getTime, void*)
{
	return open(ppStream, id, getTime);
}

PmError Pm_OpenOutput(PortMidiStream** ppStream, PmDeviceID id, void*, int32_t, PmTimeProcPtr getTime, void*, int32_t)
{
	return open(ppStream, id, getTime);
}

PmError Pm_Poll(PortMidiStream* pStream) {return hasMessage(*static_cast<Stream*>(pStream))?pmGotData:pmNoData;}

int Pm_Read(PortMidiStream* pStream, PmEvent* pBuffer, int32_t length)
{
	Stream& rStream = *static_cast<Stream*>(pStream);
	int count = 0;
	while (count<length && hasMessage(rStream))
	{
		const FakePortMidi::Message& message = rStream.pMessages->front();
		pBuffer[count].message = Pm_Message(message.status, message.data1, message.data2);
		pBuffer[count].timestamp = rStream.getTime?rStream.getTime(nullptr)-message.time:0;
		rStream.pMessages->pop_front();
		++count;
	}
	return count;
}

PmError Pm_WriteShort(PortMidiStream*, PmTimestamp, PmMessage message)
{
	FakePortMidi::output.push_back(FakePortMidi::Message{FakePortMidi::now, int(Pm_MessageStatus(message)), int(Pm_MessageData1(message)), int(Pm_MessageData2(message))});
	return pmNoError;
}

}
