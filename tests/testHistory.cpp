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

#include "SngWriter.h"
#include "SongHistory.h"
#include "SongPassage.h"
#include "SongReport.h"
#include "SongScore.h"
#include "Test.h"
#include "YargScores.h"

#include <QtCore/QCoreApplication>
#include <QtCore/QElapsedTimer>
#include <QtCore/QFile>
#include <QtCore/QJsonArray>
#include <QtCore/QJsonDocument>
#include <QtCore/QJsonObject>
#include <QtCore/QTemporaryDir>

#include <sqlite3.h>

#include <algorithm>
#include <cstdio>
#ifdef Q_OS_WIN
#include <share.h>
#endif

namespace
{
	const QString SONGS(TEST_SONGS_DIR);

	std::string getName(const char* szKey, int note=-1) {return SongPattern::fromKey(szKey).getName(note).toStdString();}

	/// 120 bpm, 4/4. @param notes Tick (480 for a quarter note) and pad
	SongChart createChart(const QTemporaryDir& dir, const std::vector<std::pair<int, int>>& notes)
	{
		QFile file(dir.filePath("notes.chart"));
		CHECK(file.open(QIODevice::WriteOnly));
		file.write("[Song]\n{\n  Resolution = 480\n}\n[SyncTrack]\n{\n  0 = TS 4\n  0 = B 120000\n}\n[Events]\n{\n}\n[ExpertDrums]\n{\n");
		for (const auto& note : notes)
		{
			const bool bCymbal = SongPattern::isCymbal(note.second);
			const int lane = bCymbal ? note.second-SongChart::YELLOW_CYMBAL+2 : note.second;
			file.write(QString("  %1 = N %2 0\n").arg(note.first).arg(lane).toLatin1());
			if (bCymbal)
			{
				file.write(QString("  %1 = N %2 0\n").arg(note.first).arg(64+lane).toLatin1());
			}
		}
		file.write("}\n");
		file.close();
		SongChart chart;
		CHECK(SongChart::read(dir.path(), chart));
		return chart;
	}

	/// All the notes are right, except the ones of the list
	SongPlay createPlay(const SongChart::Track& track, const std::vector<std::pair<int, int>>& missed)
	{
		SongPlay play;
		for (size_t i=0; i<track.chords.size(); ++i)
		{
			for (const SongChart::Note& note : track.chords[i].notes)
			{
				const bool bMissed = std::find(missed.begin(), missed.end(), std::make_pair(int(track.chords[i].tick), note.pad))!=missed.end();
				play.notes.push_back({int(i), note.pad, track.chords[i].time, bMissed ? SongPlay::MISSED : SongPlay::RIGHT, 0});
			}
		}
		return play;
	}

	const SongBeats::Row* findRow(const SongBeats& beats, const char* szKey)
	{
		const auto it = std::find_if(beats.rows.begin(), beats.rows.end(), [szKey](const SongBeats::Row& row) {return row.pattern==szKey;});
		return it!=beats.rows.end() ? &*it : nullptr;
	}

	void setSongFolder(const QString& edition, const QString& folder)
	{
		QFile settings(edition+"/settings.json");
		CHECK(settings.open(QIODevice::WriteOnly));
		settings.write(QJsonDocument(QJsonObject{{"SongFolders", QJsonArray{folder}}}).toJson());
	}

	void copySong(const QString& from, const QString& to)
	{
		CHECK(QDir().mkpath(to));
		for (const QFileInfo& info : QDir(from).entryInfoList(QDir::Files))
		{
			if (info.suffix()!="replay" && info.suffix()!="txt")
			{
				CHECK(QFile::copy(info.filePath(), to+"/"+info.fileName()));
			}
		}
	}

	/// Another program uses this file
	class Lock
	{
	public:
		explicit Lock(const QString& path): _path(path)
		{
#ifdef Q_OS_WIN
			_pFile = _wfsopen(reinterpret_cast<const wchar_t*>(path.utf16()), L"rb", _SH_DENYRW);
			CHECK(_pFile);
#else
			CHECK(QFile::setPermissions(path, QFile::Permissions()));
#endif
		}

		~Lock()
		{
#ifdef Q_OS_WIN
			fclose(_pFile);
#else
			QFile::setPermissions(_path, QFile::ReadOwner|QFile::WriteOwner);
#endif
		}

	private:
		QString	_path;
#ifdef Q_OS_WIN
		FILE*	_pFile;
#endif
	};

	template<typename Condition>
	bool waitFor(Condition condition)
	{
		QElapsedTimer timer;
		timer.start();
		while (!condition() && timer.elapsed()<20000)
		{
			QCoreApplication::processEvents(QEventLoop::AllEvents, 20);
		}
		return condition();
	}
}

TEST(patterns, "names of the patterns")
{
	CHECK_EQUAL(SongPattern({{36, 0}, {0, 5}, {0, 0}, {0, 5}}).getKey().toStdString(), std::string("0.0 0.5 36.0"));
	CHECK(SongPattern::fromKey("0.9").isEmpty());
	CHECK(SongPattern::fromKey("48.0").isEmpty());
	CHECK(SongPattern::fromKey("x").isEmpty());
	CHECK(SongPattern::fromKey("").isEmpty());
	CHECK(SongPattern::fromKey("0.2 12.6").getFamily()==SongPattern::fromKey("0.4 12.7").getFamily());
	CHECK(SongPattern::fromKey("0.2 12.6").getFamily()!=SongPattern::fromKey("0.1 12.7").getFamily());

	CHECK_EQUAL(getName("0.5 24.5 36.0"), std::string("Kick on the last sixteenth"));
	CHECK_EQUAL(getName("0.5 0.0 24.5 36.0", 0), std::string("Kick on the beat and on the last sixteenth"));
	CHECK_EQUAL(getName("0.5 0.1 24.5 36.1"), std::string("Snare on the beat and on the last sixteenth"));
	CHECK_EQUAL(getName("0.5 24.5", 1), std::string("Hi-hat on the beat and on the half beat"));
	CHECK_EQUAL(getName("0.5 12.5 24.5 36.5"), std::string("Hi-hat 4 times in the beat"));
	CHECK_EQUAL(getName("0.1 12.1 24.2 36.2"), std::string("Two hits on the snare, two on tom 1"));
	CHECK_EQUAL(getName("0.1 16.2 32.4"), std::string("One hit on the snare, one on tom 1, one on the floor tom (triplet)"));
	CHECK_EQUAL(getName("0.1 6.1 12.1 18.1 24.2 24.0"), std::string("Four hits on the snare, one on tom 1, with the kick (thirty-second notes)"));

	CHECK_EQUAL(SongPattern::toPosition(0.9), 0);
	CHECK_EQUAL(SongPattern::toPosition(35), 36);
	CHECK_EQUAL(SongPattern::toPosition(15.5), 16);
	CHECK_EQUAL(SongPattern::toPosition(47.2), 48);
}

/// Only what SongChart needs. @param events Tick, then the bytes. @param elite Track of the Elite Drums, if it is not empty
static QByteArray createMidi(std::vector<std::pair<int, QByteArray>> events, std::vector<std::pair<int, QByteArray>> elite={}, bool bDrums=true)
{
	const auto toNumber = [](quint32 value, int size)
	{
		QByteArray bytes;
		for (int i=size-1; i>=0; --i)
		{
			bytes += char((value>>(8*i))&0xFF);
		}
		return bytes;
	};
	const auto toTrack = [&toNumber](const std::vector<std::pair<int, QByteArray>>& trackEvents)
	{
		QByteArray data;
		int last = 0;
		for (const auto& event : trackEvents)
		{
			const int delta = event.first-last;
			data += char(0x80|((delta>>14)&0x7F));
			data += char(0x80|((delta>>7)&0x7F));
			data += char(delta&0x7F);
			data += event.second;
			last = event.first;
		}
		data += QByteArray("\x00\xFF\x2F\x00", 4);
		return "MTrk"+toNumber(quint32(data.size()), 4)+data;
	};
	const auto byTick = [](const std::pair<int, QByteArray>& a, const std::pair<int, QByteArray>& b) {return a.first<b.first;};
	std::stable_sort(events.begin(), events.end(), byTick);
	std::stable_sort(elite.begin(), elite.end(), byTick);
	events.insert(events.begin(), {0, QByteArray("\xFF\x03\x0APART DRUMS", 13)});
	elite.insert(elite.begin(), {0, QByteArray("\xFF\x03\x10PART ELITE_DRUMS", 19)});
	return "MThd"+toNumber(6, 4)+toNumber(1, 2)+toNumber(1+bDrums+(elite.size()>1), 2)+toNumber(480, 2)
		+toTrack({{0, QByteArray("\xFF\x51\x03\x07\xA1\x20", 6)}, {0, QByteArray("\xFF\x58\x04\x04\x02\x18\x08", 7)}})+(bDrums ? toTrack(events) : QByteArray())+(elite.size()>1 ? toTrack(elite) : QByteArray());
}

namespace
{
	typedef std::vector<std::pair<int, QByteArray>> MidiEvents;

	void addMidiNote(MidiEvents& rEvents, int tick, int pitch, int length=60, int velocity=100)
	{
		const char on[] = {char(0x90), char(pitch), char(velocity)};
		const char off[] = {char(0x80), char(pitch), 0};
		rEvents.push_back({tick, QByteArray(on, 3)});
		rEvents.push_back({tick+length, QByteArray(off, 3)});
	}

	/**
	 * Four bars for the Elite Drums, in Expert: 72 is the pedal of the hi-hat, then the second pedal of the bass drum, the bass drum (74), the snare, the hi-hat, the left crash, the three toms, the ride and the right crash (82).
	 */
	MidiEvents createEliteEvents()
	{
		MidiEvents events;
		const auto add = [&events](int tick, int pitch, int length=60, int velocity=100) {addMidiNote(events, tick, pitch, length, velocity);};

		// Bar 1: the foot leaves the pedal for the two last eighth notes of the hi-hat. A ghost note and an accent on the snare
		for (int i=0; i<8; ++i)
		{
			add(240*i, 76);
		}
		add(0, 72, 1440);
		add(0, 74);
		add(960, 74);
		add(480, 75, 60, 1);
		add(1440, 75, 60, 127);

		// Bar 2: the foot closes the hi-hat without a stroke, a flam, the toms, two cymbals together, and a note of the hi-hat which can be open or closed
		add(1920, 77);
		add(1920, 74);
		add(1920, 72, 1920);
		add(2400, 75);
		add(2400, 87);
		add(2880, 78);
		add(3000, 79);
		add(3120, 80);
		add(3240, 80);
		add(3360, 81);
		add(3360, 82);
		add(3360, 74);
		add(3600, 76);
		add(3600, 88);

		// Bar 3: the second pedal of the bass drum, a roll on the snare where the flam is an ordinary note, a splash, and a pedal which only closes the hi-hat
		add(3840, 74);
		add(3960, 73);
		add(4320, 111, 480);
		add(4320, 87);
		for (int i=0; i<4; ++i)
		{
			add(4320+120*i, 75);
		}
		add(5280, 72, 60, 127);
		add(5400, 76);
		add(5520, 72, 200, 1);
		add(5640, 76);

		// Bar 4: disco
		add(5760, 90, 1920);
		return events;
	}

	const SongChart::Note* findNote(const SongChart::Track& track, quint32 tick, int pad)
	{
		for (const SongChart::Chord& chord : track.chords)
		{
			for (const SongChart::Note& note : chord.notes)
			{
				if (chord.tick==tick && note.pad==pad)
				{
					return &note;
				}
			}
		}
		return nullptr;
	}

	SongChart readMidi(const QByteArray& data)
	{
		const QTemporaryDir dir;
		QFile file(dir.filePath("notes.mid"));
		CHECK(file.open(QIODevice::WriteOnly));
		file.write(data);
		file.close();
		SongChart chart;
		CHECK(SongChart::read(dir.path(), chart));
		return chart;
	}
}

TEST(song, "track of the Elite Drums: the drums of a real kit")
{
	// The usual track: a note on each beat
	MidiEvents drums;
	for (int beat=0; beat<16; ++beat)
	{
		addMidiNote(drums, 480*beat, beat%2 ? 97 : 96);
		addMidiNote(drums, 480*beat, 98);
	}
	const SongChart& chart = readMidi(createMidi(drums, createEliteEvents()));
	const SongChart::Track& track = chart.getTrack(SongChart::ELITE, SongChart::EXPERT);
	CHECK(track.bElite);
	CHECK(chart.getEliteNoteCount()>0);
	CHECK(chart.getTrack(SongChart::ELITE, SongChart::HARD).chords.empty());
	CHECK(!chart.getTrack(SongChart::PRO, SongChart::EXPERT).bElite);
	CHECK_EQUAL(chart.getTrack(SongChart::PRO, SongChart::EXPERT).getNoteCount(), 32);

	// Hi-hat: closed while the note of the pedal lasts
	const auto find = [&track](quint32 tick, int pad) {return findNote(track, tick, pad);};
	for (int i=0; i<8; ++i)
	{
		const SongChart::Note* pNote = find(240*i, SongChart::ELITE_HI_HAT);
		CHECK(pNote && pNote->bOpen==(i>=6) && !pNote->bAnyHiHat);
	}
	CHECK(find(3600, SongChart::ELITE_HI_HAT) && find(3600, SongChart::ELITE_HI_HAT)->bAnyHiHat && !find(3600, SongChart::ELITE_HI_HAT)->bOpen);
	CHECK(find(5400, SongChart::ELITE_HI_HAT) && find(5400, SongChart::ELITE_HI_HAT)->bOpen);
	CHECK(find(5640, SongChart::ELITE_HI_HAT) && !find(5640, SongChart::ELITE_HI_HAT)->bOpen);
	CHECK(!find(0, SongChart::ELITE_HAT_PEDAL));	// Under a note of the hi-hat: nothing to play
	CHECK(find(1920, SongChart::ELITE_HAT_PEDAL) && !find(1920, SongChart::ELITE_HAT_PEDAL)->bOpen);
	CHECK(find(5280, SongChart::ELITE_HAT_PEDAL) && find(5280, SongChart::ELITE_HAT_PEDAL)->bOpen && !find(5280, SongChart::ELITE_HAT_PEDAL)->bAccent);
	CHECK(!find(5520, SongChart::ELITE_HAT_PEDAL));

	// Force of the hits, flams and rolls
	CHECK(find(480, SongChart::ELITE_SNARE) && find(480, SongChart::ELITE_SNARE)->bGhost);
	CHECK(find(1440, SongChart::ELITE_SNARE) && find(1440, SongChart::ELITE_SNARE)->bAccent);
	CHECK(find(2400, SongChart::ELITE_SNARE) && find(2400, SongChart::ELITE_SNARE)->bFlam && !find(2400, SongChart::ELITE_SNARE)->bTremolo);
	CHECK(find(4320, SongChart::ELITE_SNARE) && !find(4320, SongChart::ELITE_SNARE)->bFlam && find(4320, SongChart::ELITE_SNARE)->bLaneStart);
	CHECK(find(4680, SongChart::ELITE_SNARE) && find(4680, SongChart::ELITE_SNARE)->bTremolo && find(4680, SongChart::ELITE_SNARE)->bLaneEnd);
	CHECK(!find(3960, SongChart::ELITE_KICK));
	CHECK(findNote(chart.getTrack(SongChart::ELITE, SongChart::EXPERT_PLUS), 3960, SongChart::ELITE_KICK));
	CHECK(!findNote(chart.getTrack(SongChart::ELITE, SongChart::EXPERT, false, false), 0, SongChart::ELITE_KICK));
	CHECK(findNote(chart.getTrack(SongChart::ELITE, SongChart::EXPERT, false, false), 1920, SongChart::ELITE_HAT_PEDAL));

	// The score is written with it. The notes were missed on the pads of the game: a cymbal, a yellow pad of the four lanes which is the hi-hat, then the yellow tom of a flam
	CHECK(chart.getScoreTrack(SongChart::PRO, SongChart::EXPERT).bElite);
	CHECK(!chart.getScoreTrack(SongChart::FIVE_LANES, SongChart::EXPERT).bElite);
	CHECK(!chart.getScoreTrack(SongChart::PRO, SongChart::HARD).bElite);
	const QString text = SongPassage(chart, track, 0, 3, {{0.5, SongChart::YELLOW_CYMBAL}, {1.5, SongChart::YELLOW}, {2.5, SongChart::YELLOW}}).getText("", "", 100);
	const QString orange = "\\tweak color \"#f07800\" ";
	CHECK(text.contains("hhc8 hhc8 <"+orange+"hhc \\ghost sn>8 hhc8 hhc8 hhc8 <"+orange+"hho \\strong sn>8-> hho8 |"));
	CHECK(text.contains("cymca4 \\acciaccatura sn8 "+orange+"sn4 tomh16 tomml16 tomfl16 tomfl16 <cymr cymc>8 hh8 |"));
	CHECK(text.contains("sn16 sn16 sn16 sn16"));
	CHECK(text.contains("hho8 hhc16"));
	CHECK(text.contains("<bd hhp>4"));
	CHECK(text.contains("<hhp\\open>"));
	CHECK_EQUAL(int(text.count("hhp")), 2);		// Not when the foot closes the hi-hat under the stick
	CHECK_EQUAL(int(text.count("acciaccatura")), 1);

	// The score of the whole song has the name of this track, with the difficulty of the player
	const QTemporaryDir dir;
	QFile file(dir.filePath("notes.mid"));
	CHECK(file.open(QIODevice::WriteOnly));
	file.write(createMidi(drums, createEliteEvents()));
	file.close();
	SongReport report;
	report.bDetailed = true;
	report.songPath = dir.path();
	report.mode = SongChart::PRO;
	report.bKicks = true;
	report.result.instrument = 21;
	report.result.difficulty = SongChart::EXPERT;
	const std::vector<SongPassage::Exercise>& exercises = SongScore::createExercises(report);
	CHECK_EQUAL(int(exercises.size()), 1);
	CHECK(!exercises.empty() && exercises[0].name=="Full score (Elite Drums Expert)" && exercises[0].text.contains("cymca4 \\acciaccatura sn8 sn4"));

	// Under the title: the album and the charter if they are known, not the year nor the number of bars
	CHECK(!exercises.empty() && exercises[0].text.contains("%% instructions: Elite Drums Expert.\n"));
	report.info.year = "1997";
	report.info.album = "The album";
	report.info.charter = "Me";
	const std::vector<SongPassage::Exercise>& described = SongScore::createExercises(report);
	CHECK(!described.empty() && described[0].text.contains("%% instructions: The album. Charter: Me. Elite Drums Expert.\n"));
	report.info.drumCharter = "Drummer";
	const std::vector<SongPassage::Exercise>& credited = SongScore::createExercises(report);
	CHECK(!credited.empty() && credited[0].text.contains("Charter: Drummer. Elite Drums Expert.\n"));
	report.info.eliteCharter = "Elite drummer"; // The score has the notes of this track
	const std::vector<SongPassage::Exercise>& elite = SongScore::createExercises(report);
	CHECK(!elite.empty() && elite[0].text.contains("Charter: Elite drummer. Elite Drums Expert.\n"));
	CHECK(report.getCharter()=="Drummer"); // Played with the pads of the Pro Drums

	// What it tells about the song, without any guess
	const SongTechniques techniques = SongTechniques::compute(chart);
	CHECK_EQUAL(techniques.get(SongTechniques::DYNAMICS), 2);
	CHECK_EQUAL(techniques.get(SongTechniques::FLAMS), 1);
	CHECK_EQUAL(techniques.get(SongTechniques::HI_HAT_OPENINGS), 1);
	CHECK_EQUAL(techniques.get(SongTechniques::SNARE_ROLLS), 1);
	CHECK_EQUAL(techniques.get(SongTechniques::DOUBLE_PEDAL), 1);
	CHECK_EQUAL(techniques.get(SongTechniques::DISCO), 4);

	// Without the usual track: the song is still analyzed, with nearly the pads of the game
	const SongChart& alone = readMidi(createMidi({}, createEliteEvents(), false));
	CHECK(alone.getTrack(SongChart::PRO, SongChart::EXPERT).chords.empty());
	const SongChart::Track& pro = SongChart::toPro(alone.getTrack(SongChart::ELITE, SongChart::EXPERT));
	CHECK(!pro.bElite);
	CHECK(findNote(pro, 1920, SongChart::BLUE_CYMBAL) && findNote(pro, 1920, SongChart::KICK));
	CHECK(findNote(pro, 3360, SongChart::BLUE_CYMBAL) && findNote(pro, 3360, SongChart::GREEN_CYMBAL));
	CHECK(findNote(pro, 3000, SongChart::BLUE) && findNote(pro, 240, SongChart::YELLOW_CYMBAL));
	CHECK(std::none_of(pro.chords.begin(), pro.chords.end(), [](const SongChart::Chord& chord) {return chord.tick==5280 || chord.notes.empty();}));
	const SongTechniques aloneTechniques = SongTechniques::compute(alone);
	CHECK_EQUAL(aloneTechniques.get(SongTechniques::FLAMS), 1);
	CHECK(aloneTechniques.get(SongTechniques::READING)>0);
}

TEST(song, "score of the four lanes: the cymbals and the flams are read in the moves of the drummer")
{
	const int KICK = 96, RED = 97, YELLOW = 98, BLUE = 99, GREEN = 100;
	const int YELLOW_TOM = 110, BLUE_TOM = 111, GREEN_TOM = 112;
	const int PEDAL_UP = 25, SNARE_LEFT = 26, SNARE_RIGHT = 27, HI_HAT = 31, LEFT_CRASH = 36, RIGHT_CRASH = 38, RIDE = 42, TOM_1 = 46, TOM_2_LEFT = 48, TOM_2_RIGHT = 49, FLOOR_TOM = 50;
	MidiEvents drums;
	const auto add = [&drums](int tick, std::initializer_list<int> pitches)
	{
		for (int pitch : pitches)
		{
			addMidiNote(drums, tick, pitch);
		}
	};

	drums.push_back({0, QByteArray("\xFF\x01\x15", 3)+"ENABLE_CHART_DYNAMICS"}); // The accents are written

	// Bar 1, the cymbals: the open hi-hat is on blue, the pedal stays up under the ride, a crash is on any color, and the last note has no move
	add(0, {YELLOW, HI_HAT});
	add(240, {BLUE, HI_HAT});
	addMidiNote(drums, 240, PEDAL_UP, 480);
	add(480, {BLUE, RIDE});
	add(720, {BLUE, LEFT_CRASH});
	add(960, {GREEN, RIGHT_CRASH});
	add(1200, {GREEN, RIDE});
	add(1440, {YELLOW, GREEN, LEFT_CRASH, RIGHT_CRASH});
	add(1680, {BLUE});

	// Bar 2: a flam on the snare, the second hand a little late. The snare with the first tom. A flam on the second tom. Two toms
	addMidiNote(drums, 1920, RED);
	addMidiNote(drums, 1920, YELLOW, 60, 127); // The accent is only on the second pad
	add(1920, {YELLOW_TOM, SNARE_RIGHT});
	add(1940, {SNARE_LEFT});
	add(2400, {RED, YELLOW, YELLOW_TOM, SNARE_RIGHT, TOM_1});
	add(2880, {YELLOW, BLUE, YELLOW_TOM, BLUE_TOM, TOM_2_LEFT, TOM_2_RIGHT});
	add(3360, {BLUE, GREEN, BLUE_TOM, GREEN_TOM, TOM_2_LEFT, FLOOR_TOM});

	// Bars 3 and 4, without the hands of the drummer: a flam is guessed, but not in a rhythm on the tom. Then two cymbals for one hand on the right crash: the green one
	add(3840, {KICK});
	add(4320, {RED, YELLOW, YELLOW_TOM});
	add(4800, {YELLOW, GREEN, RIGHT_CRASH});
	add(5760, {YELLOW, YELLOW_TOM});
	add(6240, {RED, YELLOW, YELLOW_TOM});
	add(6720, {YELLOW, YELLOW_TOM});

	const SongChart& chart = readMidi(createMidi(drums));
	const SongChart::Track& track = chart.getScoreTrack(SongChart::PRO, SongChart::EXPERT);
	CHECK(!track.bElite);
	const SongChart::Note* pOpen = findNote(track, 240, SongChart::BLUE_CYMBAL); // The pad of the game is kept
	CHECK(pOpen && pOpen->cymbal==SongChart::CYMBAL_HI_HAT && pOpen->bOpen);
	const SongChart::Note* pSecond = findNote(track, 1920, SongChart::YELLOW);
	CHECK(pSecond && pSecond->bSecondHand);
	const SongChart::Note* pGame = findNote(chart.getTrack(SongChart::PRO, SongChart::EXPERT), 240, SongChart::BLUE_CYMBAL); // Nothing for the game
	CHECK(pGame && pGame->cymbal==SongChart::CYMBAL_OF_COLOR && !pGame->bOpen);

	// The yellow tom of the flam was missed: it is the snare of the score
	const QString text = SongPassage(chart, track, 0, 3, {{2., SongChart::YELLOW}}).getText("", "", 100);
	const QString orange = "\\tweak color \"#f07800\" ";
	CHECK(text.contains("hhc8 hho8 cymr8 cymca8 cymc8 cymr8 <cymca cymc>8 cymr8 |"));
	CHECK(text.contains("\\acciaccatura sn8 "+orange+"sn4-> <sn tomh>4 \\acciaccatura tomml8 tomml4 <tomml tomfl>4 |"));
	CHECK(text.contains("r4 \\acciaccatura sn8 sn4 <hhc \\strong cymc>4 r4 |"));
	CHECK(text.contains("tomh4 <sn tomh>4 tomh4 r4 |"));
	CHECK_EQUAL(SongTechniques::compute(chart).get(SongTechniques::FLAMS), 2); // On the snare only

	// Only the pedal of the hi-hat is written: the yellow cymbal is the hi-hat
	MidiEvents pedal;
	addMidiNote(pedal, 0, YELLOW);
	addMidiNote(pedal, 480, YELLOW);
	addMidiNote(pedal, 480, BLUE);
	addMidiNote(pedal, 960, YELLOW_TOM); // Not five lanes
	addMidiNote(pedal, 400, PEDAL_UP, 200);
	const SongChart& pedalChart = readMidi(createMidi(pedal));
	CHECK(SongPassage(pedalChart, pedalChart.getScoreTrack(SongChart::PRO, SongChart::EXPERT), 0, 0).getText("", "", 100).contains("hhc4 <hho cymr>4 r2 |"));

	// The five lanes have no tom to write a flam
	const SongChart::Track& five = chart.getScoreTrack(SongChart::FIVE_LANES, SongChart::EXPERT);
	CHECK(std::none_of(five.chords.begin(), five.chords.end(), [](const SongChart::Chord& chord)
	{
		return std::any_of(chord.notes.begin(), chord.notes.end(), [](const SongChart::Note& note) {return note.bFlam || note.bSecondHand || note.cymbal!=SongChart::CYMBAL_OF_COLOR;});
	}));
}

TEST(song, "track of the Elite Drums: the pedal under the hi-hat, the flams of YARG and the colors of the four lanes")
{
	const int EXPERT = 72; // Pedal of the hi-hat
	MidiEvents events;
	const auto add = [&events](int tick, int pitch, int velocity=100, int channel=0, int length=60)
	{
		const char on[] = {char(0x90|channel), char(pitch), char(velocity)};
		const char off[] = {char(0x80|channel), char(pitch), 0};
		events.push_back({tick, QByteArray(on, 3)});
		events.push_back({tick+length, QByteArray(off, 3)});
	};

	// The pedal at the same time as the hi-hat: nothing to play, unless the drummer chooses how the hi-hat is
	add(0, EXPERT+4);
	add(0, EXPERT, 100, 0, 240);
	add(480, EXPERT+4);
	add(480, EXPERT+16);
	add(480, EXPERT);
	add(960, EXPERT+4);
	add(960, EXPERT, 127);

	// After this text the pedal is kept
	const QByteArray strict = "[STRICT_HAT_PEDAL_STATE]";
	events.push_back({1800, QByteArray("\xFF\x01", 2)+char(strict.size())+strict});
	add(1920, EXPERT+4);
	add(1920, EXPERT);

	// The two hands together (the mark is on the second channel), a flam, then the two pedals of the bass drum: alone and in a roll
	add(2400, EXPERT+3);
	add(2400, EXPERT+15, 100, 1);
	add(2880, EXPERT+3);
	add(2880, EXPERT+15);
	add(3360, EXPERT+1, 1);
	add(3360, EXPERT+2, 127);
	add(3840, 110, 100, 0, 480);
	add(3840, EXPERT+2);
	add(3840, EXPERT+1);

	// For the four lanes
	add(5760, EXPERT+5);			// The left crash
	add(6240, EXPERT+5);			// The two crashes
	add(6240, EXPERT+10);
	add(6720, EXPERT+5);			// The left crash and the ride: two blue cymbals
	add(6720, EXPERT+9);
	add(7200, EXPERT+8);			// A drum and a cymbal which are green
	add(7200, EXPERT+10);
	add(7680, EXPERT+3, 100, 11);	// The author puts the snare on yellow and the first tom on red
	add(7680, EXPERT+6, 100, 10);
	add(8160, EXPERT, 127, 12);		// A splash which becomes a blue cymbal
	add(8640, EXPERT+9, 100, 10);	// Red is not a cymbal
	add(9120, EXPERT+2, 127);
	add(9600, EXPERT+6);			// A drum and a cymbal which are yellow
	add(9600, EXPERT+4);
	add(10080, EXPERT+3);			// Three notes for two hands
	add(10080, EXPERT+7);
	add(10080, EXPERT+9);
	add(10560, EXPERT);

	const SongChart& chart = readMidi(createMidi({}, events, false));
	const SongChart::Track& track = chart.getTrack(SongChart::ELITE, SongChart::EXPERT);
	const SongChart::Track& plus = chart.getTrack(SongChart::ELITE, SongChart::EXPERT_PLUS);
	const auto find = [&track](quint32 tick, int pad) {return findNote(track, tick, pad);};

	CHECK(find(0, SongChart::ELITE_HI_HAT) && !find(0, SongChart::ELITE_HI_HAT)->bOpen);
	CHECK(!find(0, SongChart::ELITE_HAT_PEDAL));
	CHECK(find(480, SongChart::ELITE_HI_HAT) && find(480, SongChart::ELITE_HI_HAT)->bAnyHiHat);
	CHECK(find(480, SongChart::ELITE_HAT_PEDAL));
	CHECK(find(960, SongChart::ELITE_HI_HAT) && !find(960, SongChart::ELITE_HI_HAT)->bOpen);
	CHECK(!find(960, SongChart::ELITE_HAT_PEDAL));
	CHECK(find(1920, SongChart::ELITE_HI_HAT) && !find(1920, SongChart::ELITE_HI_HAT)->bOpen);
	CHECK(find(1920, SongChart::ELITE_HAT_PEDAL) && !find(1920, SongChart::ELITE_HAT_PEDAL)->bOpen);

	CHECK(find(2400, SongChart::ELITE_SNARE) && find(2400, SongChart::ELITE_SNARE)->bFlatFlam && !find(2400, SongChart::ELITE_SNARE)->bFlam);
	CHECK(find(2880, SongChart::ELITE_SNARE) && find(2880, SongChart::ELITE_SNARE)->bFlam && !find(2880, SongChart::ELITE_SNARE)->bFlatFlam);
	const SongChart::Note* pKick = find(3360, SongChart::ELITE_KICK);
	CHECK(pKick && !pKick->bFlam && pKick->bAccent && !pKick->bGhost);
	pKick = findNote(plus, 3360, SongChart::ELITE_KICK);
	CHECK(pKick && pKick->bFlam && pKick->bAccent && !pKick->bGhost);
	pKick = findNote(plus, 3840, SongChart::ELITE_KICK);
	CHECK(pKick && !pKick->bFlam && pKick->bKickLane);
	CHECK_EQUAL(plus.getNoteCount(), track.getNoteCount());

	// The score: the two hands together are an ordinary note, the two pedals are a flam on the bass drum
	const QString text = SongPassage(chart, track, 0, 2, {}).getText("", "", 100);
	CHECK_EQUAL(int(text.count("hhp")), 2);
	CHECK_EQUAL(int(text.count("acciaccatura")), 1);
	CHECK(text.contains("\\acciaccatura sn8 sn"));
	CHECK(SongPassage(chart, plus, 0, 2, {}).getText("", "", 100).contains("\\acciaccatura bd8 bd"));
	const SongTechniques techniques = SongTechniques::compute(chart);
	CHECK_EQUAL(techniques.get(SongTechniques::FLAMS), 1);
	CHECK_EQUAL(techniques.get(SongTechniques::DOUBLE_PEDAL), 1);

	// The pads of the game, as YARG gives them
	const SongChart::Track& pro = SongChart::toPro(track);
	const auto count = [&pro](quint32 tick)
	{
		const auto it = std::find_if(pro.chords.begin(), pro.chords.end(), [tick](const SongChart::Chord& chord) {return chord.tick==tick;});
		return it==pro.chords.end() ? 0 : int(it->notes.size());
	};
	CHECK(findNote(pro, 0, SongChart::YELLOW_CYMBAL) && count(0)==1);
	CHECK(findNote(pro, 5760, SongChart::BLUE_CYMBAL) && count(5760)==1);
	CHECK(findNote(pro, 6240, SongChart::YELLOW_CYMBAL) && findNote(pro, 6240, SongChart::GREEN_CYMBAL) && count(6240)==2);
	CHECK(findNote(pro, 6720, SongChart::BLUE_CYMBAL) && findNote(pro, 6720, SongChart::GREEN_CYMBAL) && count(6720)==2);
	CHECK(findNote(pro, 7200, SongChart::BLUE) && findNote(pro, 7200, SongChart::GREEN_CYMBAL) && count(7200)==2);
	CHECK(findNote(pro, 7680, SongChart::YELLOW) && findNote(pro, 7680, SongChart::RED) && count(7680)==2);
	CHECK(findNote(pro, 8160, SongChart::BLUE_CYMBAL) && !findNote(pro, 8160, SongChart::BLUE_CYMBAL)->bAccent && count(8160)==1);
	CHECK(findNote(pro, 8640, SongChart::BLUE_CYMBAL) && count(8640)==1);
	CHECK(findNote(pro, 9120, SongChart::KICK) && !findNote(pro, 9120, SongChart::KICK)->bAccent);
	CHECK(findNote(pro, 9600, SongChart::RED) && findNote(pro, 9600, SongChart::YELLOW_CYMBAL) && count(9600)==2);
	CHECK(findNote(pro, 10080, SongChart::RED) && findNote(pro, 10080, SongChart::BLUE) && count(10080)==2);
	CHECK_EQUAL(count(10560), 0);
	CHECK(findNote(pro, 2880, SongChart::RED) && !findNote(pro, 2880, SongChart::RED)->bFlam);
}

TEST(song, "midi file which goes on with the last status after a text")
{
	// Usual in the songs of Rock Band: the status of the notes is not written again after a text or a tempo
	MidiEvents events;
	const auto add = [&events](int tick, std::initializer_list<int> bytes)
	{
		QByteArray data;
		for (int byte : bytes)
		{
			data += char(byte);
		}
		events.push_back({tick, data});
	};
	add(0, {0x90, 96, 100});			// Bass drum of Expert
	add(0, {0xFF, 0x01, 0x03, '[', 'a', ']'});
	add(60, {96, 0});					// Its end, without a status
	add(480, {0xFF, 0x01, 0x01, 'b'});
	add(480, {97, 100});				// Snare
	add(480, {96, 100});
	add(540, {0xF0, 0x02, 0x01, 0xF7});	// Not a status to keep
	add(540, {97, 0});
	add(540, {96, 0});
	const SongChart& chart = readMidi(createMidi(events));
	const SongChart::Track& track = chart.getTrack(SongChart::PRO, SongChart::EXPERT);
	CHECK_EQUAL(track.chords.size(), 2);
	CHECK_EQUAL(track.chords[0].notes.size(), 1);
	CHECK_EQUAL(track.chords[0].notes[0].pad, int(SongChart::KICK));
	CHECK_EQUAL(track.chords[1].tick, 480);
	CHECK_EQUAL(track.chords[1].notes.size(), 2);

	// Without any status before: the file is damaged
	const QTemporaryDir dir;
	QFile file(dir.filePath("notes.mid"));
	CHECK(file.open(QIODevice::WriteOnly));
	file.write(createMidi({{0, QByteArray("\x60\x64", 2)}}));
	file.close();
	SongChart damaged;
	QString error;
	CHECK(!SongChart::read(dir.path(), damaged, &error));
	CHECK(error.contains("damaged"));
}

TEST(song, "the notes around the ones of the pads are not read")
{
	// The last one of Expert is 100, the second bass drum of Expert is 95. 107 would be the one of another difficulty
	const auto count = [](const std::vector<int>& pitches)
	{
		MidiEvents events;
		for (int i=0; i<int(pitches.size()); ++i)
		{
			const char on[] = {char(0x90), char(pitches[i]), 100};
			const char off[] = {char(0x80), char(pitches[i]), 0};
			events.push_back({i*240, QByteArray(on, 3)});
			events.push_back({i*240+60, QByteArray(off, 3)});
		}
		return int(readMidi(createMidi(events)).getTrack(SongChart::PRO, SongChart::EXPERT).chords.size());
	};
	CHECK_EQUAL(count({96, 97, 98, 99, 100}), 5);
	CHECK_EQUAL(count({96, 97, 107, 98, 107, 107, 99, 107, 100, 107}), 5);
}

TEST(patterns, "techniques of a song: hands")
{
	const int BAR = 1920;
	std::vector<std::pair<int, int>> notes;
	const auto addGroove = [&](int bar)
	{
		for (int i=0; i<8; ++i)
		{
			notes.push_back({bar*BAR+240*i, SongChart::YELLOW_CYMBAL});
			if (i%2==0)
			{
				notes.push_back({bar*BAR+240*i, i%4==0 ? SongChart::KICK : SongChart::RED});
			}
		}
	};
	const auto compute = [&notes]()
	{
		const QTemporaryDir dir;
		std::sort(notes.begin(), notes.end());
		return SongTechniques::compute(createChart(dir, notes));
	};
	for (int bar=0; bar<8; ++bar)
	{
		addGroove(bar);
	}
	SongTechniques techniques = compute();
	for (int technique : {SongTechniques::FILLS, SongTechniques::SNARE_ROLLS, SongTechniques::FAST_SNARE, SongTechniques::FLAMS, SongTechniques::TOM_GROOVES, SongTechniques::FAST_CYMBALS, SongTechniques::DISCO, SongTechniques::FAST_KICK,
		SongTechniques::DOUBLE_PEDAL, SongTechniques::TRIPLETS, SongTechniques::OTHER_METERS})
	{
		CHECK_EQUAL(techniques.get(technique), 0);
	}
	CHECK_EQUAL(techniques.get(SongTechniques::DYNAMICS), int(SongTechniques::UNKNOWN));
	CHECK_EQUAL(techniques.get(SongTechniques::HI_HAT_OPENINGS), int(SongTechniques::UNKNOWN));
	CHECK_EQUAL(techniques.get(SongTechniques::READING), 2); // The two different beats of the groove
	CHECK(techniques.getTexts().isEmpty());

	// A fill of one bar, a flam at its end
	for (int i=0; i<16; ++i)
	{
		notes.push_back({8*BAR+120*i, i<8 ? SongChart::RED : SongChart::BLUE});
	}
	addGroove(9);
	notes.push_back({10*BAR, SongChart::RED});
	notes.push_back({10*BAR, SongChart::YELLOW});
	techniques = compute();
	CHECK_EQUAL(techniques.get(SongTechniques::FILLS), 1);
	CHECK_EQUAL(techniques.get(SongTechniques::FAST_SNARE), 1); // 8 sixteenth notes at 120 bpm
	CHECK_EQUAL(techniques.get(SongTechniques::FLAMS), 1);
	CHECK_EQUAL(techniques.get(SongTechniques::TOM_GROOVES), 0);

	// Not flams: the other hand plays the eighth notes on the first tom. But the ones in a fast fill, and two of them one after the other, are flams
	{
		const std::vector<std::pair<int, int>> song = notes;
		for (int i=0; i<16; ++i)
		{
			notes.push_back({20*BAR+240*i, SongChart::YELLOW});
			if (i%4==2)
			{
				notes.push_back({20*BAR+240*i, SongChart::RED});
			}
		}
		CHECK_EQUAL(compute().get(SongTechniques::FLAMS), 1);
		for (int i=0; i<4; ++i)
		{
			notes.push_back({24*BAR+120*i, SongChart::YELLOW});
		}
		notes.push_back({24*BAR+120, SongChart::RED});
		CHECK_EQUAL(compute().get(SongTechniques::FLAMS), 2);
		for (int tick : {26*BAR, 26*BAR+240})
		{
			notes.push_back({tick, SongChart::RED});
			notes.push_back({tick, SongChart::YELLOW});
		}
		CHECK_EQUAL(compute().get(SongTechniques::FLAMS), 4);

		// The same rhythm in a shuffle, on two toms
		for (int beat=0; beat<8; ++beat)
		{
			notes.push_back({28*BAR+480*beat, beat%2 ? SongChart::YELLOW : SongChart::BLUE});
			notes.push_back({28*BAR+480*beat+320, SongChart::BLUE});
			if (beat%2)
			{
				notes.push_back({28*BAR+480*beat, SongChart::RED});
			}
		}
		CHECK_EQUAL(compute().get(SongTechniques::FLAMS), 4);
		notes = song;
	}

	// Usual fast parts of the snare: a ruff, then four sixteenth notes. Not two fast hits, nor three sixteenth notes
	for (int tick : {11*BAR, 11*BAR+60, 11*BAR+120, 12*BAR, 12*BAR+120, 12*BAR+240, 12*BAR+360, 13*BAR, 13*BAR+60, 14*BAR, 14*BAR+120, 14*BAR+240})
	{
		notes.push_back({tick, SongChart::RED});
	}
	techniques = compute();
	CHECK_EQUAL(techniques.get(SongTechniques::FAST_SNARE), 3);
	const int fillCount = techniques.get(SongTechniques::FILLS); // The short parts of the snare are also there
	CHECK_EQUAL(fillCount, 4);

	// The same thing in four bars is a groove
	for (int bar=16; bar<20; ++bar)
	{
		for (int i=0; i<16; ++i)
		{
			notes.push_back({bar*BAR+120*i, i%4==0 ? SongChart::YELLOW : SongChart::BLUE});
		}
	}
	techniques = compute();
	CHECK_EQUAL(techniques.get(SongTechniques::TOM_GROOVES), 16);
	CHECK_EQUAL(techniques.get(SongTechniques::FILLS), fillCount);

	const SongTechniques copy = SongTechniques::fromString(techniques.toString());
	for (int i=0; i<SongTechniques::COUNT; ++i)
	{
		CHECK_EQUAL(copy.get(i), techniques.get(i));
		CHECK_EQUAL(SongTechniques::fromKey(SongTechniques::getKey(i)), i);
		CHECK(!SongTechniques::getName(i).isEmpty() && !SongTechniques::getToolTip(i).isEmpty());
	}
	CHECK_EQUAL(SongTechniques::fromString("1 2").get(0), int(SongTechniques::UNKNOWN));
	CHECK_EQUAL(SongTechniques::fromKey("nothing"), -1);
}

TEST(patterns, "techniques of a song: feet and rhythm")
{
	const int BAR = 1920;
	std::vector<std::pair<int, int>> notes;
	for (int i=0; i<16; ++i) // Kick then ride, without the mark of the disco parts, then fast bass drum and ride, then triplets
	{
		notes.push_back({480*i, SongChart::KICK});
		notes.push_back({480*i+240, SongChart::BLUE_CYMBAL});
		notes.push_back({8*BAR+240*i, SongChart::YELLOW_CYMBAL});
		notes.push_back({12*BAR+160*i, SongChart::RED});
	}
	for (int i=0; i<33; ++i)
	{
		notes.push_back({4*BAR+120*i, SongChart::BLUE_CYMBAL});
	}
	for (int i=0; i<4; ++i)
	{
		notes.push_back({4*BAR+480*i, SongChart::KICK});
		notes.push_back({4*BAR+480*i+120, SongChart::KICK});
	}
	std::sort(notes.begin(), notes.end());
	const QTemporaryDir dir;
	const SongTechniques techniques = SongTechniques::compute(createChart(dir, notes));
	CHECK_EQUAL(techniques.get(SongTechniques::DISCO), 0);
	CHECK_EQUAL(techniques.get(SongTechniques::FAST_CYMBALS), 8);
	CHECK_EQUAL(techniques.get(SongTechniques::FAST_KICK), 4);
	CHECK_EQUAL(techniques.get(SongTechniques::TRIPLETS), 5);
	CHECK(!techniques.has(SongTechniques::TRIPLETS)); // Too few to be a shuffle
	CHECK_EQUAL(techniques.getRate(SongTechniques::TRIPLETS, 60), 0.);
	CHECK_EQUAL(techniques.getRate(SongTechniques::FAST_CYMBALS, 120), 4.);
}

TEST(patterns, "techniques of a song: shuffle, off-beat kick, fills with the kick and blast beats")
{
	const int BAR = 1920;
	std::vector<std::pair<int, int>> notes;
	const auto add = [&notes](int tick, int pad) {notes.push_back({tick, pad});};
	for (int beat=0; beat<8; ++beat)
	{
		// Bars 1 and 2, a shuffle: the first and the last note of each triplet on the hi-hat
		add(480*beat, SongChart::YELLOW_CYMBAL);
		add(480*beat+320, SongChart::YELLOW_CYMBAL);
		add(480*beat, SongChart::KICK);

		// Bars 3 and 4: eighth notes, the bass drum on the beat and on the last sixteenth note
		add(2*BAR+480*beat, SongChart::YELLOW_CYMBAL);
		add(2*BAR+480*beat+240, SongChart::YELLOW_CYMBAL);
		add(2*BAR+480*beat, SongChart::KICK);
		add(2*BAR+480*beat+360, SongChart::KICK);
	}
	// Bar 5: the last sixteenth note after another bass drum is a fast kick, not an off-beat one
	add(4*BAR, SongChart::YELLOW_CYMBAL);
	add(4*BAR+240, SongChart::KICK);
	add(4*BAR+360, SongChart::KICK);

	// Bar 6, a fill with the bass drum between the hands, twice. Bar 8: a fill with the bass drum under the first tom only
	const int kickFill[] = {SongChart::RED, SongChart::RED, SongChart::KICK, SongChart::YELLOW, SongChart::YELLOW, SongChart::KICK, SongChart::BLUE, SongChart::BLUE};
	for (int i=0; i<8; ++i)
	{
		add(5*BAR+120*i, kickFill[i]);
		add(7*BAR+120*i, SongChart::YELLOW);
	}
	add(7*BAR, SongChart::KICK);

	// Bars 10 and 11, a blast beat: the snare, the bass drum and the ride on all the sixteenth notes, 8 times in a second
	for (int i=0; i<16; ++i)
	{
		add(9*BAR+120*i, SongChart::KICK);
		add(9*BAR+120*i, SongChart::RED);
		add(9*BAR+120*i, SongChart::BLUE_CYMBAL);

		// Bars 13 and 14: as fast, but the bass drum is only on the beats
		add(12*BAR+120*i, SongChart::RED);
		if (i%4==0)
		{
			add(12*BAR+120*i, SongChart::KICK);
		}
	}
	std::sort(notes.begin(), notes.end());
	const QTemporaryDir dir;
	const SongTechniques techniques = SongTechniques::compute(createChart(dir, notes));
	CHECK_EQUAL(techniques.get(SongTechniques::SHUFFLE), 8);
	CHECK(techniques.has(SongTechniques::SHUFFLE));
	CHECK_EQUAL(techniques.get(SongTechniques::TRIPLETS), 8);
	CHECK_EQUAL(techniques.get(SongTechniques::OFFBEAT_KICK), 9); // With the second bass drum of the fill
	CHECK(techniques.has(SongTechniques::OFFBEAT_KICK));
	CHECK_EQUAL(techniques.get(SongTechniques::FILLS), 3);
	CHECK_EQUAL(techniques.get(SongTechniques::KICK_FILLS), 1);
	CHECK_EQUAL(techniques.get(SongTechniques::BLAST_BEATS), 4);
	CHECK(techniques.has(SongTechniques::BLAST_BEATS));
	CHECK_EQUAL(techniques.get(SongTechniques::OTHER_ROLLS), 0);
	CHECK_EQUAL(techniques.get(SongTechniques::TWO_PAD_ROLLS), 0);
	CHECK(techniques.getTexts().contains("blast beats: 4 beats") && techniques.getTexts().contains("fills with the kick: 1") && techniques.getTexts().contains("shuffle: 8 beats"));

	// The snare and the bass drum together 5 times in a second, as the eighth notes of a build-up at 150 bpm, are not a blast beat. A little more than 6 times are one
	for (int gap : {192, 150})
	{
		std::vector<std::pair<int, int>> buildUp;
		for (int i=0; i<16; ++i)
		{
			buildUp.push_back({gap*i, SongChart::KICK});
			buildUp.push_back({gap*i, SongChart::RED});
		}
		const QTemporaryDir buildUpDir;
		CHECK_EQUAL(SongTechniques::compute(createChart(buildUpDir, buildUp)).has(SongTechniques::BLAST_BEATS), gap==150);
	}

	// The names of the database and of the assistants
	for (int i=0; i<SongTechniques::COUNT; ++i)
	{
		CHECK(!SongTechniques::getKey(i).isEmpty() && !SongTechniques::getName(i).isEmpty() && !SongTechniques::getToolTip(i).isEmpty());
		CHECK_EQUAL(SongTechniques::fromKey(SongTechniques::getKey(i)), i);
	}
	CHECK_EQUAL(SongTechniques::getKey(SongTechniques::BLAST_BEATS).toStdString(), std::string("blast_beats"));
	CHECK_EQUAL(SongTechniques::getGroup(SongTechniques::BLAST_BEATS), int(SongTechniques::HANDS));
	CHECK_EQUAL(SongTechniques::getGroup(SongTechniques::OFFBEAT_KICK), int(SongTechniques::FEET));
	CHECK_EQUAL(SongTechniques::getGroup(SongTechniques::SHUFFLE), int(SongTechniques::RHYTHM));
	CHECK(SongTechniques::fromString(techniques.toString()).get(SongTechniques::BLAST_BEATS)==4);
	CHECK(SongTechniques::fromString("1 2 3 4 5 6 7 8 9 10 11 12 13 14 15").get(SongTechniques::FILLS)==SongTechniques::UNKNOWN); // Kept by an older version
}

TEST(patterns, "techniques of a song: marks of a midi file")
{
	std::vector<std::pair<int, QByteArray>> events;
	const auto add = [&events](int tick, int pitch, int length, int velocity=100)
	{
		const char on[] = {char(0x90), char(pitch), char(velocity)};
		const char off[] = {char(0x80), char(pitch), 0};
		events.push_back({tick, QByteArray(on, 3)});
		events.push_back({tick+length, QByteArray(off, 3)});
	};
	events.push_back({0, QByteArray("\xFF\x01\x16", 3)+"ENABLE_CHART_DYNAMICS "});
	for (int beat=0; beat<16; ++beat)
	{
		add(480*beat, 98, 60);		// Yellow cymbal, played with the right hand
		add(480*beat, 31, 60);
		add(480*beat+240, 96, 60);
	}
	add(480*2-10, 25, 100);			// Open: the third stroke, then the sixth and the seventh ones
	add(480*5, 25, 700);
	add(480*4+360, 95, 60);			// Second pedal
	add(480*8, 126, 480);			// Lane of the snare
	for (int i=0; i<8; ++i)
	{
		add(480*8+60*i, 97, 30, i==0 ? 127 : i==1 ? 1 : 100);
	}
	add(480*12, 103, 480);
	add(480*16, 126, 480);			// Lane of a cymbal
	add(480*20, 127, 480);			// Lane of two pads: the snare and a cymbal
	for (int i=0; i<8; ++i)
	{
		add(480*16+60*i, 100, 30);
		add(480*20+60*i, i%2==0 ? 97 : 99, 30);
	}
	events.push_back({480*13, QByteArray("\xFF\x01\x0F", 3)+"[mix 3 drums0d]"});
	events.push_back({480*14, QByteArray("\xFF\x01\x15", 3)+"[mix 3 drums0dnoflip]"});
	events.push_back({480*15, QByteArray("\xFF\x01\x0E", 3)+"[mix 3 drums0]"});
	const QTemporaryDir dir;
	QFile file(dir.filePath("notes.mid"));
	CHECK(file.open(QIODevice::WriteOnly));
	file.write(createMidi(events));
	file.close();
	SongChart chart;
	CHECK(SongChart::read(dir.path(), chart));
	const SongTechniques techniques = SongTechniques::compute(chart);
	CHECK_EQUAL(techniques.get(SongTechniques::HI_HAT_OPENINGS), 2);
	CHECK_EQUAL(techniques.get(SongTechniques::DOUBLE_PEDAL), 1);
	CHECK_EQUAL(techniques.get(SongTechniques::SNARE_ROLLS), 1);
	CHECK_EQUAL(techniques.get(SongTechniques::OTHER_ROLLS), 1);
	CHECK_EQUAL(techniques.get(SongTechniques::TWO_PAD_ROLLS), 1);
	CHECK_EQUAL(techniques.get(SongTechniques::FAST_SNARE), 0); // The extra hits are free in the lane
	CHECK_EQUAL(techniques.get(SongTechniques::BLAST_BEATS), 0);
	CHECK_EQUAL(techniques.get(SongTechniques::DYNAMICS), 2);
	CHECK_EQUAL(techniques.get(SongTechniques::SOLOS), 1);
	CHECK_EQUAL(techniques.get(SongTechniques::DISCO), 2);
}

TEST(patterns, "what is missed in each pattern")
{
	// Bars 1 to 4: hi-hat in eighth notes, bass drum on the last sixteenth of each beat. Bar 5: a fill
	std::vector<std::pair<int, int>> notes;
	std::vector<std::pair<int, int>> missed;
	for (int beat=0; beat<16; ++beat)
	{
		notes.push_back({480*beat, SongChart::YELLOW_CYMBAL});
		notes.push_back({480*beat+240, SongChart::YELLOW_CYMBAL});
		notes.push_back({480*beat+360, SongChart::KICK});
		if (beat%4==1)
		{
			missed.push_back(notes.back());
		}
	}
	for (int i=0; i<16; ++i)
	{
		notes.push_back({7680+120*i, i<8 ? SongChart::RED : SongChart::YELLOW});
	}
	missed.push_back({7680+120*9, SongChart::YELLOW});
	missed.push_back({7680+120*4, SongChart::RED});
	const QTemporaryDir dir;
	const SongChart& chart = createChart(dir, notes);
	const SongChart::Track& track = chart.getTrack(SongChart::PRO, SongChart::EXPERT);
	SongPlay play = createPlay(track, missed);
	play.extraHits.push_back({(7680+120*9)/960., SongChart::BLUE, 1});			// Another tom at the same moment
	play.extraHits.push_back({(7680+120*4)/960.+0.09, SongChart::RED, 1});		// Too late
	play.extraHits.push_back({(480+360)/960.+0.01, SongChart::RED, 1});			// Not instead of the foot
	const SongBeats& beats = SongBeats::compute(chart, SongChart::PRO, track, play, 1);

	const SongBeats::Row* pGroove = findRow(beats, "0.5 24.5 36.0");
	CHECK(pGroove);
	CHECK_EQUAL(pGroove->count, 16);
	CHECK_EQUAL(pGroove->noteCount, 48);
	CHECK_EQUAL(pGroove->missedCount, 4);
	CHECK_EQUAL(pGroove->squares, 4);
	CHECK(pGroove->missedNotes==std::vector<int>({0, 0, 4}));
	CHECK_EQUAL(pGroove->wrongPadCount, 0);
	CHECK_EQUAL(pGroove->speed, int(SongBeats::VERY_FAST)); // 0.125 s
	CHECK_EQUAL(pGroove->changeCount, 1);
	CHECK(std::abs(pGroove->tempo-120)<0.01);
	const SongBeats::Row* pTom = findRow(beats, "0.2 12.2 24.2 36.2");
	CHECK(pTom);
	CHECK_EQUAL(pTom->count, 2);
	CHECK_EQUAL(pTom->missedCount, 1);
	CHECK_EQUAL(pTom->wrongPadCount, 1);
	CHECK_EQUAL(pTom->changeCount, 1);
	CHECK_EQUAL(pTom->changeMissedCount, 1);
	CHECK_EQUAL(pTom->bar, 4);
	const SongBeats::Row* pSnare = findRow(beats, "0.1 12.1 24.1 36.1");
	CHECK(pSnare);
	CHECK_EQUAL(pSnare->offTimeCount, 1);
	CHECK_EQUAL(int(beats.confusions.size()), 1);
	CHECK_EQUAL(beats.confusions[0].expected, int(SongChart::YELLOW));
	CHECK_EQUAL(beats.confusions[0].played, int(SongChart::BLUE));

	// Slower song: the same beats are easier
	CHECK_EQUAL(findRow(SongBeats::compute(chart, SongChart::PRO, track, play, 0.5), "0.5 24.5 36.0")->speed, int(SongBeats::MEDIUM));

	// With four lanes, the cymbals are known by the notes of Pro Drums
	const SongChart::Track& lanes = chart.getTrack(SongChart::FOUR_LANES, SongChart::EXPERT);
	CHECK(findRow(SongBeats::compute(chart, SongChart::FOUR_LANES, lanes, createPlay(lanes, {}), 1), "0.5 24.5 36.0"));
	CHECK(SongBeats::compute(chart, SongChart::FIVE_LANES, lanes, createPlay(lanes, {}), 1).rows.empty());
}

TEST(history, "all the songs played, with their beats")
{
	const QTemporaryDir dir;
	const QString edition = dir.filePath("yarg/release");
	const QString database = dir.filePath("app/songs.db");
	Scores scores(edition, true);
	setSongFolder(edition, dir.filePath("songs"));
	copySong(SONGS+"/four lanes", dir.filePath("songs/pack/Four - Band"));
	copySong(SONGS+"/chart", dir.filePath("songs/other name"));
	const QDateTime date(QDate(2026, 5, 2), QTime(20, 0));
	const auto getPlayer = [](const QString& path, int instrument, int difficulty, const char* szPercent)
	{
		YargReplay replay;
		CHECK(YargReplay::read(path, replay));
		const auto it = std::find_if(replay.players.begin(), replay.players.end(), [instrument](const YargReplay::Player& player) {return player.instrument==instrument;});
		CHECK(it!=replay.players.end());
		CHECK_EQUAL(it->difficulty, difficulty);
		return QString("%1, %2, %3, 4, %4, %5, 0, 0, %6").arg(instrument).arg(difficulty).arg(it->score).arg(it->rightCount).arg(it->noteCount-it->rightCount).arg(szPercent);
	};
	const QString pro = SONGS+"/four lanes/prodrums-expert-0.replay";
	const QString lanes = SONGS+"/chart/fourlanedrums-expert-2.replay";
	scores.addSong(date, "Four", SONGS+"/four lanes", pro, getPlayer(pro, 21, 4, "0.9"));
	scores.addSong(date.addSecs(600), "Chart", SONGS+"/chart", lanes, getPlayer(lanes, 20, 4, "0.8"));
	scores.addSong(date.addSecs(1200), "Four", SONGS+"/four lanes", "", "21, 4, 777, 4, 95, 5, 0, 0, 0.95");
	scores.add(date.addSecs(1800), "Old", {"21, 4, 1000, 5, 100, 0, 1, 0, 1", "0, 4, 1000, 5, 100, 0, 1, 0, 1"});
	scores.add(date.addSecs(2400), "Guitar", {"0, 4, 1000, 5, 100, 0, 1, 0, 1"});

	int stepCount = 0;
	const auto progress = [&stepCount](const QString& text) {CHECK(!text.isEmpty()); ++stepCount; return true;};
	SongHistory::Data data = SongHistory::read(database, {dir.filePath("yarg"), edition}, progress);
	CHECK(stepCount>0);
	CHECK_EQUAL(int(data.plays.size()), 4);
	CHECK_EQUAL(int(data.songs.size()), 3);
	CHECK_EQUAL(data.plays[0].result.song.toStdString(), std::string("Four - Band"));
	CHECK(data.plays[0].bRead);
	CHECK(!data.plays[0].beats.rows.empty());
	CHECK(data.plays[1].bRead);
	CHECK(!data.plays[2].bRead); // The replay was replaced by nothing: "Four" has the same name, but not the same score
	CHECK(!data.plays[2].problem.isEmpty());
	CHECK_EQUAL(data.plays[0].songId.toStdString(), data.plays[2].songId.toStdString());
	CHECK(!data.plays[3].bRead);
	const SongHistory::Song* pSong = data.find(data.plays[1].songId);
	CHECK(pSong);
	CHECK(pSong->path.endsWith("songs/other name"));
	CHECK(pSong->tempo>0);
	CHECK(pSong->length>0);
	CHECK_EQUAL(pSong->title.toStdString(), std::string("Chart"));
	CHECK(data.find(data.plays[3].songId)->path.isEmpty());

	// The same numbers as in the report
	const SongReport& report = SongReport::create(data.plays[0].result, data.find(data.plays[0].songId)->path);
	CHECK(report.bDetailed);
	int noteCount = 0;
	int missedCount = 0;
	for (const SongBeats::Row& row : data.plays[0].beats.rows)
	{
		noteCount += row.noteCount;
		missedCount += row.missedCount;
	}
	CHECK_EQUAL(missedCount, data.plays[0].result.noteCount-data.plays[0].result.rightCount);
	CHECK(noteCount>=data.plays[0].result.noteCount);

	// A play which was not counted as YARG with the rules of an older version is read again, not with the ones of now
	const auto writeProblem = [&database, &data](const char* szVersion)
	{
		sqlite3* pDatabase = nullptr;
		CHECK_EQUAL(sqlite3_open(database.toUtf8().constData(), &pDatabase), SQLITE_OK);
		const QString& query = QString("UPDATE plays SET problem='a rule is not known', beats='', version=%1 WHERE key='%2'").arg(szVersion, data.plays[0].result.getKey());
		CHECK_EQUAL(sqlite3_exec(pDatabase, query.toUtf8().constData(), nullptr, nullptr, nullptr), SQLITE_OK);
		CHECK_EQUAL(sqlite3_changes(pDatabase), 1);
		sqlite3_close(pDatabase);
	};
	writeProblem("(SELECT MAX(version) FROM plays)"); // The one of the problem of another play
	CHECK(!SongHistory::read(database, {edition}).plays[0].bRead);
	writeProblem("1");
	CHECK(SongHistory::read(database, {edition}).plays[0].bRead);

	// Nothing is read again, even without the replays
	QDir(edition+"/scores/replays").removeRecursively();
	const SongHistory::Data& again = SongHistory::read(database, {edition});
	CHECK_EQUAL(int(again.plays.size()), 4);
	CHECK(again.plays[0].bRead);
	CHECK_EQUAL(again.plays[0].beats.rows.size(), data.plays[0].beats.rows.size());
	for (size_t i=0; i<again.plays[0].beats.rows.size(); ++i)
	{
		const SongBeats::Row& a = again.plays[0].beats.rows[i];
		const SongBeats::Row& b = data.plays[0].beats.rows[i];
		CHECK(a.pattern==b.pattern && a.speed==b.speed && a.count==b.count && a.noteCount==b.noteCount && a.missedCount==b.missedCount && a.squares==b.squares && a.missedNotes==b.missedNotes);
		CHECK(a.wrongPadCount==b.wrongPadCount && a.offTimeCount==b.offTimeCount && a.changeCount==b.changeCount && a.changeMissedCount==b.changeMissedCount && a.bar==b.bar && std::abs(a.tempo-b.tempo)<0.1);
	}
	CHECK_EQUAL(again.find(data.plays[1].songId)->path.toStdString(), pSong->path.toStdString());

	// A song which was moved is found again
	CHECK(QDir().rename(dir.filePath("songs/other name"), dir.filePath("songs/moved")));
	CHECK(SongHistory::read(database, {edition}).find(data.plays[1].songId)->path.endsWith("songs/moved"));

	// Songs which were never played are also there, and nothing is read twice
	copySong(SONGS+"/chart", dir.filePath("songs/copy"));
	{
		const QDir newSong(dir.filePath("songs/new"));
		CHECK(newSong.mkpath("."));
		QFile chart(newSong.filePath("notes.chart"));
		CHECK(chart.open(QIODevice::WriteOnly));
		chart.write("[Song]\n{\n  Resolution = 480\n}\n[SyncTrack]\n{\n  0 = TS 4\n  0 = B 120000\n}\n[Events]\n{\n}\n[ExpertDrums]\n{\n  1920 = N 0 0\n  2400 = N 1 0\n  2880 = N 0 0\n}\n");
		QFile ini(newSong.filePath("song.ini"));
		CHECK(ini.open(QIODevice::WriteOnly));
		ini.write("[song]\nname = Never\nartist = Someone\ngenre = Rock\ndiff_drums = 2\n");
		CHECK(QDir().mkpath(dir.filePath("songs/empty")));
		QFile text(dir.filePath("songs/empty/package"));
		CHECK(text.open(QIODevice::WriteOnly) && text.write("not a package")>0);
		QFile useless(dir.filePath("songs/empty/guitar.opus.reapeaks"));
		CHECK(useless.open(QIODevice::WriteOnly) && useless.write("not a package")>0);
	}
	const auto countFiles = [&database]()
	{
		sqlite3* pDatabase = nullptr;
		CHECK_EQUAL(sqlite3_open(database.toUtf8().constData(), &pDatabase), SQLITE_OK);
		int count = 0;
		sqlite3_exec(pDatabase, "SELECT 1 FROM library_files WHERE path LIKE '%/empty/%'", [](void* pCount, int, char**, char**) {++*static_cast<int*>(pCount); return 0;}, &count, nullptr);
		sqlite3_close(pDatabase);
		return count;
	};
	const auto findNew = [](const SongHistory::Data& songs)
	{
		const auto it = std::find_if(songs.songs.begin(), songs.songs.end(), [](const std::pair<const QString, SongHistory::Song>& song) {return song.second.title=="Never";});
		return it!=songs.songs.end() ? &it->second : nullptr;
	};
	QStringList steps;
	const auto watch = [&steps](const QString& text) {steps << text; return true;};
	CHECK(!findNew(SongHistory::read(database, {edition}, watch, false))); // The folders are not read again each time
	CHECK(steps.isEmpty());
	const SongHistory::Data& library = SongHistory::read(database, {edition}, watch);
	CHECK(steps.join(' ').contains("Reading your songs"));
	CHECK_EQUAL(int(library.songs.size()), 4); // The copy is the same song
	CHECK_EQUAL(countFiles(), 1); // The peaks of Reaper are not looked at
	CHECK_EQUAL(int(library.plays.size()), 4);
	const SongHistory::Song* pNew = findNew(library);
	CHECK(pNew);
	CHECK_EQUAL(pNew->getName().toStdString(), std::string("Never - Someone"));
	CHECK_EQUAL(pNew->style.toStdString(), std::string("Rock"));
	CHECK_EQUAL(pNew->drums, 2);
	CHECK_EQUAL(pNew->beats.getNoteCount(), 3);
	CHECK_EQUAL(qRound(pNew->tempo), 120);
	CHECK_EQUAL(library.missing.size(), 0); // "Old" has no checksum
	steps.clear();
	const SongHistory::Data& known = SongHistory::read(database, {edition}, watch);
	CHECK(!steps.join(' ').contains("Reading your songs"));
	CHECK_EQUAL(findNew(known)->beats.rows.size(), pNew->beats.rows.size());
	CHECK_EQUAL(findNew(known)->beats.rows[0].pattern.toStdString(), pNew->beats.rows[0].pattern.toStdString());

	// A disk which is not connected: nothing is forgotten. A song which is really deleted is
	CHECK(QDir().rename(dir.filePath("songs"), dir.filePath("away")));
	const SongHistory::Data& away = SongHistory::read(database, {edition});
	CHECK(!findNew(away));
	CHECK_EQUAL(int(away.missing.size()), 2);
	CHECK(QDir().rename(dir.filePath("away"), dir.filePath("songs")));
	steps.clear();
	CHECK(findNew(SongHistory::read(database, {edition}, watch, false)));
	CHECK(!steps.join(' ').contains("Reading your songs"));
	CHECK(QDir(dir.filePath("songs/new")).removeRecursively());
	CHECK(!findNew(SongHistory::read(database, {edition})));

	// Stopped, or without YARG
	CHECK_EQUAL(int(SongHistory::read(dir.filePath("app/other.db"), {edition}, [](const QString&) {return false;}).plays.size()), 4);
	CHECK(SongHistory::read(database, {dir.filePath("nothing")}).plays.empty());
}

TEST(history, "one name for each style, and songs without drums")
{
	const QTemporaryDir dir;
	const QString edition = dir.filePath("yarg/release");
	const Scores scores(edition, true);
	setSongFolder(edition, dir.filePath("songs"));
	const QStringList styles = {"Pop Rock", "Pop-Rock", "Pop/Rock", "Pop Rock", "Metal", "Nu Metal", "nu-metal", "Nu Metal", "???"};
	for (int i=0; i<styles.size(); ++i)
	{
		const QDir song(dir.filePath(QString("songs/%1").arg(i)));
		CHECK(song.mkpath("."));
		QFile chart(song.filePath("notes.chart"));
		CHECK(chart.open(QIODevice::WriteOnly));
		const QString track = styles[i]=="Metal" ? "ExpertSingle" : "ExpertDrums";
		chart.write(QString("[Song]\n{\n  Resolution = 480\n}\n[SyncTrack]\n{\n  0 = TS 4\n  0 = B 120000\n}\n[%1]\n{\n  1920 = N 1 0\n  %2 = N 0 0\n}\n").arg(track).arg(2400+480*i).toUtf8());
		QFile ini(song.filePath("song.ini"));
		CHECK(ini.open(QIODevice::WriteOnly));
		ini.write(QString("[song]\nname = Song %1\nartist = Someone\ngenre = %2\ndiff_drums = 2\n").arg(QString::number(i), styles[i]).toUtf8());
	}
	const SongHistory::Data& data = SongHistory::read(dir.filePath("songs.db"), {edition});
	CHECK_EQUAL(int(data.songs.size()), int(styles.size()));
	std::map<std::string, int> counts;
	for (const auto& song : data.songs)
	{
		++counts[song.second.style.toStdString()];
		CHECK_EQUAL(song.second.hasNotes(), song.second.style!="Metal");
	}
	const std::map<std::string, int> expected = {{"Pop Rock", 4}, {"Metal", 1}, {"Nu Metal", 3}, {"???", 1}};
	CHECK(counts==expected);
}

TEST(history, "songs with a track for the Elite Drums")
{
	const QTemporaryDir dir;
	const QString edition = dir.filePath("yarg/release");
	const Scores scores(edition, true);
	setSongFolder(edition, dir.filePath("songs"));
	for (int i=0; i<3; ++i)
	{
		// The usual track only, the two tracks, then the Elite Drums only
		const QDir song(dir.filePath(QString("songs/%1").arg(i)));
		CHECK(song.mkpath("."));
		MidiEvents drums;
		addMidiNote(drums, 480*(i+1), 96);
		QFile notes(song.filePath("notes.mid"));
		CHECK(notes.open(QIODevice::WriteOnly));
		notes.write(createMidi(drums, i>0 ? createEliteEvents() : MidiEvents(), i<2));
		QFile ini(song.filePath("song.ini"));
		CHECK(ini.open(QIODevice::WriteOnly));
		ini.write(QString("[song]\nname = Song %1\nartist = Someone\ndiff_drums = 2\n").arg(i).toUtf8());
	}
	const auto check = [&]()
	{
		const SongHistory::Data& data = SongHistory::read(dir.filePath("songs.db"), {edition});
		CHECK_EQUAL(int(data.songs.size()), 3);
		for (const auto& song : data.songs)
		{
			const bool bElite = song.second.title!="Song 0";
			CHECK_EQUAL(song.second.eliteNotes>0, bElite);
			CHECK(song.second.hasNotes());
			CHECK_EQUAL(song.second.techniques.get(SongTechniques::FLAMS), bElite ? 1 : 0);
			CHECK_EQUAL(song.second.beats.rows.empty(), false);
		}
	};
	check();
	check(); // From the database
}

TEST(history, "nothing is forgotten when a file can not be read")
{
	const QTemporaryDir dir;
	const QString yarg = dir.filePath("yarg");
	const QString edition = yarg+"/release";
	const QString database = dir.filePath("songs.db");
	const QString pro = SONGS+"/four lanes/prodrums-expert-0.replay";
	Scores scores(edition, true);
	YargReplay replay;
	CHECK(YargReplay::read(pro, replay));
	const YargReplay::Player& player = replay.players[0];
	scores.addSong(QDateTime(QDate(2026, 5, 2), QTime(20, 0)), "Four", SONGS+"/four lanes", pro, QString("%1, %2, %3, 4, %4, %5, 0, 0, 0.9").arg(player.instrument).arg(player.difficulty).arg(player.score).arg(player.rightCount).arg(player.noteCount-player.rightCount));
	setSongFolder(edition, dir.filePath("songs"));
	copySong(SONGS+"/four lanes", dir.filePath("songs/four"));
	copySong(SONGS+"/chart", dir.filePath("songs/chart"));
	const QString replayPath = edition+"/scores/replays/Four.replay";
	const QString notesPath = SongChart::findNotes(dir.filePath("songs/chart"));
	{
		// The first time, a song and a replay are used by another program
		const Lock lock(replayPath);
		const Lock lockSong(notesPath);
		const SongHistory::Data& data = SongHistory::read(database, {yarg});
		CHECK_EQUAL(int(data.songs.size()), 1);
		CHECK(!data.plays[0].bRead);
	}
	QStringList steps;
	const auto watch = [&steps](const QString& text) {steps << text; return true;};
	const auto read = [&]() {steps.clear(); return SongHistory::read(database, {yarg}, watch);};
	SongHistory::Data data = read();
	CHECK_EQUAL(int(data.songs.size()), 2);
	CHECK(data.plays[0].bRead);

	// The settings of YARG are not complete, or not there
	QFile settings(edition+"/settings.json");
	CHECK(settings.open(QIODevice::ReadOnly));
	const QByteArray text = settings.readAll();
	settings.close();
	for (const QByteArray& part : {QByteArray(), text.left(text.size()/2)})
	{
		CHECK(settings.open(QIODevice::WriteOnly) && settings.write(part)==part.size());
		settings.close();
		CHECK_EQUAL(int(read().songs.size()), 2);
	}
	CHECK(settings.remove());
	CHECK_EQUAL(int(read().songs.size()), 2);
	CHECK(QDir().rename(yarg, dir.filePath("away"))); // The shared folder of another computer
	CHECK_EQUAL(int(read().songs.size()), 2);
	CHECK(QDir().rename(dir.filePath("away"), yarg));
	setSongFolder(edition, dir.filePath("songs"));
	CHECK_EQUAL(int(read().songs.size()), 2);
	CHECK(!steps.join(' ').contains("Reading your songs"));

	// A deleted song is forgotten, even if another edition can not be read. A folder which is removed from YARG also is
	Scores other(yarg+"/nightly");
	CHECK(QDir(dir.filePath("songs/chart")).removeRecursively());
	CHECK_EQUAL(int(read().songs.size()), 1);
	CHECK(QDir().mkpath(dir.filePath("empty")));
	setSongFolder(edition, dir.filePath("empty"));
	CHECK(!read().find(data.plays[0].songId)->path.isEmpty());
	setSongFolder(yarg+"/nightly", dir.filePath("empty"));
	CHECK(read().find(data.plays[0].songId)->path.isEmpty());
}

TEST(history, "a song in one file is one of the songs of the folders")
{
	const QTemporaryDir dir;
	const QString yarg = dir.filePath("yarg");
	const QString edition = yarg+"/release";
	const QString database = dir.filePath("songs.db");
	Scores scores(edition, true);
	setSongFolder(edition, dir.filePath("songs"));
	CHECK(QDir().mkpath(dir.filePath("songs/pack")));
	QFile notes(SONGS+"/four lanes/notes.mid");
	CHECK(notes.open(QIODevice::ReadOnly));
	const QString path = dir.filePath("songs/pack/Nobody - One file.sng");
	CHECK(SngWriter::save(path, {{"name", "One file"}, {"artist", "Nobody"}, {"genre", "Rock"}, {"pro_drums", "True"}}, {{"notes.mid", notes.readAll()}, {"song.opus", QByteArray(1000, 's')}}));
	CHECK(SngWriter::save(dir.filePath("songs/pack/Empty.sng"), {{"name", "Empty"}}, {}));
	QFile other(dir.filePath("songs/pack/Text.sng"));
	CHECK(other.open(QIODevice::WriteOnly) && other.write("Not a song")>0);
	other.close();

	QStringList steps;
	const auto watch = [&steps](const QString& text) {steps << text; return true;};
	SongHistory::Data data = SongHistory::read(database, {yarg}, watch);
	CHECK_EQUAL(int(data.songs.size()), 1);
	const QString id = QString::fromLatin1(SongChart::computeChecksum(SONGS+"/four lanes").toHex());
	const SongHistory::Song* pSong = data.find(id);
	CHECK(pSong!=nullptr);
	if (pSong)
	{
		CHECK_EQUAL(pSong->path.toStdString(), path.toStdString());
		CHECK_EQUAL(pSong->title.toStdString(), std::string("One file"));
		CHECK_EQUAL(pSong->artist.toStdString(), std::string("Nobody"));
		CHECK(pSong->hasNotes() && pSong->tempo>0 && pSong->length>0);
	}

	// Read once, found again by its id, forgotten when it is deleted
	steps.clear();
	CHECK_EQUAL(int(SongHistory::read(database, {yarg}, watch).songs.size()), 1);
	CHECK(!steps.join(' ').contains("One file"));
	SongHistory history;
	CHECK(history.open(database).isEmpty());
	CHECK_EQUAL(history.findPath(id).toStdString(), path.toStdString());
	CHECK(QFile::remove(path));
	CHECK(SongHistory::read(database, {yarg}, watch).songs.empty());
}

TEST(history, "the first version of the file is still read")
{
	const QTemporaryDir dir;
	const QString database = dir.filePath("songs.db");
	sqlite3* pDatabase = nullptr;
	CHECK_EQUAL(sqlite3_open(database.toUtf8().constData(), &pDatabase), SQLITE_OK);
	CHECK_EQUAL(sqlite3_exec(pDatabase, "CREATE TABLE songs (id TEXT PRIMARY KEY); CREATE TABLE files (path TEXT PRIMARY KEY);"
		"CREATE TABLE plays (key TEXT PRIMARY KEY, version INTEGER NOT NULL, problem TEXT NOT NULL, song_path TEXT NOT NULL, beats TEXT NOT NULL);"
		"CREATE TABLE kits (play TEXT PRIMARY KEY, kit TEXT NOT NULL);"
		"CREATE TABLE setlists (id TEXT PRIMARY KEY, position INTEGER NOT NULL, content TEXT NOT NULL);"
		"CREATE TABLE practices (family TEXT PRIMARY KEY, content TEXT NOT NULL);"
		"INSERT INTO setlists VALUES ('a', 0, '{\"name\": \"Mine\"}'); PRAGMA user_version=1;", nullptr, nullptr, nullptr), SQLITE_OK);
	sqlite3_close(pDatabase);
	SongHistory history;
	CHECK(history.open(database).isEmpty());
	CHECK_EQUAL(int(history.getSetlists().size()), 1);
	CHECK_EQUAL(history.getSetlists()[0].name.toStdString(), std::string("Mine"));
	CHECK(SongHistory::read(database, {}).songs.empty());
}

TEST(history, "setlists, drum kits and practiced patterns are kept")
{
	const QTemporaryDir dir;
	const QString edition = dir.filePath("yarg");
	const QString database = dir.filePath("songs.db");
	Scores scores(edition);
	scores.add(QDateTime(QDate(2026, 5, 2), QTime(20, 0)), "One", {"21, 4, 1000, 5, 90, 10, 1, 0, 0.9"});
	scores.add(QDateTime(QDate(2026, 5, 2), QTime(20, 5)), "Two", {"21, 4, 1000, 5, 80, 20, 1, 0, 0.8"});
	QString id;
	{
		SongHistory history;
		CHECK(history.open(database).isEmpty());
		int changeCount = 0;
		QObject::connect(&history, &SongHistory::signalChanged, [&changeCount]() {++changeCount;});
		history.refresh({edition});
		CHECK(history.isReading());
		CHECK(waitFor([&]() {return history.isRead();}));
		CHECK_EQUAL(changeCount, 1);
		CHECK_EQUAL(int(history.getData().plays.size()), 2);

		SongHistory::Setlist setlist;
		setlist.id = id = SongHistory::createSetlistId();
		setlist.name = "Tonight";
		setlist.technique = SongTechniques::FLAMS;
		for (const SongHistory::Play& play : history.getData().plays)
		{
			setlist.items.push_back({play.songId, play.result.checksum, play.result.title, play.result.artist, 100, -1});
		}
		history.setSetlist(setlist);
		const SongResult result = history.getData().plays[1].result;
		CHECK(history.onResult(result).isEmpty()); // Not started
		CHECK_EQUAL(setlist.getNext(), 0);
		setlist.bStarted = true;
		history.setSetlist(setlist);
		CHECK_EQUAL(history.onResult(result).toStdString(), id.toStdString());
		CHECK_EQUAL(history.findSetlist(id)->getNext(), 0);
		CHECK_EQUAL(int(history.findSetlist(id)->items[1].percent), 80);
		CHECK(history.findSetlist(id)->bStarted);
		SongHistory::Practice practice;
		practice.family = "0.0";
		practice.pattern = "0.0";
		practice.date = QDate(2026, 5, 3);
		practice.rate = 0.25;
		practice.exercises = QStringList{"a", "b"};
		practice.scores = {{"1. Alone", "\\score {}\n", 90, 4}};
		history.setPractice(practice);
		history.setKit(result, "Big kit");
	}
	SongHistory history;
	CHECK(history.open(database).isEmpty());
	CHECK_EQUAL(int(history.getSetlists().size()), 1);
	const SongHistory::Setlist setlist = history.getSetlists()[0];
	CHECK_EQUAL(setlist.technique, int(SongTechniques::FLAMS));
	CHECK_EQUAL(setlist.name.toStdString(), std::string("Tonight"));
	CHECK_EQUAL(int(setlist.items.size()), 2);
	CHECK_EQUAL(int(setlist.items[0].percent), -1);
	CHECK_EQUAL(int(setlist.items[1].percent), 80);
	CHECK_EQUAL(setlist.getLength(), 200.);
	CHECK_EQUAL(int(history.getPractices().size()), 1);
	CHECK_EQUAL(history.getPractices()[0].exercises.join(',').toStdString(), std::string("a,b"));
	CHECK_EQUAL(int(history.getPractices()[0].scores.size()), 1);
	const SongPassage::Exercise exercise = history.getPractices()[0].scores[0];
	CHECK(exercise.name=="1. Alone" && exercise.text=="\\score {}\n" && exercise.tempo==90 && exercise.repeatCount==4);
	history.refresh({edition});
	CHECK(waitFor([&]() {return history.isRead();}));
	CHECK_EQUAL(history.getKits().join(',').toStdString(), std::string("Big kit"));
	CHECK(history.getData().plays[0].kit.isEmpty());
	history.onResult(history.getData().plays[0].result);
	CHECK(!history.findSetlist(id)->bStarted); // Finished
	history.removeSetlist(id);
	CHECK(history.getSetlists().empty());
}

/// Expected from the engine of YARG, asked with the same tracks
TEST(history, "the phrases of a midi file shared with another instrument are the ones of YARG")
{
	typedef std::vector<std::pair<int, int>> Phrases; // First and last tick
	const Phrases drumPhrases{{1920, 3840}, {5760, 7680}, {9600, 11520}};
	const auto read = [&drumPhrases](const std::vector<std::pair<QByteArray, Phrases>>& tracks, int pitch=116)
	{
		MidiEvents drums;
		for (int beat=0; beat<32; ++beat)
		{
			addMidiNote(drums, 480*beat, 97);
		}
		for (const auto& phrase : drumPhrases)
		{
			addMidiNote(drums, phrase.first, 116, phrase.second-phrase.first);
		}
		QByteArray data = createMidi(drums);
		for (const auto& track : tracks)
		{
			MidiEvents events;
			for (const auto& phrase : track.second)
			{
				addMidiNote(events, phrase.first, pitch, phrase.second-phrase.first);
			}
			const QByteArray& other = createMidi(events);
			// Its second track, with another name
			const QByteArray content = other.mid(other.lastIndexOf("MTrk")+8+4+12).prepend(track.first).prepend(char(track.first.size())).prepend(QByteArray("\x80\x80\x00\xFF\x03", 5));
			const int size = int(content.size());
			data += QByteArray("MTrk")+char(0)+char(0)+char(size>>8)+char(size&0xFF)+content;
			data[11] = char(data[11]+1);
		}
		const SongChart& chart = readMidi(data);
		std::string text;
		int phrase = -1;
		for (const SongChart::Chord& chord : chart.getTrack(SongChart::PRO, SongChart::EXPERT).chords)
		{
			if (chord.phrase!=phrase && chord.bUnison)
			{
				text += std::to_string(chord.phrase);
			}
			phrase = chord.phrase;
		}
		return text;
	};
	const Phrases first{{1920, 3840}};
	const Phrases last{{9600, 11520}};
	CHECK_EQUAL(read({}), "");
	CHECK_EQUAL(read({{"PART GUITAR", first}, {"PART BASS", last}}), "02");
	CHECK_EQUAL(read({{"PART GUITAR", first}, {"PART BASS", drumPhrases}}), "0"); // A copy of the drums
	CHECK_EQUAL(read({{"PART GUITAR", first}}, 103), ""); // Solos
	CHECK_EQUAL(read({{"PART VOCALS", first}}), "");
	CHECK_EQUAL(read({{"PART REAL_KEYS_E", {}}, {"PART REAL_KEYS_X", first}}), "0");
	CHECK_EQUAL(read({{"PART REAL_KEYS_E", first}, {"PART REAL_KEYS_X", first}, {"PART REAL_KEYS_H", last}}), "02"); // One phrase, not two
	CHECK_EQUAL(read({{"PART REAL_KEYS_E", {{5640, 9000}}}, {"PART REAL_KEYS_X", {{5640, 9000}}}}), "");
	CHECK_EQUAL(read({{"T1 GEMS", first}, {"PART GUITAR", last}}), "2");
	CHECK_EQUAL(read({{"PART GUITAR", last}, {"T1 GEMS", first}}), "2");
	CHECK_EQUAL(read({{"PART GUITAR", first}, {"PART GUITAR", last}}), "2");
	CHECK_EQUAL(read({{"PART BASS", first}, {"PART BASS", last}}), "0");
}
