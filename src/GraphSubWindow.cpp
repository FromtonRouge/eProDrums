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

#include "GraphSubWindow.h"
#include "HitText.h"

#include "DrumKitMidiMap.h"
#include "EProPlot.h"
#include "BeatCurve.h"
#include "HiHatPositionCurve.h"
#include "MidiSession.h"
#include "EProPlotZoomer.h"
#include "PadMonitor.h"
#include "EProPlotMarker.h"
#include "HiHatPedalCurve.h"
#include "UserSettings.h"

#include "HiHatPedalElement.h"

#include <qwt_symbol.h>
#include <qwt_scale_div.h>
#include <qwt_plot_canvas.h>

#include <qwt_text.h>
#include <qwt_plot_zoneitem.h>
#include <qwt_plot_marker.h>
#include <qwt_plot_item.h>
#include <qwt_scale_map.h>
#include <QtGui/QAction>
#include <QtGui/QFontMetricsF>
#include <QtGui/QPainter>
#include <QtWidgets/QMenu>
#include <QtWidgets/QVBoxLayout>
#include <QtGui/QKeyEvent>
#include <QtCore/QTimer>

#include <boost/format.hpp>
#include <algorithm>
#include <cstdlib>
#include <functional>
#include <iostream>
#include <iterator>

namespace
{
	const int MOMENT_LENGTH(2000);				// ms, see showMoment()
	const int FRAME_MARGIN(7);					// Pixels on each side of the hits, see showHits()
	const char* const ANALYSIS_COLOR("#c9a227");	// Lines and parts of the analyses of the session

	/// Frame around some hits, with a text beside it
	class HitFrameItem : public QwtPlotItem
	{
	public:
		/// @return Top and bottom of the lanes of the hits
		typedef std::function<std::pair<double, double>(const QwtScaleMap&, const QRectF&)> GetLanes;

		HitFrameItem(int begin, int end, const QString& text, const GetLanes& getLanes): _begin(begin), _end(end), _text(text), _getLanes(getLanes) {setZ(200);}

		void draw(QPainter* pPainter, const QwtScaleMap& xMap, const QwtScaleMap& yMap, const QRectF& canvas) const override
		{
			const std::pair<double, double> lanes = _getLanes(yMap, canvas);
			const QRectF frame = QRectF(QPointF(xMap.transform(_begin)-FRAME_MARGIN, lanes.first), QPointF(xMap.transform(_end)+FRAME_MARGIN, lanes.second)).adjusted(0, 1, 0, -1);
			if (frame.right()<canvas.left() || frame.left()>canvas.right())
			{
				return;
			}
			pPainter->setRenderHint(QPainter::Antialiasing);
			pPainter->setPen(QPen(Qt::white, 2));
			pPainter->setBrush(Qt::NoBrush);
			pPainter->drawRoundedRect(frame, 4, 4);
			const QFontMetricsF metrics(pPainter->font());
			const QSizeF size(metrics.horizontalAdvance(_text)+10, metrics.height()+4);
			const double left = frame.right()+6+size.width()<=canvas.right() ? frame.right()+6 : std::max(canvas.left(), frame.left()-6-size.width());
			const QRectF label(QPointF(left, std::max(canvas.top(), std::min(frame.center().y()-size.height()/2, canvas.bottom()-size.height()))), size);
			QColor background(EProPlot::COLOR_BACKGROUND); // The text stays clear over the hits
			background.setAlpha(210);
			pPainter->setPen(Qt::NoPen);
			pPainter->setBrush(background);
			pPainter->drawRoundedRect(label, 3, 3);
			pPainter->setPen(Qt::white);
			pPainter->drawText(label, Qt::AlignCenter, _text);
		}

	private:
		int			_begin;
		int			_end;
		QString		_text;
		GetLanes	_getLanes;
	};

	/// State of the hi-hat and the setting that decided it, saved with the points of the curves
	struct HiHatInfo
	{
		float	speed;
		float	acceleration;
		int		state;
		int		reason;
	};

	/// First point of a curve whose time is after t, the points are sorted by time
	int upperPoint(const EProPlotCurve* pCurve, double t)
	{
		int first = 0;
		int count = int(pCurve->dataSize());
		while (count>0)
		{
			const int step = count/2;
			if (pCurve->x(first+step)<=t)
			{
				first += step+1;
				count -= step+1;
			}
			else
			{
				count = step;
			}
		}
		return first;
	}
}

namespace
{
	struct PadLane
	{
		Pad::Type	type;
		const char*	szKey; ///< Saved in the settings, do not change it
	};

	/// Default order of the pads and of the lanes
	const PadLane PADS[] =
	{
		{Pad::LEFT_CRASH, "LeftCrash"},
		{Pad::RIGHT_CRASH, "RightCrash"},
		{Pad::RIDE, "Ride"},
		{Pad::HIHAT, "HiHat"},
		{Pad::TOM1, "Tom1"},
		{Pad::TOM2, "Tom2"},
		{Pad::TOM3, "Tom3"},
		{Pad::SNARE, "Snare"},
		{Pad::BASS_DRUM, "BassDrum"}
	};
}

GraphSubWindow::GraphSubWindow(UserSettings* pUserSettings, QWidget* pParent):QWidget(pParent),
	_pUserSettings(pUserSettings),
	_bRedrawState(true),
	_bReplay(false),
	_replayStartTime(0),
	_bContinuousScrolling(true),
	_latestTime(0),
	_redrawPeriod(25)
{
	setFocusPolicy(Qt::StrongFocus);
	setMinimumSize(420, 260); // Enough space for the lanes

	// Timer used to redraw plots
	_pRedrawTimer = new QTimer(this);
	connect(_pRedrawTimer, SIGNAL(timeout()), this, SLOT(onRedrawCurves()));

    _pPlot = new EProPlot(this);
	_pPadMonitor = new PadMonitor(this);
	QVBoxLayout* pLayout = new QVBoxLayout(this);
	pLayout->setContentsMargins(0, 0, 0, 0);
	pLayout->setSpacing(0);
	pLayout->addWidget(_pPadMonitor);
	pLayout->addWidget(_pPlot, 1);
	connect(_pPlot, &EProPlot::signalMenu, this, [this](QMenu* pMenu)
	{
		QAction* pAction = pMenu->addAction(tr("Pads"), this, [this](bool state)
		{
			setPadsVisible(state);
			emit signalPadsVisible(state);
		});
		pAction->setCheckable(true);
		pAction->setChecked(!_pPadMonitor->isHidden());
	});

    // Plot zoomer
    _pPlotZoomer = new EProPlotZoomer(static_cast<QwtPlotCanvas*>(_pPlot->canvas()));
	connect(_pPlotZoomer, SIGNAL(inRectSelection(bool)), this, SLOT(onRectSelection(bool)));
	connect(_pPlotZoomer, SIGNAL(leftMouseClicked(const QPoint&)), this, SLOT(onLeftMouseClicked(const QPoint&)));
	connect(_pPlotZoomer, SIGNAL(leftMouseReleased(const QPoint&)), this, SLOT(onLeftMouseReleased(const QPoint&)));
	connect(_pPlotZoomer, &EProPlotZoomer::leftMouseDoubleClicked, this, [this](const QPoint& position)
	{
		_pPlot->resetZoomAround(position.x());
		_pPlotZoomer->refreshTracker();
	});
	_pPlotZoomer->setEnabled(true);
	_pPlotZoomer->setInfoProvider([this](const QPointF& point, const QPoint& pointInPixel) {return getInfo(point, pointInPixel);});

	_pPlotZoomer->setLaneValueProvider([this](const QPoint& pointInPixel)
	{
		const int lane = _pPlot->getLaneAt(pointInPixel.y());
		return lane<0 ? -1. : qBound(0., _pPlot->getLaneMap(lane, _pPlot->canvasMap(QwtPlot::yLeft)).invTransform(pointInPixel.y()), 127.);
	});

    // Curve CC#4
	QColor colorAccel(245, 0, 150);
	_curveHiHatPosition = new HiHatPositionCurve(_pPlot);
	_curveHiHatAcceleration = new EProPlotCurve("Hi Hat Acceleration", colorAccel, 1, _pPlot);
	_curveHiHatAcceleration->setMarkerInformationOutlineColor(QColor(Qt::white));
	_curveHiHatAcceleration->getMarker()->setLabelAlignment(Qt::AlignRight|Qt::AlignBottom);
	_curveHiHatAcceleration->setStyle(EProPlotCurve::Lines);
	_curveHiHatAcceleration->setSymbol(new QwtSymbol(QwtSymbol::Ellipse, colorAccel, colorAccel, QSize(2,2)));

	QColor colorLatency(0, 245, 150);
	_curveLatency = new EProPlotCurve("Latency", colorLatency, 1, _pPlot);
	_curveLatency->setMarkerInformationOutlineColor(QColor(Qt::white));
	_curveLatency->getMarker()->setLabelAlignment(Qt::AlignRight|Qt::AlignBottom);
	_curveLatency->setStyle(EProPlotCurve::Lines);
	_curveLatency->setSymbol(new QwtSymbol(QwtSymbol::Ellipse, colorLatency, colorLatency, QSize(2,2)));

	_curves[Pad::UNKNOWN] = new EProPlotCurve("Unknown", QColor(Qt::lightGray), 2, _pPlot);
	_curves[Pad::SNARE] = new EProPlotCurve("Snare", QColor(Pad::getDefaultColor(Pad::SNARE)), 2, _pPlot);
	_curves[Pad::HIHAT] = new EProPlotCurve("Hi Hat", QColor(Pad::getDefaultColor(Pad::HIHAT)), 2, _pPlot);
	_curves[Pad::OPEN_HIHAT] = new EProPlotCurve("Open Hi-hat", QColor(Pad::getDefaultColor(Pad::OPEN_HIHAT)), 2, _pPlot);
	_curves[Pad::SIZZLE_HIHAT] = new EProPlotCurve("Sizzle Hi-hat", QColor(Pad::getDefaultColor(Pad::SIZZLE_HIHAT)), 2, _pPlot);
	_curves[Pad::HIHAT_PEDAL] = new HiHatPedalCurve(_pPlot);
	_curves[Pad::TOM1] = new EProPlotCurve("Tom 1", QColor(Pad::getDefaultColor(Pad::TOM1)), 2, _pPlot);
	_curves[Pad::TOM2] = new EProPlotCurve("Tom 2", QColor(Pad::getDefaultColor(Pad::TOM2)), 2, _pPlot);
	_curves[Pad::TOM3] = new EProPlotCurve("Tom 3", QColor(Pad::getDefaultColor(Pad::TOM3)), 2, _pPlot);
	_curves[Pad::LEFT_CRASH] = new EProPlotCurve("Left Crash", QColor(Pad::getDefaultColor(Pad::LEFT_CRASH)), 2, _pPlot);
	_curves[Pad::RIGHT_CRASH] = new EProPlotCurve("Right Crash", QColor(Pad::getDefaultColor(Pad::RIGHT_CRASH)), 2, _pPlot);
	_curves[Pad::LEFT_CHAMELEON_CRASH] = _curves[Pad::LEFT_CRASH]; // A chameleon crash shares the curve of the crash on the same side
	_curves[Pad::RIGHT_CHAMELEON_CRASH] = _curves[Pad::RIGHT_CRASH];
	_curves[Pad::RIDE] = new EProPlotCurve("Ride", QColor(Pad::getDefaultColor(Pad::RIDE)), 2, _pPlot);
	_curves[Pad::BASS_DRUM] = new EProPlotCurve("Bass Drum", QColor(Pad::getDefaultColor(Pad::BASS_DRUM)), 2, _pPlot);

	// Last one: displayed over the other hits. Same look as the hits ignored in the settings of the triggers
	_curveIgnored = new EProPlotCurve("Ignored hits", QColor(130, 130, 130), 2, _pPlot);
	_curveIgnored->setSymbol(new QwtSymbol(QwtSymbol::XCross, QBrush(Qt::NoBrush), QPen(QColor(255, 70, 70), 2), QSize(8,8)));

	_curveIgnored->setOwnerProvider([this](int index) -> const EProPlotCurve*
	{
		const MidiMessage& rMessage = boost::any_cast<const MidiMessage&>(_curveIgnored->getUserData(index));
		const EProPlotCurve::Dict::const_iterator it = _curves.find(rMessage.padType);
		return it!=_curves.end() ? it->second : NULL;
	});

	_curveBeats = new BeatCurve("Songs and beats (YARG)", QColor(225, 225, 225), _pPlot);
	_curveMetronome = new BeatCurve("Metronome", QColor(120, 235, 235), _pPlot);
	_curveMetronome->setNewStartAfterSilence(false);

	createLanes();
    _pPlot->showAll();

	// By default we hide accels and latency
	setCurveVisibility(_curveHiHatAcceleration, _pUserSettings->isCurveVisible(UserSettings::CURVE_HIHAT_ACCELERATION));
	setCurveVisibility(_curveLatency, _pUserSettings->isCurveVisible(UserSettings::CURVE_LATENCY));
	setCurveVisibility(_curveIgnored, _pUserSettings->isCurveVisible(UserSettings::CURVE_IGNORED));
	setCurveVisibility(_curveBeats, _pUserSettings->isCurveVisible(UserSettings::CURVE_BEATS));
	setCurveVisibility(_curveMetronome, _pUserSettings->isCurveVisible(UserSettings::CURVE_METRONOME));
	_curveBeats->setVisibilityListener([this](bool state) {emit signalBeatsVisible(state);});

	QColor inColor(255, 0, 0);
	QColor outColor(255, 255, 255);
	_pPlotMarker = new QwtPlotMarker;
	_pPlotMarker->setLineStyle(QwtPlotMarker::VLine);
	_pPlotMarker->setLabelAlignment(Qt::AlignLeft|Qt::AlignTop);
	_pPlotMarker->setLinePen(QPen(QColor(Qt::white), 0, Qt::DashDotLine));
	_pPlotMarker->attach(_pPlot);
	_pPlotMarker->setVisible(false);
	updatePads();
}

void GraphSubWindow::createLanes()
{
	EProPlot::Lanes lanes;
	for (const PadLane& pad : PADS)
	{
		const Pad::Type type = pad.type;
		EProPlot::Lane lane{pad.szKey, {_curves[type]}, QString(), false};
		if (type==Pad::HIHAT)
		{
			// Recognized by their colors
			lane.curves.push_back(_curves[Pad::OPEN_HIHAT]);
			lane.curves.push_back(_curves[Pad::SIZZLE_HIHAT]);
		}
		lanes.push_back(lane);
		if (type==Pad::HIHAT)
		{
			lanes.push_back(EProPlot::Lane{"Pedal", {_curveHiHatPosition, _curves[Pad::HIHAT_PEDAL], _curveHiHatAcceleration}, tr("Pedal"), false});
		}
	}
	lanes.push_back(EProPlot::Lane{"Unknown", {_curves[Pad::UNKNOWN]}, QString(), true});
	lanes.push_back(EProPlot::Lane{"Latency", {_curveLatency}, QString(), false});
	_pPlot->setLanes(lanes);
	connect(_pPlot, &EProPlot::signalLaneOrderChanged, this, [this]()
	{
		updatePads();
		emit signalLaneOrderChanged(_pPlot->getLaneOrder());
	});
	connect(_pPlot, &EProPlot::signalVisibilityChanged, this, [this]()
	{
		saveCurveVisibility();
		emit signalCurveVisibilityChanged();
	});
}

void GraphSubWindow::updatePads()
{
	PadMonitor::Cells cells;
	_padTypes.clear();
	for (const QString& key : _pPlot->getLaneOrder())
	{
		const PadLane* pPad = std::find_if(std::begin(PADS), std::end(PADS), [&](const PadLane& pad) {return key==pad.szKey;});
		if (pPad!=std::end(PADS)) // Not a pad: pedal, latency...
		{
			const EProPlotCurve* pCurve = _curves[pPad->type];
			_padTypes.push_back(pPad->type);
			cells.push_back(PadMonitor::Cell{pCurve->title().text(), pCurve->pen().color()});
		}
	}
	_pPadMonitor->setCells(cells);
}

void GraphSubWindow::setLanesVisible(bool state)
{
	_pPlot->setAxisScale(QwtPlot::yLeft, 0, 127);
	_pPlotZoomer->setLanesVisible(state);
	_curveIgnored->showMarkers(false); // Its marker is in a lane
	_pPlot->setLanesVisible(state);
	replot();
}

void GraphSubWindow::setLaneOrder(const QStringList& keys)
{
	_pPlot->setLaneOrder(keys);
}

void GraphSubWindow::setPadsVisible(bool state)
{
	_pPadMonitor->setVisible(state);
}

GraphSubWindow::~GraphSubWindow()
{
}

void GraphSubWindow::clearPlots()
{
	_latestTime = 0;

	// Reset axis scale
	_pPlot->setAxisScale(QwtPlot::xBottom, 0, _pPlot->getDefaultScaleLength());
	_pPlot->setAxisScale(QwtPlot::yLeft, 0, 127);

	_curveHiHatPosition->showMarkers(false);
	_curveHiHatAcceleration->showMarkers(false);
	_curveLatency->showMarkers(false);
	_curveIgnored->showMarkers(false);

	_pPlot->clear();
}

void GraphSubWindow::beginReplay()
{
	_timesBeforeReplay = _pPlot->axisScaleDiv(QwtPlot::xBottom).interval();
	_valuesBeforeReplay = _pPlot->axisScaleDiv(QwtPlot::yLeft).interval();
	_bReplay = true;

	clearPlots();
	_curveHiHatPosition->setHiHatState(HiHatPositionCurve::HHS_CLOSED);
}

void GraphSubWindow::endReplay(int startTime)
{
	_bReplay = false;
	if (startTime>=0)
	{
		_pPlot->setAxisScale(QwtPlot::xBottom, startTime, startTime+_pPlot->getDefaultScaleLength());
		_replayStartTime = startTime;
	}
	else
	{
		_pPlot->setAxisScale(QwtPlot::xBottom, _timesBeforeReplay.minValue(), _timesBeforeReplay.maxValue());
		_pPlot->setAxisScale(QwtPlot::yLeft, _valuesBeforeReplay.minValue(), _valuesBeforeReplay.maxValue());
	}
	_pPlot->setLastTime(_replayStartTime); // "Reset Zoom" goes back to the start of the session

	_pRedrawTimer->stop();
	replot();
}

void GraphSubWindow::showZone(int begin, int end)
{
	_pPlot->setAxisScale(QwtPlot::xBottom, begin, end);
	replot();
}

void GraphSubWindow::showMoment(int time)
{
	_pPlot->setAxisScale(QwtPlot::xBottom, time-MOMENT_LENGTH/2, time+MOMENT_LENGTH/2);
	_pPlotMarker->setValue(time, 0);
	_pPlotMarker->setVisible(true);
	replot();
}

QRectF GraphSubWindow::getZoneRect(int begin, int end, const std::vector<int>& pads) const
{
	const QWidget* pCanvas = _pPlot->canvas();
	const QRectF canvas = pCanvas->contentsRect();
	const std::pair<double, double> lanes = getLanes(pads, _pPlot->canvasMap(QwtPlot::yLeft), canvas);
	const QwtScaleMap xMap = _pPlot->canvasMap(QwtPlot::xBottom);
	const QRectF zone = QRectF(QPointF(xMap.transform(begin), lanes.first), QPointF(xMap.transform(end), lanes.second)).normalized() & canvas;
	return zone.width()<1 || zone.height()<1 ? QRectF() : QRectF(pCanvas->mapTo(this, zone.topLeft().toPoint()), zone.size());
}

/// @return Top and bottom of the lanes of these pads, or of the canvas if none of them is displayed
std::pair<double, double> GraphSubWindow::getLanes(const std::vector<int>& pads, const QwtScaleMap& yMap, const QRectF& canvas) const
{
	double top = canvas.top();
	double bottom = canvas.bottom();
	if (_pPlot->isLanesVisible() && !pads.empty())
	{
		bool bFound = false;
		top = canvas.bottom();
		bottom = canvas.top();
		for (int type : pads)
		{
			const auto it = _curves.find(type);
			const int lane = it==_curves.end() ? -1 : _pPlot->getLane(it->second);
			if (lane>=0)
			{
				const QwtScaleMap map = _pPlot->getLaneMap(lane, yMap);
				top = std::min(top, map.transform(127)-3);
				bottom = std::max(bottom, map.transform(0)+3);
				bFound = true;
			}
		}
		if (!bFound)
		{
			std::swap(top, bottom);
		}
	}
	return std::make_pair(top, bottom);
}

void GraphSubWindow::showHits(int begin, int end, int around, const std::vector<int>& pads, const QString& text)
{
	frameHits(begin, end, pads, text);
	_pPlotMarker->setVisible(false);
	const int middle = (begin+end)/2;
	_pPlot->setAxisScale(QwtPlot::xBottom, middle-around/2, middle+around/2);
	replot();
}

void GraphSubWindow::frameHits(int begin, int end, const std::vector<int>& pads, const QString& text)
{
	hideHits();
	_pFrameHits = new HitFrameItem(begin, end, text, [this, pads](const QwtScaleMap& yMap, const QRectF& canvas) {return getLanes(pads, yMap, canvas);});
	_pFrameHits->attach(_pPlot);
	replot();
}

void GraphSubWindow::hideHits()
{
	if (_pFrameHits)
	{
		_pFrameHits->detach();
		delete _pFrameHits;
		_pFrameHits = nullptr;
		replot();
	}
}

bool GraphSubWindow::getHitPosition(const std::vector<int>& pads, int time, int tolerance, QPointF& rPosition) const
{
	const QWidget* pCanvas = _pPlot->canvas();
	double best = tolerance+1;
	for (int type : pads)
	{
		const auto it = _curves.find(type);
		const EProPlotCurve* pCurve = it==_curves.end() ? nullptr : it->second;
		const int count = pCurve && pCurve->isVisible() ? int(pCurve->dataSize()) : 0;
		// The points are sorted by time
		int first = 0;
		int last = count;
		while (first<last)
		{
			const int middle = (first+last)/2;
			pCurve->x(middle)<time-tolerance ? first = middle+1 : last = middle;
		}
		for (int i=first; i<count && pCurve->x(i)<=time+tolerance; ++i)
		{
			QPointF pixel;
			const double distance = std::abs(pCurve->x(i)-time);
			if (distance<best && pCurve->toPixel(i, pixel) && QRectF(pCanvas->contentsRect()).contains(pixel))
			{
				best = distance;
				rPosition = pCanvas->mapTo(this, pixel.toPoint());
			}
		}
	}
	return best<=tolerance;
}

void GraphSubWindow::setAnalyses(const std::vector<std::pair<int, QString>>& marks, int zoneBegin, int zoneEnd)
{
	for (QwtPlotItem* pItem : _analysisItems)
	{
		pItem->detach();
		delete pItem;
	}
	_analysisItems.clear();
	if (zoneEnd>zoneBegin)
	{
		QwtPlotZoneItem* pZone = new QwtPlotZoneItem;
		pZone->setOrientation(Qt::Vertical);
		pZone->setInterval(zoneBegin, zoneEnd);
		QColor fill(ANALYSIS_COLOR);
		fill.setAlpha(22);
		pZone->setBrush(fill);
		pZone->setPen(QPen(Qt::NoPen));
		pZone->setZ(-100); // Behind everything
		pZone->attach(_pPlot);
		_analysisItems.push_back(pZone);
	}
	for (const std::pair<int, QString>& mark : marks)
	{
		QwtPlotMarker* pMarker = new QwtPlotMarker;
		pMarker->setLineStyle(QwtPlotMarker::VLine);
		pMarker->setLinePen(QPen(QColor(ANALYSIS_COLOR), 2, Qt::DashLine));
		QwtText text(' '+mark.second+' ');
		text.setColor(QColor(20, 20, 20));
		text.setBackgroundBrush(QColor(ANALYSIS_COLOR));
		QFont bold = font();
		bold.setBold(true);
		text.setFont(bold);
		pMarker->setLabel(text);
		pMarker->setLabelAlignment(Qt::AlignLeft|Qt::AlignTop); // On the side of what was analyzed
		pMarker->setXValue(mark.first);
		pMarker->setZ(100);
		pMarker->attach(_pPlot);
		_analysisItems.push_back(pMarker);
	}
	replot();
}

void GraphSubWindow::setCurveVisibility(EProPlotCurve* pCurve, bool state)
{
	pCurve->setVisible(state);
}

void GraphSubWindow::replot()
{
	// Only one series of numbers
	_curveBeats->setNumbersVisible(!_curveMetronome->isVisible() || _curveMetronome->dataSize()==0);
	_pPlot->replot();
	_pPlotZoomer->refreshTracker(); // The curves may have moved under the mouse
}

/**
 * @param rMinDistance Maximum distance in pixels, then distance of the hit found
 * @return Index of the hit under the mouse, -1 if there is no hit closer than rMinDistance
 */
int GraphSubWindow::findHit(const EProPlotCurve* pCurve, const QPointF& point, const QPoint& pointInPixel, int& rMinDistance) const
{
	const int TOP_MARGIN = 6;

	int result = -1;
	if (pCurve->isVisible())
	{
		const int after = upperPoint(pCurve, point.x());
		for (int i=std::max(0, after-1); i<=after && i<int(pCurve->dataSize()); ++i)
		{
			QPointF pixel;
			if (!pCurve->toPixel(i, pixel) || (_pPlot->isLanesVisible() && pCurve->getLane(i)!=_pPlot->getLaneAt(pointInPixel.y())))
			{
				continue;
			}
			const int distance = std::abs(int(pixel.x())-pointInPixel.x());
			const bool bUnderTop = pointInPixel.y()>=pixel.y()-TOP_MARGIN;
			if (distance<rMinDistance && bUnderTop)
			{
				rMinDistance = distance;
				result = i;
			}
		}
	}
	return result;
}

/**
 * @return Index of the ignored hit whose cross is under the mouse, -1 if there is none
 */
int GraphSubWindow::findCross(const QPoint& pointInPixel) const
{
	const int MAX_DISTANCE = 8;

	int result = -1;
	if (_curveIgnored->isVisible())
	{
		int minDistance = MAX_DISTANCE+1;
		const double end = _pPlot->invTransform(QwtPlot::xBottom, pointInPixel.x()+MAX_DISTANCE);
		for (int i=upperPoint(_curveIgnored, _pPlot->invTransform(QwtPlot::xBottom, pointInPixel.x()-MAX_DISTANCE));
			i<int(_curveIgnored->dataSize()) && _curveIgnored->x(i)<=end; ++i)
		{
			QPointF pixel;
			if (!_curveIgnored->toPixel(i, pixel))
			{
				continue;
			}
			const int distance = std::max(std::abs(int(pixel.x())-pointInPixel.x()), std::abs(int(pixel.y())-pointInPixel.y()));
			if (distance<minDistance)
			{
				minDistance = distance;
				result = i;
			}
		}
	}
	return result;
}

/**
 * State of the hi-hat under the mouse, and the hi-hat hit and the ignored hit if they are close to the mouse.
 */
QString GraphSubWindow::getInfo(const QPointF& point, const QPoint& pointInPixel) const
{
	const int MAX_DISTANCE = 7;
	QStringList lines;

	// The state is valid until the next point
	const int next = upperPoint(_curveHiHatPosition, point.x());
	const int lane = _pPlot->getLaneAt(pointInPixel.y());
	const bool bHiHat = !_pPlot->isLanesVisible() || (lane>=0 && (lane==_pPlot->getLane(_curveHiHatPosition) || lane==_pPlot->getLane(_curves.at(Pad::HIHAT))));
	if (bHiHat && _curveHiHatPosition->isVisible() && next>0 && next<int(_curveHiHatPosition->dataSize()))
	{
		const HiHatInfo* pInfo = boost::any_cast<HiHatInfo>(&_curveHiHatPosition->getUserData(next-1));
		if (pInfo && pInfo->state>=0)
		{
			lines << tr("Pedal: %1").arg(HitText::getHiHat(pInfo->state, pInfo->reason));
		}
	}

	// A hi-hat hit can be in any curve because its pad may have changed
	int minDistance = MAX_DISTANCE;
	QString szHit;
	for (const EProPlotCurve::Dict::value_type& v : _curves)
	{
		int distance = minDistance;
		const int hit = findHit(v.second, point, pointInPixel, distance);
		const HiHatInfo* pInfo = hit>=0 ? boost::any_cast<HiHatInfo>(&v.second->getUserData(hit)) : NULL;
		if (pInfo)
		{
			minDistance = distance;
			szHit = tr("Hit: %1, velocity %2").arg(HitText::getHiHat(pInfo->state, pInfo->reason)).arg(int(v.second->y(hit)));
		}
	}
	if (!szHit.isEmpty())
	{
		lines << szHit;
	}

	minDistance = MAX_DISTANCE;
	const int cross = findCross(pointInPixel); // The hit used by a click
	const int ignored = cross>=0 ? cross : findHit(_curveIgnored, point, pointInPixel, minDistance);
	if (ignored>=0)
	{
		const MidiMessage& rMessage = boost::any_cast<const MidiMessage&>(_curveIgnored->getUserData(ignored));
		lines << tr("Ignored: %1 (%2), velocity %3").arg(Pad::getName(Pad::Type(rMessage.padType)), HitText::getIgnoreReason(rMessage.getIgnoreReason())).arg(rMessage.getValue());
		lines << tr("Click on the cross to see its setting");
	}
	return lines.join("\n");
}

void GraphSubWindow::onCurveWindowLengthChanged(int value)
{
	_pPlot->setDefaultScaleLength(value*1000);
	if (_bContinuousScrolling && _latestTime>0)
	{
		updateResetTime(_latestTime);
	}
}

void GraphSubWindow::onContinuousScrollingChanged(bool state)
{
	_bContinuousScrolling = state;
	if (_latestTime>0) // Not a session, the user is reading it
	{
		updateResetTime(_latestTime);
		if (state)
		{
			showTime(_latestTime);
			replot();
		}
	}
}

void GraphSubWindow::onUpdatePlot(const MidiMessage& midiMessage)
{
	_pPlotMarker->setVisible(false);
	int msgType = midiMessage.getMsgType();
	int msgVelocity = midiMessage.getValue();
	int receiveTime = midiMessage.getTimestamp();
	int sentTime = midiMessage.getSentTimestamp();
	if (sentTime<receiveTime)
	{
		sentTime = receiveTime;
	}
   	float hiHatControlSpeed = midiMessage.hiHatSpeed;
	float hiHatAcceleration = midiMessage.hiHatAcceleration;

	showTime(sentTime);

    // CC#4
    if (msgType == 11)
    {
		int hiHatLevel(127-msgVelocity);
		boost::any userData(HiHatInfo{hiHatControlSpeed, hiHatAcceleration, midiMessage.hiHatState, midiMessage.hiHatReason});
		_curveHiHatPosition->add(QPointF(sentTime, hiHatLevel), userData);
		_curveHiHatAcceleration->add(QPointF(sentTime, hiHatAcceleration*(127.f/HiHatPedalElement::MAX_ALLOWED_ACCELERATION)));
    }
    else if (msgType == 9)
    {
		EProPlotCurve::Dict::iterator it = _curves.find(midiMessage.padType);
		if (it!=_curves.end())
		{
			boost::any userData;
			if (midiMessage.hiHatState>=0)
			{
				userData = HiHatInfo{hiHatControlSpeed, hiHatAcceleration, midiMessage.hiHatState, midiMessage.hiHatReason};
			}
			it->second->add(QPointF(sentTime, msgVelocity), userData);

			if (!_bReplay && msgVelocity>0)
			{
				// The pad received by the game. The open hi-hat and the pedal light the hi-hat with their own color
				const bool bHiHat = midiMessage.padType==Pad::OPEN_HIHAT || midiMessage.padType==Pad::SIZZLE_HIHAT || midiMessage.padType==Pad::HIHAT_PEDAL;
				for (int i=0; i<int(_padTypes.size()); ++i)
				{
					if (_curves[_padTypes[i]]==it->second || (bHiHat && _padTypes[i]==Pad::HIHAT))
					{
						_pPadMonitor->hit(i, msgVelocity, it->second->pen().color());
					}
				}
			}
		}
    }

	// Latency curve
	int latency = sentTime - receiveTime;
	_curveLatency->add(QPointF(sentTime, latency));

	scheduleRedraw();
	updateResetTime(sentTime);
}

/**
 * The plots are redrawn after an idle time. A graph that scrolls does not wait, otherwise it would stop while the pedal is moving.
 */
void GraphSubWindow::scheduleRedraw()
{
	if (_bRedrawState && !(_bContinuousScrolling && _pRedrawTimer->isActive()))
	{
		_pRedrawTimer->start(_redrawPeriod);
	}
}

/**
 * The graph is filled from the left at the beginning, there is nothing before 0.
 */
double GraphSubWindow::getScrollingStart(double length) const
{
	const double MARGIN = 0.02; // The latest hit is entirely visible
	return std::max(0., _latestTime-length*(1-MARGIN));
}

/**
 * Zone displayed by "Reset Zoom".
 */
void GraphSubWindow::updateResetTime(int time)
{
	_pPlot->setLastTime(_bContinuousScrolling ? int(getScrollingStart(_pPlot->getDefaultScaleLength())) : time);
}

void GraphSubWindow::showTime(int time)
{
	if (_bReplay)
	{
		return;
	}

	const QwtScaleDiv& scaleDiv = _pPlot->axisScaleDiv(QwtPlot::xBottom);
	_latestTime = std::max(_latestTime, time); // The beats can be known in advance
	if (_bContinuousScrolling)
	{
		if (!_pPlotZoomer->isActive()) // The user is measuring or selecting a zone
		{
			const double length = scaleDiv.interval().width();
			const double start = getScrollingStart(length);
			_pPlot->setAxisScale(QwtPlot::xBottom, start, start+length);
		}
		return;
	}

	// Auto pan if the time of the midi message is above the maximum axis value
	const int minValue = scaleDiv.interval().minValue();
	const int maxValue = scaleDiv.interval().maxValue();
	if (time>=maxValue)
	{
		_pPlot->setAxisScale(QwtPlot::xBottom, time, time+(maxValue-minValue));
	}
	else if (time<minValue)
	{
		_pPlot->setAxisScale(QwtPlot::xBottom, time, time+(maxValue-minValue));
	}
}

/**
 * The hits are always saved: the ones already played are displayed when the curve becomes visible.
 */
void GraphSubWindow::onHitIgnored(const MidiMessage& midiMessage)
{
	const int time = midiMessage.getSentTimestamp();
	_curveIgnored->add(QPointF(time, midiMessage.getValue()), midiMessage);

	if (_curveIgnored->isVisible())
	{
		showLastTime(time);
	}
}

void GraphSubWindow::onBeat(int time, int type, int source)
{
	BeatCurve* pCurve = source==MidiSession::SOURCE_METRONOME ? _curveMetronome : _curveBeats;
	pCurve->addBeat(time, type);
	if (pCurve->isVisible())
	{
		showLastTime(time);
	}
}

void GraphSubWindow::onSong(int time, const QString& name)
{
	_curveBeats->addSong(time, name);
	if (_curveBeats->isVisible())
	{
		showLastTime(time);
	}
}

/**
 * Its measure is already displayed, sometimes on the previous page: the graph does not move.
 */
void GraphSubWindow::onRhythm(int time, const SongRhythm& rhythm)
{
	_curveBeats->addRhythm(time, rhythm);
	if (_curveBeats->isVisible() && !_bReplay)
	{
		scheduleRedraw();
	}
}

void GraphSubWindow::onSection(int time, int type)
{
	_curveBeats->addSection(time, type);
	if (_curveBeats->isVisible())
	{
		showLastTime(time);
	}
}

void GraphSubWindow::onResult(int time, const QString& text)
{
	_curveBeats->addResult(time, text);
	if (_curveBeats->isVisible())
	{
		showLastTime(time);
	}
}

/**
 * Something visible was added at this time.
 */
void GraphSubWindow::showLastTime(int time)
{
	showTime(time);
	updateResetTime(time);
	scheduleRedraw();
}

void GraphSubWindow::onLeftMouseClicked(const QPoint& pos)
{
	int index = _curveHiHatPosition->updateMarkers(pos);
	if (index>=0)
	{
		int position(_curveHiHatPosition->y(index));
		const HiHatInfo info = boost::any_cast<HiHatInfo>(_curveHiHatPosition->getUserData(index));

		boost::format fmtControl("%d (unit), %.3f (unit/s), %.3f (unit/s\xC2\xB2)");
		_curveHiHatPosition->setMarkerInformationLabel((fmtControl%position%info.speed%info.acceleration).str());
	}

	index = _curveHiHatAcceleration->updateMarkers(pos);
	if (index>=0)
	{
		float accel = _curveHiHatAcceleration->y(index)*float(HiHatPedalElement::MAX_ALLOWED_ACCELERATION)/127;
		boost::format fmtAccel("%.3f (unit/s\xC2\xB2)");
		_curveHiHatAcceleration->setMarkerInformationLabel((fmtAccel%accel).str());
	}

	index = _curveLatency->updateMarkers(pos);
	if (index>=0)
	{
		float latency = _curveLatency->y(index);
		boost::format fmtLatency("%d (ms)");
		_curveLatency->setMarkerInformationLabel((fmtLatency%latency).str());
	}

	index = _curveIgnored->updateMarkers(pos);
	if (index>=0)
	{
		_curveIgnored->setMarkerInformationLabel((boost::format("%d")%_curveIgnored->y(index)).str());
	}

	EProPlotCurve::Dict::iterator it = _curves.begin();
	while (it!=_curves.end())
	{
		EProPlotCurve::Dict::value_type& v = *(it++);
		EProPlotCurve* pCurve = v.second;
		index = pCurve->updateMarkers(pos);
		if (index>=0)
		{
			pCurve->setMarkerInformationLabel((boost::format("%d")%pCurve->y(index)).str());
		}
	}

	replot();
}

void GraphSubWindow::onLeftMouseReleased(const QPoint& pos)
{
	const int cross = findCross(pos);
	if (cross>=0)
	{
		emit signalIgnoredHitClicked(boost::any_cast<const MidiMessage&>(_curveIgnored->getUserData(cross)));
	}
}

void GraphSubWindow::showEvent(QShowEvent* pEvent)
{
	_pRedrawTimer->start(_redrawPeriod);
	_bRedrawState = true;
	QWidget::showEvent(pEvent);
}

void GraphSubWindow::hideEvent(QHideEvent* pEvent)
{
	_bRedrawState = false;
	QWidget::hideEvent(pEvent);
}

void GraphSubWindow::onBeatOffsetChanged(int value)
{
	_curveBeats->setOffset(value);
	replot();
}

void GraphSubWindow::onMetronomeDelayChanged(int value)
{
	_curveMetronome->setOffset(value);
	replot();
}

void GraphSubWindow::onSongRhythmsChanged(bool state)
{
	_curveBeats->setRhythmsVisible(state);
	replot();
}

void GraphSubWindow::onSongSectionsChanged(bool state)
{
	_curveBeats->setSectionsVisible(state);
	replot();
}

void GraphSubWindow::onRedrawPeriodChanged(int value)
{
	_redrawPeriod = value;
}

void GraphSubWindow::onRedrawCurves()
{
	_pRedrawTimer->stop();
	replot();
}

void GraphSubWindow::loadCurveVisibility()
{
	setCurveVisibility(_curveHiHatPosition, _pUserSettings->isCurveVisible(UserSettings::CURVE_HIHAT_CONTROL));
	setCurveVisibility(_curveHiHatAcceleration, _pUserSettings->isCurveVisible(UserSettings::CURVE_HIHAT_ACCELERATION));
	setCurveVisibility(_curves[Pad::HIHAT], _pUserSettings->isCurveVisible(UserSettings::CURVE_HIHAT));
	setCurveVisibility(_curves[Pad::OPEN_HIHAT], _pUserSettings->isCurveVisible(UserSettings::CURVE_OPEN_HIHAT));
	setCurveVisibility(_curves[Pad::SIZZLE_HIHAT], _pUserSettings->isCurveVisible(UserSettings::CURVE_SIZZLE_HIHAT));
	setCurveVisibility(_curves[Pad::HIHAT_PEDAL], _pUserSettings->isCurveVisible(UserSettings::CURVE_HIHAT_PEDAL));
	setCurveVisibility(_curves[Pad::RIGHT_CRASH], _pUserSettings->isCurveVisible(UserSettings::CURVE_CRASH));
	setCurveVisibility(_curves[Pad::LEFT_CRASH], _pUserSettings->isCurveVisible(UserSettings::CURVE_LEFT_CRASH));
	setCurveVisibility(_curves[Pad::RIDE], _pUserSettings->isCurveVisible(UserSettings::CURVE_RIDE));
	setCurveVisibility(_curves[Pad::TOM1], _pUserSettings->isCurveVisible(UserSettings::CURVE_TOM1));
	setCurveVisibility(_curves[Pad::TOM2], _pUserSettings->isCurveVisible(UserSettings::CURVE_TOM2));
	setCurveVisibility(_curves[Pad::TOM3], _pUserSettings->isCurveVisible(UserSettings::CURVE_TOM3));
	setCurveVisibility(_curves[Pad::SNARE], _pUserSettings->isCurveVisible(UserSettings::CURVE_SNARE));
	setCurveVisibility(_curves[Pad::BASS_DRUM], _pUserSettings->isCurveVisible(UserSettings::CURVE_BASS_PEDAL));
	setCurveVisibility(_curves[Pad::UNKNOWN], _pUserSettings->isCurveVisible(UserSettings::CURVE_UNKNOWN));
	setCurveVisibility(_curveLatency, _pUserSettings->isCurveVisible(UserSettings::CURVE_LATENCY));
	setCurveVisibility(_curveIgnored, _pUserSettings->isCurveVisible(UserSettings::CURVE_IGNORED));
	setCurveVisibility(_curveBeats, _pUserSettings->isCurveVisible(UserSettings::CURVE_BEATS));
	setCurveVisibility(_curveMetronome, _pUserSettings->isCurveVisible(UserSettings::CURVE_METRONOME));
	_pPlot->setGridVisible(_pUserSettings->isCurveVisible(UserSettings::CURVE_GRID));
}

void GraphSubWindow::saveCurveVisibility()
{
	_pUserSettings->setCurveVisibility(UserSettings::CURVE_HIHAT_CONTROL, _curveHiHatPosition->isVisible());
	_pUserSettings->setCurveVisibility(UserSettings::CURVE_HIHAT_ACCELERATION, _curveHiHatAcceleration->isVisible());
	_pUserSettings->setCurveVisibility(UserSettings::CURVE_HIHAT, _curves[Pad::HIHAT]->isVisible());
	_pUserSettings->setCurveVisibility(UserSettings::CURVE_OPEN_HIHAT, _curves[Pad::OPEN_HIHAT]->isVisible());
	_pUserSettings->setCurveVisibility(UserSettings::CURVE_SIZZLE_HIHAT, _curves[Pad::SIZZLE_HIHAT]->isVisible());
	_pUserSettings->setCurveVisibility(UserSettings::CURVE_HIHAT_PEDAL, _curves[Pad::HIHAT_PEDAL]->isVisible());
	_pUserSettings->setCurveVisibility(UserSettings::CURVE_CRASH, _curves[Pad::RIGHT_CRASH]->isVisible());
	_pUserSettings->setCurveVisibility(UserSettings::CURVE_LEFT_CRASH, _curves[Pad::LEFT_CRASH]->isVisible());
	_pUserSettings->setCurveVisibility(UserSettings::CURVE_RIDE, _curves[Pad::RIDE]->isVisible());
	_pUserSettings->setCurveVisibility(UserSettings::CURVE_TOM1, _curves[Pad::TOM1]->isVisible());
	_pUserSettings->setCurveVisibility(UserSettings::CURVE_TOM2, _curves[Pad::TOM2]->isVisible());
	_pUserSettings->setCurveVisibility(UserSettings::CURVE_TOM3, _curves[Pad::TOM3]->isVisible());
	_pUserSettings->setCurveVisibility(UserSettings::CURVE_SNARE, _curves[Pad::SNARE]->isVisible());
	_pUserSettings->setCurveVisibility(UserSettings::CURVE_BASS_PEDAL, _curves[Pad::BASS_DRUM]->isVisible());
	_pUserSettings->setCurveVisibility(UserSettings::CURVE_UNKNOWN, _curves[Pad::UNKNOWN]->isVisible());
	_pUserSettings->setCurveVisibility(UserSettings::CURVE_LATENCY, _curveLatency->isVisible());
	_pUserSettings->setCurveVisibility(UserSettings::CURVE_IGNORED, _curveIgnored->isVisible());
	_pUserSettings->setCurveVisibility(UserSettings::CURVE_BEATS, _curveBeats->isVisible());
	_pUserSettings->setCurveVisibility(UserSettings::CURVE_METRONOME, _curveMetronome->isVisible());
	_pUserSettings->setCurveVisibility(UserSettings::CURVE_GRID, _pPlot->isGridVisible());
}

void GraphSubWindow::onFootCancelAfterPedalHitActivated(bool state)
{
	HiHatPedalCurve* pPedalCurve = dynamic_cast<HiHatPedalCurve*>(_curves[Pad::HIHAT_PEDAL]);
	pPedalCurve->activateMask(state);
}

void GraphSubWindow::onFootCancelAfterPedalHitMaskTime(int value)
{
	HiHatPedalCurve* pPedalCurve = dynamic_cast<HiHatPedalCurve*>(_curves[Pad::HIHAT_PEDAL]);
	pPedalCurve->setFootCancelMaskTime(value);
}

void GraphSubWindow::onFootCancelAfterPedalHitVelocity(int value)
{
	HiHatPedalCurve* pPedalCurve = dynamic_cast<HiHatPedalCurve*>(_curves[Pad::HIHAT_PEDAL]);
	pPedalCurve->setFootCancelMaskVelocity(value);
}

void GraphSubWindow::onFootCancelActivated(bool state)
{
	_curveHiHatPosition->activateFootCancel(state);
}

void GraphSubWindow::onFootCancelMaskTime(int value)
{
	_curveHiHatPosition->setFootCancelMaskTime(value);
}

void GraphSubWindow::onFootCancelVelocity(int value)
{
	_curveHiHatPosition->setFootCancelMaskVelocity(value);
}

void GraphSubWindow::onHiHatStartMoving(int movingState, int pos, int timestamp)
{
	switch (movingState)
	{
	case HiHatPedalElement::MS_START_OPEN:
		{
			_curveHiHatPosition->addOpenInfo(QPointF(timestamp, pos));
			break;
		}
	case HiHatPedalElement::MS_START_CLOSE:
		{
			_curveHiHatPosition->addCloseInfo(QPointF(timestamp, pos));
			break;
		}
	default:
		{
			break;
		}
	}
}

void GraphSubWindow::onHiHatState(int state)
{
	HiHatPositionCurve::HiHatState hhState= static_cast<HiHatPositionCurve::HiHatState>(state);
	_curveHiHatPosition->setHiHatState(hhState);
}

void GraphSubWindow::onFootCancelStarted(int startTime, int maskLength, int velocity)
{
	_curveHiHatPosition->addFootCancelInfo(startTime, maskLength, velocity);
}

void GraphSubWindow::showHiHatLayers(bool state)
{
	_curveHiHatPosition->showHiHatLayers(state);
}

void GraphSubWindow::showFootCancelLayers(bool state)
{
	_curveHiHatPosition->showFootCancelLayers(state);
}

void GraphSubWindow::showHiHatPedalMaskLayer(bool state)
{
	dynamic_cast<HiHatPedalCurve*>(_curves[Pad::HIHAT_PEDAL])->showMaskLayer(state);
}

void GraphSubWindow::onRectSelection(bool bState)
{
	if (bState)
	{
		//statusBar()->showMessage("[Ctrl + Left Click] to zoom");
	}
	else
	{
		//statusBar()->showMessage("");
	}
}

void GraphSubWindow::onDrumKitLoaded(DrumKitMidiMap* pDrumKit, const boost::filesystem::path&)
{
	const DrumKitMidiMap::Description::Pads& pads = pDrumKit->getDescription().pads;
	DrumKitMidiMap::Description::Pads::const_iterator it = pads.begin();
	while (it!=pads.end())
	{
		const Pad::MidiDescription& padDesc = *(it++);
		if (padDesc.type==Pad::LEFT_CHAMELEON_CRASH || padDesc.type==Pad::RIGHT_CHAMELEON_CRASH)
		{
			continue; // Curve shared with the crash on the same side
		}

		EProPlotCurve::Dict::const_iterator itCurve = _curves.find(padDesc.type);
		if (itCurve!=_curves.end())
		{
			itCurve->second->setColor(QColor(padDesc.color));
			itCurve->second->setTitle(Pad::getName(padDesc.type));
		}
	}

	updatePads();

	DrumKitMidiMap::Description::Pads::const_iterator itClosedHiHat = std::find_if(pads.begin(), pads.end(), boost::bind(&Pad::MidiDescription::type, _1)==Pad::HIHAT);
	if (itClosedHiHat!=pads.end())
	{
		_curveHiHatPosition->setClosedColor(QColor(itClosedHiHat->color));
	}

	DrumKitMidiMap::Description::Pads::const_iterator itOpenHiHat = std::find_if(pads.begin(), pads.end(), boost::bind(&Pad::MidiDescription::type, _1)==Pad::RIDE);
	if (itOpenHiHat!=pads.end())
	{
		_curveHiHatPosition->setOpenedColor(QColor(itOpenHiHat->color));
	}
}

void GraphSubWindow::onTimeChange(int ms)
{
	const QwtScaleDiv& scaleDiv = _pPlot->axisScaleDiv(QwtPlot::xBottom);
	const int minValue = scaleDiv.interval().minValue();
	const int maxValue = scaleDiv.interval().maxValue();

	_pPlotMarker->setVisible(true);
	_pPlotMarker->setValue(ms, 0);
	_pPlot->replot();

	if (ms<=minValue)
	{
		_pPlot->setAxisScale(QwtPlot::xBottom, ms, maxValue-(minValue-ms));
	}
	else if (ms >=maxValue)
	{
		_pPlot->setAxisScale(QwtPlot::xBottom, minValue+(ms-maxValue), ms);
	}
}

void GraphSubWindow::keyPressEvent(QKeyEvent* pEvent)
{
	int offset = 100;
	Qt::KeyboardModifiers kbModifiers = pEvent->modifiers();
	if (kbModifiers & Qt::ControlModifier)
	{
		offset *= 10;
	}

	switch (pEvent->key())
	{
	case Qt::Key_Left:
		{
			emit signalTimeOffset(-offset);
			break;
		}
	case Qt::Key_Right:
		{
			emit signalTimeOffset(offset);
			break;
		}
	}
	QWidget::keyPressEvent(pEvent);
}
