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

#include "Pad.h"
#include "LinearFunction.h"
#include <boost/assign.hpp>
#include <QtCore/QObject>
#include <map>

std::map<int, QString> Pad::DICT_NAMES = boost::assign::map_list_of
	(SNARE, "Snare")
	(HIHAT, "Hi-hat")
	(HIHAT_PEDAL, "Hi-hat pedal")
	(TOM1, "Tom 1")
	(TOM2, "Tom 2")
	(TOM3, "Tom 3")
	(LEFT_CHAMELEON_CRASH, "Left Chameleon Crash")
	(LEFT_CRASH, "Left Crash")
	(RIGHT_CRASH, "Right Crash")
	(RIGHT_CHAMELEON_CRASH, "Right Chameleon Crash")
	(RIDE, "Ride")
	(BASS_DRUM, "Bass Drum")
	(OPEN_HIHAT, "Open Hi-hat")
	(SIZZLE_HIHAT, "Sizzle Hi-hat");

std::map<int, QString> Pad::DICT_COLORS = boost::assign::map_list_of
	(SNARE, "#FF6060")
	(HIHAT, "#FFFD70")
	(HIHAT_PEDAL, "#FFFFFF")
	(TOM1, "#FFFD70")
	(TOM2, "#70A5FF")
	(TOM3, "#86FF70")
	(LEFT_CHAMELEON_CRASH, "#B070FF")
	(LEFT_CRASH, "#B070FF")
	(RIGHT_CRASH, "#86FF70")
	(RIGHT_CHAMELEON_CRASH, "#86FF70")
	(RIDE, "#70A5FF")
	(BASS_DRUM, "#FCCB42")
	(OPEN_HIHAT, "#70F0FF")
	(SIZZLE_HIHAT, "#FFFDC0");

Pad::Pad(Type t, int defaultMidiNote)
	: type(new Property<Type>(t))
	, color(new Property<QString>(DICT_COLORS[t]))
	, defaultOutputNote(new Property<int>(defaultMidiNote))
	, typeFlam(new Property<int>(t))
	, ghostVelocityLimit(new Property<int>(0))
	, isFlamActivated(new Property<bool>(false))
	, flamCancelDuringRoll(new Property<int>(100))
{

	QPolygonF points;
	points.push_back(QPointF(0, 1.0));
	points.push_back(QPointF(45, 1.0));
	points.push_back(QPointF(45, 1.15));
	points.push_back(QPointF(80, 1.20));
	funcFlams.reset(new Property<QPolygonF>(points));

	resetChameleon();
}

Pad::Pad(const Pad& rOther)
{
	this->operator=(rOther);
}

Pad& Pad::operator=(const Pad& rOther)
{
	Mutex::scoped_lock lock(_mutex);
	if (this!=&rOther)
	{
		_drumNotes = rOther._drumNotes;

		type = rOther.type->clone();
		color = rOther.color->clone();
		defaultOutputNote = rOther.defaultOutputNote->clone();
		typeFlam = rOther.typeFlam->clone();
		ghostVelocityLimit = rOther.ghostVelocityLimit->clone();
		isFlamActivated = rOther.isFlamActivated->clone();
		funcFlams = rOther.funcFlams->clone();
		flamCancelDuringRoll = rOther.flamCancelDuringRoll->clone();

		isChameleon = rOther.isChameleon->clone();
		typeChameleon = rOther.typeChameleon->clone();
		chameleonTimeWindow = rOther.chameleonTimeWindow->clone();
		chameleonTriggers.clear();
		ChameleonTriggers::const_iterator it = rOther.chameleonTriggers.begin();
		while (it!=rOther.chameleonTriggers.end())
		{
			chameleonTriggers[it->first] = it->second->clone();
			++it;
		}
	}
	return *this;
}

QString Pad::getName(Type t)
{
	switch (t)
	{
	case NEXT_SLOT:		return QObject::tr("Next slot");
	case PREVIOUS_SLOT:	return QObject::tr("Previous slot");
	default:			return DICT_NAMES[t];
	}
}

QString Pad::getDefaultColor(Type t)
{
	return isSlotChange(t)?QString("#A0A0A0"):DICT_COLORS[t];
}

QString Pad::getDescription(Type t)
{
	switch (t)
	{
	case SNARE:
		return QObject::tr(
			"The snare drum, the main drum in front of you.");
	case HIHAT:
		return QObject::tr(
			"The pair of cymbals opened and closed with a foot pedal.\n\n"
			"Assign here all the notes of your hi-hat cymbal, open or closed: eProDrums uses the position of the pedal to know if a hit is closed, half-open or open.");
	case HIHAT_PEDAL:
		return QObject::tr(
			"The sound made by the hi-hat when it is closed with the foot, without the sticks.\n\n"
			"Assign here the note sent when you press the pedal. The position of the pedal is not a note, it is read from [Hi-Hat control CC#].");
	case TOM1:
		return QObject::tr(
			"The high tom, the smallest one.");
	case TOM2:
		return QObject::tr(
			"The middle tom.");
	case TOM3:
		return QObject::tr(
			"The floor tom, the largest and lowest one.");
	case LEFT_CHAMELEON_CRASH:
		return QObject::tr(
			"A left crash that can change color, like a chameleon. Hit alone, it is a normal crash. Hit at the same time as another pad (right crash, ride...), it is converted to the hi-hat by default.\n\n"
			"Useful in Rock Band: two crashes hit together are written yellow + green, but without the conversion both of yours can be green.\n\n"
			"Assign your left crash here if you want this conversion, otherwise use Left Crash. See [Chameleon conversion] in Pad Settings.");
	case LEFT_CRASH:
		return QObject::tr(
			"The crash cymbal on your left, a loud cymbal used for accents.\n\n"
			"Assign your left crash here if it must always stay the same, otherwise use Left Chameleon Crash.");
	case RIGHT_CRASH:
		return QObject::tr(
			"The crash cymbal on your right, a loud cymbal used for accents.\n\n"
			"Assign your right crash here if it must always stay the same, otherwise use Right Chameleon Crash.");
	case RIGHT_CHAMELEON_CRASH:
		return QObject::tr(
			"A right crash that can change color, like a chameleon. Hit alone, it is a normal crash. Hit at the same time as another pad (right crash, ride...), it is converted to the left crash by default.\n\n"
			"Assign your right crash here if you want this conversion, otherwise use Right Crash. See [Chameleon conversion] in Pad Settings.");
	case RIDE:
		return QObject::tr(
			"The large cymbal used to keep the rhythm.\n\n"
			"By default an open hi-hat is also converted to this pad, as expected by Rock Band.");
	case BASS_DRUM:
		return QObject::tr(
			"The big drum played with the foot, also called kick.");
	case OPEN_HIHAT:
		return QObject::tr(
			"The hi-hat hit with the pedal up: the cymbals are apart and ring freely.\n\n"
			"This is not a pad to hit, leave its input notes empty. Your hi-hat hits are converted to it if [Open hi-hat becomes] is set to Open Hi-hat in Pad Settings.\n\n"
			"Used by YARG Elite Drums. Keep Ride for Rock Band.");
	case SIZZLE_HIHAT:
		return QObject::tr(
			"The hi-hat hit half-open: the cymbals barely touch each other and sizzle.\n\n"
			"This is not a pad to hit, leave its input notes empty. Your hi-hat hits are converted to it if [Half-open hi-hat becomes] is set to Sizzle Hi-hat in Pad Settings.\n\n"
			"YARG Elite Drums accepts it, but its charts only have open and closed notes: usually you don't need it. Keep Hi-hat for Rock Band.");
	case NEXT_SLOT:
	case PREVIOUS_SLOT:
		return QObject::tr(
			"Not a pad: a hit selects another slot in eProDrums, without leaving the game. Nothing is sent to the game.\n\n"
			"Use an element that you never hit while you play, for example the rim of a tom if it has its own note.");
	default:
		return QString();
	}
}

Pad::Type Pad::fromOldType(int oldType)
{
	static const Type types[] = {SNARE, HIHAT, HIHAT_PEDAL, TOM1, TOM2, TOM3, LEFT_CHAMELEON_CRASH, RIGHT_CRASH, UNKNOWN, RIDE, BASS_DRUM, LEFT_CRASH, RIGHT_CHAMELEON_CRASH};
	return oldType>=0 && oldType<int(sizeof(types)/sizeof(types[0]))?types[oldType]:UNKNOWN;
}

/**
 * The pads which were converted to the alternate crash are now converted to the hi-hat, it was the same color.
 */
void Pad::convertOldTypes()
{
	type->set(fromOldType(type->get()));

	const Type flam = fromOldType(typeFlam->get());
	typeFlam->set(flam==UNKNOWN?HIHAT:flam);

	const Type chameleon = fromOldType(typeChameleon->get());
	typeChameleon->set(chameleon==UNKNOWN?HIHAT:chameleon);

	ChameleonTriggers triggers;
	for (const ChameleonTriggers::value_type& v : chameleonTriggers)
	{
		const Type trigger = fromOldType(v.first);
		if (trigger!=UNKNOWN)
		{
			triggers[trigger] = v.second;
		}
	}
	chameleonTriggers.swap(triggers);
	addMissingChameleonTriggers();
}

Pad::~Pad()
{
}

QString Pad::getName() const
{
	Mutex::scoped_lock lock(_mutex);
	return DICT_NAMES[type->get()];
}

void Pad::setInputNotes(const DrumNotes& notes)
{
	Mutex::scoped_lock lock(_mutex);
	_drumNotes = notes;
}

bool Pad::isA(int midiNote) const
{
	Mutex::scoped_lock lock(_mutex);
	return _drumNotes.findMidiNote(midiNote)!=_drumNotes.endMidiNote();
}

bool Pad::isA(int midiNote, DrumNote::HitZone hitZone) const
{
	Mutex::scoped_lock lock(_mutex);
	DrumNotes::IteratorMidiNote it = _drumNotes.findMidiNote(midiNote);
	return it!=_drumNotes.endMidiNote() && (it->hitZone == hitZone);
}

void Pad::applyFlamAndGhost(const List& drumKit, const MidiMessage::DictHistory& lastMsgSent, MidiMessage* pCurrent, MidiMessage* pNext, MidiMessage::List& rResult)
{
	Mutex::scoped_lock lock(_mutex);

	rResult.clear();

	// Hits history for this element
	const MidiMessage::History& history = lastMsgSent[type->get()];

	const boost::shared_ptr<Pad>& pFlamElement = drumKit[typeFlam->get()];

	// Note: In buffer case, pNext != NULL, NULL otherwise
	if (pCurrent->getValue() <= ghostVelocityLimit->get())
	{
		bool bDoGhostNoteTest = true;
		if (isFlamActivated->get())
		{
			// If the next hit is not a ghost note
			if (pNext && pNext->getValue() > ghostVelocityLimit->get())
			{
				if (history.empty() || isFlamAllowed(history[0], *pCurrent))
				{
					float y = 0.f;
					int timeDiff = pCurrent->getAbsTimeDiff(*pNext);
					int nextValue = pNext->getValue();
					if (LinearFunction::apply(funcFlams->get(), timeDiff, y) && (nextValue==127 || nextValue >= int(pCurrent->getValue()*y)))
					{
						pNext->changeNoteTo(pFlamElement.get());
						bDoGhostNoteTest = false;
					}
				}
			}
		}
		
		if (bDoGhostNoteTest)
		{
			pCurrent->ignore(MidiMessage::IGNORED_BECAUSE_GHOST);
		}
	}
	else if (isFlamActivated->get())
	{
		// If the next hit is not a ghost note
		if (pNext && pNext->getValue() > ghostVelocityLimit->get())
		{
			if (history.empty() || isFlamAllowed(history[0], *pCurrent))
			{
				float y = 0.f;
				int timeDiff = pCurrent->getAbsTimeDiff(*pNext);
				int nextValue = pNext->getValue();
				if (LinearFunction::apply(funcFlams->get(), timeDiff, y) && (nextValue==127 || nextValue >= int(pCurrent->getValue()*y)))
				{
					pNext->changeNoteTo(pFlamElement.get());
				}
			}
		}
		else if (!history.empty())
		{
			// No buffer code
			// Get the last hit
			const MidiMessage& rLast = history.front();
			if (!rLast.isAlreadyModified())
			{
				if (history.size()<2 || isFlamAllowed(history[1], history[0]))
				{
					float y = 0.f;
					int timeDiff = rLast.getAbsTimeDiff(*pCurrent);
					int currentValue = pCurrent->getValue();
					if (LinearFunction::apply(funcFlams->get(), timeDiff, y) && (currentValue==127 || currentValue >= int(rLast.getValue()*y)))
					{
						pCurrent->changeNoteTo(pFlamElement.get());
						if (rLast.getIgnoreReason()==MidiMessage::IGNORED_BECAUSE_GHOST)
						{
							// If the previous hit was a ghost note, we send it for the flam here
							rResult.push_back(rLast);
						}
					}
				}
			}
		}
	}
}

bool Pad::isChameleonWith(int padType) const
{
	Mutex::scoped_lock lock(_mutex);
	ChameleonTriggers::const_iterator it = chameleonTriggers.find(padType);
	return it!=chameleonTriggers.end() && isChameleon->get() && it->second->get();
}

void Pad::resetChameleon()
{
	const int currentType = type->get();
	isChameleon.reset(new Property<bool>(currentType==LEFT_CHAMELEON_CRASH || currentType==RIGHT_CHAMELEON_CRASH));
	typeChameleon.reset(new Property<int>(currentType==RIGHT_CHAMELEON_CRASH?LEFT_CRASH:HIHAT));
	chameleonTimeWindow.reset(new Property<int>(35));

	chameleonTriggers.clear();
	addMissingChameleonTriggers();
}

void Pad::addMissingChameleonTriggers()
{
	const int currentType = type->get();
	if (isCrash(currentType))
	{
		const Type triggers[] = {SNARE, TOM2, TOM3, LEFT_CHAMELEON_CRASH, LEFT_CRASH, RIGHT_CRASH, RIGHT_CHAMELEON_CRASH, RIDE};
		for (size_t i=0; i<sizeof(triggers)/sizeof(triggers[0]); ++i)
		{
			const Type trigger = triggers[i];
			if (trigger!=currentType && chameleonTriggers.find(trigger)==chameleonTriggers.end())
			{
				const bool bEnabled = trigger==RIGHT_CRASH || trigger==RIDE || trigger==TOM2 || trigger==TOM3;
				chameleonTriggers[trigger].reset(new Property<bool>(bEnabled));
			}
		}
	}
}

bool Pad::isFlamAllowed(const MidiMessage& beforeFlamHit, const MidiMessage& flamHit) const
{
	Mutex::scoped_lock lock(_mutex);
	return !beforeFlamHit.isInTimeWindow(flamHit, flamCancelDuringRoll->get());
}
