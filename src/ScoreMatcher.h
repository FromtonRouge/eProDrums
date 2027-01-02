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

#include "Score.h"

#include <QtCore/QString>

#include <map>
#include <vector>

class MidiMessage;

/**
 * Compares the hits of the user with the notes of a score: missing hits, hi-hat not in the right state, early or late...
 */
class ScoreMatcher
{
public:
	/// A hit is compared with a note if it is nearer than this time, in ms. As the default profile of YARG for the drums: a window of 140 ms, half of it before the note
	static const int WINDOW = 70;

	/// The profile "Precision" of YARG for the drums: the whole window is from 130 ms, when the notes are far from each other, to 50 ms when they are near
	static const int PRECISE_MAX_WINDOW = 130;
	static const int PRECISE_MIN_WINDOW = 50;

	/// The first hit of a flam is this time before the second one, in ms
	static const int GRACE_TIME = 35;

	/// What is checked on the accents and the ghost notes. The user chooses it: the force of the hits is not the same with each drum kit
	struct ForceCheck
	{
		static const int MIN_GHOST_LIMIT = 10;
		static const int MAX_GHOST_LIMIT = 127;
		static const int MIN_ACCENT_PERCENT = 5;
		static const int MAX_ACCENT_PERCENT = 100;

		ForceCheck(): bChecked(true), ghostLimit(64), accentPercent(20) {}
		bool operator==(const ForceCheck& other) const {return bChecked==other.bChecked && ghostLimit==other.ghostLimit && accentPercent==other.accentPercent;}

		/// @param velocity Of the notes without an accent
		double getAccentLimit(double velocity) const {return (100+accentPercent)*velocity/100;}

		bool	bChecked;
		int		ghostLimit;		///< A ghost note must be softer than this velocity
		int		accentPercent;	///< An accent must be louder than the notes around, by this percentage
	};

	/// Note of the score, at the time when it must be played
	struct Expected
	{
		double			time;		///< In ms
		int				padType;
		Score::HiHat	hiHat;
		bool			bGrace;
		Score::Force	force;
		double			rollEnd;	///< Until this time, the other hits on this pad belong to the roll. 0 for the other notes
		DrumSound::Type	sound = DrumSound::NORMAL;
	};

	struct Hit
	{
		int				time;
		int				padType;	///< Pad which was hit
		int				sentPadType;///< Pad received by the game, it can be converted
		int				velocity;
		Score::HiHat	hiHat;		///< State of the hi-hat in the engine, HIHAT_ANY for the other pads
		int				ignoreReason;	///< See MidiMessage::IgnoreReason
		DrumSound::Type	sound = DrumSound::NORMAL;
		int				inputPadType = Pad::UNKNOWN;	///< Pad of the trigger. The element of the trigger can give another padType
	};

	enum Status
	{
		PENDING,		///< Not played yet
		RIGHT,
		WRONG_HIHAT,	///< On time, but open instead of closed...
		WRONG_PAD,		///< Another pad was hit at this time
		REMOVED,		///< eProDrums has not sent the hit
		MISSING,
		TOO_LOUD,		///< Right, but it is a ghost note
		TOO_SOFT,		///< Right, but it is an accent
		WRONG_SOUND,	///< The right pad at the right time, but not at the right place: the bow of the ride instead of its bell...
		STATUS_COUNT
	};

	struct Options
	{
		Options(): begin(-1e12), end(1e12), bPrecise(false), bNoPedal(false), bNoControl(false), missingSounds(0), bOneCrash(false) {}

		ForceCheck	force;
		double		begin;	///< Of the exercise, in ms: the user can play what they want before and after
		double		end;
		bool		bPrecise;	///< The window of each note is the one of the profile "Precision" of YARG, see getWindows()
		bool		bNoPedal;	///< No trigger of the drum kit is the hi-hat pedal: its notes are not counted
		bool		bNoControl;	///< The controller of the hi-hat pedal was never received: the state of the hi-hat is not known, so it is not checked
		int			missingSounds;	///< The ones that the triggers do not have, see DrumSound::getMissing(): these notes are normal ones
		bool		bOneCrash;	///< See DrumSound::isOneCrash(): where two crashes are written together, the left one is expected on the hi-hat
	};

	struct Result
	{
		Status	status;
		int		hit;		///< Index of the hit, -1 if there is none
		double	difference;	///< In ms, positive if the hit is late
	};

	struct Stats
	{
		Stats(): count(0), right(0), forceErrors(0), average(0), deviation(0) {}

		int		count;
		int		right;
		int		forceErrors;	///< Too loud, or not loud enough
		double	average;	///< In ms, only for the notes found
		double	deviation;
	};

	/// The same mistake, several times
	struct SoundError
	{
		int				instrument;
		DrumSound::Type	expected;
		DrumSound::Type	played;
		int				count;

		QString getText() const; ///< Like "Bell: 2 on the bow"
	};

	struct Report
	{
		Report(): saturatedCount(0), bOneCrash(false) {for (int& rCount : counts) {rCount = 0;}}

		std::vector<Result>		notes;			///< One for each expected note
		std::vector<int>		extraHits;		///< Indexes of the hits which are not in the score
		std::vector<int>		restHits;		///< The ones of extraHits where nothing is written: they are errors
		int						saturatedCount;	///< Accents which can't be compared: the notes around are already at the maximum
		int						counts[STATUS_COUNT];
		Stats					all;
		std::map<int, Stats>	pads;
		std::vector<SoundError>	soundErrors;	///< One for each kind of mistake
		std::vector<DrumSound::Type> missingSounds;	///< Written in the score, but not in the triggers
		bool					bOneCrash;		///< Some crashes are expected on the hi-hat, see Options::bOneCrash

		int getPlayedCount() const {return all.count;} ///< Without the pending notes

		/// A hit on a rest is an error like a missing note
		double getPercent() const {return all.count>0 ? 100.*all.right/(all.count+restHits.size()) : 0;}
	};

	/// @return false if the message is not a hit
	static bool read(const MidiMessage& message, Hit& rHit);

	/// The crashes are the same instrument
	static int getInstrument(int padType);

	/**
	 * @param expected Sorted by time
	 * @param now The notes after this time are pending if they are not played
	 */
	static Report compare(const std::vector<Expected>& expected, const std::vector<Hit>& hits, double now, const Options& options=Options());

	/**
	 * Time before and after each note where a hit is compared with it, in ms.
	 * @param bPrecise As the profile "Precision" of YARG: smaller when the notes around are near. false: WINDOW for all the notes
	 */
	static std::vector<double> getWindows(const std::vector<Expected>& expected, bool bPrecise);

	static QString getStatusKey(Status status);
	static QString getRestKey();	///< For a hit on a rest
	static QString getHiHatName(Score::HiHat state);

private:
	/**
	 * A note without a sign accepts all the sounds of its pad: the scores of the songs never write them. If the score also writes this sound, the user must choose.
	 * A rimshot is always a snare.
	 * @param writtenSounds One bit for each sound of the score
	 */
	static bool isRightSound(DrumSound::Type expected, DrumSound::Type played, int writtenSounds);
	static bool isRightHiHat(Score::HiHat expected, Score::HiHat played);
	/// Two crashes written together become a hi-hat and a crash. @param rNotes Of the score @return false if there is none
	static bool keepOneCrash(std::vector<Expected>& rNotes);
	static void checkForce(const std::vector<Expected>& expected, const std::vector<Hit>& hits, const ForceCheck& check, Report& rReport);
	static void findRestHits(const std::vector<Expected>& expected, const std::vector<Hit>& hits, const Options& options, Report& rReport);
};
