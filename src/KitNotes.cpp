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
#include "KitNotes.h"

#include <algorithm>

namespace
{
	const int PEDAL = 4;			// Controller of the pedal
	const int OPEN_POSITION = 64;	// Under this value the hi-hat is open: 127 is closed
}

KitNotes::KitNotes():_bOpen(false)
{
	set(SAME, Trigger::List(), QMap<int, int>());
}

void KitNotes::set(Mode mode, const Trigger::List& triggers, const QMap<int, int>& custom)
{
	for (int i=0; i<128; ++i)
	{
		_closed[size_t(i)] = _open[size_t(i)] = _playing[size_t(i)] = i;
	}
	if (mode==GENERAL_MIDI)
	{
		for (const Trigger& trigger : triggers)
		{
			for (size_t i=0; i<trigger.inputNotes.size(); ++i)
			{
				const DrumNote& note = trigger.inputNotes.at(i);
				const int index = note.midiNote;
				if (index>=0 && index<128 && getGeneralMidi(trigger, note.hitZone, false)>=0)
				{
					_closed[size_t(index)] = getGeneralMidi(trigger, note.hitZone, false);
					_open[size_t(index)] = getGeneralMidi(trigger, note.hitZone, true);
				}
			}
		}
	}
	else if (mode==CUSTOM)
	{
		for (auto it=custom.begin(); it!=custom.end(); ++it)
		{
			if (it.key()>=0 && it.key()<128)
			{
				_closed[size_t(it.key())] = _open[size_t(it.key())] = std::clamp(it.value(), 0, 127);
			}
		}
	}
}

int KitNotes::convert(int status, int data1, int data2)
{
	const int type = status&0xF0;
	const size_t note = size_t(data1&0x7F);
	if (type==0xB0 && data1==PEDAL)
	{
		_bOpen = data2<OPEN_POSITION;
	}
	if (type==0x90 && data2>0)
	{
		_playing[note] = _bOpen ? _open[note] : _closed[note];
	}
	return type==0x90 || type==0x80 || type==0xA0 ? _playing[note] : data1;
}

int KitNotes::getGeneralMidi(const Trigger& trigger, int zone, bool bOpen)
{
	const DrumSound::Type sound = DrumSound::get(trigger.element, DrumNote::HitZone(zone));
	switch (trigger.element)
	{
	case Trigger::SNARE: return sound==DrumSound::CROSS_STICK ? 37 : sound==DrumSound::RIMSHOT || sound==DrumSound::RIM ? 40 : 38;
	case Trigger::TOM: return trigger.padType==Pad::TOM1 ? 48 : trigger.padType==Pad::TOM2 ? 45 : 43;
	case Trigger::HIHAT: return bOpen ? 46 : 42;
	case Trigger::HIHAT_PEDAL: return 44;
	case Trigger::CRASH: return trigger.padType==Pad::RIGHT_CRASH || trigger.padType==Pad::RIGHT_CHAMELEON_CRASH ? 57 : 49;
	case Trigger::SPLASH: return 55;
	case Trigger::CHINA: return 52;
	case Trigger::RIDE: return sound==DrumSound::BELL ? 53 : sound==DrumSound::EDGE ? 59 : 51;
	case Trigger::BASS_DRUM: return 36;
	default: return -1;
	}
}
