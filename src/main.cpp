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

#include "CommandLine.h"
#include "MainWindow.h"
#include "Theme.h"

#include <QtWidgets/QApplication>
#include <QtWidgets/QMessageBox>

#include <iostream>

#ifndef EPRODRUMS_VERSION
#define EPRODRUMS_VERSION "2.0.0"
#endif

int main(int argc, char** argv)
{
	const CommandLine& commandLine = CommandLine::parse(std::vector<std::string>(argv+1, argv+argc));

	// Qt initialization
	QApplication theApp(argc, argv);
	QApplication::setOrganizationName("FromtonRouge");	// Same in .nsi file (WIN32)
	QApplication::setApplicationName("eProDrums");		// Same in .nsi file (WIN32)
	QApplication::setApplicationVersion(EPRODRUMS_VERSION);

	// There is no console on Windows: the messages are also in a window
	if (!commandLine.error.empty())
	{
		const std::string& message = "Option error: "+commandLine.error+"\n\n"+CommandLine::getHelp();
		std::cerr << message << std::endl;
		QMessageBox::critical(nullptr, "eProDrums", QString::fromLocal8Bit(message.c_str()));
		return EXIT_FAILURE;
	}
	if (commandLine.bHelp)
	{
		const std::string& help = CommandLine::getHelp();
		std::cout << help << std::endl;
		QMessageBox::information(nullptr, "Allowed options", QString::fromLocal8Bit(help.c_str()));
		return EXIT_SUCCESS;
	}

	Theme::apply(Theme::getSelected());

	MainWindow mainWindow;
	mainWindow.show();
	if (commandLine.mcpPort>0)
	{
		mainWindow.startMcpServer(commandLine.mcpPort);
	}

	return theApp.exec();
}
