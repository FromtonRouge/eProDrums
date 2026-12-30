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
#include "HiHatLearner.h"
#include "DrumKitMidiMap.h"
#include "HiHatPedalElement.h"
#include "HiHatPositionCurve.h"
#include "MidiEngine.h"
#include "MidiMessage.h"
#include "Slot.h"

#include <algorithm>
#include <cmath>

namespace
{
	const int NOTE(42);
	const int PEDAL_CC(4);
	const double HIT_WINDOW(0.4);			// Part of a beat
	const double MIN_VELOCITY(0.5);			// A softer hit in the same beat is only the noise of the pedal
	const int MOVE_TIME(50);				// ms around a hit
	const int MARGIN_TIMES[] = {-20, -10, 10, 20};	// ms, a hit must also be right a bit earlier and a bit later
	const double WEIGHT_RHYTHM(1);
	const double WEIGHT_STILL(0.5);			// The closed and open hits played before the rhythm
	const double WEIGHT_MARGIN(0.2);
	const int SPEEDS[] = {60, 90, 130, 190, 280, 400, 580, 840, 1200, 1700, 2400};
	const int SPEED_COUNT(sizeof(SPEEDS)/sizeof(SPEEDS[0]));
}

/**
 * Plays the hits in the real engine with some settings.
 */
class HiHatLearner::Bench
{
public:
	Bench(const HiHatLearner& learner, const Slot& slot):
		_pSlot(new Slot(slot)),
		_pPedal(boost::dynamic_pointer_cast<HiHatPedalElement>(_pSlot->getPads()[Pad::HIHAT_PEDAL]))
	{
		DrumKitMidiMap kit;
		Trigger::List triggers = kit.getTriggers();
		for (Trigger& rTrigger : triggers)
		{
			rTrigger.inputNotes = DrumNotes();
			rTrigger.minimumVelocity = 0;
			rTrigger.maskTime = 0;
			rTrigger.retrigLevel = 0;
			if (rTrigger.padType==Pad::HIHAT)
			{
				rTrigger.inputNotes.insert(DrumNote(NOTE, DrumNote::NONE));
			}
		}
		kit.setTriggers(triggers);
		kit.setHiHatControlCC(PEDAL_CC);
		_pSlot->onDrumKitLoaded(&kit, "");
		_engine.onDrumKitLoaded(&kit, "");
		_engine.onSlotChanged(_pSlot);

		// Only the state of the pedal is needed
		_pPedal->isBlueDetectionByAccent->set(false);
		_pPedal->isFootCancel->set(false);
		_pPedal->isFootCancelAfterPedalHit->set(false);
		_pPedal->isCancelHitWhileOpen->set(false);
		_pPedal->isBowAlwaysYellow->set(false);
		_pSlot->getPads()[Pad::HIHAT]->isFlamActivated->set(false);
		_pSlot->getPads()[Pad::HIHAT]->ghostVelocityLimit->set(0);
		if (!_pPedal->isBlueDetectionByPosition->get() && !_pPedal->isBlueDetectionByAcceleration->get())
		{
			_pPedal->isBlueDetectionBySpeed->set(true);
		}

		for (int time : learner._closedHits) {addHit(time, false, WEIGHT_STILL);}
		if (_pPedal->isBlueDetectionByPosition->get()) // Otherwise an open hi-hat can be closed for the game: only a quick movement opens it
		{
			for (int time : learner._openHits) {addHit(time, true, WEIGHT_STILL);}
		}
		for (size_t i=0; i<learner._rhythmHits.size(); ++i)
		{
			_rhythm.push_back(int(_hits.size()));
			const int index = int(i)%MEASURE_LENGTH;
			addHit(learner._rhythmHits[i], index==MEASURE_LENGTH-1, WEIGHT_RHYTHM);
			if (index<MEASURE_LENGTH-2)
			{
				// The small movements of the foot between two closed hits must not open the hi-hat: a faster rhythm has hits here
				const int length = learner._rhythmHits[i+1]-learner._rhythmHits[i];
				for (int j=1; j<4; ++j) {_hits.push_back(ExpectedHit{learner._rhythmHits[i]+j*length/4, false, WEIGHT_RHYTHM*WEIGHT_MARGIN, false});}
			}
		}

		for (const Point& point : learner._pedal)
		{
			_messages.push_back(MidiSession::Message{point.time, 0xB0, PEDAL_CC, 127-point.position, QString()});
		}
		std::vector<std::pair<int, int>> times; // Time, index of the hit
		for (size_t i=0; i<_hits.size(); ++i) {times.push_back(std::make_pair(_hits[i].time, int(i)));}
		std::sort(times.begin(), times.end());
		for (const std::pair<int, int>& time : times)
		{
			_messages.push_back(MidiSession::Message{time.first, 0x90, NOTE, 100, QString()});
			_order.push_back(time.second);
		}
		std::stable_sort(_messages.begin(), _messages.end(), [](const MidiSession::Message& a, const MidiSession::Message& b) {return a.time<b.time;});

		QObject::connect(&_engine, &MidiEngine::signalMidiOut, &_engine, [this](const MidiMessage& message)
		{
			if (message.isNoteOnMsg() && _next<_order.size())
			{
				_hits[_order[_next++]].bResult = message.hiHatState==HiHatPositionCurve::HHS_OPEN;
			}
		});
	}

	const HiHatPedalElement& getPedal() const {return *_pPedal;}

	Settings getSettings() const
	{
		return Settings{_pPedal->securityPosition->get(), _pPedal->controlPosThreshold->get(), _pPedal->openSpeed->get(), _pPedal->closeSpeed->get()};
	}

	/// @return Weight of the wrong hits
	double play(const Settings& settings)
	{
		_pPedal->securityPosition->set(settings.securityPosition);
		_pPedal->controlPosThreshold->set(settings.controlPosition);
		_pPedal->openSpeed->set(settings.openSpeed);
		_pPedal->closeSpeed->set(settings.closeSpeed);
		_next = 0;
		_engine.replay(_messages);

		double cost = 0;
		for (const ExpectedHit& hit : _hits)
		{
			cost += hit.bResult!=hit.bOpen ? hit.weight : 0;
		}
		return cost;
	}

	/// Results of the last play()
	std::vector<bool> getOpenHits() const
	{
		std::vector<bool> hits;
		for (int i : _rhythm) {hits.push_back(_hits[i].bResult);}
		return hits;
	}

	int getRightCount() const
	{
		return int(std::count_if(_rhythm.begin(), _rhythm.end(), [this](int i) {return _hits[i].bResult==_hits[i].bOpen;}));
	}

private:
	struct ExpectedHit
	{
		int time;
		bool bOpen;
		double weight;
		bool bResult;
	};

	void addHit(int time, bool bOpen, double weight)
	{
		_hits.push_back(ExpectedHit{time, bOpen, weight, false});
		for (int margin : MARGIN_TIMES) {_hits.push_back(ExpectedHit{time+margin, bOpen, weight*WEIGHT_MARGIN, false});}
	}

private:
	MidiEngine					_engine;	///< Never started: nothing is sent
	Slot::Ptr					_pSlot;
	HiHatPedalElement::Ptr		_pPedal;
	MidiSession::List			_messages;
	std::vector<ExpectedHit>	_hits;
	std::vector<int>			_rhythm;	///< Index of the hits of the measures
	std::vector<int>			_order;		///< Index of the hits, sorted by time
	size_t						_next;
};

HiHatLearner::HiHatLearner(int position)
{
	_pedal.push_back(Point{0, position});
}

void HiHatLearner::addPedal(int time, int position)
{
	_pedal.push_back(Point{std::max(time, _pedal.back().time), position});
}

int HiHatLearner::getPosition(int time) const
{
	const std::vector<Point>::const_iterator it = std::upper_bound(_pedal.begin(), _pedal.end(), time, [](int t, const Point& point) {return t<point.time;});
	return it==_pedal.begin() ? it->position : (it-1)->position;
}

std::pair<int, int> HiHatLearner::getRange(int begin, int end) const
{
	std::pair<int, int> range(getPosition(begin), getPosition(begin));
	std::vector<Point>::const_iterator it = std::upper_bound(_pedal.begin(), _pedal.end(), begin, [](int t, const Point& point) {return t<point.time;});
	for (; it!=_pedal.end() && it->time<=end; ++it)
	{
		range.first = std::min(range.first, it->position);
		range.second = std::max(range.second, it->position);
	}
	return range;
}

int HiHatLearner::getMedian(const std::vector<int>& times) const
{
	std::vector<int> positions;
	for (int time : times) {positions.push_back(getPosition(time));}
	std::sort(positions.begin(), positions.end());
	return positions.empty() ? 0 : positions[positions.size()/2];
}

bool HiHatLearner::addOpenHit(int time)
{
	if (getPosition(time)<getMedian(_closedHits)+MIN_TRAVEL)
	{
		return false;
	}
	_openHits.push_back(time);
	return true;
}

HiHatLearner::MeasureResult HiHatLearner::addMeasure(const std::vector<int>& beats)
{
	const double beatLength = double(beats.back()-beats.front())/(MEASURE_LENGTH-1);
	const int window = int(beatLength*HIT_WINDOW);
	std::vector<int> times;
	for (int beat : beats)
	{
		// The pedal can add a small hit, but two strong hits are a mistake
		const Hit* pHit = nullptr;
		for (const Hit& hit : _hits)
		{
			if (std::abs(hit.time-beat)<=window && (!pHit || hit.velocity>pHit->velocity)) {pHit = &hit;}
		}
		if (!pHit)
		{
			return MEASURE_MISSING_HIT;
		}
		for (const Hit& hit : _hits)
		{
			if (&hit!=pHit && std::abs(hit.time-beat)<=beatLength/2 && hit.velocity>=MIN_VELOCITY*pHit->velocity) {return MEASURE_TOO_MANY_HITS;}
		}
		times.push_back(pHit->time);
	}

	const int closed = getMedian(_closedHits);
	const int travel = getMedian(_openHits)-closed;
	for (int i=0; i<MEASURE_LENGTH-1; ++i)
	{
		if (getRange(times[i]-MOVE_TIME, times[i]+MOVE_TIME).first>closed+0.7*travel) {return MEASURE_NOT_CLOSED;}
	}
	if (getRange(times.back()-MOVE_TIME, times.back()+window).second<closed+0.3*travel)
	{
		return MEASURE_NOT_OPEN;
	}
	_rhythmHits.insert(_rhythmHits.end(), times.begin(), times.end());
	return MEASURE_OK;
}

HiHatLearner::Result HiHatLearner::compute(const Slot& slot) const
{
	Result result;
	result.hitCount = int(_rhythmHits.size());
	if (_closedHits.empty() || _openHits.empty() || _rhythmHits.empty())
	{
		return result;
	}

	Bench bench(*this, slot);
	result.bPositionUsed = bench.getPedal().isBlueDetectionByPosition->get();
	result.bSpeedUsed = bench.getPedal().isBlueDetectionBySpeed->get();
	const Settings current = bench.getSettings();
	double currentCost = 1e9;
	{
		// The slot can be without any detection
		const HiHatPedalElement& pedal = *boost::dynamic_pointer_cast<HiHatPedalElement>(slot.getPads()[Pad::HIHAT_PEDAL]);
		if (pedal.isBlueDetectionBySpeed->get() || !result.bSpeedUsed)
		{
			currentCost = bench.play(current);
			result.previousRightCount = bench.getRightCount();
		}
		else
		{
			result.previousRightCount = result.hitCount*(MEASURE_LENGTH-1)/MEASURE_LENGTH; // Always closed
		}
	}

	// A single hit must not decide
	const int closed = getMedian(_closedHits);
	const int open = getMedian(_openHits);
	const int travel = open-closed;
	int highestClosed = closed;
	for (int time : _closedHits) {highestClosed = std::max(highestClosed, std::min(getPosition(time), closed+travel/4));}
	int lowestOpen = open;
	for (int time : _openHits) {lowestOpen = std::min(lowestOpen, std::max(getPosition(time), open-travel/4));}

	// Small movements of the foot between the closed hits
	int highestStill = highestClosed;
	for (size_t i=1; i<_closedHits.size(); ++i)
	{
		highestStill = std::max(highestStill, std::min(getRange(_closedHits[i-1], _closedHits[i]).second, closed+travel/4));
	}

	const int lowestSecurity = highestClosed+std::max(4, travel/12);
	const int middle = (lowestSecurity+lowestOpen)/2;
	Settings best = current;
	best.securityPosition = lowestSecurity;
	best.controlPosition = middle;

	const auto findSpeeds = [&]()
	{
		if (!result.bSpeedUsed)
		{
			return;
		}
		double costs[SPEED_COUNT][SPEED_COUNT];
		double lowest = 1e9;
		Settings settings = best;
		for (int i=0; i<SPEED_COUNT; ++i)
		{
			for (int j=0; j<SPEED_COUNT; ++j)
			{
				settings.openSpeed = SPEEDS[i];
				settings.closeSpeed = -SPEEDS[j];
				costs[i][j] = bench.play(settings);
				lowest = std::min(lowest, costs[i][j]);
			}
		}

		// The values far from the ones that add mistakes: the user never plays twice exactly the same thing
		const auto isGood = [&](int i, int j) {return i>=0 && i<SPEED_COUNT && j>=0 && j<SPEED_COUNT && costs[i][j]<=lowest+WEIGHT_MARGIN/2;};
		std::pair<int, int> bestRoom(-1, -1);
		for (int i=0; i<SPEED_COUNT; ++i)
		{
			for (int j=0; j<SPEED_COUNT; ++j)
			{
				if (!isGood(i, j))
				{
					continue;
				}
				int rooms[4] = {0, 0, 0, 0};
				while (isGood(i-rooms[0]-1, j)) {++rooms[0];}
				while (isGood(i+rooms[1]+1, j)) {++rooms[1];}
				while (isGood(i, j-rooms[2]-1)) {++rooms[2];}
				while (isGood(i, j+rooms[3]+1)) {++rooms[3];}
				const int openRoom = std::min(rooms[0], rooms[1]);
				const int closeRoom = std::min(rooms[2], rooms[3]);
				const std::pair<int, int> room(std::min(openRoom, closeRoom), openRoom+closeRoom);
				if (room>bestRoom)
				{
					bestRoom = room;
					best.openSpeed = SPEEDS[i];
					best.closeSpeed = -SPEEDS[j];
				}
			}
		}
	};

	// Another value only if it really removes some mistakes
	const auto findPosition = [&](int Settings::*pMember, const std::vector<int>& values)
	{
		const int previous = best.*pMember;
		double lowest = bench.play(best)-WEIGHT_MARGIN/2;
		for (int value : values)
		{
			Settings settings = best;
			settings.*pMember = value;
			const double cost = bench.play(settings);
			if (cost<lowest)
			{
				lowest = cost-WEIGHT_MARGIN/2;
				best = settings;
			}
		}
		return best.*pMember!=previous;
	};

	findSpeeds();
	std::vector<int> securities;
	std::vector<int> controls;
	for (int security=lowestSecurity-1; security>=highestStill && security>highestClosed; --security) {securities.push_back(security);}
	for (int i=1; i<=5; ++i)
	{
		securities.push_back(lowestSecurity+i*travel/12);
		controls.push_back(middle+i*travel/12);
		controls.push_back(std::max(lowestSecurity+1, middle-i*travel/12));
	}
	bool bChanged = findPosition(&Settings::securityPosition, securities);
	if (result.bPositionUsed)
	{
		bChanged = findPosition(&Settings::controlPosition, controls) || bChanged;
	}
	if (bChanged)
	{
		findSpeeds();
	}

	// Under the closed pedal, the secured position is useless: a slow closing would leave the hi-hat open
	const double bestCost = bench.play(best);
	if (current.securityPosition>=highestClosed && currentCost<=bestCost+WEIGHT_MARGIN/2)
	{
		result.bUnchanged = true;
		best = current;
		bench.play(best);
	}
	result.bFound = true;
	result.settings = best;
	result.rightCount = bench.getRightCount();
	for (size_t i=MEASURE_LENGTH-1; i<_rhythmHits.size(); i+=MEASURE_LENGTH)
	{
		if (getPosition(_rhythmHits[i])<=highestClosed) {++result.lateCount;}
	}
	return result;
}

std::vector<bool> HiHatLearner::getOpenHits(const Slot& slot, const Result& result) const
{
	Bench bench(*this, slot);
	bench.play(result.settings);
	return bench.getOpenHits();
}
