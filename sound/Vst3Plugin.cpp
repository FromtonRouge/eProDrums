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
#include "Vst3Plugin.h"
#include "PluginWindow.h"

#include <pluginterfaces/base/ibstream.h>
#include <pluginterfaces/vst/ivstmessage.h>
#include <pluginterfaces/vst/ivstmidicontrollers.h>
#include <public.sdk/source/vst/hosting/hostclasses.h>

#include <QtCore/QDataStream>
#include <QtCore/QDir>
#include <QtCore/QFileInfo>
#include <QtCore/QIODevice>
#include <QtCore/QTimer>

#include <algorithm>
#include <cstring>

#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>

using namespace Steinberg;
using namespace Steinberg::Vst;

namespace
{
	const quint32 STATE_MAGIC = 0x65504456; // "ePDV"

	/// State of a plugin in memory
	class StateStream : public IBStream
	{
	public:
		explicit StateStream(const QByteArray& data=QByteArray()): _data(data), _position(0), _count(1) {}
		virtual ~StateStream() {}

		const QByteArray& getData() const {return _data;}

		tresult PLUGIN_API read(void* pBuffer, int32 size, int32* pRead) override
		{
			const int32 count = int32(std::max<int64>(0, std::min<int64>(size, _data.size()-_position)));
			if (count>0)
			{
				memcpy(pBuffer, _data.constData()+_position, size_t(count));
				_position += count;
			}
			if (pRead)
			{
				*pRead = count;
			}
			return kResultTrue;
		}

		tresult PLUGIN_API write(void* pBuffer, int32 size, int32* pWritten) override
		{
			if (size<0)
			{
				return kInvalidArgument;
			}
			if (_position+size>_data.size())
			{
				_data.resize(_position+size);
			}
			memcpy(_data.data()+_position, pBuffer, size_t(size));
			_position += size;
			if (pWritten)
			{
				*pWritten = size;
			}
			return kResultTrue;
		}

		tresult PLUGIN_API seek(int64 position, int32 mode, int64* pResult) override
		{
			const int64 target = position+(mode==kIBSeekCur ? _position : mode==kIBSeekEnd ? int64(_data.size()) : 0);
			if (target<0)
			{
				return kInvalidArgument;
			}
			_position = target;
			if (pResult)
			{
				*pResult = _position;
			}
			return kResultTrue;
		}

		tresult PLUGIN_API tell(int64* pPosition) override
		{
			if (!pPosition)
			{
				return kInvalidArgument;
			}
			*pPosition = _position;
			return kResultTrue;
		}

		tresult PLUGIN_API queryInterface(const TUID iid, void** ppObject) override
		{
			QUERY_INTERFACE(iid, ppObject, FUnknown::iid, IBStream)
			QUERY_INTERFACE(iid, ppObject, IBStream::iid, IBStream)
			*ppObject = nullptr;
			return kNoInterface;
		}
		uint32 PLUGIN_API addRef() override {return ++_count;}
		uint32 PLUGIN_API release() override
		{
			const uint32 count = --_count;
			if (count==0)
			{
				delete this;
			}
			return count;
		}

	private:
		QByteArray			_data;
		int64				_position;
		std::atomic<uint32>	_count;
	};

	HostApplication& getHost()
	{
		static HostApplication host;
		return host;
	}

	QString toText(const char* pText, size_t size)
	{
		return QString::fromUtf8(pText, qsizetype(strnlen(pText, size))).trimmed();
	}

	QString toId(const TUID id)
	{
		return QString::fromLatin1(QByteArray(id, sizeof(TUID)).toHex());
	}

	/// A plugin is a file, or a folder with the files of each system
	QString findLibrary(const QString& path)
	{
		const QFileInfo info(path);
		return info.isDir() ? info.absoluteFilePath()+"/Contents/x86_64-win/"+info.fileName() : info.absoluteFilePath();
	}
}

Vst3Plugin::Vst3Plugin(QObject* pParent):QObject(pParent),
	_bSeparateController(false),
	_pWindow(nullptr),
	_context(),
	_events(512),
	_channelCount(16),
	_bStarted(false),
	_bOffline(false),
	_restartFlags(0),
	_pChannels()
{
	for (auto& rChannel : _mapping)
	{
		rChannel.fill(kNoParamId);
	}
	QTimer* pTimer = new QTimer(this);
	connect(pTimer, &QTimer::timeout, this, &Vst3Plugin::onTimer);
	pTimer->start(30);
}

Vst3Plugin::~Vst3Plugin()
{
	destroy();
}

bool Vst3Plugin::open(const QString& path, QString& rError)
{
	typedef bool (PLUGIN_API *InitFunction)();
	typedef IPluginFactory* (PLUGIN_API *FactoryFunction)();

	const QString library = QDir::toNativeSeparators(findLibrary(path));
	HMODULE module = LoadLibraryExW(reinterpret_cast<LPCWSTR>(library.utf16()), nullptr, LOAD_LIBRARY_SEARCH_DLL_LOAD_DIR|LOAD_LIBRARY_SEARCH_DEFAULT_DIRS);
	if (!module)
	{
		module = LoadLibraryW(reinterpret_cast<LPCWSTR>(library.utf16())); // Some plugins have their libraries in the path
	}
	if (!module)
	{
		rError = tr("Windows can't load this file (error %1)").arg(GetLastError());
		return false;
	}
	const FactoryFunction getFactory = reinterpret_cast<FactoryFunction>(GetProcAddress(module, "GetPluginFactory"));
	if (!getFactory)
	{
		rError = tr("This file is not a VST3 plugin");
		return false;
	}
	const InitFunction init = reinterpret_cast<InitFunction>(GetProcAddress(module, "InitDll"));
	if (init && !init())
	{
		rError = tr("The plugin does not start");
		return false;
	}
	_pFactory = owned(getFactory());
	if (!_pFactory)
	{
		rError = tr("The plugin is empty");
		return false;
	}
	FUnknownPtr<IPluginFactory3> pFactory3(_pFactory);
	if (pFactory3)
	{
		pFactory3->setHostContext(&getHost());
	}

	PFactoryInfo factoryInfo;
	const QString vendor = _pFactory->getFactoryInfo(&factoryInfo)==kResultOk ? toText(factoryInfo.vendor, PFactoryInfo::kNameSize) : QString();
	FUnknownPtr<IPluginFactory2> pFactory2(_pFactory);
	for (int32 i=0; i<_pFactory->countClasses(); ++i)
	{
		PClassInfo2 info;
		memset(&info, 0, sizeof(info));
		if (!pFactory2 || pFactory2->getClassInfo2(i, &info)!=kResultOk)
		{
			PClassInfo simple;
			if (_pFactory->getClassInfo(i, &simple)!=kResultOk)
			{
				continue;
			}
			memcpy(info.cid, simple.cid, sizeof(TUID));
			memcpy(info.category, simple.category, sizeof(simple.category));
			memcpy(info.name, simple.name, sizeof(simple.name));
		}
		if (toText(info.category, PClassInfo::kCategorySize)!=kVstAudioEffectClass)
		{
			continue;
		}
		const QStringList categories = toText(info.subCategories, PClassInfo2::kSubCategoriesSize).split('|');
		_infos.append(Info{toId(info.cid), toText(info.name, PClassInfo::kNameSize), toText(info.vendor, PClassInfo2::kVendorSize), categories.contains("Instrument")});
		if (_infos.last().vendor.isEmpty())
		{
			_infos.last().vendor = vendor;
		}
		_classes.push_back(info);
	}
	if (_infos.isEmpty())
	{
		rError = tr("The plugin is empty");
	}
	return !_infos.isEmpty();
}

bool Vst3Plugin::create(const QString& id, QString& rError)
{
	int index = -1;
	for (int i=0; i<_infos.size() && index<0; ++i)
	{
		if (id.isEmpty() ? _infos[i].bInstrument : _infos[i].id==id)
		{
			index = i;
		}
	}
	if (index<0)
	{
		rError = tr("There is no instrument in this plugin");
		return false;
	}
	_name = _infos[index].name;

	void* pObject = nullptr;
	if (_pFactory->createInstance(_classes[size_t(index)].cid, IComponent::iid, &pObject)!=kResultOk || !pObject)
	{
		rError = tr("The plugin does not start");
		return false;
	}
	_pComponent = owned(static_cast<IComponent*>(pObject));
	if (_pComponent->initialize(&getHost())!=kResultOk)
	{
		rError = tr("The plugin does not start");
		_pComponent = nullptr;
		return false;
	}
	_pProcessor = FUnknownPtr<IAudioProcessor>(_pComponent).getInterface();
	if (!_pProcessor)
	{
		rError = tr("The plugin has no sound");
		return false;
	}

	// The window and the sound can be two objects
	_pController = FUnknownPtr<IEditController>(_pComponent).getInterface();
	if (!_pController)
	{
		TUID controllerId;
		pObject = nullptr;
		if (_pComponent->getControllerClassId(controllerId)==kResultOk && _pFactory->createInstance(controllerId, IEditController::iid, &pObject)==kResultOk && pObject)
		{
			_pController = owned(static_cast<IEditController*>(pObject));
			_bSeparateController = _pController->initialize(&getHost())==kResultOk;
			if (!_bSeparateController)
			{
				_pController = nullptr;
			}
		}
	}
	if (_pController)
	{
		_pController->setComponentHandler(this);
	}
	if (_bSeparateController)
	{
		FUnknownPtr<IConnectionPoint> pFirst(_pComponent);
		FUnknownPtr<IConnectionPoint> pSecond(_pController);
		if (pFirst && pSecond)
		{
			pFirst->connect(pSecond);
			pSecond->connect(pFirst);
		}
		IPtr<StateStream> pState = owned(new StateStream());
		if (_pComponent->getState(pState)==kResultOk)
		{
			pState->seek(0, IBStream::kIBSeekSet, nullptr);
			_pController->setComponentState(pState);
		}
	}
	return true;
}

bool Vst3Plugin::start(int rate, bool bOffline, QString& rError)
{
	stop();
	if (!_pProcessor)
	{
		rError = tr("There is no plugin");
		return false;
	}
	if (_pComponent->getBusCount(kAudio, kOutput)<=0 || _pComponent->getBusCount(kEvent, kInput)<=0)
	{
		rError = tr("This plugin is not an instrument: it does not play notes");
		return false;
	}
	_bOffline = bOffline;

	BusInfo busInfo;
	_channelCount = _pComponent->getBusInfo(kEvent, kInput, 0, busInfo)==kResultOk ? std::max<int>(1, busInfo.channelCount) : 16;

	// Only the main output, in stereo. The other ones are the separate microphones of a drum kit
	const int32 inputCount = _pComponent->getBusCount(kAudio, kInput);
	const int32 outputCount = _pComponent->getBusCount(kAudio, kOutput);
	std::vector<SpeakerArrangement> inputs(size_t(std::max<int32>(1, inputCount)), SpeakerArr::kStereo);
	std::vector<SpeakerArrangement> outputs(size_t(outputCount), SpeakerArr::kStereo);
	_pProcessor->setBusArrangements(inputs.data(), inputCount, outputs.data(), outputCount);

	ProcessSetup processSetup;
	processSetup.processMode = bOffline ? kOffline : kRealtime;
	processSetup.symbolicSampleSize = kSample32;
	processSetup.maxSamplesPerBlock = MAX_BLOCK;
	processSetup.sampleRate = rate;
	if (_pProcessor->setupProcessing(processSetup)!=kResultOk)
	{
		rError = tr("The plugin refuses %1 Hz").arg(rate);
		return false;
	}
	for (int32 i=0; i<inputCount; ++i)
	{
		_pComponent->activateBus(kAudio, kInput, i, false);
	}
	for (int32 i=0; i<outputCount; ++i)
	{
		_pComponent->activateBus(kAudio, kOutput, i, i==0);
	}
	_pComponent->activateBus(kEvent, kInput, 0, true);

	_data.prepare(*_pComponent, MAX_BLOCK, kSample32);
	_data.processMode = processSetup.processMode;
	_data.inputEvents = &_events;
	_data.inputParameterChanges = &_inputChanges;
	_data.outputParameterChanges = &_outputChanges;
	_data.processContext = &_context;
	for (int32 i=0; i<_data.numInputs+_data.numOutputs; ++i) // The library does not do it
	{
		clear(i<_data.numInputs ? _data.inputs[i] : _data.outputs[i-_data.numInputs], MAX_BLOCK);
	}
	memset(&_context, 0, sizeof(_context));
	_context.sampleRate = rate;
	_context.tempo = 120;
	_context.timeSigNumerator = 4;
	_context.timeSigDenominator = 4;
	// Never kPlaying: a plugin with its own songs would play them alone
	_context.state = ProcessContext::kTempoValid|ProcessContext::kTimeSigValid|ProcessContext::kProjectTimeMusicValid|ProcessContext::kContTimeValid;

	if (_pComponent->setActive(true)!=kResultOk)
	{
		rError = tr("The plugin does not start");
		return false;
	}
	_pProcessor->setProcessing(true); // Some plugins answer "not implemented"
	readMapping();
	_restartFlags = 0; // What the start itself has changed is already used: otherwise the plugin would be started again for ever
	_bStarted = true;
	return true;
}

void Vst3Plugin::stop()
{
	if (_bStarted)
	{
		_bStarted = false;
		_pProcessor->setProcessing(false);
		_pComponent->setActive(false);
		_events.clear();
		_inputChanges.clearQueue();
	}
}

void Vst3Plugin::destroy()
{
	closeWindow();
	stop();
	if (_pController)
	{
		_pController->setComponentHandler(nullptr);
	}
	if (_bSeparateController)
	{
		FUnknownPtr<IConnectionPoint> pFirst(_pComponent);
		FUnknownPtr<IConnectionPoint> pSecond(_pController);
		if (pFirst && pSecond)
		{
			pFirst->disconnect(pSecond);
			pSecond->disconnect(pFirst);
		}
		_pController->terminate();
		_bSeparateController = false;
	}
	_pController = nullptr;
	_pProcessor = nullptr;
	if (_pComponent)
	{
		_data.unprepare();
		_pComponent->terminate();
		_pComponent = nullptr;
	}
	_pFactory = nullptr;
}

int Vst3Plugin::getLatency() const
{
	return _pProcessor ? int(_pProcessor->getLatencySamples()) : 0;
}

QByteArray Vst3Plugin::getState() const
{
	QByteArray component;
	QByteArray controller;
	if (_pComponent)
	{
		IPtr<StateStream> pState = owned(new StateStream());
		if (_pComponent->getState(pState)==kResultOk)
		{
			component = pState->getData();
		}
	}
	if (_pController)
	{
		IPtr<StateStream> pState = owned(new StateStream());
		if (_pController->getState(pState)==kResultOk)
		{
			controller = pState->getData();
		}
	}
	QByteArray result;
	if (!component.isEmpty() || !controller.isEmpty())
	{
		QDataStream stream(&result, QIODevice::WriteOnly);
		stream.setVersion(QDataStream::Qt_5_0);
		stream << STATE_MAGIC << component << controller;
	}
	return result;
}

bool Vst3Plugin::setState(const QByteArray& state)
{
	QDataStream stream(state);
	stream.setVersion(QDataStream::Qt_5_0);
	quint32 magic = 0;
	QByteArray component;
	QByteArray controller;
	stream >> magic >> component >> controller;
	if (stream.status()!=QDataStream::Ok || magic!=STATE_MAGIC || !_pComponent)
	{
		return false;
	}
	bool bResult = true;
	if (!component.isEmpty())
	{
		bResult = _pComponent->setState(owned(new StateStream(component)))==kResultOk;
		if (_pController)
		{
			_pController->setComponentState(owned(new StateStream(component)));
		}
	}
	if (_pController && !controller.isEmpty())
	{
		_pController->setState(owned(new StateStream(controller)));
	}
	return bResult;
}

bool Vst3Plugin::showWindow()
{
	if (!_pWindow)
	{
		if (!_pController)
		{
			return false;
		}
		const IPtr<IPlugView> pView = owned(_pController->createView(ViewType::kEditor));
		if (!pView || pView->isPlatformTypeSupported(kPlatformTypeHWND)!=kResultTrue)
		{
			return false;
		}
		_pWindow = new PluginWindow(pView, _name);
		connect(_pWindow, &PluginWindow::signalClosed, this, [this]()
		{
			closeWindow();
			emit signalChanged(); // Some plugins do not say that they were changed
		});
		if (!_pWindow->attach())
		{
			closeWindow();
			return false;
		}
	}
	_pWindow->showInFront();
	return true;
}

void Vst3Plugin::closeWindow()
{
	if (_pWindow)
	{
		_pWindow->detach();
		_pWindow->disconnect(this);
		_pWindow->deleteLater();
		_pWindow = nullptr;
	}
}

/// The controllers of the midi are parameters of the plugin: position of the pedal...
void Vst3Plugin::readMapping()
{
	FUnknownPtr<IMidiMapping> pMapping(_pController);
	for (int channel=0; channel<int(_mapping.size()); ++channel)
	{
		for (int controller=0; controller<CONTROLLER_COUNT; ++controller)
		{
			ParamID id = kNoParamId;
			const bool bFound = pMapping && channel<_channelCount && pMapping->getMidiControllerAssignment(0, int16(channel), CtrlNumber(controller), id)==kResultTrue;
			_mapping[size_t(channel)][size_t(controller)] = bFound ? id : kNoParamId;
		}
	}
}

void Vst3Plugin::send(int offset, int status, int data1, int data2)
{
	const int channel = (status&0x0F)<_channelCount ? status&0x0F : 0;
	Event event;
	memset(&event, 0, sizeof(event));
	event.sampleOffset = offset;
	event.flags = Event::kIsLive;
	switch (status&0xF0)
	{
	case 0x90:
	case 0x80:
		{
			if ((status&0xF0)==0x90 && data2>0)
			{
				event.type = Event::kNoteOnEvent;
				event.noteOn.channel = int16(channel);
				event.noteOn.pitch = int16(data1);
				event.noteOn.velocity = float(data2)/127.f;
				event.noteOn.noteId = -1;
			}
			else
			{
				event.type = Event::kNoteOffEvent;
				event.noteOff.channel = int16(channel);
				event.noteOff.pitch = int16(data1);
				event.noteOff.velocity = (status&0xF0)==0x80 ? float(data2)/127.f : 0.f;
				event.noteOff.noteId = -1;
			}
			_events.addEvent(event);
			break;
		}
	case 0xA0: // A cymbal held by the hand
		{
			event.type = Event::kPolyPressureEvent;
			event.polyPressure.channel = int16(channel);
			event.polyPressure.pitch = int16(data1);
			event.polyPressure.pressure = float(data2)/127.f;
			event.polyPressure.noteId = -1;
			_events.addEvent(event);
			break;
		}
	case 0xB0:
	case 0xD0:
		{
			const bool bPressure = (status&0xF0)==0xD0;
			const ParamID id = _mapping[size_t(channel)][size_t(bPressure ? int(kAfterTouch) : data1)];
			if (id!=kNoParamId)
			{
				int32 index = 0;
				IParamValueQueue* pQueue = _inputChanges.addParameterData(id, index);
				if (pQueue)
				{
					pQueue->addPoint(offset, double(bPressure ? data1 : data2)/127., index);
				}
			}
			break;
		}
	default:
		{
			break;
		}
	}
}

void Vst3Plugin::clear(AudioBusBuffers& rBus, int count)
{
	for (int32 i=0; i<rBus.numChannels; ++i)
	{
		if (rBus.channelBuffers32 && rBus.channelBuffers32[i])
		{
			std::fill(rBus.channelBuffers32[i], rBus.channelBuffers32[i]+count, 0.f);
		}
	}
}

const float* const* Vst3Plugin::process(int count)
{
	if (!_bStarted)
	{
		return nullptr;
	}
	if (_mutex.try_lock())
	{
		for (const Edit& edit : _edits)
		{
			int32 index = 0;
			IParamValueQueue* pQueue = _inputChanges.addParameterData(edit.id, index);
			if (pQueue)
			{
				pQueue->addPoint(0, edit.value, index);
			}
		}
		_edits.clear();
		_mutex.unlock();
	}

	_data.numSamples = count;
	for (int32 i=0; i<_data.numOutputs; ++i)
	{
		_data.outputs[i].silenceFlags = 0;
	}
	if (_data.numOutputs>0)
	{
		clear(_data.outputs[0], count); // Some plugins write nothing while they load their sounds
	}
	const tresult result = _pProcessor->process(_data);
	_events.clear();
	_inputChanges.clearQueue();
	_context.continousTimeSamples += count;

	if (_outputChanges.getParameterCount()>0)
	{
		if (_mutex.try_lock())
		{
			for (int32 i=0; i<_outputChanges.getParameterCount() && _outputs.size()<1000; ++i)
			{
				IParamValueQueue* pQueue = _outputChanges.getParameterData(i);
				int32 offset = 0;
				ParamValue value = 0;
				if (pQueue && pQueue->getPointCount()>0 && pQueue->getPoint(pQueue->getPointCount()-1, offset, value)==kResultTrue)
				{
					_outputs.push_back(Edit{pQueue->getParameterId(), value});
				}
			}
			_mutex.unlock();
		}
		_outputChanges.clearQueue();
	}
	if (result!=kResultOk || _data.numOutputs<=0 || _data.outputs[0].numChannels<=0)
	{
		return nullptr;
	}
	_pChannels[0] = _data.outputs[0].channelBuffers32[0];
	_pChannels[1] = _data.outputs[0].channelBuffers32[_data.outputs[0].numChannels>1 ? 1 : 0]; // Some plugins only have one
	return _pChannels;
}

tresult PLUGIN_API Vst3Plugin::performEdit(ParamID id, ParamValue value)
{
	{
		std::lock_guard<std::mutex> lock(_mutex);
		if (_edits.size()<10000) // Nobody takes them if the sound is stopped
		{
			_edits.push_back(Edit{id, value});
		}
	}
	emit signalChanged();
	return kResultOk;
}

tresult PLUGIN_API Vst3Plugin::restartComponent(int32 flags)
{
	_restartFlags |= flags; // Can be called from any thread
	return kResultOk;
}

tresult PLUGIN_API Vst3Plugin::queryInterface(const TUID iid, void** ppObject)
{
	QUERY_INTERFACE(iid, ppObject, FUnknown::iid, IComponentHandler)
	QUERY_INTERFACE(iid, ppObject, IComponentHandler::iid, IComponentHandler)
	*ppObject = nullptr;
	return kNoInterface;
}

void Vst3Plugin::onTimer()
{
	std::vector<Edit> outputs;
	{
		std::lock_guard<std::mutex> lock(_mutex);
		outputs.swap(_outputs);
	}
	if (_pController)
	{
		for (const Edit& edit : outputs)
		{
			_pController->setParamNormalized(edit.id, edit.value);
		}
	}
	const int flags = _restartFlags.exchange(0);
	if (flags!=0)
	{
		emit signalRestart(flags&(kReloadComponent|kIoChanged|kLatencyChanged|kMidiCCAssignmentChanged));
	}
}
