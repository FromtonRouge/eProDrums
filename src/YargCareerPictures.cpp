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

#include "YargCareerPictures.h"

#include "SongInfo.h"
#include "YargCareerFile.h"

#include <QtCore/QCoreApplication>
#include <QtCore/QDir>
#include <QtCore/QFileInfo>
#include <QtCore/QMutexLocker>
#include <QtCore/QSaveFile>
#include <QtGui/QImageReader>
#include <QtGui/QLinearGradient>
#include <QtGui/QPainter>

#include <algorithm>

namespace
{
	const int COLUMNS = YargCareerPictures::COVER_COUNT/2;
}

YargCareerPictures::YargCareerPictures(QObject* pParent):QObject(pParent),
	_bCancelled(false)
{
	_pool.setMaxThreadCount(1);
}

YargCareerPictures::~YargCareerPictures()
{
	_bCancelled = true;
	_pool.clear();
	_pool.waitForDone();
}

QStringList YargCareerPictures::getSongs(const YargCareer& career, int tier)
{
	QStringList ids;
	if (tier>=0)
	{
		for (const YargCareer::Song& song : career.tiers[size_t(tier)].songs) {ids << song.songId;}
	}
	else
	{
		// One or two songs of each tier
		for (size_t i=0; ids.size()<COVER_COUNT && i<YargCareer::MAX_SONGS; ++i)
		{
			for (const YargCareer::Tier& item : career.tiers)
			{
				if (i<item.songs.size()) {ids << item.songs[i].songId;}
			}
		}
	}
	return ids.mid(0, COVER_COUNT);
}

void YargCareerPictures::draw(QPainter& rPainter, const QRectF& area, const std::vector<QImage>& covers, const QString& title)
{
	std::vector<const QImage*> images;
	for (const QImage& cover : covers)
	{
		if (!cover.isNull()) {images.push_back(&cover);}
	}
	rPainter.save();
	rPainter.setRenderHint(QPainter::SmoothPixmapTransform);
	rPainter.setRenderHint(QPainter::Antialiasing);
	rPainter.setClipRect(area);
	QLinearGradient background(area.topLeft(), area.bottomRight());
	background.setColorAt(0, QColor(38, 52, 92));
	background.setColorAt(1, QColor(16, 20, 36));
	rPainter.fillRect(area, background);
	const QSizeF cell(area.width()/COLUMNS, area.height()/2);
	for (int i=0; i<COVER_COUNT && !images.empty(); ++i)
	{
		const size_t shift = size_t(i>=COLUMNS && images.size()<size_t(COVER_COUNT)); // Not the same cover above and below
		const QImage& image = *images[(size_t(i)+shift)%images.size()];
		const QRectF target(area.left()+(i%COLUMNS)*cell.width(), area.top()+(i/COLUMNS)*cell.height(), cell.width(), cell.height());
		// The middle of the cover
		const QSizeF size = cell.scaled(image.size(), Qt::KeepAspectRatio);
		rPainter.drawImage(target.adjusted(0, 0, 0.5, 0.5), image, QRectF(QPointF((image.width()-size.width())/2, (image.height()-size.height())/2), size));
	}
	QLinearGradient shadow(area.topLeft(), area.bottomLeft());
	shadow.setColorAt(0.35, QColor(0, 0, 0, 0));
	shadow.setColorAt(1, QColor(0, 0, 0, 215));
	rPainter.fillRect(area, shadow);
	QFont font = rPainter.font();
	font.setBold(true);
	font.setPixelSize(std::max(8, int(area.height()/8)));
	const double margin = area.height()/14;
	const QRectF textArea = area.adjusted(margin, margin, -margin, -margin);
	rPainter.setFont(font);
	rPainter.setPen(Qt::white);
	rPainter.drawText(textArea, Qt::AlignLeft|Qt::AlignBottom, QFontMetricsF(font).elidedText(title, Qt::ElideRight, textArea.width()));
	rPainter.restore();
}

QImage YargCareerPictures::readPicture(const QString& path)
{
	const int MAX_MEGABYTES = 512; // For a photo
	QImageReader reader(path);
	reader.setAutoTransform(true);
	reader.setDecideFormatFromContent(true);
	reader.setAllocationLimit(MAX_MEGABYTES);
	if (reader.size().isValid()) // A photo is read much faster with a small size
	{
		QSize size(WIDTH, HEIGHT);
		if (reader.transformation() & QImageIOHandler::TransformationRotate90) {size.transpose();}
		reader.setScaledSize(reader.size().scaled(size, Qt::KeepAspectRatioByExpanding));
	}
	const QImage image = reader.read();
	if (image.isNull())
	{
		return QImage();
	}
	const QImage scaled = image.scaled(WIDTH, HEIGHT, Qt::KeepAspectRatioByExpanding, Qt::SmoothTransformation);
	return scaled.copy((scaled.width()-WIDTH)/2, (scaled.height()-HEIGHT)/2, WIDTH, HEIGHT);
}

void YargCareerPictures::write(const QString& edition, const YargCareer& career, const std::map<QString, QString>& paths)
{
	const QString folder = YargCareerFile::getPictureFolder(edition, career);
	QStringList names;
	QStringList wanted;
	for (int tier=WHOLE; tier<int(career.tiers.size()); ++tier)
	{
		const QString& name = YargCareerFile::getPictureName(career, tier);
		if (!name.isEmpty())
		{
			names << name;
			wanted << folder+"/"+name;
		}
	}
	{
		QMutexLocker locker(&_mutex);
		_wanted[career.id] = wanted;
	}
	for (int tier=WHOLE; tier<int(career.tiers.size()); ++tier)
	{
		const QString path = folder+"/"+YargCareerFile::getPictureName(career, tier);
		if (!wanted.contains(path) || QFileInfo::exists(path))
		{
			continue;
		}
		QStringList songs;
		for (const QString& songId : getSongs(career, tier))
		{
			const auto it = paths.find(songId);
			if (it!=paths.end()) {songs << it->second;}
		}
		const QString& own = tier==WHOLE ? career.picture : career.tiers[size_t(tier)].picture;
		const QString title = tier==WHOLE ? career.name : career.getTierName(size_t(tier));
		{
			QMutexLocker locker(&_mutex);
			if (_pending.contains(path) || (songs.isEmpty() && own.isEmpty())) // The songs are not read yet: at the next change
			{
				continue;
			}
			_pending.insert(path);
		}
		_pool.start([this, id = career.id, path, songs, own, title]()
		{
			if (!isWanted(id, path))
			{
				return;
			}
			const QImage picture = own.isEmpty() ? QImage() : readPicture(own);
			std::vector<QImage> covers;
			for (int i=0; i<songs.size() && picture.isNull() && !_bCancelled; ++i) {covers.push_back(SongInfo::read(songs[i]).cover);}
			// The text is drawn in the thread of the window
			QMetaObject::invokeMethod(this, [this, id, path, covers, picture, title]() {save(id, path, covers, picture, title);}, Qt::QueuedConnection);
		});
	}
	YargCareerFile::removePictures(edition, career, names);
}

/// @return false if the career has other pictures now
bool YargCareerPictures::isWanted(const QString& careerId, const QString& path)
{
	QMutexLocker locker(&_mutex);
	const auto it = _wanted.find(careerId);
	const bool bWanted = it!=_wanted.end() && it->second.contains(path) && !_bCancelled;
	if (!bWanted) {_pending.remove(path);}
	return bWanted;
}

void YargCareerPictures::forget(const QString& careerId)
{
	QMutexLocker locker(&_mutex);
	_wanted.erase(careerId);
}

void YargCareerPictures::save(const QString& careerId, const QString& path, const std::vector<QImage>& covers, const QImage& picture, const QString& title)
{
	if (!isWanted(careerId, path))
	{
		return;
	}
	QImage image = picture;
	if (image.isNull())
	{
		image = QImage(WIDTH, HEIGHT, QImage::Format_RGB32);
		QPainter painter(&image);
		draw(painter, image.rect(), covers, title);
	}
	const int QUALITY = 88;
	QDir().mkpath(QFileInfo(path).path());
	QSaveFile file(path); // YARG never reads a half of it
	if (file.open(QIODevice::WriteOnly) && image.convertToFormat(QImage::Format_RGB32).save(&file, "JPG", QUALITY))
	{
		file.commit();
	}
	QMutexLocker locker(&_mutex);
	_pending.remove(path);
}

void YargCareerPictures::wait()
{
	_pool.waitForDone();
	QCoreApplication::sendPostedEvents(this);
}
