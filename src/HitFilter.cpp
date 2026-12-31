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

#include "HitFilter.h"

#include <algorithm>

HitFilter::HitFilter()
{
}

void HitFilter::setTriggers(const Trigger::List& triggers)
{
	_triggers = triggers;
	_states.assign(_triggers.size(), State());

	_triggerOfNote.clear();
	for (size_t i=0; i<_triggers.size(); ++i)
	{
		const DrumNotes& notes = _triggers[i].inputNotes;
		for (size_t j=0; j<notes.size(); ++j)
		{
			// If several triggers have the same note the first one wins (insert does nothing if the key exists)
			_triggerOfNote.insert(std::make_pair(notes.at(j).midiNote, static_cast<int>(i)));
		}
	}
}

Pad::Type HitFilter::getPadType(int note) const
{
	const std::map<int, int>::const_iterator it = _triggerOfNote.find(note);
	return it==_triggerOfNote.end()?Pad::UNKNOWN:_triggers[it->second].padType;
}

std::pair<const Trigger*, DrumSound::Type> HitFilter::getSound(int note) const
{
	const std::map<int, int>::const_iterator it = _triggerOfNote.find(note);
	if (it==_triggerOfNote.end())
	{
		return std::pair<const Trigger*, DrumSound::Type>(NULL, DrumSound::NORMAL);
	}
	const Trigger& trigger = _triggers[it->second];
	return std::make_pair(&trigger, DrumSound::get(trigger.element, trigger.inputNotes.findMidiNote(note)->hitZone));
}

void HitFilter::reset()
{
	_states.assign(_triggers.size(), State());
	_noteCounts.clear();
}

/**
 * All the recent hits are tested, not only the last one: a soft hit must not remove the protection of the strong hit before it.
 */
float HitFilter::getRetrigThreshold(const Trigger& trigger, State& rState, int time)
{
	const int window = trigger.retrigWindow;
	while (!rState.recent.empty() && time-rState.recent.front().time>=window)
	{
		rState.recent.pop_front();
	}

	float threshold = 0.f;
	for (const KeptHit& hit : rState.recent)
	{
		const float remaining = 1.f - float(time-hit.time)/window;
		threshold = std::max(threshold, hit.velocity*(trigger.retrigLevel/100.f)*remaining);
	}
	return threshold;
}

HitFilter::Hit HitFilter::onNoteOn(int channel, int note, int velocity, int time)
{
	Hit hit;
	const std::map<int, int>::const_iterator it = _triggerOfNote.find(note);
	if (it!=_triggerOfNote.end())
	{
		hit.trigger = it->second;
		const Trigger& trigger = _triggers[hit.trigger];
		State& rState = _states[hit.trigger];

		if (rState.bHasLast)
		{
			hit.interval = time-rState.last.time;
			hit.level = rState.last.velocity?(100*velocity+rState.last.velocity/2)/rState.last.velocity:-1;
		}

		if (velocity<trigger.minimumVelocity) // First: it does not protect the next hit, which can be the real one
		{
			hit.result = IGNORED_MINIMUM_VELOCITY;
		}
		else if (rState.bHasLast && hit.interval<trigger.maskTime)
		{
			hit.result = IGNORED_MASK_TIME;
		}
		else if (velocity<getRetrigThreshold(trigger, rState, time))
		{
			hit.result = IGNORED_RETRIG;
		}
		else
		{
			rState.bHasLast = true;
			rState.last.time = time;
			rState.last.velocity = velocity;
			if (trigger.retrigLevel>0 && trigger.retrigWindow>0)
			{
				rState.recent.push_back(rState.last);
			}
		}
	}

	NoteCount& rCount = _noteCounts[std::make_pair(channel, note)];
	++(hit.result==KEPT?rCount.kept:rCount.ignored);
	return hit;
}

bool HitFilter::onNoteOff(int channel, int note)
{
	const NoteCounts::iterator it = _noteCounts.find(std::make_pair(channel, note));
	if (it==_noteCounts.end())
	{
		return true;
	}

	// The kept hits first: a note must never stay on
	NoteCount& rCount = it->second;
	if (rCount.kept>0)
	{
		--rCount.kept;
		return true;
	}

	if (rCount.ignored>0)
	{
		--rCount.ignored;
		return false;
	}
	return true;
}
