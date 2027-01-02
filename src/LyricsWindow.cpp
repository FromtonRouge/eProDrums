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
	const double WAIT(4);			///< A longer silence is announced, in s
	const QColor BACKGROUND(16, 18, 22);
	const QColor TEXT(255, 255, 255);
	const QColor SUNG(255, 196, 60);
	const QColor SOFT(150, 156, 166);

	/// Centered text on several lines. @return Its height. @param pPainter Null to only measure it
	double drawText(QPainter* pPainter, const QFont& font, const QString& sung, const QString& text, double width, double top, double left, const QColor& color)
	{
		QTextLayout layout(sung+text, font);
		QTextOption option(Qt::AlignHCenter);
		option.setWrapMode(QTextOption::WordWrap);
		layout.setTextOption(option);
		QTextLayout::FormatRange range;
		range.start = 0;
		range.length = int(sung.size());
		range.format.setForeground(SUNG);
		layout.setFormats(QList<QTextLayout::FormatRange>{range});
		double height = 0;
		layout.beginLayout();
		for (QTextLine line=layout.createLine(); line.isValid(); line=layout.createLine())
		{
			line.setLineWidth(width);
			line.setPosition(QPointF(0, height));
			height += line.height();
		}
		layout.endLayout();
		if (pPainter)
		{
			pPainter->setPen(color);
			layout.draw(pPainter, QPointF(left, top));
		}
		return height;
	}
}

LyricsWindow::LyricsWindow(ExercisePlayer* pPlayer, QWidget* pParent): QWidget(pParent, Qt::Window),
	_pPlayer(pPlayer),
	_bPlaying(false)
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
		(syllable.time<=time ? content.sung : content.current) += syllable.text;
	}
	content.next = getText(index+1);
	content.after = getText(index+2);
	return content;
}

void LyricsWindow::onTimeout()
{
	const bool bPlaying = _pPlayer->isPlaying();
	const Content content = bPlaying ? getContent(_lyrics, _pPlayer->getSongTime()) : Content();
	if (bPlaying!=_bPlaying || !(content==_content))
	{
		_bPlaying = bPlaying;
		_content = content;
		update();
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
	painter.fillRect(rect(), BACKGROUND);
	const double margin = width()*0.05;
	const double textWidth = width()-2*margin;
	QFont font = this->font();
	const auto setSize = [&font](double size, bool bBold)
	{
		font.setPixelSize(std::max(8, int(size)));
		font.setBold(bBold);
	};
	const double unit = std::min(height()/9., width()/16.);
	if (!_bPlaying || _content.bEmpty)
	{
		setSize(unit*1.2, true);
		const double titleHeight = drawText(nullptr, font, QString(), _title, textWidth, 0, 0, TEXT);
		double top = (height()-titleHeight-unit*1.6)/2;
		top += drawText(&painter, font, QString(), _title, textWidth, top, margin, TEXT)+unit*0.2;
		setSize(unit*0.6, false);
		top += drawText(&painter, font, QString(), _detail, textWidth, top, margin, SUNG)+unit*0.2;
		if (_lyrics.isEmpty())
		{
			setSize(unit*0.4, false);
			drawText(&painter, font, QString(), tr("The files of this song have no lyrics."), textWidth, top, margin, SOFT);
		}
		return;
	}

	// The current line in the middle, and smaller if it is long: the lines below never leave the screen
	const QString line = _content.sung+_content.current;
	double size = unit*1.25;
	setSize(size, true);
	while (size>unit*0.6 && drawText(nullptr, font, QString(), line, textWidth, 0, 0, TEXT)>height()*0.36)
	{
		size *= 0.9;
		setSize(size, true);
	}
	double top = height()*0.22;
	if (_content.wait>0)
	{
		QFont small = font;
		small.setPixelSize(std::max(8, int(unit*0.7)));
		drawText(&painter, small, QString(), QString("%1 %2").arg(QChar(0x266A)).arg(_content.wait), textWidth, height()*0.07, margin, SUNG);
	}
	top += drawText(&painter, font, _content.sung, _content.current, textWidth, top, margin, TEXT)+unit*0.6;
	setSize(unit*0.8, false);
	top += drawText(&painter, font, QString(), _content.next, textWidth, top, margin, SOFT)+unit*0.3;
	const double afterHeight = drawText(nullptr, font, QString(), _content.after, textWidth, 0, 0, SOFT);
	if (top+afterHeight<=height())
	{
		QColor color = SOFT;
		color.setAlpha(150);
		drawText(&painter, font, QString(), _content.after, textWidth, top, margin, color);
	}
}
