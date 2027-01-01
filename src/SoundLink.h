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

#include <algorithm>
#include <atomic>
#include <cstdint>

/**
 * Memory shared with the sound program (see the folder "sound"): the hits for the plugin, and the sounds of eProDrums.
 * Nobody waits for the other one. The times are in ns (std::chrono::steady_clock: the same one for all the programs).
 */
struct SoundLink
{
	static constexpr std::uint32_t VERSION = 3;
	static constexpr int RATE = 48000;			///< Of the sounds of eProDrums
	static constexpr int PAIRS = 8;				///< Stereo outputs of a sound card: 1-2, 3-4...
	static constexpr int CHANNELS = 2*PAIRS;
	static constexpr int FRAMES = 1<<14;		///< 0.34 s
	static constexpr int MESSAGES = 1<<10;

	/// Midi message of the drum kit
	struct Message
	{
		long long		time;
		unsigned char	status;
		unsigned char	data1;
		unsigned char	data2;
	};

	std::atomic<std::uint32_t>	version;		///< Written last by eProDrums

	// From eProDrums
	std::atomic<std::uint32_t>	messageCount;	///< Since the beginning
	Message						messages[MESSAGES];
	std::atomic<float>			kitVolume;		///< Gain of the plugin
	std::atomic<int>			kitPair;		///< Output of the plugin
	std::atomic<long long>		written;		///< Frames since the beginning
	float						samples[FRAMES*CHANNELS];

	// From the sound program
	std::atomic<long long>		consumed;		///< Frames which were played
	std::atomic<int>			blockFrames;	///< Taken at once: with a big buffer, more must be ready
	std::atomic<std::uint32_t>	clockSequence;	///< Odd while the two next values are changed
	std::atomic<long long>		clockFrame;
	std::atomic<long long>		clockTime;		///< When this frame is heard, 0: not known
	std::atomic<float>			kitPeak;		///< Loudest sample of the plugin, set to 0 by eProDrums when it is read
	std::atomic<float>			peaks[CHANNELS];	///< The same for everything that each channel of the sound card plays. More than 1 is too loud

	/// Called by only one thread of eProDrums
	void send(int status, int data1, int data2, long long time)
	{
		const std::uint32_t count = messageCount.load(std::memory_order_relaxed);
		messages[count%MESSAGES] = Message{time, (unsigned char)(status), (unsigned char)(data1), (unsigned char)(data2)};
		messageCount.store(count+1, std::memory_order_release);
	}

	/// @param rRead Messages already read. @return false if there is no other one
	bool receive(std::uint32_t& rRead, Message& rMessage) const
	{
		const std::uint32_t count = messageCount.load(std::memory_order_acquire);
		if (count==rRead)
		{
			return false;
		}
		if (count-rRead>MESSAGES/2)
		{
			rRead = count-MESSAGES/2; // The sound was stopped: the old ones are already replaced
		}
		rMessage = messages[(rRead++)%MESSAGES];
		return true;
	}

	void setClock(long long frame, long long time)
	{
		clockSequence.fetch_add(1);
		clockFrame.store(frame);
		clockTime.store(time);
		clockSequence.fetch_add(1);
	}

	/// @return When this frame is heard, 0 if it is not known
	long long getTime(long long frame) const
	{
		for (int i=0; i<100; ++i)
		{
			const std::uint32_t sequence = clockSequence.load();
			const long long reference = clockFrame.load();
			const long long time = clockTime.load();
			if (sequence%2==0 && clockSequence.load()==sequence)
			{
				return time==0 ? 0 : time+(long long)(1e9*double(frame-reference)/RATE);
			}
		}
		return 0;
	}

	/// @return Frames which can be written without replacing the ones not played yet
	int getRoom() const {return int(std::max(0LL, FRAMES-(written.load()-consumed.load())));}
};

static_assert(std::atomic<long long>::is_always_lock_free && std::atomic<float>::is_always_lock_free, "Shared by two programs");
