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

#include "AudioOutput.h"
#include "ClickPattern.h"
#include "MeasureMuting.h"
#include "MetronomeSounds.h"
#include "MidiClock.h"

#include <QtCore/QObject>
#include <QtCore/QString>
#include <QtCore/QTimer>

#include <functional>
#include <future>
#include <memory>
#include <mutex>
#include <vector>

/**
 * What the metronome plays.
 */
struct Rhythm
{
	static const int MIN_BPM = 20;
	static const int MAX_BPM = 400;
	static const int MIN_VOLUME = -60;

	struct Click
	{
		double position;	///< In beats since the beginning of the measure
		int sound;			///< Index in MetronomeSounds, -1 if it is silent
		int type;			///< See MidiSession::BeatType
	};

	Rhythm(): bpm(120), basis(1), beatCount(4), beatUnit(4), volume(-6), bSound(true) {}

	double bpm;
	double basis;		///< Note counted by the tempo, in quarter notes: 1.5 is a dotted quarter
	int beatCount;		///< Time signature: beatCount/beatUnit
	int beatUnit;		///< 1, 2, 4, 8, 16 or 32
	int volume;			///< In dB, MIN_VOLUME is silent
	bool bSound;		///< false to only have the beats in the graph
	std::string pattern;///< See ClickPattern, the default one is used if it is wrong
	MeasureMuting muting;

	/// @return true for 6/8, 9/8, 12/8...
	bool isCompound() const {return beatUnit>=8 && beatCount>3 && beatCount%3==0;}

	/// Note usually counted with this time signature: the dotted quarter in 6/8
	double getDefaultBasis() const {return isCompound() ? 12./beatUnit : 1;}

	/// Accents of the time signature
	ClickPattern getDefaultPattern() const;

	/// Always with the right number of beats
	ClickPattern getPattern() const;

	/// All the clicks of a measure, at least one
	std::vector<Click> getClicks() const;

	/// @return In seconds
	double getBeatLength() const {return 60/(bpm*basis)*4/beatUnit;}

private:
	/// @return See MidiSession::BeatType
	int getBeatType(int beat) const;
};

/**
 * Computes the sound: the clicks are placed on the exact sample.
 */
class MetronomeRenderer
{
public:
	/**
	 * @param offset Index of the first sample of the click
	 * @param type See MidiSession::BeatType and BEAT_SILENT
	 */
	typedef std::function<void(int offset, int type)> ClickHandler;

	MetronomeRenderer();

	/// Used from the next click, a new time signature begins with a new measure
	void setRhythm(const Rhythm& rhythm);

	/// Used at once
	void setSounds(const MetronomeSounds& sounds) {_sounds = sounds;}

	void render(float* pSamples, int count, int rate, const ClickHandler& clickHandler);

	/**
	 * Same thing with the tempo of a midi clock.
	 * @param time When the first sample will be heard
	 */
	void render(float* pSamples, int count, int rate, const ClickHandler& clickHandler, const MidiClock& clock, long long time);

private:
	struct Sound
	{
		int sound;		///< -1 if it is silent
		int position;	///< In samples since its beginning
	};

	typedef std::vector<std::pair<int, Sound>> NewSounds; ///< Offset of the first sample, sound

	/// @return The sound of a click, and its type for the handler
	std::pair<Sound, int> play(const Rhythm::Click& click, long long measure);
	void mix(float* pSamples, int count, int rate, NewSounds& rNewSounds);

private:
	Rhythm				_rhythm;
	std::vector<Rhythm::Click> _measure;	///< Clicks of the rhythm
	MetronomeSounds		_sounds;
	MeasureMuter		_muter;
	long long			_measureIndex;	///< Not used with the midi clock
	int					_nextClick;	///< Index in the measure
	double				_wait;		///< Time before the next click, in seconds
	std::vector<Sound>	_playing;	///< The ones not finished
	int					_startCount;	///< See MidiClock
	double				_nextPosition;	///< Same unit as MidiClock
};

/**
 * Metronome with a sound. It does not depend on the midi engine.
 */
class Metronome : public QObject
{
	Q_OBJECT

signals:
	/**
	 * Sent a few milliseconds before the click is heard.
	 * @param time When the click is heard, in nanoseconds (std::chrono::steady_clock)
	 * @param type See MidiSession::BeatType, BEAT_SILENT and BEAT_START
	 */
	void signalBeat(qint64 time, int type);
	void signalRunning(bool);
	void signalError(const QString&);
	void signalTempo(double); ///< Tempo of the midi clock, 0 if nothing is received

public:
	Metronome(QObject* pParent=NULL);
	virtual ~Metronome();

	bool isRunning() const {return _bRunning;}
	const Rhythm& getRhythm() const {return _rhythm;}
	void setRhythm(const Rhythm& rhythm);

	const MetronomeSounds& getSounds() const {return _sounds;}
	void setSounds(const MetronomeSounds& sounds);

	/**
	 * With the midi clock, another device gives the tempo, starts and stops the metronome.
	 */
	void setClockMode(bool state);
	bool isClockMode() const {return _bClockMode;}

	/// Forget the previous clock, for example the device is not the same one
	void resetClock();

public slots:
	/// With the midi clock: true starts a measure on the next tick, false waits for the next start of the device
	void setRunning(bool state);

	/// See MidiClockInput
	void onClock(int status, int data1, int data2, qint64 time);

private slots:
	void updateClock();

private:
	void openOutput();
	void resetRenderer(); ///< _mutex must be locked

	/// Silent at once, closed in another thread
	void closeOutput();

private:
	std::unique_ptr<AudioOutput>	_pOutput;	///< With the midi clock it is always opened: opening it takes too much time
	bool							_bRunning;
	bool							_bClockMode;
	bool							_bFirstBeat;	///< The next beat is the first one after a start
	double							_tempo;		///< Last one sent by signalTempo()
	QTimer							_clockTimer;///< Detects the end of the clock
	Rhythm							_rhythm;
	MetronomeSounds					_sounds;
	std::vector<std::future<void>>	_closings;	///< Closing a device is slow, it must not delay the hits
	std::mutex						_mutex;		///< Protects _run, the clock and the renderer
	MidiClock						_clock;
	int								_run;		///< The outputs and signals of the previous runs are ignored
	MetronomeRenderer				_renderer;
};
