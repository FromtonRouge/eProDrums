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

#include "LaneScaleDraw.h"

#include <QtCore/QHash>
#include <QtCore/QString>
#include <QtCore/QStringList>

#include <vector>

#include "qwt_plot.h"

class EProPlotCurve;
class QMenu;
class QWidget;
class QwtPlotGrid;

/**
 * Main graph. The curves use the same vertical scale, or each lane has its own scale from 0 to 127.
 */
class EProPlot : public QwtPlot
{
    Q_OBJECT

public:
	static const QColor COLOR_BACKGROUND; ///< Same color in all the graphs

    EProPlot(QWidget* pParent, int plotTimeWindow = 5000);
    virtual ~EProPlot();
    void showAll();
	void clear();

	void setDefaultScaleLength(int length) {_defaultScaleLength = length;}
	int getDefaultScaleLength() const {return _defaultScaleLength;}
	void setLastTime(int t) {_lastTime = t;}

	/// Default length around this position: the time under it does not move, except to avoid the empty space before 0
	/// @param x Position in the canvas, in pixels
	void resetZoomAround(double x);

	/// Hidden by default, it can be confused with the beats
	bool isGridVisible() const;
	void setGridVisible(bool bVisible);

	/// Displayed with the name and the color of the first curve
	struct Lane
	{
		QString						key;		///< Used to save the order of the lanes
		std::vector<EProPlotCurve*>	curves;
		QString						name;		///< Optional, replaces the name of the first curve
		bool						bOptional;	///< Only displayed when there are hits
	};
	typedef std::vector<Lane> Lanes;

	/// A curve without lane is displayed on the full height
	void setLanes(const Lanes& lanes);
	bool isLanesVisible() const {return _bLanesVisible;}
	void setLanesVisible(bool bVisible);

	/// Keys of all the lanes, even the hidden ones, from the top
	QStringList getLaneOrder() const;
	/// @param keys A lane without its key here keeps its default position
	void setLaneOrder(const QStringList& keys);

	/// @return Position of the lane of this item from the top, -1 if it has no lane or if its lane is not displayed
	int getLane(const QwtPlotItem* pItem) const;
	/// @param y Position in the canvas, in pixels
	int getLaneAt(double y) const;
	QwtScaleMap getLaneMap(int lane, const QwtScaleMap& yMap) const;
	/// The item follows the lane of a curve, NULL for the full height
	void setItemLane(const QwtPlotItem* pItem, const EProPlotCurve* pCurve);

	/// Space for half of a label on the right of the time axis. The width of the graph does not depend anymore on the
	/// labels displayed near the border, otherwise it would change while the graph is moved or zoomed.
	/// @param label One of the widest labels, only its width is used
	static void setRightMargin(QwtPlot* pPlot, const QString& label);

	virtual void replot() override;
	virtual bool eventFilter(QObject* pObject, QEvent* pEvent) override;

signals:
	/// To add actions after the ones of the plot
	void signalMenu(QMenu* pMenu);

	/// The user has moved a lane, or has selected the default order
	void signalLaneOrderChanged();

	/// The user has shown or hidden a curve or the grid with the menu
	void signalVisibilityChanged();

protected:
	virtual void drawItems(QPainter* pPainter, const QRectF& canvasRect, const QwtScaleMap maps[QwtAxis::AxisPositions]) const override;
	virtual void mousePressEvent(QMouseEvent* pEvent);

private slots:
    void showCurve(const QVariant &, bool, int);
	void onResetZoom();
	void onCurveVisibilityTriggered();

private:
	/// The lanes depend on the visible curves
	void updateLanes();
	void applyLaneOrder(const QStringList& keys);
	/// The names of the lanes can be moved with the mouse
	void onScaleMouseEvent(const QMouseEvent* pEvent);
	void setMovedLane(int lane);
	/// @param from,to Positions on the screen
	void moveLane(int from, int to);

private:
	int	_defaultScaleLength;
	int	_lastTime;
	QwtPlotGrid*	_pGrid;

	bool			_bLanesVisible;
	Lanes			_lanes;
	QStringList		_defaultOrder;
	int				_movedLane;		///< Position of the lane moved with the mouse, -1 if there is none
	QHash<const QwtPlotItem*, int>	_itemLanes;		///< Index in _lanes
	std::vector<int>				_positions;		///< Position on the screen of each lane, -1 if it is hidden
	LaneScaleDraw::Labels			_laneLabels;	///< Displayed lanes
};
