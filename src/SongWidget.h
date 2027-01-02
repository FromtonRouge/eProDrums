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

#include "SongComparison.h"
#include "SongHardSpots.h"
#include "SongReport.h"

#include <QtWidgets/QWidget>

class ColumnFlow;
class MidiMessage;
class SongBarStrip;
class QComboBox;
class QGridLayout;
class QLabel;
class QPushButton;
class QToolButton;
class QTreeWidget;
class QVBoxLayout;

/**
 * Percentages of the last times that this song was played, the last one is green. A click on an older one compares it with the last one.
 */
class SongAttemptsView : public QWidget
{
	Q_OBJECT

signals:
	/// @param index In the attempts
	void signalClicked(int index);

public:
	explicit SongAttemptsView(QWidget* pParent=nullptr);

	void setAttempts(const std::vector<SongResult::Attempt>& attempts);

	/// @param index Attempt which is compared with the last one: it has a frame. -1 for none
	void setCompared(int index);

	/// @param bComparable False if a click on an attempt does nothing: the song has no details
	void setComparable(bool bComparable) {_bComparable = bComparable;}

	/// @return Index of the attempt at this place, -1 if there is none
	int getAttempt(const QPoint& position) const;

	/// @return Date and percentage of the attempt at this place, and what a click does. Empty if there is none
	QString getToolTip(const QPoint& position) const;

	QSize sizeHint() const override;
	QSize minimumSizeHint() const override;

protected:
	void paintEvent(QPaintEvent*) override;
	void mouseReleaseEvent(QMouseEvent* pEvent) override;
	bool event(QEvent* pEvent) override;

private:
	/// Place of the bars: left of the first one and width of each one
	void getBars(QRectF& rArea, double& rLeft, double& rStep) const;

private:
	std::vector<SongResult::Attempt>	_attempts;
	int									_compared;
	bool								_bComparable;
};

/**
 * From the beginning to the end of the song: early or late, missed notes and extra hits.
 */
class SongCurveView : public QWidget
{
	Q_OBJECT

public:
	explicit SongCurveView(QWidget* pParent=nullptr);

	void setReport(const SongReport& report);

	/// @return Text of the tooltip, empty if there is nothing here
	QString getText(const QPoint& position) const;

	/// @return "Average: 9 ms late" for the whole song, empty if no hit was compared with its note
	QString getAverageText() const;

	QSize sizeHint() const override;
	QSize minimumSizeHint() const override;

protected:
	void paintEvent(QPaintEvent*) override;
	bool event(QEvent* pEvent) override;

private:
	QRectF getArea() const;
	double getX(double time) const;

private:
	SongReport	_report;
	int			_range;	///< In ms
};

/**
 * Report of the last song played in YARG, see SongReport.
 */
class SongWidget : public QWidget
{
	Q_OBJECT

signals:
	/// The answer is given to setReport()
	/// @param play 0 for the last song played, 1 for the one before...
	void signalReportRequested(int play);

	/// Same thing with a play which is already known
	void signalResultRequested(const SongResult& result);

	/// Another report is displayed
	void signalReport();

	/// Exercises are needed for some bars of getReport(), from 1
	void signalPractice(int firstBar, int lastBar);

	/// Only the score of some bars is needed, to read it
	void signalBars(int firstBar, int lastBar);

	/// The score of the whole song is needed
	void signalScore();

	/// The name of the song is clicked
	void signalSongClicked();

	/// The report of an older attempt of this song is needed: the answer is given to setComparison()
	/// @param key See SongResult::getKey()
	void signalComparisonRequested(const QString& key);

	/// The reports of the older attempts of this song are needed: the answer is given to setHardSpots()
	/// @param keys See SongResult::getKey(). @param songPath The one of the report
	void signalHardSpotsRequested(const QStringList& keys, const QString& songPath);

public:
	explicit SongWidget(QWidget* pParent=nullptr);

	/// @param play -1 if the song was just played
	/// @param key See SongResult::getKey(), empty if only the number was given
	void setReport(const SongReport& report, int play, const QString& key=QString());
	const SongReport& getReport() const {return _report;}

	/// Compares the song with one of its older attempts, see SongComparison
	/// @param key See SongResult::Attempt. Empty: no comparison
	void compare(const QString& key);

	/// @param before Report of the older attempt, not valid if it is not found
	void setComparison(const SongReport& before, const QString& key);
	const SongComparison& getComparison() const {return _comparison;}

	/// @param older Reports of the older attempts. @param key The report they were asked for
	void setHardSpots(const std::vector<SongReport>& older, const QString& key);
	const SongHardSpots& getHardSpots() const {return _hardSpots;}

	/// Another song is needed, see signalReportRequested()
	void request(int play);
	void request(const SongResult& result);

public slots:
	/// A new song begins
	void onSong();

	void onHitIgnored(const MidiMessage& message);

protected:
	void showEvent(QShowEvent* pEvent) override;

private:
	void updateReport();
	void updatePassages();
	void addBarButtons(QGridLayout* pLayout, int row, int firstBar, int lastBar, const char* szName);
	void updateAttempts();
	void updateComparison();
	void requestHardSpots();
	void updateHardSpots();
	QLabel* addTitle(const QString& text);

private:
	SongReport			_report;
	int					_play;			///< Song displayed, 0 for the last one
	int					_requestedPlay;	///< -1 if nothing is expected
	QString				_requestedKey;	///< Empty if a number is expected
	int					_ignoredCount;	///< Hits removed since the beginning of the song
	int					_reportIgnoredCount; ///< -1 if it is not known
	bool				_bRequested;	///< At least once
	SongComparison		_comparison;	///< Not valid if the song is not compared, or if it can not be
	QString				_comparisonKey;	///< Older attempt chosen by the user, empty for none
	QString				_comparedKey;	///< Report for which the older attempt was asked
	bool				_bComparing;	///< The older attempt is being read
	SongHardSpots		_hardSpots;		///< Bars missed in most of the attempts
	QString				_hardSpotsKey;	///< Report for which the older attempts were asked
	bool				_bHardSpots;	///< The older attempts are being read

	ColumnFlow*			_pFlow;
	QVBoxLayout*		_pLayout;
	QLabel*				_pLabelCover;
	QLabel*				_pLabelSong;
	QLabel*				_pLabelMode;
	QLabel*				_pLabelInfo;	///< Year and charter
	QPushButton*			_pButtonScore;
	QToolButton*		_pButtonPrevious;
	QToolButton*		_pButtonNext;
	QLabel*				_pLabelPercent;
	QLabel*				_pLabelStars;
	QLabel*				_pLabelRecord;
	QWidget*			_pCards;
	std::vector<QLabel*> _values;		///< In the cards
	QWidget*			_pAdvice;
	QGridLayout*		_pLayoutPassages;
	QLabel*				_pLabelAdvice;
	QLabel*				_pTitleAttempts;
	SongAttemptsView*	_pAttempts;
	QWidget*			_pHardSpots;
	QLabel*				_pLabelHardSpots;
	SongBarStrip*		_pBarStrip;		///< All the bars of the song
	QGridLayout*		_pLayoutHardSpots;
	QLabel*				_pLabelCompare;
	QComboBox*			_pComboCompare;
	QWidget*			_pComparison;
	QLabel*				_pLabelComparison;
	QGridLayout*		_pLayoutChanges;
	QLabel*				_pTitleCurve;
	SongCurveView*		_pCurve;
	QLabel*				_pTitlePads;
	QTreeWidget*		_pTreePads;
	QLabel*				_pTitleParts;
	QTreeWidget*		_pTreeParts;
	QLabel*				_pLabelDetails;
};
