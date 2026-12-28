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
#include "ScoreCache.h"

#include <QtCore/QCryptographicHash>
#include <QtCore/QDir>
#include <QtCore/QFile>
#include <QtCore/QJsonDocument>
#include <QtCore/QJsonObject>
#include <QtCore/QSaveFile>
#include <QtCore/QStandardPaths>

namespace
{
	const int VERSION(1);			// To change when the drawings of the same LilyPond text are not the same anymore
	const int MAX_FILES(2500);		// About 70 KB for each one. More than the exercises of a list: they can all be drawn at once
	const char* const SUFFIX(".score");

	QString cacheDirectory;
}

void ScoreCache::setDirectory(const QString& path)
{
	cacheDirectory = path;
}

QString ScoreCache::getDirectory()
{
	return cacheDirectory.isEmpty() ? QDir(QStandardPaths::writableLocation(QStandardPaths::AppLocalDataLocation)).filePath("scores") : cacheDirectory;
}

QString ScoreCache::getFileName(const Score& score)
{
	QFile style(":/lilypond/eprodrums.ily");
	QCryptographicHash hash(QCryptographicHash::Sha256);
	hash.addData(QByteArray::number(VERSION));
	hash.addData(style.open(QIODevice::ReadOnly) ? style.readAll() : QByteArray());
	for (const QString& text : {score.title, score.instructions, score.source})
	{
		const QByteArray& data = text.toUtf8();
		hash.addData(QByteArray::number(data.size())+':');
		hash.addData(data);
	}
	return QString::fromLatin1(hash.result().toHex())+SUFFIX;
}

bool ScoreCache::read(Score& rScore)
{
	QFile file(QDir(getDirectory()).filePath(getFileName(rScore)));
	Score score;
	if (!file.open(QIODevice::ReadOnly) || !score.fromJson(QJsonDocument::fromJson(file.readAll()).object()).isEmpty() || score.isEmpty()
			|| score.source!=rScore.source || score.title!=rScore.title || score.instructions!=rScore.instructions)
	{
		return false;
	}
	rScore = score;
	return true;
}

bool ScoreCache::contains(const Score& score)
{
	return QFile::exists(QDir(getDirectory()).filePath(getFileName(score)));
}

void ScoreCache::write(const Score& score)
{
	const QDir dir(getDirectory());
	QSaveFile file(dir.filePath(getFileName(score)));
	if (score.isEmpty() || !QDir().mkpath(dir.path()) || !file.open(QIODevice::WriteOnly))
	{
		return; // It will be drawn again
	}
	file.write(QJsonDocument(score.toJson()).toJson(QJsonDocument::Compact));
	file.commit();

	const QStringList& names = dir.entryList({QString("*")+SUFFIX}, QDir::Files, QDir::Time); // The oldest ones at the end
	for (int i=MAX_FILES; i<names.size(); ++i)
	{
		QFile::remove(dir.filePath(names[i]));
	}
}
