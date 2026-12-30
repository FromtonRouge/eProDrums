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
#include "SongHardSpots.h"

#include <QtCore/QCoreApplication>
#include <QtCore/QJsonArray>

#include <algorithm>
#include <map>

namespace
{
	QString tr(const char* szText) {return QCoreApplication::translate("SongHardSpots", szText);}

	/// Errors of a bar in all the attempts
	struct Bar
	{
		int		attemptCount = 0;
		int		errorCount = 0;
		int		lastErrorCount = 0;
		double	time = -1;			///< Of its first error
	};

	bool isSameSong(const SongReport& report, const SongReport& last)
	{
		return report.isValid() && report.bDetailed && report.result.noteCount==last.result.noteCount && report.mode==last.mode && report.result.difficulty==last.result.difficulty;
	}
}

int SongHardSpots::getMinCount(int attemptCount)
{
	return std::max(2, (2*attemptCount+2)/3);
}

SongHardSpots SongHardSpots::create(const std::vector<SongReport>& older, const SongReport& last)
{
	SongHardSpots result;
	if (!last.isValid() || !last.bDetailed)
	{
		return result;
	}

	std::vector<const SongReport*> reports;
	const QString lastKey = last.result.getKey();
	for (const SongReport& report : older)
	{
		if (isSameSong(report, last) && report.result.getKey()!=lastKey)
		{
			reports.push_back(&report);
		}
	}
	reports.push_back(&last);
	result.attemptCount = int(reports.size());
	if (result.attemptCount<MIN_ATTEMPTS)
	{
		return result;
	}

	std::map<int, Bar> bars;
	for (const SongReport* pReport : reports)
	{
		std::map<int, int> errors;
		for (const SongReport::Error& error : pReport->errors)
		{
			++errors[error.bar];
			Bar& rBar = bars[error.bar];
			rBar.time = rBar.time<0 ? error.time : std::min(rBar.time, error.time);
		}
		for (const auto& [number, count] : errors)
		{
			Bar& rBar = bars[number];
			++rBar.attemptCount;
			rBar.errorCount += count;
			if (pReport==&last)
			{
				rBar.lastErrorCount = count;
			}
		}
	}

	// All the bars of the song, for the strip
	result.barCounts.assign(size_t(std::max(last.barCount, bars.empty() ? 0 : bars.rbegin()->first)), 0);
	for (const auto& [number, bar] : bars)
	{
		if (number>=1)
		{
			result.barCounts[size_t(number-1)] = bar.attemptCount;
		}
	}
	for (const SongReport::Part& part : last.parts)
	{
		if (!part.name.isEmpty() && part.firstBar>=1)
		{
			result.sections.push_back({part.name, part.firstBar});
		}
	}

	const int minCount = getMinCount(result.attemptCount);
	for (const auto& [number, bar] : bars)
	{
		if (bar.attemptCount<minCount)
		{
			continue;
		}
		const QString part = last.findPart(bar.time);
		if (result.spots.empty() || result.spots.back().lastBar+1!=number || result.spots.back().part!=part)
		{
			Spot spot;
			spot.firstBar = number;
			spot.part = part;
			spot.attemptCount = bar.attemptCount;
			result.spots.push_back(spot);
		}
		Spot& rSpot = result.spots.back();
		rSpot.lastBar = number;
		rSpot.attemptCount = std::min(rSpot.attemptCount, bar.attemptCount);
		rSpot.errorCount += bar.errorCount;
		rSpot.lastErrorCount += bar.lastErrorCount;
	}

	// The ones missed the most often, then the ones with the most errors in each bar
	std::stable_sort(result.spots.begin(), result.spots.end(), [](const Spot& left, const Spot& right)
	{
		if (left.attemptCount!=right.attemptCount)
		{
			return left.attemptCount>right.attemptCount;
		}
		return left.errorCount*(right.lastBar-right.firstBar+1)>right.errorCount*(left.lastBar-left.firstBar+1);
	});
	if (result.spots.size()>MAX_SPOTS)
	{
		result.spots.resize(MAX_SPOTS);
	}
	return result;
}

QString SongHardSpots::getText(const Spot& spot) const
{
	const QString bars = SongReport::getBarsText(spot.firstBar, spot.lastBar, spot.part);
	return spot.attemptCount>=attemptCount ? tr("%1: errors in each of your %2 attempts").arg(bars).arg(attemptCount)
		: tr("%1: errors in %2 of your %3 attempts").arg(bars).arg(spot.attemptCount).arg(attemptCount);
}

int SongHardSpots::getCount(int bar) const
{
	return bar>=1 && size_t(bar)<=barCounts.size() ? barCounts[size_t(bar-1)] : 0;
}

int SongHardSpots::getLevel(int bar) const
{
	const int count = getCount(bar);
	return count<=0 || attemptCount<=0 ? 0 : std::min(int(MAX_LEVEL), (MAX_LEVEL*count+attemptCount-1)/attemptCount);
}

QString SongHardSpots::findSection(int bar) const
{
	QString name;
	for (const Section& section : sections)
	{
		if (section.firstBar<=bar)
		{
			name = section.name;
		}
	}
	return name;
}

QString SongHardSpots::getBarText(int bar) const
{
	const QString name = SongReport::getBarsText(bar, bar, findSection(bar));
	const int count = getCount(bar);
	return count<=0 ? tr("%1: no error in your %2 attempts").arg(name).arg(attemptCount)
		: count>=attemptCount ? tr("%1: errors in each of your %2 attempts").arg(name).arg(attemptCount)
		: tr("%1: errors in %2 of your %3 attempts").arg(name).arg(count).arg(attemptCount);
}

QString SongHardSpots::getSummary() const
{
	if (attemptCount<MIN_ATTEMPTS)
	{
		return tr("The hard spots need two attempts of this song with their details.");
	}
	return spots.empty() ? tr("No bar has an error in most of your %1 attempts: your errors are not at the same places.").arg(attemptCount)
		: tr("The bars with an error in most of your %1 attempts:").arg(attemptCount);
}

QJsonObject SongHardSpots::toJson() const
{
	QJsonArray array;
	for (const Spot& spot : spots)
	{
		QJsonObject object{{"first_bar", spot.firstBar}, {"last_bar", spot.lastBar}, {"attempts_with_errors", spot.attemptCount}, {"errors_in_all_attempts", spot.errorCount},
			{"errors_in_this_attempt", spot.lastErrorCount}, {"text", getText(spot)}};
		if (!spot.part.isEmpty())
		{
			object["part"] = spot.part;
		}
		array.append(object);
	}
	QJsonObject object{{"attempts_read", attemptCount}, {"spots", array}, {"help", "Bars with a missed note or an extra hit in at least two thirds of the attempts read, and in two of them at least. "
		"practice_song with first_bar and last_bar makes exercises with them. attempts_with_errors_by_bar: for each bar of the song, the bar 1 first, in how many of the attempts read it has an error; "
		"it is the strip drawn in the tab Song."}};
	if (!barCounts.empty())
	{
		QJsonArray counts;
		for (const int count : barCounts)
		{
			counts.append(count);
		}
		object["attempts_with_errors_by_bar"] = counts;
		QJsonArray parts;
		for (const Section& section : sections)
		{
			parts.append(QJsonObject{{"name", section.name}, {"first_bar", section.firstBar}});
		}
		object["parts"] = parts;
	}
	if (spots.empty())
	{
		object["why_empty"] = getSummary();
	}
	return object;
}
