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
#include "Exercises.h"
#include "FakeAudioOutput.h"
#include "FakeLilypond.h"
#include "HiHatPedalElement.h"
#include "Lilypond.h"
#include "PortMidiLibrary.h"
#include "Score.h"
#include "ScoreCache.h"
#include "ScoreMatcher.h"
#include "SlotParameter.h"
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

	ScoreMatcher::Expected note(double time, int pad, Score::HiHat hiHat=Score::HIHAT_ANY, bool bGrace=false) {return ScoreMatcher::Expected{time, pad, hiHat, bGrace};}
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
	// A repeat in a repeat with endings, then a D.S. with its own endings, then a fine
	CHECK_EQUAL(getOrder(9, "repeat 0.0 start 3\nrepeat 1.0 start 2\nrepeat 2.0 end 1\nrepeat 2.0 alternative -1 1 2\nrepeat 3.0 end 2\nrepeat 3.0 alternative 0 3\n"
			"repeat 4.0 alternative 1\nrepeat 4.0 segno\nrepeat 5.0 coda\nrepeat 6.0 dal-segno 1\nrepeat 6.0 coda\nrepeat 7.0 start 2\nrepeat 8.0 fine\nrepeat 9.0 end 1\n"),
		{1, 2, 2, 3, 1, 2, 2, 3, 1, 2, 2, 4, 5, 6, 5, 7, 8, 9, 8});
	// Repeats after the coda
	CHECK_EQUAL(getOrder(6, "repeat 0.0 segno\nrepeat 1.0 coda\nrepeat 3.0 dal-segno 1\nrepeat 4.0 start 2\nrepeat 5.0 end 1\n"), {1, 2, 3, 1, 4, 5, 5, 6});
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
	CHECK(!score.load("<svg/>", createNotes(2, "signature 1.0 3 4\n")).isEmpty()); // Not supported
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
	CHECK_EQUAL(int(files.size()), 73);
	CHECK_EQUAL(int(used.size()), int(files.size()));
	ExerciseList list;
	CHECK(!list.readProvidedList("Other").isEmpty() && !list.addProvided("Other"));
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
	CHECK(score.isEmpty() && error.contains("this is not music"));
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
	CHECK(!song.contains("score") && !song.contains("svg") && file.size()<20000); // Without the drawing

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
