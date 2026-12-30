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

#include <QtCore/QObject>

#include <atomic>
#include <memory>
#include <vector>

/**
 * Plays a short sound once, to hear it before it is used.
 */
class SoundPlayer : public QObject
{
	Q_OBJECT

signals:
	/// The sound is finished, or stopped
	void signalFinished();

public:
	explicit SoundPlayer(QObject* pParent=nullptr);
	virtual ~SoundPlayer();

	/// The previous sound is stopped. @param samples In stereo, see OpusFile
	void play(const std::vector<float>& samples);
	void stop();
	bool isPlaying() const {return _pOutput!=nullptr;}

private:
	struct Sound
	{
		std::vector<float>	samples;	///< One channel
		double				position = 0;
		std::atomic<bool>	bFinished{false};
	};

	std::unique_ptr<AudioOutput>	_pOutput;
	std::shared_ptr<Sound>			_pSound;
};
