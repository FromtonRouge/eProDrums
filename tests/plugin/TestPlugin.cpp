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
/*
 * A very small drum kit in a VST3 plugin, for the tests: a hit is a short sound whose first sample is the velocity.
 * The note 127 makes it crash, and it refuses 44100 Hz. After the note 126 it is "loading": it writes nothing until the next note.
 * It plays something alone if its host is playing.
 */
#include <pluginterfaces/gui/iplugview.h>
#include <pluginterfaces/vst/ivstevents.h>
#include <pluginterfaces/vst/ivsteditcontroller.h>
#include <pluginterfaces/vst/ivstmidicontrollers.h>
#include <pluginterfaces/vst/ivstparameterchanges.h>
#include <public.sdk/source/vst/vstaudioeffect.h>

#include <pluginterfaces/base/ibstream.h>

#include <windows.h>

#include <cstdlib>
#include <cstring>
#include <vector>

using namespace Steinberg;
using namespace Steinberg::Vst;

static const FUID PROCESSOR_ID(0x65507244, 0x72756D73, 0x54657374, 0x00000001);
static const FUID CONTROLLER_ID(0x65507244, 0x72756D73, 0x54657374, 0x00000002);
static const ParamID PEDAL = 1;		///< Position of the pedal
static const ParamID VOLUME = 2;	///< Saved in the state
static IComponentHandler* pCurrentHandler = nullptr;

class TestProcessor : public AudioEffect
{
public:
	TestProcessor() {setControllerClass(CONTROLLER_ID);}
	static FUnknown* create() {return static_cast<IAudioProcessor*>(new TestProcessor());}

	tresult PLUGIN_API initialize(FUnknown* pContext) override
	{
		const tresult result = AudioEffect::initialize(pContext);
		addAudioOutput(STR16("Main"), SpeakerArr::kStereo);
		addAudioOutput(STR16("Other"), SpeakerArr::kStereo, kAux, 0);
		addEventInput(STR16("Notes"), 16);
		return result;
	}

	tresult PLUGIN_API setupProcessing(ProcessSetup& rSetup) override
	{
		return rSetup.sampleRate==44100 ? kResultFalse : AudioEffect::setupProcessing(rSetup);
	}

	/// Like some plugins, it tells each time that its latency has changed
	tresult PLUGIN_API setActive(TBool state) override
	{
		if (state && pCurrentHandler)
		{
			pCurrentHandler->restartComponent(kLatencyChanged);
		}
		return AudioEffect::setActive(state);
	}

	tresult PLUGIN_API process(ProcessData& rData) override
	{
		for (int32 i=0; rData.inputParameterChanges && i<rData.inputParameterChanges->getParameterCount(); ++i)
		{
			IParamValueQueue* pQueue = rData.inputParameterChanges->getParameterData(i);
			int32 offset = 0;
			ParamValue value = 0;
			if (pQueue && pQueue->getPointCount()>0 && pQueue->getPoint(pQueue->getPointCount()-1, offset, value)==kResultTrue)
			{
				(pQueue->getParameterId()==PEDAL ? _pedal : _volume) = float(value);
			}
		}
		if (rData.numOutputs==0)
		{
			return kResultOk;
		}
		float** ppSamples = rData.outputs[0].channelBuffers32;
		if (_bLoading && (!rData.inputEvents || rData.inputEvents->getEventCount()==0))
		{
			return kResultOk;
		}
		_bLoading = false;
		if (rData.processContext && (rData.processContext->state&ProcessContext::kPlaying))
		{
			_level = 0.5f;
		}
		memset(ppSamples[0], 0, sizeof(float)*size_t(rData.numSamples));
		memset(ppSamples[1], 0, sizeof(float)*size_t(rData.numSamples));
		int32 eventCount = rData.inputEvents ? rData.inputEvents->getEventCount() : 0;
		int32 next = 0;
		for (int32 i=0; i<rData.numSamples; ++i)
		{
			for (; next<eventCount; ++next)
			{
				Event event;
				rData.inputEvents->getEvent(next, event);
				if (event.sampleOffset>i)
				{
					break;
				}
				if (event.type==Event::kNoteOnEvent)
				{
					if (event.noteOn.pitch==127)
					{
						*static_cast<volatile int*>(nullptr) = 1;
					}
					_bLoading = event.noteOn.pitch==126;
					_level = event.noteOn.velocity*_volume;
					_right = event.noteOn.pitch==46 ? _pedal : 1;
					_decay = (event.noteOn.pitch==46 || event.noteOn.pitch==22) && _pedal<0.5f ? 0.9998f : 0.98f; // The open hi-hat rings. The note 42 is always closed
				}
				else if (event.type==Event::kPolyPressureEvent)
				{
					_level = 0;
				}
			}
			ppSamples[0][i] = _level;
			ppSamples[1][i] = _level*_right;
			_level = _level>1e-4f ? _level*_decay : 0;
		}
		return kResultOk;
	}

	tresult PLUGIN_API getState(IBStream* pStream) override {return pStream->write(&_volume, sizeof(_volume));}
	tresult PLUGIN_API setState(IBStream* pStream) override {return pStream->read(&_volume, sizeof(_volume));}

private:
	float	_volume = 1;
	float	_pedal = 0;
	float	_level = 0;
	float	_right = 1;
	float	_decay = 0.98f;
	bool	_bLoading = false;
};

/// An empty window, which sets the volume to 0.5 when it is opened
class TestView : public IPlugView
{
public:
	explicit TestView(IComponentHandler* pHandler): _pHandler(pHandler) {}
	virtual ~TestView() {}

	tresult PLUGIN_API isPlatformTypeSupported(FIDString type) override {return strcmp(type, kPlatformTypeHWND)==0 ? kResultTrue : kResultFalse;}
	tresult PLUGIN_API attached(void* pParent, FIDString) override
	{
		_window = CreateWindowExW(0, L"BUTTON", L"Test", WS_CHILD|WS_VISIBLE, 0, 0, 320, 200, static_cast<HWND>(pParent), nullptr, nullptr, nullptr);
		_pHandler->beginEdit(VOLUME);
		_pHandler->performEdit(VOLUME, 0.5);
		_pHandler->endEdit(VOLUME);
		return _window ? kResultOk : kResultFalse;
	}
	tresult PLUGIN_API removed() override {DestroyWindow(_window); return kResultOk;}
	tresult PLUGIN_API onWheel(float) override {return kResultFalse;}
	tresult PLUGIN_API onKeyDown(char16, int16, int16) override {return kResultFalse;}
	tresult PLUGIN_API onKeyUp(char16, int16, int16) override {return kResultFalse;}
	tresult PLUGIN_API getSize(ViewRect* pSize) override {*pSize = ViewRect(0, 0, 320, 200); return kResultOk;}
	tresult PLUGIN_API onSize(ViewRect*) override {return kResultOk;}
	tresult PLUGIN_API onFocus(TBool) override {return kResultOk;}
	tresult PLUGIN_API setFrame(IPlugFrame*) override {return kResultOk;}
	tresult PLUGIN_API canResize() override {return kResultFalse;}
	tresult PLUGIN_API checkSizeConstraint(ViewRect*) override {return kResultOk;}
	tresult PLUGIN_API queryInterface(const TUID iid, void** ppObject) override
	{
		QUERY_INTERFACE(iid, ppObject, FUnknown::iid, IPlugView)
		QUERY_INTERFACE(iid, ppObject, IPlugView::iid, IPlugView)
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
	IComponentHandler*	_pHandler;
	HWND			_window = nullptr;
	uint32			_count = 1;
};

class TestController : public IEditController, public IMidiMapping
{
public:
	virtual ~TestController() {}
	static FUnknown* create() {return static_cast<IEditController*>(new TestController());}

	tresult PLUGIN_API initialize(FUnknown*) override {return kResultOk;}
	tresult PLUGIN_API terminate() override {return kResultOk;}
	tresult PLUGIN_API setComponentState(IBStream*) override {return kResultOk;}
	tresult PLUGIN_API setState(IBStream*) override {return kResultOk;}
	tresult PLUGIN_API getState(IBStream*) override {return kNotImplemented;}
	int32 PLUGIN_API getParameterCount() override {return 2;}
	tresult PLUGIN_API getParameterInfo(int32 index, ParameterInfo& rInfo) override
	{
		memset(&rInfo, 0, sizeof(rInfo));
		rInfo.id = index==0 ? PEDAL : VOLUME;
		rInfo.flags = ParameterInfo::kCanAutomate;
		return kResultOk;
	}
	tresult PLUGIN_API getParamStringByValue(ParamID, ParamValue, String128) override {return kResultFalse;}
	tresult PLUGIN_API getParamValueByString(ParamID, TChar*, ParamValue&) override {return kResultFalse;}
	ParamValue PLUGIN_API normalizedParamToPlain(ParamID, ParamValue value) override {return value;}
	ParamValue PLUGIN_API plainParamToNormalized(ParamID, ParamValue value) override {return value;}
	ParamValue PLUGIN_API getParamNormalized(ParamID) override {return 0;}
	tresult PLUGIN_API setParamNormalized(ParamID, ParamValue) override {return kResultOk;}
	tresult PLUGIN_API setComponentHandler(IComponentHandler* pHandler) override {_pHandler = pCurrentHandler = pHandler; return kResultOk;}
	IPlugView* PLUGIN_API createView(FIDString) override {return new TestView(_pHandler);}

	tresult PLUGIN_API getMidiControllerAssignment(int32, int16, CtrlNumber number, ParamID& rId) override
	{
		rId = PEDAL;
		return number==kCtrlFoot ? kResultTrue : kResultFalse;
	}

	tresult PLUGIN_API queryInterface(const TUID iid, void** ppObject) override
	{
		QUERY_INTERFACE(iid, ppObject, FUnknown::iid, IEditController)
		QUERY_INTERFACE(iid, ppObject, IPluginBase::iid, IEditController)
		QUERY_INTERFACE(iid, ppObject, IEditController::iid, IEditController)
		QUERY_INTERFACE(iid, ppObject, IMidiMapping::iid, IMidiMapping)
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
	IComponentHandler*	_pHandler = nullptr;
	uint32				_count = 1;
};

class TestFactory : public IPluginFactory2
{
public:
	tresult PLUGIN_API getFactoryInfo(PFactoryInfo* pInfo) override
	{
		*pInfo = PFactoryInfo("eProDrums", "", "", PFactoryInfo::kUnicode);
		return kResultOk;
	}
	int32 PLUGIN_API countClasses() override {return 2;}
	tresult PLUGIN_API getClassInfo(int32 index, PClassInfo* pInfo) override
	{
		*pInfo = PClassInfo(index==0 ? PROCESSOR_ID.toTUID() : CONTROLLER_ID.toTUID(), PClassInfo::kManyInstances, index==0 ? kVstAudioEffectClass : kVstComponentControllerClass, "eProDrums Test Kit");
		return kResultOk;
	}
	tresult PLUGIN_API getClassInfo2(int32 index, PClassInfo2* pInfo) override
	{
		*pInfo = PClassInfo2(index==0 ? PROCESSOR_ID.toTUID() : CONTROLLER_ID.toTUID(), PClassInfo::kManyInstances, index==0 ? kVstAudioEffectClass : kVstComponentControllerClass, "eProDrums Test Kit", 0, "Instrument|Drum", "", "1.0", kVstVersionString);
		return kResultOk;
	}
	tresult PLUGIN_API createInstance(FIDString id, FIDString interfaceId, void** ppObject) override
	{
		FUnknown* pObject = PROCESSOR_ID==FUID::fromTUID(id) ? TestProcessor::create() : CONTROLLER_ID==FUID::fromTUID(id) ? TestController::create() : nullptr;
		if (!pObject)
		{
			return kNoInterface;
		}
		const tresult result = pObject->queryInterface(interfaceId, ppObject);
		pObject->release();
		return result;
	}
	tresult PLUGIN_API queryInterface(const TUID iid, void** ppObject) override
	{
		QUERY_INTERFACE(iid, ppObject, FUnknown::iid, IPluginFactory2)
		QUERY_INTERFACE(iid, ppObject, IPluginFactory::iid, IPluginFactory2)
		QUERY_INTERFACE(iid, ppObject, IPluginFactory2::iid, IPluginFactory2)
		*ppObject = nullptr;
		return kNoInterface;
	}
	uint32 PLUGIN_API addRef() override {return 1;}
	uint32 PLUGIN_API release() override {return 1;}
};

extern "C" __declspec(dllexport) IPluginFactory* PLUGIN_API GetPluginFactory()
{
	static TestFactory factory;
	return &factory;
}
extern "C" __declspec(dllexport) bool InitDll() {return true;}
extern "C" __declspec(dllexport) bool ExitDll() {return true;}
