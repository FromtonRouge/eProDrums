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

#include "ExportVisit.h"
#include "TriggerConfig.h"
#include "YargListener.h"
#include "ZipReader.h"

#include <QtCore/QCoreApplication>
#include <QtCore/QDir>
#include <QtCore/QFile>
#include <QtCore/QFileInfo>
#include <QtCore/QJsonDocument>
#include <QtCore/QProcess>
#include <QtCore/QSettings>
#include <QtCore/QVariant>

#include <map>

namespace
{
	const qint64 MAX_ARCHIVE_SIZE = qint64(1024)*1024*1024;
	const char* const SETTINGS_FILE = "settings.json";
	const char* const SESSION_FOLDER = "Sessions";
	const char* const EXERCISE_FOLDER = "Exercises";
	const char* const YARG_FOLDER = "Yarg";

	bool	bActive = false;
	QString	name;
	QString	lastSession;
	QJsonObject	settings;
	QString	slotName;

	QString tr(const char* szText) {return QCoreApplication::translate("ExportVisit", szText);}

	/// @return Error message, empty if the archive is an export of eProDrums
	QString read(const QString& archive, ZipReader::Files& rFiles)
	{
		QFile file(archive);
		if (!file.open(QIODevice::ReadOnly))
		{
			return tr("%1 can not be read: %2").arg(QDir::toNativeSeparators(archive), file.errorString());
		}
		if (file.size()>MAX_ARCHIVE_SIZE)
		{
			return tr("%1 is too big.").arg(QDir::toNativeSeparators(archive));
		}
		const QString& error = ZipReader::read(file.readAll(), rFiles);
		if (!error.isEmpty())
		{
			return error;
		}
		for (const std::pair<QString, QByteArray>& entry : rFiles)
		{
			if (!entry.first.contains('/') && entry.first.endsWith(".epd"))
			{
				return QString();
			}
		}
		return tr("%1 is not a file written by Export Everything of eProDrums.").arg(QDir::toNativeSeparators(archive));
	}

	/// @return Path of the first file of the export with this suffix, empty if there is none
	QString find(const ZipReader::Files& files, const QString& directory, const QString& suffix)
	{
		for (const std::pair<QString, QByteArray>& entry : files)
		{
			if (!entry.first.contains('/') && entry.first.endsWith(suffix))
			{
				return directory+"/"+entry.first;
			}
		}
		return QString();
	}
}

bool ExportVisit::isActive() {return bActive;}
QString ExportVisit::getName() {return name;}
QJsonObject ExportVisit::getSettings() {return settings;}
QString ExportVisit::getSlotName() {return slotName;}
QString ExportVisit::getLastSession() {return lastSession;}

QString ExportVisit::check(const QString& archive)
{
	ZipReader::Files files;
	return read(archive, files);
}

QString ExportVisit::open(const QString& archive, const QString& directory)
{
	ZipReader::Files files;
	const QString& error = read(archive, files);
	if (!error.isEmpty())
	{
		return error;
	}

	// The copy of the export
	const QString copy = directory+"/export";
	for (const std::pair<QString, QByteArray>& entry : files)
	{
		const QString path = copy+"/"+entry.first;
		QFile file(path);
		if (!QDir().mkpath(QFileInfo(path).path()) || !file.open(QIODevice::WriteOnly) || file.write(entry.second)!=entry.second.size())
		{
			return tr("%1 can not be written: %2").arg(QDir::toNativeSeparators(path), file.errorString());
		}
		if (entry.first==SETTINGS_FILE)
		{
			const QJsonObject& report = QJsonDocument::fromJson(entry.second).object();
			settings = report["settings"].toObject();
			slotName = report["state"].toObject()["slot"].toString();
		}
	}
	const QString sessions = copy+"/"+SESSION_FOLDER;
	const QString yarg = copy+"/"+YARG_FOLDER;
	const QString own = directory+"/visit"; // What this program writes for itself
	for (const QString& folder : {sessions, copy+"/"+EXERCISE_FOLDER, yarg, own})
	{
		QDir().mkpath(folder);
	}
	const QFileInfoList& sessionFiles = QDir(sessions).entryInfoList({"*.csv"}, QDir::Files, QDir::Name);
	lastSession = sessionFiles.isEmpty() ? QString() : sessionFiles.last().filePath(); // Their names begin with their date

	// The display, the theme and the programs are the ones of the user, the rest is the one of the export
	std::map<QString, QVariant> values;
	{
		const QSettings user;
		for (const QString& key : user.allKeys())
		{
			values[key] = user.value(key);
		}
	}
	QSettings::setDefaultFormat(QSettings::IniFormat);
	QSettings::setPath(QSettings::IniFormat, QSettings::UserScope, own+"/settings");
	QSettings visit;
	for (const std::pair<const QString, QVariant>& value : values)
	{
		visit.setValue(value.first, value.second);
	}
	visit.setValue("UserSettingsFile", find(files, copy, ".epd"));
	visit.setValue("DrumKitConfigFile", find(files, copy, ".kit"));
	visit.setValue("TriggersConfigFile", find(files, copy, QString(".")+TriggerConfig::FILE_SUFFIX));
	visit.setValue("RecordingDir", sessions);
	visit.setValue("OpenedSessionDir", sessions);
	visit.setValue("SessionDir", sessions);
	visit.setValue("ExerciseDir", copy+"/"+EXERCISE_FOLDER);
	visit.setValue("StatisticsFile", copy+"/statistics.db");
	visit.setValue("PadHistoryFile", copy+"/pad-history.json");
	visit.setValue("YargDir", yarg);
	visit.remove("Player"); // The first one of the export
	visit.remove("PlayersGuest");
	visit.remove("ExerciseList"); // The pack of the user is not in the export: the one of eProDrums
	visit.setValue("ExerciseList/Copy", own+"/last.exerciselist");
	visit.setValue("SongHistoryFile", own+"/songs.db");
	visit.setValue("TrainingSongs/Directory", own+"/YARG Songs");

	// The devices and the assistant stay with the usual eProDrums, which can be running
	visit.setValue("MidiIn", QString());
	visit.setValue("MidiOut", QString());
	visit.setValue("Metronome/Clock", QString());
	visit.remove("ExerciseAssistant");
	visit.sync();

	// Not the YARG of this computer
	YargListener::defaultDirectory = yarg;

	name = QFileInfo(archive).fileName();
	bActive = true;
	return QString();
}

void ExportVisit::close()
{
	bActive = false;
	name.clear();
	lastSession.clear();
	settings = QJsonObject();
	slotName.clear();
}

QString ExportVisit::start(const QString& archive, int mcpPort)
{
	const QString& error = check(archive);
	if (!error.isEmpty())
	{
		return error;
	}
	QStringList arguments{"--export", QFileInfo(archive).absoluteFilePath()};
	if (mcpPort>0)
	{
		arguments << QString("--mcp=%1").arg(mcpPort);
	}
	return QProcess::startDetached(QCoreApplication::applicationFilePath(), arguments) ? QString() : tr("eProDrums can not be started again.");
}
