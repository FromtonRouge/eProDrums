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
#include "Ranking.h"

#include <QtCore/QJsonArray>

#include <algorithm>
#include <cmath>
#include <set>
#include <tuple>

namespace
{
	const double MIN_RECORD(0.005);	// As in WeekReport: less is not displayed

	enum Kind
	{
		DAY,
		RECORD,
		GOAL
	};

	struct Event
	{
		QDate	date;
		Kind	kind;
		QString	key;	///< The same one counts once a day

		bool operator<(const Event& other) const {return std::tie(date, kind, key)<std::tie(other.date, other.kind, other.key);}
	};
	typedef std::set<Event> Events;

	QString getSongKey(const QString& songId, const SongResult& result)
	{
		return QString("%1|%2|%3|%4").arg(songId).arg(result.instrument).arg(result.difficulty).arg(qRound(100*result.speed));
	}

	bool isDone(const Statistics::Attempt& attempt)
	{
		return !attempt.isPractice() && attempt.played.passCount>0 && ExerciseReport::getGrade(attempt.goal, attempt.played)==ExerciseReport::DONE;
	}

	Events getEvents(const Ranking::Input& input)
	{
		Events events;
		std::map<QString, double> best;
		for (const SongHistory::Play& play : *input.pPlays)
		{
			const QDate date = play.result.date.date();
			events.insert(Event{date, DAY, QString()});
			const QString& key = getSongKey(play.songId, play.result);
			const auto it = best.find(key);
			if (it!=best.end() && play.result.percent>it->second+MIN_RECORD)
			{
				events.insert(Event{date, RECORD, key});
			}
			best[key] = it==best.end() ? play.result.percent : std::max(it->second, play.result.percent);
		}
		std::map<QString, double> tempos;
		for (const Statistics::Attempt& attempt : *input.pAttempts)
		{
			const QDate date = attempt.date.date();
			events.insert(Event{date, DAY, QString()});
			if (!isDone(attempt))
			{
				continue;
			}
			const auto it = tempos.find(attempt.exercise);
			if (it==tempos.end())
			{
				events.insert(Event{date, GOAL, attempt.exercise});
			}
			else if (attempt.played.tempo>=it->second+1)
			{
				events.insert(Event{date, RECORD, attempt.exercise});
			}
			tempos[attempt.exercise] = it==tempos.end() ? attempt.played.tempo : std::max(it->second, attempt.played.tempo);
		}
		for (const Statistics::ObjectiveRow& objective : *input.pObjectives)
		{
			if (objective.reached.isValid())
			{
				events.insert(Event{objective.reached, GOAL, QString("objective %1").arg(objective.id)});
			}
		}
		return events;
	}

	Ranking::Line count(qint64 player, const Events& events, const QDate& first, const QDate& last)
	{
		Ranking::Line line;
		line.player = player;
		for (auto it=events.lower_bound(Event{first, DAY, QString()}); it!=events.end() && it->date<=last; ++it)
		{
			++(it->kind==DAY ? line.days : it->kind==RECORD ? line.records : line.goals);
		}
		return line;
	}

	void addResult(std::vector<Ranking::Result>& rResults, const Ranking::Result& result)
	{
		const auto it = std::find_if(rResults.begin(), rResults.end(), [&result](const Ranking::Result& other) {return other.player==result.player;});
		if (it==rResults.end())
		{
			rResults.push_back(result);
		}
		else if (result.value>it->value)
		{
			*it = result;
		}
	}

	void sortResults(std::vector<Ranking::Result>& rResults)
	{
		std::stable_sort(rResults.begin(), rResults.end(), [](const Ranking::Result& a, const Ranking::Result& b) {return a.value!=b.value ? a.value>b.value : a.date<b.date;});
	}

	/// The ones of several players, the last played first
	std::vector<Ranking::Comparison> getCompared(std::map<QString, Ranking::Comparison>& rComparisons, const std::map<QString, QDate>& dates)
	{
		std::vector<std::pair<QDate, Ranking::Comparison*>> sorted;
		for (auto& rItem : rComparisons)
		{
			if (rItem.second.results.size()>1)
			{
				sortResults(rItem.second.results);
				sorted.emplace_back(dates.at(rItem.first), &rItem.second);
			}
		}
		std::stable_sort(sorted.begin(), sorted.end(), [](const std::pair<QDate, Ranking::Comparison*>& a, const std::pair<QDate, Ranking::Comparison*>& b) {return a.first>b.first;});
		std::vector<Ranking::Comparison> result;
		for (const auto& item : sorted) {result.push_back(*item.second);}
		return result;
	}
}

Ranking Ranking::create(const std::vector<Input>& inputs, const SongHistory::Data& data, const QDate& first, const QDate& last, const QDate& today)
{
	Ranking ranking;
	std::vector<Events> events;
	QDate oldest = today;
	for (const Input& input : inputs)
	{
		events.push_back(getEvents(input));
		if (!events.back().empty())
		{
			oldest = std::min(oldest, events.back().begin()->date);
		}
		ranking.lines.push_back(count(input.player, events.back(), first, last));
	}
	std::stable_sort(ranking.lines.begin(), ranking.lines.end(), [](const Line& a, const Line& b) {return a.getPoints()>b.getPoints();});
	for (size_t i=0; i<ranking.lines.size(); ++i)
	{
		ranking.lines[i].rank = i>0 && ranking.lines[i].getPoints()==ranking.lines[i-1].getPoints() ? ranking.lines[i-1].rank : int(i)+1;
	}

	const QDate currentWeek = today.addDays(1-today.dayOfWeek());
	for (QDate week=oldest.addDays(1-oldest.dayOfWeek()); week.isValid() && week<currentWeek; week = week.addDays(7))
	{
		int best = 0, playing = 0;
		std::vector<qint64> winners;
		for (size_t i=0; i<inputs.size(); ++i)
		{
			const int points = count(inputs[i].player, events[i], week, week.addDays(6)).getPoints();
			playing += points>0;
			if (points>best)
			{
				winners.clear();
			}
			best = std::max(best, points);
			if (points>0 && points==best)
			{
				winners.push_back(inputs[i].player);
			}
		}
		if (playing>1)
		{
			for (const qint64 player : winners) {++ranking.weeksWon[player];}
		}
	}

	std::map<QString, Comparison> songs, exercises;
	std::map<QString, QDate> songDates, exerciseDates;
	for (const Input& input : inputs)
	{
		for (const SongHistory::Play& play : *input.pPlays)
		{
			const SongHistory::Song* pSong = data.find(play.songId);
			if (pSong && pSong->isTraining())
			{
				continue;
			}
			const QString& key = getSongKey(play.songId, play.result);
			Comparison& rComparison = songs[key];
			rComparison.id = play.songId;
			rComparison.name = play.result.song;
			rComparison.mode = play.result.getModeText();
			addResult(rComparison.results, Result{input.player, play.result.percent, play.result.date.date()});
			QDate& rDate = songDates[key];
			rDate = rDate.isValid() ? std::max(rDate, play.result.date.date()) : play.result.date.date();
		}
		for (const Statistics::Attempt& attempt : *input.pAttempts)
		{
			if (isDone(attempt))
			{
				Comparison& rComparison = exercises[attempt.exercise];
				rComparison.id = attempt.exercise;
				rComparison.name = attempt.name;
				addResult(rComparison.results, Result{input.player, std::round(attempt.played.tempo), attempt.date.date()});
				QDate& rDate = exerciseDates[attempt.exercise];
				rDate = rDate.isValid() ? std::max(rDate, attempt.date.date()) : attempt.date.date();
			}
		}
	}
	ranking.songs = getCompared(songs, songDates);
	ranking.exercises = getCompared(exercises, exerciseDates);
	return ranking;
}

Ranking::Comparison Ranking::compareSong(const std::vector<Input>& inputs, const QString& songId, const SongResult& mode)
{
	Comparison comparison;
	comparison.id = songId;
	comparison.name = mode.song;
	comparison.mode = mode.getModeText();
	const QString& key = getSongKey(songId, mode);
	for (const Input& input : inputs)
	{
		for (const SongHistory::Play& play : *input.pPlays)
		{
			if (play.songId==songId && getSongKey(songId, play.result)==key)
			{
				addResult(comparison.results, Result{input.player, play.result.percent, play.result.date.date()});
			}
		}
	}
	sortResults(comparison.results);
	return comparison;
}

bool Ranking::isEmpty() const
{
	return std::all_of(lines.begin(), lines.end(), [](const Line& line) {return line.getPoints()==0;});
}

QJsonObject Ranking::toJson(const std::function<QString(qint64)>& getName) const
{
	QJsonArray players;
	for (const Line& line : lines)
	{
		const auto it = weeksWon.find(line.player);
		players.append(QJsonObject{{"player", getName(line.player)}, {"rank", line.rank}, {"points", line.getPoints()}, {"days_played", line.days}, {"records_beaten", line.records},
			{"goals_reached", line.goals}, {"weeks_won", it==weeksWon.end() ? 0 : it->second}});
	}
	const auto getComparisons = [&getName](const std::vector<Comparison>& comparisons, const char* pValue)
	{
		const size_t MAX_COUNT = 30;
		QJsonArray array;
		for (size_t i=0; i<std::min(MAX_COUNT, comparisons.size()); ++i)
		{
			const Comparison& comparison = comparisons[i];
			QJsonArray results;
			for (const Result& result : comparison.results)
			{
				results.append(QJsonObject{{"player", getName(result.player)}, {pValue, std::round(result.value*10)/10}, {"date", result.date.toString(Qt::ISODate)}});
			}
			QJsonObject object{{"name", comparison.name}, {"best_results", results}};
			if (!comparison.mode.isEmpty())
			{
				object["mode"] = comparison.mode;
			}
			array.append(object);
		}
		return array;
	};
	return QJsonObject{{"players", players}, {"rule", "One point for each day played, each record beaten and each goal reached: everybody plays against their own results."},
		{"songs_of_several_players", getComparisons(songs, "percent")}, {"exercises_of_several_players", getComparisons(exercises, "tempo")}};
}
