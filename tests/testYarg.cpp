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
#include "Bench.h"
#include "MidiSession.h"
#include "YargListener.h"

#include <QtCore/QDateTime>
#include <QtCore/QDir>
#include <QtCore/QElapsedTimer>
#include <QtCore/QFile>
#include <QtCore/QTemporaryDir>
#include <QtNetwork/QUdpSocket>
#include <QtWidgets/QApplication>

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

	// The song of the previous start is forgotten
	session.onStarted();
	session.onSong(50, "Other");
	session.onStarted();
	CHECK_EQUAL(int(session.getMessages().size()), 3);
	session.onMidiIn(message);
	CHECK_EQUAL(int(session.getMessages().size()), 1);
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
