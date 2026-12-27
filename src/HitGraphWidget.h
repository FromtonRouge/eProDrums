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

#include "HitHistoryItemModel.h"

#include <QtWidgets/QWidget>

class QLabel;
class QScrollBar;
class QwtPlot;
class HitMeterItem;
class HitTimeItem;
class HitRetrigItem;
class HitPicker;

/**
 * Graphic view of the hits, inspired by the trigger monitor of the Roland modules:
 *	- level of the last hit of each trigger
 *	- hits over time, with the limit under which a hit of the selected trigger is ignored
 *	- all the hits of the selected trigger, relative to the previous one
 */
class HitGraphWidget : public QWidget
{
	Q_OBJECT

signals:
	/**
	 * @param row Row of the hit in the list
	 */
	void hitClicked(int row);

public:
	HitGraphWidget(QWidget* pParent=NULL);
	virtual ~HitGraphWidget();

	/**
	 * Zoom around a hit, enough to see the double hits.
	 */
	void showHit(int time);

	/**
	 * @param bNewHits Show the last hit, even if the user was looking at an older one
	 */
	void update(const HitHistoryItemModel& hits, const TriggerItemModel& triggers, int selectedTrigger, bool bNewHits=false);

protected:
	virtual bool eventFilter(QObject* pObject, QEvent* pEvent);

private slots:
	void onScroll(int value);

private:
	QwtPlot* createPlot(const QString& toolTip);
	void setTimeRange(double start, double length);
	void updateScrollBar();

private:
	QwtPlot*		_pPlotMeter;
	QwtPlot*		_pPlotTime;
	QwtPlot*		_pPlotRetrig;
	HitMeterItem*	_pMeterItem;
	HitTimeItem*	_pTimeItem;
	HitRetrigItem*	_pRetrigItem;
	HitPicker*		_pPicker;
	QScrollBar*		_pScrollBar;
	QLabel*			_pLabelRetrig;

	double			_firstTime;		///< Limits of the time axis in ms
	double			_lastTime;
	double			_start;			///< Visible part of the time axis in ms
	double			_length;
	double			_dragTime;		///< Time under the cursor when the drag started
	QPoint			_dragPos;
	bool			_bDragging;
};
