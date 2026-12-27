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

#include <QtCore/QDir>
#include <QtCore/QLocale>
#include <QtCore/QSettings>
#include <QtCore/QTemporaryDir>
#include <QtGui/QStyleHints>
#include <QtWidgets/QApplication>

#include <iostream>

/**
 * eProDrumsDocImages <directory>: write all the images of the help in this directory.
 * The windows of the application are displayed for a few seconds, the mouse must not be moved over them.
 */
int main(int argc, char** argv)
{
	if (argc!=2)
	{
		std::cerr << "Usage: eProDrumsDocImages <directory>" << std::endl;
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

	const QString directory = QString::fromLocal8Bit(argv[1]);
	if (!QDir(directory).exists())
	{
		std::cerr << "This directory does not exist: " << argv[1] << std::endl;
		return EXIT_FAILURE;
	}

	const bool bDiagrams = Diagrams::create(directory);
	const bool bScreens = Screens::create(directory);
	std::cerr << (bDiagrams && bScreens ? "All the images are created" : "Some images are missing") << std::endl;
	return bDiagrams && bScreens ? EXIT_SUCCESS : EXIT_FAILURE;
}
