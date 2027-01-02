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

#include <QtCore/QByteArray>
#include <QtCore/QString>
#include <QtGui/QImage>

/**
 * What the files of a song say about it, for the display. All of it can be missing.
 */
struct SongInfo
{
	/// @param songPath Folder of the song, or a file of a package for Rock Band, see SongChart::findSong()
	/// @param bCover false if the cover is not needed: it is much faster
	static SongInfo read(const QString& songPath, bool bCover=true);

	/// Same key for "Pop Rock", "Pop-Rock" and "pop/rock"
	static QString getStyleKey(const QString& style);

	/// The names without the tags and the double spaces, as in the history of the songs
	static QString clean(const QString& text);

	/// @param data Content of a file .png_xbox: it is not a PNG image. @return Null if it can not be read
	static QImage readXboxImage(const QByteArray& data);

	/// Who has written the drums if it is known, else the charter of the song. @param bElite The notes are the ones of the Elite Drums
	QString getCharter(bool bElite) const;

	QString	title;
	QString	artist;
	QString	year;
	QString	album;
	QString	charter;		///< Who has written the notes for the game, often several persons
	QString	drumCharter;	///< Who has written the drums, if the song tells it
	QString	eliteCharter;	///< Same thing for the track of the Elite Drums
	QString	style;		///< "Metal", as in the lists of YARG
	int		drums = -1;	///< Difficulty of the drums from 0 to 6, -1 if it is not known
	QImage	cover;		///< Of the album, not greater than MAX_COVER

	static const int MAX_COVER = 512;
};
