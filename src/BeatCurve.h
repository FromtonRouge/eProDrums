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

#include "EProPlotCurve.h"
#include "SongTempo.h"

#include <functional>
#include <utility>
#include <vector>

/**
 * Beats of the metronome, or songs played in YARG: the beats are vertical lines behind the hits, the beginning of a song is a marker with its name.
 */
class BeatCurve : public EProPlotCurve
{
public:
	BeatCurve(const std::string& szName, const QColor& color, QwtPlot* pPlot);
	virtual ~BeatCurve();

	/// @param type See MidiSession::BeatType, BEAT_SILENT and BEAT_START
	void addBeat(int time, int type);

	/// By default the numbers also start again after a long silence. Not for the metronome: its beats can be very slow, and it uses BEAT_START
	void setNewStartAfterSilence(bool state) {_bNewStartAfterSilence = state;}

	/// Added to the times of the beats when they are drawn, in ms
	void setOffset(int offset) {_offset = offset;}
	int getOffset() const {return _offset;}

	/// @param name Empty if it is not known
	void addSong(int time, const QString& name);
	int getSongCount() const;
	QString getSongName(int index) const;

	/// End of a song, displayed like its beginning
	void addResult(int time, const QString& text);
	int getResultCount() const;
	QString getResult(int index) const;

	/// Tempo and time signature from this measure, displayed at the top of its line and at the top of the first finished measure of the graph
	void addRhythm(int time, const SongRhythm& rhythm);

	/// Beginning of a verse or a chorus, see MidiSession::SectionType
	void addSection(int time, int type);
	/// @return Time without the offset and type
	const std::vector<std::pair<int, int>>& getSections() const {return _sections;}

	/// They are still recorded when they are hidden
	void setRhythmsVisible(bool state) {_bRhythmsVisible = state;}
	void setSectionsVisible(bool state) {_bSectionsVisible = state;}

	struct Label
	{
		int		time;	///< With the offset
		QString	text;
	};
	/// @return Rhythms to display between these two times, sorted. The first one can be a reminder of a previous change
	std::vector<Label> getRhythmLabels(double begin, double end, bool& rReminder) const;

	/// Numbers of the measures and beats, displayed over the lanes
	void setNumbersVisible(bool state) {_bNumbersVisible = state;}
	/// @return Like "13.2", empty for a click between two beats
	QString getNumber(int index) const;

	virtual void clear();
	virtual void setVisible(bool state);

	/// Called when the curve is shown or hidden
	void setVisibilityListener(const std::function<void(bool)>& listener) {_visibilityListener = listener;}

protected:
	virtual void drawSeries(QPainter* pPainter, const QwtScaleMap& xMap, const QwtScaleMap& yMap, const QRectF& canvasRect, int from, int to) const;

private:
	bool hasNumbers() const;

private:
	class SongLayer;
	SongLayer* _pSongLayer;
	int _offset;
	bool _bRhythmsVisible;
	bool _bSectionsVisible;
	bool _bNumbersVisible;
	bool _bNewSong; ///< The numbers start again
	int _lastMeasure; ///< Index of the first beat of the measure not finished yet, -1 if there is none
	bool _bNewStartAfterSilence;
	std::vector<std::pair<int, int>> _numbers; ///< Measure and beat of each point
	std::vector<std::pair<int, int>> _sections;
	std::vector<std::pair<int, SongRhythm>> _rhythms; ///< Time and rhythm, sorted
	std::function<void(bool)> _visibilityListener;
};
