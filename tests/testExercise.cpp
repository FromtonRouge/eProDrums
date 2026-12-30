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
#include "Bench.h"
#include "ExercisePlayer.h"
#include "ExerciseList.h"
#include "ExerciseReport.h"
#include "ExerciseStats.h"
#include "Exercises.h"
#include "FakeAudioOutput.h"
#include "FakeLilypond.h"
#include "HiHatPedalElement.h"
#include "Lilypond.h"
#include "LilypondDlg.h"
#include "PortMidiLibrary.h"
#include "Score.h"
#include "ScoreCache.h"
#include "ScoreMatcher.h"
#include "SlotParameter.h"
#include "Statistics.h"
#include "Test.h"

#include <QtCore/QCoreApplication>
#include <QtCore/QEventLoop>
#include <QtCore/QFile>
#include <QtCore/QJsonDocument>
#include <QtCore/QJsonArray>
#include <QtCore/QRegularExpression>
#include <QtCore/QSettings>
#include <QtCore/QTemporaryDir>
#include <QtCore/QTimer>

#include <algorithm>
#include <cmath>
#include <map>
#include <set>
#include <sqlite3.h>

namespace
{
	/// A score of LilyPond: one bass drum for each measure
	QByteArray createNotes(int measureCount, const QByteArray& repeats)
	{
		QByteArray text("music\n");
		for (int i=0; i<measureCount; ++i) {text += QByteArray("written ")+QByteArray::number(i)+".0 "+QByteArray::number(i+1)+" 0.0 0 bassdrum\n";}
		text += "length "+QByteArray::number(measureCount)+".0\nscore\nsignature 0.0 4 4\n"+repeats;
		for (int i=0; i<measureCount; ++i) {text += "note "+QByteArray::number(i+1)+" "+QByteArray::number(i)+".0\n";}
		return text;
	}

	/// @return Index of the drawn notes in the order of the performance
	std::vector<int> getOrder(int measureCount, const QByteArray& repeats)
	{
		Score score;
		CHECK_EQUAL(score.load("<svg/>", createNotes(measureCount, repeats)).toStdString(), "");
		std::vector<int> order;
		for (const Score::Note& note : score.getNotes()) {order.push_back(note.index);}
		CHECK_EQUAL(score.getLength(), double(order.size()));
		return order;
	}

	ScoreMatcher::Expected note(double time, int pad, Score::HiHat hiHat=Score::HIHAT_ANY, bool bGrace=false, Score::Force force=Score::FORCE_ANY) {return ScoreMatcher::Expected{time, pad, hiHat, bGrace, force, 0};}
	ScoreMatcher::Hit hit(int time, int pad, Score::HiHat hiHat=Score::HIHAT_ANY, int reason=0) {return ScoreMatcher::Hit{time, pad, pad, 100, hiHat, reason};}

	std::vector<int> getStatuses(const ScoreMatcher::Report& report)
	{
		std::vector<int> statuses;
		for (const ScoreMatcher::Result& result : report.notes) {statuses.push_back(result.status);}
		return statuses;
	}

	/// Four eighth notes on the hi-hat, the last one is open, and a quarter note on the snare. 2/4
	const char* const HIHAT_NOTES =
		"music\nwritten 0.0 1 0.0 0 closedhihat\nwritten 0.125 2 0.0 0 closedhihat\nwritten 0.25 3 0.0 0 closedhihat\nwritten 0.375 4 0.0 0 openhihat\n"
		"written 0.25 5 0.0 0 snare\nlength 0.5\nscore\nsignature 0.0 2 4\ntempo 0.0 120.0\nnote 1 0.0\nnote 2 0.125\nnote 3 0.25\nnote 5 0.25\nnote 4 0.375\n";
}

TEST(exercise, "the repeats are played like a musician")
{
	CHECK_EQUAL(getOrder(3, ""), {1, 2, 3});
	CHECK_EQUAL(getOrder(3, "repeat 1.0 start 3\nrepeat 2.0 end 2\n"), {1, 2, 2, 2, 3});
	// Two endings
	CHECK_EQUAL(getOrder(4, "repeat 0.0 start 2\nrepeat 1.0 alternative -1 1\nrepeat 2.0 end 1\nrepeat 2.0 alternative 0 2\nrepeat 3.0 alternative 1\n"), {1, 2, 1, 3, 4});
	// Written in the voice of the hands and in the one of the feet
	CHECK_EQUAL(getOrder(4, "repeat 0.0 start 2\nrepeat 0.0 start 2\nrepeat 1.0 alternative -1 1\nrepeat 1.0 alternative -1 1\nrepeat 2.0 end 1\nrepeat 2.0 alternative 0 2\n"
			"repeat 2.0 end 1\nrepeat 2.0 alternative 0 2\nrepeat 3.0 alternative 1\nrepeat 3.0 alternative 1\n"), {1, 2, 1, 3, 4});
	// A repeat in a repeat with endings, then a D.S. with its own endings, then a fine
	CHECK_EQUAL(getOrder(9, "repeat 0.0 start 3\nrepeat 1.0 start 2\nrepeat 2.0 end 1\nrepeat 2.0 alternative -1 1 2\nrepeat 3.0 end 2\nrepeat 3.0 alternative 0 3\n"
			"repeat 4.0 alternative 1\nrepeat 4.0 segno\nrepeat 5.0 coda\nrepeat 6.0 dal-segno 1\nrepeat 6.0 coda\nrepeat 7.0 start 2\nrepeat 8.0 fine\nrepeat 9.0 end 1\n"),
		{1, 2, 2, 3, 1, 2, 2, 3, 1, 2, 2, 4, 5, 6, 5, 7, 8, 9, 8});
	// Repeats after the coda
	CHECK_EQUAL(getOrder(6, "repeat 0.0 segno\nrepeat 1.0 coda\nrepeat 3.0 dal-segno 1\nrepeat 4.0 start 2\nrepeat 5.0 end 1\n"), {1, 2, 3, 1, 4, 5, 5, 6});
}

namespace
{
	/// @return Number of times of each measure of the performance: "1/2", or "-" without a repeat
	std::string getRounds(int measureCount, const QByteArray& repeats, int firstMeasure=0, int lastMeasure=1000)
	{
		Score score;
		CHECK_EQUAL(score.load("<svg/>", createNotes(measureCount, repeats)).toStdString(), "");
		QStringList rounds;
		for (int i=firstMeasure; i<=std::min(lastMeasure, score.getMeasureCount()-1); ++i)
		{
			const double begin = score.getMeasures()[i].begin;
			const auto getText = [&](double moment)
			{
				const Score::Round round = score.getRound(moment, firstMeasure, lastMeasure);
				return round.count>1 ? QString("%1/%2").arg(round.number).arg(round.count) : QString("-");
			};
			CHECK(getText(begin)==getText(begin+0.99)); // The same from the first note to the bar line
			rounds << getText(begin+0.5);
		}
		return rounds.join(" ").toStdString();
	}
}

TEST(exercise, "the number on the cursor is the one of the current repeat")
{
	CHECK_EQUAL(getRounds(3, ""), "- - -");
	CHECK_EQUAL(getRounds(3, "repeat 1.0 start 3\nrepeat 2.0 end 2\n"), "- 1/3 2/3 3/3 -");
	CHECK_EQUAL(getRounds(3, "repeat 0.0 start 2\nrepeat 1.0 end 1\nrepeat 1.0 start 2\nrepeat 2.0 end 1\n"), "1/2 2/2 1/2 2/2 -");

	// "First and second endings": the endings have the number of their repeat, also the one which is played two times
	CHECK_EQUAL(getRounds(13, "repeat 0.0 start 2\nrepeat 3.0 alternative -1 1\nrepeat 4.0 end 1\nrepeat 4.0 alternative 0 2\nrepeat 5.0 alternative 1\nrepeat 5.0 start 2\n"
			"repeat 7.0 alternative -1 1\nrepeat 8.0 end 1\nrepeat 8.0 alternative 0 2\nrepeat 9.0 alternative 1\nrepeat 9.0 start 3\nrepeat 11.0 alternative -1 1 2\n"
			"repeat 12.0 end 2\nrepeat 12.0 alternative 0 3\nrepeat 13.0 alternative 1\n"),
		"1/2 1/2 1/2 1/2 2/2 2/2 2/2 2/2 1/2 1/2 1/2 2/2 2/2 2/2 1/3 1/3 1/3 2/3 2/3 2/3 3/3 3/3 3/3");

	// "Find your way: a complete song": it begins again after the D.S.
	const QByteArray song = "repeat 2.0 segno\nrepeat 2.0 start 2\nrepeat 4.0 alternative -1 1\nrepeat 5.0 end 1\nrepeat 5.0 alternative 0 2\nrepeat 6.0 alternative 1\nrepeat 6.0 start 3\n"
			"repeat 7.0 end 2\nrepeat 7.0 coda\nrepeat 9.0 dal-segno 1\n";
	const std::string verse = "1/2 1/2 1/2 2/2 2/2 2/2 ";
	CHECK_EQUAL(getRounds(12, song), "- - "+verse+"1/3 2/3 3/3 - - "+verse+"1/3 2/3 3/3 - - -");

	// A repeat in another one
	CHECK_EQUAL(getRounds(3, "repeat 0.0 start 2\nrepeat 1.0 start 2\nrepeat 2.0 end 1\nrepeat 3.0 end 1\n"), "1/2 1/2 2/2 1/2 2/2 1/2 2/2 2/2");

	// Only some bars: not repeated, then repeated
	CHECK_EQUAL(getRounds(12, song, 2, 4), "- - -");
	CHECK_EQUAL(getRounds(12, song, 4, 6), "1/2 2/2 2/2");
	CHECK_EQUAL(getRounds(12, song, 9, 10), "2/3 3/3");
}

TEST(exercise, "a note with a slash on its stem is played two times")
{
	Score score;
	const QByteArray notes =
		"music\nwritten 0.0 1 0.0 0 snare TremoloEvent accent\nwritten 0.03125 1 0.0 0 snare TremoloEvent second-hit\nwritten 0.0625 2 0.0 0 snare\nlength 0.25\n"
		"score\nsignature 0.0 1 4\nnote 1 0.0\nnote 2 0.0625\n";
	CHECK_EQUAL(score.load("<svg><g id=\"staff\"/></svg>", notes).toStdString(), "");
	const std::vector<Score::Note>& played = score.getNotes();
	CHECK_EQUAL(int(played.size()), 3);
	CHECK(!played[0].bSecond && played[1].bSecond && !played[2].bSecond);
	CHECK_EQUAL(played[1].index, played[0].index);
	CHECK_EQUAL(played[1].moment, 0.03125);
}

TEST(exercise, "the colors of LilyPond are readable by Qt")
{
	Score score;
	const QByteArray notes = "music\nwritten 0.0 1 0.0 0 snare\nlength 0.25\nscore\nsignature 0.0 1 4\nnote 1 0.0\n";
	CHECK_EQUAL(score.load("<svg><g color=\"rgba(94.1176%, 47.0588%, 0.0000%, 100.0000%)\"><g id=\"staff\"/></g><g color=\"rgba(100%, 0%, 0%, 50%)\"/></svg>", notes).toStdString(), "");
	CHECK_EQUAL(score.getSvg().toStdString(), "<svg><g color=\"#f07800\"><g id=\"staff\"/></g><g color=\"#ff0000\"/></svg>");
}

TEST(exercise, "the marks of the notes and the rolls")
{
	Score score;
	const QByteArray notes =
		"music\nwritten 0.0 1 0.0 0 snare accent\nwritten 0.0625 2 0.0 0 snare ghost\nwritten 0.125 3 0.0 0 snare marcato\nwritten 0.1875 4 0.0 0 snare tenuto\n"
		"written 0.25 5 0.0 0 snare roll=0.25 TremoloEvent accent\nlength 0.5\n"
		"score\nsignature 0.0 2 4\nnote 1 0.0\nnote 2 0.0625\nnote 3 0.125\nnote 4 0.1875\nnote 5 0.25\n";
	CHECK_EQUAL(score.load("<svg><g id=\"staff\"/></svg>", notes).toStdString(), "");
	std::vector<int> forces;
	for (const Score::Note& n : score.getNotes()) {forces.push_back(n.force);}
	CHECK_EQUAL(forces, {Score::FORCE_ACCENT, Score::FORCE_GHOST, Score::FORCE_ACCENT, Score::FORCE_ANY, Score::FORCE_ACCENT});
	CHECK_EQUAL(score.getNotes()[3].roll, 0.);
	CHECK_EQUAL(score.getNotes()[4].roll, 0.25);

	// Saved and read again
	ExerciseTake take;
	take.score = score;
	take.tempo = 120;
	take.end = 1000;
	for (const Score::Note& n : score.getNotes()) {take.expected.push_back(note(n.moment*2000, n.padType, n.hiHat, false, n.force));}
	take.expected.back().rollEnd = 1000;
	ExerciseTake copy;
	CHECK_EQUAL(copy.fromJson(QJsonDocument::fromJson(QJsonDocument(take.toJson()).toJson()).object()).toStdString(), "");
	CHECK(copy.expected[1].force==Score::FORCE_GHOST && copy.expected[3].force==Score::FORCE_ANY);
	CHECK(copy.expected[4].rollEnd==1000 && copy.expected[3].rollEnd==0);

	// Moments of the hits
	int pass = -1;
	CHECK(std::abs(copy.getMoment(250, &pass)-0.125)<1e-6 && pass==0);
	CHECK(std::abs(copy.getMoment(2750, &pass)-0.375)<1e-6 && pass==2);
	CHECK(copy.getMoment(-50, &pass)==0 && pass==0);
}

TEST(exercise, "a score with a legend, a pickup, a flam and percent repeats")
{
	Score score;
	const QByteArray notes =
		"music\nwritten 0.0 1 0.0 0 snare\nlength 0.25\n"
		"score\nsignature 0.0 1 4\nnote 1 0.0\n"
		"music\nwritten 0.0 2 0.0 0 snare\nwritten 0.25 3 0.0 1 snare\nwritten 0.25 4 0.0 1 snare\nwritten 0.25 5 0.0 0 snare accent\nwritten 1.25 5 1.0 0 snare accent\n"
		"written 0.5 6 0.0 0 hihat open\nwritten 0.75 7 0.0 0 cowbell\nlength 2.25\n"
		"score\nsignature 0.0 4 4\ntempo 0.0 90.0\npickup 0.25\nnote 2 0.0\nnote 4 0.25\nnote 5 0.25\nnote 6 0.5\nnote 7 0.75\n";
	CHECK_EQUAL(score.load("<svg><g id=\"staff\"/><g id=\"staff\"/></svg>", notes).toStdString(), "");
	CHECK_EQUAL(score.getSvg().toStdString(), "<svg><g id=\"staff\"/><g id=\"staff_2\"/></svg>");
	CHECK_EQUAL(int(score.getNotes().size()), 6); // The note 3 is not drawn
	CHECK_EQUAL(score.getTempo(), 90.);
	CHECK_EQUAL(score.getOffset(), 0.75);
	CHECK_EQUAL(score.getMeasureCount(), 3);
	CHECK(score.getNotes()[1].bGrace);
	CHECK(score.getNotes()[3].hiHat==Score::HIHAT_OPEN);
	CHECK_EQUAL(score.getNotes()[4].padType, int(Pad::UNKNOWN));
	CHECK_EQUAL(score.getNotes()[5].index, 5);

	Score copy;
	CHECK_EQUAL(copy.fromJson(QJsonDocument::fromJson(QJsonDocument(score.toJson()).toJson()).object()).toStdString(), "");
	CHECK_EQUAL(int(copy.getNotes().size()), 6);
	CHECK_EQUAL(copy.getSvg().toStdString(), score.getSvg().toStdString());

	CHECK(!score.load("<svg/>", "music\nlength 1.0\nscore\n").isEmpty());
	CHECK(!score.load("<svg/>", "").isEmpty());
	CHECK(!score.load("<svg/>", createNotes(2, "signature 1.0 5 64\n")).isEmpty()); // Not supported
	CHECK(!score.load("<svg/>", createNotes(2, "signature 0.29 3 4\n")).isEmpty()); // In the middle of a triplet
}

TEST(exercise, "the time signature and the tempo change in a score")
{
	const auto getMeasures = [](const std::vector<Score::Measure>& measures)
	{
		QStringList texts;
		for (const Score::Measure& measure : measures) {texts << QString("%1: %2/%3 %4").arg(measure.begin).arg(measure.beatCount).arg(measure.beatUnit).arg(measure.tempo);}
		return texts.join(", ").toStdString();
	};
	// 4/4, 7/4 played twice, then 6/8
	Score score;
	const QByteArray changes = "signature 1.0 7 4\nsignature 2.75 6 8\ntempo 0.0 120.0\ntempo 2.75 90.0\n";
	CHECK_EQUAL(score.load("<svg/>", createNotes(4, changes+"repeat 1.0 start 2\nrepeat 2.75 end 1\n")).toStdString(), "");
	CHECK_EQUAL(getMeasures(score.getDrawnMeasures()), "0: 4/4 120, 1: 7/4 120, 2.75: 6/8 90, 3.5: 6/8 90");
	CHECK_EQUAL(getMeasures(score.getMeasures()), "0: 4/4 120, 1: 7/4 120, 2.75: 7/4 120, 4.5: 6/8 90, 5.25: 6/8 90");
	CHECK(score.isTempoChanged());
	CHECK_EQUAL(score.findMeasure(0.99), 0);
	CHECK_EQUAL(score.findMeasure(2.75), 2);
	CHECK_EQUAL(score.findMeasure(100), 4);
	CHECK_EQUAL(score.getDuration(1, 120), 3.5);
	CHECK_EQUAL(score.getDuration(3, 60), 4.); // The other tempo changes in the same way: 45
	CHECK_EQUAL(score.getDuration(120), 2+3.5+3.5+2+2);

	// A measure cut by the next time signature, after an incomplete one
	CHECK_EQUAL(score.load("<svg/>", createNotes(3, "pickup 0.25\nsignature 1.625 3 4\n")).toStdString(), "");
	CHECK_EQUAL(getMeasures(score.getMeasures()), "-0.75: 4/4 0, 0.25: 4/4 0, 1.25: 3/8 0, 1.625: 3/4 0, 2.375: 3/4 0");
	CHECK_EQUAL(ExerciseReport::getBar(score, 1.5), 2);
	CHECK_EQUAL(ExerciseReport::getBarNumber(score, 2), 2);

	// A repeat which begins in the middle of a measure, as before
	CHECK_EQUAL(score.load("<svg/>", createNotes(3, "repeat 0.75 start 2\nrepeat 1.75 end 1\n")).toStdString(), "");
	CHECK_EQUAL(getMeasures(score.getMeasures()), "0: 4/4 0, 1: 4/4 0, 2: 4/4 0, 3: 4/4 0");
}

TEST(exercise, "only music is accepted from an assistant")
{
	for (const char* text : {"hh8 sn", "\\tempo 4 = 90 hh8 % #(system \"x\")\n sn", "\\override Stem.direction = #UP", "\\set x = ##t", "a #3 b #'red #\"text #(\"", "%{ #(x) %} sn",
		"sn^\"#(not a program)\"", "\\shape #'((0 . 0) (1 . -1)) Slur", "sn8 \\ghost sn"})
	{
		CHECK_EQUAL(Score::findProgram(text).toStdString(), "");
	}
	for (const char* text : {"#(system \"dir\")", "sn $(x)", "#{ sn #}", "\\include \"c:/secret.txt\"", "\\markup \\verbatim-file \"x\"", "\"a\\\"\" #(x)", "$x", "\\bookOutputName \"../x\"",
		"#`(1 ,(system \"dir\"))", "##(x)", "#'(1 . 2)#(x)", "#(1 2)"})
	{
		CHECK(!Score::findProgram(text).isEmpty());
	}
}

TEST(exercise, "a score written for LilyPond alone has the settings of eProDrums, which are removed when it is read again")
{
	const QString source = "%% title: Mine\n\\version \"2.26.0\"\n\\score { \\new DrumStaff \\drummode { sn4 \\ghost sn sn sn } }\n";
	const QString document = Lilypond::getDocument(source, "Mine \"quoted\"", "Play it");
	CHECK(document.startsWith("%% eProDrums: beginning of the settings"));
	CHECK(document.endsWith("%% eProDrums: end of the settings\n\n"+source));
	for (const char* pText : {"#(define epd-standalone #t)\n", "\\pointAndClickOff", "\nghost = #(define-music-function", "(define (epd-create-legend)", "\\header { title = \"Mine \\\"quoted\\\"\" }",
		"#(set! epd-instructions \"Play it\")", "paper-width = 210\\mm", "(%make-void-port", "\\bold \\override #'(baseline-skip . 4.8) \\epd-title"}) // A long title is on several lines
	{
		CHECK(document.contains(pText));
	}
	CHECK(!Score::findProgram(document).isEmpty()); // Nothing of it is read by eProDrums
	CHECK_EQUAL(Lilypond::removeSettings(document).toStdString(), source.toStdString());
	CHECK_EQUAL(Lilypond::removeSettings(source).toStdString(), source.toStdString());
	CHECK_EQUAL(Lilypond::getDocument(document, "Mine \"quoted\"", "Play it").toStdString(), document.toStdString()); // Only once

	// After the lines of the title, with the line ends of Windows, and twice
	const QString windows = QString("%% title: A\n"+document+document).replace("\n", "\r\n");
	CHECK_EQUAL(Lilypond::removeSettings(windows).toStdString(), QString("%% title: A\n"+source+source).replace("\n", "\r\n").toStdString());

	// Without the last line nothing is removed, and the lines are only the ones which begin like them: the program is seen
	const QString cut = document.left(document.indexOf("%% eProDrums: end"));
	CHECK_EQUAL(Lilypond::removeSettings(cut).toStdString(), cut.toStdString());
	const QString inside = "sn4 %% eProDrums: beginning of the settings\n#(system \"dir\")\n%% eProDrums: end of the settings\nsn4";
	CHECK_EQUAL(Lilypond::removeSettings(inside).toStdString(), inside.toStdString());
	CHECK(Score::findProgram(inside).contains("system"));
	const QString after = "%% eProDrums: beginning of the settings\n#(x)\n%% eProDrums: end of the settings\n#(system \"dir\")\n";
	CHECK(Score::findProgram(Lilypond::removeSettings(after)).contains("system"));
}

TEST(exercise, "hits compared with the score")
{
	const std::vector<ScoreMatcher::Expected> expected =
	{
		note(1000, Pad::HIHAT, Score::HIHAT_CLOSED), note(1000, Pad::BASS_DRUM), note(1250, Pad::HIHAT, Score::HIHAT_OPEN), note(1500, Pad::HIHAT, Score::HIHAT_CLOSED),
		note(1500, Pad::SNARE), note(1750, Pad::TOM1), note(2000, Pad::SNARE), note(2250, Pad::RIGHT_CRASH), note(3000, Pad::SNARE)
	};
	const std::vector<ScoreMatcher::Hit> hits =
	{
		hit(1010, Pad::HIHAT, Score::HIHAT_CLOSED), hit(990, Pad::BASS_DRUM), hit(1262, Pad::HIHAT, Score::HIHAT_CLOSED), hit(1507, Pad::SNARE), hit(1760, Pad::TOM2),
		hit(2004, Pad::SNARE, Score::HIHAT_ANY, MidiMessage::IGNORED_BECAUSE_GHOST), hit(2100, Pad::HIHAT_PEDAL), hit(2260, Pad::RIGHT_CRASH), hit(2400, Pad::SNARE)
	};
	const ScoreMatcher::Report report = ScoreMatcher::compare(expected, hits, 2500);
	CHECK_EQUAL(getStatuses(report), {ScoreMatcher::RIGHT, ScoreMatcher::RIGHT, ScoreMatcher::WRONG_HIHAT, ScoreMatcher::MISSING, ScoreMatcher::RIGHT,
			ScoreMatcher::WRONG_PAD, ScoreMatcher::REMOVED, ScoreMatcher::RIGHT, ScoreMatcher::PENDING});
	CHECK_EQUAL(report.extraHits, {8}); // Not the pedal: the foot closes the hi-hat
	CHECK_EQUAL(report.all.count, 8);
	CHECK_EQUAL(report.all.right, 4);
	CHECK(std::abs(report.all.average-(10-10+12+7+10)/5.)<0.01);
	CHECK_EQUAL(report.pads.at(Pad::HIHAT).count, 3);
	CHECK_EQUAL(report.pads.at(Pad::HIHAT).right, 1);
}

TEST(exercise, "fast notes, a missing one does not shift the others")
{
	std::vector<ScoreMatcher::Expected> expected;
	std::vector<ScoreMatcher::Hit> hits;
	for (int i=0; i<32; ++i)
	{
		expected.push_back(note(1000+i*75, Pad::SNARE)); // 16th notes at 200 bpm
		if (i!=10)
		{
			hits.push_back(hit(1000+i*75+(i%3-1)*15, Pad::SNARE));
		}
	}
	hits.push_back(hit(1000+20*75+35, Pad::SNARE)); // Double hit
	const ScoreMatcher::Report report = ScoreMatcher::compare(expected, hits, 10000);
	CHECK_EQUAL(report.all.right, 31);
	CHECK(report.notes[10].status==ScoreMatcher::MISSING);
	CHECK_EQUAL(int(report.extraHits.size()), 1);
}

TEST(exercise, "force of the accents and of the ghost notes")
{
	const auto play = [](const std::vector<std::pair<Score::Force, int>>& notes, const ScoreMatcher::Options& options=ScoreMatcher::Options())
	{
		std::vector<ScoreMatcher::Expected> expected;
		std::vector<ScoreMatcher::Hit> hits;
		for (size_t i=0; i<notes.size(); ++i)
		{
			expected.push_back(note(1000.+i*250, Pad::SNARE, Score::HIHAT_ANY, false, notes[i].first));
			hits.push_back(hit(1005+int(i)*250, Pad::SNARE));
			hits.back().velocity = notes[i].second;
		}
		return ScoreMatcher::compare(expected, hits, 60000, options);
	};
	const Score::Force ANY = Score::FORCE_ANY, GHOST = Score::FORCE_GHOST, ACCENT = Score::FORCE_ACCENT;
	const ScoreMatcher::Status RIGHT = ScoreMatcher::RIGHT, LOUD = ScoreMatcher::TOO_LOUD, SOFT = ScoreMatcher::TOO_SOFT;

	const ScoreMatcher::Report report = play({{ACCENT, 96}, {GHOST, 63}, {ANY, 80}, {GHOST, 64}, {ACCENT, 95}, {ANY, 80}, {ANY, 5}, {ANY, 80}});
	CHECK_EQUAL(getStatuses(report), {RIGHT, RIGHT, RIGHT, LOUD, SOFT, RIGHT, RIGHT, RIGHT}); // The other notes are not checked
	CHECK_EQUAL(report.all.right, 6);
	CHECK_EQUAL(report.pads.at(Pad::SNARE).forceErrors, 2);
	CHECK(std::abs(report.all.average-5)<0.01 && report.all.deviation<0.01); // All of them are on time
	CHECK_EQUAL(report.saturatedCount, 0);

	ScoreMatcher::Options options;
	options.force.bChecked = false;
	CHECK_EQUAL(play({{ACCENT, 10}, {ANY, 80}, {GHOST, 127}}, options).all.right, 3);

	// Other values
	options.force = ScoreMatcher::ForceCheck();
	options.force.ghostLimit = 40;
	options.force.accentPercent = 50;
	CHECK_EQUAL(getStatuses(play({{ACCENT, 119}, {ANY, 80}, {GHOST, 39}, {GHOST, 40}, {ACCENT, 120}}, options)), {SOFT, RIGHT, RIGHT, LOUD, RIGHT});
	CHECK_EQUAL(play({{ACCENT, 90}, {ANY, 90}, {ANY, 90}}, options).saturatedCount, 1); // 135

	// The other hits already have the maximum velocity: nobody can play louder
	const ScoreMatcher::Report saturated = play({{ACCENT, 120}, {ANY, 127}, {ANY, 127}, {ACCENT, 127}});
	CHECK_EQUAL(saturated.all.right, 4);
	CHECK_EQUAL(saturated.saturatedCount, 2);

	// Nothing to compare with, or only ghost notes
	CHECK_EQUAL(play({{ACCENT, 40}, {ACCENT, 40}}).all.right, 2);
	CHECK_EQUAL(getStatuses(play({{ACCENT, 40}, {GHOST, 20}, {ACCENT, 64}})), {SOFT, RIGHT, RIGHT});
}

TEST(exercise, "a hit is right at most 70 ms before or after its note, as in YARG")
{
	CHECK_EQUAL(int(ScoreMatcher::WINDOW), 70);
	const std::vector<ScoreMatcher::Expected> expected = {note(1000, Pad::SNARE), note(2000, Pad::SNARE), note(3000, Pad::SNARE), note(4000, Pad::SNARE)};
	const std::vector<ScoreMatcher::Hit> hits = {hit(930, Pad::SNARE), hit(2070, Pad::SNARE), hit(2929, Pad::SNARE), hit(4071, Pad::SNARE)};
	const ScoreMatcher::Report report = ScoreMatcher::compare(expected, hits, 10000);
	CHECK(report.notes.size()==4);
	CHECK(report.notes[0].status==ScoreMatcher::RIGHT && report.notes[0].difference==-70);
	CHECK(report.notes[1].status==ScoreMatcher::RIGHT && report.notes[1].difference==70);
	CHECK(report.notes[2].status==ScoreMatcher::MISSING);
	CHECK(report.notes[3].status==ScoreMatcher::MISSING);
	CHECK_EQUAL(report.all.right, 2);
}

TEST(exercise, "precise timing: the window of each note is the one of the Precision profile of YARG")
{
	// Far from each other, then every 75 ms, then every 50 ms. The last note has nothing after it
	std::vector<ScoreMatcher::Expected> expected = {note(1000, Pad::SNARE), note(2000, Pad::SNARE), note(2000, Pad::BASS_DRUM), note(3000, Pad::SNARE)};
	for (int i=1; i<=4; ++i) {expected.push_back(note(3000+75*i, Pad::SNARE));}
	for (int i=1; i<=4; ++i) {expected.push_back(note(3300+50*i, Pad::HIHAT));}
	const auto isNear = [](double a, double b) {return std::abs(a-b)<0.01;};
	const std::vector<double> usual = ScoreMatcher::getWindows(expected, false);
	CHECK(usual.size()==expected.size() && std::all_of(usual.begin(), usual.end(), [](double window) {return window==ScoreMatcher::WINDOW;}));
	const std::vector<double> windows = ScoreMatcher::getWindows(expected, true);
	CHECK(windows.size()==expected.size());
	CHECK(isNear(windows[0], 65) && isNear(windows[1], 65) && isNear(windows[2], 65));
	CHECK(isNear(windows[5], (std::pow(75./130, 2)*(130-50*0.60615)+50*0.60615)/2));	// 31.74 ms
	CHECK(isNear(windows[9], 25) && isNear(windows[10], 25));
	CHECK(isNear(windows[11], (std::pow(90./130, 2)*(130-50*0.60615)+50*0.60615)/2));	// 25 ms before it, half of the largest window after it: 39.04 ms

	// The first hit of a flam has the window of its note
	const std::vector<ScoreMatcher::Expected> flam = {note(1925, Pad::SNARE), note(2000-ScoreMatcher::GRACE_TIME, Pad::SNARE, Score::HIHAT_ANY, true), note(2000, Pad::SNARE), note(2075, Pad::SNARE)};
	const std::vector<double> flamWindows = ScoreMatcher::getWindows(flam, true);
	CHECK(isNear(flamWindows[1], flamWindows[2]) && isNear(flamWindows[2], windows[5]) && isNear(flamWindows[0], windows[5]));

	// 66 ms late: right with the default profile, not with this one. 64 ms: right with both
	const std::vector<ScoreMatcher::Expected> slow = {note(1000, Pad::SNARE), note(2000, Pad::SNARE), note(3000, Pad::SNARE)};
	const std::vector<ScoreMatcher::Hit> hits = {hit(1066, Pad::SNARE), hit(2064, Pad::SNARE), hit(2935, Pad::SNARE)};
	ScoreMatcher::Options options;
	CHECK_EQUAL(ScoreMatcher::compare(slow, hits, 10000, options).all.right, 3);
	options.bPrecise = true;
	const ScoreMatcher::Report report = ScoreMatcher::compare(slow, hits, 10000, options);
	CHECK(report.notes[0].status==ScoreMatcher::MISSING && report.notes[1].status==ScoreMatcher::RIGHT && report.notes[2].status==ScoreMatcher::RIGHT);
	CHECK(report.restHits.empty()); // Too late: it is already an error

	// Fast notes: 40 ms late is too much
	std::vector<ScoreMatcher::Expected> fast;
	std::vector<ScoreMatcher::Hit> late, good;
	for (int i=0; i<8; ++i)
	{
		fast.push_back(note(1000+75*i, Pad::SNARE));
		late.push_back(hit(1040+75*i, Pad::SNARE));
		good.push_back(hit(1025+75*i, Pad::SNARE));
	}
	CHECK_EQUAL(ScoreMatcher::compare(fast, good, 10000, options).all.right, 8);
	CHECK(ScoreMatcher::compare(fast, late, 10000, options).all.right<=1);
	CHECK_EQUAL(ScoreMatcher::compare(fast, late, 10000).all.right, 8);
}

TEST(exercise, "what the drum kit can't do with its hi-hat pedal is not checked")
{
	const std::vector<ScoreMatcher::Expected> expected = {note(1000, Pad::HIHAT, Score::HIHAT_CLOSED), note(1000, Pad::HIHAT_PEDAL), note(1500, Pad::HIHAT, Score::HIHAT_OPEN),
		note(2000, Pad::HIHAT, Score::HIHAT_HALF_OPEN), note(2000, Pad::SNARE), note(2500, Pad::HIHAT_PEDAL), note(3000, Pad::HIHAT, Score::HIHAT_OPEN)};
	const std::vector<ScoreMatcher::Hit> hits = {hit(1000, Pad::HIHAT, Score::HIHAT_CLOSED), hit(1500, Pad::HIHAT, Score::HIHAT_CLOSED), hit(2000, Pad::HIHAT, Score::HIHAT_CLOSED),
		hit(2000, Pad::SNARE), hit(2700, Pad::HIHAT_PEDAL)};

	const ScoreMatcher::Report usual = ScoreMatcher::compare(expected, hits, 10000);
	CHECK(getStatuses(usual)==std::vector<int>({ScoreMatcher::RIGHT, ScoreMatcher::MISSING, ScoreMatcher::WRONG_HIHAT, ScoreMatcher::WRONG_HIHAT, ScoreMatcher::RIGHT, ScoreMatcher::MISSING, ScoreMatcher::MISSING}));
	CHECK_EQUAL(usual.all.count, 7);
	CHECK_EQUAL(usual.all.right, 2);

	// No controller: the state of the hi-hat is not known
	ScoreMatcher::Options options;
	options.bNoControl = true;
	const ScoreMatcher::Report noControl = ScoreMatcher::compare(expected, hits, 10000, options);
	CHECK(getStatuses(noControl)==std::vector<int>({ScoreMatcher::RIGHT, ScoreMatcher::MISSING, ScoreMatcher::RIGHT, ScoreMatcher::RIGHT, ScoreMatcher::RIGHT, ScoreMatcher::MISSING, ScoreMatcher::MISSING}));
	CHECK_EQUAL(noControl.all.count, 7);

	// No trigger for the pedal: its notes are not counted, the state is still checked
	options.bNoControl = false;
	options.bNoPedal = true;
	const ScoreMatcher::Report noPedal = ScoreMatcher::compare(expected, hits, 10000, options);
	CHECK(getStatuses(noPedal)==std::vector<int>({ScoreMatcher::RIGHT, ScoreMatcher::PENDING, ScoreMatcher::WRONG_HIHAT, ScoreMatcher::WRONG_HIHAT, ScoreMatcher::RIGHT, ScoreMatcher::PENDING, ScoreMatcher::MISSING}));
	CHECK_EQUAL(noPedal.all.count, 5);

	options.bNoControl = true;
	const ScoreMatcher::Report report = ScoreMatcher::compare(expected, hits, 10000, options);
	CHECK(getStatuses(report)==std::vector<int>({ScoreMatcher::RIGHT, ScoreMatcher::PENDING, ScoreMatcher::RIGHT, ScoreMatcher::RIGHT, ScoreMatcher::RIGHT, ScoreMatcher::PENDING, ScoreMatcher::MISSING}));
	CHECK_EQUAL(report.all.count, 5); // The notes of the pedal are not counted
	CHECK_EQUAL(report.all.right, 4);
	CHECK_EQUAL(report.counts[ScoreMatcher::PENDING], 0);
	CHECK(report.pads.count(Pad::HIHAT_PEDAL)==0 && report.pads.at(Pad::HIHAT).right==3);
	CHECK(report.extraHits.empty() && report.restHits.empty()); // A pedal which is hit anyway is not an error
}

TEST(exercise, "hits on the rests")
{
	const std::vector<ScoreMatcher::Expected> expected = {note(1000, Pad::SNARE), note(2000, Pad::SNARE), note(2000, Pad::HIHAT), note(3000, Pad::SNARE), note(4000, Pad::UNKNOWN)};
	const auto play = [&expected](std::vector<ScoreMatcher::Hit> hits, bool bAll=true)
	{
		for (const ScoreMatcher::Expected& e : expected)
		{
			if (bAll && e.padType>=0) {hits.push_back(hit(int(e.time), e.padType));}
		}
		std::stable_sort(hits.begin(), hits.end(), [](const ScoreMatcher::Hit& a, const ScoreMatcher::Hit& b) {return a.time<b.time;});
		ScoreMatcher::Options options;
		options.begin = 900;
		options.end = 5000;
		const ScoreMatcher::Report report = ScoreMatcher::compare(expected, hits, 10000, options);
		std::vector<int> times;
		for (int i : report.restHits)
		{
			CHECK(std::count(report.extraHits.begin(), report.extraHits.end(), i)==1);
			times.push_back(hits[i].time);
		}
		return times;
	};
	const std::vector<int> none;
	CHECK_EQUAL(play({}), none);
	CHECK_EQUAL(play({hit(1500, Pad::SNARE), hit(2500, Pad::TOM1)}), {1500, 2500});
	CHECK_EQUAL(play({hit(1060, Pad::SNARE), hit(1200, Pad::SNARE)}), {1200}); // The first one is a double trigger
	CHECK_EQUAL(play({hit(2020, Pad::TOM1), hit(2080, Pad::TOM1)}), {2080}); // Vibrations of the snare
	CHECK_EQUAL(play({hit(1500, Pad::SNARE), hit(1520, Pad::TOM1), hit(1560, Pad::SNARE)}), {1500}); // Only one error
	CHECK_EQUAL(play({hit(500, Pad::SNARE), hit(4950, Pad::SNARE), hit(6000, Pad::SNARE)}), none); // Before and after the exercise
	CHECK_EQUAL(play({hit(1500, Pad::HIHAT_PEDAL), hit(1500, Pad::SNARE, Score::HIHAT_ANY, MidiMessage::IGNORED_BECAUSE_GHOST)}), none);
	CHECK_EQUAL(play({hit(4000, Pad::TOM1)}), none); // Instead of the pad which is not on the drum kit
	CHECK_EQUAL(play({hit(1130, Pad::SNARE), hit(2000, Pad::SNARE), hit(2000, Pad::HIHAT), hit(3000, Pad::SNARE)}, false), none); // Too late: already an error

	// A roll: the user chooses the number of hits
	std::vector<ScoreMatcher::Expected> roll = {note(1000, Pad::SNARE), note(3000, Pad::SNARE)};
	roll[0].rollEnd = 2000;
	std::vector<ScoreMatcher::Hit> hits;
	for (int time=1000; time<=2000; time+=110) {hits.push_back(hit(time, Pad::SNARE));}
	hits.push_back(hit(1555, Pad::TOM1));
	hits.push_back(hit(2500, Pad::SNARE));
	hits.push_back(hit(3000, Pad::SNARE));
	const ScoreMatcher::Report report = ScoreMatcher::compare(roll, hits, 10000);
	CHECK_EQUAL(report.all.right, 2);
	CHECK(report.restHits.size()==1 && hits[report.restHits[0]].time==2500);
	CHECK(std::abs(report.getPercent()-200/3.)<0.01);
}

TEST(exercise, "the lists of eProDrums")
{
	// The drawings are checked with the real LilyPond: see eProDrumsDocImages --exercises
	std::set<QString> used;
	for (const QString& title : ExerciseList::getProvidedLists())
	{
		ExerciseList list;
		CHECK_EQUAL(list.readProvidedList(title).toStdString(), "");
		CHECK(list.title==title && !list.description.isEmpty() && list.hasAllProvided(title));
		for (ExerciseList::Node* pNode : list.getExercises())
		{
			CHECK(used.insert(pNode->provided).second); // Only in one list
			CHECK_EQUAL(pNode->load().toStdString(), "");
			CHECK(pNode->pParent!=&list.getRoot());
			CHECK(pNode->name==pNode->score.title && pNode->name!="?" && !pNode->score.instructions.isEmpty());
			CHECK(pNode->score.source.contains("\\drummode") && pNode->score.source.contains("\\tempo 4 = "));
			CHECK(pNode->score.source.contains("bda") || !pNode->provided.startsWith("double-pedal")); // The left foot has its own place
		}
	}
	const QStringList& files = Exercises::getProvidedFiles();
	CHECK_EQUAL(int(files.size()), 120);
	CHECK_EQUAL(int(used.size()), int(files.size()));
	ExerciseList list;
	CHECK(!list.readProvidedList("Other").isEmpty() && !list.addProvided("Other"));
}

TEST(exercise, "the scores of the user are in a second list, which is in no pack")
{
	QTemporaryDir dir;
	const std::function<std::string(const ExerciseList::Node&)> toText = [&toText](const ExerciseList::Node& folder)
	{
		std::string text;
		for (const ExerciseList::Node::Ptr& pNode : folder.children)
		{
			text += (text.empty() ? "" : ", ")+pNode->name.toStdString()+(pNode->bFolder ? "["+toText(*pNode)+"]" : "");
		}
		return text;
	};
	ExerciseList list;
	const auto add = [&list](const char* pName, bool bFolder, int folder)
	{
		ExerciseList::Node::Ptr pNode(new ExerciseList::Node);
		pNode->bFolder = bFolder;
		pNode->name = pName;
		pNode->score.title = pName;
		pNode->score.source = bFolder ? QString() : QString("sn4 sn %% %1").arg(pName);
		const int id = pNode->id;
		CHECK(id>ExerciseList::SCORES && list.add(std::move(pNode), folder).isEmpty());
		return id;
	};
	const QStringList LESSONS = ExerciseList::getProvidedLists();
	CHECK(list.readProvidedList(LESSONS[0]).isEmpty());
	const size_t count = list.getExercises().size();
	ExerciseList provided;
	CHECK(provided.readProvidedList(LESSONS[0]).isEmpty() && list.isSamePack(provided));

	// As the previous versions did: the songs are in the pack
	const int songs = add("My Songs", true, ExerciseList::ROOT);
	const int score = add("Full score", false, add("Song A", true, songs));
	const int mine = add("Mine", true, ExerciseList::ROOT);
	CHECK(!ExerciseList::isScore(*list.find(score)) && !list.isSamePack(provided));
	CHECK(list.moveToScores({"My Songs", "My Patterns"}) && !list.moveToScores({"My Songs", "Song A"}));
	CHECK(ExerciseList::isScore(*list.find(score)) && list.find(songs)->pParent==&list.getScores());
	CHECK_EQUAL(toText(list.getScores()), "My Songs[Song A[Full score]]");
	CHECK(list.getExercises().size()==count+1 && list.getExercises().back()->id==score); // After the ones of the pack
	CHECK(!list.isSamePack(provided)); // A folder of the user is still there
	ExerciseList::Nodes removed;
	list.remove(mine, removed);
	CHECK(list.isSamePack(provided));
	list.description += " and more";
	CHECK(!list.isSamePack(provided));
	list.description = provided.description;

	// Its first level has its own id, and it can't be moved or removed
	const int dropped = add("Dropped", false, ExerciseList::SCORES);
	CHECK_EQUAL(toText(list.getScores()), "My Songs[Song A[Full score]], Dropped");
	CHECK(list.find(ExerciseList::SCORES)==&list.getScores() && list.find(ExerciseList::ROOT)==&list.getRoot());
	CHECK(!list.move({ExerciseList::SCORES}, mine).isEmpty() && !list.move({ExerciseList::ROOT}, songs).isEmpty());
	list.remove(ExerciseList::SCORES, removed);
	CHECK_EQUAL(int(list.getScores().children.size()), 2);

	// It is not in the file of the pack, it has its own file
	const QString packPath = dir.filePath("pack.exercisepack");
	const QString scoresPath = dir.filePath("my-scores.exercisepack");
	CHECK(list.write(packPath).isEmpty() && list.writeScores(scoresPath).isEmpty());
	ExerciseList other;
	CHECK(other.read(packPath).isEmpty());
	CHECK(other.getScores().children.empty() && other.getExercises().size()==count);
	CHECK(other.readScores(scoresPath).isEmpty());
	CHECK_EQUAL(toText(other.getScores()), "My Songs[Song A[Full score]], Dropped");
	CHECK(other.getExercises().size()==count+2 && ExerciseList::isScore(*other.getExercises().back()));
	CHECK_EQUAL(other.getExercises().back()->score.source.toStdString(), "sn4 sn %% Dropped");
	CHECK(!other.readScores(dir.filePath("nothing")).isEmpty());
	CHECK_EQUAL(int(other.getScores().children.size()), 2);

	// Another pack is read: the scores stay
	ExerciseList next;
	CHECK(next.readProvidedList(LESSONS[1]).isEmpty());
	const size_t nextCount = next.getExercises().size();
	list.takePack(next);
	CHECK(list.title==LESSONS[1] && list.getExercises().size()==nextCount+2 && list.find(score) && list.find(dropped));
	CHECK(list.read(packPath).isEmpty());
	CHECK(list.title==LESSONS[0] && list.find(score) && list.getExercises().size()==count+2);

	// Undo: a node can come back from the other list
	const ExerciseList::Shape pack = list.getShape();
	const ExerciseList::Shape scores = list.getScoresShape();
	CHECK(list.move({dropped}, ExerciseList::ROOT, 0).isEmpty());
	CHECK(!ExerciseList::isScore(*list.find(dropped)) && !(list.getShape()==pack) && !(list.getScoresShape()==scores));
	ExerciseList::Nodes others;
	list.setShape(pack, scores, others);
	CHECK(ExerciseList::isScore(*list.find(dropped)) && others.empty());
	CHECK(list.getShape()==pack && list.getScoresShape()==scores);
}

TEST(exercise, "the drawn scores are kept on the computer")
{
	const Score drawn = FakeLilypond::read(FakeLilypond::getFiles().front());
	Score score;
	score.title = "Title";
	score.source = "sn4 sn sn sn";
	CHECK(!ScoreCache::read(score) && score.isEmpty());
	Score written = drawn;
	written.title = score.title;
	written.instructions.clear();
	written.source = score.source;
	ScoreCache::write(written);
	CHECK(ScoreCache::read(score));
	CHECK(score.getNotes().size()==drawn.getNotes().size() && score.getSvg()==drawn.getSvg() && score.title=="Title");
	for (int i=0; i<3; ++i) // Each text is in the drawing
	{
		Score other;
		other.title = i==0 ? "Other" : "Title";
		other.instructions = i==1 ? "Other" : "";
		other.source = i==2 ? "sn4 sn sn" : "sn4 sn sn sn";
		CHECK(!ScoreCache::read(other) && other.isEmpty());
	}

	// A damaged file is drawn again
	const QDir dir(QSettings().value("ExerciseList/Cache").toString());
	QFile file(dir.filePath(dir.entryList(QDir::Files, QDir::Time).front()));
	CHECK(file.open(QIODevice::WriteOnly) && file.write("{")==1);
	file.close();
	Score damaged;
	damaged.title = score.title;
	damaged.source = score.source;
	CHECK(!ScoreCache::read(damaged) && damaged.isEmpty() && damaged.source==score.source);
}

TEST(exercise, "LilyPond draws a score")
{
	Lilypond lilypond;
	lilypond.setProgram(QCoreApplication::applicationFilePath());
	const auto draw = [&lilypond](const QString& source, QString& rError)
	{
		Score result;
		QEventLoop loop;
		QTimer::singleShot(10000, &loop, &QEventLoop::quit);
		lilypond.draw(source, "Title", "Text", QString(), [&](const Score& score, const QString& error) {result = score; rError = error; QTimer::singleShot(0, &loop, &QEventLoop::quit);});
		loop.exec();
		return result;
	};
	QString error;
	Score score = draw("sn4 sn", error);
	CHECK_EQUAL(error.toStdString(), "");
	CHECK(!score.isEmpty() && score.title=="Title" && score.instructions=="Text" && score.source=="sn4 sn");
	score = draw("sn4 crash", error); // One more try
	CHECK_EQUAL(error.toStdString(), "");
	CHECK(!score.isEmpty());
	score = draw("sn4 error", error);
	CHECK(score.isEmpty());
	CHECK_EQUAL(error.toStdString(), "score.ly:1:1: error: this is not music\nUnbound variable: ly:unknown");
}

TEST(exercise, "the version of LilyPond is known, and an old one can be replaced")
{
	QTemporaryDir dir;
	const auto create = [&dir](const QString& version)
	{
		const QDir folder(dir.filePath("lilypond-"+version));
		CHECK(folder.mkpath("bin") && folder.mkpath("share/lilypond/"+version+"/fonts/otf"));
		QFile program(folder.filePath("bin/lilypond"));
		CHECK(program.open(QIODevice::WriteOnly));
		return program.fileName();
	};
	const QString old = create("2.24.0");
	CHECK_EQUAL(Lilypond::getVersion(old).toStdString(), "2.24.0");
	CHECK(LilypondDlg::isOld(old));
	CHECK(LilypondDlg::isOld(create("2.9.1")));
	CHECK(!LilypondDlg::isOld(create("2.26.0")));
	CHECK(!LilypondDlg::isOld(create("2.27.3")));
	CHECK(Lilypond::getVersion(create("current")).isEmpty());

	// Nothing is drawn with the old one
	Lilypond lilypond;
	lilypond.setProgram(old);
	QString message;
	lilypond.draw("sn4", QString(), QString(), QString(), [&message](const Score&, const QString& error) {message = error;});
	CHECK(message.contains("2.26"));
	CHECK(!lilypond.isRunning());
	CHECK(Lilypond::getVersion(dir.filePath("nothing")).isEmpty());
}

TEST(exercise, "a flam is two hits")
{
	const std::vector<ScoreMatcher::Expected> expected = {note(1000, Pad::SNARE), note(1465, Pad::SNARE, Score::HIHAT_ANY, true), note(1500, Pad::SNARE)};
	CHECK_EQUAL(ScoreMatcher::compare(expected, {hit(1000, Pad::SNARE), hit(1480, Pad::SNARE), hit(1505, Pad::SNARE)}, 3000).all.right, 3);
	const ScoreMatcher::Report report = ScoreMatcher::compare(expected, {hit(1000, Pad::SNARE), hit(1505, Pad::SNARE)}, 3000);
	CHECK_EQUAL(getStatuses(report), {ScoreMatcher::RIGHT, ScoreMatcher::MISSING, ScoreMatcher::RIGHT});
}

TEST(exercise, "settings with a name")
{
	const Slot::Ptr pSlot = createSlot();
	const SlotParameter::List parameters = SlotParameter::getAll(*pSlot);
	std::map<QString, int> keys;
	for (const SlotParameter& parameter : parameters)
	{
		++keys[parameter.key];
		AnyProperty::Value value;
		CHECK_EQUAL(parameter.convert(parameter.getValue(), value).toStdString(), "");
		const QJsonValue before = parameter.getValue();
		parameter.pProperty->setValue(value);
		CHECK(parameter.getValue()==before);
	}
	CHECK_EQUAL(int(keys.size()), int(parameters.size())); // Unique
	CHECK(SlotParameter::find(parameters, "snare.flam.curve")!=nullptr);
	CHECK(SlotParameter::find(parameters, "left_crash.chameleon.with_ride")!=nullptr);

	const SlotParameter* pPosition = SlotParameter::find(parameters, "hihat.position.threshold");
	AnyProperty::Value value;
	CHECK(pPosition->convert(64, value).isEmpty());
	pPosition->pProperty->setValue(value);
	CHECK_EQUAL(getPedal(pSlot).controlPosThreshold->get(), 64);
	for (const QJsonValue& wrong : {QJsonValue(128), QJsonValue(-1), QJsonValue(1.5), QJsonValue("64"), QJsonValue(true), QJsonValue()})
	{
		CHECK(!pPosition->convert(wrong, value).isEmpty());
	}
	const SlotParameter* pCurve = SlotParameter::find(parameters, "snare.flam.curve");
	CHECK(pCurve->convert(QJsonDocument::fromJson("[[0,1],[60,1.1]]").array(), value).isEmpty());
	CHECK(!pCurve->convert(QJsonDocument::fromJson("[[0,1],[0,1.1]]").array(), value).isEmpty());
	CHECK(!pCurve->convert(QJsonDocument::fromJson("[[0,1]]").array(), value).isEmpty());
	CHECK(!SlotParameter::find(parameters, "hihat.open_becomes")->convert("Piano", value).isEmpty());
}

TEST(exercise, "played with the metronome, then again with other settings")
{
	FakeAudioOutput::Installer installer;
	const Slot::Ptr pSlot = createSlot();
	HiHatPedalElement& rPedal = getPedal(pSlot);
	rPedal.isBlueDetectionByPosition->set(true);
	rPedal.controlPosThreshold->set(100); // Too high: the open hits are closed
	rPedal.securityPosition->set(5);
	DrumKitMidiMap kit = createKit();

	Score score;
	CHECK_EQUAL(score.load("<svg/>", HIHAT_NOTES).toStdString(), "");
	Metronome metronome;
	MidiEngine engine;
	engine.onDrumKitLoaded(&kit, "");
	engine.onSlotChanged(pSlot);
	ExercisePlayer player(&metronome, &engine);
	player.setScore(score);

	// Without the drum kit there is only the cursor
	player.start(120, 1);
	CHECK(player.getState()==ExercisePlayer::COUNTING);
	CHECK(metronome.isRunning());
	CHECK_EQUAL(player.getPosition().count, 2);
	const long long start = PortMidiLibrary::now()-1500000000LL; // The count is 1 s
	FakeAudioOutput::pInstance.load()->play(48000*3/2, start);
	QCoreApplication::processEvents();
	const ExercisePlayer::Position position = player.getPosition();
	CHECK_EQUAL(position.count, 0);
	CHECK(std::abs(position.moment-0.25)<0.05);
	player.stop();
	CHECK(player.getState()==ExercisePlayer::READY);
	CHECK(!metronome.isRunning());
	CHECK(player.getTake().isEmpty());

	// Two repetitions, compared by the engine
	ExerciseTake take;
	take.score = score;
	take.tempo = 120;
	take.begin = 1000;
	take.end = 3000;
	for (int pass=0; pass<2; ++pass)
	{
		for (const Score::Note& n : score.getNotes()) {take.expected.push_back(note(1000+pass*1000+n.moment*2000, n.padType, n.hiHat));}
	}
	take.messages.push_back(MidiSession::Message{0, 0xB9, 4, 127, QString()}); // Closed
	take.messages.push_back(MidiSession::Message{500, 0x99, inputNote(Pad::SNARE), 100, QString()}); // During the count
	for (int time=1000; time<3000; time+=250)
	{
		const bool bOpen = time%1000==750;
		if (bOpen) {take.messages.push_back(MidiSession::Message{time-100, 0xB9, 4, 127-60, QString()});}
		take.messages.push_back(MidiSession::Message{time+5, 0x99, NOTE_HIHAT_EDGE, 100, QString()});
		if (time%1000==500) {take.messages.push_back(MidiSession::Message{time+6, 0x99, inputNote(Pad::SNARE), 100, QString()});}
		if (bOpen) {take.messages.push_back(MidiSession::Message{time+100, 0xB9, 4, 127, QString()});}
	}

	const std::vector<ScoreMatcher::Hit> hits = take.play(kit, *pSlot, 0);
	CHECK_EQUAL(int(hits.size()), 10);
	CHECK_EQUAL(take.compare(hits).counts[ScoreMatcher::WRONG_HIHAT], 2);
	const Slot::Ptr pOther(new Slot(*pSlot));
	getPedal(pOther).controlPosThreshold->set(40);
	CHECK_EQUAL(take.compare(take.play(kit, *pOther, 0)).all.right, 10);
	CHECK_EQUAL(take.compare(take.play(kit, *pOther, 20)).all.right, 10);
	CHECK_EQUAL(rPedal.controlPosThreshold->get(), 100); // The slot of the user is not changed

	ExerciseTake copy;
	CHECK_EQUAL(copy.fromJson(QJsonDocument::fromJson(QJsonDocument(take.toJson()).toJson()).object()).toStdString(), "");
	CHECK_EQUAL(copy.compare(copy.play(kit, *pOther, 0)).all.right, 10);
	CHECK(!copy.fromJson(QJsonObject()).isEmpty());

	player.setTake(take, hits);
	CHECK(player.getState()==ExercisePlayer::FINISHED);
	CHECK_EQUAL(int(player.getLastResults().size()), 5);
	CHECK_EQUAL(player.getReport().all.right, 8);
}

TEST(exercise, "the list of exercises keeps its folders and its scores")
{
	QTemporaryDir dir;
	const auto createFolder = [](const char* pName) {ExerciseList::Node::Ptr p(new ExerciseList::Node); p->bFolder = true; p->name = pName; return p;};
	ExerciseList list;
	const QString LESSONS = ExerciseList::getProvidedLists().value(0);
	CHECK(!list.hasAllProvided(LESSONS) && list.addProvided(LESSONS) && !list.addProvided(LESSONS));
	CHECK(list.hasAllProvided(LESSONS));
	list.title = "My title";
	const int songs = [&]() {ExerciseList::Node::Ptr p = createFolder("Songs"); const int id = p->id; CHECK(list.add(std::move(p)).isEmpty()); return id;}();

	// A score of the user and its file, near the list
	const QString source = dir.filePath("scores/song.ly");
	QDir(dir.path()).mkpath("scores");
	const auto write = [&source](const QByteArray& data) {QFile file(source); CHECK(file.open(QIODevice::WriteOnly)); file.write(data);};
	write("first");
	ExerciseList::Node* pProvided = list.getExercises().front();
	CHECK(pProvided->load().isEmpty());
	ExerciseList::Node::Ptr pNew(new ExerciseList::Node);
	pNew->name = " My  song ";
	pNew->setScore(pProvided->score);
	pNew->path = source;
	pNew->digest = ExerciseList::getDigest("first");
	pNew->repeatCount = 3;
	CHECK(list.add(std::move(pNew), songs).isEmpty());
	list.description = "Goal\n\"quoted\" <b>";
	const QString path = dir.filePath("list.exerciselist");
	CHECK(list.write(path).isEmpty());

	QFile file(path);
	CHECK(file.open(QIODevice::ReadOnly));
	const QJsonObject content = QJsonDocument::fromJson(file.readAll()).object();
	file.close();
	CHECK_EQUAL(content["items"][1]["items"][0]["file"].toString().toStdString(), "scores/song.ly"); // The folder can be moved to another computer
	CHECK(content["items"][0]["items"][0]["items"][0].toObject().contains("provided"));
	CHECK(!content["items"][0]["items"][0]["items"][0].toObject().contains("lilypond")); // The one of the installed version
	const QJsonObject song = content["items"][1]["items"][0].toObject();
	CHECK_EQUAL(song["lilypond"].toString().toStdString(), pProvided->score.source.toStdString());
	CHECK(!song.contains("score") && !song.contains("svg") && file.size()<40000); // Without the drawing

	ExerciseList copy;
	CHECK_EQUAL(copy.read(path).toStdString(), "");
	CHECK_EQUAL(copy.description.toStdString(), list.description.toStdString());
	CHECK_EQUAL(copy.title.toStdString(), "My title");
	const ExerciseList::Node* pFolder = copy.getRoot().children[1].get();
	ExerciseList::Node* pSong = pFolder->children[0].get();
	CHECK_EQUAL(pSong->name.toStdString(), "My song");
	CHECK_EQUAL(pSong->repeatCount, 3);
	CHECK_EQUAL(pSong->path.toStdString(), source.toStdString());
	CHECK(pSong->id!=songs && copy.find(songs)==nullptr); // The numbers are never used again
	CHECK(pSong->load().isEmpty() && pSong->score.getNotes().size()==pProvided->score.getNotes().size());
	CHECK(!pSong->isSourceChanged());
	write("second");
	CHECK(pSong->isSourceChanged());
	pSong->path = "//server/share/song.ly";
	CHECK(!pSong->isSourceChanged()); // Never read
	CHECK(QFile::remove(source));

	// Several ones at once, in their order
	const std::vector<ExerciseList::Node*> nodes = list.getExercises();
	CHECK(list.move({nodes[1]->id, nodes[3]->id, nodes[4]->id}, songs, 0).isEmpty());
	CHECK_EQUAL(list.getRoot().children[1]->children[2]->id, nodes[4]->id);
	CHECK(list.move({nodes[1]->id}, songs, 2).isEmpty());
	CHECK_EQUAL(list.getRoot().children[1]->children[1]->id, nodes[1]->id);
	CHECK(!list.move({songs}, songs).isEmpty() && !list.move({ExerciseList::ROOT}, songs).isEmpty() && !list.move({songs}, nodes[0]->id).isEmpty());

	// Wrong files: the list does not change
	const QJsonObject item{{"name", "x"}, {"provided", "../8-groove"}};
	CHECK(!copy.fromJson(QJsonObject{{"format", "other"}}, QDir()).isEmpty());
	CHECK(copy.fromJson(QJsonObject{{"format", "eProDrums exercise list"}, {"version", 3}}, QDir()).contains("newer"));
	CHECK(!copy.fromJson(QJsonObject{{"format", "eProDrums exercise list"}, {"version", 1}, {"items", QJsonArray{QJsonObject{{"name", "x"}}}}}, QDir()).isEmpty());
	QJsonObject deep = item;
	for (int i=0; i<40; ++i)
	{
		deep = QJsonObject{{"folder", "f"}, {"items", QJsonArray{deep}}};
	}
	CHECK(copy.fromJson(QJsonObject{{"format", "eProDrums exercise list"}, {"version", 1}, {"items", QJsonArray{deep}}}, QDir()).contains("too big"));
	CHECK_EQUAL(int(copy.getRoot().children.size()), 2);
	CHECK(copy.fromJson(QJsonObject{{"format", "eProDrums exercise list"}, {"version", 1}, {"items", QJsonArray{item}}}, QDir()).isEmpty());
	CHECK(copy.getExercises().front()->load().contains("not in this version"));

	// A list of the first version, with the drawings
	QJsonObject oldScore = pProvided->score.toJson();
	oldScore["title"] = "Old";
	CHECK(copy.fromJson(QJsonObject{{"format", "eProDrums exercise list"}, {"version", 1}, {"items", QJsonArray{QJsonObject{{"name", "Mine"}, {"score", oldScore}}}}}, QDir()).isEmpty());
	ExerciseList::Node* pOld = copy.getExercises().front();
	CHECK(pOld->load().isEmpty() && pOld->score.isEmpty()); // It must be drawn again
	CHECK(pOld->name=="Mine" && pOld->score.title=="Old" && pOld->score.source==pProvided->score.source);

	// Limits
	int folder = ExerciseList::ROOT;
	int count = 0;
	for (; count<40; ++count)
	{
		ExerciseList::Node::Ptr p = createFolder("Deep");
		const int id = p->id;
		if (!copy.add(std::move(p), folder).isEmpty())
		{
			break;
		}
		folder = id;
	}
	CHECK_EQUAL(count, 20);
	CHECK(copy.write(path).isEmpty() && copy.read(path).isEmpty()); // What is accepted can be read again
}

namespace
{
	/// 4/4, one hit on each beat: bass drum, snare, bass drum, snare
	Score createBeat(int measureCount, const QByteArray& repeats=QByteArray(), const QByteArray& pickup=QByteArray())
	{
		QByteArray text("music\n"), drawn;
		const int count = 4*measureCount+(pickup.isEmpty() ? 0 : 1);
		for (int i=0; i<count; ++i)
		{
			text += "written "+QByteArray::number(i/4.)+" "+QByteArray::number(i+1)+" 0.0 0 "+(i%2 ? "snare" : "bassdrum")+"\n";
			drawn += "note "+QByteArray::number(i+1)+" "+QByteArray::number(i/4.)+"\n";
		}
		Score score;
		CHECK_EQUAL(score.load("<svg/>", text+"length "+QByteArray::number(count/4.)+"\nscore\nsignature 0.0 4 4\ntempo 0.0 120.0\n"+pickup+repeats+drawn).toStdString(), "");
		score.title = "Beat";
		return score;
	}

	/// The whole score at 120 bpm, from the time 0
	ExerciseTake createTake(const Score& score, int passCount=1)
	{
		ExerciseTake take;
		take.score = score;
		take.tempo = 120;
		take.end = int(passCount*score.getMeasureCount()*2000);
		for (int pass=0; pass<passCount; ++pass)
		{
			for (const Score::Note& n : score.getNotes()) {take.expected.push_back(note((pass*score.getMeasureCount()*score.getMeasures().front().length+n.moment)*2000, n.padType));}
		}
		return take;
	}

	/// @param missing Notes without a hit
	ExerciseReport createReport(const ExerciseTake& take, const std::set<int>& missing, const ExerciseGoal& goal, int bassDelay=0, int extraCount=0)
	{
		std::vector<ScoreMatcher::Hit> hits;
		for (int i=0; i<int(take.expected.size()); ++i)
		{
			const ScoreMatcher::Expected& expected = take.expected[i];
			if (!missing.count(i) && expected.padType!=Pad::UNKNOWN)
			{
				hits.push_back(hit(int(expected.time)+(expected.padType==Pad::BASS_DRUM ? bassDelay : 0), expected.padType));
			}
		}
		for (int i=0; i<extraCount; ++i) {hits.push_back(hit(250+i*500, Pad::TOM1));}
		std::sort(hits.begin(), hits.end(), [](const ScoreMatcher::Hit& a, const ScoreMatcher::Hit& b) {return a.time<b.time;});
		return ExerciseReport(take, hits, take.compare(hits), goal);
	}

	ExerciseGoal createGoal(int right, double tempo, int passCount=1)
	{
		ExerciseGoal goal;
		goal.right = right;
		goal.tempo = tempo;
		goal.passCount = passCount;
		return goal;
	}

	Statistics::Attempt createAttempt(const QString& exercise, const QDateTime& date, int right, int lastMeasure=-1)
	{
		Statistics::Attempt attempt;
		attempt.exercise = exercise;
		attempt.name = "\xc3\xa9tude '"+exercise+"'";
		attempt.date = date;
		attempt.lastMeasure = lastMeasure;
		attempt.duration = 90;
		attempt.kit = "My kit";
		attempt.slot = "YARG";
		attempt.goal = createGoal(95, 80.5, 2);
		attempt.played.count = 10;
		attempt.played.right = right;
		attempt.played.extraCount = 1;
		attempt.played.tempo = 100;
		attempt.played.passCount = 1;
		return attempt;
	}

	bool executeSql(const QString& path, const char* pSql)
	{
		sqlite3* pDatabase = nullptr;
		const bool bDone = sqlite3_open(path.toUtf8().constData(), &pDatabase)==SQLITE_OK && sqlite3_exec(pDatabase, pSql, nullptr, nullptr, nullptr)==SQLITE_OK;
		sqlite3_close(pDatabase);
		return bDone;
	}
}

TEST(report, "the goal is read in the instructions")
{
	const auto read = [](const char* pText)
	{
		const ExerciseGoal goal = ExerciseGoal::read(QString::fromUtf8(pText), 72);
		return QString("%1 %2 %3 %4").arg(goal.right).arg(goal.tempo).arg(goal.passCount).arg(goal.bWritten).toStdString();
	};
	CHECK_EQUAL(read("Goal: 90 % at 80 bpm."), "90 80 1 1");
	CHECK_EQUAL(read("Start at 60 bpm. Goal: 95% at 120 BPM with x 4, then go on."), "95 120 4 1");
	CHECK_EQUAL(read("Objectif : 85 % \xc3\xa0 100 bpm"), "85 100 1 1");
	CHECK_EQUAL(read("80 % at 60 bpm, then 90 % at 90 bpm"), "90 90 1 1");
	CHECK_EQUAL(read("Play it at 80 bpm. 50 % of the notes are ghosts."), "90 72 1 0");
	CHECK_EQUAL(read(""), "90 72 1 0");

	// The exercises of eProDrums
	int count = 0, writtenCount = 0;
	for (const QString& name : ExerciseList::getProvidedLists())
	{
		ExerciseList list;
		CHECK(list.addProvided(name));
		for (const ExerciseList::Node* pNode : list.getExercises())
		{
			const QString& instructions = pNode->getTexts().instructions;
			const ExerciseGoal goal = ExerciseGoal::read(instructions, 0);
			CHECK_EQUAL(goal.bWritten, instructions.contains("Goal:"));
			CHECK(!goal.bWritten || (goal.right>=80 && goal.tempo>=40 && goal.tempo<=240));
			++count;
			writtenCount += goal.bWritten ? 1 : 0;
		}
	}
	CHECK_EQUAL(count, 120);
	CHECK_EQUAL(writtenCount, 111);
}

TEST(exercise, "the exercises of eProDrums which are about what a drum kit can't do")
{
	const auto find = [](bool bNoPedal, bool bNoControl)
	{
		QStringList names;
		for (const QString& name : ExerciseList::getProvidedLists())
		{
			ExerciseList list;
			CHECK(list.addProvided(name));
			for (const ExerciseList::Node* pNode : list.getExercises())
			{
				if (ExerciseList::isOutOfReach(*pNode, bNoPedal, bNoControl) && !names.contains(pNode->provided))
				{
					names << pNode->provided;
				}
			}
			CHECK(!ExerciseList::isOutOfReach(list.getRoot(), true, true) && !ExerciseList::isOutOfReach(*list.getRoot().children.front(), true, true)); // Folders
		}
		names.sort();
		return names.join(' ').toStdString();
	};
	CHECK_EQUAL(find(false, false), "");
	CHECK_EQUAL(find(true, false), "2-hihat-foot"); // The swing has the foot on 2 and 4: the rest is worth playing
	CHECK_EQUAL(find(false, true), "1-hihat-closed-open 3-hihat-half-open read-6-hi-hat-signs"); // Not the grooves with some open notes
	CHECK_EQUAL(find(true, true), "1-hihat-closed-open 2-hihat-foot 3-hihat-half-open read-6-hi-hat-signs");

	// A score of the user is never skipped
	ExerciseList::Node node;
	node.score.source = "\\new DrumStaff \\drummode { hhp4 hhp hho hhp }";
	CHECK(!ExerciseList::isOutOfReach(node, true, true));
}

TEST(report, "force of the hits, and hits on the rests")
{
	const Score score = createBeat(10); // 40 notes
	ExerciseTake take = createTake(score);
	take.end = int(take.expected.back().time)+1000;
	for (int i : {0, 4, 8}) {take.expected[i].force = Score::FORCE_GHOST;} // The velocity is 100
	const auto getHits = [&take](const std::vector<int>& restTimes)
	{
		std::vector<ScoreMatcher::Hit> hits;
		for (const ScoreMatcher::Expected& expected : take.expected) {hits.push_back(hit(int(expected.time), expected.padType));}
		for (int time : restTimes) {hits.push_back(hit(time, Pad::TOM1));}
		std::stable_sort(hits.begin(), hits.end(), [](const ScoreMatcher::Hit& a, const ScoreMatcher::Hit& b) {return a.time<b.time;});
		return hits;
	};
	const auto create = [&take](const std::vector<ScoreMatcher::Hit>& hits) {return ExerciseReport(take, hits, take.compare(hits), createGoal(90, 120));};
	const ExerciseReport loud = create(getHits({}));
	CHECK_EQUAL(loud.played.right, 37);
	CHECK(loud.errors.contains("Too loud: 3"));
	CHECK(loud.advice.join(' ').contains("ghost notes are too loud"));
	take.force.bChecked = false;
	CHECK_EQUAL(create(getHits({})).played.right, 40);

	// Far from the notes
	std::vector<int> times;
	for (size_t i=0; i+1<take.expected.size() && times.size()<8; ++i)
	{
		if (take.expected[i+1].time-take.expected[i].time>=240)
		{
			times.push_back(int((take.expected[i+1].time+take.expected[i].time)/2));
		}
	}
	CHECK_EQUAL(int(times.size()), 8);
	const ExerciseReport rests = create(getHits(times));
	CHECK_EQUAL(rests.played.count, 48);
	CHECK_EQUAL(rests.played.right, 40);
	CHECK_EQUAL(rests.played.getPercent(), 83);
	CHECK(rests.grade==ExerciseReport::ALMOST);
	CHECK(rests.errors.join(' ')=="On a rest: 8");
	CHECK(rests.advice.join(' ').contains("8 hits are on a rest"));
	int count = 0, right = 0;
	for (const ExerciseReport::Bar& bar : rests.bars)
	{
		count += bar.count;
		right += bar.right;
	}
	CHECK_EQUAL(count, 48); // Each one is in its bar
	CHECK_EQUAL(right, 40);
	CHECK(rests.bars[0].count>4 && rests.bars[0].right==4);
}

TEST(report, "done, almost or to work on")
{
	const Score score = createBeat(10); // 40 notes
	const ExerciseTake take = createTake(score);
	const auto getMissing = [](int count) {std::set<int> missing; for (int i=0; i<count; ++i) {missing.insert(i*3);} return missing;};
	CHECK(createReport(take, {}, createGoal(90, 120)).grade==ExerciseReport::DONE);
	CHECK(createReport(take, getMissing(4), createGoal(90, 120)).grade==ExerciseReport::DONE);
	CHECK(createReport(take, getMissing(4), createGoal(90, 100)).next==ExerciseReport::NEXT_EXERCISE);
	CHECK(createReport(take, getMissing(5), createGoal(90, 120)).grade==ExerciseReport::ALMOST);
	CHECK(createReport(take, getMissing(12), createGoal(90, 120)).grade==ExerciseReport::ALMOST);
	const ExerciseReport bad = createReport(take, getMissing(13), createGoal(90, 120));
	CHECK(bad.grade==ExerciseReport::TO_WORK_ON);
	CHECK_EQUAL(bad.againTempo, 110);

	// Slower than the goal, or not enough times
	const ExerciseReport slow = createReport(take, {}, createGoal(90, 123));
	CHECK(slow.grade==ExerciseReport::ALMOST && slow.next==ExerciseReport::NEXT_AGAIN);
	CHECK_EQUAL(slow.againTempo, 123);
	CHECK_EQUAL(createReport(take, {}, createGoal(90, 160)).againTempo, 125);

	// Too easy: some tempos are skipped, then the goal is not a limit
	const auto getFaster = [](int right, double tempo, double goalTempo, int extraCount=0)
	{
		ExerciseReport::Played played;
		played.count = 100;
		played.right = right;
		played.tempo = tempo;
		played.passCount = 1;
		played.extraCount = extraCount;
		return ExerciseReport::getFasterTempo(createGoal(90, goalTempo), played);
	};
	CHECK_EQUAL(getFaster(98, 60, 90), 70);
	CHECK_EQUAL(getFaster(100, 75, 90), 90);
	CHECK_EQUAL(getFaster(97, 60, 90), 0);
	CHECK_EQUAL(getFaster(100, 60, 90, 50), 0); // Too many hits
	CHECK_EQUAL(getFaster(100, 85, 90), 0); // The next tempo is already the goal
	CHECK_EQUAL(getFaster(90, 90, 90), 95);
	CHECK_EQUAL(getFaster(92, 105, 90), 110);
	CHECK_EQUAL(getFaster(80, 105, 90), 0);
	CHECK_EQUAL(getFaster(100, ExercisePlayer::MAX_TEMPO, 90), 0);
	CHECK_EQUAL(slow.fasterTempo, 0);
	CHECK_EQUAL(createReport(take, {}, createGoal(90, 160)).fasterTempo, 130);
	CHECK_EQUAL(bad.fasterTempo, 0);

	// What is left until the goal
	CHECK(ExerciseReport::getTempos(80, 92)==std::vector<int>({80, 85, 90, 92}));
	CHECK(ExerciseReport::getTempos(100, 90)==std::vector<int>({100}));
	CHECK(ExerciseReport::getTempos(80, 0)==std::vector<int>({80}));
	const ExerciseReport once = createReport(take, {}, createGoal(90, 120, 4));
	CHECK(once.grade==ExerciseReport::ALMOST);
	CHECK_EQUAL(once.againPassCount, 4);
	CHECK(createReport(createTake(score, 4), {}, createGoal(90, 120, 4)).grade==ExerciseReport::DONE);

	// Many other hits
	CHECK(createReport(take, {}, createGoal(90, 120), 0, 4).grade==ExerciseReport::DONE);
	CHECK(createReport(take, {}, createGoal(90, 120), 0, 5).grade==ExerciseReport::ALMOST);

	// Not until the end, or without a hit
	ExerciseTake stopped = take;
	for (size_t i=20; i<stopped.expected.size(); ++i) {stopped.expected[i].padType = Pad::UNKNOWN;}
	const ExerciseReport report = createReport(stopped, {}, createGoal(90, 120));
	CHECK(report.grade==ExerciseReport::NOT_PLAYED && !report.isComplete());
	CHECK_EQUAL(report.played.count, 20);
	const ExerciseReport silent(take, {}, take.compare({}), createGoal(90, 120));
	CHECK(silent.grade==ExerciseReport::NOT_PLAYED && !silent.bHits);
}

TEST(report, "the bars with the errors, and the advice")
{
	const ExerciseTake take = createTake(createBeat(8));
	const ExerciseReport one = createReport(take, {16, 17, 18, 5}, createGoal(90, 120));
	CHECK_EQUAL(int(one.bars.size()), 8);
	CHECK_EQUAL(one.bars[4].right, 1);
	CHECK_EQUAL(one.getWorkText().toStdString(), "Bar 5");
	CHECK(one.next==ExerciseReport::NEXT_WORK);
	CHECK_EQUAL(one.workTempo, 100);
	CHECK(one.advice[0].contains("3 of your 4 errors"));
	CHECK_EQUAL(createReport(take, {17, 18, 20, 21}, createGoal(90, 120)).getWorkText().toStdString(), "Bars 5-6");
	CHECK_EQUAL(createReport(take, {0, 5, 10, 15, 20, 25, 30}, createGoal(90, 120)).firstWorkBar, -1); // Everywhere
	CHECK_EQUAL(createReport(take, {16, 17}, createGoal(90, 120)).firstWorkBar, -1); // Not enough

	// Timing
	CHECK(createReport(take, {}, createGoal(90, 120), 30).advice[0].startsWith("Bass Drum: 30 ms late"));
	CHECK(createReport(take, {}, createGoal(90, 120), -25).advice[0].contains("25 ms early"));

	CHECK(createReport(take, {}, createGoal(90, 120), 0).advice[0].contains("regular"));
	std::vector<ScoreMatcher::Hit> lateHits;
	for (const ScoreMatcher::Expected& n : take.expected) {lateHits.push_back(hit(int(n.time)+200, n.padType));}
	CHECK(ExerciseReport(take, lateHits, take.compare(lateHits), createGoal(90, 120)).advice[0].contains("on time"));

	// A pad which does not work
	std::set<int> snares;
	for (int i=1; i<32; i+=2) {snares.insert(i);}
	CHECK(createReport(take, snares, createGoal(90, 120), 30).advice[0].startsWith("Snare: none of the 16 notes"));

	// The bars of the drawing, played several times
	const Score repeated = createBeat(3, "repeat 1.0 start 2\nrepeat 2.0 end 1\n");
	CHECK_EQUAL(repeated.getMeasureCount(), 4);
	const ExerciseReport twice = createReport(createTake(repeated), {}, createGoal(90, 120));
	CHECK_EQUAL(int(twice.bars.size()), 3);
	CHECK_EQUAL(twice.bars[1].count, 8);
	CHECK(ExerciseReport::findMeasures(repeated, 0, 0)==std::make_pair(0, 0));
	CHECK(ExerciseReport::findMeasures(repeated, 1, 1)==std::make_pair(1, 1));
	CHECK(ExerciseReport::findMeasures(repeated, 1, 2)==std::make_pair(2, 3));
	CHECK(ExerciseReport::findMeasures(repeated, 5, 5)==std::make_pair(-1, -1));

	// From a bar chosen by the user, with the repeats
	CHECK(ExerciseReport::findPassage(repeated, 0, -1)==std::make_pair(0, 3));
	CHECK(ExerciseReport::findPassage(repeated, 1, -1)==std::make_pair(1, 3));
	CHECK(ExerciseReport::findPassage(repeated, 1, 1)==std::make_pair(1, 1));
	CHECK(ExerciseReport::findPassage(repeated, 1, 2)==std::make_pair(1, 3));
	CHECK(ExerciseReport::findPassage(repeated, 7, -1)==std::make_pair(-1, -1));
	CHECK(ExerciseReport::findPassage(repeated, -1, -1)==std::make_pair(-1, -1));

	// The incomplete measure of the beginning has no number
	const Score pickup = createBeat(2, QByteArray(), "pickup 0.25\n");
	const ExerciseReport first = createReport(createTake(pickup), {}, createGoal(90, 120));
	CHECK_EQUAL(int(first.bars.size()), 3);
	CHECK_EQUAL(first.bars[0].number, 0);
	CHECK_EQUAL(first.bars[0].count, 1);
	CHECK_EQUAL(first.bars[1].count, 4);
	CHECK(ExerciseReport::findMeasures(pickup, 1, 2)==std::make_pair(1, 2));
}

TEST(report, "some measures are played in a loop")
{
	FakeAudioOutput::Installer installer;
	Metronome metronome;
	MidiEngine engine;
	ExercisePlayer player(&metronome, &engine);
	player.setScore(createBeat(8));
	player.start(120, 4, 4, 5);
	CHECK(player.isPractice());
	const long long start = PortMidiLibrary::now()-2500000000LL; // The count is 2 s
	FakeAudioOutput::pInstance.load()->play(48000*5/2, start);
	QCoreApplication::processEvents();
	const ExercisePlayer::Position position = player.getPosition();
	CHECK_EQUAL(position.count, 0);
	CHECK(std::abs(position.moment-4.25)<0.05);
	player.stop();

	ExerciseTake take = createTake(createBeat(8), 2);
	take.firstMeasure = 4;
	take.lastMeasure = 5;
	for (size_t i=0; i<take.expected.size(); ++i)
	{
		take.expected[i].padType = take.contains(take.score.getNotes()[i%32]) ? take.expected[i].padType : int(Pad::UNKNOWN);
	}
	CHECK_EQUAL(take.getPassCount(), 2);
	const ExerciseReport report = createReport(take, {17, 18}, createGoal(80, 130));
	CHECK(report.bPractice && !report.isComplete() && report.grade==ExerciseReport::DONE);
	CHECK_EQUAL(report.played.count, 16);
	CHECK_EQUAL(int(report.bars.size()), 2);
	CHECK_EQUAL(report.getWorkText().toStdString(), "Bars 5-6");
	CHECK_EQUAL(report.workTempo, 125);
	ExerciseTake copy;
	CHECK_EQUAL(copy.fromJson(QJsonDocument::fromJson(QJsonDocument(take.toJson()).toJson()).object()).toStdString(), "");
	CHECK(copy.firstMeasure==4 && copy.lastMeasure==5 && copy.getPassCount()==2);
}

TEST(report, "the statistics are kept in a database")
{
	QTemporaryDir dir;
	const QString path = dir.filePath("new folder/statistics.db");
	const QDateTime now = QDateTime::currentDateTime();
	const std::vector<Statistics::Note> notes =
	{
		{1, 1, 1, "Snare", "", "right", true, 10, 100, "Snare", ""},
		{1, 1, 2, "Snare", "", "right", true, 20, 100, "Snare", ""},
		{1, 1, 3, "Snare", "", "missing", false, 0, 0, "", ""},
		{1, 2, 1.5, "Hi-hat", "Closed", "wrong hi-hat state", true, -5, 80, "Hi-hat", "Open"}
	};
	qint64 id = 0;
	{
		Statistics statistics;
		CHECK_EQUAL(statistics.open(path).toStdString(), "");
		CHECK(statistics.getAttempts().empty() && statistics.getContent().isEmpty());
		Statistics::Attempt second = createAttempt("b", now, 9);
		CHECK_EQUAL(statistics.write(second, notes).toStdString(), "");
		Statistics::Attempt old = createAttempt("a", now.addDays(-3), 5, 2);
		CHECK_EQUAL(statistics.write(old, notes).toStdString(), "");
		id = second.id;
		CHECK(id>0 && old.id>0 && old.id!=id);

		// Better settings for the same hits
		second.played.right = 10;
		CHECK_EQUAL(statistics.write(second, {notes[0]}).toStdString(), "");
		CHECK_EQUAL(second.id, id);
		CHECK_EQUAL(int(statistics.getAttempts().size()), 2);
		CHECK(!statistics.find(12345) && statistics.find(id)->played.right==10);
	}

	Statistics statistics;
	CHECK_EQUAL(statistics.open(path).toStdString(), "");
	CHECK_EQUAL(int(statistics.getAttempts().size()), 2);
	const Statistics::Attempt& first = statistics.getAttempts()[0]; // Sorted by date
	CHECK(first.exercise=="a" && first.isPractice() && first.lastMeasure==2);
	const Statistics::Attempt& last = statistics.getAttempts()[1];
	CHECK_EQUAL(last.name.toStdString(), "\xc3\xa9tude 'b'");
	CHECK(!last.isPractice() && last.duration==90 && last.kit=="My kit" && last.slot=="YARG");
	CHECK(last.goal.right==95 && last.goal.tempo==80.5 && last.goal.passCount==2);
	CHECK(last.played.count==10 && last.played.right==10 && last.played.extraCount==1 && last.played.tempo==100 && last.played.passCount==1);
	CHECK(std::abs(last.date.secsTo(now))<=1);

	CHECK_EQUAL(int(statistics.getDays(now.date().addDays(-10)).size()), 2);
	CHECK_EQUAL(int(statistics.getDays(now.date()).size()), 1);
	CHECK_EQUAL(statistics.getDays(now.date())[0].duration, 90);
	const std::vector<Statistics::PadStats> pads = statistics.getPads(now.date().addDays(-10));
	CHECK_EQUAL(int(pads.size()), 2);
	CHECK(pads[0].pad=="Hi-hat" && pads[0].right==0 && pads[0].average==-5);
	CHECK(pads[1].count==4 && pads[1].right==3 && std::abs(pads[1].average-40/3.)<0.01 && pads[1].deviation>4);
	CHECK_EQUAL(statistics.getPads(now.date().addDays(-10), "b")[0].count, 1); // The notes were replaced
	CHECK(statistics.getPads(now.date().addDays(-10), "c").empty());

	// The copy of Export Everything is a complete file
	const QByteArray content = statistics.getContent();
	CHECK(content.startsWith("SQLite format 3"));
	QFile copy(dir.filePath("copy.db"));
	CHECK(copy.open(QIODevice::WriteOnly));
	copy.write(content);
	copy.close();
	CHECK_EQUAL(statistics.open(copy.fileName()).toStdString(), "");
	CHECK_EQUAL(int(statistics.getAttempts().size()), 2);
}

TEST(exercisestats, "time, attempts, best result, stuck and to play again")
{
	const QDateTime now = QDateTime::currentDateTime();
	const QDate today = now.date();
	const ExerciseGoal goal = createGoal(90, 100);
	const auto create = [&](const std::vector<Statistics::Attempt>& attempts, bool bMarked=false, const ExerciseGoal* pGoal=nullptr)
	{
		std::vector<const Statistics::Attempt*> pointers;
		for (const Statistics::Attempt& attempt : attempts)
		{
			pointers.push_back(&attempt);
		}
		return ExerciseStats::create(pointers, pGoal ? *pGoal : goal, bMarked, today);
	};

	// Never played
	const ExerciseStats none = create({});
	CHECK(!none.isPlayed() && none.getSummary().isEmpty() && none.getAdvice().isEmpty() && !none.getBest());
	CHECK(none.grade==ExerciseReport::NOT_PLAYED && none.daysSinceLast==-1 && !none.bStuck && !none.bPlayAgain);
	CHECK_EQUAL(none.toJson()["attempts"].toInt(), 0);
	CHECK_EQUAL(ExerciseStats::getDurationText(89).toStdString(), "1 min");
	CHECK_EQUAL(ExerciseStats::getDurationText(20).toStdString(), "less than 1 min");
	CHECK_EQUAL(ExerciseStats::getDurationText(0).toStdString(), "0 min");
	CHECK_EQUAL(ExerciseStats::getDurationText(3900).toStdString(), "1 h 05");

	// Some bars alone and an attempt stopped before the end: time and attempts, but no result
	std::vector<Statistics::Attempt> attempts;
	qint64 id = 0;
	const auto add = [&](int daysAgo, int right, int lastMeasure=-1, int passCount=1, double tempo=100)
	{
		Statistics::Attempt attempt = createAttempt("a", now.addDays(-daysAgo), right, lastMeasure);
		attempt.id = ++id;
		attempt.played.passCount = passCount;
		attempt.played.tempo = tempo;
		attempts.push_back(attempt);
	};
	add(5, 5);
	add(5, 9, 2);		// Bars alone
	add(3, 7);			// The best one
	add(3, 8, -1, 0);	// Stopped
	add(3, 7);
	CHECK(!create(attempts).bStuck);
	add(1, 6);
	add(1, 7);
	const ExerciseStats stuck = create(attempts);
	CHECK_EQUAL(stuck.attemptCount, 7);
	CHECK_EQUAL(stuck.seconds, 7*90);
	CHECK_EQUAL(int(stuck.days.size()), 3);
	CHECK(stuck.days.front()==today.addDays(-5) && stuck.days.back()==today.addDays(-1));
	CHECK_EQUAL(stuck.daysSinceLast, 1);
	CHECK_EQUAL(int(stuck.points.size()), 5);
	CHECK(stuck.best==1 && stuck.getBest()->percent==70 && stuck.getBest()->grade==ExerciseReport::ALMOST);
	CHECK(stuck.grade==ExerciseReport::ALMOST && stuck.stuckCount==3 && stuck.bStuck && !stuck.bPlayAgain);
	CHECK(stuck.detailIds==std::vector<qint64>({1, 3, 5, 6, 7}));
	const QStringList summary = stuck.getSummary();
	CHECK_EQUAL(summary.size(), 4);
	CHECK_EQUAL(summary[0].toStdString(), "Attempts: 7, in 11 min");
	CHECK(summary[1].startsWith("Days played: 3, the last time on "));
	CHECK_EQUAL(summary[2].toStdString(), "Best: 70 % at 100 bpm. Goal: 90 % at 100 bpm");
	CHECK_EQUAL(summary[3].toStdString(), "Stuck: the last 3 attempts are not better than before");
	CHECK(stuck.getAdvice().startsWith("Stuck at 100 bpm: your last 3 attempts") && stuck.getAdvice().contains("10 bpm slower"));
	const QJsonObject json = stuck.toJson();
	CHECK(json["stuck"].toBool() && !json["to_play_again"].toBool() && json["attempts_without_progress"].toInt()==3);
	CHECK(json["whole_attempts"].toInt()==5 && json["days_played"].toInt()==3 && json["minutes"].toDouble()==10.5);
	CHECK_EQUAL(json["state"].toString().toStdString(), "almost");
	CHECK(json["best"]["percent"].toInt()==70 && json["history"].toArray().size()==5 && json["history"][4]["percent"].toInt()==70);
	CHECK(json["advice"].toString().startsWith("Stuck") && json.contains("last_whole_attempts"));

	// Decided by the user: nothing to work on
	const ExerciseStats marked = create(attempts, true);
	CHECK(marked.grade==ExerciseReport::DONE && marked.bMarked && !marked.bStuck && !marked.bPlayAgain && marked.getAdvice().isEmpty());

	// A better attempt, and it is not stuck anymore. Then done, and forgotten
	add(0, 8);
	CHECK(!create(attempts).bStuck && create(attempts).stuckCount==0 && create(attempts).best==5);
	attempts.clear();
	add(40, 9);
	const ExerciseStats old = create(attempts);
	CHECK(old.grade==ExerciseReport::DONE && old.bPlayAgain && !old.bStuck && old.daysSinceLast==40);
	CHECK_EQUAL(old.getAdvice().toStdString(), "Done, but not played for 40 days: play it again to keep it.");
	CHECK_EQUAL(old.getSummary().back().toStdString(), "Done 40 days ago: to play again");
	CHECK(old.toJson()["to_play_again"].toBool());
	attempts.clear();
	add(ExerciseStats::AGAIN_DAYS-1, 9);
	CHECK(!create(attempts).bPlayAgain);

	// A faster attempt is a progress, even with less right notes: the tempo which rises by itself is not stuck
	attempts.clear();
	add(0, 10, -1, 1, 70);
	add(0, 9, -1, 1, 75);
	add(0, 9, -1, 1, 80);
	add(0, 8, -1, 1, 85);
	CHECK(create(attempts).stuckCount==0 && create(attempts).best==0);
	add(0, 7, -1, 1, 85);
	add(0, 9, -1, 1, 70);	// Slower, and not better than the first one
	add(0, 8, -1, 1, 85);
	CHECK(create(attempts).stuckCount==3 && create(attempts).bStuck);
	add(0, 6, -1, 1, 90);
	CHECK(create(attempts).stuckCount==0);

	// The notes are right, but always at the same tempo under the goal: faster, not slower
	attempts.clear();
	for (int i=0; i<4; ++i)
	{
		add(0, 10, -1, 1, 80);
	}
	const ExerciseStats slow = create(attempts);
	CHECK(slow.bStuck && slow.stuckCount==3 && slow.grade==ExerciseReport::ALMOST);
	CHECK(slow.getAdvice().startsWith("Your notes are right at 80 bpm, but your last 3 attempts are not faster than before") && slow.getAdvice().contains("100 bpm"));
	CHECK(!slow.getAdvice().contains("slower") && slow.getAdvice().contains("Raise the tempo by itself"));
	add(0, 8, -1, 1, 80);	// Not right anymore
	CHECK(create(attempts).getAdvice().startsWith("Stuck at 80 bpm") && create(attempts).getAdvice().contains("slower"));

	// Marked as done without having reached the goal: nothing to keep
	attempts.clear();
	add(40, 5);
	CHECK(!create(attempts, true).bPlayAgain);

	// The goal of the exercise has no tempo: the one of each attempt is used
	const ExerciseGoal noTempo = createGoal(90, 0);
	attempts.clear();
	add(0, 9);	// Its own goal: 95 %
	CHECK(create(attempts, false, &noTempo).grade==ExerciseReport::ALMOST);
}

TEST(exercisestats, "the bars and the pads of the last attempts")
{
	QTemporaryDir dir;
	Statistics statistics;
	CHECK_EQUAL(statistics.open(dir.filePath("statistics.db")).toStdString(), "");
	const QDateTime now = QDateTime::currentDateTime();
	const auto note = [](int bar, const QString& pad, const QString& status, double difference=0)
	{
		return Statistics::Note{1, bar, 1, pad, "", status, status!="missing", difference, 100, pad, ""};
	};

	// Bar 2 is wrong in each attempt, bar 3 in two of them, bar 4 in one
	std::vector<Statistics::Attempt> attempts;
	for (int i=0; i<3; ++i)
	{
		Statistics::Attempt attempt = createAttempt("a", now.addSecs(i), 5);
		const std::vector<Statistics::Note> notes =
		{
			note(1, "Snare", "right", 10), note(1, "Kick", "right", -20),
			note(2, "Snare", "missing"), note(2, "Kick", "right", -20), note(2, "Snare", "on a rest"),
			note(3, "Snare", i<2 ? "other pad" : "right", 10),
			note(4, "Kick", i==0 ? "too loud" : "right", -20), note(4, "Kick", "pending")
		};
		CHECK_EQUAL(statistics.write(attempt, notes).toStdString(), "");
		attempts.push_back(attempt);
	}
	Statistics::Attempt other = createAttempt("b", now, 5);
	CHECK_EQUAL(statistics.write(other, {note(1, "Tom 1", "missing"), note(7, "Tom 1", "missing")}).toStdString(), "");

	const std::vector<qint64> ids = {attempts[0].id, attempts[1].id, attempts[2].id};
	const std::vector<Statistics::BarStats> bars = statistics.getBars(ids);
	CHECK_EQUAL(int(bars.size()), 4);
	CHECK(bars[0].bar==1 && bars[0].attemptCount==0 && bars[0].count==6 && bars[0].errorCount==0);
	CHECK(bars[1].bar==2 && bars[1].attemptCount==3 && bars[1].count==6 && bars[1].errorCount==6); // The hit on a rest is an error, not a note
	CHECK(bars[2].attemptCount==2 && bars[3].attemptCount==1 && bars[3].count==3);
	CHECK(statistics.getBars({}).empty() && statistics.getPads(std::vector<qint64>()).empty());
	const std::vector<Statistics::PadStats> pads = statistics.getPads(ids);
	CHECK_EQUAL(int(pads.size()), 2);
	CHECK(pads[0].pad=="Snare" && pads[0].count==9 && pads[0].right==4 && pads[1].pad=="Kick" && pads[1].count==9 && pads[1].right==8);
	CHECK(std::abs(pads[1].average+20)<0.01);

	ExerciseStats stats = ExerciseStats::create({&attempts[0], &attempts[1], &attempts[2]}, createGoal(90, 100), false, now.date());
	CHECK(!stats.hasWorkBars());
	stats.readDetails(statistics);
	CHECK(stats.hasWorkBars() && stats.workFirstBar==2 && stats.workLastBar==3);
	CHECK(stats.getBarCount(2)==3 && stats.getBarCount(4)==1 && stats.getBarCount(9)==0);
	CHECK(ExerciseStats::getMinCount(1)==2 && ExerciseStats::getMinCount(3)==2 && ExerciseStats::getMinCount(10)==7);
	const QJsonObject details = stats.toJson()["last_whole_attempts"].toObject();
	CHECK_EQUAL(details["attempts_read"].toInt(), 3);
	CHECK(details["bars"].toArray().size()==4 && details["bars"][1]["attempts_with_errors"].toInt()==3);
	CHECK(details["work_on"]["first_bar"].toInt()==2 && details["work_on"]["last_bar"].toInt()==3);
	CHECK(details["pads"][0]["pad"].toString()=="Snare" && details["pads"][1]["average_ms"].toDouble()==-20);

	// One attempt alone does not say where to work
	ExerciseStats one = ExerciseStats::create({&attempts[0]}, createGoal(90, 100), false, now.date());
	one.readDetails(statistics);
	CHECK(!one.hasWorkBars() && one.bars.size()==4 && !one.toJson()["last_whole_attempts"].toObject().contains("work_on"));
}

TEST(report, "a file of statistics which can't be read is never lost")
{
	QTemporaryDir dir;
	const QString path = dir.filePath("statistics.db");
	const QByteArray damaged = QByteArray("This is not a database. ").repeated(100);
	{
		QFile file(path);
		CHECK(file.open(QIODevice::WriteOnly));
		file.write(damaged);
	}
	Statistics statistics;
	CHECK(statistics.open(path).contains("damaged"));
	CHECK(statistics.isOpen());
	Statistics::Attempt attempt = createAttempt("a", QDateTime::currentDateTime(), 5);
	CHECK_EQUAL(statistics.write(attempt, {}).toStdString(), "");
	const QStringList kept = QDir(dir.path()).entryList({"statistics.db.damaged-*"});
	CHECK_EQUAL(kept.size(), 1);
	QFile file(dir.filePath(kept[0]));
	CHECK(file.open(QIODevice::ReadOnly) && file.readAll()==damaged);

	// Written by a newer version: not changed, and not replaced
	statistics.close();
	CHECK(executeSql(path, "PRAGMA user_version=99"));
	CHECK(statistics.open(path).contains("newer"));
	CHECK(!statistics.isOpen() && !statistics.write(attempt, {}).isEmpty());
	CHECK_EQUAL(QDir(dir.path()).entryList(QDir::Files).size(), 2);
	CHECK(executeSql(path, "PRAGMA user_version=2"));
	CHECK(statistics.open(path).isEmpty());
	CHECK_EQUAL(int(statistics.getAttempts().size()), 1);

	// Written by the previous version, which had no marks
	statistics.close();
	CHECK(executeSql(path, "DROP TABLE marks") && executeSql(path, "PRAGMA user_version=1"));
	CHECK(statistics.open(path).isEmpty());
	CHECK(!statistics.getMark("a").bDone);
	Statistics::Mark mark;
	mark.bDone = true;
	mark.lastIgnored = 1;
	CHECK(statistics.setMarks({{"a", mark}}).isEmpty());
	statistics.close();
	CHECK(statistics.open(path).isEmpty() && statistics.getMark("a").bDone && statistics.getMark("a").lastIgnored==1);
	CHECK_EQUAL(int(statistics.getAttempts().size()), 1);
	CHECK(!statistics.open(dir.path()).isEmpty()); // A folder
	CHECK(QFileInfo(dir.path()).isDir());
}

TEST(report, "a long passage has its own bars to work on")
{
	ExerciseTake take = createTake(createBeat(10));
	take.firstMeasure = 2;
	take.lastMeasure = 9;
	for (int i=0; i<8; ++i) {take.expected[i].padType = Pad::UNKNOWN;} // The first two bars are not played
	const ExerciseReport report = createReport(take, {16, 17, 18, 19}, createGoal(95, 120));
	CHECK(report.bPractice && !report.isShortPractice());
	CHECK(!report.getPlayedText().isEmpty() && report.getPlayedText().startsWith("Bars "));
	CHECK(report.firstWorkBar>=0 && report.lastWorkBar-report.firstWorkBar<=1);
	CHECK(report.next==ExerciseReport::NEXT_WORK && report.againTempo==0);
	CHECK(createReport(take, {}, createGoal(90, 120)).grade==ExerciseReport::DONE);
}

TEST(exercise, "the voices without a staff are on the same one")
{
	const QString voices = "<<\n\\new DrumVoice { \\voiceOne \\drummode { sn4 << hhc sn >> } }\n\\new DrumVoice { \\voiceTwo \\drummode { bd4 bd } }\n>>";
	const QString source = Score::complete(voices, 100, 3, 4);
	CHECK_EQUAL(int(source.count("\\new DrumStaff")), 1);
	CHECK(source.contains("\\time 3/4") && source.contains("\\tempo 4 = 100") && source.count("<<")==source.count(">>"));
	for (const QString& complete : {"\\new DrumStaff "+voices, "\\score { "+voices+" }", voices+" "+voices, QString("\\new DrumVoice \\drummode { sn4 }")})
	{
		CHECK_EQUAL(Score::complete(complete, 100, 4, 4).toStdString(), complete.toStdString());
	}
}
