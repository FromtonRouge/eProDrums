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

#include <QtWidgets/QTimeEdit>

/**
 * Time of the graph, with the milliseconds.
 */
class TimeSpinBox : public QTimeEdit
{
	Q_OBJECT

signals:
	void signalValueChanged(int);

public:
	explicit TimeSpinBox(QWidget* pParent = NULL);

	void setMilliseconds(int tInMs);
	int getMilliseconds() const;

	/// The other fields follow, for example 0:59 becomes 1:00
	virtual void stepBy(int steps) override;

protected:
	virtual StepEnabled stepEnabled() const override;
	virtual void wheelEvent(QWheelEvent* pEvent) override;
};
