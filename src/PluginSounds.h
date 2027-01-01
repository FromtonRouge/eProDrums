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

#include <QtCore/QString>

#include <functional>

class DrumSamples;
class SoundProgram;

/**
 * The drum kit of the plugin for the sounds played by eProDrums: the plugin plays each pad several times, and these hits
 * are kept in files until the user changes something in it.
 */
struct PluginSounds
{
	QString									name;	///< Of the plugin, empty if none is chosen
	QString									key;	///< Changes with the sounds
	std::function<QString(DrumSamples&)>	load;	///< Some seconds the first time: not in the thread of the windows. @return Error message, empty if everything is right

	/// What is chosen now
	static PluginSounds get(const SoundProgram& program);

	static int loadingTime;	///< In ms: how long a plugin has at least to read its drum kit, shorter in the tests
};
