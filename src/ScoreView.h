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

#include "ExercisePlayer.h"

#include <QtCore/QElapsedTimer>
#include <QtCore/QTimer>
#include <QtGui/QPixmap>
#include <QtWidgets/QAbstractScrollArea>

#include <limits>
#include <map>
#include <memory>
#include <vector>

class ExerciseReportView;
class QLabel;
class QPrinter;
class QPushButton;
class QSvgRenderer;

/**
 * Score of the exercise with a cursor, and the color of each note after it is played. The paper is always white.
 */
class ScoreView : public QAbstractScrollArea
{
	Q_OBJECT

signals:
	/// See setMessage()
	void signalButton();
	void signalOtherButton();

	/// The score must be added to the list, see setAddVisible()
	void signalAdd();

	/// The user does not want to wait, see showProgress()
	void signalCancel();

	/// See setSelection()
	void signalSelectionChanged();

	void signalFullScreenChanged();

	/// The report is displayed or hidden, or its height has changed
	void signalReportChanged();

public:
	explicit ScoreView(ExercisePlayer* pPlayer, QWidget* pParent=nullptr);
	virtual ~ScoreView();

	/// Colors of the notes during the exercise. They are always visible when it is finished
	/// @return Place of the red cross, in the view
	QRectF getRestHitRect(const ExercisePlayer::RestHit& hit) const;

	void setLiveColors(bool state);

	/// The drawing uses the whole width, but the next lines stay visible
	void setFullScreen(bool state);

	/// The bars which are played have a color only in a loop: the musicians go on until the end
	void setRehearsed(bool state) {_bRehearsed = state;}
	bool isFullScreen() const {return _bFullScreen;}

	/// On the full screen, the mouse disappears when it does not move
	void setMouseHidden(bool state);

	/// Displayed only if there is no score
	/// @param text Empty for the default one
	/// @param button Under the text, empty if there is none
	void setMessage(const QString& text, const QString& button, const QString& otherButton);

	/// A score is being drawn: in the center, with the time and a button to cancel, even if there is a score
	/// @param text Empty when it is finished
	void showProgress(const QString& text);

	/**
	 * Where the user wants to begin: they click on a bar, and with Shift on the last one. It disappears with another score.
	 * @param firstBar Index in the drawing, -1 for the whole score
	 * @param lastBar -1: until the end
	 */
	void setSelection(int firstBar, int lastBar);

	/// @param note In the notes of the score
	/// @return Where its result is displayed in the viewport: on the note, or in the bar with the sign % which repeats it
	QRectF getNoteRect(int note) const;

	/// Moves the score if this bar is not visible
	void showBar(int bar);
	int getFirstBar() const {return _firstBar;}
	int getLastBar() const {return _lastBar;}

	/// @return Place of a bar in the window, null if it does not exist
	QRectF getBarRect(int bar) const;

	/// Under the score
	ExerciseReportView* getReportView() const {return _pReport;}
	/// @param bScroll The bars to work on must be visible
	void setReportVisible(bool state, bool bScroll=true);
	bool isReportVisible() const {return _bReport;}
	int getReportHeight() const {return viewportMargins().bottom();}

	/// "This score is not in the pack", above the score
	void setAddVisible(bool state);

	void print(QPrinter& rPrinter) const;

	/// @param end In the drawing: the cursor stops at this bar line
	/// @return Line of the cursor in the drawing, null if this moment is not found
	QLineF getCursor(double drawnMoment, double end=std::numeric_limits<double>::max()) const;

	/// @param moment Of the performance
	/// @return Cursor while playing: it does not go towards the next bar if it is not the next one to play
	QLineF getPlayedCursor(double moment) const;

	/**
	 * What is displayed on the cursor: "2/4" for the second time of the same bar.
	 * @return Repetition of the exercise and repeat in the score, empty if they are played once
	 */
	std::pair<QString, QString> getCounters(const ExercisePlayer::Position& position) const;

	/// Place of the exercise in its folder, only on the full screen
	void setNumber(const QString& text);
	const QString& getNumber() const {return _number;}

	/// Small text on the score, empty for none
	void setHint(const QString& text);
	const QString& getHint() const {return _hint;}

	static QColor getColor(ScoreMatcher::Status status);

public slots:
	void onScoreChanged();
	void onStateChanged();

protected:
	virtual void paintEvent(QPaintEvent* pEvent);
	virtual void resizeEvent(QResizeEvent* pEvent);
	virtual bool viewportEvent(QEvent* pEvent);
	virtual void mousePressEvent(QMouseEvent* pEvent);
	virtual void mouseMoveEvent(QMouseEvent* pEvent);
	virtual void mouseReleaseEvent(QMouseEvent* pEvent);
	virtual void mouseDoubleClickEvent(QMouseEvent* pEvent);

private:
	/// One line of the drawing
	struct System
	{
		QRectF						staff;
		double						begin;	///< Moments
		double						end;
		std::vector<QPointF>		points;	///< x: moment, y: horizontal position
		std::vector<QPointF>		bars;	///< Same thing for the bar lines
	};

	/// Where the result of a played note is displayed, in the drawing
	struct Place
	{
		QRectF	rect;		///< Empty if the note is not drawn
		int		repeat;		///< 0: on the note. Otherwise a point in a bar with the sign %, whose notes are not drawn: identifies its moment
	};

	void readDrawing();
	void readPlaces();
	void updateLayout();
	void updateButton();
	void updateReport();
	void createProgress();
	void updateProgress();
	std::pair<int, int> getPlayedMeasures() const;	///< Of the performance
	void drawCounters(QPainter& rPainter, const QRectF& cursor, const ExercisePlayer::Position& position) const;
	void drawBars(QPainter& rPainter, int firstBar, int lastBar, const QColor& color) const;
	void drawSelection(QPainter& rPainter) const;
	int getBarAt(const QPointF& position) const;	///< -1 if there is none, or if the user plays
	void setHoveredBar(int bar);
	int getMargin() const;							///< Around the paper, in pixels
	int getPadding() const;							///< In the paper
	int getSystem(double drawnMoment) const;
	QRectF toView(const QRectF& rect) const;	///< From the drawing
	void drawRestHits(QPainter& rPainter) const;
	const QPixmap& getColoredNote(int index, ScoreMatcher::Status status);
	void showSystem(int system);
	QString getToolTip(const QPoint& position) const;

private:
	ExercisePlayer*					_pPlayer;
	QString							_message;
	QString							_number;
	QString							_hint;
	QPushButton*					_pButton;
	QPushButton*					_pOtherButton;
	QFrame*							_pProgress;
	QLabel*							_pLabelProgress;
	QLabel*							_pLabelElapsed;
	QTimer							_timerElapsed;
	QElapsedTimer					_elapsed;
	QFrame*							_pAdd;
	bool							_bAdd;
	ExerciseReportView*				_pReport;
	bool							_bReport;
	bool							_bMargins;	///< Being changed
	std::unique_ptr<QSvgRenderer>	_pRenderer;
	std::map<int, QRectF>			_notes;		///< Position of the note heads, by index
	std::vector<Place>				_places;	///< Of each note of the score
	std::vector<System>				_systems;
	std::map<int, double>			_heights;	///< Of the notes of each instrument, from the middle of the staff
	QPixmap							_page;
	std::map<std::pair<int, int>, QPixmap> _coloredNotes;
	QTimer							_timer;
	double							_scale;
	int								_left;		///< Of the paper
	int								_top;		///< Of the drawing, under the title
	bool							_bLiveColors;
	bool							_bFullScreen;
	bool							_bRehearsed = false;	///< See setRehearsed()
	int								_lastSystem;
	int								_firstBar;	///< See setSelection()
	int								_lastBar;
	int								_hoveredBar;
	int								_pressedBar;
	bool							_bDragged;	///< The user chooses several bars
};
