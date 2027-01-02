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
#include "DrumSamples.h"
#include "SoundProgram.h"
#include "Exercises.h"
#include "LearnScore.h"
#include "Lilypond.h"
#include "Pad.h"
#include "ScoreMatcher.h"
#include "YargExercise.h"

#include <QtCore/QDir>
#include <QtCore/QEventLoop>
#include <QtCore/QFile>
#include <QtCore/QLocale>
#include <QtCore/QRegularExpression>
#include <QtCore/QSettings>
#include <QtCore/QTemporaryDir>
#include <QtGui/QImage>
#include <QtGui/QPainter>
#include <QtGui/QStyleHints>
#include <QtSvg/QSvgRenderer>
#include <QtWidgets/QApplication>

#include <algorithm>
#include <cmath>
#include <iostream>
#include <map>
#include <vector>

namespace
{
	/// @param tempo Quarter notes per minute. @param late In ms, for all the hits
	/// @return Right notes of someone who plays exactly what is written, in percent
	double getBestPercent(const Score& score, double tempo, int late, bool bPrecise)
	{
		std::vector<ScoreMatcher::Expected> expected;
		std::vector<ScoreMatcher::Hit> hits;
		for (const Score::Note& note : score.getNotes())
		{
			const double toTime = 4*60000/tempo;
			const double time = 1000+note.moment*toTime-(note.bGrace ? ScoreMatcher::GRACE_TIME : 0);
			expected.push_back(ScoreMatcher::Expected{time, note.padType, note.hiHat, note.bGrace, note.force, note.roll>0 ? time+note.roll*toTime : 0, note.sound});
			const int velocity = note.force==Score::FORCE_ACCENT ? 115 : (note.force==Score::FORCE_GHOST ? 30 : 80);
			hits.push_back(ScoreMatcher::Hit{qRound(time)+late, note.padType, note.padType, velocity, note.hiHat, 0, note.sound, note.padType});
		}
		ScoreMatcher::Options options;
		options.bPrecise = bPrecise;
		return ScoreMatcher::compare(expected, hits, 1e9, options).getPercent();
	}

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
		for (double tempo : {score.getTempo(), goal.hasMatch() ? goal.captured(1).toDouble() : score.getTempo()})
		{
			for (bool bPrecise : {false, true})
			{
				check(getBestPercent(score, tempo, 0, bPrecise)>99.99, "errors without any mistake");
				check(getBestPercent(score, tempo, 15, bPrecise)>99.99, "errors when it is a little late");
			}
		}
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

	/// Drawing of an assistant with the place of its notes
	struct Drawing
	{
		QString		path;
		QByteArray	svg;
		double		staff;	///< Middle line
		QRectF		ink;
		std::vector<double> beats;	///< Empty if a beat has no note
	};

	/// @return What is drawn, in the coordinates of the file
	QRectF getInk(const QByteArray& svg)
	{
		const int SCALE = 20;
		QSvgRenderer renderer(svg);
		const QRectF box = renderer.viewBoxF();
		QImage image((box.size()*SCALE).toSize(), QImage::Format_ARGB32);
		image.fill(Qt::transparent);
		QPainter painter(&image);
		renderer.render(&painter);
		painter.end();
		QRect ink;
		for (int y=0; y<image.height(); ++y)
		{
			for (int x=0; x<image.width(); ++x)
			{
				if (qAlpha(image.pixel(x, y))>0) {ink |= QRect(x, y, 1, 1);}
			}
		}
		return QRectF(box.left()+double(ink.left())/SCALE, box.top()+double(ink.top())/SCALE, double(ink.width())/SCALE, double(ink.height())/SCALE);
	}

	/// @return Abscissa of the note of each beat
	std::vector<double> getBeats(const Score& score)
	{
		QSvgRenderer renderer(score.getSvg());
		std::vector<double> beats(4, -1);
		for (const Score::DrawnNote& note : score.getDrawnNotes())
		{
			const double beat = note.moment*4;
			if (std::abs(beat-std::round(beat))<0.001 && beat<3.5)
			{
				const QString id = Score::getNoteId(note.index);
				double& rBeat = beats[size_t(std::lround(beat))];
				rBeat = std::max(rBeat, renderer.transformForElement(id).mapRect(renderer.boundsOnElement(id)).center().x()); // The first hit of a flam is on the left
			}
		}
		return std::count(beats.begin(), beats.end(), -1)>0 ? std::vector<double>() : beats;
	}

	/**
	 * Draws the small scores of the windows that learn some settings. All the ones of a drum have the same size and the same staff: nothing moves when
	 * the user plays the next one.
	 */
	bool createAssistants(const QDir& dir)
	{
		std::map<QString, std::vector<Drawing>> drawings;
		Lilypond lilypond;
		for (const LearnScore::Drawing& drawing : LearnScore::getDrawings())
		{
			// Without the legend
			const QString source = QString("\\version \"2.24.0\"\n#(set! epd-score-count 2)\n\\paper { line-width = %1\\staff-space ragged-right = ##f ragged-last = ##f }\n"
				"\\score { \\new DrumStaff \\drummode { \\numericTimeSignature \\time 4/4 \\repeat volta 2 { %2 } } \\layout { } }\n").arg(LearnScore::WIDTH).arg(drawing.notes);
			QString error;
			QEventLoop loop;
			lilypond.draw(source, QString(), QString(), QString(), [&](const Score& score, const QString& drawError)
			{
				error = drawError;
				const QByteArray& svg = score.getSvg();
				std::vector<double> lines;
				QRegularExpressionMatchIterator it = QRegularExpression("<g transform=\"translate\\([-\\d.]+, ([-\\d.]+)\\)\">\\s*<line").globalMatch(svg);
				while (it.hasNext()) {lines.push_back(it.next().captured(1).toDouble());}
				std::sort(lines.begin(), lines.end());
				if (error.isEmpty() && (lines.size()<5 || svg.contains("<text")))
				{
					error = "the staff is not found, or there is a text";
				}
				if (error.isEmpty())
				{
					drawings[drawing.drum].push_back(Drawing{dir.filePath(drawing.name+".svg"), svg, (lines[0]+lines[4])/2, getInk(svg), getBeats(score)});
				}
				QMetaObject::invokeMethod(&loop, "quit", Qt::QueuedConnection);
			});
			loop.exec();
			if (!error.isEmpty())
			{
				std::cerr << drawing.name.toStdString() << ": " << error.toStdString() << std::endl;
				return false;
			}
		}

		for (const auto& drum : drawings)
		{
			double top = 0, bottom = 0, left = 1e9, right = 0;
			for (const Drawing& drawing : drum.second)
			{
				top = std::min(top, drawing.ink.top()-drawing.staff);
				bottom = std::max(bottom, drawing.ink.bottom()-drawing.staff);
				left = std::min(left, drawing.ink.left());
				right = std::max(right, drawing.ink.right());
			}
			for (const Drawing& drawing : drum.second)
			{
				QByteArray svg = drawing.svg;
				svg.replace("\r\n", "\n");
				QStringList beats;
				for (double beat : drawing.beats) {beats << QString::number(beat, 'f', 3);}
				beats << (beats.isEmpty() ? QString() : QString::number(drawing.ink.right()-2, 'f', 3)); // Before the repeat bar
				const QString box = QString("%5=\"%6\" viewBox=\"%1 %2 %3 %4\"").arg(left, 0, 'f', 3).arg(drawing.staff+top, 0, 'f', 3).arg(right-left, 0, 'f', 3).arg(bottom-top, 0, 'f', 3).arg(LearnScore::BEATS, beats.join(' '));
				svg = QString::fromUtf8(svg).replace(QRegularExpression("width=\"[^\"]*\" height=\"[^\"]*\" viewBox=\"[^\"]*\""), box).remove(QRegularExpression("<style.*?</style>\\s*", QRegularExpression::DotMatchesEverythingOption)).toUtf8();
				QFile file(drawing.path);
				if (!svg.contains(box.toLatin1()) || !file.open(QIODevice::WriteOnly) || file.write(svg)!=svg.size())
				{
					std::cerr << drawing.path.toStdString() << ": can't be written" << std::endl;
					return false;
				}
			}
		}
		return true;
	}
}

/**
 * eProDrumsDocImages <directory>: write all the images of the help in this directory.
 * eProDrumsDocImages --exercises <src/lilypond/exercises> [filter]: draw the exercises of eProDrums and check that they can be played. Several ones can
 * be started at the same time with a filter: 'level1-*'.
 * eProDrumsDocImages --assistants <src/lilypond/assistants>: draw the small scores of the windows that learn some settings, see LearnScore.
 * LilyPond is always needed.
 * The windows of the application are displayed for a few seconds, the mouse must not be moved over them.
 */
int main(int argc, char** argv)
{
	const bool bExercises = (argc==3 || argc==4) && QString(argv[1])=="--exercises";
	const bool bAssistants = argc==3 && QString(argv[1])=="--assistants";
	if (argc!=2 && !bExercises && !bAssistants)
	{
		std::cerr << "Usage: eProDrumsDocImages [--exercises | --assistants] <directory> [filter]" << std::endl;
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
	YargExercise::moveToTrash = [](const QString& path) {return QDir(path).removeRecursively();}; // Nothing of this program in the recycle bin
	SoundProgram::programPath = []() {return QString();}; // Nor their plugins
	DrumSamples::yargDirectory = settingsDir.filePath("No YARG"); // The sounds of the user are not read
	DrumSamples::launcherSettings = settingsDir.filePath("No YARG/settings.json");

	const QString directory = QString::fromLocal8Bit(argv[bExercises || bAssistants ? 2 : 1]);
	if (!QDir(directory).exists())
	{
		std::cerr << "This directory does not exist: " << directory.toStdString() << std::endl;
		return EXIT_FAILURE;
	}

	if (bExercises)
	{
		return checkExercises(QDir(directory), argc==4 ? QString(argv[3]) : QString("*")) ? EXIT_SUCCESS : EXIT_FAILURE;
	}

	if (bAssistants)
	{
		return createAssistants(QDir(directory)) ? EXIT_SUCCESS : EXIT_FAILURE;
	}

	const bool bDiagrams = Diagrams::create(directory);
	const bool bScreens = Screens::create(directory);
	std::cerr << (bDiagrams && bScreens ? "All the images are created" : "Some images are missing") << std::endl;
	return bDiagrams && bScreens ? EXIT_SUCCESS : EXIT_FAILURE;
}
