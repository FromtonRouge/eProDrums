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
#include "SongReport.h"

#include <QtCore/QString>
#include <QtCore/QStringList>

#include <utility>
#include <vector>

/**
 * Some bars of a song written as a LilyPond drum score, to work on them as an exercise.
 */
class SongPassage
{
public:
	enum Part
	{
		PART_ALL,
		PART_HANDS,
		PART_FEET
	};

	/// Time in s, and pad as in SongChart
	typedef std::vector<std::pair<double, int>> Notes;

	/// To practice some bars
	struct Exercise
	{
		QString	name;		///< "1. Hands only"
		QString	text;		///< Content of a file .ly
		int		tempo;
		int		repeatCount;
	};

	/// Note of a bar, see SongPattern
	struct PatternNote
	{
		int		position;	///< In units of SongPattern::BEAT, from the beginning of the bar
		int		pad;
		bool	bMissed;	///< Written with another color
	};
	typedef std::vector<PatternNote> PatternBar;

	/// @param track Also the one of the Elite Drums: open hi-hat, pedal, flams, two crashes
	/// @param firstBar From 0
	/// @param missed Notes written with another color, with the pads of the game
	SongPassage(const SongChart& chart, const SongChart::Track& track, int firstBar, int lastBar, const Notes& missed=Notes());

	/// Bars of 4/4 without a song. @param tempo Quarter notes per minute
	SongPassage(const std::vector<PatternBar>& bars, double tempo);

	/**
	 * The song is read again. The missed notes are orange.
	 * @param firstBar From 1, as in the report
	 * @param pError Why there is no exercise
	 * @return From the easiest one to the bars in the song, with the ones around them
	 */
	static std::vector<Exercise> createExercises(const SongReport& report, int firstBar, int lastBar, QString* pError=nullptr);

	/// Only to read these bars, at the tempo of the song. @return One score, or none with an error
	static std::vector<Exercise> createScore(const SongReport& report, int firstBar, int lastBar, QString* pError=nullptr);

	/// The song is read again, with the notes of this difficulty: the ones of the Elite Drums if the song has them. @return false if it is not possible
	static bool readSong(const SongReport& report, SongChart& rChart, SongChart::Track& rTrack, QString* pError=nullptr);

	/// Id of the song in the library, see SongHistory::getSongId()
	static QString getSongId(const SongReport& report);

	/// "Bars 20 to 23 (Chorus 1)", the name of the part is only known for the hardest bars of the report
	static QString getBarsText(const SongReport& report, int firstBar, int lastBar);

	/// Without the color of the missed notes, which are not the same ones each time that the song is played, and without the accents which the author did not write
	static QString removeMarks(const QString& text);

	static const int MAX_BARS = 16;

	/// Bars until the last note of the song
	static int getBarCount(const SongChart& chart, const SongChart::Track& track);

	/// Bars until the end of the music: the band can go on without the drums. 0 if there is nothing to play
	static int getSongBarCount(const SongChart& chart, const SongChart::Track& track);

	/// @return The score of a song without the bars of rest which end it: they don't change what there is to play
	static QString removeLastRests(const QString& text);

	/// @return true if there is something to play
	bool hasNotes(Part part) const;

	/// @return false if some notes are not exactly on a usual division of the beat: they are written on the nearest one
	bool isExact() const;

	/// Quarter notes per minute in the song, on average
	double getTempo() const {return _tempo;}

	/**
	 * @param tempo Written in the score
	 * @param songId To play the music of the song with the exercise, see Score::Song. Empty without it
	 * @param songTempo Tempo of the exercise at which the bars last as long as in the song
	 * @return Content of a file .ly
	 */
	QString getText(const QString& title, const QString& instructions, int tempo, Part part=PART_ALL, const QString& songId=QString(), double songTempo=0) const;

	/// In s in the song: beginning of each bar and end of the last one. Empty without a song
	const std::vector<double>& getTimes() const {return _times;}

	/// Comments of a score for the music of its song, empty if something is missing
	static QString writeSong(const QString& songId, double songTempo, const std::vector<double>& times, size_t barCount);

	/// Written notes of a bar, the feet are the second voice. A very long bar of the song is written as several ones
	struct WrittenBar
	{
		quint32	start;		///< In ticks
		quint32	end;
		double	first;		///< Place in the song, in bars from 0
		double	last;
		int		beatCount;
		int		beatUnit;
		bool	bEmpty;
		QString	hands;
		QString	feet;
	};
	std::vector<WrittenBar> getWrittenBars() const;

private:
	static std::vector<Exercise> create(const SongReport& report, int firstBar, int lastBar, bool bScore, QString* pError);

	struct Hit
	{
		double		position;		///< In units, from the beginning of the bar
		QStringList	drums;			///< For LilyPond
		QStringList	graces;			///< Drums of a flam: a small note before this one
		bool		bAccent;
		QStringList	accents;		///< Drums which are louder than the others of this chord

		QString write(const QString& length) const;
	};
	typedef std::vector<Hit> Hits;

	struct Bar
	{
		quint32	start;		///< In ticks
		quint32	end;
		double	first;		///< In bars of the song
		double	last;
		int		beatCount;
		int		beatUnit;
		int		beatLength;	///< In units
		int		length;		///< In units
		Hits	hands;
		Hits	feet;
	};

	Hits quantize(const Hits& hits, const Bar& bar);
	void addCrashAccents();
	static QString write(const Bar& bar, const Hits& hits, char rest);

	std::vector<Bar>	_bars;
	std::vector<double>	_times;
	double				_tempo;
	bool				_bExact;
};
