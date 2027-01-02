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

#include <QtCore/QByteArray>
#include <QtCore/QString>

#include <array>
#include <set>
#include <map>
#include <vector>

/**
 * Drum part of a song of YARG: a folder with song.ini and notes.mid or notes.chart, the same files in one file (see SngFile), or a song in a package for Rock Band (see ConFile). The notes are the ones that YARG gives to the player.
 */
class SongChart
{
public:
	/// As in YARG
	enum Difficulty
	{
		BEGINNER,
		EASY,
		MEDIUM,
		HARD,
		EXPERT,
		EXPERT_PLUS
	};

	enum Mode
	{
		FOUR_LANES,
		PRO,
		FIVE_LANES,
		ELITE			///< The drums of a real kit: the pads are the ones of ElitePad
	};

	/// As in YARG: also the order from the left to the right to choose the note which activates the star power
	enum Pad
	{
		KICK,
		RED,
		YELLOW,
		BLUE,
		GREEN,
		YELLOW_CYMBAL,
		BLUE_CYMBAL,
		GREEN_CYMBAL,
		PAD_COUNT,

		FIVE_YELLOW = 2, ///< A cymbal
		FIVE_BLUE = 3,
		FIVE_ORANGE = 4, ///< A cymbal
		FIVE_GREEN = 5
	};

	/// Pads of a track of the Elite Drums. The bass drum and the snare have the same numbers as in Pad
	enum ElitePad
	{
		ELITE_KICK,
		ELITE_SNARE,
		ELITE_HI_HAT,
		ELITE_LEFT_CRASH,
		ELITE_TOM_1,
		ELITE_TOM_2,
		ELITE_TOM_3,
		ELITE_RIDE,
		ELITE_RIGHT_CRASH,
		ELITE_HAT_PEDAL,
		ELITE_PAD_COUNT
	};

	/// Cymbal of a real kit, for a note of the four lanes
	enum Cymbal
	{
		CYMBAL_OF_COLOR,	///< Not known: the usual one of its color
		CYMBAL_HI_HAT,
		CYMBAL_RIDE,
		CYMBAL_LEFT_CRASH,
		CYMBAL_RIGHT_CRASH
	};

	struct Note
	{
		int		pad = KICK;
		bool	bAccent = false;
		bool	bGhost = false;
		bool	bActivator = false;	///< Starts the star power
		bool	bTremolo = false;	///< In a roll, on one pad
		bool	bTrill = false;		///< In a roll, on two pads
		bool	bLaneStart = false;	///< First note of the roll
		bool	bLaneEnd = false;
		bool	bKickLane = false;
		bool	bKickLaneStart = false;
		bool	bKickLaneEnd = false;
		bool	bFlam = false;		///< Elite Drums, or track of a score. On the bass drum: the two pedals together, in Expert+
		bool	bFlatFlam = false;	///< Elite Drums only: the two hands exactly together on the same pad, one hit is enough
		bool	bOpen = false;		///< Open hi-hat, or splash with the pedal. Elite Drums, or track of a score
		bool	bAnyHiHat = false;	///< Elite Drums only. Open or closed: the author lets the drummer choose
		int		cymbal = CYMBAL_OF_COLOR;	///< Track of a score only, as the next one: the cymbal hit by the drummer, whatever its color
		bool	bSecondHand = false;///< Other pad of a flam: the two pads are one drum for a drummer
		int		forcedColor = -1;	///< Color chosen by the author for the four lanes: 0 for red to 3 for green, -1 if there is none

		bool isLane() const {return bTremolo || bTrill;}
	};

	/// All the notes at the same time
	struct Chord
	{
		quint32				tick = 0;
		double				time = 0;			///< In s
		int					phrase = -1;		///< Star power phrase
		bool				bPhraseEnd = false;
		bool				bUnison = false;	///< This phrase is shared with another instrument: it fills the gauge twice
		bool				bFreeEnding = false;///< Big rock ending: the hits are free
		std::vector<Note>	notes;
	};

	struct Range
	{
		double start;	///< In s
		double end;
	};

	struct Track
	{
		std::vector<Chord>	chords;
		std::vector<Range>	endings;
		int					lastFree = -1;		///< Last chord of the first free ending
		bool				bFiveLanes = false;
		bool				bElite = false;		///< The pads are the ones of ElitePad

		int getNoteCount() const;

		/// Played with a foot
		bool isFoot(const Note& note) const {return note.pad==KICK || (bElite && note.pad==ELITE_HAT_PEDAL);}
	};

	struct Measure
	{
		quint32	start = 0;		///< In ticks
		quint32	end = 0;
		int		beatCount = 4;
		int		beatUnit = 4;
	};

	/// What the authors write for the drummer on the screen, or for other games. It does not change the notes
	struct Hints
	{
		static const int TOM_COUNT = 3;

		/// In ticks
		struct Part
		{
			quint32 start;
			quint32 end;
		};

		std::vector<quint32>	hiHatHits;		///< The hand is on the hi-hat, whatever the pad of the note
		std::vector<Part>		hiHatOpen;
		std::vector<quint32>	rideHits;
		std::vector<quint32>	crashHits[2];	///< The left one, near the hi-hat, then the right one, near the ride
		std::vector<quint32>	snareHits;		///< One for each hand: two at the same time are a flam
		std::vector<quint32>	tomHits[TOM_COUNT];	///< From the first tom to the floor tom
		std::vector<Part>		disco;			///< Marked by the author, in Expert: in the usual track or in the one of the Elite Drums
		std::vector<Part>		solos;
		bool					bDynamics = false;	///< The ghost notes and the accents are written
	};

	struct Section
	{
		double	time;		///< In s
		QString	name;		///< "Verse 1"
	};

	/// Syllable of the singer, with the signs of the game: see SongLyrics
	struct Lyric
	{
		double	time;		///< In s
		QString	text;
		double	end = -1;	///< Of its note. -1 if the file does not tell it
	};

public:
	/**
	 * Can be slow with a shared folder. Nothing is changed in the files.
	 * @param path Folder of the song, song in one file (see SngFile), or a file of a package. The first song if it is only the package
	 * @param pError Why the song can not be read
	 * @param bLyrics See getLyrics()
	 */
	static bool read(const QString& path, SongChart& rChart, QString* pError=nullptr, bool bLyrics=false);

	/// In the song.ini of the copy of a song which comes from a package for Rock Band: it is read with the rules of YARG for the packages
	static const char* const PACKAGE_KEY;

	/**
	 * To copy the notes of a song without its sound.
	 * @param path As for read()
	 * @param rFileName Name to give to the copy: notes.mid or notes.chart
	 * @param rbPackage true if the song is in a package for Rock Band, see PACKAGE_KEY
	 * @return Content of the file of the notes, empty if it can not be read
	 */
	static QByteArray readNotes(const QString& path, QString& rFileName, bool& rbPackage);

	/// @param path Folder of the song, or song in one file. @return Text of its song.ini, empty without it
	static QString readIni(const QString& path);

	/// Same checksum as in the scores and in the replays of YARG, empty if the file can not be read
	static QByteArray computeChecksum(const QString& path);

	/// Text of a file: the old ones are not in UTF-8
	static QString decode(const QByteArray& data);

	/// notes.mid, notes.midi or notes.chart, empty if the folder is not a song
	static QString findNotes(const QString& path);

	/// @param path Folder of a song, song in one file, or a package: each of its songs is compared. @return Path for read(), empty if the song is not there
	static QString findSong(const QString& path, const QByteArray& checksum);

	/**
	 * @param bAllActivators All the notes of the last chord of a fill start the star power, otherwise the one on the right
	 * @param bKicks False for the option of YARG without the bass drum
	 * @return Empty if this difficulty does not exist. With ELITE: without star power, and only if the song has a track for the Elite Drums
	 */
	Track getTrack(Mode mode, int difficulty, bool bAllActivators=false, bool bKicks=true) const;

	/// To write a score: the track of the Elite Drums if the song has one, because it is the nearest one to what a drummer plays. Never for the five lanes
	Track getScoreTrack(Mode mode, int difficulty, bool bKicks=true) const;

	/**
	 * The authors of a song for four lanes write an open hi-hat on the blue cymbal, a crash on any color, and a flam on two pads: the snare and the first tom, or two toms.
	 * Marks these notes for a score: cymbal, bOpen, bFlam and bSecondHand. The pads are not changed.
	 * Read in the moves of the drummer on the screen. Where they are not written, a flam on the snare is guessed, and nothing else.
	 * @param rTrack Of the Pro Drums. Nothing is done with the other ones
	 */
	void markScore(Track& rTrack) const;

	/**
	 * To analyze a song which has only a track for the Elite Drums: the notes that YARG gives to a player of the Pro Drums.
	 * The colors chosen by the author are used, and two notes never have the same color. A flam is an ordinary note. Not checked with what was played
	 */
	static Track toPro(const Track& elite);

	/// Notes of the track of the Elite Drums in Expert, 0 if the song has none
	int getEliteNoteCount() const {return int(_elite[DIFFICULTY_COUNT-1].notes.size());}

	/// Number of the measure from 0, with decimals
	double getMeasure(double time) const;

	/// @param index From 0. @return The nearest usual time signature if the measure is cut: it is not always the exact length
	Measure getMeasureAt(int index) const;

	/// In s
	double toTime(quint32 tick) const;

	/// Quarter notes per minute
	double getTempo(quint32 tick) const;

	/// Ticks in a quarter note
	int getResolution() const {return _resolution;}

	/// As in YARG: position in a measure, rounded: it decides when the star power ends
	quint32 getMeasureTick(double time) const;

	/// Count of units in one measure
	quint32 getMeasureResolution() const {return 4*_resolution;}

	const std::vector<Section>& getSections() const {return _sections;}
	const Hints& getHints() const {return _hints;}

	/// Where the music ends, in s: the drums often stop before. Told by the file of the notes, by song.ini, or else the last note of any instrument
	double getEnd() const {return _end;}

	/// Of the main singer, in the order of the song. Empty if they were not asked
	const std::vector<Lyric>& getLyrics() const {return _lyrics;}
	const std::vector<Range>& getLyricPhrases() const {return _lyricPhrases;}

private:
	enum Lane {LANE_RED, LANE_YELLOW, LANE_BLUE, LANE_ORANGE, LANE_GREEN, LANE_KICK};
	enum Type {PHRASE_STAR_POWER, PHRASE_FILL, PHRASE_ENDING, PHRASE_TREMOLO, PHRASE_TRILL, PHRASE_KICK_LANE};
	enum Drums {DRUMS_UNKNOWN, DRUMS_FOUR_LANES, DRUMS_FIVE_LANES};
	static const int DIFFICULTY_COUNT = 4; // From easy to expert
	static const int OTHER_COUNT = 10; ///< Instruments which are not drums, see findOther()

	struct RawNote
	{
		quint32	tick;
		int		lane;
		bool	bCymbal;
		bool	bPlus;		///< Second bass drum pedal
		bool	bAccent;
		bool	bGhost;
	};

	struct Phrase
	{
		quint32	tick;
		quint32	end;
		int		type;
	};

	struct Flip
	{
		quint32	tick;
		bool	bDisco;
		bool	bNoFlip;	///< Disco too, but the notes are already on the right pads
	};

	struct RawTrack
	{
		std::vector<RawNote>	notes;
		std::vector<Phrase>		phrases;
		std::vector<Flip>		flips;
	};

	struct EliteNote
	{
		quint32	tick;
		quint32	end;		///< The hi-hat is closed while the note of the pedal lasts
		int		pad;
		bool	bPlus;		///< Second bass drum pedal
		bool	bAccent;	///< A splash for the pedal
		bool	bGhost;		///< For the pedal: it only closes the hi-hat, there is nothing to play
		int		forcedColor;	///< As in Note
		bool	bStrict;	///< For the pedal: it is kept under a note of the hi-hat
	};

	struct EliteTrack
	{
		std::vector<EliteNote>		notes;
		std::vector<Hints::Part>	flams;
		std::vector<Hints::Part>	flatFlams;
		std::vector<Hints::Part>	anyHiHat;
		std::vector<Hints::Part>	disco;
	};

	struct Tempo
	{
		quint32	tick;
		double	time;
		double	secondsPerTick;
	};

	struct Signature
	{
		quint32	tick;
		quint32	measureTick;
		quint32	ticksPerMeasure;
		bool	bShort;			///< Only one measure, cut by the next signature
		int		beatCount;
		int		beatUnit;
	};

	class Midi;
	class Text;

	void addTempo(quint32 tick, double secondsPerQuarter);
	void addSignature(quint32 tick, int numerator, int denominator);
	void addText(quint32 tick, const QString& text);	///< Text of the drums: disco flip
	void addEvent(quint32 tick, const QString& text);	///< Sections and endings
	void finish();
	Track getEliteTrack(int difficulty, bool bKicks) const;
	/// @param name Of a midi track, or of a section of notes.chart without its difficulty. @return Index in _others, -1 for something else
	static int findOther(const QString& name);
	/// @return Star power phrases of the drums which are also the ones of another instrument, as YARG finds them
	std::set<const Phrase*> findUnisons(const std::vector<Phrase>& phrases) const;

	quint32 toMeasureTick(quint32 tick) const;

	int								_resolution = 480;
	int								_starPowerNote = 116;
	Drums							_drums = DRUMS_UNKNOWN;
	quint32							_snap = 0;			///< Greatest distance between the notes of a chord, in ticks
	std::array<RawTrack, DIFFICULTY_COUNT>	_tracks;
	std::array<EliteTrack, DIFFICULTY_COUNT>	_elite;
	std::array<std::vector<Hints::Part>, OTHER_COUNT> _others;	///< Star power of the other instruments
	std::vector<Phrase>				_eliteLanes;		///< Rolls of all the difficulties, the type is the pad
	std::vector<Hints::Part>		_eliteFills;		///< Only the ones of a free ending after finish()
	std::vector<Tempo>				_tempos;
	std::vector<Signature>			_signatures;
	std::vector<Section>			_sections;
	Hints							_hints;
	quint32							_endingEnd = 0;		///< Tick of the end of the first free ending
	std::vector<std::pair<quint32, QString>> _events;
	quint32							_lastNote = 0;		///< Tick of the last note of any instrument
	double							_soundLength = 0;	///< In s, 0 if song.ini does not tell it
	double							_delay = 0;			///< In s: the notes begin this time after the sound
	double							_end = 0;
	bool							_bLyrics = false;	///< They are asked
	std::vector<std::pair<quint32, QString>> _rawLyrics;
	std::vector<Hints::Part>		_rawPhrases;
	std::map<quint32, quint32>		_rawVocals;			///< Notes of the singer: start and end
	std::vector<Lyric>				_lyrics;
	std::vector<Range>				_lyricPhrases;
};
