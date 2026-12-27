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

#include "MidiSession.h"
#include "HitHistory.h"
#include "MidiMessage.h"

#include <QtCore/QFile>
#include <QtCore/QSaveFile>
#include <QtCore/QStringList>
#include <QtCore/QTextStream>

#include <algorithm>

static const char* CSV_HEADER = "time_ms,status,data1,data2";

static bool isHit(const MidiSession::Message& message)
{
	return (message.status & 0xF0)==0x90 && message.data2>0;
}

MidiSession::MidiSession(QObject* pParent): QObject(pParent),
	_bNewSession(true),
	_bModified(false)
{
}

MidiSession::~MidiSession()
{
}

size_t MidiSession::getHitCount() const
{
	return std::count_if(_messages.begin(), _messages.end(), isHit);
}

void MidiSession::onStarted()
{
	_waitingSong.clear();
	_bNewSession = true;
}

void MidiSession::onMidiIn(const MidiMessage& msg)
{
	if (_bNewSession)
	{
		_messages.swap(_waitingSong);
		_waitingSong.clear();
		_bNewSession = false;
	}

	const Message message = {msg.getTimestamp(), msg.getStatus(), msg.getOriginalNote(), msg.getValue()};
	add(message);
}

void MidiSession::onBeat(int time, int type, int source)
{
	if (!_bNewSession)
	{
		const Message message = {time, STATUS_BEAT, type, source};
		add(message);
	}
}

void MidiSession::onSong(int time, const QString& name)
{
	const Message message = {time, STATUS_SONG, 0, 0, name.simplified()};
	if (_bNewSession)
	{
		_waitingSong.assign(1, message);
	}
	else
	{
		add(message);
	}
}

void MidiSession::add(const Message& message)
{
	if (_messages.size()<MAX_MESSAGES)
	{
		List::iterator it = _messages.end();
		while (it!=_messages.begin() && message.time<(it-1)->time)
		{
			--it;
		}
		_messages.insert(it, message);
		_bModified = true;
	}
}

QString MidiSession::save(const QString& filePath)
{
	QSaveFile file(filePath);
	if (!file.open(QIODevice::WriteOnly|QIODevice::Text))
	{
		return file.errorString();
	}

	QTextStream stream(&file);
	stream << CSV_HEADER << '\n';
	for (const Message& message : _messages)
	{
		stream << message.time << ',' << message.status << ',' << message.data1 << ',' << message.data2;
		if (message.status==STATUS_SONG)
		{
			stream << ',' << message.text; // Last field: it can contain a comma
		}
		stream << '\n';
	}
	stream.flush();

	if (!file.commit())
	{
		return file.errorString();
	}
	_bModified = false;
	return QString();
}

QString MidiSession::load(const QString& filePath)
{
	QFile file(filePath);
	if (!file.open(QIODevice::ReadOnly|QIODevice::Text))
	{
		return file.errorString();
	}

	QTextStream stream(&file);
	const QString header = stream.readLine().trimmed();
	const bool bHits = header==HitHistory::CSV_HEADER; // channel, note, velocity
	if (header!=CSV_HEADER && !bHits)
	{
		return tr("This file is not a session");
	}

	List messages;
	for (int line=2; !stream.atEnd(); ++line)
	{
		const QString text = stream.readLine().trimmed();
		if (text.isEmpty())
		{
			continue;
		}

		const QStringList fields = text.split(',');
		int values[4] = {0, 0, 0, 0};
		const bool bSong = !bHits && fields.size()>=5 && fields[1].trimmed().toInt()==STATUS_SONG;
		bool bOk = fields.size()==4 || bSong;
		for (int i=0; bOk && i<4; ++i)
		{
			values[i] = fields[i].trimmed().toInt(&bOk);
		}

		if (bHits)
		{
			bOk = bOk && values[1]>=1 && values[1]<=16;
			values[1] += 0x90-1;
		}

		const Message message = {values[0], values[1], values[2], values[3], bSong ? text.section(',', 4) : QString()};
		bOk = bOk && message.time>=0 && message.status>=0x80 && message.status<=0xFF
			&& message.data1>=0 && message.data1<=127 && message.data2>=0 && message.data2<=127;
		if (!bOk || (!messages.empty() && message.time<messages.back().time) || messages.size()>=MAX_MESSAGES)
		{
			return tr("Line %1 is not valid: %2").arg(line).arg(text.left(80));
		}
		messages.push_back(message);
	}

	if (messages.empty())
	{
		return tr("This session is empty");
	}

	_messages.swap(messages);
	_bNewSession = true;
	_bModified = false;
	return QString();
}
