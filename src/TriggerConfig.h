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

#include "Trigger.h"

#include <QtCore/QByteArray>
#include <QtCore/QString>

class DrumKitMidiMap;

/**
 * Everything that depends on the physical drum kit: one file per drum kit, the same drum kit mapping (colors, output
 * notes...) can be used with all of them.
 */
struct TriggerConfig
{
	static const char* const FILE_SUFFIX;

	TriggerConfig(): hiHatControlCC(4) {}
	TriggerConfig(unsigned short cc, const Trigger::List& list): hiHatControlCC(cc), triggers(list) {}
	explicit TriggerConfig(const DrumKitMidiMap& drumKit);

	void applyTo(DrumKitMidiMap& rDrumKit) const;
	bool hasInputNotes() const;

	/**
	 * @return content of the file, can be used to compare two configurations
	 */
	QByteArray toXml() const;

	/**
	 * @return empty string if there is no error
	 */
	QString save(const QString& filePath) const;

	/**
	 * Nothing changes if there is an error.
	 * @param filePath Trigger configuration, or drum kit mapping having input notes
	 * @return empty string if there is no error
	 */
	QString load(const QString& filePath);

	/**
	 * @return true if the file is a drum kit mapping: its triggers can be read but not saved in it
	 */
	static bool isDrumKitFile(const QString& filePath);

	/**
	 * @return name of a trigger file that does not exist yet, next to the given file
	 */
	static QString createFileName(const QString& nextTo);

	unsigned short	hiHatControlCC;
	Trigger::List	triggers;

private:
	friend class boost::serialization::access;
	template<class Archive> void serialize(Archive & ar, const unsigned int)
	{
		ar  & BOOST_SERIALIZATION_NVP(hiHatControlCC);
		ar  & BOOST_SERIALIZATION_NVP(triggers);
	}
};

BOOST_CLASS_VERSION(TriggerConfig, 0)
