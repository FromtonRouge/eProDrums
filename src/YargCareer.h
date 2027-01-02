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

#include "SongAnalysis.h"

#include <QtCore/QByteArray>
#include <QtCore/QJsonObject>
#include <QtCore/QString>
#include <QtCore/QStringList>

#include <array>
#include <map>
#include <vector>

class YargCareerLevels;

/**
 * A career for YARG made by eProDrums: songs in tiers, the next tier opens with the stars or the finished songs of the ones before.
 * It is kept here, and copied in YARG when the user wants to play it: see YargCareerFile.
 */
struct YargCareer
{
	static constexpr int MAX_TIERS = 12;
	static constexpr int MAX_SONGS = 20;		///< In a tier, when they are chosen by eProDrums
	static constexpr int MAX_STARS = 5;			///< Of a song
	static constexpr int MAX_DRUMS = 6;			///< Hardest difficulty written in a song

	/// For each technique
	enum Wish
	{
		ANY,
		WORK_ON,	///< As many songs as possible in each tier, see workCount
		AVOID,		///< No song with this technique
		WISH_COUNT
	};

	/// Which songs eProDrums can choose
	struct Criteria
	{
		std::array<int, SongTechniques::COUNT>	techniques = {};	///< See Wish
		int			workCount = 3;			///< Songs to work on in each tier
		int			minTempo = 0;			///< 0: no limit, as for the other ones
		int			maxTempo = 0;
		int			minLength = 0;			///< In minutes
		int			maxLength = 0;
		int			minYear = 0;
		int			maxYear = 0;
		int			kind = SongAnalysis::ALL;
		QStringList	moreStyles;				///< Chosen first
		QStringList	refusedStyles;
		bool		bTempoUp = false;		///< The tempo goes up with the tiers
		bool		bArtistOnce = true;
		bool		bElite = false;			///< Only the songs which have a track for the Elite Drums
		QString		onlyStyle;				///< Empty for all of them
		QString		onlyArtist;				///< Empty for all of them. Then an artist can come several times

		bool isEmpty() const;

		/// "Work on: Fills, Triplets", "No Country, Pop"... One line for each kind of criterion
		QStringList getTexts() const;

		QList<int> getTechniques(int wish) const;

		bool isArtistOnce() const {return bArtistOnce && onlyArtist.isEmpty();}
	};

	/// What changes from a tier to the next one
	enum Order
	{
		DIFFICULTY,
		YEARS,			///< From the oldest songs to today. In each tier, the easiest song is the first one
		MY_SONGS,		///< Songs of the user, of a setlist for example: they are only shared between the tiers
		ORDER_COUNT
	};

	/// Some songs after the last tier. YARG does not count their stars for the other tiers
	enum Bonus
	{
		NO_BONUS,
		CHALLENGE,		///< The hardest songs
		FAVORITES,		///< The songs that the user plays the most
		BONUS_COUNT
	};
	static constexpr int BONUS_SONGS = 3;

	/// Where the songs are played in YARG
	enum Venue
	{
		USUAL_VENUE,
		CHURCH,
		OUTDOOR_CONCERT,
		FESTIVAL,
		VENUE_COUNT
	};
	static QString getVenueName(int venue);

	/// Name for YARG, empty for the usual one
	static QString getVenueHint(int venue);

	struct Song
	{
		QString		songId;			///< See SongHistory::Song
		QByteArray	checksum;
		QString		title;
		QString		artist;
		double		length = 0;		///< In s
		bool		bChosen = false;	///< By the user: it stays when the other ones are chosen again

		Song() = default;
		explicit Song(const SongHistory::Song& song, bool bChosenByUser=false);

		QString getName() const {return artist.isEmpty() ? title : title+" - "+artist;}

		/// Same one as in YARG: its progress is found with it
		QString getYargId() const;
	};

	struct Tier
	{
		QString				id;		///< Never changes: the progress in YARG depends on it
		QString				name;	///< Empty for the usual one, see getTierName()
		std::vector<Song>	songs;
		bool				bBonus = false;
		int					minYear = 0;	///< Only for the order YEARS, set when the songs are chosen
		int					maxYear = 0;
		double				shift = 0;		///< Harder or easier than what was asked first, see YargCareers::getAdaptation()
		QString				message;		///< Written by the user, shown by YARG when the tier opens
		QString				usualMessage;	///< Written by eProDrums, see createMessage()
		int					venue = -1;		///< See Venue, -1 for the one chosen by eProDrums
		QString				picture;		///< File, empty for the covers of the songs

		QString				sentMessage;	///< Last ones written in the file of YARG: what is not from eProDrums stays there
		QString				sentVenue;

		const QString& getMessage() const {return message.isEmpty() ? usualMessage : message;}
	};

	enum Unlock
	{
		STARS,
		FINISHED_SONGS
	};

	QString				id;
	QString				name;
	int					tierCount = 6;		///< When the songs are chosen
	int					songCount = 5;		///< Same thing, in each tier
	int					firstDrums = 1;		///< Difficulty of the first tier
	int					lastDrums = 5;
	bool				bForMe = false;		///< The difficulty is the one of YargCareerLevels, not the one written in the songs
	int					order = DIFFICULTY;
	int					bonus = NO_BONUS;
	Criteria			criteria;
	int					unlock = STARS;
	int					stars = 3;			///< Needed for each song, on average
	int					finishedSongs = 4;	///< Needed in each tier
	std::vector<Tier>	tiers;
	QString				edition;			///< Folder of YARG where it was sent, empty if it is not there
	QString				adaptedTier;		///< Id of the last finished tier whose proposal was answered by the user, see YargCareers::getAdaptation()

	// What YARG displays
	bool				bPictures = true;	///< Behind the career, and when a tier opens
	bool				bMessages = true;
	bool				bVenues = true;
	QString				picture;			///< Behind the career: file, empty for the covers of the songs

	static QString createId();

	bool contains(const QString& songId) const;
	int getSongCount() const;
	QString getTierName(size_t tier) const;

	/// Without the bonus tier, which is always the last one
	size_t getTierCount() const;

	/// Difficulty wanted in a tier, or for one song of a tier if they are not all the same
	double getTarget(size_t tier, size_t song=0) const;

	/// @return See Venue: bigger and bigger at the end
	int getVenue(size_t tier) const;

	/// Needed to open a tier: stars, or finished songs, of all the tiers before, without the bonus. 0 for the first one
	int getUnlockCount(size_t tier) const;

	/// What is in a career or in a tier
	struct Numbers
	{
		int			songCount = 0;
		double		length = 0;			///< In s
		double		minLength = 0;
		double		maxLength = 0;
		int			notPlayedCount = 0;
		int			artistCount = 0;
		QStringList	styles;				///< The most frequent one first
		double		minTempo = 0;		///< 0 if it is not known
		double		maxTempo = 0;
		double		drums = -1;			///< Average difficulty, -1 if it is not known
		int			workCount = 0;		///< Songs with a technique to work on
		QList<int>	techniques;			///< What makes these songs different from the other ones, the most frequent first
	};

	/// @param tier -1 for all of them. @param pLevels Used if the difficulty is the one of the user
	Numbers getNumbers(const SongHistory::Data& data, const SongAnalysis::TechniqueLevels& levels, int tier=-1, const YargCareerLevels* pLevels=nullptr) const;

	/// What YARG can say when a tier opens. @param numbers Of this tier
	QString createMessage(size_t tier, const Numbers& numbers) const;

	QJsonObject toJson() const;
	static YargCareer fromJson(const QJsonObject& object);
};
