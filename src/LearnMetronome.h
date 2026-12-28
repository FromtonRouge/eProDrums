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

#include "Metronome.h"

/**
 * Metronome borrowed by a window that learns some settings or by an exercise: its tempo and its state are restored at the end.
 */
class LearnMetronome
{
public:
	static const int BEAT_COUNT = 4; ///< Beats of a measure

	explicit LearnMetronome(Metronome* pMetronome);
	~LearnMetronome() {restore();}

	/// Starts a new measure: a loud click on each beat, and a soft one between two beats (MidiSession::BEAT_WEAK)
	void start(double bpm);

	/// Starts the first measure
	/// @param borrower See Metronome::lend(): the settings that the user changes meanwhile can be used at once
	void start(const Metronome::Borrower& borrower);

	/// Used at once if it is playing
	void setTempo(double bpm);

	/// Time in ms between the last click of a count and the moment when the hits are used: the first one can be a bit early
	int getHalfBeat() const;
	void restore();
	bool isUsed() const {return _bUsed;}

private:
	Metronome*	_pMetronome;
	bool		_bPreviousRunning;
	bool		_bPreviousClock;
	bool		_bUsed;	///< It must be restored
};
