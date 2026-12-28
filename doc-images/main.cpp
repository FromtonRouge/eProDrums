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
#include "Pad.h"

#include <QtCore/QDir>
#include <QtCore/QEventLoop>
#include <QtCore/QFile>
#include <QtCore/QLocale>
#include <QtCore/QRegularExpression>
#include <QtCore/QSettings>
#include <QtCore/QTemporaryDir>
#include <QtGui/QStyleHints>
#include <QtWidgets/QApplication>

#include <algorithm>
#include <iostream>
#include <map>
#include <vector>

namespace
{
	/// @return What is wrong in a drawn exercise of eProDrums, empty if it can be played
	QString checkExercise(const Score& score, const QString& name)
	{
		QStringList errors;
		const QByteArray& svg = score.getSvg();
		const bool bLeftFoot = score.source.contains("bda");
		const auto check = [&errors](bool bRight, const char* pText) {if (!bRight && !errors.contains(pText)) {errors << pText;}};
		check(score.getNotes().size()>=15 && score.getTempo()>0 && !score.title.isEmpty() && !score.instructions.isEmpty(), "too short, or without a tempo or a text");
		check(svg.contains("aria-label=\"snare\"") || svg.contains("aria-label=\"hi-hat") || svg.contains("aria-label=\"b"), "no legend");
		check(!svg.contains("<text"), "text without its font");
		check(bLeftFoot==svg.contains("aria-label=\"bd left"), "no left foot in the legend");

		// Two hands, two feet, and the hi-hat can't be closed if the left foot is on the double pedal
		std::map<int, std::vector<int> > hits;
		for (const Score::Note& note : score.getNotes())
		{
			check(note.padType!=Pad::UNKNOWN, "unknown pad");
			check(svg.contains("id=\""+Score::getNoteId(note.index).toLatin1()+"\""), "a note is not in the drawing");
			check(!bLeftFoot || (note.padType!=Pad::HIHAT && note.padType!=Pad::HIHAT_PEDAL), "closed hi-hat with the double pedal");
			if (!note.bGrace)
			{
				hits[qRound(note.moment*1920)].push_back(note.padType);
			}
		}
		for (const auto& hit : hits)
		{
			const int kicks = int(std::count(hit.second.begin(), hit.second.end(), int(Pad::BASS_DRUM)));
			const int pedals = int(std::count(hit.second.begin(), hit.second.end(), int(Pad::HIHAT_PEDAL)));
			check(int(hit.second.size())-kicks-pedals<=2, "three hands");
			check(kicks<=1 && pedals<=1, "the same foot twice");
		}

		const QRegularExpressionMatch goal = QRegularExpression("Goal: 9\\d % at (\\d+) bpm").match(score.instructions);
		const bool bReading = name.startsWith("read-") || name.startsWith("way-"); // Not to become faster
		check(goal.hasMatch() ? goal.captured(1).toInt()+(bReading ? 1 : 0)>score.getTempo() : name.at(0).isDigit(), "no goal, or slower than the beginning");
		return errors.join(", ");
	}

	/// Draws the exercises of eProDrums with LilyPond and checks them. Nothing is written: eProDrums draws them when they are opened
	/// @param filter Files to draw, for example level1-*
	bool checkExercises(const QDir& dir, const QString& filter)
	{
		bool bRight = true;
		Lilypond lilypond;
		for (const QString& name : dir.entryList({filter+".ly"}, QDir::Files, QDir::Name))
		{
			QFile file(dir.filePath(name));
			int measureCount = 0;
			QString error = file.open(QIODevice::ReadOnly) ? QString() : file.errorString();
			if (error.isEmpty())
			{
				QEventLoop loop;
				Score texts;
				texts.source = QString::fromUtf8(file.readAll());
				texts.readTexts();
				lilypond.draw(texts.source, texts.title, texts.instructions, dir.path(), [&](const Score& score, const QString& drawError)
				{
					error = drawError.isEmpty() ? checkExercise(score, name) : drawError;
					measureCount = score.getMeasureCount();
					QMetaObject::invokeMethod(&loop, "quit", Qt::QueuedConnection);
				});
				loop.exec();
			}
			std::cerr << name.toStdString() << ": " << (error.isEmpty() ? "right" : error.toStdString()) << ", " << measureCount << " measures played" << std::endl;
			bRight = bRight && error.isEmpty();
		}
		return bRight;
	}
}

/**
 * eProDrumsDocImages <directory>: write all the images of the help in this directory.
 * eProDrumsDocImages --exercises <src/lilypond/exercises> [filter]: draw the exercises of eProDrums and check that they can be played. Several ones can
 * be started at the same time with a filter: 'level1-*'.
 * LilyPond is needed for both.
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
		return checkExercises(QDir(directory), argc==4 ? QString(argv[3]) : QString("*")) ? EXIT_SUCCESS : EXIT_FAILURE;
	}

	const bool bDiagrams = Diagrams::create(directory);
	const bool bScreens = Screens::create(directory);
	std::cerr << (bDiagrams && bScreens ? "All the images are created" : "Some images are missing") << std::endl;
	return bDiagrams && bScreens ? EXIT_SUCCESS : EXIT_FAILURE;
}
