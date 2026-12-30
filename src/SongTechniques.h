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

#include "SongChart.h"

#include <QtCore/QString>
#include <QtCore/QStringList>

#include <array>

/**
 * What a song makes the drummer work on: fills, rolls, double pedal... Only its notes are used.
 */
class SongTechniques
{
public:
	/// The names in getKey() are kept in the database and used by the assistants
	enum Technique
	{
		// Hands
		FILLS,				///< Short parts on the snare and the toms
		KICK_FILLS,			///< The ones with the bass drum between the hands
		SNARE_ROLLS,		///< Special lanes of the snare: the extra hits are free
		OTHER_ROLLS,		///< Special lanes of a tom or of a cymbal
		TWO_PAD_ROLLS,		///< Special lanes with two pads, one hand on each
		FAST_SNARE,			///< The usual fast parts outside the lanes: each hit counts
		FLAMS,				///< Snare and first tom together
		TOM_GROOVES,		///< Beats of the long parts on the toms
		FAST_CYMBALS,		///< Beats of fast notes on the hi-hat or on the ride
		DYNAMICS,			///< Ghost notes and accents
		SOLOS,
		BLAST_BEATS,		///< Beats of the fast parts with the snare and the bass drum all the time

		// Feet and hi-hat
		HI_HAT_OPENINGS,	///< Probable ones: from the drummer on the screen
		DISCO,				///< Beats of the marked parts
		FAST_KICK,			///< Pairs of fast notes in Expert, with one foot
		OFFBEAT_KICK,		///< Beats with the bass drum alone on a weak sixteenth note
		DOUBLE_PEDAL,		///< Notes which are only in Expert+

		// Rhythm and reading
		TRIPLETS,			///< Beats
		SHUFFLE,			///< Beats with the first and the last note of a triplet
		OTHER_METERS,		///< Bars which are not in 4/4
		READING,			///< Beats which were not in the last bars

		COUNT
	};

	enum Group
	{
		HANDS,
		FEET,
		RHYTHM,
		GROUP_COUNT
	};

	static const int UNKNOWN = -1; ///< The author of the song has not written it

public:
	SongTechniques() {_counts.fill(UNKNOWN);}

	/// With the notes of the Expert difficulty. If the song has a track for the Elite Drums, the flams, the hi-hat and the force of the hits come from it
	static SongTechniques compute(const SongChart& chart);

	/// @return UNKNOWN, or how many times. The unit depends on the technique: see getText()
	int get(int technique) const {return _counts[size_t(technique)];}
	void set(int technique, int count) {_counts[size_t(technique)] = count;}

	/// Often enough to be noticed: two triplets are not a shuffle
	bool has(int technique) const {return get(technique)>=getMinCount(technique);}

	/// @param length Of the song, in s. @return Per minute, 0 if it is not known
	double getRate(int technique, double length) const;

	/// "23 fills", "64 beats of triplets"
	QString getText(int technique) const;

	/// All the ones which are in the song
	QStringList getTexts() const;

	/// Every song has something to read: it is only compared with the other songs
	static bool isRelative(int technique) {return technique==READING;}

	static int getMinCount(int technique) {return technique==TRIPLETS || technique==SHUFFLE || technique==OFFBEAT_KICK ? 8 : technique==FAST_KICK || technique==BLAST_BEATS ? 4 : 1;}
	static int getGroup(int technique) {return technique<HI_HAT_OPENINGS ? HANDS : technique<TRIPLETS ? FEET : RHYTHM;}
	static QString getGroupName(int group);
	static QString getName(int technique);
	static QString getToolTip(int technique);
	static QString getKey(int technique);
	static int fromKey(const QString& key);	///< -1 if it does not exist

	/// For the database
	QString toString() const;
	static SongTechniques fromString(const QString& text);

private:
	static void readElite(const SongChart::Track& elite, quint32 resolution, SongTechniques& rResult);

	std::array<int, COUNT> _counts;
};
