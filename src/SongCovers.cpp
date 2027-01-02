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

#include "SongCovers.h"
#include "SongInfo.h"

#include <QtGui/QPainter>

#include <algorithm>
#include <cmath>

SongCovers::SongCovers(QObject* pParent):QObject(pParent),
	_priority(0),
	_bCancelled(false)
{
	const int THREAD_COUNT = 2;
	_pool.setMaxThreadCount(THREAD_COUNT);
	_pool.setThreadPriority(QThread::LowPriority); // Not the one of the window, see MidiEngine
}

SongCovers::~SongCovers()
{
	_bCancelled = true;
	_pool.clear();
	_pool.waitForDone();
}

QPixmap SongCovers::get(const QString& songPath, int size)
{
	if (songPath.isEmpty() || size<=0)
	{
		return QPixmap();
	}
	const std::pair<QString, int> key(songPath, size);
	const auto it = _covers.find(key);
	if (it!=_covers.end())
	{
		return it->second;
	}
	_covers[key] = QPixmap();
	_pool.start([this, key]()
	{
		if (_bCancelled)
		{
			return;
		}
		const QImage cover = SongInfo::read(key.first).cover;
		if (cover.isNull())
		{
			return;
		}
		const QImage image = cover.scaled(key.second, key.second, Qt::KeepAspectRatio, Qt::SmoothTransformation);
		QMetaObject::invokeMethod(this, [this, key, image]()
		{
			_covers[key] = QPixmap::fromImage(image);
			emit signalLoaded();
		}, Qt::QueuedConnection);
	}, ++_priority);
	return QPixmap();
}

void SongCovers::draw(QPainter& rPainter, const QRect& square, const QString& songPath, const QColor& textColor)
{
	const double ratio = rPainter.device()->devicePixelRatioF();
	QPixmap cover = get(songPath, int(std::lround(square.width()*ratio)));
	rPainter.save();
	if (!cover.isNull())
	{
		cover.setDevicePixelRatio(ratio);
		const QSizeF size = cover.deviceIndependentSize();
		rPainter.drawPixmap(QPointF(square.left()+(square.width()-size.width())/2, square.top()+(square.height()-size.height())/2), cover);
	}
	else
	{
		QColor color = textColor;
		color.setAlphaF(0.08f);
		rPainter.fillRect(square, color);
		color.setAlphaF(0.2f);
		const double radius = 0.3*square.width();
		rPainter.setRenderHint(QPainter::Antialiasing);
		rPainter.setBrush(Qt::NoBrush);
		rPainter.setPen(QPen(color, 0.6*radius));
		rPainter.drawEllipse(QRectF(square).center(), 0.7*radius, 0.7*radius);
	}
	rPainter.restore();
}
