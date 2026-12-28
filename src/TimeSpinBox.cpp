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

#include "TimeSpinBox.h"

#include <QtGui/QWheelEvent>

#include <algorithm>

namespace
{
	const int LAST_TIME(24*3600*1000-1);
}

TimeSpinBox::TimeSpinBox(QWidget* pParent):QTimeEdit(pParent)
{
	setDisplayFormat("h:mm:ss.zzz");
	setButtonSymbols(NoButtons);
	setAlignment(Qt::AlignCenter);
	setToolTip(tr("Time displayed in the graph. Use the up and down keys to change it"));
	setTime(QTime(0, 0));
	connect(this, &QTimeEdit::timeChanged, this, [this]() {emit signalValueChanged(getMilliseconds());});
}

void TimeSpinBox::setMilliseconds(int tInMs)
{
	setTime(QTime::fromMSecsSinceStartOfDay(std::max(0, std::min(tInMs, LAST_TIME))));
}

int TimeSpinBox::getMilliseconds() const
{
	return time().msecsSinceStartOfDay();
}

void TimeSpinBox::stepBy(int steps)
{
	const Section section = currentSection();
	int step = 100;
	switch (section)
	{
	case HourSection: step = 3600*1000; break;
	case MinuteSection: step = 60*1000; break;
	case SecondSection: step = 1000; break;
	default: break;
	}
	setMilliseconds(getMilliseconds()+steps*step);
	setSelectedSection(section);
}

QAbstractSpinBox::StepEnabled TimeSpinBox::stepEnabled() const
{
	return StepUpEnabled|StepDownEnabled;
}

/**
 * The wheel never changes a value.
 */
void TimeSpinBox::wheelEvent(QWheelEvent* pEvent)
{
	pEvent->ignore();
}
