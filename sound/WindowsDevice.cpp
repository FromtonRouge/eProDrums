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
#include "SoundDevice.h"

#include "SampleClock.h"

#ifndef NOMINMAX
#define NOMINMAX
#endif

// The same options as in AudioOutput.cpp, which has the code of the library
#define MA_NO_NULL
#define MA_NO_ENCODING
#define MA_NO_GENERATION
#define MA_NO_RESOURCE_MANAGER
#define MA_NO_NODE_GRAPH
#define MA_NO_ENGINE
#include <miniaudio.h>

#include <QtCore/QObject>

#include <algorithm>
#include <atomic>
#include <chrono>

namespace
{
	/**
	 * Sound of Windows, shared with the other programs.
	 */
	class WindowsDevice : public SoundDevice
	{
	public:
		WindowsDevice(): _bContext(false), _bOpen(false), _bClosing(false), _writtenCount(0), _clock(0) {}
		~WindowsDevice() override
		{
			close();
			if (_bContext)
			{
				ma_context_uninit(&_context);
			}
		}

		bool open(const QString& name, const Prepare& prepare, const Render& render, QString& rError) override
		{
			close();
			ma_result result = _bContext ? MA_SUCCESS : ma_context_init(nullptr, 0, nullptr, &_context);
			_bContext = _bContext || result==MA_SUCCESS;
			ma_device_id id;
			bool bFound = name.isEmpty();
			if (_bContext && !bFound)
			{
				ma_device_info* pInfos = nullptr;
				ma_uint32 count = 0;
				if (ma_context_get_devices(&_context, &pInfos, &count, nullptr, nullptr)==MA_SUCCESS)
				{
					for (ma_uint32 i=0; i<count && !bFound; ++i)
					{
						if (QString::fromUtf8(pInfos[i].name)==name)
						{
							id = pInfos[i].id;
							bFound = true;
						}
					}
				}
				if (!bFound)
				{
					rError = QObject::tr("The sound card \"%1\" is not connected").arg(name);
					return false;
				}
			}
			if (_bContext)
			{
				ma_device_config config = ma_device_config_init(ma_device_type_playback);
				config.playback.pDeviceID = name.isEmpty() ? nullptr : &id;
				config.playback.format = ma_format_f32;
				config.playback.channels = 0;	// All the ones of the device...
				config.sampleRate = 0;			// ...at its own rate: the shortest delay
				config.performanceProfile = ma_performance_profile_low_latency;
				config.wasapi.usage = ma_wasapi_usage_pro_audio;
				config.dataCallback = &WindowsDevice::onData;
				config.notificationCallback = &WindowsDevice::onNotification;
				config.pUserData = this;
				result = ma_device_init(&_context, &config, &_device);
			}
			if (result!=MA_SUCCESS)
			{
				rError = result==MA_NO_DEVICE || result==MA_NO_BACKEND ? QObject::tr("There is no sound card") : QString::fromUtf8(ma_result_description(result));
				return false;
			}
			_bOpen = true;
			_deviceChannelCount = int(_device.playback.channels);
			_format.rate = int(_device.sampleRate);
			_format.channelCount = std::min<int>(MAX_CHANNELS, _deviceChannelCount);
			_format.blockSize = int(_device.playback.internalPeriodSizeInFrames);
			// Windows does not say its delay: the buffer, and about 10 ms for its own mixer
			_format.latency = 1000.*_device.playback.internalPeriodSizeInFrames/std::max<ma_uint32>(1, _device.playback.internalSampleRate)+10;
			_clock = SampleClock(1e6*_format.latency);
			_writtenCount = 0;
			_render = render;
			if (!prepare(_format))
			{
				close();
				return false;
			}
			result = ma_device_start(&_device);
			if (result!=MA_SUCCESS)
			{
				rError = QString::fromUtf8(ma_result_description(result));
				close();
				return false;
			}
			return true;
		}

		void close() override
		{
			if (_bOpen)
			{
				_bClosing = true;
				ma_device_uninit(&_device);
				_bClosing = false;
				_bOpen = false;
			}
		}

		const Format& getFormat() const override {return _format;}

	private:
		static void onNotification(const ma_device_notification* pNotification)
		{
			WindowsDevice* pThis = static_cast<WindowsDevice*>(pNotification->pDevice->pUserData);
			if (pNotification->type==ma_device_notification_type_stopped && !pThis->_bClosing && pThis->lost)
			{
				pThis->lost();
			}
		}

		static void onData(ma_device* pDevice, void* pOutput, const void*, ma_uint32 count)
		{
			WindowsDevice* pThis = static_cast<WindowsDevice*>(pDevice->pUserData);
			const double now = double(std::chrono::duration_cast<std::chrono::nanoseconds>(std::chrono::steady_clock::now().time_since_epoch()).count());
			const long long time = pThis->_clock.compute(now, pThis->_writtenCount, int(pDevice->sampleRate));
			pThis->_render(static_cast<float*>(pOutput), int(count), pThis->_deviceChannelCount, time);
			pThis->_writtenCount += count;
		}

	private:
		ma_context			_context;
		ma_device			_device;
		bool				_bContext;
		bool				_bOpen;
		std::atomic<bool>	_bClosing;
		int					_deviceChannelCount = 2;
		Format				_format;
		Render				_render;
		long long			_writtenCount;	///< Only used by the thread of the sound
		SampleClock			_clock;
	};
}

std::unique_ptr<SoundDevice> SoundDevice::createWindows()
{
	return std::unique_ptr<SoundDevice>(new WindowsDevice());
}

QList<SoundDevice::Info> SoundDevice::findWindows()
{
	QList<Info> result;
	ma_context context;
	if (ma_context_init(nullptr, 0, nullptr, &context)==MA_SUCCESS)
	{
		ma_device_info* pInfos = nullptr;
		ma_uint32 count = 0;
		if (ma_context_get_devices(&context, &pInfos, &count, nullptr, nullptr)==MA_SUCCESS)
		{
			for (ma_uint32 i=0; i<count; ++i)
			{
				result.append(Info{QString::fromUtf8(pInfos[i].name), pInfos[i].isDefault!=0});
			}
		}
		ma_context_uninit(&context);
	}
	return result;
}
