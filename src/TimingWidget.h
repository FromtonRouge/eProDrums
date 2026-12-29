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

#include "TimingStats.h"

#include <QtGui/QColor>
#include <QtWidgets/QWidget>

#include <map>

class MidiMessage;
class QLabel;
class QTimer;
class QTreeWidget;

/**
 * Distribution of the hits around the beat: early on the left, late on the right.
 */
class TimingDistribution : public QWidget
{
	Q_OBJECT

public:
	explicit TimingDistribution(QWidget* pParent=nullptr);

	void setReport(const TimingStats::Report& report);

	/// Greatest difference displayed, in ms
	int getRange() const {return _range;}

	QSize sizeHint() const override;
	QSize minimumSizeHint() const override;

protected:
	void paintEvent(QPaintEvent*) override;

private:
	TimingStats::Report	_report;
	int					_range;
};

/**
 * Are the hits early or late? Computed again a few times per second while playing.
 */
class TimingWidget : public QWidget
{
	Q_OBJECT

public:
	explicit TimingWidget(QWidget* pParent=nullptr);

	void setPadColors(const std::map<int, QColor>& colors);
	void setSongOffset(int offset);
	void setMetronomeOffset(int offset);

	/// Hits needed to compute the sound delay
	static const int MIN_DELAY_HITS = TimingStats::MIN_OFFSET_HITS;

	/**
	 * Average of the hits played with the sound of the metronome: in the silent measures, the user does not follow the clicks.
	 * @return false if there are not enough hits, or if they are compared with a song
	 */
	bool getMetronomeAverage(double& rAverage) const;

	TimingStats::Report getReport() const {return _stats.compute();}

	/// See TimingStats::findSongOffset
	bool findSongOffset(int& rOffset) const {return _stats.findSongOffset(rOffset);}

	/// @return for example "12 ms late, regularity +- 15 ms", empty if there are not enough hits compared with the song
	QString getSongText() const;

	/// @return for example "12 ms late"
	static QString getText(double average);

public slots:
	void clear();
	void onHit(const MidiMessage& message);
	void onBeat(int time, int type, int source);
	void onSong();

	/// Compute and display the result now
	void updateReport();

protected:
	void showEvent(QShowEvent* pEvent) override;

private:
	void scheduleUpdate();
	void addRow(const QString& name, const TimingStats::Stats& stats, const QColor& color=QColor());

private:
	TimingStats				_stats;
	std::map<int, QColor>	_padColors;
	QTimer*					_pTimer;
	QLabel*					_pLabelAverage;
	QLabel*					_pLabelRegularity;
	TimingDistribution*		_pDistribution;
	QTreeWidget*			_pTree;
	QLabel*					_pLabelDetails;
};
