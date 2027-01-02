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

#include <QtCore/QTimer>
#include <QtWidgets/QWidget>

#include <functional>

class ExercisePlayer;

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
		QString	sung;		///< Beginning of the current line
		QString	current;	///< Rest of this line
		QString	next;
		QString	after;
		int		wait = 0;
		bool	bEmpty = true;	///< The song has no words

		bool operator==(const Content& other) const {return sung==other.sung && current==other.current && next==other.next && after==other.after && wait==other.wait && bEmpty==other.bEmpty;}
	};

	/// @param time In s in the song
	static Content getContent(const SongLyrics& lyrics, double time);

	const SongLyrics& getLyrics() const {return _lyrics;}

protected:
	void paintEvent(QPaintEvent*) override;
	void showEvent(QShowEvent* pEvent) override;
	void hideEvent(QHideEvent* pEvent) override;
	void mouseDoubleClickEvent(QMouseEvent*) override;
	void keyPressEvent(QKeyEvent* pEvent) override;

private:
	void readLyrics();
	void onTimeout();

private:
	ExercisePlayer*	_pPlayer;
	QTimer			_timer;		///< Only when it is visible and when a song is played
	QString			_songId;	///< Of the words which are read
	SongLyrics		_lyrics;
	QString			_title;
	QString			_detail;
	Content			_content;
	bool			_bPlaying;
};
