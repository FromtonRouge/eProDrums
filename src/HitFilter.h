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

#include "DrumSound.h"

#include <deque>
#include <map>
#include <utility>
#include <vector>

/**
 * Removes the false hits of the triggers (vibrations, double hits, micro hits after a strong hit).
 */
class HitFilter
{
public:
	enum Result
	{
		KEPT=0,
		IGNORED_MINIMUM_VELOCITY,
		IGNORED_MASK_TIME,
		IGNORED_RETRIG
	};

	struct Hit
	{
		Hit(): trigger(-1), result(KEPT), interval(-1), level(-1) {}

		int		trigger;	///< Index of the trigger, -1 if the note is unknown
		Result	result;
		int		interval;	///< Time in ms since the previous kept hit of the trigger, -1 if none
		int		level;		///< Velocity in % of the previous kept hit of the trigger, -1 if none
	};

public:
	HitFilter();

	void setTriggers(const Trigger::List& triggers);

	/**
	 * Forget the previous hits.
	 */
	void reset();

	/**
	 * @return pad played by the trigger of this note, Pad::UNKNOWN if there is no trigger
	 */
	Pad::Type getPadType(int note) const;

	/**
	 * @return sound of this note, see DrumSound. The trigger is NULL if the note is unknown
	 */
	std::pair<const Trigger*, DrumSound::Type> getSound(int note) const;

	Hit onNoteOn(int channel, int note, int velocity, int time);

	/**
	 * @return false if the note off belongs to an ignored hit
	 */
	bool onNoteOff(int channel, int note);

private:
	struct KeptHit
	{
		int time;
		int velocity;
	};

	struct State
	{
		State(): bHasLast(false) {}
		bool				bHasLast;
		KeptHit				last;		///< Last kept hit
		std::deque<KeptHit>	recent;		///< Kept hits still in the retrig window
	};

	struct NoteCount
	{
		NoteCount(): kept(0), ignored(0) {}
		int kept;
		int ignored;
	};

	static float getRetrigThreshold(const Trigger& trigger, State& rState, int time);

private:
	typedef std::map<std::pair<int, int>, NoteCount> NoteCounts;

	Trigger::List		_triggers;
	std::vector<State>	_states;
	std::map<int, int>	_triggerOfNote;
	NoteCounts			_noteCounts;		///< Hits waiting for their note off, by channel and note
};
