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

#include "YargCareer.h"

#include <QtCore/QMutex>
#include <QtCore/QObject>
#include <QtCore/QSet>
#include <QtCore/QThreadPool>
#include <QtGui/QImage>

#include <atomic>
#include <map>

class QPainter;

/**
 * The pictures of a career for YARG: the covers of its songs, or a file of the user. They are written in the folder of YARG, in the background.
 */
class YargCareerPictures : public QObject
{
	Q_OBJECT

public:
	static constexpr int WIDTH = 960;
	static constexpr int HEIGHT = 540;
	static constexpr int COVER_COUNT = 8;	///< On two lines

	explicit YargCareerPictures(QObject* pParent=nullptr);
	virtual ~YargCareerPictures();

	/// Index for the picture behind the whole career
	static constexpr int WHOLE = -1;

	/// Ids of the songs whose covers are used. @param tier Index, or WHOLE
	static QStringList getSongs(const YargCareer& career, int tier);

	/// The name of the tier on the covers of its songs. @param covers Some of them can be null. At least one color is displayed without any cover
	static void draw(QPainter& rPainter, const QRectF& area, const std::vector<QImage>& covers, const QString& title);

	/// The middle of the picture of the user. @return Null if it can not be read
	static QImage readPicture(const QString& path);

	/// Only the missing ones, and removes the previous ones. The career must already be in YARG
	/// @param paths Of the songs, by id. See SongInfo::read()
	void write(const QString& edition, const YargCareer& career, const std::map<QString, QString>& paths);

	/// The career is removed from YARG: what is not written yet will not be
	void forget(const QString& careerId);

	/// For the tests
	void wait();

private:
	bool isWanted(const QString& careerId, const QString& path);
	void save(const QString& careerId, const QString& path, const std::vector<QImage>& covers, const QImage& picture, const QString& title);

	QThreadPool			_pool;	///< One thread: the disc is also used by the game
	std::atomic<bool>	_bCancelled;
	QMutex				_mutex;		///< For the next ones
	std::map<QString, QStringList>	_wanted;	///< Files of each career: they can change before they are written
	QSet<QString>		_pending;
};
