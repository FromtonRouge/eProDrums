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
#include "HitSearch.h"
#include "HiHatPedalElement.h"
#include "HiHatPositionCurve.h"
#include "HitText.h"
#include "MidiMessage.h"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <numeric>

/**
 * The searches about the hi-hat. They never look at the trigger of the search: all the hits of the hi-hat are used.
 */
namespace
{
	const int ALONE_NEIGHBOURS(2);		// Hits in the other state, before and after
	const int ALONE_TIME(2000);			// ms, from one hit to the next one
	const double PATTERN_TOLERANCE(0.04);	// Same distance between three results: the drummer plays it on purpose

	// Around a hit of the pedal
	const int PEDAL_BEFORE(250);		// ms
	const int PEDAL_AFTER(80);			// ms, the position can arrive after the hit
	const int PEDAL_MOVEMENT(20);		// The foot goes down at least this much
	const int PEDAL_CLOSED(30);			// The pedal goes at least under this position
	const int PEDAL_DOUBLE(100);		// ms, no foot is so fast

	// Regular hits
	const int SAME_HIT(50);				// ms, two zones of the cymbal, or a double hit
	const int MIN_INTERVAL(60);			// ms
	const int MAX_INTERVAL(700);		// ms
	const double INTERVAL_TOLERANCE(0.2);
	const double HOLE_TOLERANCE(0.35);	// To search something else in the hole
	const int HOLE_SIDE(4);				// Regular intervals before and after the hole
	const int MIN_HANDS(8);				// Hits of a run
	const int HANDS_INTERVALS(4);		// The next hit of a run is compared with the last ones: the two hands are not perfectly regular
	const int SHOWN_HANDS(16);			// The graph displays the beginning of a long run
	const double MIN_ALTERNATE(0.75);	// Part of the hits which are weaker, or stronger, than the ones around

	bool isHiHat(int padType) {return padType==Pad::HIHAT || padType==Pad::OPEN_HIHAT || padType==Pad::SIZZLE_HIHAT;}

	bool isOtherCymbal(int padType)
	{
		return padType==Pad::LEFT_CHAMELEON_CRASH || padType==Pad::LEFT_CRASH || padType==Pad::RIGHT_CRASH || padType==Pad::RIGHT_CHAMELEON_CRASH || padType==Pad::RIDE;
	}

	int getState(const SessionReplay::Hit& hit)
	{
		if (hit.padType!=Pad::HIHAT) // The drum kit has a note for it
		{
			return hit.padType==Pad::OPEN_HIHAT ? HiHatPositionCurve::HHS_OPEN : HiHatPositionCurve::HHS_HALF_OPEN;
		}
		return hit.hiHatState==HiHatPositionCurve::HHS_OPEN || hit.hiHatState==HiHatPositionCurve::HHS_HALF_OPEN ? hit.hiHatState : int(HiHatPositionCurve::HHS_CLOSED);
	}

	QString getStateText(const SessionReplay::Hit& hit)
	{
		if (hit.padType!=Pad::HIHAT)
		{
			return hit.padType==Pad::OPEN_HIHAT ? HitSearch::tr("open") : HitSearch::tr("half-open");
		}
		return HitText::getHiHat(hit.hiHatState, hit.hiHatReason);
	}

	bool isNearly(double value, double reference, double tolerance) {return std::abs(value-reference)<=tolerance*reference;}

	/// What comes back at the same interval is a part of the rhythm
	void removePatterns(HitSearch::Items& rItems)
	{
		std::vector<bool> pattern(rItems.size(), false);
		for (size_t i=2; i<rItems.size(); ++i)
		{
			if (isNearly(rItems[i].begin-rItems[i-1].begin, rItems[i-1].begin-rItems[i-2].begin, PATTERN_TOLERANCE))
			{
				pattern[i-2] = pattern[i-1] = pattern[i] = true;
			}
		}
		HitSearch::Items items;
		for (size_t i=0; i<rItems.size(); ++i)
		{
			if (!pattern[i])
			{
				items.push_back(rItems[i]);
			}
		}
		rItems.swap(items);
	}

	int getMedian(std::vector<int> values)
	{
		std::nth_element(values.begin(), values.begin()+values.size()/2, values.end());
		return values[values.size()/2];
	}
}

QString HitSearch::getProblem(int kind, const DrumKitMidiMap& kit)
{
	const Trigger::List& triggers = kit.getTriggers();
	const auto has = [&triggers](const std::function<bool(int)>& isPad)
	{
		return std::any_of(triggers.begin(), triggers.end(), [&isPad](const Trigger& trigger) {return isPad(trigger.padType) && trigger.inputNotes.size()>0;});
	};
	if (!isHiHatKind(kind))
	{
		return QString();
	}
	if (kind==FALSE_PEDAL)
	{
		return has([](int type) {return type==Pad::HIHAT_PEDAL;}) ? QString() : tr("The pedal of the hi-hat sends no hit in this drum kit: see the tab Triggers.");
	}
	if (!has(isHiHat))
	{
		return tr("This drum kit has no hi-hat: see the tab Triggers.");
	}
	if (kind==OPEN_CLOSED && !kit.hasHiHatControl() && !has([](int type) {return type==Pad::OPEN_HIHAT || type==Pad::SIZZLE_HIHAT;}))
	{
		return tr("This drum kit does not send the position of the hi-hat pedal: its hi-hat is always closed.");
	}
	return QString();
}

void HitSearch::loadHiHat(const Slot& slot, const std::vector<QPoint>& pedal)
{
	_pedal = pedal;
	for (int i=0; i<int(_hits.size()); ++i)
	{
		if (isHiHat(_hits[i].padType))
		{
			_hiHat.push_back(i);
		}
	}

	// The positions which decide. Under the secured position the hi-hat is always closed, above it a movement is enough to open it
	const HiHatPedalElement::Ptr& pPedal = boost::dynamic_pointer_cast<HiHatPedalElement>(slot.getPads()[Pad::HIHAT_PEDAL]);
	const bool bMovement = pPedal->isBlueDetectionBySpeed->get() || pPedal->isBlueDetectionByAcceleration->get() || pPedal->isBlueDetectionByAccent->get();
	const int secured = pPedal->securityPosition->get();
	const int threshold = pPedal->controlPosThreshold->get();
	if (pPedal->isBlueDetectionByPosition->get())
	{
		_limits.push_back(Limit{std::max(secured, threshold), threshold<=secured});
	}
	if (pPedal->isHalfOpenModeEnabled->get())
	{
		_limits.push_back(Limit{pPedal->halfOpenMaximumPosition->get(), false});
	}
	if (bMovement || pPedal->isHalfOpenModeEnabled->get())
	{
		_limits.push_back(Limit{secured, true});
	}
}

QString HitSearch::getSessionProblem(const Query& query) const
{
	const bool bPosition = query.kind==OPEN_CLOSED && std::none_of(_hiHat.begin(), _hiHat.end(), [this](int hit) {return _hits[hit].padType!=Pad::HIHAT;});
	if (_pedal.empty() && (bPosition || (query.kind==OPEN_CLOSED && query.hiHat==NEAR_LIMIT)))
	{
		return tr("The position of the hi-hat pedal was not received in this session.");
	}
	if (query.kind==OPEN_CLOSED && query.hiHat==NEAR_LIMIT && _limits.empty())
	{
		return tr("Nothing opens the hi-hat with the current settings: see the tab Hi-Hat.");
	}
	return QString();
}

void HitSearch::findOpenClosed(const Query& query, int begin, int end, Items& rItems) const
{
	std::vector<int> hits;
	std::copy_if(_hiHat.begin(), _hiHat.end(), std::back_inserter(hits), [this](int hit) {return isKept(hit);});
	const auto isAlone = [&](int rank)
	{
		const int state = getState(_hits[hits[rank]]);
		const int other = rank>0 ? getState(_hits[hits[rank-1]]) : state;
		if (other==state || rank<ALONE_NEIGHBOURS || rank+ALONE_NEIGHBOURS>=int(hits.size()))
		{
			return false;
		}
		for (int i=rank-ALONE_NEIGHBOURS; i<=rank+ALONE_NEIGHBOURS; ++i)
		{
			if ((i!=rank && getState(_hits[hits[i]])!=other) || (i>rank-ALONE_NEIGHBOURS && _hits[hits[i]].time-_hits[hits[i-1]].time>ALONE_TIME))
			{
				return false;
			}
		}
		return true;
	};
	for (int rank=0; rank<int(hits.size()); ++rank)
	{
		const SessionReplay::Hit& hit = _hits[hits[rank]];
		const int state = getState(hit);
		QStringList parts(getStateText(hit));
		const Limit* pNearest = nullptr;
		switch (query.hiHat)
		{
		case OPEN_HITS: if (state!=HiHatPositionCurve::HHS_OPEN) {continue;} break;
		case HALF_OPEN_HITS: if (state!=HiHatPositionCurve::HHS_HALF_OPEN) {continue;} break;
		case CLOSED_HITS: if (state!=HiHatPositionCurve::HHS_CLOSED) {continue;} break;
		case ONE_AMONG_OTHERS: if (!isAlone(rank)) {continue;} break;
		case NEAR_LIMIT:
			for (const Limit& limit : _limits)
			{
				const int distance = hit.pedal-limit.position;
				if (hit.padType==Pad::HIHAT && hit.pedal>=0 && std::abs(distance)<query.difference && !(limit.bOnlyAbove && distance<=0) && (!pNearest || std::abs(distance)<std::abs(hit.pedal-pNearest->position)))
				{
					pNearest = &limit;
				}
			}
			if (!pNearest)
			{
				continue;
			}
			break;
		default: break;
		}
		if (pNearest)
		{
			parts << tr("pedal at %1 for a limit at %2").arg(hit.pedal).arg(pNearest->position);
		}
		else if (hit.pedal>=0)
		{
			parts << tr("pedal at %1").arg(hit.pedal);
		}
		parts << tr("velocity %1").arg(hit.velocity);
		Item item = createItem(std::vector<int>(1, hits[rank]));
		item.text = parts.join(", ");
		item.text = item.text.left(1).toUpper()+item.text.mid(1);
		rItems.push_back(item);
	}
	if (query.hiHat==ONE_AMONG_OTHERS)
	{
		removePatterns(rItems); // An open hit at the end of each bar, for example
	}
	rItems.erase(std::remove_if(rItems.begin(), rItems.end(), [&](const Item& item)
	{
		const int velocity = item.hits[0].velocity;
		return item.begin<begin || item.begin>end || velocity<query.minimumVelocity || velocity>query.maximumVelocity;
	}), rItems.end());
}

void HitSearch::findFalsePedal(const Query& query, int begin, int end, Items& rItems) const
{
	int previous = -1;
	for (int i=0; i<int(_hits.size()); ++i)
	{
		const SessionReplay::Hit& hit = _hits[i];
		if (!isKept(i) || hit.padType!=Pad::HIHAT_PEDAL)
		{
			continue;
		}
		const int before = previous<0 ? -1 : hit.time-_hits[previous].time;
		previous = i;
		if (hit.time<begin || hit.time>end || hit.velocity<query.minimumVelocity || hit.velocity>query.maximumVelocity)
		{
			continue;
		}

		// From the position before the movement
		const auto isBefore = [](const QPoint& point, int time) {return point.x()<time;};
		auto it = std::lower_bound(_pedal.begin(), _pedal.end(), hit.time-PEDAL_BEFORE, isBefore);
		it = it==_pedal.begin() ? it : it-1;
		const bool bKnown = it!=_pedal.end() && it->x()<=hit.time;
		int top = bKnown ? it->y() : 0;
		int drop = 0;
		int lowest = top;
		for (; it!=_pedal.end() && it->x()<=hit.time+PEDAL_AFTER; ++it)
		{
			lowest = it->y()>top ? it->y() : std::min(lowest, it->y()); // Since the highest position
			top = std::max(top, it->y());
			drop = std::max(drop, top-it->y());
		}

		QString text;
		if (bKnown && drop<PEDAL_MOVEMENT)
		{
			text = tr("The pedal does not go down, it stays at %1").arg(top);
		}
		else if (bKnown && lowest>PEDAL_CLOSED)
		{
			text = tr("The pedal stays open, at %1").arg(lowest);
		}
		else if (before>=0 && before<PEDAL_DOUBLE)
		{
			text = before==0 ? tr("Same time as the previous one") : tr("%1 ms after the previous one").arg(before);
		}
		else
		{
			continue;
		}
		Item item = createItem(std::vector<int>(1, i));
		item.text = QString("%1, %2").arg(text, tr("velocity %1").arg(hit.velocity));
		rItems.push_back(item);
	}
}

/// @return The hits of the hi-hat, without the double ones
std::vector<int> HitSearch::getRegularHits() const
{
	std::vector<int> hits;
	for (int hit : _hiHat)
	{
		if (isKept(hit) && (hits.empty() || _hits[hit].time-_hits[hits.back()].time>=SAME_HIT))
		{
			hits.push_back(hit);
		}
	}
	return hits;
}

void HitSearch::findHoles(const Query&, int begin, int end, Items& rItems) const
{
	const std::vector<int>& hits = getRegularHits();
	for (int i=HOLE_SIDE; i+1+HOLE_SIDE<int(hits.size()); ++i)
	{
		const int before = _hits[hits[i]].time;
		const int gap = _hits[hits[i+1]].time-before;
		const double interval = double(before-_hits[hits[i-HOLE_SIDE]].time)/HOLE_SIDE;
		bool bHole = interval>=MIN_INTERVAL && interval<=MAX_INTERVAL && isNearly(gap/2., interval, INTERVAL_TOLERANCE);
		for (int j=0; j<HOLE_SIDE && bHole; ++j)
		{
			bHole = isNearly(_hits[hits[i-j]].time-_hits[hits[i-j-1]].time, interval, INTERVAL_TOLERANCE) && isNearly(_hits[hits[i+j+2]].time-_hits[hits[i+j+1]].time, interval, INTERVAL_TOLERANCE);
		}
		if (!bHole)
		{
			continue;
		}

		// What is played there instead of the hi-hat
		const double expected = before+gap/2.;
		QString detail;
		for (int hit=hits[i]+1; hit<hits[i+1] && bHole; ++hit)
		{
			if (std::abs(_hits[hit].time-expected)>HOLE_TOLERANCE*interval)
			{
				continue;
			}
			bHole = !(isKept(hit) && isOtherCymbal(_hits[hit].padType));
			if (!isKept(hit) && isHiHat(_hits[hit].padType))
			{
				detail = ", "+tr("the hit is removed: %1").arg(HitText::getIgnoreReason(_hits[hit].ignoreReason));
			}
		}
		if (!bHole)
		{
			continue;
		}
		Item item = createItem({hits[i], hits[i+1]});
		item.text = tr("Nothing for %1 ms, instead of a hit every %2 ms").arg(gap).arg(int(std::lround(interval)))+detail;
		rItems.push_back(item);
	}
	removePatterns(rItems);
	rItems.erase(std::remove_if(rItems.begin(), rItems.end(), [begin, end](const Item& item) {return item.begin<begin || item.end>end;}), rItems.end());
}

/**
 * Nothing says which hand has played: they are expected to alternate. One hand which accents one hit in two gives the same thing.
 */
void HitSearch::findHands(const Query& query, int begin, int end, Items& rItems) const
{
	std::vector<int> hits = getRegularHits();
	hits.erase(std::remove_if(hits.begin(), hits.end(), [&](int hit) {return _hits[hit].time<begin || _hits[hit].time>end;}), hits.end());
	const auto getTime = [&](size_t i) {return _hits[hits[i]].time;};
	size_t last = 0;
	for (size_t first=0; first+MIN_HANDS<=hits.size(); first=std::max(first+1, last))
	{
		// The run goes on while the next hit comes as the previous ones
		for (last=first+1; last<hits.size() && getTime(last)-getTime(last-1)<query.time; ++last)
		{
			const int count = std::min(int(last-first)-1, HANDS_INTERVALS);
			if (count>0 && !isNearly(getTime(last)-getTime(last-1), double(getTime(last-1)-getTime(last-1-count))/count, INTERVAL_TOLERANCE))
			{
				break;
			}
		}
		const int count = int(last-first);
		if (count<MIN_HANDS)
		{
			continue;
		}
		std::vector<int> velocities[2];
		int weaker = 0;
		int stronger = 0;
		for (size_t i=first; i<last; ++i)
		{
			const int velocity = _hits[hits[i]].velocity;
			velocities[(i-first)%2].push_back(velocity);
			if (i>first && i+1<last)
			{
				// In the order of the first hit of the run
				const int difference = ((i-first)%2 ? -1 : 1)*(2*velocity-_hits[hits[i-1]].velocity-_hits[hits[i+1]].velocity);
				weaker += difference<0;
				stronger += difference>0;
			}
		}
		const int medians[2] = {getMedian(velocities[0]), getMedian(velocities[1])};
		if (std::abs(medians[0]-medians[1])<query.difference || std::max(weaker, stronger)<MIN_ALTERNATE*(count-2))
		{
			continue;
		}
		Item item = createItem(std::vector<int>(hits.begin()+first, hits.begin()+first+std::min(count, SHOWN_HANDS)));
		item.text = tr("One hit in two is weaker: %1 and %2, %3 hits").arg(std::max(medians[0], medians[1])).arg(std::min(medians[0], medians[1])).arg(count);
		rItems.push_back(item);
	}
}
