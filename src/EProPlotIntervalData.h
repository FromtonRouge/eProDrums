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

#include "TimeIndex.h"

#include <qwt_series_data.h>

#include <vector>

class EProPlotIntervalData : public QwtSeriesData<QwtIntervalSample>
{
public:
	typedef std::vector<QwtIntervalSample> Data;

public:
	EProPlotIntervalData();
	virtual ~EProPlotIntervalData();

	void add(const QwtIntervalSample& interval);
	void increaseAllIntervallsOnTheRight(double width);
	void increaseAllIntervallsOnTheLeft(double width);
	void changeAllValues(double value);

	void clear();

	virtual size_t size() const {return _data.size();}
	virtual QwtIntervalSample sample(size_t i) const {return _data[i];}
	virtual QRectF boundingRect() const;

	/// Only if the times are the values of the samples, see IntervalLayer
	TimeIndex::Range getRange(double begin, double end) const {return _index.getRange(begin, end);}

private:
	Data _data;
	TimeIndex _index;
};

