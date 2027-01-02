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

#include "YargCareer.h"

#include <QtCore/QSet>

/// A song, or all the songs of an artist, that the user never wants in a career
struct YargRefusal
{
	QString	songId;		///< Empty for an artist
	QString	title;
	QString	artist;

	QString getName() const {return songId.isEmpty() ? artist : artist.isEmpty() ? title : title+" - "+artist;}
	bool operator==(const YargRefusal& other) const {return songId==other.songId && (!songId.isEmpty() || artist.compare(other.artist, Qt::CaseInsensitive)==0);}
};

/**
 * Chooses the songs of a career: the difficulty goes up with the tiers, and each tier has different artists and styles. What the user
 * avoids is never there. What they want to work on is a wish: a rare technique does not exist in the easy songs.
 */
class YargCareerChooser
{
public:
	YargCareerChooser(const SongHistory::Data& data, const SongAnalysis::TechniqueLevels& levels, const YargCareer::Criteria& criteria, const std::vector<YargRefusal>& refusals);

	/// How many songs are possible for each difficulty
	std::array<int, YargCareer::MAX_DRUMS+1> getCounts() const;
	int getCount() const {return int(_candidates.size());}

	/// Fills all the tiers again. The songs chosen by the user stay. @param seed Another one for other songs
	void choose(YargCareer& rCareer, unsigned int seed) const;

	/// The song which goes the best in a tier, and which is not in the career
	/// @param replaced Index of a song of this tier, or -1. @param excluded Ids already refused by the user. @return Null if there is none
	const SongHistory::Song* findOne(const YargCareer& career, size_t tier, int replaced, const QSet<QString>& excluded) const;

private:
	struct Candidate
	{
		const SongHistory::Song*	pSong;
		QString						name;			///< The same one for the other versions of this song
		QString						artist;
		QString						style;
		double						tempoRank;		///< From 0 to 1, among the possible songs
		std::vector<bool>			work;			///< Techniques to work on, in the order of _work
		bool						bPreferred;		///< Of a style that the user likes
	};

	/// What is already in the career
	struct Context;

	const Candidate* find(const YargCareer& career, const Context& context, size_t tier, bool bWork, unsigned int seed) const;
	static QString getSongName(const QString& title, const QString& artist);

	const SongHistory::Data&	_data;
	QList<int>					_work;
	bool						_bMoreStyles;
	std::vector<Candidate>		_candidates;
};
