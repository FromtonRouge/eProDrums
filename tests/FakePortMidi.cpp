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

static PmDeviceInfo devices[] = {createDevice("in", 1, 0), createDevice("out", 0, 1)};
static int streams[2];

void FakePortMidi::setDeviceNames(const char* inputName, const char* outputName)
{
	devices[0].name = const_cast<char*>(inputName);
	devices[1].name = const_cast<char*>(outputName);
}

extern "C"
{

PmError Pm_Initialize(void) {return pmNoError;}
PmError Pm_Terminate(void) {return pmNoError;}
int Pm_CountDevices(void) {return 2;}
const PmDeviceInfo* Pm_GetDeviceInfo(PmDeviceID id) {return id>=0 && id<2?&devices[id]:nullptr;}
const char* Pm_GetErrorText(PmError) {return "";}
PmError Pm_SetFilter(PortMidiStream*, int32_t) {return pmNoError;}
PmError Pm_Close(PortMidiStream*) {return pmNoError;}

PmError Pm_OpenInput(PortMidiStream** ppStream, PmDeviceID, void*, int32_t, PmTimeProcPtr, void*)
{
	*ppStream = &streams[0];
	return pmNoError;
}

PmError Pm_OpenOutput(PortMidiStream** ppStream, PmDeviceID, void*, int32_t, PmTimeProcPtr, void*, int32_t)
{
	*ppStream = &streams[1];
	return pmNoError;
}

PmError Pm_Poll(PortMidiStream*) {return FakePortMidi::input.empty()?pmNoData:pmGotData;}

int Pm_Read(PortMidiStream*, PmEvent* pBuffer, int32_t length)
{
	int count = 0;
	while (count<length && !FakePortMidi::input.empty())
	{
		const FakePortMidi::Message& message = FakePortMidi::input.front();
		pBuffer[count].message = Pm_Message(message.status, message.data1, message.data2);
		pBuffer[count].timestamp = 0;
		FakePortMidi::input.pop_front();
		++count;
	}
	return count;
}

PmError Pm_WriteShort(PortMidiStream*, PmTimestamp, PmMessage message)
{
	FakePortMidi::output.push_back(FakePortMidi::Message{FakePortMidi::now, Pm_MessageStatus(message), Pm_MessageData1(message), Pm_MessageData2(message)});
	return pmNoError;
}

}
