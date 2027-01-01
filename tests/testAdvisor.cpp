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
#pragma once
#include "Bench.h"
#include "Test.h"

#include "PadHistory.h"
#include "SessionAdvisor.h"
#include "SongEstimate.h"
#include "SongPlay.h"

#include <QtCore/QElapsedTimer>
#include <QtCore/QFile>
#include <QtCore/QJsonArray>
#include <QtCore/QLocale>
#include <QtCore/QTemporaryDir>

#include <algorithm>
#include <cmath>
#include <iostream>

namespace
{
	/// A session written by hand, and what the advisor needs to read it
	struct AdvisorBench
	{
		AdvisorBench(): kit(createKit()), pSlot(createSlot()) {}

		void hit(int time, int padType, int velocity=100)
		{
			messages.push_back(MidiSession::Message{time, 0x99, inputNote(padType), velocity, QString()});
		}

		SessionAdvisor::Result analyze(const QStringList& ignored=QStringList(), int begin=0, int end=1000000)
		{
			std::stable_sort(messages.begin(), messages.end(), [](const MidiSession::Message& a, const MidiSession::Message& b) {return a.time<b.time;});
			SessionAdvisor::Input input;
			input.messages = messages;
			input.begin = begin;
			input.end = end;
			input.pKit = &kit;
			input.pSlot = pSlot;
			input.settings = SessionReplay::Settings{0, 0, 0};
			input.exercises = exercises;
			input.songs = songs;
			input.ignored = ignored;
			input.start = start;
			return SessionAdvisor::analyze(input);
		}

		Trigger& getTrigger(int padType)
		{
			static Trigger::List triggers;
			triggers = kit.getTriggers();
			return *std::find_if(triggers.begin(), triggers.end(), [padType](const Trigger& trigger) {return trigger.padType==padType;});
		}

		/// @return Ignored hits of a pad with some changes
		int countIgnored(const SessionAdvisor::Changes& changes, int padType)
		{
			DrumKitMidiMap copy(kit);
			Slot slot(*pSlot);
			SessionReplay::Settings settings{0, 0, 0};
			SessionAdvisor::apply(changes, copy, slot, settings);
			const SessionReplay replay = SessionReplay::create(messages, copy, slot, settings);
			return int(std::count_if(replay.hits.begin(), replay.hits.end(), [padType](const SessionReplay::Hit& hit) {return hit.padType==padType && hit.ignoreReason!=MidiMessage::NOT_IGNORED;}));
		}

		DrumKitMidiMap						kit;
		Slot::Ptr							pSlot;
		MidiSession::List					messages;
		std::vector<SessionAdvisor::Exercise>	exercises;
		std::vector<SessionAdvisor::Song>		songs;
		QDateTime							start;
	};

	/// A rhythm played in a song of YARG. In a freeze, nothing comes for two seconds, then the hits come together
	AdvisorBench createFrozenSession(const std::vector<int>& freezes, bool bBeats=true, int beatTime=500)
	{
		AdvisorBench bench;
		const int END = 300000;
		const auto getTime = [&freezes](int time)
		{
			for (int freeze : freezes)
			{
				if (time>freeze-2000 && time<=freeze)
				{
					return freeze;
				}
			}
			return time;
		};
		bench.messages.push_back(MidiSession::Message{500, MidiSession::STATUS_SONG, 0, 0, "Invented Song"});
		for (int time=1000; time<END; time+=250)
		{
			bench.messages.push_back(MidiSession::Message{getTime(time), 0x99, NOTE_HIHAT_EDGE, 100, QString()});
		}
		for (int i=0; 1500+i*1000<END; ++i)
		{
			bench.hit(getTime(1000+i*1000), Pad::BASS_DRUM, 90);
			bench.hit(getTime(1500+i*1000), Pad::SNARE, i%2 ? 120 : 50); // Together in a freeze, they look like a double hit
		}
		for (int time=1000; time<END; time+=beatTime)
		{
			// YARG stops too, a shorter time
			if (!bBeats || getTime(time)==time || getTime(time)-time<700)
			{
				bench.messages.push_back(MidiSession::Message{time, MidiSession::STATUS_BEAT, MidiSession::BEAT_STRONG, MidiSession::SOURCE_YARG, QString()});
			}
		}
		bench.messages.push_back(MidiSession::Message{END, MidiSession::STATUS_SONG, MidiSession::SONG_RESULT, 0, QString()});
		return bench;
	}

	ScoreMatcher::Expected note(double time, int padType, Score::HiHat hiHat=Score::HIHAT_ANY)
	{
		return ScoreMatcher::Expected{time, padType, hiHat, false, Score::FORCE_ANY, 0};
	}
}

TEST(advisor, "double hits are found, and their setting removes only them")
{
	AdvisorBench bench;
	const QString snare = bench.getTrigger(Pad::SNARE).name;
	for (int i=0; i<8; ++i)
	{
		bench.hit(1000+i*500, Pad::SNARE, 100);
		bench.hit(1000+i*500+18+i, Pad::SNARE, 30); // The pad sends a second hit
		bench.hit(1000+i*500+250, Pad::BASS_DRUM, 90);
	}
	for (int i=0; i<16; ++i)
	{
		bench.hit(6000+i*90, Pad::SNARE, i%2 ? 70 : 95); // A fast roll: all its hits are real
	}
	for (int i=0; i<4; ++i)
	{
		bench.hit(9000+i*500, Pad::TOM1, 40); // A flam: the soft hit is the first one
		bench.hit(9000+i*500+30, Pad::TOM1, 100);
	}

	const SessionAdvisor::Result result = bench.analyze();
	CHECK_EQUAL(result.hitCount, 48);
	const SessionAdvisor::Suggestion* pSuggestion = result.find("double_hits:"+snare);
	CHECK(pSuggestion && result.suggestions.size()==1);
	if (pSuggestion)
	{
		CHECK(pSuggestion->group==SessionAdvisor::SETTINGS && pSuggestion->count==8 && pSuggestion->times.size()==8 && pSuggestion->times.front()==1018);
		CHECK_EQUAL(pSuggestion->title.toStdString(), "Double hits on "+snare.toStdString());
		CHECK_EQUAL(pSuggestion->evidence.toStdString(), "8 hits follow another one by less than 26 ms, and are weaker.");
		CHECK_EQUAL(pSuggestion->check.toStdString(), "Checked with the same hits: 8 removed, no other hit changed");
		CHECK(!pSuggestion->changes.empty() && pSuggestion->changes.front().target==SessionAdvisor::Change::TRIGGER && pSuggestion->changes.front().name==snare && !pSuggestion->bGain);
		CHECK_EQUAL(bench.countIgnored(pSuggestion->changes, Pad::SNARE), 8);
		CHECK_EQUAL(bench.countIgnored(result.getChanges(), Pad::TOM1), 0);
	}
	CHECK_EQUAL(result.counts.at("double_hits:"+snare), 8);

	// The user does not want it
	const SessionAdvisor::Result ignored = bench.analyze({"double_hits:"+snare});
	CHECK(ignored.suggestions.size()==1 && ignored.suggestions.front().bIgnored && ignored.getChanges().empty());

	// Already corrected: nothing to say
	Trigger::List triggers = bench.kit.getTriggers();
	for (Trigger& rTrigger : triggers)
	{
		if (rTrigger.padType==Pad::SNARE)
		{
			rTrigger.maskTime = 30;
		}
	}
	bench.kit.setTriggers(triggers);
	const SessionAdvisor::Result corrected = bench.analyze();
	CHECK(corrected.suggestions.empty() && corrected.counts.count("double_hits:"+snare)==0);

	// In an exercise the same thing is written in the score: no setting removes the false hits without these notes
	AdvisorBench close;
	SessionAdvisor::Exercise exercise;
	exercise.name = "Drags";
	exercise.take.tempo = 120;
	exercise.take.begin = 1000;
	exercise.take.end = 3000;
	for (int i=0; i<4; ++i)
	{
		close.hit(1000+i*500, Pad::SNARE, 100);
		close.hit(1000+i*500+18, Pad::SNARE, 30);
		exercise.take.expected.push_back(note(1000+i*500, Pad::SNARE));
		exercise.take.expected.push_back(note(1000+i*500+18, Pad::SNARE));
	}
	exercise.take.messages = close.messages;
	close.exercises.push_back(exercise);
	for (int i=0; i<8; ++i)
	{
		close.hit(6000+i*500, Pad::SNARE, 100);
		close.hit(6000+i*500+18, Pad::SNARE, 30);
	}
	const SessionAdvisor::Result unsafe = close.analyze();
	CHECK_EQUAL(int(unsafe.suggestions.size()), 1);
	CHECK(unsafe.suggestions.front().group==SessionAdvisor::MODULE && unsafe.suggestions.front().changes.empty() && unsafe.getChanges().empty() && unsafe.suggestions.front().times.size()==8);
	CHECK(unsafe.suggestions.front().evidence.endsWith("look at the retrigger cancel and the mask time of this pad on the drum module."));
	CHECK(unsafe.references.size()==1 && unsafe.references[0].rightBefore==8 && unsafe.references[0].rightAfter==8);

	// The same on a second snare, which is a tom for the games
	Trigger::List twoSnares = close.kit.getTriggers();
	for (Trigger& rTrigger : twoSnares)
	{
		if (rTrigger.padType==Pad::TOM3) {rTrigger.element = Trigger::SNARE;}
	}
	close.kit.setTriggers(twoSnares);
	for (MidiSession::List* pMessages : {&close.messages, &close.exercises[0].take.messages})
	{
		for (MidiSession::Message& rMessage : *pMessages) {rMessage.data1 = inputNote(Pad::TOM3);}
	}
	const SessionAdvisor::Result second = close.analyze();
	CHECK(second.references.size()==1 && second.references[0].rightBefore==8);
	CHECK(second.suggestions.size()==1 && second.suggestions.front().count==8 && second.suggestions.front().times.front()==6018 && second.getChanges().empty());

	// Too rare for a setting, but counted
	AdvisorBench rare;
	for (int i=0; i<8; ++i)
	{
		rare.hit(1000+i*500, Pad::SNARE, 100);
		if (i<2) {rare.hit(1000+i*500+20, Pad::SNARE, 30);}
	}
	const SessionAdvisor::Result few = rare.analyze();
	CHECK(few.suggestions.empty() && few.counts.at("double_hits:"+snare)==2);
}

TEST(advisor, "very weak hits at the same time as a strong hit on another pad")
{
	AdvisorBench bench;
	const QString tom = bench.getTrigger(Pad::TOM2).name;
	for (int i=0; i<10; ++i)
	{
		bench.hit(1000+i*400, Pad::SNARE, 110);
		bench.hit(1000+i*400+3, Pad::TOM2, 5+i%4); // The stand vibrates
	}
	for (int i=0; i<6; ++i)
	{
		bench.hit(6000+i*400, Pad::TOM2, 40+i*10);
	}
	const SessionAdvisor::Result result = bench.analyze();
	const SessionAdvisor::Suggestion* pSuggestion = result.find("weak_hits:"+tom);
	CHECK(pSuggestion && result.suggestions.size()==1);
	if (pSuggestion)
	{
		CHECK_EQUAL(pSuggestion->count, 10);
		CHECK(pSuggestion->changes.size()==1 && pSuggestion->changes[0].key=="minimum_velocity" && pSuggestion->changes[0].before.toInt()==0);
		CHECK_EQUAL(pSuggestion->changes[0].after.toInt(), 12); // The strongest false hit is 8, the softest real one 40
		CHECK(pSuggestion->evidence.startsWith("10 hits under velocity 12, at the same time as a much stronger hit, mostly on "+bench.getTrigger(Pad::SNARE).name));
		CHECK_EQUAL(pSuggestion->check.toStdString(), "Checked with the same hits: 10 removed, no other hit changed. The weakest hit kept is 40");
		CHECK_EQUAL(bench.countIgnored(pSuggestion->changes, Pad::TOM2), 10);
	}

	// Real ghost notes as soft as the false hits: only what is under them
	for (int i=0; i<6; ++i)
	{
		bench.hit(9000+i*400, Pad::TOM2, 7);
	}
	const SessionAdvisor::Result ghosts = bench.analyze();
	const SessionAdvisor::Suggestion* pLess = ghosts.find("weak_hits:"+tom);
	CHECK(pLess && pLess->changes[0].after.toInt()==7 && pLess->count==6); // Velocities 5 and 6
}

TEST(advisor, "a pad which is often at the maximum is a setting of the drum module")
{
	AdvisorBench bench;
	for (int i=0; i<12; ++i)
	{
		bench.hit(1000+i*400, Pad::RIGHT_CRASH, i%2 ? 127 : 110);
		bench.hit(1000+i*400+200, Pad::SNARE, 100);
	}
	const SessionAdvisor::Result result = bench.analyze();
	CHECK_EQUAL(int(result.suggestions.size()), 1);
	const SessionAdvisor::Suggestion& suggestion = result.suggestions.front();
	CHECK(suggestion.group==SessionAdvisor::MODULE && suggestion.changes.empty() && suggestion.count==6 && result.getChanges().empty());
	CHECK(suggestion.id=="maximum" && suggestion.title.endsWith("is often at the maximum") && suggestion.evidence.startsWith("6 of 12 hits are at 127"));

	// Several pads: one advice for all of them, the worst one first
	for (int i=0; i<12; ++i)
	{
		bench.hit(8000+i*400, Pad::TOM1, i%4 ? 127 : 110);
	}
	const SessionAdvisor::Result several = bench.analyze();
	CHECK_EQUAL(int(several.suggestions.size()), 1);
	CHECK_EQUAL(several.suggestions.front().title.toStdString(), "2 pads are often at the maximum");
	CHECK(several.suggestions.front().count==15 && several.suggestions.front().times.size()==9 && several.suggestions.front().times.front()==8400);
	CHECK(several.suggestions.front().evidence.contains("(9 of 12 hits), ") && several.suggestions.front().evidence.contains("(6 of 12 hits). Lower the gain"));

	// Only a part of the session
	CHECK(bench.analyze(QStringList(), 0, 500).suggestions.empty());
	CHECK_EQUAL(bench.analyze(QStringList(), 1000, 2000).hitCount, 6);
}

TEST(advisor, "the pads of a session are counted without looking for a setting")
{
	AdvisorBench bench;
	const QString snare = bench.getTrigger(Pad::SNARE).name;
	const QString kick = bench.getTrigger(Pad::BASS_DRUM).name;
	const QString crash = bench.getTrigger(Pad::RIGHT_CRASH).name;
	const QString tom = bench.getTrigger(Pad::TOM1).name;
	for (int i=0; i<8; ++i)
	{
		bench.hit(1000+i*500, Pad::SNARE, 100);
		bench.hit(1000+i*500+18+i, Pad::SNARE, 30); // The pad sends a second hit
		bench.hit(1000+i*500+250, Pad::BASS_DRUM, 90);
	}
	for (int i=0; i<10; ++i)
	{
		bench.hit(6000+i*400, Pad::RIGHT_CRASH, i%2 ? 127 : 110);
		if (i<6)
		{
			bench.hit(6000+i*400+3, Pad::TOM1, 12); // The crash shakes the tom
		}
	}
	std::stable_sort(bench.messages.begin(), bench.messages.end(), [](const MidiSession::Message& a, const MidiSession::Message& b) {return a.time<b.time;});
	SessionAdvisor::Input input;
	input.messages = bench.messages;
	input.begin = 0;
	input.end = 1000000;
	input.pKit = &bench.kit;
	input.pSlot = bench.pSlot;
	input.settings = SessionReplay::Settings{0, 0, 0};
	const std::vector<SessionAdvisor::PadCount> pads = SessionAdvisor::measure(input);
	const auto find = [&pads](const QString& name)
	{
		const auto it = std::find_if(pads.begin(), pads.end(), [&name](const SessionAdvisor::PadCount& pad) {return pad.trigger==name;});
		return it==pads.end() ? SessionAdvisor::PadCount() : *it;
	};
	CHECK_EQUAL(int(pads.size()), 4); // Only the triggers which were played
	CHECK(find(snare).hits==16 && find(snare).doubleHits==8 && find(snare).weakHits==0 && find(snare).clipped==0);
	CHECK(find(kick).hits==8 && find(kick).doubleHits==0);
	CHECK(find(crash).hits==10 && find(crash).clipped==5);
	CHECK(find(tom).hits==6 && find(tom).weakHits==6);

	// The same numbers as the analysis
	const SessionAdvisor::Result result = bench.analyze();
	CHECK_EQUAL(result.counts.at("double_hits:"+snare), 8);
	CHECK_EQUAL(result.counts.at("weak_hits:"+tom), 6);

	// A long evening: it is counted when the session is recorded, in the thread of the window
	AdvisorBench evening;
	for (int i=0; i<20000; ++i)
	{
		evening.hit(1000+i*180, i%4==0 ? Pad::BASS_DRUM : i%4==2 ? Pad::SNARE : Pad::HIHAT, 60+i%60);
		if (i%50==0)
		{
			evening.hit(1000+i*180+15, i%4==0 ? Pad::BASS_DRUM : i%4==2 ? Pad::SNARE : Pad::HIHAT, 20);
		}
	}
	input.messages = evening.messages;
	input.pKit = &evening.kit;
	input.pSlot = evening.pSlot;
	QElapsedTimer timer;
	timer.start();
	const std::vector<SessionAdvisor::PadCount> long_ = SessionAdvisor::measure(input);
	std::cout << "    pads of 20000 hits: " << timer.elapsed() << " ms" << std::endl;
	CHECK_EQUAL(int(long_.size()), 3);
	CHECK(timer.elapsed()<2000);

	// Nothing
	input.messages.clear();
	CHECK(SessionAdvisor::measure(input).empty());
	input.pKit = nullptr;
	CHECK(SessionAdvisor::measure(input).empty());
}

TEST(advisor, "the pads are compared from one session to the next, for each drum kit")
{
	const QTemporaryDir dir;
	const QString path = dir.filePath("data/pad-history.json");
	const QDateTime start(QDate(2026, 12, 1), QTime(20, 0));
	const auto createSession = [&start](int day, const QString& kit, int snareDoubles, int tomWeak, int crashClipped, int snareHits=1000)
	{
		PadHistory::Session session;
		session.id = QString("auto-%1.csv").arg(day);
		session.date = start.addDays(day);
		session.kit = kit;
		session.duration = 1800;
		session.pads.push_back(PadHistory::Pad{"Snare", snareHits, snareDoubles, 0, 0});
		session.pads.push_back(PadHistory::Pad{"Tom", 400, 0, tomWeak, 0});
		session.pads.push_back(PadHistory::Pad{"Crash", 200, 0, 0, crashClipped});
		session.pads.push_back(PadHistory::Pad{"Ride", 20, 4, 4, 4}); // Not enough hits to say anything
		return session;
	};
	PadHistory history;
	CHECK(history.open(path).isEmpty());
	CHECK(history.getSessions().empty() && history.getContent().isEmpty() && history.getKits().isEmpty());
	CHECK(history.getState().getSummary().startsWith("No session is recorded yet"));
	CHECK(history.getState("Tama").getSummary().contains("No session of the drum kit \"Tama\""));

	// Two sessions: not compared yet
	CHECK(history.record(createSession(0, "Tama", 2, 20, 2)).isEmpty());
	CHECK(history.record(createSession(1, "Tama", 4, 24, 1)).isEmpty());
	PadHistory::State state = history.getState("Tama");
	CHECK(state.sessionCount==2 && !state.isCompared() && state.trends.empty());
	CHECK_EQUAL(state.getSummary().toStdString(), std::string("The pads of \"Tama\" are compared after 3 sessions with this drum kit: 2 for now."));
	CHECK_EQUAL(int(state.rows.size()), 4);
	CHECK(state.rows[0].pad.trigger=="Snare" && !state.rows[0].bUsual);

	// The third one: the snare has many more double hits, the tom far fewer weak hits, the crash is the same
	CHECK(history.record(createSession(3, "Alesis", 300, 0, 0)).isEmpty()); // Another drum kit is never compared
	CHECK(history.record(createSession(2, "Tama", 30, 4, 2)).isEmpty());
	state = history.getState("Tama");
	CHECK(state.sessionCount==3 && state.isCompared());
	CHECK(state.last==start.addDays(2));
	CHECK_EQUAL(state.getSummary().toStdString(), std::string("\"Tama\": the last session, compared with the 2 sessions before."));
	CHECK_EQUAL(int(state.trends.size()), 2);
	CHECK(state.trends[0].bWorse && state.trends[0].trigger=="Snare" && state.trends[0].kind==PadHistory::DOUBLE_HITS && state.trends[0].count==30);
	CHECK_EQUAL(PadHistory::getText(state.trends[0]).toStdString(), std::string("Snare: 30 double hits for 1000 hits in the last session, 3 usually"));
	CHECK(!state.trends[1].bWorse && state.trends[1].trigger=="Tom" && state.trends[1].kind==PadHistory::WEAK_HITS);
	CHECK_EQUAL(PadHistory::getText(state.trends[1]).toStdString(), std::string("Tom: 10 very weak false hits for 1000 hits in the last session, 55 usually"));
	CHECK(state.rows[0].bUsual && state.rows[0].usual[PadHistory::DOUBLE_HITS]==3.);
	CHECK(state.rows[3].pad.trigger=="Ride" && state.rows[3].pad.hits==20 && !state.rows[3].bUsual);

	// The drum kit of the last session by default, and the list of the drum kits
	CHECK_EQUAL(history.getState().kit.toStdString(), std::string("Alesis"));
	CHECK_EQUAL(history.getKits().join("|").toStdString(), std::string("Alesis|Tama"));
	CHECK_EQUAL(history.getState("Alesis").sessionCount, 1);

	// The same session is recorded again while it grows: it replaces itself
	CHECK(history.record(createSession(2, "Tama", 3, 22, 2)).isEmpty());
	CHECK_EQUAL(int(history.getSessions().size()), 4);
	state = history.getState("Tama");
	CHECK(state.trends.empty());
	CHECK_EQUAL(state.getSummary().toStdString(), std::string("\"Tama\": no pad has changed in the last session, compared with the 2 sessions before."));

	// A session which is too short is not compared, a rare problem neither
	PadHistory::Session shortSession = createSession(4, "Tama", 9, 0, 0, 90);
	shortSession.pads.resize(1);
	CHECK(history.record(shortSession).isEmpty());
	CHECK_EQUAL(history.getState("Tama").sessionCount, 3);
	CHECK(history.record(createSession(5, "Tama", 4, 22, 2)).isEmpty());
	CHECK(history.getState("Tama").trends.empty()); // 4 double hits for 1000: under the limit

	// For the assistants
	CHECK(history.record(createSession(6, "Tama", 3, 22, 40)).isEmpty());
	const QJsonObject json = history.getState("Tama").toJson();
	CHECK_EQUAL(json["sessions"].toInt(), 5);
	CHECK(json["compared"].toBool());
	CHECK_EQUAL(json["changes"].toArray().size(), 1);
	CHECK_EQUAL(json["changes"].toArray()[0].toObject()["problem"].toString().toStdString(), std::string("hits_at_maximum_velocity"));
	CHECK_EQUAL(json["changes"].toArray()[0].toObject()["change"].toString().toStdString(), std::string("worse"));
	CHECK_EQUAL(json["changes"].toArray()[0].toObject()["per_1000_hits"].toDouble(), 200.);
	CHECK_EQUAL(json["pads_of_last_session"].toArray()[0].toObject()["usual_per_1000_hits"].toObject()["double_hits"].toDouble(), 3.3);
	CHECK(!json["pads_of_last_session"].toArray()[3].toObject().contains("usual_per_1000_hits"));

	// The file is read again
	PadHistory other;
	CHECK(other.open(path).isEmpty());
	CHECK_EQUAL(int(other.getSessions().size()), 7);
	CHECK(other.getSessions().front().date==start && other.getSessions().front().pads.size()==4 && other.getSessions().front().pads[1].weakHits==20);
	CHECK(other.getContent()==history.getContent());
	CHECK_EQUAL(other.getState("Tama").toJson()["summary"].toString().toStdString(), json["summary"].toString().toStdString());

	// Only the last sessions are kept
	for (int i=0; i<PadHistory::MAX_SESSIONS+5; ++i)
	{
		CHECK(other.record(createSession(10+i, "Tama", 3, 22, 2)).isEmpty());
	}
	CHECK_EQUAL(int(other.getSessions().size()), int(PadHistory::MAX_SESSIONS));
	CHECK_EQUAL(other.getSessions().back().id.toStdString(), QString("auto-%1.csv").arg(10+PadHistory::MAX_SESSIONS+4).toStdString());
	CHECK_EQUAL(other.getState("Tama").getSummary().toStdString(), std::string("\"Tama\": no pad has changed in the last session, compared with the 10 sessions before."));

	// A damaged file: nothing, and an explanation
	QFile file(path);
	CHECK(file.open(QIODevice::WriteOnly));
	file.write("not json");
	file.close();
	PadHistory damaged;
	CHECK(damaged.open(path).startsWith("The history of the pads can't be read"));
	CHECK(damaged.getSessions().empty());
}

TEST(advisor, "the exercises say when the hi-hat is in the wrong state, and which setting corrects it")
{
	AdvisorBench bench;
	HiHatPedalElement& rPedal = getPedal(bench.pSlot);
	rPedal.isBlueDetectionByPosition->set(true);
	rPedal.controlPosThreshold->set(100); // Too high: the open hits are closed
	rPedal.securityPosition->set(5);

	// Four bars: closed, closed, closed, open
	SessionAdvisor::Exercise exercise;
	exercise.name = "Open hi-hat";
	exercise.take.tempo = 120;
	exercise.take.begin = 1000;
	exercise.take.end = 5000;
	bench.messages.push_back(MidiSession::Message{0, 0xB9, 4, 127, QString()}); // Closed
	for (int time=1000; time<5000; time+=250)
	{
		const bool bOpen = time%1000==750;
		exercise.take.expected.push_back(note(time, Pad::HIHAT, bOpen ? Score::HIHAT_OPEN : Score::HIHAT_CLOSED));
		if (bOpen) {bench.messages.push_back(MidiSession::Message{time-100, 0xB9, 4, 127-60, QString()});}
		bench.messages.push_back(MidiSession::Message{time+5, 0x99, NOTE_HIHAT_EDGE, 100, QString()});
		if (bOpen) {bench.messages.push_back(MidiSession::Message{time+100, 0xB9, 4, 127, QString()});}
	}
	exercise.take.messages = bench.messages;
	bench.exercises.push_back(exercise);

	const SessionAdvisor::Result result = bench.analyze();
	const SessionAdvisor::Suggestion* pSuggestion = result.find("hihat");
	CHECK(pSuggestion && result.suggestions.size()==1);
	if (pSuggestion)
	{
		CHECK(pSuggestion->group==SessionAdvisor::SETTINGS && pSuggestion->count==4 && pSuggestion->bGain && pSuggestion->gain==4);
		CHECK_EQUAL(pSuggestion->title.toStdString(), "Hi-hat closed when the score asks for an open one");
		CHECK_EQUAL(pSuggestion->evidence.toStdString(), "4 of 4 open notes were sent closed.");
		CHECK_EQUAL(pSuggestion->check.toStdString(), "Checked with the exercises: 4 notes of the hi-hat become right, none becomes wrong");
		CHECK(pSuggestion->sources==QStringList({"Open hi-hat"}) && pSuggestion->times.size()==4 && pSuggestion->times.front()==1755);
		CHECK(std::any_of(pSuggestion->changes.begin(), pSuggestion->changes.end(), [](const SessionAdvisor::Change& change)
		{
			return change.target==SessionAdvisor::Change::SLOT && change.name=="hihat.position.threshold" && change.before.toInt()==100 && change.after.toInt()<67;
		}));
	}
	CHECK_EQUAL(int(result.references.size()), 1);
	CHECK(result.references[0].name=="Open hi-hat" && result.references[0].count==16 && result.references[0].rightBefore==12 && result.references[0].rightAfter==16);
	CHECK_EQUAL(rPedal.controlPosThreshold->get(), 100); // Nothing is changed

	// An exercise played before this part of the session is not used
	CHECK(bench.analyze(QStringList(), 2000, 1000000).references.empty());

	const QJsonObject json = result.toJson();
	CHECK_EQUAL(json["suggestions"].toArray().size(), 1);
	CHECK_EQUAL(json["suggestions"][0]["right_notes_won"].toInt(), 4);
	CHECK_EQUAL(json["exercises"][0]["right_with_all_the_changes"].toInt(), 16);
}

TEST(advisor, "hits which are all late by the same time are a calibration")
{
	// In an exercise
	AdvisorBench bench;
	SessionAdvisor::Exercise exercise;
	exercise.name = "Beat";
	exercise.take.tempo = 120;
	exercise.take.begin = 1000;
	exercise.take.end = 9000;
	for (int time=1000; time<9000; time+=250)
	{
		const int padType = time%500 ? Pad::SNARE : Pad::BASS_DRUM;
		exercise.take.expected.push_back(note(time, padType));
		bench.hit(time+(time%1000 ? 24 : 28), padType);
	}
	exercise.take.messages = bench.messages;
	bench.exercises.push_back(exercise);
	const SessionAdvisor::Result result = bench.analyze();
	const SessionAdvisor::Suggestion* pSuggestion = result.find("late_hits");
	CHECK(pSuggestion && result.suggestions.size()==1);
	if (pSuggestion)
	{
		CHECK_EQUAL(pSuggestion->title.toStdString(), "All your hits are 25 ms late");
		CHECK(pSuggestion->evidence.startsWith("32 notes of the exercises compared with their hits. The same on every pad (24 to 26 ms)."));
		CHECK(pSuggestion->changes.size()==1 && pSuggestion->changes[0].target==SessionAdvisor::Change::METRONOME_DELAY && pSuggestion->changes[0].afterText=="25 ms");
		CHECK(pSuggestion->bGain && pSuggestion->gain==0); // They were already in the window of their notes
	}

	// The exercise of another session, opened since, says nothing about this one
	AdvisorBench opened;
	for (int time=1000; time<9000; time+=250)
	{
		opened.hit(time+3, time%500 ? Pad::SNARE : Pad::BASS_DRUM, 90);
	}
	opened.exercises.push_back(exercise);
	const SessionAdvisor::Result openedResult = opened.analyze();
	CHECK(openedResult.suggestions.empty() && openedResult.references.empty());
	CHECK_EQUAL(openedResult.hitCount, 32);

	// One pad only: it is not a calibration
	AdvisorBench other;
	exercise.take.messages.clear();
	for (int time=1000; time<9000; time+=250)
	{
		other.hit(time+(time%500 ? 40 : 0), time%500 ? Pad::SNARE : Pad::BASS_DRUM);
	}
	exercise.take.messages = other.messages;
	other.exercises.push_back(exercise);
	CHECK(other.analyze().suggestions.empty());

	// With the metronome alone
	AdvisorBench metronome;
	for (int beat=0; beat<40; ++beat)
	{
		const int type = (beat%4 ? MidiSession::BEAT_WEAK : MidiSession::BEAT_MEASURE)+(beat==0 ? MidiSession::BEAT_START : 0);
		metronome.messages.push_back(MidiSession::Message{1000+beat*500, MidiSession::STATUS_BEAT, type, MidiSession::SOURCE_METRONOME, QString()});
		metronome.hit(1000+beat*500-20, beat%2 ? Pad::SNARE : Pad::BASS_DRUM);
	}
	const SessionAdvisor::Result early = metronome.analyze();
	const SessionAdvisor::Suggestion* pEarly = early.find("late_hits");
	CHECK(pEarly && pEarly->title=="All your hits are 20 ms early" && !pEarly->bGain);
	CHECK(pEarly && pEarly->changes.size()==1 && pEarly->changes[0].after.toInt()==-20 && pEarly->evidence.startsWith("40 hits compared with the clicks of the metronome."));

	// A short exercise during this time does not hide it: the clicks say more than its 8 notes
	SessionAdvisor::Exercise small;
	small.name = "Short";
	small.take.tempo = 120;
	small.take.begin = 3000;
	small.take.end = 7000;
	for (int beat=4; beat<12; ++beat)
	{
		small.take.expected.push_back(note(1000+beat*500, beat%2 ? Pad::SNARE : Pad::BASS_DRUM));
	}
	for (const MidiSession::Message& message : metronome.messages) // Sorted by the analysis
	{
		if (message.time>=2900 && message.time<=7000)
		{
			small.take.messages.push_back(message);
		}
	}
	metronome.exercises.push_back(small);
	const SessionAdvisor::Result both = metronome.analyze();
	const SessionAdvisor::Suggestion* pBoth = both.find("late_hits");
	CHECK(pBoth && pBoth->title=="All your hits are 20 ms early" && pBoth->evidence.startsWith("40 hits compared with the clicks of the metronome.") && pBoth->sources.isEmpty());
	CHECK(pBoth && pBoth->bGain && pBoth->gain==0 && both.references.size()==1 && both.references[0].rightBefore==8);
}

TEST(advisor, "all the changes are tried together")
{
	AdvisorBench bench;
	for (int i=0; i<10; ++i)
	{
		bench.hit(1000+i*500, Pad::SNARE, 100);
		bench.hit(1000+i*500+20, Pad::SNARE, 30);
		bench.hit(1000+i*500+3, Pad::TOM2, 6);
		bench.hit(1000+i*500+250, Pad::TOM2, 80);
	}
	const SessionAdvisor::Result result = bench.analyze();
	CHECK_EQUAL(int(result.suggestions.size()), 2);
	CHECK(std::none_of(result.suggestions.begin(), result.suggestions.end(), [](const SessionAdvisor::Suggestion& suggestion) {return suggestion.bConflict || suggestion.bIgnored;}));
	const SessionAdvisor::Changes changes = result.getChanges();
	CHECK_EQUAL(bench.countIgnored(changes, Pad::SNARE), 10);
	CHECK_EQUAL(bench.countIgnored(changes, Pad::TOM2), 10);
	CHECK_EQUAL(SessionAdvisor::getDurationText(45000).toStdString(), "45 s");
	CHECK_EQUAL(SessionAdvisor::getDurationText(200000).toStdString(), "3 min 20 s");
	CHECK_EQUAL(SessionAdvisor::getDurationText(15*60000+20000).toStdString(), "15 min");
}
namespace
{
	/// A song at 120 bpm in 4/4 for the Pro Drums. @param notes Eighth note from 0, and pad
	SongChart createChart(const QTemporaryDir& dir, const std::vector<std::pair<int, int>>& notes)
	{
		QFile file(dir.filePath("notes.chart"));
		CHECK(file.open(QIODevice::WriteOnly));
		file.write("[Song]\n{\n  Resolution = 480\n}\n[SyncTrack]\n{\n  0 = TS 4\n  0 = B 120000\n}\n[Events]\n{\n}\n[ExpertDrums]\n{\n");
		for (const auto& note : notes)
		{
			const bool bCymbal = note.second>=SongChart::YELLOW_CYMBAL;
			const int lane = bCymbal ? note.second-SongChart::YELLOW_CYMBAL+2 : note.second;
			file.write(QString("  %1 = N %2 0\n").arg(240*note.first).arg(lane).toLatin1());
			if (bCymbal)
			{
				file.write(QString("  %1 = N %2 0\n").arg(240*note.first).arg(64+lane).toLatin1());
			}
		}
		file.write("}\n");
		file.close();
		SongChart chart;
		QString error;
		CHECK(SongChart::read(dir.path(), chart, &error));
		CHECK_EQUAL(error.toStdString(), std::string());
		return chart;
	}

	/// What YARG receives from eProDrums: the song begins at this time of the session
	std::vector<YargReplay::Hit> createYargHits(const SongEstimate::List& sent, int songBegin, const std::map<int, int>& pads)
	{
		std::vector<YargReplay::Hit> hits;
		for (const SongEstimate::Sent& hit : sent)
		{
			hits.push_back(YargReplay::Hit{(hit.time-songBegin)/1000.0, pads.at(hit.pad), hit.velocity/127.0});
		}
		return hits;
	}

	/// The numbers that YARG has counted with these hits
	void count(SessionAdvisor::Song& rSong)
	{
		rSong.player.window.max = rSong.player.window.min = 0.14;
		const SongPlay play = SongPlay::compute(rSong.chart, rSong.track, rSong.player);
		rSong.player.rightCount = play.rightCount;
		rSong.player.noteCount = play.noteCount;
		rSong.player.extraHitCount = int(play.extraHits.size());
		rSong.player.longestStreak = play.longestStreak;
	}
}

TEST(advisor, "the hits of YARG are found in the session, with two clocks and a pause")
{
	// The clock of YARG is a bit slower, and the song is paused for three seconds after 40 hits
	SongEstimate::List sent;
	std::vector<YargReplay::Hit> hits;
	for (int i=0; i<120; ++i)
	{
		const int time = 20000+i*250+(i>=40 ? 3000 : 0);
		sent.push_back(SongEstimate::Sent{time, 38+i%3, 60+i%50, i%3==0 ? Pad::SNARE : i%3==1 ? Pad::HIHAT : Pad::BASS_DRUM, Pad::SNARE});
		hits.push_back(YargReplay::Hit{i*0.25*0.9999-1.5, i%3==0 ? SongChart::RED : i%3==1 ? SongChart::YELLOW_CYMBAL : SongChart::KICK, (60+i%50)/127.0});
	}
	// A hit that YARG has not received, and a hit of YARG which comes from somewhere else
	sent.insert(sent.begin()+10, SongEstimate::Sent{22400, 50, 90, Pad::TOM1, Pad::TOM1});
	hits.insert(hits.begin()+20, YargReplay::Hit{3.4, SongChart::GREEN, 0.5});

	SongEstimate estimate;
	CHECK(estimate.match(hits, sent, 15000));
	CHECK_EQUAL(estimate.getMatchedCount(), 120);
	CHECK(estimate.getPad(Pad::SNARE)==SongChart::RED && estimate.getPad(Pad::HIHAT)==SongChart::YELLOW_CYMBAL && estimate.getPad(Pad::BASS_DRUM)==SongChart::KICK);
	CHECK(estimate.getPad(Pad::TOM1)==-1 && estimate.getPad(Pad::RIDE)==-1);
	CHECK(std::abs(estimate.getSessionTime(hits[5].time)-21250)<=1 && std::abs(estimate.getSessionTime(hits[100].time)-(20000+99*250+3000))<=1);
	CHECK(estimate.findSent(hits[0].time, SongChart::RED) && estimate.findSent(hits[0].time, SongChart::RED)->time==20000);
	CHECK(estimate.findSent(3.4, SongChart::GREEN)==nullptr);

	// The same hits: exactly what YARG has received
	int unknown = -1;
	const std::vector<YargReplay::Hit> same = estimate.convert(sent, &unknown);
	CHECK(unknown==0 && same.size()==hits.size());
	CHECK(std::equal(same.begin(), same.end(), hits.begin(), [](const YargReplay::Hit& a, const YargReplay::Hit& b) {return a.time==b.time && a.pad==b.pad && a.velocity==b.velocity;}));

	// A hit removed, a hit sent to another pad, a new hit, and a pad that YARG has never received
	SongEstimate::List other(sent);
	other.erase(other.begin()+60);
	other[30].pad = Pad::BASS_DRUM;
	other.push_back(SongEstimate::Sent{60000, 38, 80, Pad::SNARE, Pad::SNARE});
	other.push_back(SongEstimate::Sent{60100, 51, 80, Pad::RIDE, Pad::RIDE});
	const std::vector<YargReplay::Hit> changed = estimate.convert(other, &unknown);
	CHECK_EQUAL(unknown, 1);
	CHECK_EQUAL(changed.size(), hits.size());
	CHECK(std::none_of(changed.begin(), changed.end(), [&](const YargReplay::Hit& hit) {return hit.time==hits[60].time;}));
	CHECK(changed[30].pad==SongChart::KICK && std::abs(changed[30].time-hits[30].time)<0.002 && changed[29].pad==hits[29].pad && changed[29].time==hits[29].time);
	CHECK(changed.back().pad==SongChart::RED && std::abs(changed.back().time-(hits.back().time+(60000-sent.back().time)/1000.0))<0.002);

	// The replay of another song, or of another day
	std::vector<YargReplay::Hit> others;
	for (int i=0; i<120; ++i)
	{
		others.push_back(YargReplay::Hit{i*0.31+(i%7)*0.013, SongChart::RED, 0.5});
	}
	CHECK(!SongEstimate().match(others, sent, 15000));
	CHECK(!SongEstimate().match(hits, SongEstimate::List(), 15000));
}

TEST(advisor, "a song of YARG is counted again with the settings: the open hi-hat goes to its pad")
{
	AdvisorBench bench;
	HiHatPedalElement& rPedal = getPedal(bench.pSlot);
	rPedal.isBlueDetectionByPosition->set(true);
	rPedal.controlPosThreshold->set(100); // Too high: the open hits are sent as closed ones
	rPedal.securityPosition->set(5);

	// Eight bars. The hi-hat is open on the last eighth note of each beat pair, and the ride plays the fifth bar
	const QTemporaryDir dir;
	std::vector<std::pair<int, int>> notes;
	const int songBegin = 7000;
	bench.messages.push_back(MidiSession::Message{0, 0xB9, 4, 127, QString()});
	bench.messages.push_back(MidiSession::Message{5000, MidiSession::STATUS_SONG, 0, 0, "Invented Song"});
	for (int i=0; i<64; ++i)
	{
		const int time = songBegin+i*250+6;
		const bool bRide = i>=32 && i<40;
		const bool bOpen = !bRide && i%4==3;
		notes.push_back(std::make_pair(i, bRide || bOpen ? int(SongChart::BLUE_CYMBAL) : int(SongChart::YELLOW_CYMBAL)));
		if (i%4==0) {notes.push_back(std::make_pair(i, int(SongChart::KICK)));}
		if (i%4==2) {notes.push_back(std::make_pair(i, int(SongChart::RED)));}
		if (bOpen) {bench.messages.push_back(MidiSession::Message{time-100, 0xB9, 4, 127-60, QString()});}
		bench.messages.push_back(MidiSession::Message{time, 0x99, bRide ? inputNote(Pad::RIDE) : NOTE_HIHAT_EDGE, 100, QString()});
		if (bOpen) {bench.messages.push_back(MidiSession::Message{time+100, 0xB9, 4, 127, QString()});}
		if (i%4==0) {bench.hit(time, Pad::BASS_DRUM, 110);}
		if (i%4==2) {bench.hit(time+1, Pad::SNARE, 90);}
	}
	const int songEnd = songBegin+64*250+3000;
	bench.messages.push_back(MidiSession::Message{songEnd, MidiSession::STATUS_SONG, MidiSession::SONG_RESULT, 0, "{}"});
	std::stable_sort(bench.messages.begin(), bench.messages.end(), [](const MidiSession::Message& a, const MidiSession::Message& b) {return a.time<b.time;});

	SessionAdvisor::Song song;
	song.name = "Invented Song";
	song.begin = 5000;
	song.end = songEnd;
	song.chart = createChart(dir, notes);
	song.track = song.chart.getTrack(SongChart::PRO, SongChart::EXPERT);
	const SessionReplay played = SessionReplay::create(bench.messages, bench.kit, *bench.pSlot, SessionReplay::Settings{0, 0, 0});
	const SongEstimate::List sent = SongEstimate::getSent(played.hits, 0, songEnd);
	CHECK_EQUAL(int(sent.size()), 96);
	song.player.hits = createYargHits(sent, songBegin, {{Pad::HIHAT, SongChart::YELLOW_CYMBAL}, {Pad::RIDE, SongChart::BLUE_CYMBAL}, {Pad::SNARE, SongChart::RED}, {Pad::BASS_DRUM, SongChart::KICK}});
	count(song);
	CHECK_EQUAL(song.player.noteCount, 96);
	CHECK_EQUAL(song.player.rightCount, 82); // The 14 open notes are missed
	CHECK_EQUAL(song.player.extraHitCount, 14);
	bench.songs.push_back(song);

	QElapsedTimer timer;
	timer.start();
	const SessionAdvisor::Result result = bench.analyze();
	std::cout << "    analysis of a song: " << timer.elapsed() << " ms" << std::endl;
	const SessionAdvisor::Suggestion* pSuggestion = result.find("hihat");
	CHECK(pSuggestion && result.suggestions.size()==1);
	if (pSuggestion)
	{
		CHECK(pSuggestion->group==SessionAdvisor::SETTINGS && pSuggestion->count==14 && pSuggestion->bGain && pSuggestion->gain==14);
		CHECK_EQUAL(pSuggestion->title.toStdString(), "Hi-hat closed when the song asks for an open one");
		CHECK_EQUAL(pSuggestion->evidence.toStdString(), "In the songs, 14 hits of the hi-hat were sent closed when the note was on its open pad.");
		CHECK_EQUAL(pSuggestion->check.toStdString(), "Checked with the hits of the songs and the rules of YARG: 14 more right notes");
		CHECK(pSuggestion->sources==QStringList({"Invented Song"}) && pSuggestion->times.size()==14 && pSuggestion->times.front()==songBegin+3*250+6);
	}
	CHECK_EQUAL(int(result.references.size()), 1);
	if (!result.references.empty())
	{
		const SessionAdvisor::Reference& reference = result.references.front();
		CHECK(reference.bSong && reference.name=="Invented Song" && reference.count==96 && reference.rightBefore==82 && reference.rightAfter==96);
	}
	const QJsonObject json = result.toJson();
	CHECK(json["songs"][0]["right_in_yarg"].toInt()==82 && json["songs"][0]["right_with_all_the_changes_estimate"].toInt()==96 && json["exercises"].toArray().isEmpty());

	// A replay which does not give the numbers of YARG says nothing: wrong numbers are worse than nothing
	AdvisorBench wrong(bench);
	wrong.songs[0].player.rightCount = 80;
	CHECK(wrong.analyze().references.empty() && wrong.analyze().suggestions.empty());

	// Nor the replay of another play of the song
	AdvisorBench other(bench);
	for (YargReplay::Hit& rHit : other.songs[0].player.hits)
	{
		rHit.time = 0.9*rHit.time+0.05*std::sin(40*rHit.time);
	}
	count(other.songs[0]);
	CHECK(other.analyze().references.empty());

	// The song is not in the part which is analyzed
	CHECK(bench.analyze(QStringList(), 0, songEnd-1000).references.empty());
}

TEST(advisor, "a freeze of the computer is found: its hits are not the ones of the drummer")
{
	// Nothing without a freeze
	AdvisorBench quiet = createFrozenSession({});
	const SessionAdvisor::Result none = quiet.analyze();
	CHECK(none.stalls.empty() && none.stallPeriod==0 && none.find("freezes")==nullptr && !none.toJson().contains("freezes"));

	// Every minute, and one where nothing was played
	AdvisorBench bench = createFrozenSession({30000, 90000, 210000, 270000});
	const QString snare = bench.getTrigger(Pad::SNARE).name;
	const SessionAdvisor::Result result = bench.analyze();
	CHECK_EQUAL(int(result.stalls.size()), 4);
	CHECK_EQUAL(result.stallPeriod, 60000);
	CHECK_EQUAL(int(result.suggestions.size()), 1);
	const SessionAdvisor::Suggestion* pSuggestion = result.find("freezes");
	CHECK(pSuggestion!=nullptr);
	if (pSuggestion && result.stalls.size()==4)
	{
		const SessionAdvisor::Stall& stall = result.stalls[1];
		CHECK(!stall.song.isEmpty() && result.songNames.contains(stall.song)); // Not an exercise
		CHECK(stall.time==90000 && stall.silence==2000 && stall.hitCount==12 && stall.beats==SessionAdvisor::Stall::BEATS_STOPPED && stall.song=="Invented Song");
		CHECK(pSuggestion->group==SessionAdvisor::COMPUTER && pSuggestion->count==4 && pSuggestion->changes.empty() && result.getChanges().empty());
		CHECK(pSuggestion->times==std::vector<int>({30000, 90000, 210000, 270000}) && pSuggestion->sources==QStringList({"Invented Song"}));
		CHECK_EQUAL(pSuggestion->title.toStdString(), "4 freezes: the hits stop, then come all at once");
		CHECK_EQUAL(pSuggestion->evidence.toStdString(), "4 times, the drum kit sent nothing for about 2.0 s, then 12 hits came in the same instant: 48 hits in all. "
			"These hits are not played late, they are received late: the notes missed there are not yours, and no setting of eProDrums corrects it. "
			"The beats of YARG stop at the same time: the whole computer is slowed down, not only the link with the drum kit. "
			"It comes back every 1 min: look for what the computer does at this period.");
	}

	// Two hits of the snare which come together are not a double hit of its pad
	CHECK(result.counts.count("double_hits:"+snare)==0 && result.counts.count("freezes")==1);

	// For an agent
	const QJsonObject json = result.toJson();
	CHECK(json["freezes"].toArray().size()==4 && json["freezes_every_ms"].toInt()==60000 && json["suggestions"][0]["kind"].toString()=="computer");
	CHECK(json["freezes"][0]["at_ms"].toInt()==30000 && json["freezes"][0]["nothing_received_for_ms"].toInt()==2000 && json["freezes"][0]["hits_received_together"].toInt()==12);
	CHECK(json["freezes"][0]["beats_of_yarg"].toString()=="stopped_too" && json["freezes"][0]["song"].toString()=="Invented Song");

	// The time of the computer when the date of the session is known, and only the part which is analyzed
	bench.start = QDateTime(QDate(2026, 12, 29), QTime(21, 40, 0));
	const SessionAdvisor::Result part = bench.analyze(QStringList(), 60000, 100000);
	CHECK_EQUAL(int(part.stalls.size()), 1);
	CHECK(part.stallPeriod==0 && part.find("freezes")!=nullptr);
	if (part.find("freezes"))
	{
		CHECK_EQUAL(part.find("freezes")->title.toStdString(), "1 freeze: the hits stop, then come all at once");
		CHECK_EQUAL(part.find("freezes")->evidence.toStdString(), "The drum kit sent nothing for 2.0 s, then 12 hits came in the same instant. "
			"These hits are not played late, they are received late: the notes missed there are not yours, and no setting of eProDrums corrects it. "
			"The beats of YARG stop at the same time: the whole computer is slowed down, not only the link with the drum kit. "
			"Time of the computer: 21:41:30.");
	}

	// A slow song: YARG is stopped less than two beats
	const SessionAdvisor::Result slow = createFrozenSession({30000, 100000}, true, 750).analyze();
	CHECK_EQUAL(int(slow.stalls.size()), 2);
	CHECK(slow.stalls.size()==2 && slow.stalls[0].beats==SessionAdvisor::Stall::BEATS_STOPPED && slow.stalls[1].beats==SessionAdvisor::Stall::BEATS_STOPPED);

	// YARG goes on: only the drum kit stops
	AdvisorBench link = createFrozenSession({30000, 100000}, false);
	const SessionAdvisor::Result linkResult = link.analyze();
	CHECK_EQUAL(int(linkResult.stalls.size()), 2);
	CHECK(linkResult.stallPeriod==0 && linkResult.find("freezes")!=nullptr);
	if (linkResult.find("freezes"))
	{
		CHECK(linkResult.stalls[0].beats==SessionAdvisor::Stall::BEATS_REGULAR && linkResult.stalls[1].beats==SessionAdvisor::Stall::BEATS_REGULAR);
		CHECK(linkResult.find("freezes")->evidence.contains("The beats of YARG go on meanwhile: look at the link with the drum kit (cable, Bluetooth, driver)."));
		CHECK(!linkResult.find("freezes")->evidence.contains("every"));
	}
}

namespace
{
	/// The beats of a song of YARG which is stopped: the hits are recorded at their right time
	/// @param stops Beginnings, between two beats. The first beats after it are late, then the next one is at its place
	AdvisorBench createLateBeats(const std::vector<int>& stops, int beatTime=450, const QStringList& rhythms=QStringList())
	{
		AdvisorBench bench;
		const int END = 300000;
		bench.messages.push_back(MidiSession::Message{500, MidiSession::STATUS_SONG, 0, 0, "Invented Song"});
		for (int i=0; 1000+i*beatTime<END; ++i)
		{
			int time = 1000+i*beatTime;
			bench.hit(time, i%2 ? Pad::SNARE : Pad::BASS_DRUM, 90);
			bool bLost = false;
			for (int stop : stops)
			{
				const int end = stop+1080;
				if (time>stop && time<=end)
				{
					bLost = time+beatTime<=stop+650; // Only one beat for each time YARG goes on
					time = time<=stop+650 ? stop+650 : end;
				}
			}
			if (!bLost)
			{
				bench.messages.push_back(MidiSession::Message{time, MidiSession::STATUS_BEAT, MidiSession::BEAT_STRONG, MidiSession::SOURCE_YARG, QString()});
			}
		}
		if (!rhythms.isEmpty())
		{
			bench.messages.push_back(MidiSession::Message{1000, MidiSession::STATUS_RHYTHM, 0, 0, "133 4/4"});
		}
		for (int i=0; i<rhythms.size(); ++i)
		{
			bench.messages.push_back(MidiSession::Message{stops[i], MidiSession::STATUS_RHYTHM, 0, 0, rhythms[i]});
		}
		bench.messages.push_back(MidiSession::Message{END, MidiSession::STATUS_SONG, MidiSession::SONG_RESULT, 0, QString()});
		std::stable_sort(bench.messages.begin(), bench.messages.end(), [](const MidiSession::Message& a, const MidiSession::Message& b) {return a.time<b.time;});
		return bench;
	}

	/// Only beats, the first one at 1000 ms
	AdvisorBench createBeats(const std::vector<int>& intervals)
	{
		AdvisorBench bench;
		int time = 1000;
		bench.hit(time, Pad::SNARE, 90);
		for (int interval : intervals)
		{
			bench.messages.push_back(MidiSession::Message{time, MidiSession::STATUS_BEAT, MidiSession::BEAT_STRONG, MidiSession::SOURCE_YARG, QString()});
			time += interval;
		}
		return bench;
	}
}

TEST(advisor, "a freeze of YARG is found in its beats when the hits have their right time")
{
	CHECK(createLateBeats({}).analyze().stalls.empty());

	// With one beat every 450 ms, the ones of 60400 and 60850 are late, the one of 61300 is at its place
	const std::vector<int> stops = {60000, 120000, 240000};
	for (int beatTime : {450, 640, 330})
	{
		std::vector<int> begins; // Just before a beat
		for (int stop : stops)
		{
			begins.push_back(1000+(stop-1000)/beatTime*beatTime-50);
		}
		const SessionAdvisor::Result result = createLateBeats(begins, beatTime).analyze();
		CHECK_EQUAL(int(result.stalls.size()), 3);
		CHECK(std::abs(result.stallPeriod-60000)<=1000);
	}
	const SessionAdvisor::Result result = createLateBeats({60000}).analyze();
	CHECK_EQUAL(int(result.stalls.size()), 1);
	const SessionAdvisor::Suggestion* pSuggestion = result.find("freezes");
	CHECK(pSuggestion!=nullptr);
	if (pSuggestion && result.stalls.size()==1)
	{
		const SessionAdvisor::Stall& stall = result.stalls[0];
		CHECK_EQUAL(stall.time, 61080);
		CHECK_EQUAL(stall.silence, 680);
		CHECK_EQUAL(stall.hitCount, 2);
		CHECK(!stall.bTogether && stall.beats==SessionAdvisor::Stall::BEATS_STOPPED && stall.song=="Invented Song");
		CHECK_EQUAL(pSuggestion->title.toStdString(), "1 freeze: YARG stops, then goes on");
		CHECK_EQUAL(pSuggestion->evidence.toStdString(), "The beats of YARG stopped for 0.7 s. Hits played meanwhile: 2. "
			"YARG can receive these hits late, or lose some of them: the notes missed there are not yours, and no setting of eProDrums corrects it.");
		const QJsonObject json = result.toJson()["freezes"][0].toObject();
		CHECK(json["yarg_stopped_for_ms"].toInt()==680 && json["hits_played_meanwhile"].toInt()==2 && json["beats_of_yarg"].toString()=="stopped_too");
	}

	// Another unit of beat moves the beats. A beat which is lost only changes their count
	CHECK(createLateBeats(stops, 450, {"133 6/8", "133 4/4", "133 6/8"}).analyze().stalls.empty());
	CHECK_EQUAL(int(createLateBeats(stops, 450, {"133 3/4", "133 4/4", "133 3/4"}).analyze().stalls.size()), 3);

	// The ends of the freezes are not precise, and nothing is found during a long time
	const SessionAdvisor::Result distant = createLateBeats({32000, 63100, 96000, 224100}).analyze();
	CHECK_EQUAL(int(distant.stalls.size()), 4);
	CHECK(std::abs(distant.stallPeriod-32000)<=200);

	// Only the part which is analyzed
	CHECK_EQUAL(int(createLateBeats(stops).analyze(QStringList(), 100000, 200000).stalls.size()), 1);
}

TEST(advisor, "the beats of a song which changes are not a freeze")
{
	const std::vector<int> usual(12, 450);
	const auto analyze = [&usual](const std::vector<int>& change, int next)
	{
		std::vector<int> intervals = usual;
		intervals.insert(intervals.end(), change.begin(), change.end());
		intervals.insert(intervals.end(), 12, next);
		return createBeats(intervals).analyze().stalls.size();
	};
	CHECK_EQUAL(int(analyze({1080, 420, 300}, 450)), 1); // A freeze
	CHECK_EQUAL(int(createBeats({474, 462, 462, 473, 462, 473, 462, 474, 462, 1459, 791, 130, 436, 472, 462, 473, 462}).analyze().stalls.size()), 1); // Another one, with the precision of YARG
	CHECK_EQUAL(int(analyze({900}, 450)), 0); // A beat which is not received
	CHECK_EQUAL(int(analyze({700}, 450)), 0); // A longer beat: the next ones are moved
	CHECK_EQUAL(int(analyze({}, 700)), 0); // Slower
	CHECK_EQUAL(int(analyze({500, 560, 640, 740, 860}, 450)), 0); // Slower and slower, then as before
	CHECK_EQUAL(int(analyze({6000, 420, 300}, 450)), 0); // A pause
	for (int pause=600; pause<1500; ++pause)
	{
		CHECK_EQUAL(int(analyze({pause, 446, 454, 447, 452, 449}, 450)), 0); // A short one: the next beats are all moved by the same time
	}
}

TEST(advisor, "what a drummer can play is not a freeze")
{
	// All the limbs together after a silence, with crosstalk on the other pads
	AdvisorBench bench;
	for (int i=0; i<6; ++i)
	{
		const int time = 5000+i*3000;
		for (int padType : {Pad::BASS_DRUM, Pad::SNARE, Pad::RIGHT_CRASH, Pad::RIDE, Pad::TOM1, Pad::TOM2})
		{
			bench.hit(time+padType%3, padType, padType==Pad::TOM1 || padType==Pad::TOM2 ? 30 : 110);
		}
	}
	CHECK(bench.analyze().stalls.empty() && bench.analyze().find("freezes")==nullptr);

	// A pad which sends three hits for one, with other pads
	AdvisorBench buzz;
	for (int i=0; i<6; ++i)
	{
		const int time = 5000+i*3000;
		buzz.hit(time, Pad::SNARE, 120);
		buzz.hit(time+2, Pad::SNARE, 40);
		buzz.hit(time+4, Pad::SNARE, 30);
		buzz.hit(time+1, Pad::BASS_DRUM, 100);
	}
	CHECK(buzz.analyze().stalls.empty());

	// A fast roll after a silence: the hits do not come in the same instant
	AdvisorBench roll;
	for (int i=0; i<12; ++i)
	{
		roll.hit(5000+i*45, Pad::SNARE, 90);
	}
	CHECK(roll.analyze().stalls.empty());
}
