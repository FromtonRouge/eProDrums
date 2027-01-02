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

#include "DrumSamples.h"
#include "FakeLilypond.h"
#include "SoundProgram.h"
#include "Test.h"
#include "YargExercise.h"

#include <QtCore/QDir>
#include <QtCore/QSettings>
#include <QtCore/QTemporaryDir>
#include <QtCore/QTimer>
#include <QtWidgets/QApplication>
#include <QtWidgets/QMessageBox>

/**
 * eProDrumsTests [group...]: run all the tests or only some groups.
 */
int main(int argc, char** argv)
{
	if (FakeLilypond::isStarted(argc, argv))
	{
		return FakeLilypond::run(std::string(argv[1])=="--pdf");
	}

	// No window on the screen. The "offscreen" platform has no font on Windows.
	if (!qEnvironmentVariableIsSet("QT_QPA_PLATFORM"))
	{
		qputenv("QT_QPA_PLATFORM", "minimal");
	}

#ifdef QT_PLUGINS_DIR
	QCoreApplication::addLibraryPath(QT_PLUGINS_DIR);
#endif
	QApplication application(argc, argv);

	// The settings of the installed application must not be read or changed
	QTemporaryDir settingsDir;
	QSettings::setDefaultFormat(QSettings::IniFormat);
	QSettings::setPath(QSettings::IniFormat, QSettings::UserScope, settingsDir.path());
	QApplication::setOrganizationName("eProDrumsTests");
	QApplication::setApplicationName("eProDrumsTests");

	QSettings().setValue("DrumKitConfigFile", ""); // Default drum kit
	QSettings().setValue("ExerciseList/Copy", settingsDir.filePath("last.exerciselist")); // The tests run at the same time
	QSettings().setValue("ExerciseList/Cache", settingsDir.filePath("scores"));
	QSettings().setValue("StatisticsFile", settingsDir.filePath("statistics.db"));
	QSettings().setValue("PadHistoryFile", settingsDir.filePath("pad-history.json"));
	QSettings().setValue("TrainingSongs/Directory", settingsDir.filePath("YARG Songs"));
	DrumSamples::yargDirectory = settingsDir.filePath("No YARG"); // The sounds of YARG of this computer are not read
	DrumSamples::launcherSettings = settingsDir.filePath("No YARG/settings.json");
	YargExercise::moveToTrash = [](const QString& path) {return QDir(path).removeRecursively();}; // Nothing of the tests in the recycle bin of the user
	SoundProgram::programPath = []() {return QString();}; // Nor its plugins, nor its sound cards
	QSettings().setValue("SongHistoryFile", settingsDir.filePath("songs.db"));
	QSettings().setValue("LilypondProgram", QCoreApplication::applicationFilePath());
	ScoreCache::setDirectory(settingsDir.filePath("scores"));
	FakeLilypond::fillCache();

	// Nobody can answer to a dialog
	QTimer dialogTimer;
	QObject::connect(&dialogTimer, &QTimer::timeout, []()
	{
		QWidget* pDialog = QApplication::activeModalWidget();
		if (pDialog && !Test::isDialogExpected())
		{
			const QMessageBox* pMessageBox = qobject_cast<QMessageBox*>(pDialog);
			Test::fail(__FILE__, __LINE__, "Unexpected dialog: " + (pMessageBox?pMessageBox->text():pDialog->windowTitle()).toStdString());
			pDialog->close();
		}
	});
	dialogTimer.start(200);

	const Test::Groups& groups = Test::getGroups();
	std::vector<std::string> names(argv+1, argv+argc);
	if (names.empty())
	{
		for (const auto& group : groups)
		{
			names.push_back(group.first);
		}
	}

	int count = 0;
	int failedCount = 0;
	for (const std::string& name : names)
	{
		const Test::Groups::const_iterator it = groups.find(name);
		if (it==groups.end())
		{
			std::cerr << "Unknown group: " << name << std::endl;
			return EXIT_FAILURE;
		}

		for (const Test::Item& item : it->second)
		{
			const int failures = Test::getFailures();
			item.function();
			const bool bOk = Test::getFailures()==failures;
			std::cerr << (bOk?"[ok]     ":"[FAILED] ") << name << ": " << item.name << std::endl;
			++count;
			failedCount += bOk?0:1;
		}
	}
	std::cerr << count << " tests, " << failedCount << " failed" << std::endl;
	return failedCount?EXIT_FAILURE:EXIT_SUCCESS;
}
