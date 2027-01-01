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
#include "AsioDevice.h"

#include <QtCore/QObject>
#include <QtCore/QSettings>

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstring>

std::atomic<AsioDevice*> AsioDevice::_pCurrent{nullptr};

namespace
{
	const char* const REGISTRY = "HKEY_LOCAL_MACHINE\\SOFTWARE\\ASIO";

	IASIO* load(const QString& name, QString& rError)
	{
		QSettings registry(REGISTRY, QSettings::NativeFormat);
		const QString id = registry.value(name+"/CLSID").toString();
		CLSID clsid;
		if (id.isEmpty() || FAILED(CLSIDFromString(reinterpret_cast<LPCOLESTR>(id.utf16()), &clsid)))
		{
			rError = QObject::tr("The ASIO driver \"%1\" is not installed").arg(name);
			return nullptr;
		}
		void* pObject = nullptr;
		if (FAILED(CoCreateInstance(clsid, nullptr, CLSCTX_INPROC_SERVER, clsid, &pObject)) || !pObject) // ASIO uses the same identifier twice
		{
			rError = QObject::tr("The ASIO driver \"%1\" does not start").arg(name);
			return nullptr;
		}
		IASIO* pDriver = static_cast<IASIO*>(pObject);
		if (pDriver->init(GetDesktopWindow())!=ASIOTrue)
		{
			char message[256] = {0};
			pDriver->getErrorMessage(message);
			message[sizeof(message)-1] = 0;
			rError = QObject::tr("The ASIO driver \"%1\" does not start. %2").arg(name, QString::fromLocal8Bit(message)).trimmed();
			pDriver->Release();
			return nullptr;
		}
		return pDriver;
	}
}

AsioDevice::AsioDevice(const Loader& loader):_loader(loader ? loader : Loader(load)),
	_pDriver(nullptr),
	_bBuffers(false),
	_bStarted(false),
	_bOutputReady(false),
	_callbacks(),
	_writtenCount(0),
	_clock(0)
{
}

AsioDevice::~AsioDevice()
{
	close();
}

bool AsioDevice::open(const QString& name, const Prepare& prepare, const Render& render, QString& rError)
{
	close();
	QString device = name;
	if (device.isEmpty())
	{
		const QList<Info> infos = findAsio();
		device = infos.isEmpty() ? QString() : infos.first().name;
	}
	_pDriver = _loader(device, rError);
	if (!_pDriver)
	{
		return false;
	}

	const auto fail = [this, &rError](const QString& error)
	{
		rError = error;
		close();
		return false;
	};
	long inputCount = 0;
	long outputCount = 0;
	if (_pDriver->getChannels(&inputCount, &outputCount)!=ASE_OK || outputCount<=0)
	{
		return fail(QObject::tr("This sound card is not connected, or another program uses it"));
	}

	// The rate is the one of the other programs: it is only changed if there is none
	ASIOSampleRate rate = 0;
	if (_pDriver->getSampleRate(&rate)!=ASE_OK || rate<8000)
	{
		if (_pDriver->setSampleRate(48000)!=ASE_OK || _pDriver->getSampleRate(&rate)!=ASE_OK || rate<8000)
		{
			return fail(QObject::tr("This sound card has no sample rate: see its settings"));
		}
	}

	long minimum = 0;
	long maximum = 0;
	long preferred = 0;
	long granularity = 0;
	if (_pDriver->getBufferSize(&minimum, &maximum, &preferred, &granularity)!=ASE_OK || preferred<=0)
	{
		return fail(QObject::tr("The ASIO driver gives no buffer"));
	}

	_format.rate = int(std::lround(rate));
	_format.blockSize = int(preferred);
	_format.channelCount = int(std::min<long>(MAX_CHANNELS, outputCount));
	_buffers.assign(size_t(_format.channelCount), ASIOBufferInfo());
	_types.assign(size_t(_format.channelCount), ASIOSampleType(0));
	for (int i=0; i<_format.channelCount; ++i)
	{
		_buffers[size_t(i)].isInput = ASIOFalse;
		_buffers[size_t(i)].channelNum = i;
	}
	_callbacks.bufferSwitch = &AsioDevice::onBufferSwitch;
	_callbacks.sampleRateDidChange = &AsioDevice::onSampleRate;
	_callbacks.asioMessage = &AsioDevice::onMessage;
	_callbacks.bufferSwitchTimeInfo = &AsioDevice::onBufferSwitchTime;
	_samples.assign(size_t(_format.channelCount)*size_t(preferred), 0.f);
	_render = render;
	_writtenCount = 0;
	if (_pDriver->createBuffers(_buffers.data(), _format.channelCount, preferred, &_callbacks)!=ASE_OK)
	{
		return fail(QObject::tr("The ASIO driver gives no buffer: another program may use this sound card"));
	}
	_bBuffers = true;
	for (int i=0; i<_format.channelCount; ++i)
	{
		ASIOChannelInfo info;
		memset(&info, 0, sizeof(info));
		info.channel = i;
		info.isInput = ASIOFalse;
		float silence = 0;
		double test = 0;
		if (_pDriver->getChannelInfo(&info)!=ASE_OK || !convert(&silence, 1, 1, info.type, &test))
		{
			return fail(QObject::tr("The format of this sound card is not known"));
		}
		_types[size_t(i)] = info.type;
	}
	long inputLatency = 0;
	long outputLatency = 0;
	_pDriver->getLatencies(&inputLatency, &outputLatency);
	_format.latency = 1000.*std::max(outputLatency, preferred)/_format.rate;
	_clock = SampleClock(1e6*_format.latency);
	_bOutputReady = _pDriver->outputReady()==ASE_OK;
	if (!prepare(_format))
	{
		close();
		return false;
	}
	_pCurrent = this;
	if (_pDriver->start()!=ASE_OK)
	{
		return fail(QObject::tr("The sound card does not start: another program may use it"));
	}
	_bStarted = true;
	return true;
}

void AsioDevice::close()
{
	if (!_pDriver)
	{
		return;
	}
	if (_bStarted)
	{
		_pDriver->stop();
		_bStarted = false;
	}
	AsioDevice* pThis = this;
	_pCurrent.compare_exchange_strong(pThis, nullptr);
	if (_bBuffers)
	{
		_pDriver->disposeBuffers();
		_bBuffers = false;
	}
	_pDriver->Release();
	_pDriver = nullptr;
}

bool AsioDevice::showPanel()
{
	return _pDriver && _pDriver->controlPanel()==ASE_OK;
}

void AsioDevice::onBufferSwitch(long index, ASIOBool)
{
	AsioDevice* pThis = _pCurrent;
	if (pThis)
	{
		pThis->render(index);
	}
}

ASIOTime* AsioDevice::onBufferSwitchTime(ASIOTime*, long index, ASIOBool bDirect)
{
	onBufferSwitch(index, bDirect);
	return nullptr;
}

void AsioDevice::onSampleRate(ASIOSampleRate rate)
{
	AsioDevice* pThis = _pCurrent;
	if (pThis && std::lround(rate)!=pThis->_format.rate)
	{
		pThis->askRestart();
	}
}

long AsioDevice::onMessage(long selector, long value, void*, double*)
{
	AsioDevice* pThis = _pCurrent;
	switch (selector)
	{
	case kAsioSelectorSupported:
		{
			return value==kAsioResetRequest || value==kAsioEngineVersion || value==kAsioResyncRequest || value==kAsioLatenciesChanged ? 1 : 0;
		}
	case kAsioEngineVersion:
		{
			return 2;
		}
	case kAsioResetRequest:
		{
			if (pThis)
			{
				pThis->askRestart();
			}
			return 1;
		}
	case kAsioResyncRequest:
	case kAsioLatenciesChanged:
		{
			return 1;
		}
	default:
		{
			return 0;
		}
	}
}

void AsioDevice::askRestart()
{
	if (lost)
	{
		lost();
	}
}

void AsioDevice::render(long index)
{
	const double now = double(std::chrono::duration_cast<std::chrono::nanoseconds>(std::chrono::steady_clock::now().time_since_epoch()).count());
	const long long time = _clock.compute(now, _writtenCount, _format.rate);
	std::fill(_samples.begin(), _samples.end(), 0.f);
	_render(_samples.data(), _format.blockSize, _format.channelCount, time);
	_writtenCount += _format.blockSize;
	for (int i=0; i<_format.channelCount; ++i)
	{
		convert(_samples.data()+i, _format.channelCount, _format.blockSize, _types[size_t(i)], _buffers[size_t(i)].buffers[index]);
	}
	if (_bOutputReady)
	{
		_pDriver->outputReady();
	}
}

bool AsioDevice::convert(const float* pSamples, int step, int count, ASIOSampleType type, void* pOutput)
{
	const auto write = [&](auto* pValues, double maximum)
	{
		typedef std::remove_pointer_t<decltype(pValues)> Value;
		for (int i=0; i<count; ++i)
		{
			pValues[i] = Value(std::llrint(std::min(1., std::max(-1., double(pSamples[i*step])))*maximum));
		}
		return true;
	};
	switch (type)
	{
	case ASIOSTInt16LSB: return write(static_cast<std::int16_t*>(pOutput), 32767);
	case ASIOSTInt32LSB: return write(static_cast<std::int32_t*>(pOutput), 2147483647.);
	case ASIOSTInt32LSB16: return write(static_cast<std::int32_t*>(pOutput), 32767);
	case ASIOSTInt32LSB18: return write(static_cast<std::int32_t*>(pOutput), 131071);
	case ASIOSTInt32LSB20: return write(static_cast<std::int32_t*>(pOutput), 524287);
	case ASIOSTInt32LSB24: return write(static_cast<std::int32_t*>(pOutput), 8388607);
	case ASIOSTInt24LSB:
		{
			unsigned char* pBytes = static_cast<unsigned char*>(pOutput);
			for (int i=0; i<count; ++i)
			{
				const std::int32_t value = std::int32_t(std::llrint(std::min(1., std::max(-1., double(pSamples[i*step])))*8388607));
				*(pBytes++) = (unsigned char)(value&0xFF);
				*(pBytes++) = (unsigned char)((value>>8)&0xFF);
				*(pBytes++) = (unsigned char)((value>>16)&0xFF);
			}
			return true;
		}
	case ASIOSTFloat32LSB:
		{
			for (int i=0; i<count; ++i)
			{
				static_cast<float*>(pOutput)[i] = pSamples[i*step];
			}
			return true;
		}
	case ASIOSTFloat64LSB:
		{
			for (int i=0; i<count; ++i)
			{
				static_cast<double*>(pOutput)[i] = pSamples[i*step];
			}
			return true;
		}
	default:
		{
			return false;
		}
	}
}

std::unique_ptr<SoundDevice> SoundDevice::createAsio()
{
	return std::unique_ptr<SoundDevice>(new AsioDevice());
}

QList<SoundDevice::Info> SoundDevice::findAsio()
{
	QList<Info> result;
	QSettings registry(REGISTRY, QSettings::NativeFormat);
	for (const QString& name : registry.childGroups())
	{
		if (!registry.value(name+"/CLSID").toString().isEmpty())
		{
			result.append(Info{name, result.isEmpty()});
		}
	}
	return result;
}
