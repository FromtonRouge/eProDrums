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

#include "Foot.h"
#include "HiHatLearnDlg.h"
#include "MidiMessage.h"
#include "MidiSession.h"
#include "Pad.h"

#include <QtCore/QMetaObject>
#include <QtWidgets/QPushButton>

/**
 * Follows the instructions of the assistant at 120 bpm, the time is simulated.
 * @param rhythm Of the last step: 'x' closed, 'o' open, '.' nothing
 */
inline void playHiHatLearning(HiHatLearnDlg& dialog, const Foot& foot, const std::string& rhythm, std::mt19937& rGenerator)
{
	const int beat = 500;
	const int begin = 1000;
	const std::string rest(3*HiHatLearnDlg::BEAT_COUNT, '.'); // The count included
	const std::string pattern = "........"+std::string(HiHatLearnDlg::STILL_COUNT, 'x')+rest+std::string(HiHatLearnDlg::STILL_COUNT, 'o')+rest+rhythm;
	int beatIndex = 0;
	int countEnd = -1;
	const auto advance = [&](int time)
	{
		while (true)
		{
			const int next = begin+beatIndex*beat;
			if (countEnd>=0 && countEnd<=time && countEnd<next)
			{
				countEnd = -1;
				QMetaObject::invokeMethod(&dialog, "onCountEnd");
			}
			if (next>time)
			{
				break;
			}
			dialog.onBeat(next-1, MidiSession::BEAT_WEAK, MidiSession::SOURCE_METRONOME); // Between two beats, not used
			dialog.onBeat(next, beatIndex%HiHatLearnDlg::BEAT_COUNT==0 ? MidiSession::BEAT_MEASURE : MidiSession::BEAT_STRONG, MidiSession::SOURCE_METRONOME);
			if (beatIndex==7 || beatIndex==27 || beatIndex==47) // Last beat of each count
			{
				countEnd = next+beat/2;
			}
			++beatIndex;
		}
	};
	const int end = begin+beat*int(pattern.size());
	foot.play(Foot::createHits(begin, beat, pattern, 1), 0, end-beat/8, rGenerator, [&](int time, int position)
	{
		advance(time);
		MidiMessage message = position>=0 ? MidiMessage(time, 0xB9, 4, 127-position) : MidiMessage(time, 0x99, 42, 100);
		message.inputPadType = position>=0 ? -1 : Pad::HIHAT;
		dialog.onMessage(message);
	});
	advance(end-1);
	QMetaObject::invokeMethod(&dialog, "onMeasureEnd");
}
