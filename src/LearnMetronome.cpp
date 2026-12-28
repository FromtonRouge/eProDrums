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
#include "LearnMetronome.h"

namespace
{
	RhythmProgram getProgram(Rhythm rhythm, const Rhythm& userRhythm)
	{
		rhythm.volume = userRhythm.volume;
		return RhythmProgram(rhythm);
	}
}

LearnMetronome::LearnMetronome(Metronome* pMetronome):
	_pMetronome(pMetronome),
	_bPreviousRunning(false),
	_bPreviousClock(false),
	_bUsed(false)
{
}

void LearnMetronome::start(double bpm)
{
	Rhythm rhythm; // 4/4, without silent measures
	rhythm.bpm = bpm;
	rhythm.beatCount = BEAT_COUNT;
	rhythm.pattern = "(AC)(BC)(BC)(BC)"; // A soft click between two beats
	start([rhythm](const Rhythm& userRhythm) {return getProgram(rhythm, userRhythm);});
}

void LearnMetronome::start(const Metronome::Borrower& borrower)
{
	if (!_bUsed)
	{
		_bUsed = true;
		_bPreviousRunning = _pMetronome->isRunning();
		_bPreviousClock = _pMetronome->isClockMode();
	}

	_pMetronome->setClockMode(false);
	_pMetronome->setRunning(false);
	_pMetronome->lend(borrower);
	_pMetronome->setRunning(true);
}

void LearnMetronome::setTempo(double bpm)
{
	if (_bUsed && _pMetronome->isRunning())
	{
		Rhythm rhythm = _pMetronome->getRhythm();
		rhythm.bpm = bpm;
		_pMetronome->lend([rhythm](const Rhythm& userRhythm) {return getProgram(rhythm, userRhythm);});
	}
}

int LearnMetronome::getHalfBeat() const
{
	return int(500*_pMetronome->getRhythm().getBeatLength());
}

void LearnMetronome::restore()
{
	if (_bUsed)
	{
		_bUsed = false;
		_pMetronome->setRunning(false);
		_pMetronome->takeBack();
		_pMetronome->setClockMode(_bPreviousClock);
		if (!_bPreviousClock) // Otherwise the other device starts it
		{
			_pMetronome->setRunning(_bPreviousRunning);
		}
	}
}
