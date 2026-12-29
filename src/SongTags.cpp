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

#include "SongTags.h"
#include "Icons.h"

#include <QtCore/QCoreApplication>
#include <QtGui/QHelpEvent>
#include <QtGui/QPainter>
#include <QtGui/QPixmapCache>
#include <QtWidgets/QToolTip>

#include <algorithm>

namespace
{
	const int SIZE = SongTags::ICON_SIZE;
	const int SMALL_SIZE = 20;
	const int SMALL_WIDTH = 220;	// Of the area
	const int MIN_COUNT = 3;		// Displayed even if the text is a little cut
	const int MIN_TEXT = 88;
	const int LEFT_SPACE = 8;
	const int NUMBER_SPACE = 5;
	const int COLUMN_SPACE = 14;
	const int LINE_SPACE = 4;
	const int ELITE_SPACE = 8;		// After the title
	const int ELITE_PADDING = 5;

	QString tr(const char* szText) {return QCoreApplication::translate("SongTags", szText);}

	QFont getEliteFont(QFont font)
	{
		const double RATIO = 0.74;
		font.setBold(true);
		font.pixelSize()>0 ? font.setPixelSize(qRound(RATIO*font.pixelSize())) : font.setPointSizeF(RATIO*font.pointSizeF());
		font.setLetterSpacing(QFont::AbsoluteSpacing, 0.5);
		return font;
	}

	QString getEliteText() {return tr("ELITE");}

	/// An icon is a drawing: it is slow to make for each line of a list
	void drawIcon(QPainter& rPainter, const QRect& rect, int technique)
	{
		const double ratio = rPainter.device()->devicePixelRatioF();
		const QString key = QString("SongTag %1 %2 %3 %4").arg(technique).arg(rect.width()).arg(ratio).arg(QGuiApplication::palette().color(QPalette::Active, QPalette::WindowText).name());
		QPixmap pixmap;
		if (!QPixmapCache::find(key, &pixmap))
		{
			pixmap = QPixmap((QSizeF(rect.size())*ratio).toSize());
			pixmap.setDevicePixelRatio(ratio);
			pixmap.fill(Qt::transparent);
			QPainter painter(&pixmap);
			SongTags::getIcon(technique).paint(&painter, QRect(QPoint(0, 0), rect.size()));
			painter.end();
			QPixmapCache::insert(key, pixmap);
		}
		rPainter.drawPixmap(rect.topLeft(), pixmap);
	}
}

QIcon SongTags::getIcon(int technique) {return Icons::get(Icons::Type(Icons::FIRST_TECHNIQUE+technique));}

SongTags::Layout::Layout(const std::vector<int>& tags, const QRect& area, int textWidth):
	_tags(tags),
	_area(area),
	_size(std::min(area.width()<SMALL_WIDTH ? SMALL_SIZE : SIZE, area.height())),
	_step(_size+(area.width()<SMALL_WIDTH ? 3 : 5))
{
	const int minCount = std::min(MIN_COUNT, (area.width()-MIN_TEXT)/_step);
	const int count = std::max(0, std::max(minCount, (area.width()-textWidth-LEFT_SPACE)/_step));
	_tags.resize(std::min(_tags.size(), size_t(count)));
	std::sort(_tags.begin(), _tags.end());
}

int SongTags::Layout::getWidth() const {return _tags.empty() ? 0 : int(_tags.size())*_step+LEFT_SPACE;}

QRect SongTags::Layout::getRect(int technique) const
{
	const auto it = std::find(_tags.begin(), _tags.end(), technique);
	return it!=_tags.end() ? QRect(_area.right()+1-int(_tags.end()-it)*_step, _area.top()+(_area.height()-_size)/2, _size, _size) : QRect();
}

void SongTags::Layout::draw(QPainter& rPainter) const
{
	for (int technique : _tags)
	{
		drawIcon(rPainter, getRect(technique), technique);
	}
}

int SongTags::Layout::find(const QPoint& position) const
{
	const auto it = std::find_if(_tags.begin(), _tags.end(), [&](int technique) {return getRect(technique).adjusted(-1, -4, 1, 4).contains(position);});
	return it!=_tags.end() ? *it : -1;
}

QString SongTags::getToolTip(const SongTechniques& techniques, int technique, bool bActive)
{
	const QString text = techniques.getText(technique);
	return QString("%1%2\n%3").arg(text.left(1).toUpper(), text.mid(1), bActive ? tr("Click to see the other songs again") : tr("Click to see only the songs with this icon"));
}

QSize SongTags::getEliteSize(const QFont& font)
{
	const QFontMetrics metrics(getEliteFont(font));
	return QSize(metrics.horizontalAdvance(getEliteText())+2*ELITE_PADDING, metrics.height()+2);
}

int SongTags::getEliteWidth(const QFont& font) {return getEliteSize(font).width()+ELITE_SPACE;}

QRect SongTags::getEliteRect(const QRect& line, int titleWidth, const QFont& font)
{
	const QSize size = getEliteSize(font);
	return QRect(QPoint(line.left()+titleWidth+ELITE_SPACE, line.top()+(line.height()-size.height()+1)/2), size);
}

void SongTags::drawElite(QPainter& rPainter, const QRect& rect, const QFont& font, const QColor& color)
{
	QColor fill = color;
	fill.setAlphaF(0.66f);
	rPainter.save();
	rPainter.setRenderHint(QPainter::Antialiasing);
	rPainter.setPen(Qt::NoPen);
	rPainter.setBrush(fill);
	rPainter.drawRoundedRect(rect, 3, 3);
	rPainter.setFont(getEliteFont(font));
	rPainter.setPen(color.lightness()<128 ? Qt::white : Qt::black); // The color behind the title can be transparent in some styles
	rPainter.drawText(rect, Qt::AlignCenter, getEliteText());
	rPainter.restore();
}

QString SongTags::getEliteToolTip()
{
	return tr("Track for the Elite Drums\nThe scores of this song have the drums of a real kit: open hi-hat, flams, ghost notes, two crashes");
}

SongTagIcon::SongTagIcon(int technique, QWidget* pParent):QWidget(pParent),
	_technique(technique)
{
	setFixedSize(SIZE, SIZE);
}

void SongTagIcon::paintEvent(QPaintEvent*)
{
	QPainter painter(this);
	drawIcon(painter, rect(), _technique);
}

SongTagsView::SongTagsView(QWidget* pParent):QWidget(pParent)
{
	QSizePolicy policy(QSizePolicy::Preferred, QSizePolicy::Fixed);
	policy.setHeightForWidth(true);
	setSizePolicy(policy);
}

void SongTagsView::setTechniques(const SongTechniques& techniques, const std::vector<int>& shown)
{
	_techniques = techniques;
	_shown = shown;
	QStringList texts;
	for (int technique : _shown)
	{
		texts << _techniques.getText(technique);
	}
	setAccessibleName(texts.join(", "));
	updateGeometry();
	update();
}

std::vector<QRect> SongTagsView::getRects(int width) const
{
	std::vector<QRect> rects;
	int x = 0;
	int y = 0;
	for (int technique : _shown)
	{
		const int itemWidth = SIZE+NUMBER_SPACE+fontMetrics().horizontalAdvance(QString::number(_techniques.get(technique)));
		if (x>0 && x+itemWidth>width)
		{
			x = 0;
			y += SIZE+LINE_SPACE;
		}
		rects.push_back(QRect(x, y, itemWidth, SIZE));
		x += itemWidth+COLUMN_SPACE;
	}
	return rects;
}

int SongTagsView::heightForWidth(int width) const
{
	const std::vector<QRect> rects = getRects(width);
	return rects.empty() ? 0 : rects.back().bottom()+1;
}

QSize SongTagsView::sizeHint() const
{
	const int WIDTH = 300;
	return QSize(WIDTH, heightForWidth(WIDTH));
}

QSize SongTagsView::minimumSizeHint() const {return QSize(80, SIZE);}

void SongTagsView::paintEvent(QPaintEvent*)
{
	QPainter painter(this);
	painter.setPen(palette().color(QPalette::WindowText));
	const std::vector<QRect> rects = getRects(width());
	for (size_t i=0; i<rects.size(); ++i)
	{
		drawIcon(painter, QRect(rects[i].topLeft(), QSize(SIZE, SIZE)), _shown[i]);
		painter.drawText(rects[i].adjusted(SIZE+NUMBER_SPACE, 0, 1, 0), Qt::AlignLeft|Qt::AlignVCenter, QString::number(_techniques.get(_shown[i])));
	}
}

bool SongTagsView::event(QEvent* pEvent)
{
	if (pEvent->type()!=QEvent::ToolTip)
	{
		return QWidget::event(pEvent);
	}
	const QHelpEvent* pHelp = static_cast<QHelpEvent*>(pEvent);
	const std::vector<QRect> rects = getRects(width());
	const auto it = std::find_if(rects.begin(), rects.end(), [pHelp](const QRect& rect) {return rect.contains(pHelp->pos());});
	if (it==rects.end())
	{
		QToolTip::hideText();
		return true;
	}
	const int technique = _shown[size_t(it-rects.begin())];
	const QString text = _techniques.getText(technique);
	QToolTip::showText(pHelp->globalPos(), QString("%1%2\n%3").arg(text.left(1).toUpper(), text.mid(1), SongTechniques::getToolTip(technique)), this, *it);
	return true;
}
