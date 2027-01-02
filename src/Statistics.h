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

#include "ExerciseReport.h"

#include <QtCore/QByteArray>
#include <QtCore/QCoreApplication>
#include <QtCore/QDateTime>
#include <QtCore/QString>

#include <map>
#include <vector>

struct sqlite3;

/**
 * Everything that was played in the exercises, in a SQLite database. Each note is kept: new statistics can be computed later with the old attempts.
 * The file stays on this computer.
 */
class Statistics
{
	Q_DECLARE_TR_FUNCTIONS(Statistics)

public:
	static const qint64 GUEST = 0;			///< Their attempts are never written
	static const qint64 FIRST_PLAYER = 1;	///< Has everything which was played before there were several players

	/// Someone who plays on this drum kit, see Players
	struct Player
	{
		qint64	id = 0;		///< Unique, also between two computers, except FIRST_PLAYER. 0 until it is written
		QString	name;		///< Empty for the only player of a computer
		QString	data;		///< JSON
	};

	struct Attempt
	{
		Attempt(): id(0), player(0), firstMeasure(0), lastMeasure(-1), duration(0), bIgnored(false), bIgnoredHere(false) {}

		qint64					id;
		qint64					player;			///< 0 for a new attempt: it is written for the current player
		QString					exercise;		///< Same key for the same score, see Exercises::getKey()
		QString					name;
		QDateTime				date;
		int						firstMeasure;	///< Of the performance
		int						lastMeasure;	///< -1 if the whole exercise was played
		int						duration;		///< In seconds
		QString					kit;
		QString					slot;
		ExerciseGoal			goal;
		ExerciseReport::Played	played;			///< No pass if it was stopped before the end
		bool					bIgnored;		///< Comes from another computer, where it was before a "Reset the Result". See isCounted()
		bool					bIgnoredHere;	///< Only because of a "Reset the Result" of the player who has received it: it counts again for another one

		bool isPractice() const {return lastMeasure>=0;}
	};

	/// Notes of an attempt which were played at the same speed, see TechniqueSpeed
	struct Speed
	{
		QString	technique;
		int		speed;
		int		count;
		int		missed;
	};

	struct AttemptSpeed
	{
		qint64	attempt;
		Speed	speed;
	};

	/// One expected note
	struct Note
	{
		int		pass;		///< From 1
		int		bar;		///< Number written on the score
		double	beat;		///< From 1
		QString	pad;
		QString	hiHat;		///< Expected state, empty for the other pads
		QString	status;		///< See ScoreMatcher::getStatusKey()
		bool	bPlayed;	///< The next values are known
		double	difference;	///< In ms, positive if the hit is late
		int		velocity;
		QString	playedPad;
		QString	playedHiHat;
	};

	/// What the user has decided for an exercise
	struct Mark
	{
		Mark(): bDone(false), lastIgnored(0) {}

		bool	bDone;			///< "Mark as Done": green even if it is not played
		qint64	lastIgnored;	///< "Reset the Result": the attempts until this id do not count anymore
	};
	typedef std::map<QString, Mark> Marks;	///< By exercise

	/// What the user wants to reach, see Objective. Only kept here
	struct ObjectiveRow
	{
		qint64		id = 0;		///< 0 until it is written
		qint64		player = 0;	///< Same thing as for an attempt
		QString		kind;
		QString		name;
		QString		data;		///< JSON
		QDateTime	created;
		QDate		reached;	///< Not valid until it is reached
	};

	/// A copy of the file
	struct Backup
	{
		QString		path;
		QDateTime	date;
		qint64		size;
	};

	/// What import() has found in the file of another computer
	struct Import
	{
		int		attemptCount = 0;	///< New ones
		int		knownCount = 0;		///< Already here
		int		ignoredCount = 0;	///< New ones which do not count for the result of their exercise: they are before a "Reset the Result"
		int		exerciseCount = 0;	///< Exercises of the new attempts
		int		doneCount = 0;		///< Exercises which are now "marked as done"
		QDate	first;				///< Of the new attempts
		QDate	last;
		std::vector<Player>		players;	///< Of the file
		std::map<qint64, int>	counts;		///< Attempts of each one of them in the file
	};

	/// Who the players of the file of another computer are here. The ones who are not in it are skipped, and a player without an id is created
	typedef std::map<qint64, Player> PlayerMap;

	static const int KEPT_BACKUPS = 10;	///< The most recent ones
	static const int KEPT_MONTHS = 12;	///< Then the oldest one of each month

	struct Day
	{
		QDate	date;
		int		duration;	///< In seconds
		int		attemptCount;
	};

	struct PadStats
	{
		QString	pad;
		int		count;
		int		right;
		double	average;	///< In ms, positive if the hits are late
		double	deviation;
	};

	/// The notes of a bar in some attempts
	struct BarStats
	{
		int	bar;			///< Number written on the score
		int	attemptCount;	///< Attempts with an error in this bar: a note which is not right, or a hit on a rest
		int	count;			///< Notes
		int	errorCount;
	};

	Statistics();
	~Statistics();

	static QString getDefaultPath();

	/// A damaged file is renamed, and replaced by a new one
	/// @return Message for the user, empty if everything is right
	QString open(const QString& path);
	void close();
	bool isOpen() const {return _pDatabase!=nullptr;}

	/// The first one first, never empty
	const std::vector<Player>& getPlayers() const {return _players;}
	const Player* findPlayer(qint64 id) const;

	/// Everything which is given by the other functions is their own, if it is not said otherwise
	/// @param id The first player if it is not known. GUEST: nothing is known, and nothing is written
	void setPlayer(qint64 id);
	qint64 getPlayer() const {return _player;}

	/// @param[in,out] rPlayer Replaces the one with the same id, or receives its new id
	QString writePlayer(Player& rPlayer);

	/// A copy of the file is made first
	/// @param giveTo Receives the attempts and the objectives, 0 if they are deleted
	/// @param pChanged Another player who changes with the removal, in the same transaction: the copy which is made before still has the previous one. Can be null
	QString removePlayer(qint64 id, qint64 giveTo, const Player* pChanged=nullptr);

	/// These attempts, of any player, were played by this one. They are removed if it is the guest
	QString giveAttempts(const std::vector<qint64>& attempts, qint64 player);

	/// @param[in,out] rAttempt Replaces the previous one if it has an id, or receives its new id
	/// @return Error message, empty if it is written
	QString write(Attempt& rAttempt, const std::vector<Note>& notes, const std::vector<Speed>& speeds=std::vector<Speed>());

	/// false after a "Reset the Result": the attempt is kept, but it is not in the result of its exercise anymore
	bool isCounted(const Attempt& attempt) const;

	/// The expected notes and the hits on the rests
	std::vector<Note> getNotes(qint64 attempt) const;

	/// Of all the attempts of the current player
	std::vector<AttemptSpeed> getSpeeds() const;

	/// The attempts of all the players which were written by a previous version: their speeds can be computed with getNotes()
	std::vector<qint64> getAttemptsWithoutSpeeds() const;
	QString setSpeeds(const std::map<qint64, std::vector<Speed>>& speeds);

	const std::vector<ObjectiveRow>& getObjectives() const {return getObjectives(_player);}
	const std::vector<ObjectiveRow>& getObjectives(qint64 player) const {return getData(player).objectives;}

	/// @param[in,out] rRow Replaces the one with the same id, or receives its new id
	QString writeObjective(ObjectiveRow& rRow);
	QString removeObjective(qint64 id);

	/// Folder of the copies, beside the file
	QString getBackupDirectory() const;

	/// The most recent one first
	std::vector<Backup> getBackups() const;

	/**
	 * Copies the file in getBackupDirectory(), then removes the oldest copies. Nothing is done if the last copy is the same file.
	 * @param bAlways false for the copy made when eProDrums starts: once a day at most
	 * @param pPath Receives the path of the copy, empty if nothing was written
	 * @return Error message, empty if there is no error
	 */
	QString backup(bool bAlways, const QDateTime& now=QDateTime::currentDateTime(), QString* pPath=nullptr);

	/// The current file is copied first: see backup(). @return Error message, empty if the backup is now the file
	QString restore(const QString& backupPath);

	/**
	 * Adds the attempts of another computer. The ones which are already here are skipped: the same file can be given twice.
	 * A copy of the current file is made first.
	 * @param path File of statistics, for example the one of an export. It is not modified
	 * @param bWrite false to know what would be added, without any change
	 * @param players Empty: everything is for the current player, or for the first one if it is the guest
	 * @return Error message, empty if it is done
	 */
	QString import(const QString& path, Import& rImport, bool bWrite=true, const PlayerMap& players=PlayerMap());

	/// All the attempts, the oldest one first
	const std::vector<Attempt>& getAttempts() const {return getAttempts(_player);}
	const std::vector<Attempt>& getAttempts(qint64 player) const {return getData(player).attempts;}

	/// Also the ones of the other players
	const Attempt* find(qint64 id) const;

	Mark getMark(const QString& exercise) const {return getMark(_player, exercise);}
	Mark getMark(qint64 player, const QString& exercise) const;

	/// @return Error message, empty if they are written
	QString setMarks(const Marks& marks);

	/// Of all the players
	/// @return 0 if there is no attempt
	qint64 getLastId() const;

	/// Since this day
	std::vector<Day> getDays(const QDate& since) const;

	/// Since this day, sorted from the worst to the best
	/// @param exercise Empty for all the exercises
	std::vector<PadStats> getPads(const QDate& since, const QString& exercise=QString()) const;

	/// The bars of these attempts, the first bar first
	std::vector<BarStats> getBars(const std::vector<qint64>& attempts) const;

	/// Same as getPads(), with the notes of these attempts
	std::vector<PadStats> getPads(const std::vector<qint64>& attempts) const;

	/// @param players Who is in the copy, with the name and the data to write
	/// @return Copy of the file for another computer, empty if there is nothing
	QByteArray getContent(const std::vector<Player>& players) const;

private:
	/// What belongs to one player
	struct PlayerData
	{
		std::vector<Attempt>		attempts;
		Marks						marks;
		std::vector<ObjectiveRow>	objectives;
	};

	Statistics(const Statistics&);
	Statistics& operator=(const Statistics&);

	/// @return false if the file is damaged
	bool openFile(const QString& path, QString& rError);
	void read();
	const PlayerData& getData(qint64 player) const;
	bool isEmpty() const;
	QString getError() const;
	static QString getGuestError();
	static QByteArray serialize(sqlite3* pDatabase);
	std::vector<AttemptSpeed> readSpeeds(bool bAllPlayers) const;

	/// Without a transaction
	bool insertPlayer(Player& rPlayer);
	bool moveAttempt(const Attempt& attempt, qint64 player);
	bool lowerMarks();

	/// Without a transaction. @param bSpeeds The speeds are known: false for an attempt of a previous version
	bool insert(Attempt& rAttempt, const std::vector<Note>& notes, const std::vector<Speed>& speeds, bool bSpeeds);
	bool insertSpeeds(qint64 attempt, const std::vector<Speed>& speeds);

private:
	sqlite3*					_pDatabase;
	QString						_path;
	std::vector<Player>			_players;
	std::map<qint64, PlayerData> _data;		///< By player
	qint64						_player;	///< The current one
};
