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

#include "DrumSamples.h"
#include "FakeHistory.h"
#include "OpusFile.h"
#include "PatternTraining.h"
#include "SongAnalysis.h"
#include "SongInfo.h"
#include "Score.h"
#include "SongReport.h"
#include "Test.h"
#include "YargExercise.h"
#include "YargPlaylist.h"

#include <QtCore/QDir>
#include <QtCore/QFile>
#include <QtCore/QJsonArray>
#include <QtCore/QJsonDocument>
#include <QtCore/QJsonObject>
#include <QtCore/QTemporaryDir>

#include <algorithm>
#include <cmath>
#include <map>
#include <set>

namespace
{
	const QDate TODAY = FakeHistory::getToday();
	const char* const KICK_PATTERN = "0.5 24.5 36.0";
	const char* const FILL_PATTERN = "0.1 12.1 24.2 36.2";

	QByteArray readFile(const QString& path)
	{
		QFile file(path);
		return file.open(QIODevice::ReadOnly) ? file.readAll() : QByteArray();
	}

	void writeFile(const QString& path, const QByteArray& data)
	{
		QDir().mkpath(QFileInfo(path).path());
		QFile file(path);
		CHECK(file.open(QIODevice::WriteOnly) && file.write(data)==data.size());
	}

	/// Decreasing sine. @param right Volume of the right channel
	std::vector<float> createSound(double frequency, double length, float right=1)
	{
		std::vector<float> sound;
		for (int i=0; i<int(length*OpusFile::RATE); ++i)
		{
			const float value = float(0.5*std::sin(2*3.14159265358979*frequency*i/OpusFile::RATE)*std::exp(-3.*i/(length*OpusFile::RATE)));
			sound.push_back(value);
			sound.push_back(value*right);
		}
		return sound;
	}

	/// Mono, 16 bits
	QByteArray createWav(const std::vector<float>& stereo)
	{
		QByteArray data;
		for (size_t i=0; i<stereo.size(); i+=2)
		{
			const qint16 value = qToLittleEndian(qint16(stereo[i]*32000));
			data.append(reinterpret_cast<const char*>(&value), 2);
		}
		const auto number = [](quint32 value) {value = qToLittleEndian(value); return QByteArray(reinterpret_cast<const char*>(&value), 4);};
		return "RIFF"+number(quint32(36+data.size()))+"WAVEfmt "+number(16)+QByteArray("\x01\x00\x01\x00", 4)+number(OpusFile::RATE)+number(OpusFile::RATE*2)+QByteArray("\x02\x00\x10\x00", 4)+"data"+number(quint32(data.size()))+data;
	}

	double getEnergy(const std::vector<float>& sound, double from, double to)
	{
		double energy = 0;
		for (size_t i=size_t(from*OpusFile::RATE)*2; i<std::min(sound.size(), size_t(to*OpusFile::RATE)*2); ++i)
		{
			energy += double(sound[i])*sound[i];
		}
		return energy;
	}

	SongHistory::Practice createPractice(int daysAgo)
	{
		SongHistory::Practice practice;
		practice.pattern = KICK_PATTERN;
		practice.family = SongPattern::fromKey(KICK_PATTERN).getFamily();
		practice.date = TODAY.addDays(-daysAgo);
		practice.exercises = QStringList({"a", "b"});
		return practice;
	}

	Statistics::Attempt createAttempt(const QString& exercise, int daysAgo, bool bDone, const QString& kit="Kit")
	{
		Statistics::Attempt attempt;
		attempt.exercise = exercise;
		attempt.date = QDateTime(TODAY.addDays(-daysAgo), QTime(19, 0));
		attempt.kit = kit;
		attempt.goal.right = 90;
		attempt.goal.tempo = 100;
		attempt.played.count = 100;
		attempt.played.right = bDone ? 95 : 60;
		attempt.played.tempo = 100;
		attempt.played.passCount = 1;
		return attempt;
	}

	SongHistory::Setlist createSetlist(const QString& name)
	{
		SongHistory::Setlist setlist;
		setlist.id = SongHistory::createSetlistId();
		setlist.name = name;
		setlist.items.push_back({"a", QByteArray::fromHex("0a1b"), "A", "Band", 100, -1});
		setlist.items.push_back({"b", QByteArray(), "B", "Band", 100, -1});
		setlist.items.push_back({"c", QByteArray::fromHex("ff00"), "C", "Band", 100, -1});
		return setlist;
	}
}

TEST(training, "sound files in the format Opus")
{
	const std::vector<float>& sound = createSound(440, 0.7, 0.25f);
	const QByteArray data = OpusFile::write(sound, 96000, "Title");
	CHECK(data.startsWith("OggS"));
	CHECK(data.contains("TITLE=Title"));
	std::vector<float> result;
	CHECK(OpusFile::read(data, result));
	CHECK_EQUAL(result.size(), sound.size()); // Nothing is added or removed
	double difference = 0;
	for (size_t i=0; i<sound.size(); ++i)
	{
		difference += (double(sound[i])-result[i])*(double(sound[i])-result[i]);
	}
	CHECK(difference<0.02*getEnergy(sound, 0, 1)); // Neither the time nor the channels have moved

	CHECK(!OpusFile::read(QByteArray(), result));
	CHECK(!OpusFile::read("not a sound at all", result));
	CHECK(!OpusFile::read(data.left(60), result));
	for (int size=100; size<data.size(); size+=701) // Damaged files
	{
		QByteArray damaged = data.left(size);
		damaged[size/2] = char(damaged[size/2]^0x55);
		OpusFile::read(damaged, result);
	}
}

TEST(training, "drum sounds of the user")
{
	const QTemporaryDir dir;
	DrumSamples samples;
	CHECK_EQUAL(int(samples.getMissing().size()), 8);
	CHECK(!samples.get(SongChart::KICK, DrumSamples::SOFT, 5).empty()); // Always a sound
	CHECK(!samples.load(dir.filePath("nothing")).isEmpty());
	CHECK(!samples.load(dir.path()).isEmpty());

	// Simple names
	writeFile(dir.filePath("mine/Kick 1.wav"), createWav(createSound(60, 0.2)));
	writeFile(dir.filePath("mine/Kick 2.wav"), createWav(createSound(60, 0.3)));
	writeFile(dir.filePath("mine/snare_accent.wav"), createWav(createSound(200, 0.1)));
	writeFile(dir.filePath("mine/readme.txt"), "kick");
	writeFile(dir.filePath("mine/crash.wav"), "not a sound");
	CHECK_EQUAL(samples.load(dir.filePath("mine")).toStdString(), std::string());
	CHECK_EQUAL(samples.getMissing().join(' ').toStdString(), std::string("tom1 tom2 tom3 hihat ride crash"));
	CHECK_EQUAL(samples.get(SongChart::KICK, DrumSamples::NORMAL, 0).size(), size_t(OpusFile::RATE*2/5));
	CHECK_EQUAL(samples.get(SongChart::KICK, DrumSamples::ACCENT, 3).size(), size_t(OpusFile::RATE*3/5));
	const auto getSnare = [&samples](DrumSamples::Strength strength) {return getEnergy(samples.get(SongChart::RED, strength, 0), 0, 1);};
	CHECK(getSnare(DrumSamples::SOFT)<getSnare(DrumSamples::NORMAL) && getSnare(DrumSamples::NORMAL)<getSnare(DrumSamples::ACCENT));

	// Names of YARG
	for (int pad=0; pad<8; ++pad)
	{
		writeFile(dir.filePath(QString("yarg/id/installation/YARG_Data/drumSfx/vel1pad%1smp0.opus").arg(pad)), OpusFile::write(createSound(100, 0.1*(pad+1)), 64000, ""));
	}
	const QString yargDirectory = DrumSamples::yargDirectory;
	DrumSamples::yargDirectory = dir.filePath("yarg");
	const QString path = DrumSamples::findYarg();
	DrumSamples::yargDirectory = yargDirectory;
	CHECK(path.endsWith("/drumSfx"));
	DrumSamples yarg;
	CHECK_EQUAL(yarg.load(path).toStdString(), std::string());
	CHECK(yarg.getMissing().isEmpty());
	CHECK_EQUAL(yarg.get(SongChart::RED, DrumSamples::NORMAL, 0).size(), size_t(OpusFile::RATE/5));
	CHECK_EQUAL(yarg.get(SongChart::KICK, DrumSamples::NORMAL, 0).size(), size_t(OpusFile::RATE/5*8));

	// One long sound: a hit every 4 seconds
	std::vector<float> longSound(size_t(OpusFile::RATE*2*4*24), 0.f);
	for (size_t i=0; i<24; ++i)
	{
		const std::vector<float>& hit = createSound(100+20*double(i), 0.5);
		std::copy(hit.begin(), hit.end(), longSound.begin()+qsizetype(i*4*OpusFile::RATE*2));
	}
	writeFile(dir.filePath("long.wav"), createWav(longSound));
	writeFile(dir.filePath("short.wav"), createWav(createSound(100, 3)));
	DrumSamples rendered;
	CHECK(!rendered.load(dir.filePath("short.wav")).isEmpty());
	CHECK_EQUAL(rendered.load(dir.filePath("long.wav")).toStdString(), std::string());
	CHECK(rendered.getMissing().isEmpty());
	const std::vector<float>& crash = rendered.get(SongChart::GREEN_CYMBAL, DrumSamples::ACCENT, 0);
	CHECK(std::abs(crash[2*30]-longSound[(23*4*OpusFile::RATE+30)*2])<0.03);
}

namespace
{
	using YargExercise::Segment;

	YargExercise::Note createNote(int tick, int drum, int force=YargExercise::NORMAL, bool bFlam=false)
	{
		YargExercise::Note note;
		note.tick = tick;
		note.drum = drum;
		note.force = force;
		note.bFlam = bFlam;
		return note;
	}

	/// One bar of 4/4
	YargExercise::Part createPart(const QString& name, const std::vector<YargExercise::Note>& notes, int repeatCount=1)
	{
		YargExercise::Part part;
		part.name = name;
		part.key = name;
		part.bars.resize(1);
		part.bars[0].notes = notes;
		part.repeatCount = repeatCount;
		return part;
	}

	/// Pads of the four lanes at each tick of the bar
	std::map<int, std::set<int>> getLanes(const YargExercise::Part& part, YargExercise::Changes* pChanges=nullptr, size_t bar=0)
	{
		std::map<int, std::set<int>> pads;
		const std::vector<YargExercise::LaneNotes>& bars = YargExercise::toLanes(part, pChanges);
		for (const YargExercise::LaneNote& note : bars[bar])
		{
			pads[note.tick].insert(note.pad);
		}
		return pads;
	}

	QString getTypes(const YargExercise::Layout& layout)
	{
		QString text;
		for (const Segment& segment : layout.segments)
		{
			const char TYPES[] = {'c', 's', 'g', 'l', 'P', 'e'};
			text += TYPES[segment.type];
			text += segment.part>=0 && segment.type>=Segment::LISTEN ? QString::number(segment.part) : QString();
			text += ' ';
		}
		return text.trimmed();
	}
}

TEST(training, "exercise for YARG: the parts written by eProDrums")
{
	const YargExercise::Part& groove = YargExercise::createPatternPart(SongPattern::fromKey(KICK_PATTERN));
	CHECK_EQUAL(groove.name.toStdString(), std::string("Kick on the last sixteenth, in a groove"));
	CHECK_EQUAL(groove.kind, int(YargExercise::Part::PATTERN));
	CHECK(groove.bars.size()>=4 && groove.getNoteCount()>20);
	const YargExercise::Part& fill = YargExercise::createPatternPart(SongPattern::fromKey(FILL_PATTERN));
	CHECK(fill.bars.size()>groove.bars.size()); // Also with its pads in another order
	CHECK(fill.key!=groove.key);

	const YargExercise::Part& cymbals = YargExercise::createCymbalPart(SongChart::YELLOW_CYMBAL, SongChart::BLUE_CYMBAL);
	CHECK_EQUAL(cymbals.name.toStdString(), std::string("Hi-hat or ride"));
	CHECK_EQUAL(int(cymbals.bars.size()), 8);

	const std::vector<std::pair<int, int>> confusions = {{SongChart::YELLOW, SongChart::BLUE}};
	const std::vector<YargExercise::Part>& fills = YargExercise::createFills(confusions, 3, 1);
	CHECK_EQUAL(int(fills.size()), 3);
	CHECK_EQUAL(fills[2].name.toStdString(), std::string("Fill 3"));
	CHECK_EQUAL(fills[0].kind, int(YargExercise::Part::FILL));
	CHECK_EQUAL(int(fills[0].bars.size()), 2);
	CHECK_EQUAL(fills[0].repeatCount, 3);
	CHECK(fills[0].key!=fills[1].key && fills[1].key!=fills[2].key);
	CHECK(fills[0].detail.startsWith("Invented by eProDrums, not from a song"));
	CHECK(YargExercise::createFills(confusions, 3, 1)[1].key==fills[1].key);
	const std::vector<YargExercise::Part>& others = YargExercise::createFills(confusions, 3, 2);
	CHECK(others[0].key!=fills[0].key || others[1].key!=fills[1].key || others[2].key!=fills[2].key);
	CHECK_EQUAL(int(YargExercise::createFills(confusions, 100, 1).size()), int(YargExercise::MAX_FILLS));
}

TEST(training, "exercise for YARG: the four lanes follow the rules of the authors of the songs")
{
	using namespace YargExercise;
	const int Q = RESOLUTION;

	// An open hi-hat is on the blue cymbal, a flam on two pads, two crashes on the green and the yellow cymbals, and the pedal has no lane
	Changes changes;
	const Part part = createPart("a", {createNote(0, KICK), createNote(0, HI_HAT), createNote(Q/2, OPEN_HI_HAT), createNote(Q, SNARE, ACCENT, true), createNote(Q, HI_HAT_PEDAL),
		createNote(2*Q, TOM_1, NORMAL, true), createNote(5*Q/2, TOM_3, NORMAL, true), createNote(3*Q, LEFT_CRASH), createNote(3*Q, RIGHT_CRASH), createNote(7*Q/2, LEFT_CRASH)});
	const std::map<int, std::set<int>>& lanes = getLanes(part, &changes);
	CHECK(lanes.at(0)==std::set<int>({SongChart::KICK, SongChart::YELLOW_CYMBAL}));
	CHECK(lanes.at(Q/2)==std::set<int>({SongChart::BLUE_CYMBAL}));
	CHECK(lanes.at(Q)==std::set<int>({SongChart::RED, SongChart::YELLOW}));
	CHECK(lanes.at(2*Q)==std::set<int>({SongChart::YELLOW, SongChart::BLUE}));
	CHECK(lanes.at(5*Q/2)==std::set<int>({SongChart::BLUE, SongChart::GREEN}));
	CHECK(lanes.at(3*Q)==std::set<int>({SongChart::GREEN_CYMBAL, SongChart::YELLOW_CYMBAL}));
	CHECK(lanes.at(7*Q/2)==std::set<int>({SongChart::GREEN_CYMBAL}));
	CHECK_EQUAL(changes.openHiHats, 1);
	CHECK_EQUAL(changes.flams, 3);
	CHECK_EQUAL(changes.pedals, 1);
	CHECK_EQUAL(changes.removed, 0);
	CHECK_EQUAL(int(changes.getTexts().size()), 3);
	const LaneNotes notes = toLanes(part)[0];
	CHECK_EQUAL(notes[2].force, int(NORMAL));
	CHECK(std::all_of(notes.begin(), notes.end(), [Q](const LaneNote& note) {return (note.force==ACCENT)==(note.tick==Q);})); // The two pads of the flam

	// With a ride in the part, the blue cymbal is the ride: all the hi-hat stays on the yellow one
	const Part ride = createPart("b", {createNote(0, RIDE), createNote(Q, OPEN_HI_HAT), createNote(2*Q, HI_HAT)});
	const std::map<int, std::set<int>>& rideLanes = getLanes(ride, &changes);
	CHECK(rideLanes.at(0)==std::set<int>({SongChart::BLUE_CYMBAL}));
	CHECK(rideLanes.at(Q)==std::set<int>({SongChart::YELLOW_CYMBAL}));
	CHECK_EQUAL(changes.openHiHats, 0);
	CHECK_EQUAL(changes.keptHiHats, 1);

	// A tom and a cymbal can not have the same color at the same time: the drum is kept. The second pad of a flam is only written where its color is free
	const Part same = createPart("c", {createNote(0, TOM_1), createNote(0, HI_HAT), createNote(Q, SNARE, NORMAL, true), createNote(Q, HI_HAT), createNote(2*Q, TOM_2), createNote(2*Q, OPEN_HI_HAT)});
	const std::map<int, std::set<int>>& sameLanes = getLanes(same, &changes);
	CHECK(sameLanes.at(0)==std::set<int>({SongChart::YELLOW}));
	CHECK(sameLanes.at(Q)==std::set<int>({SongChart::RED, SongChart::YELLOW_CYMBAL}));
	CHECK(sameLanes.at(2*Q)==std::set<int>({SongChart::BLUE, SongChart::YELLOW_CYMBAL}));
	CHECK_EQUAL(changes.removed, 1);
	CHECK_EQUAL(changes.flams, 0);
}

TEST(training, "exercise for YARG: the links, the repetitions, the tempo which goes up and the random parts")
{
	using namespace YargExercise;
	Recipe recipe;
	recipe.tempo = 120;
	recipe.parts = {createPart("A", {createNote(0, SNARE)}, 2), createPart("B", {createNote(0, KICK), createNote(RESOLUTION, SNARE)}), createPart("C", {createNote(0, TOM_1)}, 3)};
	Layout layout = createLayout(recipe);
	CHECK_EQUAL(getTypes(layout).toStdString(), std::string("c P0 P0 c P1 c P2 P2 P2 e"));
	CHECK_EQUAL(layout.barCount, 9);
	CHECK_EQUAL(layout.noteCount, 2+2+3);
	CHECK(std::abs(layout.length-9*2.)<1e-9);
	CHECK_EQUAL(layout.segments[4].firstBar, 4);
	CHECK(std::abs(layout.segments[4].startTime-8.)<1e-9);
	CHECK_EQUAL(getSummary(recipe, layout).toStdString(), std::string("This exercise: 3 parts: 9 bars, about 18 s."));

	// The whole exercise again in the same order, each part heard first the first time, and faster at each repetition of a part
	recipe.repeatCount = 2;
	recipe.bListen = true;
	recipe.tempoStep = 4;
	recipe.linkBars = 2;
	layout = createLayout(recipe);
	CHECK_EQUAL(getTypes(layout).toStdString(), std::string("c l0 c P0 P0 c l1 c P1 c l2 c P2 P2 P2 c P0 P0 c P1 c P2 P2 P2 e"));
	CHECK_EQUAL(int(layout.segments[0].bars.size()), 2);
	CHECK_EQUAL(layout.segments[3].tempo, 120);
	CHECK_EQUAL(layout.segments[4].tempo, 124);
	CHECK_EQUAL(layout.segments[5].tempo, 120);
	CHECK_EQUAL(layout.segments[14].tempo, 128);
	CHECK(std::abs(layout.segments[5].startTime-(2+1+2+1)*2.-4*60./124)<1e-9);
	CHECK_EQUAL(layout.noteCount, 2*7); // Nothing to play when a part is only heard
	recipe.tempo = 199;
	CHECK_EQUAL(createLayout(recipe).segments[14].tempo, int(MAX_TEMPO));

	// Without anything between the parts, there is still a silence before the first one
	recipe = Recipe();
	recipe.parts = {createPart("A", {createNote(0, SNARE)}, 2), createPart("B", {createNote(0, KICK)}), createPart("C", {createNote(0, TOM_1)})};
	recipe.link = LINK_NOTHING;
	recipe.linkBars = 4;
	CHECK_EQUAL(getTypes(createLayout(recipe)).toStdString(), std::string("s P0 P0 P1 P2 e"));
	recipe.link = LINK_SILENCE;
	CHECK_EQUAL(getTypes(createLayout(recipe)).toStdString(), std::string("s P0 P0 s P1 s P2 e"));
	CHECK_EQUAL(createLayout(recipe).barCount, 3*4+4);

	// A groove is played, with a crash where it begins. The exercise can not begin with it
	recipe.link = LINK_GROOVE;
	recipe.linkBars = 2;
	layout = createLayout(recipe);
	CHECK_EQUAL(getTypes(layout).toStdString(), std::string("c P0 P0 g P1 g P2 e"));
	const Segment& groove = layout.segments[3];
	CHECK_EQUAL(int(groove.bars.size()), 2);
	CHECK_EQUAL(int(groove.bars[0].notes.size()), 8+4);
	CHECK(std::any_of(groove.bars[0].notes.begin(), groove.bars[0].notes.end(), [](const Note& note) {return note.drum==RIGHT_CRASH && note.tick==0;}));
	CHECK(std::none_of(groove.bars[1].notes.begin(), groove.bars[1].notes.end(), [](const Note& note) {return note.drum==RIGHT_CRASH;}));
	CHECK_EQUAL(layout.noteCount, 4+2*2*12);

	// Random parts: each part once, never in the order of the previous time, and the same ones when the exercise is written again
	recipe.link = LINK_COUNT;
	recipe.linkBars = 1;
	recipe.randomCount = 3;
	recipe.seed = 5;
	layout = createLayout(recipe);
	std::vector<std::vector<int>> orders(1, {0, 1, 2});
	for (const Segment& segment : layout.segments)
	{
		if (segment.bRandom && segment.type==Segment::PLAY)
		{
			if (orders.back().size()==3)
			{
				orders.push_back({});
			}
			orders.back().push_back(segment.part);
			CHECK_EQUAL(segment.repeat, 0);
		}
	}
	CHECK_EQUAL(int(orders.size()), 4);
	for (size_t i=1; i<orders.size(); ++i)
	{
		CHECK(orders[i]!=orders[i-1]);
		CHECK(std::set<int>(orders[i].begin(), orders[i].end())==std::set<int>({0, 1, 2}));
	}
	CHECK_EQUAL(getTypes(createLayout(recipe)).toStdString(), getTypes(layout).toStdString());
	CHECK_EQUAL(getSummary(recipe, layout).toStdString(), std::string("This exercise: 3 parts, then 3 random parts: 25 bars, about 1 min 00 s."));

	// The repetitions of the parts for a length: as near as possible, never over it
	recipe.randomCount = 0;
	recipe.tempo = 120;
	CHECK(fit(recipe, 60));
	CHECK(createLayout(recipe).length<=60 && createLayout(recipe).length>60-2.1);
	CHECK(recipe.parts[0].repeatCount>=recipe.parts[2].repeatCount && recipe.parts[2].repeatCount>1);
	CHECK(!fit(recipe, 60));
	fit(recipe, 1);
	CHECK(std::all_of(recipe.parts.begin(), recipe.parts.end(), [](const Part& part) {return part.repeatCount==1;}));

	// The values are put in their limits
	recipe.tempo = 500;
	recipe.linkBars = 3;
	recipe.repeatCount = 0;
	recipe.parts.push_back(createPart("empty", {}));
	CHECK(check(recipe));
	CHECK_EQUAL(recipe.tempo, int(MAX_TEMPO));
	CHECK_EQUAL(recipe.linkBars, 2);
	CHECK_EQUAL(recipe.repeatCount, 1);
	CHECK_EQUAL(int(recipe.parts.size()), 3);
	CHECK(!check(recipe));
}

TEST(training, "exercise for YARG: the files are read as YARG reads them, with the four lanes and the Elite Drums")
{
	using namespace YargExercise;
	const QTemporaryDir dir;
	const int Q = RESOLUTION;
	std::vector<QString> trash;
	const auto moveToTrashBefore = moveToTrash;
	moveToTrash = [&trash](const QString& path) {trash.push_back(path); return QDir(path).removeRecursively();};

	Recipe recipe;
	recipe.title = "My: Exercise";
	recipe.tempo = 150;
	recipe.tempoStep = 10;
	recipe.parts = {createPart("Hands [1]", {createNote(0, KICK), createNote(0, HI_HAT), createNote(Q/2, OPEN_HI_HAT), createNote(Q, SNARE, ACCENT, true), createNote(Q, HI_HAT_PEDAL),
		createNote(2*Q, TOM_2, GHOST), createNote(3*Q, LEFT_CRASH), createNote(3*Q, RIGHT_CRASH)}, 2), createPart("Feet", {createNote(0, KICK), createNote(Q, HI_HAT_PEDAL), createNote(2*Q, KICK)})};
	for (int i=0; i<4; ++i)
	{
		Note note = createNote(3*Q+i*Q/4, SNARE);
		note.bRoll = true;
		recipe.parts[1].bars[0].notes.push_back(note);
	}
	Result result;
	const QString songs = dir.filePath("Songs/YARG");
	CHECK_EQUAL(write(recipe, DrumSamples(), "Simple sounds", songs, QString(), result).toStdString(), std::string());
	CHECK_EQUAL(QFileInfo(result.directory).fileName().toStdString(), std::string("My_ Exercise"));
	CHECK_EQUAL(result.title.toStdString(), std::string("My: Exercise"));
	CHECK_EQUAL(result.barCount, 5);
	const SongInfo& info = SongInfo::read(result.directory);
	CHECK_EQUAL(info.charter.toStdString(), std::string(SongHistory::CHARTER));
	CHECK_EQUAL(info.title.toStdString(), std::string("My: Exercise"));

	// The four lanes
	SongChart chart;
	CHECK(SongChart::read(result.directory, chart));
	const SongChart::Track& track = chart.getTrack(SongChart::PRO, SongChart::EXPERT);
	CHECK_EQUAL(track.getNoteCount(), result.noteCount);
	CHECK_EQUAL(result.noteCount, 2*8+2+4);
	const double beat = 60./150;
	CHECK(std::abs(track.chords[0].time-4*beat)<0.001); // After the count
	const auto getPads = [](const SongChart::Chord& chord)
	{
		std::set<int> pads;
		for (const SongChart::Note& note : chord.notes)
		{
			pads.insert(note.pad);
		}
		return pads;
	};
	CHECK(getPads(track.chords[0])==std::set<int>({SongChart::KICK, SongChart::YELLOW_CYMBAL}));
	CHECK(getPads(track.chords[1])==std::set<int>({SongChart::BLUE_CYMBAL}));
	CHECK(getPads(track.chords[2])==std::set<int>({SongChart::RED, SongChart::YELLOW}));
	CHECK(track.chords[2].notes[0].bAccent && track.chords[2].notes[1].bAccent);
	CHECK(getPads(track.chords[3])==std::set<int>({SongChart::BLUE}));
	CHECK(track.chords[3].notes[0].bGhost);
	CHECK(getPads(track.chords[4])==std::set<int>({SongChart::YELLOW_CYMBAL, SongChart::GREEN_CYMBAL}));
	CHECK(std::abs(track.chords[5].time-8*beat)<0.001);
	CHECK(std::abs(track.chords[6].time-(8*beat+0.5*60./160))<0.001); // The second time is faster
	const SongChart::Chord& lastChord = track.chords.back();
	CHECK(lastChord.notes[0].bTremolo && lastChord.notes[0].bLaneEnd && track.chords[track.chords.size()-4].notes[0].bLaneStart);

	// The Elite Drums: the hi-hat is closed or open, the pedal is played, the flam is one note
	const SongChart::Track& elite = chart.getTrack(SongChart::ELITE, SongChart::EXPERT);
	CHECK(elite.bElite);
	const auto find = [](const SongChart::Chord& chord, int pad) {return std::find_if(chord.notes.begin(), chord.notes.end(), [pad](const SongChart::Note& note) {return note.pad==pad;});};
	CHECK(getPads(elite.chords[0])==std::set<int>({SongChart::ELITE_KICK, SongChart::ELITE_HI_HAT}));
	CHECK(!find(elite.chords[0], SongChart::ELITE_HI_HAT)->bOpen);
	CHECK(getPads(elite.chords[1])==std::set<int>({SongChart::ELITE_HI_HAT}));
	CHECK(elite.chords[1].notes[0].bOpen);
	CHECK(getPads(elite.chords[2])==std::set<int>({SongChart::ELITE_SNARE, SongChart::ELITE_HAT_PEDAL}));
	CHECK(find(elite.chords[2], SongChart::ELITE_SNARE)->bFlam && find(elite.chords[2], SongChart::ELITE_SNARE)->bAccent);
	CHECK(getPads(elite.chords[3])==std::set<int>({SongChart::ELITE_TOM_2}));
	CHECK(elite.chords[3].notes[0].bGhost && !elite.chords[3].notes[0].bFlam);
	CHECK(getPads(elite.chords[4])==std::set<int>({SongChart::ELITE_LEFT_CRASH, SongChart::ELITE_RIGHT_CRASH}));
	CHECK(elite.chords.back().notes[0].bTremolo);
	CHECK_EQUAL(elite.getNoteCount(), 2*8+3+4);

	// Each part is a solo and has its name
	CHECK_EQUAL(int(chart.getHints().solos.size()), 2);
	CHECK_EQUAL(int(chart.getSections().size()), 2);
	CHECK_EQUAL(chart.getSections()[0].name.toStdString(), std::string("Hands (1)"));
	CHECK(std::abs(chart.getSections()[1].time-(4*beat+4*beat+4*60./160+4*beat))<0.001);
	recipe.bSolos = false;
	const QDir other(dir.filePath("other"));
	other.mkpath(".");
	writeFile(other.filePath("notes.mid"), createMidi(recipe));
	SongChart plain;
	CHECK(SongChart::read(other.path(), plain));
	CHECK(plain.getHints().solos.empty());
	recipe.bSolos = true;

	// The pedal written with the closed hi-hat keeps it closed. As in YARG, the pedal has nothing to play under a note of the hi-hat
	Recipe feet;
	feet.parts = {createPart("Hi-hat and pedal", {createNote(0, HI_HAT), createNote(Q, HI_HAT), createNote(Q, HI_HAT_PEDAL), createNote(2*Q, OPEN_HI_HAT), createNote(3*Q, HI_HAT_PEDAL)})};
	const QDir feetDir(dir.filePath("feet"));
	feetDir.mkpath(".");
	writeFile(feetDir.filePath("notes.mid"), createMidi(feet));
	SongChart pedal;
	CHECK(SongChart::read(feetDir.path(), pedal));
	const SongChart::Track& pedalTrack = pedal.getTrack(SongChart::ELITE, SongChart::EXPERT);
	CHECK_EQUAL(int(pedalTrack.chords.size()), 4);
	CHECK(!pedalTrack.chords[0].notes[0].bOpen);
	CHECK(getPads(pedalTrack.chords[1])==std::set<int>({SongChart::ELITE_HI_HAT}));
	CHECK(!pedalTrack.chords[1].notes[0].bOpen);
	CHECK(pedalTrack.chords[2].notes[0].bOpen);
	CHECK(getPads(pedalTrack.chords[3])==std::set<int>({SongChart::ELITE_HAT_PEDAL}));
	CHECK_EQUAL(pedalTrack.getNoteCount(), 4);
	SongReport feetReport;
	feetReport.bDetailed = true;
	feetReport.mode = SongChart::ELITE;
	CHECK_EQUAL(getResults(feet, feetReport)[0].noteCount, 4); // The same count as YARG

	// One file for each part of the drum kit, all with the same length. The count is in the sound of the song
	std::map<QString, std::vector<float>> sounds;
	for (const char* szName : {"song", "drums_1", "drums_2", "drums_3", "drums_4"})
	{
		CHECK(OpusFile::read(readFile(QDir(result.directory).filePath(QString(szName)+".opus")), sounds[szName]));
		CHECK(std::abs(double(sounds[szName].size())/2/OpusFile::RATE-result.length)<0.01);
	}
	const double start = track.chords[0].time;
	CHECK(getEnergy(sounds["drums_1"], 0, start-0.01)<0.001);
	CHECK(getEnergy(sounds["drums_1"], start, start+0.1)>1);
	CHECK(getEnergy(sounds["song"], 0, 0.05)>1);
	CHECK(getEnergy(sounds["song"], 0, 0.05)>4*getEnergy(sounds["song"], start, start+0.05)); // Louder than the metronome

	// The recipe is in the folder
	Info read;
	CHECK(YargExercise::read(result.directory, read));
	CHECK(read.bRecipe);
	CHECK_EQUAL(read.title.toStdString(), std::string("My: Exercise"));
	CHECK_EQUAL(read.sounds.toStdString(), std::string("Simple sounds"));
	CHECK_EQUAL(read.noteCount, result.noteCount);
	CHECK(std::abs(read.length-result.length)<0.001);
	CHECK(read.date.isValid() && !read.checksum.isEmpty());
	CHECK(createMidi(read.recipe)==readFile(result.directory+"/notes.mid"));
	CHECK_EQUAL(read.recipe.parts[0].repeatCount, 2);

	// Nothing is replaced, but the exercise which is written again: the old one goes to the recycle bin
	const QByteArray notes = readFile(result.directory+"/notes.mid");
	Result second;
	CHECK_EQUAL(write(recipe, DrumSamples(), "", songs, QString(), second).toStdString(), std::string());
	CHECK_EQUAL(QFileInfo(second.directory).fileName().toStdString(), std::string("My_ Exercise 2"));
	CHECK_EQUAL(second.title.toStdString(), std::string("My: Exercise 2"));
	CHECK(readFile(result.directory+"/notes.mid")==notes);
	CHECK(readFile(second.directory+"/song.ini").contains("name = My: Exercise 2\r\n"));
	Recipe changed = read.recipe;
	changed.parts.pop_back();
	Result third;
	CHECK_EQUAL(write(changed, DrumSamples(), "", songs, result.directory, third).toStdString(), std::string());
	CHECK_EQUAL(third.directory.toStdString(), result.directory.toStdString());
	CHECK(readFile(result.directory+"/notes.mid")!=notes);
	CHECK_EQUAL(int(trash.size()), 1);
	changed.title = "Other";
	CHECK_EQUAL(write(changed, DrumSamples(), "", songs, second.directory, third).toStdString(), std::string());
	CHECK_EQUAL(QFileInfo(third.directory).fileName().toStdString(), std::string("Other"));
	CHECK(!QFileInfo::exists(second.directory));
	CHECK_EQUAL(int(QDir(songs).entryList(QDir::Dirs|QDir::NoDotAndDotDot).size()), 2);
	CHECK(!write(changed, DrumSamples(), "", songs, dir.filePath("nothing"), third).isEmpty());

	// The list has only the exercises of eProDrums: a real song is never removed
	const QString real = songs+"/Real song";
	QDir().mkpath(real);
	writeFile(real+"/notes.mid", notes);
	writeFile(real+"/song.ini", "[song]\r\nname = Real\r\nartist = Band\r\ncharter = Someone\r\n");
	const QString old = songs+"/Old song";
	QDir().mkpath(old);
	writeFile(old+"/notes.mid", notes);
	writeFile(old+"/song.ini", "[song]\r\nname = Training Song 1\r\nartist = eProDrums\r\ncharter = eProDrums\r\nsong_length = 61000\r\n");
	const std::vector<Info>& infos = list(songs);
	CHECK_EQUAL(int(infos.size()), 3);
	const auto oldInfo = std::find_if(infos.begin(), infos.end(), [](const Info& exercise) {return !exercise.bRecipe;});
	CHECK(oldInfo!=infos.end() && oldInfo->title=="Training Song 1" && std::abs(oldInfo->length-61)<0.001);
	CHECK(!YargExercise::remove(real).isEmpty());
	CHECK(QFileInfo::exists(real+"/notes.mid"));
	CHECK_EQUAL(YargExercise::remove(old).toStdString(), std::string());
	CHECK(!QFileInfo::exists(old));
	CHECK_EQUAL(int(list(songs).size()), 2);

	// An exercise which is being written again is beside the one that it replaces: it is listed once
	const QString replacedDir = list(songs)[0].directory;
	const QString workDir = replacedDir+".new1";
	CHECK(QDir().mkpath(workDir));
	for (const QString& name : QDir(replacedDir).entryList(QDir::Files))
	{
		CHECK(QFile::copy(replacedDir+"/"+name, workDir+"/"+name));
	}
	CHECK_EQUAL(int(list(songs).size()), 2);
	Info work;
	CHECK(YargExercise::read(workDir, work));
	CHECK(QDir(workDir).removeRecursively());

	// Nothing to write
	Recipe empty;
	CHECK(!write(empty, DrumSamples(), "", songs, QString(), third).isEmpty());
	writeFile(dir.filePath("file"), "x");
	CHECK(!write(recipe, DrumSamples(), "", dir.filePath("file/folder"), QString(), third).isEmpty());
	recipe.parts[0].repeatCount = MAX_REPEATS;
	recipe.repeatCount = MAX_REPEATS;
	recipe.tempo = MIN_TEMPO;
	recipe.tempoStep = 0;
	recipe.linkBars = 4;
	recipe.randomCount = MAX_RANDOM;
	CHECK(write(recipe, DrumSamples(), "", songs, QString(), third).contains("too long"));
	CHECK_EQUAL(int(QDir(songs).entryList(QDir::Dirs|QDir::NoDotAndDotDot).size()), 3);

	// The score of the whole exercise, and two bars to hear the sounds
	const QString score = createScore(read.recipe);
	CHECK(score.contains("My: Exercise") && score.contains("\\drummode"));
	const std::vector<float>& demo = renderDemo(DrumSamples(), 120);
	CHECK(std::abs(double(demo.size())/2/OpusFile::RATE-(4+2.5))<0.01);
	CHECK(getEnergy(demo, 0, 0.1)>1 && getEnergy(demo, 3.9, 4.1)>1);
	moveToTrash = moveToTrashBefore;
}

TEST(training, "exercise for YARG: the real bars of a song stay as their author wrote them")
{
	using namespace YargExercise;
	const QString song = QString(SAMPLES_DIR)+"/../tests/songs/four lanes";
	SongChart chart;
	CHECK(SongChart::read(song, chart));
	const SongChart::Track& track = chart.getTrack(SongChart::PRO, SongChart::EXPERT);
	const int firstBar = int(std::floor(chart.getMeasure(track.chords[track.chords.size()/2].time)));
	const SongChart::Measure& first = chart.getMeasureAt(firstBar);
	const SongChart::Measure& second = chart.getMeasureAt(firstBar+1);
	std::vector<std::pair<int, int>> expected; // Tick from the first bar, and pad
	for (const SongChart::Chord& chord : track.chords)
	{
		if (chord.tick>=first.start && chord.tick<second.end)
		{
			for (const SongChart::Note& note : chord.notes)
			{
				expected.push_back({int(std::lround((chord.tick-first.start)*double(RESOLUTION)/chart.getResolution())), note.pad});
			}
		}
	}
	CHECK(expected.size()>4);
	std::sort(expected.begin(), expected.end());

	Part part;
	QString error;
	CHECK(createSongPart(song, "Four", SongChart::EXPERT, firstBar, 2, part, &error));
	CHECK_EQUAL(error.toStdString(), std::string());
	CHECK_EQUAL(part.name.toStdString(), QString("Four, bars %1 and %2").arg(firstBar+1).arg(firstBar+2).toStdString());
	CHECK_EQUAL(part.kind, int(Part::SONG));
	CHECK_EQUAL(int(part.bars.size()), 2);
	CHECK(part.bars[0].bLanes && part.tempo>30);
	std::vector<std::pair<int, int>> written;
	const std::vector<LaneNotes>& partLanes = toLanes(part);
	for (size_t bar=0; bar<2; ++bar)
	{
		for (const LaneNote& note : partLanes[bar])
		{
			written.push_back({int(bar)*part.bars[0].getLength()+note.tick, note.pad});
		}
	}
	std::sort(written.begin(), written.end());
	CHECK(written==expected);
	CHECK(part.getNoteCount()>0 && part.getNoteCount()<=int(expected.size())); // A flam on two pads is one drum

	// In the exercise
	const QTemporaryDir dir;
	Recipe recipe;
	recipe.title = "Bars";
	recipe.tempo = 100;
	recipe.parts = {part};
	QJsonObject json = toJson(recipe);
	Recipe again;
	CHECK(fromJson(QJsonDocument::fromJson(QJsonDocument(json).toJson()).object(), again));
	writeFile(dir.filePath("song/notes.mid"), createMidi(again));
	SongChart exercise;
	CHECK(SongChart::read(dir.filePath("song"), exercise));
	std::vector<std::pair<int, int>> read;
	for (const SongChart::Chord& chord : exercise.getTrack(SongChart::PRO, SongChart::EXPERT).chords)
	{
		for (const SongChart::Note& note : chord.notes)
		{
			read.push_back({int(chord.tick)-part.bars[0].getLength(), note.pad});
		}
	}
	std::sort(read.begin(), read.end());
	CHECK(read==expected);

	// What can not be done
	CHECK(!createSongPart(song, "Four", SongChart::EXPERT, 100000, 2, part, &error));
	CHECK(!error.isEmpty());
	CHECK(!createSongPart(QString(), "Four", SongChart::EXPERT, 0, 2, part, &error));
	CHECK(error.contains("not found"));
	json["version"] = 99;
	CHECK(!fromJson(json, again));
}

TEST(training, "exercise for YARG: an exercise of the list, with its flams, its rolls and its time signature")
{
	using namespace YargExercise;
	Score score;
	const QByteArray notes =
		"music\nwritten 0.0 1 0.0 0 bassdrum\nwritten 0.0 2 0.0 0 closedhihat\nwritten 0.125 3 0.125 0 openhihat\nwritten 0.25 4 0.25 1 snare\nwritten 0.25 5 0.25 0 snare accent\n"
		"written 0.25 6 0.25 0 pedalhihat\nwritten 0.375 7 0.375 0 hightom ghost\nwritten 0.5 8 0.5 0 snare roll=0.25 TremoloEvent\nwritten 0.75 9 0.75 0 cowbell\nwritten 0.75 10 0.75 0 crashcymbal\n"
		"length 1.5\n"
		"score\nsignature 0.0 3 4\ntempo 0.0 96\nnote 1 0.0\nnote 2 0.0\nnote 3 0.125\nnote 4 0.25\nnote 5 0.25\nnote 6 0.25\nnote 7 0.375\nnote 8 0.5\nnote 9 0.75\nnote 10 0.75\n";
	CHECK_EQUAL(score.load("<svg><g id=\"staff\"/></svg>", notes).toStdString(), "");
	Part part;
	CHECK(createScorePart(score, "Three", part));
	CHECK_EQUAL(part.kind, int(Part::EXERCISE));
	CHECK_EQUAL(int(part.bars.size()), 2);
	CHECK_EQUAL(part.bars[0].beatCount, 3);
	CHECK_EQUAL(part.bars[0].getLength(), 3*RESOLUTION);
	CHECK_EQUAL(part.tempo, 96.);
	const auto getText = [](const Bar& bar)
	{
		QStringList texts;
		for (const Note& note : bar.notes)
		{
			texts << QString("%1:%2%3%4%5").arg(note.tick).arg(note.drum).arg(note.force==ACCENT ? ">" : note.force==GHOST ? "o" : "", note.bFlam ? "f" : "", note.bRoll ? "r" : "");
		}
		return texts.join(' ').toStdString();
	};
	CHECK_EQUAL(getText(part.bars[0]), std::string("0:0 0:5 240:6 480:1>f 480:7 720:2o 960:1r 1080:1r 1200:1r 1320:1r"));
	CHECK_EQUAL(getText(part.bars[1]), std::string("0:10")); // The cowbell is not in YARG

	// The roll is a lane for YARG
	Recipe recipe;
	recipe.parts = {part};
	const QTemporaryDir dir;
	writeFile(dir.filePath("song/notes.mid"), createMidi(recipe));
	SongChart chart;
	CHECK(SongChart::read(dir.filePath("song"), chart));
	CHECK_EQUAL(chart.getMeasureAt(1).beatCount, 3);
	const SongChart::Track& track = chart.getTrack(SongChart::PRO, SongChart::EXPERT);
	CHECK_EQUAL(int(std::count_if(track.chords.begin(), track.chords.end(), [](const SongChart::Chord& chord) {return chord.notes[0].bTremolo;})), 4);

	Score empty;
	CHECK(!createScorePart(empty, "Empty", part));
}

TEST(training, "exercise for YARG: the result of each part after a play")
{
	using namespace YargExercise;
	Recipe recipe;
	recipe.parts = {createPart("A", {createNote(0, SNARE), createNote(RESOLUTION, SNARE, NORMAL, true)}, 2), createPart("B", {createNote(0, KICK), createNote(0, HI_HAT), createNote(RESOLUTION, HI_HAT_PEDAL)})};
	recipe.repeatCount = 2;
	SongReport report;
	CHECK(getResults(recipe, report).empty());
	report.bDetailed = true;

	// Bars: count, A, A, count, B, count, A, A, count, B. An extra hit is not a missed note
	report.errors = {{0, 1, SongChart::RED, true}, {0, 2, SongChart::RED, false}, {0, 3, SongChart::RED, true}, {0, 8, SongChart::RED, false}, {0, 8, SongChart::YELLOW, false}, {0, 10, SongChart::KICK, false}};
	std::vector<PartResult> results = getResults(recipe, report);
	CHECK_EQUAL(int(results.size()), 2);
	CHECK_EQUAL(results[0].noteCount, 4*3); // The flam has two pads
	CHECK_EQUAL(results[0].missedCount, 3);
	CHECK_EQUAL(results[0].getPercent(), 75);
	CHECK(!results[0].isGood());
	CHECK_EQUAL(results[1].noteCount, 2*2);
	CHECK_EQUAL(results[1].missedCount, 1);

	// With the Elite Drums, the flam is one note and the pedal is played
	report.mode = SongChart::ELITE;
	report.errors.clear();
	results = getResults(recipe, report);
	CHECK_EQUAL(results[0].noteCount, 4*2);
	CHECK_EQUAL(results[1].noteCount, 2*3);
	CHECK(results[0].isGood() && results[0].getPercent()==100);
}

TEST(training, "exercises of a pattern")
{
	FakeHistory history;
	SongAnalysis::WeakPattern pattern;
	QString error;
	CHECK(PatternTraining::createExercises(pattern, history.data, &error).empty());
	CHECK(!error.isEmpty());
	pattern.pattern = SongPattern::fromKey(FILL_PATTERN);
	pattern.note = 2;
	pattern.tempo = 120;
	pattern.cause = SongAnalysis::READING;
	const std::vector<SongPassage::Exercise>& exercises = PatternTraining::createExercises(pattern, history.data);
	CHECK_EQUAL(int(exercises.size()), 3);
	CHECK_EQUAL(exercises[1].name.toStdString(), std::string("2. Read the pads"));
	CHECK(exercises[0].tempo<120);
	for (const SongPassage::Exercise& exercise : exercises)
	{
		CHECK(exercise.text.contains("Goal: 90 % at 120 bpm"));
	}
	pattern.cause = SongAnalysis::SPEED;
	CHECK_EQUAL(int(PatternTraining::createExercises(pattern, history.data).size()), 2);

	// Same rhythm, other pads
	const PatternTraining::Bars& bars = PatternTraining::createReading(pattern.pattern);
	CHECK_EQUAL(int(bars.size()), 4);
	std::set<int> pads;
	for (const SongPassage::PatternNote& note : bars[1])
	{
		pads.insert(note.pad);
		CHECK_EQUAL(note.position%12, 0);
	}
	CHECK(pads.size()>=3);
	CHECK(PatternTraining::createReading(SongPattern::fromKey(KICK_PATTERN)).empty());

	// In a groove, a drum on the last sixteenth note of a beat is never followed by a drum under a cymbal: one hand would hit twice in a row
	const auto getClashCount = [](const PatternTraining::Bars& groove)
	{
		const int BEAT = SongPattern::BEAT;
		const int length = int(groove.size())*4*BEAT;
		const auto isDrum = [](int pad) {return pad==SongChart::RED || SongPattern::isTom(pad);};
		std::set<int> lateDrums; // Beats, in the whole groove
		std::map<int, std::pair<bool, bool>> starts; // Drum and cymbal at the beginning of each beat
		for (size_t i=0; i<groove.size(); ++i)
		{
			for (const SongPassage::PatternNote& note : groove[i])
			{
				const int position = int(i)*4*BEAT+note.position;
				if (isDrum(note.pad) && position%BEAT>=BEAT-BEAT/4)
				{
					lateDrums.insert(position/BEAT);
				}
				if (position%BEAT==0)
				{
					starts[position/BEAT].first = starts[position/BEAT].first || isDrum(note.pad);
					starts[position/BEAT].second = starts[position/BEAT].second || SongPattern::isCymbal(note.pad);
				}
			}
		}
		int count = 0;
		for (int beat : lateDrums)
		{
			const std::pair<bool, bool>& next = starts[(beat+1)%(length/BEAT)]; // The groove is played again
			count += next.first && next.second ? 1 : 0;
		}
		return count;
	};
	const SongPattern late = SongPattern::fromKey("0.0 0.6 24.1 24.6 36.1"); // Ride on the beat, the snare on the last sixteenth note
	CHECK(!late.isFill());
	const PatternTraining::Bars& lateGroove = PatternTraining::createGroove(late);
	CHECK_EQUAL(int(lateGroove.size()), 4);
	CHECK_EQUAL(getClashCount(lateGroove), 0);
	const auto countPatterns = [](const SongPassage::PatternBar& bar) {return int(std::count_if(bar.begin(), bar.end(), [](const SongPassage::PatternNote& note) {return note.position%SongPattern::BEAT==36;}));};
	CHECK_EQUAL(countPatterns(lateGroove[0]), 0);
	CHECK_EQUAL(countPatterns(lateGroove[1]), 1);
	CHECK_EQUAL(countPatterns(lateGroove[3]), 2);
	CHECK_EQUAL(getClashCount(PatternTraining::createGroove(SongPattern::fromKey(KICK_PATTERN))), 0);
	CHECK_EQUAL(getClashCount(PatternTraining::createGroove(SongPattern::fromKey(FILL_PATTERN))), 0);
	CHECK_EQUAL(getClashCount({{{36, SongChart::RED, false}, {48, SongChart::RED, false}, {48, SongChart::BLUE_CYMBAL, false}}}), 1); // What is not wanted
}

TEST(training, "states and reviews of a pattern")
{
	const auto get = [](const SongHistory::Practice& practice, const std::vector<Statistics::Attempt>& attempts, const SongAnalysis::Plays& plays=SongAnalysis::Plays(), const QString& kit=QString())
	{
		return PatternTraining::getProgress(practice, attempts, plays, kit, TODAY);
	};
	const SongHistory::Practice& practice = createPractice(30);
	CHECK_EQUAL(get(practice, {}).state, int(PatternTraining::TO_WORK_ON));
	CHECK(!get(practice, {}).review.isValid());
	CHECK_EQUAL(get(practice, {createAttempt("a", 20, false)}).state, int(PatternTraining::IN_PROGRESS));
	CHECK_EQUAL(get(practice, {createAttempt("other", 20, true)}).state, int(PatternTraining::TO_WORK_ON));

	// 1, 3 then 7 days later. A review which is too early changes nothing
	std::vector<Statistics::Attempt> attempts = {createAttempt("a", 20, true)};
	CHECK(!get(practice, attempts).review.isValid()); // The other exercise is not done
	attempts.push_back(createAttempt("a", 19, true));
	CHECK(!get(practice, attempts).review.isValid());
	attempts.push_back(createAttempt("b", 19, true)); // Learned today, the days before do not count
	CHECK(get(practice, attempts).review==TODAY.addDays(-18));
	attempts.push_back(createAttempt("b", 18, true));
	CHECK(get(practice, attempts).review==TODAY.addDays(-15));
	attempts.push_back(createAttempt("a", 17, true));
	CHECK(get(practice, attempts).review==TODAY.addDays(-15));
	attempts.push_back(createAttempt("a", 15, true));
	CHECK(get(practice, attempts).review==TODAY.addDays(-8));
	CHECK_EQUAL(get(practice, attempts).doneCount, 2);
	CHECK_EQUAL(get(practice, attempts).state, int(PatternTraining::TO_CONFIRM));
	attempts.push_back(createAttempt("a", 7, false));
	CHECK(get(practice, attempts).review==TODAY.addDays(-6)); // Sooner after a failure
	CHECK_EQUAL(get(practice, attempts, SongAnalysis::Plays(), "Another kit").state, int(PatternTraining::TO_WORK_ON));

	// The songs decide
	const auto play = [&](double rate)
	{
		FakeHistory history;
		for (const char* szSong : {"A", "B", "C"})
		{
			history.addSong(szSong, "Rock", 3, 120);
			SongHistory::Play& rPlay = history.addPlay(szSong, 3, 95);
			history.addRow(rPlay, "0.0 0.5 24.5", SongBeats::MEDIUM, 200, {0.05, 0.05, 0.05});
			history.addRow(rPlay, KICK_PATTERN, SongBeats::MEDIUM, 40, {0.04, 0.04, rate});
		}
		SongAnalysis::Filter filter;
		filter.today = TODAY;
		return get(practice, attempts, SongAnalysis::select(history.data, filter));
	};
	CHECK_EQUAL(play(0.04).state, int(PatternTraining::ACQUIRED));
	CHECK(play(0.04).songs.noteCount>0);
	CHECK(play(0.95).state!=int(PatternTraining::ACQUIRED));
}

TEST(training, "a setlist is a playlist of YARG")
{
	const QTemporaryDir dir;
	const QString edition = dir.filePath("release");
	SongHistory::Setlist setlist = createSetlist(QString::fromUtf8("My \xC3\xA9vening: a very long setlist"));
	CHECK(!YargPlaylist::write(edition, setlist).isEmpty()); // No YARG there
	CHECK(!YargPlaylist::write(QString(), setlist).isEmpty());

	// Playlists of the user, and one which only has the same identifier
	const QString favorites = edition+"/playlists/favorites.json";
	const QString other = edition+"/playlists/Other.12345678.json";
	const QByteArray otherText = QJsonDocument(QJsonObject{{"Name", "Other"}, {"Author", "Me"}, {"Id", setlist.id}, {"SongHashes", QJsonArray{"AA"}}}).toJson();
	writeFile(favorites, "{\"Name\": \"Favorites\"}");
	writeFile(other, otherText);

	int count = 0;
	CHECK_EQUAL(YargPlaylist::write(edition, setlist, &count).toStdString(), std::string());
	CHECK_EQUAL(count, 2); // The other one has no checksum
	const QString path = edition+"/playlists/"+YargPlaylist::getFileName(setlist);
	CHECK_EQUAL(YargPlaylist::getFileName(setlist).toStdString(), "My__vening__a_very_l."+setlist.id.left(8).toStdString()+".json");
	const QJsonObject object = QJsonDocument::fromJson(readFile(path)).object();
	CHECK_EQUAL(object["Name"].toString().toStdString(), setlist.name.toStdString());
	CHECK(object["SongHashes"].toArray()==QJsonArray({"0A1B", "FF00"}));
	CHECK_EQUAL(object["Count"].toInt(), 2);
	CHECK(object["Ephemeral"].isBool() && !object["Ephemeral"].toBool());

	// Another name: the old file is not kept
	setlist.name = "New";
	CHECK_EQUAL(YargPlaylist::write(edition, setlist).toStdString(), std::string());
	CHECK(!QFileInfo::exists(path));
	CHECK_EQUAL(int(YargPlaylist::find(edition, setlist).size()), 1);
	CHECK_EQUAL(YargPlaylist::remove(edition, setlist).toStdString(), std::string());
	CHECK(YargPlaylist::find(edition, setlist).isEmpty());
	CHECK(readFile(favorites)=="{\"Name\": \"Favorites\"}");
	CHECK(readFile(other)==otherText);
	CHECK_EQUAL(int(QDir(edition+"/playlists").entryList(QDir::Files).size()), 2);

	// A file of somebody else with the same name is not replaced
	const QString same = edition+"/playlists/"+YargPlaylist::getFileName(setlist);
	writeFile(same, "{}");
	CHECK(!YargPlaylist::write(edition, setlist).isEmpty());
	CHECK(readFile(same)=="{}");

	setlist.items = {setlist.items[1]};
	CHECK(!YargPlaylist::write(edition, setlist).isEmpty());
}
