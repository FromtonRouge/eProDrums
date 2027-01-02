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
#include "Score.h"
#include "SngFile.h"
#include "SngWriter.h"
#include "SongComparison.h"
#include "SongHardSpots.h"
#include "SongPlay.h"
#include "SongPassage.h"
#include "SongReport.h"
#include "SongScore.h"
#include "Test.h"

#include <QtCore/QtEndian>
#include <QtCore/QDir>
#include <QtCore/QFile>
#include <QtCore/QJsonArray>
#include <QtCore/QJsonDocument>
#include <QtCore/QMap>
#include <QtCore/QTemporaryDir>
#include <QtGui/QImage>
#include <QtGui/QImageReader>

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
	--result.score;
	CHECK(SongReport::create(result, chart, replay).problem.contains("not the one of this result"));
	result = getResult(replay, "");
	++result.noteCount;
	CHECK(SongReport::create(result, chart, replay).problem.contains("not the one of this result"));

	// The bonus of a free ending is not in the replay. With two players who have the same notes, nobody knows which one it is
	replay = createReplay(hits, 40, 40, 0, 40);
	result = getResult(replay, "");
	result.score += 500;
	CHECK(SongReport::create(result, chart, replay).bDetailed);
	YargReplay band = replay;
	band.players.push_back(band.players[0]);
	CHECK(SongReport::create(result, chart, band).problem.contains("not the one of this result"));
	result.score -= 500;
	CHECK(SongReport::create(result, chart, band).bDetailed);
}

TEST(song, "two attempts of a song are compared")
{
	const QTemporaryDir dir;
	const SongChart& chart = createSimpleChart(dir, 8);

	// Before: 20 ms late, three notes missed in the bars 3 and 4, an extra hit in the bar 7
	// After: 5 ms late, two notes missed in the bar 6
	const auto createReport = [&chart](const std::vector<int>& missed, bool bExtraHit, double late, int streak)
	{
		std::vector<YargReplay::Hit> hits;
		for (int i=0; i<32; ++i)
		{
			if (i%4==0)
			{
				hits.push_back({0.5*i+late, SongChart::KICK, 1});
			}
			if (std::find(missed.begin(), missed.end(), i)==missed.end())
			{
				hits.push_back({0.5*i+late, SongChart::RED, 1});
			}
			if (i==25 && bExtraHit)
			{
				hits.push_back({0.5*i+0.25, SongChart::BLUE, 0.5});
			}
		}
		const YargReplay& replay = createReplay(hits, 40-int(missed.size()), 40, bExtraHit ? 1 : 0, streak);
		const SongReport& report = SongReport::create(getResult(replay, ""), chart, replay);
		CHECK_EQUAL(report.problem.toStdString(), std::string());
		return report;
	};
	SongReport before = createReport({9, 13, 14}, true, 0.02, 14);
	before.result.date = QDateTime(QDate(2026, 12, 24), QTime(21, 30));
	const SongReport after = createReport({21, 22}, false, 0.005, 27);
	const SongComparison comparison = SongComparison::create(before, after);
	CHECK(comparison.isValid());
	CHECK_EQUAL(comparison.problem.toStdString(), std::string());
	const auto getPercent = [](double percent) {return QLocale().toString(percent, 'f', 1);}; // With the decimal point of the user
	CHECK_EQUAL(comparison.getSummary().join("|").toStdString(),
		QString("%1 %, now %2 %: 1 more right note.|Extra hits: 1, now 0.|Longest streak: 14, now 27.|Average: 20 ms late, now 5 ms late.").arg(getPercent(92.5), getPercent(95)).toStdString());

	// The bars which follow each other are together. One error more or less is not in the lists: the extra hit of the bar 7
	CHECK_EQUAL(int(comparison.better.size()), 1);
	CHECK_EQUAL(SongComparison::getBarsText(comparison.better[0]).toStdString(), std::string("Bars 3 to 4 (Verse 1): 3 errors, now no error"));
	CHECK_EQUAL(int(comparison.worse.size()), 1);
	CHECK_EQUAL(SongComparison::getBarsText(comparison.worse[0]).toStdString(), std::string("Bar 6 (Verse 1): no error, now 2 errors"));

	// Parts and pads
	CHECK_EQUAL(int(comparison.parts.size()), 3);
	CHECK_EQUAL(SongComparison::getRightText(comparison.parts[0]).toStdString(), std::string());
	CHECK_EQUAL(SongComparison::getRightText(comparison.parts[1]).toStdString(), std::string("+1"));
	CHECK_EQUAL(comparison.parts[2].extraBefore, 1);
	CHECK_EQUAL(comparison.parts[2].extraAfter, 0);
	CHECK(comparison.findPart(after.parts[1])==&comparison.parts[1]);
	const SongComparison::Change* pSnare = comparison.findPad(SongChart::RED);
	CHECK(pSnare && pSnare->missedBefore==3 && pSnare->missedAfter==2 && pSnare->noteCount==32);
	CHECK(comparison.findPad(SongChart::KICK)->getChange()==0);
	CHECK(!comparison.findPad(SongChart::BLUE)); // No note and no hit in the last attempt

	// The other way: what was better is worse
	const SongComparison reversed = SongComparison::create(after, before);
	CHECK_EQUAL(SongComparison::getBarsText(reversed.worse.at(0)).toStdString(), std::string("Bars 3 to 4 (Verse 1): no error, now 3 errors"));
	CHECK_EQUAL(SongComparison::getRightText(reversed.parts[1]).toStdString(), std::string("-1"));
	CHECK(reversed.getSummary()[0].endsWith("1 right note less."));

	// For the assistants
	const QJsonObject json = comparison.toJson();
	CHECK_EQUAL(json["right_notes_before"].toInt(), 37);
	CHECK_EQUAL(json["right_notes_now"].toInt(), 38);
	CHECK_EQUAL(json["average_ms_before"].toDouble(), 20.);
	CHECK_EQUAL(json["bars_with_fewer_errors"].toArray()[0].toObject()["last_bar"].toInt(), 4);
	CHECK_EQUAL(json["bars_with_more_errors"].toArray()[0].toObject()["missed_now"].toInt(), 2);
	CHECK_EQUAL(json["parts_which_changed"].toArray().size(), 2);
	CHECK_EQUAL(json["pads_which_changed"].toArray()[0].toObject()["pad"].toString().toStdString(), std::string("Snare"));
	CHECK_EQUAL(json["compared_with"].toObject()["play_id"].toString().toStdString(), before.result.getKey().toStdString());

	// The same attempt: nothing has changed
	const SongComparison same = SongComparison::create(after, after);
	CHECK(same.isValid() && same.better.empty() && same.worse.empty());
	CHECK_EQUAL(same.getSummary().join("|").toStdString(), QString("%1 %, now %1 %: the same count of right notes.").arg(getPercent(95)).toStdString());

	// What can not be compared
	CHECK(SongComparison::create(SongReport(), after).problem.contains("not in the scores of YARG"));
	SongReport notDetailed = before;
	notDetailed.bDetailed = false;
	notDetailed.problem = "YARG has not saved a replay.";
	const SongComparison noReplay = SongComparison::create(notDetailed, after);
	CHECK(!noReplay.isValid() && noReplay.problem.contains("can not be compared. YARG has not saved a replay."));
	CHECK(noReplay.getSummary().isEmpty());
	CHECK(noReplay.toJson()["why_not_compared"].toString().contains("replay"));
	CHECK(SongComparison::create(before, notDetailed).problem.contains("no details"));
	const QTemporaryDir otherDir;
	const SongChart& otherChart = createSimpleChart(otherDir, 4);
	std::vector<YargReplay::Hit> hits;
	for (int i=0; i<16; ++i)
	{
		hits.push_back({0.5*i, SongChart::RED, 1});
		if (i%4==0)
		{
			hits.push_back({0.5*i+0.001, SongChart::KICK, 1});
		}
	}
	const YargReplay& otherReplay = createReplay(hits, 20, 20, 0, 20);
	const SongReport& other = SongReport::create(getResult(otherReplay, ""), otherChart, otherReplay);
	CHECK(other.bDetailed);
	CHECK(SongComparison::create(other, after).problem.contains("has not the same notes"));
}

TEST(song, "a phrase shared with another instrument fills the gauge twice")
{
	const auto read = [](const QString& others)
	{
		const QTemporaryDir dir;
		QString notes;
		for (int i=0; i<48; ++i)
		{
			notes += QString("  %1 = N 1 0\n").arg(i*192);
		}
		// Three phrases of the drums, then a fill before the note 24
		notes += "  768 = S 2 384\n  2304 = S 2 384\n  6144 = S 2 384\n  3840 = S 64 672\n";
		QFile file(dir.filePath("notes.chart"));
		CHECK(file.open(QIODevice::WriteOnly));
		file.write((QString(SIMPLE_CHART).arg(notes)+others).toUtf8());
		file.close();
		SongChart chart;
		CHECK(SongChart::read(dir.path(), chart));
		return chart;
	};
	const auto getUnisons = [](const SongChart& chart)
	{
		std::set<int> phrases;
		for (const SongChart::Chord& chord : chart.getTrack(SongChart::PRO, SongChart::EXPERT).chords)
		{
			if (chord.bUnison)
			{
				phrases.insert(chord.phrase);
			}
		}
		std::string text;
		for (int phrase : phrases)
		{
			text += std::to_string(phrase);
		}
		return text;
	};
	CHECK_EQUAL(getUnisons(read("")), "");
	const QString guitar = "[EasySingle]\n{\n  0 = N 0 0\n  800 = S 2 384\n  4000 = S 2 384\n  6144 = S 2 384\n}\n";
	CHECK_EQUAL(getUnisons(read(guitar)), "02"); // 32 ticks later: less than a sixteenth note
	CHECK_EQUAL(getUnisons(read("[EasyDoubleBass]\n{\n  768 = S 2 430\n  2352 = S 2 384\n}\n")), "0"); // The second one is a sixteenth note later
	CHECK_EQUAL(getUnisons(read("[ExpertSingle]\n{\n  768 = S 2 384\n}\n")), ""); // YARG looks at the first difficulty
	const QString copy = "{\n  768 = S 2 384\n  2304 = S 2 384\n  6144 = S 2 384\n}\n";
	CHECK_EQUAL(getUnisons(read("[EasyKeyboard]\n"+copy)), ""); // The same phrases as the drums
	CHECK_EQUAL(getUnisons(read("[EasyKeyboard]\n"+copy+guitar)), "02");

	// The first phrase is enough for the star power when it is shared
	const SongChart& chart = read(guitar);
	const SongChart::Track& track = chart.getTrack(SongChart::PRO, SongChart::EXPERT);
	std::vector<YargReplay::Hit> hits;
	for (int i=0; i<48; ++i)
	{
		if (i!=12 && i!=13) // The second phrase is missed
		{
			hits.push_back({0.5*i+0.005, SongChart::RED, 1});
		}
	}
	YargReplay::Player player = createReplay(hits, 0, 0, 0, 0).players[0];
	const SongPlay& play = SongPlay::compute(chart, track, player);
	CHECK(play.phraseCount==2 && play.activationCount==1);
	player.bUnisonBonus = false;
	const SongPlay& other = SongPlay::compute(chart, track, player);
	CHECK(other.phraseCount==2 && other.activationCount==0);

	// The numbers of YARG say if it was given: the note at the end of a fill is not missed when the drummer could use the star power
	player.hits.erase(std::remove_if(player.hits.begin(), player.hits.end(), [](const YargReplay::Hit& hit) {return hit.time>12 && hit.time<12.1;}), player.hits.end());
	for (bool bBonus : {false, true})
	{
		player.bUnisonBonus = bBonus;
		const SongPlay& counted = SongPlay::compute(chart, track, player);
		CHECK_EQUAL(counted.rightCount, bBonus ? 46 : 45);
		player.rightCount = counted.rightCount;
		player.noteCount = counted.noteCount;
		player.extraHitCount = int(counted.extraHits.size());
		player.longestStreak = counted.longestStreak;
		SongPlay::findUnisonBonus(chart, track, player);
		CHECK_EQUAL(player.bUnisonBonus, bBonus);
		CHECK(SongPlay::compute(chart, track, player).isExact(player));
	}
}

TEST(song, "the bars missed in most of the attempts are the hard spots")
{
	const QTemporaryDir dir;
	const SongChart& chart = createSimpleChart(dir, 8);

	// Four notes of the snare in each bar: the note i is in the bar 1+i/4
	int minute = 0;
	const auto createReport = [&chart, &minute](const std::vector<int>& missed, int extraHit=-1)
	{
		std::vector<YargReplay::Hit> hits;
		for (int i=0; i<32; ++i)
		{
			if (i%4==0)
			{
				hits.push_back({0.5*i+0.005, SongChart::KICK, 1});
			}
			if (std::find(missed.begin(), missed.end(), i)==missed.end())
			{
				hits.push_back({0.5*i+0.005, SongChart::RED, 1});
			}
			if (i==extraHit)
			{
				hits.push_back({0.5*i+0.25, SongChart::BLUE, 0.5});
			}
		}
		YargReplay replay = createReplay(hits, 40-int(missed.size()), 40, extraHit<0 ? 0 : 1, 0);
		replay.players[0].longestStreak = SongPlay::compute(chart, chart.getTrack(SongChart::PRO, SongChart::EXPERT), replay.players[0]).longestStreak; // YARG gives it
		SongReport report = SongReport::create(getResult(replay, ""), chart, replay);
		CHECK_EQUAL(report.problem.toStdString(), std::string());
		report.result.date = QDateTime(QDate(2026, 12, 24), QTime(21, minute++));
		return report;
	};
	CHECK_EQUAL(SongHardSpots::getMinCount(2), 2);
	CHECK_EQUAL(SongHardSpots::getMinCount(3), 2);
	CHECK_EQUAL(SongHardSpots::getMinCount(4), 3);
	CHECK_EQUAL(SongHardSpots::getMinCount(5), 4);
	CHECK_EQUAL(SongHardSpots::getMinCount(8), 6);

	// The bars 3 and 4 are missed nearly each time, the bar 6 once, the bar 7 has an extra hit or a missed note three times
	const std::vector<SongReport> older = {createReport({9, 13}), createReport({8, 9, 14, 20}, 25), createReport({10, 12, 26}), createReport({24})};
	const SongReport last = createReport({11, 15, 16}, 27);
	const SongHardSpots spots = SongHardSpots::create(older, last);
	CHECK_EQUAL(spots.attemptCount, 5);
	CHECK_EQUAL(spots.getSummary().toStdString(), std::string("The bars with an error in most of your 5 attempts:"));
	CHECK_EQUAL(int(spots.spots.size()), 2);
	CHECK_EQUAL(spots.getText(spots.spots[0]).toStdString(), std::string("Bars 3 to 4 (Verse 1): errors in 4 of your 5 attempts"));
	CHECK_EQUAL(spots.spots[0].errorCount, 9);
	CHECK_EQUAL(spots.spots[0].lastErrorCount, 2);
	CHECK_EQUAL(spots.getText(spots.spots[1]).toStdString(), std::string("Bar 7 (Chorus): errors in 4 of your 5 attempts"));
	CHECK_EQUAL(spots.spots[1].lastErrorCount, 1);

	// All the bars of the song, for the strip: in how many attempts each one has an error
	CHECK_EQUAL(last.barCount, 8);
	CHECK_EQUAL(int(spots.barCounts.size()), 8);
	CHECK(spots.barCounts==std::vector<int>({0, 0, 4, 4, 1, 1, 4, 0}));
	CHECK(spots.getLevel(1)==0 && spots.getLevel(3)==4 && spots.getLevel(5)==1 && spots.getLevel(9)==0 && spots.getLevel(0)==0);
	CHECK_EQUAL(spots.getBarText(3).toStdString(), std::string("Bar 3 (Verse 1): errors in 4 of your 5 attempts"));
	CHECK_EQUAL(spots.getBarText(5).toStdString(), ("Bar 5 ("+spots.findSection(5)+"): errors in 1 of your 5 attempts").toStdString());
	CHECK(spots.getBarText(8).endsWith(": no error in your 5 attempts"));
	CHECK(!spots.sections.empty() && spots.sections.back().name=="Chorus" && spots.sections.back().firstBar>=5 && spots.sections.back().firstBar<=7);
	CHECK_EQUAL(spots.findSection(7).toStdString(), std::string("Chorus"));
	CHECK_EQUAL(spots.findSection(3).toStdString(), std::string("Verse 1"));

	// For the assistants
	const QJsonObject json = spots.toJson();
	CHECK_EQUAL(json["attempts_with_errors_by_bar"].toArray().size(), 8);
	CHECK_EQUAL(json["attempts_with_errors_by_bar"].toArray()[2].toInt(), 4);
	CHECK_EQUAL(json["parts"].toArray().last().toObject()["name"].toString().toStdString(), std::string("Chorus"));
	CHECK_EQUAL(json["attempts_read"].toInt(), 5);
	CHECK_EQUAL(json["spots"].toArray().size(), 2);
	CHECK_EQUAL(json["spots"].toArray()[0].toObject()["last_bar"].toInt(), 4);
	CHECK_EQUAL(json["spots"].toArray()[1].toObject()["part"].toString().toStdString(), std::string("Chorus"));
	CHECK(!json.contains("why_empty"));

	// Two attempts: only the bars with an error in both. The same attempt twice counts once
	const SongHardSpots two = SongHardSpots::create({older[0], last, last}, last);
	CHECK_EQUAL(two.attemptCount, 2);
	CHECK_EQUAL(int(two.spots.size()), 1);
	CHECK_EQUAL(two.getText(two.spots[0]).toStdString(), std::string("Bars 3 to 4 (Verse 1): errors in each of your 2 attempts"));
	CHECK(two.getLevel(3)==4 && two.getLevel(5)==2); // Both attempts, one of them
	CHECK_EQUAL(two.getBarText(4).toStdString(), std::string("Bar 4 (Verse 1): errors in each of your 2 attempts"));

	// Errors which are never at the same place
	const SongHardSpots none = SongHardSpots::create({createReport({1}), createReport({30})}, last);
	CHECK(none.attemptCount==3 && none.spots.empty());
	CHECK(none.getSummary().startsWith("No bar has an error in most of your 3 attempts"));
	CHECK(none.toJson()["why_empty"].toString().startsWith("No bar"));

	// What is not used: an attempt without details, another song, no other attempt
	SongReport notDetailed = older[0];
	notDetailed.bDetailed = false;
	const QTemporaryDir otherDir;
	const SongChart& otherChart = createSimpleChart(otherDir, 4);
	std::vector<YargReplay::Hit> hits;
	for (int i=0; i<16; ++i)
	{
		hits.push_back({0.5*i, SongChart::RED, 1});
	}
	const YargReplay& otherReplay = createReplay(hits, 16, 20, 0, 16);
	const SongReport& other = SongReport::create(getResult(otherReplay, ""), otherChart, otherReplay);
	const SongHardSpots alone = SongHardSpots::create({notDetailed, other, SongReport()}, last);
	CHECK(alone.attemptCount==1 && alone.spots.empty() && alone.barCounts.empty());
	CHECK(!alone.toJson().contains("attempts_with_errors_by_bar"));
	CHECK(alone.getSummary().contains("two attempts"));
	CHECK_EQUAL(SongHardSpots::create(older, notDetailed).attemptCount, 0);

	// Many hard bars: only the ones missed the most often
	std::vector<int> all;
	for (int i=0; i<32; i+=8)
	{
		all.push_back(i);
	}
	const SongHardSpots many = SongHardSpots::create({createReport({0, 8, 16, 24, 29}), createReport({0, 8, 16, 24, 29})}, createReport({0, 8, 16, 24, 29, 20}));
	CHECK_EQUAL(int(many.spots.size()), 4); // Bars 1, 3, 5 and 7 to 8
	CHECK_EQUAL(many.spots[0].attemptCount, 3);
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

TEST(song, "the score of a replay has the bonus of the solos")
{
	// YARG keeps this bonus apart from the score of the notes. Every part of an exercise for YARG is a solo
	const QString replayPath = SONGS+"/four lanes/prodrums-expert-0.replay";
	YargReplay replay;
	CHECK(YargReplay::read(replayPath, replay));
	const YargReplay::Player player = replay.players[0];
	QFile file(replayPath);
	CHECK(file.open(QIODevice::ReadOnly));
	QByteArray data = file.readAll();
	const auto get = [&data](qsizetype position) {return qFromLittleEndian<qint32>(data.constData()+position);};
	const int VERSION = 32;
	const qsizetype BONUS = 81+(get(VERSION)>=17 ? 4 : 0);
	qsizetype statistics = -1;
	for (qsizetype i=data.indexOf("RPFM"); statistics<0 && i>=0 && i+BONUS+4<=data.size(); ++i)
	{
		if (get(i)==player.score && get(i+28)==player.longestStreak && get(i+40)==player.rightCount && get(i+44)==player.noteCount)
		{
			statistics = i;
		}
	}
	CHECK(statistics>0);
	CHECK_EQUAL(get(statistics+BONUS), 0);
	const qint32 bonus = qToLittleEndian<qint32>(350);
	data.replace(statistics+BONUS, 4, QByteArray(reinterpret_cast<const char*>(&bonus), 4));
	const QTemporaryDir dir;
	const QString path = dir.filePath("solo.replay");
	QFile changed(path);
	CHECK(changed.open(QIODevice::WriteOnly));
	changed.write(data);
	changed.close();

	YargReplay solo;
	CHECK(YargReplay::read(path, solo));
	CHECK_EQUAL(solo.players.size(), replay.players.size());
	CHECK_EQUAL(solo.players[0].score, player.score+350);
	CHECK(solo.players[0].rightCount==player.rightCount && solo.players[0].noteCount==player.noteCount && solo.players[0].hits.size()==player.hits.size());
	SongResult result = getResult(solo, path);
	SongReport report = SongReport::create(result, SONGS+"/four lanes");
	CHECK_EQUAL(report.problem.toStdString(), std::string());
	CHECK(report.bDetailed);

	// The bonus of a free ending is only in the score of YARG
	result.score += 1000;
	CHECK(SongReport::create(result, SONGS+"/four lanes").bDetailed);
	result.score = player.score;
	report = SongReport::create(result, SONGS+"/four lanes");
	CHECK(!report.bDetailed && report.problem.contains("not the one of this result"));
	result.score = player.score+350;
	++result.rightCount;
	CHECK(SongReport::create(result, SONGS+"/four lanes").problem.contains("not the one of this result"));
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

TEST(song, "some bars of a song become exercises")
{
	// The note 9 is missed in the bar 3, the note 14 and the bass drum in the bar 4
	const QTemporaryDir dir;
	const SongChart& chart = createSimpleChart(dir, 8);
	std::vector<YargReplay::Hit> hits;
	for (int i=0; i<32; ++i)
	{
		if (i%4==0 && i!=12)
		{
			hits.push_back({0.5*i+0.01, SongChart::KICK, 1});
		}
		if (i!=9 && i!=14)
		{
			hits.push_back({0.5*i+0.02, SongChart::RED, 1});
		}
	}
	const YargReplay replay = createReplay(hits, 37, 40, 0, 21);
	SongReport report = SongReport::create(getResult(replay, ""), chart, replay);
	CHECK_EQUAL(report.problem.toStdString(), std::string());
	QString error;
	CHECK(SongPassage::createExercises(report, 3, 4, &error).empty()); // Its files are not known
	CHECK(!error.isEmpty());
	report.songPath = dir.path();
	report.result.song = "Mine - Band";

	const std::vector<SongPassage::Exercise>& exercises = SongPassage::createExercises(report, 3, 4, &error);
	CHECK_EQUAL(int(exercises.size()), 3);
	CHECK_EQUAL(exercises[0].name.toStdString(), std::string("1. Hands only"));
	CHECK_EQUAL(exercises[1].name.toStdString(), std::string("2. Hands and feet"));
	CHECK_EQUAL(exercises[2].name.toStdString(), std::string("3. In the song"));
	CHECK_EQUAL(exercises[0].tempo, 70);
	CHECK_EQUAL(exercises[1].tempo, 70);
	CHECK_EQUAL(exercises[2].tempo, 120);
	const QString missed = "\\tweak color \"#f07800\" ";
	CHECK(!exercises[0].text.contains("bd"));
	CHECK_EQUAL(int(exercises[0].text.count(missed)), 2);
	CHECK(exercises[0].text.contains("sn4 "+missed+"sn4 sn4 sn4 |"));
	CHECK_EQUAL(int(exercises[1].text.count(missed)), 3);
	CHECK(exercises[1].text.contains(missed+"bd4 s2. ")==false); // The rests have no dots
	CHECK(exercises[1].text.contains(missed+"bd4 s4 s2 |"));
	CHECK_EQUAL(int(exercises[2].text.count("|\n")+exercises[2].text.count("| ")), 2*5); // Bars 1 to 5, hands and feet
	for (const SongPassage::Exercise& exercise : exercises)
	{
		Score score;
		score.source = exercise.text;
		score.readTexts();
		CHECK(score.title.startsWith("Bars 3 to 4: "));
		CHECK(score.instructions.startsWith("Mine - Band, Verse 1. "));
		CHECK(score.instructions.endsWith("Goal: 90 % at 120 bpm."));
		CHECK(!score.instructions.contains("irregular"));
		CHECK(Score::findProgram(exercise.text).isEmpty()); // Nothing is asked before the drawing
		CHECK(!SongPassage::removeMarks(exercise.text).contains("color"));
	}

	// Each exercise knows its bars in the song, for its music: 2 s for each bar here. Slower exercises too
	const QString link = QString("%% song: %1\n%% song-tempo: 120\n").arg(SongPassage::getSongId(report));
	CHECK(!SongPassage::getSongId(report).isEmpty());
	CHECK(exercises[0].text.contains(link+"%% song-times: 4.0000 6.0000 8.0000\n"));
	CHECK(exercises[1].text.contains(link+"%% song-times: 4.0000 6.0000 8.0000\n"));
	CHECK(exercises[2].text.contains(link+"%% song-times: 0.0000 2.0000 4.0000 6.0000 8.0000 10.0000\n"));

	// The end of the song has nothing after it
	CHECK_EQUAL(int(SongPassage::createExercises(report, 8, 8).size()), 3);
	for (const std::pair<int, int>& bars : {std::make_pair(0, 1), std::make_pair(5, 4), std::make_pair(8, 9), std::make_pair(1, 100)})
	{
		error.clear();
		CHECK(SongPassage::createExercises(report, bars.first, bars.second, &error).empty());
		CHECK(error.contains("8 bars"));
	}
	report.bKicks = false;
	const std::vector<SongPassage::Exercise>& hands = SongPassage::createExercises(report, 3, 4);
	CHECK_EQUAL(int(hands.size()), 2);
	CHECK_EQUAL(hands[0].name.toStdString(), std::string("1. Hands only"));
	report.bDetailed = false;
	CHECK(SongPassage::createExercises(report, 3, 4).empty());
}

TEST(song, "rhythms of the exercises")
{
	// Ticks of the snare in each bar, 192 for a quarter note
	const QTemporaryDir dir;
	const auto write = [&](const QString& signatures, const QString& notes)
	{
		QFile file(dir.filePath("notes.chart"));
		CHECK(file.open(QIODevice::WriteOnly));
		file.write(QString(SIMPLE_CHART).arg(notes).replace("  0 = TS 4\n", signatures).toUtf8());
		file.close();
		SongChart chart;
		CHECK(SongChart::read(dir.path(), chart));
		return chart;
	};
	const auto getLine = [&](const std::vector<int>& ticks, const QString& signature=QString("  0 = TS 4\n"))
	{
		QString notes;
		for (int tick : ticks)
		{
			notes += QString("  %1 = N 1 0\n").arg(tick);
		}
		const SongChart& chart = write(signature, notes);
		const SongPassage passage(chart, chart.getTrack(SongChart::PRO, SongChart::EXPERT), 0, 0);
		const QString text = passage.getText("", "", 100, SongPassage::PART_HANDS);
		return (passage.isExact() ? "" : "irregular: ")+text.section("\\tempo 4 = 100", 1).section('|', 0, 0).simplified().toStdString();
	};
	CHECK_EQUAL(getLine({0, 192, 384, 576}), std::string("sn4 sn4 sn4 sn4"));
	CHECK_EQUAL(getLine({0, 96, 384}), std::string("sn8 sn8 r4 sn4 r4"));
	CHECK_EQUAL(getLine({576}), std::string("r2 r4 sn4"));
	CHECK_EQUAL(getLine({0, 144, 192, 216}), std::string("sn8. sn16 sn32 sn8. r32 r2"));
	CHECK_EQUAL(getLine({48, 144, 192}), std::string("r16 sn8 sn16 sn4 r2"));
	CHECK_EQUAL(getLine({0, 64, 128, 192, 320}), std::string("\\tuplet 3/2 { sn8 sn8 sn8 } \\tuplet 3/2 { sn4 sn8 } r2"));
	CHECK_EQUAL(getLine({0, 32, 64, 96, 128, 160}), std::string("\\tuplet 6/4 { sn16 sn16 sn16 sn16 sn16 sn16 } r4 r2"));
	CHECK_EQUAL(getLine({0, 32, 64, 96, 144}), std::string("\\tuplet 3/2 { sn16 sn16 sn16 } sn16 sn16 r4 r2")); // Only half of the beat
	CHECK_EQUAL(getLine({1, 98, 191}), std::string("sn8 sn8 sn4 r2")); // A little early or late
	CHECK(getLine({0, 27, 55, 82, 110, 137, 165}).find("irregular: ")==0); // Seven notes in a beat
	CHECK_EQUAL(getLine({0, 288, 480}, "  0 = TS 6 3\n"), std::string("sn4. sn4 sn8"));
	CHECK_EQUAL(getLine({0, 96, 576}, "  0 = TS 7 3\n"), std::string("sn8 sn8 r4 r4 sn8"));

	// Instruments, soft and loud notes. The signature is only written when it changes
	const SongChart& chart = write("  0 = TS 4\n  768 = TS 3\n", "  0 = N 0 0\n  0 = N 2 0\n  0 = N 66 0\n  0 = N 4 0\n  0 = N 68 0\n  192 = N 3 0\n  384 = N 3 0\n  384 = N 67 0\n  576 = N 1 0\n  576 = N 40 0\n  768 = N 1 0\n  768 = N 34 0\n");
	const QString text = SongPassage(chart, chart.getTrack(SongChart::PRO, SongChart::EXPERT), 0, 1, {{0, SongChart::YELLOW_CYMBAL}, {0.5, SongChart::GREEN}}).getText("", "", 100);
	CHECK(text.contains("<\\tweak color \"#f07800\" hhc \\strong cymc>4 tomml4 cymr4 \\ghost sn4 |"));
	CHECK(text.contains("\\time 3/4 sn4-> r4 r4 |"));
	CHECK_EQUAL(int(text.count("\\time")), 2);

	// A crash alone has an accent. Not the ones which follow each other, even in the next bar
	const auto getCrashes = [&](const std::vector<int>& ticks)
	{
		QString notes;
		for (int tick : ticks)
		{
			notes += QString("  %1 = N 4 0\n  %1 = N 68 0\n").arg(tick);
		}
		const SongChart& crashes = write("  0 = TS 4\n", notes);
		QString result = SongPassage(crashes, crashes.getTrack(SongChart::PRO, SongChart::EXPERT), 0, 1).getText("", "", 100, SongPassage::PART_HANDS).section("\\tempo 4 = 100", 1);
		return result.section("\\bar", 0, 0).remove('|').simplified().toStdString();
	};
	CHECK_EQUAL(getCrashes({0, 768}), std::string("\\strong cymc4 r4 r2 \\strong cymc4 r4 r2"));
	CHECK_EQUAL(getCrashes({0, 96, 192, 576, 768}), std::string("cymc8 cymc8 cymc4 r4 cymc4 cymc4 r4 r2"));

	// A bar cut by the next signature: the signature is a little early, a little late, then in the middle of a thirty-second note
	const auto getScore = [&](const QString& signatures, const std::vector<int>& ticks)
	{
		QString notes;
		for (int tick : ticks)
		{
			notes += QString("  %1 = N 1 0\n").arg(tick);
		}
		const SongChart& chart = write(signatures, notes);
		const SongChart::Track& track = chart.getTrack(SongChart::PRO, SongChart::EXPERT);
		const SongScore score(chart, track, SongPassage::getBarCount(chart, track));
		const QString text = score.getText("", "");
		CHECK(!text.contains("song-times")); // Only when the song is known
		CHECK_EQUAL(int(score.getText("", "", "abc").section("song-times:", 1).section('\n', 0, 0).split(' ', Qt::SkipEmptyParts).size()), score.getBarCount()+1);
		CHECK_EQUAL(int(SongPassage(chart, track, 0, SongPassage::getBarCount(chart, track)-1).getText("", "", 100).count("sn")), int(ticks.size())); // Without repeats
		return (score.isExact() ? "" : "irregular: ")+text.section("\\compressEmptyMeasures", 1).section("\\bar", 0, 0).remove("\\tempo 4 = 120 ").simplified().toStdString();
	};
	CHECK_EQUAL(getScore("  0 = TS 4\n  763 = TS 4\n", {0, 576, 763, 955}), std::string("\\time 4/4 sn4 r4 r4 sn4 | sn4 sn4 r2 |"));
	CHECK_EQUAL(getScore("  0 = TS 4\n  773 = TS 4\n", {0, 576, 768, 960}), std::string("\\time 4/4 sn4 r4 r4 sn4 | sn4 sn4 r2 |"));
	CHECK_EQUAL(getScore("  0 = TS 4\n  576 = TS 4\n", {0, 576}), std::string("\\time 3/4 sn4 r4 r4 | \\time 4/4 sn4 r4 r2 |"));
	CHECK_EQUAL(getScore("  0 = TS 4\n  755 = TS 4\n", {0, 743, 755}), std::string("irregular: \\time 4/4 sn4 r4 r4 r8 r16 r32 sn32 | sn4 r4 r2 |"));
	CHECK(getScore("  0 = TS 4\n  780 = TS 4\n", {0, 576, 770, 780}).find("irregular: ")==0);

	CHECK_EQUAL(getLine({0, 24, 48, 72, 84}, "  0 = TS 6 5\n"), std::string("sn32 sn32 sn32 sn64 sn16 r64"));

	// Two notes nearly together: the other ones of the beat stay at their places
	CHECK(getLine({0, 48, 96, 144, 145}).find("sn16 sn16 sn16 sn16")!=std::string::npos);

	// A very long bar is written as several ones: Score has a limit
	std::vector<int> beats;
	for (int i=0; i<45; ++i)
	{
		beats.push_back(192*i);
	}
	const std::string longBar = getScore("  0 = TS 37\n", beats);
	CHECK(longBar.find("\\time 1/4 sn4")!=std::string::npos);
	CHECK(longBar.find("/4", longBar.find("\\time 1/4")+10)!=std::string::npos);
	CHECK(longBar.find("37/4")==std::string::npos);
	CHECK(SongPassage(write("  0 = TS 36 3\n", "  0 = N 1 0\n"), SongChart::Track(), 0, 0).getText("", "", 100).contains("\\time 12/8"));
	CHECK_EQUAL(int(SongPassage(write("  0 = TS 8\n  1518 = TS 4\n", "  0 = N 1 0\n"), SongChart::Track(), 0, 0).getText("", "", 100).count("63/32")), 0);
}

TEST(song, "the score goes on until the end of the music, when the drums stop before")
{
	// A bar lasts 2 s, and there are drums in 8 bars
	const QTemporaryDir dir;
	createSimpleChart(dir, 8);
	QFile file(dir.filePath("notes.chart"));
	CHECK(file.open(QIODevice::ReadOnly));
	const QString simple = QString::fromUtf8(file.readAll());
	file.close();
	const auto read = [&](const QString& events, const QString& ini=QString(), const QString& others=QString(), const QString& sync=QString())
	{
		QString text = simple;
		text.replace("[Events]\n{\n", "[Events]\n{\n"+events).replace("  0 = B 120000\n", "  0 = B 120000\n"+sync);
		CHECK(file.open(QIODevice::WriteOnly));
		file.write((text+"\n"+others).toUtf8());
		file.close();
		QFile iniFile(dir.filePath("song.ini"));
		CHECK(iniFile.open(QIODevice::WriteOnly));
		iniFile.write(("[song]\n"+ini).toUtf8());
		iniFile.close();
		SongChart chart;
		CHECK(SongChart::read(dir.path(), chart));
		return chart;
	};
	const auto getCount = [](const SongChart& chart)
	{
		const SongChart::Track& track = chart.getTrack(SongChart::PRO, SongChart::EXPERT);
		CHECK_EQUAL(SongPassage::getBarCount(chart, track), 8);
		return SongPassage::getSongBarCount(chart, track);
	};
	const QString END = "  13824 = E \"end\"\n"; // 36 s
	CHECK_EQUAL(getCount(read(QString())), 8);
	CHECK_EQUAL(getCount(read(END)), 18);
	CHECK_EQUAL(getCount(read("  13900 = E \"[end]\"\n")), 19);
	CHECK_EQUAL(getCount(read(QString(), "song_length = 25000\ndelay = 1000\n")), 12);
	CHECK_EQUAL(getCount(read(END, "song_length = 30000\n")), 15);
	CHECK_EQUAL(getCount(read(END, "song_length = 3000\n")), 18);		// A wrong length
	CHECK_EQUAL(getCount(read("  768 = E \"end\"\n")), 8);
	CHECK_EQUAL(getCount(read(QString(), QString(), "[ExpertSingle]\n{\n  7800 = N 1 0\n}\n")), 11); // Only the guitar
	CHECK(getCount(read(QString(), "song_length = 99999999\n"))<400);
	CHECK_EQUAL(SongPassage::getSongBarCount(read(END), SongChart::Track()), 0);

	// Long rests, with the names of the parts. Without them, it is the same score as before
	for (const QString& sync : {QString(), QString("  9216 = B 90000\n  10752 = TS 3\n"), QString("  5376 = B 127000\n  6144 = B 133000\n")})
	{
		const SongChart& chart = read("  7680 = E \"section The \\ last one\"\n"+END, QString(), QString(), sync);
		const SongChart::Track& track = chart.getTrack(SongChart::PRO, SongChart::EXPERT);
		const QString drums = SongScore(chart, track, SongPassage::getBarCount(chart, track)).getText("Mine", "Me");
		const QString all = SongScore(chart, track, SongPassage::getSongBarCount(chart, track)).getText("Mine", "Me");
		CHECK(all.contains("The ") && !drums.contains("The ") && all.count("\\oneVoice R")>=2);
		CHECK_EQUAL(SongPassage::removeLastRests(all).toStdString(), drums.toStdString());
		CHECK_EQUAL(SongPassage::removeLastRests(drums).toStdString(), drums.toStdString());

		// The last bar with drums has nothing for the feet
		SongChart::Track hands = track;
		hands.chords.resize(hands.chords.size()-3);
		const QString last = SongScore(chart, hands, SongPassage::getSongBarCount(chart, hands)).getText("Mine", "Me");
		CHECK_EQUAL(SongPassage::removeLastRests(last).toStdString(), SongScore(chart, hands, SongPassage::getBarCount(chart, hands)).getText("Mine", "Me").toStdString());
		hands = track;
		for (SongChart::Note& rNote : hands.chords[hands.chords.size()-4].notes) {rNote.pad = SongChart::RED;}
		const QString noFeet = SongScore(chart, hands, SongPassage::getSongBarCount(chart, hands)).getText("Mine", "Me");
		CHECK_EQUAL(SongPassage::removeLastRests(noFeet).toStdString(), SongScore(chart, hands, SongPassage::getBarCount(chart, hands)).getText("Mine", "Me").toStdString());
	}
}

TEST(song, "the score of a whole song has repeats, endings and a coda")
{
	// Each letter is a bar in 4/4 at 120: A to F are different bars, - is empty
	const QTemporaryDir dir;
	const auto getScore = [&](const QString& bars, const std::map<int, QString>& sections, const QString& sync=QString())
	{
		const QMap<QChar, QList<int>> BARS = {{'A', {0, 192, 384, 576}}, {'B', {0, 384}}, {'C', {0, 576}}, {'D', {0, 96, 192}}, {'E', {192, 576}}, {'F', {0}}, {'-', {}}};
		QString notes;
		for (int i=0; i<bars.size(); ++i)
		{
			for (int tick : BARS[bars[i]]) {notes += QString("  %1 = N 1 0\n").arg(768*i+tick);}
		}
		QString events;
		for (const auto& section : sections) {events += QString("  %1 = E \"section %2\"\n").arg(768*section.first).arg(section.second);}
		QString text = QString(SIMPLE_CHART).arg(notes);
		text.replace("  0 = TS 4\n", "  0 = TS 4\n"+sync);
		text = text.section("[Events]", 0, 0)+"[Events]\n{\n"+events+"}\n"+(text.contains("[Events]") ? text.section("[Events]", 1).section("}\n", 1) : QString());
		QFile file(dir.filePath("notes.chart"));
		CHECK(file.open(QIODevice::WriteOnly));
		file.write(text.toUtf8());
		file.close();
		SongChart chart;
		CHECK(SongChart::read(dir.path(), chart));
		return SongScore(chart, chart.getTrack(SongChart::PRO, SongChart::EXPERT), int(bars.size()));
	};
	const auto getHands = [](const SongScore& score)
	{
		return score.getText("Mine", "Me").section("\\compressEmptyMeasures", 1).section("\\bar", 0, 0).simplified().toStdString();
	};
	const std::string A = "sn4 sn4 sn4 sn4 | ";
	const std::string B = "sn4 r4 sn4 r4 | ";
	const std::string C = "sn4 r4 r4 sn4 | ";
	const std::string BEGIN = "\\time 4/4 \\tempo 4 = 120 ";

	// Nothing is repeated
	CHECK_EQUAL(getScore("ABAC", {}).getWrittenCount(), 4);

	// The first crash is alone and has an accent, the other ones follow the crash which ends the bar before: it is still the same bar
	{
		QString notes;
		for (int tick : {0, 768+576, 2*768, 3*768+576, 4*768, 5*768+576}) {notes += QString("  %1 = N 4 0\n  %1 = N 68 0\n").arg(tick);}
		QFile file(dir.filePath("notes.chart"));
		CHECK(file.open(QIODevice::WriteOnly));
		const QString text = QString(SIMPLE_CHART).arg(notes);
		file.write((text.section("[Events]", 0, 0)+(text.contains("[Events]") ? text.section("[Events]", 1).section("}\n", 1) : QString())).toUtf8()); // Without its parts
		file.close();
		SongChart chart;
		CHECK(SongChart::read(dir.path(), chart));
		const SongScore crashes(chart, chart.getTrack(SongChart::PRO, SongChart::EXPERT), 6);
		CHECK_EQUAL(crashes.getWrittenCount(), 2);
		CHECK(getHands(crashes).find("\\strong")!=std::string::npos);
	}

	// The number is written from three times. The rests are together
	CHECK_EQUAL(getHands(getScore("--AAAAB", {})), BEGIN+"\\oneVoice R4*8 \\voiceOne | \\repeat volta 4 { "+A+"} \\textEndMark \\markup \\bold \"\xC3\x97""4\" "+B.substr(0, B.size()-1));

	// Two endings
	const SongScore endings = getScore("ABABACABABAC", {});
	CHECK_EQUAL(endings.getBarCount(), 12);
	CHECK_EQUAL(getHands(getScore("AABCAABBAABC", {})), BEGIN.substr(0, 0)+"\\repeat volta 3 { "+BEGIN+A+A+B+"\\alternative { \\volta 1,3 { "+C+"} \\volta 2 { "+B+"} } }");

	// The parts of the song are always visible, a repeat never hides one of them
	const std::string parts = getHands(getScore("AAAAAAAA", {{0, "Intro"}, {4, "Verse 1"}}));
	CHECK(parts.find("\"1. Intro  2. Verse 1\"")!=std::string::npos || (parts.find("\"Intro\"")!=std::string::npos && parts.find("\"Verse 1\"")!=std::string::npos));
	CHECK_EQUAL(getScore("AAAAAAAA", {{0, "Intro"}, {3, "Verse 1"}}).getWrittenCount(), 2);

	// The rests at the end never change what is before them
	for (const QString& bars : {QString("FABCDEABCDFFEABCDEABCD"), QString("FABCDEABCDFFEABCDEABCDE"), QString("ABCAABBAABC"), QString("AB--AB--AB"), QString("AAAAB")})
	{
		const std::map<int, QString> parts = bars.startsWith('F') ? std::map<int, QString>{{0, "Intro"}, {1, "Verse 1"}, {10, "Bridge"}, {13, "Verse 2"}} : std::map<int, QString>();
		const std::string drums = getScore(bars, parts).getText("Mine", "Me").toStdString();
		for (int count : {1, 2, 10})
		{
			CHECK_EQUAL(SongPassage::removeLastRests(getScore(bars+QString(count, '-'), parts).getText("Mine", "Me")).toStdString(), drums);
		}
	}

	// Verse and chorus come back after a bridge
	const SongScore coda = getScore("FABCDEABCDFFEABCDEABCDCF", {{0, "Intro"}, {1, "Verse 1"}, {10, "Bridge"}, {13, "Verse 2"}, {22, "Outro"}});
	const std::string text = getHands(coda);
	CHECK(text.find("\\repeat segno 2 {")!=std::string::npos);
	CHECK(text.find("\"Verse 1 / Verse 2\"")!=std::string::npos);
	CHECK(text.find("\\volta 2 \\volta #'() { \\section }")!=std::string::npos);
	CHECK(text.find("\"Outro\"")>text.find("\\volta 2 \\volta"));
	CHECK(text.find("\\bold \"Coda\"")<text.find("\"Outro\""));
	CHECK(coda.getWrittenCount()<=15);

	// Another tempo is another bar, but the small changes are not written
	const SongScore tempos = getScore("AAAAAAAA", {}, "  768 = B 121000\n  3072 = B 180000\n");
	CHECK_EQUAL(getHands(tempos), "\\repeat volta 4 { \\time 4/4 \\tempo 4 = 121 "+A+"} \\textEndMark \\markup \\bold \"\xC3\x97""4\" \\repeat volta 4 { \\tempo 4 = 180 "+A+"} \\textEndMark \\markup \\bold \"\xC3\x97""4\"");
	CHECK(!tempos.hasRepeatsInReturn());

	// A part which begins with an ending keeps its name, in its own ending
	const std::string named = getHands(getScore("ABCDEEABCDFF", {{0, "Verse 1"}, {4, "Pre 1"}, {6, "Verse 2"}, {10, "Pre 2"}}));
	CHECK(named.find("\\volta 1 { \\break \\textMark \\markup \\bold \"Pre 1\"")!=std::string::npos);
	CHECK(named.find("\\volta 2 { \\break \\textMark \\markup \\bold \"Pre 2\"")!=std::string::npos);

	// The tempo of the first bar comes back after an ending with another one, and after the D.S.
	const std::string ending = getHands(getScore("CABCDEABCDF", {}, "  3840 = B 160000\n  4608 = B 120000\n"));
	CHECK(ending.find("\\repeat volta 2 { \\tempo 4 = 120 "+A)!=std::string::npos);
	const std::string segno = getHands(getScore("FABCDEABCDFFEABCDEABCDCF", {{0, "Intro"}, {1, "Verse 1"}, {10, "Bridge"}, {13, "Verse 2"}, {22, "Outro"}}, "  9216 = B 160000\n  9984 = B 120000\n"));
	const size_t segnoBegin = segno.find("\\repeat segno 2 {");
	CHECK(segnoBegin!=std::string::npos);
	CHECK(segno.find("\\tempo 4 = 120 "+A, segnoBegin)<segno.find("|", segnoBegin));

	// No repeat for the rests: each part keeps its name
	const std::string rests = getHands(getScore("A---B", {{0, "Intro"}, {1, "One"}, {2, "Two"}, {3, "Three"}}));
	CHECK(rests.find("volta")==std::string::npos);
	for (const char* szName : {"\"One\"", "\"Two\"", "\"Three\""})
	{
		CHECK(rests.find(szName)!=std::string::npos);
	}
}

TEST(song, "songs in one file")
{
	const auto load = [](const QString& path)
	{
		QFile file(path);
		CHECK(file.open(QIODevice::ReadOnly));
		return file.readAll();
	};
	const QTemporaryDir dir;
	const QByteArray notes = load(SONGS+"/four lanes/notes.mid");
	QImage image(300, 300, QImage::Format_RGB32);
	image.fill(QColor(30, 30, 200));
	CHECK(image.save(dir.filePath("album.png"), "PNG"));
	const QByteArray sound(70000, 's');
	const std::vector<std::pair<QString, QString>> texts = {{"name", "Invented in one file"}, {"artist", "Nobody"}, {"charter", "me"}, {"year", "2001"}, {"pro_drums", "True"}, {"five_lane_drums", "False"}};
	const QString path = dir.filePath("Nobody - Invented (me).sng");
	CHECK(SngWriter::save(path, texts, {{"song.opus", sound}, {"Notes.mid", notes}, {"album.png", load(dir.filePath("album.png"))}, {"empty.txt", QByteArray()}}));

	// The files are found in any case, and read from any place
	CHECK(SngFile::isSong(path));
	CHECK(!SngFile::isSong(dir.path()) && !SngFile::isSong(dir.filePath("missing.sng")) && !SngFile::isSong(SONGS+"/four lanes/notes.mid"));
	SngFile file(path);
	CHECK(file.open());
	CHECK_EQUAL(file.getNames().join(' ').toStdString(), std::string("album.png empty.txt notes.mid song.opus"));
	CHECK(file.contains("NOTES.MID") && !file.contains("notes.chart"));
	CHECK_EQUAL(file.findNotes().toStdString(), std::string("notes.mid"));
	CHECK(file.read("notes.mid")==notes);
	CHECK(file.read("song.opus")==sound);
	CHECK(file.read("song.opus", 1000).isEmpty() && file.read("missing.mid").isEmpty() && file.read("empty.txt").isEmpty());
	CHECK(file.getIni().startsWith("[song]\nname = Invented in one file\nartist = Nobody\n"));
	CHECK(!file.openFile("missing.mid"));
	std::unique_ptr<QIODevice> pPart = file.openFile("notes.mid");
	CHECK(pPart && pPart->size()==notes.size() && !pPart->isSequential());
	CHECK(pPart->peek(4)=="MThd" && pPart->pos()==0);
	CHECK(pPart->readAll()==notes && pPart->read(10).isEmpty());
	CHECK(pPart->seek(notes.size()-300) && pPart->read(1000)==notes.right(300)); // Its end is not the one of the song
	CHECK(pPart->seek(257) && pPart->read(700)==notes.mid(257, 700) && pPart->pos()==957);
	QString name;
	CHECK(SngFile::split(path, name)==path && name.isEmpty());
	CHECK(SngFile::split(path+"/song.opus", name)==path && name=="song.opus");
	CHECK(SngFile::split(dir.filePath("song.opus"), name).isEmpty());
	pPart = SngFile::openDevice(path+"/song.opus");
	CHECK(pPart && pPart->readAll()==sound);
	CHECK(!SngFile::openDevice(path+"/guitar.opus") && !SngFile::openDevice(dir.filePath("missing.wav")));
	pPart = SngFile::openDevice(dir.filePath("album.png"));
	CHECK(pPart && pPart->readAll()==load(dir.filePath("album.png")));

	// The same song as its folder: notes, checksum of YARG, texts and cover
	SongChart chart;
	SongChart folder;
	QString error;
	CHECK(SongChart::read(path, chart, &error));
	CHECK(SongChart::read(SONGS+"/four lanes", folder));
	CHECK(error.isEmpty());
	const SongChart::Track& track = chart.getTrack(SongChart::PRO, SongChart::EXPERT);
	CHECK(!track.chords.empty());
	CHECK_EQUAL(int(track.chords.size()), int(folder.getTrack(SongChart::PRO, SongChart::EXPERT).chords.size()));
	const QByteArray checksum = SongChart::computeChecksum(SONGS+"/four lanes");
	CHECK(!checksum.isEmpty() && SongChart::computeChecksum(path)==checksum);
	CHECK(SongChart::findSong(path, checksum)==path);
	CHECK(SongChart::findSong(path, QByteArray(20, 'x')).isEmpty() && SongChart::findSong(path, QByteArray()).isEmpty());
	CHECK(SongReport::findSong({dir.path()}, checksum, "Invented")==path);
	CHECK(SongReport::findSong({dir.path()}, checksum, "Another name")==path);
	QString fileName;
	bool bPackage = true;
	CHECK(SongChart::readNotes(path, fileName, bPackage)==notes);
	CHECK(fileName=="notes.mid" && !bPackage);
	CHECK(SongChart::readIni(path).contains("charter = me"));
	CHECK(SongChart::readIni(SONGS+"/four lanes").contains("charter = me") && SongChart::readIni(dir.path()).isEmpty());
	const SongInfo info = SongInfo::read(path);
	CHECK_EQUAL(info.title.toStdString(), std::string("Invented in one file"));
	CHECK_EQUAL(info.artist.toStdString(), std::string("Nobody"));
	CHECK_EQUAL(info.year.toStdString(), std::string("2001"));
	CHECK_EQUAL(info.cover.width(), 300);
	CHECK(SongInfo::read(path, false).cover.isNull());

	// With the five lanes of its header, or with a chart file and its own texts
	const QString five = dir.filePath("five.sng");
	CHECK(SngWriter::save(five, {{"five_lane_drums", "True"}}, {{"notes.mid", load(SONGS+"/five lanes/notes.mid")}}));
	const auto getPads = [](const SongChart& song)
	{
		QString pads;
		for (const SongChart::Chord& chord : song.getTrack(SongChart::FIVE_LANES, SongChart::EXPERT).chords)
		{
			for (const SongChart::Note& note : chord.notes)
			{
				pads += QString::number(note.pad);
			}
		}
		return pads;
	};
	CHECK(SongChart::read(five, chart) && SongChart::read(SONGS+"/five lanes", folder));
	CHECK(!getPads(chart).isEmpty() && getPads(chart)==getPads(folder));
	CHECK(SngWriter::save(five, {{"five_lane_drums", "False"}}, {{"notes.mid", load(SONGS+"/five lanes/notes.mid")}}));
	CHECK(SongChart::read(five, chart) && getPads(chart)!=getPads(folder));
	const QString text = dir.filePath("text.sng");
	CHECK(SngWriter::save(text, {}, {{"notes.chart", load(SONGS+"/chart/notes.chart")}}));
	CHECK(SongChart::read(text, chart) && SongChart::read(SONGS+"/chart", folder));
	CHECK_EQUAL(int(chart.getTrack(SongChart::PRO, SongChart::EXPERT).chords.size()), int(folder.getTrack(SongChart::PRO, SongChart::EXPERT).chords.size()));
	CHECK(SongChart::computeChecksum(text)==SongChart::computeChecksum(SONGS+"/chart"));
	CHECK(SongInfo::read(text).title.isEmpty() && SongInfo::read(text).cover.isNull());

	// Not a song, damaged, or without notes: it is said
	const QByteArray whole = load(path);
	const auto write = [&](const QString& name, const QByteArray& data)
	{
		QFile damaged(dir.filePath(name));
		CHECK(damaged.open(QIODevice::WriteOnly) && damaged.write(data)==data.size());
		return dir.filePath(name);
	};
	for (const QByteArray& data : {QByteArray(), QByteArray("Not a song"), whole.left(20), whole.left(60), whole.left(200), QByteArray(whole).replace("SNGPKG", "SNGPKX"), whole.left(whole.size()-1000),
		QByteArray("SNGPKG")+QByteArray(20, 0)+QByteArray(8, char(0xFF))+whole.mid(34), QByteArray("SNGPKG")+QByteArray(60, char(0xFF))})
	{
		const QString damaged = write("damaged.sng", data);
		CHECK(!SngFile(damaged).open());
		error.clear();
		CHECK(!SongChart::read(damaged, chart, &error));
		CHECK(!error.isEmpty());
		CHECK(SongChart::computeChecksum(damaged).isEmpty() && SongChart::findSong(damaged, checksum).isEmpty());
		CHECK(SongInfo::read(damaged).title.isEmpty() && SongChart::readIni(damaged).isEmpty());
		CHECK(!SngFile::openDevice(damaged+"/song.opus"));
	}
	const QString silent = dir.filePath("silent.sng");
	CHECK(SngWriter::save(silent, texts, {{"song.opus", sound}}));
	error.clear();
	CHECK(SngFile(silent).open() && !SongChart::read(silent, chart, &error));
	CHECK(error.contains("notes.mid"));
	CHECK(SongChart::computeChecksum(silent).isEmpty());
}

TEST(song, "cover, year and charter of a song")
{
	const QTemporaryDir dir;
	const auto write = [&](const QString& name, const QByteArray& data)
	{
		QFile file(dir.filePath(name));
		CHECK(file.open(QIODevice::WriteOnly));
		file.write(data);
	};
	CHECK(SongInfo::read("").year.isEmpty());
	SongInfo info = SongInfo::read(dir.path());
	CHECK(info.year.isEmpty() && info.charter.isEmpty() && info.cover.isNull());

	write("notes.chart", "[Song]\n{\n  Year = \", 1998\"\n  Album = \"First <i>album</i>\"\n  Charter = \"Somebody\"\n}\n[Events]\n{\n  0 = E \"Year = 1000\"\n}\n");
	info = SongInfo::read(dir.path());
	CHECK_EQUAL(info.year.toStdString(), std::string("1998"));
	CHECK_EQUAL(info.album.toStdString(), std::string("First album"));
	CHECK_EQUAL(info.charter.toStdString(), std::string("Somebody"));
	write("song.ini", "[song]\nyear = 2006\nalbum = Second album\ncharter = <color=#ff0000>Red</color> <b>Drummer</b>\nfrets = Old\n");
	info = SongInfo::read(dir.path());
	CHECK_EQUAL(info.year.toStdString(), std::string("2006"));
	CHECK_EQUAL(info.album.toStdString(), std::string("Second album"));
	CHECK_EQUAL(info.charter.toStdString(), std::string("Red Drummer"));
	write("song.ini", "[song]\nyear = 2006\nfrets = Old\n");
	CHECK_EQUAL(SongInfo::read(dir.path()).charter.toStdString(), std::string("Old"));

	// Who has written the drums is before the others
	CHECK(info.getCharter(false)=="Red Drummer" && info.getCharter(true)=="Red Drummer");
	write("song.ini", "[song]\ncharter = One, Two, Three\ncharter_guitar = One\ncharter_drums = <b>Two</b>, Three\n"); // It can be a list too
	info = SongInfo::read(dir.path());
	CHECK(info.charter=="One, Two, Three" && info.getCharter(false)=="Two, Three" && info.getCharter(true)=="Two, Three");
	write("song.ini", "[song]\ncharter = One, Two, Three\ncharter_drums =\ncharter_elite_drums = Three\n");
	info = SongInfo::read(dir.path());
	CHECK(info.getCharter(false)=="One, Two, Three" && info.getCharter(true)=="Three");

	// Most of the covers are JPEG files: Qt must be compiled with them
	CHECK(QImageReader::supportedImageFormats().contains("jpeg"));
	QImage image(600, 300, QImage::Format_RGB32);
	image.fill(QColor(200, 30, 30));
	CHECK(image.save(dir.filePath("album.jpg"), "JPG"));
	info = SongInfo::read(dir.path());
	CHECK(info.cover.size()==QSize(512, 256));
	CHECK(std::abs(info.cover.pixelColor(100, 100).red()-200)<6);
	write("album.jpg", "nothing");
	CHECK(SongInfo::read(dir.path()).cover.isNull());

	// Image of the Xbox: 8 x 4 pixels, a red block and a block with four colors in each line
	const auto toBytes = [](std::initializer_list<int> values)
	{
		QByteArray bytes;
		for (int value : values)
		{
			bytes += char(value);
		}
		return bytes;
	};
	const QByteArray red = toBytes({0xF8, 0, 0, 0, 0, 0, 0, 0});
	const QByteArray mixed = toBytes({0xF8, 0, 0, 0x1F, 0xE4, 0xE4, 0xE4, 0x55});
	const QByteArray alpha(8, '\xFF');
	QByteArray header = toBytes({1, 4, 8, 0, 0, 0, 0, 8, 0, 4, 0});
	header += QByteArray(32-header.size(), 0);
	QImage cover = SongInfo::readXboxImage(header+red+mixed);
	CHECK(cover.size()==QSize(8, 4));
	CHECK(cover.pixelColor(3, 3)==QColor(255, 0, 0));
	CHECK(cover.pixelColor(4, 0)==QColor(255, 0, 0) && cover.pixelColor(5, 0)==QColor(0, 0, 255));
	CHECK(cover.pixelColor(6, 0)==QColor(170, 0, 85) && cover.pixelColor(7, 0)==QColor(85, 0, 170));
	CHECK(cover.pixelColor(4, 2)==QColor(0, 0, 255)); // The bytes of two lines are exchanged
	header[1] = 8;
	header[2] = 0x18;
	CHECK(SongInfo::readXboxImage(header+alpha+red+alpha+mixed)==cover);
	CHECK(SongInfo::readXboxImage(header+alpha+red+alpha).isNull());
	CHECK(SongInfo::readXboxImage(QByteArray()).isNull());

	// In a package with two songs
	header[1] = 4;
	header[2] = 8;
	PackageWriter writer(true, 0);
	writer.add("songs", "", -1);
	writer.add("a", "", 0);
	writer.add("b", "", 0);
	writer.add("gen", "", 2);
	writer.add("songs.dta", "; list\n(one (song (name \"songs/a/a\")) (year_released 1970) (author \"Wrong\"))\n('two' ('name' \"It's (mine)\") ('song' ('name' \"songs/b/b\") (tracks (drum (0 1))))\n('year_released' 1991) ; comment )\n(album_name \"Third (album)\")\n(author \"Me, You\") (elite_drums_author \"You\"))", 0);
	writer.add("a.mid", "MThd1", 1);
	writer.add("b.mid", "MThd2", 2);
	writer.add("b_keep.png_xbox", header+red+mixed, 3);
	writer.save(dir.filePath("My pack_rb3con"));
	info = SongInfo::read(dir.filePath("My pack_rb3con")+"/songs/b/b.mid");
	CHECK_EQUAL(info.year.toStdString(), std::string("1991"));
	CHECK_EQUAL(info.charter.toStdString(), std::string("Me, You"));
	CHECK(info.getCharter(false)=="Me, You" && info.getCharter(true)=="You");
	CHECK_EQUAL(info.album.toStdString(), std::string("Third (album)"));
	CHECK(info.cover==cover);
	info = SongInfo::read(dir.filePath("My pack_rb3con"));
	CHECK_EQUAL(info.charter.toStdString(), std::string("Wrong"));
	CHECK(info.album.isEmpty() && info.cover.isNull());
}
