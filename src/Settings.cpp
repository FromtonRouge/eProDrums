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

#include "Settings.h"
#include "ArchiveFile.h"
#include "TriggerConfig.h"
#include <QtWidgets/QMessageBox>
#include <QtWidgets/QApplication>
#include <QtCore/QFile>
#include <QtCore/QStandardPaths>

#ifdef _WIN32
#include <codecvt>
#include <locale>
#endif

namespace fs = boost::filesystem;

namespace
{
	/**
	 * The texts are in UTF-8 everywhere: without this, Windows reads the names of the files with the characters of the language of the computer,
	 * and a name with an accent is another file.
	 */
	void useUtf8Paths()
	{
#ifdef _WIN32
		static const bool bDone = (fs::path::imbue(std::locale(std::locale::classic(), new std::codecvt_utf8_utf16<wchar_t>)), true);
		(void)bDone;
#endif
	}

	/// The older versions have written the files with an accent under a wrong name: they get the right one
	void repairName(const QString& path)
	{
		const QString& wrong = QString::fromLocal8Bit(path.toUtf8());
		if (wrong!=path && !QFile::exists(path) && QFile::exists(wrong))
		{
			QFile::rename(wrong, path);
		}
	}
}

Settings::Settings():_hand(-1), _bHandChange(false)
{
	useUtf8Paths();
	repairName(_qSettings.value("UserSettingsFile").toString());
	repairName(_qSettings.value("DrumKitConfigFile").toString());

	// Load the drum kit midi configuration
	loadDrumKitMidiMap(getDrumKitConfigPath());
}

Settings::~Settings()
{
}

fs::path Settings::getUserSettingsFile() const
{
	const QStringList& paths = QStandardPaths::standardLocations(QStandardPaths::AppDataLocation);
	return fs::path(_qSettings.value("UserSettingsFile", paths.front() + "/").toString().toStdString());
}

void Settings::setUserSettingsFile(const std::string& szUserSettingsFile)
{
	_qSettings.setValue("UserSettingsFile", szUserSettingsFile.c_str());
}

fs::path Settings::getDrumKitConfigPath() const
{
	const QStringList& paths = QStandardPaths::standardLocations(QStandardPaths::AppDataLocation);
	return fs::path(_qSettings.value("DrumKitConfigFile", paths.front() + "/Kits/").toString().toStdString());
}

QString Settings::getTriggersConfigFile() const
{
	return _qSettings.value("TriggersConfigFile").toString();
}

void Settings::setTriggersConfigFile(const QString& filePath)
{
	_qSettings.setValue("TriggersConfigFile", filePath);
}

QString Settings::getSessionDir() const
{
	return _qSettings.value("SessionDir").toString();
}

void Settings::setSessionDir(const QString& dir)
{
	_qSettings.setValue("SessionDir", dir);
}

QString Settings::getRecordingDir() const
{
	const QStringList& paths = QStandardPaths::standardLocations(QStandardPaths::AppDataLocation);
	return _qSettings.value("RecordingDir", paths.front() + "/Sessions").toString();
}

void Settings::setRecordingDir(const QString& dir)
{
	_qSettings.setValue("RecordingDir", dir);
}

QString Settings::getOpenedSessionDir() const
{
	return _qSettings.value("OpenedSessionDir", getRecordingDir()).toString();
}

void Settings::setOpenedSessionDir(const QString& dir)
{
	_qSettings.setValue("OpenedSessionDir", dir);
}

QString Settings::getYargDir() const
{
	return _qSettings.value("YargDir").toString();
}

void Settings::setYargDir(const QString& dir)
{
	_qSettings.setValue("YargDir", dir);
}

bool Settings::isGraphLanes() const
{
	return _qSettings.value("GraphLanes", true).toBool();
}

void Settings::setGraphLanes(bool state)
{
	_qSettings.setValue("GraphLanes", state);
}

QStringList Settings::getGraphLaneOrder() const
{
	return _qSettings.value("GraphLaneOrder").toStringList();
}

void Settings::setGraphLaneOrder(const QStringList& keys)
{
	_qSettings.setValue("GraphLaneOrder", keys);
}

QString Settings::getGraphCurves() const
{
	return _qSettings.value("GraphCurves").toString();
}

void Settings::setGraphCurves(const QString& bits)
{
	_qSettings.setValue("GraphCurves", bits);
}

bool Settings::isGraphPads() const
{
	return _qSettings.value("GraphPads", true).toBool();
}

void Settings::setGraphPads(bool state)
{
	_qSettings.setValue("GraphPads", state);
}

int Settings::getBeatOffset() const
{
	return _qSettings.value("BeatOffset", 0).toInt();
}

void Settings::setBeatOffset(int offset)
{
	_qSettings.setValue("BeatOffset", offset);
	signalBeatOffsetChanged(offset);
}

bool Settings::isSongRhythms() const
{
	return _qSettings.value("SongRhythms", true).toBool();
}

void Settings::setSongRhythms(bool state)
{
	_qSettings.setValue("SongRhythms", state);
	signalSongRhythmsChanged(state);
}

bool Settings::isSongSections() const
{
	return _qSettings.value("SongSections", true).toBool();
}

void Settings::setSongSections(bool state)
{
	_qSettings.setValue("SongSections", state);
	signalSongSectionsChanged(state);
}

bool Settings::isSongTabShown() const
{
	return _qSettings.value("SongTabShown", true).toBool();
}

void Settings::setSongTabShown(bool state)
{
	_qSettings.setValue("SongTabShown", state);
}

Rhythm Settings::getMetronomeRhythm() const
{
	const Rhythm defaults;
	Rhythm rhythm;
	rhythm.bpm = qBound(double(Rhythm::MIN_BPM), _qSettings.value("Metronome/Bpm", defaults.bpm).toDouble(), double(Rhythm::MAX_BPM));
	rhythm.beatCount = qBound(1, _qSettings.value("Metronome/BeatCount", defaults.beatCount).toInt(), int(ClickPattern::MAX_BEATS));
	rhythm.beatUnit = _qSettings.value("Metronome/BeatUnit", defaults.beatUnit).toInt();
	if (rhythm.beatUnit<1 || rhythm.beatUnit>32 || (rhythm.beatUnit&(rhythm.beatUnit-1))!=0) // Power of 2
	{
		rhythm.beatUnit = defaults.beatUnit;
	}
	rhythm.basis = qBound(0.5, _qSettings.value("Metronome/Basis", rhythm.getDefaultBasis()).toDouble(), 3.);
	rhythm.volume = qBound(int(Rhythm::MIN_VOLUME), _qSettings.value("Metronome/VolumeDb", defaults.volume).toInt(), 0);
	rhythm.bSound = _qSettings.value("Metronome/Sound", defaults.bSound).toBool();
	MeasureMuting& rMuting = rhythm.muting;
	rMuting.mode = qBound(int(MeasureMuting::NEVER), _qSettings.value("Metronome/MuteMode", rMuting.mode).toInt(), int(MeasureMuting::RANDOM));
	rMuting.playedCount = qBound(1, _qSettings.value("Metronome/PlayedMeasures", rMuting.playedCount).toInt(), int(MeasureMuting::MAX_MEASURES));
	rMuting.mutedCount = qBound(1, _qSettings.value("Metronome/MutedMeasures", rMuting.mutedCount).toInt(), int(MeasureMuting::MAX_MEASURES));
	rMuting.percent = qBound(int(MeasureMuting::MIN_PERCENT), _qSettings.value("Metronome/MutedPercent", rMuting.percent).toInt(), int(MeasureMuting::MAX_PERCENT));
	return rhythm;
}

void Settings::setMetronomeRhythm(const Rhythm& rhythm)
{
	_qSettings.setValue("Metronome/Bpm", rhythm.bpm);
	_qSettings.setValue("Metronome/BeatCount", rhythm.beatCount);
	_qSettings.setValue("Metronome/BeatUnit", rhythm.beatUnit);
	_qSettings.setValue("Metronome/Basis", rhythm.basis);
	_qSettings.setValue("Metronome/VolumeDb", rhythm.volume);
	_qSettings.setValue("Metronome/Sound", rhythm.bSound);
	_qSettings.setValue("Metronome/MuteMode", rhythm.muting.mode);
	_qSettings.setValue("Metronome/PlayedMeasures", rhythm.muting.playedCount);
	_qSettings.setValue("Metronome/MutedMeasures", rhythm.muting.mutedCount);
	_qSettings.setValue("Metronome/MutedPercent", rhythm.muting.percent);
}

MetronomeSounds Settings::getMetronomeSounds() const
{
	MetronomeSounds sounds;
	for (int i=0; i<MetronomeSounds::COUNT; ++i)
	{
		ClickSound& rClick = sounds.clicks[i];
		const QString key = QString("Metronome/Sound%1/").arg(QChar('A'+i));
		rClick.gain = qBound(int(ClickSound::MIN_GAIN), _qSettings.value(key+"Gain", rClick.gain).toInt(), int(ClickSound::MAX_GAIN));
		rClick.frequency = qBound(int(ClickSound::MIN_FREQUENCY), _qSettings.value(key+"Frequency", rClick.frequency).toInt(), int(ClickSound::MAX_FREQUENCY));
		rClick.setFile(_qSettings.value(key+"File").toString());
	}
	sounds.shape = qBound(0, _qSettings.value("Metronome/Shape", sounds.shape).toInt(), int(MetronomeSounds::SHAPE_COUNT)-1);
	sounds.length = qBound(int(MetronomeSounds::MIN_LENGTH), _qSettings.value("Metronome/Length", sounds.length).toInt(), int(MetronomeSounds::MAX_LENGTH));
	return sounds;
}

void Settings::setMetronomeSounds(const MetronomeSounds& sounds)
{
	for (int i=0; i<MetronomeSounds::COUNT; ++i)
	{
		const ClickSound& click = sounds.clicks[i];
		const QString key = QString("Metronome/Sound%1/").arg(QChar('A'+i));
		_qSettings.setValue(key+"Gain", click.gain);
		_qSettings.setValue(key+"Frequency", click.frequency);
		_qSettings.setValue(key+"File", click.path);
	}
	_qSettings.setValue("Metronome/Shape", sounds.shape);
	_qSettings.setValue("Metronome/Length", sounds.length);
}

QVariantMap Settings::getMetronomePatterns() const
{
	return _qSettings.value("Metronome/Patterns").toMap();
}

void Settings::setMetronomePatterns(const QVariantMap& patterns)
{
	_qSettings.setValue("Metronome/Patterns", patterns);
}

int Settings::getMetronomeDelay() const
{
	return _qSettings.value("Metronome/Delay", 0).toInt();
}

void Settings::setMetronomeDelay(int delay)
{
	_qSettings.setValue("Metronome/Delay", delay);
	signalMetronomeDelayChanged(delay);
}

bool Settings::isMetronomeStopped() const
{
	return _qSettings.value("Metronome/StopWithDrums", true).toBool();
}

void Settings::setMetronomeStopped(bool state)
{
	_qSettings.setValue("Metronome/StopWithDrums", state);
}

bool Settings::isMetronomeTapExact() const
{
	return _qSettings.value("Metronome/TapExact", false).toBool();
}

int Settings::getMetronomeTapPause() const
{
	return _qSettings.value("Metronome/TapPause", 2).toInt();
}

void Settings::setMetronomeTapOptions(bool bExact, int pause)
{
	_qSettings.setValue("Metronome/TapExact", bExact);
	_qSettings.setValue("Metronome/TapPause", pause);
}

QString Settings::getMetronomeClock() const
{
	return _qSettings.value("Metronome/Clock").toString();
}

void Settings::setMetronomeClock(const QString& deviceName)
{
	_qSettings.setValue("Metronome/Clock", deviceName);
}

void Settings::setDrumKitConfigFile(const std::string& szDrumKitConfigFile)
{
	_qSettings.setValue("DrumKitConfigFile", szDrumKitConfigFile.c_str());
}

std::string Settings::getMidiIn() const
{
	return _qSettings.value("MidiIn").toString().toStdString();
}

void Settings::setMidiIn(const std::string& szMidiIn)
{
	_qSettings.setValue("MidiIn", szMidiIn.c_str());
}

std::string Settings::getMidiOut() const
{
	return _qSettings.value("MidiOut").toString().toStdString();
}

void Settings::setMidiOut(const std::string& szMidiOut)
{
	_qSettings.setValue("MidiOut", szMidiOut.c_str());
}

int Settings::getLastSelectedSlotIndex() const
{
	return _qSettings.value("LastSelectedSlotIndex", 0).toInt();
}

void Settings::setLastSelectedSlotIndex(int index)
{
	_qSettings.setValue("LastSelectedSlotIndex", index);
}

static const char* SLOT_SHORTCUT_KEYS[Settings::SHORTCUT_COUNT] = {"ShortcutNextSlot", "ShortcutPreviousSlot"};
static const char* SLOT_SHORTCUT_DEFAULTS[Settings::SHORTCUT_COUNT] = {"Ctrl+Alt+PgDown", "Ctrl+Alt+PgUp"};

QKeySequence Settings::getSlotShortcut(SlotShortcut id) const
{
	return QKeySequence(_qSettings.value(SLOT_SHORTCUT_KEYS[id], SLOT_SHORTCUT_DEFAULTS[id]).toString(), QKeySequence::PortableText);
}

QString Settings::setSlotShortcut(SlotShortcut id, const QKeySequence& shortcut)
{
	_qSettings.setValue(SLOT_SHORTCUT_KEYS[id], shortcut.toString(QKeySequence::PortableText));
	return signalSlotShortcutChanged(id).value_or(QString());
}

void Settings::saveDrumKitMidiMap(const boost::filesystem::path& pathConfig)
{
	if (pathConfig.empty())
	{
		return;
	}

	const QString& error = writeDrumKitMidiMap(pathConfig);
	if (!error.isEmpty())
	{
		QMessageBox::critical(QApplication::activeWindow(), "Error while saving configuration", QString("Error while saving drumkit configuration. Reason : %1").arg(error));

		setDrumKitConfigFile("");
	}
}

QString Settings::writeDrumKitMidiMap(const boost::filesystem::path& pathConfig)
{
	const QString& error = ArchiveFile::write(QString::fromStdString(pathConfig.generic_string()), "_drumKitMidiMap", _drumKitMidiMap);
	if (error.isEmpty())
	{
		setDrumKitConfigFile(pathConfig.generic_string());
		signalKitDefined(&_drumKitMidiMap, pathConfig);
	}
	return error;
}

void Settings::setDrumKitMidiMap(const DrumKitMidiMap& drumKitMidiMap)
{
	_drumKitMidiMap = drumKitMidiMap;
	_hand = _hand<0 ? _hand : int(_drumKitMidiMap.getSelectedId());
}

void Settings::setHand(int hand)
{
	if (hand>=0 && hand<int(_drumKitMidiMap.getCount()))
	{
		_hand = hand;
		_drumKitMidiMap.select(size_t(hand));
	}
}

void Settings::changeHand(int hand)
{
	const size_t previous = _drumKitMidiMap.getSelectedId();
	setHand(hand);
	if (_drumKitMidiMap.getSelectedId()!=previous)
	{
		_bHandChange = true;
		signalKitDefined(&_drumKitMidiMap, getDrumKitConfigPath());
		_bHandChange = false;
	}
}

void Settings::reloadDrumKitMidiMap()
{
	loadDrumKitMidiMap(getDrumKitConfigPath());
}

/**
 * The kit file only contains the pads, the triggers of the current physical drum kit are in another file.
 */
void Settings::onDrumKitLoaded(const boost::filesystem::path& pathConfig)
{
	const QString& triggersFile = getTriggersConfigFile();
	if (!triggersFile.isEmpty())
	{
		TriggerConfig triggerConfig;
		const QString& error = triggerConfig.load(triggersFile);
		if (error.isEmpty())
		{
			// Keep the input notes of the kit if the triggers are not configured yet
			if (triggerConfig.hasInputNotes() || !TriggerConfig(_drumKitMidiMap).hasInputNotes())
			{
				triggerConfig.applyTo(_drumKitMidiMap);
			}
		}
		else
		{
			setTriggersConfigFile(QString());
			QMessageBox::critical(QApplication::activeWindow(), QObject::tr("Error while loading configuration"),
				QObject::tr("Error while loading the triggers.\n%1\n%2").arg(triggersFile, error));
		}
	}
	signalKitDefined(&_drumKitMidiMap, pathConfig);
}

/**
 * After an error the current drum kit stays, but not its file if it is this one.
 */
void Settings::loadDrumKitMidiMap(const boost::filesystem::path& pathConfig)
{
	const QString& filePath = QString::fromStdString(pathConfig.generic_string());
	const bool bSame = pathConfig==getDrumKitConfigPath();
	if (!pathConfig.empty() && !filePath.endsWith('/') && !fs::is_directory(pathConfig)) // Otherwise there is no file yet
	{
		DrumKitMidiMap drumKitMidiMap;
		const QString& error = QFile::exists(filePath) ? ArchiveFile::read(filePath, "_drumKitMidiMap", drumKitMidiMap) : QObject::tr("This file does not exist");
		if (error.isEmpty())
		{
			_drumKitMidiMap = drumKitMidiMap;
			if (_hand>=0)
			{
				setHand(bSame ? _hand : int(_drumKitMidiMap.getSelectedId())); // Another drum kit: the hand of its file
			}
			setDrumKitConfigFile(pathConfig.generic_string());
			onDrumKitLoaded(pathConfig);
			return;
		}

		QMessageBox::critical(QApplication::activeWindow(), QObject::tr("Error while loading configuration"),
			QObject::tr("Error while loading the drum kit.\n%1\n%2").arg(filePath, error));
		if (!bSame)
		{
			return;
		}
	}

	setDrumKitConfigFile("");
	onDrumKitLoaded(fs::path());
}

int Settings::getRedrawPeriod() const
{
	return _qSettings.value("RedrawPeriod", 25).toInt();
}

void Settings::setRedrawPeriod(int periodInMs)
{
	_qSettings.setValue("RedrawPeriod", periodInMs);
	signalRedrawPeriodChanged(periodInMs);
}

int Settings::getCurveWindowLength() const
{
	return _qSettings.value("CurveWindowLenthInSeconds", 5).toInt();
}

void Settings::setCurveWindowLength(int value)
{
	_qSettings.setValue("CurveWindowLenthInSeconds", value);
	signalCurveWindowLengthChanged(value);
}

bool Settings::isContinuousScrolling() const
{
	return _qSettings.value("ContinuousScrolling", true).toBool();
}

void Settings::setContinuousScrolling(bool state)
{
	_qSettings.setValue("ContinuousScrolling", state);
	signalContinuousScrollingChanged(state);
}
