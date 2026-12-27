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

#include "SongTempo.h"
#include "Metronome.h"
#include "MidiSession.h"

#include <QtCore/QLocale>
#include <QtCore/QStringList>

#include <algorithm>
#include <cmath>

namespace
{
	const size_t MAX_MEASURES = 16;
	const size_t MAX_BEATS = 64;

	bool isNear(double value, double expected, double tolerance)
	{
		return std::abs(value/expected-1)<=tolerance;
	}
}

bool SongRhythm::isNear(const SongRhythm& other) const
{
	return beatCount==other.beatCount && beatUnit==other.beatUnit && std::abs(bpm-other.bpm)<=0.02*bpm;
}

Rhythm SongRhythm::toRhythm() const
{
	Rhythm rhythm;
	rhythm.beatCount = std::min<int>(beatCount, ClickPattern::MAX_BEATS);
	rhythm.beatUnit = beatUnit;
	const double basis = rhythm.getDefaultBasis();
	rhythm.basis = basis<0.5 ? 1 : basis; // The metronome does not count shorter notes
	rhythm.bpm = std::round(std::min<double>(std::max<double>(bpm/rhythm.basis, Rhythm::MIN_BPM), Rhythm::MAX_BPM)*100)/100; // Precision of the dock
	return rhythm;
}

QString SongRhythm::getText() const
{
	const Rhythm rhythm = toRhythm();
	return QObject::tr("%1 bpm  %2/%3").arg(QLocale().toString(rhythm.bpm, 'g', 6)).arg(rhythm.beatCount).arg(rhythm.beatUnit);
}

QString SongRhythm::toString() const
{
	return QString("%1 %2/%3").arg(bpm).arg(beatCount).arg(beatUnit);
}

bool SongRhythm::parse(const QString& text, SongRhythm& rResult)
{
	const QStringList fields = text.trimmed().split(' ');
	const QStringList signature = fields.back().split('/');
	if (fields.size()!=2 || signature.size()!=2)
	{
		return false;
	}

	bool bTempo = false;
	bool bCount = false;
	bool bUnit = false;
	const SongRhythm rhythm(fields[0].toDouble(&bTempo), signature[0].toInt(&bCount), signature[1].toInt(&bUnit));
	if (!bTempo || !bCount || !bUnit)
	{
		return false;
	}

	const int unit = rhythm.beatUnit;
	const bool bValid = rhythm.bpm>=1 && rhythm.bpm<=1000 && rhythm.beatCount>=1 && rhythm.beatCount<=ClickPattern::MAX_BEATS
		&& (unit==1 || unit==2 || unit==4 || unit==8 || unit==16 || unit==32);
	if (!bValid && rhythm!=SongRhythm())
	{
		return false;
	}
	rResult = rhythm;
	return true;
}

void SongTempo::reset()
{
	_beats.clear();
	_measures.clear();
	_rhythm = SongRhythm();
	_lastMeasure = SongRhythm();
}

bool SongTempo::addBeat(int type, double bpm, long long time)
{
	_lastMeasure = SongRhythm();
	if (type==MidiSession::BEAT_MEASURE)
	{
		if (addMeasure(time))
		{
			_lastMeasure = createRhythm(_measures.back().bpm, _measures.back());
		}
		_beats.clear();
	}
	else if (_beats.empty() || _beats.size()>=MAX_BEATS)
	{
		_beats.clear(); // Wait for the next measure
		return false;
	}
	_beats.push_back(Beat{type, bpm, time});

	const SongRhythm previous = _rhythm;
	if (type==MidiSession::BEAT_MEASURE && !_measures.empty())
	{
		_rhythm = computeRhythm();
	}
	return _rhythm!=previous;
}

bool SongTempo::addMeasure(long long end)
{
	if (_beats.empty())
	{
		return false;
	}

	const int count = int(_beats.size());
	const double duration = double(end-_beats.front().time);
	double bpm = 0;
	for (int i=0; i<count; ++i)
	{
		// A pause, a jump in the practice mode or a lost beat
		const double length = double((i+1<count ? _beats[i+1].time : end)-_beats[i].time)*count;
		if (length<0.6*duration || length>1.6*duration || !(_beats[i].bpm>=1 && _beats[i].bpm<=1000))
		{
			return false;
		}
		bpm += _beats[i].bpm/count;
	}

	// YARG accents each quarter note when the beats are shorter: every 2 beats in 6/8, every 4 beats in 7/16...
	int unit = 0;
	if (count>1 && _beats[1].type==MidiSession::BEAT_WEAK)
	{
		int strong = 2;
		while (strong<count && _beats[strong].type==MidiSession::BEAT_WEAK)
		{
			++strong;
		}
		const double ratio = duration/count*bpm/60000;
		const bool bAccent = strong<count && (strong==2 || strong==4 || strong==8);
		unit = bAccent ? 4*strong : ratio>=0.35 ? 8 : ratio>=0.18 ? 16 : 32; // No accent in 3/8
	}

	if (_measures.size()>=MAX_MEASURES)
	{
		_measures.erase(_measures.begin());
	}
	_measures.push_back(Measure{count, unit, bpm, duration, 60000/bpm});
	return true;
}

SongRhythm SongTempo::computeRhythm() const
{
	const int total = int(_measures.size());
	const Measure& last = _measures.back();

	// Exact tempo if it is steady, otherwise the average: it changes a little at each measure in the live recordings
	const int STEADY_COUNT = 4;
	const double MAX_DIFFERENCE = 0.05; // More than that is another part of the song
	int steady = 0;
	while (steady<total && _measures[total-1-steady].bpm==last.bpm)
	{
		++steady;
	}
	double bpm = last.bpm;
	if (steady<STEADY_COUNT)
	{
		double sum = 0;
		int count = 0;
		for (int i=total-1; i>=0 && isNear(_measures[i].bpm, last.bpm, MAX_DIFFERENCE); --i)
		{
			sum += _measures[i].bpm;
			++count;
		}
		bpm = sum/count;
	}

	// A single measure can be different: use the new time signature after two measures
	Measure signature = last;
	if (total>1 && !last.isSame(_measures[total-2]))
	{
		const int RECENT_COUNT = 8;
		int best = 0;
		for (int i=total-1; i>=std::max(0, total-RECENT_COUNT); --i)
		{
			const int count = int(std::count_if(_measures.begin()+std::max(0, total-RECENT_COUNT), _measures.end(), [&](const Measure& m) {return m.isSame(_measures[i]);}));
			if (count>best)
			{
				best = count;
				signature = _measures[i];
			}
		}
	}

	return createRhythm(bpm, signature);
}

SongRhythm SongTempo::createRhythm(double bpm, const Measure& signature) const
{
	int beatCount = signature.count;
	int beatUnit = signature.unit;
	if (beatUnit==0)
	{
		// The charts of Rock Band can use another note than the quarter note
		double duration = 0;
		double expected = 0;
		for (const Measure& measure : _measures)
		{
			if (measure.isSame(signature))
			{
				duration += measure.duration;
				expected += measure.quarters*measure.count;
			}
		}
		const double ratio = duration/expected; // It also depends on the speed selected in the game
		beatUnit = 4;
		if (isNear(ratio, 0.5, 0.05))
		{
			const bool bQuarters = beatCount%2==0 && beatCount%3!=0;
			beatCount = bQuarters ? beatCount/2 : beatCount;
			beatUnit = bQuarters ? 4 : 8;
		}
		else if (isNear(ratio, 1.5, 0.02) && beatCount>=2 && beatCount<=4)
		{
			beatCount *= 3; // Dotted quarter notes
			beatUnit = 8;
		}
		else if (isNear(ratio, 2, 0.05) && std::all_of(_measures.begin(), _measures.end(), [](const Measure& m) {return m.unit!=0 || m.count==2;}))
		{
			beatCount = 4; // Half notes, and not a slower speed selected in the game
		}
	}
	return SongRhythm(std::round(bpm), beatCount, beatUnit);
}
