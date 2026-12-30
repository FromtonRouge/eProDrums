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

#include "SongComparison.h"

#include <QtCore/QCoreApplication>
#include <QtCore/QJsonArray>
#include <QtCore/QLocale>

#include <algorithm>
#include <cmath>
#include <map>

namespace
{
	const int MIN_BAR_CHANGE = 2;	// Errors: a single one is not a progress
	const size_t MAX_BARS = 3;		// In each list
	const double EPSILON = 1e-3;

	QString tr(const char* szText) {return QCoreApplication::translate("SongComparison", szText);}

	QString getPercentText(double percent)
	{
		return tr("%1 %").arg(QLocale().toString(std::floor(10*percent+0.001)/10, 'f', percent>=100 ? 0 : 1));
	}

	QString getTimingText(double average)
	{
		const int value = qRound(average);
		return value==0 ? tr("on time") : value<0 ? tr("%1 ms early").arg(-value) : tr("%1 ms late").arg(value);
	}

	QString getErrorsText(int count)
	{
		return count==0 ? tr("no error") : count==1 ? tr("1 error") : tr("%1 errors").arg(count);
	}

	void fill(SongComparison::Change& rChange, const SongReport::Group* pBefore, const SongReport::Group& after)
	{
		rChange.noteCount = after.noteCount;
		rChange.missedAfter = after.getMissedCount();
		rChange.extraAfter = after.extraHitCount;
		rChange.missedBefore = pBefore ? pBefore->getMissedCount() : 0;
		rChange.extraBefore = pBefore ? pBefore->extraHitCount : 0;
	}

	/// Errors of each bar: missed notes, extra hits, and time of the first one
	struct Bar
	{
		int		missed = 0;
		int		extra = 0;
		double	time = -1;
	};

	std::map<int, Bar> getBars(const SongReport& report)
	{
		std::map<int, Bar> bars;
		for (const SongReport::Error& error : report.errors)
		{
			Bar& rBar = bars[error.bar];
			++(error.bExtraHit ? rBar.extra : rBar.missed);
			rBar.time = rBar.time<0 ? error.time : std::min(rBar.time, error.time);
		}
		return bars;
	}

	int countExtraHits(const SongReport& report)
	{
		return int(std::count_if(report.errors.begin(), report.errors.end(), [](const SongReport::Error& error) {return error.bExtraHit;}));
	}

	QJsonObject toJson(const SongComparison::Change& change)
	{
		return QJsonObject{{"missed_before", change.missedBefore}, {"missed_now", change.missedAfter}, {"extra_hits_before", change.extraBefore}, {"extra_hits_now", change.extraAfter}};
	}
}

SongComparison SongComparison::create(const SongReport& before, const SongReport& after)
{
	SongComparison comparison;
	comparison.before = before.result;
	comparison.after = after.result;
	const QString date = QLocale().toString(before.result.date, QLocale::ShortFormat);
	if (!after.bDetailed)
	{
		comparison.problem = tr("This song has no details: it can not be compared with another attempt.");
	}
	else if (!before.isValid())
	{
		comparison.problem = tr("This attempt is not in the scores of YARG anymore.");
	}
	else if (!before.bDetailed)
	{
		comparison.problem = tr("The attempt of %1 can not be compared. %2").arg(date, before.problem);
	}
	else if (before.result.noteCount!=after.result.noteCount || before.mode!=after.mode || before.result.difficulty!=after.result.difficulty)
	{
		comparison.problem = tr("The attempt of %1 has not the same notes: the song has changed, or it was played with another option.").arg(date);
	}
	if (!comparison.problem.isEmpty())
	{
		return comparison;
	}

	comparison.bValid = true;
	comparison.extraBefore = countExtraHits(before);
	comparison.extraAfter = countExtraHits(after);
	comparison.streakBefore = before.longestStreak;
	comparison.streakAfter = after.longestStreak;
	comparison.timingBefore = before.timing;
	comparison.timingAfter = after.timing;

	for (const SongReport::Part& part : after.parts)
	{
		const auto itBefore = std::find_if(before.parts.begin(), before.parts.end(), [&part](const SongReport::Part& other)
		{
			return other.name==part.name && std::abs(other.start-part.start)<EPSILON;
		});
		Change change;
		change.name = part.name;
		fill(change, itBefore==before.parts.end() ? nullptr : &*itBefore, part);
		comparison.parts.push_back(change);
		comparison.partStarts.push_back(part.start);
	}
	for (const SongReport::Pad& pad : after.pads)
	{
		const auto itBefore = std::find_if(before.pads.begin(), before.pads.end(), [&pad](const SongReport::Pad& other) {return other.pad==pad.pad;});
		Change change;
		change.name = after.getPadName(pad.pad);
		change.pad = pad.pad;
		fill(change, itBefore==before.pads.end() ? nullptr : &*itBefore, pad);
		comparison.pads.push_back(change);
	}

	// Bars which follow each other and change in the same way
	const std::map<int, Bar> barsBefore = getBars(before);
	const std::map<int, Bar> barsAfter = getBars(after);
	std::map<int, std::pair<Bar, Bar>> bars;
	for (const std::pair<const int, Bar>& bar : barsBefore)
	{
		bars[bar.first].first = bar.second;
	}
	for (const std::pair<const int, Bar>& bar : barsAfter)
	{
		bars[bar.first].second = bar.second;
	}
	std::vector<Change> changes;
	int previousBar = 0;
	for (const std::pair<const int, std::pair<Bar, Bar>>& bar : bars)
	{
		const Bar& barBefore = bar.second.first;
		const Bar& barAfter = bar.second.second;
		const int difference = barAfter.missed+barAfter.extra-barBefore.missed-barBefore.extra;
		if (difference==0)
		{
			continue;
		}
		if (changes.empty() || bar.first!=previousBar+1 || (changes.back().getChange()<0)!=(difference<0))
		{
			Change change;
			change.firstBar = bar.first;
			change.name = after.findPart(barBefore.time>=0 && (barAfter.time<0 || barBefore.time<barAfter.time) ? barBefore.time : barAfter.time);
			changes.push_back(change);
		}
		Change& rChange = changes.back();
		rChange.lastBar = bar.first;
		rChange.missedBefore += barBefore.missed;
		rChange.extraBefore += barBefore.extra;
		rChange.missedAfter += barAfter.missed;
		rChange.extraAfter += barAfter.extra;
		previousBar = bar.first;
	}
	std::stable_sort(changes.begin(), changes.end(), [](const Change& a, const Change& b) {return std::abs(a.getChange())>std::abs(b.getChange());});
	for (const Change& change : changes)
	{
		std::vector<Change>& rList = change.getChange()<0 ? comparison.better : comparison.worse;
		if (std::abs(change.getChange())>=MIN_BAR_CHANGE && rList.size()<MAX_BARS)
		{
			rList.push_back(change);
		}
	}
	return comparison;
}

QStringList SongComparison::getSummary() const
{
	QStringList lines;
	if (!bValid)
	{
		return lines;
	}
	const int rightChange = after.rightCount-before.rightCount;
	const QString notes = rightChange==0 ? tr("the same count of right notes") : rightChange==1 ? tr("1 more right note") : rightChange==-1 ? tr("1 right note less")
		: rightChange>0 ? tr("%1 more right notes").arg(rightChange) : tr("%1 right notes less").arg(-rightChange);
	lines << tr("%1, now %2: %3.").arg(getPercentText(before.percent), getPercentText(after.percent), notes);
	if (extraBefore!=extraAfter)
	{
		lines << tr("Extra hits: %1, now %2.").arg(extraBefore).arg(extraAfter);
	}
	if (streakBefore!=streakAfter)
	{
		lines << tr("Longest streak: %1, now %2.").arg(streakBefore).arg(streakAfter);
	}
	if (timingBefore.count>0 && timingAfter.count>0 && qRound(timingBefore.average)!=qRound(timingAfter.average))
	{
		lines << tr("Average: %1, now %2.").arg(getTimingText(timingBefore.average), getTimingText(timingAfter.average));
	}
	if (timingBefore.count>1 && timingAfter.count>1 && qRound(timingBefore.deviation)!=qRound(timingAfter.deviation))
	{
		lines << tr("Regularity: \xC2\xB1 %1 ms, now \xC2\xB1 %2 ms.").arg(qRound(timingBefore.deviation)).arg(qRound(timingAfter.deviation));
	}
	return lines;
}

QString SongComparison::getBarsText(const Change& change)
{
	return tr("%1: %2, now %3").arg(SongReport::getBarsText(change.firstBar, change.lastBar, change.name), getErrorsText(change.getErrorsBefore()), getErrorsText(change.getErrorsAfter()));
}

QString SongComparison::getRightText(const Change& change)
{
	const int difference = change.missedBefore-change.missedAfter;
	return difference==0 ? QString() : difference>0 ? QString("+%1").arg(difference) : QString::number(difference);
}

const SongComparison::Change* SongComparison::findPart(const SongReport::Part& part) const
{
	for (size_t i=0; i<parts.size(); ++i)
	{
		if (parts[i].name==part.name && std::abs(partStarts[i]-part.start)<EPSILON)
		{
			return &parts[i];
		}
	}
	return nullptr;
}

const SongComparison::Change* SongComparison::findPad(int pad) const
{
	const auto it = std::find_if(pads.begin(), pads.end(), [pad](const Change& change) {return change.pad==pad;});
	return it==pads.end() ? nullptr : &*it;
}

QJsonObject SongComparison::toJson() const
{
	QJsonObject object{{"compared_with", QJsonObject{{"date", before.date.toString(Qt::ISODate)}, {"percent", std::round(100*before.percent)/100}, {"play_id", before.getKey()}}}};
	if (!bValid)
	{
		object["why_not_compared"] = problem;
		return object;
	}
	object["percent_before"] = std::round(100*before.percent)/100;
	object["percent_now"] = std::round(100*after.percent)/100;
	object["right_notes_before"] = before.rightCount;
	object["right_notes_now"] = after.rightCount;
	object["extra_hits_before"] = extraBefore;
	object["extra_hits_now"] = extraAfter;
	object["longest_streak_before"] = streakBefore;
	object["longest_streak_now"] = streakAfter;
	if (timingBefore.count>0 && timingAfter.count>0)
	{
		object["average_ms_before"] = std::round(10*timingBefore.average)/10;
		object["average_ms_now"] = std::round(10*timingAfter.average)/10;
		object["regularity_ms_before"] = std::round(10*timingBefore.deviation)/10;
		object["regularity_ms_now"] = std::round(10*timingAfter.deviation)/10;
	}
	const auto addBars = [](const std::vector<Change>& changes)
	{
		QJsonArray array;
		for (const Change& change : changes)
		{
			QJsonObject bars = ::toJson(change);
			bars["first_bar"] = change.firstBar;
			bars["last_bar"] = change.lastBar;
			if (!change.name.isEmpty())
			{
				bars["part"] = change.name;
			}
			array.append(bars);
		}
		return array;
	};
	object["bars_with_fewer_errors"] = addBars(better);
	object["bars_with_more_errors"] = addBars(worse);
	const auto addGroups = [](const std::vector<Change>& changes, const char* szKey)
	{
		QJsonArray array;
		for (const Change& change : changes)
		{
			if (change.missedBefore!=change.missedAfter || change.extraBefore!=change.extraAfter)
			{
				QJsonObject group = ::toJson(change);
				group[szKey] = change.name.isEmpty() ? tr("Beginning") : change.name;
				group["notes"] = change.noteCount;
				array.append(group);
			}
		}
		return array;
	};
	object["parts_which_changed"] = addGroups(parts, "part");
	object["pads_which_changed"] = addGroups(pads, "pad");
	object["help"] = "before: the older attempt, now: the report. Positive average: late. The bars are the ones where the count of errors (missed notes and extra hits) has changed the most.";
	return object;
}
