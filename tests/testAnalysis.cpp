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

#include "FakeHistory.h"
#include "SongAnalysis.h"
#include "Test.h"
#include "WeekReport.h"

#include <QtCore/QElapsedTimer>
#include <QtCore/QJsonArray>
#include <QtCore/QLocale>

#include <algorithm>
#include <functional>

namespace
{
	typedef FakeHistory History;
	const QDate TODAY = FakeHistory::getToday();

	SongAnalysis::Filter getFilter()
	{
		SongAnalysis::Filter filter;
		filter.today = TODAY;
		return filter;
	}

	std::string getTitles(const std::vector<SongAnalysis::Song>& songs)
	{
		QStringList titles;
		for (const SongAnalysis::Song& song : songs)
		{
			titles << song.pSong->title;
		}
		return titles.join(' ').toStdString();
	}

	const char* const GROOVE = "0.5 24.5 36.0";
	const char* const HANDS = "0.5 24.5";
	const char* const SNARE = "0.1 12.1 24.1 36.1";
}

TEST(patterns, "the patterns which are missed more often than the other notes")
{
	int falseCount = 0;
	int foundCount = 0;
	for (unsigned int seed=1; seed<=10; ++seed)
	{
		for (bool bWeak : {false, true})
		{
			History history(seed);
			for (int i=0; i<20; ++i)
			{
				const QString song = QString("Song %1").arg(i%6);
				if (i<6)
				{
					history.addSong(song, "Rock", 3, 120);
				}
				SongHistory::Play& rPlay = history.addPlay(song, 40-i, 90);
				// The fast notes are always missed more often: not a weak point
				history.addRow(rPlay, GROOVE, SongBeats::MEDIUM, 30, {0.04, 0.04, bWeak ? 0.35 : 0.04});
				history.addRow(rPlay, HANDS, SongBeats::MEDIUM, 200, {0.04, 0.04});
				history.addRow(rPlay, SNARE, SongBeats::VERY_FAST, 40, {0.15, 0.15, 0.15, 0.15});
				history.addRow(rPlay, "0.2 12.2 24.3 36.3", SongBeats::VERY_FAST, 40, {0.15, 0.15, 0.15, 0.15});
			}
			const std::vector<SongAnalysis::WeakPattern>& patterns = SongAnalysis::findPatterns(SongAnalysis::select(history.data, getFilter()));
			if (!bWeak)
			{
				falseCount += int(patterns.size());
				continue;
			}
			foundCount += !patterns.empty() && patterns[0].getName()=="Kick on the last sixteenth";
			CHECK_EQUAL(int(patterns.size()), 1);
			CHECK_EQUAL(patterns[0].songCount, 6);
			CHECK_EQUAL(patterns[0].count, 600);
			CHECK(patterns[0].rate>0.1 && patterns[0].rate<0.2);
			CHECK(patterns[0].usualRate<patterns[0].rate/1.5);
			CHECK_EQUAL(patterns[0].cause, int(SongAnalysis::COORDINATION));
			CHECK_EQUAL(int(patterns[0].places.size()), 6);
		}
	}
	CHECK_EQUAL(falseCount, 0);
	CHECK_EQUAL(foundCount, 10);
}

TEST(patterns, "cause and progress of a pattern")
{
	const auto create = [](const std::function<void(SongHistory::Play&, History&, int)>& change)
	{
		History history;
		for (int i=0; i<12; ++i)
		{
			const QString song = QString("Song %1").arg(i%4);
			history.addSong(song, "Rock", 3, 120);
			SongHistory::Play& rPlay = history.addPlay(song, 40-i, 90);
			history.addRow(rPlay, HANDS, SongBeats::MEDIUM, 200, {0.03, 0.03});
			history.addRow(rPlay, HANDS, SongBeats::SLOW, 200, {0.03, 0.03});
			change(rPlay, history, i);
		}
		const std::vector<SongAnalysis::WeakPattern>& patterns = SongAnalysis::findPatterns(SongAnalysis::select(history.data, getFilter()));
		CHECK_EQUAL(int(patterns.size()), 1);
		return patterns[0];
	};
	SongAnalysis::WeakPattern pattern = create([](SongHistory::Play& rPlay, History& rHistory, int i) {rHistory.addRow(rPlay, GROOVE, SongBeats::MEDIUM, 40, {0.03, 0.03, i<8 ? 0.7 : 0.3});});
	CHECK_EQUAL(pattern.trend, int(SongAnalysis::BETTER));
	CHECK(pattern.previousRate>pattern.rate);
	CHECK_EQUAL(pattern.cause, int(SongAnalysis::COORDINATION));

	pattern = create([](SongHistory::Play& rPlay, History& rHistory, int i) {rHistory.addRow(rPlay, GROOVE, SongBeats::MEDIUM, 40, {0.03, 0.03, i<8 ? 0.3 : 0.8});});
	CHECK_EQUAL(pattern.trend, int(SongAnalysis::WORSE));

	pattern = create([](SongHistory::Play& rPlay, History& rHistory, int)
	{
		rHistory.addRow(rPlay, GROOVE, SongBeats::MEDIUM, 40, {0.03, 0.03, 0.6});
		rHistory.addRow(rPlay, GROOVE, SongBeats::SLOW, 40, {0.03, 0.03, 0.03});
	});
	CHECK_EQUAL(pattern.trend, int(SongAnalysis::NO_CHANGE));
	CHECK_EQUAL(pattern.cause, int(SongAnalysis::SPEED));

	pattern = create([](SongHistory::Play& rPlay, History& rHistory, int)
	{
		rHistory.addRow(rPlay, SNARE, SongBeats::MEDIUM, 40, {0.3, 0.3, 0.3, 0.3});
		rPlay.beats.rows.back().wrongPadCount = rPlay.beats.rows.back().missedCount/2;
		rPlay.beats.confusions.push_back({SongChart::YELLOW, SongChart::BLUE, 3});
	});
	CHECK_EQUAL(pattern.cause, int(SongAnalysis::READING));

	pattern = create([](SongHistory::Play& rPlay, History& rHistory, int)
	{
		rHistory.addRow(rPlay, SNARE, SongBeats::MEDIUM, 40, {0.3, 0.3, 0.3, 0.3});
		rPlay.beats.rows.back().offTimeCount = rPlay.beats.rows.back().missedCount/2;
	});
	CHECK_EQUAL(pattern.cause, int(SongAnalysis::TIMING));

	pattern = create([](SongHistory::Play& rPlay, History& rHistory, int)
	{
		rHistory.addRow(rPlay, SNARE, SongBeats::MEDIUM, 40, {0.3, 0.3, 0.3, 0.3});
		rPlay.beats.rows.back().changeCount = 10;
		rPlay.beats.rows.back().changeMissedCount = rPlay.beats.rows.back().missedCount-2;
	});
	CHECK_EQUAL(pattern.cause, int(SongAnalysis::TRANSITION));

	History history;
	for (int i=0; i<4; ++i)
	{
		history.addSong(QString::number(i), "Rock", 3, 120);
		history.addPlay(QString::number(i), i, 90).beats.confusions = {{SongChart::YELLOW, SongChart::BLUE, 4}, {SongChart::RED, SongChart::GREEN, 1}};
	}
	const std::vector<SongAnalysis::Confusion>& confusions = SongAnalysis::findConfusions(SongAnalysis::select(history.data, getFilter()));
	CHECK_EQUAL(int(confusions.size()), 1);
	CHECK_EQUAL(confusions[0].getText().toStdString(), std::string("Tom 2 instead of tom 1"));
	CHECK_EQUAL(confusions[0].count, 16);
	CHECK_EQUAL(confusions[0].songCount, 4);
}

TEST(patterns, "the report of the week: records, new songs, full combos, exercises and patterns")
{
	// Today is the 30th of June: the week begins on the 24th, the seven days before on the 17th
	History history;
	for (const char* szTitle : {"A", "B", "C", "D", "E"})
	{
		history.addSong(szTitle, "Rock", 3, 120);
	}
	const auto addPlay = [&history](const char* szTitle, int daysAgo, double percent) -> SongHistory::Play&
	{
		SongHistory::Play& rPlay = history.addPlay(szTitle, daysAgo, percent);
		history.addRow(rPlay, HANDS, SongBeats::MEDIUM, 200, {0.03, 0.03});
		history.addRow(rPlay, HANDS, SongBeats::SLOW, 200, {0.03, 0.03});
		history.addRow(rPlay, GROOVE, SongBeats::MEDIUM, 40, {0.03, 0.03, daysAgo<7 ? 0.1 : 0.7}); // Much better in the week
		return rPlay;
	};
	for (int i=0; i<8; ++i)
	{
		addPlay(std::array<const char*, 4>{"A", "B", "C", "D"}[size_t(i%4)], 60-i, 70+i);
	}
	addPlay("A", 40, 80);
	addPlay("D", 30, 95);
	addPlay("A", 20, 84);
	addPlay("B", 10, 90);
	addPlay("C", 9, 100);
	addPlay("A", 3, 86);	// Record
	addPlay("A", 2, 83);
	addPlay("E", 2, 70);	// New song
	addPlay("B", 1, 89);
	addPlay("C", 1, 100);	// Not its first full combo
	addPlay("E", 1, 75).kit = "Tama";
	addPlay("D", 0, 100).kit = "Tama";	// Record and first full combo

	std::vector<Statistics::Attempt> attempts;
	const auto addAttempt = [&attempts](const char* szKey, const char* szName, int daysAgo, int right, int seconds) -> Statistics::Attempt&
	{
		Statistics::Attempt attempt;
		attempt.exercise = szKey;
		attempt.name = szName;
		attempt.date = QDateTime(TODAY.addDays(-daysAgo), QTime(18, 0));
		attempt.duration = seconds;
		attempt.kit = "Tama";
		attempt.goal.tempo = 90;
		attempt.played.count = 10;
		attempt.played.right = right;
		attempt.played.tempo = 90;
		attempt.played.passCount = 1;
		attempts.push_back(attempt);
		return attempts.back();
	};
	addAttempt("ghosts", "Ghosts", 20, 10, 100);	// Done long ago
	addAttempt("rolls", "Rolls", 10, 5, 60);
	addAttempt("rolls", "Rolls", 5, 10, 120);		// Goal reached
	addAttempt("rolls", "Rolls", 4, 10, 130);
	addAttempt("flams", "Flams", 4, 10, 50).lastMeasure = 1;	// Only some bars
	addAttempt("ghosts", "Ghosts", 4, 10, 3300);
	addAttempt("slow", "Slow", 0, 10, 10).played.tempo = 60;	// Under the tempo of the goal
	addAttempt("stopped", "Stopped", 0, 10, 10).played.passCount = 0;
	addAttempt("other", "Other", 0, 10, 40).kit = "Alesis";

	const WeekReport report = WeekReport::create(history.data, attempts, TODAY);
	CHECK(report.first==QDate(2026, 6, 24) && report.last==TODAY && report.ago==0 && report.period==WeekReport::WEEK);
	CHECK_EQUAL(report.dayCount, 7);
	CHECK(report.getPeriodTitle().startsWith("Last seven days: "));
	CHECK_EQUAL(report.getPeriodText().toStdString(), QString("%1 - %2").arg(QLocale().toString(QDate(2026, 6, 24), QLocale::ShortFormat), QLocale().toString(TODAY, QLocale::ShortFormat)).toStdString());
	CHECK(!report.isEmpty());
	CHECK_EQUAL(report.week.playCount, 7);
	CHECK_EQUAL(report.week.songCount, 5);
	CHECK_EQUAL(report.previous.playCount, 2);
	CHECK_EQUAL(report.previous.songCount, 2);
	CHECK_EQUAL(report.week.attemptCount, 7);
	CHECK_EQUAL(report.week.exerciseSeconds, 120+130+50+3300+10+10+40);
	CHECK_EQUAL(report.previous.attemptCount, 1);
	CHECK_EQUAL(report.previous.exerciseSeconds, 60);
	CHECK_EQUAL(report.week.dayCount, 6);
	CHECK_EQUAL(report.previous.dayCount, 2);

	// The greatest progress first
	const auto getPercent = [](double percent, int decimals=0) {return QLocale().toString(percent, 'f', decimals);}; // With the decimal point of the user
	CHECK_EQUAL(int(report.records.size()), 2);
	CHECK_EQUAL(WeekReport::getRecordText(report.records[0]).toStdString(), std::string("D - Band: 100 %, 95 % before"));
	CHECK_EQUAL(WeekReport::getRecordText(report.records[1]).toStdString(), std::string("A - Band: 86 %, 84 % before"));
	CHECK_EQUAL(int(report.newSongs.size()), 1);
	CHECK_EQUAL(WeekReport::getRecordText(report.newSongs[0]).toStdString(), std::string("E - Band: 75 %"));
	CHECK_EQUAL(int(report.fullCombos.size()), 1);
	CHECK_EQUAL(report.fullCombos[0].name.toStdString(), std::string("D - Band"));
	CHECK_EQUAL(report.goals.join("|").toStdString(), std::string("Rolls|Other"));
	CHECK_EQUAL(int(report.goalKeys.size()), 2);
	CHECK_EQUAL(WeekReport::getDurationText(3660).toStdString(), std::string("1 h 01"));
	CHECK_EQUAL(WeekReport::getDurationText(59*60).toStdString(), std::string("59 min"));
	{
		WeekReport::SongLine line;
		line.name = "Song";
		line.percent = 99.96;
		line.before = 99.14;
		CHECK_EQUAL(WeekReport::getRecordText(line).toStdString(), QString("Song: %1 %, %2 % before").arg(getPercent(99.9, 1), getPercent(99.1, 1)).toStdString());
	}

	// The pattern which is much better in the week
	CHECK_EQUAL(int(report.better.size()), 1);
	CHECK(report.worse.empty());
	CHECK_EQUAL(report.better[0].name.toStdString(), std::string("Kick on the last sixteenth"));
	CHECK(report.better[0].rate<0.1 && report.better[0].before>0.2);
	CHECK(WeekReport::getPatternText(report.better[0]).startsWith("Kick on the last sixteenth: ") && WeekReport::getPatternText(report.better[0]).endsWith(" % before"));
	CHECK(WeekReport::create(history.data, attempts, TODAY, WeekReport::WEEK, 0, QString(), false).better.empty());

	const QStringList summary = report.getSummary();
	CHECK_EQUAL(summary.value(0).toStdString(), std::string("Songs played in YARG: 7, 5 different ones (Seven days before: 2)."));
	CHECK_EQUAL(summary.value(1).toStdString(), std::string("Exercises: 1 h 01 in 7 attempts (Seven days before: 1 min)."));
	CHECK_EQUAL(summary.value(2).toStdString(), std::string("Days played: 6 of 7 (Seven days before: 2)."));
	CHECK(summary.contains("Records beaten: 2.") && summary.contains("New songs: 1.") && summary.contains("First full combos: 1.") && summary.contains("Patterns which are better: 1."));
	CHECK(summary.contains("Exercises whose goal is reached for the first time: 2."));

	// For the assistants
	const QJsonObject json = report.toJson();
	CHECK_EQUAL(json["first_day"].toString().toStdString(), std::string("2026-06-24"));
	CHECK_EQUAL(json["period"].toString().toStdString(), std::string("week"));
	CHECK_EQUAL(json["days"].toInt(), 7);
	CHECK_EQUAL(json["this_period"].toObject()["songs_played"].toInt(), 7);
	CHECK_EQUAL(json["same_time_before"].toObject()["exercise_minutes"].toInt(), 1);
	CHECK_EQUAL(json["records_beaten"].toArray()[0].toObject()["percent_before"].toDouble(), 95.);
	CHECK(!json["new_songs"].toArray()[0].toObject().contains("percent_before"));
	CHECK_EQUAL(json["patterns_better"].toArray().size(), 1);
	CHECK(!json.contains("drum_kit"));

	// The seven days before: the record of that week is compared with what was before it
	const WeekReport before = WeekReport::create(history.data, attempts, TODAY, WeekReport::WEEK, 1);
	CHECK(before.first==QDate(2026, 6, 17) && before.last==QDate(2026, 6, 23));
	CHECK_EQUAL(before.week.playCount, 2);
	CHECK_EQUAL(before.week.attemptCount, 1);
	CHECK_EQUAL(before.previous.playCount, 1);
	CHECK_EQUAL(int(before.records.size()), 2);
	CHECK_EQUAL(WeekReport::getRecordText(before.records[0]).toStdString(), std::string("C - Band: 100 %, 76 % before"));
	CHECK_EQUAL(int(before.fullCombos.size()), 1);
	CHECK(before.newSongs.empty() && before.goals.isEmpty());

	// One drum kit: the songs played while eProDrums was closed are not counted
	const WeekReport tama = WeekReport::create(history.data, attempts, TODAY, WeekReport::WEEK, 0, "Tama");
	CHECK_EQUAL(tama.week.playCount, 2);
	CHECK_EQUAL(tama.week.attemptCount, 6);
	CHECK_EQUAL(tama.goals.join("|").toStdString(), std::string("Rolls"));
	CHECK(tama.records.empty());
	CHECK_EQUAL(int(tama.newSongs.size()), 2);
	CHECK_EQUAL(tama.toJson()["drum_kit"].toString().toStdString(), std::string("Tama"));

	// Nothing
	const WeekReport empty = WeekReport::create(history.data, attempts, TODAY, WeekReport::WEEK, 30);
	CHECK(empty.isEmpty());
	CHECK_EQUAL(empty.getSummary().join("|").toStdString(), std::string("Nothing was played in these seven days."));
	CHECK(WeekReport::create(SongHistory::Data(), {}, TODAY).isEmpty());
	CHECK_EQUAL(WeekReport::create(history.data, attempts, TODAY, WeekReport::WEEK, -3).ago, 0);
}

TEST(patterns, "the progress over a week, a month, a year and everything, with the numbers of the charts")
{
	// Today is the 30th of June
	History history;
	for (const char* szTitle : {"A", "B", "C"})
	{
		history.addSong(szTitle, "Rock", szTitle[0]-'A'+2, 120, 180); // Difficulties 2, 3, 4, three minutes each
	}
	history.addSong("Unknown", "Rock", -1, 120, 0);
	const auto addPlay = [&history](const char* szTitle, int daysAgo, double percent)
	{
		SongHistory::Play& rPlay = history.addPlay(szTitle, daysAgo, percent);
		history.addRow(rPlay, HANDS, SongBeats::MEDIUM, 200, {0.03, 0.03});
		history.addRow(rPlay, HANDS, SongBeats::SLOW, 200, {0.03, 0.03});
		history.addRow(rPlay, GROOVE, SongBeats::MEDIUM, 40, {0.03, 0.03, daysAgo<12 ? 0.1 : 0.7}); // Better at the end of the month
	};
	addPlay("A", 500, 60);	// The 15th of February 2025
	addPlay("A", 400, 70);	// The 26th of May 2025
	addPlay("B", 100, 80);	// The 22nd of March 2026
	addPlay("A", 40, 80);	// The 21st of May
	addPlay("A", 25, 82);	// The 5th of June
	addPlay("B", 24, 84);
	addPlay("B", 15, 86);
	addPlay("C", 8, 88);
	addPlay("A", 8, 96);
	addPlay("Unknown", 8, 50);
	addPlay("C", 3, 90);
	addPlay("C", 0, 92);
	std::vector<Statistics::Attempt> attempts;
	for (const int daysAgo : {450, 8, 8, 0})
	{
		Statistics::Attempt attempt;
		attempt.exercise = "rolls";
		attempt.name = "Rolls";
		attempt.date = QDateTime(TODAY.addDays(-daysAgo), QTime(18, 0));
		attempt.duration = 600;
		attempt.played.count = 10;
		attempts.push_back(attempt);
	}

	// A week: one column for each day, and the seven days before to compare
	const WeekReport week = WeekReport::create(history.data, attempts, TODAY);
	CHECK_EQUAL(int(week.buckets.size()), 14);
	CHECK_EQUAL(week.firstBucket, 7);
	CHECK(week.buckets[0].first==QDate(2026, 6, 17) && week.buckets[13].last==TODAY);
	CHECK_EQUAL(week.buckets[13].label.toStdString(), (QLocale().dayName(2, QLocale::ShortFormat)+"\n30").toStdString()); // A Tuesday
	CHECK_EQUAL(week.buckets[13].playCount, 1);
	CHECK_EQUAL(week.buckets[13].songSeconds, 180);
	CHECK_EQUAL(week.buckets[13].exerciseSeconds, 600);
	CHECK_EQUAL(week.buckets[13].percent, 92.);
	CHECK_EQUAL(week.buckets[13].difficulty, 4.);
	CHECK_EQUAL(week.buckets[5].playCount, 3);			// The 22nd of June, in the seven days before
	CHECK_EQUAL(week.buckets[5].songSeconds, 360);		// The length of one song is not known
	CHECK_EQUAL(week.buckets[5].exerciseSeconds, 1200);
	CHECK_EQUAL(week.buckets[5].percent, 78.);
	CHECK_EQUAL(week.buckets[5].difficulty, 3.);		// Only the songs whose difficulty is known
	CHECK(week.buckets[12].playCount==0 && week.buckets[12].percent<0 && week.buckets[12].difficulty<0);
	CHECK(week.curveBuckets.empty() && week.curves.empty()); // Too few notes in one day
	const QJsonArray weekChart = week.toJson()["chart"].toArray();
	CHECK_EQUAL(int(weekChart.size()), 2); // The period only, and the days where something was played
	CHECK_EQUAL(weekChart[0].toObject()["from"].toString().toStdString(), std::string("2026-06-27"));
	CHECK_EQUAL(weekChart[1].toObject()["from"].toString().toStdString(), std::string("2026-06-30"));
	CHECK_EQUAL(weekChart[1].toObject()["song_minutes"].toInt(), 3);
	CHECK_EQUAL(weekChart[1].toObject()["exercise_minutes"].toInt(), 10);
	CHECK_EQUAL(weekChart[1].toObject()["average_result_percent"].toDouble(), 92.);
	CHECK_EQUAL(weekChart[1].toObject()["average_difficulty_0_to_6"].toDouble(), 4.);

	// A month: 30 days, the patterns by five days
	const WeekReport month = WeekReport::create(history.data, attempts, TODAY, WeekReport::MONTH);
	CHECK(month.first==QDate(2026, 6, 1) && month.last==TODAY && month.period==WeekReport::MONTH);
	CHECK_EQUAL(month.dayCount, 30);
	CHECK(month.getPeriodTitle().startsWith("Last 30 days: "));
	CHECK_EQUAL(month.getBeforeTitle().toStdString(), std::string("30 days before"));
	CHECK_EQUAL(month.week.playCount, 8);
	CHECK_EQUAL(month.previous.playCount, 1);
	CHECK_EQUAL(month.week.dayCount, 6);
	CHECK_EQUAL(month.getSummary().value(2).toStdString(), std::string("Days played: 6 of 30 (30 days before: 1)."));
	CHECK_EQUAL(int(month.buckets.size()), 30);
	CHECK_EQUAL(month.firstBucket, 0);
	CHECK_EQUAL(month.buckets[4].label.toStdString(), std::string("5"));
	CHECK_EQUAL(month.buckets[4].playCount, 1);
	CHECK_EQUAL(int(month.curveBuckets.size()), 6);
	CHECK(month.curveBuckets[0].first==QDate(2026, 6, 1) && month.curveBuckets[0].last==QDate(2026, 6, 5) && month.curveBuckets[5].last==TODAY);
	CHECK_EQUAL(int(month.curves.size()), 1);
	CHECK_EQUAL(month.curves[0].name.toStdString(), std::string("Kick on the last sixteenth"));
	CHECK_EQUAL(int(month.curves[0].rates.size()), 6);
	CHECK(month.curves[0].rates[0]>0.15 && month.curves[0].rates[1]>0.15 && month.curves[0].rates[2]>0.15);	// The 5th, the 6th and the 15th of June
	CHECK(month.curves[0].rates[3]<0);																		// Nothing was played
	CHECK(month.curves[0].rates[4]>=0 && month.curves[0].rates[4]<0.12 && month.curves[0].rates[5]<0.12);
	const QJsonObject monthJson = month.toJson();
	CHECK_EQUAL(monthJson["period"].toString().toStdString(), std::string("month"));
	const QJsonObject pattern = monthJson["weak_patterns_during_the_period"].toArray()[0].toObject();
	CHECK_EQUAL(pattern["pattern"].toString().toStdString(), std::string("Kick on the last sixteenth"));
	CHECK_EQUAL(int(pattern["points"].toArray().size()), 5);
	CHECK_EQUAL(pattern["points"].toArray()[0].toObject()["to"].toString().toStdString(), std::string("2026-06-05"));
	const WeekReport monthBefore = WeekReport::create(history.data, attempts, TODAY, WeekReport::MONTH, 1);
	CHECK(monthBefore.first==QDate(2026, 5, 2) && monthBefore.last==QDate(2026, 5, 31));
	CHECK_EQUAL(monthBefore.week.playCount, 1);

	// A year: the twelve last months, the current one included
	const WeekReport year = WeekReport::create(history.data, attempts, TODAY, WeekReport::YEAR);
	CHECK(year.first==QDate(2025, 7, 1) && year.last==TODAY);
	CHECK_EQUAL(year.dayCount, 365);
	CHECK(year.getPeriodTitle().startsWith("Last 12 months: "));
	CHECK_EQUAL(year.week.playCount, 10);
	CHECK_EQUAL(year.previous.playCount, 2);
	CHECK_EQUAL(int(year.buckets.size()), 12);
	CHECK_EQUAL(year.buckets[0].label.toStdString(), (QLocale().monthName(7, QLocale::ShortFormat)+"\n2025").toStdString());
	CHECK_EQUAL(year.buckets[6].label.toStdString(), (QLocale().monthName(1, QLocale::ShortFormat)+"\n2026").toStdString());
	CHECK_EQUAL(year.buckets[7].label.toStdString(), QLocale().monthName(2, QLocale::ShortFormat).toStdString());
	CHECK_EQUAL(year.buckets[8].playCount, 1);		// March
	CHECK_EQUAL(year.buckets[11].playCount, 8);		// June
	CHECK_EQUAL(year.buckets[11].songSeconds, 7*180);
	CHECK_EQUAL(year.buckets[11].exerciseSeconds, 1800);
	CHECK_EQUAL(year.buckets[11].percent, (82+84+86+88+96+50+90+92)/8.);
	CHECK(year.buckets[11].last==TODAY);
	CHECK_EQUAL(int(year.curveBuckets.size()), 12);
	const WeekReport yearBefore = WeekReport::create(history.data, attempts, TODAY, WeekReport::YEAR, 1);
	CHECK(yearBefore.first==QDate(2024, 7, 1) && yearBefore.last==QDate(2025, 6, 30));
	CHECK_EQUAL(yearBefore.week.playCount, 2);
	CHECK(yearBefore.getPeriodTitle()==yearBefore.getPeriodText());

	// Everything: since the first song, nothing before to compare with
	const WeekReport all = WeekReport::create(history.data, attempts, TODAY, WeekReport::ALL, 3);
	CHECK(all.first==QDate(2025, 2, 15) && all.last==TODAY && all.ago==0);
	CHECK(all.getPeriodTitle().startsWith("Everything since "));
	CHECK(all.getBeforeTitle().isEmpty());
	CHECK_EQUAL(all.week.playCount, 12);
	CHECK_EQUAL(all.week.attemptCount, 4);
	CHECK_EQUAL(all.previous.playCount, 0);
	CHECK(all.newSongs.empty() && all.records.empty());
	CHECK_EQUAL(all.getSummary().value(0).toStdString(), std::string("Songs played in YARG: 12, 4 different ones."));
	CHECK_EQUAL(int(all.buckets.size()), 17); // Months, from February 2025 to June 2026
	CHECK_EQUAL(all.buckets[0].label.toStdString(), (QLocale().monthName(2, QLocale::ShortFormat)+" 25").toStdString());
	CHECK(all.buckets[0].first==QDate(2025, 2, 15));
	CHECK(!all.toJson().contains("same_time_before"));
	CHECK_EQUAL(int(all.toJson()["chart"].toArray().size()), 6); // The months with a song or an exercise

	// More than two years: one column for each year
	addPlay("A", 1300, 55);
	const WeekReport years = WeekReport::create(history.data, attempts, TODAY, WeekReport::ALL);
	CHECK_EQUAL(int(years.buckets.size()), 5); // From 2022 to 2026
	CHECK_EQUAL(years.buckets[0].label.toStdString(), std::string("2022"));
	CHECK_EQUAL(years.buckets[3].playCount, 2);
	CHECK_EQUAL(years.buckets[4].playCount, 10);
	CHECK(years.buckets[4].first==QDate(2026, 1, 1) && years.buckets[4].last==TODAY);

	// A long history: the report is computed in the thread of the interface, where the hits of the drum kit are read
	{
		History longHistory;
		for (int i=0; i<300; ++i)
		{
			longHistory.addSong(QString::number(i), "Rock", i%7, 120);
		}
		for (int i=0; i<3000; ++i)
		{
			SongHistory::Play& rPlay = longHistory.addPlay(QString::number(i%300), 1500-i/2, 70+i%30);
			for (int row=0; row<20; ++row) // As many rows as a real song
			{
				longHistory.addRow(rPlay, HANDS, row%2 ? SongBeats::MEDIUM : SongBeats::SLOW, 10, {0.03, 0.03});
				longHistory.addRow(rPlay, GROOVE, SongBeats::MEDIUM, 2, {0.03, 0.03, i<1500 ? 0.7 : 0.1});
			}
		}
		for (const WeekReport::Period period : {WeekReport::WEEK, WeekReport::YEAR, WeekReport::ALL})
		{
			QElapsedTimer timer;
			timer.start();
			const WeekReport report = WeekReport::create(longHistory.data, attempts, TODAY, period);
			std::cout << "    progress of 3000 plays, " << WeekReport::getPeriodKey(period).toStdString() << ": " << timer.elapsed() << " ms" << std::endl;
			CHECK(report.week.playCount>0);
		}
	}

	// For the assistants
	CHECK(WeekReport::findPeriod("year")==WeekReport::YEAR && WeekReport::findPeriod("all")==WeekReport::ALL && WeekReport::findPeriod("decade")==WeekReport::PERIOD_COUNT);
	CHECK_EQUAL(WeekReport::getPeriodKey(WeekReport::MONTH).toStdString(), std::string("month"));
}

TEST(patterns, "level of the songs, styles and tempos")
{
	History history;
	history.addSong("A", "Metal", 4, 170);
	history.addSong("B", "metal", 4, 165);
	history.addSong("C", "Rock", 4, 120);
	history.addSong("D", "Rock", 3, 110);
	history.addSong("E", "Rock", 1, 90);
	history.addSong("F", "Rock", 4, 120);
	history.data.songs["F"].charter = "eProDrums"; // Not counted
	history.addPlay("A", 5, 80);
	history.addPlay("A", 4, 84);
	history.addPlay("A", 3, 82);
	history.addPlay("B", 100, 90);
	history.addPlay("C", 2, 95);
	history.addPlay("D", 2, 97).kit = "Big kit";
	history.addPlay("E", 1, 99.7);
	history.addPlay("F", 1, 10);
	SongHistory::Play& rSlow = history.addPlay("C", 1, 99);
	rSlow.result.speed = 0.5f;
	history.addPlay("C", 1, 100).result.difficulty = SongChart::HARD;

	SongAnalysis::Filter filter = getFilter();
	std::vector<SongAnalysis::Song> songs = SongAnalysis::getSongs(history.data, filter);
	CHECK_EQUAL(getTitles(songs), std::string("C E D A B")); // The last played first
	const auto find = [&songs](const char* szTitle) {return *std::find_if(songs.begin(), songs.end(), [szTitle](const SongAnalysis::Song& song) {return song.pSong->title==szTitle;});};
	CHECK_EQUAL(find("A").best.percent, 84.);
	CHECK_EQUAL(find("A").playCount, 3);
	CHECK_EQUAL(find("C").best.percent, 95.); // Not the slow one, nor the easier one
	CHECK_EQUAL(find("C").playCount, 3);
	CHECK(find("A").bLevel);
	CHECK(std::abs(find("A").level-(84-(90+95+97/2.)/2.5))<0.001);
	CHECK(!find("E").bLevel);
	CHECK(find("E").isNearFullCombo());
	CHECK(!find("D").isNearFullCombo());

	const std::vector<SongAnalysis::Group>& styles = SongAnalysis::getStyles(songs);
	CHECK_EQUAL(int(styles.size()), 2);
	CHECK_EQUAL(styles[0].name.toStdString(), std::string("Rock"));
	CHECK_EQUAL(styles[1].songCount, 2);
	CHECK_EQUAL(styles[1].percent, 87.);
	CHECK(styles[1].bWeak && !styles[0].bWeak);
	CHECK_EQUAL(int(SongAnalysis::getTempos(songs).size()), 3);

	filter.style = "METAL";
	CHECK_EQUAL(getTitles(SongAnalysis::getSongs(history.data, filter)), std::string("A B"));
	filter.days = 30;
	CHECK_EQUAL(getTitles(SongAnalysis::getSongs(history.data, filter)), std::string("A"));
	filter = getFilter();
	filter.kit = "Big kit";
	CHECK_EQUAL(getTitles(SongAnalysis::getSongs(history.data, filter)), std::string("D"));
	filter = getFilter();
	filter.search = "band";
	CHECK_EQUAL(int(SongAnalysis::getSongs(history.data, filter).size()), 5);
	filter.drums = 4;
	filter.tempo = 3;
	CHECK_EQUAL(getTitles(SongAnalysis::getSongs(history.data, filter)), std::string("A B"));

	// What to play now
	filter = getFilter();
	CHECK_EQUAL(getTitles(SongAnalysis::propose(history.data, filter, SongAnalysis::TO_WORK_ON, 60)), std::string("A B"));
	CHECK_EQUAL(getTitles(SongAnalysis::propose(history.data, filter, SongAnalysis::TO_WORK_ON, 3)), std::string("A"));
	CHECK_EQUAL(getTitles(SongAnalysis::propose(history.data, filter, SongAnalysis::NEAR_FULL_COMBO, 60)), std::string("E"));
	CHECK_EQUAL(getTitles(SongAnalysis::propose(history.data, filter, SongAnalysis::FORGOTTEN, 60)), std::string("B"));
	const std::string session = getTitles(SongAnalysis::propose(history.data, filter, SongAnalysis::SESSION, 14));
	CHECK_EQUAL(session.substr(0, 1), std::string("E")); // Easy
	CHECK_EQUAL(int(session.size()), 7);
	CHECK(SongAnalysis::propose(SongHistory::Data(), filter, SongAnalysis::SESSION, 20).empty());
	history.addRow(history.data.plays[3], GROOVE, SongBeats::MEDIUM, 40, {0, 0, 1});
	CHECK_EQUAL(getTitles(SongAnalysis::propose(history.data, filter, SongAnalysis::ONE_PATTERN, 60, SongPattern::fromKey(GROOVE).getFamily())), std::string("B"));
}

namespace
{
	struct Part
	{
		const char*	szPattern;
		int			speed;
		int			count;	///< Beats in a song
		double		rate;	///< Chance to miss each note
	};

	/// Each song is a mix of these parts
	const std::vector<Part> PARTS = {{"0.0 0.6 24.1 24.6", SongBeats::SLOW, 100, 0.01}, {"0.5 24.5 36.0", SongBeats::FAST, 60, 0.25}, {"0.1 12.2 24.3 36.4", SongBeats::FAST, 60, 0.05}, {"0.0 0.6 24.1 24.6", SongBeats::MEDIUM, 80, 0.03}};

	void addBeats(FakeHistory& rHistory, const QString& title, const std::vector<double>& shares)
	{
		SongBeats beats;
		for (size_t i=0; i<PARTS.size(); ++i)
		{
			const int count = int(PARTS[i].count*shares[i]);
			if (count>0)
			{
				SongBeats::Row row;
				row.pattern = PARTS[i].szPattern;
				row.speed = PARTS[i].speed;
				row.count = count;
				row.noteCount = count*int(row.pattern.split(' ').size());
				row.tempo = 120;
				beats.rows.push_back(row);
			}
		}
		rHistory.data.songs[title].beats = beats;
	}

	/// @return Percentage
	double play(FakeHistory& rHistory, const QString& title, int daysAgo)
	{
		SongHistory::Play& rPlay = rHistory.addPlay(title, daysAgo, 90);
		int noteCount = 0;
		int missedCount = 0;
		for (const SongBeats::Row& row : rHistory.data.songs[title].beats.rows)
		{
			const auto it = std::find_if(PARTS.begin(), PARTS.end(), [&row](const Part& part) {return row.pattern==part.szPattern && row.speed==part.speed;});
			rHistory.addRow(rPlay, it->szPattern, it->speed, row.count, std::vector<double>(size_t(row.noteCount/row.count), it->rate));
			noteCount += rPlay.beats.rows.back().noteCount;
			missedCount += rPlay.beats.rows.back().missedCount;
		}
		rPlay.result.noteCount = noteCount;
		rPlay.result.rightCount = noteCount-missedCount;
		rPlay.result.percent = 100.*(noteCount-missedCount)/noteCount;
		return rPlay.result.percent;
	}

	/// Six songs played, four ones never
	void fillLibrary(FakeHistory& rHistory)
	{
		const std::vector<std::vector<double>> MIXES = {{1, 0, 0.5, 1}, {1, 1, 0, 0}, {0, 1, 1, 1}, {1, 0.5, 1, 0}, {0.5, 0.2, 0, 1}, {1, 1, 1, 1}};
		for (size_t i=0; i<MIXES.size(); ++i)
		{
			const QString title = QString("Played %1").arg(i+1);
			rHistory.addSong(title, i%2 ? "Rock" : "Metal", int(i)%4, 100+10*double(i));
			addBeats(rHistory, title, MIXES[i]);
			play(rHistory, title, int(i)+1);
		}
		rHistory.addSong("New easy", "Rock", 1, 100);
		addBeats(rHistory, "New easy", {2, 0, 0, 0});
		rHistory.addSong("New pattern", "Rock", 2, 110);
		addBeats(rHistory, "New pattern", {1, 0.6, 0, 1});
		rHistory.addSong("New hard", "Metal", 5, 120);
		addBeats(rHistory, "New hard", {0, 3, 0, 0});
		rHistory.addSong("New unknown", "Metal", 5, 120);
		SongBeats::Row row;
		row.pattern = "0.7 8.7 16.7 24.7 32.7 40.7";
		row.count = 100;
		row.noteCount = 600;
		rHistory.data.songs["New unknown"].beats.rows = {row};
		rHistory.addSong("Training", "", 1, 100);
		rHistory.data.songs["Training"].charter = SongHistory::CHARTER;
	}

	const SongAnalysis::Song* findSong(const std::vector<SongAnalysis::Song>& songs, const char* szTitle)
	{
		const auto it = std::find_if(songs.begin(), songs.end(), [szTitle](const SongAnalysis::Song& song) {return song.pSong->title==szTitle;});
		return it!=songs.end() ? &*it : nullptr;
	}
}

TEST(patterns, "songs never played: estimate and weak point")
{
	FakeHistory history(3);
	fillLibrary(history);
	SongAnalysis::Filter filter;
	filter.today = history.today;
	CHECK_EQUAL(int(SongAnalysis::getSongs(history.data, filter).size()), 6);
	filter.kind = SongAnalysis::ALL;
	CHECK_EQUAL(int(SongAnalysis::getSongs(history.data, filter).size()), 10);
	filter.days = 3;
	CHECK_EQUAL(int(SongAnalysis::getSongs(history.data, filter).size()), 3); // Never played: not in the last days
	filter.kind = SongAnalysis::NOT_PLAYED;
	const std::vector<SongAnalysis::Song> songs = SongAnalysis::getSongs(history.data, filter);
	CHECK_EQUAL(int(songs.size()), 4);
	CHECK(SongAnalysis::getStyles(songs).empty());
	CHECK(SongAnalysis::getTempos(songs).empty());
	CHECK(!findSong(songs, "New unknown")->bEstimate);
	CHECK(!findSong(songs, "New unknown")->hasPercent());
	for (const char* szTitle : {"New easy", "New pattern", "New hard"})
	{
		const SongAnalysis::Song song = *findSong(songs, szTitle);
		CHECK(song.bEstimate);
		CHECK(!song.isPlayed());
		FakeHistory other = history;
		double sum = 0;
		const int COUNT = 20;
		for (int i=0; i<COUNT; ++i)
		{
			sum += play(other, szTitle, 0)/COUNT;
		}
		CHECK(std::abs(song.estimate-sum)<3);
	}
	CHECK_EQUAL(findSong(songs, "New hard")->weakCount, 180);
	CHECK_EQUAL(findSong(songs, "New hard")->weakPoint.toStdString(), SongAnalysis::findPatterns(SongAnalysis::select(history.data, SongAnalysis::Filter()))[0].getName().toStdString());
	CHECK(findSong(songs, "New easy")->weakPoint.isEmpty());
	filter.style = "metal";
	filter.search = "unk";
	CHECK_EQUAL(int(SongAnalysis::getSongs(history.data, filter).size()), 1);

	// Not enough songs
	FakeHistory small;
	fillLibrary(small);
	small.data.plays.resize(4);
	for (const SongAnalysis::Song& song : SongAnalysis::getSongs(small.data, filter))
	{
		CHECK(!song.bEstimate);
	}
	CHECK(!SongAnalysis::Profile(SongAnalysis::select(small.data, SongAnalysis::Filter())).isValid());
}

TEST(patterns, "songs to try: close to other ones, or to progress")
{
	FakeHistory history(3);
	fillLibrary(history);
	const SongAnalysis::Profile profile(SongAnalysis::select(history.data, SongAnalysis::Filter()));
	CHECK(profile.isValid());

	std::vector<SongAnalysis::Suggestion> similar = SongAnalysis::findSimilar(history.data, profile, {"Played 2"}, 3);
	CHECK_EQUAL(int(similar.size()), 3);
	CHECK(similar[0].similarity>=similar[1].similarity);
	CHECK(similar[0].similarity<=1.0001);
	CHECK(!similar[0].reason.isEmpty());
	history.data.songs["New easy"].beats = history.data.songs["Played 2"].beats;
	similar = SongAnalysis::findSimilar(history.data, profile, {"Played 2"}, 3);
	CHECK_EQUAL(similar[0].song.pSong->title.toStdString(), std::string("New easy"));
	CHECK(similar[0].similarity>0.999);
	for (const SongAnalysis::Suggestion& suggestion : SongAnalysis::findSimilar(history.data, profile, {"Played 1", "Played 2", "New easy"}, 20, SongAnalysis::NOT_PLAYED))
	{
		CHECK(!suggestion.song.isPlayed());
		CHECK(suggestion.song.pSong->title!="New easy" && suggestion.song.pSong->title!="Training");
	}
	CHECK(SongAnalysis::findSimilar(history.data, profile, {"Nothing"}, 3).empty());

	addBeats(history, "New easy", {2, 0, 0, 0});
	const std::vector<SongAnalysis::Suggestion>& progress = SongAnalysis::findToProgress(history.data, profile, SongAnalysis::Filter(), 5);
	CHECK(!progress.empty());
	CHECK_EQUAL(progress[0].song.pSong->title.toStdString(), std::string("New pattern"));
	CHECK(progress[0].reason.contains(progress[0].song.weakPoint));
	for (const SongAnalysis::Suggestion& suggestion : progress)
	{
		CHECK(suggestion.song.pSong->title!="New hard"); // Too far
	}
	CHECK_EQUAL(int(SongAnalysis::propose(history.data, SongAnalysis::Filter(), SongAnalysis::NEW_SONGS, 60).size()), int(progress.size()));
	int newCount = 0;
	for (const SongAnalysis::Song& song : SongAnalysis::propose(history.data, SongAnalysis::Filter(), SongAnalysis::SESSION, 20))
	{
		newCount += !song.isPlayed();
	}
	CHECK(newCount>=1);
}

TEST(patterns, "songs without drums and spelling of the styles")
{
	FakeHistory history;
	history.addSong("A", "Pop Rock", 3, 120);
	history.addSong("B", "Pop Rock", 3, 120);
	history.addPlay("B", 1, 90);
	history.addSong("C", "Pop Rock", 3, 0, 0); // Its notes can not be read
	history.addSong("D", "Pop Rock", -1, 0, 0);
	history.addSong("E", "Rock", -1, 0, 0);
	history.addPlay("E", 2, 90); // Played, then deleted from the disk
	const auto find = [&history](int kind, int drums, const QString& style=QString(), const QStringList& songIds=QStringList())
	{
		SongAnalysis::Filter filter = getFilter();
		filter.kind = kind;
		filter.drums = drums;
		filter.style = style;
		filter.songIds = songIds;
		return getTitles(SongAnalysis::getSongs(history.data, filter));
	};
	CHECK_EQUAL(find(SongAnalysis::ALL, -1), std::string("B E A"));
	CHECK_EQUAL(find(SongAnalysis::NOT_PLAYED, -1), std::string("A"));
	CHECK_EQUAL(find(SongAnalysis::NOT_PLAYED, 3), std::string("A"));
	CHECK_EQUAL(find(SongAnalysis::NOT_PLAYED, SongAnalysis::WITHOUT_DRUMS), std::string("C D"));
	CHECK_EQUAL(find(SongAnalysis::ALL, -1, QString(), {"A", "D"}), std::string("A D")); // In a setlist
	CHECK_EQUAL(find(SongAnalysis::ALL, -1, "pop-rock"), std::string("B A"));

	// The songs which have a track for the Elite Drums
	history.data.songs["A"].eliteNotes = 800;
	SongAnalysis::Filter filter = getFilter();
	filter.kind = SongAnalysis::ALL;
	CHECK_EQUAL(filter.getContainsCount(), 0);
	filter.elite = SongAnalysis::WITH;
	CHECK_EQUAL(filter.getContainsCount(), 1);
	CHECK_EQUAL(getTitles(SongAnalysis::getSongs(history.data, filter)), std::string("A"));
	filter.elite = SongAnalysis::WITHOUT;
	CHECK_EQUAL(getTitles(SongAnalysis::getSongs(history.data, filter)), std::string("B E"));
}

TEST(patterns, "songs with or without a technique")
{
	FakeHistory history;
	const auto add = [&history](const char* szTitle, int fills, int rolls, int openings, double percent, double length=240)
	{
		SongHistory::Song& rSong = history.data.songs[history.addSong(szTitle, "Rock", 3, 120, length)];
		for (int i=0; i<SongTechniques::COUNT; ++i)
		{
			rSong.techniques.set(i, 0);
		}
		rSong.techniques.set(SongTechniques::FILLS, fills);
		rSong.techniques.set(SongTechniques::SNARE_ROLLS, rolls);
		rSong.techniques.set(SongTechniques::HI_HAT_OPENINGS, openings);
		history.addPlay(szTitle, 1, percent);
	};
	add("A", 0, 0, 5, 99);
	add("B", 4, 0, -1, 97);
	add("C", 8, 3, 0, 95);
	add("D", 12, 0, 0, 92);
	add("E", 40, 9, 0, 88);
	add("F", 13, 0, 0, 96, 1000); // More fills than D, but it is a long song
	const auto find = [&history](int technique, int contains, int length=-1)
	{
		SongAnalysis::Filter filter;
		filter.contains[size_t(technique)] = contains;
		filter.length = length;
		std::string titles;
		for (const SongAnalysis::Song& song : SongAnalysis::getSongs(history.data, filter))
		{
			titles += song.pSong->title.toStdString();
		}
		std::sort(titles.begin(), titles.end());
		return titles;
	};
	CHECK_EQUAL(find(SongTechniques::FILLS, SongAnalysis::ANY), std::string("ABCDEF"));
	CHECK_EQUAL(find(SongTechniques::FILLS, SongAnalysis::WITH), std::string("BCDEF"));
	CHECK_EQUAL(find(SongTechniques::FILLS, SongAnalysis::WITHOUT), std::string("A"));
	CHECK_EQUAL(find(SongTechniques::FILLS, SongAnalysis::A_LOT), std::string("DE"));
	CHECK_EQUAL(find(SongTechniques::HI_HAT_OPENINGS, SongAnalysis::WITH), std::string("A"));
	CHECK_EQUAL(find(SongTechniques::HI_HAT_OPENINGS, SongAnalysis::WITHOUT), std::string("CDEF")); // Not known in B
	CHECK_EQUAL(find(SongTechniques::FILLS, SongAnalysis::WITH, 2), std::string("F"));
	CHECK_EQUAL(find(SongTechniques::DOUBLE_PEDAL, SongAnalysis::A_LOT), std::string(""));
	CHECK_EQUAL(SongAnalysis::getLengthGroup(0), -1);

	// Icons: rolls are always there, fills only if there are a lot of them
	const SongAnalysis::TechniqueLevels levels(history.data);
	const auto getTags = [&](const char* szTitle) {return levels.getTags(history.data.songs[szTitle]);};
	CHECK(getTags("B").empty());
	CHECK(getTags("C")==std::vector<int>{SongTechniques::SNARE_ROLLS});
	CHECK(getTags("D")==std::vector<int>{SongTechniques::FILLS});
	CHECK(getTags("E")==(std::vector<int>{SongTechniques::SNARE_ROLLS, SongTechniques::FILLS}));
	SongHistory::Song song = history.data.songs["E"];
	for (int technique : {SongTechniques::DOUBLE_PEDAL, SongTechniques::SOLOS, SongTechniques::HI_HAT_OPENINGS})
	{
		song.techniques.set(technique, 1000);
	}
	const std::vector<int> tags = levels.getTags(song);
	CHECK_EQUAL(int(tags.size()), int(SongAnalysis::MAX_TAGS));
	CHECK(std::find(tags.begin(), tags.end(), int(SongTechniques::FILLS))==tags.end()); // The least remarkable one

	// From the easiest one to the hardest one, then an easier one
	const auto propose = [&history](int proposal, int technique, const SongAnalysis::Filter& filter, int minutes)
	{
		return getTitles(SongAnalysis::propose(history.data, filter, proposal, minutes, QString(), nullptr, technique));
	};
	CHECK_EQUAL(propose(SongAnalysis::TECHNIQUE, SongTechniques::FILLS, SongAnalysis::Filter(), 60), std::string("B C D E F"));
	CHECK_EQUAL(propose(SongAnalysis::TECHNIQUE, SongTechniques::SNARE_ROLLS, SongAnalysis::Filter(), 60), std::string("C E"));
	CHECK(propose(SongAnalysis::TECHNIQUE, SongTechniques::TRIPLETS, SongAnalysis::Filter(), 60).empty());
	CHECK(propose(SongAnalysis::TECHNIQUE, -1, SongAnalysis::Filter(), 60).empty());
	SongAnalysis::Filter filter;
	filter.contains[SongTechniques::SNARE_ROLLS] = SongAnalysis::WITHOUT;
	CHECK_EQUAL(filter.getContainsCount(), 1);
	CHECK_EQUAL(propose(SongAnalysis::SESSION, -1, filter, 60).find('E'), std::string::npos);
	CHECK_EQUAL(SongAnalysis::getProposalName(SongAnalysis::TECHNIQUE, SongTechniques::FILLS).toStdString(), std::string("Fills"));
}

TEST(patterns, "session without two tiring songs one after the other")
{
	FakeHistory history;
	for (int i=0; i<12; ++i)
	{
		const QString title = QString("Song %1").arg(i+1);
		SongHistory::Song& rSong = history.data.songs[history.addSong(title, "Rock", 3, 120, 180)];
		for (int technique=0; technique<SongTechniques::COUNT; ++technique)
		{
			rSong.techniques.set(technique, 0);
		}
		rSong.techniques.set(SongTechniques::DOUBLE_PEDAL, i<3 ? 500 : i==3 ? 5 : 0);
		history.addPlay(title, i+1, i<3 ? 82 : 90+i*0.7);
	}
	const std::vector<SongAnalysis::Song>& session = SongAnalysis::propose(history.data, SongAnalysis::Filter(), SongAnalysis::SESSION, 30);
	CHECK(session.size()>=8);
	const auto isTiring = [&session](size_t index) {return session[index].pSong->techniques.get(SongTechniques::DOUBLE_PEDAL)==500;};
	CHECK(!isTiring(0));
	int count = isTiring(0);
	for (size_t i=1; i<session.size(); ++i)
	{
		count += isTiring(i);
		CHECK(!isTiring(i) || !isTiring(i-1));
	}
	CHECK(count>=2);
}
