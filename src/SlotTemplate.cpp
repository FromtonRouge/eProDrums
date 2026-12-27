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

#include "SlotTemplate.h"
#include "HiHatPedalElement.h"

#include <QtCore/QObject>

QString SlotTemplate::getName(Type type)
{
	switch (type)
	{
	case ROCK_BAND:		return QObject::tr("Rock Band");
	case YARG_ELITE:	return QObject::tr("YARG Elite");
	default:			return QString();
	}
}

QString SlotTemplate::getDescription(Type type)
{
	switch (type)
	{
	case ROCK_BAND:
		return QObject::tr("Rock Band, or a standard drums chart in YARG.\n"
			"Open hi-hat = Ride, half-open hi-hat = Hi-hat, snare flams = Snare + Tom 1, chameleon crashes");
	case YARG_ELITE:
		return QObject::tr("Elite Drums chart in YARG, with separate notes for the closed and the open hi-hat.\n"
			"Open hi-hat = Open Hi-hat, no half-open mode, no conversion of the flams and of the crashes");
	default:
		return QString();
	}
}

void SlotTemplate::apply(Type type, Slot& rSlot)
{
	if (type!=ROCK_BAND && type!=YARG_ELITE)
	{
		return;
	}

	const Pad::List& pads = rSlot.getPads();
	const bool bRockBand = type==ROCK_BAND;
	for (const Pad::Ptr& pPad : pads)
	{
		const Pad::Type padType = pPad->type->get();
		pPad->isFlamActivated->set(bRockBand && padType==Pad::SNARE);
		pPad->isChameleon->set(bRockBand && (padType==Pad::LEFT_CHAMELEON_CRASH || padType==Pad::RIGHT_CHAMELEON_CRASH));
	}

	HiHatPedalElement& rPedal = *boost::dynamic_pointer_cast<HiHatPedalElement>(pads[Pad::HIHAT_PEDAL]);
	rPedal.securityPosition->set(10);
	rPedal.isBlueDetectionBySpeed->set(true);

	// Rock Band: a hi-hat opened slowly stays yellow, even completely open. Only a quick opening gives the ride.
	rPedal.isHalfOpenModeEnabled->set(bRockBand);
	rPedal.typeHalfOpen->set(Pad::HIHAT);
	rPedal.typeOpen->set(bRockBand?Pad::RIDE:Pad::OPEN_HIHAT);

	// YARG Elite: the real state of the hi-hat, a hi-hat opened slowly is also open.
	rPedal.isBlueDetectionByPosition->set(!bRockBand);
	if (!bRockBand)
	{
		rPedal.controlPosThreshold->set(60);
		rPedal.controlPosDelayTime->set(0);
	}
}
