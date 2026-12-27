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
#include "MeasureMuting.h"

MeasureMuter::MeasureMuter():
	_random(std::random_device()()),
	_bFirst(true),
	_bMuted(false),
	_first(0),
	_current(0),
	_mutedCount(0)
{
}

void MeasureMuter::setMuting(const MeasureMuting& muting)
{
	if (!(muting==_muting))
	{
		_muting = muting;
		restart();
	}
}

bool MeasureMuter::isMuted(long long measure)
{
	if (_bFirst || measure<_first)
	{
		_bFirst = false;
		_bMuted = false;
		_first = measure;
		_mutedCount = 0;
	}
	else if (measure!=_current)
	{
		switch (_muting.mode)
		{
		case MeasureMuting::REGULAR:
			_bMuted = (measure-_first)%(_muting.playedCount+_muting.mutedCount)>=_muting.playedCount;
			break;
		case MeasureMuting::RANDOM:
			_bMuted = _mutedCount<MeasureMuting::MAX_RANDOM_MEASURES && std::uniform_int_distribution<int>(1, 100)(_random)<=_muting.percent;
			break;
		default:
			_bMuted = false;
			break;
		}
		_mutedCount = _bMuted ? _mutedCount+1 : 0;
	}
	_current = measure;
	return _bMuted;
}
