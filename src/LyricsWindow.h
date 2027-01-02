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

#include "SongLyrics.h"

#include <QtCore/QElapsedTimer>
#include <QtCore/QTimer>
#include <QtGui/QPixmap>
#include <QtWidgets/QWidget>

#include <functional>
#include <memory>

class ExercisePlayer;
class QTextLayout;

/**
 * Words of the song for the singer, as large as possible: on a second screen if there is one. They follow the music of the exercise.
 */
class LyricsWindow : public QWidget
{
	Q_OBJECT

signals:
	void signalVisible(bool);
	void signalPlay();	///< Space: as in the window of the score

public:
	LyricsWindow(ExercisePlayer* pPlayer, QWidget* pParent);

	/// Folder of a song from its id. The words are read when the window is visible
	std::function<QString(const QString& songId)> findSongPath;

	/// Shown before the song is started
	/// @param detail Key, tempo...
	void setTexts(const QString& title, const QString& detail);

	/// On another screen than the one of the main window if there is one
	void open();

	void setFullScreen(bool state);

	/// Three lines, and the time in s before the next words if the singer waits
	struct Content
	{
		QString	sung;		///< Beginning of the current line, with the syllable which is sung now
		int		syllable = 0;	///< Length of this syllable
		double	progress = 1;	///< Part of it which is already sung
		QString	current;	///< Rest of this line
		QString	next;
		QString	after;
		int		wait = 0;
		int		line = -1;	///< Index of the current line
		bool	bEmpty = true;	///< The song has no words

		/// @return true if only the progress in the current line is different
		bool hasSameTexts(const Content& other) const {return sung+current==other.sung+other.current && next==other.next && after==other.after && wait==other.wait && line==other.line && bEmpty==other.bEmpty;}

		/// @return Number of letters of the current line which are sung
		double getSungLength() const;
	};

	/// @param time In s in the song
	static Content getContent(const SongLyrics& lyrics, double time);

	const SongLyrics& getLyrics() const {return _lyrics;}

	/// @return true if the line which was announced is now the current one. Not when the song goes back, in a loop
	static bool isNextLine(const Content& previous, const Content& content) {return content.line==previous.line+1 && !content.bEmpty;}

	/// @return true when the lines are going up, because the next one is the current one now
	bool isMoving() const {return _moving.isValid();}

protected:
	void paintEvent(QPaintEvent*) override;
	void changeEvent(QEvent* pEvent) override;
	void showEvent(QShowEvent* pEvent) override;
	void hideEvent(QHideEvent* pEvent) override;
	void mouseDoubleClickEvent(QMouseEvent*) override;
	void keyPressEvent(QKeyEvent* pEvent) override;

private:
	/// Where the three lines are, in pixels
	struct Places
	{
		double	size = 0;		///< Of the font of the current line
		double	smallSize = 0;	///< Of the font of the other ones
		double	current = 0;	///< Top of each line
		double	next = 0;
		double	after = 0;
		bool	bAfter = false;	///< There is enough room for it
	};

	void readLyrics();
	void onTimeout();
	Places getPlaces(const Content& content) const;
	void drawPages();
	void drawLines(QPainter& rPainter) const;
	void drawMovingLines(QPainter& rPainter) const;

private:
	ExercisePlayer*	_pPlayer;
	QTimer			_timer;		///< Only when it is visible and when a song is played
	QString			_songId;	///< Of the words which are read
	SongLyrics		_lyrics;
	QString			_title;
	QString			_detail;
	Content			_content;
	Content			_previous;	///< Before the line has changed
	QElapsedTimer	_moving;	///< Since the line has changed, only while the lines are moving

	// The lines are drawn once, then only the letters which are sung change
	QPixmap			_page;		///< Nothing is sung. Null if it must be drawn
	QPixmap			_sungPage;	///< The current line alone, in the color of what is sung
	Content			_pageContent;
	double			_pageTop;	///< Of the current line
	std::shared_ptr<QTextLayout> _pLine;	///< The current line in the page
	bool			_bPlaying;
};
