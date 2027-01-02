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

#include <QtCore/QJsonObject>
#include <QtCore/QPointer>
#include <QtCore/QRectF>
#include <QtCore/QString>
#include <QtWidgets/QWidget>

#include <functional>
#include <map>
#include <vector>

class GraphSubWindow;
class QDockWidget;
class ScoreView;

/**
 * What a bubble of a guide shows: a widget found by its name or its text, a panel, an action of a menu, a point,
 * a part of the graph or some notes of the score. It is described in json, and looked for in the windows which are open.
 */
namespace GuideTarget
{
	/// Mark drawn on the target
	enum Shape
	{
		NONE,
		FRAME,	///< Around a widget, an item, an action or an area
		PANEL,	///< Around a whole panel
		POINT,	///< A place given by its coordinates
		RINGS,	///< One ring for each note or each point of a curve
		ZONE,	///< A band of the graph
		FRAMES	///< One frame for each line of a score, around bars or notes which follow each other
	};

	/// Where a target is on the screen
	struct Place
	{
		QPointer<QWidget>	pHost;				///< Window in which the marks are drawn
		Shape				shape = NONE;
		std::vector<QRectF>	rects;				///< In the host: one rectangle, or one for each ring or each frame
		bool				bPaper = false;		///< On the white page of a score: the mark is dark
		bool				bOnTheWay = false;	///< A menu to open before the action which is asked
		QString				error;				///< Why nothing is found

		bool isFound() const {return pHost && shape!=NONE && !rects.empty();}
		QRectF getBounds() const;
		bool operator==(const Place& other) const {return pHost==other.pHost && shape==other.shape && rects==other.rects;}
		bool operator!=(const Place& other) const {return !(*this==other);}
	};

	/// What the search needs from the application
	struct Context
	{
		QWidget*								pWindow = nullptr;	///< Main window, or the score on the full screen
		QWidget*								pCovered = nullptr;	///< Main window when it is behind the score on the full screen: nothing of it is on the screen
		std::map<QString, QDockWidget*>			panels;				///< By the name used by the assistants
		QWidget*								pCenter = nullptr;	///< Graph, score or songs
		GraphSubWindow*							pGraph = nullptr;
		ScoreView*								pScore = nullptr;
		int										firstBar = 1;		///< Number of the first bar of the score
		std::function<void(bool bScore)>		showCenter;			///< Puts the graph or the score in the center
	};

	/// Property set on the widgets of the guide itself: they are never a target
	extern const char* const OWN_PROPERTY;

	/// @return Error message, empty if this description can be looked for
	QString check(const QJsonObject& target);

	/**
	 * @param bReveal The panel, the tab or the line which hides the target is shown first
	 * @return Not found if the target is not on the screen: its error tells why
	 */
	Place find(const Context& context, const QJsonObject& target, bool bReveal);

	/// Window in which a bubble without target is displayed: the one that the user must answer, or the main window
	QWidget* getActiveWindow(const Context& context);

	/**
	 * What can be shown now, for an assistant.
	 * @param in Name of a panel or of an object: only what it contains, with its texts and its lines. Empty for the active window
	 */
	QJsonObject list(const Context& context, const QString& in);

	/// Text of a button, a tab or an action as it is compared: without "&", "..." and the shortcut
	QString simplify(const QString& text);
}
