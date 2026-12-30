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

#include "Score.h"
#include "ScoreCache.h"

#include <QtCore/QDir>
#include <QtCore/QFile>
#include <QtCore/QJsonDocument>
#include <QtCore/QJsonObject>

#include <iostream>

/**
 * The tests do not need LilyPond: the test program takes its place when it receives the same arguments. The scores of tests/scores were
 * drawn by the real one.
 */
struct FakeLilypond
{
	/// Drawn scores, with the names of the exercises of eProDrums
	static QStringList getFiles()
	{
		const QDir dir(QString(SAMPLES_DIR)+"/../tests/scores");
		QStringList files;
		for (const QString& name : dir.entryList({"*.exercise"}, QDir::Files, QDir::Name))
		{
			files << dir.filePath(name);
		}
		return files;
	}

	static Score read(const QString& path)
	{
		QFile file(path);
		Score score;
		if (!file.open(QIODevice::ReadOnly) || !score.fromJson(QJsonDocument::fromJson(file.readAll()).object()).isEmpty())
		{
			std::cerr << "Wrong score: " << path.toStdString() << std::endl;
		}
		return score;
	}

	/// These scores are already drawn, the other ones are drawn by run()
	static void fillCache()
	{
		for (const QString& path : getFiles())
		{
			Score score = read(path);
			QFile source(":/lilypond/exercises/"+QFileInfo(path).completeBaseName()+".ly");
			if (source.open(QIODevice::ReadOnly))
			{
				score.source = QString::fromUtf8(source.readAll());
				score.readTexts();
				ScoreCache::write(score);
			}
		}
	}

	static bool isStarted(int argc, char** argv) {return argc>1 && (std::string(argv[1])=="--svg" || std::string(argv[1])=="--pdf");}

	/// The drawing is always the same one, except if the source contains "sn4 error" or "sn4 crash": the instructions can contain these words
	/// @param bPdf A document is asked: it contains the text of the score and the settings of eProDrums, to check them
	static int run(bool bPdf)
	{
		const auto write = [](const char* pName, const QByteArray& data) {QFile file(pName); return file.open(QIODevice::WriteOnly) && file.write(data)==data.size();};
		QFile source("score.ly");
		if (!source.open(QIODevice::ReadOnly))
		{
			return EXIT_FAILURE;
		}
		const QByteArray text = source.readAll();
		if (text.contains("sn4 error"))
		{
			std::cout << "score.ly:1:1: error: this is not music\nsn4 } }\nUnbound variable: ly:unknown" << std::endl;
			return EXIT_FAILURE;
		}
		if (text.contains("sn4 crash") && !QFile::exists("crash.txt"))
		{
			write("crash.txt", "Only the first time");
			return 3;
		}
		if (bPdf)
		{
			QFile settings("eprodrums.ily");
			return settings.open(QIODevice::ReadOnly) && write("score.pdf", "%PDF-1.4 fake\n"+text+"\n"+settings.readAll()) ? EXIT_SUCCESS : EXIT_FAILURE;
		}
		QFile drawn(getFiles().back());
		if (!drawn.open(QIODevice::ReadOnly))
		{
			return EXIT_FAILURE;
		}
		const QJsonObject content = QJsonDocument::fromJson(drawn.readAll()).object();
		return write("score.svg", read(drawn.fileName()).getSvg()) && write("eprodrums.notes", content["notes"].toString().toUtf8()) ? EXIT_SUCCESS : EXIT_FAILURE;
	}
};
