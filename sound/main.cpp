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
#include "KitRecorder.h"
#include "SoundServer.h"
#include "Vst3Plugin.h"

#include <QtCore/QFile>
#include <QtCore/QJsonArray>
#include <QtCore/QJsonDocument>
#include <QtWidgets/QApplication>

#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>

namespace
{
	bool write(const QString& path, const QJsonObject& result)
	{
		QFile file(path);
		return file.open(QIODevice::WriteOnly) && file.write(QJsonDocument(result).toJson(QJsonDocument::Compact))>0;
	}

	/// What a plugin is: done in another program, because some plugins crash
	QJsonObject inspect(const QString& path)
	{
		Vst3Plugin plugin;
		QString error;
		if (!plugin.open(path, error))
		{
			return QJsonObject{{"error", error}};
		}
		QJsonArray plugins;
		for (const Vst3Plugin::Info& info : plugin.getInfos())
		{
			plugins.append(QJsonObject{{"id", info.id}, {"name", info.name}, {"vendor", info.vendor}, {"instrument", info.bInstrument}});
		}
		return QJsonObject{{"plugins", plugins}};
	}
}

/**
 * Sound program of eProDrums: the plugins and the sound cards can't block nor stop the hits. It is started by eProDrums, never by the user.
 */
int main(int argc, char** argv)
{
	SetErrorMode(SEM_FAILCRITICALERRORS|SEM_NOGPFAULTERRORBOX); // eProDrums says it if a plugin crashes

	QApplication application(argc, argv);
	QApplication::setQuitOnLastWindowClosed(false);
	QApplication::setApplicationName("eProDrumsSound");
	const QStringList arguments = application.arguments();

	int result = 1;
	if (arguments.size()==4 && arguments[1]=="--inspect")
	{
		result = write(arguments[3], inspect(arguments[2])) ? 0 : 1;
	}
	else if (arguments.size()==3 && arguments[1]=="--devices")
	{
		result = write(arguments[2], SoundServer::findDevices()) ? 0 : 1;
	}
	else if (arguments.size()==3 && arguments[1]=="--record")
	{
		QFile file(arguments[2]);
		result = file.open(QIODevice::ReadOnly) && KitRecorder::record(QJsonDocument::fromJson(file.readAll()).object()) ? 0 : 1;
	}
	else if (arguments.size()==4 && arguments[1]=="--connect")
	{
		SoundServer server;
		if (server.connectTo(arguments[2], arguments[3]))
		{
			result = application.exec();
		}
		server.close();
	}

	// The libraries of the plugins are still there: some of them crash at the end of a program
	TerminateProcess(GetCurrentProcess(), UINT(result));
	return result;
}
