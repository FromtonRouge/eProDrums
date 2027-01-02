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

#include <QtCore/QStringList>
#include <QtWidgets/QWidget>

#include "EProPlotCurve.h"
#include "MidiMessage.h"

#include <qwt_interval.h>

#include <boost/filesystem.hpp>

class BeatCurve;
struct SongRhythm;
class EProPlot;
class EProPlotZoomer;
class PadMonitor;
class HiHatPositionCurve;
class QTimer;
class DrumKitMidiMap;
struct UserSettings;
class QwtPlotMarker;
class QwtPlotItem;
class QwtScaleMap;

/**
 * GraphSubWindow.
 */
class GraphSubWindow : public QWidget
{
	Q_OBJECT

signals:
	void signalTimeOffset(int offset);

	/// The user has clicked on the cross of an ignored hit
	void signalIgnoredHitClicked(const MidiMessage&);

	/// The songs and beats are shown or hidden
	void signalBeatsVisible(bool);

	/// The user has shown or hidden the pads with the menu
	/// The user has shown or hidden a curve or the grid, the user settings are up to date
	void signalCurveVisibilityChanged();
	void signalPadsVisible(bool);

	/// The user has moved a lane
	void signalLaneOrderChanged(const QStringList& keys);

public:
	GraphSubWindow(UserSettings* pUserSettings, QWidget* pParent = NULL);
	virtual ~GraphSubWindow();

	void replot();
	void clearPlots();

	/// To call before and after a replay: the graph does not follow the time meanwhile
	void beginReplay();
	/// @param startTime First time to display, -1 to keep the zone displayed before the replay
	void endReplay(int startTime);
	void setCurveVisibility(EProPlotCurve* pCurve, bool state);

	/// Zone of the time axis, in ms
	void showZone(int begin, int end);

	/// One second around this time, with the line of the cursor on it
	void showMoment(int time);

	/**
	 * A frame around some hits, in the middle of the graph. It stays until hideHits() or the next ones.
	 * @param around Duration to display, in ms
	 * @param pads Types of the pads of these hits
	 */
	void showHits(int begin, int end, int around, const std::vector<int>& pads, const QString& text);

	/// Only the frame: the graph does not move
	void frameHits(int begin, int end, const std::vector<int>& pads, const QString& text);
	void hideHits();

	/**
	 * Place of a part of the graph in this widget, for a guide.
	 * @param pads Types of the pads whose lanes are taken, empty for the full height
	 * @return Empty if these times or these lanes are not displayed
	 */
	QRectF getZoneRect(int begin, int end, const std::vector<int>& pads) const;

	/**
	 * Place in this widget of the hit of one of these pads which is the closest to a time.
	 * @param tolerance In ms, around the time
	 * @return false if there is no such hit, or if it is not displayed
	 */
	bool getHitPosition(const std::vector<int>& pads, int time, int tolerance, QPointF& rPosition) const;

	/**
	 * Analyses of the session: a line with the name of each one, and the part of the session of the one which is displayed.
	 * @param marks Time in ms and name
	 * @param zoneEnd No zone if it is not after zoneBegin
	 */
	void setAnalyses(const std::vector<std::pair<int, QString>>& marks, int zoneBegin, int zoneEnd);

	void loadCurveVisibility();
	void saveCurveVisibility();

	/// One lane for each pad, or everything on the same scale
	void setLanesVisible(bool state);
	/// Pads over the graph, lit by the hits
	void setPadsVisible(bool state);

	/// The pads over the graph have the same order
	void setLaneOrder(const QStringList& keys);

	void showHiHatLayers(bool state);
	void showFootCancelLayers(bool state);
	void showHiHatPedalMaskLayer(bool state);

	void onCurveWindowLengthChanged(int value);
	/// @param state true to keep the latest hit on the right, false to fill the graph page by page
	void onContinuousScrollingChanged(bool state);
	void onRedrawPeriodChanged(int value);
	void onBeatOffsetChanged(int value);
	void onMetronomeDelayChanged(int value);
	void onSongRhythmsChanged(bool state);
	void onSongSectionsChanged(bool state);
	void onFootCancelActivated(bool state);
	void onFootCancelMaskTime(int value);
	void onFootCancelVelocity(int value);
	void onFootCancelAfterPedalHitActivated(bool state);
	void onFootCancelAfterPedalHitMaskTime(int value);
	void onFootCancelAfterPedalHitVelocity(int value);
	void onDrumKitLoaded(DrumKitMidiMap* pDrumKit, const boost::filesystem::path&);

public Q_SLOTS:
	void onTimeChange(int ms);
	void onUpdatePlot(const MidiMessage&);
	void onHitIgnored(const MidiMessage&);
	void onBeat(int time, int type, int source);
	void onSong(int time, const QString& name);
	void onRhythm(int time, const SongRhythm&);
	void onSection(int time, int type);
	void onResult(int time, const QString& text); ///< At the end of a song
	void onLeftMouseClicked(const QPoint&);
	void onLeftMouseReleased(const QPoint&);
	void onRedrawCurves();
	void onHiHatStartMoving(int movingState, int pos, int timestamp);
	void onHiHatState(int state);
	void onFootCancelStarted(int startTime, int maskLength, int velocity);
	void onRectSelection(bool);

private:
	QString getInfo(const QPointF& point, const QPoint& pointInPixel) const;
	void createLanes();
	void updatePads();
	int findHit(const EProPlotCurve* pCurve, const QPointF& point, const QPoint& pointInPixel, int& rMinDistance) const;
	int findCross(const QPoint& pointInPixel) const;
	void showTime(int time);
	void showLastTime(int time);
	/// Time on the left of the graph when the latest hit is on the right
	double getScrollingStart(double length) const;
	void updateResetTime(int time);
	void scheduleRedraw();

	virtual void showEvent(QShowEvent* pEvent);
	virtual void hideEvent(QHideEvent* pEvent);
	virtual void keyPressEvent(QKeyEvent* pEvent);

private:
	std::pair<double, double> getLanes(const std::vector<int>& pads, const QwtScaleMap& yMap, const QRectF& canvas) const;

private:
	UserSettings*		_pUserSettings;

	EProPlot*			_pPlot;
	EProPlotZoomer*		_pPlotZoomer;
	PadMonitor*			_pPadMonitor;
	std::vector<int>	_padTypes;		///< Pad::Type of each pad over the graph

	bool				_bRedrawState;
	bool				_bReplay;
	int					_replayStartTime;
	bool				_bContinuousScrolling;
	int					_latestTime;	///< Of the hits, the pedal and the visible beats, 0 without the drum kit
	QwtInterval			_timesBeforeReplay;
	QwtInterval			_valuesBeforeReplay;
	QTimer*				_pRedrawTimer;
	int					_redrawPeriod;

	HiHatPositionCurve*	_curveHiHatPosition;
	EProPlotCurve*		_curveHiHatAcceleration;
	EProPlotCurve*		_curveLatency;
	EProPlotCurve*		_curveIgnored;	///< Hits not sent, hidden by default
	BeatCurve*			_curveMetronome;
	BeatCurve*			_curveBeats;	///< Songs and beats, hidden by default
	EProPlotCurve::Dict	_curves;

	QwtPlotMarker*		_pPlotMarker;
	std::vector<QwtPlotItem*>	_analysisItems;	///< See setAnalyses()
	QwtPlotItem*				_pFrameHits = nullptr;	///< See showHits()
};
