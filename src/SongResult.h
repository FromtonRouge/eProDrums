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
#include <QtCore/QDateTime>
#include <QtCore/QJsonObject>
#include <QtCore/QString>

#include <functional>
#include <vector>

/**
 * Result of a song played with the drums in YARG. YARG does not send it: it writes it in its score database, and in the replay of the song.
 */
struct SongResult
{
	SongResult(): percent(0), rightCount(0), noteCount(0), extraHitCount(-1), score(0), stars(0), instrument(-1), difficulty(-1), speed(1), bFullCombo(false), previousBest(-1) {}

	/// The same song, with the same instrument, difficulty and speed
	struct Attempt
	{
		QDateTime	date;
		double		percent;
		QString		key;	///< See getKey()
	};

	bool isValid() const {return noteCount>0;}

	/**
	 * Last result written by YARG between two dates. Nothing is changed in the files of YARG. Can be slow with a shared folder of another computer.
	 * @param directory Folder of the saved data of YARG: each edition of the game has its own folder in it, the directory can also be one of them
	 * @return Not valid if there is none: YARG does not save the songs played slower than 100 %, and those with bots by default
	 */
	static SongResult read(const QString& directory, const QDateTime& from, const QDateTime& to);

	/// Dates of YARG: number of 100 ns since the year 1, local time
	static QDateTime fromTicks(qint64 ticks);

	/// @return The directory and its folders: each edition of the game has its own one
	static QStringList getEditions(const QString& directory);

	/// All the songs played with the drums in all the editions of YARG, the oldest one first. Without the extra hits and the previous attempts
	static std::vector<SongResult> readAll(const QStringList& directories);

	/**
	 * Copy of the score database of an edition of YARG with only the songs of these plays, and all their attempts. Nothing is changed in the files of YARG.
	 * @param plays Results read in this edition, the other ones are ignored
	 * @param isExported Which scores of these songs are kept, all of them without it
	 * @return Content of the file, empty if the scores can not be read
	 */
	static QByteArray exportScores(const QString& editionDirectory, const std::vector<SongResult>& plays, const std::function<bool(const SongResult&)>& isExported=std::function<bool(const SongResult&)>());

	/// @param index 0 for the last song played with the drums, 1 for the one before... @return Not valid if there is none
	static SongResult readPlay(const QStringList& directories, int index);

	/// @param key See getKey(). @param rIndex See above, unchanged if this result is not found
	static SongResult readPlay(const QStringList& directories, const QString& key, int& rIndex);

	/// @return Like "99.1 %, 1650 of 1665 notes, 14 extra hits, 5 stars, Pro Drums Expert"
	QString getText() const;

	/// @return Like "Pro Drums Expert, speed 110 %"
	QString getModeText() const;

	/// @return Like "99.1 %", rounded down: 100 % only when all the notes are right
	QString getPercentText() const;

	/// For the assistants
	QJsonObject toJson() const;

	/// To save it in a session, on one line
	QString toString() const;
	static bool parse(const QString& text, SongResult& rResult);

	/// @return Always the same text for the same game, even if the scores are read again
	QString getKey() const;

	QString		song;			///< "Name - Artist"
	QDateTime	date;			///< Not saved in a session
	double		percent;		///< Computed by YARG
	int			rightCount;
	int			noteCount;
	int			extraHitCount;	///< Hits without a note, they break the combo. -1 if it is not known
	int			score;
	int			stars;			///< As in YARG: 1 to 5, 6 for the gold ones
	int			instrument;		///< As in YARG, -1 if it is not known
	static const int FOUR_LANE_DRUMS = 20;	///< Values of instrument
	static const int FIVE_LANE_DRUMS = 22;
	static const int ELITE_DRUMS = 23;
	static bool isDrums(int instrument) {return instrument>=FOUR_LANE_DRUMS && instrument<=ELITE_DRUMS;}
	int			difficulty;		///< As in YARG, -1 if it is not known
	double		speed;			///< 1 for the normal speed
	bool		bFullCombo;

	// Not saved in a session
	QString					title;				///< Of the song, without the artist
	QString					artist;
	QByteArray				checksum;			///< Of its notes, see SongChart::computeChecksum(). Empty in the first versions of YARG
	QString					editionDirectory;	///< Folder of this edition of YARG
	QString					replayPath;			///< Empty if there is no replay
	QString					profile;			///< Unique id of the profile of YARG, empty in its first versions
	QString					profileName;		///< Empty if it is not known
	std::vector<Attempt>	attempts;			///< The last ones, this one is at the end
	double					previousBest;		///< In percent, -1 for the first attempt
};
