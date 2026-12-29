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
#include "SongPlay.h"

#include <QtCore/QString>
#include <QtCore/QStringList>

#include <vector>

/**
 * The notes of one beat: the same ones come back in all the songs. The pads are the ones of SongChart::PRO.
 */
class SongPattern
{
public:
	static const int BEAT = 48; ///< Units in a quarter note

	struct Note
	{
		int position;	///< In units
		int pad;

		bool operator<(const Note& other) const {return position!=other.position ? position<other.position : pad<other.pad;}
		bool operator==(const Note& other) const {return position==other.position && pad==other.pad;}
	};
	typedef std::vector<Note> Notes;

public:
	SongPattern() {}
	explicit SongPattern(const Notes& notes);

	/// @param key See getKey(). Empty if it is not right
	static SongPattern fromKey(const QString& key);

	bool isEmpty() const {return _notes.empty();}
	const Notes& getNotes() const {return _notes;}

	/// Like "0.0 0.5 24.5 36.0"
	QString getKey() const;

	/// Same key for the patterns which only have other toms, or other cymbals
	QString getFamily() const;

	/// @param note Index of the most missed note, -1 if it is not known. @return Like "Kick on the last sixteenth"
	QString getName(int note=-1) const;

	/// Snare and toms, without a cymbal
	bool isFill() const;
	bool has(int pad) const;

	/// "Tom 1", as in the settings of eProDrums
	static QString getPadName(int pad);

	static bool isTom(int pad) {return pad>=SongChart::YELLOW && pad<=SongChart::GREEN;}
	static bool isCymbal(int pad) {return pad>=SongChart::YELLOW_CYMBAL && pad<=SongChart::GREEN_CYMBAL;}

	/// @return The nearest usual division of the beat, can be BEAT
	static int toPosition(double units);

private:
	Notes _notes; ///< Sorted
};

/**
 * What was missed in a song, for each pattern. It is small: it is kept for all the songs played.
 */
struct SongBeats
{
	/// Shortest time between two notes of the beat
	enum Speed
	{
		SLOW,
		MEDIUM,
		FAST,
		VERY_FAST,
		SPEED_COUNT
	};

	struct Row
	{
		QString				pattern;			///< Empty for the beats which are not used, their notes only count in the average
		int					speed = SLOW;
		int					count = 0;			///< Beats
		int					noteCount = 0;		///< In all these beats
		int					missedCount = 0;
		int					squares = 0;		///< Sum of the squares of the missed notes of each beat
		std::vector<int>	missedNotes;		///< For each note of the pattern
		int					wrongPadCount = 0;	///< Missed notes with a hit on another pad
		int					offTimeCount = 0;	///< Missed notes with a hit on the right pad, too early or too late
		int					changeCount = 0;	///< Beats after a different one
		int					changeMissedCount = 0;
		double				tempo = 0;			///< Quarter notes per minute, on average
		int					bar = 0;			///< The one with the most errors, from 0
	};

	/// Another pad was hit instead of the right one
	struct Confusion
	{
		int expected;
		int played;
		int count;
	};

	/**
	 * @param mode Of the track. The songs with five lanes do not have the same pads: nothing is computed
	 * @param songSpeed 1 for the normal speed
	 */
	static SongBeats compute(const SongChart& chart, SongChart::Mode mode, const SongChart::Track& track, const SongPlay& play, double songSpeed);

	/// Only the patterns of the song: nothing is missed
	static SongBeats computeNotes(const SongChart& chart, SongChart::Mode mode, const SongChart::Track& track);

	int getNoteCount() const;

	std::vector<Row>		rows;
	std::vector<Confusion>	confusions;
};
