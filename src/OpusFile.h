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

#include <QtCore/QByteArray>
#include <QtCore/QString>

#include <vector>

/**
 * Sound files in the format Opus, the one of the sounds of YARG. Always in stereo, the samples of the two channels are interleaved.
 */
namespace OpusFile
{
	const int RATE = 48000;
	const int CHANNELS = 2;

	/// @return false if it is not an Opus file, or if it is damaged
	bool read(const QByteArray& data, std::vector<float>& rSamples);

	/// @param bitRate In bits per second. @return Empty if it is not possible
	QByteArray write(const std::vector<float>& samples, int bitRate, const QString& title);
}
