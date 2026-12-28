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
#include "SlotParameter.h"
#include "HiHatPedalElement.h"
#include "Pad.h"

#include <QtCore/QCoreApplication>
#include <QtCore/QJsonArray>
#include <QtCore/QStringList>

#include <algorithm>
#include <cmath>

namespace
{
	const int MAX_CURVE_POINTS(40);

	QString tr(const char* text) {return QCoreApplication::translate("SlotParameter", text);}

	/// Name of a pad in the keys, for example "left_chameleon_crash"
	QString getPadKey(int type)
	{
		return Pad::DICT_NAMES[type].toLower().replace('-', QString()).replace(' ', '_');
	}
}

SlotParameter::List SlotParameter::getAll(const Slot& slot)
{
	List list;
	const auto addSwitch = [&list](const QString& key, const QString& label, const QString& help, const AnyProperty::Ptr& pProperty)
	{
		list.push_back(SlotParameter{key, label, help, pProperty, SWITCH, 0, 1});
	};
	const auto addNumber = [&list](const QString& key, const QString& label, const QString& help, const AnyProperty::Ptr& pProperty, int minimum, int maximum)
	{
		list.push_back(SlotParameter{key, label, help, pProperty, NUMBER, minimum, maximum});
	};

	const Pad::List& pads = slot.getPads();
	const HiHatPedalElement::Ptr pPedal = pads.size()>size_t(Pad::HIHAT_PEDAL) ? boost::dynamic_pointer_cast<HiHatPedalElement>(pads[Pad::HIHAT_PEDAL]) : HiHatPedalElement::Ptr();
	if (!pPedal)
	{
		return list;
	}
	const HiHatPedalElement& pedal = *pPedal;

	list.push_back(SlotParameter{"hihat.open_becomes", tr("Open becomes"), tr("Pad sent to the game for an open hit"), pedal.typeOpen, PAD, 0, Pad::TYPE_COUNT-1});
	list.push_back(SlotParameter{"hihat.half_open_becomes", tr("Half-open becomes"), tr("Pad sent to the game for a half-open hit, with the half-open mode"), pedal.typeHalfOpen, PAD, 0, Pad::TYPE_COUNT-1});
	addNumber("hihat.secured_position", tr("Secured close position"), tr("Position of the pedal (0 closed, 127 open) under which the hi-hat is always closed. It wins over the detections"), pedal.securityPosition, 0, 127);
	addSwitch("hihat.bow_always_closed", tr("Bow always closed"), tr("The hits on the bow are always closed"), pedal.isBowAlwaysYellow);
	addSwitch("hihat.position.enabled", tr("Open by position"), tr("The hi-hat is open above a position of the pedal"), pedal.isBlueDetectionByPosition);
	addNumber("hihat.position.threshold", tr("Control position"), tr("Open above this position"), pedal.controlPosThreshold, 0, 127);
	addNumber("hihat.position.delay", tr("Delay time (ms)"), tr("Time above the control position before the hi-hat is open"), pedal.controlPosDelayTime, 0, 5000);
	addSwitch("hihat.speed.enabled", tr("Open by speed"), tr("The speed of the pedal opens and closes the hi-hat between the secured position and the control position. It wins over the acceleration"), pedal.isBlueDetectionBySpeed);
	addNumber("hihat.speed.open", tr("Open speed"), tr("Open above this speed, in positions per second"), pedal.openSpeed, 0, 5000);
	addNumber("hihat.speed.close", tr("Close speed"), tr("Closed under this negative speed"), pedal.closeSpeed, -5000, 0);
	addSwitch("hihat.acceleration.enabled", tr("Open by acceleration"), tr("Same thing with the acceleration of the pedal, the speed wins if they disagree"), pedal.isBlueDetectionByAcceleration);
	addNumber("hihat.acceleration.open", tr("Open acceleration"), tr("Open above this acceleration"), pedal.openAcceleration, 0, 50000);
	addNumber("hihat.acceleration.open_delta", tr("Open position delta"), tr("Smallest opening movement"), pedal.openPositionDelta, 0, 127);
	addNumber("hihat.acceleration.close", tr("Close acceleration"), tr("Closed under this negative acceleration"), pedal.closeAcceleration, -50000, 0);
	addNumber("hihat.acceleration.close_delta", tr("Close position delta"), tr("Smallest closing movement, negative"), pedal.closePositionDelta, -127, 0);
	addSwitch("hihat.half_open.enabled", tr("Half-open mode"), tr("For Rock Band: closed notes while the hi-hat is a bit open. Not needed for YARG Elite Drums"), pedal.isHalfOpenModeEnabled);
	addNumber("hihat.half_open.maximum", tr("Maximum position"), tr("Highest position where the half-open mode begins"), pedal.halfOpenMaximumPosition, 0, 127);
	addNumber("hihat.half_open.time", tr("Detection time (ms)"), tr("Time in this zone before the half-open mode"), pedal.halfOpenActivationTime, 0, 5000);
	addSwitch("hihat.half_open.open_above", tr("Open above the maximum"), tr("The hi-hat is open above the maximum position"), pedal.isOpenAboveHalfOpen);
	addSwitch("hihat.accent.enabled", tr("Open on edge accent"), tr("An accent on the edge is an open hit"), pedal.isBlueDetectionByAccent);
	addSwitch("hihat.pedal_speed_cancel.enabled", tr("Cancel from the pedal speed"), tr("Removes the weak hits when the pedal closes quickly (foot splash)"), pedal.isFootCancel);
	addNumber("hihat.pedal_speed_cancel.speed", tr("Control speed"), tr("Closing speed which begins the removal, negative"), pedal.footCancelClosingSpeed, HiHatPedalElement::MIN_FOOT_SPEED, 0);
	addNumber("hihat.pedal_speed_cancel.maximum", tr("Maximum position"), tr("Position under which the removal can begin"), pedal.footCancelPos, 0, 127);
	addNumber("hihat.pedal_speed_cancel.delta", tr("Control position delta"), tr("Smallest closing movement"), pedal.footCancelPosDiff, 0, 127);
	addNumber("hihat.pedal_speed_cancel.time", tr("Mask time (ms)"), tr("Length of the removal"), pedal.footCancelMaskTime, 0, 200);
	addNumber("hihat.pedal_speed_cancel.velocity", tr("Velocity to ignore"), tr("The hi-hat hits under this velocity are removed"), pedal.footCancelVelocity, 0, 127);
	addSwitch("hihat.pedal_hit_cancel.enabled", tr("Cancel after a pedal hit"), tr("Removes the weak hits just after a hit of the pedal"), pedal.isFootCancelAfterPedalHit);
	addNumber("hihat.pedal_hit_cancel.time", tr("Mask time (ms)"), tr("Length of the removal"), pedal.footCancelAfterPedalHitMaskTime, 0, 200);
	addNumber("hihat.pedal_hit_cancel.velocity", tr("Velocity to ignore"), tr("The hi-hat hits under this velocity are removed"), pedal.footCancelAfterPedalHitVelocity, 0, 127);
	addSwitch("hihat.open_cancel.enabled", tr("Cancel while open"), tr("Removes the weak hits while the pedal is high"), pedal.isCancelHitWhileOpen);
	addNumber("hihat.open_cancel.position", tr("Control position"), tr("Position above which the weak hits are removed"), pedal.cancelOpenHitThreshold, 0, 127);
	addNumber("hihat.open_cancel.velocity", tr("Velocity"), tr("The hi-hat hits under this velocity are removed"), pedal.cancelOpenHitVelocity, 0, 127);

	for (const Pad::Ptr& pPad : pads)
	{
		const int type = pPad->type->get();
		const QString key = getPadKey(type)+'.';
		const QString name = pPad->getName()+": ";
		addNumber(key+"ghost_velocity", name+tr("ghost notes"), tr("The hits up to this velocity are removed, 0 to keep them all"), pPad->ghostVelocityLimit, 0, 127);
		if (type!=Pad::HIHAT_PEDAL)
		{
			addSwitch(key+"flam.enabled", name+tr("flams"), tr("The second hit of a flam is sent as another pad"), pPad->isFlamActivated);
			list.push_back(SlotParameter{key+"flam.second_hit_becomes", name+tr("second hit becomes"), tr("Pad sent for the second hit of a flam"), pPad->typeFlam, PAD, 0, Pad::TYPE_COUNT-1});
			list.push_back(SlotParameter{key+"flam.curve", name+tr("flam detection"), tr("x: time between the two hits in ms, y: the second hit must be at least y times as strong as the first one. A second hit at 127, the maximum, is always strong enough"), pPad->funcFlams, CURVE, 0, 150});
			addNumber(key+"flam.cancel_in_roll", name+tr("cancel in a roll (ms)"), tr("No flam if the previous hit is nearer than this time"), pPad->flamCancelDuringRoll, 0, 250);
		}
		if (Pad::isCrash(type))
		{
			addSwitch(key+"chameleon.enabled", name+tr("chameleon"), tr("The crash is sent as another pad if a chosen pad is hit at the same time"), pPad->isChameleon);
			list.push_back(SlotParameter{key+"chameleon.becomes", name+tr("becomes"), tr("Pad sent instead of the crash"), pPad->typeChameleon, PAD, 0, Pad::TYPE_COUNT-1});
			addNumber(key+"chameleon.time", name+tr("time window (ms)"), tr("Longest time between the two hits"), pPad->chameleonTimeWindow, 0, 100);
			for (const auto& trigger : pPad->chameleonTriggers)
			{
				addSwitch(key+"chameleon.with_"+getPadKey(trigger.first), name+tr("with %1").arg(Pad::DICT_NAMES[trigger.first]), tr("The crash is converted if this pad is hit at the same time"), trigger.second);
			}
		}
	}
	return list;
}

const SlotParameter* SlotParameter::find(const List& parameters, const QString& key)
{
	const List::const_iterator it = std::find_if(parameters.begin(), parameters.end(), [&key](const SlotParameter& parameter) {return parameter.key==key;});
	return it==parameters.end() ? nullptr : &*it;
}

QJsonValue SlotParameter::getValue() const
{
	const AnyProperty::Value& value = pProperty->getValue();
	switch (type)
	{
	case SWITCH:
		return boost::any_cast<bool>(value);
	case NUMBER:
		return boost::any_cast<int>(value);
	case PAD:
		return Pad::DICT_NAMES[boost::any_cast<int>(value)];
	case CURVE:
		break;
	}
	QJsonArray points;
	for (const QPointF& point : boost::any_cast<QPolygonF>(value))
	{
		points.append(QJsonArray({std::round(point.x()*1000)/1000, std::round(point.y()*1000)/1000}));
	}
	return points;
}

QString SlotParameter::getText(const QJsonValue& value) const
{
	switch (type)
	{
	case SWITCH:
		return value.toBool() ? tr("on") : tr("off");
	case NUMBER:
		return QString::number(value.toInt());
	case PAD:
		return value.toString();
	case CURVE:
		break;
	}
	QStringList points;
	for (const QJsonValue& point : value.toArray())
	{
		points << QString("(%1, %2)").arg(point[0].toDouble()).arg(point[1].toDouble());
	}
	return points.join(' ');
}

QString SlotParameter::convert(const QJsonValue& value, AnyProperty::Value& rResult) const
{
	switch (type)
	{
	case SWITCH:
		if (!value.isBool())
		{
			return tr("%1 must be true or false.").arg(key);
		}
		rResult = value.toBool();
		return QString();
	case NUMBER:
		{
			const double number = value.toDouble(minimum-1);
			if (!value.isDouble() || number!=std::floor(number) || number<minimum || number>maximum)
			{
				return tr("%1 must be a whole number from %2 to %3.").arg(key).arg(minimum).arg(maximum);
			}
			rResult = int(number);
			return QString();
		}
	case PAD:
		{
			for (const auto& name : Pad::DICT_NAMES)
			{
				if (name.first!=Pad::HIHAT_PEDAL && name.second.compare(value.toString(), Qt::CaseInsensitive)==0)
				{
					rResult = int(name.first);
					return QString();
				}
			}
			return tr("%1 must be the name of a pad, for example \"Ride\".").arg(key);
		}
	case CURVE:
		break;
	}

	QPolygonF curve;
	const QJsonArray& points = value.toArray();
	bool bRight = points.size()>=2 && points.size()%2==0 && points.size()<=MAX_CURVE_POINTS;
	for (const QJsonValue& point : points)
	{
		const double x = point[0].toDouble(-1);
		const double y = point[1].toDouble(-1);
		bRight = bRight && x>=minimum && x<=maximum && y>=0 && y<=2 && (curve.isEmpty() || x>=curve.last().x());
		curve << QPointF(x, y);
	}
	for (int i=0; bRight && i<curve.size(); i+=2)
	{
		bRight = curve[i+1].x()>curve[i].x();
	}
	if (!bRight)
	{
		return tr("%1 must be a list of lines, two points for each one, for example [[0, 1], [45, 1], [45, 1.15], [80, 1.2]]: x from 0 to 150, y from 0 to 2.").arg(key);
	}
	rResult = curve;
	return QString();
}
