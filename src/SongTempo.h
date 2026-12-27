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

#include <QtCore/QString>

#include <vector>

struct Rhythm;

/**
 * Tempo and time signature of a song.
 */
struct SongRhythm
{
	SongRhythm(): bpm(0), beatCount(0), beatUnit(0) {}
	SongRhythm(double _bpm, int _beatCount, int _beatUnit): bpm(_bpm), beatCount(_beatCount), beatUnit(_beatUnit) {}

	bool isValid() const {return bpm>0;}
	bool operator==(const SongRhythm& other) const {return bpm==other.bpm && beatCount==other.beatCount && beatUnit==other.beatUnit;}
	bool operator!=(const SongRhythm& other) const {return !(*this==other);}

	/// @return true for a very small change of the tempo: a live recording has a new one at each measure
	bool isNear(const SongRhythm& other) const;

	/// Same rhythm for the metronome: it does not count the quarter notes in 6/8
	Rhythm toRhythm() const;

	/// @return Like "120 bpm  6/8", with the tempo of the metronome
	QString getText() const;

	/// To save it in a session
	QString toString() const;
	static bool parse(const QString& text, SongRhythm& rResult);

	double	bpm;		///< In quarter notes, 0 if it is not known
	int		beatCount;	///< Time signature: beatCount/beatUnit
	int		beatUnit;
};

/**
 * Finds the time signature of the last measures of a song. The tempo is sent by YARG, the time signature is not.
 */
class SongTempo
{
public:
	/// For a new song
	void reset();

	/**
	 * @param type See MidiSession::BeatType
	 * @param bpm Tempo of the chart in quarter notes. It does not depend on the speed selected in the game
	 * @param time In ms
	 * @return true if the rhythm has changed
	 */
	bool addBeat(int type, double bpm, long long time);

	/// Not valid before the end of the first measure
	const SongRhythm& getRhythm() const {return _rhythm;}

	/// Exact rhythm of the measure finished by the last beat. Not valid if this beat does not finish a measure
	const SongRhythm& getLastMeasure() const {return _lastMeasure;}

private:
	struct Beat
	{
		int			type;
		double		bpm;
		long long	time;
	};

	struct Measure
	{
		int		count;		///< Of beats
		int		unit;		///< Found with the accents, 0 if they are not enough
		double	bpm;
		double	duration;	///< In ms
		double	quarters;	///< Expected duration of a quarter note, in ms

		bool isSame(const Measure& other) const {return count==other.count && unit==other.unit;}
	};

	/// @param end Time of the next measure
	/// @return false if this measure can't be used
	bool addMeasure(long long end);
	SongRhythm computeRhythm() const;
	SongRhythm createRhythm(double bpm, const Measure& signature) const;

private:
	std::vector<Beat>		_beats;		///< Of the current measure, empty before the first one
	std::vector<Measure>	_measures;	///< The last ones
	SongRhythm				_rhythm;
	SongRhythm				_lastMeasure;
};
