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

#include "AudioOutput.h"
#include "SoundLink.h"

#include <condition_variable>
#include <memory>
#include <mutex>
#include <thread>
#include <vector>

/**
 * Gives the sounds of eProDrums to the sound program, a bit before they are heard. Without the sound program they go
 * on in silence: an exercise must not stop because a plugin has crashed.
 */
class LinkWriter
{
public:
	/// @param pLink Kept as long as it is used
	explicit LinkWriter(const std::shared_ptr<SoundLink>& pLink);
	~LinkWriter();

	static std::unique_ptr<AudioOutput> createOutput(const std::shared_ptr<LinkWriter>& pWriter, const AudioOutput::MonoPair& monoPair);

private:
	class Output;

	void add(Output* pOutput);
	void remove(Output* pOutput);	///< It is not used any more when it returns
	void run();
	void write(long long time, bool bLost);
	static long long getNow();

private:
	const std::shared_ptr<SoundLink>	_pLink;
	std::mutex							_mutex;		///< Protects the outputs
	std::vector<Output*>				_outputs;
	std::mutex							_stopMutex;
	std::condition_variable				_stopCondition;
	bool								_bStop;
	std::vector<float>					_pairs[SoundLink::PAIRS];	///< Only used by the thread
	std::vector<float>					_mono;
	std::thread							_thread;
};
