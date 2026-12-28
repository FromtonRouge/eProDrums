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

#include "Diagrams.h"
#include "Screens.h"
#include "Exercises.h"
#include "Lilypond.h"

#include <QtCore/QDir>
#include <QtCore/QEventLoop>
#include <QtCore/QFile>
#include <QtCore/QJsonDocument>
#include <QtCore/QLocale>
#include <QtCore/QSettings>
#include <QtCore/QTemporaryDir>
#include <QtGui/QStyleHints>
#include <QtWidgets/QApplication>

#include <iostream>

namespace
{
	/// Draws the provided exercises: they are in the application, which does not need LilyPond to show them
	/// @param filter Files to draw, for example level1-*
	bool drawExercises(const QDir& dir, const QString& filter)
	{
		bool bRight = true;
		Lilypond lilypond;
		for (const QString& name : dir.entryList({filter+".ly"}, QDir::Files, QDir::Name))
		{
			QFile file(dir.filePath(name));
			QString error = file.open(QIODevice::ReadOnly) ? QString() : file.errorString();
			if (error.isEmpty())
			{
				QEventLoop loop;
				Score texts;
				texts.source = QString::fromUtf8(file.readAll());
				Exercises::readTexts(texts);
				lilypond.draw(texts.source, texts.title, texts.instructions, dir.path(), [&](const Score& score, const QString& drawError)
				{
					error = drawError;
					QFile result(dir.filePath(QFileInfo(name).completeBaseName()+".exercise"));
					if (error.isEmpty() && (!result.open(QIODevice::WriteOnly) || result.write(QJsonDocument(score.toJson()).toJson())<0))
					{
						error = result.errorString();
					}
					QMetaObject::invokeMethod(&loop, "quit", Qt::QueuedConnection);
				});
				loop.exec();
			}
			std::cerr << name.toStdString() << ": " << (error.isEmpty() ? "drawn" : error.toStdString()) << std::endl;
			bRight = bRight && error.isEmpty();
		}
		return bRight;
	}
}

/**
 * eProDrumsDocImages <directory>: write all the images of the help in this directory.
 * eProDrumsDocImages --exercises <src/lilypond/exercises> [filter]: draw the provided exercises again, LilyPond is needed. Several ones can
 * be started at the same time with a filter: 'level1-*'.
 * The windows of the application are displayed for a few seconds, the mouse must not be moved over them.
 */
int main(int argc, char** argv)
{
	const bool bExercises = (argc==3 || argc==4) && QString(argv[1])=="--exercises";
	if (argc!=2 && !bExercises)
	{
		std::cerr << "Usage: eProDrumsDocImages [--exercises] <directory> [filter]" << std::endl;
		return EXIT_FAILURE;
	}

	// The images do not depend on the settings of the computer
	qputenv("QT_ENABLE_HIGHDPI_SCALING", "0");
	qputenv("QT_FONT_DPI", "96");
	QLocale::setDefault(QLocale::c());

#ifdef QT_PLUGINS_DIR
	QCoreApplication::addLibraryPath(QT_PLUGINS_DIR);
#endif
	QApplication application(argc, argv);
	QApplication::styleHints()->setColorScheme(Qt::ColorScheme::Light);

	// The settings of the installed application must not be read or changed
	QTemporaryDir settingsDir;
	QSettings::setDefaultFormat(QSettings::IniFormat);
	QSettings::setPath(QSettings::IniFormat, QSettings::UserScope, settingsDir.path());
	QApplication::setOrganizationName("eProDrumsDocImages");
	QApplication::setApplicationName("eProDrumsDocImages");

	const QString directory = QString::fromLocal8Bit(argv[bExercises ? 2 : 1]);
	if (!QDir(directory).exists())
	{
		std::cerr << "This directory does not exist: " << directory.toStdString() << std::endl;
		return EXIT_FAILURE;
	}

	if (bExercises)
	{
		return drawExercises(QDir(directory), argc==4 ? QString(argv[3]) : QString("*")) ? EXIT_SUCCESS : EXIT_FAILURE;
	}

	const bool bDiagrams = Diagrams::create(directory);
	const bool bScreens = Screens::create(directory);
	std::cerr << (bDiagrams && bScreens ? "All the images are created" : "Some images are missing") << std::endl;
	return bDiagrams && bScreens ? EXIT_SUCCESS : EXIT_FAILURE;
}
