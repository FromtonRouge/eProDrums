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

#include "Icons.h"

#include <QtGui/QGuiApplication>
#include <QtGui/QIconEngine>
#include <QtGui/QPainter>
#include <QtGui/QPalette>
#include <QtSvg/QSvgRenderer>

namespace
{
	enum Color
	{
		NONE,
		BLUE,
		GREEN,
		RED,
		ORANGE,
		PURPLE,
		TEAL,
		GRAY
	};

	/// Darker on a light theme, lighter on a dark one
	QColor getColor(Color color, bool bDark)
	{
		switch (color)
		{
		case BLUE: return bDark?QColor(90, 170, 255):QColor(25, 105, 205);
		case GREEN: return bDark?QColor(85, 205, 120):QColor(25, 140, 65);
		case RED: return bDark?QColor(255, 110, 105):QColor(205, 45, 45);
		case ORANGE: return bDark?QColor(255, 185, 75):QColor(205, 120, 0);
		case PURPLE: return bDark?QColor(190, 140, 255):QColor(125, 65, 205);
		case TEAL: return bDark?QColor(75, 210, 205):QColor(0, 135, 140);
		default: return bDark?QColor(190, 195, 200):QColor(95, 100, 110);
		}
	}

	struct Drawing
	{
		const char*	outline;		///< SVG path in a square of 24 units, drawn and lightly filled
		Color		outlineColor;
		const char*	lines;			///< Drawn over the outline
		Color		linesColor;
		const char*	shapes;			///< Filled, over the rest
		Color		shapesColor;
	};

	#define CIRCLE "M12 3.5a8.5 8.5 0 1 0 0 17 8.5 8.5 0 0 0 0-17z"
	#define FOLDER "M3 6.5a1.5 1.5 0 0 1 1.5-1.5h4.5l2 2.5h8.5a1.5 1.5 0 0 1 1.5 1.5v8.5a1.5 1.5 0 0 1-1.5 1.5h-15a1.5 1.5 0 0 1-1.5-1.5z"

	Drawing getDrawing(Icons::Type type)
	{
		switch (type)
		{
		case Icons::OPEN: return {FOLDER, ORANGE, "", NONE, "", NONE};
		case Icons::SAVE: return {"M5 4h11l4 4v11a1 1 0 0 1-1 1h-14a1 1 0 0 1-1-1v-14a1 1 0 0 1 1-1z", BLUE, "M8 4v4.5h6.5v-4.5 M7.5 20v-6.5h9v6.5", BLUE, "", NONE};
		case Icons::SAVE_AS: return {"M11 20h-6a1 1 0 0 1-1-1v-14a1 1 0 0 1 1-1h11l4 4v2.5l-9 9z", BLUE, "M8 4v4.5h6.5v-4.5", BLUE, "M13.5 21.5l.9-3.9 5.3-5.3 3 3-5.3 5.3z", ORANGE};
		case Icons::SESSION_OPEN: return {FOLDER, ORANGE, "", NONE, "M9.5 9.5v7l6-3.5z", GREEN};
		case Icons::SESSION_SAVE: return {CIRCLE, GRAY, "", NONE, "M12 8a4 4 0 1 0 0 8 4 4 0 0 0 0-8z", RED};
		case Icons::SESSION_REPLAY: return {"", NONE, "M4.5 9.5a8 8 0 1 1-.5 2.5 M4 4.5v5h5 M12 8v4.5l3 2", PURPLE, "", NONE};
		case Icons::EXPORT: return {"M4 9.5h16v10a1 1 0 0 1-1 1h-14a1 1 0 0 1-1-1z", ORANGE, "M12 15.5v-12 M8 7.5l4-4 4 4", GREEN, "", NONE};
		case Icons::CLOSE: return {"", NONE, "M6 6l12 12 M18 6l-12 12", RED, "", NONE};
		case Icons::ABOUT: return {CIRCLE, BLUE, "M12 11v5.5", BLUE, "M12 6.6a1.1 1.1 0 1 0 0 2.2 1.1 1.1 0 0 0 0-2.2z", BLUE};
		case Icons::HELP: return {CIRCLE, TEAL, "M9.4 9.6a2.7 2.7 0 1 1 3.9 2.4c-.9.5-1.3 1-1.3 2", TEAL, "M12 15.7a1.1 1.1 0 1 0 0 2.2 1.1 1.1 0 0 0 0-2.2z", TEAL};
		case Icons::SETTINGS: return {"", NONE, "M3.5 7.5h17 M3.5 16.5h17", GRAY, "M14.5 4.7a2.8 2.8 0 1 0 0 5.6 2.8 2.8 0 0 0 0-5.6z M9.5 13.7a2.8 2.8 0 1 0 0 5.6 2.8 2.8 0 0 0 0-5.6z", BLUE};
		case Icons::UNDO: return {"", NONE, "M8.5 4.5l-4.5 4.5 4.5 4.5 M4 9h10.5a5.5 5.5 0 0 1 0 11h-4.5", BLUE, "", NONE};
		case Icons::REDO: return {"", NONE, "M15.5 4.5l4.5 4.5-4.5 4.5 M20 9h-10.5a5.5 5.5 0 0 0 0 11h4.5", BLUE, "", NONE};
		case Icons::LAYOUT: return {"M4.5 4.5h15a1 1 0 0 1 1 1v13a1 1 0 0 1-1 1h-15a1 1 0 0 1-1-1v-13a1 1 0 0 1 1-1z", TEAL, "M3.5 14.5h17 M9.5 4.5v10", TEAL, "", NONE};
		case Icons::THEME: return {CIRCLE, ORANGE, "", NONE, "M12 3.5a8.5 8.5 0 0 1 0 17z", PURPLE};
		case Icons::ADD: return {"", NONE, "M12 5v14 M5 12h14", GREEN, "", NONE};
		case Icons::REMOVE: return {"", NONE, "M5 12h14", RED, "", NONE};
		case Icons::TEMPLATE: return {"M6 3.5h8l4.5 4.5v12.5h-12.5z", PURPLE, "M9 12h6.5 M9 16h6.5", PURPLE, "", NONE};
		case Icons::COPY: return {"M9 9h11v11h-11z", BLUE, "M5.5 15h-1.5v-11h11v1.5", BLUE, "", NONE};
		case Icons::PASTE: return {"M5 5.5h14v15h-14z", ORANGE, "", NONE, "M8.5 3h7v4.5h-7z", GRAY};
		case Icons::TRASH: return {"M6 6.5l1 14h10l1-14z", RED, "M4 6.5h16 M9 6.5v-3h6v3 M10 10.5v6 M14 10.5v6", RED, "", NONE};
		case Icons::MOVE_UP: return {"", NONE, "M12 20v-15.5 M6 10.5l6-6 6 6", BLUE, "", NONE};
		case Icons::MOVE_DOWN: return {"", NONE, "M12 4v15.5 M6 13.5l6 6 6-6", BLUE, "", NONE};
		case Icons::ZOOM_RESET: return {"", NONE, "M4 9v-5h5 M15 4h5v5 M20 15v5h-5 M9 20h-5v-5", BLUE, "", NONE};
		case Icons::FUNCTION: return {"", NONE, "M4 4v16h16", GRAY, "M7.5 15.1c4.6 0 3.8-9.5 12-9.5v1.9c-6.6 0-5.4 9.5-12 9.5z", ORANGE};
		case Icons::PLAY: return {"", NONE, "", NONE, "M7 4.5v15l12.5-7.5z", GREEN};
		case Icons::STOP: return {"", NONE, "", NONE, "M6.5 6h11a.5.5 0 0 1 .5.5v11a.5.5 0 0 1-.5.5h-11a.5.5 0 0 1-.5-.5v-11a.5.5 0 0 1 .5-.5z", RED};
		case Icons::METRONOME: return {"M9 3.5h6l4 17h-14z", ORANGE, "M6.3 15h11.4", ORANGE, "M11.4 14.4l7.4-9.6 1.4 1.1-7.4 9.6z", RED};
		case Icons::MIXER: return {"", NONE, "M5.5 3.5v17 M12 3.5v17 M18.5 3.5v17", GRAY, "M3 13h5v4h-5z M9.5 6h5v4h-5z M16 11h5v4h-5z", BLUE};
		case Icons::SOUND: return {"M3.5 9h3.5l5-4.5v15l-5-4.5h-3.5z", BLUE, "M15.5 9a4.5 4.5 0 0 1 0 6 M18.3 6.3a8.2 8.2 0 0 1 0 11.4", BLUE, "", NONE};
		case Icons::MUTED: return {"M3.5 9h3.5l5-4.5v15l-5-4.5h-3.5z", RED, "M16 9.5l5 5 M21 9.5l-5 5", RED, "", NONE};
		case Icons::SOLO: return {"", NONE, "M4.8 14.5v-2.3a7.2 7.2 0 0 1 14.4 0v2.3", GRAY, "M3.2 13.6h3.3a1 1 0 0 1 1 1v5a1 1 0 0 1-1 1h-1.3a2 2 0 0 1-2-2z M20.8 13.6h-3.3a1 1 0 0 0-1 1v5a1 1 0 0 0 1 1h1.3a2 2 0 0 0 2-2z", GRAY};
		case Icons::SOLO_ON: return {"M5 1.5h14a3.5 3.5 0 0 1 3.5 3.5v14a3.5 3.5 0 0 1-3.5 3.5h-14a3.5 3.5 0 0 1-3.5-3.5v-14a3.5 3.5 0 0 1 3.5-3.5z", ORANGE, "M6.2 13.6v-1.6a5.8 5.8 0 0 1 11.6 0v1.6", ORANGE, "M5 12.8h2.6a.8.8 0 0 1 .8.8v4a.8.8 0 0 1-.8.8h-1a1.6 1.6 0 0 1-1.6-1.6z M19 12.8h-2.6a.8.8 0 0 0-.8.8v4a.8.8 0 0 0 .8.8h1a1.6 1.6 0 0 0 1.6-1.6z", ORANGE};
		case Icons::TRIGGER: return {"M12 13a8.5 3.8 0 1 0 0 7.6 8.5 3.8 0 0 0 0-7.6z", BLUE, "M12 9v-5.5 M6.8 9.8l-3-4 M17.2 9.8l3-4", ORANGE, "", NONE};
		case Icons::DRUM: return {"M3.5 10.5v6.5c0 2 3.8 3.5 8.5 3.5s8.5-1.5 8.5-3.5v-6.5c0 2-3.8 3.5-8.5 3.5s-8.5-1.5-8.5-3.5z", RED, "M20.5 10.5c0 2-3.8 3.5-8.5 3.5s-8.5-1.5-8.5-3.5 3.8-3.5 8.5-3.5 8.5 1.5 8.5 3.5z", RED, "M19.9 2.6l1.1 1.4-8.1 6.9a1.3 1.3 0 0 1-1.6-2z", ORANGE};
		case Icons::GRAPH: return {"", NONE, "M4 4v16h16", GRAY, "M7.5 10h2v8h-2z M12 6h2v12h-2z M16.5 12h2v6h-2z", TEAL};
		case Icons::SLOTS: return {"M4.5 4h15a1 1 0 0 1 1 1v3.5a1 1 0 0 1-1 1h-15a1 1 0 0 1-1-1v-3.5a1 1 0 0 1 1-1z", PURPLE, "M4 14.5h16 M4 19.5h16", GRAY, "", NONE};
		case Icons::GAME: return {"M7.5 7h9c3 0 5 3.5 5 8 0 4-3 4.5-5 1.5h-9c-2 3-5 2.5-5-1.5 0-4.5 2-8 5-8z", GREEN, "M8 9.8v4 M6 11.8h4", GREEN, "M14.6 11.6a1.3 1.3 0 1 0 0 2.6 1.3 1.3 0 0 0 0-2.6z M17.4 9.2a1.3 1.3 0 1 0 0 2.6 1.3 1.3 0 0 0 0-2.6z", ORANGE};
		case Icons::EDIT: return {"M4.5 19.5l1.2-4.7 10.6-10.6a1.6 1.6 0 0 1 2.3 0l1.2 1.2a1.6 1.6 0 0 1 0 2.3l-10.6 10.6z", ORANGE, "M14 6.5l3.5 3.5", ORANGE, "", NONE};
		case Icons::ASSISTANT: return {"M5.5 5h13a2 2 0 0 1 2 2v7.5a2 2 0 0 1-2 2h-7l-4.5 4v-4h-1.5a2 2 0 0 1-2-2v-7.5a2 2 0 0 1 2-2z", PURPLE, "", NONE,
			"M8.5 9.5a1.3 1.3 0 1 0 0 2.6 1.3 1.3 0 0 0 0-2.6z M12 9.5a1.3 1.3 0 1 0 0 2.6 1.3 1.3 0 0 0 0-2.6z M15.5 9.5a1.3 1.3 0 1 0 0 2.6 1.3 1.3 0 0 0 0-2.6z", ORANGE};
		case Icons::PREVIOUS: return {"", NONE, "M6 5.5v13", BLUE, "M18.5 5v14l-10-7z", BLUE};
		case Icons::NEXT: return {"", NONE, "M18 5.5v13", BLUE, "M5.5 5v14l10-7z", BLUE};
		case Icons::WAIT: return {"M7.5 4v3.5l4.5 4.5l4.5-4.5v-3.5z M7.5 20v-3.5l4.5-4.5l4.5 4.5v3.5z", ORANGE, "M6 4h12 M6 20h12", ORANGE, "M8.5 19.5h7v-1.5l-3.5-2.5l-3.5 2.5z", ORANGE};
		case Icons::PACK: return {"M4.5 8.5h15v11a1 1 0 0 1-1 1h-13a1 1 0 0 1-1-1z", ORANGE, "M3.5 4h17v4.5h-17z", ORANGE, "M12.2 10.6h1.3c.2 1.4 2.2 1.7 2.2 3.8-.6-.9-1.4-1.2-2.2-1.3v3.6a2.3 1.8 0 1 1-1.3-1.6z", PURPLE};
		case Icons::SCORE_TEXT: return {"M6 3.5h8l4.5 4.5v12.5h-12.5z", PURPLE, "", NONE, "M11.7 9.6h1.3c.2 1.4 2.2 1.7 2.2 3.8-.6-.9-1.4-1.2-2.2-1.3v3.9a2.3 1.8 0 1 1-1.3-1.6z", PURPLE};
		case Icons::SCORE_PDF: return {"M6 3.5h8l4.5 4.5v12.5h-12.5z", RED, "M9 10.5h4", RED, "M8.5 13h7.5v4.5h-7.5z", RED};
		case Icons::SLOT: return {"M4.5 7h15a1 1 0 0 1 1 1v8a1 1 0 0 1-1 1h-15a1 1 0 0 1-1-1v-8a1 1 0 0 1 1-1z", PURPLE, "M7.5 12h5", PURPLE, "M15.2 12a1.6 1.6 0 1 0 3.2 0 1.6 1.6 0 1 0 -3.2 0z", ORANGE};
		case Icons::PAD_SETTINGS: return {"", NONE, "M4 7h16 M4 12h16 M4 17h16", GRAY,
			"M6.8 7a2.2 2.2 0 1 0 4.4 0 2.2 2.2 0 1 0 -4.4 0z M12.8 12a2.2 2.2 0 1 0 4.4 0 2.2 2.2 0 1 0 -4.4 0z M4.8 17a2.2 2.2 0 1 0 4.4 0 2.2 2.2 0 1 0 -4.4 0z", BLUE};
		case Icons::TIMING: return {"M5 13.5a7 7 0 1 0 14 0 7 7 0 1 0 -14 0z", TEAL, "M12 13.5v-4 M10 3h4 M12 3v3.5", TEAL, "", NONE};
		case Icons::SONG: return {"", NONE, "M9 17.5v-11l10-2.5v11", GREEN, "M4 17.5a2.6 2.1 0 1 0 5.2 0 2.6 2.1 0 1 0 -5.2 0z M14 15a2.6 2.1 0 1 0 5.2 0 2.6 2.1 0 1 0 -5.2 0z", GREEN};
		case Icons::ANALYSIS: return {"M4.5 10.5a6 6 0 1 0 12 0 6 6 0 1 0 -12 0z", PURPLE, "M15 15l5 5", PURPLE, "", NONE};
		case Icons::PROGRESS: return {"M6.5 18l4-5 3 2.5 6-7.5v10z", BLUE, "M4 4v16h16", GRAY, "", NONE};
		case Icons::LOGS: return {"M5.5 3.5h13v17h-13z", GRAY, "M8.5 8h7 M8.5 12h7 M8.5 16h4", BLUE, "", NONE};
		case Icons::GUIDE: return {"M5 3.5h10.5l3.5 3-3.5 3h-10.5z M19 11.5h-10.5l-3.5 3 3.5 3h10.5z", ORANGE, "M12 9.5v2 M12 17.5v4 M8.5 21.5h7", GRAY, "", NONE};
		case Icons::RECENT_GUIDES: return {"M5 3.5h10.5l3.5 3-3.5 3h-10.5z", ORANGE, "M8 9.5v12 M5 21.5h6 M16.5 15.2v2.8l1.9 1.2", BLUE, "M16.5 12.3a5.7 5.7 0 1 0 0 11.4 5.7 5.7 0 0 0 0-11.4z M16.5 13.9a4.1 4.1 0 1 1 0 8.2 4.1 4.1 0 0 1 0-8.2z", BLUE};
		case Icons::HI_HAT: return {"M2.6 9.8l6.8-2.4a2.7 2.7 0 0 1 5.2 0l6.8 2.4z M2.6 14.2l6.8 2.4a2.7 2.7 0 0 0 5.2 0l6.8-2.4z", ORANGE, "M12 1.8v3.4 M12 18.8v3.4", GRAY, "", NONE};
		case Icons::CRASHES: return {"M2 13.8c3.4-4.2 13.4-8.6 20-8.8c-3.4 4.2-13.4 8.6-20 8.8z", GREEN, "M12.6 11.5v10.3 M8.2 21.8h8.8 M4 4.2l2 2.2 M9.2 2l.8 2.8", GRAY, "", NONE};
		case Icons::FOOT_SPLASH: return {"M3.4 6.4h17.2l-6.1 2.6h-5z", ORANGE, "M12 2v4 M12 9.4v4", GRAY,
			"M4 21.8c-.9 0-1.4-.7-1.1-1.5l1.5-4.4c.3-.9 1.2-1.4 2.1-1.1l2.1.6c.8.2 1.4.6 2.1 1.1l2.5 1.8c.8.5 1.7.7 2.6.7h3.2c1.4 0 2.4 1 2.4 2.1 0 .4-.3.7-.7.7z", BLUE};
		case Icons::FLAMS: return {"", NONE, "M7.4 14.5v-7.5 M4.8 11.8l5.2-3.2 M18.6 17.5v-14 M5.5 18.6c2 3 6.5 3.4 9 1.8", RED, "M3.7 14.9a2.1 1.7 0 1 0 4.2 0 2.1 1.7 0 1 0 -4.2 0z M11.8 17a3.6 2.8 0 1 0 7.2 0 3.6 2.8 0 1 0 -7.2 0z", RED};
		case Icons::FILLS: return {"M2.5 6a2.8 2.8 0 1 0 5.6 0 2.8 2.8 0 1 0 -5.6 0z M7.6 11.3a3.4 3.4 0 1 0 6.8 0 3.4 3.4 0 1 0 -6.8 0z M13.4 17a4.2 4.2 0 1 0 8.4 0 4.2 4.2 0 1 0 -8.4 0z", RED, "", NONE, "", NONE};
		case Icons::FILLS_WITH_KICK: return {"M2 6a2.8 2.8 0 1 0 5.6 0 2.8 2.8 0 1 0 -5.6 0z M4.4 14.6a3.4 3.4 0 1 0 6.8 0 3.4 3.4 0 1 0 -6.8 0z", RED,
			"M15.4 16.6h4.9", RED, "M17.2 6c2.6 -0.2 4 2.2 3.8 5.2c-0.2 2.6 -1.2 3.6 -1.1 5.8c0.1 2.4 -0.6 4 -2.5 4c-1.9 0 -2.7 -1.6 -2.7 -4c0 -2.4 -1.2 -3.6 -1.2 -6c0 -3 1.5 -4.8 3.7 -5z", RED};
		case Icons::SNARE_ROLLS: return {"", NONE, "M14.6 18V3 M10.6 8.6l8-3 M10.6 12.2l8-3 M10.6 15.8l8-3", RED, "M7.1 18.6a3.9 2.9 0 1 0 7.8 0 3.9 2.9 0 1 0 -7.8 0z", RED};
		case Icons::TOM_AND_CYMBAL_ROLLS: return {"", NONE, "M14.6 16.4V3 M10.6 7.4l8-3 M10.6 11l8-3 M10.6 14.6l8-3 M8.2 16.2l5.6 5.2 M13.8 16.2l-5.6 5.2", RED, "", NONE};
		case Icons::TWO_PAD_ROLLS: return {"", NONE, "M8 18.6V5 M20.6 15.4V3 M10.4 9.2l7.8-2 M10.4 12.4l7.8-2 M10.4 15.6l7.8-2", RED,
			"M1.6 18.9a3.3 2.6 0 1 0 6.6 0 3.3 2.6 0 1 0 -6.6 0z M14.2 15.7a3.3 2.6 0 1 0 6.6 0 3.3 2.6 0 1 0 -6.6 0z", RED};
		case Icons::FAST_SNARE: return {"", NONE, "M5.6 18v-13.5 M11 18v-13.5 M16.4 18v-13.5 M21.8 18v-13.5 M5.6 5h16.2 M5.6 8.6h16.2", RED, "M1.6 18.4a2.2 1.9 0 1 0 4.4 0 2.2 1.9 0 1 0 -4.4 0z M7 18.4a2.2 1.9 0 1 0 4.4 0 2.2 1.9 0 1 0 -4.4 0z M12.4 18.4a2.2 1.9 0 1 0 4.4 0 2.2 1.9 0 1 0 -4.4 0z M17.8 18.4a2.2 1.9 0 1 0 4.4 0 2.2 1.9 0 1 0 -4.4 0z", RED};
		case Icons::SNARE_FLAMS: return {"", NONE, "M7.4 14.5v-7.5 M4.8 11.8l5.2-3.2 M18.6 17.5v-14 M5.5 18.6c2 3 6.5 3.4 9 1.8", RED, "M3.7 14.9a2.1 1.7 0 1 0 4.2 0 2.1 1.7 0 1 0 -4.2 0z M11.8 17a3.6 2.8 0 1 0 7.2 0 3.6 2.8 0 1 0 -7.2 0z", RED};
		case Icons::TOM_GROOVES: return {"M4.5 7.5v8.5c0 1.8 3.4 3 7.5 3s7.5-1.2 7.5-3v-8.5c0 1.8-3.4 3-7.5 3s-7.5-1.2-7.5-3z", RED, "M19.5 7.5c0 1.8-3.4 3-7.5 3s-7.5-1.2-7.5-3 3.4-3 7.5-3 7.5 1.2 7.5 3z M4.5 13v8.5 M19.5 13v8.5 M12 13.5v8", RED, "", NONE};
		case Icons::FAST_HI_HAT_OR_RIDE: return {"M7.6 12.4l5-2a2.4 2.4 0 0 1 4.6 0l5 2z", RED, "M14.9 8.4v-3.2 M14.9 12.4v9 M11.4 21.4h7 M2.2 5.5h6 M1.4 9h4.6 M2.2 16.5h7.4", RED, "", NONE};
		case Icons::GHOST_NOTES_AND_ACCENTS: return {"", NONE, "M7.5 3l9 3-9 3 M6.5 11.5c-2.6 2.8-2.6 7 0 9.8 M17.5 11.5c2.6 2.8 2.6 7 0 9.8", RED, "M8.4 16.4a3.6 2.9 0 1 0 7.2 0 3.6 2.9 0 1 0 -7.2 0z", RED};
		case Icons::DRUM_SOLOS: return {"", NONE, "M4 20.5l14.6-14.6 M20 20.5l-14.6-14.6", RED, "M16.7 5.4a2.3 2.3 0 1 0 4.6 0 2.3 2.3 0 1 0 -4.6 0z M2.7 5.4a2.3 2.3 0 1 0 4.6 0 2.3 2.3 0 1 0 -4.6 0z", RED};
		case Icons::BLAST_BEATS: return {"M12 2l2.2 5.6 5.4-2.8-2.4 5.6 5.6 1.6-5.6 2 2.6 5.4-5.6-2.4-2.2 5.6-2.2-5.6-5.6 2.4 2.6-5.4-5.6-2 5.6-1.6-2.4-5.6 5.4 2.8z", RED, "", NONE,
			"M9.4 12a2.6 2.6 0 1 0 5.2 0 2.6 2.6 0 1 0 -5.2 0z", RED};
		case Icons::HI_HAT_OPENINGS: return {"M2.6 9.8l6.8-2.4a2.7 2.7 0 0 1 5.2 0l6.8 2.4z M2.6 15.2l6.8 2.4a2.7 2.7 0 0 0 5.2 0l6.8-2.4z", TEAL, "M12 1.8v3.4 M12 19.8v2.6", TEAL, "", NONE};
		case Icons::DISCO_BEATS: return {"M4.2 14a7.8 7.8 0 1 0 15.6 0 7.8 7.8 0 1 0 -15.6 0z", TEAL, "M12 1.5v4.7 M4.2 14h15.6 M12 6.2v15.6 M12 6.2c-5 4.4-5 11.2 0 15.6 M12 6.2c5 4.4 5 11.2 0 15.6 M5.8 9.6h12.4 M5.8 18.4h12.4", TEAL, "", NONE};
		case Icons::FAST_KICK: return {"M15.4 4c2.6 -0.2 4 2.2 3.8 5.2c-0.2 2.6 -1.2 3.6 -1.1 5.8c0.1 2.4 -0.6 4 -2.5 4c-1.9 0 -2.7 -1.6 -2.7 -4c0 -2.4 -1.2 -3.6 -1.2 -6c0 -3 1.5 -4.8 3.7 -5z", TEAL, "M13.6 14.6h4.9 M2.5 7.5h6 M1.5 12h6 M2.5 16.5h6", TEAL, "", NONE};
		case Icons::OFFBEAT_KICK: return {"M12.4 4c2.6 -0.2 4 2.2 3.8 5.2c-0.2 2.6 -1.2 3.6 -1.1 5.8c0.1 2.4 -0.6 4 -2.5 4c-1.9 0 -2.7 -1.6 -2.7 -4c0 -2.4 -1.2 -3.6 -1.2 -6c0 -3 1.5 -4.8 3.7 -5z", TEAL,
			"M10.6 14.6h4.9 M3.4 3v18 M21 3v18", TEAL, "", NONE};
		case Icons::DOUBLE_PEDAL: return {"M7.2 2.2c-2.6 -0.2 -4 2.2 -3.8 5.2c0.2 2.6 1.2 3.6 1.1 5.8c-0.1 2.4 0.6 4 2.5 4c1.9 0 2.7 -1.6 2.7 -4c0 -2.4 1.2 -3.6 1.2 -6c0 -3 -1.5 -4.8 -3.7 -5z M16.8 6.6c2.6 -0.2 4 2.2 3.8 5.2c-0.2 2.6 -1.2 3.6 -1.1 5.8c0.1 2.4 -0.6 4 -2.5 4c-1.9 0 -2.7 -1.6 -2.7 -4c0 -2.4 -1.2 -3.6 -1.2 -6c0 -3 1.5 -4.8 3.7 -5z", TEAL, "M9.0 12.8h-4.9 M15.0 17.2h4.9", TEAL, "", NONE};
		case Icons::TRIPLETS: return {"", NONE, "M6.2 19v-8.5 M13.2 19v-8.5 M20.2 19v-8.5 M6.2 11h14 M10.8 1.8h4.6l-2.6 2.5c3.4-.2 3.6 4 .4 4-1.3 0-2.2-.5-2.6-1.3", PURPLE, "M1.8 19.4a2.5 2 0 1 0 5.0 0 2.5 2 0 1 0 -5.0 0z M8.8 19.4a2.5 2 0 1 0 5.0 0 2.5 2 0 1 0 -5.0 0z M15.8 19.4a2.5 2 0 1 0 5.0 0 2.5 2 0 1 0 -5.0 0z", PURPLE};
		case Icons::SHUFFLE: return {"", NONE, "M6.2 19v-8.5 M20.2 19v-8.5 M6.2 11h14 M10.8 1.8h4.6l-2.6 2.5c3.4-.2 3.6 4 .4 4-1.3 0-2.2-.5-2.6-1.3 M12 15.4l2.4 2 -2.4 2", PURPLE,
			"M1.8 19.4a2.5 2 0 1 0 5.0 0 2.5 2 0 1 0 -5.0 0z M15.8 19.4a2.5 2 0 1 0 5.0 0 2.5 2 0 1 0 -5.0 0z", PURPLE};
		case Icons::NOT_IN_4_4: return {"M12 12.6a2.4 2.1 0 1 0 0 4.2 2.4 2.1 0 1 0 0-4.2z M12 16.8a3 2.5 0 1 0 0 5 3 2.5 0 1 0 0-5z", PURPLE, "M7.6 2.2h8.8l-5 8.4", PURPLE, "", NONE};
		case Icons::PLAYERS: return {"M8.5 4a3.4 3.4 0 1 0 0 6.8 3.4 3.4 0 0 0 0-6.8z M2.5 20v-2a5 5 0 0 1 5-5h2a5 5 0 0 1 5 5v2z", BLUE, "", NONE, "M16.5 5.5a2.8 2.8 0 1 0 0 5.6 2.8 2.8 0 0 0 0-5.6z M15.3 13h2.2a4 4 0 0 1 4 4v2h-5.2v-1.5a6 6 0 0 0-2.2-4.3z", ORANGE};
		case Icons::TROPHY: return {"M7 3.5h10v6a5 5 0 0 1-10 0z", ORANGE, "M7 5.5h-3.5v1.5a3.5 3.5 0 0 0 3.8 3.4 M17 5.5h3.5v1.5a3.5 3.5 0 0 1-3.8 3.4 M12 14.5v4 M8 20h8", ORANGE, "", NONE};
		case Icons::HARD_TO_READ: return {"M1.8 12c2.6-4.6 6.2-6.9 10.2-6.9s7.6 2.3 10.2 6.9c-2.6 4.6-6.2 6.9-10.2 6.9s-7.6-2.3-10.2-6.9z", PURPLE, "", NONE, "M8.7 12a3.3 3.3 0 1 0 6.6 0 3.3 3.3 0 1 0 -6.6 0z", PURPLE};
		case Icons::KICK_DRUM: return {"M12 3a8.3 8.3 0 1 0 0 16.6 8.3 8.3 0 0 0 0-16.6z", RED, "M5.8 17.2l-2.3 4 M18.2 17.2l2.3 4", RED, "M12 8.5a2.8 2.8 0 1 0 0 5.6 2.8 2.8 0 0 0 0-5.6z", RED};
		case Icons::SNARE_DRUM: return {"M2.5 8.5v7c0 2 4.2 3.6 9.5 3.6s9.5-1.6 9.5-3.6v-7c0 2-4.2 3.6-9.5 3.6s-9.5-1.6-9.5-3.6z", RED, "M21.5 8.5c0 2-4.2 3.6-9.5 3.6s-9.5-1.6-9.5-3.6 4.2-3.6 9.5-3.6 9.5 1.6 9.5 3.6z M7.3 11.8v6.4 M12 12.4v6.4 M16.7 11.8v6.4", RED, "", NONE};
		case Icons::BAND: return {"M4.5 3.5h15a1 1 0 0 1 1 1v15a1 1 0 0 1-1 1h-15a1 1 0 0 1-1-1v-15a1 1 0 0 1 1-1z", GREEN, "M3.5 8.2h17", GREEN, "M12 10.2a4.1 4.1 0 1 0 0 8.2 4.1 4.1 0 0 0 0-8.2z", GREEN};
		case Icons::GUITAR: return {"M10.9 9.2c-1.5-.9-2.9-.1-3.3 1-.4 1.2-1.2 1.6-2.5 1.9-2.7.7-3.8 3.6-2.1 6.3.6 1 1.5 1.9 2.5 2.5 2.7 1.7 5.6.6 6.3-2.1.3-1.3.7-2.1 1.9-2.5 1.1-.4 1.9-1.8 1-3.3z", ORANGE, "M8.6 15.4l9.6-9.6", ORANGE, "M16.6 4.8l2.8-3 2.9 2.9-3 2.8z", ORANGE};
		case Icons::BASS: return {"M11.8 11.2l-3-3.2c-1.6.6-1.4 2.4-1.2 3.7.2 1.4-.9 1.7-2.3 2.3-2.5 1.1-2.9 3.6-1.3 5.6 2 2.4 5 2.4 6.2-.1.6-1.3.9-2.5 2.3-2.3 1.3.2 3.1.4 3.7-1.2z", PURPLE, "M8 16.2l12.4-12.4 M16.4 4.4l1.6 1.6 M18.8 2l1.6 1.6 M18.2 8l1.6 1.6", PURPLE, "", NONE};
		case Icons::KEYS: return {"M3.5 5h17a1 1 0 0 1 1 1v12a1 1 0 0 1-1 1h-17a1 1 0 0 1-1-1v-12a1 1 0 0 1 1-1z", BLUE, "M8.8 13v6 M15.2 13v6", BLUE, "M7.2 5h3.2v8.5h-3.2z M13.6 5h3.2v8.5h-3.2z", BLUE};
		case Icons::VOCALS: return {"M12 2.5a3.5 3.5 0 0 1 3.5 3.5v5a3.5 3.5 0 0 1-7 0v-5a3.5 3.5 0 0 1 3.5-3.5z", TEAL, "M5.3 11a6.7 6.7 0 0 0 13.4 0 M12 17.7v3.6 M8.5 21.3h7", TEAL, "", NONE};
		case Icons::OTHER_SOUNDS: return {"", NONE, "M3.5 10v4 M7.8 6.5v11 M12 3.5v17 M16.2 7.5v9 M20.5 10.5v3", GRAY, "", NONE};
		default: return {"", NONE, "", NONE, "", NONE};
		}
	}

	#undef CIRCLE
	#undef FOLDER

	class Engine : public QIconEngine
	{
	public:
		explicit Engine(Icons::Type type, bool bCheckable = false):_type(type), _bCheckable(bCheckable) {}

		void paint(QPainter* pPainter, const QRect& rect, QIcon::Mode mode, QIcon::State state) override
		{
			const QPalette& palette = QGuiApplication::palette();
			const bool bDark = palette.color(QPalette::Active, QPalette::WindowText).lightness()>128;
			const bool bDisabled = mode==QIcon::Disabled;
			const bool bChecked = _bCheckable && state==QIcon::On && !bDisabled;
			const auto getName = [&](Color color) {return (bChecked ? palette.color(QPalette::HighlightedText) : getColor(bDisabled?GRAY:color, bDark)).name();};
			const Drawing& drawing = getDrawing(_type);
			// Qt writes a warning for an empty path
			QString svg("<svg xmlns='http://www.w3.org/2000/svg' viewBox='0 0 24 24'>");
			const auto addPath = [&svg](const char* pPath, const QString& attributes)
			{
				if (*pPath)
				{
					svg += QString("<path d='%1' %2/>").arg(pPath, attributes);
				}
			};
			addPath(drawing.outline, QString("fill='%1' fill-opacity='0.3' stroke='%1' stroke-width='1.7' stroke-linejoin='round'").arg(getName(drawing.outlineColor)));
			addPath(drawing.lines, QString("fill='none' stroke='%1' stroke-width='1.8' stroke-linecap='round' stroke-linejoin='round'").arg(getName(drawing.linesColor)));
			addPath(drawing.shapes, QString("fill='%1'").arg(getName(drawing.shapesColor)));
			QSvgRenderer renderer((svg+"</svg>").toUtf8());

			// A square in the middle of the rectangle
			const int size = qMin(rect.width(), rect.height());
			QRectF square(0, 0, size, size);
			square.moveCenter(QRectF(rect).center());
			pPainter->save();
			pPainter->setOpacity(pPainter->opacity()*(bDisabled?0.5:1.));
			renderer.render(pPainter, square);
			pPainter->restore();
		}

		QPixmap pixmap(const QSize& size, QIcon::Mode mode, QIcon::State state) override
		{
			QPixmap result(size);
			result.fill(Qt::transparent);
			QPainter painter(&result);
			paint(&painter, QRect(QPoint(0, 0), size), mode, state);
			return result;
		}

		bool isNull() override {return false;}
		QString key() const override {return "eProDrums";}
		QIconEngine* clone() const override {return new Engine(_type, _bCheckable);}

	private:
		Icons::Type	_type;
		bool		_bCheckable;
	};
}

QIcon Icons::get(Type type)
{
	return QIcon(new Engine(type));
}

QIcon Icons::getCheckable(Type type)
{
	return QIcon(new Engine(type, true));
}

QIcon Icons::getApplication()
{
	QIcon icon;
	for (int size : {16, 20, 24, 32, 40, 48, 64, 128, 256}) // Same as EProDrums.ico
	{
		QPixmap pixmap(size, size);
		pixmap.fill(Qt::transparent);
		QPainter painter(&pixmap);
		QSvgRenderer(QString(size<32?":/EProDrums-small.svg":":/EProDrums.svg")).render(&painter);
		painter.end();
		icon.addPixmap(pixmap);
	}
	return icon;
}
