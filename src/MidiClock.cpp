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
#include "MidiClock.h"

#include <algorithm>
#include <cmath>

static const double TIMEOUT = 300e6;	// The slowest clock (30 bpm) sends a tick every 83 ms
static const size_t MAX_TICKS = 97;		// To display the tempo: 4 quarter notes
static const size_t USED_TICKS = 24;	// To compute the next times: a tempo change must be followed quickly

MidiClock::MidiClock():
	_length(0),
	_previousLength(0),
	_lastTime(0),
	_receptionTime(-1),
	_errorCount(0),
	_bRunning(false),
	_bWaitingTick(false),
	_nextPosition(0),
	_startPosition(0),
	_startCount(0)
{
}

void MidiClock::process(int status, int data1, int data2, long long time)
{
	switch (status)
	{
	case TICK:
		addTick(double(time));
		if (_bRunning)
		{
			_bWaitingTick = false;
			++_nextPosition;
		}
		break;
	case START:
		_nextPosition = 0;
		begin();
		break;
	case CONTINUE:
		begin();
		break;
	case STOP:
		_bRunning = false;
		break;
	case SONG_POSITION:
		_nextPosition = (data1 | data2<<7)*TICKS_PER_QUARTER/4; // In sixteenth notes
		if (_bRunning)
		{
			begin(); // For example a loop
		}
		break;
	}
}

void MidiClock::begin()
{
	_bRunning = true;
	_bWaitingTick = true;
	_startPosition = _nextPosition;
	++_startCount;

	// The new ticks are not always regular with the previous ones
	_previousLength = _length;
	_ticks.clear();
	_errorCount = 0;
}

void MidiClock::addTick(double time)
{
	const double MAX_ERROR = 6e6;
	const int MAX_ERROR_COUNT = 3;
	const size_t KEPT_TICKS = 4;

	if (!_ticks.empty() && time-_ticks.back()>TIMEOUT)
	{
		_ticks.clear();
		_length = 0;
		_previousLength = 0;
		_errorCount = 0;
	}

	if (!_ticks.empty() && _length>0)
	{
		const double error = time-(_lastTime+_length);
		if (std::abs(error)<=MAX_ERROR)
		{
			_errorCount = 0;
		}
		else
		{
			_errorCount = error>0 ? std::max(0, _errorCount)+1 : std::min(0, _errorCount)-1;
		}
	}

	_receptionTime = time;
	_ticks.push_back(time);
	if (_ticks.size()>MAX_TICKS)
	{
		_ticks.pop_front();
	}
	if (std::abs(_errorCount)>=MAX_ERROR_COUNT)
	{
		// New tempo: forget the old one
		_ticks.erase(_ticks.begin(), _ticks.end()-std::min(_ticks.size(), KEPT_TICKS));
		_previousLength = 0;
		_errorCount = 0;
	}
	computeSpeed();
}

void MidiClock::computeSpeed()
{
	const size_t ENOUGH_TICKS = 12;

	const size_t count = std::min(_ticks.size(), USED_TICKS);
	const size_t first = _ticks.size()-count;
	const double origin = _ticks.back(); // The times are too big to be squared
	double averageIndex = double(count-1)/2;
	double averageTime = 0;
	for (size_t i=0; i<count; ++i)
	{
		averageTime += (_ticks[first+i]-origin)/count;
	}

	if (_previousLength>0 && count<ENOUGH_TICKS)
	{
		_length = _previousLength;
	}
	else if (count>1)
	{
		// Straight line closest to all the ticks
		double product = 0;
		double square = 0;
		for (size_t i=0; i<count; ++i)
		{
			product += (i-averageIndex)*(_ticks[first+i]-origin-averageTime);
			square += (i-averageIndex)*(i-averageIndex);
		}
		_length = product/square;
	}
	else
	{
		_length = 0;
	}
	_lastTime = origin+averageTime+(count-1-averageIndex)*_length;
}

bool MidiClock::isReceiving(long long now) const
{
	return _receptionTime>=0 && double(now)-_receptionTime<=TIMEOUT;
}

double MidiClock::getTempo() const
{
	if (_ticks.size()<4)
	{
		return _length>0 ? 60e9/(_length*TICKS_PER_QUARTER) : 0;
	}
	const double length = _ticks.size()>=USED_TICKS ? (_ticks.back()-_ticks.front())/(_ticks.size()-1) : _length;
	return length>0 ? 60e9/(length*TICKS_PER_QUARTER) : 0;
}

bool MidiClock::getTime(double position, long long& rTime) const
{
	if (!_bRunning || _bWaitingTick || _length<=0)
	{
		return false;
	}
	rTime = static_cast<long long>(_lastTime+(position-(_nextPosition-1))*_length);
	return true;
}
