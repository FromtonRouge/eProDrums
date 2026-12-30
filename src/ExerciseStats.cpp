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
#include "ExerciseStats.h"

#include <QtCore/QJsonArray>
#include <QtCore/QLocale>

#include <algorithm>
#include <cmath>
#include <tuple>

namespace
{
	const int MAX_HISTORY = 100; // Attempts given to an assistant

	std::tuple<int, int, double> toTuple(const ExerciseStats::Point& point)
	{
		return std::make_tuple(int(point.grade), point.percent, point.tempo);
	}

	double round1(double value) {return std::round(10*value)/10;}
}

ExerciseStats ExerciseStats::create(const std::vector<const Statistics::Attempt*>& attempts, const ExerciseGoal& goal, bool bMarked, const QDate& today)
{
	ExerciseStats stats;
	stats.goal = goal;
	stats.bMarked = bMarked;
	std::vector<qint64> wholeIds;
	for (const Statistics::Attempt* pAttempt : attempts)
	{
		++stats.attemptCount;
		stats.seconds += pAttempt->duration;
		const QDate day = pAttempt->date.date();
		if (day.isValid() && !std::binary_search(stats.days.begin(), stats.days.end(), day))
		{
			stats.days.insert(std::upper_bound(stats.days.begin(), stats.days.end(), day), day);
		}
		if (!stats.last.isValid() || pAttempt->date>stats.last)
		{
			stats.last = pAttempt->date;
		}
		if (pAttempt->isPractice() || pAttempt->played.passCount==0)
		{
			continue;
		}

		// Same rule as the color of the exercise in the list
		const ExerciseReport::Played& played = pAttempt->played;
		const Point point = {pAttempt->date, played.tempo, played.getPercent(), ExerciseReport::getGrade(goal.bWritten || goal.tempo>0 ? goal : pAttempt->goal, played)};
		if (stats.best<0 || toTuple(point)>toTuple(stats.points[size_t(stats.best)]))
		{
			stats.best = int(stats.points.size());
		}
		stats.points.push_back(point);
		wholeIds.push_back(pAttempt->id);
	}

	// The last attempts without progress
	for (size_t i=stats.points.size(); i-->0;)
	{
		const Point& point = stats.points[i];
		if (std::all_of(stats.points.begin(), stats.points.begin()+i, [&point](const Point& older) {return isBetter(point, older);}))
		{
			break;
		}
		++stats.stuckCount;
	}
	const ExerciseReport::Grade bestGrade = stats.best>=0 ? stats.points[size_t(stats.best)].grade : ExerciseReport::NOT_PLAYED;
	stats.grade = bMarked ? ExerciseReport::DONE : bestGrade;
	stats.daysSinceLast = stats.last.isValid() ? int(std::max<qint64>(0, stats.last.date().daysTo(today))) : -1;
	stats.bStuck = stats.grade!=ExerciseReport::DONE && stats.stuckCount>=STUCK_ATTEMPTS;
	stats.bPlayAgain = bestGrade==ExerciseReport::DONE && stats.daysSinceLast>=AGAIN_DAYS;
	stats.detailIds.assign(wholeIds.end()-std::min<size_t>(wholeIds.size(), DETAIL_ATTEMPTS), wholeIds.end());
	return stats;
}

bool ExerciseStats::isBetter(const Point& point, const Point& older)
{
	return point.tempo>older.tempo+0.5 || point.percent>older.percent || point.grade>older.grade;
}

int ExerciseStats::getMinCount(int attemptCount)
{
	return std::max(2, (2*attemptCount+2)/3);
}

void ExerciseStats::readDetails(const Statistics& statistics)
{
	bars = statistics.getBars(detailIds);
	pads = statistics.getPads(detailIds);
	workFirstBar = 0;
	workLastBar = -1;

	// The bar with an error in the most attempts, then with the most errors, and the bars around it which are as hard
	const int minCount = getMinCount(int(detailIds.size()));
	const Statistics::BarStats* pWorst = nullptr;
	for (const Statistics::BarStats& bar : bars)
	{
		if (bar.attemptCount>=minCount && (!pWorst || std::make_pair(bar.attemptCount, bar.errorCount)>std::make_pair(pWorst->attemptCount, pWorst->errorCount)))
		{
			pWorst = &bar;
		}
	}
	if (!pWorst)
	{
		return;
	}
	workFirstBar = pWorst->bar;
	workLastBar = pWorst->bar;
	while (workLastBar-workFirstBar+1<MAX_WORK_BARS)
	{
		const int after = getBarCount(workLastBar+1);
		const int before = getBarCount(workFirstBar-1);
		if (std::max(after, before)<minCount)
		{
			break;
		}
		if (after>=before)
		{
			++workLastBar;
		}
		else
		{
			--workFirstBar;
		}
	}
}

int ExerciseStats::getBarCount(int bar) const
{
	const auto it = std::find_if(bars.begin(), bars.end(), [bar](const Statistics::BarStats& stats) {return stats.bar==bar;});
	return it==bars.end() ? 0 : it->attemptCount;
}

QString ExerciseStats::getDurationText(int seconds)
{
	const int minutes = (seconds+30)/60;
	if (minutes==0 && seconds>0)
	{
		return tr("less than 1 min");
	}
	return minutes<60 ? tr("%1 min").arg(minutes) : tr("%1 h %2").arg(minutes/60).arg(minutes%60, 2, 10, QChar('0'));
}

QStringList ExerciseStats::getSummary() const
{
	QStringList lines;
	if (!isPlayed())
	{
		return lines;
	}
	lines << tr("Attempts: %1, in %2").arg(QString::number(attemptCount), getDurationText(seconds));
	lines << tr("Days played: %1, the last time on %2").arg(QString::number(days.size()), QLocale().toString(last.date(), QLocale::ShortFormat));
	if (const Point* pBest = getBest())
	{
		lines << tr("Best: %1 % at %2 bpm. Goal: %3").arg(QString::number(pBest->percent), QString::number(qRound(pBest->tempo)), goal.toText());
	}
	else
	{
		lines << tr("Not played until its end yet. Goal: %1").arg(goal.toText());
	}
	if (bStuck)
	{
		lines << tr("Stuck: the last %1 attempts are not better than before").arg(stuckCount);
	}
	if (bPlayAgain)
	{
		lines << tr("Done %1 days ago: to play again").arg(daysSinceLast);
	}
	return lines;
}

QString ExerciseStats::getAdvice() const
{
	if (bStuck && !points.empty())
	{
		// Right notes under the tempo of the goal: nothing to repair, the tempo must rise
		const Point& last = points.back();
		if (last.percent>=goal.right && goal.tempo>0 && last.tempo<goal.tempo-0.5)
		{
			return tr("Your notes are right at %1 bpm, but your last %2 attempts are not faster than before: play it faster, up to the %3 bpm of the goal. \"Raise the tempo by itself\" does it for you.")
				.arg(qRound(last.tempo)).arg(stuckCount).arg(qRound(goal.tempo));
		}
		return tr("Stuck at %1 bpm: your last %2 attempts are not better than before. Work on the bars that you miss the most, or play it %3 bpm slower.")
			.arg(qRound(points.back().tempo)).arg(stuckCount).arg(int(SLOWER_STEP));
	}
	if (bPlayAgain)
	{
		return tr("Done, but not played for %1 days: play it again to keep it.").arg(daysSinceLast);
	}
	return QString();
}

QJsonObject ExerciseStats::toJson() const
{
	QJsonObject object{{"attempts", attemptCount}, {"whole_attempts", int(points.size())}, {"minutes", round1(seconds/60.)}, {"days_played", int(days.size())},
		{"state", ExerciseReport::getGradeKey(grade)}, {"marked_as_done", bMarked}, {"stuck", bStuck}, {"attempts_without_progress", stuckCount}, {"to_play_again", bPlayAgain},
		{"goal", QJsonObject{{"percent", goal.right}, {"tempo", goal.tempo}, {"times", goal.passCount}}}, {"summary", QJsonArray::fromStringList(getSummary())}};
	if (last.isValid())
	{
		object["last_played"] = last.toString(Qt::ISODate);
		object["days_since_last"] = daysSinceLast;
	}
	const auto toJson = [](const Point& point)
	{
		return QJsonObject{{"date", point.date.toString(Qt::ISODate)}, {"tempo", point.tempo}, {"percent", point.percent}, {"state", ExerciseReport::getGradeKey(point.grade)}};
	};
	if (const Point* pBest = getBest())
	{
		object["best"] = toJson(*pBest);
	}
	QJsonArray history;
	for (size_t i=points.size()-std::min<size_t>(points.size(), MAX_HISTORY); i<points.size(); ++i)
	{
		history.append(toJson(points[i]));
	}
	object["history"] = history;
	const QString advice = getAdvice();
	if (!advice.isEmpty())
	{
		object["advice"] = advice;
	}

	if (!detailIds.empty())
	{
		QJsonArray barArray;
		for (const Statistics::BarStats& bar : bars)
		{
			barArray.append(QJsonObject{{"bar", bar.bar}, {"attempts_with_errors", bar.attemptCount}, {"notes", bar.count}, {"errors", bar.errorCount}});
		}
		QJsonObject details{{"attempts_read", int(detailIds.size())}, {"bars", barArray}};
		if (hasWorkBars())
		{
			details["work_on"] = QJsonObject{{"first_bar", workFirstBar}, {"last_bar", workLastBar}, {"help", "play_exercise with first_bar and last_bar plays these bars alone."}};
		}
		QJsonArray padArray;
		for (const Statistics::PadStats& pad : pads)
		{
			padArray.append(QJsonObject{{"pad", pad.pad}, {"notes", pad.count}, {"right", pad.right}, {"average_ms", round1(pad.average)}, {"deviation_ms", round1(pad.deviation)}});
		}
		details["pads"] = padArray;
		object["last_whole_attempts"] = details;
	}
	return object;
}
