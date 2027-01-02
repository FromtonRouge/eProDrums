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
#include "WeekReport.h"
#include "SongAnalysis.h"

#include <QtCore/QCoreApplication>
#include <QtCore/QJsonArray>
#include <QtCore/QLocale>

#include <algorithm>
#include <cmath>
#include <map>
#include <set>
#include <tuple>

namespace
{
	const double MIN_RECORD = 0.05;		// In percent: less is the same result
	const size_t MAX_PATTERNS = 6;		// Weak patterns which are compared
	const int MIN_PATTERN_NOTES = 30;	// In the week, and before it
	const double MIN_PATTERN_CHANGE = 0.03;
	const int CURVE_DAYS = 5;			// Of each point of the patterns in a month
	const char* const PERIOD_KEYS[] = {"week", "month", "year", "all"};

	QString tr(const char* szText) {return QCoreApplication::translate("WeekReport", szText);}

	QString getPercentText(double percent)
	{
		const double value = std::floor(10*percent+0.001)/10; // Rounded down: 100 % only when all the notes are right
		return tr("%1 %").arg(QLocale().toString(value, 'f', value==std::floor(value) ? 0 : 1));
	}

	QString getRateText(double rate)
	{
		return tr("%1 %").arg(qRound(100*rate));
	}

	/// The same song with the same instrument and the same difficulty
	typedef std::tuple<QString, int, int> SongKey;

	SongKey getKey(const SongHistory::Play& play) {return SongKey(play.songId, play.result.instrument, play.result.difficulty);}

	QString getName(const SongHistory::Data& data, const SongHistory::Play& play)
	{
		const SongHistory::Song* pSong = data.find(play.songId);
		return pSong ? pSong->getName() : play.result.artist.isEmpty() ? play.result.title : play.result.title+" - "+play.result.artist;
	}

	QJsonArray toJson(const std::vector<WeekReport::SongLine>& lines)
	{
		QJsonArray array;
		for (const WeekReport::SongLine& line : lines)
		{
			QJsonObject object{{"song", line.name}, {"song_id", line.songId}, {"percent", std::floor(10*line.percent+0.001)/10}};
			if (line.before>=0)
			{
				object["percent_before"] = std::floor(10*line.before+0.001)/10;
			}
			array.append(object);
		}
		return array;
	}

	QJsonArray toJson(const std::vector<WeekReport::PatternLine>& lines)
	{
		QJsonArray array;
		for (const WeekReport::PatternLine& line : lines)
		{
			array.append(QJsonObject{{"pattern", line.name}, {"family", line.family}, {"missed_percent", qRound(100*line.rate)}, {"missed_percent_before", qRound(100*line.before)}});
		}
		return array;
	}

	QJsonObject toJson(const WeekReport::Totals& totals)
	{
		return QJsonObject{{"songs_played", totals.playCount}, {"different_songs", totals.songCount}, {"exercise_minutes", qRound(totals.exerciseSeconds/60.)}, {"exercise_attempts", totals.attemptCount},
			{"days_played", totals.dayCount}};
	}
}

QString WeekReport::getPeriodKey(Period period)
{
	return PERIOD_KEYS[std::min(int(PERIOD_COUNT)-1, std::max(0, int(period)))];
}

WeekReport::Period WeekReport::findPeriod(const QString& key)
{
	for (int period=0; period<PERIOD_COUNT; ++period)
	{
		if (key==PERIOD_KEYS[period])
		{
			return Period(period);
		}
	}
	return PERIOD_COUNT;
}

WeekReport WeekReport::create(const SongHistory::Data& data, const std::vector<Statistics::Attempt>& attempts, const QDate& today, Period period, int ago, const QString& kit, bool bPatterns)
{
	WeekReport report;
	report.period = period<0 || period>=PERIOD_COUNT ? WEEK : period;
	report.ago = report.period==ALL ? 0 : std::max(0, ago);
	report.kit = kit;

	// Songs, the oldest play first
	SongAnalysis::Filter filter;
	filter.kit = kit;
	const SongAnalysis::Plays plays = SongAnalysis::select(data, filter);

	// The days of the period, and the same time before it
	QDate previousFirst;
	if (report.period==WEEK || report.period==MONTH)
	{
		const int days = report.period==WEEK ? int(DAYS) : int(MONTH_DAYS);
		report.last = today.addDays(-days*report.ago);
		report.first = report.last.addDays(1-days);
		previousFirst = report.first.addDays(-days);
	}
	else if (report.period==YEAR)
	{
		// Whole months, the current one is the last one
		const QDate month = QDate(today.year(), today.month(), 1).addMonths(-YEAR_MONTHS*report.ago);
		report.last = report.ago==0 ? today : month.addMonths(1).addDays(-1);
		report.first = month.addMonths(1-YEAR_MONTHS);
		previousFirst = report.first.addMonths(-YEAR_MONTHS);
	}
	else
	{
		report.last = today;
		report.first = today;
		for (const SongHistory::Play* pPlay : plays)
		{
			report.first = std::min(report.first, pPlay->result.date.date());
		}
		for (const Statistics::Attempt& attempt : attempts)
		{
			if (attempt.date.isValid() && (kit.isEmpty() || attempt.kit==kit))
			{
				report.first = std::min(report.first, attempt.date.date());
			}
		}
		previousFirst = report.first;
	}
	report.dayCount = int(report.first.daysTo(report.last))+1;

	// The columns of the charts
	const auto addBucket = [](std::vector<Bucket>& rBuckets, const QDate& first, const QDate& last, const QString& label)
	{
		Bucket bucket;
		bucket.first = first;
		bucket.last = last;
		bucket.label = label;
		rBuckets.push_back(bucket);
	};
	const auto addMonths = [&report, &addBucket](std::vector<Bucket>& rBuckets, bool bYear)
	{
		for (QDate month(report.first.year(), report.first.month(), 1); month<=report.last; month = month.addMonths(1))
		{
			const QString name = QLocale().monthName(month.month(), QLocale::ShortFormat);
			const QString year = bYear ? QString(" %1").arg(month.year()%100, 2, 10, QChar('0')) : rBuckets.empty() || month.month()==1 ? QString("\n%1").arg(month.year()) : QString();
			addBucket(rBuckets, std::max(month, report.first), std::min(month.addMonths(1).addDays(-1), report.last), name+year);
		}
	};
	const auto addYears = [&report, &addBucket](std::vector<Bucket>& rBuckets)
	{
		for (int year=report.first.year(); year<=report.last.year(); ++year)
		{
			addBucket(rBuckets, std::max(QDate(year, 1, 1), report.first), std::min(QDate(year, 12, 31), report.last), QString::number(year));
		}
	};
	if (report.period==WEEK)
	{
		// With the seven days before, to compare
		for (QDate day=previousFirst; day<=report.last; day = day.addDays(1))
		{
			addBucket(report.buckets, day, day, QLocale().dayName(day.dayOfWeek(), QLocale::ShortFormat)+"\n"+QString::number(day.day()));
		}
		report.firstBucket = DAYS;
	}
	else if (report.period==MONTH)
	{
		for (QDate day=report.first; day<=report.last; day = day.addDays(1))
		{
			addBucket(report.buckets, day, day, QString::number(day.day()));
		}
		for (QDate day=report.first; day<=report.last; day = day.addDays(CURVE_DAYS))
		{
			addBucket(report.curveBuckets, day, std::min(day.addDays(CURVE_DAYS-1), report.last), QLocale().toString(day, "d MMM"));
		}
	}
	else if (report.period==YEAR)
	{
		addMonths(report.buckets, false);
		report.curveBuckets = report.buckets;
	}
	else
	{
		const int months = 12*(report.last.year()-report.first.year())+report.last.month()-report.first.month()+1;
		if (months<=MAX_MONTH_BUCKETS)
		{
			addMonths(report.buckets, true);
		}
		else
		{
			addYears(report.buckets);
		}
		report.curveBuckets = report.buckets;
	}
	const auto findBucket = [](const std::vector<Bucket>& buckets, const QDate& date)
	{
		for (size_t i=0; i<buckets.size(); ++i)
		{
			if (date>=buckets[i].first && date<=buckets[i].last)
			{
				return int(i);
			}
		}
		return -1;
	};
	std::vector<double> percentSums(report.buckets.size(), 0);
	std::vector<double> difficultySums(report.buckets.size(), 0);
	std::vector<int> difficultyCounts(report.buckets.size(), 0);
	std::vector<SongAnalysis::Plays> curvePlays(report.curveBuckets.size());
	SongAnalysis::Plays weekPlays;
	SongAnalysis::Plays olderPlays;
	std::set<QDate> weekDays;
	std::set<QDate> previousDays;
	std::set<QString> weekSongs;
	std::set<QString> previousSongs;
	std::set<QString> knownSongs;				// Before the week
	std::map<SongKey, double> bestBefore;
	std::set<SongKey> fullCombosBefore;
	std::map<SongKey, SongLine> bestOfWeek;
	std::map<SongKey, SongLine> fullCombosOfWeek;
	std::map<QString, SongLine> newSongs;
	for (const SongHistory::Play* pPlay : plays)
	{
		const QDate date = pPlay->result.date.date();
		if (date>report.last)
		{
			continue;
		}
		const int bucket = findBucket(report.buckets, date);
		if (bucket>=0)
		{
			Bucket& rBucket = report.buckets[bucket];
			const SongHistory::Song* pSong = data.find(pPlay->songId);
			++rBucket.playCount;
			rBucket.songSeconds += pSong && pSong->length>0 ? qRound(pSong->length) : 0;
			percentSums[bucket] += pPlay->result.percent;
			if (pSong && pSong->drums>=0)
			{
				difficultySums[bucket] += pSong->drums;
				++difficultyCounts[bucket];
			}
		}
		const int curveBucket = findBucket(report.curveBuckets, date);
		if (curveBucket>=0)
		{
			curvePlays[curveBucket].push_back(pPlay);
		}
		const SongKey key = getKey(*pPlay);
		if (date<report.first)
		{
			olderPlays.push_back(pPlay);
			knownSongs.insert(pPlay->songId);
			const auto it = bestBefore.find(key);
			bestBefore[key] = it==bestBefore.end() ? pPlay->result.percent : std::max(it->second, pPlay->result.percent);
			if (pPlay->result.bFullCombo)
			{
				fullCombosBefore.insert(key);
			}
			if (date>=previousFirst)
			{
				++report.previous.playCount;
				previousSongs.insert(pPlay->songId);
				previousDays.insert(date);
			}
			continue;
		}

		weekPlays.push_back(pPlay);
		++report.week.playCount;
		weekSongs.insert(pPlay->songId);
		weekDays.insert(date);
		SongLine line;
		line.songId = pPlay->songId;
		line.name = getName(data, *pPlay);
		line.percent = pPlay->result.percent;
		const auto itBest = bestOfWeek.find(key);
		if (itBest==bestOfWeek.end() || itBest->second.percent<line.percent)
		{
			bestOfWeek[key] = line;
		}
		if (pPlay->result.bFullCombo && !fullCombosBefore.count(key))
		{
			fullCombosOfWeek[key] = line;
		}
		if (!knownSongs.count(pPlay->songId))
		{
			const auto itNew = newSongs.find(pPlay->songId);
			if (itNew==newSongs.end() || itNew->second.percent<line.percent)
			{
				newSongs[pPlay->songId] = line;
			}
		}
	}
	report.week.songCount = int(weekSongs.size());
	report.previous.songCount = int(previousSongs.size());
	for (const auto& [key, line] : bestOfWeek)
	{
		const auto it = bestBefore.find(key);
		if (it!=bestBefore.end() && line.percent>it->second+MIN_RECORD)
		{
			report.records.push_back(line);
			report.records.back().before = it->second;
		}
	}
	std::stable_sort(report.records.begin(), report.records.end(), [](const SongLine& left, const SongLine& right) {return left.percent-left.before>right.percent-right.before;});
	for (const auto& [id, line] : newSongs)
	{
		report.newSongs.push_back(line);
	}
	std::stable_sort(report.newSongs.begin(), report.newSongs.end(), [](const SongLine& left, const SongLine& right) {return left.percent>right.percent;});
	for (const auto& [key, line] : fullCombosOfWeek)
	{
		report.fullCombos.push_back(line);
	}
	std::stable_sort(report.fullCombos.begin(), report.fullCombos.end(), [](const SongLine& left, const SongLine& right) {return left.name.localeAwareCompare(right.name)<0;});

	// Exercises, the oldest attempt first
	std::set<QString> doneBefore;
	std::set<QString> doneInWeek;
	for (const Statistics::Attempt& attempt : attempts)
	{
		const QDate date = attempt.date.date();
		if (date>report.last || (!kit.isEmpty() && attempt.kit!=kit))
		{
			continue;
		}
		const int bucket = findBucket(report.buckets, date);
		if (bucket>=0)
		{
			report.buckets[bucket].exerciseSeconds += attempt.duration;
		}
		const bool bDone = !attempt.isPractice() && attempt.played.passCount>0 && ExerciseReport::getGrade(attempt.goal, attempt.played)==ExerciseReport::DONE;
		if (date<report.first)
		{
			if (bDone)
			{
				doneBefore.insert(attempt.exercise);
			}
			if (date>=previousFirst)
			{
				report.previous.exerciseSeconds += attempt.duration;
				++report.previous.attemptCount;
				previousDays.insert(date);
			}
			continue;
		}
		report.week.exerciseSeconds += attempt.duration;
		++report.week.attemptCount;
		weekDays.insert(date);
		if (bDone && !doneBefore.count(attempt.exercise) && doneInWeek.insert(attempt.exercise).second)
		{
			report.goals << attempt.name;
			report.goalKeys << attempt.exercise;
		}
	}
	report.week.dayCount = int(weekDays.size());
	report.previous.dayCount = int(previousDays.size());
	for (size_t i=0; i<report.buckets.size(); ++i)
	{
		Bucket& rBucket = report.buckets[i];
		rBucket.percent = rBucket.playCount>0 ? percentSums[i]/rBucket.playCount : -1;
		rBucket.difficulty = difficultyCounts[i]>0 ? difficultySums[i]/difficultyCounts[i] : -1;
	}
	if (report.period==ALL)
	{
		report.newSongs.clear(); // All of them: it says nothing
	}

	// The patterns which are missed the most often
	std::vector<SongAnalysis::WeakPattern> patterns;
	if (bPatterns && !weekPlays.empty())
	{
		SongAnalysis::Plays known = olderPlays;
		known.insert(known.end(), weekPlays.begin(), weekPlays.end());
		patterns = SongAnalysis::findPatterns(known);
		if (patterns.size()>MAX_PATTERNS)
		{
			patterns.resize(MAX_PATTERNS);
		}
	}

	// During the period
	if (!report.curveBuckets.empty())
	{
		for (const SongAnalysis::WeakPattern& pattern : patterns)
		{
			Curve curve;
			curve.family = pattern.family;
			curve.name = pattern.getName();
			int count = 0;
			for (const SongAnalysis::Plays& bucketPlays : curvePlays)
			{
				const SongAnalysis::Rate rate = SongAnalysis::getRate(bucketPlays, pattern.family);
				curve.rates.push_back(rate.noteCount>=MIN_PATTERN_NOTES ? rate.rate : -1);
				count += rate.noteCount>=MIN_PATTERN_NOTES ? 1 : 0;
			}
			if (count>=2)
			{
				report.curves.push_back(curve);
			}
			if (report.curves.size()>=MAX_CURVES)
			{
				break;
			}
		}
	}

	// How they were played in the period, compared with the other notes at the same speed, and with what was played before
	if (!olderPlays.empty())
	{
		for (const SongAnalysis::WeakPattern& pattern : patterns)
		{
			const SongAnalysis::Rate now = SongAnalysis::getRate(weekPlays, pattern.family);
			const SongAnalysis::Rate before = SongAnalysis::getRate(olderPlays, pattern.family);
			if (now.noteCount<MIN_PATTERN_NOTES || before.noteCount<MIN_PATTERN_NOTES)
			{
				continue;
			}

			// Harder songs have more missed notes everywhere: only what is specific to the pattern counts
			const double change = (now.rate-now.usualRate)-(before.rate-before.usualRate);
			if (std::abs(change)>=MIN_PATTERN_CHANGE && (now.rate<before.rate)==(change<0))
			{
				PatternLine line;
				line.family = pattern.family;
				line.name = pattern.getName();
				line.rate = now.rate;
				line.before = before.rate;
				(change<0 ? report.better : report.worse).push_back(line);
			}
		}
	}
	return report;
}

QString WeekReport::getPeriodText() const
{
	return QString("%1 - %2").arg(QLocale().toString(first, QLocale::ShortFormat), QLocale().toString(last, QLocale::ShortFormat));
}

QString WeekReport::getPeriodTitle() const
{
	if (!first.isValid())
	{
		return QString();
	}
	if (period==ALL)
	{
		return tr("Everything since %1").arg(QLocale().toString(first, QLocale::ShortFormat));
	}
	const QString dates = getPeriodText();
	return ago>0 ? dates : (period==WEEK ? tr("Last seven days: %1") : period==MONTH ? tr("Last 30 days: %1") : tr("Last 12 months: %1")).arg(dates);
}

QString WeekReport::getBeforeTitle() const
{
	return period==WEEK ? tr("Seven days before") : period==MONTH ? tr("30 days before") : period==YEAR ? tr("12 months before") : QString();
}

QString WeekReport::getEmptyText() const
{
	return period==WEEK ? tr("Nothing was played in these seven days.") : period==MONTH ? tr("Nothing was played in these 30 days.") : period==YEAR ? tr("Nothing was played in these 12 months.")
		: tr("Nothing was played yet.");
}

QString WeekReport::getDurationText(int seconds)
{
	const int minutes = (seconds+30)/60;
	return minutes<60 ? tr("%1 min").arg(minutes) : tr("%1 h %2").arg(minutes/60).arg(minutes%60, 2, 10, QChar('0'));
}

QString WeekReport::getRecordText(const SongLine& line)
{
	return line.before<0 ? tr("%1: %2").arg(line.name, getPercentText(line.percent)) : tr("%1: %2, %3 before").arg(line.name, getPercentText(line.percent), getPercentText(line.before));
}

QString WeekReport::getPatternText(const PatternLine& line)
{
	return tr("%1: %2 missed, %3 before").arg(line.name, getRateText(line.rate), getRateText(line.before));
}

QStringList WeekReport::getSummary() const
{
	QStringList lines;
	if (isEmpty())
	{
		lines << getEmptyText();
		return lines;
	}
	const QString before = getBeforeTitle();
	const auto add = [&lines, &before](const QString& text, const QString& previous)
	{
		lines << (before.isEmpty() ? tr("%1.").arg(text) : tr("%1 (%2: %3).").arg(text, before, previous));
	};
	add(tr("Songs played in YARG: %1, %2 different ones").arg(week.playCount).arg(week.songCount), QString::number(previous.playCount));
	add(tr("Exercises: %1 in %2 attempts").arg(getDurationText(week.exerciseSeconds)).arg(week.attemptCount), getDurationText(previous.exerciseSeconds));
	add(tr("Days played: %1 of %2").arg(week.dayCount).arg(dayCount), QString::number(previous.dayCount));
	if (!records.empty())
	{
		lines << tr("Records beaten: %1.").arg(records.size());
	}
	if (!newSongs.empty())
	{
		lines << tr("New songs: %1.").arg(newSongs.size());
	}
	if (!fullCombos.empty())
	{
		lines << tr("First full combos: %1.").arg(fullCombos.size());
	}
	if (!goals.isEmpty())
	{
		lines << tr("Exercises whose goal is reached for the first time: %1.").arg(goals.size());
	}
	if (!better.empty())
	{
		lines << tr("Patterns which are better: %1.").arg(better.size());
	}
	if (!worse.empty())
	{
		lines << tr("Patterns which are worse: %1.").arg(worse.size());
	}
	return lines;
}

QJsonObject WeekReport::toJson() const
{
	// The charts: one entry for each column where something was played
	QJsonArray chart;
	for (int i=firstBucket; i<int(buckets.size()); ++i)
	{
		const Bucket& bucket = buckets[i];
		if (bucket.playCount==0 && bucket.exerciseSeconds==0)
		{
			continue;
		}
		QJsonObject entry{{"from", bucket.first.toString(Qt::ISODate)}, {"to", bucket.last.toString(Qt::ISODate)}, {"songs_played", bucket.playCount}, {"song_minutes", qRound(bucket.songSeconds/60.)},
			{"exercise_minutes", qRound(bucket.exerciseSeconds/60.)}};
		if (bucket.percent>=0)
		{
			entry["average_result_percent"] = qRound(10*bucket.percent)/10.;
		}
		if (bucket.difficulty>=0)
		{
			entry["average_difficulty_0_to_6"] = qRound(10*bucket.difficulty)/10.;
		}
		chart.append(entry);
	}
	QJsonArray patterns;
	for (const Curve& curve : curves)
	{
		QJsonArray points;
		for (size_t i=0; i<curve.rates.size() && i<curveBuckets.size(); ++i)
		{
			if (curve.rates[i]>=0)
			{
				points.append(QJsonObject{{"from", curveBuckets[i].first.toString(Qt::ISODate)}, {"to", curveBuckets[i].last.toString(Qt::ISODate)}, {"missed_percent", qRound(100*curve.rates[i])}});
			}
		}
		patterns.append(QJsonObject{{"pattern", curve.name}, {"family", curve.family}, {"points", points}});
	}

	QJsonObject object{{"period", getPeriodKey(period)}, {"first_day", first.toString(Qt::ISODate)}, {"last_day", last.toString(Qt::ISODate)}, {"days", dayCount}, {"ago", ago}, {"this_period", ::toJson(week)},
		{"chart", chart}, {"weak_patterns_during_the_period", patterns},
		{"records_beaten", ::toJson(records)}, {"new_songs", ::toJson(newSongs)}, {"first_full_combos", ::toJson(fullCombos)}, {"exercise_goals_reached_for_the_first_time", QJsonArray::fromStringList(goals)},
		{"patterns_better", ::toJson(better)}, {"patterns_worse", ::toJson(worse)}, {"summary", QJsonArray::fromStringList(getSummary())}};
	if (period!=ALL)
	{
		object["same_time_before"] = ::toJson(previous);
	}
	if (!kit.isEmpty())
	{
		object["drum_kit"] = kit;
	}
	return object;
}
