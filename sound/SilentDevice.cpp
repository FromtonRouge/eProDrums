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

#include <QtCore/QEventLoop>
#include <QtCore/QTimer>
#include <QtCore/QtEnvironmentVariables>

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cstdlib>
#include <thread>
#include <vector>

namespace
{
	class SilentDevice : public SoundDevice
	{
	public:
		~SilentDevice() override
		{
			close();
			if (_bPanel)
			{
				std::abort(); // What a real driver does when it is released while its window is open
			}
		}

		bool open(const QString& name, const Prepare& prepare, const Render& render, QString& rError) override
		{
			close();
			if (name=="missing")
			{
				rError = "The sound card \"missing\" is not connected";
				return false;
			}
			_bModal = name=="modal";
			_format.rate = name=="44100 Hz" ? 44100 : 48000;
			_format.blockSize = 480;
			const int count = name.toInt()>0 ? name.toInt() : qEnvironmentVariableIntValue("EPRODRUMS_SILENT_SOUND");
			_format.channelCount = std::clamp(count, 2, int(MAX_CHANNELS));
			_format.latency = 10;
			if (!prepare(_format))
			{
				return false;
			}
			_bStop = false;
			_thread = std::thread([this, render]()
			{
				std::vector<float> samples(size_t(_format.blockSize)*size_t(_format.channelCount));
				auto next = std::chrono::steady_clock::now();
				while (!_bStop)
				{
					std::fill(samples.begin(), samples.end(), 0.f);
					next += std::chrono::milliseconds(10);
					render(samples.data(), _format.blockSize, _format.channelCount, std::chrono::duration_cast<std::chrono::nanoseconds>(next.time_since_epoch()).count());
					std::this_thread::sleep_until(next);
				}
			});
			return true;
		}

		void close() override
		{
			_bStop = true;
			if (_thread.joinable())
			{
				_thread.join();
			}
		}

		/// Like some ASIO drivers: it returns when its window is closed, and the user has changed the buffer
		bool showPanel() override
		{
			if (_bModal)
			{
				_bPanel = true;
				lost();
				QEventLoop loop;
				QTimer::singleShot(600, &loop, &QEventLoop::quit);
				loop.exec();
				_bPanel = false;
			}
			return _bModal;
		}

		const Format& getFormat() const override {return _format;}

	private:
		Format				_format;
		bool				_bModal = false;
		bool				_bPanel = false;
		std::atomic<bool>	_bStop{false};
		std::thread			_thread;
	};
}

std::unique_ptr<SoundDevice> SoundDevice::createSilent()
{
	return std::unique_ptr<SoundDevice>(new SilentDevice());
}
