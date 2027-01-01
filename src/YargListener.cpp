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
#include <QtCore/QJsonDocument>
#include <QtCore/QJsonObject>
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

	const int SCENE_MENU = 1;
	const int SCENE_GAMEPLAY = 2;
	const int SCENE_SCORE = 3;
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

	/// @return Folder of the song which is played, empty if it is not known: all the versions of YARG do not write it
	QString readSongPath(const QString& path)
	{
		const int MAX_SIZE = 1048576;
		QFile file(path);
		if (!file.open(QIODevice::ReadOnly))
		{
			return QString();
		}
		const QJsonObject object = QJsonDocument::fromJson(file.read(MAX_SIZE)).object();
		for (const char* szKey : {"ActualLocation", "SortBasedLocation"})
		{
			const QString location = object[szKey].toString();
			if (!location.isEmpty() && QFileInfo::exists(location))
			{
				const QFileInfo info(location);
				const bool bNotes = QStringList({"mid", "midi", "chart", "ini"}).contains(info.suffix().toLower());
				return bNotes ? info.path() : info.filePath(); // A folder, or a package for Rock Band
			}
		}
		return QString();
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
	_bResultExpected(false),
	_bVersionLogged(false)
{
}

YargListener::~YargListener()
{
}

bool YargListener::isSongPlayed() const
{
	const int MAX_SILENCE = 3000;
	return _bSong && _silence.isValid() && !_silence.hasExpired(MAX_SILENCE);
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
		_bResultExpected = false;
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
	SongFile result = {false, QString(), QString()};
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
			result.path = readSongPath(path+"/currentSong.json");
		}
	}
	return result;
}

QStringList YargListener::getSavedDirectories() const
{
	QStringList directories = {defaultDirectory, _directory};
	if (!_importDirectory.isEmpty())
	{
		for (const QFileInfo& folder : QDir(_importDirectory).entryInfoList(QDir::Dirs|QDir::NoDotAndDotDot, QDir::Name))
		{
			directories << folder.filePath();
		}
	}
	return directories;
}

bool YargListener::setDirectory(const QString& directory)
{
	const bool bChanged = directory!=_directory;
	_directory = directory;
	return bChanged;
}

QStringList YargListener::getDirectories()
{
	QStringList directories;
	if (isLocal(_source))
	{
		directories << defaultDirectory;
	}
	if (!_directory.isEmpty())
	{
		directories << _directory;
	}
	return directories;
}

/**
 * YARG writes the result just before it displays the score.
 */
void YargListener::readResult()
{
	const QStringList directories = getDirectories();
	if (directories.isEmpty())
	{
		return;
	}

	const int CLOCK_DIFFERENCE = 60; // In s, with another computer
	const int tolerance = isLocal(_source) ? 1 : CLOCK_DIFFERENCE;
	const QDateTime from = _songDate.addSecs(-tolerance);
	const QDateTime to = QDateTime::currentDateTime().addSecs(tolerance);
	const auto read = [directories, from, to]()
	{
		const int MAX_TRIES = 5;
		const int RETRY_DELAY = 400;
		for (int i=0; i<MAX_TRIES; ++i)
		{
			if (i>0)
			{
				QThread::msleep(RETRY_DELAY);
			}
			for (const QString& directory : directories)
			{
				const SongResult& result = SongResult::read(directory, from, to);
				if (result.isValid())
				{
					return result;
				}
			}
		}
		return SongResult();
	};
	QtConcurrent::run(read).then(this, [this](const SongResult& result)
	{
		if (result.isValid())
		{
			_lastResult = result;
			emit signalResult(result);
			readReport(result);
		}
		else
		{
			std::cout << tr("Result of the song: YARG has not saved a score for the drums").toStdString() << std::endl;
		}
	});
}

/**
 * Can be long: the folder of the song may be unknown.
 */
void YargListener::readReport(const SongResult& result)
{
	const QString songPath = _songPath;
	QtConcurrent::run([result, songPath]() {return SongReport::create(result, songPath);}).then(this, [this](const SongReport& report)
	{
		_lastReport = report;
		if (!report.bDetailed)
		{
			std::cout << tr("Report of the song without details: %1").arg(report.problem).toStdString() << std::endl;
		}
		emit signalReport(report, -1);
	});
}

void YargListener::requestReport(int play)
{
	requestReport(play, [this, play](const SongReport& report) {emit signalReport(report, play);});
}

void YargListener::requestReport(const SongResult& result)
{
	const QStringList directories = getSavedDirectories();
	const auto read = [directories, result]()
	{
		int play = 0;
		const SongResult& found = SongResult::readPlay(directories, result.getKey(), play); // With the previous attempts
		return std::make_pair(SongReport::create(found.isValid() ? found : result), play);
	};
	QtConcurrent::run(read).then(this, [this, result](const std::pair<SongReport, int>& report) {emit signalReport(report.first, report.second, result.getKey());});
}

void YargListener::requestReport(const QString& key, const std::function<void(const SongReport&)>& answer)
{
	const QStringList directories = getSavedDirectories();
	const auto read = [directories, key]()
	{
		int play = 0;
		const SongResult& result = SongResult::readPlay(directories, key, play);
		return result.isValid() ? SongReport::create(result) : SongReport();
	};
	QtConcurrent::run(read).then(this, answer);
}

void YargListener::requestReports(const QStringList& keys, const QString& songPath, const std::function<void(const std::vector<SongReport>&)>& answer)
{
	const QStringList directories = getSavedDirectories();
	const auto read = [directories, keys, songPath]()
	{
		std::vector<SongReport> reports;
		for (const QString& key : keys)
		{
			int play = 0;
			const SongResult& result = SongResult::readPlay(directories, key, play);
			if (result.isValid())
			{
				reports.push_back(SongReport::create(result, songPath));
			}
		}
		return reports;
	};
	QtConcurrent::run(read).then(this, answer);
}

void YargListener::requestReport(int play, const std::function<void(const SongReport&)>& answer)
{
	const QStringList directories = getSavedDirectories();
	const auto read = [directories, play]()
	{
		const SongResult& result = SongResult::readPlay(directories, play);
		return result.isValid() ? SongReport::create(result) : SongReport();
	};
	QtConcurrent::run(read).then(this, answer);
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

	const QStringList directories = getDirectories();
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
		SongFile result = {false, QString(), QString()};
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
					result.path = file.path;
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
		if (!result.path.isEmpty())
		{
			_songPath = result.path; // Also if it is late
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
		_bResultExpected = false;
		std::cout << (isLocal(sender) ? tr("YARG found on this computer") : tr("YARG found on another computer: %1").arg(sender.toString())).toStdString() << std::endl;
	}
	_sourceTime = time;
	_silence.start();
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
			_songDate = QDateTime::currentDateTime();
			_songPath.clear();
			_bResultExpected = scene==SCENE_GAMEPLAY;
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

	if (_bResultExpected && (scene==SCENE_SCORE || scene==SCENE_MENU))
	{
		_bResultExpected = false;
		if (scene==SCENE_SCORE)
		{
			readResult();
		}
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
