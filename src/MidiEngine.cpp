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

#include "MidiEngine.h"

#include "HiHatPedalElement.h"
#include "HiHatPositionCurve.h"
#include "DrumKitMidiMap.h"
#include "LinearFunction.h"
#include "MidiClock.h"
#include "PortMidiLibrary.h"

#include <algorithm>
#include <limits>
#include <QtWidgets/QApplication>
#include <QtWidgets/QMessageBox>
#include <QtCore/QMetaType>
#include <QtCore/QThread>
#include <QtCore/QThreadPool>
#include <iostream>
#include <cmath>

#include <boost/shared_ptr.hpp>
#include <boost/format.hpp>

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#ifndef PROCESS_POWER_THROTTLING_IGNORE_TIMER_RESOLUTION
#define PROCESS_POWER_THROTTLING_IGNORE_TIMER_RESOLUTION 0x4 // Windows 11
#endif
#endif

namespace {

/**
 * Since Windows 11, the timers of an application which is minimized, or hidden by the window of a game, are not exact anymore:
 * the drum kit would be read every 15 ms instead of every millisecond. Windows is asked to keep them exact, and not to slow the application down.
 */
void keepExactTimers()
{
#ifdef _WIN32
	PROCESS_POWER_THROTTLING_STATE state = {};
	state.Version = PROCESS_POWER_THROTTLING_CURRENT_VERSION;
	state.ControlMask = PROCESS_POWER_THROTTLING_EXECUTION_SPEED|PROCESS_POWER_THROTTLING_IGNORE_TIMER_RESOLUTION;
	state.StateMask = 0; // None of them
	if (!SetProcessInformation(GetCurrentProcess(), ProcessPowerThrottling, &state, sizeof(state)))
	{
		state.ControlMask = PROCESS_POWER_THROTTLING_EXECUTION_SPEED; // Before Windows 11 the timers are always exact
		SetProcessInformation(GetCurrentProcess(), ProcessPowerThrottling, &state, sizeof(state));
	}
#endif
}

/**
 * The drum kit is read every millisecond by the thread of the window. With a usual priority, Windows can run this thread 15 ms too late,
 * even when the computer has nothing to do. The threads which read the songs must not take this priority from it.
 */
void setQuickThread(bool state)
{
#ifdef _WIN32
	QThreadPool::globalInstance()->setThreadPriority(QThread::LowPriority);
	SetThreadPriority(GetCurrentThread(), state ? THREAD_PRIORITY_TIME_CRITICAL : THREAD_PRIORITY_NORMAL);
#else
	(void)state;
#endif
}

bool deviceMatches(const PmDeviceInfo* pInfo, const QString& deviceName, bool wantInput)
{
	if (!pInfo || deviceName.isEmpty() || !pInfo->name)
	{
		return false;
	}

	if (wantInput && !pInfo->input)
	{
		return false;
	}

	if (!wantInput && !pInfo->output)
	{
		return false;
	}

	return QString::fromUtf8(pInfo->name) == deviceName;
}

int findDeviceIdByName(const QString& deviceName, bool wantInput)
{
	if (deviceName.isEmpty())
	{
		return -1;
	}

	for (int deviceId = 0; deviceId < Pm_CountDevices(); ++deviceId)
	{
		const PmDeviceInfo* pInfo = Pm_GetDeviceInfo(deviceId);
		if (deviceMatches(pInfo, deviceName, wantInput))
		{
			return deviceId;
		}
	}
	return -1;
}

int resolveDeviceId(int hintId, const QString& deviceName, bool wantInput)
{
	if (deviceName.isEmpty())
	{
		return -1;
	}

	const PmDeviceInfo* pHint = Pm_GetDeviceInfo(hintId);
	if (deviceMatches(pHint, deviceName, wantInput))
	{
		return hintId;
	}

	return findDeviceIdByName(deviceName, wantInput);
}

} // namespace

/**
 * Compute current speed, accel and jerk
 * @param previous With an earlier time, otherwise the speed does not change: it would be infinite
 */
void computeSpeedAccelAndJerk(const MidiMessage& previous, MidiMessage& rCurrent)
{
	// Default values
	rCurrent.hiHatSpeed = 0;
	rCurrent.hiHatAcceleration = 0;

	const int DEFAULT_NOTE_MSG_CTRL(4);
	if (previous.isControllerMsg() && previous.getOutputNote()==DEFAULT_NOTE_MSG_CTRL)
	{
		float deltaTimeInS = float(rCurrent.getTimestamp()-previous.getTimestamp())/1000;
		int deltaPosition = previous.getValue() - rCurrent.getValue();
		if (deltaTimeInS<=0.0f)
		{
			rCurrent.hiHatSpeed = previous.hiHatSpeed;
			rCurrent.hiHatAcceleration = previous.hiHatAcceleration;
			rCurrent.hiHatJerk = previous.hiHatJerk;
		}
		else if (deltaPosition)
		{
			// Speed computation
			rCurrent.hiHatSpeed = float(deltaPosition)/deltaTimeInS;

			// Acceleration computation
			rCurrent.hiHatAcceleration = (rCurrent.hiHatSpeed-previous.hiHatSpeed)/deltaTimeInS;

			// Jerk computation
			rCurrent.hiHatJerk = (rCurrent.hiHatAcceleration-previous.hiHatAcceleration)/deltaTimeInS;
		}
	}
}

MidiEngine::MidiEngine():
	_pMidiIn(NULL),
	_pMidiOut(NULL),
	_sumLatency(0),
	_countLatency(0),
	_inputBufferLength(0),
	_lastMsgSent(Pad::TYPE_COUNT),
	_hiHatControlCC(4),
	_hiHatState(-1),
	_hiHatReason(HiHatPedalElement::REASON_NONE),
	_running(false),
	_bClockEnabled(false),
	_bReplay(false),
	_bSlotRequested(false),
	_slotRequestTime(0),
	_processTime(0),
	_kitTime(0),
	_replayTime(0),
	_lastMeasure(-1),
	_previousMeasure(-1)
{
	qRegisterMetaType<MidiMessage>();
	keepExactTimers();

	_pollTimer.setTimerType(Qt::PreciseTimer);
	_pollTimer.setInterval(1);
	connect(&_pollTimer, SIGNAL(timeout()), this, SLOT(pollMidi()));

	PortMidiLibrary::acquire();
	int nbDevices = Pm_CountDevices();
	for (int deviceId=0; deviceId<nbDevices; ++deviceId)
	{
		const PmDeviceInfo* pDeviceInfo = Pm_GetDeviceInfo(deviceId);
		if (pDeviceInfo)
		{
			if (pDeviceInfo->input)
			{
				_midiInDevices.push_back(MidiDevice(pDeviceInfo->name, deviceId));
			}

			if (pDeviceInfo->output)
			{
				_midiOutDevices.push_back(MidiDevice(pDeviceInfo->name, deviceId));
			}
		}
	}
	PortMidiLibrary::release();
}

MidiEngine::~MidiEngine()
{
	stop();
}

void MidiEngine::abortStart()
{
	_running = false;
	_pollTimer.stop();

	if (_pMidiOut)
	{
		Pm_Close(_pMidiOut);
		_pMidiOut = NULL;
	}

	if (_pMidiIn)
	{
		Pm_Close(_pMidiIn);
		_pMidiIn = NULL;
	}

	PortMidiLibrary::release();
}

/**
 * To call when the clock restarts at 0: the old times are not valid anymore, for example an old message would block the buffer.
 */
void MidiEngine::reset()
{
	clearAverageLatency();
	clearActiveNotes();
	_hitFilter.reset();
	_inputBufferedMessages.clear();
	_falseHits.clear();
	_bSlotRequested = false;
	_songRhythm = SongRhythm();
	_lastMeasure = -1;
	_previousMeasure = -1;
	_lastInputTime = 0;

	if (_pCurrentSlot.get())
	{
		boost::dynamic_pointer_cast<HiHatPedalElement>(_pCurrentSlot->getPads()[Pad::HIHAT_PEDAL])->resetTimes();
	}
}

/**
 * A still pedal sends nothing: when it begins to close, the time since its last message is not the time of the movement,
 * and the first message is always slow. Only the next one can close the hi-hat, but a hit is often played between them.
 * This hit must be closed. The state of the hi-hat does not change: the pedal can also stop after one step.
 */
void MidiEngine::detectClosing(const MidiMessage& currentMsg)
{
	const int PAUSE = 20;			// ms, longer than the time between two messages of a moving pedal
	const int MIN_MOVEMENT = 6;		// A pedal held open also goes down a little

	if (!_lastHiHatMsgControl.isControllerMsg())
	{
		return;
	}
	const int movement = currentMsg.getValue()-_lastHiHatMsgControl.getValue(); // More than 0 if the pedal closes
	if (movement<0)
	{
		_closingTime = -1;
	}
	if (movement!=0)
	{
		_pedalStep = std::min(_pedalStep, std::abs(movement));
	}
	// Some pedals only have a few positions: one step is not a quick movement
	const MidiMessage& reference = getPedalReference(currentMsg);
	const int distance = reference.isControllerMsg() ? currentMsg.getValue()-reference.getValue() : 0;
	if (movement>0 && distance>=std::max(MIN_MOVEMENT, 3*_pedalStep) && currentMsg.getTimestamp()-reference.getTimestamp()>PAUSE)
	{
		const HiHatPedalElement& pedal = *boost::dynamic_pointer_cast<HiHatPedalElement>(_pCurrentSlot->getPads()[Pad::HIHAT_PEDAL]);
		if (pedal.isBlueDetectionBySpeed->get() && -distance*1000.f/PAUSE<=pedal.closeSpeed->get())
		{
			_closingTime = currentMsg.getTimestamp();
		}
	}
}

/**
 * @return true if the pedal was still a moment ago and closes quickly
 */
bool MidiEngine::isClosing(int time) const
{
	const int CLOSING_TIME = 30; // ms, after that the next messages have closed the hi-hat
	return _closingTime>=0 && time-_closingTime<=CLOSING_TIME;
}

/**
 * Forget everything about the hi-hat and the previous hits.
 */
void MidiEngine::resetHiHat()
{
	_lastHiHatMsgControl = MidiMessage();
	_olderHiHatMsgControl = MidiMessage();
	_pedalStep = 127;
	_closingTime = -1;
	_currentHiHatMsgControl = MidiMessage();
	_lastMsgSent.assign(Pad::TYPE_COUNT, MidiMessage::History());
	_hiHatState = -1;
	_hiHatReason = HiHatPedalElement::REASON_NONE;
	boost::dynamic_pointer_cast<HiHatPedalElement>(_pCurrentSlot->getPads()[Pad::HIHAT_PEDAL])->resetState();
}

PtTimestamp MidiEngine::getCurrentTime() const
{
	return _bReplay ? _replayTime : static_cast<PtTimestamp>(_midiClock.elapsed());
}

void MidiEngine::replay(const MidiSession::List& messages)
{
	if (_running || !_pCurrentSlot.get())
	{
		return;
	}

	reset();
	resetHiHat();
	_bReplay = true;

	size_t next = 0;
	while (true)
	{
		// Go to the next message or to the end of the buffer time of the first waiting message
		int time = std::numeric_limits<int>::max();
		if (next<messages.size())
		{
			time = messages[next].time;
		}
		if (!_inputBufferedMessages.empty())
		{
			time = std::min(time, int(_inputBufferedMessages.front().getTimestamp()+_inputBufferLength));
		}
		if (!_falseHits.empty())
		{
			time = std::min(time, int(_falseHits.front().getTimestamp()+_inputBufferLength));
		}
		if (time==std::numeric_limits<int>::max())
		{
			break;
		}

		_replayTime = time;
		for (; next<messages.size() && messages[next].time<=time; ++next)
		{
			const MidiSession::Message& message = messages[next];
			if (message.status==MidiSession::STATUS_BEAT)
			{
				emit signalBeat(message.time, message.data1, message.data2);
				continue;
			}
			if (message.status==MidiSession::STATUS_SONG && message.data1==MidiSession::SONG_RESULT)
			{
				SongResult result;
				if (SongResult::parse(message.text, result))
				{
					emit signalResult(message.time, result);
				}
				continue;
			}
			if (message.status==MidiSession::STATUS_SONG)
			{
				emit signalSong(message.time, message.text);
				continue;
			}
			if (message.status==MidiSession::STATUS_SECTION)
			{
				emit signalSection(message.time, message.data1);
				continue;
			}
			if (message.status==MidiSession::STATUS_RHYTHM)
			{
				SongRhythm rhythm;
				if (SongRhythm::parse(message.text, rhythm))
				{
					emit signalRhythm(message.time, rhythm);
				}
				continue;
			}

			MidiMessage midiMessage(time, static_cast<MidiMessage::Status>(message.status), message.data1, message.data2);
			if (midiMessage.isNoteOnMsg() && midiMessage.getValue()==0)
			{
				midiMessage.setAsNoteOff();
			}
			processMessage(midiMessage);
		}
		popInputBuffer(time);
	}

	// The end of the session must not change the next real hits
	_bReplay = false;
	reset();
	resetHiHat();
}

void MidiEngine::start(const QString& midiInName, const QString& midiOutName, int midiInHintId, int midiOutHintId)
{
	reset();

	PortMidiLibrary::acquire();

#define INPUT_BUFFER_SIZE 4096 // Enough for some seconds with a moving pedal: if it is full, the last messages are lost
#define OUTPUT_BUFFER_SIZE 100
#define DRIVER_INFO NULL
#define TIME_PROC NULL
#define TIME_INFO NULL
#define LATENCY 0 // use zero latency because we want output to be immediate

	const int midiInId = resolveDeviceId(midiInHintId, midiInName, true);
	if (midiInId < 0)
	{
		QMessageBox::critical(QApplication::activeWindow(), tr("Midi Error"),
			tr("Midi in device not found: %1").arg(midiInName));
		abortStart();
		emit signalStartFailed();
		return;
	}

	const PmDeviceInfo* pDeviceInInfo = Pm_GetDeviceInfo(midiInId);
	const QString resolvedMidiInName = pDeviceInInfo && pDeviceInInfo->name
		? QString::fromUtf8(pDeviceInInfo->name)
		: midiInName;

	PmError error = Pm_OpenInput(	&_pMidiIn,
			midiInId,
			DRIVER_INFO,
			INPUT_BUFFER_SIZE,
			&PortMidiLibrary::getTime,
			TIME_INFO);
	if (error!=pmNoError)
	{
		QMessageBox::critical(QApplication::activeWindow(), tr("Midi Error"),
			tr("Cannot open midi in %1, reason : %2").arg(resolvedMidiInName).arg(Pm_GetErrorText(error)));
		abortStart();
		emit signalStartFailed();
		return;
	}

	updateFilter();

	const int midiOutId = resolveDeviceId(midiOutHintId, midiOutName, false);
	if (midiOutId < 0)
	{
		QMessageBox::critical(QApplication::activeWindow(), tr("Midi Error"),
			tr("Midi out device not found: %1").arg(midiOutName));
		abortStart();
		emit signalStartFailed();
		return;
	}

	const PmDeviceInfo* pDeviceOutInfo = Pm_GetDeviceInfo(midiOutId);
	const QString resolvedMidiOutName = pDeviceOutInfo && pDeviceOutInfo->name
		? QString::fromUtf8(pDeviceOutInfo->name)
		: midiOutName;

	error = Pm_OpenOutput(	&_pMidiOut,
			midiOutId,
			DRIVER_INFO,
			OUTPUT_BUFFER_SIZE,
			TIME_PROC,
			TIME_INFO,
			LATENCY);
	if (error!=pmNoError)
	{
		QMessageBox::critical(QApplication::activeWindow(), tr("Midi Error"),
			tr("Cannot open midi out %1, reason : %2").arg(resolvedMidiOutName).arg(Pm_GetErrorText(error)));
		abortStart();
		emit signalStartFailed();
		return;
	}

	_midiClock.start();
	_processTime = 0;
	_pollTimer.start();
	_running = true;
	setQuickThread(true);
	emit signalStarted();
}

void MidiEngine::setClockEnabled(bool state)
{
	_bClockEnabled = state;
	if (_pMidiIn)
	{
		updateFilter();
	}
}

void MidiEngine::updateFilter()
{
	// Ignoring sysex, tick, song position etc...
	const int CLOCK_FILTERS = PM_FILT_CLOCK | PM_FILT_PLAY | PM_FILT_SONG_POSITION;
	const int filters = PM_FILT_REALTIME | PM_FILT_SYSTEMCOMMON;
	Pm_SetFilter(_pMidiIn, _bClockEnabled ? filters & ~CLOCK_FILTERS : filters);
}

void MidiEngine::onBeat(int type)
{
	if (_running)
	{
		const int time = getCurrentTime();
		if (type==MidiSession::BEAT_MEASURE)
		{
			_previousMeasure = _lastMeasure;
			_lastMeasure = time;
		}
		emit signalBeat(time, type, MidiSession::SOURCE_YARG);
	}
}

void MidiEngine::onSection(int type)
{
	if (_running)
	{
		emit signalSection(getCurrentTime(), type);
	}
}

void MidiEngine::onResult(const SongResult& result)
{
	if (_running)
	{
		emit signalResult(getCurrentTime(), result);
	}
}

/**
 * The rhythm of a measure is only known at its end.
 */
void MidiEngine::onMeasure(const SongRhythm& rhythm)
{
	if (!_running)
	{
		return;
	}

	if (!rhythm.isValid())
	{
		_lastMeasure = -1;
		if (_songRhythm.isValid())
		{
			_songRhythm = rhythm;
			emit signalRhythm(getCurrentTime(), rhythm);
		}
	}
	else if (_previousMeasure>=0 && !rhythm.isNear(_songRhythm))
	{
		_songRhythm = rhythm;
		emit signalRhythm(_previousMeasure, rhythm);
	}
}

void MidiEngine::onMetronomeBeat(int type, int delay)
{
	if (_running)
	{
		emit signalBeat(std::max(0, int(getCurrentTime())+delay), type, MidiSession::SOURCE_METRONOME);
	}
}

void MidiEngine::onSong(const QString& name)
{
	if (_running)
	{
		emit signalSong(getCurrentTime(), name);
	}
}

void MidiEngine::pollMidi()
{
	processMidi(static_cast<PtTimestamp>(_midiClock.elapsed()));
}

void MidiEngine::stop()
{
	_pollTimer.stop();
	clearActiveNotes();

	if (!_running)
	{
		return;
	}

	_running = false;
	setQuickThread(false);

	if (_pMidiOut)
	{
		Pm_Close(_pMidiOut);
		_pMidiOut = NULL;
	}

	if (_pMidiIn)
	{
		Pm_Close(_pMidiIn);
		_pMidiIn = NULL;
	}

	PortMidiLibrary::release();
	emit signalStopped();
}

void MidiEngine::sendMidiMessage(MidiMessage& midiMessage, bool bForce)
{
	if (!midiMessage.isIgnored() || bForce)
	{
		const int NOT_USED(0); // no latency configuration
		PmError error = _bReplay ? pmNoError : Pm_WriteShort(_pMidiOut, NOT_USED, midiMessage.computeOutputMessage());

		PtTimestamp tWrite = getCurrentTime();
		midiMessage.setSentTimestamp(tWrite);
		_currentHiHatMsgControl.setSentTimestamp(tWrite);

		if (error==pmNoError)
		{
			if (midiMessage.isNoteOnMsg() && midiMessage.getValue() > 0)
			{
				trackSentNoteOn(midiMessage);
			}

			if (!midiMessage.isControllerMsg())
			{
				// Note on message = 9
				// Sending a fake hh control to the plotter
				const int DEFAULT_NOTE_MSG_CTRL(4);
				if (_currentHiHatMsgControl.isControllerMsg() && _currentHiHatMsgControl.getOutputNote() == DEFAULT_NOTE_MSG_CTRL)
				{
					// Update hi-hat curves
					_currentHiHatMsgControl.hiHatState = _hiHatState;
					_currentHiHatMsgControl.hiHatReason = _hiHatReason;
					emit signalMidiOut(_currentHiHatMsgControl);
				}
			}

			// Midi out notification
			emit signalMidiOut(midiMessage);

			// Average latency
			_sumLatency += midiMessage.getLatency();
			_countLatency++;
			if (!_bReplay)
			{
				emit signalAverageLatency(double(_sumLatency)/_countLatency);
			}
		}
		else
		{
			std::cout << (tr("Error can't send midi message: %1 Reason: %2").arg(midiMessage.str().c_str()).arg(Pm_GetErrorText(error))).toStdString() <<  std::endl;
		}
	}
}

void MidiEngine::processMidi(PtTimestamp timestamp)
{
	if (!_pMidiIn)
	{
		return;
	}

	_processTime = timestamp;

	PmEvent buffer[5];
	MidiMessage::Status status = 0;
	MidiMessage::Data data1 = 0;
	MidiMessage::Data data2 = 0;
	const PmTimestamp now = PortMidiLibrary::getTime(NULL);
	while (_pMidiIn && Pm_Poll(_pMidiIn)==pmGotData) // Something which listens to the messages can stop the engine
	{
		int eventsReaded = Pm_Read(_pMidiIn, buffer, 5);
		if (eventsReaded==pmBufferOverflow)
		{
			continue; // The next ones can be read
		}
		if (eventsReaded<0)
		{
			break;
		}

		for (int i=0; i<eventsReaded && _pMidiIn; ++i)
		{
			// Unless there was overflow, we should have a message now
			status = Pm_MessageStatus(buffer[i].message);
			data1 = Pm_MessageData1(buffer[i].message);
			data2 = Pm_MessageData2(buffer[i].message);

			if (MidiClock::isClockMessage(status))
			{
				// Only for the metronome
				emit signalClock(status, data1, data2, PortMidiLibrary::toNanoseconds(buffer[i].timestamp));
				continue;
			}

			// The time when it has arrived: if the window was busy, several messages are read together
			const PtTimestamp age = std::max<PtTimestamp>(0, now-buffer[i].timestamp);
			_lastInputTime = std::min(timestamp, std::max(_lastInputTime, timestamp-age));
			MidiMessage midiMessage(_lastInputTime, status, data1, data2);

			if (midiMessage.isNoteOnMsg() && midiMessage.getValue() == 0)
			{
				midiMessage.setAsNoteOff();
			}

			emit signalMidiIn(midiMessage);
			_kitTime = PortMidiLibrary::toNanoseconds(buffer[i].timestamp);
			processMessage(midiMessage);
		}
	}

	// Pop buffers if any
	popInputBuffer(timestamp);
}

void MidiEngine::processMessage(MidiMessage& midiMessage)
{
	if (processSlotChange(midiMessage))
	{
		return;
	}

	// A hit which is not one of the drum kit is heard too: the sound of the kit can know it
	const bool bClassified = (midiMessage.isNoteOnMsg() || midiMessage.isNoteOffMsg() || midiMessage.isControllerMsg()) && classify(midiMessage);
	const bool bFalseHit = bClassified && isFalseHit(midiMessage);
	if (!bFalseHit && !_bReplay)
	{
		emit signalKitMessage(midiMessage.getStatus(), midiMessage.getOriginalNote(), midiMessage.getValue(), _kitTime);
	}

	// First filtering, we get note-on, note-off and controller messages
	if (bClassified && !bFalseHit)
	{
		if (_inputBufferLength==0)
		{
			// Transform the message now when no buffering
			transform(midiMessage);
		}
		else
		{
			// Add the message in the midi buffer
			_inputBufferedMessages.push_back(midiMessage);
		}
	}
}

/**
 * Some triggers select another slot instead of playing a pad.
 * @return true if the message is a note of these triggers, it must not be sent
 */
bool MidiEngine::processSlotChange(const MidiMessage& midiMessage)
{
	const bool bNoteOn = midiMessage.isNoteOnMsg();
	if (!bNoteOn && !midiMessage.isNoteOffMsg())
	{
		return false;
	}

	const Pad::Type type = _hitFilter.getPadType(midiMessage.getOriginalNote());
	if (!Pad::isSlotChange(type))
	{
		return false;
	}

	if (bNoteOn && !_bReplay)
	{
		// One change per hit, even with double hits
		const int SLOT_CHANGE_INTERVAL = 500;
		const int time = midiMessage.getTimestamp();
		if (!_bSlotRequested || time-_slotRequestTime>=SLOT_CHANGE_INTERVAL)
		{
			_bSlotRequested = true;
			_slotRequestTime = time;
			emit signalSlotRequested(type==Pad::NEXT_SLOT?1:-1);
		}
	}
	return true;
}

void MidiEngine::transform(MidiMessage& currentMsg)
{
	if (!_pCurrentSlot.get())
	{
		return;
	}

	if (currentMsg.isNoteOffMsg())
	{
		resolveNoteOff(currentMsg);
		sendMidiMessage(currentMsg);
		return;
	}

	Pad::List& pads = _pCurrentSlot->getPads();

	// Hi hat pedal controller msg
	const int DEFAULT_NOTE_MSG_CTRL(4);
	if (currentMsg.isControllerMsg() && currentMsg.getOutputNote() == DEFAULT_NOTE_MSG_CTRL && !currentMsg.isAlreadyModified())
	{
		computeSpeedAccelAndJerk(getPedalReference(currentMsg), currentMsg);
		detectClosing(currentMsg);

		// Set pos, speed, accel, jerk
		const HiHatPedalElement::Ptr& pHiHatPedal = boost::dynamic_pointer_cast<HiHatPedalElement>(pads[Pad::HIHAT_PEDAL]);
		pHiHatPedal->setCurrentControlPos(127-currentMsg.getValue());
		pHiHatPedal->setCurrentDeltaPos(_lastHiHatMsgControl.getValue()-currentMsg.getValue());
		HiHatPedalElement::MovingState movingState = pHiHatPedal->setCurrentControlSpeed(currentMsg.hiHatSpeed);
		pHiHatPedal->setCurrentControlAcceleration(currentMsg.hiHatAcceleration);
		pHiHatPedal->setCurrentJerk(currentMsg.hiHatJerk);

		// Moving state, a hit after the last measure shows that the pedal was still there
		const int startTime = _currentHiHatMsgControl.getTimestamp();
		switch (movingState)
		{
		case HiHatPedalElement::MS_START_CLOSE:
			{
				emit signalHiHatStartMoving(movingState, pHiHatPedal->getPositionOnCloseBegin(), startTime);
				break;
			}
		case HiHatPedalElement::MS_START_OPEN:
			{
				emit signalHiHatStartMoving(movingState, pHiHatPedal->getPositionOnOpenBegin(), startTime);
				break;
			}
		default:
			{
				break;
			}
		}

		_currentHiHatMsgControl = currentMsg;
	}
	else
	{
		// Only for the display: a hit is not a measure of the pedal, the speed of the next movement must not depend on it
		_currentHiHatMsgControl = _lastHiHatMsgControl;
		_currentHiHatMsgControl.setTimestamp(currentMsg.getTimestamp());
		computeSpeedAccelAndJerk(_lastHiHatMsgControl, _currentHiHatMsgControl);
	}

	// Compute midi message
	computeMessage(currentMsg, _lastMsgSent);

	// Send the message
	sendMidiMessage(currentMsg);
	if (currentMsg.isNoteOnMsg() && currentMsg.isIgnored())
	{
		notifyIgnoredHit(currentMsg);
	}

	// Saving the sended message
	if (currentMsg.isNoteOnMsg())
	{
		Pad::List::iterator it = pads.begin();
		while (it!=pads.end())
		{
			Pad::List::value_type& p = *(it++);
			if (p->isA(currentMsg.getOriginalNote()))
			{
				MidiMessage::History& rHistory = _lastMsgSent[p->type->get()];
				rHistory.push_front(currentMsg);
				// We save the last 5 notes for this element
				rHistory.resize(5);
				break;
			}
		}
	}
	else if (currentMsg.isControllerMsg() && currentMsg.getOutputNote() == DEFAULT_NOTE_MSG_CTRL)
	{
		if (_lastHiHatMsgControl.getTimestamp()<_currentHiHatMsgControl.getTimestamp())
		{
			_olderHiHatMsgControl = _lastHiHatMsgControl;
		}
		_lastHiHatMsgControl = _currentHiHatMsgControl;
	}
}

/**
 * The pedal can send several positions in the same millisecond: the speed is the one of the whole movement.
 * @return Last position of the pedal before the time of this message
 */
const MidiMessage& MidiEngine::getPedalReference(const MidiMessage& currentMsg) const
{
	return _lastHiHatMsgControl.getTimestamp()<currentMsg.getTimestamp() ? _lastHiHatMsgControl : _olderHiHatMsgControl;
}

void MidiEngine::onSlotChanged(const Slot::Ptr& pSlot)
{
	const Slot::Ptr pPreviousSlot = _pCurrentSlot;
	_pCurrentSlot = pSlot;
	_hiHatState = -1;
	_hiHatReason = HiHatPedalElement::REASON_NONE;
	clearActiveNotes();

	if (_running && pSlot.get() && pPreviousSlot.get() && pPreviousSlot!=pSlot)
	{
		// The new slot does not know the pedal, or only its position when this slot was used
		const HiHatPedalElement::Ptr& pPrevious = boost::dynamic_pointer_cast<HiHatPedalElement>(pPreviousSlot->getPads()[Pad::HIHAT_PEDAL]);
		const HiHatPedalElement::Ptr& pPedal = boost::dynamic_pointer_cast<HiHatPedalElement>(pSlot->getPads()[Pad::HIHAT_PEDAL]);
		pPedal->resetState();
		if (_lastHiHatMsgControl.isControllerMsg())
		{
			// A still pedal sends nothing: its last position is processed again with the settings of the new slot
			pPedal->setBlue(pPrevious->isBlue(), HiHatPedalElement::INITIAL_STATE);
			_lastInputTime = std::max(_lastInputTime, _processTime);
			MidiMessage position(_processTime, _lastHiHatMsgControl.getStatus(), _hiHatControlCC, _lastHiHatMsgControl.getValue());
			processMessage(position);
		}
	}
}

void MidiEngine::onInputBufferChanged(int value)
{
	clearAverageLatency();
	_inputBufferLength = value;
	emit signalAverageLatency(_inputBufferLength);
}

void MidiEngine::clearAverageLatency()
{
	_sumLatency = 0;
	_countLatency = 0;
	emit signalAverageLatency(0);
}

bool MidiEngine::classify(MidiMessage& midiMessage)
{
	if (!_pCurrentSlot.get())
	{
		return false;
	}

	Pad::List& pads = _pCurrentSlot->getPads();

	bool bAccepted = false;
	if (midiMessage.isNoteOnMsg())
	{
		// Filtering, we only process notes defined in the drumkit, we also change the default output note
		Pad::List::const_iterator it = pads.begin();
		while (it!=pads.end())
		{
			const Pad::Ptr& pPad = *(it++);
			if (pPad->isA(midiMessage.getOriginalNote()))
			{
				midiMessage.changeNoteTo(pPad.get(), false);
				midiMessage.padType = pPad->type->get();
				midiMessage.inputPadType = midiMessage.padType;
				const std::pair<const Trigger*, DrumSound::Type>& sound = _hitFilter.getSound(midiMessage.getOriginalNote());
				midiMessage.element = sound.first?int(sound.first->element):-1;
				midiMessage.sound = sound.second;
				bAccepted = true;
				break;
			}
		}
	}
	else if (midiMessage.isNoteOffMsg())
	{
		Pad::List::const_iterator it = pads.begin();
		while (it!=pads.end())
		{
			const Pad::Ptr& pPad = *(it++);
			if (pPad->isA(midiMessage.getOriginalNote()))
			{
				midiMessage.changeNoteTo(pPad.get(), false);
				midiMessage.padType = pPad->type->get();
				midiMessage.inputPadType = midiMessage.padType;
				bAccepted = true;
				break;
			}
		}
	}
	else if (midiMessage.isControllerMsg() && midiMessage.getOriginalNote() == _hiHatControlCC)
	{
		midiMessage.changeNoteTo(4, false);
		bAccepted = true;
	}

	return bAccepted;
}

void MidiEngine::onDrumKitLoaded(DrumKitMidiMap* pDrumKit, const boost::filesystem::path&)
{
	if (pDrumKit->getHiHatControlCC()!=_hiHatControlCC && _pCurrentSlot.get())
	{
		resetHiHat(); // The pedal was known by another controller: without it, an open hi-hat would never close
	}
	_hiHatControlCC = pDrumKit->getHiHatControlCC();
	_hitFilter.setTriggers(pDrumKit->getTriggers());
}

/**
 * The false hits are removed before the input buffer: the other features (flams, chameleon...) only see the real hits.
 */
bool MidiEngine::isFalseHit(MidiMessage& midiMessage)
{
	if (midiMessage.isNoteOnMsg())
	{
		const HitFilter::Result result = _hitFilter.onNoteOn(midiMessage.getChannel(), midiMessage.getOriginalNote(), midiMessage.getValue(), midiMessage.getTimestamp()).result;
		if (result==HitFilter::KEPT)
		{
			return false;
		}

		midiMessage.ignore(result==HitFilter::IGNORED_MINIMUM_VELOCITY ? MidiMessage::IGNORED_BECAUSE_MINIMUM_VELOCITY
				: result==HitFilter::IGNORED_MASK_TIME ? MidiMessage::IGNORED_BECAUSE_MASK_TIME : MidiMessage::IGNORED_BECAUSE_RETRIG);
		_falseHits.push_back(midiMessage);
		return true;
	}

	if (midiMessage.isNoteOffMsg())
	{
		return !_hitFilter.onNoteOff(midiMessage.getChannel(), midiMessage.getOriginalNote());
	}
	return false;
}

/**
 * The time is the one the hit would have been sent at, like the other hits.
 */
void MidiEngine::notifyIgnoredHit(MidiMessage& midiMessage)
{
	midiMessage.setSentTimestamp(getCurrentTime());
	emit signalHitIgnored(midiMessage);
}

/**
 * The half-open state is updated when the pedal moves, but a still pedal sends nothing:
 * the activation time must also be tested when the hi-hat is hit.
 */
static bool isHalfOpenHit(const HiHatPedalElement& pedal, int time)
{
	const int enteringTime = pedal.getHalfOpenEnteringTime();
	return pedal.isHalfOpenModeEnabled->get() && (pedal.isHalfOpen() || (enteringTime>0 && time-enteringTime>pedal.halfOpenActivationTime->get()));
}

/**
 * Same thing for the delay of the detection by position: it must also be tested when the hi-hat is hit.
 */
static bool isOpenByPosition(const HiHatPedalElement& pedal, int time)
{
	const int position = pedal.getCurrentControlPos();
	const int enteringTime = pedal.getBlueStateEnteringTime();
	return pedal.isBlueDetectionByPosition->get() && !pedal.isHalfOpen()
		&& position>pedal.securityPosition->get() && position>pedal.controlPosThreshold->get()
		&& enteringTime!=0 && time-enteringTime>=pedal.controlPosDelayTime->get();
}

/**
 * The state of the hi-hat depends on 3 zones:
 * - under the secured position it is always closed
 * - above the threshold of the detection by position it is open (after the delay)
 * - between them the movements decide (speed and acceleration), without a clear movement the state is unchanged.
 *   If only the detection by position is used, there is no movement to watch: the hi-hat is closed.
 * The half-open mode takes over all the detections until the hi-hat is closed.
 */
void MidiEngine::computeMessage(MidiMessage& currentMsg, MidiMessage::DictHistory& lastMsgSent)
{
	if (!_pCurrentSlot.get())
	{
		return;
	}

	Pad::List& pads = _pCurrentSlot->getPads();

	const Pad::Ptr& pElHihat =		pads[Pad::HIHAT];
	const HiHatPedalElement::Ptr& pElHihatPedal =	boost::dynamic_pointer_cast<HiHatPedalElement>(pads[Pad::HIHAT_PEDAL]);

	bool bHasNextMidiMessage = !_inputBufferedMessages.empty();

	const int DEFAULT_NOTE_MSG_CTRL(4);
	int currentTime = currentMsg.getTimestamp();
	if (currentMsg.isControllerMsg() && currentMsg.getOutputNote() == DEFAULT_NOTE_MSG_CTRL)
	{
		int currentControlPos = pElHihatPedal->getCurrentControlPos();
		bool bSecured = currentControlPos<=pElHihatPedal->securityPosition->get();

		// The reason displayed is the last setting that changed the state
		int reason = HiHatPedalElement::REASON_NONE;
		auto setBlue = [&](bool bBlue, HiHatPedalElement::BlueStateChangeReason changeReason, HiHatPedalElement::StateReason stateReason)
		{
			if (reason==HiHatPedalElement::REASON_NONE || pElHihatPedal->isBlue()!=bBlue)
			{
				reason = stateReason;
			}
			pElHihatPedal->setBlue(bBlue, changeReason);
		};

		if (bSecured)
		{
			setBlue(false, HiHatPedalElement::IN_SECURED_ZONE, HiHatPedalElement::REASON_SECURED);
		}

		if (bSecured || currentControlPos<=pElHihatPedal->controlPosThreshold->get())
		{
			// The delay starts again each time the pedal goes above the threshold
			pElHihatPedal->setBlueStateEnteringTime(0);
		}

		// Half-open mode
		if (pElHihatPedal->isHalfOpenModeEnabled->get())
		{
			if (bSecured)
			{
				pElHihatPedal->setHalfOpenEnteringTime(0);
				pElHihatPedal->setHalfOpen(false);
			}
			else if (currentControlPos<=pElHihatPedal->halfOpenMaximumPosition->get() && pElHihatPedal->getHalfOpenEnteringTime()==0)
			{
				pElHihatPedal->setHalfOpenEnteringTime(currentTime);
			}
			else if (currentControlPos<=pElHihatPedal->halfOpenMaximumPosition->get() && pElHihatPedal->getHalfOpenEnteringTime()>0)
			{
				int enteringTime = pElHihatPedal->getHalfOpenEnteringTime();
				int activationTime = pElHihatPedal->halfOpenActivationTime->get();
				if (currentTime-enteringTime > activationTime && !pElHihatPedal->isBlue())
				{
					// Still yellow after activationTime, we can switch to half-open mode
					pElHihatPedal->setHalfOpen(true);
					reason = HiHatPedalElement::REASON_HALF_OPEN;
				}
			}
			else
			{
				pElHihatPedal->setHalfOpenEnteringTime(0);
			}
		}
		else
		{
			pElHihatPedal->setHalfOpen(false);
		}

		// Blue state by pedal acceleration
		float currentSpeed = pElHihatPedal->getCurrentControlSpeed();
		if (pElHihatPedal->isBlueDetectionByAcceleration->get())
		{
			if (!pElHihatPedal->isHalfOpen() && !bSecured)
			{
				float currentAccel = pElHihatPedal->getCurrentControlAcceleration();
				float deltaPos = pElHihatPedal->getCurrentDeltaPos();

				// Are we opening the Hi-Hat
				if (currentSpeed > 0)
				{
					if (currentAccel >= pElHihatPedal->openAcceleration->get() && deltaPos >= pElHihatPedal->openPositionDelta->get())
					{
						setBlue(true, HiHatPedalElement::OPENING_MOVEMENT, HiHatPedalElement::REASON_ACCELERATION);
					}
					else
					{
						// Only change the reason to OPENING_MOVEMENT
						pElHihatPedal->setBlueStateChangeReason(HiHatPedalElement::OPENING_MOVEMENT);
					}
				}
				else if (currentSpeed < 0)
				{
					// Hi-Hat closing
					if (currentAccel <= pElHihatPedal->closeAcceleration->get() && deltaPos <= pElHihatPedal->closePositionDelta->get())
					{
						setBlue(false, HiHatPedalElement::CLOSING_MOVEMENT, HiHatPedalElement::REASON_ACCELERATION);
					}
				}
				else
				{
					// current accel == 0 => nothing we keep the last blue state (on or off)
				}
			}
		}

		// Blue state by pedal speed
		if (pElHihatPedal->isBlueDetectionBySpeed->get())
		{
			if (!pElHihatPedal->isHalfOpen() && !bSecured)
			{
				// Are we opening the Hi-Hat
				if (currentSpeed > 0)
				{
					if (currentSpeed >= pElHihatPedal->openSpeed->get())
					{
						setBlue(true, HiHatPedalElement::OPENING_MOVEMENT, HiHatPedalElement::REASON_SPEED);
					}
					else
					{
						// Only change the reason to OPENING_MOVEMENT
						pElHihatPedal->setBlueStateChangeReason(HiHatPedalElement::OPENING_MOVEMENT);
					}
				}
				else if (currentSpeed < 0)
				{
					// Hi-Hat closing
					if (currentSpeed <= pElHihatPedal->closeSpeed->get())
					{
						// Hi Hat closing and the close speed is reached
						setBlue(false, HiHatPedalElement::CLOSING_MOVEMENT, HiHatPedalElement::REASON_SPEED);
					}
				}
				else
				{
					// current speed == 0 => nothing we keep the last blue state (on or off)
				}
			}
		}

		// Blue state by pedal position
		if (!pElHihatPedal->isHalfOpen() && !bSecured && pElHihatPedal->isBlueDetectionByPosition->get())
		{
			if (currentControlPos > pElHihatPedal->controlPosThreshold->get())
			{
				if (pElHihatPedal->getBlueStateEnteringTime()==0)
				{
					pElHihatPedal->setBlueStateEnteringTime(currentTime);
				}

				if (isOpenByPosition(*pElHihatPedal, currentTime))
				{
					setBlue(true, HiHatPedalElement::POSITION_THRESHOLD, HiHatPedalElement::REASON_POSITION);
				}
				else if (reason==HiHatPedalElement::REASON_NONE && !pElHihatPedal->isBlue())
				{
					reason = HiHatPedalElement::REASON_POSITION_DELAY;
				}
			}
			else if (!pElHihatPedal->isBlueDetectionBySpeed->get() && !pElHihatPedal->isBlueDetectionByAcceleration->get())
			{
				setBlue(false, HiHatPedalElement::POSITION_THRESHOLD, HiHatPedalElement::REASON_POSITION);
			}
		}

		// Always open above the half-open zone, back to half-open when the pedal returns in the zone
		if (pElHihatPedal->isHalfOpenModeEnabled->get() && pElHihatPedal->isOpenAboveHalfOpen->get() && !bSecured
				&& currentControlPos>pElHihatPedal->halfOpenMaximumPosition->get())
		{
			pElHihatPedal->setHalfOpen(false);
			pElHihatPedal->setHalfOpenEnteringTime(0);
			setBlue(true, HiHatPedalElement::POSITION_THRESHOLD, HiHatPedalElement::REASON_ABOVE_HALF_OPEN);
			pElHihatPedal->setAboveHalfOpen(true);
		}
		else if (pElHihatPedal->isAboveHalfOpen())
		{
			pElHihatPedal->setAboveHalfOpen(false);
			if (!bSecured && pElHihatPedal->isBlue() && pElHihatPedal->isHalfOpenModeEnabled->get()) // Not blue if it was closed by speed or acceleration
			{
				setBlue(false, HiHatPedalElement::POSITION_THRESHOLD, HiHatPedalElement::REASON_HALF_OPEN);
				pElHihatPedal->setHalfOpen(true);
			}
		}

		// Send the hi-hat open state to the GUI
		HiHatPositionCurve::HiHatState state = HiHatPositionCurve::HHS_CLOSED;
		if (pElHihatPedal->isBlue())
		{
			state = HiHatPositionCurve::HHS_OPEN;
		}
		else if (pElHihatPedal->isHalfOpen())
		{
			state = HiHatPositionCurve::HHS_HALF_OPEN;
		}
		else if (bSecured)
		{
			state = HiHatPositionCurve::HHS_SECURED;
		}
		else
		{
			state = HiHatPositionCurve::HHS_CLOSED;
		}
		emit signalHiHatState(state);

		// The reason is kept until the state changes
		const bool bNewReason = state==HiHatPositionCurve::HHS_CLOSED && reason!=HiHatPedalElement::REASON_NONE && reason!=_hiHatReason;
		if (state!=_hiHatState || bNewReason)
		{
			_hiHatState = state;
			_hiHatReason = reason;
		}
		currentMsg.hiHatState = _hiHatState;
		currentMsg.hiHatReason = _hiHatReason;

		if (pElHihatPedal->isFootCancel->get())
		{
			int posDiff = pElHihatPedal->getPositionOnCloseBegin()-currentControlPos;
			float speed = pElHihatPedal->getCurrentControlSpeed();

			if ( 
					currentTime > pElHihatPedal->getFootCancelTimeLimit() && 
					speed <= pElHihatPedal->footCancelClosingSpeed->get() &&
					currentControlPos <= pElHihatPedal->footCancelPos->get() &&
					posDiff >= pElHihatPedal->footCancelPosDiff->get()
			   )
			{
				int cancelMaskTime = pElHihatPedal->footCancelMaskTime->get();
				pElHihatPedal->setFootCancelTimeLimit(currentTime+cancelMaskTime);

				emit signalFootCancelStarted(currentTime, cancelMaskTime, pElHihatPedal->footCancelVelocity->get());
			}
		}
	}

	if (currentMsg.isNoteOnMsg() && !currentMsg.isAlreadyModified())
	{
		switch (currentMsg.padType)
		{
		case Pad::HIHAT_PEDAL:
			{
				if (bHasNextMidiMessage && pElHihatPedal->isFootCancelAfterPedalHit->get())
				{
					MidiMessage* pNextHiHat = getNextMessage(pElHihat);
					if (	pNextHiHat && currentMsg.isInTimeWindow(*pNextHiHat, pElHihatPedal->footCancelAfterPedalHitMaskTime->get()) &&
							pNextHiHat->getValue() < pElHihatPedal->footCancelAfterPedalHitVelocity->get())
					{
						pNextHiHat->ignore(MidiMessage::IGNORED_BECAUSE_PEDAL_HIT);
					}
				}
				break;
			}

		case Pad::HIHAT:
			{
				int currentControlPos = pElHihatPedal->getCurrentControlPos();
				if ( pElHihatPedal->isCancelHitWhileOpen->get()
						&& currentControlPos >= pElHihatPedal->cancelOpenHitThreshold->get() 
						&& currentMsg.getValue()<pElHihatPedal->cancelOpenHitVelocity->get())
				{
					currentMsg.ignore(MidiMessage::IGNORED_BECAUSE_OPEN);
				}
				else if (currentMsg.getTimestamp() <= pElHihatPedal->getFootCancelTimeLimit() && currentMsg.getValue() < pElHihatPedal->footCancelVelocity->get())
				{
					currentMsg.ignore(MidiMessage::IGNORED_BECAUSE_FOOT_CANCEL);
				}

				const bool bAlwaysClosed = pElHihatPedal->isBowAlwaysYellow->get() && pElHihat->isA(currentMsg.getOriginalNote(), DrumNote::BOW);
				const bool bHalfOpen = isHalfOpenHit(*pElHihatPedal, currentTime);
				if (!pElHihatPedal->isBlue() && !bHalfOpen && isOpenByPosition(*pElHihatPedal, currentTime))
				{
					// The delay has elapsed since the last movement of the pedal
					pElHihatPedal->setBlue(true, HiHatPedalElement::POSITION_THRESHOLD);
					_hiHatState = HiHatPositionCurve::HHS_OPEN;
					_hiHatReason = HiHatPedalElement::REASON_POSITION;
					emit signalHiHatState(_hiHatState);
				}

				const bool bClosing = pElHihatPedal->isBlue() && isClosing(currentTime);
				const bool bOpen = pElHihatPedal->isBlue() && !bClosing;

				// State of this hit, displayed to the user
				int hitState = _hiHatState==HiHatPositionCurve::HHS_SECURED ? HiHatPositionCurve::HHS_SECURED : HiHatPositionCurve::HHS_CLOSED;
				int hitReason = bClosing ? HiHatPedalElement::REASON_SPEED : _hiHatReason;
				if (bOpen)
				{
					hitState = HiHatPositionCurve::HHS_OPEN;
				}
				else if (bHalfOpen)
				{
					hitState = HiHatPositionCurve::HHS_HALF_OPEN;
					hitReason = HiHatPedalElement::REASON_HALF_OPEN;
				}

				if (bAlwaysClosed && hitState>=HiHatPositionCurve::HHS_HALF_OPEN)
				{
					hitState = HiHatPositionCurve::HHS_CLOSED;
					hitReason = HiHatPedalElement::REASON_BOW;
				}

				if (bOpen)
				{
					if (!bAlwaysClosed)
					{
						// Change the yellow hi-hat to blue if the pedal is blue
						convertHiHat(currentMsg, pElHihatPedal->typeOpen->get());
					}
				}
				else if (pElHihatPedal->typeHalfOpen->get()!=Pad::HIHAT && bHalfOpen)
				{
					if (!bAlwaysClosed)
					{
						convertHiHat(currentMsg, pElHihatPedal->typeHalfOpen->get());
					}
				}
				else if (pElHihatPedal->isBlueDetectionByAccent->get() && !pElHihatPedal->isHalfOpen() && !bClosing)
				{
					// Above security position ?
					if (currentControlPos > pElHihatPedal->securityPosition->get() || pElHihatPedal->isBlueAccentOverride->get())
					{
						// Accented notes only detected on hi-hat edge (bow are alwyas yellow)
						if (pElHihat->isA(currentMsg.getOriginalNote(), DrumNote::EDGE))
						{
							// When blue detection by speed is activated 
							// and if the blue state is false because of a closing movement we don't apply linear functions
							if (!pElHihatPedal->isBlueDetectionBySpeed->get() || pElHihatPedal->getBlueStateChangeReason()!=HiHatPedalElement::CLOSING_MOVEMENT)
							{
								float y = 0.f;
								if (LinearFunction::apply(pElHihatPedal->funcBlueAccent->get(), currentControlPos, y) && currentMsg.getValue() > y)
								{
									convertHiHat(currentMsg, pElHihatPedal->typeOpen->get());
									hitState = HiHatPositionCurve::HHS_OPEN;
									hitReason = HiHatPedalElement::REASON_ACCENT;
								}
							}
						}
					}
				}

				if (pElHihatPedal->isFootCancelAfterPedalHit->get() && !lastMsgSent[Pad::HIHAT_PEDAL].empty())
				{
					const MidiMessage& rLastHiHatPedal = lastMsgSent[Pad::HIHAT_PEDAL].front();
					if (pElHihatPedal->isA(rLastHiHatPedal.getOriginalNote()))
					{
						if (	currentMsg.isInTimeWindow(rLastHiHatPedal, pElHihatPedal->footCancelAfterPedalHitMaskTime->get()) &&
								currentMsg.getValue() < pElHihatPedal->footCancelAfterPedalHitVelocity->get())
						{
							currentMsg.ignore(MidiMessage::IGNORED_BECAUSE_PEDAL_HIT);
						}
					}
				}

				currentMsg.hiHatState = hitState;
				currentMsg.hiHatReason = hitReason;

				if (!currentMsg.isIgnored())
				{
					pElHihat->applyFlam(pads, lastMsgSent, &currentMsg);
				}
				break;
			}

		case Pad::SNARE:
		case Pad::TOM1:
		case Pad::TOM2:
		case Pad::TOM3:
		case Pad::LEFT_CHAMELEON_CRASH:
		case Pad::RIGHT_CRASH:
		case Pad::LEFT_CRASH:
		case Pad::RIGHT_CHAMELEON_CRASH:
		case Pad::RIDE:
		case Pad::BASS_DRUM:
		case Pad::OPEN_HIHAT:
		case Pad::SIZZLE_HIHAT:
			{
				if (!applyChameleon(currentMsg, lastMsgSent))
				{
					pads[currentMsg.padType]->applyFlam(pads, lastMsgSent, &currentMsg);
				}
				break;
			}

		default:
			{
				break;
			}
		}
	}
}

/**
 * Convert a hi-hat hit to the pad selected for the open or half-open state.
 */
void MidiEngine::convertHiHat(MidiMessage& currentMsg, int targetType)
{
	if (targetType!=Pad::HIHAT) // Otherwise the hit is unchanged
	{
		currentMsg.changeNoteTo(_pCurrentSlot->getPads()[targetType].get());
	}
}

/**
 * Change the output note of a chameleon crash hit at the same time as one of its triggers.
 * When 2 crashes are involved the first hit is already sent, so the second one is changed.
 * @return true if a chameleon conversion was done
 */
bool MidiEngine::applyChameleon(MidiMessage& currentMsg, MidiMessage::DictHistory& lastMsgSent)
{
	Pad::List& pads = _pCurrentSlot->getPads();
	const int currentType = currentMsg.padType;
	const Pad::Ptr& pCurrent = pads[currentType];

	// The current pad is a chameleon
	const int currentWindow = pCurrent->chameleonTimeWindow->get();
	Pad::ChameleonTriggers::const_iterator it = pCurrent->chameleonTriggers.begin();
	while (it!=pCurrent->chameleonTriggers.end())
	{
		const int triggerType = (it++)->first;
		if (!pCurrent->isChameleonWith(triggerType))
		{
			continue;
		}

		const bool bPrevious = Pad::isCrash(triggerType) || _inputBufferedMessages.empty();
		const MidiMessage* pTrigger = bPrevious?getPreviousMessage(pads[triggerType], lastMsgSent):getNextMessage(pads[triggerType]);
		if (pTrigger && currentMsg.isInTimeWindow(*pTrigger, currentWindow) && !(Pad::isCrash(triggerType) && pTrigger->isAlreadyModified()))
		{
			currentMsg.changeNoteTo(pads[pCurrent->typeChameleon->get()].get());
			return true;
		}
	}

	// The current pad is a trigger
	const Pad::Type crashes[] = {Pad::LEFT_CHAMELEON_CRASH, Pad::LEFT_CRASH, Pad::RIGHT_CRASH, Pad::RIGHT_CHAMELEON_CRASH};
	for (size_t i=0; i<sizeof(crashes)/sizeof(crashes[0]); ++i)
	{
		const Pad::Ptr& pChameleon = pads[crashes[i]];
		if (!pChameleon->isChameleonWith(currentType))
		{
			continue;
		}

		Pad* pTarget = pads[pChameleon->typeChameleon->get()].get();
		const int window = pChameleon->chameleonTimeWindow->get();
		if (Pad::isCrash(currentType))
		{
			const MidiMessage* pPrevious = getPreviousMessage(pChameleon, lastMsgSent);
			if (pPrevious && !pPrevious->isAlreadyModified() && currentMsg.isInTimeWindow(*pPrevious, window))
			{
				currentMsg.changeNoteTo(pTarget);
				return true;
			}
		}
		else
		{
			MidiMessage* pNext = getNextMessage(pChameleon);
			if (pNext && currentMsg.isInTimeWindow(*pNext, window))
			{
				pNext->changeNoteTo(pTarget);
				return true;
			}
		}
	}

	return false;
}

MidiMessage* MidiEngine::getPreviousMessage(const boost::shared_ptr<Pad>& pElement, MidiMessage::DictHistory& lastMsgSent)
{
	MidiMessage::History& rHistory = lastMsgSent[pElement->type->get()];
	return !rHistory.empty() && pElement->isA(rHistory.front().getOriginalNote())?&rHistory.front():NULL;
}

MidiMessage* MidiEngine::getNextMessage(const boost::shared_ptr<Pad>& pElement, int msgType)
{
	MidiMessage* pResult = NULL;
	MidiMessage::List::iterator it = _inputBufferedMessages.begin();
	while (it!=_inputBufferedMessages.end())
	{
		MidiMessage& r = *(it++);
		if (&r!=_pTransformed && r.getMsgType() == msgType && pElement->isA(r.getOriginalNote()))
		{
			pResult = &r;
			break;
		}
	}
	return pResult;
}

void MidiEngine::sendMidiMessages(MidiMessage::List& midiMessages, bool bForce)
{
	MidiMessage::List::iterator it = midiMessages.begin();
	while (it!=midiMessages.end())
	{
		MidiMessage& msg = *(it++);
		sendMidiMessage(msg, bForce);
	}
}

void MidiEngine::popInputBuffer(PtTimestamp timestamp)
{
	if (_inputBufferLength)
	{
		while (!_inputBufferedMessages.empty())
		{
			MidiMessage& midiMessage = _inputBufferedMessages.front();

			// Is it time to transform and send buffered messages ?
			if (timestamp - midiMessage.getTimestamp() >= _inputBufferLength)
			{
				_pTransformed = &midiMessage;
				transform(midiMessage);
				_pTransformed = NULL;
				_inputBufferedMessages.pop_front();
			}
			else
			{
				// No need to continue
				break;
			}
		}
	}

	while (!_falseHits.empty() && timestamp-_falseHits.front().getTimestamp()>=_inputBufferLength)
	{
		notifyIgnoredHit(_falseHits.front());
		_falseHits.pop_front();
	}
}

void MidiEngine::trackSentNoteOn(const MidiMessage& msg)
{
	_activeOutputNotes[getActiveNoteKey(msg)].push_back(msg.getOutputNote());
}

MidiEngine::ActiveNoteKey MidiEngine::getActiveNoteKey(const MidiMessage& msg)
{
	return ActiveNoteKey(static_cast<unsigned char>(msg.getStatus() & 0x0F), msg.getOriginalNote());
}

void MidiEngine::resolveNoteOff(MidiMessage& msg)
{
	ActiveNoteStack::iterator it = _activeOutputNotes.find(getActiveNoteKey(msg));
	if (it == _activeOutputNotes.end() || it->second.empty())
	{
		// No tracked NOTE ON: keep the default output note set by classify()
		return;
	}

	const MidiMessage::Data outputNote = it->second.back();
	it->second.pop_back();
	if (it->second.empty())
	{
		_activeOutputNotes.erase(it);
	}

	msg.changeNoteTo(outputNote, false);
}

void MidiEngine::clearActiveNotes()
{
	_activeOutputNotes.clear();
}
