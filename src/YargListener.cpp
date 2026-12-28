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
#include "YargListener.h"
#include "MidiSession.h"

#include <QtCore/QDateTime>
#include <QtCore/QDir>
#include <QtCore/QElapsedTimer>
#include <QtCore/QFile>
#include <QtCore/QFileInfo>
#include <QtCore/QStringList>
#include <QtCore/QThread>
#include <QtCore/QTimer>
#include <QtCore/QtEndian>
#include <QtConcurrent/QtConcurrentRun>
#include <QtNetwork/QNetworkInterface>
#include <QtNetwork/QUdpSocket>

#include <cstring>
#include <iostream>

QHostAddress YargListener::listenAddress(QHostAddress::AnyIPv4); // The broadcasts are not received on the local host
quint16 YargListener::listenPort = 36107;
QString YargListener::defaultDirectory =
#if defined(Q_OS_WIN)
	QDir::homePath()+"/AppData/LocalLow/YARC/YARG";
#elif defined(Q_OS_MACOS)
	QDir::homePath()+"/Library/Application Support/YARC/YARG";
#else
	QDir::homePath()+"/.config/unity3d/YARC/YARG";
#endif

namespace
{
	// Beginning of a datagram, the same in all the versions
	const char HEADER[] = "GRAY"; // "YARG" in little endian
	const int OFFSET_VERSION = 4;
	const int OFFSET_SCENE = 6;
	const int OFFSET_PAUSE = 7;
	const int OFFSET_BPM = 9;
	const int OFFSET_SECTION = 13;

	const int SCENE_GAMEPLAY = 2;
	const int SCENE_PRACTICE = 5;
	// Names of the lights of the venue, the other sections are not sent
	const int LIGHTING_CHORUS = 2;
	const int LIGHTING_VERSE = 5;

	const int UNPAUSED = 1;
	const int PAUSED = 2;

	/**
	 * @return Position of the beat in the datagram, -1 if the version is not known
	 */
	int getBeatOffset(int version)
	{
		if (version==5)
		{
			return 40; // The duration of the fog was added before
		}
		return version<5 ? 38 : -1;
	}

	/// Little endian float, the size is already checked
	float getBpm(const QByteArray& datagram)
	{
		const quint32 bits = qFromLittleEndian<quint32>(datagram.constData()+OFFSET_BPM);
		float bpm;
		std::memcpy(&bpm, &bits, sizeof(bpm));
		return bpm;
	}
}

YargListener::YargListener(QObject* pParent): QObject(pParent),
	_pSocket(NULL),
	_sourceTime(0),
	_lastBeatTime(-1),
	_songRequest(0),
	_section(0),
	_bSong(false),
	_bVersionLogged(false)
{
}

YargListener::~YargListener()
{
}

quint16 YargListener::getPort() const
{
	return _pSocket ? _pSocket->localPort() : 0;
}

void YargListener::setEnabled(bool state)
{
	if (state==isListening())
	{
		return;
	}

	if (!state)
	{
		_bSong = false;
		++_songRequest;
		delete _pSocket;
		_pSocket = NULL;
		return;
	}

	_senders.clear();
	_source.clear();
	_lastBeatTime = -1;
	_bSong = false;
	_bVersionLogged = false;
	_pSocket = new QUdpSocket(this);
	connect(_pSocket, SIGNAL(readyRead()), this, SLOT(onReadyRead()));

	// The port can be shared with the other programs that listen to YARG
	if (!_pSocket->bind(listenAddress, listenPort, QUdpSocket::ShareAddress|QUdpSocket::ReuseAddressHint))
	{
		std::cout << tr("Cannot receive the beats of YARG on the port %1: %2").arg(listenPort).arg(_pSocket->errorString()).toStdString() << std::endl;
		delete _pSocket;
		_pSocket = NULL;
	}
}

void YargListener::onReadyRead()
{
	QElapsedTimer timer;
	timer.start();
	while (_pSocket && _pSocket->hasPendingDatagrams())
	{
		QByteArray datagram(int(_pSocket->pendingDatagramSize()), 0);
		QHostAddress sender;
		if (_pSocket->readDatagram(datagram.data(), datagram.size(), &sender)==datagram.size())
		{
			processDatagram(datagram, sender, timer.msecsSinceReference());
		}
	}
}

bool YargListener::isLocal(const QHostAddress& sender)
{
	const QHash<QHostAddress, bool>::const_iterator it = _senders.constFind(sender);
	if (it!=_senders.constEnd())
	{
		return *it;
	}

	const bool bLocal = sender.isLoopback() || QNetworkInterface::allAddresses().contains(sender);
	_senders.insert(sender, bLocal);
	return bLocal;
}

/**
 * Each edition of the game has its own folder (release, nightly...), the directory can be the parent folder or one of them.
 */
YargListener::SongFile YargListener::readSongFile(const QString& directory)
{
	const int MAX_SIZE = 4096;
	SongFile result = {false, QString()};
	if (directory.isEmpty())
	{
		return result;
	}

	QStringList directories(directory);
	for (const QFileInfo& subDirectory : QDir(directory).entryInfoList(QDir::Dirs|QDir::NoDotAndDotDot))
	{
		directories << subDirectory.filePath();
	}

	QDateTime lastModified;
	for (const QString& path : directories)
	{
		// The size is not checked: it can be an old one in a shared folder
		QFile file(path+"/currentSong.txt");
		if (!file.open(QIODevice::ReadOnly))
		{
			continue;
		}
		result.bFound = true;

		const QStringList lines = QString::fromUtf8(file.read(MAX_SIZE)).split('\n');
		const QString name = lines[0].simplified();
		const QString artist = lines.value(1).simplified();
		const QDateTime modified = QFileInfo(file).lastModified();
		if (!name.isEmpty() && (result.name.isEmpty() || modified>lastModified))
		{
			result.name = artist.isEmpty() ? name : name+" - "+artist;
			lastModified = modified;
		}
	}
	return result;
}

/**
 * The name is read in another thread: the hits must not wait for a shared folder.
 */
void YargListener::repeatSong()
{
	if (!_bSong)
	{
		return;
	}

	QStringList directories;
	if (isLocal(_source))
	{
		directories << defaultDirectory;
	}
	if (!_directory.isEmpty())
	{
		directories << _directory;
	}

	const int request = ++_songRequest;
	if (directories.isEmpty())
	{
		finishSong(request, QString());
		return;
	}

	const auto read = [directories]()
	{
		const int MAX_TRIES = 3;
		const int RETRY_DELAY = 250;
		SongFile result = {false, QString()};
		for (int i=0; i<MAX_TRIES && result.name.isEmpty(); ++i)
		{
			if (i>0)
			{
				QThread::msleep(RETRY_DELAY); // YARG may be writing the file
			}
			for (const QString& directory : directories)
			{
				const SongFile& file = readSongFile(directory);
				result.bFound = result.bFound || file.bFound;
				if (!file.name.isEmpty())
				{
					result.name = file.name;
					break;
				}
			}
		}
		return result;
	};
	QtConcurrent::run(read).then(this, [this, request, directories](const SongFile& result)
	{
		if (!result.bFound)
		{
			std::cout << tr("Name of the song: no file currentSong.txt in %1").arg(directories.join(", ")).toStdString() << std::endl;
		}
		finishSong(request, result.name);
	});

	// The other computer may not answer
	const int MAX_WAIT = 1500;
	QTimer::singleShot(MAX_WAIT, this, [this, request]() {finishSong(request, QString());});
}

void YargListener::finishSong(int request, const QString& name)
{
	if (request==_songRequest)
	{
		++_songRequest; // Only once
		emit signalSong(name);
	}
}

/**
 * Several persons can play on the same network: only one YARG is used, until it stops.
 * The one of this computer has the priority.
 */
bool YargListener::isSource(const QHostAddress& sender, qint64 time)
{
	const int MAX_SILENCE = 2000;
	if (sender!=_source)
	{
		const bool bStopped = _source.isNull() || time-_sourceTime>MAX_SILENCE;
		if (!bStopped && (isLocal(_source) || !isLocal(sender)))
		{
			return false;
		}
		_source = sender;
		_lastBeatTime = -1;
		_bSong = false;
		std::cout << (isLocal(sender) ? tr("YARG found on this computer") : tr("YARG found on another computer: %1").arg(sender.toString())).toStdString() << std::endl;
	}
	_sourceTime = time;
	return true;
}

void YargListener::processDatagram(const QByteArray& datagram, const QHostAddress& sender, qint64 time)
{
	if (datagram.size()<=OFFSET_PAUSE || !datagram.startsWith(HEADER) || !isSource(sender, time))
	{
		return;
	}

	const int version = quint8(datagram[OFFSET_VERSION]);
	const int beatOffset = getBeatOffset(version);
	if (beatOffset<0)
	{
		if (!_bVersionLogged)
		{
			_bVersionLogged = true;
			std::cout << tr("The version %1 of the data stream of YARG is not supported: no beat in the graph").arg(version).toStdString() << std::endl;
		}
		return;
	}

	if (datagram.size()<=beatOffset)
	{
		return;
	}

	// While a song is loading, or loading again after a restart, YARG is neither paused nor unpaused
	const int scene = quint8(datagram[OFFSET_SCENE]);
	const int pause = quint8(datagram[OFFSET_PAUSE]);
	const bool bSong = (scene==SCENE_GAMEPLAY || scene==SCENE_PRACTICE) && (pause==UNPAUSED || pause==PAUSED);
	if (bSong!=_bSong)
	{
		_bSong = bSong;
		if (bSong)
		{
			_section = quint8(datagram[OFFSET_SECTION]); // If the song has already begun, the beginning of this section is not known
			_tempo.reset();
			emit signalRhythm(SongRhythm());
			emit signalMeasure(SongRhythm());
		}
		else
		{
			emit signalSongFinished();
		}
		repeatSong();
	}

	if (!bSong || pause==PAUSED)
	{
		return;
	}

	const int section = quint8(datagram[OFFSET_SECTION]);
	if (section!=_section)
	{
		_section = section;
		if (section==LIGHTING_VERSE || section==LIGHTING_CHORUS)
		{
			emit signalSection(section==LIGHTING_VERSE ? MidiSession::SECTION_VERSE : MidiSession::SECTION_CHORUS);
		}
	}

	// Each beat is in only one datagram, the other ones contain another value
	const int beat = quint8(datagram[beatOffset]);
	if (beat>MidiSession::BEAT_WEAK)
	{
		return;
	}

	// When the song starts in the middle, YARG sends all the previous beats at once
	const int MIN_INTERVAL = 50;
	const bool bTooClose = _lastBeatTime>=0 && time-_lastBeatTime<MIN_INTERVAL;
	_lastBeatTime = time;
	if (!bTooClose)
	{
		emit signalBeat(beat);
		if (_tempo.addBeat(beat, getBpm(datagram), time))
		{
			emit signalRhythm(_tempo.getRhythm());
		}
		if (_tempo.getLastMeasure().isValid())
		{
			emit signalMeasure(_tempo.getLastMeasure());
		}
	}
}
