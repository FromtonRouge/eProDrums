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

#include <QtWidgets/QApplication>
#include <QtWidgets/QMessageBox>
#include <QtCore/QMetaType>
#include <iostream>
#include <cmath>

#include <boost/shared_ptr.hpp>
#include <boost/format.hpp>

namespace {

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
		if (deltaTimeInS==0.0f) // it happens and we don't want that (infinite acceleration)
		{
			rCurrent = previous; // Copy the previous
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
	_running(false)
{
	qRegisterMetaType<MidiMessage>();

	_pollTimer.setTimerType(Qt::PreciseTimer);
	_pollTimer.setInterval(1);
	connect(&_pollTimer, SIGNAL(timeout()), this, SLOT(pollMidi()));

	Pm_Initialize();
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
	Pm_Terminate();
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

	Pm_Terminate();
}

void MidiEngine::start(const QString& midiInName, const QString& midiOutName, int midiInHintId, int midiOutHintId)
{
	clearAverageLatency();
	clearActiveNotes();

	Pm_Initialize();

#define INPUT_BUFFER_SIZE 0 // if INPUT_BUFFER_SIZE is 0, PortMidi uses a default value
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
			TIME_PROC,
			TIME_INFO);
	if (error!=pmNoError)
	{
		QMessageBox::critical(QApplication::activeWindow(), tr("Midi Error"),
			tr("Cannot open midi in %1, reason : %2").arg(resolvedMidiInName).arg(Pm_GetErrorText(error)));
		abortStart();
		emit signalStartFailed();
		return;
	}

	// Ignoring sysex, tick, song position etc...
	Pm_SetFilter(_pMidiIn, PM_FILT_REALTIME | PM_FILT_SYSTEMCOMMON);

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
	_pollTimer.start();
	_running = true;
	emit signalStarted();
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

	Pm_Terminate();
	emit signalStopped();
}

void MidiEngine::sendMidiMessage(MidiMessage& midiMessage, bool bForce)
{
	if (!midiMessage.isIgnored() || bForce)
	{
		const int NOT_USED(0); // no latency configuration
		PmError error = Pm_WriteShort(_pMidiOut, NOT_USED, midiMessage.computeOutputMessage());

		PtTimestamp tWrite = static_cast<PtTimestamp>(_midiClock.elapsed());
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
					emit signalMidiOut(_currentHiHatMsgControl);
				}
			}

			// Midi out notification
			emit signalMidiOut(midiMessage);

			// Average latency
			_sumLatency += midiMessage.getLatency();
			_countLatency++;
			emit signalAverageLatency(double(_sumLatency)/_countLatency);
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

	PmEvent buffer[5];
	MidiMessage::Status status = 0;
	MidiMessage::Data data1 = 0;
	MidiMessage::Data data2 = 0;
	while (Pm_Poll(_pMidiIn))
	{
		int eventsReaded = Pm_Read(_pMidiIn, buffer, 5);
		if (eventsReaded < 0) 
		{
			continue;
		}

		for (int i=0; i<eventsReaded; ++i)
		{
			// Unless there was overflow, we should have a message now
			status = Pm_MessageStatus(buffer[i].message);
			data1 = Pm_MessageData1(buffer[i].message);
			data2 = Pm_MessageData2(buffer[i].message);

			MidiMessage midiMessage(timestamp, status, data1, data2);

			if (midiMessage.isNoteOnMsg() && midiMessage.getValue() == 0)
			{
				midiMessage.setAsNoteOff();
			}

			emit signalMidiIn(midiMessage);

			// First filtering, we get note-on, note-off and controller messages
			if (midiMessage.isNoteOnMsg() || midiMessage.isNoteOffMsg() || midiMessage.isControllerMsg())
			{
				if (classify(midiMessage))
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
		}
	}

	// Pop buffers if any
	popInputBuffer(timestamp);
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
		computeSpeedAccelAndJerk(_lastHiHatMsgControl, currentMsg);

		// Set pos, speed, accel, jerk
		const HiHatPedalElement::Ptr& pHiHatPedal = boost::dynamic_pointer_cast<HiHatPedalElement>(pads[Pad::HIHAT_PEDAL]);
		pHiHatPedal->setCurrentControlPos(127-currentMsg.getValue());
		pHiHatPedal->setCurrentDeltaPos(_lastHiHatMsgControl.getValue()-currentMsg.getValue());
		HiHatPedalElement::MovingState movingState = pHiHatPedal->setCurrentControlSpeed(currentMsg.hiHatSpeed);
		pHiHatPedal->setCurrentControlAcceleration(currentMsg.hiHatAcceleration);
		pHiHatPedal->setCurrentJerk(currentMsg.hiHatJerk);

		// Moving state
		switch (movingState)
		{
		case HiHatPedalElement::MS_START_CLOSE:
			{
				emit signalHiHatStartMoving(movingState, pHiHatPedal->getPositionOnCloseBegin(), _lastHiHatMsgControl.getTimestamp());
				break;
			}
		case HiHatPedalElement::MS_START_OPEN:
			{
				emit signalHiHatStartMoving(movingState, pHiHatPedal->getPositionOnOpenBegin(), _lastHiHatMsgControl.getTimestamp());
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
		_currentHiHatMsgControl = _lastHiHatMsgControl;
		_currentHiHatMsgControl.setTimestamp(currentMsg.getTimestamp());
		computeSpeedAccelAndJerk(_lastHiHatMsgControl, _currentHiHatMsgControl);
	}

	// Compute midi message
	computeMessage(currentMsg, _lastMsgSent);

	// Send the message
	sendMidiMessage(currentMsg);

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
		_lastHiHatMsgControl = _currentHiHatMsgControl;
	}
	else if (currentMsg.isControllerMsg() && currentMsg.getOutputNote() == DEFAULT_NOTE_MSG_CTRL)
	{
		_lastHiHatMsgControl = _currentHiHatMsgControl;
	}
}

void MidiEngine::onSlotChanged(const Slot::Ptr& pSlot)
{
	_pCurrentSlot = pSlot;
	clearActiveNotes();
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
	_hiHatControlCC = pDrumKit->getHiHatControlCC();
}

void MidiEngine::computeMessage(MidiMessage& currentMsg, MidiMessage::DictHistory& lastMsgSent)
{
	if (!_pCurrentSlot.get())
	{
		return;
	}

	Pad::List& pads = _pCurrentSlot->getPads();

	const Pad::Ptr& pElSnare =		pads[Pad::SNARE];
	const Pad::Ptr& pElHihat =		pads[Pad::HIHAT];
	const HiHatPedalElement::Ptr& pElHihatPedal =	boost::dynamic_pointer_cast<HiHatPedalElement>(pads[Pad::HIHAT_PEDAL]);
	const Pad::Ptr& pElTom1 =		pads[Pad::TOM1];
	const Pad::Ptr& pElTom2 =		pads[Pad::TOM2];
	const Pad::Ptr& pElTom3 =		pads[Pad::TOM3];
	const Pad::Ptr& pElCrash1 =		pads[Pad::CRASH1];
	const Pad::Ptr& pElCrash2 =		pads[Pad::CRASH2];
	const Pad::Ptr& pElCrash3 =		pads[Pad::CRASH3];
	const Pad::Ptr& pElRide =		pads[Pad::RIDE];
	const Pad::Ptr& pElBassDrum =	pads[Pad::BASS_DRUM];

	int cymbalsSimHitWindow = _pCurrentSlot->cymbalSimHitWindow->get();
	bool mutableCrashWithCrash = _pCurrentSlot->isChameleonCrashWithCrash->get();
	bool mutableCrashWithRide = _pCurrentSlot->isChameleonCrashWithRide->get();
	bool mutableCrashWithSnare = _pCurrentSlot->isChameleonCrashWithSnare->get();
	bool mutableCrashWithTom2 = _pCurrentSlot->isChameleonCrashWithTom2->get();
	bool mutableCrashWithTom3 = _pCurrentSlot->isChameleonCrashWithTom3->get();
	bool bHasNextMidiMessage = !_inputBufferedMessages.empty();

	const int DEFAULT_NOTE_MSG_CTRL(4);
	int currentTime = currentMsg.getTimestamp();
	if (currentMsg.isControllerMsg() && currentMsg.getOutputNote() == DEFAULT_NOTE_MSG_CTRL)
	{
		int currentControlPos = pElHihatPedal->getCurrentControlPos();
		bool bSecured = currentControlPos<=pElHihatPedal->securityPosition->get();
		if (bSecured)
		{
			pElHihatPedal->setBlue(false, HiHatPedalElement::IN_SECURED_ZONE);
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
						pElHihatPedal->setBlue(true, HiHatPedalElement::OPENING_MOVEMENT);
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
						pElHihatPedal->setBlue(false, HiHatPedalElement::CLOSING_MOVEMENT);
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
						pElHihatPedal->setBlue(true, HiHatPedalElement::OPENING_MOVEMENT);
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
						pElHihatPedal->setBlue(false, HiHatPedalElement::CLOSING_MOVEMENT);
					}
				}
				else
				{
					// current speed == 0 => nothing we keep the last blue state (on or off)
				}
			}
		}

		// Blue state by pedal position
		if (!pElHihatPedal->isHalfOpen() && pElHihatPedal->isBlueDetectionByPosition->get())
		{
			if (currentControlPos > pElHihatPedal->controlPosThreshold->get())
			{
				if (pElHihatPedal->getBlueStateEnteringTime()==0)
				{
					pElHihatPedal->setBlueStateEnteringTime(currentTime); }

				if (currentTime-pElHihatPedal->getBlueStateEnteringTime() >= pElHihatPedal->controlPosDelayTime->get())
				{
					pElHihatPedal->setBlue(true, HiHatPedalElement::POSITION_THRESHOLD);
				}
			}
			else if (!pElHihatPedal->isBlueDetectionBySpeed->get())
			{
				pElHihatPedal->setBlueStateEnteringTime(0);
				pElHihatPedal->setBlue(false, HiHatPedalElement::POSITION_THRESHOLD);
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
		MidiMessage::List messagesToSend;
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
						pNextHiHat->ignore(MidiMessage::IGNORED_BECAUSE_FOOT_CANCEL);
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
					currentMsg.ignore(MidiMessage::IGNORED_BECAUSE_FOOT_CANCEL);
				}
				else if (currentMsg.getTimestamp() <= pElHihatPedal->getFootCancelTimeLimit() && currentMsg.getValue() < pElHihatPedal->footCancelVelocity->get())
				{
					currentMsg.ignore(MidiMessage::IGNORED_BECAUSE_FOOT_CANCEL);
				}

				if (pElHihatPedal->isBlue())
				{
					if (!pElHihatPedal->isBowAlwaysYellow->get() || !pElHihat->isA(currentMsg.getOriginalNote(), DrumNote::BOW))
					{
						// Change the yellow hi-hat to blue if the pedal is blue
						currentMsg.changeNoteTo(pElRide.get());
					}
				}
				else if (pElHihatPedal->isBlueDetectionByAccent->get() && !pElHihatPedal->isHalfOpen())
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
									currentMsg.changeNoteTo(pElRide.get());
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
							currentMsg.ignore(MidiMessage::IGNORED_BECAUSE_FOOT_CANCEL);
						}
					}
				}

				// Flam and ghost
				if (!currentMsg.isIgnored())
				{
					pElHihat->applyFlamAndGhost(pads, lastMsgSent, &currentMsg, getNextMessage(pElHihat), messagesToSend);
					sendMidiMessages(messagesToSend, true);
				}
				break;
			}

		case Pad::CRASH1:
			{
				// For the crash 2 we only get the previous
				MidiMessage* pPreviousCRASH2 = NULL;
				if (!lastMsgSent[Pad::CRASH2].empty())
				{
					pPreviousCRASH2 = pads[Pad::CRASH2]->isA(lastMsgSent[Pad::CRASH2].front().getOriginalNote())?&(lastMsgSent[Pad::CRASH2].front()):NULL;
				}

				MidiMessage* pNextOrPreviousRIDE = NULL;
				MidiMessage* pNextOrPreviousSNARE = NULL;
				MidiMessage* pNextOrPreviousTOM2 = NULL;
				MidiMessage* pNextOrPreviousTOM3 = NULL;
				if (bHasNextMidiMessage)
				{
					// Get next messages
					pNextOrPreviousRIDE = getNextMessage(pElRide);
					pNextOrPreviousSNARE = getNextMessage(pElSnare);
					pNextOrPreviousTOM2 = getNextMessage(pElTom2);
					pNextOrPreviousTOM3 = getNextMessage(pElTom3);
				}
				else
				{
					// Get last messages
					if (!lastMsgSent[Pad::RIDE].empty())
					{
						pNextOrPreviousRIDE = pads[Pad::RIDE]->isA(lastMsgSent[Pad::RIDE].front().getOriginalNote())?&(lastMsgSent[Pad::RIDE].front()):NULL;
					}
					if (!lastMsgSent[Pad::SNARE].empty())
					{
						pNextOrPreviousSNARE = pads[Pad::SNARE]->isA(lastMsgSent[Pad::SNARE].front().getOriginalNote())?&(lastMsgSent[Pad::SNARE].front()):NULL;
					}
					if (!lastMsgSent[Pad::TOM2].empty())
					{
						pNextOrPreviousTOM2 = pads[Pad::TOM2]->isA(lastMsgSent[Pad::TOM2].front().getOriginalNote())?&(lastMsgSent[Pad::TOM2].front()):NULL;
					}
					if (!lastMsgSent[Pad::TOM3].empty())
					{
						pNextOrPreviousTOM3 = pads[Pad::TOM3]->isA(lastMsgSent[Pad::TOM3].front().getOriginalNote())?&(lastMsgSent[Pad::TOM3].front()):NULL;
					}
				}

				if (mutableCrashWithCrash && pPreviousCRASH2 && !pPreviousCRASH2->isAlreadyModified() && currentMsg.isInTimeWindow(*pPreviousCRASH2, cymbalsSimHitWindow))
				{
					currentMsg.changeNoteTo(pElHihat.get());
				}
				else if (mutableCrashWithRide && pNextOrPreviousRIDE && currentMsg.isInTimeWindow(*pNextOrPreviousRIDE, cymbalsSimHitWindow))
				{
					currentMsg.changeNoteTo(pElHihat.get());
				}
				else if (mutableCrashWithSnare && pNextOrPreviousSNARE && currentMsg.isInTimeWindow(*pNextOrPreviousSNARE, cymbalsSimHitWindow))
				{
					currentMsg.changeNoteTo(pElHihat.get());
				}
				else if (mutableCrashWithTom2 && pNextOrPreviousTOM2 && currentMsg.isInTimeWindow(*pNextOrPreviousTOM2, cymbalsSimHitWindow))
				{
					currentMsg.changeNoteTo(pElHihat.get());
				}
				else if (mutableCrashWithTom3 && pNextOrPreviousTOM3 && currentMsg.isInTimeWindow(*pNextOrPreviousTOM3, cymbalsSimHitWindow))
				{
					currentMsg.changeNoteTo(pElHihat.get());
				}
				else
				{
					// Flam and ghost
					pElCrash1->applyFlamAndGhost(pads, lastMsgSent, &currentMsg, getNextMessage(pElCrash1), messagesToSend);
					sendMidiMessages(messagesToSend, true);
				}
				break;
			}

		case Pad::CRASH3:
			{
				// Flam and ghost
				pElCrash3->applyFlamAndGhost(pads, lastMsgSent, &currentMsg, getNextMessage(pElCrash3), messagesToSend);
				sendMidiMessages(messagesToSend, true);
				break;
			}

		case Pad::CRASH2:
			{
				MidiMessage* pPreviousAutoConvertCrash = NULL;
				if (!lastMsgSent[Pad::CRASH1].empty())
				{
					pPreviousAutoConvertCrash = pads[Pad::CRASH1]->isA(lastMsgSent[Pad::CRASH1].front().getOriginalNote())?&(lastMsgSent[Pad::CRASH1].front()):NULL;
				}

				if (mutableCrashWithCrash && pPreviousAutoConvertCrash && !pPreviousAutoConvertCrash->isAlreadyModified() && currentMsg.isInTimeWindow(*pPreviousAutoConvertCrash, cymbalsSimHitWindow))
				{
					// Previous was a mutable crash, if the mutable was not changed we have to change the CRASH2 to yellow
					currentMsg.changeNoteTo(pElHihat.get());
				}
				else
				{
					// Flam and ghost
					pElCrash2->applyFlamAndGhost(pads, lastMsgSent, &currentMsg, getNextMessage(pElCrash2), messagesToSend);
					sendMidiMessages(messagesToSend, true);
				}
				break;
			}

		case Pad::RIDE:
			{
				MidiMessage* pNextAutoConvertCrash = getNextMessage(pElCrash1);
				if (mutableCrashWithRide && pNextAutoConvertCrash && currentMsg.isInTimeWindow(*pNextAutoConvertCrash, cymbalsSimHitWindow))
				{
					// Yellow Crash
					pNextAutoConvertCrash->changeNoteTo(pElHihat.get());
				}
				else
				{
					// Flam and ghost
					pElRide->applyFlamAndGhost(pads, lastMsgSent, &currentMsg, getNextMessage(pElRide), messagesToSend);
					sendMidiMessages(messagesToSend, true);
				}
				break;
			}

		case Pad::SNARE:
			{
				MidiMessage* pNextAutoConvertCrash = getNextMessage(pElCrash1);
				if (mutableCrashWithSnare && pNextAutoConvertCrash && currentMsg.isInTimeWindow(*pNextAutoConvertCrash, cymbalsSimHitWindow))
				{
					// Yellow Crash
					pNextAutoConvertCrash->changeNoteTo(pElHihat.get());
				}
				else
				{
					// Flam and ghost
					pElSnare->applyFlamAndGhost(pads, lastMsgSent, &currentMsg, getNextMessage(pElSnare), messagesToSend);
					sendMidiMessages(messagesToSend, true);
				}
				break;
			}

		case Pad::TOM1:
			{
				// Flam and ghost
				pElTom1->applyFlamAndGhost(pads, lastMsgSent, &currentMsg, getNextMessage(pElTom1), messagesToSend);
				sendMidiMessages(messagesToSend, true);
				break;
			}

		case Pad::TOM2:
			{
				MidiMessage* pNextAutoConvertCrash = getNextMessage(pElCrash1);
				if (mutableCrashWithTom2 && pNextAutoConvertCrash && currentMsg.isInTimeWindow(*pNextAutoConvertCrash, cymbalsSimHitWindow))
				{
					// Yellow crash
					pNextAutoConvertCrash->changeNoteTo(pElHihat.get());
				}
				else
				{
					// Flam and ghost
					pElTom2->applyFlamAndGhost(pads, lastMsgSent, &currentMsg, getNextMessage(pElTom2), messagesToSend);
					sendMidiMessages(messagesToSend, true);
				}
				break;
			}

		case Pad::TOM3:
			{
				MidiMessage* pNextAutoConvertCrash = getNextMessage(pElCrash1);
				if (mutableCrashWithTom3 && pNextAutoConvertCrash && currentMsg.isInTimeWindow(*pNextAutoConvertCrash, cymbalsSimHitWindow))
				{
					// Yellow crash
					pNextAutoConvertCrash->changeNoteTo(pElHihat.get());
				}
				else
				{
					// Flam and ghost
					pElTom3->applyFlamAndGhost(pads, lastMsgSent, &currentMsg, getNextMessage(pElTom3), messagesToSend);
					sendMidiMessages(messagesToSend, true);
				}
				break;
			}

		case Pad::BASS_DRUM:
			{
				// Flam and ghost
				pElBassDrum->applyFlamAndGhost(pads, lastMsgSent, &currentMsg, getNextMessage(pElBassDrum), messagesToSend);
				sendMidiMessages(messagesToSend, true);
				break;
			}

		default:
			{
				break;
			}
		}
	}
}

MidiMessage* MidiEngine::getNextMessage(const boost::shared_ptr<Pad>& pElement, int msgType)
{
	MidiMessage* pResult = NULL;
	MidiMessage::List::iterator it = _inputBufferedMessages.begin();
	while (it!=_inputBufferedMessages.end())
	{
		MidiMessage& r = *(it++);
		if (r.getMsgType() == msgType && pElement->isA(r.getOriginalNote()))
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
				transform(midiMessage);
				_inputBufferedMessages.pop_front();
			}
			else
			{
				// No need to continue
				break;
			}
		}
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
