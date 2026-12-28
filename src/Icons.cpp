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
		default: return {"", NONE, "", NONE, "", NONE};
		}
	}

	#undef CIRCLE
	#undef FOLDER

	class Engine : public QIconEngine
	{
	public:
		explicit Engine(Icons::Type type):_type(type) {}

		void paint(QPainter* pPainter, const QRect& rect, QIcon::Mode mode, QIcon::State) override
		{
			const QPalette& palette = QGuiApplication::palette();
			const bool bDark = palette.color(QPalette::Active, QPalette::WindowText).lightness()>128;
			const bool bDisabled = mode==QIcon::Disabled;
			const auto getName = [&](Color color) {return getColor(bDisabled?GRAY:color, bDark).name();};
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
		QIconEngine* clone() const override {return new Engine(_type);}

	private:
		Icons::Type	_type;
	};
}

QIcon Icons::get(Type type)
{
	return QIcon(new Engine(type));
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
