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

#include "ConFile.h"
#include "SongReport.h"
#include "Test.h"

#include <QtCore/QDir>
#include <QtCore/QFile>
#include <QtCore/QJsonArray>
#include <QtCore/QJsonDocument>
#include <QtCore/QTemporaryDir>

#include <algorithm>
#include <cmath>
#include <functional>
#include <iostream>
#include <map>
#include <random>

namespace
{
	const QString SONGS(TEST_SONGS_DIR);

	/// Written by the engine of YARG, version 0.14: the song is played by its own rules
	struct Expected
	{
		int										rightCount = 0;
		int										noteCount = 0;
		int										extraHitCount = 0;
		int										longestStreak = 0;
		std::map<std::pair<int, int>, double>	offsets;	///< Tick and pad of the right notes. In ms
		std::map<std::pair<int, int>, bool>		notes;
		std::vector<double>						extraHits;	///< In ms

		explicit Expected(const QString& path)
		{
			QFile file(path);
			CHECK(file.open(QIODevice::ReadOnly));
			while (!file.atEnd())
			{
				const QStringList words = QString::fromLatin1(file.readLine()).simplified().split(' ');
				if (words[0]=="S")
				{
					rightCount = words[1].toInt();
					noteCount = words[2].toInt();
					extraHitCount = words[3].toInt();
					longestStreak = words[4].toInt();
				}
				else if (words[0]=="N")
				{
					const std::pair<int, int> key(words[1].toInt(), words[2].toInt());
					notes[key] = words[3]=="1";
					offsets[key] = words[4].toDouble();
				}
				else if (words[0]=="X")
				{
					extraHits.push_back(words[1].toDouble());
				}
			}
		}
	};

	SongResult getResult(const YargReplay& replay, const QString& replayPath)
	{
		const YargReplay::Player& player = replay.players[0];
		SongResult result;
		result.song = replay.song;
		result.score = player.score;
		result.rightCount = player.rightCount;
		result.noteCount = player.noteCount;
		result.extraHitCount = player.extraHitCount;
		result.instrument = player.instrument;
		result.difficulty = player.difficulty;
		result.percent = 100.*player.rightCount/player.noteCount;
		result.replayPath = replayPath;
		return result;
	}

	/// Package for Rock Band, with a song in each file. The blocks are in any order if they do not follow each other
	class PackageWriter
	{
	public:
		PackageWriter(bool bContiguous, int shift):_bContiguous(bContiguous), _shift(shift), _count(0) {}

		void add(const QString& name, const QByteArray& data, int parent)
		{
			const int count = (data.size()+BLOCK-1)/BLOCK;
			std::vector<int> blocks;
			for (int i=0; i<count; ++i)
			{
				blocks.push_back(FIRST+_count+i);
			}
			_count += count;
			if (!_bContiguous)
			{
				std::shuffle(blocks.begin(), blocks.end(), std::mt19937(3));
			}
			for (int i=0; i<count; ++i)
			{
				write(getPosition(blocks[i]), data.mid(i*BLOCK, BLOCK));
				const int next = i+1<count ? blocks[i+1] : 0xFFFFFF;
				write(getPosition(blocks[i])-(blocks[i]%170+1)*BLOCK+(blocks[i]%170)*0x18+0x15, getBytes(next, 3, true));
			}
			addEntry(name, count>0 ? blocks[0] : 0, count, data.size(), parent, data.isEmpty() ? 0x80 : _bContiguous ? 0x40 : 0);
		}

		void save(const QString& path)
		{
			write(0, "CON ");
			write(0x340, getBytes(_shift ? 0x971A : 0xAD0E, 4, true));
			write(0x37C, getBytes(1, 2, false));
			write(0x37E, getBytes(0, 3, false));
			write(getPosition(0), _entries);
			QFile file(path);
			CHECK(file.open(QIODevice::WriteOnly));
			file.write(_data);
		}

	private:
		static const int BLOCK = 0x1000;
		static const int FIRST = 150; // The songs have blocks before and after the second table

		static QByteArray getBytes(int value, int size, bool bBigEndian)
		{
			QByteArray result;
			for (int i=0; i<size; ++i)
			{
				result += char(value>>(8*(bBigEndian ? size-1-i : i)));
			}
			return result;
		}

		int getPosition(int block) const {return 0xC000+(block+(block>=170 ? (block/170+1)<<_shift : 0))*BLOCK;}

		void addEntry(const QString& name, int start, int count, int size, int parent, int flags)
		{
			QByteArray entry = name.toLatin1().leftJustified(0x28, 0);
			entry += char(flags|name.size());
			entry += getBytes(count, 3, false)+getBytes(count, 3, false)+getBytes(start, 3, false)+getBytes(parent, 2, true)+getBytes(size, 4, true)+QByteArray(8, 0);
			CHECK_EQUAL(int(entry.size()), 0x40);
			_entries += entry;
		}

		void write(int position, const QByteArray& data)
		{
			if (_data.size()<position+data.size())
			{
				_data.append(QByteArray(position+data.size()-_data.size(), 0));
			}
			_data.replace(position, data.size(), data);
		}

		QByteArray	_data;
		QByteArray	_entries;
		bool		_bContiguous;
		int			_shift;
		int			_count;
	};

	const char* const SIMPLE_CHART = R"([Song]
{
  Resolution = 192
}
[SyncTrack]
{
  0 = TS 4
  0 = B 120000
}
[Events]
{
  1536 = E "section Verse 1"
  4608 = E "section Chorus"
}
[ExpertDrums]
{
%1}
)";

	/// A quarter note on the snare for each beat, 120 bpm, and the bass drum on the first one
	SongChart createSimpleChart(const QTemporaryDir& dir, int bars)
	{
		QString notes;
		for (int i=0; i<4*bars; ++i)
		{
			notes += QString("  %1 = N 1 0\n").arg(i*192);
			notes += i%4==0 ? QString("  %1 = N 0 0\n").arg(i*192) : QString();
		}
		QFile file(dir.filePath("notes.chart"));
		CHECK(file.open(QIODevice::WriteOnly));
		file.write(QString(SIMPLE_CHART).arg(notes).toUtf8());
		file.close();
		SongChart chart;
		QString error;
		CHECK(SongChart::read(dir.path(), chart, &error));
		CHECK_EQUAL(error.toStdString(), std::string());
		return chart;
	}

	YargReplay createReplay(const std::vector<YargReplay::Hit>& hits, int rightCount, int noteCount, int extraHitCount, int streak)
	{
		YargReplay::Player player;
		player.instrument = 21;
		player.difficulty = SongChart::EXPERT;
		player.window.max = player.window.min = 0.14;
		player.rightCount = rightCount;
		player.noteCount = noteCount;
		player.extraHitCount = extraHitCount;
		player.longestStreak = streak;
		player.hits = hits;
		YargReplay replay;
		replay.players.push_back(player);
		return replay;
	}
}

TEST(song, "same judgement as the engine of YARG")
{
	int count = 0;
	for (const QString& name : QDir(SONGS).entryList(QDir::Dirs|QDir::NoDotAndDotDot))
	{
		const QDir dir(SONGS+"/"+name);
		const QString package = dir.filePath("song_rb3con"); // Made by Onyx, with its close notes
		const QString path = QFile::exists(package) ? package : dir.path();
		SongChart chart;
		QString error;
		CHECK(SongChart::read(path, chart, &error));
		CHECK_EQUAL(error.toStdString(), std::string());
		for (const QString& replayName : dir.entryList({"*.replay"}))
		{
			std::cout << "    " << name.toStdString() << ", " << replayName.toStdString() << std::endl;
			++count;
			YargReplay replay;
			CHECK(YargReplay::read(dir.filePath(replayName), replay, &error));
			CHECK_EQUAL(int(replay.players.size()), 1);
			CHECK_EQUAL(replay.songChecksum.toHex().toStdString(), SongChart::computeChecksum(path).toHex().toStdString());
			const YargReplay::Player& player = replay.players[0];
			const Expected expected(dir.filePath(QString(replayName).replace(".replay", ".txt")));
			CHECK_EQUAL(player.rightCount, expected.rightCount);
			CHECK_EQUAL(player.noteCount, expected.noteCount);
			CHECK_EQUAL(player.extraHitCount, expected.extraHitCount);
			CHECK_EQUAL(player.longestStreak, expected.longestStreak);

			const SongChart::Track& track = chart.getTrack(SongChart::Mode(player.instrument-20), player.difficulty, player.bAllActivators, player.bKicks);
			const SongPlay& play = SongPlay::compute(chart, track, player);
			CHECK(play.isExact(player));
			int noteCount = 0;
			for (const SongPlay::Note& note : play.notes)
			{
				const std::pair<int, int> key(int(track.chords[note.chord].tick), note.pad);
				const auto it = expected.notes.find(key);
				if (it==expected.notes.end())
				{
					CHECK(note.state==SongPlay::GIVEN || note.state==SongPlay::FREE); // Not in the log of the engine
					continue;
				}
				++noteCount;
				CHECK_EQUAL(note.state!=SongPlay::MISSED, it->second);
				if (note.state==SongPlay::RIGHT)
				{
					CHECK(std::abs(note.offset-expected.offsets.at(key))<0.01);
				}
			}
			CHECK_EQUAL(noteCount, int(expected.notes.size()));
			CHECK_EQUAL(play.extraHits.size(), expected.extraHits.size());
			for (size_t i=0; i<play.extraHits.size(); ++i)
			{
				CHECK(std::abs(1000*play.extraHits[i].time-expected.extraHits[i])<0.01);
			}

			// The groups of the report have all the notes and all the errors
			const SongReport& report = SongReport::create(getResult(replay, dir.filePath(replayName)), path);
			CHECK_EQUAL(report.problem.toStdString(), std::string());
			CHECK(report.bDetailed);
			CHECK_EQUAL(report.longestStreak, player.longestStreak);
			SongReport::Group pads;
			SongReport::Group parts;
			for (const SongReport::Pad& pad : report.pads)
			{
				pads.rightCount += pad.rightCount;
				pads.noteCount += pad.noteCount;
				pads.extraHitCount += pad.extraHitCount;
				CHECK(report.getPadName(pad.pad)!="Other pad");
			}
			for (const SongReport::Part& part : report.parts)
			{
				parts.rightCount += part.rightCount;
				parts.noteCount += part.noteCount;
				parts.extraHitCount += part.extraHitCount;
			}
			CHECK_EQUAL(pads.noteCount, parts.noteCount);
			CHECK_EQUAL(pads.rightCount, parts.rightCount);
			CHECK_EQUAL(pads.extraHitCount, player.extraHitCount);
			CHECK_EQUAL(parts.extraHitCount, player.extraHitCount);
			CHECK_EQUAL(int(report.errors.size()), pads.getErrorCount());
			CHECK(std::is_sorted(report.errors.begin(), report.errors.end(), [](const SongReport::Error& a, const SongReport::Error& b) {return a.time<b.time;}));
			CHECK(!report.passages.empty() && report.passages.size()<=3);
			for (const SongReport::Passage& passage : report.passages)
			{
				CHECK(passage.lastBar>=passage.firstBar && passage.lastBar<passage.firstBar+4);
				CHECK(passage.getErrorCount()<=report.passages[0].getErrorCount());
				CHECK_EQUAL(passage.getErrorCount(), int(std::count_if(report.errors.begin(), report.errors.end(), [&](const SongReport::Error& error) {return error.bar>=passage.firstBar && error.bar<=passage.lastBar;})));
			}
			CHECK(!report.getAdvice().isEmpty());
			CHECK_EQUAL(report.toJson()["error_count"].toInt(), pads.getErrorCount());
		}
	}
	CHECK_EQUAL(count, 13);
}

TEST(song, "bars, parts and timing of the report")
{
	const QTemporaryDir dir;
	const SongChart& chart = createSimpleChart(dir, 8);
	CHECK_EQUAL(chart.getTrack(SongChart::PRO, SongChart::EXPERT).getNoteCount(), 40);
	CHECK_EQUAL(chart.getTrack(SongChart::PRO, SongChart::HARD).getNoteCount(), 0);

	// 20 ms late. Two notes are missed in the bars 3 and 4, an extra hit is in the bar 7
	std::vector<YargReplay::Hit> hits;
	for (int i=0; i<32; ++i)
	{
		if (i%4==0)
		{
			hits.push_back({0.5*i+0.01, SongChart::KICK, 1});
		}
		if (i!=9 && i!=14)
		{
			hits.push_back({0.5*i+0.02, SongChart::RED, 1});
		}
		if (i==25)
		{
			hits.push_back({0.5*i+0.25, SongChart::BLUE, 0.5});
		}
	}
	YargReplay replay = createReplay(hits, 38, 40, 1, 14);
	SongResult result = getResult(replay, "");
	SongReport report = SongReport::create(result, chart, replay);
	CHECK_EQUAL(report.problem.toStdString(), std::string());
	CHECK(report.bDetailed);
	CHECK_EQUAL(int(report.pads.size()), 3);
	CHECK_EQUAL(report.getPadName(report.pads[1].pad).toStdString(), std::string("Snare"));
	CHECK_EQUAL(report.pads[1].noteCount, 32);
	CHECK_EQUAL(report.pads[1].rightCount, 30);
	CHECK(std::abs(report.pads[1].timing.average-20)<0.01);
	CHECK(report.pads[1].timing.deviation<0.01);
	CHECK(std::abs(report.pads[0].timing.average-10)<0.01);
	CHECK_EQUAL(report.pads[2].extraHitCount, 1);
	CHECK_EQUAL(int(report.errors.size()), 3);
	CHECK_EQUAL(report.errors[0].bar, 3);
	CHECK_EQUAL(report.errors[1].bar, 4);
	CHECK_EQUAL(report.errors[2].bar, 7);
	CHECK(report.errors[2].bExtraHit);
	CHECK_EQUAL(int(report.parts.size()), 3);
	CHECK_EQUAL(report.parts[0].noteCount, 10); // Two bars before the verse
	CHECK_EQUAL(report.parts[1].name.toStdString(), std::string("Verse 1"));
	CHECK_EQUAL(report.parts[1].getMissedCount(), 2);
	CHECK_EQUAL(report.parts[2].extraHitCount, 1);
	CHECK_EQUAL(int(report.passages.size()), 1);
	const QStringList advice = report.getAdvice();
	CHECK_EQUAL(advice.value(0).toStdString(), std::string("Bars 3 to 4 (Verse 1): 2 missed notes."));
	CHECK(advice.value(1).startsWith("You are 18 ms late on average"));
	CHECK_EQUAL(advice.size(), 2);

	// A faster song: the times of the drummer are shorter
	replay.speed = 2;
	CHECK(std::abs(SongReport::create(result, chart, replay).pads[1].timing.average-10)<0.01);
	replay.speed = 1;

	// Everything is right
	hits.clear();
	for (int i=0; i<32; ++i)
	{
		hits.push_back({0.5*i, SongChart::RED, 1});
		if (i%4==0)
		{
			hits.push_back({0.5*i+0.001, SongChart::KICK, 1});
		}
	}
	replay = createReplay(hits, 40, 40, 0, 40);
	report = SongReport::create(getResult(replay, ""), chart, replay);
	CHECK(report.bDetailed);
	CHECK(report.passages.empty());
	CHECK_EQUAL(report.getAdvice().join("|").toStdString(), std::string("Nothing: all the notes are right, without an extra hit."));

	// Another count than in YARG: nothing is displayed instead of wrong numbers
	replay = createReplay(hits, 39, 40, 0, 39);
	report = SongReport::create(getResult(replay, ""), chart, replay);
	CHECK(!report.bDetailed);
	CHECK(report.problem.contains("rule which is not known"));
	CHECK(report.isValid());
	CHECK(report.getAdvice().isEmpty());
	CHECK_EQUAL(report.toJson()["detailed"].toBool(true), false);

	// The replay of somebody else
	result = getResult(replay, "");
	result.score = 5;
	CHECK(SongReport::create(result, chart, replay).problem.contains("not the one of this result"));
}

TEST(song, "folder of a song")
{
	const QTemporaryDir dir;
	const QString replayPath = SONGS+"/chart/fourlanedrums-expert-2.replay";
	YargReplay replay;
	CHECK(YargReplay::read(replayPath, replay));
	SongResult result = getResult(replay, replayPath);
	result.editionDirectory = dir.filePath("yarg");
	CHECK(SongReport::getSongDirectories(result.editionDirectory).isEmpty());
	CHECK(SongReport::create(result).problem.contains("not found"));

	const auto copy = [&](const QString& name)
	{
		CHECK(QDir().mkpath(dir.filePath(name)));
		CHECK(QFile::copy(SONGS+"/chart/notes.chart", dir.filePath(name)+"/notes.chart"));
	};
	QDir().mkpath(result.editionDirectory);
	QFile settings(result.editionDirectory+"/settings.json");
	CHECK(settings.open(QIODevice::WriteOnly));
	settings.write(QJsonDocument(QJsonObject{{"SongFolders", QJsonArray{dir.filePath("songs")}}}).toJson());
	settings.close();
	CHECK(SongReport::create(result, SONGS+"/five lanes").problem.contains("not found"));

	// Any name, or the name of the song first
	copy("songs/a/pack/unknown");
	SongReport report = SongReport::create(result, SONGS+"/five lanes");
	CHECK(report.bDetailed);
	CHECK(report.songPath.endsWith("songs/a/pack/unknown"));
	copy("songs/z/Nobody - "+replay.song.toUpper());
	CHECK(SongReport::create(result).songPath.contains("songs/z/"));

	// Another version of the song: its notes are not the same
	for (const char* szName : {"songs/a/pack/unknown", "songs/z/Nobody - "})
	{
		const QString path = dir.filePath(szName)+(QString(szName).endsWith("- ") ? replay.song.toUpper() : QString())+"/notes.chart";
		QFile file(path);
		CHECK(file.open(QIODevice::Append));
		file.write("\n");
	}
	report = SongReport::create(result);
	CHECK(!report.bDetailed);
	CHECK(report.problem.contains("not found"));

	result.instrument = 23;
	CHECK(SongReport::create(result).problem.contains("instrument"));
	result.instrument = 20;
	result.replayPath.clear();
	CHECK(SongReport::create(result).problem.contains("not saved a replay"));
}

TEST(song, "packages for Rock Band")
{
	const auto load = [](const QString& path)
	{
		QFile file(path);
		CHECK(file.open(QIODevice::ReadOnly));
		return file.readAll();
	};
	const QByteArray first = load(SONGS+"/five lanes/notes.mid");
	const QByteArray second = load(SONGS+"/four lanes/notes.mid");
	const QString replayPath = SONGS+"/four lanes/prodrums-expert-0.replay";
	YargReplay replay;
	CHECK(YargReplay::read(replayPath, replay));
	for (const bool bContiguous : {true, false})
	{
		for (const int shift : {0, 1})
		{
			const QTemporaryDir dir;
			const QString path = dir.filePath("songs/My pack_rb3con"); // Without an extension
			CHECK(QDir(dir.path()).mkpath("songs"));
			CHECK(QDir(dir.path()).mkpath("yarg"));
			PackageWriter writer(bContiguous, shift);
			writer.add("songs", "", -1);
			writer.add("a", "", 0);
			writer.add("b", "", 0);
			writer.add("songs.dta", QByteArray(5000, 'x'), 0);
			writer.add("a.mid", first, 1);
			writer.add("a.mogg", QByteArray(60000, 'y'), 1);
			writer.add("b.mid", second, 2);
			writer.save(path);

			ConFile file(path);
			CHECK(file.open());
			CHECK_EQUAL(file.getMidiNames().join("|").toStdString(), std::string("songs/a/a.mid|songs/b/b.mid"));
			CHECK(file.read("songs/a/a.mid")==first);
			CHECK(file.read("songs/b/b.mid")==second);
			CHECK(file.read("songs/songs.dta")==QByteArray(5000, 'x'));
			CHECK(file.read("songs/a").isEmpty());
			CHECK(file.read("nothing").isEmpty());

			// The right song of the package
			CHECK_EQUAL(SongChart::findSong(path, replay.songChecksum).toStdString(), (path+"/songs/b/b.mid").toStdString());
			CHECK(SongChart::findSong(path, QByteArray(20, 'a')).isEmpty());
			CHECK(SongChart::findSong(path, QByteArray()).isEmpty());
			CHECK(SongChart::computeChecksum(path+"/songs/b/b.mid")==replay.songChecksum);
			SongResult result = getResult(replay, replayPath);
			SongReport report = SongReport::create(result, path); // YARG gives the package
			CHECK_EQUAL(report.problem.toStdString(), std::string());
			CHECK(report.bDetailed);

			// Found with the settings of YARG
			result.editionDirectory = dir.filePath("yarg");
			QFile settings(result.editionDirectory+"/settings.json");
			CHECK(settings.open(QIODevice::WriteOnly));
			settings.write(QJsonDocument(QJsonObject{{"SongFolders", QJsonArray{dir.filePath("songs")}}}).toJson());
			settings.close();
			report = SongReport::create(result);
			CHECK(report.bDetailed);
			CHECK_EQUAL(report.songPath.toStdString(), (path+"/songs/b/b.mid").toStdString());
			SongChart chart;
			CHECK(SongChart::read(path, chart)); // The first one
			QString error;
			CHECK(!SongChart::read(path+"/songs/c/c.mid", chart, &error));
			CHECK(error.contains("no song"));
		}
	}
}

TEST(song, "damaged files")
{
	const QTemporaryDir dir;
	SongChart chart;
	YargReplay replay;
	QString error;
	CHECK(!SongChart::read(dir.path(), chart, &error));
	CHECK(!error.isEmpty());
	CHECK(SongChart::computeChecksum(dir.path()).isEmpty());
	CHECK(SongChart::findNotes(dir.path()).isEmpty());

	// Cut, or with wrong bytes: never a crash
	const auto damage = [&](const QString& source, const QString& target, const std::function<void()>& read)
	{
		QFile file(source);
		CHECK(file.open(QIODevice::ReadOnly));
		const QByteArray data = file.readAll();
		for (int i=0; i<60; ++i)
		{
			QByteArray wrong = data;
			if (i%2==0)
			{
				wrong.truncate(data.size()*i/60);
			}
			else
			{
				for (int j=0; j<20; ++j)
				{
					wrong[(i*7919+j*104729)%wrong.size()] = char(i*37+j*11);
				}
			}
			QFile output(target);
			CHECK(output.open(QIODevice::WriteOnly));
			output.write(wrong);
			output.close();
			read();
		}
		CHECK(QFile::remove(target));
	};
	int trackCount = 0;
	const auto readChart = [&]()
	{
		if (SongChart::read(dir.path(), chart))
		{
			for (int mode=0; mode<3; ++mode)
			{
				trackCount += !chart.getTrack(SongChart::Mode(mode), SongChart::EXPERT_PLUS).chords.empty();
			}
		}
	};
	damage(SONGS+"/four lanes/notes.mid", dir.filePath("notes.mid"), readChart);
	damage(SONGS+"/chart/notes.chart", dir.filePath("notes.chart"), readChart);
	CHECK(trackCount>0);
	damage(SONGS+"/chart/fourlanedrums-expert-2.replay", dir.filePath("a.replay"), [&]() {YargReplay::read(dir.filePath("a.replay"), replay);});
	PackageWriter writer(false, 0);
	writer.add("songs", "", -1);
	QFile midi(SONGS+"/four lanes/notes.mid");
	CHECK(midi.open(QIODevice::ReadOnly));
	writer.add("a.mid", midi.readAll(), 0);
	writer.save(dir.filePath("package"));
	damage(dir.filePath("package"), dir.filePath("damaged"), [&]() {SongChart::read(dir.filePath("damaged"), chart);});
	CHECK(!YargReplay::read(SONGS+"/chart/notes.chart", replay, &error));
	CHECK(error.contains("not a replay"));
}
