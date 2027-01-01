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

#include "SongInfo.h"
#include "SongPattern.h"
#include "SongPlay.h"
#include "SongResult.h"

#include <QtCore/QJsonObject>
#include <QtCore/QString>
#include <QtCore/QStringList>
#include <QtGui/QColor>

#include <vector>

/**
 * What to know after a song of YARG: missed notes, extra hits, early or late hits, and the bars to work on.
 * Computed from the replay and from the notes of the song. Without them, only the result and the last attempts are known.
 */
struct SongReport
{
	/// Hits compared with their notes
	struct Timing
	{
		int		count = 0;
		double	average = 0;	///< In ms, positive: late
		double	deviation = 0;	///< In ms: regularity
	};

	/// Notes of a pad, or of a part of the song
	struct Group
	{
		int		noteCount = 0;
		int		rightCount = 0;
		int		extraHitCount = 0;
		Timing	timing;

		int getMissedCount() const {return noteCount-rightCount;}
		int getErrorCount() const {return getMissedCount()+extraHitCount;}
	};

	struct Pad : public Group
	{
		int pad = 0; ///< As in SongChart
	};

	/// Verse, chorus...
	struct Part : public Group
	{
		QString	name;
		double	start = 0;	///< In s
		double	end = 0;
		int		firstBar = 0;	///< From 1, 0 if it is not known
	};

	/// Some bars with several errors
	struct Passage : public Group
	{
		int		firstBar = 0;	///< From 1
		int		lastBar = 0;
		double	start = 0;		///< In s
		double	end = 0;
		QString	part;			///< Name of the part of the song, can be empty
	};

	struct Point
	{
		double	time = 0;	///< In s
		Timing	timing;
	};

	struct Error
	{
		double	time = 0;	///< In s
		int		bar = 0;	///< From 1
		int		pad = 0;
		bool	bExtraHit = false;
	};

	bool isValid() const {return result.isValid();}

	/**
	 * Can be long: it looks for the song in the folders of YARG.
	 * @param songPath Folder or package of the song if YARG has said it, checked before it is used
	 */
	static SongReport create(const SongResult& result, const QString& songPath=QString());

	/// Without any file
	/// @param pBeats Receives what was missed in each pattern
	static SongReport create(const SongResult& result, const SongChart& chart, const YargReplay& replay, SongBeats* pBeats=nullptr);

	/// Only for the history of the songs. The song is not searched: its path must be the right one
	static SongReport createBeats(const SongResult& result, const QString& songPath, SongBeats& rBeats);

	/// @param checksum See SongChart::computeChecksum(). @return Folder, or file in a package for Rock Band
	static QString findSong(const QStringList& directories, const QByteArray& checksum, const QString& name);

	/// @return Folders of the songs in the settings of YARG
	/// @param pbRead false if this edition of YARG has settings which can not be read now: its folders are not known
	static QStringList getSongDirectories(const QString& editionDirectory, bool* pbRead=nullptr);

	QString getPadName(int pad) const;
	static QColor getPadColor(int pad, bool bFiveLanes);

	/// What to work on, one sentence for each thing, the most important one first
	/// @param bPassages false without the hardest bars
	QStringList getAdvice(bool bPassages=true) const;

	/// "Bars 20 to 23 (Chorus 1)"
	static QString getBarsText(int firstBar, int lastBar, const QString& part);

	/// "4 missed notes, 1 extra hit"
	static QString getErrorText(const Group& group);

	/// @return Name of the part of the song at the beginning of this bar, can be empty
	QString findPart(double time) const;

	/// For the assistants
	QJsonObject toJson() const;

	/// Of the notes that were played, see SongInfo::getCharter()
	QString getCharter() const;

	SongResult				result;
	bool					bDetailed = false;	///< The notes were compared with the hits, with the same numbers as in YARG
	QString					problem;			///< Why it is not detailed
	int						mode = SongChart::PRO;
	QString					songPath;
	SongInfo				info;
	bool					bKicks = true;		///< False: played without the bass drum, an option of YARG
	int						longestStreak = 0;
	double					length = 0;			///< In s, time of the last note
	int						barCount = 0;		///< Bar of the last note, 0 if it is not known
	Timing					timing;
	std::vector<Pad>		pads;
	std::vector<Part>		parts;
	std::vector<Point>		points;				///< Early or late during the song
	std::vector<Error>		errors;				///< In the order of the song
	std::vector<Passage>	passages;			///< The hardest one first
};
