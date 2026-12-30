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
#include "MainWindow.h"

#include "Exercises.h"
#include "Songs.h"
#include "WeekWidget.h"

#include <QtCore/QTimer>
#include <QtWidgets/QScrollArea>

#include <algorithm>

/**
 * Tab Progress: it is only computed when it is displayed, the patterns of all the songs are compared.
 */
void MainWindow::createWeekTab()
{
	_weekPeriod = WeekReport::WEEK;
	_weeksAgo = 0;
	_bWeekDirty = true;
	_pWeekWidget = new WeekWidget(this);
	delete dockWidgetWeek->widget();
	QScrollArea* pScroll = new QScrollArea(dockWidgetWeek);
	pScroll->setFrameShape(QFrame::NoFrame);
	pScroll->setWidgetResizable(true);
	pScroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
	pScroll->setWidget(_pWeekWidget);
	dockWidgetWeek->setWidget(pScroll);
	connect(_pWeekWidget, &WeekWidget::signalRequested, this, [this](int period, int ago, const QString& kit)
	{
		_weekPeriod = period;
		_weeksAgo = ago;
		_weekKit = kit;
		updateWeek();
	});
	connect(dockWidgetWeek, &QDockWidget::visibilityChanged, this, [this](bool bVisible)
	{
		if (!bVisible)
		{
			return;
		}

		// Later: Qt also says it while the docks are moved, when the tab is still behind another one
		QTimer::singleShot(0, this, [this]()
		{
			if (_pWeekWidget->isVisible())
			{
				_pSongs->use(); // The songs of YARG are read the first time
				if (_bWeekDirty)
				{
					updateWeek();
				}
			}
		});
	});
	const auto onChanged = [this]()
	{
		_bWeekDirty = true;
		if (_pWeekWidget->isVisible())
		{
			updateWeek();
		}
	};
	connect(&_pSongs->getHistory(), &SongHistory::signalChanged, this, onChanged);
	connect(_pExercises, &Exercises::signalAttemptRecorded, this, onChanged);
}

WeekReport MainWindow::createWeekReport(int period, int ago, const QString& kit) const
{
	return WeekReport::create(_pSongs->getHistory().getData(), _pExercises->getStatistics().getAttempts(), QDate::currentDate(), WeekReport::Period(period), ago, kit);
}

QStringList MainWindow::getWeekKits() const
{
	QStringList kits = _pSongs->getHistory().getKits();
	for (const Statistics::Attempt& attempt : _pExercises->getStatistics().getAttempts())
	{
		if (!attempt.kit.isEmpty() && !kits.contains(attempt.kit))
		{
			kits << attempt.kit;
		}
	}
	kits.sort(Qt::CaseInsensitive);
	return kits;
}

void MainWindow::updateWeek()
{
	_bWeekDirty = false;
	_pWeekWidget->setReport(createWeekReport(_weekPeriod, _weeksAgo, _weekKit), getWeekKits(), _pSongs->getHistory().isRead());
}
