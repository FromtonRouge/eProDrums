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
#include "SongResult.h"
#include "SongTempo.h"

#include <QtCore/QStringList>
#include <QtCore/QDir>
#include <QtCore/QFile>
#include <QtCore/QFileInfo>
#include <QtCore/QRegularExpression>
#include <QtCore/QSaveFile>
#include <QtCore/QTextStream>

#include <algorithm>

static const char* CSV_HEADER = "time_ms,status,data1,data2";

bool MidiSession::isHit(const Message& message)
{
	return (message.status & 0xF0)==0x90 && message.data2>0;
}

static bool hasText(int status)
{
	return status==MidiSession::STATUS_SONG || status==MidiSession::STATUS_RHYTHM;
}

MidiSession::MidiSession(QObject* pParent): QObject(pParent),
	_startTime(0),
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
		_startDate = QDateTime::currentDateTime();
		_startTime = msg.getTimestamp();
		_recordingPath.clear();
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
		// The name can arrive after the first measure
		removeWaiting(STATUS_SONG);
		_waitingSong.push_back(message);
	}
	else
	{
		add(message);
	}
}

void MidiSession::onRhythm(int time, const SongRhythm& rhythm)
{
	const Message message = {time, STATUS_RHYTHM, 0, 0, rhythm.toString()};
	if (_bNewSession)
	{
		removeWaiting(STATUS_RHYTHM);
		if (!rhythm.isValid())
		{
			removeWaiting(STATUS_SECTION); // Next song
		}
		List::iterator it = _waitingSong.end();
		while (it!=_waitingSong.begin() && time<(it-1)->time)
		{
			--it;
		}
		_waitingSong.insert(it, message);
	}
	else
	{
		add(message);
	}
}

void MidiSession::onSection(int time, int type)
{
	const Message message = {time, STATUS_SECTION, type, 0};
	if (_bNewSession)
	{
		removeWaiting(STATUS_SECTION);
		_waitingSong.push_back(message);
	}
	else
	{
		add(message);
	}
}

void MidiSession::onResult(int time, const SongResult& result)
{
	if (!_bNewSession)
	{
		const Message message = {time, STATUS_SONG, SONG_RESULT, 0, result.toString()};
		add(message);
	}
}

void MidiSession::removeWaiting(int status)
{
	_waitingSong.erase(std::remove_if(_waitingSong.begin(), _waitingSong.end(), [status](const Message& message) {return message.status==status;}), _waitingSong.end());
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
		if (hasText(message.status))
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

QString MidiSession::saveRecording(const QString& directory)
{
	const int MIN_DURATION = 10000; // The pedal always moves a little
	if (!_bModified || _messages.empty() || (getHitCount()==0 && _messages.back().time-_messages.front().time<MIN_DURATION))
	{
		return QString();
	}

	QDir dir(directory);
	if (!dir.mkpath("."))
	{
		return tr("The folder can't be created");
	}

	if (_recordingPath.isEmpty() || QFileInfo(_recordingPath).dir()!=dir)
	{
		_recordingPath = dir.filePath(_startDate.toString("'auto-'yyyyMMdd-HHmmss'.csv'"));
	}
	const QString error = save(_recordingPath);
	if (!error.isEmpty())
	{
		return error;
	}

	// The name contains the date: sorted from the oldest to the newest. A renamed file is kept
	const QRegularExpression expression("^auto-\\d{8}-\\d{6}\\.csv$");
	const QStringList files = dir.entryList(QStringList("auto-*.csv"), QDir::Files, QDir::Name).filter(expression);
	for (int i=0; i<files.size()-MAX_RECORDINGS; ++i)
	{
		if (files[i]!=QFileInfo(_recordingPath).fileName())
		{
			dir.remove(files[i]);
		}
	}
	emit signalRecorded(_recordingPath);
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
		const bool bText = !bHits && fields.size()>=5 && hasText(fields[1].trimmed().toInt());
		bool bOk = fields.size()==4 || bText;
		for (int i=0; bOk && i<4; ++i)
		{
			values[i] = fields[i].trimmed().toInt(&bOk);
		}

		if (bHits)
		{
			bOk = bOk && values[1]>=1 && values[1]<=16;
			values[1] += 0x90-1;
		}

		const Message message = {values[0], values[1], values[2], values[3], bText ? text.section(',', 4) : QString()};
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
	_recordingPath.clear();
	_bNewSession = true;
	_bModified = false;

	// An automatic recording has the date of the first message of the drum kit in its name
	static const QRegularExpression EXPRESSION("^auto-(\\d{8}-\\d{6})\\.csv$");
	const QRegularExpressionMatch match = EXPRESSION.match(QFileInfo(filePath).fileName());
	const List::const_iterator first = std::find_if(_messages.begin(), _messages.end(), [](const Message& message) {return message.status<0xF0;});
	_startDate = match.hasMatch() && first!=_messages.end() ? QDateTime::fromString(match.captured(1), "yyyyMMdd-HHmmss") : QDateTime();
	_startTime = first!=_messages.end() ? first->time : 0;
	return QString();
}

QDateTime MidiSession::getDate(int time) const
{
	return _startDate.isValid() && !_messages.empty() ? _startDate.addMSecs(time-_startTime) : QDateTime();
}
