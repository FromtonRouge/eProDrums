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

#include <map>
#include <vector>

/**
 * Compares the hits with the beats of the metronome or of the song: early, late, and with which regularity.
 * A hit is compared with the nearest note: the beats are divided if the hits need it (eighth notes, triplets...).
 */
class TimingStats
{
public:
	/// All the times are in ms, positive when the hits are late
	struct Stats
	{
		Stats(): count(0), average(0), deviation(0) {}

		int		count;
		double	average;
		double	deviation;	///< Standard deviation: the regularity, whatever the average
	};

	struct Report
	{
		Report(): division(1), betweenCount(0), bMetronome(true) {}

		Stats				all;
		Stats				sound;			///< Hits in the measures with sound, only if some of them are silent
		Stats				silent;			///< Hits in the silent measures
		std::map<int, Stats> pads;			///< One for each type of pad
		std::vector<double>	differences;	///< One for each counted hit
		int					division;		///< Count of notes for each beat
		int					betweenCount;	///< Hits too far from a note, not counted
		bool				bMetronome;		///< Compared with the metronome, otherwise with the song
	};

	/// One hit
	struct Difference
	{
		size_t	rank;		///< In the order of addHit(), if no hit was forgotten since
		double	value;
		bool	bBetween;	///< Too far from a note: not counted in the report
	};

public:
	TimingStats();

	void clear();

	/// The hits can be added before the next beat, in any order
	void addHit(int time, int padType);

	/**
	 * A new start of the metronome is a new exercise: the previous hits are forgotten.
	 * The beats of a song are not used while the metronome is playing.
	 */
	void addBeat(int time, int type, int source);

	/// The hits of the previous song are forgotten
	void onSong();

	/// Added to the times of the beats of the songs
	void setSongOffset(int offset) {_songOffset = offset;}

	/// Same thing for the metronome
	void setMetronomeOffset(int offset) {_metronomeOffset = offset;}

	bool isEmpty() const {return _hits.empty() && _beats.empty();}

	Report compute() const;

	/// Each hit which can be compared with a note, also the ones which are between two notes
	std::vector<Difference> getDifferences() const;

	/// Hits needed to compute an offset
	static const int MIN_OFFSET_HITS = 16;

	/**
	 * Offset of the beats of the songs for which the average of the hits is 0. If several ones are possible, the nearest to the current offset.
	 * @return false if there are not enough hits, or if they are compared with the metronome
	 */
	bool findSongOffset(int& rOffset) const;

private:
	struct Hit
	{
		int time;
		int padType;
	};

	struct Beat
	{
		int		time;
		bool	bSilent;
	};

	/// Position of a hit between two beats
	struct Position
	{
		double	phase;		///< From 0 to 1, or outside before the first beat
		double	length;		///< Between the two beats
		int		padType;
		bool	bSilent;
		bool	bSilentEnd;	///< The next beat is silent
		int		onlyBeat;	///< The hit can only be compared with this beat (0 or 1), -1 for all the notes
	};

	std::vector<Position> getPositions() const;

	/**
	 * @return false if the hit has nothing to be compared with
	 * @param[out] rIndex Nearest note
	 * @param[out] rDifference From -0.5 to 0.5, relative to the duration of a note
	 */
	static bool compare(const Position& position, int division, int& rIndex, double& rDifference);

	/// @return the smallest count of notes for each beat which suits the hits
	static int findDivision(const std::vector<Position>& positions);

private:
	std::vector<Hit>	_hits;
	std::vector<Beat>	_beats;
	bool				_bMetronome;
	int					_songOffset;
	int					_metronomeOffset;
};
