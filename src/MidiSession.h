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
#include <QtCore/QString>

#include <vector>

class MidiMessage;

/**
 * All the messages received from the drum kit since the last start, before any processing (the pedal of the hi-hat included).
 * A session can be saved and replayed later with other settings, without the drum kit.
 */
class MidiSession : public QObject
{
	Q_OBJECT

public:
	struct Message
	{
		int time;	///< In ms, never decreases
		int status;
		int data1;
		int data2;
	};
	typedef std::vector<Message> List;

	static const size_t MAX_MESSAGES = 1000000;

public:
	MidiSession(QObject* pParent=NULL);
	virtual ~MidiSession();

	const List& getMessages() const {return _messages;}
	size_t getHitCount() const;

	/**
	 * @return true if some messages were received since the last save
	 */
	bool isModified() const {return _bModified;}

	/**
	 * Save and load a csv file. The hit recordings can also be loaded.
	 * @return error message, empty if there is no error
	 */
	QString save(const QString& filePath);
	QString load(const QString& filePath);

public slots:
	/**
	 * The next message begins a new session. The current one is kept until then.
	 */
	void onStarted();
	void onMidiIn(const MidiMessage&);

private:
	List	_messages;
	bool	_bNewSession;
	bool	_bModified;
};
