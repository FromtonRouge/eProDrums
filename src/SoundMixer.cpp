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
#include "SoundMixer.h"

#include "SoundLink.h"

#include <QtCore/QSettings>

#include <algorithm>
#include <cmath>

SoundMixer::Levels::Levels(): drumsVolume(NO_VOLUME)
{
	for (size_t i=0; i<gains.size(); ++i)
	{
		gains[i] = 1;
		pairs[i] = 0;
		peaks[i] = 0;
	}
}

void SoundMixer::Levels::addPeak(int channel, float peak) const
{
	std::atomic<float>& rPeak = peaks[size_t(channel)];
	if (peak>rPeak.load(std::memory_order_relaxed))
	{
		rPeak.store(peak, std::memory_order_relaxed);
	}
}

float SoundMixer::takePeak(int channel)
{
	const float peak = _pLevels->peaks[size_t(channel)].exchange(0);
	_loudest[size_t(channel)] = std::max(_loudest[size_t(channel)], peak);
	return peak;
}

void SoundMixer::resetLoudest()
{
	for (std::atomic<float>& rPeak : _pLevels->peaks)
	{
		rPeak = 0;
	}
	_loudest.fill(0);
}

SoundMixer::SoundMixer(QSettings* pSettings, QObject* pParent):QObject(pParent),
	_pSettings(pSettings),
	_pLevels(new Levels()),
	_pConstLevels(_pLevels)
{
	_solos.fill(false);
	for (int i=0; i<CHANNEL_COUNT; ++i)
	{
		Line& rLine = _lines[size_t(i)];
		const QString key = "Mixer/"+getKey(i);
		const bool bMain = isMain(i);
		rLine.volume = std::clamp(_pSettings->value(key+"Volume", 0).toInt(), MIN_VOLUME, MAX_VOLUME);
		rLine.bMuted = _pSettings->value(key+"Muted", false).toBool();
		rLine.pair = std::clamp(_pSettings->value(key+"Output", bMain ? 0 : SAME).toInt(), bMain ? 0 : SAME, SoundLink::PAIRS-1);
	}
	updateLevels();
}

void SoundMixer::share(int channel, const Shared& shared)
{
	_shared[size_t(channel)] = shared;
	_lines[size_t(channel)].volume = 0;
	_lines[size_t(channel)].bMuted = false;
	updateLevels();
	emit signalChanged(channel);
}

SoundMixer::Line SoundMixer::getLine(int channel) const
{
	Line line = _lines[size_t(channel)];
	const Shared& shared = _shared[size_t(channel)];
	if (shared.getVolume)
	{
		line.volume = std::clamp(shared.getVolume(), MIN_VOLUME, 0);
		line.bMuted = shared.isMuted();
	}
	return line;
}

void SoundMixer::setLine(int channel, const Line& input)
{
	Line line = input;
	line.volume = std::clamp(line.volume, MIN_VOLUME, getMaximum(channel));
	line.pair = std::clamp(line.pair, isMain(channel) ? 0 : SAME, SoundLink::PAIRS-1);
	const Shared& shared = _shared[size_t(channel)];
	if (shared.getVolume)
	{
		const Line previous = getLine(channel);
		if (previous.bMuted && !line.bMuted)
		{
			shared.setMuted(false);
		}
		if (line.volume!=previous.volume)
		{
			shared.setVolume(line.volume);
		}
		if (line.bMuted && !shared.isMuted()) // After the volume: another tab can have a volume of 0 for a muted sound
		{
			shared.setMuted(true);
		}
		line.volume = 0;
		line.bMuted = false;
	}
	if (_lines[size_t(channel)]==line)
	{
		updateLevels(); // The shared volume
		return;
	}
	_lines[size_t(channel)] = line;
	const QString key = "Mixer/"+getKey(channel);
	_pSettings->setValue(key+"Volume", line.volume);
	_pSettings->setValue(key+"Muted", line.bMuted);
	_pSettings->setValue(key+"Output", line.pair);
	updateLevels();
	emit signalChanged(channel);
}

void SoundMixer::notify(int channel)
{
	updateLevels();
	emit signalChanged(channel);
}

void SoundMixer::setBand(const Band& band)
{
	_band = band;
	updateLevels();
}

void SoundMixer::setSolo(int channel, bool state)
{
	if (_solos[size_t(channel)]!=state)
	{
		_solos[size_t(channel)] = state;
		notify(channel);
	}
}

int SoundMixer::getGroup(int channel)
{
	return isMain(channel) ? -1 : isDrumFile(channel) ? DRUMS : channel>BAND ? BAND : MUSIC;
}

/// Without what is inside a group, see isSilenced()
bool SoundMixer::isHeard(int channel) const
{
	bool bSolo = std::find(_solos.begin(), _solos.end(), true)==_solos.end();
	for (int i=channel; i>=0; i=getGroup(i))
	{
		bSolo = bSolo || _solos[size_t(i)];
	}
	return bSolo;
}

/// @return true if this sound is solo, or something heard which is in it
bool SoundMixer::isSoloInside(int channel) const
{
	bool bSolo = _solos[size_t(channel)];
	for (int i=0; i<CHANNEL_COUNT && !bSolo; ++i)
	{
		bSolo = getGroup(i)==channel && isSoloInside(i);
	}
	return bSolo;
}

bool SoundMixer::isSilenced(int channel) const
{
	return !isHeard(channel) && !isSoloInside(channel);
}

bool SoundMixer::isForced(int channel) const
{
	return getLine(channel).bMuted && isSoloInside(channel);
}

void SoundMixer::updateLevels()
{
	for (int i=0; i<CHANNEL_COUNT; ++i)
	{
		const Line& line = _lines[size_t(i)];
		const bool bSolo = _solos[size_t(i)];
		float gain = !isHeard(i) || (line.bMuted && !bSolo) ? 0.f : toGain(line.volume);
		if (getGroup(i)==BAND)
		{
			const Line& band = _lines[BAND];
			gain *= band.bMuted && !bSolo && !_solos[BAND] ? 0.f : toGain(band.volume);
		}
		if (_band.bActive && (_band.played.count(i)>0 || ((isDrumFile(i) || i==SCORE) && _band.played.count(DRUMS)>0)))
		{
			gain = 0;
		}
		_pLevels->gains[size_t(i)] = gain;
		int channel = i;
		while (_lines[size_t(channel)].pair==SAME)
		{
			channel = getGroup(channel);
		}
		_pLevels->pairs[size_t(i)] = _lines[size_t(channel)].pair;
	}
	const bool bBandDrums = _band.bActive && _band.played.count(DRUMS)==0 && getLine(DRUMS).bMuted; // Nobody plays them: they are heard
	_pLevels->drumsVolume = bBandDrums || isForced(DRUMS) ? toGain(getLine(DRUMS).volume) : NO_VOLUME;
}

float SoundMixer::toGain(int volume)
{
	return volume<=MIN_VOLUME ? 0.f : float(std::pow(10., volume/20.));
}

QString SoundMixer::toText(const Line& line)
{
	return line.bMuted || line.volume<=MIN_VOLUME ? tr("Muted") : line.volume>0 ? tr("+%1 dB").arg(line.volume) : tr("%1 dB").arg(line.volume);
}

QString SoundMixer::getKey(int channel)
{
	static const char* const KEYS_[CHANNEL_COUNT] = {"kit", "click", "score", "music", "drums", "kick", "snare", "other_drums", "band", "guitar", "bass", "keys", "vocals", "others"};
	return KEYS_[channel];
}

QString SoundMixer::getName(int channel)
{
	switch (channel)
	{
	case KIT: return tr("My hits");
	case CLICK: return tr("Click");
	case SCORE: return tr("Notes");
	case MUSIC: return tr("All");
	case DRUMS: return tr("Drums");
	case KICK: return tr("Kick");
	case SNARE: return tr("Snare");
	case OTHER_DRUMS: return tr("Other drums");
	case BAND: return tr("Band");
	case GUITAR: return tr("Guitar");
	case BASS: return tr("Bass");
	case KEYS: return tr("Keys");
	case VOCALS: return tr("Vocals");
	default: return tr("Others");
	}
}
