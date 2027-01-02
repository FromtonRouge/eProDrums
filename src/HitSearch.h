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

#include "SessionAdvisor.h"

#include <QtCore/QCoreApplication>
#include <QtCore/QString>
#include <QtCore/QStringList>

#include <functional>
#include <map>
#include <vector>

/**
 * Finds some hits in a session: too close, very weak, removed, far from the beats, wrong for YARG...
 * All the searches look at the hits sent to the game with the current settings, except the one of the removed hits.
 */
class HitSearch
{
	Q_DECLARE_TR_FUNCTIONS(HitSearch)

public:
	enum Kind
	{
		CLOSE,		///< Several hits of a trigger, each one just after the previous one
		WEAK,
		STRONG,
		REMOVED,	///< By the settings of eProDrums
		TOGETHER,	///< Two triggers nearly at the same time
		ALONE,		///< Nothing else is played before nor after
		OFF_BEAT,	///< Early or late
		YARG_ERROR,	///< Missed notes and extra hits of the songs

		// Hi-hat: see isHiHatKind()
		OPEN_CLOSED,
		FALSE_PEDAL,	///< Hits of the pedal without the movement of the foot
		HOLE,			///< One hit is missing in a regular run
		UNEVEN_HANDS,	///< One hit in two is weaker in a fast run
		KIND_COUNT,
		SUGGESTION = KIND_COUNT	///< The hits of a suggestion of the analysis: not a search of the user
	};

	enum Side
	{
		EARLY_AND_LATE,
		EARLY,
		LATE
	};

	enum Error
	{
		ALL_ERRORS,
		MISSED_NOTES,
		EXTRA_HITS
	};

	enum HiHat
	{
		OPEN_HITS,
		HALF_OPEN_HITS,
		CLOSED_HITS,
		ONE_AMONG_OTHERS,	///< Only one open hit between closed ones, or the opposite
		NEAR_LIMIT			///< The pedal is near the position which opens the hi-hat
	};

	struct Query
	{
		/// With the usual values of this kind of search
		explicit Query(Kind kind=CLOSE);

		Kind	kind;
		QString	trigger;			///< Empty: all of them
		QString	otherTrigger;		///< TOGETHER: same thing
		int		hiHat;				///< OPEN_CLOSED
		int		difference;			///< NEAR_LIMIT: less than this distance. UNEVEN_HANDS: at least, between the velocities
		int		time;				///< In ms. CLOSE, TOGETHER and UNEVEN_HANDS: less than this time. OFF_BEAT: at least. ALONE: silence on each side
		int		minimumVelocity;	///< CLOSE: of one of the hits after the first one. TOGETHER: of the weaker hit
		int		maximumVelocity;
		int		reason;				///< REMOVED: see MidiMessage::IgnoreReason, 0 for all of them
		int		side;
		int		error;
		int		begin;				///< In ms
		int		end;				///< The whole session if it is before begin
	};

	/// A song played in the session
	struct Song
	{
		QString	name;		///< Can be empty
		int		begin;		///< In ms
		int		end;
		int		result;		///< Time of its result, -1 if it was not played until its end
	};

	struct Item
	{
		int					begin = 0;		///< In ms
		int					end = 0;		///< Same as begin for only one hit
		SessionReplay::List	hits;			///< Empty for a missed note
		std::vector<int>	pads;			///< Types of pads, for the graph
		QString				text;			///< What was found
		QString				song;			///< Empty if there is none
		int					bar = 0;		///< From 1, 0 if it is not known
		int					around = 2000;	///< Duration to display in the graph, in ms
	};
	typedef std::vector<Item> Items;

public:
	/// The session is played again with these settings: fast, it can be done before each search
	void load(const MidiSession::List& messages, const DrumKitMidiMap& kit, const Slot& slot, const SessionReplay::Settings& settings);
	void clear();

	const std::vector<Song>& getSongs() const {return _songs;}
	const SessionReplay::List& getHits() const {return _hits;}

	/**
	 * For YARG_ERROR. To be called after load().
	 * @return false if the hits of YARG are not the ones of the session, or if its rules are not known: nothing can be said
	 */
	bool addErrors(const SessionAdvisor::Song& song);

	Items find(const Query& query) const;

	/// @return The hits of a suggestion, with the hit before for the double hits
	Items find(const SessionAdvisor::Suggestion& suggestion) const;

	/// "Close together"
	static QString getName(int kind);

	/// For the assistants: "close_together"
	static QString getKey(int kind);

	/// "1 min 20 s" is "0:01:20"
	static QString getTimeText(int ms);

	static bool isHiHatKind(int kind) {return kind>=OPEN_CLOSED && kind<KIND_COUNT;}

	/// @return Why this search is not possible with this drum kit, empty if it is
	static QString getProblem(int kind, const DrumKitMidiMap& kit);

	/// Same thing with what was received in the session. To be called after load()
	QString getSessionProblem(const Query& query) const;

private:
	struct YargError
	{
		int					time;	///< In the session, in ms
		int					hit;	///< In _hits, -1 for a missed note
		QString				pad;	///< Name of the note
		std::vector<int>	pads;	///< Types of the pads which play this note
		int					bar;
	};

	/// Position of the pedal which changes the state of the hi-hat
	struct Limit
	{
		int		position;
		bool	bOnlyAbove;	///< Under it, the hi-hat is closed for sure
	};

	bool isKept(int hit) const;
	QString getTrigger(int hit) const;		///< Name, or the note if it is not in the drum kit
	Item createItem(const std::vector<int>& hits) const;
	void setPlace(Item& rItem) const;		///< Song and bar
	QString getVelocities(const SessionReplay::List& hits) const;

	void findClose(const Query& query, int begin, int end, Items& rItems) const;
	void findTogether(const Query& query, int begin, int end, Items& rItems) const;
	void findOffBeat(const Query& query, int begin, int end, Items& rItems) const;
	void findErrors(const Query& query, int begin, int end, Items& rItems) const;

	// Hi-hat
	void loadHiHat(const Slot& slot, const std::vector<QPoint>& pedal);
	std::vector<int> getRegularHits() const;
	void findOpenClosed(const Query& query, int begin, int end, Items& rItems) const;
	void findFalsePedal(const Query& query, int begin, int end, Items& rItems) const;
	void findHoles(const Query& query, int begin, int end, Items& rItems) const;
	void findHands(const Query& query, int begin, int end, Items& rItems) const;

private:
	MidiSession::List		_messages;
	SessionReplay::Settings	_settings = {};
	SessionReplay::List		_hits;
	std::map<int, size_t>	_triggerOfNote;
	Trigger::List			_triggers;
	std::vector<Song>		_songs;
	std::vector<std::vector<int>> _measures;	///< For each song, its first beats of a measure, in ms
	std::vector<YargError>	_errors;
	std::vector<int>		_hiHat;		///< Hits of the hi-hat in _hits, without its pedal
	std::vector<QPoint>		_pedal;		///< See SessionReplay
	std::vector<Limit>		_limits;
};
