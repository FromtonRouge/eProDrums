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

#include <QtCore/QObject>
#include <QtCore/QTimer>
#include <QtCore/QElapsedTimer>
#include <QtCore/QString>
#include "Pad.h"
#include "Slot.h"
#include "HitFilter.h"

#include "MidiMessage.h"
#include "MidiSession.h"
#include "SongResult.h"
#include "SongTempo.h"
#include "MidiDevice.h"

#include <boost/filesystem.hpp>

#include <deque>
#include <map>

class DrumKitMidiMap;

class MidiEngine : public QObject
{
	Q_OBJECT

signals:
	void signalMidiIn(const MidiMessage&);
	void signalMidiOut(const MidiMessage&);

	/// What the drum kit sends, without the false hits: for the sound of the kit. Sent at once, before the input buffer. @param time See PortMidiLibrary::now()
	void signalKitMessage(int status, int data1, int data2, qint64 time);
	void signalHitIgnored(const MidiMessage&); ///< Hit not sent, see MidiMessage::getIgnoreReason()
	void signalHiHatStartMoving(int movingState, int pos, int timestamp);
	void signalFootCancelStarted(int timestamp, int maskLength, int velocity);
	void signalHiHatState(int state);
	void signalBeat(int time, int type, int source); ///< See MidiSession::BeatType and BeatSource
	void signalClock(int status, int data1, int data2, qint64 time); ///< See MidiClockInput, only if it is enabled
	void signalSong(int time, const QString& name); ///< Beginning of a song, the name is empty if it is not known
	void signalRhythm(int time, const SongRhythm&); ///< Tempo and time signature of the song from this measure. Not valid from the beginning of a song to its first measure
	void signalSection(int time, int type); ///< Beginning of a verse or a chorus, see MidiSession::SectionType
	void signalResult(int time, const SongResult&); ///< Result of the song which is finished
	void signalSlotRequested(int offset); ///< 1 for the next slot, -1 for the previous one
	void signalAverageLatency(double);
	void signalStarted();
	void signalStartFailed();
	void signalStopped();

public:
	MidiEngine();
	virtual ~MidiEngine();

	const MidiDevice::List& getMidiInDevices() const {return _midiInDevices;}
	const MidiDevice::List& getMidiOutDevices() const {return _midiOutDevices;}

	void processMidi(PtTimestamp timestamp);
	void transform(MidiMessage& currentMsg);

	bool isRunning() const {return _running;}

	/// @return Now, in ms: same clock as the messages
	int getTime() const {return int(getCurrentTime());}

	/// The drum kit is also the master clock of the metronome
	void setClockEnabled(bool state);

	/**
	 * Process a whole session at once with the current settings, the engine must be stopped.
	 * The same signals as in real time are emitted (except signalMidiIn and signalAverageLatency) but nothing is sent to the midi out.
	 */
	void replay(const MidiSession::List& messages);

	void onDrumKitLoaded(DrumKitMidiMap* pDrumKit, const boost::filesystem::path&);

public slots:
	void onSlotChanged(const Slot::Ptr&);
	void onInputBufferChanged(int);
	void onBeat(int type); ///< The song is on a beat now
	void onMetronomeBeat(int type, int delay); ///< @param delay Time before the click is heard, in ms
	void onSong(const QString& name); ///< A song starts now
	void onSection(int type); ///< A verse or a chorus starts now
	void onMeasure(const SongRhythm&); ///< See YargListener::signalMeasure
	void onResult(const SongResult&); ///< See YargListener::signalResult
	void start(const QString& midiInName, const QString& midiOutName, int midiInHintId, int midiOutHintId);
	void stop();

private slots:
	void pollMidi();

private:
	void processMessage(MidiMessage& midiMessage);
	bool processSlotChange(const MidiMessage& midiMessage);
	void sendMidiMessage(MidiMessage& midiMessage, bool bForce = false);
	PtTimestamp getCurrentTime() const;
	void reset();
	void resetHiHat();
	void detectClosing(const MidiMessage& currentMsg);
	bool isClosing(int time) const;
	const MidiMessage& getPedalReference(const MidiMessage& currentMsg) const;
	bool classify(MidiMessage& midiMessage);
	bool isFalseHit(MidiMessage& midiMessage);
	void notifyIgnoredHit(MidiMessage& midiMessage);
	void computeMessage(MidiMessage& currentMsg, MidiMessage::DictHistory& lastMsgSent);
	void convertHiHat(MidiMessage& currentMsg, int targetType);
	bool applyChameleon(MidiMessage& currentMsg, MidiMessage::DictHistory& lastMsgSent);
	MidiMessage* getNextMessage(const boost::shared_ptr<Pad>& pElement, int msgType = 9);
	MidiMessage* getPreviousMessage(const boost::shared_ptr<Pad>& pElement, MidiMessage::DictHistory& lastMsgSent);
	void sendMidiMessages(MidiMessage::List& midiMessages, bool bForce);
	void clearAverageLatency();
	void popInputBuffer(PtTimestamp t);
	void trackSentNoteOn(const MidiMessage& msg);
	void resolveNoteOff(MidiMessage& msg);
	void clearActiveNotes();
	void abortStart();
	void updateFilter();

	typedef std::pair<unsigned char, MidiMessage::Data> ActiveNoteKey;
	typedef std::map<ActiveNoteKey, std::deque<MidiMessage::Data>> ActiveNoteStack;
	static ActiveNoteKey getActiveNoteKey(const MidiMessage& msg);

	PmStream*	_pMidiIn;
	PmStream*	_pMidiOut;

	int			_sumLatency;
	size_t		_countLatency;
	int			_inputBufferLength;
	MidiMessage::List	_inputBufferedMessages;
	const MidiMessage*	_pTransformed = NULL;	///< Still in the buffer while it is transformed, but it is not its own next message
	MidiMessage::List	_falseHits;		///< Not processed, only waiting for the length of the buffer before being displayed
	MidiMessage			_lastHiHatMsgControl;
	MidiMessage			_olderHiHatMsgControl;	///< Last one with an earlier time than _lastHiHatMsgControl
	MidiMessage			_currentHiHatMsgControl;
	MidiMessage::DictHistory	_lastMsgSent;
	int							_pedalStep = 127;	///< Smallest movement of the hi-hat pedal
	int							_closingTime = -1;	///< Of the message that began a quick closing after a pause, -1 if there is none
	int							_hiHatControlCC;
	int							_hiHatState;	///< Last state (HiHatPositionCurve::HiHatState), -1 if unknown
	int							_hiHatReason;	///< Why the hi-hat is in this state (HiHatPedalElement::StateReason)
	HitFilter					_hitFilter;
	Slot::Ptr					_pCurrentSlot;
	MidiDevice::List			_midiInDevices;
	MidiDevice::List			_midiOutDevices;
	ActiveNoteStack				_activeOutputNotes;
	QTimer						_pollTimer;
	QElapsedTimer				_midiClock;
	bool						_running;
	bool						_bClockEnabled;
	bool						_bReplay;
	bool						_bSlotRequested;
	int							_slotRequestTime;
	PtTimestamp					_processTime; ///< Time of the last processMidi()
	qint64						_kitTime;	///< When the current message has arrived, see signalKitMessage()
	PtTimestamp					_lastInputTime = 0;	///< Of the last message of the drum kit: the time never goes back
	PtTimestamp					_replayTime;
	SongRhythm					_songRhythm;	///< Last one sent
	int							_lastMeasure;	///< Time of the last measure of the song, -1 if there is none
	int							_previousMeasure;
};
