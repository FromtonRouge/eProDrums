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

#include "DrumSamples.h"
#include "AudioOutput.h"
#include "OpusFile.h"
#include "SongChart.h"
#include "SongPattern.h"

#include <QtCore/QCoreApplication>
#include <QtCore/QDir>
#include <QtCore/QDirIterator>
#include <QtCore/QFile>
#include <QtCore/QJsonDocument>
#include <QtCore/QJsonObject>
#include <QtCore/QRegularExpression>
#include <QtCore/QStandardPaths>

#include <algorithm>
#include <cmath>
#include <random>

namespace
{
	const double PI = 3.14159265358979323846;
	const int RATE = OpusFile::RATE;
	const int CHANNELS = OpusFile::CHANNELS;
	const double MAX_LENGTH = 6;		// Of one sound, in s
	const double LONG_STEP = 4;			// Between two hits of the long sound
	const qint64 MAX_FILE_SIZE = 200*1024*1024;

	QString tr(const char* szText) {return QCoreApplication::translate("DrumSamples", szText);}

	bool readSound(const QString& path, double maxLength, DrumSamples::Sound& rSound)
	{
		QFile file(path);
		if (!file.open(QIODevice::ReadOnly) || file.size()>MAX_FILE_SIZE)
		{
			return false;
		}
		const QByteArray data = file.readAll();
		const bool bOk = path.endsWith(".opus", Qt::CaseInsensitive) ? OpusFile::read(data, rSound) : AudioOutput::decode(data.constData(), size_t(data.size()), RATE, maxLength, rSound, CHANNELS);
		rSound.resize(std::min(rSound.size(), size_t(maxLength*RATE)*CHANNELS));
		return bOk && !rSound.empty();
	}

	/// Simple, but each pad is recognized
	DrumSamples::Sound compute(int pad, double gain)
	{
		struct Shape
		{
			double frequency;
			double length;		///< Of the sound, in s
			double drum;		///< Volume of the skin
			double noise;		///< Volume of the metal or of the wires
			double noiseLength;
		};
		Shape shape = {190, 0.05, 0.5, 0.5, 0.07};
		switch (pad)
		{
			case SongChart::KICK: shape = {50, 0.11, 0.9, 0, 0.01}; break;
			case SongChart::YELLOW: shape = {190, 0.14, 0.8, 0, 0.01}; break;
			case SongChart::BLUE: shape = {140, 0.14, 0.8, 0, 0.01}; break;
			case SongChart::GREEN: shape = {95, 0.16, 0.8, 0, 0.01}; break;
			case SongChart::YELLOW_CYMBAL: shape = {0, 0.01, 0, 0.16, 0.03}; break;
			case SongChart::BLUE_CYMBAL: shape = {3200, 0.12, 0.05, 0.12, 0.15}; break;
			case SongChart::GREEN_CYMBAL: shape = {0, 0.01, 0, 0.2, 0.3}; break;
			default: break;
		}
		const int count = int(RATE*std::max(shape.length, shape.noiseLength)*6);
		std::mt19937 random(static_cast<unsigned int>(pad)+1);
		const auto getNoise = [&random]() {return double(random())/double(std::mt19937::max())*2-1;};
		DrumSamples::Sound sound(size_t(count*CHANNELS));
		double previous[2] = {0, 0};
		for (int i=0; i<count; ++i)
		{
			const double t = double(i)/RATE;
			// The skin is higher at the beginning, the noise has no bass
			const double noise = getNoise();
			const double high = noise-2*previous[0]+previous[1];
			previous[1] = previous[0];
			previous[0] = noise;
			const double slide = pad==SongChart::KICK ? 9 : SongPattern::isTom(pad) ? 2 : 0;
			const double value = shape.drum*std::sin(2*PI*(shape.frequency*t+slide*(1-std::exp(-t/0.03))))*std::exp(-t/shape.length)+shape.noise*high*std::exp(-t/shape.noiseLength);
			for (int channel=0; channel<CHANNELS; ++channel)
			{
				sound[size_t(i*CHANNELS+channel)] = float(gain*value);
			}
		}
		return sound;
	}
}

QString DrumSamples::yargDirectory = QStandardPaths::writableLocation(QStandardPaths::GenericDataLocation)+"/YARC/YARG Installs";

#if defined(Q_OS_WIN)
QString DrumSamples::launcherSettings = qEnvironmentVariable("APPDATA")+"/in.yarg.launcher/settings.json";
#elif defined(Q_OS_MACOS)
QString DrumSamples::launcherSettings = QStandardPaths::writableLocation(QStandardPaths::GenericDataLocation)+"/in.yarg.launcher/settings.json";
#else
QString DrumSamples::launcherSettings = QStandardPaths::writableLocation(QStandardPaths::GenericConfigLocation)+"/in.yarg.launcher/settings.json";
#endif

const std::vector<int>& DrumSamples::getPads()
{
	static const std::vector<int> PADS = {SongChart::KICK, SongChart::RED, SongChart::YELLOW, SongChart::BLUE, SongChart::GREEN, SongChart::YELLOW_CYMBAL, SongChart::BLUE_CYMBAL, SongChart::GREEN_CYMBAL};
	return PADS;
}

QString DrumSamples::getFileName(int pad)
{
	const QStringList NAMES = {"kick", "snare", "tom1", "tom2", "tom3", "hihat", "ride", "crash"};
	return NAMES.value(pad);
}

DrumSamples::DrumSamples()
{
	const double GAINS[] = {0.35, 0.7, 1};
	_loaded.fill(false);
	_fileCount = 0;
	_bOpenHiHat = false;
	for (int pad : getPads())
	{
		for (int strength=0; strength<STRENGTH_COUNT; ++strength)
		{
			_sounds[size_t(pad)][size_t(strength)] = {compute(pad, GAINS[strength])};
		}
		createLight(pad);
	}
	createOpenHiHat();
}

/// A soft hit has less high sounds. Several ones, never exactly the same, even if the user has only one sound
void DrumSamples::createLight(int pad)
{
	const double CUTOFFS[] = {5200, 3900, 6500, 4500}; // In Hz
	const float GAIN = 0.75f;
	std::vector<Sound>& rLight = _light[size_t(pad)];
	rLight.clear();
	if (pad!=SongChart::RED && !SongPattern::isTom(pad))
	{
		return;
	}
	const std::vector<Sound>& normals = _sounds[size_t(pad)][NORMAL];
	for (size_t i=0; i<std::max(normals.size(), std::size(CUTOFFS)); ++i)
	{
		Sound sound = normals[i%normals.size()];
		const float ratio = float(1-std::exp(-2*PI*CUTOFFS[i%std::size(CUTOFFS)]/RATE));
		for (size_t channel=0; channel<size_t(CHANNELS); ++channel)
		{
			float filtered = 0;
			for (size_t j=channel; j<sound.size(); j+=CHANNELS)
			{
				filtered += ratio*(sound[j]-filtered);
				sound[j] = GAIN*filtered;
			}
		}
		rLight.push_back(sound);
	}
}

/// The two cymbals of an open hi-hat ring as a small crash, without its low sound and shorter
void DrumSamples::createOpenHiHat()
{
	const double MAX_TIME = 1.2;	// In s
	const double DECAY = 0.28;
	const double HIGH_PASS = 0.75;	// Of the previous sample: about 2 kHz
	const float RING_LEVEL = 0.7f;	// Compared with the hit
	const float LAST_PART = 0.1f;	// It fades to nothing at its end
	const auto getPeak = [](const Sound& sound)
	{
		float peak = 0;
		for (const float sample : sound) {peak = std::max(peak, std::abs(sample));}
		return peak;
	};
	for (size_t strength=0; strength<STRENGTH_COUNT; ++strength)
	{
		const std::vector<Sound>& hits = _sounds[SongChart::YELLOW_CYMBAL][strength];
		const std::vector<Sound>& crashes = _sounds[SongChart::GREEN_CYMBAL][strength];
		_openHiHat[strength].clear();
		for (size_t turn=0; turn<hits.size(); ++turn)
		{
			const Sound& hit = hits[turn];
			const Sound& crash = crashes[turn%crashes.size()];
			Sound ring(std::min(crash.size(), size_t(MAX_TIME*RATE)*CHANNELS));
			for (size_t channel=0; channel<size_t(CHANNELS); ++channel)
			{
				double previous = 0;
				double filtered = 0;
				for (size_t i=channel; i<ring.size(); i+=CHANNELS)
				{
					filtered = HIGH_PASS*(filtered+crash[i]-previous);
					previous = crash[i];
					const float left = float(ring.size()-i)/(LAST_PART*float(ring.size()));
					ring[i] = float(filtered*std::exp(-double(i/CHANNELS)/RATE/DECAY))*std::min(1.f, left);
				}
			}
			const float peak = getPeak(ring);
			const float gain = peak>0 ? RING_LEVEL*getPeak(hit)/peak : 0;
			Sound sound(std::max(hit.size(), ring.size()));
			for (size_t i=0; i<sound.size(); ++i)
			{
				sound[i] = (i<hit.size() ? hit[i] : 0)+(i<ring.size() ? gain*ring[i] : 0);
			}
			_openHiHat[strength].push_back(sound);
		}
	}
}

QString DrumSamples::load(const QString& path)
{
	_fileCount = 0;
	const QFileInfo info(path);
	if (!info.exists())
	{
		return tr("These sounds do not exist: %1").arg(QDir::toNativeSeparators(path));
	}
	if (!info.isDir())
	{
		return loadLongSound(path) ? QString() : tr("This sound can't be used: a hit every 4 seconds is needed, with 3 strengths for each pad.");
	}

	// Names of YARG or simple names. The number at the end is the turn
	static const QRegularExpression YARG_NAME("^vel([0-2])pad([0-7])smp(\\d)$");
	const int YARG_PADS[] = {SongChart::RED, SongChart::YELLOW, SongChart::BLUE, SongChart::GREEN, SongChart::YELLOW_CYMBAL, SongChart::BLUE_CYMBAL, SongChart::GREEN_CYMBAL, SongChart::KICK};
	std::array<PadSounds, 8> sounds;
	PadSounds openHiHat;
	std::array<std::vector<Sound>, 8> light;
	QDir dir(path);
	const QFileInfoList files = dir.entryInfoList({"*.opus", "*.wav", "*.flac", "*.mp3"}, QDir::Files, QDir::Name);
	for (const QFileInfo& file : files)
	{
		const QString name = file.completeBaseName().toLower().remove(' ').remove('_').remove('-');
		int pad = -1;
		int strength = NORMAL;
		bool bOpen = false;
		bool bLight = false;
		const QRegularExpressionMatch match = YARG_NAME.match(name);
		if (match.hasMatch())
		{
			pad = YARG_PADS[match.captured(2).toInt()];
			strength = match.captured(1).toInt();
		}
		else
		{
			for (int other : getPads())
			{
				pad = name.startsWith(getFileName(other)) ? other : pad;
			}
			bOpen = name.startsWith("openhihat") || (pad==SongChart::YELLOW_CYMBAL && name.contains("open"));
			pad = bOpen ? int(SongChart::YELLOW_CYMBAL) : pad;
			bLight = name.contains("light") && (pad==SongChart::RED || SongPattern::isTom(pad));
			strength = name.contains("soft") || name.contains("ghost") ? SOFT : name.contains("accent") || name.contains("hard") ? ACCENT : NORMAL;
		}
		Sound sound;
		if (pad>=0 && readSound(file.filePath(), MAX_LENGTH, sound))
		{
			(bLight ? light[size_t(pad)] : (bOpen ? openHiHat : sounds[size_t(pad)])[size_t(strength)]).push_back(sound);
			++_fileCount;
		}
	}

	// The only hi-hat of this folder, unless the one of YARG was read before
	PadSounds& rHiHat = sounds[SongChart::YELLOW_CYMBAL];
	if (!_loaded[SongChart::YELLOW_CYMBAL] && std::all_of(rHiHat.begin(), rHiHat.end(), [](const std::vector<Sound>& turns) {return turns.empty();}))
	{
		rHiHat = openHiHat;
	}

	// @return false if there is no sound
	const auto complete = [](PadSounds& rSounds)
	{
		const auto it = std::find_if(rSounds.begin(), rSounds.end(), [](const std::vector<Sound>& turns) {return !turns.empty();});
		if (it==rSounds.end())
		{
			return false;
		}
		// The missing strengths are the nearest ones, softer or louder
		const float RATIOS[STRENGTH_COUNT] = {0.35f, 0.75f, 1.f};
		const PadSounds found = rSounds;
		for (int strength=0; strength<STRENGTH_COUNT; ++strength)
		{
			for (int distance=1; rSounds[size_t(strength)].empty() && distance<STRENGTH_COUNT; ++distance)
			{
				for (int other : {strength+distance, strength-distance})
				{
					if (other>=0 && other<STRENGTH_COUNT && !found[size_t(other)].empty() && rSounds[size_t(strength)].empty())
					{
						rSounds[size_t(strength)] = found[size_t(other)];
						for (Sound& rSound : rSounds[size_t(strength)])
						{
							std::for_each(rSound.begin(), rSound.end(), [&](float& rSample) {rSample *= std::min(1.f, RATIOS[strength]/RATIOS[other]);});
						}
					}
				}
			}
		}
		return true;
	};
	bool bFound = false;
	for (int pad : getPads())
	{
		if (std::all_of(sounds[size_t(pad)].begin(), sounds[size_t(pad)].end(), [](const std::vector<Sound>& turns) {return turns.empty();}))
		{
			sounds[size_t(pad)][NORMAL] = light[size_t(pad)]; // The only ones of this pad
		}
		if (complete(sounds[size_t(pad)]))
		{
			bFound = true;
			_loaded[size_t(pad)] = true;
			_sounds[size_t(pad)] = sounds[size_t(pad)];
			createLight(pad);
			_light[size_t(pad)] = light[size_t(pad)].empty() ? _light[size_t(pad)] : light[size_t(pad)];
		}
	}
	if (complete(openHiHat))
	{
		bFound = true;
		_openHiHat = openHiHat;
		_bOpenHiHat = true;
	}
	else if (!_bOpenHiHat)
	{
		createOpenHiHat();
	}
	return bFound ? QString() : tr("There is no drum sound in this folder. The names must be like kick.wav, snare.wav, tom1.wav, tom2.wav, tom3.wav, hihat.wav, ride.wav, crash.wav.");
}

/// Made with a midi file whose hits are always at the same places, by a drum software
bool DrumSamples::loadLongSound(const QString& path)
{
	const size_t count = getPads().size()*STRENGTH_COUNT;
	Sound sound;
	if (!readSound(path, count*LONG_STEP+MAX_LENGTH, sound))
	{
		return false;
	}
	const size_t step = size_t(LONG_STEP*RATE)*CHANNELS;
	if (sound.size()<step*(count-1)+size_t(RATE/10*CHANNELS))
	{
		return false;
	}
	for (size_t i=0; i<count; ++i)
	{
		const auto begin = sound.begin()+qsizetype(i*step);
		const auto end = sound.begin()+qsizetype(std::min(sound.size(), (i+1)*step));
		_sounds[size_t(getPads()[i/STRENGTH_COUNT])][i%STRENGTH_COUNT] = {Sound(begin, end)};
		_loaded[size_t(getPads()[i/STRENGTH_COUNT])] = true;
	}
	for (int pad : getPads()) {createLight(pad);}
	++_fileCount;
	_bOpenHiHat = false;
	createOpenHiHat();
	return true;
}

const DrumSamples::Sound& DrumSamples::get(int pad, Strength strength, int turn) const
{
	const std::vector<Sound>& turns = _sounds[size_t(pad)][size_t(strength)];
	return turns[size_t(turn)%turns.size()];
}

const DrumSamples::Sound& DrumSamples::getLight(int pad, int turn) const
{
	const std::vector<Sound>& turns = _light[size_t(pad)];
	return turns.empty() ? get(pad, NORMAL, turn) : turns[size_t(turn)%turns.size()];
}

const DrumSamples::Sound& DrumSamples::getOpenHiHat(Strength strength, int turn) const
{
	const std::vector<Sound>& turns = _openHiHat[size_t(strength)];
	return turns[size_t(turn)%turns.size()];
}

QStringList DrumSamples::getMissing() const
{
	QStringList names;
	for (int pad : getPads())
	{
		if (!_loaded[size_t(pad)])
		{
			names << getFileName(pad);
		}
	}
	return names;
}

QString DrumSamples::findSounds(const QString& directory)
{
	// Not too far: the user can show a whole disk
	const int MAX_DEPTH = 6;
	const int MAX_FOLDERS = 5000;
	std::vector<std::pair<QString, int>> folders(1, {directory, 0});
	for (size_t i=0; i<folders.size() && i<size_t(MAX_FOLDERS); ++i)
	{
		const QDir dir(folders[i].first);
		if (!dir.exists())
		{
			continue;
		}
		if (!dir.entryList({"vel*pad*smp*.opus"}, QDir::Files).isEmpty())
		{
			return dir.path();
		}
		if (folders[i].second<MAX_DEPTH)
		{
			for (const QString& name : dir.entryList(QDir::Dirs|QDir::NoDotAndDotDot, QDir::Name))
			{
				folders.push_back({dir.filePath(name), folders[i].second+1});
			}
		}
	}
	return QString();
}

QString DrumSamples::findYarg(const QString& shown)
{
	if (!shown.isEmpty())
	{
		const QString found = findSounds(shown);
		if (!found.isEmpty())
		{
			return found;
		}
	}

	// The launcher of YARG can install the game in another folder than the usual one
	QStringList directories;
	QFile file(launcherSettings);
	const qint64 MAX_SIZE = 1024*1024;
	if (file.open(QIODevice::ReadOnly) && file.size()<MAX_SIZE)
	{
		const QString location = QJsonDocument::fromJson(file.readAll()).object()["downloadLocation"].toString();
		if (!location.isEmpty())
		{
			directories << QDir::fromNativeSeparators(location)+"/YARG Installs";
		}
	}
	directories << yargDirectory;
	for (const QString& directory : directories)
	{
		for (const QFileInfo& install : QDir(directory).entryInfoList(QDir::Dirs|QDir::NoDotAndDotDot, QDir::Time)) // The last one first
		{
			const QString found = findSounds(install.filePath());
			if (!found.isEmpty())
			{
				return found;
			}
		}
	}
	return QString();
}
