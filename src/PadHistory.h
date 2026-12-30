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
#include <QtCore/QStringList>

#include <vector>

/**
 * State of the pads from one session to the next: for each recorded session, how many hits, double hits, very weak false hits and
 * hits at the maximum velocity each trigger has sent. A pad or a cable which gets worse is seen before it spoils a song.
 * The sessions of two drum kits are never compared. Kept in a small file on this computer.
 */
class PadHistory
{
public:
	struct Pad
	{
		QString	trigger;
		int		hits = 0;
		int		doubleHits = 0;
		int		weakHits = 0;
		int		clipped = 0;	///< Hits at the maximum velocity
	};

	struct Session
	{
		QString				id;			///< Name of its recording: the same session is written again while it grows
		QDateTime			date;		///< Of its beginning
		QString				kit;		///< Name of the drum kit of eProDrums
		int					duration = 0;	///< In s
		std::vector<Pad>	pads;

		int getHitCount() const;
		const Pad* find(const QString& trigger) const;
	};

	enum Kind
	{
		DOUBLE_HITS,
		WEAK_HITS,
		CLIPPED,
		KIND_COUNT
	};

	/// One session of the curve of a trigger
	struct Point
	{
		QDateTime	date;
		double		rate = 0;		///< For 1000 hits
	};

	/// A trigger of the last session compared with the sessions before
	struct Trend
	{
		QString	trigger;
		int		kind = DOUBLE_HITS;
		int		count = 0;			///< In the last session
		double	rate = 0;			///< For 1000 hits, in the last session
		double	usualRate = 0;		///< In the sessions before
		bool	bWorse = false;		///< Otherwise better
		std::vector<Point>	points;	///< The sessions which are compared, the oldest one first, the last session at the end
	};

	/// One line of the table of the last session
	struct Row
	{
		Pad		pad;
		bool	bUsual = false;				///< The sessions before have enough hits of this trigger
		double	usual[KIND_COUNT] = {};		///< For 1000 hits
	};

	/// What is known about a drum kit
	struct State
	{
		QString				kit;
		int					sessionCount = 0;	///< Long enough to be compared
		QDateTime			last;				///< Date of the last one, not valid if there is none
		std::vector<Trend>	trends;				///< The worse ones first
		std::vector<Row>	rows;				///< Triggers of the last session, the most played first

		/// Enough sessions to compare the last one
		bool isCompared() const {return sessionCount>=MIN_SESSIONS;}

		/// "Needs three sessions...", or what has changed
		QString getSummary() const;

		/// For the assistants
		QJsonObject toJson() const;
	};

	static const int MAX_SESSIONS = 200;		///< Kept in the file
	static const int MIN_SESSIONS = 3;			///< With the same drum kit: the last one and two before
	static const int MIN_SESSION_HITS = 200;	///< A shorter session says nothing
	static const int MIN_PAD_HITS = 50;			///< Of a trigger in a session
	static const int USUAL_SESSIONS = 10;		///< Before the last one

	static QString getDefaultPath();

	/// @return Error message, empty if the file is read or does not exist yet
	QString open(const QString& path);

	/// Replaces the session with the same id, or is added. The file is written
	/// @return Error message, empty if it is written
	QString record(const Session& session);

	/// The oldest one first
	const std::vector<Session>& getSessions() const {return _sessions;}

	/// Drum kits of the sessions, the one of the last session first
	QStringList getKits() const;

	/// @param kit Empty: the drum kit of the last session
	State getState(const QString& kit=QString()) const;

	/// "Snare Drum: 12 double hits for 1000 hits in the last session, 3 usually"
	static QString getText(const Trend& trend);

	/// "12", "3.3": for 1000 hits, with one decimal only when it says something
	static QString getRateText(double rate);

	static QString getKindName(int kind);

	/// @return Copy of the file for another computer, empty if there is nothing
	QByteArray getContent() const;

private:
	QString write() const;

private:
	QString					_path;
	std::vector<Session>	_sessions;
};
