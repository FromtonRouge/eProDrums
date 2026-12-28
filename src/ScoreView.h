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

#include <QtCore/QTimer>
#include <QtGui/QPixmap>
#include <QtWidgets/QAbstractScrollArea>

#include <map>
#include <memory>
#include <vector>

class ExerciseReportView;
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

	/// The score must be added to the list, see setAddVisible()
	void signalAdd();

public:
	explicit ScoreView(ExercisePlayer* pPlayer, QWidget* pParent=nullptr);
	virtual ~ScoreView();

	/// Colors of the notes during the exercise. They are always visible when it is finished
	void setLiveColors(bool state);

	/// The drawing uses the whole width, but the next lines stay visible
	void setFullScreen(bool state);

	/// Displayed only if there is no score
	/// @param text Empty for the default one
	/// @param button Under the text, empty if there is none
	void setMessage(const QString& text, const QString& button);

	/// Under the score
	ExerciseReportView* getReportView() const {return _pReport;}
	void setReportVisible(bool state);
	bool isReportVisible() const {return _bReport;}

	/// "This score is not in the pack", above the score
	void setAddVisible(bool state);

	void print(QPrinter& rPrinter) const;

	/// @return Line of the cursor in the drawing, null if this moment is not found
	QLineF getCursor(double drawnMoment) const;

	static QColor getColor(ScoreMatcher::Status status);

public slots:
	void onScoreChanged();
	void onStateChanged();

protected:
	virtual void paintEvent(QPaintEvent* pEvent);
	virtual void resizeEvent(QResizeEvent* pEvent);
	virtual bool viewportEvent(QEvent* pEvent);

private:
	/// One line of the drawing
	struct System
	{
		QRectF						staff;
		double						begin;	///< Moments
		double						end;
		std::vector<QPointF>		points;	///< x: moment, y: horizontal position
	};

	void readDrawing();
	void updateLayout();
	void updateButton();
	void updateReport();
	void drawBars(QPainter& rPainter, int firstBar, int lastBar, const QColor& color) const;
	int getSystem(double drawnMoment) const;
	QRectF toView(const QRectF& rect) const;	///< From the drawing
	const QPixmap& getColoredNote(int index, ScoreMatcher::Status status);
	void showSystem(int system);
	QString getToolTip(const QPoint& position) const;

private:
	ExercisePlayer*					_pPlayer;
	QString							_message;
	QPushButton*					_pButton;
	QFrame*							_pAdd;
	bool							_bAdd;
	ExerciseReportView*				_pReport;
	bool							_bReport;
	std::unique_ptr<QSvgRenderer>	_pRenderer;
	std::map<int, QRectF>			_notes;		///< Position of the note heads, by index
	std::vector<System>				_systems;
	QPixmap							_page;
	std::map<std::pair<int, int>, QPixmap> _coloredNotes;
	QTimer							_timer;
	double							_scale;
	int								_left;		///< Of the paper
	int								_top;		///< Of the drawing, under the title
	bool							_bLiveColors;
	bool							_bFullScreen;
	int								_lastSystem;
};
