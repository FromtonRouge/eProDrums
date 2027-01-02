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

#include "SongHistory.h"

#include <QtCore/QDate>
#include <QtCore/QDateTime>
#include <QtCore/QString>
#include <QtCore/QStringList>

#include <algorithm>
#include <array>
#include <map>
#include <unordered_map>
#include <vector>

/**
 * What the history of the songs says: where the user is compared with the other songs, the patterns missed in several songs, and what to play now.
 * Nothing is kept here, everything comes from SongHistory.
 */
namespace SongAnalysis
{
	/// Songs of a list
	enum Kind
	{
		PLAYED,
		NOT_PLAYED,	///< Never, with any drum kit
		ALL			///< Only the ones which were played if there is a number of days or a drum kit
	};

	/// For each technique of a song
	enum Contains
	{
		ANY,
		WITH,
		A_LOT,		///< More often than in three quarters of the songs which have it
		WITHOUT,
		CONTAINS_COUNT
	};

	/// The songs without any drum note can not be played: they are hidden if this difficulty is not chosen
	const int WITHOUT_DRUMS(7);

	/// All the plays if nothing is changed
	struct Filter
	{
		int			kind = PLAYED;
		QString		search;			///< Words of the title and the artist, without the accents
		QString		style;			///< Empty for all of them
		int			drums = -1;		///< Difficulty from 0 to 6, or WITHOUT_DRUMS
		int			tempo = -1;		///< See getTempoGroup()
		int			length = -1;	///< See getLengthGroup()
		std::array<int, SongTechniques::COUNT>	contains = {};	///< See Contains. The songs where it is not known are only in ANY
		int			elite = ANY;	///< ANY, WITH or WITHOUT: the songs which have a track for the Elite Drums
		int			days = 0;		///< 0 for all the plays
		QString		kit;			///< Empty for all the drum kits
		QStringList	songIds;		///< Empty for all the songs
		QDate		today = QDate::currentDate();

		/// Choices made in the box Contains
		int getContainsCount() const {return int(contains.size()-size_t(std::count(contains.begin(), contains.end(), int(ANY))))+(elite!=ANY);}
	};

	typedef std::vector<const SongHistory::Play*> Plays;

	/// The oldest one first, without the songs made by eProDrums
	Plays select(const SongHistory::Data& data, const Filter& filter);

	/// A song with all its plays, or a song which was never played with its estimate
	struct Song
	{
		const SongHistory::Song*	pSong = nullptr;
		SongResult					best;				///< With the hardest difficulty that was played, and the normal speed if possible
		int							playCount = 0;
		QDateTime					last;
		bool						bLevel = false;		///< The other songs of the same difficulty are known
		double						level = 0;			///< Best percentage compared with them
		QString						weakPoint;			///< Name of the pattern which is missed the most, can be empty
		QString						weakFamily;			///< See SongPattern::getFamily()
		int							weakCount = 0;		///< How many times it is in the song, only if it was never played
		bool						bEstimate = false;	///< Never played, but the user knows enough of its patterns
		double						estimate = 0;		///< Probable percentage in Expert

		bool isPlayed() const {return playCount>0;}
		bool hasPercent() const {return isPlayed() || bEstimate;}
		double getPercent() const {return isPlayed() ? best.percent : estimate;}
		int getMissedCount() const {return best.noteCount-best.rightCount;}

		/// Less than NEAR_COUNT notes
		bool isNearFullCombo() const {return !best.bFullCombo && getMissedCount()>0 && getMissedCount()<=NEAR_COUNT;}
		static const int NEAR_COUNT = 10;
	};

	class Profile;

	/// @param pProfile For the songs which were never played, computed with all the plays if it is missing
	std::vector<Song> getSongs(const SongHistory::Data& data, const Filter& filter, const Profile* pProfile=nullptr);

	/// Average of the best percentages, without the songs which were never played
	struct Group
	{
		QString	name;
		int		songCount = 0;
		double	percent = 0;
		bool	bWeak = false;	///< The lowest one, clearly under the average
	};

	/// The most played styles first
	std::vector<Group> getStyles(const std::vector<Song>& songs);
	std::vector<Group> getTempos(const std::vector<Song>& songs);

	const int TEMPO_COUNT(4);
	int getTempoGroup(double tempo);	///< -1 if it is not known
	QString getTempoName(int group);

	const int LENGTH_COUNT(3);
	int getLengthGroup(double length);	///< -1 if it is not known
	QString getLengthName(int group);

	const size_t MAX_TAGS(4);

	/// Compares how often a technique is played in a song with all the other songs
	class TechniqueLevels
	{
	public:
		explicit TechniqueLevels(const SongHistory::Data& data): _data(data) {}

		/// @param contains See Contains
		bool match(const SongHistory::Song& song, int technique, int contains) const;

		/// What makes this song different from the other ones, the most important first
		std::vector<int> getTags(const SongHistory::Song& song) const;

		/// @return See Contains: some techniques are always worth an icon, the other ones only if there is a lot of them
		static int getTagLevel(int technique);

	private:
		struct Level
		{
			bool	bKnown = false;
			double	middle = 0;	///< Times per minute
			double	high = 0;
		};
		const Level& get(int technique) const;

		const SongHistory::Data&						_data;
		mutable std::array<Level, SongTechniques::COUNT>	_levels;
	};

	enum Cause
	{
		COORDINATION,	///< Missed at any speed
		SPEED,			///< Right when it is slower
		TIMING,			///< The right pad, too early or too late
		TRANSITION,		///< Missed when it begins, right when it is repeated
		READING			///< Another pad was hit
	};
	QString getCauseText(int cause);

	enum Trend
	{
		NO_CHANGE,
		BETTER,
		WORSE
	};

	/// The bar of a song where a pattern was missed the most
	struct Place
	{
		QString	songId;
		int		bar;			///< From 0
		int		missedCount;
		int		instrument;		///< As in SongResult
		int		difficulty;
		double	tempo;
	};

	struct WeakPattern
	{
		QString				family;				///< See SongPattern::getFamily()
		SongPattern			pattern;			///< The most missed one of the family
		int					note = -1;			///< Index of its most missed note
		double				rate = 0;			///< Missed notes, from 0 to 1
		double				usualRate = 0;		///< Same number for the other notes of the same songs, at the same speed
		int					noteCount = 0;
		int					count = 0;			///< How many times it was played
		int					songCount = 0;
		int					trend = NO_CHANGE;
		double				previousRate = 0;	///< Before the last plays, only if there is a trend
		int					cause = COORDINATION;
		double				tempo = 120;		///< Where it is missed
		double				weight = 0;			///< The first one of the list is the greatest one
		std::vector<Place>	places;				///< The most missed ones first, one for each song

		QString getName() const {return pattern.getName(note);}
	};

	/**
	 * The patterns which are missed more often than the other notes played at the same speed. A bad day or one hard song is not enough.
	 * @param minSongCount In how many songs the pattern must be, less if there are not as many songs in the list
	 */
	std::vector<WeakPattern> findPatterns(const Plays& plays, int minSongCount=3);

	/// The same numbers for any pattern, even if it is well played. Its pattern is empty if it is not in these songs
	WeakPattern describe(const Plays& plays, const QString& family);

	/// How a pattern was played in these songs. The rate is 0 if there is no note
	struct Rate
	{
		int		noteCount = 0;
		int		songCount = 0;
		double	rate = 0;
		double	usualRate = 0;
	};
	Rate getRate(const Plays& plays, const QString& family, const QDateTime& from=QDateTime());

	/// A pad which is played instead of another one, in several songs
	struct Confusion
	{
		int	expected;
		int	played;
		int	count;
		int	songCount;
		QStringList songIds;

		QString getText() const; ///< "Tom 2 instead of tom 1"
	};
	std::vector<Confusion> findConfusions(const Plays& plays);

	/**
	 * What the user already plays well, and what they miss: enough to tell how a song that they have never played will be.
	 */
	class Profile
	{
	public:
		Profile() = default;
		explicit Profile(const Plays& plays);

		/// Enough songs were played
		bool isValid() const {return _bValid;}

		/// Fills the estimate and the weak point. They are kept: a profile is only used with the songs of its plays
		void estimate(Song& rSong) const;

		/// Probable missed notes of a beat, from 0 to 1. @param pKnown The user has played this pattern
		double getRate(const SongBeats::Row& row, bool* pKnown=nullptr) const;

		/// The ones of findPatterns()
		const std::vector<WeakPattern>& getPatterns() const {return _patterns;}

		/// Average of the best percentages
		double getLevel() const {return _level;}

		static const int MIN_SONGS = 5;

	private:
		struct Family
		{
			double	notes = 0;
			double	ratio = 1;							///< Compared with the other notes at the same speed
			double	ratios[SongBeats::SPEED_COUNT];
		};

		struct Estimate
		{
			bool	bKnown = false;
			double	percent = 0;
			int		pattern = -1;	///< Weak point, in _patterns
			int		count = 0;
		};
		Estimate estimate(const SongHistory::Song& song) const;

		bool						_bValid = false;
		double						_level = 0;
		double						_rates[SongBeats::SPEED_COUNT] = {};	///< Usual missed notes, from 0 to 1
		std::unordered_map<QString, Family>	_families;
		std::vector<WeakPattern>	_patterns;
		mutable std::unordered_map<QString, Estimate>	_estimates;	///< By song
	};

	/// A song to try, and why
	struct Suggestion
	{
		Song	song;
		double	similarity = 0;	///< From 0 to 1
		QString	reason;
		bool	bPattern = false;	///< The reason is the weak point of the song
	};

	/// How many times a pattern is in a song
	int count(const SongHistory::Song& song, const QString& family);

	/// The songs with the closest rhythms, for one song. For several ones, also with the same style, tempo and difficulty
	/// @param songIds They are not in the result
	std::vector<Suggestion> findSimilar(const SongHistory::Data& data, const Profile& profile, const QStringList& songIds, int count, int kind=ALL);

	/// Songs which were never played: not too hard, and with a pattern that the user misses
	/// @param family Only the songs with this pattern, empty for any of them
	std::vector<Suggestion> findToProgress(const SongHistory::Data& data, const Profile& profile, const Filter& filter, int count, const QString& family=QString());

	/// Songs proposed for a setlist
	enum Proposal
	{
		TO_WORK_ON,		///< Under the usual level of the user
		ONE_PATTERN,	///< Songs with a pattern to work on
		NEAR_FULL_COMBO,
		FORGOTTEN,		///< Not played for a long time
		SESSION,		///< Easy songs, then songs to work on and new ones, then a favorite one
		NEW_SONGS,		///< See findToProgress()
		TECHNIQUE		///< Songs with fills, rolls... from the easiest one to the hardest one
	};
	QString getProposalName(int proposal, int technique=-1);

	/// @param family Pattern, only for ONE_PATTERN
	/// @param technique See SongTechniques, only for TECHNIQUE
	/// @param minutes Length of the setlist. @return Can be empty
	std::vector<Song> propose(const SongHistory::Data& data, const Filter& filter, int proposal, int minutes, const QString& family=QString(), const Profile* pProfile=nullptr, int technique=-1);

	const int FORGOTTEN_DAYS(60);
	const double USUAL_LENGTH(240); ///< In s, for the songs which are not found on this computer
}
