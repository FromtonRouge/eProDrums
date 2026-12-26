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

#include "Slot.h"
#include "HiHatPedalElement.h"
#include "DrumKitMidiMap.h"
#include "ParamItemModel.h"

Slot::Slot()
{
}

Slot::Slot(const Slot& rOther)
{
	Mutex::scoped_lock lock(_mutex);
	this->operator=(rOther);
}

Slot& Slot::operator=(const Slot& rOther)
{
	Mutex::scoped_lock lock(_mutex);
	if (this != &rOther)
	{
		_szSlotName = rOther._szSlotName;

		// Copying pads
		_pads.clear();
		Pad::List::const_iterator it = rOther._pads.begin();
		while (it!=rOther._pads.end())
		{
			const Pad::Ptr& pPad = *(it++);
			const HiHatPedalElement::Ptr& pHiHat = boost::dynamic_pointer_cast<HiHatPedalElement>(pPad);
			if (pHiHat.get())
			{
				_pads.push_back(HiHatPedalElement::Ptr(new HiHatPedalElement(*pHiHat)));
			}
			else
			{
				_pads.push_back(Pad::Ptr(new Pad(*pPad)));
			}
		}
	}
	return *this;
}

/**
 * Add the pads that did not exist in the first versions of the kit and remove the pads that no longer exist.
 * The index of a pad in the list is its type.
 */
void Slot::updatePads()
{
	Mutex::scoped_lock lock(_mutex);
	_pads.erase(std::remove_if(_pads.begin(), _pads.end(), [](const Pad::Ptr& p) {return p->type->get()==Pad::UNKNOWN;}), _pads.end());

	const auto hasPad = [this](Pad::Type type) {return std::any_of(_pads.begin(), _pads.end(), [type](const Pad::Ptr& p) {return p->type->get()==type;});};
	if (!hasPad(Pad::LEFT_CRASH))
	{
		const Pad::Ptr pLeftCrash(new Pad(Pad::LEFT_CRASH, Pad::NOTE_LEFT_CRASH));
		pLeftCrash->typeFlam->set(Pad::RIDE);
		_pads.push_back(pLeftCrash);
	}

	if (!hasPad(Pad::RIGHT_CHAMELEON_CRASH))
	{
		const Pad::Ptr pRightChameleonCrash(new Pad(Pad::RIGHT_CHAMELEON_CRASH, Pad::NOTE_RIGHT_CHAMELEON_CRASH));
		pRightChameleonCrash->typeFlam->set(Pad::RIDE);
		_pads.push_back(pRightChameleonCrash);
	}

	if (!hasPad(Pad::OPEN_HIHAT))
	{
		const Pad::Ptr pOpenHihat(new Pad(Pad::OPEN_HIHAT, Pad::NOTE_OPEN_HIHAT));
		pOpenHihat->typeFlam->set(Pad::SNARE);
		_pads.push_back(pOpenHihat);
	}

	if (!hasPad(Pad::SIZZLE_HIHAT))
	{
		const Pad::Ptr pSizzleHihat(new Pad(Pad::SIZZLE_HIHAT, Pad::NOTE_SIZZLE_HIHAT));
		pSizzleHihat->typeFlam->set(Pad::SNARE);
		_pads.push_back(pSizzleHihat);
	}

	std::sort(_pads.begin(), _pads.end(), [](const Pad::Ptr& a, const Pad::Ptr& b) {return a->type->get()<b->type->get();});
}

void Slot::onDrumKitLoaded(DrumKitMidiMap* pDrumKit, const boost::filesystem::path&)
{
	Mutex::scoped_lock lock(_mutex);
	const DrumKitMidiMap::Description& desc = pDrumKit->getDescription();
	const DrumKitMidiMap::Description::Pads& pads = desc.pads;

	Pad::List::iterator itPad = _pads.begin();
	while (itPad!=_pads.end())
	{
		const Pad::Ptr& pPad = *(itPad++);
		DrumKitMidiMap::Description::Pads::const_iterator it = std::find_if(pads.begin(), pads.end(), boost::bind(&Pad::MidiDescription::type, _1)==pPad->type->get());
		if (it!=pads.end())
		{
			pPad->color->set(it->color);
			pPad->setInputNotes(it->inputNotes);
			pPad->defaultOutputNote->set(it->outputNote);
		}
	}
}

const QString& Slot::getName() const
{
	Mutex::scoped_lock lock(_mutex);
	return _szSlotName;
}

void Slot::setName(const QString& szName)
{
	Mutex::scoped_lock lock(_mutex);
	_szSlotName = szName;
}

const Pad::List& Slot::getPads() const
{
	Mutex::scoped_lock lock(_mutex);
	return _pads;
}

Pad::List& Slot::getPads()
{
	Mutex::scoped_lock lock(_mutex);
	return _pads;
}
