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

		bool isEmpty() const;

		/// "Work on: Fills, Triplets", "No Country, Pop"... One line for each kind of criterion
		QStringList getTexts() const;

		QList<int> getTechniques(int wish) const;
	};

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
	Criteria			criteria;
	int					unlock = STARS;
	int					stars = 3;			///< Needed for each song, on average
	int					finishedSongs = 4;	///< Needed in each tier
	std::vector<Tier>	tiers;
	QString				edition;			///< Folder of YARG where it was sent, empty if it is not there

	static QString createId();

	bool contains(const QString& songId) const;
	int getSongCount() const;
	QString getTierName(size_t tier) const;

	/// Needed to open a tier: stars, or finished songs, of all the tiers before. 0 for the first one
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

	/// @param tier -1 for all of them
	Numbers getNumbers(const SongHistory::Data& data, const SongAnalysis::TechniqueLevels& levels, int tier=-1) const;

	QJsonObject toJson() const;
	static YargCareer fromJson(const QJsonObject& object);
};
