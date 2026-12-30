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

#include "SongPattern.h"

#include <QtCore/QByteArray>
#include <QtCore/QDateTime>
#include <QtCore/QJsonObject>
#include <QtCore/QString>
#include <QtCore/QStringList>

#include <functional>
#include <utility>
#include <vector>

class DrumSamples;
class Score;
struct SongReport;

/**
 * An exercise that the user plays in YARG: drums and metronome only, no music. YARG sees it as a song: song.ini, notes.mid with the
 * four lanes and the Elite Drums, and one sound file for each part of the drum kit. Its recipe is kept in its folder, to change it later.
 */
namespace YargExercise
{
	const int RESOLUTION = 480;		///< Ticks in a quarter note
	const int MIN_TEMPO = 50;
	const int MAX_TEMPO = 200;
	const int MAX_REPEATS = 16;		///< Of a part, or of the whole exercise
	const int MAX_RANDOM = 8;
	const int MAX_PARTS = 32;
	const int MAX_FILLS = 16;
	const int MAX_TEMPO_STEP = 20;
	const int MAX_MINUTES = 12;		///< Of an exercise: its sound is computed in memory
	const int GOOD_PERCENT = 90;	///< A part is mastered over it

	/// Name of the file of the recipe, in the folder of the exercise
	extern const char* const RECIPE_FILE;

	/// Puts a folder in the recycle bin. Only replaced by the tests
	extern std::function<bool(const QString&)> moveToTrash;

	/// What a drummer plays, as on a score
	enum Drum
	{
		KICK,
		SNARE,
		TOM_1,
		TOM_2,
		TOM_3,
		HI_HAT,
		OPEN_HI_HAT,
		HI_HAT_PEDAL,
		RIDE,
		LEFT_CRASH,
		RIGHT_CRASH,
		DRUM_COUNT
	};

	enum Force
	{
		GHOST,
		NORMAL,
		ACCENT
	};

	struct Note
	{
		int		tick = 0;		///< From the beginning of the bar
		int		drum = KICK;
		int		force = NORMAL;
		bool	bFlam = false;
		bool	bRoll = false;	///< One hit of a roll
	};

	/// Note of the four lanes of YARG
	struct LaneNote
	{
		int		tick = 0;
		int		pad = 0;		///< See SongChart::Pad
		int		force = NORMAL;
		bool	bRoll = false;
	};
	typedef std::vector<LaneNote> LaneNotes;

	struct Bar
	{
		int					beatCount = 4;
		int					beatUnit = 4;
		std::vector<Note>	notes;			///< Sorted
		bool				bLanes = false;	///< Real bar of a song: the four lanes are the ones of its author, the rules are not used
		LaneNotes			lanes;

		int getLength() const {return beatCount*4*RESOLUTION/beatUnit;}	///< In ticks
		int getBeatLength() const {return 4*RESOLUTION/beatUnit;}
	};

	struct Part
	{
		enum Kind
		{
			PATTERN,	///< Written by eProDrums around a pattern of the user
			SONG,		///< Real bars of a song
			FILL,		///< Invented
			EXERCISE	///< Of the list of exercises
		};

		int					kind = PATTERN;
		QString				key;			///< The same one for the same music: a proposed part is not added twice
		QString				name;
		QString				detail;			///< Where it comes from, for the user
		std::vector<Bar>	bars;
		int					repeatCount = 1;
		double				tempo = 0;		///< Where it comes from: of the song, or of the exercise. 0 if it is not known

		int getNoteCount() const;
		static QString getKindText(int kind);
	};

	/// What is between two parts, and before the first one
	enum Link
	{
		LINK_COUNT,		///< Nothing to play, the sticks are heard
		LINK_SILENCE,	///< Nothing to play, the metronome goes on
		LINK_GROOVE,	///< A simple groove to play
		LINK_NOTHING,
		LINK_TYPES
	};

	/// Everything to write the exercise again
	struct Recipe
	{
		QString				title;
		int					tempo = 100;		///< Quarter notes per minute
		std::vector<Part>	parts;
		int					link = LINK_COUNT;
		int					linkBars = 1;		///< 1, 2 or 4
		int					repeatCount = 1;	///< Of all the parts, in the same order
		int					randomCount = 0;	///< Random parts at the end: each part comes back once, in another order each time
		bool				bSolos = true;		///< Each part is a solo for YARG: it shows the percentage of the part
		int					tempoStep = 0;		///< bpm added at each repetition of a part
		bool				bListen = false;	///< Each part is heard once before it is played
		unsigned int		seed = 1;			///< Of the random parts

		bool isEmpty() const {return parts.empty();}
	};

	/// @return true if it has been changed: the values are put in their limits, and the parts without notes are removed
	bool check(Recipe& rRecipe);

	// ----- Parts

	/// A pattern in a simple groove, more and more often. A fill is also written with its pads in another order
	/// @param note Index of its most missed note, for its name. -1 if it is not known
	Part createPatternPart(const SongPattern& pattern, int note=-1);

	/// Two cymbals that the user mixes up: the hand moves from one to the other
	Part createCymbalPart(int firstPad, int secondPad);

	/**
	 * Short fills to read, invented: the first ones are the easiest ones.
	 * @param confusions Pads that the user mixes up: they come first in the fills
	 * @param seed Other fills with another number
	 */
	std::vector<Part> createFills(const std::vector<std::pair<int, int>>& confusions, int count, unsigned int seed);

	/**
	 * Real bars of a song, as its author wrote them for the four lanes. Its file is read.
	 * @param path Folder of the song, or file in a package
	 * @param difficulty See SongChart::Difficulty
	 * @param firstBar From 0
	 * @param pError Why there is no part
	 */
	bool createSongPart(const QString& path, const QString& songName, int difficulty, int firstBar, int barCount, Part& rPart, QString* pError=nullptr);

	/// The whole performance of a score drawn by LilyPond. @return false if it has no note for YARG
	bool createScorePart(const Score& score, const QString& name, Part& rPart);

	// ----- Four lanes

	/// What the rules change, or can not write
	struct Changes
	{
		int openHiHats = 0;		///< Written on the blue cymbal
		int keptHiHats = 0;		///< Open, but written on the yellow one: the blue cymbal is the ride in this part
		int flams = 0;			///< Written on two pads
		int pedals = 0;			///< Hi-hat pedal: no lane
		int removed = 0;		///< Two notes for the same color at the same time

		void add(const Changes& other);
		QStringList getTexts() const;	///< Sentences for the user, empty if nothing is changed
	};

	/**
	 * The four lanes of each bar, with the rules of the authors of the songs of Rock Band: open hi-hat on the blue cymbal if the part has no ride, flam on
	 * two pads, two crashes on the green and the yellow cymbals. The rules which change the notes for the comfort of the game are not used.
	 */
	std::vector<LaneNotes> toLanes(const Part& part, Changes* pChanges=nullptr);

	// ----- From the beginning to the end

	struct Segment
	{
		enum Type
		{
			COUNT,
			SILENCE,
			GROOVE,
			LISTEN,		///< The part is heard, there is nothing to play
			PLAY,
			END
		};

		int					type = SILENCE;
		int					part = -1;			///< Index in the recipe, also for a link: the part which comes after it. -1 at the end
		int					repeat = 0;			///< From 0, for PLAY
		bool				bRandom = false;	///< In a random part
		int					tempo = 100;
		int					firstBar = 0;		///< From 0, in the whole exercise
		int					startTick = 0;
		double				startTime = 0;		///< In s
		std::vector<Bar>	bars;				///< Empty bars for a silence or a count
		std::vector<LaneNotes> lanes;			///< Of each bar, for what is played

		bool isPlayed() const {return type==PLAY || type==GROOVE;}
		int getTickCount() const;
		double getLength() const;				///< In s
	};

	struct Layout
	{
		std::vector<Segment>	segments;
		int						barCount = 0;
		int						playedBarCount = 0;	///< Without the counts and the silences
		int						noteCount = 0;		///< Of the four lanes
		double					length = 0;			///< In s, at the end of the last bar
	};
	Layout createLayout(const Recipe& recipe);

	/// "6 parts, played 2 times, then 2 random parts: 168 bars, about 6 min 10 s."
	QString getSummary(const Recipe& recipe, const Layout& layout);

	/// "6 min 10 s"
	QString getLengthText(double seconds);

	/// Changes the repetitions of the parts to be as near as possible to this length, never over it if it is possible. @return false if nothing is changed
	bool fit(Recipe& rRecipe, double seconds);

	/// Drums for the four lanes and for the Elite Drums, beats, and names of the parts
	QByteArray createMidi(const Recipe& recipe);

	QJsonObject toJson(const Recipe& recipe);
	bool fromJson(const QJsonObject& object, Recipe& rRecipe);

	// ----- Files

	struct Result
	{
		QString	directory;
		QString	title;			///< With a number if another exercise has the same one
		int		noteCount = 0;
		int		barCount = 0;
		double	length = 0;		///< In s
	};

	/**
	 * It takes some seconds: not in the thread of the windows.
	 * @param sounds Name of the sounds for the user, kept with the recipe
	 * @param directory A new folder is created in it
	 * @param replaced Folder of the exercise which is written again, empty for a new one: it goes to the recycle bin
	 * @param progress From 0 to 100
	 * @return Error message, empty if the exercise is written
	 */
	QString write(const Recipe& recipe, const DrumSamples& samples, const QString& sounds, const QString& directory, const QString& replaced, Result& rResult,
		const std::function<void(int)>& progress=std::function<void(int)>());

	/// Two bars with all the pads, to hear the sounds. @return In stereo, see OpusFile
	std::vector<float> renderDemo(const DrumSamples& samples, int tempo);

	/// An exercise written in a folder of songs
	struct Info
	{
		QString		directory;
		QString		title;
		QDateTime	date;
		bool		bRecipe = false;	///< False for the songs made by the older versions: they can not be changed
		Recipe		recipe;
		QString		sounds;
		int			noteCount = 0;
		int			barCount = 0;
		double		length = 0;
		QByteArray	checksum;			///< Of its notes, as in the scores of YARG
	};

	/// @return true if this folder is an exercise written by eProDrums
	bool read(const QString& directory, Info& rInfo);

	/// The exercises of this folder, the last one first. A real song is never in the list
	std::vector<Info> list(const QString& directory);

	/// To the recycle bin, and only if it is an exercise written by eProDrums. @return Error message, empty if it is done
	QString remove(const QString& directory);

	/// LilyPond text of the whole exercise, read in its notes. @return Empty if it is not possible
	QString createScore(const Recipe& recipe, QString* pError=nullptr);

	// ----- Results

	struct PartResult
	{
		int noteCount = 0;
		int missedCount = 0;

		int getPercent() const {return noteCount>0 ? 100*(noteCount-missedCount)/noteCount : 0;}	///< Rounded down, as in YARG
		bool isGood() const {return noteCount>0 && getPercent()>=GOOD_PERCENT;}
	};

	/// One result for each part of the recipe, all its repetitions together. Empty if the report has no detail
	std::vector<PartResult> getResults(const Recipe& recipe, const SongReport& report);
}
