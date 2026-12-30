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
#include "PadHistory.h"

#include <QtCore/QCoreApplication>
#include <QtCore/QDir>
#include <QtCore/QFile>
#include <QtCore/QFileInfo>
#include <QtCore/QJsonArray>
#include <QtCore/QJsonDocument>
#include <QtCore/QLocale>
#include <QtCore/QSaveFile>
#include <QtCore/QStandardPaths>

#include <algorithm>

namespace
{
	const int MIN_CASES = 5;			// In the last session, or in the ones before for a progress
	const double MIN_RATE = 5;			// For 1000 hits: less is not a problem
	const double CHANGE_RATIO = 2;		// Twice as much, or half as much

	QString tr(const char* szText) {return QCoreApplication::translate("PadHistory", szText);}

	int getCount(const PadHistory::Pad& pad, int kind)
	{
		return kind==PadHistory::DOUBLE_HITS ? pad.doubleHits : kind==PadHistory::WEAK_HITS ? pad.weakHits : pad.clipped;
	}

	const char* const KIND_KEYS[] = {"double_hits", "very_weak_false_hits", "hits_at_maximum_velocity"};
}

int PadHistory::Session::getHitCount() const
{
	int count = 0;
	for (const Pad& pad : pads)
	{
		count += pad.hits;
	}
	return count;
}

const PadHistory::Pad* PadHistory::Session::find(const QString& trigger) const
{
	const auto it = std::find_if(pads.begin(), pads.end(), [&trigger](const Pad& pad) {return pad.trigger==trigger;});
	return it==pads.end() ? nullptr : &*it;
}

QString PadHistory::getDefaultPath()
{
	return QDir(QStandardPaths::writableLocation(QStandardPaths::AppLocalDataLocation)).filePath("pad-history.json");
}

QString PadHistory::open(const QString& path)
{
	_path = path;
	_sessions.clear();
	QFile file(path);
	if (!file.exists())
	{
		return QString();
	}
	if (!file.open(QIODevice::ReadOnly))
	{
		return file.errorString();
	}
	QJsonParseError error;
	const QJsonDocument document = QJsonDocument::fromJson(file.readAll(), &error);
	if (!document.isObject())
	{
		return tr("The history of the pads can't be read: %1").arg(error.errorString());
	}
	for (const QJsonValue& value : document.object()["sessions"].toArray())
	{
		const QJsonObject object = value.toObject();
		Session session;
		session.id = object["id"].toString();
		session.date = QDateTime::fromString(object["date"].toString(), Qt::ISODate);
		session.kit = object["kit"].toString();
		session.duration = object["duration"].toInt();
		for (const QJsonValue& padValue : object["pads"].toArray())
		{
			const QJsonObject padObject = padValue.toObject();
			Pad pad;
			pad.trigger = padObject["trigger"].toString();
			pad.hits = padObject["hits"].toInt();
			pad.doubleHits = padObject["double_hits"].toInt();
			pad.weakHits = padObject["weak_hits"].toInt();
			pad.clipped = padObject["clipped"].toInt();
			if (!pad.trigger.isEmpty() && pad.hits>0)
			{
				session.pads.push_back(pad);
			}
		}
		if (!session.id.isEmpty() && session.date.isValid())
		{
			_sessions.push_back(session);
		}
	}
	std::stable_sort(_sessions.begin(), _sessions.end(), [](const Session& left, const Session& right) {return left.date<right.date;});
	return QString();
}

QString PadHistory::record(const Session& session)
{
	_sessions.erase(std::remove_if(_sessions.begin(), _sessions.end(), [&session](const Session& other) {return other.id==session.id;}), _sessions.end());
	_sessions.push_back(session);
	std::stable_sort(_sessions.begin(), _sessions.end(), [](const Session& left, const Session& right) {return left.date<right.date;});
	if (_sessions.size()>size_t(MAX_SESSIONS))
	{
		_sessions.erase(_sessions.begin(), _sessions.end()-MAX_SESSIONS);
	}
	return write();
}

QByteArray PadHistory::getContent() const
{
	if (_sessions.empty())
	{
		return QByteArray();
	}
	QJsonArray sessions;
	for (const Session& session : _sessions)
	{
		QJsonArray pads;
		for (const Pad& pad : session.pads)
		{
			pads.append(QJsonObject{{"trigger", pad.trigger}, {"hits", pad.hits}, {"double_hits", pad.doubleHits}, {"weak_hits", pad.weakHits}, {"clipped", pad.clipped}});
		}
		sessions.append(QJsonObject{{"id", session.id}, {"date", session.date.toString(Qt::ISODate)}, {"kit", session.kit}, {"duration", session.duration}, {"pads", pads}});
	}
	return QJsonDocument(QJsonObject{{"version", 1}, {"sessions", sessions}}).toJson();
}

QString PadHistory::write() const
{
	if (_path.isEmpty())
	{
		return QString(); // Only in memory
	}
	if (!QFileInfo(_path).dir().mkpath("."))
	{
		return tr("The folder can't be created");
	}
	QSaveFile file(_path);
	const QByteArray content = getContent();
	if (!file.open(QIODevice::WriteOnly) || file.write(content)!=content.size() || !file.commit())
	{
		return file.errorString();
	}
	return QString();
}

QStringList PadHistory::getKits() const
{
	QStringList kits;
	for (size_t i=_sessions.size(); i-->0;)
	{
		if (!kits.contains(_sessions[i].kit))
		{
			kits << _sessions[i].kit;
		}
	}
	return kits;
}

PadHistory::State PadHistory::getState(const QString& kit) const
{
	State state;
	state.kit = kit.isEmpty() && !_sessions.empty() ? _sessions.back().kit : kit;
	std::vector<const Session*> sessions;
	for (const Session& session : _sessions)
	{
		if (session.kit==state.kit && session.getHitCount()>=MIN_SESSION_HITS)
		{
			sessions.push_back(&session);
		}
	}
	state.sessionCount = int(sessions.size());
	if (sessions.empty())
	{
		return state;
	}
	const Session& last = *sessions.back();
	state.last = last.date;
	sessions.pop_back();
	if (sessions.size()>size_t(USUAL_SESSIONS))
	{
		sessions.erase(sessions.begin(), sessions.end()-USUAL_SESSIONS);
	}

	for (const Pad& pad : last.pads)
	{
		Row row;
		row.pad = pad;
		int usualHits = 0;
		int usualSessions = 0;
		int usualCounts[KIND_COUNT] = {};
		for (const Session* pSession : sessions)
		{
			const Pad* pBefore = pSession->find(pad.trigger);
			if (pBefore && pBefore->hits>=MIN_PAD_HITS)
			{
				++usualSessions;
				usualHits += pBefore->hits;
				for (int kind=0; kind<KIND_COUNT; ++kind)
				{
					usualCounts[kind] += getCount(*pBefore, kind);
				}
			}
		}
		row.bUsual = usualSessions>=MIN_SESSIONS-1;
		for (int kind=0; kind<KIND_COUNT && row.bUsual; ++kind)
		{
			row.usual[kind] = 1000.*usualCounts[kind]/usualHits;
			if (pad.hits<MIN_PAD_HITS)
			{
				continue;
			}
			Trend trend;
			trend.trigger = pad.trigger;
			trend.kind = kind;
			trend.count = getCount(pad, kind);
			trend.rate = 1000.*trend.count/pad.hits;
			trend.usualRate = row.usual[kind];
			trend.bWorse = trend.count>=MIN_CASES && trend.rate>=MIN_RATE && trend.rate>=CHANGE_RATIO*trend.usualRate;
			const bool bBetter = usualCounts[kind]>=MIN_CASES && trend.usualRate>=MIN_RATE && CHANGE_RATIO*trend.rate<=trend.usualRate;
			if (trend.bWorse || bBetter)
			{
				// Its curve: the same sessions
				for (const Session* pSession : sessions)
				{
					const Pad* pBefore = pSession->find(pad.trigger);
					if (pBefore && pBefore->hits>=MIN_PAD_HITS)
					{
						trend.points.push_back({pSession->date, 1000.*getCount(*pBefore, kind)/pBefore->hits});
					}
				}
				trend.points.push_back({last.date, trend.rate});
				state.trends.push_back(trend);
			}
		}
		state.rows.push_back(row);
	}
	std::stable_sort(state.rows.begin(), state.rows.end(), [](const Row& left, const Row& right) {return left.pad.hits>right.pad.hits;});
	std::stable_sort(state.trends.begin(), state.trends.end(), [](const Trend& left, const Trend& right)
	{
		if (left.bWorse!=right.bWorse)
		{
			return left.bWorse;
		}
		return std::abs(left.rate-left.usualRate)>std::abs(right.rate-right.usualRate);
	});
	return state;
}

QString PadHistory::getKindName(int kind)
{
	return kind==DOUBLE_HITS ? tr("Double hits") : kind==WEAK_HITS ? tr("Very weak false hits") : tr("Hits at the maximum velocity");
}

QString PadHistory::getRateText(double rate)
{
	const double value = qRound(10*rate)/10.; // One decimal only when it says something
	return QLocale().toString(value, 'f', value<10 && value!=qRound(value) ? 1 : 0);
}

QString PadHistory::getText(const Trend& trend)
{
	const QString what = trend.kind==DOUBLE_HITS ? tr("double hits") : trend.kind==WEAK_HITS ? tr("very weak false hits") : tr("hits at the maximum velocity");
	return tr("%1: %2 %3 for 1000 hits in the last session, %4 usually").arg(trend.trigger, getRateText(trend.rate), what, getRateText(trend.usualRate));
}

QString PadHistory::State::getSummary() const
{
	if (sessionCount==0)
	{
		return kit.isEmpty() ? tr("No session is recorded yet: the pads are compared from one session to the next.") : tr("No session of the drum kit \"%1\" is recorded yet.").arg(kit);
	}
	if (!isCompared())
	{
		return tr("The pads of \"%1\" are compared after %2 sessions with this drum kit: %3 for now.").arg(kit).arg(int(MIN_SESSIONS)).arg(sessionCount);
	}
	const int before = std::min(sessionCount-1, int(USUAL_SESSIONS));
	return trends.empty() ? tr("\"%1\": no pad has changed in the last session, compared with the %2 sessions before.").arg(kit).arg(before)
		: tr("\"%1\": the last session, compared with the %2 sessions before.").arg(kit).arg(before);
}

QJsonObject PadHistory::State::toJson() const
{
	QJsonArray changes;
	for (const Trend& trend : trends)
	{
		QJsonArray history;
		for (const Point& point : trend.points)
		{
			history.append(QJsonObject{{"session", point.date.toString(Qt::ISODate)}, {"per_1000_hits", qRound(10*point.rate)/10.}});
		}
		changes.append(QJsonObject{{"trigger", trend.trigger}, {"problem", KIND_KEYS[trend.kind]}, {"count_in_last_session", trend.count}, {"per_1000_hits", qRound(10*trend.rate)/10.},
			{"usual_per_1000_hits", qRound(10*trend.usualRate)/10.}, {"change", trend.bWorse ? "worse" : "better"}, {"text", PadHistory::getText(trend)}, {"history", history}});
	}
	QJsonArray pads;
	for (const Row& row : rows)
	{
		QJsonObject object{{"trigger", row.pad.trigger}, {"hits", row.pad.hits}, {"double_hits", row.pad.doubleHits}, {"very_weak_false_hits", row.pad.weakHits}, {"hits_at_maximum_velocity", row.pad.clipped}};
		if (row.bUsual)
		{
			QJsonObject usual;
			for (int kind=0; kind<KIND_COUNT; ++kind)
			{
				usual[KIND_KEYS[kind]] = qRound(10*row.usual[kind])/10.;
			}
			object["usual_per_1000_hits"] = usual;
		}
		pads.append(object);
	}
	QJsonObject object{{"drum_kit", kit}, {"sessions", sessionCount}, {"compared", isCompared()}, {"summary", getSummary()}, {"changes", changes}, {"pads_of_last_session", pads},
		{"help", "Counted when a session is recorded, with the settings of that moment: a change of the settings also changes these numbers. get_advice finds the setting for a pad which is worse. "
			"The sessions of two drum kits are never compared."}};
	if (last.isValid())
	{
		object["last_session"] = last.toString(Qt::ISODate);
	}
	return object;
}
