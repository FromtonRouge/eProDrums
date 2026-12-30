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
#include "Objective.h"
#include "SongChart.h"

#include <QtCore/QJsonArray>
#include <QtCore/QJsonDocument>
#include <QtCore/QLocale>

#include <algorithm>
#include <cmath>

namespace
{
	const char* const KIND_SONG("song");
	const char* const KIND_EXERCISES("exercises");

	QString getDate(const QDate& date) {return QLocale().toString(date, QLocale::ShortFormat);}

	/// Rounded down, as YARG: 100 % only when all the notes are right
	QString getPercentText(double percent) {return QLocale().toString(std::floor(10*percent+1e-6)/10, 'f', 1);}

	int getDifficulty(const SongResult& result) {return std::min(result.difficulty, int(SongChart::EXPERT));}
}

QString Objective::Item::getTarget() const
{
	if (kind==EXERCISES)
	{
		return exercises.size()==1 ? tr("exercise done") : tr("%1 exercises done").arg(exercises.size());
	}
	return percent==FULL_COMBO ? tr("full combo") : tr("%1 % of right notes").arg(percent);
}

bool Objective::Item::isSame(const Item& other) const
{
	if (kind!=other.kind)
	{
		return false;
	}
	if (kind==SONG)
	{
		return songId==other.songId && percent==other.percent;
	}
	QStringList mine = exercises, theirs = other.exercises;
	mine.sort();
	theirs.sort();
	return mine==theirs;
}

QJsonObject Objective::State::toJson() const
{
	QJsonObject object{{"id", item.id}, {"kind", item.kind==SONG ? KIND_SONG : KIND_EXERCISES}, {"name", item.name}, {"objective", item.getTarget()}, {"reached", bReached},
		{"now", value}, {"text", detail}, {"created", item.created.toString(Qt::ISODate)}};
	if (item.kind==SONG)
	{
		object["song_id"] = item.songId;
		object["full_combo"] = item.percent==FULL_COMBO;
		if (item.percent!=FULL_COMBO)
		{
			object["right_notes_percent"] = item.percent;
		}
	}
	else
	{
		object["exercises"] = item.exercises.size();
	}
	if (item.reached.isValid())
	{
		object["reached_on"] = item.reached.toString(Qt::ISODate);
	}
	return object;
}

Objective::Item Objective::fromRow(const Statistics::ObjectiveRow& row)
{
	Item item;
	item.id = row.id;
	item.kind = row.kind==KIND_EXERCISES ? EXERCISES : SONG;
	item.name = row.name;
	item.created = row.created.date();
	item.reached = row.reached;
	const QJsonObject data = QJsonDocument::fromJson(row.data.toUtf8()).object();
	item.songId = data["song"].toString();
	item.percent = data["percent"].toInt(FULL_COMBO);
	for (const QJsonValue& key : data["exercises"].toArray())
	{
		item.exercises << key.toString();
	}
	return item;
}

Statistics::ObjectiveRow Objective::toRow(const Item& item)
{
	Statistics::ObjectiveRow row;
	row.id = item.id;
	row.kind = item.kind==SONG ? KIND_SONG : KIND_EXERCISES;
	row.name = item.name;
	row.created = QDateTime(item.created, QTime(12, 0));
	row.reached = item.reached;
	const QJsonObject data = item.kind==SONG ? QJsonObject{{"song", item.songId}, {"percent", item.percent}} : QJsonObject{{"exercises", QJsonArray::fromStringList(item.exercises)}};
	row.data = QString::fromUtf8(QJsonDocument(data).toJson(QJsonDocument::Compact));
	return row;
}

QString Objective::check(const Item& item)
{
	if (item.kind==SONG)
	{
		if (item.songId.isEmpty())
		{
			return tr("Choose a song.");
		}
		if (item.percent!=FULL_COMBO && (item.percent<MIN_PERCENT || item.percent>MAX_PERCENT))
		{
			return tr("The right notes to reach are between %1 and %2 %.").arg(int(MIN_PERCENT)).arg(int(MAX_PERCENT));
		}
	}
	else if (item.exercises.isEmpty())
	{
		return tr("There is no exercise to do here.");
	}
	return QString();
}

void Objective::setReached(State& rState)
{
	// It stays reached: a harder difficulty played after, or a result which is reset, does not remove it
	rState.bReached = rState.bReached || rState.item.reached.isValid();
	if (rState.bReached)
	{
		const QDate day = rState.item.reached.isValid() ? rState.item.reached : rState.day;
		rState.day = day;
		rState.detail = day.isValid() ? tr("reached on %1").arg(getDate(day)) : tr("reached");
	}
}

Objective::State Objective::getSongState(const Item& item, const SongHistory::Data& data)
{
	State state;
	state.item = item;
	state.target = item.percent==FULL_COMBO ? 100 : item.percent;

	// Hardest difficulty at the normal speed: a slower play does not count
	int difficulty = -100;
	int playCount = 0;
	for (const SongHistory::Play& play : data.plays)
	{
		if (play.songId==item.songId)
		{
			++playCount;
			if (play.result.speed>=0.99)
			{
				difficulty = std::max(difficulty, getDifficulty(play.result));
			}
		}
	}
	const SongResult* pBest = nullptr;
	for (const SongHistory::Play& play : data.plays)
	{
		const SongResult& result = play.result;
		if (play.songId!=item.songId || result.speed<0.99 || getDifficulty(result)!=difficulty)
		{
			continue;
		}
		const bool bRight = item.percent==FULL_COMBO ? result.bFullCombo : std::floor(result.percent+1e-6)>=item.percent;
		if (bRight && !state.bReached)
		{
			state.bReached = true;
			state.day = result.date.date();
		}
		if (!pBest || result.percent>pBest->percent || (result.bFullCombo && !pBest->bFullCombo))
		{
			pBest = &result;
		}
	}
	const QString target = item.percent==FULL_COMBO ? tr("objective: full combo") : tr("objective: %1 %").arg(item.percent);
	if (pBest)
	{
		state.percent = int(std::floor(pBest->percent+1e-6));
		state.value = pBest->bFullCombo ? tr("Full combo") : tr("%1 %").arg(getPercentText(pBest->percent));
		const int missed = pBest->noteCount-pBest->rightCount;
		state.detail = item.percent==FULL_COMBO && missed>0 ? (missed==1 ? tr("objective: full combo, 1 note missed") : tr("objective: full combo, %1 notes missed").arg(missed)) : target;
		state.tip = tr("%1\nYour best result: %2").arg(item.name, pBest->getText());
	}
	else
	{
		state.value = tr("-");
		state.detail = playCount>0 ? tr("%1, not played at the normal speed yet").arg(target) : tr("%1, not played yet").arg(target);
		state.tip = item.name;
	}
	setReached(state);
	return state;
}

Objective::State Objective::getExerciseState(const Item& item, int doneCount, const QDate& today)
{
	State state;
	state.item = item;
	const int count = int(item.exercises.size());
	state.percent = count>0 ? 100*doneCount/count : 0;
	state.value = tr("%1 / %2").arg(doneCount).arg(count);
	state.detail = count==1 ? tr("exercise done") : tr("exercises done");
	state.tip = tr("%1\nExercises which have reached their goal, or which are marked as done: %2 of %3").arg(item.name).arg(doneCount).arg(count);
	state.bReached = count>0 && doneCount>=count;
	state.day = today;
	setReached(state);
	return state;
}
