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

#include "SongHistory.h"

#include <random>
#include <vector>

/// A history without any file
class FakeHistory
{
public:
	/// Always the same day
	static QDate getToday() {return QDate(2026, 6, 30);}

	explicit FakeHistory(unsigned int seed=1): _random(seed) {}

	QString addSong(const QString& title, const QString& style, int drums, double tempo, double length=200)
	{
		SongHistory::Song song;
		song.id = title;
		song.title = title;
		song.artist = "Band";
		song.style = style;
		song.drums = drums;
		song.tempo = tempo;
		song.length = length;
		data.songs[title] = song;
		return title;
	}

	SongHistory::Play& addPlay(const QString& title, int daysAgo, double percent, int noteCount=1000)
	{
		SongHistory::Play play;
		play.songId = title;
		play.result.title = title;
		play.result.song = title+" - Band";
		play.result.date = QDateTime(today.addDays(-daysAgo), QTime(20, 0)).addSecs(int(data.plays.size()));
		play.result.instrument = 21;
		play.result.difficulty = SongChart::EXPERT;
		play.result.noteCount = noteCount;
		play.result.rightCount = qRound(noteCount*percent/100);
		play.result.percent = percent;
		play.result.bFullCombo = play.result.rightCount==noteCount;
		play.bRead = true;
		data.plays.push_back(play);
		return data.plays.back();
	}

	/// @param rates Chance to miss each note
	void addRow(SongHistory::Play& rPlay, const char* szPattern, int speed, int count, const std::vector<double>& rates)
	{
		SongBeats::Row row;
		row.pattern = szPattern;
		row.speed = speed;
		row.count = count;
		row.changeCount = 1;
		row.tempo = 120;
		row.missedNotes.resize(rates.size(), 0);
		for (int i=0; i<count; ++i)
		{
			int missed = 0;
			for (size_t note=0; note<rates.size(); ++note)
			{
				const bool bMissed = std::uniform_real_distribution<double>(0, 1)(_random)<rates[note];
				row.missedNotes[note] += bMissed;
				missed += bMissed;
			}
			row.noteCount += int(rates.size());
			row.missedCount += missed;
			row.squares += missed*missed;
		}
		rPlay.beats.rows.push_back(row);
	}

	SongHistory::Data	data;
	QDate				today = getToday();

private:
	std::mt19937 _random;
};
