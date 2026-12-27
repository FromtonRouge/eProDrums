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

#include "HiHatDiagram.h"

#include <QtCore/QBuffer>
#include <QtCore/QByteArray>
#include <QtGui/QImage>
#include <QtGui/QPainter>
#include <QtGui/QPolygonF>
#include <QtWidgets/QApplication>

#include <vector>

namespace
{
	const int WIDTH = 440;
	const int HEIGHT = 204;

	// Plot area, the names of the zones are on the right
	const qreal PLOT_LEFT = 10;
	const qreal PLOT_RIGHT = 310;
	const qreal PLOT_TOP = 26;
	const qreal PLOT_BOTTOM = 160;
	const qreal BAND_TOP = 172;
	const qreal BAND_HEIGHT = 20;

	// Same colors as the graph: closed is yellow and open is blue
	const QColor COLOR_CLOSED(240, 230, 90);
	const QColor COLOR_HALF_OPEN(255, 253, 192);
	const QColor COLOR_OPEN(110, 165, 250);
	const QColor COLOR_CURVE(245, 255, 166);
	const QColor COLOR_TEXT(235, 235, 235);
	const QColor COLOR_LIMIT(170, 170, 170);

	enum State {STATE_CLOSED, STATE_HALF_OPEN, STATE_OPEN};

	QColor getColor(State state)
	{
		return state==STATE_OPEN ? COLOR_OPEN : (state==STATE_HALF_OPEN ? COLOR_HALF_OPEN : COLOR_CLOSED);
	}

	struct Segment {qreal end; State state;};
	struct Note {QPointF point; QPointF text; QString szText;};
	struct Hit {qreal time; qreal velocity; State state; QString szText;};

	/** Times are between 0 and 300, positions and velocities between 0 and 127 */
	struct Scene
	{
		QString					szTitle;
		QPolygonF				curve;
		std::vector<Hit>		hits;
		std::vector<Segment>	segments;
		std::vector<Note>		notes;
		qreal					lowLimit;	///< Not displayed if negative
		QString					szLowLimit;
		qreal					highLimit;
		QString					szHighLimit;
		QString					szLowZone;
		QString					szMiddleZone;
		QString					szHighZone;
		qreal					waitBegin;	///< Waiting time, not displayed if empty
		qreal					waitEnd;
		QString					szWait;
	};

	qreal toX(qreal time) {return PLOT_LEFT + time;}
	qreal toY(qreal position) {return PLOT_BOTTOM - position*(PLOT_BOTTOM-PLOT_TOP)/127;}

	Scene createScene(HiHatDiagram::Type type)
	{
		Scene scene;
		scene.szTitle = QObject::tr("Pedal position");
		scene.lowLimit = 22;
		scene.szLowLimit = QObject::tr("Secured position");
		scene.highLimit = 75;
		scene.szHighLimit = QObject::tr("Control position");
		scene.szLowZone = QObject::tr("Always closed");
		scene.szMiddleZone = QObject::tr("Movement decides");
		scene.szHighZone = QObject::tr("Open");
		scene.waitBegin = scene.waitEnd = 0;

		switch (type)
		{
		case HiHatDiagram::POSITION:
			scene.curve << QPointF(0, 5) << QPointF(30, 5) << QPointF(80, 100) << QPointF(180, 100) << QPointF(230, 30) << QPointF(300, 30);
			scene.segments = {{107, STATE_CLOSED}, {198, STATE_OPEN}, {300, STATE_CLOSED}};
			scene.notes = {{QPointF(198, 75), QPointF(207, 86), QObject::tr("closes: no delay")}};
			scene.szMiddleZone = QObject::tr("Closed if alone");
			scene.waitBegin = 67;
			scene.waitEnd = 107;
			scene.szWait = QObject::tr("delay");
			break;
		case HiHatDiagram::SPEED:
			scene.curve << QPointF(0, 5) << QPointF(20, 5) << QPointF(50, 100) << QPointF(150, 100) << QPointF(180, 5) << QPointF(205, 5) << QPointF(280, 55) << QPointF(300, 55);
			scene.segments = {{25, STATE_CLOSED}, {158, STATE_OPEN}, {300, STATE_CLOSED}};
			scene.notes = {{QPointF(25, 22), QPointF(36, 33), QObject::tr("fast: opens early")}, {QPointF(158, 75), QPointF(167, 86), QObject::tr("fast: closes")}, {QPointF(250, 35), QPointF(184, 58), QObject::tr("slow: no change")}};
			break;
		case HiHatDiagram::ACCELERATION:
			scene.curve << QPointF(0, 32) << QPointF(55, 32) << QPointF(70, 36) << QPointF(85, 47) << QPointF(98, 65) << QPointF(110, 90) << QPointF(116, 100)
				<< QPointF(180, 100) << QPointF(192, 95) << QPointF(206, 80) << QPointF(220, 55) << QPointF(234, 22) << QPointF(240, 8) << QPointF(300, 8);
			scene.segments = {{62, STATE_CLOSED}, {209, STATE_OPEN}, {300, STATE_CLOSED}};
			scene.notes = {{QPointF(62, 34), QPointF(4, 52), QObject::tr("sudden: opens")}, {QPointF(209, 75), QPointF(218, 86), QObject::tr("closes")}};
			break;
		case HiHatDiagram::HALF_OPEN:
			scene.curve << QPointF(0, 5) << QPointF(30, 5) << QPointF(50, 50) << QPointF(130, 50) << QPointF(160, 110) << QPointF(225, 110) << QPointF(260, 5) << QPointF(300, 5);
			scene.segments = {{92, STATE_CLOSED}, {254, STATE_HALF_OPEN}, {300, STATE_CLOSED}};
			scene.notes = {{QPointF(254, 22), QPointF(262, 34), QObject::tr("ends")}};
			scene.szHighLimit = QObject::tr("Half-open maximum");
			scene.szHighZone = QObject::tr("Still half-open");
			scene.szMiddleZone = QObject::tr("Half-open starts");
			scene.waitBegin = 38;
			scene.waitEnd = 92;
			scene.szWait = QObject::tr("detection time");
			break;
		case HiHatDiagram::ACCENT:
			scene.szTitle = QObject::tr("Hit velocity, pedal not moving");
			scene.hits = {{40, 45, STATE_CLOSED, QObject::tr("edge")}, {110, 105, STATE_OPEN, QObject::tr("edge")}, {180, 45, STATE_CLOSED, QObject::tr("edge")}, {250, 105, STATE_CLOSED, QObject::tr("bow")}};
			scene.segments = {{75, STATE_CLOSED}, {145, STATE_OPEN}, {300, STATE_CLOSED}};
			scene.lowLimit = -1;
			scene.szHighLimit = QObject::tr("Velocity limit");
			scene.szHighZone = QObject::tr("Edge: open color");
			scene.szMiddleZone = QObject::tr("Closed color");
			break;
		default:
			scene.curve << QPointF(0, 5) << QPointF(25, 5) << QPointF(125, 100) << QPointF(185, 100) << QPointF(275, 5) << QPointF(300, 5);
			scene.segments = {{99, STATE_CLOSED}, {259, STATE_OPEN}, {300, STATE_CLOSED}};
			scene.notes = {{QPointF(99, 75), QPointF(14, 82), QObject::tr("opens here")}, {QPointF(259, 22), QPointF(152, 32), QObject::tr("slow: closes here")}};
			break;
		}
		return scene;
	}
}

QImage HiHatDiagram::createImage(Type type, qreal scale)
{
	const Scene scene = createScene(type);

	QImage image(qRound(WIDTH*scale), qRound(HEIGHT*scale), QImage::Format_RGB32);
	image.fill(Qt::black);

	QPainter painter(&image);
	painter.setRenderHints(QPainter::Antialiasing | QPainter::TextAntialiasing);
	painter.scale(scale, scale);

	QFont font = QApplication::font();
	font.setPixelSize(11);
	QFont fontBold = font;
	fontBold.setBold(true);
	painter.setFont(font);

	const qreal yHigh = toY(scene.highLimit);
	const qreal yLow = scene.lowLimit<0 ? PLOT_BOTTOM : toY(scene.lowLimit);
	const qreal plotWidth = PLOT_RIGHT - PLOT_LEFT;

	auto zoneColor = [](QColor color) {color.setAlpha(45); return color;};
	painter.fillRect(QRectF(PLOT_LEFT, PLOT_TOP, plotWidth, yHigh-PLOT_TOP), zoneColor(type==HALF_OPEN ? COLOR_HALF_OPEN : COLOR_OPEN));
	if (scene.lowLimit>=0)
	{
		painter.fillRect(QRectF(PLOT_LEFT, yLow, plotWidth, PLOT_BOTTOM-yLow), zoneColor(COLOR_CLOSED));
	}

	// Names of the limits (thin) and of the zones (bold)
	const qreal xName = PLOT_RIGHT + 8;
	auto drawName = [&](qreal y, const QString& szName, bool bZone)
	{
		painter.setFont(bZone ? fontBold : font);
		painter.setPen(bZone ? COLOR_TEXT : COLOR_LIMIT);
		painter.drawText(QRectF(xName, y-10, WIDTH-xName, 20), Qt::AlignLeft | Qt::AlignVCenter, szName);
	};
	auto drawLimit = [&](qreal y, const QString& szName)
	{
		painter.setPen(QPen(COLOR_LIMIT, 1, Qt::DashLine));
		painter.drawLine(QPointF(PLOT_LEFT, y), QPointF(PLOT_RIGHT+4, y));
		drawName(y, szName, false);
	};
	drawLimit(yHigh, scene.szHighLimit);
	drawName((PLOT_TOP+yHigh)/2, scene.szHighZone, true);
	drawName((yHigh+yLow)/2, scene.szMiddleZone, true);
	if (scene.lowLimit>=0)
	{
		drawLimit(yLow, scene.szLowLimit);
		drawName((yLow+PLOT_BOTTOM)/2 + 5, scene.szLowZone, true);
	}

	painter.setFont(font);
	painter.setPen(COLOR_LIMIT);
	painter.drawText(QRectF(PLOT_LEFT, 4, plotWidth, 18), Qt::AlignLeft | Qt::AlignVCenter, scene.szTitle);

	// Hits
	for (const Hit& hit : scene.hits)
	{
		painter.setPen(QPen(getColor(hit.state), 4, Qt::SolidLine, Qt::FlatCap));
		painter.drawLine(QPointF(toX(hit.time), PLOT_BOTTOM), QPointF(toX(hit.time), toY(hit.velocity)));
		painter.setPen(COLOR_TEXT);
		painter.drawText(QRectF(toX(hit.time)-30, toY(hit.velocity)-17, 60, 16), Qt::AlignCenter, hit.szText);
	}

	// Pedal
	QPolygonF curve;
	for (const QPointF& point : scene.curve)
	{
		curve << QPointF(toX(point.x()), toY(point.y()));
	}
	painter.setPen(QPen(COLOR_CURVE, 2, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
	painter.drawPolyline(curve);

	for (const Note& note : scene.notes)
	{
		painter.setPen(Qt::NoPen);
		painter.setBrush(Qt::white);
		painter.drawEllipse(QPointF(toX(note.point.x()), toY(note.point.y())), 3.5, 3.5);
		painter.setBrush(Qt::NoBrush);
		painter.setPen(COLOR_TEXT);
		painter.drawText(QPointF(toX(note.text.x()), toY(note.text.y())+4), note.szText);
	}

	// Waiting time
	if (scene.waitEnd>scene.waitBegin)
	{
		const qreal y = PLOT_TOP + 16;
		const qreal x1 = toX(scene.waitBegin);
		const qreal x2 = toX(scene.waitEnd);
		painter.setPen(QPen(COLOR_TEXT, 1));
		painter.drawLine(QPointF(x1, y), QPointF(x2, y));
		painter.drawLine(QPointF(x1, y-3), QPointF(x1, y+3));
		painter.drawLine(QPointF(x2, y-3), QPointF(x2, y+3));
		painter.drawText(QRectF((x1+x2)/2-60, y-17, 120, 14), Qt::AlignCenter, scene.szWait);
	}

	// State of the hi-hat
	qreal begin = 0;
	for (const Segment& segment : scene.segments)
	{
		const QRectF rect(toX(begin), BAND_TOP, segment.end-begin, BAND_HEIGHT);
		painter.fillRect(rect, getColor(segment.state));
		if (begin>0)
		{
			painter.setPen(QPen(Qt::black, 1));
			painter.drawLine(rect.topLeft(), rect.bottomLeft());
		}
		const QString szState = segment.state==STATE_OPEN ? QObject::tr("open") : (segment.state==STATE_HALF_OPEN ? QObject::tr("half-open") : QObject::tr("closed"));
		if (painter.fontMetrics().horizontalAdvance(szState)+4 <= rect.width())
		{
			painter.setPen(Qt::black);
			painter.drawText(rect, Qt::AlignCenter, szState);
		}
		begin = segment.end;
	}
	drawName(BAND_TOP+BAND_HEIGHT/2, type==ACCENT ? QObject::tr("Color of the hit") : QObject::tr("State of the hi-hat"), true);

	return image;
}

QString HiHatDiagram::createToolTip(Type type, const QString& szText)
{
	// The images are created only once
	static QString images[TYPE_COUNT];
	QString& szImage = images[type];
	if (szImage.isEmpty())
	{
		QByteArray data;
		QBuffer buffer(&data);
		buffer.open(QIODevice::WriteOnly);
		createImage(type, qApp->devicePixelRatio()).save(&buffer, "PNG");
		szImage = QString::fromLatin1(data.toBase64());
	}

	const QString szHtml = szText.toHtmlEscaped().replace("\n", "<br>");
	return QString("<table width=\"%1\"><tr><td>%3</td></tr><tr><td><img src=\"data:image/png;base64,%4\" width=\"%1\" height=\"%2\"></td></tr></table>")
		.arg(WIDTH).arg(HEIGHT).arg(szHtml, szImage);
}
