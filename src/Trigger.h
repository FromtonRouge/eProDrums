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

#include "Pad.h"

#include <boost/serialization/vector.hpp>

#include <QtCore/QObject>

#include <vector>

/**
 * A physical element of the drum kit (cymbal, drum, pedal...): the midi notes it sends, the pad it plays and
 * the corrections of its defects.
 */
struct Trigger
{
	typedef std::vector<Trigger> List;

	enum Default
	{
		DEFAULT_MINIMUM_VELOCITY = 0,	// Disabled
		DEFAULT_MASK_TIME = 0,			// Disabled
		DEFAULT_RETRIG_WINDOW = 200,
		DEFAULT_RETRIG_LEVEL = 0		// Disabled
	};

	explicit Trigger(const QString& name = QString(), Pad::Type padType = Pad::SNARE):
		name(name),
		padType(padType),
		minimumVelocity(DEFAULT_MINIMUM_VELOCITY),
		maskTime(DEFAULT_MASK_TIME),
		retrigWindow(DEFAULT_RETRIG_WINDOW),
		retrigLevel(DEFAULT_RETRIG_LEVEL)
	{}

	/**
	 * @return name of the physical element that usually plays the given pad
	 */
	static QString getDefaultName(Pad::Type padType)
	{
		switch (padType)
		{
		case Pad::SNARE:					return QObject::tr("Snare Drum");
		case Pad::HIHAT:					return QObject::tr("Hi-Hat Cymbal");
		case Pad::HIHAT_PEDAL:				return QObject::tr("Hi-Hat Pedal");
		case Pad::TOM1:						return QObject::tr("Rack Tom 1");
		case Pad::TOM2:						return QObject::tr("Rack Tom 2");
		case Pad::TOM3:						return QObject::tr("Floor Tom");
		case Pad::LEFT_CHAMELEON_CRASH:		return QObject::tr("Splash Cymbal");
		case Pad::LEFT_CRASH:				return QObject::tr("Left Crash Cymbal");
		case Pad::RIGHT_CRASH:				return QObject::tr("Right Crash Cymbal");
		case Pad::RIGHT_CHAMELEON_CRASH:	return QObject::tr("China Cymbal");
		case Pad::RIDE:						return QObject::tr("Ride Cymbal");
		case Pad::BASS_DRUM:				return QObject::tr("Kick Drum");
		default:							return Pad::getName(padType);
		}
	}

	QString		name;
	Pad::Type	padType;
	DrumNotes	inputNotes;		///< One note per hit zone
	int			minimumVelocity;	///< The hits under this velocity are ignored
	int			maskTime;		///< In ms, all the hits are ignored during this time after a hit
	int			retrigWindow;	///< In ms, the weak hits are ignored during this time after a hit
	int			retrigLevel;	///< In % of the velocity of the previous hit, a hit under this level is weak. Decreases to 0 at the end of the window

private:
	friend class boost::serialization::access;
	template<class Archive> void serialize(Archive & ar, const unsigned int fileVersion)
	{
		ar  & BOOST_SERIALIZATION_NVP(name);
		ar  & BOOST_SERIALIZATION_NVP(padType);
		ar  & BOOST_SERIALIZATION_NVP(inputNotes);
		ar  & BOOST_SERIALIZATION_NVP(maskTime);
		ar  & BOOST_SERIALIZATION_NVP(retrigWindow);
		ar  & BOOST_SERIALIZATION_NVP(retrigLevel);
		if (fileVersion>0)
		{
			ar  & BOOST_SERIALIZATION_NVP(minimumVelocity);
		}
	}
};

BOOST_CLASS_VERSION(Trigger, 1)
