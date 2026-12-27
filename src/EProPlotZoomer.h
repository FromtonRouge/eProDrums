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

#include "qwt_plot_zoomer.h"
#include <QtCore/QString>
#include <QtGui/QPolygon>
#include <functional>
#include <vector>

class QwtPlotCanvas;
class QwtPlotPanner;

class EProPlotZoomer : public QwtPlotZoomer
{
    Q_OBJECT

public:
    EProPlotZoomer(QwtPlotCanvas* pCanvas);
    virtual ~EProPlotZoomer();

	/// Text displayed under the coordinates for a position in plot coordinates and in pixels (empty if nothing to display)
	typedef std::function<QString (const QPointF&, const QPoint&)> InfoProvider;
	void setInfoProvider(const InfoProvider& provider) {_infoProvider = provider;}

	/// With lanes, the value displayed under the mouse is the one of the lane
	void setLanesVisible(bool state);
	/// Value under the mouse in the lane, negative if there is no lane
	typedef std::function<double (const QPoint&)> ValueProvider;
	void setLaneValueProvider(const ValueProvider& provider) {_laneValueProvider = provider;}

	/// Only the time can be zoomed or moved, the vertical scale never changes
	virtual void zoom(const QRectF& rect) override;
	using QwtPlotZoomer::zoom;

	/// To call when the plot changes under the mouse
	void refreshTracker() {updateDisplay();}

signals:
	void inRectSelection(bool);
	void leftMouseClicked(const QPoint&);

	/// The left button is released where it was pressed, without modifier
	void leftMouseReleased(const QPoint&);

	/// Without modifier
	void leftMouseDoubleClicked(const QPoint&);

protected slots:
	void onPlotSelectionMoved(const QPoint& point);
	void onPlotSelectionAppended(const QPoint& point);

protected:
    virtual void widgetKeyPressEvent(QKeyEvent*	pKeyEvent);
    virtual void widgetKeyReleaseEvent(QKeyEvent*	pKeyEvent);
    virtual void widgetMousePressEvent(QMouseEvent* pMouseEvent);
    virtual void widgetMouseReleaseEvent(QMouseEvent* pMouseEvent);
	virtual void widgetMouseDoubleClickEvent(QMouseEvent* pMouseEvent) override;
    virtual bool accept(QPolygon&	polygon) const;
	virtual QwtText trackerText(const QPoint &) const;

private:
	class TimeMagnifier;

    mutable bool			_bModifierPressed;
    std::vector<QPointF>	_plotSelectionPoints;
	std::pair<int, int>		_rect;
	QPoint					_pressPosition;
	InfoProvider			_infoProvider;
	ValueProvider			_laneValueProvider;
	bool					_bLanesVisible;
	QwtPlotPanner*			_plotPanner;
};
