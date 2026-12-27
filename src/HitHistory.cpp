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

#include "HitHistory.h"
#include "MidiMessage.h"
#include "MidiSession.h"

#include <QtCore/QFile>
#include <QtCore/QSaveFile>
#include <QtCore/QTextStream>

const char* const HitHistory::CSV_HEADER = "time_ms,channel,note,velocity";

HitHistory::HitHistory(QObject* pParent): QObject(pParent),
	_timeOffset(0),
	_bModified(false)
{
}

HitHistory::~HitHistory()
{
}

void HitHistory::clear()
{
	_hits.clear();
	_timeOffset = 0;
	_bModified = false;
	emit changed();
}

HitHistory::Hit HitHistory::createHit(const MidiMessage& msg) const
{
	Hit hit;
	hit.time = msg.getTimestamp()+_timeOffset;
	hit.channel = msg.getChannel();
	hit.note = msg.getOriginalNote();
	hit.velocity = msg.getValue();
	return hit;
}

void HitHistory::onMidiIn(const MidiMessage& msg)
{
	if (!msg.isNoteOnMsg() || msg.getValue()<=0)
	{
		return;
	}

	if (_hits.size()>=MAX_HITS)
	{
		// Remove several hits at once, a vector is slow to move
		_hits.erase(_hits.begin(), _hits.begin()+MAX_HITS/10);
	}

	Hit hit = createHit(msg);
	if (!_hits.empty() && hit.time<_hits.back().time)
	{
		// The midi clock restarts from 0 each time the user clicks on "Start"
		const int PAUSE = 5000;
		const int offset = _hits.back().time+PAUSE-hit.time;
		_timeOffset += offset;
		hit.time += offset;
	}

	_hits.push_back(hit);
	_bModified = true;
	emit changed();
}

void HitHistory::setHits(const MidiSession& session)
{
	_hits.clear();
	_timeOffset = 0;
	for (const MidiSession::Message& message : session.getMessages())
	{
		onMidiIn(MidiMessage(message.time, static_cast<MidiMessage::Status>(message.status), message.data1, message.data2));
	}
	_bModified = false;
	emit changed();
}

QString HitHistory::save(const QString& filePath)
{
	QSaveFile file(filePath);
	if (!file.open(QIODevice::WriteOnly|QIODevice::Text))
	{
		return file.errorString();
	}

	QTextStream stream(&file);
	stream << CSV_HEADER << '\n';
	for (const Hit& hit : _hits)
	{
		stream << hit.time << ',' << hit.channel << ',' << hit.note << ',' << hit.velocity << '\n';
	}
	stream.flush();

	if (!file.commit())
	{
		return file.errorString();
	}
	_bModified = false;
	return QString();
}

QString HitHistory::load(const QString& filePath)
{
	QFile file(filePath);
	if (!file.open(QIODevice::ReadOnly|QIODevice::Text))
	{
		return file.errorString();
	}

	QTextStream stream(&file);
	if (stream.readLine().trimmed()!=CSV_HEADER)
	{
		return tr("This file is not a hit recording");
	}

	List hits;
	for (int line=2; !stream.atEnd(); ++line)
	{
		const QString text = stream.readLine().trimmed();
		if (text.isEmpty())
		{
			continue;
		}

		const QStringList fields = text.split(',');
		int values[4] = {0, 0, 0, 0};
		bool bOk = fields.size()==4;
		for (int i=0; bOk && i<4; ++i)
		{
			values[i] = fields[i].trimmed().toInt(&bOk);
		}

		const Hit hit = {values[0], values[1], values[2], values[3]};
		bOk = bOk && hit.time>=0 && hit.channel>=1 && hit.channel<=16 && hit.note>=0 && hit.note<=127 && hit.velocity>=1 && hit.velocity<=127;
		if (!bOk || (!hits.empty() && hit.time<hits.back().time))
		{
			return tr("Line %1 is not valid: %2").arg(line).arg(text.left(80));
		}
		hits.push_back(hit);
	}

	if (hits.size()>MAX_HITS)
	{
		hits.erase(hits.begin(), hits.end()-MAX_HITS);
	}
	_hits.swap(hits);
	_timeOffset = 0;
	_bModified = false;
	emit changed();
	return QString();
}
