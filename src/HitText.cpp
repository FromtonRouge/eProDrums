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
#include "HitText.h"
#include "HiHatPedalElement.h"
#include "HiHatPositionCurve.h"
#include "MidiMessage.h"

#include <QtCore/QObject>

QString HitText::getIgnoreReason(int reason)
{
	switch (reason)
	{
	case MidiMessage::IGNORED_BECAUSE_GHOST: return QObject::tr("ghost note");
	case MidiMessage::IGNORED_BECAUSE_FOOT_CANCEL: return QObject::tr("foot splash cancel");
	case MidiMessage::IGNORED_BECAUSE_PEDAL_HIT: return QObject::tr("foot splash cancel after a pedal hit");
	case MidiMessage::IGNORED_BECAUSE_OPEN: return QObject::tr("cancel while open");
	case MidiMessage::IGNORED_BECAUSE_MASK_TIME: return QObject::tr("mask time");
	case MidiMessage::IGNORED_BECAUSE_RETRIG: return QObject::tr("retrig");
	case MidiMessage::IGNORED_BECAUSE_MINIMUM_VELOCITY: return QObject::tr("minimum velocity");
	case MidiMessage::IGNORED: return QObject::tr("note which is not in the drum kit");
	default: return QObject::tr("unknown reason");
	}
}

QString HitText::getHiHat(int hiHatState, int reason)
{
	QString szState;
	switch (hiHatState)
	{
	case HiHatPositionCurve::HHS_OPEN: szState = QObject::tr("open"); break;
	case HiHatPositionCurve::HHS_HALF_OPEN: szState = QObject::tr("half-open"); break;
	default: szState = QObject::tr("closed"); break;
	}

	QString szReason;
	switch (reason)
	{
	case HiHatPedalElement::REASON_SECURED: szReason = QObject::tr("secured position"); break;
	case HiHatPedalElement::REASON_POSITION: szReason = hiHatState==HiHatPositionCurve::HHS_OPEN ? QObject::tr("position") : QObject::tr("under the position threshold"); break;
	case HiHatPedalElement::REASON_POSITION_DELAY: szReason = QObject::tr("position, waiting for the delay"); break;
	case HiHatPedalElement::REASON_SPEED: szReason = QObject::tr("speed"); break;
	case HiHatPedalElement::REASON_ACCELERATION: szReason = QObject::tr("acceleration"); break;
	case HiHatPedalElement::REASON_HALF_OPEN: szReason = QObject::tr("half-open mode"); break;
	case HiHatPedalElement::REASON_ABOVE_HALF_OPEN: szReason = QObject::tr("above the half-open maximum position"); break;
	case HiHatPedalElement::REASON_ACCENT: szReason = QObject::tr("edge accent"); break;
	case HiHatPedalElement::REASON_BOW: szReason = QObject::tr("bow always closed"); break;
	default: szReason = QObject::tr("nothing detected"); break;
	}
	return QObject::tr("%1 (%2)").arg(szState, szReason);
}
