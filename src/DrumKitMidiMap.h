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
#include "Trigger.h"

#include <boost/archive/xml_oarchive.hpp>
#include <boost/archive/xml_iarchive.hpp>
#include <boost/serialization/vector.hpp>
#include <QtCore/QObject>

#include <algorithm>
#include <set>
#include <vector>

/**
 * Drumkit midi mapping between a pad and several midi notes.
 */
class DrumKitMidiMap
{
public:

	struct Description
	{
		typedef std::vector<Description> List;
		typedef std::vector<Pad::MidiDescription> Pads;
		std::string	name;
		Pads		pads;

		Description(const std::string& szName = std::string("default")):name(szName)
		{
			/**
			 * From MadCatz midi pro manual.
			 *		38, 31, 34, 37, 39, 40 Snare Red Pad
			 *		48, 50 Hi-tom Yellow Pad
			 *		45, 47 Low-tom Blue Pad
			 *		41, 43 Floor-tom Green Pad
			 *		22, 26, 42, 46, 54 Hi-Hat Cymbal Yellow Cymbal
			 *		51, 53, 56, 59 Ride Cymbal Blue Cymbal
			 *		49, 52, 55, 57 Crash Cymbal Green Cymbal
			 *		33, 35, 36 Kick Pedal Kick Pedal
			 *		44 Hi-Hat Pedal Hi-Hat Pedal
			 *		CC#4 (Foot controller) Hi-Hat Pedal Position Allows Hi-Hat pedal to be held closed
			 */
			pads.push_back(Pad::MidiDescription(Pad::SNARE, 38, Pad::getDefaultColor(Pad::SNARE)));
			pads.push_back(Pad::MidiDescription(Pad::HIHAT, 22, Pad::getDefaultColor(Pad::HIHAT)));
			pads.push_back(Pad::MidiDescription(Pad::OPEN_HIHAT, Pad::NOTE_OPEN_HIHAT, Pad::getDefaultColor(Pad::OPEN_HIHAT)));
			pads.push_back(Pad::MidiDescription(Pad::SIZZLE_HIHAT, Pad::NOTE_SIZZLE_HIHAT, Pad::getDefaultColor(Pad::SIZZLE_HIHAT)));
			pads.push_back(Pad::MidiDescription(Pad::HIHAT_PEDAL, 44, Pad::getDefaultColor(Pad::HIHAT_PEDAL)));
			pads.push_back(Pad::MidiDescription(Pad::TOM1, 48, Pad::getDefaultColor(Pad::TOM1)));
			pads.push_back(Pad::MidiDescription(Pad::TOM2, 45, Pad::getDefaultColor(Pad::TOM2)));
			pads.push_back(Pad::MidiDescription(Pad::TOM3, 41, Pad::getDefaultColor(Pad::TOM3)));
			pads.push_back(Pad::MidiDescription(Pad::LEFT_CHAMELEON_CRASH, 49, Pad::getDefaultColor(Pad::LEFT_CHAMELEON_CRASH)));
			pads.push_back(Pad::MidiDescription(Pad::LEFT_CRASH, 57, Pad::getDefaultColor(Pad::LEFT_CRASH)));
			pads.push_back(Pad::MidiDescription(Pad::RIGHT_CRASH, 52, Pad::getDefaultColor(Pad::RIGHT_CRASH)));
			pads.push_back(Pad::MidiDescription(Pad::RIGHT_CHAMELEON_CRASH, 55, Pad::getDefaultColor(Pad::RIGHT_CHAMELEON_CRASH)));
			pads.push_back(Pad::MidiDescription(Pad::RIDE, 51, Pad::getDefaultColor(Pad::RIDE)));
			pads.push_back(Pad::MidiDescription(Pad::BASS_DRUM, 33, Pad::getDefaultColor(Pad::BASS_DRUM)));
		}

		bool hasInputNotes() const
		{
			return std::any_of(pads.begin(), pads.end(), [](const Pad::MidiDescription& pad) {return pad.inputNotes.size()>0;});
		}

		/// The drum kit has a hi-hat, but nothing for its pedal: no trigger, or a trigger without a note
		bool isWithoutHiHatPedal() const
		{
			const auto hasNotes = [this](Pad::Type type)
			{
				return std::any_of(pads.begin(), pads.end(), [type](const Pad::MidiDescription& pad) {return pad.type==type && pad.inputNotes.size()>0;});
			};
			return hasNotes(Pad::HIHAT) && !hasNotes(Pad::HIHAT_PEDAL);
		}

		/**
		 * Update the input notes of the pads from the triggers. If several triggers have the same note the first one wins.
		 */
		void updateInputNotes(const Trigger::List& triggers)
		{
			for (Pad::MidiDescription& rPad : pads)
			{
				rPad.inputNotes.clearMidiNote();
			}

			std::set<int> usedNotes;
			for (const Trigger& trigger : triggers)
			{
				const Pads::iterator it = std::find_if(pads.begin(), pads.end(), [&trigger](const Pad::MidiDescription& pad) {return pad.type==trigger.padType;});
				for (size_t i=0; i<trigger.inputNotes.size(); ++i)
				{
					const DrumNote& note = trigger.inputNotes.at(i);
					if (usedNotes.insert(note.midiNote).second && it!=pads.end())
					{
						it->inputNotes.insert(note);
					}
				}
			}
		}

	private:
		friend class boost::serialization::access;
		template<class Archive> void serialize(Archive & ar, const unsigned int)
		{
			ar  & BOOST_SERIALIZATION_NVP(name);
			ar  & BOOST_SERIALIZATION_NVP(pads);
		}
	};

public:
	DrumKitMidiMap():
		_hiHatControlCC(4),
		_selectedId(0)
   	{
		Description rightHanded(QObject::tr("Right Handed").toStdString());
		_descriptions.push_back(rightHanded);

		Description leftHanded(QObject::tr("Left Handed").toStdString());
		leftHanded.pads.clear();
		leftHanded.pads.push_back(Pad::MidiDescription(Pad::SNARE, 41, Pad::getDefaultColor(Pad::TOM3)));
		leftHanded.pads.push_back(Pad::MidiDescription(Pad::HIHAT, 51, Pad::getDefaultColor(Pad::RIDE)));
		leftHanded.pads.push_back(Pad::MidiDescription(Pad::OPEN_HIHAT, Pad::NOTE_OPEN_HIHAT, Pad::getDefaultColor(Pad::OPEN_HIHAT)));
		leftHanded.pads.push_back(Pad::MidiDescription(Pad::SIZZLE_HIHAT, Pad::NOTE_SIZZLE_HIHAT, Pad::getDefaultColor(Pad::SIZZLE_HIHAT)));
		leftHanded.pads.push_back(Pad::MidiDescription(Pad::HIHAT_PEDAL, 44, Pad::getDefaultColor(Pad::HIHAT_PEDAL)));
		leftHanded.pads.push_back(Pad::MidiDescription(Pad::TOM1, 45, Pad::getDefaultColor(Pad::TOM2)));
		leftHanded.pads.push_back(Pad::MidiDescription(Pad::TOM2, 48, Pad::getDefaultColor(Pad::TOM1)));
		leftHanded.pads.push_back(Pad::MidiDescription(Pad::TOM3, 38, Pad::getDefaultColor(Pad::SNARE)));
		leftHanded.pads.push_back(Pad::MidiDescription(Pad::LEFT_CHAMELEON_CRASH, 49, Pad::getDefaultColor(Pad::LEFT_CHAMELEON_CRASH)));
		leftHanded.pads.push_back(Pad::MidiDescription(Pad::LEFT_CRASH, 57, Pad::getDefaultColor(Pad::LEFT_CRASH)));
		leftHanded.pads.push_back(Pad::MidiDescription(Pad::RIGHT_CRASH, 52, Pad::getDefaultColor(Pad::SNARE)));
		leftHanded.pads.push_back(Pad::MidiDescription(Pad::RIGHT_CHAMELEON_CRASH, 55, Pad::getDefaultColor(Pad::SNARE)));
		leftHanded.pads.push_back(Pad::MidiDescription(Pad::RIDE, 22, Pad::getDefaultColor(Pad::HIHAT)));
		leftHanded.pads.push_back(Pad::MidiDescription(Pad::BASS_DRUM, 33, Pad::getDefaultColor(Pad::BASS_DRUM)));
		_descriptions.push_back(leftHanded);

		Description custom(QObject::tr("Custom").toStdString());
		_descriptions.push_back(custom);

		createTriggers();
   	}

	virtual ~DrumKitMidiMap() {}

	const Description& getDescription() const {return _descriptions[_selectedId];}
	Description& getDescription() {return _descriptions[_selectedId];}

	/// Value of the controller when the hi-hat has no pedal which sends its position: it is not a midi controller, nothing is ever received
	static const unsigned short NO_HIHAT_CONTROL = 128;
	static const unsigned short DEFAULT_HIHAT_CONTROL = 4; ///< On most drum kits
	bool hasHiHatControl() const {return _hiHatControlCC<NO_HIHAT_CONTROL;}
	unsigned short getHiHatControlCC() const {return _hiHatControlCC;}
	void setHiHatControlCC(unsigned short note) {_hiHatControlCC = note;}
	void select(size_t i) {_selectedId = i;}
	size_t getSelectedId() const {return _selectedId;}
	size_t getCount() const {return _descriptions.size();}

	/**
	 * The triggers are the physical elements of the drum kit: they are the same for all the descriptions.
	 */
	const Trigger::List& getTriggers() const {return _triggers;}
	void setTriggers(const Trigger::List& triggers)
	{
		_triggers = triggers;
		updateInputNotes();
	}

	/**
	 * Create one trigger per pad from the input notes of the selected description, or of the first description having
	 * input notes if the selected one has none.
	 */
	void createTriggers()
	{
		Description::List::const_iterator itDescription = _descriptions.begin()+_selectedId;
		if (!itDescription->hasInputNotes())
		{
			const Description::List::const_iterator it = std::find_if(_descriptions.begin(), _descriptions.end(), [](const Description& description) {return description.hasInputNotes();});
			itDescription = it==_descriptions.end()?itDescription:it;
		}

		_triggers.clear();
		const Description::Pads& pads = itDescription->pads;
		for (int type=0; type<Pad::TYPE_COUNT; ++type) // The first pad having a note wins, in this order
		{
			const Description::Pads::const_iterator it = std::find_if(pads.begin(), pads.end(), [type](const Pad::MidiDescription& pad) {return pad.type==type;});
			if (it==pads.end())
			{
				continue;
			}

			// Open and Sizzle are states of the hi-hat, not physical elements
			const bool bPhysical = type!=Pad::OPEN_HIHAT && type!=Pad::SIZZLE_HIHAT;
			if (bPhysical || it->inputNotes.size())
			{
				Trigger trigger(Trigger::getDefaultName(it->type), it->type);
				trigger.inputNotes = it->inputNotes;
				_triggers.push_back(trigger);
			}
		}
		updateInputNotes();
	}

private:
	void updateInputNotes()
	{
		for (Description& rDescription : _descriptions)
		{
			rDescription.updateInputNotes(_triggers);
		}
	}

	/**
	 * Add the pads that did not exist in the first versions of the kit and remove the pads that no longer exist.
	 */
	void updatePads()
	{
		for (size_t i=0; i<_descriptions.size(); ++i)
		{
			const bool bLeftHanded = i==1;
			Description::Pads& rPads = _descriptions[i].pads;
			rPads.erase(std::remove_if(rPads.begin(), rPads.end(), [](const Pad::MidiDescription& pad) {return pad.type==Pad::UNKNOWN;}), rPads.end());
			insertAfter(rPads, Pad::HIHAT, Pad::MidiDescription(Pad::OPEN_HIHAT, Pad::NOTE_OPEN_HIHAT, Pad::getDefaultColor(Pad::OPEN_HIHAT)));
			insertAfter(rPads, Pad::OPEN_HIHAT, Pad::MidiDescription(Pad::SIZZLE_HIHAT, Pad::NOTE_SIZZLE_HIHAT, Pad::getDefaultColor(Pad::SIZZLE_HIHAT)));
			insertAfter(rPads, Pad::LEFT_CHAMELEON_CRASH, Pad::MidiDescription(Pad::LEFT_CRASH, Pad::NOTE_LEFT_CRASH, Pad::getDefaultColor(Pad::LEFT_CRASH)));
			insertAfter(rPads, Pad::RIGHT_CRASH, Pad::MidiDescription(Pad::RIGHT_CHAMELEON_CRASH, Pad::NOTE_RIGHT_CHAMELEON_CRASH, Pad::getDefaultColor(bLeftHanded?Pad::SNARE:Pad::RIGHT_CHAMELEON_CRASH)));
		}
	}

	static Description::Pads::iterator findPad(Description::Pads& rPads, Pad::Type type)
	{
		return std::find_if(rPads.begin(), rPads.end(), [type](const Pad::MidiDescription& pad) {return pad.type==type;});
	}

	static void insertAfter(Description::Pads& rPads, Pad::Type previousType, const Pad::MidiDescription& pad)
	{
		if (findPad(rPads, pad.type)==rPads.end())
		{
			Description::Pads::iterator it = findPad(rPads, previousType);
			rPads.insert(it==rPads.end()?it:it+1, pad);
		}
	}

private:
	unsigned short		_hiHatControlCC;
	Description::List   _descriptions;
	size_t				_selectedId;
	Trigger::List		_triggers;		///< The input notes of the pads come from the triggers

private:
	friend class boost::serialization::access;
	template<class Archive> void serialize(Archive & ar, const unsigned int)
	{
		ar  & BOOST_SERIALIZATION_NVP(_hiHatControlCC);
		ar  & BOOST_SERIALIZATION_NVP(_descriptions);
		updatePads(); // The file can have an older kit
		ar  & BOOST_SERIALIZATION_NVP(_selectedId);

		// The triggers have their own file (TriggerConfig), the kit only contains the input notes of the pads
		if (Archive::is_loading::value)
		{
			createTriggers();
		}
	}
};

BOOST_CLASS_VERSION(DrumKitMidiMap, 0)
