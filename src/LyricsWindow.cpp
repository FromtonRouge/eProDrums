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

#include "LyricsWindow.h"
#include "ExercisePlayer.h"

#include <QtGui/QGuiApplication>
#include <QtGui/QKeyEvent>
#include <QtGui/QPainter>
#include <QtGui/QScreen>
#include <QtGui/QTextLayout>
#include <QtWidgets/QApplication>

#include <algorithm>
#include <cmath>

namespace
{
	const int PERIOD(40);			///< In ms. Nothing is drawn if the text has not changed
	const int MOVING_PERIOD(16);	///< The same while the lines are moving, or while a syllable is sung
	const int MOVING_TIME(350);		///< From a line to the next one, in ms. The singer already reads the new one
	const double WAIT(4);			///< A longer silence is announced, in s
	const QColor BACKGROUND(16, 18, 22);
	const QColor TEXT(255, 255, 255);
	const QColor SUNG(255, 196, 60);
	const QColor SOFT(150, 156, 166);
	const int AFTER_ALPHA(150);		///< The third line is darker

	/// Centered text on several lines
	double layOut(QTextLayout& rLayout, double width)
	{
		QTextOption option(Qt::AlignHCenter);
		option.setWrapMode(QTextOption::WordWrap);
		rLayout.setTextOption(option);
		double height = 0;
		rLayout.beginLayout();
		for (QTextLine line=rLayout.createLine(); line.isValid(); line=rLayout.createLine())
		{
			line.setLineWidth(width);
			line.setPosition(QPointF(0, height));
			height += line.height();
		}
		rLayout.endLayout();
		return height;
	}

	double getHeight(const QFont& font, const QString& text, double width)
	{
		QTextLayout layout(text, font);
		return layOut(layout, width);
	}

	/// @return Its height
	double drawText(QPainter& rPainter, const QFont& font, const QString& text, double width, double top, double left, const QColor& color)
	{
		QTextLayout layout(text, font);
		const double height = layOut(layout, width);
		rPainter.setPen(color);
		layout.draw(&rPainter, QPointF(left, top));
		return height;
	}

	/// Where the voice is in a text
	struct Front
	{
		int		line;
		double	x;
	};

	Front getFront(const QTextLayout& layout, double length)
	{
		const int letter = int(length);
		for (int i=0; i<layout.lineCount(); ++i)
		{
			const QTextLine line = layout.lineAt(i);
			if (letter<line.textStart()+line.textLength() || i==layout.lineCount()-1)
			{
				const double x = line.cursorToX(letter);
				return Front{i, x+(line.cursorToX(letter+1)-x)*(length-letter)};
			}
		}
		return Front{-1, 0};
	}

	/// @return Rectangle of what is sung in one line of a text, in the text
	QRectF getSungRect(const QTextLayout& layout, const Front& front, int index)
	{
		const QTextLine line = layout.lineAt(index);
		const QRectF rect(0, line.y(), line.width(), line.height());
		return index<front.line ? rect : layout.text().isRightToLeft() ? rect.adjusted(front.x, 0, 0, 0) : QRectF(0, line.y(), front.x, line.height());
	}

	/// A text while it moves
	/// @param sungLength Number of letters in the color of what is sung
	/// @param scale From the middle of its top
	void drawMoving(QPainter& rPainter, const QFont& font, const QString& text, double sungLength, double width, double top, double left, const QColor& color, double scale, double opacity)
	{
		if (opacity<=0 || text.isEmpty())
		{
			return;
		}
		rPainter.save();
		rPainter.setOpacity(std::min(1., opacity));
		rPainter.translate(left+width/2, top);
		rPainter.scale(scale, scale);
		rPainter.translate(-width/2, 0);
		QTextLayout layout(text, font);
		layOut(layout, width);
		QRegion sung;
		if (sungLength>0)
		{
			const Front front = getFront(layout, sungLength);
			for (int i=0; i<=front.line; ++i) {sung += getSungRect(layout, front, i).toAlignedRect();}
		}
		const QRegion all = layout.boundingRect().toAlignedRect().adjusted(-int(width), -int(font.pixelSize()), int(width), int(font.pixelSize()));
		const auto draw = [&](const QRegion& region, const QColor& textColor)
		{
			if (!region.isEmpty())
			{
				rPainter.setClipRegion(region);
				rPainter.setPen(textColor);
				layout.draw(&rPainter, QPointF());
			}
		};
		draw(all-sung, color);
		draw(sung, SUNG);
		rPainter.restore();
	}

	QFont getSized(QFont font, double size, bool bBold)
	{
		font.setPixelSize(std::max(8, int(size)));
		font.setBold(bBold);
		return font;
	}

	QString getWaitText(int seconds) {return QString("%1 %2").arg(QChar(0x266A)).arg(seconds);}

	double mix(double from, double to, double ratio) {return from+(to-from)*ratio;}
}

LyricsWindow::LyricsWindow(ExercisePlayer* pPlayer, QWidget* pParent): QWidget(pParent, Qt::Window),
	_pPlayer(pPlayer),
	_bPlaying(false),
	_pageTop(0)
{
	setObjectName("lyricsWindow");
	setWindowTitle(tr("Lyrics"));
	setMinimumSize(320, 200);
	resize(960, 540);
	setToolTip(tr("Double-click: on the whole screen, or not"));
	_timer.setInterval(PERIOD);
	connect(&_timer, &QTimer::timeout, this, &LyricsWindow::onTimeout);
	connect(pPlayer, &ExercisePlayer::signalScoreChanged, this, &LyricsWindow::readLyrics);
	connect(pPlayer, &ExercisePlayer::signalStateChanged, this, &LyricsWindow::onTimeout);
}

void LyricsWindow::setTexts(const QString& title, const QString& detail)
{
	_title = title;
	_detail = detail;
	update();
}

void LyricsWindow::open()
{
	if (isVisible())
	{
		raise();
		return;
	}
	const QScreen* pMain = parentWidget() ? parentWidget()->screen() : QGuiApplication::primaryScreen();
	const QList<QScreen*> screens = QGuiApplication::screens();
	const auto it = std::find_if(screens.begin(), screens.end(), [pMain](const QScreen* pScreen) {return pScreen!=pMain;});
	if (it!=screens.end())
	{
		QWidget* pActive = QApplication::activeWindow();
		setGeometry((*it)->geometry());
		showFullScreen();
		if (pActive)
		{
			pActive->activateWindow(); // It keeps the keys
		}
	}
	else
	{
		showNormal();
	}
}

void LyricsWindow::setFullScreen(bool state)
{
	state ? showFullScreen() : showNormal();
}

void LyricsWindow::readLyrics()
{
	const QString songId = _pPlayer->getScore().getSong().id;
	if (!isVisible() || songId==_songId)
	{
		return;
	}
	_songId = songId;
	_lyrics = SongLyrics();
	SongChart chart;
	const QString path = songId.isEmpty() || !findSongPath ? QString() : findSongPath(songId);
	if (!path.isEmpty() && SongChart::read(path, chart, nullptr, true))
	{
		_lyrics = SongLyrics(chart);
	}
	onTimeout();
	update();
}

LyricsWindow::Content LyricsWindow::getContent(const SongLyrics& lyrics, double time)
{
	Content content;
	const std::vector<SongLyrics::Line>& lines = lyrics.getLines();
	content.bEmpty = lines.empty();
	const size_t index = size_t(lyrics.findLine(time));
	content.line = int(index);
	if (index>=lines.size())
	{
		return content;
	}
	const auto getText = [&lines](size_t i) {return i<lines.size() ? lines[i].getText() : QString();};
	const SongLyrics::Line& line = lines[index];
	const double start = index==0 ? 0 : lines[index-1].end;
	if (line.begin-time>0.5 && line.begin-start>WAIT)
	{
		content.wait = int(std::ceil(line.begin-time));
	}
	for (const SongLyrics::Syllable& syllable : line.syllables)
	{
		if (syllable.time<=time)
		{
			content.sung += syllable.text;
			content.syllable = int(syllable.text.size());
			content.progress = syllable.end>time ? (time-syllable.time)/(syllable.end-syllable.time) : 1;
		}
		else
		{
			content.current += syllable.text;
		}
	}
	content.next = getText(index+1);
	content.after = getText(index+2);
	return content;
}

double LyricsWindow::Content::getSungLength() const
{
	const int start = int(sung.size())-syllable;
	const int length = int(sung.mid(start).trimmed().size()); // Not the space after the word
	return start+(progress<1 ? progress*length : syllable);
}

void LyricsWindow::onTimeout()
{
	const bool bPlaying = _pPlayer->isPlaying();
	const Content content = bPlaying ? getContent(_lyrics, _pPlayer->getSongTime()) : Content();
	if (_moving.isValid() && (!bPlaying || _moving.elapsed()>=MOVING_TIME))
	{
		_moving.invalidate();
		update();
	}
	if (bPlaying!=_bPlaying || !content.hasSameTexts(_content))
	{
		if (bPlaying && _bPlaying && isNextLine(_content, content))
		{
			_previous = _content;
			_previous.sung += _previous.current; // The line is finished
			_previous.current.clear();
			_previous.progress = 1;
			_moving.start();
		}
		else if (content.line!=_content.line)
		{
			_moving.invalidate();
		}
		_bPlaying = bPlaying;
		_content = content;
		update();
	}
	else if (_moving.isValid())
	{
		_content = content;
		update();
	}
	else if (const double before=_content.getSungLength(), after=content.getSungLength(); before!=after)
	{
		// Only the letters between the two places
		_content = content;
		if (_page.isNull() || !_pLine)
		{
			update();
		}
		else
		{
			const Front from = getFront(*_pLine, before);
			const Front to = getFront(*_pLine, after);
			const double left = width()*0.05;
			for (int i=std::min(from.line, to.line); i<=std::max(from.line, to.line); ++i)
			{
				const QTextLine line = _pLine->lineAt(i);
				const QRectF rect = from.line!=to.line ? QRectF(left, _pageTop+line.y(), line.width(), line.height())
					: QRectF(left+std::min(from.x, to.x), _pageTop+line.y(), std::abs(to.x-from.x), line.height());
				update(rect.toAlignedRect().adjusted(-2, -1, 2, 1));
			}
		}
	}
	const int period = _moving.isValid() || _content.progress<1 ? MOVING_PERIOD : PERIOD;
	if (_timer.interval()!=period)
	{
		_timer.setInterval(period);
	}
	if (bPlaying!=_timer.isActive())
	{
		bPlaying && isVisible() ? _timer.start() : _timer.stop();
	}
}

void LyricsWindow::showEvent(QShowEvent* pEvent)
{
	QWidget::showEvent(pEvent);
	_songId.clear(); // The song can have been found since the last time
	_lyrics = SongLyrics();
	QTimer::singleShot(0, this, [this]()
	{
		readLyrics();
		onTimeout();
	});
	emit signalVisible(true);
}

void LyricsWindow::hideEvent(QHideEvent* pEvent)
{
	QWidget::hideEvent(pEvent);
	if (!pEvent->spontaneous())
	{
		_timer.stop();
		emit signalVisible(false);
	}
}

void LyricsWindow::mouseDoubleClickEvent(QMouseEvent*)
{
	setFullScreen(!isFullScreen());
}

void LyricsWindow::keyPressEvent(QKeyEvent* pEvent)
{
	if (pEvent->key()==Qt::Key_F11)
	{
		setFullScreen(!isFullScreen());
	}
	else if (pEvent->key()==Qt::Key_Space)
	{
		if (!pEvent->isAutoRepeat())
		{
			emit signalPlay();
		}
	}
	else if (pEvent->key()==Qt::Key_Escape)
	{
		isFullScreen() ? setFullScreen(false) : hide();
	}
	else
	{
		QWidget::keyPressEvent(pEvent);
	}
}

void LyricsWindow::paintEvent(QPaintEvent*)
{
	QPainter painter(this);
	if (_bPlaying && !_content.bEmpty)
	{
		if (_moving.isValid())
		{
			painter.fillRect(rect(), BACKGROUND);
			drawMovingLines(painter);
			return;
		}
		if (_page.isNull() || _page.size()!=size()*devicePixelRatio() || !_pageContent.hasSameTexts(_content))
		{
			drawPages();
		}
		drawLines(painter);
		return;
	}

	painter.fillRect(rect(), BACKGROUND);
	const double margin = width()*0.05;
	const double textWidth = width()-2*margin;
	const double unit = std::min(height()/9., width()/16.);
	const QFont titleFont = getSized(font(), unit*1.2, true);
	double top = (height()-getHeight(titleFont, _title, textWidth)-unit*1.6)/2;
	top += drawText(painter, titleFont, _title, textWidth, top, margin, TEXT)+unit*0.2;
	top += drawText(painter, getSized(font(), unit*0.6, false), _detail, textWidth, top, margin, SUNG)+unit*0.2;
	if (_lyrics.isEmpty())
	{
		drawText(painter, getSized(font(), unit*0.4, false), tr("The files of this song have no lyrics."), textWidth, top, margin, SOFT);
	}
}

void LyricsWindow::changeEvent(QEvent* pEvent)
{
	if (pEvent->type()==QEvent::FontChange)
	{
		_page = QPixmap();
	}
	QWidget::changeEvent(pEvent);
}

/// All the texts, once for each line of the song
void LyricsWindow::drawPages()
{
	const double ratio = devicePixelRatio();
	const double margin = width()*0.05;
	const double textWidth = width()-2*margin;
	const double unit = std::min(height()/9., width()/16.);
	const Places places = getPlaces(_content);
	_page = QPixmap(size()*ratio);
	_page.setDevicePixelRatio(ratio);
	_page.fill(BACKGROUND);
	_pageContent = _content;
	_pageTop = places.current;
	_pLine = std::make_shared<QTextLayout>(_content.sung+_content.current, getSized(font(), places.size, true));
	const double lineHeight = layOut(*_pLine, textWidth);

	QPainter painter(&_page);
	const QFont small = getSized(font(), places.smallSize, false);
	if (_content.wait>0)
	{
		drawText(painter, getSized(font(), unit*0.7, true), getWaitText(_content.wait), textWidth, height()*0.07, margin, SUNG);
	}
	painter.setPen(TEXT);
	_pLine->draw(&painter, QPointF(margin, places.current));
	drawText(painter, small, _content.next, textWidth, places.next, margin, SOFT);
	if (places.bAfter)
	{
		QColor color = SOFT;
		color.setAlpha(AFTER_ALPHA);
		drawText(painter, small, _content.after, textWidth, places.after, margin, color);
	}

	_sungPage = QPixmap((QSizeF(width(), std::max(1., lineHeight))*ratio).toSize());
	_sungPage.setDevicePixelRatio(ratio);
	_sungPage.fill(BACKGROUND);
	QPainter sungPainter(&_sungPage);
	sungPainter.setPen(SUNG);
	_pLine->draw(&sungPainter, QPointF(margin, places.current-std::floor(places.current)));
}

void LyricsWindow::drawLines(QPainter& rPainter) const
{
	rPainter.drawPixmap(0, 0, _page);
	const double length = _content.getSungLength();
	if (length>0)
	{
		const Front front = getFront(*_pLine, length);
		for (int i=0; i<=front.line; ++i)
		{
			rPainter.setClipRect(getSungRect(*_pLine, front, i).translated(width()*0.05, _pageTop));
			rPainter.drawPixmap(0, int(std::floor(_pageTop)), _sungPage);
		}
	}
}

/// Each line takes the place of the one above: fast at the beginning, because the singer needs the new one
void LyricsWindow::drawMovingLines(QPainter& rPainter) const
{
	const double margin = width()*0.05;
	const double textWidth = width()-2*margin;
	const double unit = std::min(height()/9., width()/16.);
	const double time = std::min(1., double(_moving.elapsed())/MOVING_TIME);
	const double ratio = 1-std::pow(1-time, 3);
	const Places from = getPlaces(_previous);
	const Places places = getPlaces(_content);
	const QFont small = getSized(font(), places.smallSize, false);
	drawMoving(rPainter, getSized(font(), from.size, true), _previous.sung, _previous.getSungLength(), textWidth, from.current-ratio*unit*1.5, margin, TEXT, 1, 1-2*ratio);
	if (_content.wait>0)
	{
		drawMoving(rPainter, getSized(font(), unit*0.7, true), getWaitText(_content.wait), 0, textWidth, height()*0.07, margin, SUNG, 1, 2*ratio-1);
	}

	// The small letters become the large ones: these are often on more lines
	const double size = mix(from.smallSize, places.size, ratio);
	const double top = mix(from.next, places.current, ratio);
	drawMoving(rPainter, getSized(font(), from.smallSize, false), _previous.next, 0, textWidth, top, margin, SOFT, size/from.smallSize, 1-3*ratio);
	drawMoving(rPainter, getSized(font(), places.size, true), _content.sung+_content.current, _content.getSungLength(), textWidth, top, margin, TEXT, size/places.size, 3*ratio);

	const double alpha = AFTER_ALPHA/255.;
	drawMoving(rPainter, small, _content.next, 0, textWidth, mix(from.after, places.next, ratio), margin, SOFT, 1, mix(from.bAfter ? alpha : 0, 1, ratio));
	if (places.bAfter)
	{
		drawMoving(rPainter, small, _content.after, 0, textWidth, places.after+(1-ratio)*unit, margin, SOFT, 1, alpha*ratio);
	}
}

/// The current line in the middle, and smaller if it is long: the lines below never leave the screen
LyricsWindow::Places LyricsWindow::getPlaces(const Content& content) const
{
	const double textWidth = width()*0.9;
	const double unit = std::min(height()/9., width()/16.);
	const QString line = content.sung+content.current;
	Places places;
	places.size = unit*1.25;
	double lineHeight = getHeight(getSized(font(), places.size, true), line, textWidth);
	while (places.size>unit*0.6 && lineHeight>height()*0.36)
	{
		places.size *= 0.9;
		lineHeight = getHeight(getSized(font(), places.size, true), line, textWidth);
	}
	places.smallSize = unit*0.8;
	const QFont small = getSized(font(), places.smallSize, false);
	places.current = height()*0.22;
	places.next = places.current+lineHeight+unit*0.6;
	places.after = places.next+getHeight(small, content.next, textWidth)+unit*0.3;
	places.bAfter = places.after+getHeight(small, content.after, textWidth)<=height();
	return places;
}
