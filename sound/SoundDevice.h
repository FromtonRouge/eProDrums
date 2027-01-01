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

#include <QtCore/QList>
#include <QtCore/QString>

#include <functional>
#include <memory>

/**
 * Outputs of a sound card.
 */
class SoundDevice
{
public:
	struct Format
	{
		int		rate = 0;
		int		channelCount = 0;	///< Used ones
		int		blockSize = 0;		///< In frames
		double	latency = 0;		///< In ms, between render() and the sound: only known by the sound card
	};

	struct Info
	{
		QString	name;
		bool	bDefault = false;
	};

	/**
	 * Called from the thread of the sound.
	 * @param pSamples Interleaved channels, already silent
	 * @param time When the first frame is heard, in ns (std::chrono::steady_clock)
	 */
	typedef std::function<void(float* pSamples, int count, int channelCount, long long time)> Render;

	/// Called once before render(). @return false to close the device
	typedef std::function<bool(const Format& format)> Prepare;

	static constexpr int MAX_CHANNELS = 16;

	virtual ~SoundDevice() {}

	/// @param name One of the list, empty for the default one
	virtual bool open(const QString& name, const Prepare& prepare, const Render& render, QString& rError) = 0;
	virtual void close() = 0;
	virtual const Format& getFormat() const = 0;

	/// Settings of the sound card. @return false if there are none
	virtual bool showPanel() {return false;}

	/// The device must be opened again: unplugged, other settings... Called from any thread
	std::function<void()> lost;

	/// For the tests: the samples are computed in time, but nobody hears them. Its name can be the number of channels
	static std::unique_ptr<SoundDevice> createSilent();
	static std::unique_ptr<SoundDevice> createWindows();
	static std::unique_ptr<SoundDevice> createAsio();
	static QList<Info> findWindows();

	/// Only reads the names: no driver is started
	static QList<Info> findAsio();
};
