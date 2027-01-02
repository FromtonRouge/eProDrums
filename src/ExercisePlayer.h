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

#include "LearnMetronome.h"
#include "MidiSession.h"
#include "Score.h"
#include "ScoreMatcher.h"
#include "Slot.h"
#include "SongAudio.h"
#include "SoundMixer.h"

#include <QtCore/QElapsedTimer>
#include <QtCore/QJsonObject>
#include <QtCore/QObject>
#include <QtCore/QPoint>
#include <QtCore/QTimer>

#include <algorithm>
#include <functional>
#include <map>
#include <memory>
#include <vector>

class DrumKitMidiMap;
class MidiEngine;
class MidiMessage;
class DrumSamples;
class ScoreDrums;
class SongMusic;

/**
 * An exercise played by the user: the messages of the drum kit can be played again with other settings.
 */
struct ExerciseTake
{
	ExerciseTake(): tempo(0), begin(0), end(0), firstMeasure(0), lastMeasure(-1), bPrecise(false), bNoPedal(false), bNoControl(false), missingSounds(0), bOneCrash(false) {}

	Score								score;
	double								tempo;		///< Quarter notes per minute
	int									begin;		///< In ms, end of the count
	int									end;
	int									firstMeasure;	///< Of the performance, from 0
	int									lastMeasure;	///< -1 if the whole score was played
	int									gapCount = 0;	///< Measures with only the clicks between two repetitions
	std::vector<ScoreMatcher::Expected>	expected;	///< All the repetitions of all the notes. The ones which were not played have no pad
	MidiSession::List					messages;	///< Received from the drum kit
	ScoreMatcher::ForceCheck			force;		///< Check of the accents and the ghost notes. Not saved: it is a choice of the user
	bool								bPrecise;	///< Time allowed around each note, see ScoreMatcher::Options. Not saved either
	bool								bNoPedal;	///< No trigger for the hi-hat pedal, see ScoreMatcher::Options. Not saved: it comes from the drum kit
	bool								bNoControl;	///< No controller for the hi-hat pedal, see ScoreMatcher::Options. Not saved either
	int									missingSounds;	///< Of the triggers, see ScoreMatcher::Options. Not saved either
	bool								bOneCrash;	///< Of the triggers too, see ScoreMatcher::Options. Not saved either

	bool isEmpty() const {return expected.empty();}

	/// Only some measures were played
	bool isPractice() const {return lastMeasure>=0;}

	/// @return true if the note must be played
	bool contains(const Score::Note& note) const;

	/// @return Number of complete repetitions
	int getPassCount() const;

	/**
	 * Real engine with a copy of the slot, nothing is sent to the game.
	 * @param[out] pPedal Positions of the hi-hat pedal, x: time in ms, y: 0 closed, 127 open
	 * @return Hits played after the count, also the removed ones
	 */
	std::vector<ScoreMatcher::Hit> play(DrumKitMidiMap& rKit, const Slot& slot, int buffer, std::vector<QPoint>* pPedal=nullptr) const;

	ScoreMatcher::Report compare(const std::vector<ScoreMatcher::Hit>& hits) const;

	/**
	 * @param time In ms, since the end of the count
	 * @param[out] pPass Repetition, from 0
	 * @return Moment of the performance
	 */
	double getMoment(double time, int* pPass=nullptr) const;

	/// @return Measure of a hit from 1, it goes on with the repetitions but without the clicks between them. @param time In ms, same clock as begin
	double getMeasurePosition(int time) const;

	/// @return true for a hit between two repetitions: nothing is written there. @param time In ms, same clock as begin
	bool isInGap(double time) const;

	QJsonObject toJson() const;

	/// @return Error message, empty if there is no error
	QString fromJson(const QJsonObject& object);
};

/**
 * Plays an exercise with the metronome and follows the user. It also works without the drum kit: there is only the cursor.
 */
class ExercisePlayer : public QObject
{
	Q_OBJECT

signals:
	void signalScoreChanged();
	void signalStateChanged();
	void signalReportChanged();
	void signalRhythmChanged(); ///< While playing, see getRhythm()

public:
	enum State
	{
		EMPTY,		///< No score
		READY,
		COUNTING,	///< Measure of count
		PLAYING,
		FINISHED
	};

	/// Where the user is in the score
	struct Position
	{
		int		count;		///< Beats before the first note, 0 if the exercise is started
		int		pass;		///< Repetition of the exercise, from 0
		double	moment;		///< See Score
	};

	static const int MIN_TEMPO = 30;
	static const int MAX_TEMPO = 300;

	ExercisePlayer(Metronome* pMetronome, MidiEngine* pEngine, QObject* pParent=nullptr);
	virtual ~ExercisePlayer();

	void setScore(const Score& score);
	const Score& getScore() const {return _score;}

	/// The result of another day, with its score
	void setTake(const ExerciseTake& take, const std::vector<ScoreMatcher::Hit>& hits);

	/// @param passCount Repetitions, 0 to play until stop()
	/// @param firstMeasure Of the performance, from 0
	/// @param lastMeasure -1 to play the whole exercise
	void start(double tempo, int passCount, int firstMeasure=0, int lastMeasure=-1);
	void stop();

	/// Time added to the clicks, see Settings::getMetronomeDelay()
	void setMetronomeDelay(int delay) {_metronomeDelay = delay;}

	/// Clicks chosen by the user for each time signature, empty for the default ones
	typedef std::function<QString(int beatCount, int beatUnit)> PatternFunction;
	void setPatternFunction(const PatternFunction& getPattern) {_getPattern = getPattern;}

	/**
	 * The same notes with other comments: the place of the bars in their song, for the music of the next start().
	 * The result which is shown keeps the times it was played with.
	 */
	void setSource(const QString& source);

	/// @return Sound files of a song, from its id: see Score::Song. Empty if the song is not found, or has no sound
	typedef std::function<SongAudio::Files(const QString& songId)> MusicFunction;
	void setMusicFunction(const MusicFunction& findMusic) {_findMusic = findMusic;}

	/// The music of the song is played without its drums, with an exercise which comes from a song. Used by the next start()
	void setMusic(bool state);
	bool isMusic() const {return _bMusic;}

	/// @param volume From 0 to 1, used at once
	void setMusicVolume(double volume);
	double getMusicVolume() const {return _musicVolume;}

	/// Volume of the drums of the song, from 0 to 1, used at once: 0 to play without them, more to hear what the drummer plays
	void setSongDrumsVolume(double volume);
	double getSongDrumsVolume() const {return _songDrumsVolume;}

	/// The music is played with the exercise which is started
	bool isMusicPlaying() const {return _pMusic!=nullptr && _bMusic;}

	/// Sounds of the drums of the score, see setDrumsVolume(). Null: nothing is heard. Used at once
	void setDrumSamples(const std::shared_ptr<const DrumSamples>& pSamples);

	/// Volumes and outputs of the music, see SoundMixer. Used by the next exercise which is played
	void setLevels(const std::shared_ptr<const SoundMixer::Levels>& pLevels) {_pLevels = pLevels;}
	bool hasDrumSamples() const {return _pSamples!=nullptr;}

	/// eProDrums plays the notes of the score, from 0 to 1. Used at once
	void setDrumsVolume(double volume);
	double getDrumsVolume() const {return _drumsVolume;}

	/**
	 * The score is only followed: there is the cursor, but nothing is compared, even if the drum kit is started. There is no result at the end.
	 * Used by the next start()
	 */
	void setFollowing(bool state) {_bFollowing = state;}

	/// Measures with only the clicks between two repetitions, for the next start()
	void setGap(int measureCount) {_gapCount = std::clamp(measureCount, 0, int(MAX_GAP));}
	int getGap() const {return _gapCount;}
	static const int MAX_GAP = 2;

	/// The clicks are only heard in the count and between the repetitions
	void setBarClicks(bool state) {_bBarClicks = state;}

	/// The count is heard even if the sound of the metronome is off: the other musicians start with it
	void setCountHeard(bool state) {_bCountHeard = state;}

	/// Key of the music of the song, in semitones from the original one. Used at once, the score does not change
	void setKey(int semitones);
	int getKey() const {return _key;}

	/// The current exercise, or the last one, is only followed
	bool isFollowed() const {return _bFollowed;}

	/// How the accents and the ghost notes are checked. The result is computed again
	void setForceCheck(const ScoreMatcher::ForceCheck& check);
	const ScoreMatcher::ForceCheck& getForceCheck() const {return _force;}

	/// The time allowed around each note is the one of the profile "Precision" of YARG, and not its default one. The result is computed again
	void setPreciseTime(bool state);
	bool isPreciseTime() const {return _bPrecise;}

	/// What the drum kit can't do is not checked. The result is computed again
	/// @param bNoPedal No trigger is the hi-hat pedal: its notes are not counted
	/// @param bNoControl The pedal has no midi controller: the state of the hi-hat is not checked
	void setKit(bool bNoPedal, bool bNoControl, int missingSounds=0, bool bOneCrash=false);
	bool isNoHiHatPedal() const {return _bNoPedal;}
	bool isNoHiHatControl() const {return _bNoControl;}
	int getMissingSounds() const {return _missingSounds;} ///< See ScoreMatcher::Options
	bool isOneCrash() const {return _bOneCrash;} ///< See ScoreMatcher::Options

	/// Hit at a moment when nothing is written
	struct RestHit
	{
		double	moment;	///< In the performance
		int		hit;	///< Index
	};

	/// @return The ones of the last repetition, like getLastResults()
	std::vector<RestHit> getLastRestHits() const;

	State getState() const {return _state;}
	bool isPlaying() const {return _state==COUNTING || _state==PLAYING;}

	/// The last exercise was stopped before its end by stop(), and not by its last repetition
	bool isStopped() const {return _bStopped;}
	Position getPosition() const;

	/// @return Place in the music of the song, in s. The beginning of the bars during the clicks. -1 if the score does not come from a song
	double getSongTime() const;
	static double toSongTime(const Score& score, double moment);
	int getPassCount() const {return _passCount;}	///< See start()

	/// Tempo and time signature of the measure being played
	const Rhythm& getRhythm() const {return _rhythm;}

	/// Only some measures are played
	bool isPractice() const {return _take.isPractice();}

	/// The hits of the drum kit are received
	bool isCompared() const {return _bEngine;}
	bool isEngineRunning() const;

	/// What was played, complete when the state is FINISHED
	const ExerciseTake& getTake() const {return _take;}
	const std::vector<ScoreMatcher::Hit>& getHits() const {return _hits;}

	/// All the repetitions
	const ScoreMatcher::Report& getReport() const {return _report;}

	/// Status of each note of the score for the last repetition while playing, the notes not played again keep their previous status
	std::vector<ScoreMatcher::Result> getLastResults() const;

public slots:
	void onMidiIn(const MidiMessage& message);
	void onMessage(const MidiMessage& message);	///< Hit sent or removed by the engine

private slots:
	void onBeat(qint64 time, int type);
	void onTimeout();

private:
	int getNow() const;
	int getMeasure(double now) const;			///< From 1, 0 for the count
	Rhythm createRhythm(int measure) const;		///< Without the choices of the user
	RhythmProgram createProgram(const Rhythm& userRhythm) const;
	int getScoreMeasure(int measure) const;		///< Index in the score, the count is like the first one
	double getTheoreticalTime(int measure) const;
	double getMeasureTime(int measure) const;	///< The measure 0 is the count
	double getTime(int pass, double moment) const;
	int getPassLength() const;					///< In measures
	int getCycleLength() const {return getPassLength()+_take.gapCount;}	///< With the clicks before the next repetition
	int getEndMeasure() const;					///< After the last repetition
	bool isGap(int measure) const;
	double getFirstMoment() const;
	double getLastMoment() const;
	void restart();
	void keepControls();
	void addPass();
	void computeExpected(int pass);
	void startMusic();
	void updateMusicVolume();
	void startDrums();
	void updateCompanion();
	void stopSounds();
	void finish();
	void updateReport();
	void setState(State state);

private:
	LearnMetronome		_metronome;
	Metronome*			_pMetronome;
	MidiEngine*			_pEngine;
	Score				_score;
	State				_state;
	bool				_bEngine;
	bool				_bStopped;		///< See isStopped()
	QElapsedTimer		_clock;			///< Without the engine
	QTimer				_timer;
	int					_metronomeDelay;
	double				_tempo;			///< At the beginning of the score
	double				_countDuration;	///< In ms
	std::vector<double>	_passTimes;		///< Beginning of each measure which is played, and end of the last one
	PatternFunction		_getPattern;
	int					_passCount;
	int					_startedPasses;	///< Their notes are expected
	Rhythm				_rhythm;
	std::vector<double>	_measures;		///< Times of the first beats, the count included
	std::vector<ScoreMatcher::Hit> _hits;
	ScoreMatcher::Report _report;
	bool				_bReportDirty;
	ScoreMatcher::ForceCheck _force;
	bool				_bPrecise;
	bool				_bNoPedal;
	int					_missingSounds;
	bool				_bOneCrash;
	bool				_bNoControl;
	ExerciseTake		_take;
	std::map<int, MidiSession::Message> _controls;	///< Last position of the pedal: when it is still, it sends nothing
	MusicFunction		_findMusic;
	bool				_bMusic;
	double				_musicVolume;
	double				_songDrumsVolume;
	std::shared_ptr<SongMusic> _pMusic;	///< Null without music
	std::shared_ptr<const SoundMixer::Levels> _pLevels = std::make_shared<SoundMixer::Levels>();
	std::shared_ptr<const DrumSamples> _pSamples;
	std::shared_ptr<ScoreDrums> _pDrums;	///< Null if nothing is played, or without samples
	double				_drumsVolume;
	bool				_bFollowing;	///< For the next start()
	bool				_bFollowed;
	int					_gapCount = 0;	///< For the next start()
	int					_key = 0;
	bool				_bCountHeard = false;
	bool				_bBarClicks = true;
};
