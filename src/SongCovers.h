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

#include <QtCore/QObject>
#include <QtCore/QRect>
#include <QtCore/QString>
#include <QtCore/QThreadPool>
#include <QtGui/QColor>
#include <QtGui/QPixmap>

#include <atomic>
#include <map>
#include <utility>

class QPainter;

/**
 * Small covers of the albums, for the lists of songs. Only the ones which are displayed are read, in another thread.
 */
class SongCovers : public QObject
{
	Q_OBJECT

signals:
	/// Some covers can be displayed now
	void signalLoaded();

public:
	explicit SongCovers(QObject* pParent=nullptr);
	virtual ~SongCovers();

	/**
	 * @param songPath See SongInfo::read()
	 * @param size Greatest side, in pixels of the screen
	 * @return Null if the song has no cover, or if it is not read yet: see signalLoaded()
	 */
	QPixmap get(const QString& songPath, int size);

	/// Same thing with the pixels of the widget, in the middle of a square. A gray disc replaces a missing cover
	void draw(QPainter& rPainter, const QRect& square, const QString& songPath, const QColor& textColor);

private:
	std::map<std::pair<QString, int>, QPixmap>	_covers;	///< By path and size. Null if there is none, or while it is read
	QThreadPool									_pool;
	int											_priority;	///< The last ones first: the user may have scrolled the list
	std::atomic<bool>							_bCancelled;
};
