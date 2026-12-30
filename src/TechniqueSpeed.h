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
#include "SongHistory.h"
#include "Statistics.h"

#include <QtCore/QCoreApplication>
#include <QtCore/QDate>
#include <QtCore/QJsonObject>
#include <QtCore/QString>

#include <array>
#include <map>
#include <vector>

/**
 * How fast each technique is played with right notes: the cymbals of the beat, the snare, the toms, the bass drum.
 * The speed is always the tempo at which the notes would be sixteenth notes: eighth notes at 200 bpm are 100 bpm here,
 * and triplets of eighth notes at 120 bpm are 90 bpm. So songs and exercises with different rhythms can be compared.
 * Only the notes which have another note of the same technique near them have a speed: in the same beat for a song,
 * in the same repetition for an exercise.
 */
class TechniqueSpeed
{
	Q_DECLARE_TR_FUNCTIONS(TechniqueSpeed)

public:
	enum Technique
	{
		CYMBALS,	///< Hi-hat, ride and the other cymbals of the beat
		SNARE,		///< Several hits on the snare alone
		TOMS,		///< Fills: from the snare to a tom, or between the toms
		KICK,		///< Bass drum, with one or two pedals
		COUNT
	};

	/// What a note is played on
	enum Group
	{
		GROUP_CYMBAL,
		GROUP_SNARE,
		GROUP_TOM,
		GROUP_KICK,
		GROUP_NONE	///< Crashes of an exercise, pedal of the hi-hat: they have no speed
	};

	static const int STEP = 10;			///< In bpm: the speeds are grouped
	static const int MIN_SPEED = 40;
	static const int MAX_SPEED = 400;
	static const int MIN_NOTES = 40;	///< At a speed, to say something about it
	static const int MIN_PERCENT = 90;	///< Right notes: under it, the speed is too fast
	static const int MIN_DAYS = 30;		///< A week has too few notes: at least these days are read
	static const int MIN_SONG_NOTES = 24;	///< Of a song at its fastest speed
	static const int MAX_SONGS = 5;

	struct Hit
	{
		double	position;	///< In quarter notes
		int		group;
		bool	bMissed;
	};

	/// Technique and speed of a hit, COUNT if it has none
	struct Class
	{
		int	technique = COUNT;
		int	speed = 0;		///< Beginning of its group of STEP bpm
	};

	/// @param hits Of one beat of a song, or of one repetition of an exercise. @param tempo Quarter notes per minute
	static std::vector<Class> classify(const std::vector<Hit>& hits, double tempo);

	/// @param rSpeeds The hits which have a speed are added
	static void add(const std::vector<Hit>& hits, double tempo, std::vector<Statistics::Speed>& rSpeeds);

	/// The attempts written before the speeds were kept.
	/// @param beatUnit Of the time signature, 8 for 6/8: it is the unit of Statistics::Note::beat
	static std::vector<Statistics::Speed> fromNotes(const std::vector<Statistics::Note>& notes, double tempo, int beatUnit=4);

	/// What was played in a song. Without a play (see SongBeats::computeNotes()), nothing is missed
	static std::vector<Statistics::Speed> fromBeats(const SongBeats& beats);

	static int getGroup(Pad::Type pad);
	static int getGroup(const QString& padName);	///< See Pad::DICT_NAMES
	static int getSongGroup(int songPad);			///< See SongChart::Pad

	static QString getKey(int technique);
	static int fromKey(const QString& key);			///< COUNT if it does not exist
	static QString getName(int technique);

	/// What was played in a day
	struct Play
	{
		QDate							date;
		QString							kit;
		std::vector<Statistics::Speed>	speeds;
	};
	typedef std::vector<Play> Plays;

	/// A song which is a little faster than what the user plays well
	struct SongLine
	{
		QString	songId;
		QString	name;
		int		speed = 0;
		bool	bPlayed = false;
	};

	struct Level
	{
		int		technique = COUNT;
		int		noteCount = 0;
		int		comfort = 0;		///< Fastest speed with enough right notes, 0 if there is none
		int		comfortPercent = 0;	///< Right notes at this speed
		int		limit = 0;			///< Slowest speed above it with too many missed notes, 0 if there is none
		int		limitPercent = 0;
		int		fastest = 0;		///< Fastest speed with enough notes, 0 if there is none
		int		before = 0;			///< Same as comfort, in the period before. 0 if it is not known
		std::vector<SongLine>	songs;

		bool isKnown() const {return comfort>0;}
		QString getText() const;	///< "Right up to 150 bpm (93 %). At 170 bpm: 72 %"
		QJsonObject toJson() const;
	};

	/// One line of the chart
	struct Curve
	{
		int					technique = COUNT;
		std::vector<double>	speeds;	///< For each period, -1 if it is not known
	};

	struct Report
	{
		QDate				first;		///< Days which are read
		QDate				last;
		std::vector<Level>	levels;		///< One for each technique
		std::vector<Curve>	curves;		///< Only the techniques known in two periods or more

		bool isEmpty() const;			///< Nothing is known
		QJsonObject toJson() const;
	};

	/// Fastest speed of each technique in a song, 0 without it
	typedef std::array<int, COUNT> SongSpeeds;
	static SongSpeeds getSongSpeeds(const SongBeats& beats);

	/**
	 * @param first First day of the period: more days are read before it if it is shorter than MIN_DAYS
	 * @param kit Empty for all the drum kits
	 * @param periods First and last day of each point of the chart, can be empty
	 * @param songs Speeds of the songs, played or not: the ones to try. Can be empty
	 */
	static Report create(const Plays& plays, const QDate& first, const QDate& last, const QString& kit=QString(),
		const std::vector<std::pair<QDate, QDate>>& periods=std::vector<std::pair<QDate, QDate>>(),
		const SongHistory::Data* pData=nullptr, const std::map<QString, SongSpeeds>* pSongs=nullptr);

private:
	static Level getLevel(const Plays& plays, int technique, const QDate& first, const QDate& last, const QString& kit);
};
