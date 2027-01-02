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

#include "SongPassage.h"
#include "Score.h"
#include "SongHistory.h"

#include <QtCore/QCoreApplication>
#include <QtCore/QRegularExpression>
#include <QtCore/QStringList>

#include <algorithm>
#include <cmath>
#include <map>

namespace
{
	QString tr(const char* szText) {return QCoreApplication::translate("SongPassage", szText);}

	const int QUARTER = 48;				// Units
	const double TOLERANCE = 1.6;		// Units: a thirtieth of a beat

	const double SAME_TIME = 1e-4;		// s
	const char* const MISSED_MARK = "\\tweak color \"#f07800\" ";
	const char* const STRONG_MARK = "\\strong "; // See eprodrums.ily
	const double START_TEMPO = 0.6;		// Of the song
	const int TEMPO_STEP = 5;
	const int MIN_TEMPO = 40;
	const int REPEAT_COUNT = 4;
	const int BARS_BEFORE = 2;
	const int BARS_AFTER = 1;
	const int MAX_BEATS = 32;			// In a bar, for Score

	/// With four lanes the game does not make the difference between the tom and the cymbal of the same color
	int toPlain(int pad, bool bFiveLanes)
	{
		return !bFiveLanes && pad>=SongChart::YELLOW_CYMBAL && pad<=SongChart::GREEN_CYMBAL ? pad-SongChart::YELLOW_CYMBAL+SongChart::YELLOW : pad;
	}

	const char* getDrum(const SongChart::Note& note, bool bFiveLanes)
	{
		const int pad = note.pad;
		if (bFiveLanes)
		{
			switch (pad)
			{
				case SongChart::RED: return "sn";
				case SongChart::FIVE_YELLOW: return "hhc";
				case SongChart::FIVE_BLUE: return "tomh";
				case SongChart::FIVE_ORANGE: return "cymc";
				case SongChart::FIVE_GREEN: return "tomfl";
				default: return "bd";
			}
		}
		switch (note.cymbal) // The one hit by the drummer on the screen, when the author wrote it: an open hi-hat is often on the blue cymbal
		{
			case SongChart::CYMBAL_HI_HAT: return note.bOpen ? "hho" : "hhc";
			case SongChart::CYMBAL_RIDE: return "cymr";
			case SongChart::CYMBAL_LEFT_CRASH: return "cymca";
			case SongChart::CYMBAL_RIGHT_CRASH: return "cymc";
			default: break;
		}
		switch (pad)
		{
			case SongChart::RED: return "sn";
			case SongChart::YELLOW: return "tomh";
			case SongChart::BLUE: return "tomml";
			case SongChart::GREEN: return "tomfl";
			case SongChart::YELLOW_CYMBAL: return "hhc";
			case SongChart::BLUE_CYMBAL: return "cymr";
			case SongChart::GREEN_CYMBAL: return "cymc";
			default: return "bd";
		}
	}

	/// Elite Drums: the drums of a real kit
	const char* getEliteDrum(const SongChart::Note& note)
	{
		switch (note.pad)
		{
			case SongChart::ELITE_SNARE: return "sn";
			case SongChart::ELITE_HI_HAT: return note.bAnyHiHat ? "hh" : note.bOpen ? "hho" : "hhc";
			case SongChart::ELITE_LEFT_CRASH: return "cymca";
			case SongChart::ELITE_TOM_1: return "tomh";
			case SongChart::ELITE_TOM_2: return "tomml";
			case SongChart::ELITE_TOM_3: return "tomfl";
			case SongChart::ELITE_RIDE: return "cymr";
			case SongChart::ELITE_RIGHT_CRASH: return "cymc";
			case SongChart::ELITE_HAT_PEDAL: return note.bOpen ? "hhp\\open" : "hhp"; // A splash
			default: return "bd";
		}
	}

	enum Family {FAMILY_KICK, FAMILY_SNARE, FAMILY_TOM, FAMILY_CYMBAL, FAMILY_NONE};

	int getFamily(int pad)
	{
		return pad==SongChart::KICK ? FAMILY_KICK : pad==SongChart::RED ? FAMILY_SNARE : pad<=SongChart::GREEN ? FAMILY_TOM : FAMILY_CYMBAL;
	}

	int getEliteFamily(int pad)
	{
		switch (pad)
		{
			case SongChart::ELITE_KICK: return FAMILY_KICK;
			case SongChart::ELITE_SNARE: return FAMILY_SNARE;
			case SongChart::ELITE_TOM_1: case SongChart::ELITE_TOM_2: case SongChart::ELITE_TOM_3: return FAMILY_TOM;
			case SongChart::ELITE_HAT_PEDAL: return FAMILY_NONE;
			default: return FAMILY_CYMBAL;
		}
	}

	/**
	 * The notes were missed on the pads of the game, and the score has the drums of a real kit: a missed tom is a tom of the score at the same time, and a cymbal is a cymbal.
	 * Without one of them, it is the other kind of colored pad: with four lanes, the game does not know if a pad is a tom or a cymbal.
	 * And without any of them, it is the snare: a flam is two pads in the game.
	 * @param missed Pads of the game, missed at the time of this chord
	 */
	bool isEliteMissed(const SongChart::Chord& chord, const SongChart::Note& note, const std::vector<int>& missed)
	{
		const int family = getEliteFamily(note.pad);
		const auto has = [&chord](int other) {return std::any_of(chord.notes.begin(), chord.notes.end(), [other](const SongChart::Note& n) {return getEliteFamily(n.pad)==other;});};
		return std::any_of(missed.begin(), missed.end(), [&](int pad)
		{
			const int expected = getFamily(pad);
			if (family==expected)
			{
				return true;
			}
			if (family==FAMILY_KICK || family==FAMILY_NONE || expected==FAMILY_KICK || has(expected))
			{
				return false;
			}
			const int other = expected==FAMILY_TOM ? FAMILY_CYMBAL : expected==FAMILY_CYMBAL ? FAMILY_TOM : FAMILY_NONE;
			return other==FAMILY_NONE || !has(other) || family==other;
		});
	}

	/// In ticks
	double getTolerance(const SongChart& chart) {return TOLERANCE*chart.getResolution()/QUARTER;}

	/// The next signature of the song is only a little late
	bool isTooShort(const SongChart& chart, const SongChart::Measure& measure) {return measure.end-measure.start<=getTolerance(chart);}

	/// In ticks: a note a little before the next bar belongs to it
	double getNotesEnd(const SongChart& chart, int bar)
	{
		for (; bar>=0; --bar)
		{
			const SongChart::Measure& measure = chart.getMeasureAt(bar);
			if (!isTooShort(chart, measure))
			{
				return std::min(double(measure.end), measure.start+4.*chart.getResolution()/measure.beatUnit*measure.beatCount)-getTolerance(chart);
			}
		}
		return -getTolerance(chart);
	}

	/// Written lengths, the greatest one first
	const std::vector<std::pair<int, const char*>> LENGTHS = {{192, "1"}, {144, "2."}, {96, "2"}, {72, "4."}, {48, "4"}, {36, "8."}, {24, "8"}, {18, "16."}, {12, "16"}, {6, "32"}, {3, "64"}};

	/// Rests without dots, on their usual positions
	QString writeRests(int position, int length, char rest)
	{
		QString text;
		while (length>0)
		{
			int size = 0;
			for (const auto& item : LENGTHS)
			{
				if (!QString(item.second).endsWith('.') && item.first<=length && position%item.first==0)
				{
					text += QString("%1%2 ").arg(QChar(rest)).arg(item.second);
					size = item.first;
					break;
				}
			}
			if (!size)
			{
				break;
			}
			position += size;
			length -= size;
		}
		return text;
	}
}

SongPassage::SongPassage(const SongChart& chart, const SongChart::Track& track, int firstBar, int lastBar, const Notes& missed):
	_tempo(0),
	_bExact(true)
{
	const double unit = double(chart.getResolution())/QUARTER; // In ticks
	double minutes = 0;
	double quarters = 0;
	for (int index=firstBar; index<=lastBar; ++index)
	{
		const SongChart::Measure& measure = chart.getMeasureAt(index);
		if (isTooShort(chart, measure))
		{
			continue;
		}
		const bool bCompound = measure.beatUnit>=8 && measure.beatCount%3==0 && measure.beatCount>3;
		const bool bCut = measure.beatCount>MAX_BEATS;
		const double beatTicks = 4.*chart.getResolution()/measure.beatUnit;
		const double measureLength = measure.end-measure.start;
		const bool bSameLength = std::abs(measure.beatCount*beatTicks-measureLength)<=getTolerance(chart);
		double notesBegin = getNotesEnd(chart, index-1);
		int count = 0;
		for (int firstBeat=0; firstBeat<measure.beatCount; firstBeat+=count)
		{
			count = bCut ? std::min(measure.beatCount-firstBeat, bCompound ? 12 : measure.beatUnit) : measure.beatCount;
			const bool bLast = firstBeat+count==measure.beatCount;
			const double start = measure.start+firstBeat*beatTicks;
			const double end = bLast ? double(measure.end) : start+count*beatTicks;
			const double notesEnd = bLast ? getNotesEnd(chart, index) : end-getTolerance(chart);
			Bar bar;
			bar.start = quint32(std::lround(start));
			bar.end = quint32(std::lround(end));
			bar.first = index+(start-measure.start)/measureLength;
			bar.last = index+(end-measure.start)/measureLength;
			bar.beatCount = count;
			bar.beatUnit = measure.beatUnit;
			for (; bCut && !bCompound && bar.beatUnit>4 && bar.beatCount%2==0; bar.beatUnit/=2) {bar.beatCount /= 2;}
			bar.length = 4*QUARTER/bar.beatUnit*bar.beatCount;
			bar.beatLength = bCompound ? 3*4*QUARTER/bar.beatUnit : std::min(QUARTER, 4*QUARTER/bar.beatUnit);

			Hits hands;
			Hits feet;
			for (const SongChart::Chord& chord : track.chords)
			{
				if (chord.tick<notesBegin || chord.tick>=notesEnd)
				{
					continue;
				}
				const double position = std::max(0., (chord.tick-start)/unit);
				Hit hand = {position, QStringList(), QStringList(), false};
				Hit foot = {position, QStringList(), QStringList(), false};
				std::vector<int> missedPads; // At this time
				for (const std::pair<double, int>& other : missed)
				{
					if (std::abs(other.first-chord.time)<SAME_TIME)
					{
						missedPads.push_back(other.second);
					}
				}
				const auto isMissed = [&](const SongChart::Note& note)
				{
					return std::any_of(missedPads.begin(), missedPads.end(), [&](int pad) {return toPlain(pad, track.bFiveLanes)==toPlain(note.pad, track.bFiveLanes);});
				};
				for (const SongChart::Note& note : chord.notes)
				{
					if (note.bSecondHand)
					{
						hand.bAccent = hand.bAccent || note.bAccent;
						continue; // A flam is two pads in the game, and one drum in the score
					}
					const bool bOtherMissed = !track.bElite && note.bFlam && std::any_of(chord.notes.begin(), chord.notes.end(), [&](const SongChart::Note& other) {return other.bSecondHand && isMissed(other);});
					const bool bMissed = track.bElite ? isEliteMissed(chord, note, missedPads) : isMissed(note) || bOtherMissed;
					const bool bFoot = track.isFoot(note);
					const QString drum = track.bElite ? getEliteDrum(note) : getDrum(note, track.bFiveLanes);
					Hit& rHit = bFoot ? foot : hand;
					rHit.drums << QString(bMissed ? MISSED_MARK : "")+(note.bGhost && !bFoot ? "\\ghost " : "")+drum;
					if (note.bAccent)
					{
						rHit.accents << rHit.drums.back();
					}
					rHit.bAccent = rHit.bAccent || note.bAccent;
					if (note.bFlam && (!bFoot || note.pad==SongChart::KICK)) // On the bass drum: the two pedals
					{
						rHit.graces << drum;
					}
				}
				if (!hand.drums.isEmpty())
				{
					hands.push_back(hand);
				}
				if (!foot.drums.isEmpty())
				{
					feet.push_back(foot);
				}
			}
			bar.hands = quantize(hands, bar);
			bar.feet = quantize(feet, bar);
			_bars.push_back(bar);
			_times.push_back(chart.toTime(bar.start));
			_bExact = _bExact && (bSameLength || (hands.empty() && feet.empty()));
			notesBegin = notesEnd;
		}

		const double length = double(measure.end-measure.start)/chart.getResolution();
		quarters += length;
		minutes += length/chart.getTempo(measure.start);
	}
	if (!track.bElite) // Its author has written the accents of a real kit
	{
		addCrashAccents();
	}
	_tempo = minutes>0 ? quarters/minutes : 120;
	if (!_bars.empty())
	{
		_times.push_back(chart.toTime(_bars.back().end));
	}
}

/// A bar which is not written, because it is too short, makes the bar before a bit longer: the music is never cut
QString SongPassage::writeSong(const QString& songId, double songTempo, const std::vector<double>& times, size_t barCount)
{
	const bool bOrdered = std::adjacent_find(times.begin(), times.end(), [](double first, double second) {return second<=first;})==times.end();
	if (songId.simplified().isEmpty() || songTempo<=0 || barCount==0 || times.size()!=barCount+1 || !bOrdered)
	{
		return QString();
	}
	Score::Song song;
	song.id = songId.simplified();
	song.tempo = songTempo;
	song.times = times;
	return song.write();
}

SongPassage::SongPassage(const std::vector<PatternBar>& bars, double tempo):
	_tempo(tempo),
	_bExact(true)
{
	const int BEATS = 4;
	for (size_t i=0; i<bars.size(); ++i)
	{
		Bar bar;
		bar.beatCount = BEATS;
		bar.beatUnit = 4;
		bar.beatLength = QUARTER;
		bar.length = BEATS*QUARTER;
		bar.start = quint32(i*bar.length);
		bar.end = bar.start+bar.length;
		bar.first = double(i);
		bar.last = i+1.;
		std::map<int, Hit> hands;
		std::map<int, Hit> feet;
		for (const PatternNote& note : bars[i])
		{
			Hit& rHit = (note.pad==SongChart::KICK ? feet : hands).insert({note.position, Hit{double(note.position), QStringList(), QStringList(), false}}).first->second;
			SongChart::Note drum;
			drum.pad = note.pad;
			rHit.drums << QString(note.bMissed ? MISSED_MARK : "")+getDrum(drum, false);
		}
		const auto toHits = [](const std::map<int, Hit>& items)
		{
			Hits hits;
			for (const auto& item : items)
			{
				hits.push_back(item.second);
			}
			return hits;
		};
		bar.hands = quantize(toHits(hands), bar);
		bar.feet = quantize(toHits(feet), bar);
		_bars.push_back(bar);
	}
	addCrashAccents();
}

/// A crash alone is an accent of the music, and its author rarely writes it. Several ones, one after the other, are a rhythm: they do not have it
void SongPassage::addCrashAccents()
{
	struct Crash
	{
		double	position;
		Hit*	pHit;
	};
	const auto isCrash = [](const QString& drum) {return drum.endsWith("cymc") || drum.endsWith("cymca");};
	std::vector<Crash> crashes;
	double start = 0;
	for (Bar& rBar : _bars)
	{
		for (Hit& rHit : rBar.hands)
		{
			if (std::any_of(rHit.drums.begin(), rHit.drums.end(), isCrash))
			{
				crashes.push_back(Crash{start+rHit.position, &rHit});
			}
		}
		start += rBar.length;
	}
	for (size_t i=0; i<crashes.size(); ++i)
	{
		const bool bAlone = (i==0 || crashes[i].position-crashes[i-1].position>QUARTER) && (i+1==crashes.size() || crashes[i+1].position-crashes[i].position>QUARTER);
		if (bAlone)
		{
			const QStringList& drums = crashes[i].pHit->drums;
			std::copy_if(drums.begin(), drums.end(), std::back_inserter(crashes[i].pHit->accents), [&isCrash](const QString& drum) {return isCrash(drum) && !drum.contains("\\ghost");});
		}
	}
}

bool SongPassage::hasNotes(Part part) const
{
	return std::any_of(_bars.begin(), _bars.end(), [part](const Bar& bar) {return (part!=PART_FEET && !bar.hands.empty()) || (part!=PART_HANDS && !bar.feet.empty());});
}

bool SongPassage::isExact() const {return _bExact;}

/**
 * Each beat has its own division, the simplest one: eighth notes, sixteenth notes, triplets...
 */
SongPassage::Hits SongPassage::quantize(const Hits& hits, const Bar& bar)
{
	std::map<int, Hit> result;
	for (int start=0; start<bar.length; start+=bar.beatLength)
	{
		Hits beat;
		for (const Hit& hit : hits)
		{
			if (hit.position+TOLERANCE>=start && hit.position+TOLERANCE<start+bar.beatLength)
			{
				beat.push_back(hit);
			}
		}
		if (beat.empty())
		{
			continue;
		}

		const bool bCompound = bar.beatLength%9==0; // Three eighth, sixteenth or thirty-second notes
		const std::vector<int> counts = bCompound ? (bar.beatLength%12 ? std::vector<int>({1, 3, 6}) : std::vector<int>({1, 3, 6, 12})) : bar.beatLength==QUARTER ? std::vector<int>({1, 2, 4, 3, 8, 6, 12}) : bar.beatLength%4 ? std::vector<int>({1, 2}) : std::vector<int>({1, 2, 4, 3});
		int bestCount = 0;
		std::pair<int, double> bestError; // Notes which would become one with another one, then the distance
		for (int count : counts)
		{
			const double step = double(bar.beatLength)/count;
			std::pair<int, double> error(0, 0);
			int last = -1;
			for (const Hit& hit : beat)
			{
				const int index = int(std::nearbyint((hit.position-start)/step));
				error.second = std::max(error.second, std::abs(hit.position-start-index*step));
				error.first += index==last || index>=count ? 1 : 0;
				last = index;
			}
			if (!bestCount || error<bestError)
			{
				bestCount = count;
				bestError = error;
			}
			if (!error.first && error.second<=TOLERANCE)
			{
				break;
			}
		}
		_bExact = _bExact && !bestError.first && bestError.second<=TOLERANCE;
		for (const Hit& hit : beat)
		{
			const int index = std::min(bestCount-1, std::max(0, int(std::nearbyint((hit.position-start)*bestCount/bar.beatLength))));
			const int position = start+index*bar.beatLength/bestCount;
			Hit& rHit = result.insert({position, Hit{double(position), QStringList(), QStringList(), false}}).first->second;
			for (const QString& drum : hit.drums)
			{
				if (!rHit.drums.contains(drum))
				{
					rHit.drums << drum;
				}
			}
			rHit.accents << hit.accents;
			for (const QString& drum : hit.graces)
			{
				if (!rHit.graces.contains(drum))
				{
					rHit.graces << drum;
				}
			}
			rHit.bAccent = rHit.bAccent || hit.bAccent;
		}
	}

	Hits quantized;
	for (const auto& item : result)
	{
		quantized.push_back(item.second);
	}
	return quantized;
}

QString SongPassage::Hit::write(const QString& length) const
{
	// The sign of an accent belongs to the whole chord: the drums which are louder are marked. A drum alone with an accent of the author only has the sign
	QStringList written = drums;
	for (QString& rDrum : written)
	{
		if (accents.contains(rDrum) && (drums.size()>1 || !bAccent))
		{
			rDrum.prepend(STRONG_MARK);
		}
	}
	// The length is written after the name of the drum, before a sign
	const auto join = [](const QStringList& names) {return names.size()>1 || names.join(' ').endsWith("open") ? "<"+names.join(' ')+">" : names.join(' ');};
	return (graces.isEmpty() ? QString() : "\\acciaccatura "+join(graces)+"8 ")+join(written)+length+(bAccent ? "->" : "")+" ";
}

QString SongPassage::write(const Bar& bar, const Hits& hits, char rest)
{
	if (hits.empty())
	{
		return rest=='r' ? writeRests(0, bar.length, 'r') : QString("s%1*%2 ").arg(bar.beatUnit).arg(bar.beatCount);
	}

	QString text;
	int restStart = -1; // The empty beats become longer rests
	const auto flush = [&](int end)
	{
		if (restStart>=0)
		{
			text += writeRests(restStart, end-restStart, rest);
			restStart = -1;
		}
	};
	const auto getHits = [&hits](int start, int end)
	{
		Hits selected;
		std::copy_if(hits.begin(), hits.end(), std::back_inserter(selected), [=](const Hit& hit) {return hit.position>=start && hit.position<end;});
		return selected;
	};
	int length = 0;
	for (int start=0; start<bar.length; start+=length)
	{
		// A triplet in only one half of the beat: the halves are written separately. The other half has a note on its beginning, and nothing else in the triplet
		const int beatStart = start-start%bar.beatLength;
		const Hits& whole = getHits(beatStart, beatStart+bar.beatLength);
		const auto has = [&](int step) {return std::any_of(whole.begin(), whole.end(), [&](const Hit& hit) {return (int(hit.position)-beatStart)%step;});};
		const auto at = [&](int position) {return std::any_of(whole.begin(), whole.end(), [&](const Hit& hit) {return int(hit.position)-beatStart==position;});};
		const auto isStraight = [&](int half) // One note, for the whole half
		{
			return at(half) && std::count_if(whole.begin(), whole.end(), [&](const Hit& hit) {return int(hit.position)-beatStart>=half && int(hit.position)-beatStart<half+QUARTER/2;})==1;
		};
		length = bar.beatLength==QUARTER && has(QUARTER/16) && (has(QUARTER/6) || (isStraight(0) && at(QUARTER/2)) || isStraight(QUARTER/2)) ? QUARTER/2 : bar.beatLength;
		const int end = start+length;
		const Hits& beat = getHits(start, end);
		if (beat.empty())
		{
			restStart = restStart<0 ? start : restStart;
			continue;
		}
		flush(start);

		// Units inside a triplet: two thirds of the written length
		const bool bTriplet = std::any_of(beat.begin(), beat.end(), [&](const Hit& hit) {return (int(hit.position)-start)%(QUARTER/16);});
		const bool bSix = bTriplet && std::any_of(beat.begin(), beat.end(), [&](const Hit& hit) {return (int(hit.position)-start)%(length/3);});
		const auto toWritten = [bTriplet](int length) {return bTriplet ? length*3/2 : length;};
		text += bTriplet ? QString("\\tuplet %1 { ").arg(bSix ? "6/4" : "3/2") : QString();
		if (beat[0].position>start)
		{
			text += writeRests(0, toWritten(int(beat[0].position)-start), rest);
		}
		for (size_t i=0; i<beat.size(); ++i)
		{
			const int position = int(beat[i].position);
			const int next = i+1<beat.size() ? int(beat[i+1].position) : end;
			const int noteLength = toWritten(next-position);
			for (const auto& item : LENGTHS)
			{
				if (item.first<=noteLength)
				{
					text += beat[i].write(item.second);
					text += writeRests(toWritten(position-start)+item.first, noteLength-item.first, rest);
					break;
				}
			}
		}
		text += bTriplet ? "} " : "";
	}
	flush(bar.length);
	return text;
}

QString SongPassage::getText(const QString& title, const QString& instructions, int tempo, Part part, const QString& songId, double songTempo) const
{
	const auto writeVoice = [&](bool bHands, char rest)
	{
		QString text;
		int beatCount = 0;
		int beatUnit = 0;
		for (size_t i=0; i<_bars.size(); ++i)
		{
			const Bar& bar = _bars[i];
			if (bHands==(part!=PART_FEET) && (bar.beatCount!=beatCount || bar.beatUnit!=beatUnit))
			{
				text += QString("\\time %1/%2 ").arg(bar.beatCount).arg(bar.beatUnit);
			}
			beatCount = bar.beatCount;
			beatUnit = bar.beatUnit;
			text += i==0 && bHands==(part!=PART_FEET) ? QString("\\tempo 4 = %1\n    ").arg(tempo) : QString();
			text += write(bar, bHands ? bar.hands : bar.feet, rest)+"|";
			text += i%2==1 && i+1<_bars.size() ? " \\break\n    " : i+1<_bars.size() ? " " : "\n";
		}
		return text;
	};
	QString voices;
	if (part!=PART_FEET)
	{
		voices += QString("    \\new DrumVoice \\drummode {\n    %1 \\autoBreaksOff \\numericTimeSignature %2    \\bar \"|.\"\n    }\n").arg(part==PART_ALL ? "\\voiceOne" : "\\stemUp", writeVoice(true, 'r'));
	}
	if (part==PART_ALL)
	{
		voices += QString("    \\new DrumVoice \\drummode {\n    \\voiceTwo\n    %1    }\n").arg(writeVoice(false, 's'));
	}
	else if (part==PART_FEET)
	{
		voices += QString("    \\new DrumVoice \\drummode {\n    \\stemDown \\autoBreaksOff \\numericTimeSignature %1    \\bar \"|.\"\n    }\n").arg(writeVoice(false, 'r'));
	}
	return QString("%% title: %1\n%% instructions: %2\n%4\\version \"2.26.0\"\n\\score {\n  \\new DrumStaff <<\n%3  >>\n  \\layout { }\n}\n").arg(title, instructions, voices, writeSong(songId, songTempo, _times, _bars.size()));
}

std::vector<SongPassage::WrittenBar> SongPassage::getWrittenBars() const
{
	std::vector<WrittenBar> bars;
	for (const Bar& bar : _bars)
	{
		bars.push_back({bar.start, bar.end, bar.first, bar.last, bar.beatCount, bar.beatUnit, bar.hands.empty() && bar.feet.empty(), write(bar, bar.hands, 'r'), write(bar, bar.feet, 's')});
	}
	return bars;
}

QString SongPassage::removeMarks(const QString& text)
{
	return QString(text).remove(MISSED_MARK).remove(STRONG_MARK);
}

int SongPassage::getBarCount(const SongChart& chart, const SongChart::Track& track)
{
	if (track.chords.empty())
	{
		return 0;
	}
	const SongChart::Chord& last = track.chords.back();
	int bar = int(chart.getMeasure(last.time));
	for (; bar>0 && last.tick<getNotesEnd(chart, bar-1); --bar) {}
	for (; last.tick>=getNotesEnd(chart, bar); ++bar) {}
	return bar+1;
}

int SongPassage::getSongBarCount(const SongChart& chart, const SongChart::Track& track)
{
	const double MAX_SILENCE = 600;	// In s: the length written in the files can be wrong
	const double MARGIN = 0.1;		// A bar which only begins with the end of the music is not written
	int count = getBarCount(chart, track);
	if (count>0)
	{
		const double end = std::min(chart.getEnd(), track.chords.back().time+MAX_SILENCE)-MARGIN;
		while (chart.toTime(chart.getMeasureAt(count).start)<end) {++count;}
	}
	return count;
}

QString SongPassage::removeLastRests(const QString& text)
{
	// As SongScore writes them, with their names and their tempos
	static const QRegularExpression HANDS("(?:(?:\\\\break )?(?:\\\\textMark \\\\markup \\\\bold \"[^\\n]*\"\\n\\s*)?(?:\\\\time \\S+ )?(?:\\\\tempo 4\\.? = \\d+ )?\\\\oneVoice R\\S+ \\\\voiceOne \\|\\n\\s*)+(?=\\\\bar \"\\|\\.\")");
	const QRegularExpressionMatch match = text.contains("\\voiceOne |") ? HANDS.match(text) : QRegularExpressionMatch();
	if (!match.hasMatch())
	{
		return text;
	}
	// The same bars for the feet: the last bar with drums can be empty there too
	QString result = text;
	const QString END = "|\n";
	qsizetype end = result.lastIndexOf("}\n  >>");
	qsizetype begin = end<0 ? -1 : result.lastIndexOf(END, end);
	end = begin+END.size();
	for (qsizetype i=match.captured().count(END); i>0 && begin>0; --i)
	{
		begin = result.lastIndexOf(END, begin-1);
	}
	if (begin<=match.capturedEnd())
	{
		return text;
	}
	result.remove(begin+END.size(), end-begin-END.size());
	return result.remove(match.capturedStart(), match.capturedLength());
}

bool SongPassage::readSong(const SongReport& report, SongChart& rChart, SongChart::Track& rTrack, QString* pError)
{
	QString error;
	if (!report.bDetailed || report.songPath.isEmpty())
	{
		error = report.problem.isEmpty() ? tr("The files of this song are not known.") : report.problem;
	}
	else if (SongChart::read(report.songPath, rChart, &error))
	{
		// The cymbals are also in the songs played with four lanes
		const SongChart::Mode mode = report.mode==SongChart::FIVE_LANES ? SongChart::FIVE_LANES : SongChart::PRO;
		rTrack = rChart.getScoreTrack(mode, report.result.difficulty, report.bKicks);
		error = rTrack.chords.empty() ? tr("There is nothing to play in this song.") : QString();
	}
	if (pError)
	{
		*pError = error;
	}
	return error.isEmpty();
}

std::vector<SongPassage::Exercise> SongPassage::createExercises(const SongReport& report, int firstBar, int lastBar, QString* pError)
{
	return create(report, firstBar, lastBar, false, pError);
}

std::vector<SongPassage::Exercise> SongPassage::createScore(const SongReport& report, int firstBar, int lastBar, QString* pError)
{
	return create(report, firstBar, lastBar, true, pError);
}

/// @param bScore See createScore()
std::vector<SongPassage::Exercise> SongPassage::create(const SongReport& report, int firstBar, int lastBar, bool bScore, QString* pError)
{
	std::vector<Exercise> exercises;
	const auto fail = [&](const QString& error)
	{
		if (pError)
		{
			*pError = error;
		}
		return exercises;
	};
	SongChart chart;
	SongChart::Track track;
	QString error;
	if (!readSong(report, chart, track, &error))
	{
		return fail(error);
	}
	const int barCount = int(chart.getMeasure(report.length+SAME_TIME))+1;
	if (firstBar<1 || lastBar<firstBar || lastBar>barCount || lastBar-firstBar>=MAX_BARS)
	{
		return fail(tr("This song has %1 bars, and an exercise has %2 bars at most.").arg(barCount).arg(int(MAX_BARS)));
	}

	Notes missed;
	for (const SongReport::Error& note : report.errors)
	{
		if (!note.bExtraHit)
		{
			missed.push_back({note.time, note.pad});
		}
	}
	const SongPassage passage(chart, track, firstBar-1, lastBar-1, missed);
	const SongPassage inSong(chart, track, std::max(0, firstBar-1-BARS_BEFORE), std::min(barCount-1, lastBar-1+BARS_AFTER), missed);
	if (!passage.hasNotes(PART_ALL))
	{
		return fail(tr("There is nothing to play in these bars."));
	}

	const int songTempo = int(std::lround(passage.getTempo()));
	const int slowTempo = std::min(songTempo, std::max(MIN_TEMPO, int(std::lround(START_TEMPO*songTempo/TEMPO_STEP))*TEMPO_STEP));
	const QString song = report.result.song.simplified();
	const QString bars = getBarsText(report, firstBar, lastBar);
	const auto add = [&](const SongPassage& score, const QString& name, const QString& instructions, int tempo, Part part)
	{
		const QString section = bars.contains('(') ? bars.section('(', 1).section(')', 0, -2) : QString();
		QStringList texts((section.isEmpty() ? song : QString("%1, %2").arg(song, section))+'.');
		if (!instructions.isEmpty())
		{
			texts << instructions;
		}
		if (!score.isExact())
		{
			texts << tr("The rhythm of the song is irregular here: some notes are written on the nearest usual division of the beat.");
		}
		if (track.bElite)
		{
			texts << tr("Written with the track of the Elite Drums of the song: the drums of a real kit.");
		}
		texts << tr("Orange: the notes that you missed in the song.") << tr("Goal: 90 % at %1 bpm.").arg(songTempo);
		const QString barsText = SongReport::getBarsText(firstBar, lastBar, QString());
		if (bScore)
		{
			exercises.push_back({name, score.getText(barsText, texts.join(' '), tempo, part, getSongId(report), songTempo), tempo, 1});
			return;
		}
		const QString title = QString("%1: %2").arg(barsText, name.toLower());
		exercises.push_back({QString("%1. %2").arg(exercises.size()+1).arg(name), score.getText(title, texts.join(' '), tempo, part, getSongId(report), songTempo), tempo, REPEAT_COUNT});
	};
	if (bScore)
	{
		add(passage, bars, QString(), songTempo, PART_ALL);
		return exercises;
	}
	if (passage.hasNotes(PART_HANDS) && passage.hasNotes(PART_FEET))
	{
		add(passage, tr("Hands only"), tr("Slowly at first: the feet come later. When it is easy, use Play Faster."), slowTempo, PART_HANDS);
	}
	add(passage, passage.hasNotes(PART_HANDS) ? passage.hasNotes(PART_FEET) ? tr("Hands and feet") : tr("Hands only") : tr("Feet only"),
			tr("All the notes of these bars, slowly at first. When it is easy, use Play Faster until the tempo of the song."), slowTempo, PART_ALL);
	add(inSong, tr("In the song"), tr("At the tempo of the song, with the bars before and after: arrive in the passage and leave it without a stop."), songTempo, PART_ALL);
	return exercises;
}

QString SongPassage::getSongId(const SongReport& report)
{
	return SongHistory::getSongId(report.result);
}

QString SongPassage::getBarsText(const SongReport& report, int firstBar, int lastBar)
{
	QString part;
	const auto itPassage = std::find_if(report.passages.begin(), report.passages.end(), [=](const SongReport::Passage& passage) {return passage.firstBar==firstBar && passage.lastBar==lastBar;});
	if (itPassage!=report.passages.end())
	{
		part = itPassage->part;
	}
	return SongReport::getBarsText(firstBar, lastBar, part);
}
