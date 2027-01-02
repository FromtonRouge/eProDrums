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
#pragma once

#include "DrumKitMidiMap.h"
#include "ExercisePlayer.h"
#include "SessionReplay.h"
#include "Slot.h"
#include "SongChart.h"
#include "YargReplay.h"

#include <QtCore/QCoreApplication>
#include <QtCore/QDateTime>
#include <QtCore/QJsonObject>
#include <QtCore/QJsonValue>
#include <QtCore/QStringList>

#include <map>
#include <vector>

/**
 * Looks at a part of a session like a technician: double hits, very weak false hits, wrong states of the hi-hat, hits which are all
 * early or late, freezes of the computer. For each problem it looks for the setting which corrects it, and plays the same hits again with this setting
 * before it proposes it. Nothing changes in the application: the changes are applied by the caller.
 * What should have been played is known in the exercises, and in the songs of YARG which have a replay: the right notes are
 * counted again with each setting.
 */
class SessionAdvisor
{
	Q_DECLARE_TR_FUNCTIONS(SessionAdvisor)

public:
	/// A setting to change
	struct Change
	{
		enum Target
		{
			SLOT,				///< name: key of the setting, see SlotParameter
			TRIGGER,			///< name: the trigger, key: "minimum_velocity", "mask_time_ms", "retrig_window_ms" or "retrig_level"
			METRONOME_DELAY,	///< Delay of the sound of the clicks, in ms
			BEAT_OFFSET			///< Added to the beats of YARG, in ms
		};

		Target		target;
		QString		name;
		QString		key;
		QString		label;		///< For the user
		QJsonValue	before;
		QJsonValue	after;
		QString		beforeText;
		QString		afterText;
	};
	typedef std::vector<Change> Changes;

	enum Group
	{
		SETTINGS,	///< It has some changes
		MODULE,		///< To be changed on the drum module: eProDrums can't do it
		COMPUTER,	///< The computer or its link with the drum kit: eProDrums can't do it either
		PLAYING		///< No setting does better
	};

	struct Suggestion
	{
		Suggestion(): group(SETTINGS), count(0), gain(0), bGain(false), bIgnored(false), bConflict(false) {}

		QString				id;			///< The same in the next analysis, for example "double_hits:Snare Drum"
		Group				group;
		QString				title;
		QString				evidence;	///< What was seen
		QString				check;		///< What the same hits give with the changes, can be empty
		Changes				changes;
		std::vector<int>	times;		///< Some hits to look at, in ms
		QStringList			sources;	///< Exercises where it was seen, empty: in the hits of the session
		int					count;		///< Cases
		int					gain;		///< Right notes won in the exercises and in the songs with this suggestion alone
		bool				bGain;		///< The gain is known: an exercise or a song was played
		bool				bIgnored;	///< The user does not want it: not in the result of all the changes
		bool				bConflict;	///< Left aside: with the other changes, it gives a worse result
	};

	/// An exercise or a song played in this part of the session: what should have been played is known
	struct Reference
	{
		QString	name;
		int		begin;			///< In ms
		int		count;			///< Notes
		int		rightBefore;	///< For a song: counted by YARG
		int		rightAfter;		///< With all the changes which are not ignored. For a song it is an estimate: the drummer would not play exactly the same thing
		bool	bSong;
	};

	/// A freeze: all the hits played meanwhile come in the same instant, or only YARG stops and the hits have their right time
	struct Stall
	{
		enum Beats
		{
			BEATS_UNKNOWN,	///< No song at this time
			BEATS_STOPPED,	///< YARG stops too
			BEATS_REGULAR	///< Only the drum kit stops
		};

		int		time;		///< End of the freeze, in ms: when the hits come, or the last late beat of YARG
		int		silence;	///< Time without any message of the drum kit before, or without YARG, in ms
		int		hitCount;	///< Hits received together, or played meanwhile
		Beats	beats;
		QString	song;		///< Played at this time, can be empty
		bool	bTogether;	///< The hits come in the same instant
	};

	struct Exercise
	{
		QString			name;
		ExerciseTake	take;
	};

	/// A song played in YARG during the session, with what YARG has received and its rules
	struct Song
	{
		Song(): begin(0), end(0), mode(SongChart::PRO) {}

		QString				name;
		int					begin;	///< Time of the session when YARG has given its name, in ms
		int					end;	///< Time of its result
		int					mode;	///< See SongChart::Mode
		SongChart			chart;
		SongChart::Track	track;	///< The one which was played
		YargReplay::Player	player;
	};

	struct Input
	{
		Input(): begin(0), end(0), pKit(nullptr) {}

		MidiSession::List			messages;	///< The whole session
		int							begin;		///< Part to look at, in ms
		int							end;
		const DrumKitMidiMap*		pKit;
		Slot::Ptr					pSlot;
		SessionReplay::Settings		settings;
		std::vector<Exercise>		exercises;	///< Only the ones which begin in this part are used
		std::vector<Song>			songs;		///< Only the ones which end in this part are used
		QStringList					ignored;	///< Ids of the suggestions that the user does not want
		QDateTime					start;		///< Date of the time 0 of the session, not valid if it is not known
	};

	struct Result
	{
		Result(): begin(0), end(0), hitCount(0), stallPeriod(0) {}

		/// @return Changes of all the suggestions which are neither ignored nor left aside
		Changes getChanges() const;

		/// @return nullptr if there is none
		const Suggestion* find(const QString& id) const;

		QJsonObject toJson() const;

		int							begin;
		int							end;
		int							hitCount;
		std::vector<Suggestion>		suggestions;	///< The settings first, the best gain first
		std::vector<Reference>		references;
		std::map<QString, int>		counts;			///< Cases of each problem by id, also the ones which are too rare for a suggestion
		std::map<QString, QString>	titles;			///< Their names
		std::vector<Stall>			stalls;
		QStringList					songNames;		///< The other names of Suggestion::sources are exercises
		int							stallPeriod;	///< In ms, 0 if the freezes do not come back at a regular time
	};

	static Result analyze(const Input& input);

	/// What a trigger has sent in a part of a session
	struct PadCount
	{
		QString	trigger;
		int		hits = 0;		///< Not removed by the settings
		int		doubleHits = 0;	///< Same count as in the analysis, without the bursts: the ones which are not removed
		int		weakHits = 0;	///< Very weak false hits
		int		clipped = 0;	///< Hits at the maximum velocity
	};

	/// Only the counts of analyze() for each trigger, without looking for any setting: much faster. The triggers without a hit are not in the list
	static std::vector<PadCount> measure(const Input& input);

	/// The settings of a trigger are changed in the copy of the kit, the other ones in the slot and the settings
	static void apply(const Changes& changes, DrumKitMidiMap& rKit, Slot& rSlot, SessionReplay::Settings& rSettings);

	/// "3 min 20 s"
	static QString getDurationText(int ms);
};
