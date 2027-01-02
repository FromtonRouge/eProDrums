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

#include <QtCore/QObject>
#include <QtCore/QString>

#include <array>
#include <atomic>
#include <functional>
#include <memory>
#include <set>

class QSettings;

/**
 * Volume and output of everything that eProDrums plays. The outputs are stereo: 0 for 1-2, 1 for 3-4...
 */
class SoundMixer : public QObject
{
	Q_OBJECT

signals:
	void signalChanged(int channel);

public:
	enum Channel
	{
		KIT,			///< Plugin played by the hits
		CLICK,
		SCORE,			///< Notes of a score, see ScoreDrums
		MUSIC,			///< The whole song, its drums too
		DRUMS,			///< Drums of the song
		KICK,
		SNARE,
		OTHER_DRUMS,
		BAND,			///< Everything but the drums: its volume is added to the ones of its instruments
		GUITAR,
		BASS,
		KEYS,
		VOCALS,
		OTHERS,
		CHANNEL_COUNT
	};

	static constexpr int SAME = -1;			///< Output: the one of the group, see getGroup()
	static constexpr int MIN_VOLUME = -40;	///< In dB, silent
	static constexpr int MAX_VOLUME = 6;
	static constexpr float NO_VOLUME = -1;

	struct Line
	{
		int		volume = 0;		///< In dB
		bool	bMuted = false;
		int		pair = SAME;

		bool operator==(const Line& other) const {return volume==other.volume && bMuted==other.bMuted && pair==other.pair;}
		bool operator!=(const Line& other) const {return !(*this==other);}
	};

	/// What the thread of the sound reads, and the peaks that it writes
	struct Levels
	{
		std::array<std::atomic<float>, CHANNEL_COUNT>	gains;
		std::array<std::atomic<int>, CHANNEL_COUNT>		pairs;	///< Never SAME
		mutable std::array<std::atomic<float>, CHANNEL_COUNT> peaks;	///< Loudest sample of each line, after its volume. Set to 0 by takePeak()
		std::atomic<float>								drumsVolume;	///< Replaces the one of the drums of the song if they are muted and solo, otherwise NO_VOLUME

		Levels();

		/// Keeps the loudest one
		void addPeak(int channel, float peak) const;
	};

	/// A volume which is also shown somewhere else: the metronome, the exercises. It is the same setting
	struct Shared
	{
		std::function<int()>		getVolume;	///< In dB, MIN_VOLUME is silent
		std::function<void(int)>	setVolume;
		std::function<bool()>		isMuted;
		std::function<void(bool)>	setMuted;
	};

	explicit SoundMixer(QSettings* pSettings, QObject* pParent=nullptr);

	Line getLine(int channel) const;
	void setLine(int channel, const Line& line);

	void share(int channel, const Shared& shared);

	/**
	 * Only the solo sounds are heard, muted or not. The one of a group is also for what is in it.
	 * Never saved: a solo which is forgotten would make eProDrums silent at the next start.
	 */
	void setSolo(int channel, bool state);
	bool isSolo(int channel) const {return _solos[size_t(channel)];}

	/// @return true if it is silent because of the solo of another sound
	bool isSilenced(int channel) const;

	/// @return true if it is muted, but heard because of a solo
	bool isForced(int channel) const;

	/// Who plays during a rehearsal: these sounds are removed from the song. It is not a setting, the lines of the mixer do not change
	struct Band
	{
		bool			bActive = false;
		std::set<int>	played;		///< DRUMS, VOCALS, GUITAR, BASS, KEYS. Without DRUMS, the ones of the song are heard
	};
	void setBand(const Band& band);

	/// A shared volume has changed
	void notify(int channel);

	/// @return Loudest sample since the last call. More than 1 is too loud
	float takePeak(int channel);

	/// Loudest sample since resetLoudest(), up to the last call of takePeak()
	float getLoudest(int channel) const {return _loudest[size_t(channel)];}
	void resetLoudest();

	int getMaximum(int channel) const {return _shared[size_t(channel)].getVolume ? 0 : MAX_VOLUME;}

	const std::shared_ptr<const Levels>& getLevels() const {return _pConstLevels;}

	/// @return It always has an output. The other ones can have the one of the song
	static bool isMain(int channel) {return channel==KIT || channel==CLICK || channel==SCORE || channel==MUSIC;}

	/// @return One of the files of the drums of the song
	static bool isDrumFile(int channel) {return channel==KICK || channel==SNARE || channel==OTHER_DRUMS;}

	/// @return The line which also changes this one: the drums, the band or the whole song. -1 if there is none
	static int getGroup(int channel);

	/// Name for the files and for the agents: "kit", "click"...
	static QString getKey(int channel);
	static QString getName(int channel);
	static float toGain(int volume);
	static QString toText(const Line& line);	///< "-6 dB", "Muted"

private:
	void updateLevels();
	bool isHeard(int channel) const;
	bool isSoloInside(int channel) const;

private:
	QSettings*						_pSettings;
	std::array<Line, CHANNEL_COUNT>	_lines;
	std::array<Shared, CHANNEL_COUNT> _shared;
	std::array<bool, CHANNEL_COUNT>	_solos;
	std::array<float, CHANNEL_COUNT> _loudest = {};
	Band							_band;
	std::shared_ptr<Levels>			_pLevels;
	std::shared_ptr<const Levels>	_pConstLevels;
};
