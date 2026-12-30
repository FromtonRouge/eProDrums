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
#include "AudioOutput.h"

#ifndef NOMINMAX
#define NOMINMAX
#endif

// Without a real device, the error must be displayed
#define MA_NO_NULL

// Only the devices and the sound files are used
#define MA_NO_ENCODING
#define MA_NO_GENERATION
#define MA_NO_RESOURCE_MANAGER
#define MA_NO_NODE_GRAPH
#define MA_NO_ENGINE
#define MINIAUDIO_IMPLEMENTATION
#include <miniaudio.h>

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cmath>
#include <condition_variable>
#include <mutex>
#include <thread>

namespace
{
	/**
	 * Default device of the system, with the miniaudio library (Windows, Linux and macOS).
	 */
	class DeviceOutput : public AudioOutput
	{
	public:
		DeviceOutput(): _bStop(false), _bDeviceStopped(false), _writtenCount(0), _startTime(0), _reference(0), _referenceCount(0), _shift(0) {}

		virtual ~DeviceOutput()
		{
			stop();
		}

		virtual void start(const Render& render, const ErrorHandler& errorHandler)
		{
			stop();
			_bStop = false;
			_render = render;
			_errorHandler = errorHandler;
			_thread = std::thread([this]() {run();}); // Opening a device can be slow
		}

		virtual void stop()
		{
			{
				std::lock_guard<std::mutex> lock(_mutex);
				_bStop = true;
			}
			_condition.notify_all();
			if (_thread.joinable())
			{
				_thread.join();
			}
		}

	private:
		void run()
		{
			ma_context context;
			ma_result result = ma_context_init(NULL, 0, NULL, &context);
			if (result==MA_SUCCESS)
			{
				// The device can be unplugged: go on with the new default one
				bool bPlayed = true;
				while (bPlayed && !isStopped())
				{
					bPlayed = false;
					result = play(context, bPlayed);
				}
				ma_context_uninit(&context);
			}
			if (!isStopped())
			{
				_errorHandler(result==MA_NO_DEVICE || result==MA_NO_BACKEND ? "no sound device" : ma_result_description(result));
			}
		}

		bool isStopped()
		{
			std::lock_guard<std::mutex> lock(_mutex);
			return _bStop;
		}

		/**
		 * Returns at the end or if the device is lost.
		 * @param rPlayed true if the device was working
		 */
		ma_result play(ma_context& rContext, bool& rPlayed)
		{
			ma_device_config config = ma_device_config_init(ma_device_type_playback);
			config.playback.format = ma_format_f32;
			config.playback.channels = 1; // Copied to all the channels of the device
			config.sampleRate = 48000;
			config.performanceProfile = ma_performance_profile_low_latency;
			config.dataCallback = &DeviceOutput::onData;
			config.notificationCallback = &DeviceOutput::onNotification;
			config.pUserData = this;

			_writtenCount = 0;
			_bDeviceStopped = false;
			ma_device device;
			ma_result result = ma_device_init(&rContext, &config, &device);
			if (result!=MA_SUCCESS)
			{
				return result;
			}
			result = ma_device_start(&device);
			if (result==MA_SUCCESS)
			{
				std::unique_lock<std::mutex> lock(_mutex);
				_condition.wait(lock, [this]() {return _bStop || _bDeviceStopped;});
				rPlayed = _writtenCount>0;
				result = MA_DEVICE_NOT_STARTED;
			}
			ma_device_uninit(&device);
			return result;
		}

		static void onNotification(const ma_device_notification* pNotification)
		{
			if (pNotification->type==ma_device_notification_type_stopped)
			{
				DeviceOutput* pThis = static_cast<DeviceOutput*>(pNotification->pDevice->pUserData);
				{
					std::lock_guard<std::mutex> lock(pThis->_mutex);
					pThis->_bDeviceStopped = true;
				}
				pThis->_condition.notify_all();
			}
		}

		static void onData(ma_device* pDevice, void* pOutput, const void*, ma_uint32 count)
		{
			DeviceOutput* pThis = static_cast<DeviceOutput*>(pDevice->pUserData);
			const int rate = int(pDevice->sampleRate);
			const long long time = pThis->computeTime(rate);
			pThis->_render(static_cast<float*>(pOutput), int(count), rate, time);
			pThis->_writtenCount += count;
		}

		/**
		 * When the next sample will be heard. The system does not call at regular times and hides the size of its
		 * buffers. But all the samples follow the first one at a regular speed: their count gives the time. The
		 * difference with the clock only corrects the speed of the device and the interruptions of the sound.
		 */
		long long computeTime(int rate)
		{
			const double START_DELAY = 25e6;		// Between the first call and the first sound, measured on Windows
			const double SETTLE_BEGIN = 0.2e9;		// The first calls only fill the buffers
			const double SETTLE_END = 0.7e9;
			const double MAX_SHIFT = 50e6;			// The sound was interrupted, or the computer was in standby

			const double now = double(std::chrono::duration_cast<std::chrono::nanoseconds>(std::chrono::steady_clock::now().time_since_epoch()).count());
			const double length = 1e9*double(_writtenCount)/rate;
			if (_writtenCount==0)
			{
				_startTime = now;
				_reference = 0;
				_referenceCount = 0;
				_shift = 0;
			}
			const double difference = now-_startTime-length;
			if (length>=SETTLE_BEGIN && length<SETTLE_END)
			{
				_reference += (difference-_reference)/(++_referenceCount);
			}
			else if (length>=SETTLE_END && _referenceCount>0)
			{
				const double error = difference-_reference-_shift;
				_shift += std::abs(error)>MAX_SHIFT ? error : 0.02*error;
			}
			return static_cast<long long>(_startTime+START_DELAY+_shift+length);
		}

	private:
		std::mutex				_mutex;
		std::condition_variable	_condition;
		bool					_bStop;
		bool					_bDeviceStopped;
		std::thread				_thread;
		Render					_render;
		ErrorHandler			_errorHandler;
		std::atomic<long long>	_writtenCount;

		// Only used by the sound thread, in ns
		double					_startTime;			///< First call
		double					_reference;			///< Usual difference between the clock and the samples
		int						_referenceCount;
		double					_shift;
	};
}

bool AudioOutput::decode(const void* pData, size_t size, int rate, double maxDuration, std::vector<float>& rSamples, int channelCount)
{
	const ma_decoder_config config = ma_decoder_config_init(ma_format_f32, ma_uint32(channelCount), ma_uint32(rate));
	ma_decoder decoder;
	if (ma_decoder_init_memory(pData, size, &config, &decoder)!=MA_SUCCESS)
	{
		return false;
	}
	const size_t maxCount = size_t(maxDuration*rate);
	rSamples.resize(maxCount*size_t(channelCount));
	ma_uint64 count = 0;
	ma_decoder_read_pcm_frames(&decoder, rSamples.data(), maxCount, &count);
	ma_decoder_uninit(&decoder);
	rSamples.resize(size_t(count)*size_t(channelCount));
	return count>0;
}

AudioOutput::Factory AudioOutput::factory = []() {return std::unique_ptr<AudioOutput>(new DeviceOutput());};
