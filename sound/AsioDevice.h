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

#include "SoundDevice.h"

#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <iasiodrv.h>

#include "SampleClock.h"

#include <atomic>
#include <functional>
#include <vector>

/**
 * Sound card with an ASIO driver: the shortest delay. Everything is called from the main thread, except the callbacks of the driver.
 */
class AsioDevice : public SoundDevice
{
public:
	/// @return A driver already started, or null and an error
	typedef std::function<IASIO*(const QString& name, QString& rError)> Loader;

	/// @param loader Only given by the tests
	explicit AsioDevice(const Loader& loader=Loader());
	~AsioDevice() override;

	bool open(const QString& name, const Prepare& prepare, const Render& render, QString& rError) override;
	void close() override;
	const Format& getFormat() const override {return _format;}
	bool showPanel() override;

	/// From one channel of interleaved samples to the format of a driver. @return false if the format is not known
	static bool convert(const float* pSamples, int step, int count, ASIOSampleType type, void* pOutput);

private:
	static void onBufferSwitch(long index, ASIOBool bDirect);
	static ASIOTime* onBufferSwitchTime(ASIOTime* pTime, long index, ASIOBool bDirect);
	static void onSampleRate(ASIOSampleRate rate);
	static long onMessage(long selector, long value, void* pMessage, double* pOption);

	void render(long index);
	void askRestart();

private:
	static std::atomic<AsioDevice*>	_pCurrent;	///< The callbacks of ASIO do not say for which device they are

	Loader							_loader;
	IASIO*							_pDriver;
	bool							_bBuffers;
	bool							_bStarted;
	bool							_bOutputReady;
	Format							_format;
	Render							_render;
	ASIOCallbacks					_callbacks;	///< Used by the driver as long as it has its buffers
	std::vector<ASIOBufferInfo>		_buffers;
	std::vector<ASIOSampleType>		_types;
	std::vector<float>				_samples;
	long long						_writtenCount;
	SampleClock						_clock;
};
