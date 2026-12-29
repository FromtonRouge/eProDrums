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

#include "TrainingSong.h"
#include "DrumSamples.h"
#include "OpusFile.h"
#include "PatternTraining.h"
#include "SongHistory.h"

#include <QtCore/QCoreApplication>
#include <QtCore/QDate>
#include <QtCore/QDir>
#include <QtCore/QFile>
#include <QtCore/QtEndian>

#include <algorithm>
#include <cmath>
#include <map>
#include <random>
#include <set>

namespace
{
	typedef SongPassage::PatternBar Bar;

	const int BEAT = SongPattern::BEAT;
	const int BEATS = 4;
	const int BAR = BEATS*BEAT;
	const int RESOLUTION = 480;
	const int TICKS = RESOLUTION/BEAT;	// For one unit of the patterns
	const double END_LENGTH = 1;		// Silence after the last bar, in s

	QString tr(const char* szText) {return QCoreApplication::translate("TrainingSong", szText);}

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

	/// Eighth notes on a cymbal, two beats
	void addGroove(Bar& rBar, int beat, int cymbal, bool bCrash, bool bEighthKick)
	{
		const int start = beat*BEAT;
		for (int i=0; i<4; ++i)
		{
			rBar.push_back({start+i*BEAT/2, bCrash && i==0 ? int(SongChart::GREEN_CYMBAL) : cymbal, false});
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

	struct Hit
	{
		int position;	///< From the beginning of the song
		int pad;

		bool operator<(const Hit& other) const {return position!=other.position ? position<other.position : pad<other.pad;}
		bool operator==(const Hit& other) const {return position==other.position && pad==other.pad;}
	};

	/// The first bar is empty, a crash is in the last one
	std::vector<Hit> getHits(const std::vector<TrainingSong::Section>& sections, int& rBarCount)
	{
		std::set<Hit> hits;
		rBarCount = 1;
		for (const TrainingSong::Section& section : sections)
		{
			for (const Bar& bar : section.bars)
			{
				for (const SongPassage::PatternNote& note : bar)
				{
					hits.insert({rBarCount*BAR+note.position, note.pad});
				}
				++rBarCount;
			}
		}
		hits.insert({rBarCount*BAR, SongChart::KICK});
		hits.insert({rBarCount*BAR, SongChart::GREEN_CYMBAL});
		++rBarCount;
		std::vector<Hit> result;
		for (const Hit& hit : hits)
		{
			// A tom and the cymbal of the same color can't be at the same time in YARG
			if (!SongPattern::isCymbal(hit.pad) || !hits.count({hit.position, hit.pad-SongChart::YELLOW_CYMBAL+SongChart::YELLOW}))
			{
				result.push_back(hit);
			}
		}
		return result;
	}

	class MidiTrack
	{
	public:
		explicit MidiTrack(const QByteArray& name) {addMeta(0, 0, 3, name);}

		/// @param order At the same time: the end of a note is before the next one
		void add(int tick, int order, const QByteArray& message) {_events.insert({{tick, order}, message});}

		void addMeta(int tick, int order, char type, const QByteArray& data) {add(tick, order, QByteArray("\xff", 1)+type+getLength(data.size())+data);}

		void addNote(int tick, int length, char note)
		{
			add(tick, 1, QByteArray("\x90", 1)+note+char(100));
			add(tick+length, 0, QByteArray("\x80", 1)+note+char(0));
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

	/// 0 to 1: accents on the beats, never twice the same
	double getStrength(const Hit& hit, Random& rRandom)
	{
		const bool bBeat = hit.position%BEAT==0;
		double strength = 0.78;
		switch (hit.pad)
		{
			case SongChart::KICK: strength = 0.82; break;
			case SongChart::RED: strength = bBeat ? 0.9 : 0.72; break;
			case SongChart::GREEN_CYMBAL: strength = 0.95; break;
			case SongChart::BLUE_CYMBAL: strength = 0.6; break;
			case SongChart::YELLOW_CYMBAL: strength = bBeat ? 0.62 : 0.48; break;
			default: strength = bBeat ? 0.84 : 0.72; break;
		}
		return std::min(1., rRandom.getAround(strength, 0.05));
	}

	struct PlayedHit
	{
		size_t						start;	///< In samples of one channel
		size_t						stop;	///< Another hit on the same hi-hat stops it, 0 if nothing stops it
		int							pad;
		float						gain;
		const DrumSamples::Sound*	pSound;
	};

	void mix(const std::vector<PlayedHit>& hits, const std::vector<int>& pads, std::vector<float>& rSound)
	{
		const size_t CHANNELS = OpusFile::CHANNELS;
		const size_t FADE = 400;
		const size_t frameCount = rSound.size()/CHANNELS;
		for (const PlayedHit& hit : hits)
		{
			if (std::find(pads.begin(), pads.end(), hit.pad)==pads.end())
			{
				continue;
			}
			size_t count = std::min(hit.pSound->size()/CHANNELS, frameCount-std::min(frameCount, hit.start));
			const bool bStopped = hit.stop>0 && hit.stop-hit.start+FADE<count;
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
	void finish(std::vector<float>& rSound, float gain)
	{
		const size_t fade = size_t(OpusFile::RATE*OpusFile::CHANNELS/2);
		for (size_t i=0; i<rSound.size(); ++i)
		{
			const size_t left = rSound.size()-i;
			rSound[i] = std::max(-1.f, std::min(1.f, rSound[i]*gain*(left<fade ? float(left)/fade : 1.f)));
		}
	}

	void addClick(std::vector<float>& rSound, int beatCount, double beatLength)
	{
		const double PI = 3.14159265358979323846;
		const int count = OpusFile::RATE*3/100;
		for (int beat=0; beat<beatCount; ++beat)
		{
			const size_t start = size_t(beat*beatLength*OpusFile::RATE);
			for (int i=0; i<count; ++i)
			{
				const double t = double(i)/OpusFile::RATE;
				const float value = float(0.16*std::sin(2*PI*(beat%BEATS==0 ? 1600 : 1100)*t)*std::exp(-t/0.008));
				for (int channel=0; channel<OpusFile::CHANNELS; ++channel)
				{
					const size_t index = (start+size_t(i))*OpusFile::CHANNELS+size_t(channel);
					if (index<rSound.size())
					{
						rSound[index] += value;
					}
				}
			}
		}
	}

	bool writeFile(const QString& path, const QByteArray& data)
	{
		QFile file(path);
		return !data.isEmpty() && file.open(QIODevice::WriteOnly|QIODevice::NewOnly) && file.write(data)==data.size() && file.flush();
	}
}

std::vector<TrainingSong::Section> TrainingSong::createSections(const Options& options)
{
	std::vector<Section> sections;
	for (const SongPattern& pattern : options.patterns)
	{
		if (pattern.isEmpty())
		{
			continue;
		}
		Section section{pattern.getName(), PatternTraining::createGroove(pattern)};
		const std::vector<Bar> bars = pattern.isFill() ? PatternTraining::createReading(pattern) : section.bars;
		section.bars.insert(section.bars.end(), bars.begin(), bars.end());
		sections.push_back(section);
	}

	// Two cymbals: the hand moves on the first and on the third beat
	for (const auto& confusion : options.confusions)
	{
		if (SongPattern::isCymbal(confusion.first) && SongPattern::isCymbal(confusion.second))
		{
			Section section{tr("%1 or %2").arg(SongPattern::getPadName(confusion.first), SongPattern::getPadName(confusion.second)), {}};
			const int BAR_COUNT = 8;
			for (int i=0; i<BAR_COUNT; ++i)
			{
				const bool bFast = i>=BAR_COUNT/2;
				Bar bar;
				addGroove(bar, 0, bFast || i%2==0 ? confusion.first : confusion.second, false, false);
				addGroove(bar, 2, bFast ? confusion.second : i%2==0 ? confusion.first : confusion.second, false, true);
				section.bars.push_back(bar);
			}
			sections.push_back(section);
		}
	}

	// Short fills: each one is played three times, the last ones use more pads
	Random random(options.seed);
	const std::vector<Word>& words = createWords(options.confusions);
	std::set<std::pair<int, int>> used;
	const int fillCount = std::min(options.fillCount, MAX_FILLS);
	for (int fill=0; fill<fillCount; ++fill)
	{
		std::pair<int, int> choice;
		do
		{
			const size_t count = std::min(words.size(), size_t(4+fill));
			choice = {random.get(count), random.get(count)};
		}
		while (!used.insert(choice).second);
		Section section{tr("Fill %1").arg(fill+1), {}};
		const int REPEAT_COUNT = 3;
		for (int i=0; i<REPEAT_COUNT; ++i)
		{
			Bar groove;
			addGroove(groove, 0, SongChart::YELLOW_CYMBAL, i>0 || !sections.empty(), false);
			addGroove(groove, 2, SongChart::YELLOW_CYMBAL, false, true);
			Bar bar;
			addGroove(bar, 0, SongChart::YELLOW_CYMBAL, false, false);
			for (int j=0; j<8; ++j)
			{
				const Word& word = words[size_t(j<4 ? choice.first : choice.second)];
				bar.push_back({2*BEAT+j*BEAT/4, word[size_t(j%4)], false});
			}
			section.bars.push_back(groove);
			section.bars.push_back(bar);
		}
		sections.push_back(section);
	}
	return sections;
}

QByteArray TrainingSong::createMidi(const std::vector<Section>& sections, int tempo)
{
	int barCount = 0;
	const std::vector<Hit>& hits = getHits(sections, barCount);
	const int end = barCount*BAR*TICKS;

	MidiTrack tempoTrack("midi_export");
	tempoTrack.addMeta(0, 1, 0x51, MidiTrack::toBytes(quint32(std::lround(6e7/tempo))).mid(1));
	tempoTrack.addMeta(0, 1, 0x58, QByteArray("\x04\x02\x18\x08", 4));

	// Colors of the lanes, and markers of the toms
	const char LANES[] = {96, 97, 98, 99, 100, 98, 99, 100};
	MidiTrack drums("PART DRUMS");
	for (const Hit& hit : hits)
	{
		const int length = RESOLUTION/16;
		drums.addNote(hit.position*TICKS, length, LANES[hit.pad]);
		if (SongPattern::isTom(hit.pad))
		{
			drums.addNote(hit.position*TICKS, length, char(110+hit.pad-SongChart::YELLOW));
		}
	}
	MidiTrack beats("BEAT");
	for (int i=0; i<barCount*BEATS; ++i)
	{
		beats.addNote(i*RESOLUTION, RESOLUTION/4, i%BEATS==0 ? 12 : 13);
	}
	MidiTrack events("EVENTS");
	int bar = 1;
	events.addMeta(bar*BAR*TICKS, 1, 1, "[music_start]");
	for (const Section& section : sections)
	{
		events.addMeta(bar*BAR*TICKS, 2, 1, "[section "+section.name.toLatin1()+"]");
		bar += int(section.bars.size());
	}
	events.addMeta(end-2, 1, 1, "[music_end]");
	events.addMeta(end, 1, 1, "[end]");

	const QByteArray tracks = tempoTrack.getData()+drums.getData()+beats.getData()+events.getData();
	return "MThd"+MidiTrack::toBytes(quint32(6))+MidiTrack::toBytes(quint16(1))+MidiTrack::toBytes(quint16(4))+MidiTrack::toBytes(quint16(RESOLUTION))+tracks;
}

QString TrainingSong::write(const Options& options, const DrumSamples& samples, const QString& directory, Result& rResult, const std::function<void(int)>& progress)
{
	const int BIT_RATE = 96000;
	const int tempo = std::min(MAX_TEMPO, std::max(MIN_TEMPO, options.tempo));
	const std::vector<Section>& sections = createSections(options);
	if (sections.empty())
	{
		return tr("There is nothing to play in this song: choose some patterns or some fills.");
	}
	int barCount = 0;
	const std::vector<Hit>& hits = getHits(sections, barCount);
	const double beatLength = 60./tempo;
	rResult = Result();
	rResult.noteCount = int(hits.size());
	rResult.length = barCount*BEATS*beatLength+END_LENGTH;

	// Hits of a drummer: the strength and the sound change each time
	Random random(options.seed+1000);
	std::map<std::pair<int, int>, int> turns;
	std::vector<PlayedHit> playedHits;
	size_t lastHiHat = hits.size();
	for (const Hit& hit : hits)
	{
		const double ACCENT = 0.8;
		const double SOFT = 0.35;
		const double strength = getStrength(hit, random);
		const DrumSamples::Strength level = strength>ACCENT ? DrumSamples::ACCENT : strength>SOFT ? DrumSamples::NORMAL : DrumSamples::SOFT;
		const size_t start = size_t(hit.position*beatLength/BEAT*OpusFile::RATE);
		if (hit.pad==SongChart::YELLOW_CYMBAL)
		{
			if (lastHiHat<playedHits.size())
			{
				playedHits[lastHiHat].stop = start;
			}
			lastHiHat = playedHits.size();
		}
		playedHits.push_back({start, 0, hit.pad, float(level==DrumSamples::ACCENT ? strength : strength/ACCENT), &samples.get(hit.pad, level, turns[{hit.pad, level}]++)});
	}

	// Same volume for all the files: together they must not be too loud
	const std::vector<std::pair<QString, std::vector<int>>> parts = {{"song", {}}, {"drums_1", {SongChart::KICK}}, {"drums_2", {SongChart::RED}}, {"drums_3", {SongChart::YELLOW, SongChart::BLUE, SongChart::GREEN}},
		{"drums_4", {SongChart::YELLOW_CYMBAL, SongChart::BLUE_CYMBAL, SongChart::GREEN_CYMBAL}}};
	const size_t size = size_t(rResult.length*OpusFile::RATE)*OpusFile::CHANNELS;
	std::vector<float> sound(size, 0.f);
	mix(playedHits, DrumSamples::getPads(), sound);
	addClick(sound, barCount*BEATS, beatLength);
	float peak = 0;
	for (float value : sound)
	{
		peak = std::max(peak, std::abs(value));
	}
	const float gain = peak>0 ? std::min(0.8f, 0.95f/peak) : 1.f;

	// A new folder, nothing is replaced
	QString title = options.title.simplified();
	title = title.isEmpty() ? tr("Training Song") : title.left(80);
	QString folder;
	for (const QChar c : title)
	{
		folder += c.isLetterOrNumber() || QString(" -_()'").contains(c) ? c : QChar('_');
	}
	folder = folder.trimmed();
	if (!QDir().mkpath(directory))
	{
		return tr("This folder can't be created: %1").arg(QDir::toNativeSeparators(directory));
	}
	const QDir parent(directory);
	QString name = folder;
	for (int i=2; parent.exists(name); ++i)
	{
		name = QString("%1 %2").arg(folder).arg(i);
	}
	if (name!=folder)
	{
		title += name.mid(folder.size());
	}
	if (!parent.mkdir(name))
	{
		return tr("This folder can't be created: %1").arg(QDir::toNativeSeparators(parent.filePath(name)));
	}
	QDir dir(parent.filePath(name));
	rResult.directory = dir.path();
	const auto fail = [&]()
	{
		dir.removeRecursively(); // It was created here
		rResult.directory.clear();
		return tr("The song can't be written in %1.").arg(QDir::toNativeSeparators(directory));
	};

	const QStringList ini = {"[song]", "name = "+title, "artist = eProDrums", "album = Training Songs", "genre = Training", QString("year = %1").arg(QDate::currentDate().year()), QString("charter = ")+SongHistory::CHARTER,
		QString("song_length = %1").arg(qRound64(rResult.length*1000)), "preview_start_time = 0", "diff_drums = 2", "diff_drums_real = 2", "pro_drums = True", QString()};
	if (!writeFile(dir.filePath("song.ini"), ini.join("\r\n").toUtf8()) || !writeFile(dir.filePath("notes.mid"), createMidi(sections, tempo)))
	{
		return fail();
	}
	int doneCount = 0;
	for (const auto& part : parts)
	{
		if (progress)
		{
			progress(100*doneCount/int(parts.size()));
		}
		std::fill(sound.begin(), sound.end(), 0.f);
		part.second.empty() ? addClick(sound, barCount*BEATS, beatLength) : mix(playedHits, part.second, sound);
		finish(sound, gain);
		if (!writeFile(dir.filePath(part.first+".opus"), OpusFile::write(sound, BIT_RATE, QString("%1 (%2)").arg(title, part.first))))
		{
			return fail();
		}
		++doneCount;
	}
	return QString();
}
