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
#include "TriggerConfig.h"
#include <QtWidgets/QMessageBox>
#include <QtWidgets/QApplication>
#include <QtCore/QStandardPaths>

#include <boost/format.hpp>
#include <fstream>

namespace fs = boost::filesystem;

Settings::Settings()
{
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

QString Settings::getYargDir() const
{
	return _qSettings.value("YargDir").toString();
}

void Settings::setYargDir(const QString& dir)
{
	_qSettings.setValue("YargDir", dir);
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

	try
	{
		std::ofstream ofs(pathConfig.generic_string().c_str());
		boost::archive::xml_oarchive oa(ofs);
		oa << BOOST_SERIALIZATION_NVP(_drumKitMidiMap);
		setDrumKitConfigFile(pathConfig.generic_string());
		signalKitDefined(&_drumKitMidiMap, pathConfig);
	}
	catch (const std::exception& e)
	{
		boost::format fmtMsg("Error while saving drumkit configuration. Reason : %s");
		fmtMsg%e.what();
		QMessageBox::critical(QApplication::activeWindow(),"Error while saving configuration", fmtMsg.str().c_str());

		setDrumKitConfigFile("");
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

void Settings::loadDrumKitMidiMap(const boost::filesystem::path& pathConfig)
{
	if (pathConfig.empty())
	{
		// Default drum kit map
		setDrumKitConfigFile("");
		onDrumKitLoaded(fs::path());
	}
	else if (fs::exists(pathConfig))
	{
		std::ifstream ifs(pathConfig.generic_string().c_str());
		if (ifs.good())
		{
			boost::archive::xml_iarchive ia(ifs);
			try
			{
				ia >> BOOST_SERIALIZATION_NVP(_drumKitMidiMap);
				setDrumKitConfigFile(pathConfig.generic_string());
				onDrumKitLoaded(pathConfig);
			}
			catch (const std::exception& e)
			{
				boost::format fmtMsg("Error while loading drumkit midi mapping. Reason : %s");
				fmtMsg%e.what();
				QMessageBox::critical(QApplication::activeWindow(),"Error while loading configuration", fmtMsg.str().c_str());
				
				// Default drum kit map
				setDrumKitConfigFile("");
				_drumKitMidiMap = DrumKitMidiMap();
				onDrumKitLoaded(fs::path());
			}
		}
		else
		{
			// Default drum kit map
			setDrumKitConfigFile("");
			onDrumKitLoaded(fs::path());
		}
	}
	else
	{
		boost::format fmtMsg("Error while loading drumkit midi mapping. Reason : %s");
		fmtMsg%(boost::format("The file %s does not exist")%pathConfig);
		QMessageBox::critical(QApplication::activeWindow(),"Error while loading configuration", fmtMsg.str().c_str());

		// Default drum kit map
		setDrumKitConfigFile("");
		onDrumKitLoaded(fs::path());
	}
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
