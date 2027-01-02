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

#include "SongLyrics.h"

#include <QtCore/QRegularExpression>

#include <algorithm>

namespace
{
	const double LAST_SYLLABLE(1);	///< Shortest time of a line after its last syllable, in s
	const double SYLLABLE(0.5);		///< Longest estimated time of a syllable
	const double PAUSE(1.5);		///< Without phrases in the file, a silence ends the line
	const size_t MAX_SYLLABLES(16);
}

QString SongLyrics::Line::getText() const
{
	QString text;
	for (const Syllable& syllable : syllables) {text += syllable.text;}
	return text.simplified();
}

QString SongLyrics::clean(const QString& input, bool& rbJoined)
{
	QString text = input.trimmed();
	rbJoined = false;
	if (text.startsWith('[') || text.startsWith('+')) // Moves of the singer on the screen, or the same syllable on another note
	{
		return QString();
	}
	while (!text.isEmpty() && QString("#^*%/$").contains(text.back())) // Spoken, or for the lane of the notes
	{
		text.chop(1);
	}
	if (text.endsWith('-'))
	{
		text.chop(1);
		rbJoined = true;
	}
	else if (text.endsWith('='))
	{
		text.chop(1);
		text += '-';
		rbJoined = true;
	}
	text.remove('$');
	text.replace('=', '-');
	text.replace('_', ' ');
	text.replace(QChar(0xA7), ' '); // Two words on the same note
	static const QRegularExpression TAGS("<[^<>]*>");
	return text.remove(TAGS).trimmed();
}

SongLyrics::SongLyrics(const SongChart& chart)
{
	const std::vector<SongChart::Lyric>& lyrics = chart.getLyrics();
	const std::vector<SongChart::Range>& phrases = chart.getLyricPhrases();
	size_t phrase = 0;
	int linePhrase = -1;
	for (const SongChart::Lyric& lyric : lyrics)
	{
		bool bJoined = false;
		const QString text = clean(lyric.text, bJoined);
		if (text.isEmpty())
		{
			if (lyric.text.trimmed().startsWith('+') && !_lines.empty())
			{
				_lines.back().end = std::max(_lines.back().end, lyric.time);
				_lines.back().syllables.back().end = std::max(lyric.time, lyric.end);
			}
			continue;
		}
		while (phrase<phrases.size() && phrases[phrase].end<=lyric.time) {++phrase;}
		const int current = phrase<phrases.size() && phrases[phrase].start<=lyric.time ? int(phrase) : -1;
		const bool bNew = _lines.empty() || (current>=0 || linePhrase>=0 ? current!=linePhrase : lyric.time-_lines.back().syllables.back().time>PAUSE || _lines.back().syllables.size()>=MAX_SYLLABLES);
		if (bNew)
		{
			_lines.push_back(Line{lyric.time, lyric.time, {}});
			linePhrase = current;
		}
		Line& rLine = _lines.back();
		rLine.syllables.push_back(Syllable{lyric.time, bJoined ? text : text+" ", lyric.end});
		rLine.end = std::max(lyric.time+LAST_SYLLABLE, current>=0 ? phrases[size_t(current)].end : 0);
	}
	for (size_t i=0; i+1<_lines.size(); ++i)
	{
		_lines[i].end = std::min(_lines[i].end, _lines[i+1].begin);
	}
	for (Line& rLine : _lines)
	{
		for (size_t i=0; i<rLine.syllables.size(); ++i)
		{
			Syllable& rSyllable = rLine.syllables[i];
			const double next = i+1<rLine.syllables.size() ? rLine.syllables[i+1].time : rLine.end;
			rSyllable.end = std::max(rSyllable.time, std::min(next, rSyllable.end<0 ? rSyllable.time+SYLLABLE : rSyllable.end));
		}
	}
}

int SongLyrics::findLine(double time) const
{
	return int(std::find_if(_lines.begin(), _lines.end(), [time](const Line& line) {return time<line.end;})-_lines.begin());
}
