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

#include <vector>

/**
 * Replay of a song saved by YARG: all the hits received by the game, and the rules to compare them with the notes.
 */
class YargReplay
{
public:
	struct Hit
	{
		double	time;		///< In s, in the song
		int		pad;		///< As in SongChart, -1 if this pad does not exist in the song
		double	velocity;	///< From 0 to 1
	};

	/// How late or early a hit can be
	struct Window
	{
		/// @param distance Half of the time from the previous note to the next one
		double getLength(double distance) const;
		double getFront(double length) const;	///< Negative
		double getBack(double length) const;

		double	max = 0;	///< In s, with the part before and the part after the note
		double	min = 0;
		double	ratio = 1;	///< 1 if the two parts have the same length
		double	speed = 1;
		bool	bDynamic = false;
		double	slope = 0;
		double	scale = 1;
		double	gamma = 1;
	};

	struct Player
	{
		QString			name;
		int				instrument = -1;	///< As in SongResult
		int				difficulty = -1;
		bool			bAllActivators = false;
		bool			bKicks = true;
		bool			bLanes = true;		///< Rolls are easier
		bool			bNoOverlap = false;	///< No star power gained while it is active
		bool			bUnisonBonus = true;	///< Not in the replay, see SongPlay::findUnisonBonus()
		double			laneTime = 0;		///< In s, longest time between two hits of a roll
		double			laneProtection = 0;	///< In s, no extra hit near a roll
		Window			window;

		// Counted by YARG
		int				score = 0;			///< With the bonus of the solos
		int				rightCount = 0;
		int				noteCount = 0;
		int				extraHitCount = 0;
		int				longestStreak = 0;

		std::vector<Hit> hits;
	};

public:
	/// Only the players with drums are read. @param pError Why the replay can not be read
	static bool read(const QString& path, YargReplay& rReplay, QString* pError=nullptr);

	/// @return Player of a result of YARG, null if this replay is not the one of this result
	const Player* findPlayer(int instrument, int difficulty, int score, int rightCount, int noteCount) const;

	QString				song;
	QString				artist;
	QByteArray			songChecksum;	///< As SongChart::computeChecksum()
	double				speed = 1;
	double				length = 0;		///< In s
	std::vector<Player>	players;
};
