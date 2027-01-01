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

#include "SongReport.h"
#include "SongResult.h"
#include "SongTempo.h"

#include <QtCore/QByteArray>
#include <QtCore/QDateTime>
#include <QtCore/QElapsedTimer>
#include <QtCore/QHash>
#include <QtCore/QObject>
#include <QtNetwork/QHostAddress>

#include <functional>

class QUdpSocket;

/**
 * Receives the beats of the song from YARG. The name of the song is in a file written by YARG.
 * YARG broadcasts its state about 88 times per second when "Enable UDP data stream" is checked in its settings (Experimental).
 * It can be on another computer of the same network.
 */
class YargListener : public QObject
{
	Q_OBJECT

signals:
	/// @param type See MidiSession::BeatType
	void signalBeat(int type);

	/// A song starts
	/// @param name Empty if it is not known
	void signalSong(const QString& name);

	/// The song is finished, stopped, or starts again
	void signalSongFinished();

	/// Tempo and time signature of the current part of the song. Not valid when a song starts, unchanged after its end
	void signalRhythm(const SongRhythm&);

	/// A verse or a chorus begins
	/// @param type See MidiSession::SectionType
	void signalSection(int type);

	/// The last beat has finished a measure
	/// @param rhythm Exact rhythm of this measure. Not valid when a song starts
	void signalMeasure(const SongRhythm& rhythm);

	/// The song was played until its end, YARG displays the score
	void signalResult(const SongResult& result);

	/// What to know about a song, later than its result
	/// @param play -1 for the song which is finished, otherwise 0 for the last one, 1 for the one before...
	/// @param key The one of the result given to requestReport(), empty if only its number was given
	void signalReport(const SongReport& report, int play, const QString& key=QString());

public:
	/// Where to listen, only changed by the tests
	static QHostAddress	listenAddress;
	static quint16		listenPort;

	/// Folder of the saved data of YARG on this computer, also changed by the tests
	static QString		defaultDirectory;

	struct SongFile
	{
		bool	bFound;	///< The file exists, it is empty in the menus of YARG
		QString	name;	///< "Name - Artist" of the current song, empty if there is none
		QString	path;	///< Folder of the song, empty if it is not known
	};

	/// Can be slow with a shared folder of another computer
	static SongFile readSongFile(const QString& directory);

public:
	YargListener(QObject* pParent=NULL);
	virtual ~YargListener();

	bool isListening() const {return _pSocket!=NULL;}

	/**
	 * @param directory Folder of the saved data of YARG if it is not the default one, for example a shared folder of another computer
	 * @return true if it was another one
	 */
	bool setDirectory(const QString& directory);

	/// Where the songs already played are searched, even if YARG is not running
	QStringList getSavedDirectories() const;

	/// The songs played on other computers, see HistoryImport: each of its folders is read as a folder of saved data of YARG. Nothing is ever sent there
	void setImportDirectory(const QString& directory) {_importDirectory = directory;}
	const QString& getImportDirectory() const {return _importDirectory;}

	/// @return false in the menus, and if YARG sends nothing any more: it was closed during a song
	bool isSongPlayed() const;

	/// Port really used, 0 if not listening
	quint16 getPort() const;

	/**
	 * @param time In ms, used to ignore the beats sent all at once when a song does not start at the beginning
	 */
	void processDatagram(const QByteArray& datagram, const QHostAddress& sender, qint64 time);

public slots:
	void setEnabled(bool state);

	/// Signal the current song again, if any
	void repeatSong();

	/**
	 * Read one of the songs already played, even if YARG is not running now. See signalReport().
	 * @param play 0 for the last one, 1 for the one before...
	 */
	void requestReport(int play);

	/// A play which is already known: its number changes with each new song, and the other results are not in the same order everywhere
	void requestReport(const SongResult& result);

public:
	/// The answer is only given to the function
	void requestReport(int play, const std::function<void(const SongReport&)>& answer);

	/// @param key See SongResult::getKey()
	void requestReport(const QString& key, const std::function<void(const SongReport&)>& answer);

	/**
	 * Several attempts of the same song, read one after the other in another thread.
	 * @param keys See SongResult::getKey(). The ones which are not found are not in the answer
	 * @param songPath Folder or package of the song, see SongReport::create(): it is not searched again for each attempt
	 */
	void requestReports(const QStringList& keys, const QString& songPath, const std::function<void(const std::vector<SongReport>&)>& answer);

	/// Last song played until its end, not valid if there is none since eProDrums is started
	const SongResult& getLastResult() const {return _lastResult;}

	/// Report of the last song, not valid if there is none since eProDrums is started
	const SongReport& getLastReport() const {return _lastReport;}

private slots:
	void onReadyRead();

private:
	bool isLocal(const QHostAddress& sender);
	bool isSource(const QHostAddress& sender, qint64 time);
	void finishSong(int request, const QString& name);

	/// @return Folders where YARG writes the name of the song and the result
	QStringList getDirectories();

	/// In another thread
	void readResult();
	void readReport(const SongResult& result);

private:
	QUdpSocket*					_pSocket;
	QHash<QHostAddress, bool>	_senders;		///< true for the addresses of this computer
	QHostAddress				_source;		///< The only YARG used, null if there is none
	qint64						_sourceTime;	///< Time of its last datagram
	QElapsedTimer				_silence;		///< Since this datagram
	qint64						_lastBeatTime;	///< -1 if there is no previous beat
	SongTempo					_tempo;
	QString						_directory;
	QString						_importDirectory;
	int							_songRequest;	///< Number of the last name to read, the older ones are ignored
	int							_section;		///< Last value received
	QDateTime					_songDate;		///< Beginning of the last song, its result is written after
	SongResult					_lastResult;
	SongReport					_lastReport;
	QString						_songPath;		///< Folder of the last song, if it is known
	bool						_bSong;			///< A song is playing or paused
	bool						_bResultExpected;	///< The song is not stopped by the user until now
	bool						_bVersionLogged;
};
