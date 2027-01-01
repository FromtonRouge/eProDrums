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

#include "SoundProgram.h"

#include <QtCore/QTemporaryDir>

#ifdef SOUND_PROGRAM
/**
 * While it exists, eProDrums can start the real sound program with the drum kit of the tests. Nothing is heard.
 */
struct RealSoundProgram
{
	QTemporaryDir		dir;
	const QByteArray	platform = qgetenv("QT_QPA_PLATFORM");

	RealSoundProgram()
	{
		qputenv("EPRODRUMS_SILENT_SOUND", "1");
		qunsetenv("QT_QPA_PLATFORM"); // A plugin needs a real window, even if it is not on the screen
		qputenv("QT_PLUGIN_PATH", QT_PLUGINS_DIR);
		SoundProgram::programPath = []() {return QString(SOUND_PROGRAM);};
		SoundProgram::stateDirectory = [this]() {return dir.filePath("Plugins");};
		SoundProgram::pluginDirectories = [this]() {return QStringList{dir.filePath("VST3")};};
	}
	~RealSoundProgram()
	{
		qputenv("QT_QPA_PLATFORM", platform);
		SoundProgram::programPath = []() {return QString();};
	}
	static SoundProgram::Plugin getPlugin()
	{
		return SoundProgram::Plugin{TEST_PLUGIN, "447250657572736d5465737400000001", "eProDrums Test Kit", "eProDrums"};
	}
};
#endif
