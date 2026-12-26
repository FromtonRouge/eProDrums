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

#include "TriggerConfig.h"
#include "DrumKitMidiMap.h"
#include "UniqueName.h"

#include <QtCore/QDir>
#include <QtCore/QFile>
#include <QtCore/QFileInfo>
#include <QtCore/QObject>
#include <QtCore/QSaveFile>

#include <algorithm>
#include <sstream>

const char* const TriggerConfig::FILE_SUFFIX = "triggers";

TriggerConfig::TriggerConfig(const DrumKitMidiMap& drumKit):
	hiHatControlCC(drumKit.getHiHatControlCC()),
	triggers(drumKit.getTriggers())
{
}

void TriggerConfig::applyTo(DrumKitMidiMap& rDrumKit) const
{
	rDrumKit.setHiHatControlCC(hiHatControlCC);
	rDrumKit.setTriggers(triggers);
}

bool TriggerConfig::hasInputNotes() const
{
	return std::any_of(triggers.begin(), triggers.end(), [](const Trigger& trigger) {return trigger.inputNotes.size()>0;});
}

QByteArray TriggerConfig::toXml() const
{
	std::ostringstream oss;
	{
		boost::archive::xml_oarchive oa(oss);
		const TriggerConfig& triggerConfig = *this;
		oa << BOOST_SERIALIZATION_NVP(triggerConfig);
	} // The end of the archive is written by the destructor
	return QByteArray::fromStdString(oss.str());
}

QString TriggerConfig::save(const QString& filePath) const
{
	QSaveFile file(filePath);
	if (!file.open(QIODevice::WriteOnly))
	{
		return file.errorString();
	}

	file.write(toXml());
	return file.commit()?QString():file.errorString();
}

QString TriggerConfig::load(const QString& filePath)
{
	QFile file(filePath);
	if (!file.open(QIODevice::ReadOnly))
	{
		return file.errorString();
	}

	try
	{
		std::istringstream iss(file.readAll().toStdString());
		boost::archive::xml_iarchive ia(iss);
		if (isDrumKitFile(filePath))
		{
			DrumKitMidiMap _drumKitMidiMap;
			ia >> BOOST_SERIALIZATION_NVP(_drumKitMidiMap);
			*this = TriggerConfig(_drumKitMidiMap);
		}
		else
		{
			TriggerConfig triggerConfig;
			ia >> BOOST_SERIALIZATION_NVP(triggerConfig);
			*this = triggerConfig;
		}
	}
	catch (const std::exception&)
	{
		return QObject::tr("This file can't be read, it is damaged or it was saved by a newer version of eProDrums");
	}
	return QString();
}

bool TriggerConfig::isDrumKitFile(const QString& filePath)
{
	return QFileInfo(filePath).suffix().compare("kit", Qt::CaseInsensitive)==0;
}

QString TriggerConfig::createFileName(const QString& nextTo)
{
	const QFileInfo fileInfo(nextTo);
	const QDir& dir = fileInfo.dir();
	const auto getPath = [&dir](const QString& name) {return dir.filePath(QString("%1.%2").arg(name, FILE_SUFFIX));};
	return getPath(createUniqueName(fileInfo.completeBaseName(), [&getPath](const QString& name) {return QFile::exists(getPath(name));}));
}
