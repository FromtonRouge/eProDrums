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

	/// What is really in front of the user. The pads are only what the games know: for them, a China cymbal is a crash
	enum Element // The numbers are in the files
	{
		SNARE=0,
		TOM,
		HIHAT,
		HIHAT_PEDAL,
		CRASH,
		SPLASH,
		CHINA,
		RIDE,
		BASS_DRUM,
		OTHER,
		ELEMENT_COUNT
	};

	explicit Trigger(const QString& name = QString(), Pad::Type padType = Pad::SNARE):
		name(name),
		element(getDefaultElement(name, padType)),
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

	static QString getElementName(Element element)
	{
		switch (element)
		{
		case SNARE:			return QObject::tr("Snare");
		case TOM:			return QObject::tr("Tom");
		case HIHAT:			return QObject::tr("Hi-hat");
		case HIHAT_PEDAL:	return QObject::tr("Hi-hat pedal");
		case CRASH:			return QObject::tr("Crash");
		case SPLASH:		return QObject::tr("Splash");
		case CHINA:			return QObject::tr("China");
		case RIDE:			return QObject::tr("Ride");
		case BASS_DRUM:		return QObject::tr("Bass drum");
		default:			return QObject::tr("Other");
		}
	}

	/// The pad is enough, except for the splash and the China cymbals, which are crashes for the games
	static Element getDefaultElement(const QString& name, Pad::Type padType)
	{
		switch (padType)
		{
		case Pad::SNARE:
			return SNARE;
		case Pad::TOM1:
		case Pad::TOM2:
		case Pad::TOM3:
			return TOM;
		case Pad::HIHAT:
		case Pad::OPEN_HIHAT:
		case Pad::SIZZLE_HIHAT:
			return HIHAT;
		case Pad::HIHAT_PEDAL:
			return HIHAT_PEDAL;
		case Pad::RIDE:
			return RIDE;
		case Pad::BASS_DRUM:
			return BASS_DRUM;
		default:
			return !Pad::isCrash(padType) ? OTHER : name.contains("splash", Qt::CaseInsensitive) ? SPLASH : name.contains("china", Qt::CaseInsensitive) ? CHINA : CRASH;
		}
	}

	/// The element follows the pad, unless the user has chosen another one
	void setPadType(Pad::Type type)
	{
		if (element==getDefaultElement(name, padType))
		{
			element = getDefaultElement(name, type);
		}
		padType = type;
	}

	void setName(const QString& newName)
	{
		if (element==getDefaultElement(name, padType))
		{
			element = getDefaultElement(newName, padType);
		}
		name = newName;
	}

	/// @return Pad with the hit zones of this element
	Pad::Type getZonePadType() const
	{
		switch (element)
		{
		case SNARE:			return Pad::SNARE;
		case TOM:			return Pad::TOM1;
		case HIHAT:			return Pad::HIHAT;
		case HIHAT_PEDAL:	return Pad::HIHAT_PEDAL;
		case CRASH:
		case SPLASH:
		case CHINA:
		case RIDE:			return Pad::RIDE;
		case BASS_DRUM:		return Pad::BASS_DRUM;
		default:			return padType;
		}
	}

	QString		name;
	Element		element;		///< Used by the scores and the exercises
	Pad::Type	padType;		///< Received by the games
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
		if (fileVersion>1)
		{
			ar  & BOOST_SERIALIZATION_NVP(element);
		}
		if (fileVersion<=1 || element<0 || element>=ELEMENT_COUNT)
		{
			element = getDefaultElement(name, padType);
		}
	}
};

BOOST_CLASS_VERSION(Trigger, 2)
