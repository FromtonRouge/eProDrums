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

#include <QtCore/QJsonObject>
#include <QtCore/QString>

/**
 * An export of eProDrums (see Export) opened in its own eProDrums: its sessions, its configuration, its drum kit,
 * its statistics and its songs of YARG, as on the computer where it was written.
 *
 * It is another program of eProDrums, which works on a copy of the archive in a temporary folder and has its own
 * settings there: nothing is changed in the settings and in the files of the user, and the usual eProDrums can stay open.
 * It does not use the midi devices nor listen to YARG.
 */
namespace ExportVisit
{
	/// @return false in the usual eProDrums
	bool isActive();

	/// @return Name of the file of the export, empty if there is none
	QString getName();

	/// @return The "settings" of the file settings.json of the export: the values of ApplicationTools::getParameters(). Empty if there is none
	QJsonObject getSettings();

	/// @return Name of the slot which was selected, empty if it is not known
	QString getSlotName();

	/// @return The most recent session of the export, empty if it has none
	QString getLastSession();

	/// @return Error message, empty if this file can be opened
	QString check(const QString& archive);

	/**
	 * Called once, after the names of the application are set and before anything reads the settings.
	 * @param archive File written by Export Everything
	 * @param directory An empty folder for the copy, removed by the caller at the end
	 * @return Error message, empty if this program is now the one of this export
	 */
	QString open(const QString& archive, const QString& directory);

	/// Only for the tests: this program is the usual one again. The path of the settings is not put back
	void close();

	/**
	 * Starts another eProDrums for this export.
	 * @param mcpPort For an assistant, 0 without it
	 * @return Error message, empty if it is started
	 */
	QString start(const QString& archive, int mcpPort=0);
}
