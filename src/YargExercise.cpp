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

#include "YargExercise.h"

#include "DrumSamples.h"
#include "OpusFile.h"
#include "Pad.h"
#include "PatternTraining.h"
#include "Score.h"
#include "SongChart.h"
#include "SongHistory.h"
#include "SongInfo.h"
#include "SongPassage.h"
#include "SongReport.h"
#include "SongScore.h"

#include <QtCore/QCoreApplication>
#include <QtCore/QCryptographicHash>
#include <QtCore/QDate>
#include <QtCore/QDir>
#include <QtCore/QFile>
#include <QtCore/QFileInfo>
#include <QtCore/QJsonArray>
#include <QtCore/QJsonDocument>
#include <QtCore/QRegularExpression>
#include <QtCore/QTemporaryDir>
#include <QtCore/QtEndian>

#include <algorithm>
#include <array>
#include <cmath>
#include <map>
#include <random>
#include <set>

const char* const YargExercise::RECIPE_FILE = "eprodrums-exercise.json";

std::function<bool(const QString&)> YargExercise::moveToTrash = [](const QString& path) {return QFile::moveToTrash(path);};

namespace
{
	using namespace YargExercise;

	typedef SongPassage::PatternBar PatternBar;

	const int BEAT = SongPattern::BEAT;
	const int UNIT = RESOLUTION/BEAT;		// Ticks in one unit of the patterns
	const int NOTE_LENGTH = RESOLUTION/16;	// In the file of the notes
	const int ROLL_STEP = RESOLUTION/4;		// Between two hits of a roll
	const double END_LENGTH = 1.5;			// Silence after the last bar, in s
	const int RECIPE_VERSION = 1;

	QString tr(const char* szText) {return QCoreApplication::translate("YargExercise", szText);}

	/// Same numbers on all the computers, unlike the distributions of the standard library
	class Random
	{
	public:
		explicit Random(unsigned int seed):_random(seed) {}
		int get(size_t count) {return int(_random()%count);}
		double getAround(double value, double range) {return value+range*(2*double(_random())/double(std::mt19937::max())-1);}

	private:
		std::mt19937 _random;
	};

	bool isHand(int drum) {return drum!=KICK && drum!=HI_HAT_PEDAL;}
	bool isTom(int drum) {return drum>=TOM_1 && drum<=TOM_3;}

	/// Drum of a pad of the four lanes
	int toDrum(int pad)
	{
		switch (pad)
		{
			case SongChart::KICK: return KICK;
			case SongChart::RED: return SNARE;
			case SongChart::YELLOW: return TOM_1;
			case SongChart::BLUE: return TOM_2;
			case SongChart::GREEN: return TOM_3;
			case SongChart::YELLOW_CYMBAL: return HI_HAT;
			case SongChart::BLUE_CYMBAL: return RIDE;
			default: return RIGHT_CRASH;
		}
	}

	/// Sorted, and never twice the same drum at the same time
	void finish(Bar& rBar)
	{
		std::stable_sort(rBar.notes.begin(), rBar.notes.end(), [](const Note& a, const Note& b) {return a.tick!=b.tick ? a.tick<b.tick : a.drum<b.drum;});
		rBar.notes.erase(std::unique(rBar.notes.begin(), rBar.notes.end(), [](const Note& a, const Note& b) {return a.tick==b.tick && a.drum==b.drum;}), rBar.notes.end());
		std::stable_sort(rBar.lanes.begin(), rBar.lanes.end(), [](const LaneNote& a, const LaneNote& b) {return a.tick!=b.tick ? a.tick<b.tick : a.pad<b.pad;});
		rBar.lanes.erase(std::unique(rBar.lanes.begin(), rBar.lanes.end(), [](const LaneNote& a, const LaneNote& b) {return a.tick==b.tick && a.pad==b.pad;}), rBar.lanes.end());
	}

	Bar toBar(const PatternBar& bar)
	{
		Bar result;
		for (const SongPassage::PatternNote& note : bar)
		{
			Note written;
			written.tick = note.position*UNIT;
			written.drum = toDrum(note.pad);
			result.notes.push_back(written);
		}
		finish(result);
		return result;
	}

	/// Eighth notes on a cymbal, two beats
	void addGroove(PatternBar& rBar, int beat, int cymbal, bool bEighthKick)
	{
		const int start = beat*BEAT;
		for (int i=0; i<4; ++i)
		{
			rBar.push_back({start+i*BEAT/2, cymbal, false});
		}
		rBar.push_back({start, SongChart::KICK, false});
		if (bEighthKick)
		{
			rBar.push_back({start+BEAT/2, SongChart::KICK, false});
		}
		rBar.push_back({start+BEAT, SongChart::RED, false});
	}

	typedef std::vector<int> Word; // Pads of the 4 sixteenth notes of a beat

	/// From the easiest ones: the pads that the user mixes up come first
	std::vector<Word> createWords(const std::vector<std::pair<int, int>>& confusions)
	{
		const int S = SongChart::RED;
		const int A = SongChart::YELLOW;
		const int B = SongChart::BLUE;
		const int C = SongChart::GREEN;
		std::vector<Word> words;
		for (const auto& confusion : confusions)
		{
			const int a = confusion.first;
			const int b = confusion.second;
			const auto isDrum = [](int pad) {return pad==SongChart::RED || SongPattern::isTom(pad);};
			if (isDrum(a) && isDrum(b) && a!=b)
			{
				words.insert(words.end(), {{a, a, b, b}, {b, b, a, a}, {a, b, a, b}});
				if (a!=S && b!=S)
				{
					words.insert(words.end(), {{S, a, S, b}, {S, S, b, a}});
				}
			}
		}
		words.insert(words.end(), {{S, S, A, A}, {A, A, B, B}, {B, B, C, C}, {S, A, S, A}, {S, S, B, B}, {S, A, B, C}, {A, B, A, B}, {S, B, S, C}, {C, B, A, S}, {S, S, C, C}});
		std::vector<Word> result;
		for (const Word& word : words)
		{
			if (std::find(result.begin(), result.end(), word)==result.end())
			{
				result.push_back(word);
			}
		}
		return result;
	}

	QString getDigest(const std::vector<Bar>& bars)
	{
		QByteArray text;
		for (const Bar& bar : bars)
		{
			text += QByteArray::number(bar.beatCount)+'/'+QByteArray::number(bar.beatUnit)+':';
			for (const Note& note : bar.notes)
			{
				text += QByteArray::number(note.tick)+'.'+QByteArray::number(note.drum)+'.'+QByteArray::number(note.force)+(note.bFlam ? "f" : "")+(note.bRoll ? "r" : "")+' ';
			}
			text += '|';
		}
		return QString::fromLatin1(QCryptographicHash::hash(text, QCryptographicHash::Sha1).toHex().left(16));
	}

	/// Drum of a note of a track read in a song
	int toDrum(const SongChart::Note& note, bool bElite)
	{
		if (bElite)
		{
			switch (note.pad)
			{
				case SongChart::ELITE_KICK: return KICK;
				case SongChart::ELITE_SNARE: return SNARE;
				case SongChart::ELITE_HI_HAT: return note.bOpen ? OPEN_HI_HAT : HI_HAT;
				case SongChart::ELITE_LEFT_CRASH: return LEFT_CRASH;
				case SongChart::ELITE_TOM_1: return TOM_1;
				case SongChart::ELITE_TOM_2: return TOM_2;
				case SongChart::ELITE_TOM_3: return TOM_3;
				case SongChart::ELITE_RIDE: return RIDE;
				case SongChart::ELITE_RIGHT_CRASH: return RIGHT_CRASH;
				default: return HI_HAT_PEDAL;
			}
		}
		switch (note.cymbal)
		{
			case SongChart::CYMBAL_HI_HAT: return note.bOpen ? OPEN_HI_HAT : HI_HAT;
			case SongChart::CYMBAL_RIDE: return RIDE;
			case SongChart::CYMBAL_LEFT_CRASH: return LEFT_CRASH;
			case SongChart::CYMBAL_RIGHT_CRASH: return RIGHT_CRASH;
			default: return toDrum(note.pad);
		}
	}

	int toForce(bool bAccent, bool bGhost) {return bAccent ? ACCENT : bGhost ? GHOST : NORMAL;}

	/// Drum of a pad of the drum kit, -1 if YARG has nothing for it
	int toDrum(int padType, Score::HiHat hiHat)
	{
		switch (padType)
		{
			case Pad::SNARE: return SNARE;
			case Pad::HIHAT: return hiHat==Score::HIHAT_OPEN || hiHat==Score::HIHAT_HALF_OPEN ? OPEN_HI_HAT : HI_HAT;
			case Pad::OPEN_HIHAT:
			case Pad::SIZZLE_HIHAT: return OPEN_HI_HAT;
			case Pad::HIHAT_PEDAL: return HI_HAT_PEDAL;
			case Pad::TOM1: return TOM_1;
			case Pad::TOM2: return TOM_2;
			case Pad::TOM3: return TOM_3;
			case Pad::LEFT_CHAMELEON_CRASH:
			case Pad::LEFT_CRASH: return LEFT_CRASH;
			case Pad::RIGHT_CRASH:
			case Pad::RIGHT_CHAMELEON_CRASH: return RIGHT_CRASH;
			case Pad::RIDE: return RIDE;
			case Pad::BASS_DRUM: return KICK;
			default: return -1;
		}
	}

	QString getPadsText(int first, int second) {return tr("%1 and %2").arg(SongPattern::getPadName(first).toLower(), SongPattern::getPadName(second).toLower());}
}

int YargExercise::Part::getNoteCount() const
{
	int count = 0;
	for (const Bar& bar : bars)
	{
		count += int(bar.notes.size());
	}
	return count;
}

QString YargExercise::Part::getKindText(int kind)
{
	switch (kind)
	{
		case PATTERN: return tr("Written by eProDrums around your pattern");
		case SONG: return tr("The real bars of the song");
		case FILL: return tr("Invented by eProDrums, not from a song");
		default: return tr("From your list of exercises");
	}
}

bool YargExercise::check(Recipe& rRecipe)
{
	const Recipe before = rRecipe;
	const auto limit = [](int value, int min, int max) {return std::max(min, std::min(max, value));};
	rRecipe.title = rRecipe.title.simplified().left(80);
	rRecipe.tempo = limit(rRecipe.tempo, MIN_TEMPO, MAX_TEMPO);
	rRecipe.link = limit(rRecipe.link, 0, LINK_TYPES-1);
	rRecipe.linkBars = rRecipe.linkBars>=4 ? 4 : rRecipe.linkBars>=2 ? 2 : 1;
	rRecipe.repeatCount = limit(rRecipe.repeatCount, 1, MAX_REPEATS);
	rRecipe.randomCount = limit(rRecipe.randomCount, 0, MAX_RANDOM);
	rRecipe.tempoStep = limit(rRecipe.tempoStep, 0, MAX_TEMPO_STEP);
	rRecipe.parts.erase(std::remove_if(rRecipe.parts.begin(), rRecipe.parts.end(), [](const Part& part) {return part.getNoteCount()==0;}), rRecipe.parts.end());
	if (rRecipe.parts.size()>size_t(MAX_PARTS))
	{
		rRecipe.parts.resize(size_t(MAX_PARTS));
	}
	bool bChanged = before.title!=rRecipe.title || before.tempo!=rRecipe.tempo || before.link!=rRecipe.link || before.linkBars!=rRecipe.linkBars || before.repeatCount!=rRecipe.repeatCount
		|| before.randomCount!=rRecipe.randomCount || before.tempoStep!=rRecipe.tempoStep || before.parts.size()!=rRecipe.parts.size();
	for (Part& rPart : rRecipe.parts)
	{
		const int count = limit(rPart.repeatCount, 1, MAX_REPEATS);
		bChanged = bChanged || count!=rPart.repeatCount;
		rPart.repeatCount = count;
	}
	return bChanged;
}

YargExercise::Part YargExercise::createPatternPart(const SongPattern& pattern, int note)
{
	Part part;
	part.kind = Part::PATTERN;
	part.key = "pattern:"+pattern.getKey();
	part.name = tr("%1, in a groove").arg(pattern.getName(note));
	PatternTraining::Bars bars = PatternTraining::createGroove(pattern);
	if (pattern.isFill())
	{
		const PatternTraining::Bars& reading = PatternTraining::createReading(pattern);
		bars.insert(bars.end(), reading.begin(), reading.end());
	}
	for (const PatternBar& bar : bars)
	{
		part.bars.push_back(toBar(bar));
	}
	return part;
}

YargExercise::Part YargExercise::createCymbalPart(int firstPad, int secondPad)
{
	Part part;
	part.kind = Part::PATTERN;
	part.key = QString("cymbals:%1:%2").arg(firstPad).arg(secondPad);
	part.name = tr("%1 or %2").arg(SongPattern::getPadName(firstPad), SongPattern::getPadName(secondPad).toLower());
	part.detail = tr("Written by eProDrums: %1, that you mix up. The hand moves from one to the other.").arg(getPadsText(firstPad, secondPad));
	const int BAR_COUNT = 8;
	for (int i=0; i<BAR_COUNT; ++i)
	{
		const bool bFast = i>=BAR_COUNT/2;
		PatternBar bar;
		addGroove(bar, 0, bFast || i%2==0 ? firstPad : secondPad, false);
		addGroove(bar, 2, bFast ? secondPad : i%2==0 ? firstPad : secondPad, true);
		part.bars.push_back(toBar(bar));
	}
	return part;
}

std::vector<YargExercise::Part> YargExercise::createFills(const std::vector<std::pair<int, int>>& confusions, int count, unsigned int seed)
{
	// The last ones use more pads
	std::vector<Part> parts;
	Random random(seed);
	const std::vector<Word>& words = createWords(confusions);
	std::set<std::pair<int, int>> used;
	const int fillCount = std::min(count, MAX_FILLS);
	for (int fill=0; fill<fillCount; ++fill)
	{
		std::pair<int, int> choice;
		do
		{
			const size_t wordCount = std::min(words.size(), size_t(4+fill));
			choice = {random.get(wordCount), random.get(wordCount)};
		}
		while (!used.insert(choice).second);
		PatternBar groove;
		addGroove(groove, 0, SongChart::YELLOW_CYMBAL, false);
		addGroove(groove, 2, SongChart::YELLOW_CYMBAL, true);
		PatternBar bar;
		addGroove(bar, 0, SongChart::YELLOW_CYMBAL, false);
		std::set<int> pads;
		for (int j=0; j<8; ++j)
		{
			const Word& word = words[size_t(j<4 ? choice.first : choice.second)];
			bar.push_back({2*BEAT+j*BEAT/4, word[size_t(j%4)], false});
			pads.insert(word[size_t(j%4)]);
		}
		Part part;
		part.kind = Part::FILL;
		part.name = tr("Fill %1").arg(fill+1);
		part.bars = {toBar(groove), toBar(bar)};
		part.repeatCount = 3;
		part.key = "fill:"+getDigest(part.bars);
		part.detail = Part::getKindText(Part::FILL)+".";
		for (const auto& confusion : confusions)
		{
			if (pads.count(confusion.first) && pads.count(confusion.second))
			{
				part.detail = tr("Invented by eProDrums, not from a song. With %1, that you mix up.").arg(getPadsText(confusion.first, confusion.second));
				break;
			}
		}
		parts.push_back(part);
	}
	return parts;
}

bool YargExercise::createSongPart(const QString& path, const QString& songName, int difficulty, int firstBar, int barCount, Part& rPart, QString* pError)
{
	const auto fail = [pError](const QString& error)
	{
		if (pError)
		{
			*pError = error;
		}
		return false;
	};
	SongChart chart;
	QString error;
	if (path.isEmpty() || !SongChart::read(path, chart, &error))
	{
		return fail(path.isEmpty() ? tr("The song \"%1\" is not found on this computer.").arg(songName) : error);
	}
	const SongChart::Track& lanes = chart.getTrack(SongChart::PRO, difficulty);
	const SongChart::Track& score = chart.getScoreTrack(SongChart::PRO, difficulty);
	if (lanes.chords.empty() || lanes.bFiveLanes || firstBar<0 || barCount<1)
	{
		return fail(tr("The song \"%1\" has no drums for the four lanes in this difficulty.").arg(songName));
	}
	const double scale = double(RESOLUTION)/chart.getResolution();
	rPart = Part();
	rPart.kind = Part::SONG;
	for (int i=0; i<barCount; ++i)
	{
		const SongChart::Measure& measure = chart.getMeasureAt(firstBar+i);
		Bar bar;
		bar.beatCount = measure.beatCount;
		bar.beatUnit = measure.beatUnit;
		bar.bLanes = true;
		if (measure.end<=measure.start || std::lround((measure.end-measure.start)*scale)!=bar.getLength())
		{
			return fail(tr("These bars of \"%1\" do not have a usual length: they can not be written.").arg(songName));
		}
		const auto getTick = [&](quint32 tick) {return std::min(bar.getLength()-1, int(std::lround((tick-measure.start)*scale)));};
		for (const SongChart::Chord& chord : lanes.chords)
		{
			if (chord.tick>=measure.start && chord.tick<measure.end)
			{
				for (const SongChart::Note& note : chord.notes)
				{
					LaneNote written;
					written.tick = getTick(chord.tick);
					written.pad = note.pad;
					written.force = toForce(note.bAccent, note.bGhost);
					written.bRoll = note.isLane();
					bar.lanes.push_back(written);
				}
			}
		}
		for (const SongChart::Chord& chord : score.chords)
		{
			if (chord.tick>=measure.start && chord.tick<measure.end)
			{
				// The second pad of a flam is not a drum, but its accent is the one of the flam
				const bool bSecondAccent = std::any_of(chord.notes.begin(), chord.notes.end(), [](const SongChart::Note& note) {return note.bSecondHand && note.bAccent;});
				for (const SongChart::Note& note : chord.notes)
				{
					if (note.bSecondHand)
					{
						continue;
					}
					Note written;
					written.tick = getTick(chord.tick);
					written.drum = toDrum(note, score.bElite);
					written.force = toForce(note.bAccent || (note.bFlam && bSecondAccent), note.bGhost);
					written.bFlam = (note.bFlam || note.bFlatFlam) && isHand(written.drum);
					written.bRoll = note.bTremolo;
					bar.notes.push_back(written);
				}
			}
		}
		finish(bar);
		rPart.bars.push_back(bar);
	}
	if (rPart.getNoteCount()==0 || std::all_of(rPart.bars.begin(), rPart.bars.end(), [](const Bar& bar) {return bar.lanes.empty();}))
	{
		return fail(tr("There is no note in these bars of \"%1\".").arg(songName));
	}
	rPart.tempo = chart.getTempo(chart.getMeasureAt(firstBar).start);
	rPart.name = barCount==1 ? tr("%1, bar %2").arg(songName).arg(firstBar+1)
		: barCount==2 ? tr("%1, bars %2 and %3").arg(songName).arg(firstBar+1).arg(firstBar+2)
		: tr("%1, bars %2 to %3").arg(songName).arg(firstBar+1).arg(firstBar+barCount);
	rPart.key = QString("song:%1:%2:%3").arg(songName).arg(firstBar).arg(barCount);
	rPart.detail = Part::getKindText(Part::SONG)+".";
	return true;
}

bool YargExercise::createScorePart(const Score& score, const QString& name, Part& rPart)
{
	rPart = Part();
	rPart.kind = Part::EXERCISE;
	rPart.name = name;
	rPart.tempo = score.getTempo();
	const double WHOLE = 4*RESOLUTION;
	const double EPSILON = 1e-6;
	std::vector<int> starts; // Of each bar, in ticks
	int length = 0;
	for (const Score::Measure& measure : score.getMeasures())
	{
		Bar bar;
		bar.beatCount = measure.beatCount;
		bar.beatUnit = measure.beatUnit;
		const bool bUnit = bar.beatUnit==1 || bar.beatUnit==2 || bar.beatUnit==4 || bar.beatUnit==8 || bar.beatUnit==16 || bar.beatUnit==32;
		if (bar.beatCount<1 || bar.beatCount>64 || !bUnit || std::abs(measure.length*WHOLE-bar.getLength())>1)
		{
			return false;
		}
		starts.push_back(length);
		length += bar.getLength();
		rPart.bars.push_back(bar);
	}
	if (rPart.bars.empty())
	{
		return false;
	}
	const double origin = score.getMeasures().front().begin;
	const auto add = [&](int tick, const Note& note)
	{
		if (tick<0 || tick>=length)
		{
			return;
		}
		const size_t bar = size_t(std::upper_bound(starts.begin(), starts.end(), tick)-starts.begin())-1;
		Note written = note;
		written.tick = tick-starts[bar];
		rPart.bars[bar].notes.push_back(written);
	};

	// All the notes at the same time: the small note of a flam is just before them
	const std::vector<Score::Note>& notes = score.getNotes();
	std::vector<int> graces;
	for (size_t first=0; first<notes.size();)
	{
		if (notes[first].bGrace)
		{
			const int drum = toDrum(notes[first].padType, notes[first].hiHat);
			if (drum>=0)
			{
				graces.push_back(drum);
			}
			++first;
			continue;
		}
		size_t end = first;
		std::vector<Note> chord;
		for (; end<notes.size() && !notes[end].bGrace && std::abs(notes[end].moment-notes[first].moment)<EPSILON; ++end)
		{
			const Score::Note& read = notes[end];
			Note note;
			note.drum = toDrum(read.padType, read.hiHat);
			note.force = read.force==Score::FORCE_ACCENT ? ACCENT : read.force==Score::FORCE_GHOST ? GHOST : NORMAL;
			if (note.drum<0)
			{
				continue;
			}
			if (read.roll>0)
			{
				// The user chooses the number of hits on a score: here they are sixteenth notes
				const int start = int(std::lround((read.moment-origin)*WHOLE));
				const int count = std::max(1, int(std::lround(read.roll*WHOLE))/ROLL_STEP);
				for (int i=0; i<count; ++i)
				{
					Note hit = note;
					hit.force = i==0 ? note.force : int(NORMAL);
					hit.bRoll = count>1;
					add(start+i*ROLL_STEP, hit);
				}
				continue;
			}
			chord.push_back(note);
		}
		for (int grace : graces)
		{
			auto it = std::find_if(chord.begin(), chord.end(), [grace](const Note& note) {return note.drum==grace;});
			it = it!=chord.end() ? it : std::find_if(chord.begin(), chord.end(), [](const Note& note) {return isHand(note.drum);});
			if (it!=chord.end())
			{
				it->bFlam = true;
			}
		}
		graces.clear();
		for (const Note& note : chord)
		{
			add(int(std::lround((notes[first].moment-origin)*WHOLE)), note);
		}
		first = end;
	}
	for (Bar& rBar : rPart.bars)
	{
		finish(rBar);
	}
	rPart.key = "exercise:"+getDigest(rPart.bars);
	return rPart.getNoteCount()>0;
}

void YargExercise::Changes::add(const Changes& other)
{
	openHiHats += other.openHiHats;
	keptHiHats += other.keptHiHats;
	flams += other.flams;
	pedals += other.pedals;
	removed += other.removed;
}

QStringList YargExercise::Changes::getTexts() const
{
	QStringList texts;
	const auto add = [&texts](int count, const QString& one, const QString& several)
	{
		if (count>0)
		{
			texts << (count==1 ? one : several.arg(count));
		}
	};
	add(openHiHats, tr("1 open hi-hat goes to the blue cymbal, as in the songs."), tr("%1 open hi-hats go to the blue cymbal, as in the songs."));
	add(keptHiHats, tr("1 open hi-hat stays on the yellow cymbal: the blue one is the ride in this part."), tr("%1 open hi-hats stay on the yellow cymbal: the blue one is the ride in this part."));
	add(flams, tr("1 flam is written on two pads."), tr("%1 flams are written on two pads."));
	add(pedals, tr("1 note of the hi-hat pedal has no lane: it is only in the Elite Drums."), tr("%1 notes of the hi-hat pedal have no lane: they are only in the Elite Drums."));
	add(removed, tr("1 note is left out: two notes can not have the same color at the same time."), tr("%1 notes are left out: two notes can not have the same color at the same time."));
	return texts;
}

std::vector<YargExercise::LaneNotes> YargExercise::toLanes(const Part& part, Changes* pChanges)
{
	Changes changes;
	bool bRide = false;
	for (const Bar& bar : part.bars)
	{
		bRide = bRide || std::any_of(bar.notes.begin(), bar.notes.end(), [](const Note& note) {return note.drum==RIDE;});
	}
	std::vector<LaneNotes> result;
	for (const Bar& bar : part.bars)
	{
		if (bar.bLanes)
		{
			result.push_back(bar.lanes);
			continue;
		}
		LaneNotes lanes;
		for (size_t first=0; first<bar.notes.size();)
		{
			size_t end = first;
			while (end<bar.notes.size() && bar.notes[end].tick==bar.notes[first].tick)
			{
				++end;
			}
			LaneNotes chord;
			bool bColors[3] = {false, false, false}; // Yellow, blue and green: a tom and a cymbal can not have the same one
			const auto has = [&chord](int pad) {return std::any_of(chord.begin(), chord.end(), [pad](const LaneNote& note) {return note.pad==pad;});};
			const auto add = [&](const Note& note, int pad)
			{
				const int color = pad>=SongChart::YELLOW_CYMBAL ? pad-SongChart::YELLOW_CYMBAL : pad>=SongChart::YELLOW ? pad-SongChart::YELLOW : -1;
				if (has(pad) || (color>=0 && bColors[color]))
				{
					return false;
				}
				if (color>=0)
				{
					bColors[color] = true;
				}
				LaneNote written;
				written.tick = note.tick;
				written.pad = pad;
				written.force = note.force;
				written.bRoll = note.bRoll;
				chord.push_back(written);
				return true;
			};
			const auto count = [&](int drum) {return std::count_if(bar.notes.begin()+first, bar.notes.begin()+end, [drum](const Note& note) {return note.drum==drum;});};

			// The drums first, then the cymbals, then the second pad of the flams where a color is free
			for (size_t i=first; i<end; ++i)
			{
				const Note& note = bar.notes[i];
				const int pad = note.drum==KICK ? int(SongChart::KICK) : note.drum==SNARE ? int(SongChart::RED) : isTom(note.drum) ? SongChart::YELLOW+note.drum-TOM_1 : -1;
				if (pad>=0 && !add(note, pad))
				{
					++changes.removed;
				}
			}
			const bool bTwoCrashes = count(LEFT_CRASH)>0 && count(RIGHT_CRASH)>0;
			for (size_t i=first; i<end; ++i)
			{
				const Note& note = bar.notes[i];
				bool bAdded = true;
				switch (note.drum)
				{
					case RIGHT_CRASH: bAdded = add(note, SongChart::GREEN_CYMBAL); break;
					case LEFT_CRASH: bAdded = add(note, bTwoCrashes ? SongChart::YELLOW_CYMBAL : SongChart::GREEN_CYMBAL); break;
					case RIDE: bAdded = add(note, SongChart::BLUE_CYMBAL); break;
					default: break;
				}
				changes.removed += bAdded ? 0 : 1;
			}
			for (size_t i=first; i<end; ++i)
			{
				const Note& note = bar.notes[i];
				if (note.drum==HI_HAT)
				{
					changes.removed += add(note, SongChart::YELLOW_CYMBAL) ? 0 : 1;
				}
				else if (note.drum==OPEN_HI_HAT)
				{
					if (!bRide && add(note, SongChart::BLUE_CYMBAL))
					{
						++changes.openHiHats;
					}
					else if (add(note, SongChart::YELLOW_CYMBAL))
					{
						++changes.keptHiHats;
					}
					else
					{
						++changes.removed;
					}
				}
				else if (note.drum==HI_HAT_PEDAL)
				{
					++changes.pedals;
				}
			}
			for (size_t i=first; i<end; ++i)
			{
				const Note& note = bar.notes[i];
				if (note.bFlam && !note.bRoll && (note.drum==SNARE || isTom(note.drum)))
				{
					const int pad = note.drum==SNARE ? int(SongChart::YELLOW) : note.drum==TOM_3 ? int(SongChart::BLUE) : SongChart::YELLOW+note.drum-TOM_1+1;
					if (has(note.drum==SNARE ? int(SongChart::RED) : SongChart::YELLOW+note.drum-TOM_1) && add(note, pad))
					{
						++changes.flams;
					}
				}
			}
			lanes.insert(lanes.end(), chord.begin(), chord.end());
			first = end;
		}
		std::stable_sort(lanes.begin(), lanes.end(), [](const LaneNote& a, const LaneNote& b) {return a.tick!=b.tick ? a.tick<b.tick : a.pad<b.pad;});
		result.push_back(lanes);
	}
	if (pChanges)
	{
		*pChanges = changes;
	}
	return result;
}

namespace
{
	Bar createEmptyBar(const Bar& like)
	{
		Bar bar;
		bar.beatCount = like.beatCount;
		bar.beatUnit = like.beatUnit;
		return bar;
	}

	/// Eighth notes on the hi-hat, the bass drum on the first beat and in the middle of a bar of four beats, the snare on the other beats
	Bar createGrooveBar(const Bar& like, bool bCrash)
	{
		Bar bar = createEmptyBar(like);
		const auto add = [&bar](int tick, int drum)
		{
			Note note;
			note.tick = tick;
			note.drum = drum;
			bar.notes.push_back(note);
		};
		const int length = bar.getLength();
		for (int tick=0; tick<length; tick += RESOLUTION/2)
		{
			add(tick, bCrash && tick==0 ? int(RIGHT_CRASH) : int(HI_HAT));
		}
		for (int tick=0; tick<length; tick += RESOLUTION)
		{
			add(tick, tick==0 || (length==4*RESOLUTION && tick==2*RESOLUTION) ? int(KICK) : int(SNARE));
		}
		finish(bar);
		return bar;
	}

	double toSeconds(int ticks, int tempo) {return ticks*60./(double(tempo)*RESOLUTION);}

	/// @param bContent false to only know the length: the bars have no note
	Layout build(const Recipe& recipe, bool bContent)
	{
		Layout layout;
		if (recipe.parts.empty())
		{
			return layout;
		}
		const int tempo = std::max(MIN_TEMPO, std::min(MAX_TEMPO, recipe.tempo));
		std::vector<std::vector<LaneNotes>> lanes;
		if (bContent)
		{
			for (const Part& part : recipe.parts)
			{
				lanes.push_back(toLanes(part));
			}
		}
		int tick = 0;
		double time = 0;
		const auto add = [&](int type, int part, int repeat, bool bRandom, int segmentTempo, const std::vector<Bar>& bars, const std::vector<LaneNotes>& barLanes)
		{
			Segment segment;
			segment.type = type;
			segment.part = part;
			segment.repeat = repeat;
			segment.bRandom = bRandom;
			segment.tempo = segmentTempo;
			segment.firstBar = layout.barCount;
			segment.startTick = tick;
			segment.startTime = time;
			for (const Bar& bar : bars)
			{
				segment.bars.push_back(bContent ? bar : createEmptyBar(bar));
			}
			segment.lanes = barLanes;
			segment.lanes.resize(segment.bars.size());
			tick += segment.getTickCount();
			time += segment.getLength();
			layout.barCount += int(bars.size());
			if (type==Segment::PLAY)
			{
				layout.playedBarCount += int(bars.size());
			}
			for (const LaneNotes& notes : segment.lanes)
			{
				layout.noteCount += segment.isPlayed() ? int(notes.size()) : 0;
			}
			layout.segments.push_back(segment);
		};
		const auto addLink = [&](int index, bool bFirst)
		{
			// There is always something before the first part, and a groove can not begin the exercise
			int type = recipe.link;
			int count = std::max(1, recipe.linkBars);
			if (type==LINK_NOTHING)
			{
				if (!bFirst)
				{
					return;
				}
				type = LINK_SILENCE;
				count = 1;
			}
			type = bFirst && type==LINK_GROOVE ? int(LINK_COUNT) : type;
			const Bar& like = recipe.parts[size_t(index)].bars.front();
			Part link;
			for (int i=0; i<count; ++i)
			{
				link.bars.push_back(type==LINK_GROOVE ? createGrooveBar(like, i==0) : createEmptyBar(like));
			}
			add(type==LINK_GROOVE ? Segment::GROOVE : type==LINK_COUNT ? Segment::COUNT : Segment::SILENCE, index, 0, false, tempo, link.bars,
				type==LINK_GROOVE && bContent ? toLanes(link) : std::vector<LaneNotes>());
		};
		bool bFirst = true;
		const auto addPart = [&](int index, bool bRandom, bool bListen)
		{
			const Part& part = recipe.parts[size_t(index)];
			const std::vector<LaneNotes>& partLanes = bContent ? lanes[size_t(index)] : std::vector<LaneNotes>();
			addLink(index, bFirst);
			bFirst = false;
			if (bListen)
			{
				add(Segment::LISTEN, index, 0, false, tempo, part.bars, std::vector<LaneNotes>());
				addLink(index, false);
			}
			const int count = bRandom ? 1 : std::max(1, part.repeatCount);
			for (int repeat=0; repeat<count; ++repeat)
			{
				add(Segment::PLAY, index, repeat, bRandom, std::min(MAX_TEMPO, tempo+repeat*recipe.tempoStep), part.bars, partLanes);
			}
		};
		const int partCount = int(recipe.parts.size());
		for (int pass=0; pass<std::max(1, recipe.repeatCount); ++pass)
		{
			for (int i=0; i<partCount; ++i)
			{
				addPart(i, false, recipe.bListen && pass==0);
			}
		}

		// Each part once, in an order which is not the one of the previous time
		Random random(recipe.seed);
		std::vector<int> previous;
		for (int i=0; i<partCount; ++i)
		{
			previous.push_back(i);
		}
		for (int turn=0; turn<recipe.randomCount; ++turn)
		{
			std::vector<int> order = previous;
			for (int attempt=0; attempt<16 && (attempt==0 || (partCount>1 && order==previous)); ++attempt)
			{
				for (size_t i=order.size(); i>1; --i)
				{
					std::swap(order[i-1], order[size_t(random.get(i))]);
				}
			}
			for (int index : order)
			{
				addPart(index, true, false);
			}
			previous = order;
		}
		layout.length = time;
		const int barCount = layout.barCount;
		add(Segment::END, -1, 0, false, tempo, {createEmptyBar(recipe.parts.back().bars.back())}, std::vector<LaneNotes>());
		layout.barCount = barCount;
		return layout;
	}

	class MidiTrack
	{
	public:
		explicit MidiTrack(const QByteArray& name) {addMeta(0, 0, 3, name);}

		/// @param order At the same time: the end of a note is before the next one
		void add(int tick, int order, const QByteArray& message) {_events.insert({{tick, order}, message});}

		void addMeta(int tick, int order, char type, const QByteArray& data) {add(tick, order, QByteArray("\xff", 1)+type+getLength(data.size())+data);}

		void addNote(int tick, int length, int note, int velocity=100)
		{
			add(tick, 1, QByteArray("\x90", 1)+char(note)+char(velocity));
			add(tick+length, 0, QByteArray("\x80", 1)+char(note)+char(0));
		}

		QByteArray getData() const
		{
			QByteArray data;
			int last = 0;
			for (const auto& event : _events)
			{
				data += getLength(event.first.first-last)+event.second;
				last = event.first.first;
			}
			data += QByteArray("\x00\xff\x2f\x00", 4);
			return "MTrk"+toBytes(quint32(data.size()))+data;
		}

		template<typename Value>
		static QByteArray toBytes(Value value)
		{
			const Value big = qToBigEndian(value);
			return QByteArray(reinterpret_cast<const char*>(&big), sizeof(big));
		}

	private:
		static QByteArray getLength(qsizetype value)
		{
			QByteArray data(1, char(value&127));
			for (value >>= 7; value>0; value >>= 7)
			{
				data.prepend(char(128|(value&127)));
			}
			return data;
		}

		std::multimap<std::pair<int, int>, QByteArray> _events;
	};

	int getVelocity(int force) {return force==ACCENT ? 127 : force==GHOST ? 1 : 100;}

	/// Index of a drum in the notes of the Elite Drums, the same one for its roll
	int getEliteIndex(int drum)
	{
		const int INDEXES[] = {2, 3, 6, 7, 8, 4, 4, 0, 9, 5, 10};
		return INDEXES[drum];
	}

	/// Hits of a roll: one lane for all the hits which follow each other
	class Rolls
	{
	public:
		void add(int tick, int lane) {_hits[lane].push_back(tick);}

		/// @return Start, end and lane
		std::vector<std::array<int, 3>> getLanes() const
		{
			std::vector<std::array<int, 3>> lanes;
			for (const auto& hits : _hits)
			{
				for (size_t first=0; first<hits.second.size();)
				{
					size_t last = first;
					while (last+1<hits.second.size() && hits.second[last+1]-hits.second[last]<=RESOLUTION)
					{
						++last;
					}
					if (last>first)
					{
						lanes.push_back({hits.second[first], hits.second[last]+NOTE_LENGTH, hits.first});
					}
					first = last+1;
				}
			}
			std::sort(lanes.begin(), lanes.end());
			return lanes;
		}

	private:
		std::map<int, std::vector<int>> _hits; ///< Sorted: the notes are added in the order of the exercise
	};

	QByteArray toText(QString name) {return name.replace('[', '(').replace(']', ')').simplified().toUtf8();}
}

int YargExercise::Segment::getTickCount() const
{
	int count = 0;
	for (const Bar& bar : bars)
	{
		count += bar.getLength();
	}
	return count;
}

double YargExercise::Segment::getLength() const {return toSeconds(getTickCount(), tempo);}

YargExercise::Layout YargExercise::createLayout(const Recipe& recipe) {return build(recipe, true);}

QString YargExercise::getLengthText(double seconds)
{
	const int total = int(std::lround(seconds));
	return total<60 ? tr("%1 s").arg(total) : tr("%1 min %2 s").arg(total/60).arg(total%60, 2, 10, QChar('0'));
}

QString YargExercise::getSummary(const Recipe& recipe, const Layout& layout)
{
	if (recipe.parts.empty())
	{
		return tr("This exercise is empty: add a part.");
	}
	QString text = recipe.parts.size()==1 ? tr("1 part") : tr("%1 parts").arg(recipe.parts.size());
	if (recipe.repeatCount>1)
	{
		text += tr(", played %1 times").arg(recipe.repeatCount);
	}
	if (recipe.randomCount>0)
	{
		text += recipe.randomCount==1 ? tr(", then 1 random part") : tr(", then %1 random parts").arg(recipe.randomCount);
	}
	return tr("This exercise: %1: %2 bars, about %3.").arg(text).arg(layout.barCount).arg(getLengthText(layout.length));
}

bool YargExercise::fit(Recipe& rRecipe, double seconds)
{
	Recipe recipe = rRecipe;
	for (Part& rPart : recipe.parts)
	{
		rPart.repeatCount = 1;
	}
	for (bool bAdded=true; bAdded;)
	{
		bAdded = false;
		for (Part& rPart : recipe.parts)
		{
			if (rPart.repeatCount<MAX_REPEATS)
			{
				++rPart.repeatCount;
				if (build(recipe, false).length<=seconds)
				{
					bAdded = true;
				}
				else
				{
					--rPart.repeatCount;
				}
			}
		}
	}
	bool bChanged = false;
	for (size_t i=0; i<recipe.parts.size(); ++i)
	{
		bChanged = bChanged || recipe.parts[i].repeatCount!=rRecipe.parts[i].repeatCount;
	}
	rRecipe = recipe;
	return bChanged;
}

QByteArray YargExercise::createMidi(const Recipe& recipe)
{
	const Layout& layout = createLayout(recipe);
	if (layout.segments.empty())
	{
		return QByteArray();
	}
	const Segment& last = layout.segments.back();
	const int end = last.startTick+last.getTickCount();

	MidiTrack tempoTrack("midi_export");
	MidiTrack beats("BEAT");
	MidiTrack events("EVENTS");
	MidiTrack drums("PART DRUMS");
	MidiTrack elite("PART ELITE_DRUMS");
	drums.addMeta(0, 1, 1, "[ENABLE_CHART_DYNAMICS]");

	const int SOLO = 103;
	const int ELITE_EXPERT = 72;
	const int ELITE_FLAM = ELITE_EXPERT+15;
	const int ELITE_LANE = 108;
	const int LANES[] = {96, 97, 98, 99, 100, 98, 99, 100}; // Colors of the lanes
	int tempo = 0;
	std::pair<int, int> signature(0, 0);
	bool bStarted = false;
	Rolls rolls;
	Rolls eliteRolls;
	for (size_t index=0; index<layout.segments.size(); ++index)
	{
		const Segment& segment = layout.segments[index];
		if (segment.tempo!=tempo)
		{
			tempo = segment.tempo;
			tempoTrack.addMeta(segment.startTick, 1, 0x51, MidiTrack::toBytes(quint32(std::lround(6e7/tempo))).mid(1));
		}
		if (!bStarted && segment.type!=Segment::SILENCE)
		{
			bStarted = true;
			events.addMeta(segment.startTick, 1, 1, "[music_start]");
		}
		if (segment.type==Segment::LISTEN || (segment.type==Segment::PLAY && segment.repeat==0))
		{
			const QString name = recipe.parts[size_t(segment.part)].name;
			events.addMeta(segment.startTick, 2, 1, "[section "+toText(segment.type==Segment::LISTEN ? tr("Listen: %1").arg(name) : name)+"]");
		}
		if (segment.type==Segment::PLAY && segment.repeat==0 && recipe.bSolos)
		{
			// All the repetitions of the part together
			size_t lastIndex = index;
			while (lastIndex+1<layout.segments.size() && layout.segments[lastIndex+1].type==Segment::PLAY && layout.segments[lastIndex+1].repeat>0)
			{
				++lastIndex;
			}
			const int length = layout.segments[lastIndex].startTick+layout.segments[lastIndex].getTickCount()-segment.startTick;
			drums.addNote(segment.startTick, length, SOLO);
			elite.addNote(segment.startTick, length, SOLO);
		}
		int start = segment.startTick;
		for (size_t i=0; i<segment.bars.size(); ++i)
		{
			const Bar& bar = segment.bars[i];
			if (signature!=std::make_pair(bar.beatCount, bar.beatUnit))
			{
				signature = {bar.beatCount, bar.beatUnit};
				int power = 0;
				while ((1<<power)<bar.beatUnit)
				{
					++power;
				}
				tempoTrack.addMeta(start, 0, 0x58, QByteArray(1, char(bar.beatCount))+char(power)+char(24)+char(8));
			}
			for (int beat=0; beat<bar.beatCount; ++beat)
			{
				beats.addNote(start+beat*bar.getBeatLength(), bar.getBeatLength()/4, beat==0 ? 12 : 13);
			}
			if (segment.isPlayed())
			{
				for (const LaneNote& note : segment.lanes[i])
				{
					drums.addNote(start+note.tick, NOTE_LENGTH, LANES[note.pad], getVelocity(note.force));
					if (SongPattern::isTom(note.pad))
					{
						drums.addNote(start+note.tick, NOTE_LENGTH, 110+note.pad-SongChart::YELLOW);
					}
					if (note.bRoll)
					{
						rolls.add(start+note.tick, note.pad);
					}
				}
				std::set<std::pair<int, int>> written;
				for (const Note& note : bar.notes)
				{
					// The hi-hat is open if nothing closes it: a note of the pedal which is not played does it
					const int eliteIndex = getEliteIndex(note.drum);
					if (!written.insert({note.tick, eliteIndex}).second)
					{
						continue;
					}
					elite.addNote(start+note.tick, NOTE_LENGTH, ELITE_EXPERT+eliteIndex, note.drum==HI_HAT_PEDAL ? 100 : getVelocity(note.force));
					if (note.drum==HI_HAT && std::none_of(bar.notes.begin(), bar.notes.end(), [&note](const Note& other) {return other.tick==note.tick && other.drum==HI_HAT_PEDAL;})
						&& written.insert({note.tick, getEliteIndex(HI_HAT_PEDAL)}).second)
					{
						elite.addNote(start+note.tick, NOTE_LENGTH, ELITE_EXPERT+getEliteIndex(HI_HAT_PEDAL), 1);
					}
					if (note.bFlam && !note.bRoll && isHand(note.drum) && written.insert({note.tick, -1}).second)
					{
						elite.addNote(start+note.tick, NOTE_LENGTH, ELITE_FLAM);
					}
					if (note.bRoll)
					{
						eliteRolls.add(start+note.tick, eliteIndex);
					}
				}
			}
			start += bar.getLength();
		}
	}

	// One pad: a roll. Two pads at the same time: the other kind of roll
	std::vector<std::array<int, 3>> merged;
	for (const std::array<int, 3>& lane : rolls.getLanes())
	{
		if (!merged.empty() && lane[0]<merged.back()[1])
		{
			merged.back()[1] = std::max(merged.back()[1], lane[1]);
			merged.back()[2] = 127;
		}
		else
		{
			merged.push_back({lane[0], lane[1], 126});
		}
	}
	for (const std::array<int, 3>& lane : merged)
	{
		drums.addNote(lane[0], lane[1]-lane[0], lane[2]);
	}
	for (const std::array<int, 3>& lane : eliteRolls.getLanes())
	{
		elite.addNote(lane[0], lane[1]-lane[0], ELITE_LANE+lane[2]);
	}
	events.addMeta(end-2, 1, 1, "[music_end]");
	events.addMeta(end, 1, 1, "[end]");

	const QByteArray tracks = tempoTrack.getData()+drums.getData()+elite.getData()+beats.getData()+events.getData();
	return "MThd"+MidiTrack::toBytes(quint32(6))+MidiTrack::toBytes(quint16(1))+MidiTrack::toBytes(quint16(5))+MidiTrack::toBytes(quint16(RESOLUTION))+tracks;
}

QJsonObject YargExercise::toJson(const Recipe& recipe)
{
	const char* const LINKS[] = {"count", "silence", "groove", "nothing"};
	const char* const KINDS[] = {"pattern", "song", "fill", "exercise"};
	QJsonArray parts;
	for (const Part& part : recipe.parts)
	{
		QJsonArray bars;
		for (const Bar& bar : part.bars)
		{
			QJsonArray notes;
			for (const Note& note : bar.notes)
			{
				notes << QJsonArray{note.tick, note.drum, note.force, (note.bFlam ? 1 : 0)+(note.bRoll ? 2 : 0)};
			}
			QJsonObject object{{"beats", bar.beatCount}, {"unit", bar.beatUnit}, {"notes", notes}};
			if (bar.bLanes)
			{
				QJsonArray lanes;
				for (const LaneNote& note : bar.lanes)
				{
					lanes << QJsonArray{note.tick, note.pad, note.force, note.bRoll ? 1 : 0};
				}
				object["lanes"] = lanes;
			}
			bars << object;
		}
		parts << QJsonObject{{"kind", KINDS[std::max(0, std::min(3, part.kind))]}, {"key", part.key}, {"name", part.name}, {"detail", part.detail}, {"repeat", part.repeatCount}, {"tempo", part.tempo},
			{"bars", bars}};
	}
	return {{"version", RECIPE_VERSION}, {"title", recipe.title}, {"tempo", recipe.tempo}, {"link", LINKS[std::max(0, std::min(LINK_TYPES-1, recipe.link))]}, {"link_bars", recipe.linkBars},
		{"repeat", recipe.repeatCount}, {"random", recipe.randomCount}, {"solos", recipe.bSolos}, {"tempo_step", recipe.tempoStep}, {"listen", recipe.bListen}, {"seed", qint64(recipe.seed)},
		{"parts", parts}};
}

bool YargExercise::fromJson(const QJsonObject& object, Recipe& rRecipe)
{
	const QStringList LINKS = {"count", "silence", "groove", "nothing"};
	const QStringList KINDS = {"pattern", "song", "fill", "exercise"};
	if (object["version"].toInt()>RECIPE_VERSION || !object["parts"].isArray())
	{
		return false;
	}
	Recipe recipe;
	recipe.title = object["title"].toString();
	recipe.tempo = object["tempo"].toInt(recipe.tempo);
	recipe.link = std::max(0, int(LINKS.indexOf(object["link"].toString("count"))));
	recipe.linkBars = object["link_bars"].toInt(1);
	recipe.repeatCount = object["repeat"].toInt(1);
	recipe.randomCount = object["random"].toInt(0);
	recipe.bSolos = object["solos"].toBool(true);
	recipe.tempoStep = object["tempo_step"].toInt(0);
	recipe.bListen = object["listen"].toBool(false);
	recipe.seed = static_cast<unsigned int>(object["seed"].toDouble(1));
	for (const QJsonValue& partValue : object["parts"].toArray())
	{
		const QJsonObject partObject = partValue.toObject();
		Part part;
		part.kind = std::max(0, int(KINDS.indexOf(partObject["kind"].toString())));
		part.key = partObject["key"].toString();
		part.name = partObject["name"].toString().simplified().left(120);
		part.detail = partObject["detail"].toString();
		part.repeatCount = partObject["repeat"].toInt(1);
		part.tempo = partObject["tempo"].toDouble();
		for (const QJsonValue& barValue : partObject["bars"].toArray())
		{
			const QJsonObject barObject = barValue.toObject();
			Bar bar;
			bar.beatCount = barObject["beats"].toInt(4);
			bar.beatUnit = barObject["unit"].toInt(4);
			const bool bUnit = bar.beatUnit==1 || bar.beatUnit==2 || bar.beatUnit==4 || bar.beatUnit==8 || bar.beatUnit==16 || bar.beatUnit==32;
			if (bar.beatCount<1 || bar.beatCount>64 || !bUnit)
			{
				return false;
			}
			for (const QJsonValue& noteValue : barObject["notes"].toArray())
			{
				const QJsonArray values = noteValue.toArray();
				Note note;
				note.tick = values.at(0).toInt(-1);
				note.drum = values.at(1).toInt(-1);
				note.force = values.at(2).toInt(NORMAL);
				note.bFlam = (values.at(3).toInt()&1)!=0;
				note.bRoll = (values.at(3).toInt()&2)!=0;
				if (note.tick<0 || note.tick>=bar.getLength() || note.drum<0 || note.drum>=DRUM_COUNT || note.force<GHOST || note.force>ACCENT)
				{
					return false;
				}
				bar.notes.push_back(note);
			}
			bar.bLanes = barObject["lanes"].isArray();
			for (const QJsonValue& noteValue : barObject["lanes"].toArray())
			{
				const QJsonArray values = noteValue.toArray();
				LaneNote note;
				note.tick = values.at(0).toInt(-1);
				note.pad = values.at(1).toInt(-1);
				note.force = values.at(2).toInt(NORMAL);
				note.bRoll = values.at(3).toInt()!=0;
				if (note.tick<0 || note.tick>=bar.getLength() || note.pad<0 || note.pad>=SongChart::PAD_COUNT || note.force<GHOST || note.force>ACCENT)
				{
					return false;
				}
				bar.lanes.push_back(note);
			}
			finish(bar);
			part.bars.push_back(bar);
		}
		if (part.name.isEmpty())
		{
			part.name = tr("Part %1").arg(recipe.parts.size()+1);
		}
		recipe.parts.push_back(part);
	}
	check(recipe);
	rRecipe = recipe;
	return true;
}

namespace
{
	/// One hit of the drummer who plays the exercise
	struct Hit
	{
		double	time;		///< In s
		int		pad;		///< Of its sound, see SongChart::Pad
		double	strength;	///< 0 to 1
		bool	bBacking;	///< Only heard: it is in the sound of the song, not in the one of the drums
	};

	/// 0 to 1: accents on the beats, never twice the same
	double getStrength(const Note& note, bool bBeat, Random& rRandom)
	{
		double strength = 0.78;
		switch (note.drum)
		{
			case KICK: strength = 0.82; break;
			case SNARE: strength = bBeat ? 0.9 : 0.72; break;
			case LEFT_CRASH:
			case RIGHT_CRASH: strength = 0.95; break;
			case RIDE: strength = 0.6; break;
			case HI_HAT: strength = bBeat ? 0.62 : 0.48; break;
			case OPEN_HI_HAT: strength = 0.85; break;
			case HI_HAT_PEDAL: strength = 0.3; break;
			default: strength = bBeat ? 0.84 : 0.72; break;
		}
		strength = note.force==ACCENT ? 0.96 : note.force==GHOST ? 0.28 : strength;
		return std::max(0.1, std::min(1., rRandom.getAround(strength, 0.04)));
	}

	int getSoundPad(int drum)
	{
		switch (drum)
		{
			case KICK: return SongChart::KICK;
			case SNARE: return SongChart::RED;
			case TOM_1: return SongChart::YELLOW;
			case TOM_2: return SongChart::BLUE;
			case TOM_3: return SongChart::GREEN;
			case RIDE: return SongChart::BLUE_CYMBAL;
			case LEFT_CRASH:
			case RIGHT_CRASH: return SongChart::GREEN_CYMBAL;
			default: return SongChart::YELLOW_CYMBAL;
		}
	}

	std::vector<Hit> getHits(const Layout& layout, Random& rRandom)
	{
		const double FLAM = 0.032; // Between the two hits, in s
		std::vector<Hit> hits;
		for (const Segment& segment : layout.segments)
		{
			if (!segment.isPlayed() && segment.type!=Segment::LISTEN)
			{
				continue;
			}
			int start = 0;
			for (const Bar& bar : segment.bars)
			{
				for (const Note& note : bar.notes)
				{
					const double time = segment.startTime+toSeconds(start+note.tick, segment.tempo);
					const double strength = getStrength(note, note.tick%bar.getBeatLength()==0, rRandom);
					const bool bBacking = segment.type==Segment::LISTEN;
					if (note.bFlam && !note.bRoll && isHand(note.drum))
					{
						hits.push_back({std::max(0., time-FLAM), getSoundPad(note.drum), 0.5*strength, bBacking});
					}
					hits.push_back({time, getSoundPad(note.drum), strength, bBacking});
				}
				start += bar.getLength();
			}
		}
		std::stable_sort(hits.begin(), hits.end(), [](const Hit& a, const Hit& b) {return a.time<b.time;});
		return hits;
	}

	struct PlayedHit
	{
		size_t						start;	///< In samples of one channel
		size_t						stop;	///< Another hit on the hi-hat stops it, 0 if nothing stops it
		int							pad;
		float						gain;
		bool						bBacking;
		const DrumSamples::Sound*	pSound;
	};

	/// The strength and the sound change each time
	std::vector<PlayedHit> play(const std::vector<Hit>& hits, const DrumSamples& samples)
	{
		const double ACCENT_LEVEL = 0.8;
		const double SOFT_LEVEL = 0.35;
		std::map<std::pair<int, int>, int> turns;
		std::vector<PlayedHit> played;
		size_t lastHiHat = hits.size();
		for (const Hit& hit : hits)
		{
			const DrumSamples::Strength level = hit.strength>ACCENT_LEVEL ? DrumSamples::ACCENT : hit.strength>SOFT_LEVEL ? DrumSamples::NORMAL : DrumSamples::SOFT;
			const size_t start = size_t(hit.time*OpusFile::RATE);
			if (hit.pad==SongChart::YELLOW_CYMBAL)
			{
				if (lastHiHat<played.size())
				{
					played[lastHiHat].stop = start;
				}
				lastHiHat = played.size();
			}
			const double gain = level==DrumSamples::ACCENT ? hit.strength : level==DrumSamples::NORMAL ? hit.strength/ACCENT_LEVEL : hit.strength/SOFT_LEVEL*0.6;
			played.push_back({start, 0, hit.pad, float(std::min(1., gain)), hit.bBacking, &samples.get(hit.pad, level, turns[{hit.pad, level}]++)});
		}
		return played;
	}

	/// @param pads Only these ones. @param backing 1 for the hits which are only heard, 0 for the other ones, -1 for all of them
	void mix(const std::vector<PlayedHit>& hits, const std::vector<int>& pads, int backing, std::vector<float>& rSound)
	{
		const size_t CHANNELS = OpusFile::CHANNELS;
		const size_t FADE = 400;
		const size_t frameCount = rSound.size()/CHANNELS;
		for (const PlayedHit& hit : hits)
		{
			if (std::find(pads.begin(), pads.end(), hit.pad)==pads.end() || (backing>=0 && hit.bBacking!=(backing==1)) || hit.start>=frameCount)
			{
				continue;
			}
			size_t count = std::min(hit.pSound->size()/CHANNELS, frameCount-hit.start);
			const bool bStopped = hit.stop>hit.start && hit.stop-hit.start+FADE<count;
			count = bStopped ? hit.stop-hit.start+FADE : count;
			for (size_t i=0; i<count; ++i)
			{
				const float gain = bStopped && count-i<FADE ? hit.gain*float(count-i)/FADE : hit.gain;
				for (size_t channel=0; channel<CHANNELS; ++channel)
				{
					rSound[(hit.start+i)*CHANNELS+channel] += gain*(*hit.pSound)[i*CHANNELS+channel];
				}
			}
		}
	}

	/// The volume goes down until the end
	void finishSound(std::vector<float>& rSound, float gain)
	{
		const size_t fade = size_t(OpusFile::RATE*OpusFile::CHANNELS/2);
		for (size_t i=0; i<rSound.size(); ++i)
		{
			const size_t left = rSound.size()-i;
			rSound[i] = std::max(-1.f, std::min(1.f, rSound[i]*gain*(left<fade ? float(left)/fade : 1.f)));
		}
	}

	/// A short sound: the metronome, or two sticks for the count
	void addClick(std::vector<float>& rSound, double time, double frequency, double volume, bool bSticks)
	{
		const double PI = 3.14159265358979323846;
		const int count = OpusFile::RATE*(bSticks ? 6 : 3)/100;
		const size_t start = size_t(time*OpusFile::RATE);
		for (int i=0; i<count; ++i)
		{
			const double t = double(i)/OpusFile::RATE;
			double value = std::sin(2*PI*frequency*t)*std::exp(-t/0.008);
			if (bSticks)
			{
				value = 0.6*std::sin(2*PI*frequency*t)*std::exp(-t/0.012)+0.4*std::sin(2*PI*2.76*frequency*t)*std::exp(-t/0.006);
			}
			for (int channel=0; channel<OpusFile::CHANNELS; ++channel)
			{
				const size_t index = (start+size_t(i))*OpusFile::CHANNELS+size_t(channel);
				if (index<rSound.size())
				{
					rSound[index] += float(volume*value);
				}
			}
		}
	}

	/// The metronome on each beat, and the sticks of the counts: louder
	void addBeats(std::vector<float>& rSound, const Layout& layout)
	{
		for (const Segment& segment : layout.segments)
		{
			if (segment.type==Segment::END)
			{
				continue;
			}
			int start = 0;
			for (const Bar& bar : segment.bars)
			{
				for (int beat=0; beat<bar.beatCount; ++beat)
				{
					const double time = segment.startTime+toSeconds(start+beat*bar.getBeatLength(), segment.tempo);
					addClick(rSound, time, beat==0 ? 1600 : 1100, 0.16, false);
					if (segment.type==Segment::COUNT)
					{
						addClick(rSound, time, beat==0 ? 2100 : 1800, 0.5, true);
					}
				}
				start += bar.getLength();
			}
		}
	}

	bool writeFile(const QString& path, const QByteArray& data)
	{
		QFile file(path);
		return !data.isEmpty() && file.open(QIODevice::WriteOnly|QIODevice::NewOnly) && file.write(data)==data.size() && file.flush();
	}

	QString toFolderName(const QString& title)
	{
		QString folder;
		for (const QChar c : title)
		{
			folder += c.isLetterOrNumber() || QString(" -_()'").contains(c) ? c : QChar('_');
		}
		return folder.trimmed();
	}

	bool isSamePath(const QString& first, const QString& second)
	{
		return !first.isEmpty() && !second.isEmpty() && QDir::cleanPath(QFileInfo(first).absoluteFilePath()).compare(QDir::cleanPath(QFileInfo(second).absoluteFilePath()), Qt::CaseInsensitive)==0;
	}
}

QString YargExercise::write(const Recipe& input, const DrumSamples& samples, const QString& sounds, const QString& directory, const QString& replaced, Result& rResult, const std::function<void(int)>& progress)
{
	const int BIT_RATE = 96000;
	rResult = Result();
	Recipe recipe = input;
	check(recipe);
	if (recipe.parts.empty())
	{
		return tr("There is nothing to play in this exercise: add a part.");
	}
	const Layout& layout = createLayout(recipe);
	if (layout.length>MAX_MINUTES*60)
	{
		return tr("This exercise is too long: %1. The longest ones last %2 minutes: play the parts less often.").arg(getLengthText(layout.length)).arg(int(MAX_MINUTES));
	}
	Info old;
	if (!replaced.isEmpty() && !read(replaced, old))
	{
		return tr("The exercise to replace is not found: %1").arg(QDir::toNativeSeparators(replaced));
	}

	// A new folder: nothing is replaced, but the exercise which is written again
	QString title = recipe.title.isEmpty() ? tr("Drum Exercise") : recipe.title;
	const QString folder = toFolderName(title);
	if (!QDir().mkpath(directory))
	{
		return tr("This folder can't be created: %1").arg(QDir::toNativeSeparators(directory));
	}
	const QDir parent(directory);
	QString name = folder;
	for (int i=2; parent.exists(name) && !isSamePath(parent.filePath(name), replaced); ++i)
	{
		name = QString("%1 %2").arg(folder).arg(i);
	}
	if (name!=folder)
	{
		title += name.mid(folder.size());
	}
	recipe.title = title;
	// Written beside its place: nobody sees an exercise which is not complete
	const QString finalPath = parent.filePath(name);
	QString workName;
	for (int i=1; workName.isEmpty() || parent.exists(workName); ++i)
	{
		workName = QString("%1.new%2").arg(name).arg(i);
	}
	if (!parent.mkdir(workName))
	{
		return tr("This folder can't be created: %1").arg(QDir::toNativeSeparators(parent.filePath(workName)));
	}
	QDir dir(parent.filePath(workName));
	const auto fail = [&](const QString& error)
	{
		dir.removeRecursively(); // It was created here
		return error;
	};
	const QString writeError = tr("The exercise can't be written in %1.").arg(QDir::toNativeSeparators(directory));

	rResult.title = title;
	rResult.noteCount = layout.noteCount;
	rResult.barCount = layout.barCount;
	rResult.length = layout.length+END_LENGTH;
	const QStringList ini = {"[song]", "name = "+title, "artist = eProDrums", "album = Exercises for YARG", "genre = Exercise", QString("year = %1").arg(QDate::currentDate().year()), QString("charter = ")+SongHistory::CHARTER,
		QString("song_length = %1").arg(qRound64(rResult.length*1000)), "preview_start_time = 0", "diff_drums = 2", "diff_drums_real = 2", "diff_elite_drums = 2", "pro_drums = True", QString()};
	const QJsonObject file{{"recipe", toJson(recipe)}, {"made", QDateTime::currentDateTime().toString(Qt::ISODate)}, {"sounds", sounds}, {"notes", rResult.noteCount}, {"bars", rResult.barCount},
		{"seconds", rResult.length}};
	if (!writeFile(dir.filePath("song.ini"), ini.join("\r\n").toUtf8()) || !writeFile(dir.filePath(RECIPE_FILE), QJsonDocument(file).toJson(QJsonDocument::Compact)))
	{
		return fail(writeError);
	}

	// Same volume for all the files: together they must not be too loud
	Random random(recipe.seed+1000);
	const std::vector<PlayedHit>& hits = play(getHits(layout, random), samples);
	struct SoundFile
	{
		QString				name;
		std::vector<int>	pads;
		int					backing;
	};
	const std::vector<SoundFile> files = {{"song", DrumSamples::getPads(), 1}, {"drums_1", {SongChart::KICK}, 0}, {"drums_2", {SongChart::RED}, 0}, {"drums_3", {SongChart::YELLOW, SongChart::BLUE, SongChart::GREEN}, 0},
		{"drums_4", {SongChart::YELLOW_CYMBAL, SongChart::BLUE_CYMBAL, SongChart::GREEN_CYMBAL}, 0}};
	std::vector<float> sound(size_t(rResult.length*OpusFile::RATE)*OpusFile::CHANNELS, 0.f);
	mix(hits, DrumSamples::getPads(), -1, sound);
	addBeats(sound, layout);
	float peak = 0;
	for (float value : sound)
	{
		peak = std::max(peak, std::abs(value));
	}
	const float gain = peak>0 ? std::min(0.8f, 0.95f/peak) : 1.f;
	int doneCount = 0;
	for (const SoundFile& soundFile : files)
	{
		if (progress)
		{
			progress(100*doneCount/int(files.size()));
		}
		std::fill(sound.begin(), sound.end(), 0.f);
		mix(hits, soundFile.pads, soundFile.backing, sound);
		if (soundFile.backing==1)
		{
			addBeats(sound, layout);
		}
		finishSound(sound, gain);
		if (!writeFile(dir.filePath(soundFile.name+".opus"), OpusFile::write(sound, BIT_RATE, QString("%1 (%2)").arg(title, soundFile.name))))
		{
			return fail(writeError);
		}
		++doneCount;
	}

	// The notes at the end: without them it is not a song for YARG, nor an exercise in the list
	const char* const WORK_NOTES = "notes.mid.new";
	if (!writeFile(dir.filePath(WORK_NOTES), createMidi(recipe)))
	{
		return fail(writeError);
	}

	// The previous one leaves when the new one is complete
	if (!replaced.isEmpty() && !moveToTrash(replaced) && !QDir(replaced).removeRecursively())
	{
		return fail(tr("The previous exercise can't be replaced: %1").arg(QDir::toNativeSeparators(replaced)));
	}

	// In its place first, then its notes: it is never seen in the work folder. Complete even if it stays there
	if (QDir().rename(dir.path(), finalPath))
	{
		dir.setPath(finalPath);
	}
	if (!QFile::rename(dir.filePath(WORK_NOTES), dir.filePath("notes.mid")))
	{
		return fail(writeError);
	}
	rResult.directory = dir.path();
	return QString();
}

std::vector<float> YargExercise::renderDemo(const DrumSamples& samples, int tempo)
{
	// A groove with the hi-hat and a crash, then the ride and a fill on all the toms
	Part part;
	part.bars.resize(2);
	const auto add = [&part](size_t bar, int tick, int drum, int force=NORMAL)
	{
		Note note;
		note.tick = tick;
		note.drum = drum;
		note.force = force;
		part.bars[bar].notes.push_back(note);
	};
	const int EIGHTH = RESOLUTION/2;
	for (int i=0; i<8; ++i)
	{
		add(0, i*EIGHTH, i==0 ? int(RIGHT_CRASH) : i==7 ? int(OPEN_HI_HAT) : int(HI_HAT));
	}
	const int FILL[] = {SNARE, SNARE, TOM_1, TOM_1, TOM_2, TOM_2, TOM_3, TOM_3};
	for (int i=0; i<4; ++i)
	{
		add(1, i*EIGHTH, RIDE);
	}
	for (int i=0; i<8; ++i)
	{
		add(1, 2*RESOLUTION+i*RESOLUTION/4, FILL[i], i==0 ? int(ACCENT) : int(NORMAL));
	}
	add(0, 0, KICK);
	add(0, 2*RESOLUTION, KICK);
	add(0, RESOLUTION, SNARE);
	add(0, 3*RESOLUTION, SNARE);
	add(1, 0, KICK);
	add(1, RESOLUTION, SNARE);
	add(1, 3*EIGHTH, SNARE, GHOST);
	Segment segment;
	segment.type = Segment::PLAY;
	segment.tempo = std::max(MIN_TEMPO, std::min(MAX_TEMPO, tempo));
	for (Bar& rBar : part.bars)
	{
		finish(rBar);
		segment.bars.push_back(rBar);
	}
	Bar last;
	Note crash;
	crash.drum = RIGHT_CRASH;
	Note kick;
	last.notes = {kick, crash};
	segment.bars.push_back(last);
	Layout layout;
	layout.segments.push_back(segment);
	Random random(7);
	const std::vector<PlayedHit>& hits = play(getHits(layout, random), samples);
	const double length = toSeconds(2*4*RESOLUTION, segment.tempo)+2.5;
	std::vector<float> sound(size_t(length*OpusFile::RATE)*OpusFile::CHANNELS, 0.f);
	mix(hits, DrumSamples::getPads(), -1, sound);
	float peak = 0;
	for (float value : sound)
	{
		peak = std::max(peak, std::abs(value));
	}
	finishSound(sound, peak>0 ? std::min(0.8f, 0.95f/peak) : 1.f);
	return sound;
}

bool YargExercise::read(const QString& directory, Info& rInfo)
{
	rInfo = Info();
	const QDir dir(directory);
	if (directory.isEmpty() || !dir.exists() || SongChart::findNotes(directory).isEmpty())
	{
		return false;
	}
	rInfo.directory = dir.path();
	QFile file(dir.filePath(RECIPE_FILE));
	const qint64 MAX_SIZE = 16*1024*1024;
	if (file.open(QIODevice::ReadOnly) && file.size()<MAX_SIZE)
	{
		const QJsonObject object = QJsonDocument::fromJson(file.readAll()).object();
		if (fromJson(object["recipe"].toObject(), rInfo.recipe))
		{
			rInfo.bRecipe = true;
			rInfo.title = rInfo.recipe.title;
			rInfo.date = QDateTime::fromString(object["made"].toString(), Qt::ISODate);
			rInfo.sounds = object["sounds"].toString();
			rInfo.noteCount = object["notes"].toInt();
			rInfo.barCount = object["bars"].toInt();
			rInfo.length = object["seconds"].toDouble();
		}
	}
	if (!rInfo.bRecipe)
	{
		// A song made by an older version
		const SongInfo& info = SongInfo::read(directory, false);
		if (info.charter!=SongHistory::CHARTER && info.artist!=SongHistory::CHARTER)
		{
			return false;
		}
		rInfo.title = info.title;
		QFile ini(dir.filePath("song.ini"));
		if (ini.open(QIODevice::ReadOnly))
		{
			for (const QByteArray& line : ini.readAll().split('\n'))
			{
				if (line.startsWith("song_length"))
				{
					rInfo.length = QString::fromLatin1(line).section('=', 1).trimmed().toDouble()/1000;
				}
			}
		}
	}
	if (!rInfo.date.isValid())
	{
		rInfo.date = QFileInfo(dir.filePath("song.ini")).lastModified();
	}
	if (rInfo.title.isEmpty())
	{
		rInfo.title = dir.dirName();
	}
	rInfo.checksum = SongChart::computeChecksum(directory);
	return true;
}

std::vector<YargExercise::Info> YargExercise::list(const QString& directory)
{
	// An exercise which is being written again is in a folder beside the one that it replaces
	static const QRegularExpression WORK_FOLDER("^(.+)\\.new\\d+$");
	std::vector<Info> infos;
	for (const QFileInfo& entry : QDir(directory).entryInfoList(QDir::Dirs|QDir::NoDotAndDotDot, QDir::Name))
	{
		const QRegularExpressionMatch match = WORK_FOLDER.match(entry.fileName());
		if (match.hasMatch() && QDir(directory).exists(match.captured(1)))
		{
			continue;
		}
		Info info;
		if (read(entry.filePath(), info))
		{
			infos.push_back(info);
		}
	}
	std::stable_sort(infos.begin(), infos.end(), [](const Info& a, const Info& b) {return a.date>b.date;});
	return infos;
}

QString YargExercise::remove(const QString& directory)
{
	Info info;
	if (!read(directory, info))
	{
		return tr("This folder is not an exercise written by eProDrums, nothing is removed: %1").arg(QDir::toNativeSeparators(directory));
	}
	return moveToTrash(directory) ? QString() : tr("This exercise can't be put in the recycle bin: %1").arg(QDir::toNativeSeparators(directory));
}

QString YargExercise::createScore(const Recipe& recipe, QString* pError)
{
	const auto fail = [pError](const QString& error)
	{
		if (pError)
		{
			*pError = error;
		}
		return QString();
	};
	QTemporaryDir dir;
	const QByteArray midi = createMidi(recipe);
	if (midi.isEmpty() || !dir.isValid() || !writeFile(QDir(dir.path()).filePath("notes.mid"), midi))
	{
		return fail(tr("There is nothing to play in this exercise: add a part."));
	}
	SongChart chart;
	QString error;
	if (!SongChart::read(dir.path(), chart, &error))
	{
		return fail(error);
	}
	const SongChart::Track& track = chart.getScoreTrack(SongChart::PRO, SongChart::EXPERT);
	const int barCount = SongPassage::getBarCount(chart, track);
	if (barCount<1)
	{
		return fail(tr("There is nothing to play in this exercise: add a part."));
	}
	const SongScore score(chart, track, barCount);
	return score.getText(recipe.title.isEmpty() ? tr("Drum Exercise") : recipe.title, tr("Exercise for YARG, at %1 bpm.").arg(recipe.tempo));
}

std::vector<YargExercise::PartResult> YargExercise::getResults(const Recipe& recipe, const SongReport& report)
{
	if (!report.bDetailed || recipe.parts.empty())
	{
		return {};
	}
	// The notes of the game of the player: the four lanes, or the Elite Drums
	const bool bElite = report.mode==SongChart::ELITE;
	const Layout& layout = createLayout(recipe);
	std::vector<PartResult> results(recipe.parts.size());
	std::map<int, int> parts; // By bar, from 1
	for (const Segment& segment : layout.segments)
	{
		if (segment.type!=Segment::PLAY)
		{
			continue;
		}
		for (size_t i=0; i<segment.bars.size(); ++i)
		{
			parts[segment.firstBar+int(i)+1] = segment.part;
			std::set<std::pair<int, int>> notes;
			const std::vector<Note>& barNotes = segment.bars[i].notes;
			for (const Note& note : barNotes)
			{
				// As in YARG: under a note of the hi-hat, the pedal has nothing to play
				const bool bUnderHiHat = note.drum==HI_HAT_PEDAL && std::any_of(barNotes.begin(), barNotes.end(), [&note](const Note& other)
				{
					return other.tick==note.tick && (other.drum==HI_HAT || other.drum==OPEN_HI_HAT);
				});
				if (!bUnderHiHat)
				{
					notes.insert({note.tick, getEliteIndex(note.drum)});
				}
			}
			results[size_t(segment.part)].noteCount += bElite ? int(notes.size()) : int(segment.lanes[i].size());
		}
	}
	for (const SongReport::Error& error : report.errors)
	{
		const auto it = parts.find(error.bar);
		if (!error.bExtraHit && it!=parts.end())
		{
			++results[size_t(it->second)].missedCount;
		}
	}
	for (PartResult& rResult : results)
	{
		rResult.missedCount = std::min(rResult.missedCount, rResult.noteCount);
	}
	return results;
}
