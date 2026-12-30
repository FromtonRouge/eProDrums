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

#include <QtCore/QObject>
#include <QtCore/QDateTime>
#include <QtCore/QString>

#include <vector>

class MidiMessage;
struct SongResult;
struct SongRhythm;

/**
 * All the messages received from the drum kit since the last start, before any processing (the pedal of the hi-hat included).
 * A session can be saved and replayed later with other settings, without the drum kit.
 */
class MidiSession : public QObject
{
	Q_OBJECT

signals:
	/// Written by saveRecording()
	void signalRecorded(const QString& path);

public:
	struct Message
	{
		int time;	///< In ms, never decreases
		int status;
		int data1;
		int data2;
		QString text;	///< Only for a song, its rhythm and its result
	};
	typedef std::vector<Message> List;

	/// Beat of the song or of the metronome
	enum BeatType
	{
		BEAT_MEASURE,	///< First beat of a measure
		BEAT_STRONG,
		BEAT_WEAK
	};

	/// Added to the type of a beat of the metronome in a silent measure
	static const int BEAT_SILENT = 0x10;

	/// Added to the type of the first beat after a start of the metronome
	static const int BEAT_START = 0x20;

	static BeatType getBeatType(int type) {return BeatType(type&~(BEAT_SILENT|BEAT_START));}

	enum BeatSource
	{
		SOURCE_YARG,
		SOURCE_METRONOME
	};

	/// Part of the song
	enum SectionType
	{
		SECTION_VERSE,
		SECTION_CHORUS,
		SECTION_COUNT
	};

	static const size_t MAX_MESSAGES = 1000000;

	/// Status of a beat of the song, data1 is its BeatType, data2 its BeatSource. This status is not defined in the midi norm: a drum kit does not send it
	static const int STATUS_BEAT = 0xFD;

	/// Beginning of a song, text is its name. Not defined in the midi norm either
	static const int STATUS_SONG = 0xF9;

	/// data1 of STATUS_SONG at the end of a song, text is then its result, see SongResult::toString(). The older versions of eProDrums display it as a song
	static const int SONG_RESULT = 1;

	/// Tempo and time signature of the song from this time, see SongRhythm::toString(). Not defined in the midi norm either
	static const int STATUS_RHYTHM = 0xF5;

	/// Beginning of a verse or a chorus, data1 is its SectionType. Not defined in the midi norm either
	static const int STATUS_SECTION = 0xF4;

public:
	MidiSession(QObject* pParent=NULL);
	virtual ~MidiSession();

	const List& getMessages() const {return _messages;}
	size_t getHitCount() const;
	static bool isHit(const Message& message);

	/**
	 * @return true if some messages were received since the last save
	 */
	bool isModified() const {return _bModified;}

	/// @return Date of a time of the session. Not valid if it is not known: a file which is not an automatic recording
	QDateTime getDate(int time) const;

	/**
	 * Save and load a csv file. The hit recordings can also be loaded.
	 * @return error message, empty if there is no error
	 */
	QString save(const QString& filePath);
	QString load(const QString& filePath);

	/// Number of automatic recordings kept by saveRecording()
	static const int MAX_RECORDINGS = 30;

	/**
	 * Write the session in a file named with the date of its first message, if it is not saved yet. The oldest automatic
	 * recordings are deleted, never the other files. Nothing is done if there is no hit and almost no message.
	 * @return error message, empty if there is no error
	 */
	QString saveRecording(const QString& directory);

public slots:
	/**
	 * The next message begins a new session. The current one is kept until then.
	 */
	void onStarted();
	void onMidiIn(const MidiMessage&);

	/// The beats before the first message of the drum kit are not recorded: the current session is kept
	void onBeat(int time, int type, int source=SOURCE_YARG);

	/// The song which starts just before the first message is recorded with it
	void onSong(int time, const QString& name);

	/// The rhythm known before the first message is recorded with it
	void onRhythm(int time, const SongRhythm& rhythm);

	/// Not recorded before the first message
	void onResult(int time, const SongResult& result);

	/// The last section before the first message is recorded with it
	void onSection(int time, int type);

private:
	/// The messages stay sorted by time: a click of the metronome is known before it is heard
	void add(const Message& message);

	/// Forget what is not recorded yet
	void removeWaiting(int status);

private:
	List	_messages;
	List	_waitingSong;	///< Last song started before the first message, its last rhythm and its last section, empty if there is none
	QDateTime	_startDate;		///< Date of the first message of the drum kit, not valid if it is not known
	int			_startTime;		///< Its time
	QString		_recordingPath;	///< File written by saveRecording() for this session
	bool	_bNewSession;
	bool	_bModified;
};
