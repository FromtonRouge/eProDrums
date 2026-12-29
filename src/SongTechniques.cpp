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

#include "SongTechniques.h"

#include "SongPattern.h"

#include <QtCore/QCoreApplication>

#include <algorithm>
#include <cmath>
#include <functional>
#include <map>
#include <set>
#include <vector>

namespace
{
	QString tr(const char* szText) {return QCoreApplication::translate("SongTechniques", szText);}

	const double FAST_SNARE_GAP = 0.14;		// s, sixteenth notes from 107 bpm
	const double RUFF_GAP = 0.09;			// s, three notes are enough: thirty-second notes from 83 bpm
	const double FAST_GAP = 0.17;			// s, sixteenth notes from 88 bpm: for one foot, or for one hand on a cymbal
	const int MIN_SNARE_HITS = 4;
	const int MIN_RUFF_HITS = 3;
	const int MIN_CYMBAL_HITS = 8;
	const int MIN_FILL_HITS = 3;			// In a beat
	const int LONG_PART = 8;				// Beats: it is a groove, not a fill any more
	const int READING_BARS = 4;				// The eyes know what was in the last bars

	struct Beat
	{
		int					index = 0;		///< In the song, the empty ones also have a number
		int					bar = 0;
		int					inBar = 0;
		quint32				tick = 0;
		bool				bCompound = false;	///< In 6/8: the eighth notes are not triplets
		SongPattern::Notes	notes;

		/// Different moments with one of these pads
		template <typename Function> int count(const Function& isPad) const
		{
			std::set<int> positions;
			for (const SongPattern::Note& note : notes)
			{
				if (isPad(note.pad))
				{
					positions.insert(note.position);
				}
			}
			return int(positions.size());
		}
	};

	std::vector<Beat> getBeats(const SongChart& chart, const std::vector<const SongChart::Chord*>& chords)
	{
		std::vector<Beat> beats;
		const double quarter = chart.getResolution();
		int bar = 0;
		int firstBeat = 0; // Of the bar
		SongChart::Measure measure = chart.getMeasureAt(0);
		const auto countBeats = [&]() {return std::max(1, int(std::ceil((measure.end-measure.start)/quarter-0.05)));};
		for (const SongChart::Chord* pChord : chords)
		{
			for (; pChord->tick+quarter/30>=measure.end; measure=chart.getMeasureAt(++bar)) // A little early in the next bar
			{
				firstBeat += countBeats();
			}
			const int position = SongPattern::toPosition(std::max(0., (double(pChord->tick)-measure.start)*SongPattern::BEAT/quarter));
			const int inBar = std::min(position/SongPattern::BEAT, countBeats()-1);
			if (beats.empty() || beats.back().index!=firstBeat+inBar)
			{
				Beat beat;
				beat.index = firstBeat+inBar;
				beat.bar = bar;
				beat.inBar = inBar;
				beat.tick = measure.start+quint32(inBar*quarter);
				beat.bCompound = measure.beatUnit>=8 && measure.beatCount%3==0 && measure.beatCount>3;
				beats.push_back(beat);
			}
			for (const SongChart::Note& note : pChord->notes)
			{
				beats.back().notes.push_back({position-inBar*SongPattern::BEAT, note.pad});
			}
		}
		for (Beat& rBeat : beats)
		{
			std::sort(rBeat.notes.begin(), rBeat.notes.end());
		}
		return beats;
	}

	/// @param maxGap Beats between two of them, 1 if they follow each other. @return First and last indexes of the parts
	std::vector<std::pair<size_t, size_t>> getParts(const std::vector<Beat>& beats, const std::vector<bool>& selected, int maxGap)
	{
		std::vector<std::pair<size_t, size_t>> parts;
		for (size_t i=0; i<beats.size(); ++i)
		{
			if (!selected[i])
			{
				continue;
			}
			if (!parts.empty() && beats[i].index-beats[parts.back().second].index<=maxGap)
			{
				parts.back().second = i;
			}
			else
			{
				parts.push_back({i, i});
			}
		}
		return parts;
	}

	int getLength(const std::vector<Beat>& beats, const std::pair<size_t, size_t>& part) {return beats[part.second].index-beats[part.first].index+1;}

	int countFills(const std::vector<Beat>& beats)
	{
		std::map<std::pair<int, int>, const Beat*> places;
		std::vector<bool> selected;
		for (const Beat& beat : beats)
		{
			places[{beat.bar, beat.inBar}] = &beat;
			selected.push_back(beat.count([](int pad) {return pad==SongChart::RED || SongPattern::isTom(pad);})>=MIN_FILL_HITS && beat.count(SongPattern::isCymbal)<=1);
		}
		int count = 0;
		for (const auto& part : getParts(beats, selected, 1))
		{
			// The same thing in the bars around: it is the rhythm of the song
			const auto isRepeated = [&](int distance)
			{
				for (size_t i=part.first; i<=part.second; ++i)
				{
					const auto it = places.find({beats[i].bar+distance, beats[i].inBar});
					if (it==places.end() || !(it->second->notes==beats[i].notes))
					{
						return false;
					}
				}
				return true;
			};
			count += getLength(beats, part)<LONG_PART && !isRepeated(-1) && !isRepeated(1) && !isRepeated(-2) && !isRepeated(2);
		}
		return count;
	}

	int countTomGrooves(const std::vector<Beat>& beats)
	{
		std::vector<bool> selected;
		for (const Beat& beat : beats)
		{
			selected.push_back(beat.count(SongPattern::isTom)>=2 && beat.count(SongPattern::isCymbal)<=1);
		}
		int count = 0;
		for (const auto& part : getParts(beats, selected, 2))
		{
			const int length = getLength(beats, part);
			count += length>=LONG_PART ? length : 0;
		}
		return count;
	}

	/// Only the parts which are marked by the author: the same rhythm without this mark is usually something else
	int countDisco(const std::vector<Beat>& beats, const SongChart::Hints& hints)
	{
		return int(std::count_if(beats.begin(), beats.end(), [&hints](const Beat& beat)
		{
			return std::any_of(hints.disco.begin(), hints.disco.end(), [&beat](const SongChart::Hints::Part& part) {return beat.tick>=part.start && beat.tick<part.end;});
		}));
	}

	int countReading(const std::vector<Beat>& beats)
	{
		int count = 0;
		for (size_t i=0; i<beats.size(); ++i)
		{
			bool bKnown = false;
			for (size_t j=i; j>0 && !bKnown && beats[j-1].bar>=beats[i].bar-READING_BARS; --j)
			{
				bKnown = beats[j-1].notes==beats[i].notes;
			}
			count += !bKnown;
		}
		return count;
	}

	/// The snare and the first tom together. But not when the other hand plays the rhythm on the toms, before and after the snare
	int countFlams(const std::vector<const SongChart::Chord*>& chords, quint32 resolution)
	{
		struct Hit
		{
			quint32 tick;
			bool bSnare;
			bool bFlam;
		};
		std::vector<Hit> hits; // With a tom
		for (const SongChart::Chord* pChord : chords)
		{
			const auto has = [pChord](const std::function<bool(int)>& isPad) {return std::any_of(pChord->notes.begin(), pChord->notes.end(), [&isPad](const SongChart::Note& note) {return isPad(note.pad);});};
			if (has(SongPattern::isTom))
			{
				const bool bSnare = has([](int pad) {return pad==SongChart::RED;});
				hits.push_back({pChord->tick, bSnare, bSnare && has([](int pad) {return pad==SongChart::YELLOW;})});
			}
		}
		// Slower than the sixteenth notes: a flam can also be in a fast fill on the toms
		const auto isRhythm = [resolution](const Hit& hit, quint32 distance) {return !hit.bSnare && distance>resolution*3/10 && distance<=resolution*11/10;};
		int count = 0;
		for (size_t i=0; i<hits.size(); ++i)
		{
			const bool bRhythm = i>0 && i+1<hits.size() && isRhythm(hits[i-1], hits[i].tick-hits[i-1].tick) && isRhythm(hits[i+1], hits[i+1].tick-hits[i].tick);
			count += hits[i].bFlam && !bRhythm;
		}
		return count;
	}

	/// From closed to open, in the same rhythm
	int countOpenings(const SongChart::Hints& hints, const std::vector<const SongChart::Chord*>& chords, quint32 resolution)
	{
		if (hints.hiHatOpen.empty())
		{
			return SongTechniques::UNKNOWN;
		}
		std::vector<quint32> hits = hints.hiHatHits;
		if (hits.empty())
		{
			for (const SongChart::Chord* pChord : chords)
			{
				if (std::any_of(pChord->notes.begin(), pChord->notes.end(), [](const SongChart::Note& note) {return note.pad==SongChart::YELLOW_CYMBAL;}))
				{
					hits.push_back(pChord->tick);
				}
			}
		}
		int count = 0;
		bool bPreviousOpen = true;
		quint32 previous = 0;
		for (quint32 tick : hits)
		{
			const quint32 margin = resolution/32; // The marks are not always exactly at the same place
			const bool bOpen = std::any_of(hints.hiHatOpen.begin(), hints.hiHatOpen.end(), [tick, margin](const SongChart::Hints::Part& part) {return tick+margin>=part.start && tick+margin<part.end;});
			count += bOpen && !bPreviousOpen && tick-previous<=2*resolution;
			bPreviousOpen = bOpen;
			previous = tick;
		}
		return count;
	}
}

/**
 * The track of the Elite Drums has the drums of a real kit: its author has written the flams, the open hi-hat and the force of the hits. Nothing to guess.
 */
void SongTechniques::readElite(const SongChart::Track& elite, quint32 resolution, SongTechniques& rResult)
{
	int dynamics = 0;
	int flams = 0;
	int openings = 0;
	int rolls = 0;
	bool bPreviousOpen = true;
	quint32 previous = 0;
	for (const SongChart::Chord& chord : elite.chords)
	{
		if (chord.bFreeEnding)
		{
			continue;
		}
		bool bFlam = false;
		for (const SongChart::Note& note : chord.notes)
		{
			dynamics += note.bGhost || note.bAccent;
			bFlam = bFlam || (note.bFlam && note.pad!=SongChart::ELITE_KICK);
			rolls += note.pad==SongChart::ELITE_SNARE && note.bTremolo && note.bLaneStart;
			if (note.pad==SongChart::ELITE_HI_HAT)
			{
				// From closed to open, in the same rhythm. The drummer chooses for some notes: they change nothing
				openings += note.bOpen && !bPreviousOpen && chord.tick-previous<=2*resolution;
				bPreviousOpen = note.bAnyHiHat ? bPreviousOpen : note.bOpen;
				previous = chord.tick;
			}
		}
		flams += bFlam;
	}
	rResult._counts[DYNAMICS] = dynamics;
	rResult._counts[FLAMS] = flams;
	rResult._counts[HI_HAT_OPENINGS] = openings;
	rResult._counts[SNARE_ROLLS] = std::max(rResult._counts[SNARE_ROLLS], rolls);
}

SongTechniques SongTechniques::compute(const SongChart& chart)
{
	SongTechniques result;
	const SongChart::Track& elite = chart.getTrack(SongChart::ELITE, SongChart::EXPERT);
	SongChart::Track track = chart.getTrack(SongChart::PRO, SongChart::EXPERT);
	if (track.chords.empty())
	{
		track = SongChart::toPro(elite); // A song for the Elite Drums only: nearly the same notes
	}
	std::vector<const SongChart::Chord*> chords;
	for (const SongChart::Chord& chord : track.chords)
	{
		if (!chord.bFreeEnding)
		{
			chords.push_back(&chord);
		}
	}
	if (chords.empty())
	{
		return result;
	}
	const SongChart::Hints& hints = chart.getHints();
	const quint32 resolution = quint32(chart.getResolution());
	const std::vector<Beat>& beats = getBeats(chart, chords);
	result._counts.fill(0);

	int snareHits = 0;		// Fast ones, one after the other
	int ruffHits = 0;		// Very fast ones
	bool bRuff = false;
	double lastSnare = -1;
	double lastKick = -1;
	std::map<int, std::vector<const SongChart::Chord*>> cymbals;
	double cymbalBeats = 0;
	const auto finishSnare = [&]()
	{
		result._counts[FAST_SNARE] += snareHits>=MIN_SNARE_HITS || bRuff;
		snareHits = 0;
		ruffHits = 0;
		bRuff = false;
	};
	const auto finishCymbal = [&](std::vector<const SongChart::Chord*>& rHits)
	{
		if (rHits.size()>=size_t(MIN_CYMBAL_HITS))
		{
			cymbalBeats += double(rHits.back()->tick-rHits.front()->tick)/resolution;
		}
		rHits.clear();
	};
	for (const SongChart::Chord* pChord : chords)
	{
		const auto find = [pChord](int pad) -> const SongChart::Note*
		{
			const auto it = std::find_if(pChord->notes.begin(), pChord->notes.end(), [pad](const SongChart::Note& note) {return note.pad==pad;});
			return it!=pChord->notes.end() ? &*it : nullptr;
		};
		const SongChart::Note* pSnare = find(SongChart::RED);
		result._counts[SNARE_ROLLS] += pSnare && pSnare->bTremolo && pSnare->bLaneStart;
		result._counts[DYNAMICS] += int(std::count_if(pChord->notes.begin(), pChord->notes.end(), [](const SongChart::Note& note) {return note.bGhost || note.bAccent;}));

		// The bass drum can be played at the same time
		const bool bOtherHand = std::any_of(pChord->notes.begin(), pChord->notes.end(), [](const SongChart::Note& note) {return note.pad!=SongChart::RED && note.pad!=SongChart::KICK;});
		if (bOtherHand || (pSnare && (pSnare->isLane() || pChord->time-lastSnare>FAST_SNARE_GAP)))
		{
			finishSnare();
		}
		if (pSnare && !bOtherHand && !pSnare->isLane())
		{
			++snareHits;
			ruffHits = snareHits>1 && pChord->time-lastSnare<=RUFF_GAP ? ruffHits+1 : 1;
			bRuff = bRuff || ruffHits>=MIN_RUFF_HITS;
			lastSnare = pChord->time;
		}
		if (find(SongChart::KICK))
		{
			result._counts[FAST_KICK] += lastKick>=0 && pChord->time-lastKick<FAST_GAP;
			lastKick = pChord->time;
		}
		for (int pad : {SongChart::YELLOW_CYMBAL, SongChart::BLUE_CYMBAL})
		{
			const SongChart::Note* pCymbal = find(pad);
			if (pCymbal && !pCymbal->isLane())
			{
				std::vector<const SongChart::Chord*>& rHits = cymbals[pad];
				if (!rHits.empty() && pChord->time-rHits.back()->time>FAST_GAP)
				{
					finishCymbal(rHits);
				}
				rHits.push_back(pChord);
			}
		}
	}
	finishSnare();
	for (auto& rItem : cymbals)
	{
		finishCymbal(rItem.second);
	}

	result._counts[FILLS] = countFills(beats);
	result._counts[FLAMS] = countFlams(chords, resolution);
	result._counts[TOM_GROOVES] = countTomGrooves(beats);
	result._counts[FAST_CYMBALS] = int(std::lround(cymbalBeats));
	result._counts[DYNAMICS] = hints.bDynamics ? result._counts[DYNAMICS] : int(UNKNOWN);
	result._counts[SOLOS] = int(hints.solos.size());
	result._counts[HI_HAT_OPENINGS] = countOpenings(hints, chords, resolution);
	result._counts[DISCO] = countDisco(beats, hints);
	result._counts[DOUBLE_PEDAL] = std::max(0, chart.getTrack(SongChart::PRO, SongChart::EXPERT_PLUS).getNoteCount()-track.getNoteCount());
	result._counts[TRIPLETS] = int(std::count_if(beats.begin(), beats.end(), [](const Beat& beat)
	{
		return !beat.bCompound && std::any_of(beat.notes.begin(), beat.notes.end(), [](const SongPattern::Note& note) {return note.position%8==0 && note.position%SongPattern::BEAT!=0 && note.position!=SongPattern::BEAT/2;});
	}));
	for (int bar=beats.front().bar; bar<=beats.back().bar; ++bar)
	{
		const SongChart::Measure& measure = chart.getMeasureAt(bar);
		result._counts[OTHER_METERS] += std::abs(double(measure.end)-measure.start-4.*resolution)>resolution/10.;
	}
	result._counts[READING] = countReading(beats);
	if (!elite.chords.empty())
	{
		readElite(elite, resolution, result);
		// The two pedals at the same time are one note, a flam
		const SongChart::Track& plus = chart.getTrack(SongChart::ELITE, SongChart::EXPERT_PLUS);
		int together = 0;
		for (const SongChart::Chord& chord : plus.chords)
		{
			together += std::any_of(chord.notes.begin(), chord.notes.end(), [](const SongChart::Note& note) {return note.pad==SongChart::ELITE_KICK && note.bFlam;});
		}
		result._counts[DOUBLE_PEDAL] = std::max(result._counts[DOUBLE_PEDAL], plus.getNoteCount()+together-elite.getNoteCount());
	}
	return result;
}

double SongTechniques::getRate(int technique, double length) const
{
	const double MIN_LENGTH = 30; // s
	return has(technique) ? 60*get(technique)/std::max(MIN_LENGTH, length) : 0;
}

QString SongTechniques::getText(int technique) const
{
	const int count = get(technique);
	switch (technique)
	{
		case FILLS: return tr("fills: %1").arg(count);
		case SNARE_ROLLS: return tr("snare rolls: %1").arg(count);
		case FAST_SNARE: return tr("fast snare parts: %1").arg(count);
		case FLAMS: return tr("snare flams: %1").arg(count);
		case TOM_GROOVES: return tr("grooves on the toms: %1 beats").arg(count);
		case FAST_CYMBALS: return tr("fast hi-hat or ride: %1 beats").arg(count);
		case DYNAMICS: return tr("ghost notes and accents: %1").arg(count);
		case SOLOS: return tr("drum solos: %1").arg(count);
		case HI_HAT_OPENINGS: return tr("hi-hat openings: about %1").arg(count);
		case DISCO: return tr("disco: %1 beats").arg(count);
		case FAST_KICK: return tr("fast kicks: %1").arg(count);
		case DOUBLE_PEDAL: return tr("double pedal: %1 notes in Expert+").arg(count);
		case TRIPLETS: return tr("triplets: %1 beats").arg(count);
		case OTHER_METERS: return tr("not in 4/4: %1 bars").arg(count);
		default: return tr("new rhythms to read: %1").arg(count);
	}
}

QStringList SongTechniques::getTexts() const
{
	QStringList texts;
	for (int i=0; i<COUNT; ++i)
	{
		if (has(i) && !isRelative(i))
		{
			texts << getText(i);
		}
	}
	return texts;
}

QString SongTechniques::getGroupName(int group) {return group==HANDS ? tr("Hands") : group==FEET ? tr("Feet and hi-hat") : tr("Rhythm and reading");}

QString SongTechniques::getName(int technique)
{
	switch (technique)
	{
		case FILLS: return tr("Fills");
		case SNARE_ROLLS: return tr("Snare rolls");
		case FAST_SNARE: return tr("Fast snare");
		case FLAMS: return tr("Snare flams");
		case TOM_GROOVES: return tr("Grooves on the toms");
		case FAST_CYMBALS: return tr("Fast hi-hat or ride");
		case DYNAMICS: return tr("Ghost notes, accents");
		case SOLOS: return tr("Drum solos");
		case HI_HAT_OPENINGS: return tr("Hi-hat openings");
		case DISCO: return tr("Disco beats");
		case FAST_KICK: return tr("Fast kick, one foot");
		case DOUBLE_PEDAL: return tr("Double pedal");
		case TRIPLETS: return tr("Triplets, shuffle");
		case OTHER_METERS: return tr("Not in 4/4");
		case READING: return tr("Hard to read");
		default: return QString();
	}
}

QString SongTechniques::getToolTip(int technique)
{
	switch (technique)
	{
		case FILLS: return tr("Short parts on the snare and the toms. They are not marked in the songs: eProDrums finds them with the notes");
		case SNARE_ROLLS: return tr("The special lanes of the snare in YARG: double strokes or buzz rolls, the extra hits are free");
		case FAST_SNARE: return tr("4 fast hits or more on the snare, or 3 very fast ones, outside the lanes: each one counts");
		case FLAMS: return tr("The snare and the first tom at the same time: the usual way to write a flam. Not when the other hand plays the rhythm on the toms.\nWith a track for the Elite Drums: the flams written by its author");
		case TOM_GROOVES: return tr("At least 8 beats on the toms");
		case FAST_CYMBALS: return tr("Long parts with fast notes on the hi-hat or on the ride, with one hand");
		case DYNAMICS: return tr("Only the songs which have them: a few authors write them. The tracks for the Elite Drums always have them");
		case SOLOS: return tr("Only the ones marked by the author of the song");
		case HI_HAT_OPENINGS: return tr("Probable ones: when the drummer on the screen opens the hi-hat. Not known in all the songs.\nWith a track for the Elite Drums: the real ones");
		case DISCO: return tr("The hi-hat in sixteenth notes with the two hands: only the parts marked as disco by the author of the song");
		case FAST_KICK: return tr("Two fast notes of the bass drum or more, in Expert");
		case DOUBLE_PEDAL: return tr("The songs with an Expert+ mode. In Expert, they are still played with one pedal");
		case TRIPLETS: return tr("Beats divided in three");
		case OTHER_METERS: return tr("3/4, 6/8, 7/4... or only some bars");
		case READING: return tr("Many different rhythms, that change all the time. With: more than half of your songs");
		default: return QString();
	}
}

QString SongTechniques::getKey(int technique)
{
	static const QStringList KEYS = {"fills", "snare_rolls", "fast_snare", "snare_flams", "tom_grooves", "fast_hi_hat_or_ride", "ghost_notes_and_accents", "drum_solos",
		"hi_hat_openings", "disco_beats", "fast_kick", "double_pedal", "triplets", "not_in_4_4", "hard_to_read"};
	return KEYS.value(technique); // Empty if it does not exist
}

int SongTechniques::fromKey(const QString& key)
{
	for (int i=0; i<COUNT; ++i)
	{
		if (getKey(i)==key)
		{
			return i;
		}
	}
	return -1;
}

QString SongTechniques::toString() const
{
	QStringList values;
	for (int count : _counts)
	{
		values << QString::number(count);
	}
	return values.join(' ');
}

SongTechniques SongTechniques::fromString(const QString& text)
{
	SongTechniques result;
	const QStringList& values = text.split(' ', Qt::SkipEmptyParts);
	for (int i=0; i<COUNT && values.size()==COUNT; ++i)
	{
		result.set(i, values[i].toInt());
	}
	return result;
}
