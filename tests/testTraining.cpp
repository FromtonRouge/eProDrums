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
#include "Test.h"
#include "TrainingSong.h"
#include "YargPlaylist.h"

#include <QtCore/QDir>
#include <QtCore/QFile>
#include <QtCore/QJsonArray>
#include <QtCore/QJsonDocument>
#include <QtCore/QJsonObject>
#include <QtCore/QTemporaryDir>

#include <cmath>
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

TEST(training, "song made with the patterns of the user")
{
	const QTemporaryDir dir;
	TrainingSong::Options options;
	options.title = "My: Song";
	options.tempo = 150;
	options.patterns = {SongPattern::fromKey(KICK_PATTERN), SongPattern::fromKey(FILL_PATTERN)};
	options.confusions = {{SongChart::YELLOW, SongChart::BLUE}, {SongChart::YELLOW_CYMBAL, SongChart::BLUE_CYMBAL}};
	options.fillCount = 3;
	const std::vector<TrainingSong::Section>& sections = TrainingSong::createSections(options);
	CHECK_EQUAL(int(sections.size()), 6);
	CHECK_EQUAL(sections[0].name.toStdString(), std::string("Kick on the last sixteenth"));
	CHECK_EQUAL(sections[2].name.toStdString(), std::string("Hi-hat or Ride"));
	CHECK_EQUAL(sections[3].name.toStdString(), std::string("Fill 1"));
	CHECK(TrainingSong::createSections(options)[5].bars.size()==6);

	TrainingSong::Result result;
	const QString songs = dir.filePath("Songs/YARG");
	CHECK_EQUAL(TrainingSong::write(options, DrumSamples(), songs, result).toStdString(), std::string());
	CHECK_EQUAL(QFileInfo(result.directory).fileName().toStdString(), std::string("My_ Song"));
	const SongInfo& info = SongInfo::read(result.directory);
	CHECK_EQUAL(info.charter.toStdString(), std::string(SongHistory::CHARTER));

	// The same notes as in YARG
	SongChart chart;
	CHECK(SongChart::read(result.directory, chart));
	const SongChart::Track& track = chart.getTrack(SongChart::PRO, SongChart::EXPERT);
	int noteCount = 0;
	std::set<int> pads;
	for (const SongChart::Chord& chord : track.chords)
	{
		noteCount += int(chord.notes.size());
		for (const SongChart::Note& note : chord.notes)
		{
			pads.insert(note.pad);
		}
	}
	CHECK_EQUAL(noteCount, result.noteCount);
	CHECK(pads.size()>=7); // The first fills do not use the floor tom
	CHECK(std::abs(track.chords[0].time-4*60./150)<0.001); // After the empty bar
	CHECK(std::abs(track.chords.back().time+4*60./150+1-result.length)<0.001);

	// One file for each part of the drum kit, all with the same length
	std::map<QString, std::vector<float>> sounds;
	for (const char* szName : {"song", "drums_1", "drums_2", "drums_3", "drums_4"})
	{
		CHECK(OpusFile::read(readFile(QDir(result.directory).filePath(QString(szName)+".opus")), sounds[szName]));
		CHECK(std::abs(double(sounds[szName].size())/2/OpusFile::RATE-result.length)<0.01);
	}
	const double start = track.chords[0].time;
	CHECK(getEnergy(sounds["drums_1"], 0, start-0.01)<0.001);
	CHECK(getEnergy(sounds["drums_1"], start, start+0.1)>1);
	CHECK(getEnergy(sounds["song"], 0, 0.05)>0.1);

	// Nothing is replaced
	const QByteArray notes = readFile(result.directory+"/notes.mid");
	TrainingSong::Result second;
	options.patterns.clear();
	options.confusions.clear();
	options.fillCount = 1;
	CHECK_EQUAL(TrainingSong::write(options, DrumSamples(), songs, second).toStdString(), std::string());
	CHECK_EQUAL(QFileInfo(second.directory).fileName().toStdString(), std::string("My_ Song 2"));
	CHECK(readFile(result.directory+"/notes.mid")==notes);
	CHECK(readFile(second.directory+"/song.ini").contains("name = My: Song 2\r\n"));

	options.fillCount = 0;
	CHECK(!TrainingSong::write(options, DrumSamples(), songs, second).isEmpty());
	CHECK_EQUAL(int(QDir(songs).entryList(QDir::Dirs|QDir::NoDotAndDotDot).size()), 2);
	writeFile(dir.filePath("file"), "x");
	options.fillCount = 1;
	CHECK(!TrainingSong::write(options, DrumSamples(), dir.filePath("file/folder"), second).isEmpty());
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
