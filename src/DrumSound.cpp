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

#include "DrumSound.h"

#include <QtCore/QCoreApplication>

#include <set>

namespace
{
	QString tr(const char* text) {return QCoreApplication::translate("DrumSound", text);}
}

DrumSound::Type DrumSound::get(Trigger::Element element, DrumNote::HitZone zone)
{
	switch (element)
	{
	case Trigger::SNARE:
		return zone==DrumNote::RIMSHOT ? RIMSHOT : zone==DrumNote::CROSS_STICK ? CROSS_STICK : zone==DrumNote::RIM ? RIM : NORMAL;
	case Trigger::RIDE:
		return zone==DrumNote::BELL ? BELL : zone==DrumNote::EDGE ? EDGE : NORMAL;
	case Trigger::SPLASH:
		return SPLASH;
	case Trigger::CHINA:
		return CHINA;
	default:
		return NORMAL;
	}
}

int DrumSound::getMissing(const Trigger::List& triggers)
{
	int missing = 0;
	for (int type=RIMSHOT; type<WRITTEN_COUNT; ++type) {missing |= 1<<type;}
	std::set<int> usedNotes; // Only the first trigger of a note receives it
	for (const Trigger& trigger : triggers)
	{
		for (size_t i=0; i<trigger.inputNotes.size(); ++i)
		{
			const DrumNote& note = trigger.inputNotes.at(i);
			if (usedNotes.insert(note.midiNote).second && trigger.padType>=0 && trigger.padType<Pad::TYPE_COUNT) // Not a trigger which changes the slot
			{
				missing &= ~(1<<get(trigger.element, note.hitZone));
			}
		}
	}
	return missing;
}

QString DrumSound::getName(Type type, int padType)
{
	switch (type)
	{
	case RIMSHOT:		return tr("Rimshot");
	case CROSS_STICK:	return tr("Cross-stick");
	case BELL:			return tr("Bell");
	case SPLASH:		return tr("Splash");
	case CHINA:			return tr("China");
	case RIM:			return tr("Rim");
	case EDGE:			return tr("Edge");
	default:			return Pad::isCrash(padType) ? tr("Crash") : padType==Pad::RIDE ? tr("Bow") : padType==Pad::SNARE ? tr("Head") : Pad::getName(Pad::Type(padType));
	}
}

QString DrumSound::getPlaceText(Type type, int padType)
{
	return type==CHINA ? tr("on the China") : (type==RIMSHOT || type==CROSS_STICK ? tr("as a %1") : tr("on the %1")).arg(getName(type, padType).toLower());
}

QString DrumSound::getMissingText(Type type)
{
	switch (type)
	{
	case RIMSHOT:		return tr("No rimshot in your triggers: it is counted as a snare.");
	case CROSS_STICK:	return tr("No cross-stick in your triggers: it is counted as a snare.");
	case BELL:			return tr("No bell in your triggers: it is counted as a ride.");
	case SPLASH:		return tr("No splash in your triggers: it is counted as a crash.");
	case CHINA:			return tr("No China in your triggers: it is counted as a crash.");
	default:			return QString();
	}
}
