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

#include "SongPattern.h"

#include <QtCore/QCoreApplication>

#include <algorithm>
#include <cmath>
#include <map>

namespace
{
	QString tr(const char* szText) {return QCoreApplication::translate("SongPattern", szText);}

	// Any tom, any cymbal: only in getFamily()
	const int ANY_TOM = 8;
	const int ANY_CYMBAL = 9;

	const double GAPS[] = {0.3, 0.2, 0.13};	// s, between two notes: a pattern is only compared with the notes played at the same speed
	const double SAME_MOMENT = 0.075;		// s, a hit on another pad instead of the right one
	const double NEAR = 0.16;				// s, a hit on the right pad which is too far from its note

	QString getPositionText(int position)
	{
		switch (position)
		{
			case 0: return tr("on the beat");
			case 12: return tr("on the second sixteenth");
			case 24: return tr("on the half beat");
			case 36: return tr("on the last sixteenth");
			case 16: return tr("on the second note of the triplet");
			case 32: return tr("on the last note of the triplet");
			default: return position%8==0 ? tr("on a note of the sextuplet") : tr("on a thirty-second note");
		}
	}

	QString getCountText(int count, bool bFirst)
	{
		const QStringList FIRST = {tr("One hit"), tr("Two hits"), tr("Three hits"), tr("Four hits")};
		const QStringList NEXT = {tr("one"), tr("two"), tr("three"), tr("four")};
		return count<=4 ? (bFirst ? FIRST : NEXT)[count-1] : (bFirst ? tr("%1 hits") : QString("%1")).arg(count);
	}
}

SongPattern::SongPattern(const Notes& notes):
	_notes(notes)
{
	std::sort(_notes.begin(), _notes.end());
	_notes.erase(std::unique(_notes.begin(), _notes.end()), _notes.end());
}

SongPattern SongPattern::fromKey(const QString& key)
{
	Notes notes;
	for (const QString& text : key.split(' ', Qt::SkipEmptyParts))
	{
		bool bPosition = false;
		bool bPad = false;
		const Note note = {text.section('.', 0, 0).toInt(&bPosition), text.section('.', 1).toInt(&bPad)};
		if (!bPosition || !bPad || note.position<0 || note.position>=BEAT || note.pad<0 || note.pad>=SongChart::PAD_COUNT)
		{
			return SongPattern();
		}
		notes.push_back(note);
	}
	return SongPattern(notes);
}

QString SongPattern::getKey() const
{
	QStringList texts;
	for (const Note& note : _notes)
	{
		texts << QString("%1.%2").arg(note.position).arg(note.pad);
	}
	return texts.join(' ');
}

QString SongPattern::getFamily() const
{
	SongPattern family;
	for (const Note& note : _notes)
	{
		family._notes.push_back({note.position, isTom(note.pad) ? ANY_TOM : isCymbal(note.pad) ? ANY_CYMBAL : note.pad});
	}
	std::sort(family._notes.begin(), family._notes.end());
	return family.getKey();
}

bool SongPattern::has(int pad) const
{
	return std::any_of(_notes.begin(), _notes.end(), [pad](const Note& note) {return note.pad==pad;});
}

bool SongPattern::isFill() const
{
	return !std::any_of(_notes.begin(), _notes.end(), [](const Note& note) {return isCymbal(note.pad);})
		&& std::any_of(_notes.begin(), _notes.end(), [](const Note& note) {return note.pad!=SongChart::KICK;});
}

QString SongPattern::getPadName(int pad)
{
	const QStringList NAMES = {tr("Kick"), tr("Snare"), tr("Tom 1"), tr("Tom 2"), tr("Floor tom"), tr("Hi-hat"), tr("Ride"), tr("Crash")};
	return NAMES.value(pad);
}

QString SongPattern::getName(int note) const
{
	if (isEmpty())
	{
		return QString();
	}
	const auto isHand = [](const Note& other) {return other.pad!=SongChart::KICK;};
	const int handCount = int(std::count_if(_notes.begin(), _notes.end(), isHand));
	if (isFill() && handCount>1)
	{
		// "Two hits on the snare, two on tom 1"
		QStringList texts;
		int count = 0;
		int pad = -1;
		const auto add = [&]()
		{
			if (count>0)
			{
				texts << tr("%1 on %2").arg(getCountText(count, texts.isEmpty()), pad==SongChart::RED ? tr("the snare") : pad==SongChart::GREEN ? tr("the floor tom") : getPadName(pad).toLower());
			}
		};
		bool bTriplet = false;
		bool bFast = false;
		for (const Note& other : _notes)
		{
			bTriplet = bTriplet || (other.position%12 && other.position%4==0);
			bFast = bFast || other.position%4;
			if (!isHand(other))
			{
				continue;
			}
			if (other.pad!=pad)
			{
				add();
				pad = other.pad;
				count = 0;
			}
			++count;
		}
		add();
		QString name = texts.join(", ");
		if (has(SongChart::KICK))
		{
			name += tr(", with the kick");
		}
		name += bFast ? tr(" (thirty-second notes)") : bTriplet ? tr(" (triplet)") : QString();
		return name;
	}

	// "Kick on the last sixteenth"
	const Note focus = _notes[size_t(note>=0 && note<int(_notes.size()) ? note : int(_notes.size())-1)];
	QStringList positions;
	for (const Note& other : _notes)
	{
		if (other.pad==focus.pad)
		{
			positions << getPositionText(other.position);
		}
	}
	QString name = positions.size()>2 ? tr("%1 %2 times in the beat").arg(getPadName(focus.pad)).arg(positions.size()) : tr("%1 %2").arg(getPadName(focus.pad), positions.join(tr(" and ")));
	QStringList others;
	for (int pad : {SongChart::RED, SongChart::YELLOW, SongChart::BLUE, SongChart::GREEN, SongChart::KICK})
	{
		if (pad!=focus.pad && has(pad) && (pad!=SongChart::KICK || focus.pad!=SongChart::RED))
		{
			others << (pad==SongChart::RED ? tr("the snare") : pad==SongChart::GREEN ? tr("the floor tom") : pad==SongChart::KICK ? tr("the kick") : getPadName(pad).toLower());
		}
	}
	return others.isEmpty() ? name : tr("%1, with %2").arg(name, others.join(tr(" and ")));
}

/**
 * The eighth notes, the sixteenth notes and the triplets are the most usual ones: a small difference is not another rhythm.
 */
int SongPattern::toPosition(double units)
{
	const double TOLERANCE = 1.6; // As in SongPassage
	for (int step : {12, 16, 6, 8})
	{
		const int position = int(std::lround(units/step))*step;
		if (std::abs(position-units)<=TOLERANCE)
		{
			return position;
		}
	}
	const int straight = int(std::lround(units/3))*3;
	const int triplet = int(std::lround(units/4))*4;
	return std::abs(straight-units)<=std::abs(triplet-units) ? straight : triplet;
}

SongBeats SongBeats::compute(const SongChart& chart, SongChart::Mode mode, const SongChart::Track& track, const SongPlay& play, double songSpeed)
{
	SongBeats result;
	if (mode==SongChart::FIVE_LANES || track.chords.empty())
	{
		return result;
	}

	// With four lanes, the cymbals are only known in the notes of Pro Drums
	std::map<quint32, std::vector<int>> proPads;
	if (mode==SongChart::FOUR_LANES)
	{
		for (int difficulty=SongChart::EXPERT_PLUS; difficulty>=SongChart::EASY; --difficulty)
		{
			for (const SongChart::Chord& chord : chart.getTrack(SongChart::PRO, difficulty).chords)
			{
				for (const SongChart::Note& note : chord.notes)
				{
					proPads[chord.tick].push_back(note.pad);
				}
			}
		}
	}
	const auto toPro = [&proPads](quint32 tick, int pad)
	{
		const auto it = proPads.find(tick);
		const int cymbal = pad-SongChart::YELLOW+SongChart::YELLOW_CYMBAL;
		return pad>=SongChart::YELLOW && pad<=SongChart::GREEN && it!=proPads.end() && std::find(it->second.begin(), it->second.end(), cymbal)!=it->second.end() ? cymbal : pad;
	};

	struct Beat
	{
		SongPattern::Notes	notes;
		std::vector<bool>	missed;
		std::vector<double>	times;
		int					bar = 0;
		double				tempo = 0;
		int					wrongPadCount = 0;
		int					offTimeCount = 0;
		bool				bUsed = true;
	};
	std::vector<Beat> beats;
	std::map<std::pair<int, int>, int> confusions;
	std::vector<bool> usedHits(play.extraHits.size(), false);

	const double quarter = chart.getResolution();
	int bar = 0;
	SongChart::Measure measure = chart.getMeasureAt(0);
	int lastBeat = -1; // Of the song
	int firstBeat = 0; // Of the bar
	const auto countBeats = [&]() {return std::max(1, int(std::ceil((measure.end-measure.start)/quarter-0.05)));};
	for (const SongPlay::Note& note : play.notes)
	{
		if (note.state==SongPlay::FREE || note.chord<0 || note.chord>=int(track.chords.size()))
		{
			continue;
		}
		const quint32 tick = track.chords[size_t(note.chord)].tick;
		for (; tick+quarter/30>=measure.end; measure=chart.getMeasureAt(++bar)) // A little early in the next bar
		{
			firstBeat += countBeats();
		}
		const double units = std::max(0., (double(tick)-measure.start)*SongPattern::BEAT/quarter);
		const int count = countBeats();
		int position = SongPattern::toPosition(units);
		int beatInBar = position/SongPattern::BEAT;
		position -= beatInBar*SongPattern::BEAT;
		const bool bCompound = measure.beatUnit>=8 && measure.beatCount%3==0 && measure.beatCount>3;
		const bool bCut = (beatInBar+1)*quarter>measure.end-measure.start+quarter/20; // Not a whole beat
		beatInBar = std::min(beatInBar, count-1);
		if (firstBeat+beatInBar!=lastBeat)
		{
			lastBeat = firstBeat+beatInBar;
			beats.push_back(Beat());
			beats.back().bar = bar;
			beats.back().tempo = chart.getTempo(tick);
			beats.back().bUsed = !bCompound && !bCut;
		}
		Beat& rBeat = beats.back();
		const bool bMissed = note.state==SongPlay::MISSED;
		const int pad = toPro(tick, note.pad);
		rBeat.notes.push_back({position, pad});
		rBeat.missed.push_back(bMissed);
		rBeat.times.push_back(note.time);
		if (!bMissed)
		{
			continue;
		}

		// What was played instead
		int best = -1;
		for (size_t i=0; i<play.extraHits.size(); ++i)
		{
			const SongPlay::ExtraHit& hit = play.extraHits[i];
			const double distance = std::abs(hit.time-note.time);
			const bool bSamePad = hit.pad==note.pad;
			if (usedHits[i] || hit.pad<0 || distance>(bSamePad ? NEAR : SAME_MOMENT) || (!bSamePad && (hit.pad==SongChart::KICK || note.pad==SongChart::KICK)))
			{
				continue;
			}
			if (best<0 || distance<std::abs(play.extraHits[size_t(best)].time-note.time))
			{
				best = int(i);
			}
		}
		if (best>=0)
		{
			usedHits[size_t(best)] = true;
			const int played = play.extraHits[size_t(best)].pad;
			if (played==note.pad)
			{
				++rBeat.offTimeCount;
			}
			else
			{
				++rBeat.wrongPadCount;
				++confusions[{pad, mode==SongChart::PRO ? played : toPro(tick, played)}];
			}
		}
	}

	// Same beats together
	struct Sum
	{
		Row						row;
		double					tempos = 0;
		std::map<int, int>		barErrors;
	};
	std::map<std::pair<QString, int>, Sum> sums;
	QString previousKey;
	int previousBar = -2;
	for (const Beat& beat : beats)
	{
		double gap = 1e9;
		for (size_t i=1; i<beat.times.size(); ++i)
		{
			const double distance = (beat.times[i]-beat.times[i-1])/(songSpeed>0 ? songSpeed : 1);
			gap = distance>1e-3 ? std::min(gap, distance) : gap;
		}
		int speed = SLOW;
		for (double limit : GAPS)
		{
			speed += gap<=limit;
		}
		const SongPattern pattern(beat.notes);
		const bool bUsed = beat.bUsed && pattern.getNotes().size()==beat.notes.size();
		const QString key = bUsed ? pattern.getKey() : QString();
		Sum& rSum = sums[{key, speed}];
		Row& rRow = rSum.row;
		const int missedCount = int(std::count(beat.missed.begin(), beat.missed.end(), true));
		++rRow.count;
		rRow.noteCount += int(beat.notes.size());
		rRow.missedCount += missedCount;
		rRow.squares += missedCount*missedCount;
		rRow.wrongPadCount += beat.wrongPadCount;
		rRow.offTimeCount += beat.offTimeCount;
		rSum.tempos += beat.tempo*songSpeed;
		rSum.barErrors[beat.bar] += missedCount;
		if (bUsed)
		{
			rRow.missedNotes.resize(pattern.getNotes().size(), 0);
			for (size_t i=0; i<beat.notes.size(); ++i)
			{
				if (beat.missed[i])
				{
					++rRow.missedNotes[size_t(std::find(pattern.getNotes().begin(), pattern.getNotes().end(), beat.notes[i])-pattern.getNotes().begin())];
				}
			}
		}
		if (key!=previousKey || beat.bar>previousBar+1)
		{
			++rRow.changeCount;
			rRow.changeMissedCount += missedCount;
		}
		previousKey = key;
		previousBar = beat.bar;
	}
	for (auto& rItem : sums)
	{
		Row& rRow = rItem.second.row;
		rRow.pattern = rItem.first.first;
		rRow.speed = rItem.first.second;
		rRow.tempo = rItem.second.tempos/rRow.count;
		const auto& errors = rItem.second.barErrors;
		rRow.bar = std::max_element(errors.begin(), errors.end(), [](const std::pair<const int, int>& a, const std::pair<const int, int>& b) {return a.second<b.second;})->first;
		result.rows.push_back(rRow);
	}
	for (const auto& confusion : confusions)
	{
		result.confusions.push_back({confusion.first.first, confusion.first.second, confusion.second});
	}
	return result;
}

SongBeats SongBeats::computeNotes(const SongChart& chart, SongChart::Mode mode, const SongChart::Track& track)
{
	SongPlay play;
	for (size_t i=0; i<track.chords.size(); ++i)
	{
		const SongChart::Chord& chord = track.chords[i];
		for (const SongChart::Note& note : chord.notes)
		{
			play.notes.push_back({int(i), note.pad, chord.time, chord.bFreeEnding ? SongPlay::FREE : SongPlay::RIGHT, 0});
		}
	}
	return compute(chart, mode, track, play, 1);
}

int SongBeats::getNoteCount() const
{
	int count = 0;
	for (const Row& row : rows)
	{
		count += row.noteCount;
	}
	return count;
}
