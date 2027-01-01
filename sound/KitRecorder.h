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

#include <vector>

class Vst3Plugin;

/**
 * Writes the sound of each pad of a plugin in a file, faster than it is heard. See PluginSounds in eProDrums.
 */
class KitRecorder
{
public:
	/// @param job plugin, id, state, rate, directory, key, and hits with name, note, velocity, pedal. The result is in the file result.json of the directory
	static bool record(const QJsonObject& job);

private:
	struct Hit
	{
		QString	name;
		int		note;
		int		velocity;
		int		pedal;
	};
	typedef std::vector<float> Sound; ///< Stereo

	KitRecorder(Vst3Plugin& rPlugin, int rate);
	QString run(const std::vector<Hit>& hits, const QString& directory, int& rCount);

	void play(int frameCount, Sound* pSound);
	void hit(const Hit& hit);
	void release(const Hit& hit);
	void waitForSilence();
	bool waitForSounds(const std::vector<Hit>& hits);
	Sound getSound(const Hit& hit);

	Vst3Plugin&	_rPlugin;
	int			_rate;
};
