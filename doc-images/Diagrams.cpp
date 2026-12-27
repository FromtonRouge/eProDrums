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

#include "Diagrams.h"

#include "HiHatDiagram.h"
#include "Pad.h"

#include <QtCore/QDir>
#include <QtCore/QtMath>
#include <QtGui/QImage>
#include <QtGui/QPainter>
#include <QtGui/QPainterPath>
#include <QtWidgets/QApplication>

#include <vector>

namespace
{
	const QColor COLOR_TEXT(235, 235, 235);
	const QColor COLOR_LIMIT(170, 170, 170);
	const QColor COLOR_BOX(45, 48, 56);
	const QColor COLOR_APPLICATION(38, 70, 110);
	const QColor COLOR_IGNORED(130, 130, 130);
	const QColor COLOR_CROSS(255, 70, 70);
	const QColor COLOR_AREA(240, 230, 90);

	QColor padColor(Pad::Type type) {return QColor(Pad::getDefaultColor(type));}

	class Canvas
	{
	public:
		Canvas(int width, int height):_image(width, height, QImage::Format_RGB32)
		{
			_image.fill(Qt::black);
			_painter.begin(&_image);
			_painter.setRenderHints(QPainter::Antialiasing | QPainter::TextAntialiasing);
		}

		bool save(const QDir& dir, const QString& name)
		{
			_painter.end();
			return _image.save(dir.filePath(name));
		}

		QPainter& painter() {return _painter;}

		void text(const QRectF& rect, const QString& szText, int flags=Qt::AlignCenter, const QColor& color=COLOR_TEXT, bool bBold=false, int size=12)
		{
			QFont font = QApplication::font();
			font.setPixelSize(size);
			font.setBold(bBold);
			_painter.setFont(font);
			_painter.setPen(color);
			_painter.drawText(rect, flags|Qt::TextWordWrap, szText);
		}

		/// Text on one line starting at x, centered on y
		void label(qreal x, qreal y, const QString& szText, const QColor& color=COLOR_TEXT, bool bBold=false, int size=12)
		{
			text(QRectF(x, y-12, 600, 24), szText, Qt::AlignLeft|Qt::AlignVCenter, color, bBold, size);
		}

		void box(const QRectF& rect, const QString& szTitle, const QString& szText, const QColor& color=COLOR_BOX)
		{
			_painter.setPen(QPen(color.lighter(190), 1.2));
			_painter.setBrush(color);
			_painter.drawRoundedRect(rect, 6, 6);
			if (szText.isEmpty())
			{
				text(rect, szTitle, Qt::AlignCenter, Qt::white, true, 13);
			}
			else
			{
				text(QRectF(rect.left()+4, rect.top()+7, rect.width()-8, 20), szTitle, Qt::AlignCenter, Qt::white, true, 13);
				text(rect.adjusted(6, 28, -6, -5), szText);
			}
		}

		void arrow(const QPointF& from, const QPointF& to, const QString& szText=QString(), const QColor& color=COLOR_TEXT)
		{
			const qreal angle = qAtan2(to.y()-from.y(), to.x()-from.x());
			const QPointF base = to - 9*QPointF(qCos(angle), qSin(angle));
			const QPointF side = 4.5*QPointF(-qSin(angle), qCos(angle));
			_painter.setPen(QPen(color, 1.8));
			_painter.drawLine(from, base);
			_painter.setPen(Qt::NoPen);
			_painter.setBrush(color);
			_painter.drawPolygon(QPolygonF() << to << base+side << base-side);
			if (!szText.isEmpty())
			{
				const QPointF center = (from+to)/2;
				text(QRectF(center.x()-70, center.y()-24, 140, 20), szText, Qt::AlignCenter, COLOR_LIMIT, false, 11);
			}
		}

		/// Vertical line whose height is the velocity
		void hit(qreal x, qreal bottom, qreal height, const QColor& color, const QString& szText=QString())
		{
			_painter.setPen(QPen(color, 5, Qt::SolidLine, Qt::FlatCap));
			_painter.drawLine(QPointF(x, bottom), QPointF(x, bottom-height));
			if (!szText.isEmpty())
			{
				text(QRectF(x-60, bottom-height-19, 120, 16), szText, Qt::AlignCenter, COLOR_TEXT, false, 11);
			}
		}

		void ignoredHit(qreal x, qreal bottom, qreal height)
		{
			hit(x, bottom, height, COLOR_IGNORED);
			_painter.setPen(QPen(COLOR_CROSS, 2.2));
			_painter.drawLine(QPointF(x-5, bottom-height-5), QPointF(x+5, bottom-height+5));
			_painter.drawLine(QPointF(x-5, bottom-height+5), QPointF(x+5, bottom-height-5));
		}

		void axis(qreal left, qreal right, qreal y, const QString& szText=QObject::tr("time"))
		{
			arrow(QPointF(left, y), QPointF(right, y), QString(), COLOR_LIMIT);
			text(QRectF(right-60, y+3, 60, 16), szText, Qt::AlignRight, COLOR_LIMIT, false, 11);
		}

		/// Duration between two times
		void duration(qreal x1, qreal x2, qreal y, const QString& szText)
		{
			_painter.setPen(QPen(COLOR_TEXT, 1));
			_painter.drawLine(QPointF(x1, y), QPointF(x2, y));
			_painter.drawLine(QPointF(x1, y-4), QPointF(x1, y+4));
			_painter.drawLine(QPointF(x2, y-4), QPointF(x2, y+4));
			text(QRectF((x1+x2)/2-110, y+3, 220, 16), szText, Qt::AlignCenter, COLOR_TEXT, false, 11);
		}

		void area(const QPolygonF& polygon, const QColor& color=COLOR_AREA, bool bOutline=true)
		{
			QColor brush(color);
			brush.setAlpha(75);
			_painter.setPen(bOutline ? QPen(color, 1, Qt::DashLine) : QPen(Qt::NoPen));
			_painter.setBrush(brush);
			_painter.drawPolygon(polygon);
		}

		/// Note of a game
		void gem(const QPointF& center, const QColor& color, const QString& szText)
		{
			_painter.setPen(QPen(Qt::white, 1.2));
			_painter.setBrush(color);
			_painter.drawEllipse(center, 13, 13);
			text(QRectF(center.x()-60, center.y()+15, 120, 16), szText, Qt::AlignCenter, COLOR_TEXT, false, 11);
		}

	private:
		QImage		_image;
		QPainter	_painter;
	};

	bool createFlow(const QDir& dir)
	{
		Canvas canvas(680, 150);
		canvas.box(QRectF(10, 30, 160, 90), QObject::tr("Electronic drums"), QObject::tr("send a midi note for\neach hit, and the position\nof the hi-hat pedal"));
		canvas.box(QRectF(255, 15, 170, 120), QObject::tr("eProDrums"), QObject::tr("removes the double hits,\nopen or closed hi-hat,\nsimultaneous crashes,\nflams, ghost notes..."), COLOR_APPLICATION);
		canvas.box(QRectF(510, 30, 160, 90), QObject::tr("Game"), QObject::tr("Rock Band\nor YARG"));
		canvas.arrow(QPointF(174, 75), QPointF(251, 75), QObject::tr("midi"));
		canvas.arrow(QPointF(429, 75), QPointF(506, 75), QObject::tr("corrected midi"));
		return canvas.save(dir, "diagram-flow.png");
	}

	bool createConnections(const QDir& dir)
	{
		bool bOk = true;
		{
			Canvas canvas(680, 262);
			canvas.box(QRectF(10, 30, 170, 74), QObject::tr("Electronic drums"), QObject::tr("5-pin MIDI OUT socket\nof the drum module"));
			canvas.box(QRectF(255, 30, 170, 74), QObject::tr("USB-MIDI adapter"), QObject::tr("2 plugs: IN and OUT"));
			canvas.box(QRectF(500, 30, 170, 74), QObject::tr("Game adapter"), QObject::tr("Mad Catz MIDI PRO-Adapter\nor equivalent"));
			canvas.box(QRectF(255, 176, 170, 74), QObject::tr("Computer"), QObject::tr("eProDrums"), COLOR_APPLICATION);
			canvas.box(QRectF(500, 176, 170, 74), QObject::tr("Console"), QObject::tr("Rock Band"));
			canvas.arrow(QPointF(184, 67), QPointF(251, 67), QObject::tr("midi"));
			canvas.arrow(QPointF(429, 67), QPointF(496, 67), QObject::tr("midi"));
			canvas.arrow(QPointF(315, 108), QPointF(315, 172));
			canvas.arrow(QPointF(365, 172), QPointF(365, 108));
			canvas.text(QRectF(205, 128, 104, 24), QObject::tr("what you play"), Qt::AlignRight|Qt::AlignVCenter, COLOR_LIMIT, false, 11);
			canvas.text(QRectF(372, 128, 104, 24), QObject::tr("corrected notes"), Qt::AlignLeft|Qt::AlignVCenter, COLOR_LIMIT, false, 11);
			canvas.arrow(QPointF(585, 108), QPointF(585, 172));
			bOk = canvas.save(dir, "diagram-console.png") && bOk;
		}
		{
			Canvas canvas(680, 170);
			QPainter& painter = canvas.painter();
			painter.setPen(QPen(COLOR_LIMIT, 1, Qt::DashLine));
			painter.setBrush(Qt::NoBrush);
			painter.drawRoundedRect(QRectF(205, 10, 465, 150), 8, 8);
			canvas.text(QRectF(215, 15, 300, 18), QObject::tr("Computer"), Qt::AlignLeft, COLOR_LIMIT, true);
			canvas.box(QRectF(10, 50, 135, 80), QObject::tr("Electronic drums"), QObject::tr("USB cable or\nUSB-MIDI adapter"));
			canvas.box(QRectF(220, 50, 125, 80), QObject::tr("eProDrums"), QObject::tr("Midi in: the drums\nMidi out: loopMIDI"), COLOR_APPLICATION);
			canvas.box(QRectF(395, 50, 115, 80), QObject::tr("loopMIDI"), QObject::tr("virtual midi cable"));
			canvas.box(QRectF(560, 50, 100, 80), QObject::tr("YARG"), QObject::tr("listens to\nloopMIDI"));
			canvas.arrow(QPointF(149, 90), QPointF(216, 90));
			canvas.arrow(QPointF(349, 90), QPointF(391, 90));
			canvas.arrow(QPointF(514, 90), QPointF(556, 90));
			bOk = canvas.save(dir, "diagram-pc.png") && bOk;
		}
		return bOk;
	}

	/// Trigger, pad, slot
	bool createChain(const QDir& dir)
	{
		Canvas canvas(680, 196);
		canvas.box(QRectF(10, 52, 120, 84), QObject::tr("Hit"), QObject::tr("you hit your\nhi-hat: note 42"));
		canvas.box(QRectF(180, 52, 140, 84), QObject::tr("Trigger"), QObject::tr("Hi-Hat Cymbal\nnotes 42, 46, 22, 26\ndouble hits removed"), COLOR_APPLICATION);
		canvas.box(QRectF(370, 52, 120, 84), QObject::tr("Pad"), QObject::tr("Hi-hat"), COLOR_APPLICATION);
		canvas.box(QRectF(540, 14, 130, 70), QObject::tr("Slot: Rock Band"), QObject::tr("open hi-hat = Ride,\nnote 51"), COLOR_APPLICATION);
		canvas.box(QRectF(540, 104, 130, 70), QObject::tr("Slot: YARG Elite"), QObject::tr("open hi-hat =\nOpen Hi-hat, note 46"), COLOR_APPLICATION);
		canvas.arrow(QPointF(134, 94), QPointF(176, 94));
		canvas.arrow(QPointF(324, 94), QPointF(366, 94));
		canvas.arrow(QPointF(494, 86), QPointF(536, 52));
		canvas.arrow(QPointF(494, 102), QPointF(536, 136));
		canvas.text(QRectF(180, 142, 140, 34), QObject::tr("your drum kit,\none file per kit"), Qt::AlignHCenter|Qt::AlignTop, COLOR_LIMIT, false, 11);
		canvas.text(QRectF(370, 142, 120, 34), QObject::tr("what it plays"), Qt::AlignHCenter|Qt::AlignTop, COLOR_LIMIT, false, 11);
		return canvas.save(dir, "diagram-chain.png");
	}

	const qreal BOTTOM = 172;

	void drawDoubleHits(Canvas& canvas, const std::vector<bool>& ignored)
	{
		const qreal x[] = {60, 114, 174, 300, 470};
		const qreal heights[] = {118, 26, 15, 62, 108};
		const char* names[] = {"real hit", "", "", "real soft hit", "real hit"};
		for (int i=0; i<5; ++i)
		{
			if (ignored[i])
			{
				canvas.ignoredHit(x[i], BOTTOM, heights[i]);
			}
			else
			{
				canvas.hit(x[i], BOTTOM, heights[i], padColor(Pad::SNARE), QObject::tr(names[i]));
			}
		}
		canvas.text(QRectF(94, BOTTOM-heights[1]-28, 104, 16), QObject::tr("bounces"), Qt::AlignCenter, COLOR_TEXT, false, 11);
		canvas.axis(20, 650, BOTTOM);
		canvas.label(20, 14, QObject::tr("Velocity"), COLOR_LIMIT, false, 11);
	}

	bool createDoubleHits(const QDir& dir)
	{
		const std::vector<bool> ignored = {false, true, true, false, false};
		bool bOk = true;
		{
			Canvas canvas(680, 214);
			for (qreal x : {60., 300., 470.})
			{
				canvas.area(QPolygonF(QRectF(x, 30, 130, BOTTOM-30)), COLOR_AREA, false);
			}
			drawDoubleHits(canvas, ignored);
			canvas.duration(60, 190, BOTTOM+12, QObject::tr("mask time: everything is ignored"));
			bOk = canvas.save(dir, "diagram-mask-time.png") && bOk;
		}
		{
			Canvas canvas(680, 214);
			const qreal WINDOW = 200;
			const qreal LEVEL = 0.45;
			const qreal x[] = {60, 300, 470};
			const qreal heights[] = {118, 62, 108};
			for (int i=0; i<3; ++i)
			{
				const qreal right = qMin(x[i]+WINDOW, qreal(640));
				canvas.area(QPolygonF() << QPointF(x[i], BOTTOM) << QPointF(x[i], BOTTOM-heights[i]*LEVEL)
					<< QPointF(right, BOTTOM-heights[i]*LEVEL*(1-(right-x[i])/WINDOW)) << QPointF(right, BOTTOM));
			}
			drawDoubleHits(canvas, ignored);
			canvas.duration(60, 260, BOTTOM+12, QObject::tr("retrig window"));
			canvas.painter().setPen(QPen(COLOR_TEXT, 1));
			canvas.painter().drawLine(QPointF(40, BOTTOM), QPointF(40, BOTTOM-heights[0]*LEVEL));
			canvas.painter().drawLine(QPointF(36, BOTTOM-heights[0]*LEVEL), QPointF(44, BOTTOM-heights[0]*LEVEL));
			canvas.text(QRectF(0, BOTTOM-heights[0]*LEVEL-34, 56, 32), QObject::tr("retrig\nlevel"), Qt::AlignCenter, COLOR_TEXT, false, 11);
			bOk = canvas.save(dir, "diagram-retrig.png") && bOk;
		}
		return bOk;
	}

	bool createFootSplash(const QDir& dir)
	{
		Canvas canvas(680, 226);
		const qreal bottom = 180;
		auto y = [&](qreal position) {return bottom - position*140/127;};

		// Mask window
		canvas.area(QPolygonF(QRectF(QPointF(258, y(42)), QPointF(358, bottom))), QColor(255, 80, 255));

		canvas.painter().setPen(QPen(QColor(245, 255, 166), 2, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
		canvas.painter().setBrush(Qt::NoBrush);
		canvas.painter().drawPolyline(QPolygonF() << QPointF(20, y(105)) << QPointF(215, y(105)) << QPointF(292, y(4)) << QPointF(660, y(4)));
		canvas.label(20, y(105)-14, QObject::tr("pedal open"));
		canvas.label(222, y(105)-2, QObject::tr("closed quickly with the foot"));

		canvas.ignoredHit(308, bottom, 24);
		canvas.label(366, y(42)+8, QObject::tr("the cymbal vibrates: false hit, ignored"));
		canvas.hit(620, bottom, 95, padColor(Pad::HIHAT), QObject::tr("real hit"));
		canvas.duration(258, 358, bottom+13, QObject::tr("mask time"));
		canvas.axis(20, 660, bottom);
		canvas.label(20, 12, QObject::tr("Pedal position and hits"), COLOR_LIMIT, false, 11);
		return canvas.save(dir, "diagram-foot-splash.png");
	}

	bool createChameleon(const QDir& dir)
	{
		Canvas canvas(680, 214);
		const QColor green = padColor(Pad::RIGHT_CRASH);
		const QColor yellow = padColor(Pad::HIHAT);
		canvas.text(QRectF(10, 8, 200, 18), QObject::tr("You hit two crashes"), Qt::AlignCenter, Qt::white, true);
		canvas.text(QRectF(250, 8, 190, 18), QObject::tr("The game receives"), Qt::AlignCenter, Qt::white, true);
		canvas.text(QRectF(480, 8, 190, 18), QObject::tr("The song expects"), Qt::AlignCenter, Qt::white, true);

		canvas.hit(80, 160, 90, padColor(Pad::LEFT_CRASH), QObject::tr("left crash"));
		canvas.hit(142, 160, 98, green, QObject::tr("right crash"));
		canvas.axis(20, 205, 160);

		canvas.label(232, 44, QObject::tr("without the conversion"), COLOR_LIMIT, false, 11);
		canvas.gem(QPointF(300, 74), green, QObject::tr("green"));
		canvas.gem(QPointF(380, 74), green, QObject::tr("green"));
		canvas.label(232, 130, QObject::tr("with the conversion"), COLOR_LIMIT, false, 11);
		canvas.gem(QPointF(300, 160), yellow, QObject::tr("yellow"));
		canvas.gem(QPointF(380, 160), green, QObject::tr("green"));

		canvas.gem(QPointF(535, 117), yellow, QObject::tr("yellow"));
		canvas.gem(QPointF(615, 117), green, QObject::tr("green"));
		canvas.text(QRectF(405, 60, 90, 28), QObject::tr("missed"), Qt::AlignCenter, COLOR_CROSS, true);
		canvas.text(QRectF(405, 146, 90, 28), QObject::tr("OK"), Qt::AlignCenter, green, true);
		return canvas.save(dir, "diagram-chameleon.png");
	}

	bool createFlam(const QDir& dir)
	{
		Canvas canvas(680, 214);
		const QColor red = padColor(Pad::SNARE);
		const QColor yellow = padColor(Pad::TOM1);
		canvas.text(QRectF(10, 8, 300, 18), QObject::tr("You play a flam on the snare"), Qt::AlignCenter, Qt::white, true);
		canvas.text(QRectF(370, 8, 300, 18), QObject::tr("The game receives"), Qt::AlignCenter, Qt::white, true);
		canvas.hit(120, 160, 45, red, QObject::tr("soft"));
		canvas.hit(180, 160, 100, red, QObject::tr("strong"));
		canvas.duration(120, 180, 173, QObject::tr("very short time"));
		canvas.axis(30, 300, 160);
		canvas.arrow(QPointF(315, 100), QPointF(365, 100));
		canvas.hit(480, 160, 45, red, QObject::tr("Snare (red)"));
		canvas.hit(560, 160, 100, yellow, QObject::tr("Tom 1 (yellow)"));
		canvas.axis(390, 660, 160);
		return canvas.save(dir, "diagram-flam.png");
	}

	bool createGhost(const QDir& dir)
	{
		Canvas canvas(680, 190);
		const QColor red = padColor(Pad::SNARE);
		const qreal bottom = 150;
		const qreal limit = 38;
		canvas.area(QPolygonF(QRectF(20, bottom-limit, 490, limit)));
		canvas.hit(60, bottom, 105, red, QObject::tr("sent"));
		canvas.ignoredHit(130, bottom, 22);
		canvas.ignoredHit(200, bottom, 28);
		canvas.hit(270, bottom, 100, red, QObject::tr("sent"));
		canvas.ignoredHit(340, bottom, 18);
		canvas.hit(410, bottom, 62, red, QObject::tr("sent"));
		canvas.ignoredHit(480, bottom, 26);
		canvas.label(520, bottom-limit, QObject::tr("Velocity limit"), COLOR_LIMIT);
		canvas.label(520, bottom-limit/2+3, QObject::tr("ghost notes, ignored"), COLOR_TEXT, true);
		canvas.axis(20, 660, bottom);
		canvas.label(20, 12, QObject::tr("Velocity"), COLOR_LIMIT, false, 11);
		return canvas.save(dir, "diagram-ghost.png");
	}

	/// The same hits in the two templates
	bool createSlots(const QDir& dir)
	{
		Canvas canvas(680, 236);
		const QColor closed = padColor(Pad::HIHAT);
		const QColor ride = padColor(Pad::RIDE);
		const QColor open = padColor(Pad::OPEN_HIHAT);
		const qreal x[] = {240, 360, 480, 600};
		const char* played[] = {"closed", "opened quickly", "opened slowly", "closed"};
		canvas.label(14, 34, QObject::tr("You hit the hi-hat"), Qt::white, true);
		canvas.label(14, 96, QObject::tr("Slot \"Rock Band\""), Qt::white, true);
		canvas.label(14, 178, QObject::tr("Slot \"YARG Elite\""), Qt::white, true);
		canvas.painter().setPen(QPen(COLOR_LIMIT, 1, Qt::DotLine));
		canvas.painter().drawLine(QPointF(10, 58), QPointF(670, 58));
		canvas.painter().drawLine(QPointF(10, 144), QPointF(670, 144));
		for (int i=0; i<4; ++i)
		{
			canvas.text(QRectF(x[i]-60, 22, 120, 24), QObject::tr(played[i]));
			const bool bRide = i==1;
			const bool bOpen = i==1 || i==2;
			canvas.gem(QPointF(x[i], 90), bRide?ride:closed, bRide?QObject::tr("Ride"):QObject::tr("Hi-hat"));
			canvas.gem(QPointF(x[i], 172), bOpen?open:closed, bOpen?QObject::tr("Open Hi-hat"):QObject::tr("Hi-hat"));
		}
		canvas.text(QRectF(410, 119, 140, 18), QObject::tr("(half-open mode)"), Qt::AlignCenter, COLOR_LIMIT, false, 11);
		canvas.text(QRectF(200, 206, 470, 20), QObject::tr("only the real state of the hi-hat"), Qt::AlignCenter, COLOR_LIMIT, false, 11);
		return canvas.save(dir, "diagram-slots.png");
	}

	/// Without buffer the first hit is already sent when the second one arrives
	bool createBuffer(const QDir& dir)
	{
		Canvas canvas(680, 262);
		const QColor purple = padColor(Pad::LEFT_CRASH);
		const QColor blue = padColor(Pad::RIDE);
		const QColor yellow = padColor(Pad::HIHAT);
		canvas.label(14, 16, QObject::tr("Buffer = 0"), Qt::white, true);
		canvas.label(110, 16, QObject::tr("the left crash is sent at once, before eProDrums knows that the ride is also hit"), COLOR_LIMIT);
		canvas.hit(80, 104, 55, purple, QObject::tr("left crash"));
		canvas.hit(150, 104, 55, blue, QObject::tr("ride"));
		canvas.axis(20, 260, 104);
		canvas.arrow(QPointF(290, 75), QPointF(350, 75), QObject::tr("no delay"));
		canvas.gem(QPointF(440, 70), purple, QObject::tr("Left Crash"));
		canvas.gem(QPointF(530, 70), blue, QObject::tr("Ride"));

		canvas.painter().setPen(QPen(COLOR_LIMIT, 1, Qt::DotLine));
		canvas.painter().drawLine(QPointF(10, 130), QPointF(670, 130));

		canvas.label(14, 146, QObject::tr("Buffer = 30"), Qt::white, true);
		canvas.label(110, 146, QObject::tr("eProDrums waits 30 ms: it sees both hits and can convert the first one"), COLOR_LIMIT);
		canvas.area(QPolygonF(QRectF(80, 200, 110, 30)));
		canvas.hit(80, 230, 40, purple, QObject::tr("left crash"));
		canvas.hit(150, 230, 40, blue, QObject::tr("ride"));
		canvas.axis(20, 260, 230);
		canvas.arrow(QPointF(290, 205), QPointF(350, 205), QObject::tr("30 ms later"));
		canvas.gem(QPointF(440, 200), yellow, QObject::tr("Hi-hat"));
		canvas.gem(QPointF(530, 200), blue, QObject::tr("Ride"));
		return canvas.save(dir, "diagram-buffer.png");
	}
}

bool Diagrams::create(const QString& directory)
{
	const QDir dir(directory);
	bool bOk = true;
	for (bool (*pCreate)(const QDir&) : {createFlow, createConnections, createChain, createDoubleHits, createFootSplash, createChameleon, createFlam, createGhost, createSlots, createBuffer})
	{
		bOk = pCreate(dir) && bOk;
	}

	const char* const names[HiHatDiagram::TYPE_COUNT] = {"zones", "position", "speed", "acceleration", "half-open", "accent"};
	for (int type=0; type<HiHatDiagram::TYPE_COUNT; ++type)
	{
		bOk = HiHatDiagram::createImage(HiHatDiagram::Type(type), 1.5).save(dir.filePath(QString("diagram-hi-hat-%1.png").arg(names[type]))) && bOk;
	}
	return bOk;
}
