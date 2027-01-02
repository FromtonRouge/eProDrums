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

#include <map>
#include <vector>

class Vst3Plugin;

/**
 * Writes the sound of each pad of a plugin in a file, faster than it is heard. See PluginSounds in eProDrums.
 */
class KitRecorder
{
public:
	/// @param job plugin, id, state, rate, directory, key, hits with name, note, velocity, pedal, open. "openHiHat" has the notes
	/// which can be the open hi-hat, the best one first: see findOpenHiHat(). The result is in the file result.json of the directory
	static bool record(const QJsonObject& job);

private:
	struct Hit
	{
		QString	name;
		int		note;
		int		velocity;
		int		pedal;
		bool	bOpen;	///< Open hi-hat
	};
	typedef std::vector<float> Sound; ///< Stereo

	KitRecorder(Vst3Plugin& rPlugin, int rate, int loadingTime);
	QString run(std::vector<Hit> hits, int closedNote, const std::vector<int>& openNotes, const QString& directory, int& rCount);

	void play(int frameCount, Sound* pSound);
	void hit(const Hit& hit);
	void release(const Hit& hit);
	void waitForSilence();
	typedef std::map<std::pair<int, int>, float> Peaks; ///< By note and position of the pedal
	Peaks getPeaks(const std::vector<Hit>& hits);
	static bool isSame(const Peaks& first, const Peaks& second);
	bool waitForSounds(const std::vector<Hit>& hits);
	Sound getSound(const Hit& hit);
	double getRing(const Hit& hit);
	int findOpenHiHat(const Hit& open, int closedNote, const std::vector<int>& openNotes);

	Vst3Plugin&	_rPlugin;
	int			_rate;
	int			_loadingTime; ///< In ms
	int			_pedal;	///< Last position sent, -1 before the first one
};
