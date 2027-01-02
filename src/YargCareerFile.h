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

#include <QtCore/QDateTime>
#include <QtCore/QSet>

#include <functional>

/**
 * Copies the careers in YARG 0.16 and later: one file for each of them, in custom/careers. YARG reads these files when it starts, and writes
 * them again when it is closed. Its own progress is in its scores, and follows the ids of the career, of its tiers and of its songs.
 */
namespace YargCareerFile
{
	/// Folder of the careers, in the one of an edition of YARG
	QString getDirectory(const QString& edition);

	/// Same name as if YARG had created it
	QString getFileName(const YargCareer& career);

	/// @return Files of this career, more than one if its name has changed
	QStringList find(const QString& edition, const YargCareer& career);

	/// Folder of its pictures: YARG looks there, and nowhere else
	QString getPictureFolder(const QString& edition, const YargCareer& career);

	/// Another name when the picture changes. @param tier Index, or -1 for the whole career. @return Empty if eProDrums has no picture there
	QString getPictureName(const YargCareer& career, int tier);

	/// Removes the pictures of eProDrums, and not the other ones. @param kept Names of the ones which stay
	void removePictures(const QString& edition, const YargCareer& career, const QStringList& kept);

	/// What the user has added in YARG (pictures, rewards) stays. @return Error message, empty if it is written
	QString write(const QString& edition, const YargCareer& career);

	/// @return Error message, empty if YARG does not have this career any more
	QString remove(const QString& edition, const YargCareer& career);

	/// @return true if YARG has this career with the same tiers and the same songs
	bool isUpToDate(const QString& edition, const YargCareer& career);
}

/// How far a player is in a career, with the scores of YARG
struct YargCareerProgress
{
	struct Song
	{
		int			stars = 0;			///< Best ones, from 0 to 5
		int			playCount = 0;		///< In this career
		double		percent = -1;		///< Best one with the drums, -1 if it is not known
		QDateTime	last;

		bool isFinished() const {return playCount>0;}
	};

	struct Tier
	{
		int					finishedCount = 0;
		int					stars = 0;
		int					missing = 0;	///< Stars or finished songs, before this tier opens
		bool				bOpen = false;
		double				percent = -1;	///< Average of the songs
		double				playedTime = 0;	///< In s
		std::vector<Song>	songs;			///< In the order of the career
	};

	QDateTime			started;		///< Not valid if the career was never played
	QDateTime			last;
	int					finishedCount = 0;
	int					stars = 0;
	int					openCount = 0;
	double				percent = -1;
	double				playedTime = 0;
	double				remainingTime = 0;	///< Songs which are not finished
	std::vector<Tier>	tiers;

	bool isStarted() const {return started.isValid();}

	/// @return Songs finished by anybody in this career, see YargCareer::Song::getYargId()
	static QSet<QString> readFinished(const QString& edition, const YargCareer& career);

	/// @param edition Folder of an edition of YARG. @param isMine The profile of YARG belongs to the player. The last save of this player is used
	static YargCareerProgress read(const QString& edition, const YargCareer& career, const std::function<bool(const QString& profile)>& isMine);
};
