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
#include "SongResult.h"
#include "Test.h"
#include "YargCareer.h"
#include "YargCareerChooser.h"
#include "YargCareerFile.h"
#include "YargCareerLevels.h"
#include "YargCareerPictures.h"
#include "YargCareerTraining.h"
#include "YargCareers.h"
#include "YargScores.h"

#include <QtCore/QDir>
#include <QtCore/QElapsedTimer>
#include <QtCore/QFile>
#include <QtCore/QJsonArray>
#include <QtCore/QJsonDocument>
#include <QtCore/QJsonObject>
#include <QtCore/QSet>
#include <QtCore/QTemporaryDir>
#include <QtGui/QImage>

#include <iostream>

namespace
{
	const char* const STYLES[] = {"Rock", "Metal", "Pop", "Punk", "Funk"};

	/// Songs of all the difficulties, three for each artist. The hard ones have double pedal, one in four has triplets
	SongHistory::Data createLibrary(int count)
	{
		FakeHistory history;
		for (int i=0; i<count; ++i)
		{
			const QString title = QString("Song %1").arg(i, 4, 10, QChar('0'));
			history.addSong(title, STYLES[i%5], i%7, 80+(i*37)%120, 120+(i*53)%300);
			SongHistory::Song& rSong = history.data.songs[title];
			rSong.artist = QString("Artist %1").arg(i/3);
			rSong.year = QString::number(1970+i%50);
			rSong.path = "D:/Songs/"+title;
			rSong.checksum = QByteArray::number(i);
			for (int technique=0; technique<SongTechniques::COUNT; ++technique) {rSong.techniques.set(technique, 0);}
			rSong.techniques.set(SongTechniques::DOUBLE_PEDAL, i%7>=4 ? 50 : 0);
			rSong.techniques.set(SongTechniques::TRIPLETS, i%4==0 ? 80 : 0);
		}
		return history.data;
	}

	QJsonObject readObject(const QString& path)
	{
		QFile file(path);
		return file.open(QIODevice::ReadOnly) ? QJsonDocument::fromJson(file.readAll()).object() : QJsonObject();
	}

	void writeObject(const QString& path, const QJsonObject& object)
	{
		QDir().mkpath(QFileInfo(path).path());
		QFile file(path);
		CHECK(file.open(QIODevice::WriteOnly));
		file.write(QJsonDocument(object).toJson());
	}

	/// Two tiers of two songs
	YargCareer createSmallCareer()
	{
		YargCareer career;
		career.id = YargCareer::createId();
		career.name = QString::fromUtf8("My first car\xC3\xA9""er of the year");
		for (int i=0; i<2; ++i)
		{
			YargCareer::Tier tier;
			tier.id = YargCareer::createId();
			for (int j=0; j<2; ++j)
			{
				YargCareer::Song song;
				song.songId = song.title = QString("Song %1").arg(2*i+j);
				song.artist = "Band";
				song.length = 180;
				song.checksum = QByteArray::fromHex(i+j==0 ? QByteArray("0a1b") : QByteArray::number(10+2*i+j));
				tier.songs.push_back(song);
			}
			career.tiers.push_back(tier);
		}
		return career;
	}
}

TEST(yargcareer, "songs from the easiest to the hardest")
{
	const SongHistory::Data data = createLibrary(700);
	const SongAnalysis::TechniqueLevels levels(data);
	YargCareer career;
	const YargCareerChooser chooser(data, levels, career.criteria, {});
	CHECK_EQUAL(chooser.getCount(), 700);
	CHECK_EQUAL(chooser.getCounts()[3], 100);
	chooser.choose(career, 5);
	CHECK_EQUAL(int(career.tiers.size()), 6);
	CHECK_EQUAL(career.getSongCount(), 30);
	QSet<QString> artists;
	QSet<QString> ids;
	double previous = -1;
	for (size_t i=0; i<career.tiers.size(); ++i)
	{
		CHECK_EQUAL(int(career.tiers[i].songs.size()), 5);
		ids.insert(career.tiers[i].id);
		for (const YargCareer::Song& song : career.tiers[i].songs) {artists.insert(song.artist);}
		const YargCareer::Numbers numbers = career.getNumbers(data, levels, int(i));
		CHECK(numbers.drums>=previous);
		CHECK(std::abs(numbers.drums-(1+0.8*double(i)))<0.6);
		CHECK(numbers.styles.size()>=3);
		previous = numbers.drums;
	}
	CHECK_EQUAL(int(artists.size()), 30);
	CHECK_EQUAL(int(ids.size()), 6);
	CHECK_EQUAL(career.getTierName(0).toStdString(), std::string("Warm-up"));
	CHECK_EQUAL(career.getTierName(5).toStdString(), std::string("Final"));
	CHECK_EQUAL(career.getUnlockCount(0), 0);
	CHECK_EQUAL(career.getUnlockCount(2), 30);
	career.unlock = YargCareer::FINISHED_SONGS;
	CHECK_EQUAL(career.getUnlockCount(2), 8);

	// The same seed gives the same songs, another one other songs
	YargCareer same;
	chooser.choose(same, 5);
	YargCareer other;
	chooser.choose(other, 1234);
	int sameCount = 0;
	for (size_t i=0; i<6; ++i)
	{
		for (size_t j=0; j<5; ++j)
		{
			CHECK(same.tiers[i].songs[j].songId==career.tiers[i].songs[j].songId);
			sameCount += career.contains(other.tiers[i].songs[j].songId);
		}
	}
	CHECK(sameCount<15);

	// The songs of the user stay, the tiers too: a tier less puts its song in the last one
	career.tiers[1].songs[2].bChosen = true;
	career.tiers[5].songs[0].bChosen = true;
	const QString second = career.tiers[1].songs[2].songId;
	const QString last = career.tiers[5].songs[0].songId;
	const QString tierId = career.tiers[1].id;
	career.tierCount = 4;
	chooser.choose(career, 77);
	const auto isIn = [&career](size_t tier, const QString& id) {const auto& songs = career.tiers[tier].songs; return std::any_of(songs.begin(), songs.end(), [&id](const YargCareer::Song& song) {return song.songId==id;});};
	CHECK_EQUAL(int(career.tiers.size()), 4);
	CHECK(isIn(1, second) && isIn(3, last) && career.tiers[1].id==tierId);
	CHECK_EQUAL(career.getSongCount(), 20);

	// Another song instead of one
	const SongHistory::Song* pSong = chooser.findOne(career, 0, 1, {career.tiers[0].songs[1].songId});
	CHECK(pSong && !career.contains(pSong->id) && pSong->drums<=2);
	CHECK(!chooser.findOne(career, 9, 0, {}));

	// Saved, then read
	career.criteria.moreStyles = QStringList{"Metal"};
	career.criteria.techniques[SongTechniques::FILLS] = YargCareer::AVOID;
	career.criteria.minTempo = 90;
	career.name = "Saved";
	const YargCareer copy = YargCareer::fromJson(career.toJson());
	CHECK(copy.toJson()==career.toJson());
	CHECK(copy.tiers[1].songs[0].checksum==career.tiers[1].songs[0].checksum);
	CHECK(copy.criteria.getTexts()==QStringList({"Avoid: Fills", "More Metal", "from 90 bpm"}));
}

TEST(yargcareer, "what the user wants and does not want")
{
	SongHistory::Data data = createLibrary(1400);
	const SongAnalysis::TechniqueLevels levels(data);
	YargCareer career;
	career.criteria.techniques[SongTechniques::TRIPLETS] = YargCareer::WORK_ON;
	career.criteria.techniques[SongTechniques::DOUBLE_PEDAL] = YargCareer::AVOID;
	career.criteria.workCount = 4;
	career.criteria.minTempo = 90;
	career.criteria.maxTempo = 180;
	career.criteria.maxLength = 6;
	career.criteria.minYear = 1980;
	career.criteria.refusedStyles = QStringList{"pop"};
	const std::vector<YargRefusal> refusals = {{"Song 0001", "Song 0001", "Artist 0"}, {QString(), QString(), "artist 2"}};
	YargCareerChooser(data, levels, career.criteria, refusals).choose(career, 3);
	CHECK_EQUAL(career.getSongCount(), 30);
	for (size_t i=0; i<career.tiers.size(); ++i)
	{
		const YargCareer::Numbers numbers = career.getNumbers(data, levels, int(i));
		CHECK(i>=4 || numbers.workCount>=4); // All the songs which are hard enough for the last tiers have a double pedal
		for (const YargCareer::Song& song : career.tiers[i].songs)
		{
			const SongHistory::Song& item = data.songs[song.songId];
			CHECK_EQUAL(item.techniques.get(SongTechniques::DOUBLE_PEDAL), 0);
			CHECK(item.style!="Pop" && item.tempo>=90 && item.tempo<=180 && item.length<=360 && item.year.toInt()>=1980);
			CHECK(song.songId!="Song 0001" && song.artist!="Artist 2");
		}
	}

	// One style first, and the tempo which goes up
	career = YargCareer();
	career.criteria.moreStyles = QStringList{"Metal"};
	career.criteria.bTempoUp = true;
	YargCareerChooser(data, levels, career.criteria, {}).choose(career, 3);
	int metalCount = 0;
	for (const YargCareer::Tier& tier : career.tiers)
	{
		for (const YargCareer::Song& song : tier.songs) {metalCount += data.songs[song.songId].style=="Metal";}
	}
	CHECK(metalCount>=18);
	const auto getTempo = [&](int tier) {const YargCareer::Numbers numbers = career.getNumbers(data, levels, tier); return (numbers.minTempo+numbers.maxTempo)/2;};
	CHECK(getTempo(0)+30<getTempo(5));

	// Already played or not, and two versions of a song
	SongHistory::Song live = data.songs["Song 0003"];
	live.id = "Song 0003 live";
	live.title = "SONG 0003 (Live)";
	live.checksum = "live";
	data.songs[live.id] = live;
	FakeHistory plays;
	plays.addPlay("Song 0003 live", 3, 95);
	plays.addPlay("Song 0010", 3, 95);
	data.plays = plays.data.plays;
	career = YargCareer();
	CHECK_EQUAL(YargCareerChooser(data, levels, career.criteria, {}).getCount(), 1400);
	career.criteria.kind = SongAnalysis::PLAYED;
	YargCareerChooser(data, levels, career.criteria, {}).choose(career, 3);
	CHECK_EQUAL(career.getSongCount(), 2); // Less than what is asked, and no endless loop
	CHECK(career.contains("Song 0003 live") && career.contains("Song 0010"));
	career.criteria.kind = SongAnalysis::NOT_PLAYED;
	CHECK_EQUAL(YargCareerChooser(data, levels, career.criteria, {}).getCount(), 1399);

	// Files which YARG can not find
	data.songs["Song 0004"].checksum.clear();
	data.songs["Song 0005"].path.clear();
	data.songs["Song 0006"].drums = -1;
	CHECK_EQUAL(YargCareerChooser(data, levels, YargCareer::Criteria(), {}).getCount(), 1397);
}

TEST(yargcareer, "the songs that the user likes do not make the end easier")
{
	SongHistory::Data data = createLibrary(700);
	for (auto& rSong : data.songs)
	{
		if (rSong.second.drums>=5 && rSong.second.style=="Metal") {rSong.second.style = "Rock";}
	}
	YargCareer career;
	career.criteria.moreStyles = QStringList{"Metal"};
	const SongAnalysis::TechniqueLevels levels(data);
	for (unsigned int seed=0; seed<20; ++seed)
	{
		career.tiers.clear();
		YargCareerChooser(data, levels, career.criteria, {}).choose(career, seed*1000);
		double previous = 0;
		for (size_t i=0; i<career.tiers.size(); ++i)
		{
			const double drums = career.getNumbers(data, levels, int(i)).drums;
			CHECK(drums>=previous);
			previous = drums;
		}
		CHECK(career.getNumbers(data, levels, 0).workCount==0 && previous>=4.5);
	}
}

TEST(yargcareer, "a big library")
{
	const SongHistory::Data data = createLibrary(3000);
	const SongAnalysis::TechniqueLevels levels(data);
	YargCareer career;
	career.tierCount = YargCareer::MAX_TIERS;
	career.songCount = YargCareer::MAX_SONGS;
	career.criteria.techniques[SongTechniques::TRIPLETS] = YargCareer::WORK_ON;
	QElapsedTimer timer;
	timer.start();
	YargCareerChooser(data, levels, career.criteria, {}).choose(career, 3);
	std::cout << "240 songs in 3000: " << timer.elapsed() << " ms" << std::endl;
	CHECK_EQUAL(career.getSongCount(), 240);
	CHECK(timer.elapsed()<5000);
}

TEST(yargcareer, "a career in YARG")
{
	const QTemporaryDir dir;
	const QString edition = dir.filePath("release");
	YargCareer career = createSmallCareer();
	CHECK(!YargCareerFile::write(edition, career).isEmpty()); // No YARG there
	QDir().mkpath(edition);
	CHECK(!YargCareerFile::write(edition, YargCareer()).isEmpty()); // No song
	CHECK_EQUAL(career.tiers[0].songs[0].getYargId().toStdString(), std::string("df6d95ab-d358-1d72-bec2-2000cb149418")); // Computed with the rule of .NET

	CHECK_EQUAL(YargCareerFile::write(edition, career).toStdString(), std::string());
	const QString path = edition+"/custom/careers/My_first_car_er_of_t."+career.id.left(8)+".json";
	QJsonObject object = readObject(path);
	CHECK_EQUAL(object["Type"].toString().toStdString(), std::string("Career"));
	CHECK_EQUAL(object["Id"].toString().toStdString(), career.id.toStdString());
	CHECK_EQUAL(object["Version"].toInt(), 1);
	CHECK_EQUAL(int(object["Tiers"].toArray().size()), 2);
	const QJsonObject tier = object["Tiers"].toArray()[1].toObject();
	CHECK_EQUAL(tier["Name"].toString().toStdString(), std::string("Final"));
	CHECK_EQUAL(tier["UnlockType"].toString().toStdString(), std::string("StarCount"));
	CHECK_EQUAL(tier["UnlockCriteria"].toInt(), 6);
	CHECK_EQUAL(object["Tiers"].toArray()[0].toObject()["Songs"].toArray()[0].toObject()["SongHash"].toString().toStdString(), std::string("0A1B"));
	CHECK(YargCareerFile::isUpToDate(edition, career));

	// What the user has added in YARG stays, with another name and without a song
	QJsonArray tiers = object["Tiers"].toArray();
	QJsonObject second = tier;
	second["BackgroundImage"] = "stage.png";
	second["VenueSize"] = "Large";
	tiers[1] = second;
	object["Tiers"] = tiers;
	object["BackgroundImageName"] = "cover.png";
	object["Version"] = 4;
	writeObject(path, object);
	CHECK(YargCareerFile::isUpToDate(edition, career));
	const QString media = path.left(path.size()-5);
	QDir().mkpath(media);
	career.name = "Short";
	career.tiers[0].songs.pop_back();
	CHECK(!YargCareerFile::isUpToDate(edition, career));
	CHECK_EQUAL(YargCareerFile::write(edition, career).toStdString(), std::string());
	CHECK(!QFileInfo::exists(path) && !QFileInfo::exists(media));
	const QStringList paths = YargCareerFile::find(edition, career);
	CHECK_EQUAL(int(paths.size()), 1);
	CHECK(QFileInfo(edition+"/custom/careers/Short."+career.id.left(8)).isDir());
	object = readObject(paths[0]);
	CHECK_EQUAL(object["Version"].toInt(), 4);
	CHECK_EQUAL(object["BackgroundImageName"].toString().toStdString(), std::string("cover.png"));
	CHECK_EQUAL(object["Tiers"].toArray()[1].toObject()["VenueSize"].toString().toStdString(), std::string("Large"));
	CHECK_EQUAL(object["Tiers"].toArray()[1].toObject()["UnlockCriteria"].toInt(), 3);
	CHECK(YargCareerFile::isUpToDate(edition, career));

	// Only upper case and lower case: YARG deletes a file which does not have exactly its name
	career.name = "SHORT";
	CHECK_EQUAL(YargCareerFile::write(edition, career).toStdString(), std::string());
	CHECK_EQUAL(int(YargCareerFile::find(edition, career).size()), 1);
	CHECK_EQUAL(QFileInfo(YargCareerFile::find(edition, career)[0]).fileName().toStdString(), ("SHORT."+career.id.left(8)+".json").toStdString());
	CHECK(YargCareerFile::isUpToDate(edition, career));
	career.name = "Short";
	CHECK_EQUAL(YargCareerFile::write(edition, career).toStdString(), std::string());
	CHECK(YargCareerFile::find(edition, career)==paths);

	// A bonus tier would not count for the next ones
	object = readObject(paths[0]);
	tiers = object["Tiers"].toArray();
	second = tiers[0].toObject();
	second["IsBonus"] = true;
	tiers[0] = second;
	object["Tiers"] = tiers;
	writeObject(paths[0], object);
	CHECK(!YargCareerFile::isUpToDate(edition, career));
	CHECK_EQUAL(YargCareerFile::write(edition, career).toStdString(), std::string());
	CHECK(YargCareerFile::isUpToDate(edition, career));

	// An empty tier is not sent: YARG could never finish it
	YargCareer empty = career;
	empty.tiers[0].songs.clear();
	CHECK_EQUAL(YargCareerFile::write(edition, empty).toStdString(), std::string());
	CHECK_EQUAL(int(readObject(paths[0])["Tiers"].toArray().size()), 1);
	CHECK(YargCareerFile::isUpToDate(edition, empty));

	// The other careers of the user are not touched
	const QString other = edition+"/custom/careers/Other.json";
	writeObject(other, QJsonObject{{"Id", YargCareer::createId()}, {"Name", "Other"}});
	CHECK_EQUAL(YargCareerFile::remove(edition, career).toStdString(), std::string());
	CHECK(YargCareerFile::find(edition, career).isEmpty() && QFileInfo::exists(other));
	CHECK(!YargCareerFile::isUpToDate(edition, career));
	const QString same = edition+"/custom/careers/"+YargCareerFile::getFileName(career);
	writeObject(same, QJsonObject{{"Id", YargCareer::createId()}});
	CHECK(!YargCareerFile::write(edition, career).isEmpty());
}

TEST(yargcareer, "the progress in YARG")
{
	const QTemporaryDir dir;
	const YargCareer career = createSmallCareer();
	const auto isMine = [](const QString& profile) {return profile=="me" || profile=="my other one";};
	const auto read = [&]() {return YargCareerProgress::read(dir.path(), career, isMine);};
	YargCareerProgress progress = read();
	CHECK(!progress.isStarted() && progress.tiers.size()==2 && progress.tiers[0].bOpen && !progress.tiers[1].bOpen);
	CHECK_EQUAL(progress.tiers[1].missing, 6);
	CHECK_EQUAL(int(progress.remainingTime), 720);

	Scores scores(dir.path(), true);
	CHECK(!read().isStarted()); // The tables of the first versions
	scores.addCareerTables();
	const QDateTime date(QDate(2026, 12, 30), QTime(21, 15));
	const auto play = [&](int save, int tier, int song, const QString& profile, const char* szPlayer, int stars, const QDateTime& when)
	{
		const YargCareer::Song& item = career.tiers[size_t(tier)].songs[size_t(song)];
		scores.add(when, item.title, {szPlayer});
		scores.setProfile(profile, profile);
		scores.addCompletion(save, career.id, item.getYargId(), stars, when);
	};
	scores.addCareerSave(1, career.id.toUpper(), {"somebody"}, date, date.addDays(3), false);
	scores.addCareerSave(2, career.id, {"ME"}, date.addDays(-9), date.addDays(-8), true); // Started again since
	scores.addCareerSave(3, career.id, {"me"}, date, date.addDays(1), false);
	scores.addCareerSave(4, YargCareer::createId(), {"me"}, date, date.addDays(5), false);
	play(1, 0, 0, "somebody", "21, 3, 1, 5, 99, 1, 0, 0, 0.99", 5, date);
	play(2, 1, 1, "me", "21, 3, 1, 5, 99, 1, 0, 0, 0.99", 5, date);
	play(3, 0, 0, "me", "21, 3, 1, 3, 90, 10, 0, 0, 0.90", 3, date);
	play(3, 0, 0, "me", "21, 3, 1, 2, 80, 20, 0, 0, 0.80", 2, date.addDays(1));
	progress = read();
	CHECK(progress.isStarted() && progress.started==date && progress.last==date.addDays(1));
	CHECK(YargCareerProgress::readFinished(dir.path(), career)==QSet<QString>({career.tiers[0].songs[0].getYargId()})); // Not the one of the deleted save
	play(1, 1, 0, "somebody", "21, 3, 1, 5, 99, 1, 0, 0, 0.99", 5, date);
	CHECK_EQUAL(int(YargCareerProgress::readFinished(dir.path(), career).size()), 2);
	CHECK_EQUAL(read().finishedCount, 1);
	CHECK_EQUAL(progress.finishedCount, 1);
	CHECK_EQUAL(progress.stars, 3);
	CHECK_EQUAL(progress.openCount, 1);
	CHECK_EQUAL(progress.tiers[1].missing, 3);
	CHECK_EQUAL(progress.tiers[0].songs[0].playCount, 2);
	CHECK(std::abs(progress.tiers[0].songs[0].percent-90)<0.01);
	CHECK(progress.tiers[0].songs[0].last==date.addDays(1));
	CHECK_EQUAL(int(progress.playedTime), 360);
	CHECK_EQUAL(int(progress.remainingTime), 540);

	// Gold stars are five ones for a career, and another instrument has no percentage
	play(3, 0, 1, "me", "21, 3, 1, 6, 100, 0, 1, 0, 1.0", 6, date.addDays(2));
	play(3, 1, 0, "me", "0, 3, 1, 4, 99, 1, 0, 0, 0.99", 4, date.addDays(2));
	progress = read();
	CHECK_EQUAL(progress.stars, 12);
	CHECK_EQUAL(progress.openCount, 2);
	CHECK_EQUAL(progress.finishedCount, 3);
	CHECK(std::abs(progress.percent-95)<0.01 && progress.tiers[1].percent<0);
}

namespace
{
	const char* const GROOVE = "0.5 24.5 36.0"; // With a kick on the last sixteenth

	/// The user has played 16 songs, and often misses the last kick of one song in two
	SongHistory::Data createKnownLibrary(int count)
	{
		const char* const HANDS = "0.5 24.5";
		FakeHistory history;
		history.data = createLibrary(count);
		int i = 0;
		for (auto& item : history.data.songs)
		{
			item.second.beats.rows.resize(size_t(1+i%2));
			for (size_t j=0; j<item.second.beats.rows.size(); ++j)
			{
				SongBeats::Row& rRow = item.second.beats.rows[j];
				rRow.pattern = j==0 ? HANDS : GROOVE;
				rRow.speed = SongBeats::MEDIUM;
				rRow.count = j==0 ? 400 : 64;
				rRow.noteCount = rRow.count*int(rRow.pattern.count(QLatin1Char(0x2e)));
				rRow.tempo = 120;
				rRow.bar = 11;
			}
			if (i<16)
			{
				SongHistory::Play& rPlay = history.addPlay(item.first, 20-i, 95);
				history.addRow(rPlay, HANDS, SongBeats::MEDIUM, 200, {0.02, 0.02});
				if (i%2) {history.addRow(rPlay, GROOVE, SongBeats::MEDIUM, 60, {0.02, 0.02, 0.5});}
			}
			++i;
		}
		return history.data;
	}
}

TEST(yargcareer, "the difficulty for the user")
{
	const SongHistory::Data data = createKnownLibrary(280);
	const SongAnalysis::Plays plays = SongAnalysis::select(data, SongAnalysis::Filter());
	const SongAnalysis::Profile profile(plays);
	const YargCareerLevels difficulty(data, profile, plays);
	CHECK(profile.isValid() && difficulty.isValid() && !YargCareerLevels().isValid());
	double sums[2] = {0, 0};
	int i = 0;
	for (const auto& item : data.songs)
	{
		const YargCareerLevels::Level* pLevel = difficulty.find(item.first);
		CHECK(pLevel && pLevel->level>=0 && pLevel->level<=YargCareer::MAX_DRUMS && pLevel->written==item.second.drums && pLevel->bPlayed==(i<16));
		sums[i++%2] += pLevel->level-pLevel->written;
	}
	{
		SongHistory::Data unread = data; // Played, but its notes are not known
		unread.songs.begin()->second.beats.rows.clear();
		CHECK_EQUAL(YargCareerLevels(unread, profile, plays).find(data.songs.begin()->first)->missed, -1);
	}
	CHECK(sums[1]>40 && sums[0]<-40); // The songs with the pattern that the user misses are harder for them

	// The career uses it
	const SongAnalysis::TechniqueLevels levels(data);
	YargCareer career;
	career.bForMe = true;
	const YargCareerChooser chooser(data, levels, career.criteria, {}, &difficulty);
	chooser.choose(career, 3);
	double previous = -1;
	for (size_t tier=0; tier<career.tiers.size(); ++tier)
	{
		const double drums = career.getNumbers(data, levels, int(tier), &difficulty).drums;
		CHECK(drums>previous && std::abs(drums-career.getTarget(tier))<0.6);
		previous = drums;
	}
	career.tiers[2].shift = 0.5;
	CHECK(std::abs(career.getTarget(2)-YargCareer::fromJson(career.toJson()).getTarget(2))<0.001);

	// What to practice before a tier
	YargCareer::Tier tier;
	for (const auto& item : data.songs)
	{
		if (!difficulty.find(item.first)->bPlayed && tier.songs.size()<20) {tier.songs.push_back(YargCareer::Song(item.second));}
	}
	const auto train = [&](const std::set<QString>& finished) {return YargCareerTraining::create(tier, finished, data, profile, difficulty, {});};
	const YargCareerTraining training = train({});
	CHECK(training.patterns.size()==1 && training.patterns[0].count==640);
	CHECK(!training.hardest.isEmpty() && training.missed>0 && training.firstBar==12 && training.lastBar==13 && training.fastest.isEmpty());
	CHECK_EQUAL(train({training.hardest}).patterns.empty() ? 0 : train({training.hardest}).patterns[0].count, data.find(training.hardest)->beats.rows.size()>1 ? 576 : 640);
	std::set<QString> all;
	for (const YargCareer::Song& song : tier.songs) {all.insert(song.songId);}
	CHECK(train(all).isEmpty());
}

TEST(yargcareer, "through the years, one artist, a setlist and the bonus")
{
	const SongHistory::Data data = createLibrary(700);
	const SongAnalysis::TechniqueLevels levels(data);
	YargCareer career;
	career.order = YargCareer::YEARS;
	career.tierCount = 4;
	career.criteria.minYear = 1980;
	career.criteria.maxYear = 2019;
	YargCareerChooser(data, levels, career.criteria, {}).choose(career, 7);
	CHECK_EQUAL(career.getSongCount(), 20);
	for (size_t i=0; i<4; ++i)
	{
		const YargCareer::Tier& tier = career.tiers[i];
		CHECK_EQUAL(career.getTierName(i).toStdString(), std::to_string(1980+10*i)+"s");
		for (const YargCareer::Song& song : tier.songs)
		{
			const int year = data.find(song.songId)->year.toInt();
			CHECK(year>=tier.minYear && year<=tier.maxYear && year/10==198+int(i));
		}
		CHECK(data.find(tier.songs.front().songId)->drums<=1 && data.find(tier.songs.back().songId)->drums>=5);
	}
	// A song which is replaced keeps its place in the difficulty
	const SongHistory::Song* pOther = YargCareerChooser(data, levels, career.criteria, {}).findOne(career, 1, 0, {career.tiers[1].songs[0].songId});
	CHECK(pOther && pOther->drums<=1 && pOther->year.toInt()/10==199);

	career = YargCareer();
	career.criteria.onlyArtist = "artist 5";
	career.tierCount = career.songCount = 1;
	const YargCareerChooser artist(data, levels, career.criteria, {});
	CHECK_EQUAL(artist.getCount(), 3);
	CHECK(!career.criteria.isArtistOnce() && career.criteria.getTexts().join(" ").contains("artist 5"));
	career.criteria = YargCareer::Criteria();
	career.criteria.onlyStyle = "Metal";
	CHECK_EQUAL(YargCareerChooser(data, levels, career.criteria, {}).getCount(), 140);
	CHECK_EQUAL(int(YargCareerChooser(data, levels, YargCareer::Criteria(), {}).getArtists(3).size()), 233);
	CHECK(YargCareerChooser(data, levels, YargCareer::Criteria(), {}).getArtists(4).empty());

	// Made harder after an easy tier: a new tier is not easier than the last one
	career = YargCareer();
	career.tierCount = 3;
	YargCareerChooser(data, levels, career.criteria, {}).choose(career, 1);
	career.tiers[1].shift = career.tiers[2].shift = 1.4;
	career.tierCount = 5;
	YargCareerChooser(data, levels, career.criteria, {}).choose(career, 1);
	CHECK(career.tiers[0].shift==0 && career.tiers[3].shift==1.4 && career.tiers[4].shift==1.4);
	CHECK(career.getTarget(4)>=career.getTarget(3));

	// YARG does not have a tier without a song: the next one is the first one which is not finished
	YargCareer holes;
	holes.tiers.resize(3);
	for (size_t i=0; i<2; ++i) {holes.tiers[i].songs.push_back(career.tiers[i].songs[0]);}
	YargCareerProgress state;
	state.tiers.resize(3);
	state.tiers[0].bOpen = state.tiers[1].bOpen = true;
	state.tiers[0].finishedCount = 1;
	CHECK_EQUAL(YargCareers::findNextTier(holes, state), 1);
	state.tiers[1].finishedCount = 1;
	CHECK_EQUAL(YargCareers::findNextTier(holes, state), -1);

	// The songs of the user are only shared
	career = YargCareer();
	career.order = YargCareer::MY_SONGS;
	career.tierCount = 2;
	career.tiers.resize(1);
	QSet<QString> ids;
	for (const auto& item : data.songs)
	{
		if (ids.size()<7)
		{
			ids.insert(item.first);
			career.tiers[0].songs.push_back(YargCareer::Song(item.second, true));
		}
	}
	const YargCareerChooser chooser(data, levels, career.criteria, {});
	chooser.choose(career, 1);
	CHECK(career.tiers.size()==2 && career.tiers[0].songs.size()==3 && career.tiers[1].songs.size()==4 && !career.tiers[1].id.isEmpty());
	CHECK(data.find(career.tiers[0].songs[0].songId)->drums==0 && data.find(career.tiers[1].songs[3].songId)->drums==6);
	for (int tierCount : {5, 1})
	{
		career.tierCount = tierCount;
		chooser.choose(career, 2);
		QSet<QString> found;
		for (const YargCareer::Tier& tier : career.tiers)
		{
			for (const YargCareer::Song& song : tier.songs) {found.insert(song.songId);}
		}
		CHECK(found==ids && career.getSongCount()==7 && int(career.tiers.size())==tierCount);
	}

	// The bonus is always the last one, and it is not in the numbers of the other tiers
	career = YargCareer();
	career.bonus = YargCareer::CHALLENGE;
	YargCareerChooser all(data, levels, career.criteria, {});
	all.choose(career, 4);
	CHECK(career.tiers.size()==7 && career.getTierCount()==6 && career.tiers[6].bBonus && career.tiers[6].songs.size()==size_t(YargCareer::BONUS_SONGS));
	for (const YargCareer::Song& song : career.tiers[6].songs) {CHECK_EQUAL(data.find(song.songId)->drums, 6);}
	CHECK_EQUAL(career.getUnlockCount(6), 6*5*3);
	const QString id = career.tiers[6].id;
	career.tierCount = 3;
	career = YargCareer::fromJson(career.toJson());
	all.choose(career, 4);
	CHECK(career.tiers.size()==4 && career.tiers[3].id==id && career.tiers[3].bBonus && career.getUnlockCount(3)==45);
	career.bonus = YargCareer::NO_BONUS;
	all.choose(career, 4);
	CHECK(career.tiers.size()==3 && career.getTierCount()==3);
	CHECK_EQUAL(career.getVenue(0), int(YargCareer::USUAL_VENUE));
	CHECK_EQUAL(career.getVenue(2), int(YargCareer::FESTIVAL));
}

TEST(yargcareer, "messages, pictures and places in YARG")
{
	const QTemporaryDir dir;
	const QString edition = dir.filePath("release");
	QDir().mkpath(edition);
	YargCareer career = createSmallCareer();
	YargCareer::Tier bonus = career.tiers[1];
	bonus.id = YargCareer::createId();
	bonus.bBonus = true;
	bonus.songs.pop_back();
	career.tiers.push_back(bonus);
	for (YargCareer::Tier& rTier : career.tiers) {rTier.usualMessage = "Usual "+rTier.id;}
	const auto read = [&]() {return readObject(YargCareerFile::find(edition, career)[0]);};
	const auto getTier = [&](int tier) {return read()["Tiers"].toArray()[tier].toObject();};
	const auto write = [&]()
	{
		CHECK_EQUAL(YargCareerFile::write(edition, career).toStdString(), std::string());
		CHECK(YargCareerFile::isUpToDate(edition, career));
	};
	write();
	CHECK(!getTier(0).contains("CustomUnlockText") && !getTier(0).contains("MediaFilename")); // Always open: YARG says nothing
	CHECK(getTier(1)["CustomUnlockText"]==career.tiers[1].usualMessage && getTier(1)["CompletionBonus"]=="Image");
	CHECK_EQUAL(getTier(1)["MediaFilename"].toString().toStdString(), YargCareerFile::getPictureName(career, 1).toStdString());
	CHECK_EQUAL(getTier(1)["VenueHint"].toString().toStdString(), YargCareer::getVenueHint(career.getVenue(1)).toStdString());
	CHECK_EQUAL(read()["BackgroundImageName"].toString().toStdString(), YargCareerFile::getPictureName(career, -1).toStdString());
	CHECK(!getTier(1)["IsBonus"].toBool() && getTier(2)["IsBonus"].toBool());
	for (const QJsonValue& tier : read()["Tiers"].toArray())
	{
		const QJsonObject object = tier.toObject();
		for (const QJsonValue& value : object) {CHECK(!value.isNull());}
	}

	// The choices of the user
	career.tiers[1].message = "My \"own\" words";
	career.tiers[1].venue = YargCareer::CHURCH;
	CHECK(!YargCareerFile::isUpToDate(edition, career));
	write();
	CHECK(getTier(1)["CustomUnlockText"]==career.tiers[1].message && getTier(1)["VenueHint"]=="Venue/Church");
	career.bMessages = career.bPictures = career.bVenues = false;
	write();
	CHECK(!getTier(1).contains("CustomUnlockText") && !getTier(1).contains("MediaFilename") && !getTier(1).contains("VenueHint") && getTier(1)["CompletionBonus"]=="None" && !read().contains("BackgroundImageName"));

	// Only the last text which was sent is known, and YARG writes null in its file
	career.bMessages = career.bVenues = true;
	write();
	career.tiers[1].sentMessage = career.tiers[1].message;
	career.tiers[1].sentVenue = "Venue/Church";
	career.tiers[1].message.clear();
	career.tiers[1].venue = YargCareer::FESTIVAL;
	career.bMessages = career.bVenues = false;
	CHECK(!YargCareerFile::isUpToDate(edition, career));
	write();
	CHECK(!getTier(1).contains("CustomUnlockText") && !getTier(1).contains("VenueHint"));

	// What they have written in the file of YARG is never replaced
	QJsonObject object = read();
	QJsonArray tiers = object["Tiers"].toArray();
	QJsonObject tier = tiers[1].toObject();
	tier["CustomUnlockText"] = "From YARG";
	tier["CompletionBonus"] = "Image";
	tier["MediaFilename"] = "mine.png";
	tiers[1] = tier;
	object["Tiers"] = tiers;
	object["BackgroundImageName"] = "mine.png";
	writeObject(YargCareerFile::find(edition, career)[0], object);
	write();
	career.bPictures = true;
	write();
	CHECK(getTier(1)["CustomUnlockText"]=="From YARG" && getTier(1)["MediaFilename"]=="mine.png" && read()["BackgroundImageName"]=="mine.png");

	// The pictures are written in the folder of the career, and the ones of the user stay
	YargCareerPictures pictures;
	pictures.write(edition, career, {}); // The songs are not read yet
	pictures.wait();
	std::map<QString, QString> songPaths;
	for (const QString& songId : YargCareerPictures::getSongs(career, YargCareerPictures::WHOLE)) {songPaths[songId] = dir.filePath(songId);}
	pictures.write(edition, career, songPaths);
	pictures.wait();
	const QString folder = YargCareerFile::getPictureFolder(edition, career);
	const auto getFiles = [&]() {return QDir(folder).entryList(QDir::Files);};
	CHECK_EQUAL(int(getFiles().size()), 3); // The career, the second tier and the bonus
	for (const QString& name : getFiles())
	{
		const QImage image(folder+"/"+name);
		CHECK(image.width()==YargCareerPictures::WIDTH && image.height()==YargCareerPictures::HEIGHT);
	}
	QFile mine(folder+"/mine.png");
	CHECK(mine.open(QIODevice::WriteOnly));
	mine.close();
	const QStringList before = getFiles();
	career.tiers[1].name = "Another name";
	write();
	pictures.write(edition, career, songPaths);
	pictures.wait();
	CHECK(getFiles().size()==4 && getFiles()!=before); // The old one is deleted
	CHECK_EQUAL(YargCareerFile::remove(edition, career).toStdString(), std::string());
	CHECK(getFiles()==QStringList("mine.png"));
}
