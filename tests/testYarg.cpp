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
#include "Test.h"
#include "YargScores.h"
#include "Bench.h"
#include "MidiSession.h"
#include "SongResult.h"
#include "YargListener.h"

#include <QtCore/QDateTime>
#include <QtCore/QCoreApplication>
#include <QtCore/QThread>
#include <QtCore/QJsonObject>
#include <QtCore/QJsonDocument>
#include <QtCore/QJsonArray>
#include <QtCore/QDir>
#include <QtCore/QElapsedTimer>
#include <QtCore/QFile>
#include <QtCore/QLocale>
#include <QtCore/QTemporaryDir>
#include <QtCore/QTimeZone>
#include <QtNetwork/QUdpSocket>
#include <QtWidgets/QApplication>

#include <cmath>
#include <cstring>
#include <limits>
#include <sqlite3.h>
#include <string>
#include <vector>

typedef std::vector<int> Beats;

static const int NO_BEAT = 3;

/**
 * Same content as YARG: only the fields read by eProDrums are filled.
 */
static QByteArray createDatagram(int beat, int version=5, int scene=2, int pause=1)
{
	QByteArray datagram(version<5?52:66, char(0xAA));
	datagram.replace(0, 4, QByteArray::fromHex("47524159")); // 0x59415247 in little endian
	datagram[4] = char(version);
	datagram[6] = char(scene);
	datagram[7] = char(pause);
	datagram[version<5?38:40] = char(beat);
	return datagram;
}

static Beats readBeats(const std::vector<QByteArray>& datagrams, int interval=100)
{
	YargListener listener;
	Beats beats;
	QObject::connect(&listener, &YargListener::signalBeat, [&beats](int type) {beats.push_back(type);});
	qint64 time = 1000;
	for (const QByteArray& datagram : datagrams)
	{
		listener.processDatagram(datagram, QHostAddress("192.0.2.1"), time); // Another computer
		time += interval;
	}
	return beats;
}

TEST(yarg, "beats in the datagrams of the versions 3 to 5")
{
	for (int version : {3, 4, 5})
	{
		std::vector<QByteArray> datagrams;
		for (int beat : {0, NO_BEAT, 2, NO_BEAT, NO_BEAT, 1, 2})
		{
			datagrams.push_back(createDatagram(beat, version));
		}
		CHECK_EQUAL(readBeats(datagrams), (Beats{MidiSession::BEAT_MEASURE, MidiSession::BEAT_WEAK, MidiSession::BEAT_STRONG, MidiSession::BEAT_WEAK}));
	}
}

TEST(yarg, "other datagrams are ignored")
{
	const QByteArray good = createDatagram(0);
	QByteArray otherHeader = good;
	otherHeader[0] = 'X';
	std::vector<QByteArray> datagrams = {otherHeader, QByteArray(), QByteArray("GRAY"), createDatagram(0, 6), createDatagram(0, 5, 1), createDatagram(0, 5, 3), createDatagram(0, 5, 2, 2), createDatagram(0, 5, 2, 0)};
	for (int size=0; size<=40; ++size)
	{
		datagrams.push_back(good.left(size));
	}
	CHECK(readBeats(datagrams).empty());
	CHECK_EQUAL(readBeats({good.left(41), createDatagram(1, 5, 5)}), (Beats{MidiSession::BEAT_MEASURE, MidiSession::BEAT_STRONG})); // The last one is in practice mode
}

TEST(yarg, "a song that starts in the middle gives only one beat")
{
	const std::vector<QByteArray> datagrams(200, createDatagram(1));
	CHECK_EQUAL(int(readBeats(datagrams, 11).size()), 1);
	CHECK_EQUAL(int(readBeats(datagrams, 60).size()), 200);
}

TEST(yarg, "only one YARG at a time, first the one of this computer")
{
	const QHostAddress first("192.0.2.1");
	const QHostAddress second("192.0.2.2");
	const QHostAddress local(QHostAddress::LocalHost);
	YargListener listener;
	Beats beats;
	QObject::connect(&listener, &YargListener::signalBeat, [&beats](int type) {beats.push_back(type);});

	listener.processDatagram("something else", second, 900);
	listener.processDatagram(createDatagram(0), first, 1000);
	listener.processDatagram(createDatagram(1), second, 1100);
	CHECK_EQUAL(beats, Beats{0});

	// Silent beats are enough to keep the same one
	listener.processDatagram(createDatagram(NO_BEAT), first, 2900);
	listener.processDatagram(createDatagram(1), second, 4800);
	CHECK_EQUAL(beats, Beats{0});
	listener.processDatagram(createDatagram(1), second, 5000);
	CHECK_EQUAL(beats, (Beats{0, 1}));

	listener.processDatagram(createDatagram(2), local, 5010);
	listener.processDatagram(createDatagram(0), second, 5100);
	CHECK_EQUAL(beats, (Beats{0, 1, 2}));
	listener.processDatagram(createDatagram(0), second, 7100);
	CHECK_EQUAL(beats, (Beats{0, 1, 2, 0}));
}

static void wait(int duration)
{
	QElapsedTimer timer;
	for (timer.start(); timer.elapsed()<duration;)
	{
		QApplication::processEvents(QEventLoop::AllEvents, 5);
	}
}

static QString readName()
{
	return YargListener::readSongFile(YargListener::defaultDirectory).name;
}

static void writeSong(const QTemporaryDir& dir, const QString& edition, const QByteArray& content, int age)
{
	QDir(dir.path()).mkpath(edition);
	QFile file(dir.filePath(edition+"/currentSong.txt"));
	CHECK(file.open(QIODevice::ReadWrite|QIODevice::Truncate));
	file.write(content);
	file.flush();
	CHECK(file.setFileTime(QDateTime::currentDateTime().addSecs(-age), QFileDevice::FileModificationTime));
}

TEST(yarg, "name of the current song")
{
	const QTemporaryDir dir;
	YargListener::defaultDirectory = dir.filePath("missing");
	CHECK(readName().isEmpty());
	CHECK(!YargListener::readSongFile("").bFound);
	YargListener::defaultDirectory = dir.path();
	CHECK(readName().isEmpty());
	CHECK(!YargListener::readSongFile(dir.path()).bFound);

	writeSong(dir, "release", "Old\nBand\n", 100);
	writeSong(dir, "nightly", "", 0); // In the menus
	QDir(dir.path()).mkpath("yolo");
	CHECK_EQUAL(readName().toStdString(), std::string("Old - Band"));
	writeSong(dir, "yolo", "\xC3\x89t\xC3\xA9, etc.\r\nD\xC3\xA9j\xC3\xA0 Vu\r\nAlbum", 10);
	CHECK_EQUAL(readName().toStdString(), std::string("\xC3\x89t\xC3\xA9, etc. - D\xC3\xA9j\xC3\xA0 Vu"));
	writeSong(dir, "yolo", "Alone", 10);
	CHECK_EQUAL(readName().toStdString(), std::string("Alone"));

	// The folder of one edition
	CHECK_EQUAL(YargListener::readSongFile(dir.filePath("release")).name.toStdString(), std::string("Old - Band"));
	const YargListener::SongFile nightly = YargListener::readSongFile(dir.filePath("nightly"));
	CHECK(nightly.bFound && nightly.name.isEmpty());
}

TEST(yarg, "one signal at the beginning of each song")
{
	const QTemporaryDir dir;
	YargListener::defaultDirectory = dir.path();
	writeSong(dir, "release", "Name\nBand", 0);

	YargListener listener;
	std::vector<std::string> songs;
	QObject::connect(&listener, &YargListener::signalSong, [&songs](const QString& name) {songs.push_back(name.toStdString());});
	qint64 time = 1000;
	const auto play = [&](const QHostAddress& sender, int scene, int pause)
	{
		for (int i=0; i<3; ++i)
		{
			listener.processDatagram(createDatagram(NO_BEAT, 5, scene, pause), sender, time += 11);
		}
		wait(50); // The name is read in another thread
	};
	const QHostAddress local(QHostAddress::LocalHost);
	listener.repeatSong();
	play(local, 1, 0); // Menu
	play(local, 2, 0); // Loading
	CHECK(songs.empty());
	play(local, 2, 1);
	play(local, 2, 2); // Paused
	play(local, 2, 1);
	CHECK_EQUAL(songs, (std::vector<std::string>{"Name - Band"}));
	play(local, 2, 2);
	play(local, 2, 0); // Restart
	play(local, 2, 1);
	CHECK_EQUAL(int(songs.size()), 2);
	play(local, 3, 0); // Score
	play(local, 5, 1); // Practice
	CHECK_EQUAL(int(songs.size()), 3);
	listener.repeatSong();
	wait(50);
	CHECK_EQUAL(int(songs.size()), 4);

	time += 3000;
	play(QHostAddress("192.0.2.1"), 2, 1); // The file of this computer is not the one of the other YARG
	CHECK_EQUAL(int(songs.size()), 5);
	CHECK(songs.back().empty());

	// Shared folder of the other computer
	const QTemporaryDir shared;
	writeSong(shared, "nightly", "Shared\nBand", 0);
	listener.setDirectory(shared.path());
	listener.repeatSong();
	wait(50);
	CHECK_EQUAL(songs.back(), std::string("Shared - Band"));

	// This computer first, then the shared folder
	time += 3000;
	play(local, 2, 1);
	CHECK_EQUAL(songs.back(), std::string("Name - Band"));
	writeSong(dir, "release", "", 0);
	listener.repeatSong();
	wait(50);
	CHECK_EQUAL(songs.back(), std::string("Shared - Band"));

	// The file is written a bit later
	writeSong(shared, "nightly", "", 0);
	const size_t count = songs.size();
	listener.repeatSong();
	wait(100);
	CHECK_EQUAL(songs.size(), count);
	writeSong(shared, "nightly", "Late\nBand", 0);
	wait(300);
	CHECK_EQUAL(songs.size(), count+1);
	CHECK_EQUAL(songs.back(), std::string("Late - Band"));

	// No name: the song is still displayed, only once
	listener.setDirectory(shared.filePath("missing"));
	listener.repeatSong();
	wait(1700);
	CHECK_EQUAL(songs.size(), count+2);
	CHECK(songs.back().empty());
}

/**
 * Same rules as YARG for the charts without beats.
 */
static int getYargBeat(int index, int beatCount, int beatUnit)
{
	const int beat = index%beatCount;
	if (beat==0)
	{
		return MidiSession::BEAT_MEASURE;
	}
	if (beatUnit<=4)
	{
		return MidiSession::BEAT_STRONG;
	}
	return beat%(beatUnit/4)==0 && beat!=beatCount-1 ? MidiSession::BEAT_STRONG : MidiSession::BEAT_WEAK;
}

/**
 * Plays the measures of a chart.
 */
class SongPlayer
{
public:
	SongPlayer(): speed(1), _time(1000), _index(0) {}

	/// @param quarters Duration of a beat
	void play(int type, double bpm, double quarters)
	{
		const int JITTER[] = {0, 11, 4, 18, 7, 15, 2}; // YARG is late
		tempo.addBeat(type, std::round(bpm), std::llround(_time)+JITTER[_index++%7]);
		_time += quarters*60000/bpm/speed;
	}

	void playMeasure(double bpm, int beatCount, int beatUnit)
	{
		for (int i=0; i<beatCount; ++i)
		{
			play(getYargBeat(i, beatCount, beatUnit), bpm, 4./beatUnit);
		}
	}

	void pause(int duration) {_time += duration;}

	std::string getResult() const
	{
		const SongRhythm& rhythm = tempo.getRhythm();
		return QString("%1 %2/%3").arg(rhythm.bpm).arg(rhythm.beatCount).arg(rhythm.beatUnit).toStdString();
	}

	SongTempo	tempo;
	double		speed;	///< Selected in the game

private:
	double	_time;
	int		_index;
};

TEST(yarg, "tempo and time signature of a song")
{
	for (double speed : {0.5, 0.75, 1., 1.5})
	{
		for (const std::pair<int, int>& signature : std::vector<std::pair<int, int>>{{4, 4}, {3, 4}, {5, 4}, {7, 4}, {6, 4}, {6, 8}, {9, 8}, {12, 8}, {5, 8}, {7, 8}, {4, 8}, {7, 16}, {9, 16}, {12, 16}})
		{
			for (int bpm : {60, 125, 180})
			{
				SongPlayer player;
				player.speed = speed;
				for (int i=0; i<3; ++i)
				{
					CHECK_EQUAL(player.tempo.getRhythm().isValid(), i>1);
					player.playMeasure(bpm, signature.first, signature.second);
				}
				CHECK_EQUAL(player.getResult(), QString("%1 %2/%3").arg(bpm).arg(signature.first).arg(signature.second).toStdString());
			}
		}
	}

	// Without accent, only the duration can tell it
	for (const std::pair<int, int>& signature : std::vector<std::pair<int, int>>{{2, 4}, {3, 8}, {2, 8}, {5, 16}, {3, 16}})
	{
		SongPlayer player;
		for (int i=0; i<6; ++i)
		{
			player.playMeasure(110, signature.first, signature.second);
		}
		CHECK_EQUAL(player.getResult(), QString("110 %1/%2").arg(signature.first).arg(signature.second).toStdString());
	}
}

TEST(yarg, "tempo of the charts of Rock Band")
{
	// Their beats are chosen by the authors: count, duration in quarter notes
	const auto play = [](int count, double quarters)
	{
		SongPlayer player;
		for (int i=0; i<4*count; ++i)
		{
			player.play(i%count ? MidiSession::BEAT_STRONG : MidiSession::BEAT_MEASURE, 150, quarters);
		}
		return player.getResult();
	};
	CHECK_EQUAL(play(4, 1), std::string("150 4/4"));
	CHECK_EQUAL(play(2, 1.5), std::string("150 6/8"));
	CHECK_EQUAL(play(4, 1.5), std::string("150 12/8"));
	CHECK_EQUAL(play(2, 2), std::string("150 4/4")); // Fast song
	CHECK_EQUAL(play(8, 0.5), std::string("150 4/4")); // Slow song
	CHECK_EQUAL(play(7, 0.5), std::string("150 7/8"));
}

TEST(yarg, "changes in a song")
{
	SongPlayer player;
	const auto play = [&player](int count, double bpm, int beatCount, int beatUnit)
	{
		for (int i=0; i<count; ++i)
		{
			player.playMeasure(bpm, beatCount, beatUnit);
		}
		return player.getResult();
	};
	CHECK_EQUAL(play(1, 120, 4, 4), std::string("0 0/0"));
	CHECK_EQUAL(play(6, 120, 4, 4), std::string("120 4/4"));

	// A single measure
	CHECK_EQUAL(play(1, 120, 2, 4), std::string("120 4/4"));
	CHECK_EQUAL(play(3, 120, 4, 4), std::string("120 4/4"));
	CHECK_EQUAL(play(1, 120, 7, 8), std::string("120 4/4"));
	CHECK_EQUAL(play(1, 120, 4, 4), std::string("120 4/4"));

	// A pause and a jump
	player.pause(3000);
	CHECK_EQUAL(play(1, 120, 4, 4), std::string("120 4/4"));
	player.play(MidiSession::BEAT_STRONG, 120, 1);
	CHECK_EQUAL(play(2, 120, 4, 4), std::string("120 4/4"));

	// Other parts
	CHECK_EQUAL(play(3, 90, 6, 8), std::string("90 6/8"));
	CHECK_EQUAL(play(3, 160, 4, 4), std::string("160 4/4"));

	// Live recording: the tempo is different at each measure
	for (double bpm : {161.4, 158.6, 160.3, 159.1, 160.8, 159.6, 160.2, 159.9})
	{
		play(1, bpm, 4, 4);
	}
	CHECK_EQUAL(player.getResult(), std::string("160 4/4"));

	// Next song
	player.tempo.reset();
	CHECK_EQUAL(play(1, 100, 3, 4), std::string("0 0/0"));
	CHECK_EQUAL(play(1, 100, 3, 4), std::string("100 3/4"));

	// Unknown tempo
	player.tempo.reset();
	for (int i=0; i<8; ++i)
	{
		player.tempo.addBeat(i%4 ? 1 : 0, i<4 ? 0 : std::numeric_limits<double>::quiet_NaN(), 1000+i*500);
	}
	CHECK_EQUAL(player.getResult(), std::string("0 0/0"));
}

static void setBpm(QByteArray& rDatagram, float bpm)
{
	std::memcpy(rDatagram.data()+9, &bpm, sizeof(bpm)); // Little endian
}

TEST(yarg, "the rhythm of the song is sent when it changes")
{
	const QTemporaryDir dir;
	YargListener::defaultDirectory = dir.path();
	for (int version : {4, 5})
	{
		YargListener listener;
		std::vector<std::string> rhythms;
		QObject::connect(&listener, &YargListener::signalRhythm, [&rhythms](const SongRhythm& rhythm)
		{
			rhythms.push_back(QString("%1 %2/%3").arg(rhythm.bpm).arg(rhythm.beatCount).arg(rhythm.beatUnit).toStdString());
		});
		qint64 time = 1000;
		const auto play = [&](int scene, int pause, int beatCount)
		{
			for (int i=0; i<beatCount; ++i)
			{
				QByteArray datagram = createDatagram(i%3 ? 1 : 0, version, scene, pause);
				setBpm(datagram, 128);
				listener.processDatagram(datagram, QHostAddress("192.0.2.1"), time);
				time += 469;
			}
		};
		play(2, 1, 10);
		CHECK_EQUAL(rhythms, (std::vector<std::string>{"0 0/0", "128 3/4"}));
		play(3, 0, 10); // Score: the last rhythm is still valid
		CHECK_EQUAL(int(rhythms.size()), 2);
		play(2, 1, 3);
		CHECK_EQUAL(rhythms, (std::vector<std::string>{"0 0/0", "128 3/4", "0 0/0"}));
	}
}

TEST(yarg, "rhythm of each measure")
{
	SongPlayer player;
	const auto play = [&player](double bpm, int beatCount, int beatUnit)
	{
		player.play(MidiSession::BEAT_MEASURE, bpm, 4./beatUnit); // Finishes the previous measure
		const std::string result = player.tempo.getLastMeasure().toString().toStdString();
		for (int i=1; i<beatCount; ++i)
		{
			player.play(getYargBeat(i, beatCount, beatUnit), bpm, 4./beatUnit);
			CHECK(!player.tempo.getLastMeasure().isValid());
		}
		return result;
	};
	const std::string NONE = SongRhythm().toString().toStdString();
	CHECK_EQUAL(play(120, 4, 4), NONE);
	CHECK_EQUAL(play(120, 7, 4), std::string("120 4/4"));
	CHECK_EQUAL(play(120, 2, 4), std::string("120 7/4")); // A single measure is displayed too
	CHECK_EQUAL(play(140, 6, 8), std::string("120 2/4"));
	CHECK_EQUAL(play(140, 4, 4), std::string("140 6/8"));
	player.pause(4000);
	CHECK_EQUAL(play(140, 4, 4), NONE);
	CHECK_EQUAL(play(140, 4, 4), std::string("140 4/4"));
	player.tempo.reset();
	CHECK(!player.tempo.getLastMeasure().isValid());

	// Half speed: 2/4 is not 4/4 with half notes
	player.speed = 0.5;
	play(100, 4, 4);
	play(100, 2, 4);
	CHECK_EQUAL(play(100, 4, 4), std::string("100 2/4"));
}

TEST(yarg, "text of the rhythm")
{
	CHECK_EQUAL(SongRhythm(180, 6, 8).getText().toStdString(), std::string("120 bpm  6/8"));
	CHECK_EQUAL(SongRhythm(145, 7, 4).getText().toStdString(), std::string("145 bpm  7/4"));
	CHECK(SongRhythm(160, 4, 4).isNear(SongRhythm(163, 4, 4)));
	CHECK(!SongRhythm(160, 4, 4).isNear(SongRhythm(165, 4, 4)));
	CHECK(!SongRhythm(160, 4, 4).isNear(SongRhythm(160, 7, 4)));
	CHECK(!SongRhythm(160, 4, 4).isNear(SongRhythm()));

	for (const SongRhythm& rhythm : {SongRhythm(145, 7, 4), SongRhythm(1000, 64, 32), SongRhythm()})
	{
		SongRhythm result(1, 1, 1);
		CHECK(SongRhythm::parse(rhythm.toString(), result));
		CHECK(result==rhythm);
	}
	for (const char* szText : {"", "120", "120 4", "120 4/3", "120 0/4", "0 4/4", "-1 4/4", "nan 4/4", "120 4/4 5", "120 65/4", "a 4/4", "120 /4", "/"})
	{
		SongRhythm result;
		CHECK(!SongRhythm::parse(szText, result));
	}
}

TEST(yarg, "verses and choruses")
{
	const QTemporaryDir dir;
	YargListener::defaultDirectory = dir.path();
	YargListener listener;
	std::vector<int> sections;
	QObject::connect(&listener, &YargListener::signalSection, [&sections](int type) {sections.push_back(type);});
	const int VERSE = MidiSession::SECTION_VERSE;
	const int CHORUS = MidiSession::SECTION_CHORUS;
	qint64 time = 1000;
	const auto play = [&](const std::vector<int>& values, int scene=2, int pause=1)
	{
		sections.clear();
		for (int value : values)
		{
			QByteArray datagram = createDatagram(NO_BEAT, 5, scene, pause);
			datagram[13] = char(value); // Light of the venue
			listener.processDatagram(datagram, QHostAddress("192.0.2.1"), time += 11);
		}
		return sections;
	};
	CHECK_EQUAL(play({0, 0, 5, 5, 5, 2, 2, 5}), (std::vector<int>{VERSE, CHORUS, VERSE}));
	CHECK_EQUAL(play({5, 3, 5, 0, 200}), (std::vector<int>{VERSE}));
	CHECK(play({2, 0}, 2, 2).empty()); // Paused
	CHECK(play({0}, 1, 0).empty()); // Menu
	CHECK(play({2, 2}).empty()); // The song has already begun
	CHECK_EQUAL(play({5}), (std::vector<int>{VERSE}));
}

TEST(yarg, "the songs are saved in the session")
{
	const QString name = QString::fromUtf8("\xC3\x89t\xC3\xA9, \"1,2\" - Band");
	const MidiMessage message(500, 0x99, 38, 100);
	MidiSession session;
	session.onSong(100, "Before"); // Only the last song before the first hit
	session.onSong(200, name);
	CHECK(session.getMessages().empty());
	session.onMidiIn(message);
	session.onSong(600, "");
	CHECK_EQUAL(int(session.getMessages().size()), 3);

	const QTemporaryDir dir;
	const QString path = dir.filePath("session.csv");
	CHECK(session.save(path).isEmpty());
	MidiSession loaded;
	CHECK(loaded.load(path).isEmpty());
	CHECK_EQUAL(int(loaded.getHitCount()), 1);

	MidiEngine engine;
	const DrumKitMidiMap kit = createKit();
	engine.onDrumKitLoaded(const_cast<DrumKitMidiMap*>(&kit), "");
	engine.onSlotChanged(createSlot());
	std::vector<std::pair<int, QString>> songs;
	QObject::connect(&engine, &MidiEngine::signalSong, [&songs](int time, const QString& song) {songs.push_back(std::make_pair(time, song));});
	engine.onSong("Stopped");
	CHECK(songs.empty());
	engine.replay(loaded.getMessages());
	CHECK(songs==(std::vector<std::pair<int, QString>>{{200, name}, {600, QString()}}));

	// The rhythm known before the first hit is recorded, only the last one
	{
		MidiSession other;
		other.onRhythm(50, SongRhythm(100, 3, 4));
		other.onSection(60, MidiSession::SECTION_CHORUS); // Previous song
		other.onRhythm(90, SongRhythm());
		other.onSong(150, "Song");
		other.onRhythm(120, SongRhythm(145, 7, 4)); // The name can arrive after the first measure
		other.onSong(160, "Song, late");
		other.onSection(200, MidiSession::SECTION_CHORUS);
		other.onSection(300, MidiSession::SECTION_VERSE);
		CHECK(other.getMessages().empty());
		other.onMidiIn(message);
		other.onRhythm(700, SongRhythm(180, 6, 8));
		other.onSection(800, MidiSession::SECTION_CHORUS);
		CHECK(other.save(path).isEmpty());
		MidiSession result;
		CHECK(result.load(path).isEmpty());
		std::vector<std::string> events;
		const QMetaObject::Connection connection = QObject::connect(&engine, &MidiEngine::signalRhythm, [&events](int time, const SongRhythm& rhythm) {events.push_back((QString::number(time)+" "+rhythm.toString()).toStdString());});
		std::vector<std::pair<int, int>> sections;
		const QMetaObject::Connection sectionConnection = QObject::connect(&engine, &MidiEngine::signalSection, [&sections](int time, int type) {sections.push_back(std::make_pair(time, type));});
		songs.clear();
		engine.replay(result.getMessages());
		CHECK(sections==(std::vector<std::pair<int, int>>{{300, MidiSession::SECTION_VERSE}, {800, MidiSession::SECTION_CHORUS}}));
		QObject::disconnect(sectionConnection);
		CHECK_EQUAL(events, (std::vector<std::string>{"120 145 7/4", "700 180 6/8"}));
		CHECK(songs==(std::vector<std::pair<int, QString>>{{160, "Song, late"}}));
		QObject::disconnect(connection);
	}

	// The song of the previous start is forgotten
	session.onStarted();
	session.onSong(50, "Other");
	session.onStarted();
	CHECK_EQUAL(int(session.getMessages().size()), 3);
	session.onMidiIn(message);
	CHECK_EQUAL(int(session.getMessages().size()), 1);
}

TEST(yarg, "result of a song in the files of YARG")
{
	const QTemporaryDir dir;
	const QDateTime now = QDateTime::currentDateTime();
	const auto read = [&](int from=-60) {return SongResult::read(dir.path(), now.addSecs(from), now.addSecs(1));};
	CHECK(!read().isValid());
	CHECK(!SongResult::read("", now, now).isValid());
	{
		QFile file(dir.filePath("other.txt"));
		CHECK(file.open(QIODevice::WriteOnly));
	}

	Scores release(dir.filePath("release"));
	Scores nightly(dir.filePath("nightly"));
	CHECK(!read().isValid());

	// Of all the editions the last one, and only the drums. The percentage of YARG is not always the one of the notes
	release.add(now.addSecs(-3000), "Old", {"21, 4, 1000, 3, 80, 20, 0, 0, 0.8"});
	release.add(now.addSecs(-30), "Song", {"0, 4, 9000, 6, 500, 0, 1, 0, 1.0", "21, 4, 123456, 5, 991, 9, 0, 0, 0.9912"});
	nightly.add(now.addSecs(-40), "Before", {"23, 3, 10, 1, 1, 1, 0, 0, NULL"});
	SongResult result = read();
	CHECK_EQUAL(result.song.toStdString(), std::string("Song - Band"));
	CHECK_EQUAL(result.extraHitCount, -1); // No replay
	CHECK_EQUAL(result.score, 123456);
	CHECK(std::abs(result.date.secsTo(now)-30)<=1);
	const QString point = QLocale().decimalPoint();
	CHECK_EQUAL(result.getText().toStdString(), QString("99%1%2 %, 991 of 1000 notes, 5 stars, Pro Drums Expert").arg(point).arg(1).toStdString());
	CHECK(!read(-20).isValid());

	for (int optional : {0, 1, 8, 9})
	{
		release.addReplay("Song", 123456, 1000, 991, 14+optional, optional);
		CHECK_EQUAL(read().extraHitCount, 14+optional);
	}
	CHECK(read().getText().contains("991 of 1000 notes, 23 extra hits, 5 stars"));
	CHECK_EQUAL(read().toJson()["extra_hits"].toInt(), 23);
	release.addReplay("Song", 1, 1000, 991, 14, 1); // Not this song
	CHECK_EQUAL(read().extraHitCount, -1);

	// Without the percentage, and somebody else plays the replay
	nightly.add(now.addSecs(-10), "Elite", {"23, 5, 10, 6, 200, 0, 0, 1, 1.0", "23, 5, 500, 6, 1999, 1, 0, 0, NULL"}, 1.2f);
	result = read();
	CHECK_EQUAL(result.getText().toStdString(), QString("99%1%2 %, 1999 of 2000 notes, gold stars, Elite Drums Expert+, speed 120 %").arg(point).arg(9).toStdString()); // Not 100 %
	nightly.add(now.addSecs(-5), "Perfect", {"20, 2, 10, 1, 10, 0, 1, 0, 1.0"});
	result = read();
	result.extraHitCount = 0;
	CHECK_EQUAL(result.getText().toStdString(), std::string("100 %, 10 of 10 notes, 0 extra hits, full combo, 1 star, Drums Medium"));

	SongResult copy;
	CHECK(SongResult::parse(result.toString(), copy));
	CHECK_EQUAL(copy.toString().toStdString(), result.toString().toStdString());
	CHECK_EQUAL(copy.getText().toStdString(), result.getText().toStdString());
	CHECK(!result.toString().contains('\n'));
	for (const char* szText : {"", "{}", "Song - Band", "[1]"})
	{
		CHECK(!SongResult::parse(szText, copy));
	}

	// Another program has damaged the file
	QFile file(dir.filePath("nightly/scores/scores.db"));
	CHECK(file.open(QIODevice::WriteOnly));
	file.write("not a database");
	file.close();
	CHECK_EQUAL(read().song.toStdString(), std::string("Song - Band"));
}

TEST(yarg, "the result is read when YARG displays the score")
{
	const QTemporaryDir dir;
	Scores scores(dir.filePath("release"));
	YargListener::defaultDirectory = dir.path();
	YargListener listener;
	std::vector<std::string> results;
	QObject::connect(&listener, &YargListener::signalResult, [&results](const SongResult& result) {results.push_back(result.song.toStdString());});
	qint64 time = 1000;
	const auto play = [&](int scene, int pause)
	{
		for (int i=0; i<3; ++i)
		{
			listener.processDatagram(createDatagram(NO_BEAT, 5, scene, pause), QHostAddress::LocalHost, time += 11);
		}
	};
	const auto add = [&](const QString& name) {scores.add(QDateTime::currentDateTime(), name, {"21, 4, 100, 5, 9, 1, 0, 0, 0.9"});};
	const auto waitResult = [&](size_t count)
	{
		QElapsedTimer timer;
		timer.start();
		while (results.size()<count && timer.elapsed()<5000)
		{
			wait(20);
		}
		wait(50);
	};

	scores.add(QDateTime::currentDateTime().addSecs(-100), "Yesterday", {"21, 4, 100, 5, 9, 1, 0, 0, 0.9"});
	play(3, 0); // eProDrums is started at the end of the song
	wait(100);
	CHECK(results.empty());

	play(1, 0);
	play(2, 1);
	play(2, 2); // Pause
	play(2, 1);
	add("First");
	play(3, 0);
	waitResult(1);
	play(3, 0);
	wait(50);
	CHECK_EQUAL(results, (std::vector<std::string>{"First - Band"}));
	CHECK_EQUAL(listener.getLastResult().rightCount, 9);

	// Stopped by the user, then the practice mode
	play(2, 1);
	play(1, 0);
	play(3, 0);
	play(5, 1);
	play(3, 0);
	wait(100);
	CHECK_EQUAL(int(results.size()), 1);

	// Written a little later
	wait(1100);
	play(2, 1);
	play(2, 0); // Loading of the score
	play(3, 0);
	wait(100);
	add("Late");
	waitResult(2);
	CHECK_EQUAL(results, (std::vector<std::string>{"First - Band", "Late - Band"}));
}

TEST(yarg, "the result is saved in the session")
{
	SongResult result;
	result.song = QString::fromUtf8("\xC3\x89t\xC3\xA9, \"1,2\" - Band");
	result.percent = 98.5;
	result.rightCount = 197;
	result.noteCount = 200;
	result.extraHitCount = 3;
	result.instrument = 21;
	result.difficulty = 4;
	MidiSession session;
	session.onResult(50, result); // Nothing was played
	session.onSong(100, "Song");
	session.onMidiIn(MidiMessage(500, 0x99, 38, 100));
	session.onResult(900, result);
	CHECK_EQUAL(int(session.getMessages().size()), 3);

	const QTemporaryDir dir;
	const QString path = dir.filePath("session.csv");
	CHECK(session.save(path).isEmpty());
	MidiSession loaded;
	CHECK(loaded.load(path).isEmpty());

	MidiEngine engine;
	const DrumKitMidiMap kit = createKit();
	engine.onDrumKitLoaded(const_cast<DrumKitMidiMap*>(&kit), "");
	engine.onSlotChanged(createSlot());
	int songCount = 0;
	QObject::connect(&engine, &MidiEngine::signalSong, [&songCount]() {++songCount;});
	std::vector<std::pair<int, QString>> results;
	QObject::connect(&engine, &MidiEngine::signalResult, [&results](int time, const SongResult& r) {results.push_back(std::make_pair(time, r.toString()));});
	engine.onResult(result); // Stopped
	CHECK(results.empty());
	engine.replay(loaded.getMessages());
	CHECK_EQUAL(songCount, 1);
	CHECK(results==(std::vector<std::pair<int, QString>>{{900, result.toString()}}));
}

TEST(yarg, "receive from the network only when enabled")
{
	YargListener::listenAddress = QHostAddress::LocalHost;
	YargListener::listenPort = 0;
	YargListener listener;
	Beats beats;
	QObject::connect(&listener, &YargListener::signalBeat, [&beats](int type) {beats.push_back(type);});
	CHECK_EQUAL(int(listener.getPort()), 0);

	QUdpSocket yarg;
	const auto send = [&](quint16 port, int beat)
	{
		yarg.writeDatagram(createDatagram(beat), QHostAddress::LocalHost, port);
		QElapsedTimer timer;
		for (timer.start(); timer.elapsed()<70;)
		{
			QApplication::processEvents(QEventLoop::AllEvents, 5);
		}
	};

	listener.setEnabled(true);
	listener.setEnabled(true);
	const quint16 port = listener.getPort();
	CHECK(port>0);
	send(port, 0);
	send(port, NO_BEAT);
	send(port, 2);
	CHECK_EQUAL(beats, (Beats{0, 2}));

	// Another program can listen too
	QUdpSocket other;
	CHECK(other.bind(QHostAddress::LocalHost, port, QUdpSocket::ShareAddress|QUdpSocket::ReuseAddressHint));
	other.close();

	listener.setEnabled(false);
	CHECK(!listener.isListening());
	send(port, 1);
	CHECK_EQUAL(beats, (Beats{0, 2}));
}

TEST(yarg, "the beats are saved in the session and do not change the hits")
{
	const Slot::Ptr pSlot = createSlot();
	Player player(pSlot);
	MidiSession session;
	QObject::connect(&player.engine, &MidiEngine::signalMidiIn, &session, &MidiSession::onMidiIn);
	session.onBeat(100, MidiSession::BEAT_MEASURE); // Before the first hit: does not replace the previous session
	CHECK(session.getMessages().empty());
	for (int i=0; i<4; ++i)
	{
		player.hit(1000+i*500, Pad::SNARE, 100);
		session.onBeat(1010+i*500, i?MidiSession::BEAT_STRONG:MidiSession::BEAT_MEASURE);
	}
	player.engine.stop();
	CHECK_EQUAL(int(session.getHitCount()), 4);

	const QTemporaryDir dir;
	const QString path = dir.filePath("session.csv");
	CHECK(session.save(path).isEmpty());
	MidiSession loaded;
	CHECK(loaded.load(path).isEmpty());
	CHECK_EQUAL(int(loaded.getMessages().size()), 8);
	CHECK_EQUAL(int(loaded.getHitCount()), 4);

	for (int buffer : {0, 30})
	{
		MidiEngine engine;
		engine.onDrumKitLoaded(&player.kit, "");
		engine.onSlotChanged(pSlot);
		engine.onInputBufferChanged(buffer);
		std::vector<int> hits;
		std::vector<int> times;
		Beats beats;
		QObject::connect(&engine, &MidiEngine::signalMidiOut, [&hits](const MidiMessage& message) {hits.push_back(int(message.getTimestamp()));});
		QObject::connect(&engine, &MidiEngine::signalBeat, [&](int time, int type) {times.push_back(time); beats.push_back(type);});
		engine.onBeat(0); // Stopped
		CHECK(beats.empty());
		engine.replay(loaded.getMessages());
		CHECK_EQUAL(hits, (std::vector<int>{1000, 1500, 2000, 2500}));
		CHECK_EQUAL(times, (std::vector<int>{1010, 1510, 2010, 2510}));
		CHECK_EQUAL(beats, (Beats{0, 1, 1, 1}));
	}
}

TEST(yarg, "previous attempts and songs played before")
{
	const QTemporaryDir dir;
	const QString song = QString(TEST_SONGS_DIR)+"/chart";
	const QString other = QString(TEST_SONGS_DIR)+"/five lanes";
	const QDateTime now = QDateTime::currentDateTime();
	CHECK(!SongResult::readPlay({}, 0).isValid());
	CHECK(!SongResult::readPlay({"", dir.path()}, 0).isValid());

	Scores release(dir.filePath("release"), true);
	Scores nightly(dir.filePath("nightly"), true);
	release.addSong(now.addDays(-9), "First", song, "", "21, 4, 10, 5, 99, 1, 0, 0, 0.99");
	for (int i=0; i<9; ++i)
	{
		release.addSong(now.addDays(-8).addSecs(i), QString("Song %1").arg(i), song, "", QString("21, 4, 10, 5, 90, 10, 0, 0, 0.8%1").arg(i));
	}
	release.addSong(now.addDays(-7), "Hard", song, "", "21, 3, 10, 5, 90, 10, 0, 0, 1.0");
	release.addSong(now.addDays(-6), "Drums", song, "", "20, 4, 10, 5, 90, 10, 0, 0, 1.0");
	release.addSong(now.addDays(-5), "Guitar", song, "", "0, 4, 10, 5, 90, 10, 0, 0, 1.0");
	release.addSong(now.addDays(-4), "Replay", song, "", "21, 4, 10, 5, 90, 10, 0, 1, 1.0");
	nightly.addSong(now.addDays(-3), "Other", other, "", "21, 4, 10, 5, 90, 10, 0, 0, 1.0");
	release.addSong(now.addDays(-2), "Last", song, "", "21, 4, 10, 5, 90, 10, 0, 0, 0.95");

	const SongResult last = SongResult::readPlay({dir.path()}, 0);
	CHECK_EQUAL(last.song.toStdString(), std::string("Last - Band"));
	CHECK_EQUAL(int(last.attempts.size()), 8);
	CHECK(std::abs(last.attempts.back().percent-95)<0.01);
	CHECK(std::abs(last.attempts.front().percent-82)<0.01);
	CHECK(std::abs(last.previousBest-99)<0.01);
	CHECK(last.replayPath.isEmpty());

	QStringList names;
	for (int i=0; i<20; ++i)
	{
		const SongResult& result = SongResult::readPlay({dir.path()}, i);
		names << result.song.section(" - ", 0, 0);
	}
	CHECK_EQUAL(names.join(",").toStdString(), std::string("Last,Other,Drums,Hard,Song 8,Song 7,Song 6,Song 5,Song 4,Song 3,Song 2,Song 1,Song 0,First,,,,,,"));
	CHECK_EQUAL(SongResult::readPlay({dir.path()}, 1).previousBest, -1.);
	CHECK_EQUAL(int(SongResult::readPlay({dir.path()}, 1).attempts.size()), 1);

	// The same edition twice: the directory of the user can be in the usual one
	const QStringList twice = {dir.path(), dir.filePath("release")};
	CHECK_EQUAL(SongResult::readPlay(twice, 1).song.toStdString(), std::string("Other - Band"));
	CHECK_EQUAL(SongResult::readPlay(twice, 3).song.toStdString(), std::string("Hard - Band"));
	const SongResult hard = SongResult::readPlay({dir.path()}, 3);
	int index = -1;
	CHECK_EQUAL(SongResult::readPlay(twice, hard.getKey(), index).song.toStdString(), std::string("Hard - Band"));
	CHECK_EQUAL(index, 3);
	CHECK(!SongResult::readPlay(twice, "nothing", index).isValid());
	CHECK_EQUAL(index, 3);

	// Several persons together: the first one, as at the end of a song
	release.add(now.addDays(-1), "Two", {"21, 4, 20, 5, 90, 10, 0, 0, 0.9", "21, 4, 30, 5, 80, 20, 0, 0, 0.8"});
	CHECK_EQUAL(SongResult::readPlay({dir.path()}, 0).score, 20);
	CHECK_EQUAL(SongResult::readPlay({dir.path()}, 1).score, 30);
	CHECK_EQUAL(SongResult::read(dir.path(), now.addDays(-2).addSecs(1), now).score, 20);

	// Thousands of plays
	{
		sqlite3* pDatabase = nullptr;
		CHECK_EQUAL(sqlite3_open(dir.filePath("nightly/scores/scores.db").toUtf8().constData(), &pDatabase), SQLITE_OK);
		CHECK_EQUAL(sqlite3_exec(pDatabase, "WITH RECURSIVE n(i) AS (SELECT 1 UNION ALL SELECT i+1 FROM n WHERE i<3000)"
			" INSERT INTO GameRecords (Id, Date, SongName, SongArtist, ReplayFileName, SongSpeed) SELECT 100+i, (SELECT Date FROM GameRecords WHERE Id=1)+i*10000000, 'Many', 'Band', '', 1 FROM n;"
			"INSERT INTO PlayerScores (GameRecordId, Instrument, Difficulty, Score, Stars, NotesHit, NotesMissed, IsFc, IsReplay, Percent) SELECT Id, 21, 4, Id, 5, 90, 10, 0, 0, 0.9 FROM GameRecords WHERE Id>100", nullptr, nullptr, nullptr), SQLITE_OK);
		sqlite3_close(pDatabase);
	}
	CHECK_EQUAL(SongResult::readPlay(twice, hard.getKey(), index).previousBest, -1.);
	CHECK_EQUAL(index, 3005);
	CHECK_EQUAL(SongResult::readPlay(twice, index).song.toStdString(), std::string("Hard - Band"));

	// The first versions of YARG do not have the checksums
	const QTemporaryDir old;
	Scores scores(old.path());
	scores.add(now, "Old", {"21, 4, 10, 5, 90, 10, 0, 0, 0.9"});
	CHECK_EQUAL(SongResult::readPlay({old.path()}, 0).song.toStdString(), std::string("Old - Band"));
	CHECK(SongResult::readPlay({old.path()}, 0).attempts.empty());
}

TEST(yarg, "report after a song, and of the songs played before")
{
	const QTemporaryDir dir;
	YargListener::defaultDirectory = dir.path();
	const QString song = QString(TEST_SONGS_DIR)+"/chart";
	Scores scores(dir.filePath("release"), true);
	YargListener listener;
	QStringList events;
	SongReport last;
	QObject::connect(&listener, &YargListener::signalResult, [&](const SongResult& result) {events << "result "+result.song;});
	QObject::connect(&listener, &YargListener::signalReport, [&](const SongReport& report, int play)
	{
		events << QString("report %1 %2").arg(play).arg(report.result.song);
		last = report;
	});
	const auto wait = [&](int count)
	{
		QElapsedTimer timer;
		timer.start();
		while (events.size()<count && timer.elapsed()<5000)
		{
			QCoreApplication::processEvents(QEventLoop::AllEvents, 10);
		}
	};
	listener.requestReport(0);
	wait(1);
	CHECK_EQUAL(events.join("|").toStdString(), std::string("report 0 "));
	CHECK(!last.isValid());

	// YARG says where the song is: the folder is not in its settings here
	YargReplay replay;
	const QString replayPath = song+"/prodrums-expertplus-1.replay";
	CHECK(YargReplay::read(replayPath, replay));
	const YargReplay::Player& player = replay.players[0];
	const auto writeSong = [&](const QString& text, const QString& json)
	{
		for (const auto& file : {std::make_pair(QString("currentSong.txt"), text), std::make_pair(QString("currentSong.json"), json)})
		{
			QFile output(dir.filePath("release/"+file.first));
			CHECK(output.open(QIODevice::WriteOnly));
			output.write(file.second.toUtf8());
		}
	};
	writeSong("Mine\nMe", QString::fromUtf8(QJsonDocument(QJsonObject{{"ActualLocation", song}}).toJson()));
	CHECK_EQUAL(YargListener::readSongFile(dir.path()).path.toStdString(), song.toStdString());
	qint64 time = 1000;
	const auto play = [&](int scene, int pause)
	{
		for (int i=0; i<3; ++i)
		{
			listener.processDatagram(createDatagram(NO_BEAT, 5, scene, pause), QHostAddress::LocalHost, time += 11);
		}
	};
	events.clear();
	bool bSong = false;
	QObject::connect(&listener, &YargListener::signalSong, [&bSong](const QString& name) {bSong = bSong || !name.isEmpty();});
	play(2, 1);
	for (int i=0; i<300 && !bSong; ++i)
	{
		QCoreApplication::processEvents(QEventLoop::AllEvents, 10);
		QThread::msleep(5);
	}
	CHECK(bSong);
	writeSong("", "");
	CHECK(YargListener::readSongFile(dir.path()).path.isEmpty());
	scores.addSong(QDateTime::currentDateTime(), "Mine", song, replayPath, QString("21, 5, %1, 3, %2, %3, 0, 0, 0.7").arg(player.score).arg(player.rightCount).arg(player.noteCount-player.rightCount));
	play(3, 0);
	wait(2);
	CHECK_EQUAL(events.join("|").toStdString(), std::string("result Mine - Band|report -1 Mine - Band"));
	CHECK_EQUAL(last.problem.toStdString(), std::string());
	CHECK(last.bDetailed);
	CHECK_EQUAL(last.result.extraHitCount, player.extraHitCount);
	CHECK_EQUAL(listener.getLastReport().longestStreak, player.longestStreak);

	// Later, with the folders in the settings of YARG
	events.clear();
	listener.requestReport(0);
	wait(1);
	CHECK(last.isValid() && !last.bDetailed);
	CHECK(last.problem.contains("not found"));
	QFile settings(dir.filePath("release/settings.json"));
	CHECK(settings.open(QIODevice::WriteOnly));
	settings.write(QJsonDocument(QJsonObject{{"SongFolders", QJsonArray{"", dir.filePath("missing"), QString(TEST_SONGS_DIR)}}}).toJson());
	settings.close();
	listener.requestReport(0);
	wait(2);
	CHECK(last.bDetailed);
	CHECK_EQUAL(events.last().toStdString(), std::string("report 0 Mine - Band"));
}
