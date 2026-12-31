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
#include "Export.h"
#include "FakeHistory.h"
#include "Players.h"
#include "Ranking.h"
#include "SongHistory.h"
#include "Statistics.h"
#include "Test.h"
#include "YargScores.h"

#include <QtCore/QElapsedTimer>
#include <QtCore/QFile>
#include <QtCore/QFileInfo>
#include <QtCore/QSettings>
#include <QtCore/QTemporaryDir>
#include <QtGui/QImage>
#include <QtWidgets/QApplication>

namespace
{
	Statistics::Attempt createAttempt(const QString& exercise, const QDateTime& date, int right=10, double tempo=100)
	{
		Statistics::Attempt attempt;
		attempt.exercise = exercise;
		attempt.name = exercise;
		attempt.date = date;
		attempt.duration = 60;
		attempt.goal.right = 90;
		attempt.goal.tempo = 80;
		attempt.goal.passCount = 1;
		attempt.played.count = 10;
		attempt.played.right = right;
		attempt.played.tempo = tempo;
		attempt.played.passCount = 1;
		return attempt;
	}

	/// Statistics and players in a temporary folder
	struct PlayersBench
	{
		explicit PlayersBench(const QString& name="here"): settings(dir.filePath("settings.ini"), QSettings::IniFormat)
		{
			CHECK_EQUAL(statistics.open(dir.filePath(name+"/statistics.db")).toStdString(), "");
			pPlayers.reset(new Players(&settings, statistics));
		}

		qint64 add(const QString& name)
		{
			qint64 id = 0;
			CHECK_EQUAL(pPlayers->add(name, &id).toStdString(), "");
			return id;
		}

		void play(qint64 player, const QString& exercise, const QDateTime& date, int right=10, double tempo=100)
		{
			Statistics::Attempt attempt = createAttempt(exercise, date, right, tempo);
			attempt.player = player;
			CHECK_EQUAL(statistics.write(attempt, {}).toStdString(), "");
		}

		/// The file of an export
		QString write(const QString& name, const std::vector<qint64>& players)
		{
			QFile file(dir.filePath(name));
			CHECK(file.open(QIODevice::WriteOnly));
			file.write(statistics.getContent(pPlayers->getExported(players)));
			return file.fileName();
		}

		QTemporaryDir				dir;
		QSettings					settings;
		Statistics					statistics;
		std::unique_ptr<Players>	pPlayers;
	};

	SongResult createResult(const QString& profile)
	{
		SongResult result;
		result.profile = profile;
		return result;
	}
}

TEST(players, "one player has everything, then each one has their own results")
{
	PlayersBench bench;
	Players& rPlayers = *bench.pPlayers;
	Statistics& rStatistics = bench.statistics;
	const QDateTime now = QDateTime::currentDateTime();
	CHECK(!rPlayers.isSeveral() && rPlayers.getCurrent()==1 && rPlayers.hasAllProfiles() && rPlayers.isDefaultName(1));
	CHECK_EQUAL(rPlayers.getOwner(createResult("x")), qint64(1));
	CHECK(!rPlayers.select(Players::GUEST).isEmpty()); // Not alone
	bench.play(1, "a", now.addDays(-1));
	Statistics::Mark mark;
	mark.bDone = true;
	CHECK(rStatistics.setMarks({{"a", mark}}).isEmpty());

	const qint64 sam = bench.add("  Sam  Smith ");
	CHECK(sam>1 && rPlayers.getName(sam)=="Sam Smith" && rPlayers.find("sam smith") && rPlayers.getCurrent()==1);
	CHECK(!rPlayers.add("SAM SMITH").isEmpty() && !rPlayers.add("").isEmpty() && !rPlayers.add(QString(Players::MAX_NAME+1, 'x')).isEmpty() && rPlayers.getPlayers().size()==2);
	CHECK(rPlayers.rename(sam, "Sam").isEmpty() && !rPlayers.rename(1, "sam").isEmpty());
	int changeCount = 0;
	QObject::connect(&rPlayers, &Players::signalPlayer, [&changeCount]() {++changeCount;});
	CHECK(rPlayers.select(sam).isEmpty() && changeCount==1);
	CHECK(rStatistics.getAttempts().empty() && !rStatistics.getMark("a").bDone);
	Statistics::Attempt own = createAttempt("a", now);
	CHECK(rStatistics.write(own, {}).isEmpty());
	CHECK(rStatistics.getAttempts().size()==1 && rStatistics.getAttempts(1).size()==1 && own.player==sam);

	// Nothing is written for the guest
	CHECK(rPlayers.select(Players::GUEST).isEmpty() && rPlayers.isGuest() && rPlayers.getLast()==sam);
	Statistics::Attempt guest = createAttempt("a", now);
	CHECK(!rStatistics.write(guest, {}).isEmpty() && rStatistics.getAttempts().empty() && !rStatistics.setMarks({{"a", mark}}).isEmpty());

	// The guest does not come back when eProDrums starts again
	Players again(&bench.settings, rStatistics);
	CHECK(again.getCurrent()==sam && again.getPlayers().size()==2 && again.getCurrentName()=="Sam");
	rPlayers.setRefusalFunction([]() {return QString("Busy");});
	CHECK(rPlayers.select(1)=="Busy" && rPlayers.remove(sam, 1)=="Busy");
	rPlayers.setRefusalFunction([]() {return QString();});

	// The attempts are given, then the player is removed
	CHECK(rPlayers.giveAttempts({own.id}, 1).isEmpty() && rStatistics.getAttempts(1).size()==2 && rStatistics.getAttempts(sam).empty());
	CHECK(rPlayers.giveAttempts({own.id}, sam).isEmpty());
	CHECK(rPlayers.remove(sam, 1).isEmpty());
	CHECK(!rPlayers.isSeveral() && rPlayers.getCurrent()==1 && rStatistics.getAttempts(1).size()==2 && !rStatistics.getBackups().empty());
	CHECK(!rPlayers.remove(1, Players::GUEST).isEmpty()); // The last one
	const qint64 tom = bench.add("Tom");
	bench.play(tom, "b", now);
	CHECK(rPlayers.remove(tom, Players::GUEST).isEmpty() && rStatistics.getAttempts(1).size()==2);

	rStatistics.close();
	CHECK(rStatistics.open(bench.dir.filePath("here/statistics.db")).isEmpty() && rStatistics.getAttempts(1).size()==2 && rStatistics.getMark(1, "a").bDone);
}

TEST(players, "the profiles of YARG belong to a player")
{
	PlayersBench bench;
	Players& rPlayers = *bench.pPlayers;
	const std::vector<Players::Profile> known = {{"p1", "Alex"}, {"p2", "Sam"}, {"p3", "Guests"}};
	const qint64 sam = bench.add("Sam");
	CHECK_EQUAL(rPlayers.getOwner(createResult("p2")), qint64(1)); // Until somebody else takes it
	CHECK(rPlayers.setProfiles(sam, {known[1]}).isEmpty());
	CHECK(rPlayers.getOwner(createResult("p2"))==sam && rPlayers.getOwner(createResult("p3"))==1);

	// The profiles which already exist stay with the first player, a new one belongs to nobody
	rPlayers.resolveProfiles({}, {});
	CHECK(rPlayers.getOwner(createResult("p4"))==1);
	rPlayers.resolveProfiles(known, known);
	CHECK(rPlayers.find(1)->hasProfile("p1") && rPlayers.find(1)->hasProfile("p3") && !rPlayers.find(1)->hasProfile("p2"));
	CHECK_EQUAL(rPlayers.getOwner(createResult("p4")), qint64(Players::GUEST));
	CHECK(rPlayers.setProfiles(sam, {known[1], known[2]}).isEmpty() && !rPlayers.find(1)->hasProfile("p3"));

	// The removed player: their songs are given too, or belong to nobody even if only one player stays
	const qint64 tom = bench.add("Tom");
	CHECK(rPlayers.setProfiles(tom, {known[2]}).isEmpty() && rPlayers.remove(tom, sam).isEmpty());
	CHECK_EQUAL(rPlayers.getOwner(createResult("p3")), sam);
	CHECK(rPlayers.remove(sam, Players::GUEST).isEmpty());
	CHECK(rPlayers.getOwner(createResult("p2"))==Players::GUEST && rPlayers.getOwner(createResult("p1"))==1 && !rPlayers.hasAllProfiles());
}

TEST(players, "the last player does not receive the songs of the ones who were deleted")
{
	// Alex has all the songs of YARG, Tom has none
	PlayersBench bench;
	const qint64 tom = bench.add("Tom");
	bench.pPlayers->resolveProfiles({{"p1", "Alex"}}, {{"p1", "Alex"}});
	CHECK(bench.pPlayers->remove(1, Players::GUEST).isEmpty());
	for (int i=0; i<2; ++i) // Also after a new start
	{
		CHECK(!bench.pPlayers->isSeveral() && !bench.pPlayers->hasAllProfiles() && bench.pPlayers->getOwner(createResult("p1"))==Players::GUEST);
		bench.pPlayers.reset(new Players(&bench.settings, bench.statistics));
	}
	CHECK(bench.pPlayers->setProfiles(tom, {{"p1", "Alex"}}).isEmpty() && bench.pPlayers->getOwner(createResult("p1"))==tom);
	CHECK(bench.pPlayers->setProfiles(tom, {}).isEmpty() && bench.pPlayers->getOwner(createResult("p1"))==Players::GUEST);

	// Nobody has played YARG until now: the first songs will be the ones of the last player
	PlayersBench other("other");
	const qint64 sam = other.add("Sam");
	CHECK(other.pPlayers->remove(1, Players::GUEST).isEmpty() && other.pPlayers->getOwner(createResult("p1"))==sam);
}

TEST(players, "the guest is not selected at the next start, even if a player is removed")
{
	PlayersBench bench;
	Players& rPlayers = *bench.pPlayers;
	const qint64 sam = bench.add("Sam");
	const qint64 tom = bench.add("Tom");
	CHECK(rPlayers.select(sam).isEmpty() && !rPlayers.takeGuestBefore());
	CHECK(rPlayers.select(Players::GUEST).isEmpty() && rPlayers.remove(tom, sam).isEmpty() && rPlayers.isGuest());
	Players again(&bench.settings, bench.statistics);
	CHECK(again.getCurrent()==sam && again.takeGuestBefore() && !again.takeGuestBefore());
}

TEST(players, "the profiles are not asked for ever when the statistics can't be written")
{
	PlayersBench bench;
	bench.add("Sam");
	int count = 0;
	QObject::connect(bench.pPlayers.get(), &Players::signalChanged, [&]()
	{
		if (++count<10)
		{
			bench.pPlayers->resolveProfiles({{"p1", "Alex"}}, {{"p1", "Alex"}}); // As the history of the songs
		}
	});
	bench.statistics.close();
	bench.pPlayers->resolveProfiles({{"p1", "Alex"}}, {{"p1", "Alex"}});
	CHECK_EQUAL(count, 0);
	CHECK(bench.pPlayers->find(1)->bOthers);
}

TEST(players, "somebody who is nobody here has no songs, even after a player was removed")
{
	PlayersBench bench;
	Players& rPlayers = *bench.pPlayers;
	const qint64 sam = bench.add("Sam");
	CHECK(rPlayers.remove(sam, 1).isEmpty() && rPlayers.find(1)->bOthers); // No song of YARG yet
	rPlayers.keepOwnProfiles({{"me", "Alex"}}, {{"t", "Tom"}}, {{"me", "Alex"}});
	CHECK(rPlayers.getOwner(createResult("me"))==1 && rPlayers.getOwner(createResult("t"))==Players::GUEST);

	// Without any song here, the next ones are theirs, except if somebody was ignored
	PlayersBench other("other");
	other.pPlayers->keepOwnProfiles({}, {{"t", "Tom"}}, {});
	CHECK_EQUAL(other.pPlayers->getOwner(createResult("t")), qint64(Players::GUEST));
	CHECK(!other.pPlayers->hasAllProfiles() && other.pPlayers->getOwner(createResult("me"))==1);
}

TEST(players, "the first player has not played YARG yet: their first songs are theirs, not the ones of a removed player")
{
	const std::vector<Players::Profile> tomOnly = {{"t", "Tom"}};
	const std::vector<Players::Profile> both = {{"t", "Tom"}, {"a", "Alex"}};
	for (const bool bThird : {false, true}) // Alone after the removal, or not
	{
		PlayersBench bench(bThird ? "three" : "two");
		Players& rPlayers = *bench.pPlayers;
		const qint64 tom = bench.add("Tom");
		CHECK(rPlayers.setProfiles(tom, tomOnly).isEmpty());
		if (bThird)
		{
			bench.add("Sam");
		}
		int count = 0;
		QObject::connect(&rPlayers, &Players::signalChanged, [&count]() {++count;});
		rPlayers.resolveProfiles(tomOnly, tomOnly);
		CHECK(count==0 && rPlayers.getOwner(createResult("a"))==1);

		// A profile which is taken away from Tom is not the one of Alex
		CHECK(rPlayers.setProfiles(tom, {}).isEmpty());
		rPlayers.resolveProfiles(tomOnly, tomOnly);
		CHECK(rPlayers.getOwner(createResult("t"))==Players::GUEST && rPlayers.getOwner(createResult("a"))==1);
		CHECK(rPlayers.setProfiles(tom, tomOnly).isEmpty() && rPlayers.getOwner(createResult("t"))==tom);

		// Nor after the removal, also after a new start
		CHECK(rPlayers.remove(tom, Players::GUEST).isEmpty());
		bench.pPlayers.reset(new Players(&bench.settings, bench.statistics));
		Players& rAgain = *bench.pPlayers;
		CHECK(rAgain.isSeveral()==bThird && !rAgain.hasAllProfiles());
		CHECK(rAgain.getOwner(createResult("t"))==Players::GUEST && rAgain.getOwner(createResult("a"))==1);
		rAgain.resolveProfiles(both, both);
		CHECK(rAgain.find(1)->hasProfile("a") && !rAgain.find(1)->hasProfile("t") && rAgain.getOwner(createResult("t"))==Players::GUEST);
		CHECK_EQUAL(rAgain.getOwner(createResult("new")), bThird ? qint64(Players::GUEST) : qint64(1));

		// In another computer too
		std::vector<Statistics::Player> rows = rAgain.getExported({1});
		Players::completeProfiles(rows, both);
		CHECK(!Players::parse(rows[0], 1).hasProfile("t"));

		// The list which is chosen by the user is exactly this one
		CHECK(rAgain.setProfiles(1, {}).isEmpty());
		CHECK_EQUAL(rAgain.getOwner(createResult("a")), qint64(Players::GUEST));
	}
}

TEST(players, "a reset only hides the attempts which were there, even if attempts are removed after it")
{
	const QDateTime now = QDateTime::currentDateTime();
	for (const bool bGuest : {false, true}) // Sam is removed, or their attempts are given to the guest
	{
		PlayersBench bench(bGuest ? "guest" : "removed");
		const qint64 sam = bench.add("Sam");
		for (int i=0; i<3; ++i) {bench.play(1, "a", now.addDays(-3));}
		for (int i=0; i<5; ++i) {bench.play(sam, "b", now.addDays(-2));}
		Statistics::Mark mark;
		mark.lastIgnored = bench.statistics.getAttempts(sam).back().id; // The last one of all the players
		CHECK(bench.statistics.setMarks({{"a", mark}}).isEmpty());
		std::vector<qint64> ids;
		for (const Statistics::Attempt& attempt : bench.statistics.getAttempts(sam)) {ids.push_back(attempt.id);}
		CHECK_EQUAL((bGuest ? bench.pPlayers->giveAttempts(ids, Players::GUEST) : bench.pPlayers->remove(sam, Players::GUEST)).toStdString(), "");
		for (int i=0; i<2; ++i) // Also after a new start
		{
			for (const Statistics::Attempt& attempt : bench.statistics.getAttempts(1)) {CHECK(!bench.statistics.isCounted(attempt));}
			CHECK_EQUAL(bench.statistics.open(bench.dir.filePath(QString(bGuest ? "guest" : "removed")+"/statistics.db")).toStdString(), "");
		}
		bench.play(1, "a", now);
		CHECK_EQUAL(int(bench.statistics.getAttempts(1).size()), 4);
		CHECK(bench.statistics.isCounted(bench.statistics.getAttempts(1).back()));
	}
}

TEST(players, "an attempt which is given by mistake and given back still counts")
{
	const QDateTime now = QDateTime::currentDateTime();
	PlayersBench bench;
	Statistics& rStatistics = bench.statistics;
	const qint64 sam = bench.add("Sam");
	const qint64 tom = bench.add("Tom");
	bench.play(1, "a", now.addDays(-1));
	const qint64 id = rStatistics.getAttempts(1).front().id;
	const auto isCounted = [&]() {return rStatistics.isCounted(*rStatistics.find(id));};
	const auto reset = [&](qint64 player)
	{
		const qint64 previous = bench.pPlayers->getCurrent();
		Statistics::Mark mark;
		mark.lastIgnored = id;
		CHECK(bench.pPlayers->select(player).isEmpty() && rStatistics.setMarks({{"a", mark}}).isEmpty() && bench.pPlayers->select(previous).isEmpty());
	};
	reset(sam);
	CHECK(bench.pPlayers->giveAttempts({id}, sam).isEmpty() && !isCounted());
	CHECK(rStatistics.open(bench.dir.filePath("here/statistics.db")).isEmpty() && !isCounted());
	CHECK(bench.pPlayers->giveAttempts({id}, 1).isEmpty() && isCounted());

	// The one of its own player is not forgotten, whoever has it after them
	reset(1);
	CHECK(!isCounted() && bench.pPlayers->giveAttempts({id}, sam).isEmpty() && !isCounted());
	CHECK(bench.pPlayers->giveAttempts({id}, tom).isEmpty() && !isCounted());
}

TEST(players, "alone again: the next profiles of YARG are theirs, not the ones of the removed player")
{
	const std::vector<Players::Profile> known = {{"a", "Alex"}, {"x", "Friends"}};
	for (const bool bKept : {true, false})
	{
		// Sam was only a try
		PlayersBench bench(bKept ? "kept" : "deleted");
		Players& rPlayers = *bench.pPlayers;
		const qint64 sam = bench.add("Sam");
		rPlayers.resolveProfiles(known, known);
		CHECK(rPlayers.setProfiles(sam, {{"x", "Friends"}}).isEmpty());
		CHECK_EQUAL(rPlayers.getOwner(createResult("next")), qint64(Players::GUEST)); // Two players: not known
		CHECK(rPlayers.remove(sam, bKept ? qint64(1) : qint64(Players::GUEST), known).isEmpty() && !rPlayers.isSeveral());
		CHECK_EQUAL(rPlayers.hasAllProfiles(), bKept);
		CHECK_EQUAL(rPlayers.getOwner(createResult("x")), bKept ? qint64(1) : qint64(Players::GUEST));
		CHECK(rPlayers.getOwner(createResult("a"))==1 && rPlayers.getOwner(createResult("next"))==1);
		Players again(&bench.settings, bench.statistics);
		again.resolveProfiles({{"a", "Alex"}, {"x", "Friends"}, {"next", "Alex Elite"}}, {{"a", "Alex"}, {"x", "Friends"}, {"next", "Alex Elite"}});
		CHECK(again.getOwner(createResult("next"))==1 && again.getOwner(createResult("other"))==1);
	}

	// A profile which belonged to nobody stays without a player
	PlayersBench nobody("nobody");
	const qint64 sam = nobody.add("Sam");
	CHECK(nobody.pPlayers->setAllProfiles({{1, {{"a", "Alex"}}}, {sam, {}}}).isEmpty());
	CHECK(nobody.pPlayers->remove(sam, 1, known).isEmpty());
	CHECK(nobody.pPlayers->getOwner(createResult("x"))==Players::GUEST && nobody.pPlayers->getOwner(createResult("next"))==1);

	// The first question with one person: "Nobody" for the profile of the friends
	PlayersBench alone("alone");
	CHECK_EQUAL(alone.pPlayers->keepOwnProfiles({{"a", "Alex"}}, {{"x", "Friends"}}, {{"a", "Alex"}}).toStdString(), "");
	CHECK(alone.pPlayers->getOwner(createResult("x"))==Players::GUEST && alone.pPlayers->getOwner(createResult("next"))==1);
}

TEST(players, "a removed player whose profiles can't be given stays")
{
	PlayersBench bench;
	Players& rPlayers = *bench.pPlayers;
	const qint64 tom = bench.add("Tom");
	bench.add("Sam");
	CHECK(rPlayers.setAllProfiles({{1, {{"a", "Alex"}}}, {tom, {{"t", "Tom"}}}}).isEmpty());
	sqlite3* pDatabase = nullptr;
	CHECK_EQUAL(sqlite3_open(bench.dir.filePath("here/statistics.db").toUtf8().constData(), &pDatabase), SQLITE_OK);
	const auto run = [pDatabase](const char* pSql) {CHECK_EQUAL(sqlite3_exec(pDatabase, pSql, nullptr, nullptr, nullptr), SQLITE_OK);};
	run("CREATE TRIGGER refused BEFORE INSERT ON players WHEN NEW.id=1 BEGIN SELECT RAISE(ABORT, 'refused'); END;");
	CHECK(!rPlayers.remove(tom, 1).isEmpty());
	CHECK(rPlayers.find(tom) && rPlayers.getOwner(createResult("t"))==tom && rPlayers.getPlayers().size()==3);

	// The other way round: the profiles can be written, but the player can't be removed
	run("DROP TRIGGER refused; CREATE TRIGGER refused BEFORE DELETE ON players BEGIN SELECT RAISE(ABORT, 'refused'); END;");
	CHECK(!rPlayers.remove(tom, 1).isEmpty());
	CHECK(rPlayers.find(tom) && rPlayers.getOwner(createResult("t"))==tom && !rPlayers.find(1)->hasProfile("t"));
	run("DROP TRIGGER refused;");
	sqlite3_close(pDatabase);
	CHECK(rPlayers.remove(tom, 1).isEmpty() && !rPlayers.find(tom) && rPlayers.getOwner(createResult("t"))==1);
}

TEST(players, "the copy which is made before a removal is the one of before")
{
	for (const bool bAlone : {false, true})
	{
		PlayersBench bench(bAlone ? "alone" : "several");
		Players& rPlayers = *bench.pPlayers;
		const qint64 tom = bench.add("Tom");
		if (!bAlone)
		{
			bench.add("Sam");
		}
		CHECK(rPlayers.setAllProfiles({{1, {{"a", "Alex"}}}, {tom, {{"t", "Tom"}}}}).isEmpty());
		bench.play(tom, "x", QDateTime::currentDateTime());
		CHECK(rPlayers.remove(tom, 1).isEmpty() && rPlayers.getOwner(createResult("t"))==1);
		const std::vector<Statistics::Backup> backups = bench.statistics.getBackups();
		CHECK(!backups.empty());
		CHECK_EQUAL(bench.statistics.restore(backups.front().path).toStdString(), "");
		rPlayers.reload(1);
		CHECK(rPlayers.find(tom) && rPlayers.getOwner(createResult("t"))==tom && rPlayers.getOwner(createResult("a"))==1);
		CHECK(rPlayers.find(1)->profiles.size()==1 && rPlayers.getOwner(createResult("next"))==Players::GUEST);
	}
}

TEST(players, "an import is not a song of this computer: the first one which is played here is mine")
{
	const std::vector<Players::Profile> old = {{"old", "Alex"}};
	PlayersBench bench;
	Players& rPlayers = *bench.pPlayers;
	const qint64 sam = bench.add("Sam");
	rPlayers.resolveProfiles(old, {});
	CHECK(rPlayers.find(1)->hasProfile("old") && rPlayers.getOwner(createResult("here"))==1);
	rPlayers.resolveProfiles({{"old", "Alex"}, {"here", "Alex"}}, {{"here", "Alex"}});
	CHECK(rPlayers.getOwner(createResult("here"))==1 && rPlayers.getOwner(createResult("next"))==Players::GUEST);

	// The same after an import of somebody else, who is a new player or the only one who has played here
	CHECK(rPlayers.keepOwnProfiles(old, {}, {}).isEmpty() && rPlayers.getOwner(createResult("next"))==1);
	CHECK(rPlayers.setProfiles(sam, {{"s", "Sam"}}).isEmpty());
	rPlayers.resolveProfiles({{"old", "Alex"}, {"s", "Sam"}}, {{"s", "Sam"}});
	CHECK(rPlayers.getOwner(createResult("next"))==1);
	CHECK(rPlayers.keepOwnProfiles(old, {}, old).isEmpty() && rPlayers.getOwner(createResult("next"))==Players::GUEST);
}

TEST(players, "alone: all the profiles can be taken back")
{
	PlayersBench bench;
	Players& rPlayers = *bench.pPlayers;
	const qint64 tom = bench.add("Tom");
	CHECK(rPlayers.setAllProfiles({{1, {{"a", "Alex"}}}, {tom, {{"t", "Tom"}}}}).isEmpty());
	CHECK(!rPlayers.takeAllProfiles().isEmpty() && rPlayers.getOwner(createResult("t"))==tom && !rPlayers.isQuestionAnswered()); // Not alone
	CHECK(rPlayers.remove(tom, Players::GUEST).isEmpty() && rPlayers.getOwner(createResult("t"))==Players::GUEST);
	CHECK(rPlayers.takeAllProfiles().isEmpty() && rPlayers.hasAllProfiles() && rPlayers.isQuestionAnswered());
	CHECK(Players(&bench.settings, bench.statistics).getOwner(createResult("t"))==1);
}

TEST(players, "the new players of an import never have the same name")
{
	PlayersBench bench;
	Players& rPlayers = *bench.pPlayers;
	bench.add("Drums");
	const QString longName(Players::MAX_NAME, 'x');
	const std::vector<Statistics::Player>& rows = rPlayers.createRows({{"1", "Drums"}, {"2", "drums"}, {"3", ""}, {"4", longName}, {"5", longName}});
	QStringList names;
	for (const Statistics::Player& row : rows) {names << row.name;}
	CHECK_EQUAL(names.mid(0, 3).join(",").toStdString(), "Drums,drums 2,Player 3");
	Statistics::PlayerMap map;
	for (const Statistics::Player& row : rows) {map[row.id] = rPlayers.createRow(row);}
	map[100].id = 1; // Somebody here keeps their name
	rPlayers.setFreeNames(map);
	CHECK(map[100].id==1 && map[100].name.isEmpty());
	map.erase(100);
	for (const auto& player : map) {bench.add(player.second.name);} // Each one is possible
	CHECK_EQUAL(int(rPlayers.getPlayers().size()), 7);
}

TEST(players, "the setlist of a removed player goes on with the one who receives it")
{
	const QTemporaryDir dir;
	for (const qint64 receiver : {qint64(1), qint64(3)}) // The current player, or another one
	{
		SongHistory history;
		CHECK(history.open(dir.filePath(QString("songs%1.db").arg(receiver))).isEmpty());
		const auto getOwner = [](const SongResult&) {return qint64(1);};
		SongHistory::Setlist setlist;
		setlist.id = "s";
		setlist.name = "Evening";
		for (const char* szSong : {"a", "b", "c"})
		{
			SongHistory::Setlist::Item item;
			item.songId = szSong;
			setlist.items.push_back(item);
		}

		// The receiver has played one of its songs another time, Sam is at the second one
		history.setPlayer(receiver, getOwner);
		setlist.items[2].percent = 50;
		history.setSetlist(setlist);
		history.setPlayer(2, getOwner);
		SongHistory::Setlist started = *history.findSetlist("s");
		started.bStarted = true;
		started.items[0].percent = 90;
		history.setSetlist(started);
		history.setPlayer(1, getOwner);
		history.removePlayer(2, receiver);
		history.setPlayer(receiver, getOwner);
		const SongHistory::Setlist* pSetlist = history.findSetlist("s");
		CHECK(pSetlist->bStarted && pSetlist->getNext()==1 && pSetlist->items[0].percent==90 && pSetlist->items[2].percent<0);

		// Both have started it: the best results. Nothing is left to play
		history.setPlayer(4, getOwner);
		started = *history.findSetlist("s");
		started.bStarted = true;
		started.items[1].percent = started.items[2].percent = 70;
		history.setSetlist(started);
		history.setPlayer(1, getOwner);
		history.removePlayer(4, receiver);
		history.setPlayer(receiver, getOwner);
		pSetlist = history.findSetlist("s");
		CHECK(!pSetlist->bStarted && pSetlist->items[0].percent==90 && pSetlist->items[1].percent==70);
	}
}

TEST(players, "a result of an exercise is only exported with its player")
{
	const auto getNames = [](const std::vector<qint64>& players)
	{
		Export::List items = Export::find({}, QString(), {{"Alex", "1", 1}, {"Sam", "2", 2}, {"Old", "3"}}, QDateTime::currentDateTime());
		Export::keepPlayers(items, players);
		QStringList names;
		for (const Export::Item& item : items) {names << item.name;}
		names.sort();
		return names.join(" ").toStdString();
	};
	CHECK_EQUAL(getNames({1}), std::string("Exercises/Alex.exercise Exercises/Old.exercise"));
	CHECK_EQUAL(getNames({1, 2}), std::string("Exercises/Alex.exercise Exercises/Old.exercise Exercises/Sam.exercise"));
}

TEST(players, "the picture is a small copy of the one of the user")
{
	PlayersBench bench;
	Players& rPlayers = *bench.pPlayers;
	CHECK_EQUAL(Players::getPictureKeys().size(), 30);
	for (const QString& key : Players::getPictureKeys())
	{
		const QImage image = rPlayers.getPixmap(Players::Picture{key, QString(), QRectF()}, "Sam", 48, 2).toImage();
		CHECK(image.width()==96 && qAlpha(image.pixel(0, 0))==0 && qAlpha(image.pixel(48, 48))==255);
	}
	QImage photo(3000, 2000, QImage::Format_RGB32);
	photo.fill(Qt::red);
	const QString path = bench.dir.filePath("photo.png");
	CHECK(photo.save(path));
	Players::Picture picture;
	picture.key = Players::Picture::OWN;
	CHECK_EQUAL(rPlayers.importPicture(path, picture.file).toStdString(), "");
	const QImage copy = rPlayers.readPicture(picture.file);
	CHECK(copy.width()==Players::PICTURE_SIZE && copy.height()<Players::PICTURE_SIZE && QFile::exists(path));
	picture.crop = Players::getDefaultCrop(copy.size());
	CHECK(std::abs(picture.crop.width()*copy.width()-picture.crop.height()*copy.height())<2 && picture.crop.left()>0 && picture.crop.right()<1);
	CHECK(rPlayers.setPicture(1, picture).isEmpty() && rPlayers.isPictureChosen(1));
	CHECK(QColor(rPlayers.getPixmap(1, 28, 1).toImage().pixel(14, 14)).red()>240); // A JPEG file

	// Never in an export: a letter instead
	const Players::Player exported = Players::parse(rPlayers.getExported({1}).front(), 1);
	CHECK(exported.picture.key==Players::Picture::INITIAL && exported.picture.file.isEmpty());

	// A picture which is only tried is removed, the other one is kept
	QString tried;
	CHECK(rPlayers.importPicture(path, tried).isEmpty() && !rPlayers.readPicture(tried).isNull());
	rPlayers.removeUnusedPictures();
	CHECK(rPlayers.readPicture(tried).isNull() && !rPlayers.readPicture(picture.file).isNull());

	QFile text(bench.dir.filePath("IMG_1.HEIC"));
	CHECK(text.open(QIODevice::WriteOnly) && text.write("ftypheic")>0);
	text.close();
	CHECK(rPlayers.importPicture(text.fileName(), tried).contains("HEIC") && !rPlayers.importPicture(bench.dir.filePath("missing.png"), tried).isEmpty());
}

TEST(players, "the players of an export are found here, or created")
{
	const QDateTime now = QDateTime::currentDateTime();
	PlayersBench other("other");
	CHECK(other.pPlayers->rename(1, "Alex").isEmpty());
	const qint64 otherSam = other.add("Sam");
	CHECK(other.pPlayers->setAllProfiles({{1, {{"p1", "Alex"}}}, {otherSam, {{"p2", "Sam"}}}}).isEmpty());
	other.play(1, "a", now.addDays(-2));
	other.play(otherSam, "a", now.addDays(-1));
	other.play(otherSam, "b", now);
	const QString both = other.write("both.db", {1, otherSam});
	const QString onlySam = other.write("sam.db", {otherSam});

	// Only the chosen players are in the file
	{
		Statistics file;
		CHECK(file.open(onlySam).isEmpty() && file.getPlayers().size()==1 && file.getPlayers().front().name=="Sam" && file.getAttempts(file.getPlayers().front().id).size()==2 && !file.findPlayer(1));
	}

	// One player here: the same person as the one with the same name, or the only one of the file
	PlayersBench bench;
	CHECK(bench.pPlayers->rename(1, "Sam").isEmpty());
	Statistics::Import found;
	CHECK(bench.statistics.import(both, found, false).isEmpty());
	CHECK(found.players.size()==2 && found.counts[1]==1 && found.counts[otherSam]==2 && found.attemptCount==3);
	Statistics::PlayerMap map = bench.pPlayers->propose(found.players);
	CHECK(map[1].id==0 && map[1].name=="Alex" && map[otherSam].id==1);
	Statistics::Import done;
	CHECK(bench.statistics.import(both, done, true, map).isEmpty());
	bench.pPlayers->reload(bench.pPlayers->getCurrent());
	bench.pPlayers->addProfiles(done.players, map);
	const Players::Player* pAlex = bench.pPlayers->find("Alex");
	CHECK(pAlex && pAlex->hasProfile("p1") && bench.statistics.getAttempts(pAlex->id).size()==1 && bench.statistics.getAttempts(1).size()==2);
	CHECK(bench.pPlayers->find(1)->hasProfile("p2"));

	// Given twice: nothing new, even if an attempt was given to another player meanwhile
	CHECK(bench.pPlayers->giveAttempts({bench.statistics.getAttempts(1).front().id}, pAlex->id).isEmpty());
	CHECK(bench.statistics.import(both, done, true, bench.pPlayers->propose(done.players)).isEmpty() && done.attemptCount==0 && done.knownCount==3);

	// A player of the file can be skipped
	PlayersBench third("third");
	CHECK(third.statistics.import(both, done, true, {{otherSam, Statistics::Player{1, "", ""}}}).isEmpty());
	CHECK(done.attemptCount==2 && third.statistics.getAttempts(1).size()==2 && third.statistics.getPlayers().size()==1);

	// The only player of a computer has all the profiles of its songs
	PlayersBench alone("alone");
	std::vector<Statistics::Player> rows = alone.pPlayers->getExported({1});
	Players::completeProfiles(rows, {{"p8", "Me"}, {"p9", "Me Elite"}});
	CHECK_EQUAL(int(Players::parse(rows.front(), 1).profiles.size()), 2);
}

TEST(players, "the first versions of the file have one player")
{
	PlayersBench bench;
	bench.play(1, "a", QDateTime::currentDateTime());
	Statistics::Mark mark;
	mark.bDone = true;
	CHECK(bench.statistics.setMarks({{"a", mark}}).isEmpty());
	bench.statistics.close();
	const QString path = bench.dir.filePath("here/statistics.db");
	sqlite3* pDatabase = nullptr;
	CHECK_EQUAL(sqlite3_open(path.toUtf8().constData(), &pDatabase), SQLITE_OK);
	CHECK_EQUAL(sqlite3_exec(pDatabase, "DROP TABLE players; ALTER TABLE attempts DROP COLUMN player; ALTER TABLE objectives DROP COLUMN player;"
		"DROP TABLE player_marks; CREATE TABLE marks (exercise TEXT PRIMARY KEY, done INTEGER NOT NULL, last_ignored INTEGER NOT NULL); INSERT INTO marks VALUES ('a', 1, 0); PRAGMA user_version=3;", nullptr, nullptr, nullptr), SQLITE_OK);
	sqlite3_close(pDatabase);
	CHECK_EQUAL(bench.statistics.open(path).toStdString(), "");
	CHECK(bench.statistics.getPlayers().size()==1 && bench.statistics.getAttempts(1).size()==1 && bench.statistics.getMark(1, "a").bDone && bench.statistics.getBackups().size()==1);
	bench.pPlayers->reload(bench.pPlayers->getCurrent());
	CHECK(bench.pPlayers->getPlayers().size()==1 && bench.pPlayers->hasAllProfiles());
}

TEST(players, "the songs of YARG are read with their profile, and the export has only the ones of its player")
{
	const QTemporaryDir dir;
	const QString edition = dir.filePath("yarg");
	Scores scores(edition, true);
	const auto add = [&scores](int minute, const char* szName, const char* szProfile, const char* szProfileName, double percent)
	{
		scores.add(QDateTime(QDate(2026, 5, 2), QTime(20, minute)), szName, {QString("21, 4, 1000, 5, 90, 10, 0, 0, %1").arg(percent)});
		scores.setProfile(szProfile, szProfileName);
	};
	add(0, "One", "p1", "Alex", 0.8);
	add(5, "One", "p2", "Sam", 0.9);
	add(10, "Two", "p1", "Alex", 0.7);
	const std::vector<SongResult>& results = SongResult::readAll({edition});
	CHECK(results.size()==3 && std::count_if(results.begin(), results.end(), [](const SongResult& result) {return result.profile=="p1" && result.profileName=="Alex";})==2);

	SongHistory history;
	CHECK(history.open(dir.filePath("songs.db")).isEmpty());
	const auto getOwner = [](const SongResult& result) {return result.profile=="p1" ? qint64(1) : result.profile=="p2" ? qint64(2) : qint64(0);};
	history.setPlayer(1, getOwner);
	history.refresh({edition});
	QElapsedTimer timer;
	timer.start();
	while (!history.isRead() && timer.elapsed()<5000) {QApplication::processEvents(QEventLoop::AllEvents, 5);}
	CHECK(history.isRead() && history.getData().plays.size()==2 && history.getPlays(2).size()==1);
	history.setPlayer(2, getOwner);
	CHECK(history.getData().plays.size()==1 && history.getPlays(1).size()==2);
	history.setPlayer(Players::GUEST, getOwner);
	CHECK(history.getData().plays.empty());
	const auto acceptAll = [](const SongHistory::Play&) {return true;};
	CHECK(history.findLastPlay(acceptAll) && history.findLastPlay(acceptAll)->result.date.time()==QTime(20, 10)); // Of everybody
	CHECK(!history.findLastPlay([](const SongHistory::Play&) {return false;}));
	int changeCount = 0;
	QObject::connect(&history, &SongHistory::signalChanged, [&changeCount]() {++changeCount;});
	history.removePlayer(3, 1);
	CHECK_EQUAL(changeCount, 1); // The setlists on the screen
	const std::vector<SongHistory::Profile>& profiles = history.getProfiles();
	CHECK(profiles.size()==2 && profiles[0].name=="Alex" && profiles[0].playCount==2 && profiles[1].name=="Sam"); // The one who has played the most first

	// The file of the scores of Sam does not know Alex
	const QByteArray content = SongResult::exportScores(edition, results, [](const SongResult& result) {return result.profile=="p2";});
	CHECK(!content.isEmpty() && !content.contains("Alex"));
	const QString copy = dir.filePath("copy/scores");
	QDir().mkpath(copy);
	QFile file(copy+"/scores.db");
	CHECK(file.open(QIODevice::WriteOnly) && file.write(content)==content.size());
	file.close();
	const std::vector<SongResult>& exported = SongResult::readAll({dir.filePath("copy")});
	CHECK(exported.size()==1 && exported[0].profileName=="Sam");
}

TEST(players, "the ranking counts days, records and goals")
{
	const QDate today(2026, 6, 30); // A Tuesday
	FakeHistory alex, sam;
	for (FakeHistory* pHistory : {&alex, &sam}) {pHistory->addSong("A", "Rock", 3, 120);}
	alex.addPlay("A", 8, 80);
	alex.addPlay("A", 1, 85); // A record
	alex.addPlay("A", 1, 90); // The same song on the same day counts once
	alex.addPlay("A", 0, 70);
	sam.addPlay("A", 9, 95);
	sam.addPlay("A", 0, 95);
	const QDateTime noon(today, QTime(12, 0));
	std::vector<Statistics::Attempt> alexAttempts, samAttempts = {createAttempt("e", noon.addDays(-2), 5, 90), createAttempt("e", noon, 10, 90), createAttempt("e", noon.addSecs(60), 10, 100)};
	alexAttempts.push_back(createAttempt("e", noon, 10, 80));
	const std::vector<Statistics::ObjectiveRow> objectives;
	const std::vector<Ranking::Input> inputs = {{1, &sam.data.plays, &samAttempts, &objectives}, {2, &alex.data.plays, &alexAttempts, &objectives}};
	const Ranking ranking = Ranking::create(inputs, alex.data, today.addDays(-6), today, today);
	CHECK_EQUAL(int(ranking.lines.size()), 2);
	const Ranking::Line& first = ranking.lines[0];
	const Ranking::Line& second = ranking.lines[1];
	CHECK(first.player==1 && first.days==2 && first.goals==1 && first.records==1 && first.rank==1); // Two days ago: played, not reached
	CHECK(second.player==2 && second.days==2 && second.records==1 && second.goals==1);
	CHECK_EQUAL(second.rank, 1); // The same points

	// The last finished week with both of them is the one of the 22nd: one day each
	CHECK(ranking.weeksWon.size()==2 && ranking.weeksWon.at(1)==ranking.weeksWon.at(2));
	CHECK(ranking.songs.size()==1 && ranking.songs[0].results[0].player==1 && ranking.songs[0].results[0].value==95 && ranking.songs[0].results[1].value==90);
	CHECK(ranking.exercises.size()==1 && ranking.exercises[0].results[0].value==100 && ranking.exercises[0].results[1].value==80);

	// Another speed or another difficulty is another song
	SongResult mode = alex.data.plays[0].result;
	CHECK_EQUAL(int(Ranking::compareSong(inputs, "A", mode).results.size()), 2);
	mode.speed = 1.5f;
	CHECK(Ranking::compareSong(inputs, "A", mode).results.empty());
	CHECK(Ranking::create(inputs, alex.data, today.addDays(-60), today.addDays(-30), today).isEmpty());
}
