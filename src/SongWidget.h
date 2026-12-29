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

#include "SongReport.h"

#include <QtWidgets/QWidget>

class MidiMessage;
class QGridLayout;
class QLabel;
class QPushButton;
class QToolButton;
class QTreeWidget;
class QVBoxLayout;

/**
 * Percentages of the last times that this song was played, the last one is green.
 */
class SongAttemptsView : public QWidget
{
	Q_OBJECT

public:
	explicit SongAttemptsView(QWidget* pParent=nullptr);

	void setAttempts(const std::vector<SongResult::Attempt>& attempts);

	QSize sizeHint() const override;
	QSize minimumSizeHint() const override;

protected:
	void paintEvent(QPaintEvent*) override;

private:
	std::vector<SongResult::Attempt> _attempts;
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

	/// The score of the whole song is needed
	void signalScore();

public:
	explicit SongWidget(QWidget* pParent=nullptr);

	/// @param play -1 if the song was just played
	/// @param key See SongResult::getKey(), empty if only the number was given
	void setReport(const SongReport& report, int play, const QString& key=QString());
	const SongReport& getReport() const {return _report;}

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
	QLabel* addTitle(const QString& text);

private:
	SongReport			_report;
	int					_play;			///< Song displayed, 0 for the last one
	int					_requestedPlay;	///< -1 if nothing is expected
	QString				_requestedKey;	///< Empty if a number is expected
	int					_ignoredCount;	///< Hits removed since the beginning of the song
	int					_reportIgnoredCount; ///< -1 if it is not known
	bool				_bRequested;	///< At least once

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
	QLabel*				_pTitleCurve;
	SongCurveView*		_pCurve;
	QLabel*				_pTitlePads;
	QTreeWidget*		_pTreePads;
	QLabel*				_pTitleParts;
	QTreeWidget*		_pTreeParts;
	QLabel*				_pLabelDetails;
};
