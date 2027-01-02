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

#include "SongReport.h"

#include <QtCore/QCoreApplication>
#include <QtCore/QDir>
#include <QtCore/QDirIterator>
#include <QtCore/QElapsedTimer>
#include <QtCore/QFile>
#include <QtCore/QFileInfo>
#include <QtCore/QJsonArray>
#include <QtCore/QJsonDocument>

#include <algorithm>
#include <cmath>
#include <iterator>
#include <map>

namespace
{
	const double EPSILON = 1e-6; // s: a note is never exactly at the beginning of its bar
	const int FIRST_DRUMS(20); // As in SongResult
	const int MODE_COUNT(3);
	const int MAX_SEARCH_TIME(60000);		// ms, there can be thousands of songs
	const int MAX_POINTS(16);
	const int MIN_POINT_HITS(4);
	const int HITS_PER_POINT(12);
	const int PASSAGE_BARS(4);
	const int MAX_PASSAGES(3);
	const int MIN_PASSAGE_ERRORS(2);
	const int MAX_JSON_ERRORS(200);

	// The user does not feel less than this, in ms
	const double MIN_AVERAGE(12);
	const double MIN_DRIFT(15);
	const int MIN_ADVICE_HITS(8);

	QString tr(const char* szText, int n=-1) {return QCoreApplication::translate("SongReport", szText, nullptr, n);}

	class Stats
	{
	public:
		void add(double value)
		{
			++_count;
			_sum += value;
			_squares += value*value;
		}

		SongReport::Timing get() const
		{
			SongReport::Timing timing;
			timing.count = _count;
			if (_count>0)
			{
				timing.average = _sum/_count;
				timing.deviation = std::sqrt(std::max(0., _squares/_count-timing.average*timing.average));
			}
			return timing;
		}

	private:
		int		_count = 0;
		double	_sum = 0;
		double	_squares = 0;
	};

	/// Letters and numbers only: some characters are not allowed in the name of a folder
	QString simplify(const QString& name)
	{
		QString result;
		for (const QChar c : name)
		{
			if (c.isLetterOrNumber())
			{
				result += c.toCaseFolded();
			}
		}
		return result;
	}

	QString getTimingText(double average)
	{
		const int value = qRound(average);
		return value<0 ? tr("%1 ms early").arg(-value) : tr("%1 ms late").arg(value);
	}

	QJsonObject toJson(const SongReport::Timing& timing)
	{
		return QJsonObject{{"hits", timing.count}, {"average_ms", std::round(10*timing.average)/10}, {"deviation_ms", std::round(10*timing.deviation)/10}};
	}

	QJsonObject toJson(const SongReport::Group& group)
	{
		return QJsonObject{{"notes", group.noteCount}, {"right_notes", group.rightCount}, {"extra_hits", group.extraHitCount}, {"timing", toJson(group.timing)}};
	}

	double roundTime(double time) {return std::round(1000*time)/1000;}

	/// @param pBeats Null for the report of one song: its files can be searched
	SongReport readReport(const SongResult& result, const QString& songPath, SongBeats* pBeats) // Not read(): with ::, it would be the one of the system on Linux and macOS
	{
		SongReport report;
		report.result = result;
		const int mode = result.instrument-FIRST_DRUMS;
		if (mode<0 || mode>=MODE_COUNT)
		{
			report.problem = tr("The detailed report does not exist yet for this instrument.");
			return report;
		}
		report.mode = mode;
		if (result.replayPath.isEmpty())
		{
			report.problem = tr("YARG has not saved a replay of this song.");
			return report;
		}

		YargReplay replay;
		if (!YargReplay::read(result.replayPath, replay, &report.problem))
		{
			return report;
		}

		QString path = songPath.isEmpty() ? QString() : SongChart::findSong(songPath, replay.songChecksum);
		path = path.isEmpty() && !pBeats ? SongReport::findSong(SongReport::getSongDirectories(result.editionDirectory), replay.songChecksum, replay.song) : path;
		if (path.isEmpty())
		{
			report.problem = tr("This song was not found on this computer: only the folders with a file notes.mid or notes.chart, the songs in one file (.sng) and the packages for Rock Band (CON) can be read. "
				"The songs of the official setlist of YARG are encrypted files (.yargsong): eProDrums can not read their notes.");
			return report;
		}

		SongChart chart;
		if (!SongChart::read(path, chart, &report.problem))
		{
			report.info = SongInfo::read(path, !pBeats);
			return report;
		}
		report = SongReport::create(result, chart, replay, pBeats);
		report.songPath = path;
		if (!pBeats)
		{
			report.info = SongInfo::read(path);
		}
		return report;
	}
}

QStringList SongReport::getSongDirectories(const QString& editionDirectory, bool* pbRead)
{
	QStringList directories;
	QFile file(editionDirectory+"/settings.json");
	const QJsonDocument document = file.open(QIODevice::ReadOnly) ? QJsonDocument::fromJson(file.readAll()) : QJsonDocument();
	for (const QJsonValue& value : document.object()["SongFolders"].toArray())
	{
		// YARG writes complete paths. An export of eProDrums has its songs next to its scores, on any computer
		const QString folder = value.toString();
		directories << (!folder.isEmpty() && QDir::isRelativePath(folder) ? QDir(editionDirectory).filePath(folder) : folder);
	}
	if (pbRead)
	{
		// YARG may be writing them. Without scores, it is not a folder of YARG
		*pbRead = document.isObject() || (!file.exists() && !QFileInfo::exists(editionDirectory+"/scores/scores.db"));
	}
	return directories;
}

/**
 * The songs with the right name in their folder are read first, then all the others.
 */
QString SongReport::findSong(const QStringList& directories, const QByteArray& checksum, const QString& name)
{
	if (checksum.isEmpty())
	{
		return QString();
	}

	QElapsedTimer timer;
	timer.start();
	const QString title = simplify(name);
	QStringList others;
	// The packages for Rock Band have any extension, or none: the known files of the other songs are not opened. A ".sng" file is a song
	const QStringList known = {"ini", "mid", "midi", "chart", "ogg", "opus", "mp3", "wav", "flac", "png", "jpg", "jpeg", "bmp", "gif", "mp4", "webm", "avi", "mkv", "txt", "json", "dta", "mogg",
		"milo_xbox", "png_xbox", "yargsong", "yarground", "zip", "rar", "7z", "db"};
	for (const QString& directory : directories)
	{
		if (directory.isEmpty())
		{
			continue;
		}
		QDirIterator it(directory, QDir::Dirs|QDir::Files|QDir::NoDotAndDotDot, QDirIterator::Subdirectories);
		while (it.hasNext() && timer.elapsed()<MAX_SEARCH_TIME)
		{
			const QString path = it.next();
			if (it.fileInfo().isFile() && known.contains(it.fileInfo().suffix().toLower()))
			{
				continue;
			}
			if (!title.isEmpty() && simplify(it.fileName()).contains(title))
			{
				const QString song = SongChart::findSong(path, checksum);
				if (!song.isEmpty())
				{
					return song;
				}
			}
			else
			{
				others << path;
			}
		}
	}
	for (const QString& path : others)
	{
		if (timer.elapsed()>=MAX_SEARCH_TIME)
		{
			break;
		}
		const QString song = SongChart::findSong(path, checksum);
		if (!song.isEmpty())
		{
			return song;
		}
	}
	return QString();
}

SongReport SongReport::create(const SongResult& result, const QString& songPath) {return readReport(result, songPath, nullptr);}

SongReport SongReport::createBeats(const SongResult& result, const QString& songPath, SongBeats& rBeats)
{
	rBeats = SongBeats();
	return readReport(result, songPath, &rBeats);
}

SongReport SongReport::create(const SongResult& result, const SongChart& chart, const YargReplay& replay, SongBeats* pBeats)
{
	SongReport report;
	report.result = result;
	report.mode = std::max(0, std::min(MODE_COUNT-1, result.instrument-FIRST_DRUMS));

	// Several persons can play together
	const YargReplay::Player* pFound = replay.findPlayer(result.instrument, result.difficulty, result.score, result.rightCount, result.noteCount);
	if (!pFound)
	{
		report.problem = tr("The replay of this song is not the one of this result.");
		return report;
	}

	YargReplay::Player player(*pFound);
	const SongChart::Track& track = chart.getTrack(SongChart::Mode(report.mode), result.difficulty, player.bAllActivators, player.bKicks);
	SongPlay::findUnisonBonus(chart, track, player);
	const SongPlay& play = SongPlay::compute(chart, track, player);
	if (track.chords.empty() || !play.isExact(player))
	{
		// Wrong numbers are worse than nothing
		report.problem = tr("eProDrums does not find the same count of right notes as YARG in this song: it has a rule which is not known yet.");
		return report;
	}
	if (pBeats)
	{
		*pBeats = SongBeats::compute(chart, SongChart::Mode(report.mode), track, play, replay.speed);
	}
	report.bDetailed = true;
	report.longestStreak = play.longestStreak;
	report.bKicks = player.bKicks;
	report.length = track.chords.back().time;

	// Parts of the song. The notes before the first one are in a part without a name
	const auto addPart = [&report](const QString& name, double start)
	{
		if (!report.parts.empty())
		{
			report.parts.back().end = start;
		}
		Part part;
		part.name = name;
		part.start = start;
		report.parts.push_back(part);
	};
	addPart(QString(), 0);
	for (const SongChart::Section& section : chart.getSections())
	{
		addPart(section.name, section.time);
	}
	report.parts.back().end = std::max(report.length, report.parts.back().start);

	std::map<int, Pad> pads;
	std::map<int, Stats> padStats;
	std::vector<Stats> partStats(report.parts.size());
	std::map<int, Group> bars;
	std::map<int, Stats> barStats;
	Stats allStats;
	std::vector<std::pair<double, double>> offsets;

	const auto getBar = [&chart](double time) {return int(std::floor(chart.getMeasure(time+EPSILON)))+1;};
	report.barCount = getBar(report.length);
	for (Part& rPart : report.parts)
	{
		rPart.firstBar = getBar(rPart.start);
	}
	const auto getPart = [&report](double time)
	{
		size_t index = 0;
		while (index+1<report.parts.size() && report.parts[index+1].start<=time+EPSILON)
		{
			++index;
		}
		return index;
	};
	for (const SongPlay::Note& note : play.notes)
	{
		if (note.state==SongPlay::FREE)
		{
			continue;
		}
		const size_t part = getPart(note.time);
		const int bar = getBar(note.time);
		const bool bRight = note.state!=SongPlay::MISSED;
		for (Group* pGroup : {static_cast<Group*>(&pads[note.pad]), static_cast<Group*>(&report.parts[part]), &bars[bar]})
		{
			++pGroup->noteCount;
			pGroup->rightCount += bRight;
		}
		if (!bRight)
		{
			report.errors.push_back({note.time, bar, note.pad, false});
		}
		if (note.state==SongPlay::RIGHT)
		{
			// The time of the song is faster than the one of the drummer
			const double offset = note.offset/(replay.speed>0 ? replay.speed : 1);
			allStats.add(offset);
			padStats[note.pad].add(offset);
			partStats[part].add(offset);
			barStats[bar].add(offset);
			offsets.push_back({note.time, offset});
		}
	}
	for (const SongPlay::ExtraHit& hit : play.extraHits)
	{
		const int bar = getBar(std::max(0., hit.time));
		for (Group* pGroup : {static_cast<Group*>(&pads[hit.pad]), static_cast<Group*>(&report.parts[getPart(hit.time)]), &bars[bar]})
		{
			++pGroup->extraHitCount;
		}
		report.errors.push_back({hit.time, bar, hit.pad, true});
	}
	std::stable_sort(report.errors.begin(), report.errors.end(), [](const Error& a, const Error& b) {return a.time<b.time;});

	report.timing = allStats.get();
	for (auto& rPad : pads)
	{
		rPad.second.pad = rPad.first;
		rPad.second.timing = padStats[rPad.first].get();
		report.pads.push_back(rPad.second);
	}
	for (size_t i=0; i<report.parts.size(); ++i)
	{
		report.parts[i].timing = partStats[i].get();
	}
	report.parts.erase(std::remove_if(report.parts.begin(), report.parts.end(), [](const Part& part) {return part.noteCount==0 && part.extraHitCount==0;}), report.parts.end());

	// Early or late during the song
	const int pointCount = std::max(1, std::min(MAX_POINTS, int(offsets.size())/HITS_PER_POINT));
	std::vector<Stats> pointStats(pointCount);
	const double first = offsets.empty() ? 0 : offsets.front().first;
	const double pointLength = offsets.empty() ? 1 : std::max(0.001, (offsets.back().first-first)/pointCount);
	for (const auto& offset : offsets)
	{
		pointStats[std::max(0, std::min(pointCount-1, int((offset.first-first)/pointLength)))].add(offset.second);
	}
	for (int i=0; i<pointCount; ++i)
	{
		const Timing& timing = pointStats[i].get();
		if (timing.count>=MIN_POINT_HITS)
		{
			report.points.push_back({first+(i+0.5)*pointLength, timing});
		}
	}

	// Bars with the most errors: they begin and end with an error
	std::vector<Passage> candidates;
	for (auto it=bars.begin(); it!=bars.end(); ++it)
	{
		if (it->second.getErrorCount()==0)
		{
			continue;
		}
		Passage passage;
		passage.firstBar = it->first;
		Group sum;
		for (auto itLast=it; itLast!=bars.end() && itLast->first<it->first+PASSAGE_BARS; ++itLast)
		{
			sum.noteCount += itLast->second.noteCount;
			sum.rightCount += itLast->second.rightCount;
			sum.extraHitCount += itLast->second.extraHitCount;
			if (itLast->second.getErrorCount()>0)
			{
				static_cast<Group&>(passage) = sum;
				passage.lastBar = itLast->first;
			}
		}
		if (passage.getErrorCount()>=MIN_PASSAGE_ERRORS)
		{
			candidates.push_back(passage);
		}
	}
	std::stable_sort(candidates.begin(), candidates.end(), [](const Passage& a, const Passage& b)
	{
		return a.getErrorCount()!=b.getErrorCount() ? a.getErrorCount()>b.getErrorCount() : a.lastBar-a.firstBar<b.lastBar-b.firstBar;
	});
	for (Passage& rPassage : candidates)
	{
		const bool bOverlap = std::any_of(report.passages.begin(), report.passages.end(), [&rPassage](const Passage& other) {return rPassage.firstBar<=other.lastBar && other.firstBar<=rPassage.lastBar;});
		if (bOverlap || int(report.passages.size())>=MAX_PASSAGES)
		{
			continue;
		}
		const auto isInside = [&rPassage](const Error& error) {return error.bar>=rPassage.firstBar && error.bar<=rPassage.lastBar;};
		const auto itFirst = std::find_if(report.errors.begin(), report.errors.end(), isInside);
		const auto itLast = std::find_if(report.errors.rbegin(), report.errors.rend(), isInside);
		rPassage.start = itFirst->time;
		rPassage.end = itLast->time;
		rPassage.part = report.findPart(rPassage.start);
		report.passages.push_back(rPassage);
	}
	return report;
}

QString SongReport::getPadName(int pad) const
{
	static const char* const PRO_NAMES[] = {QT_TRANSLATE_NOOP("SongReport", "Bass drum"), QT_TRANSLATE_NOOP("SongReport", "Snare"), QT_TRANSLATE_NOOP("SongReport", "Yellow tom"),
		QT_TRANSLATE_NOOP("SongReport", "Blue tom"), QT_TRANSLATE_NOOP("SongReport", "Green tom"), QT_TRANSLATE_NOOP("SongReport", "Yellow cymbal"), QT_TRANSLATE_NOOP("SongReport", "Blue cymbal"),
		QT_TRANSLATE_NOOP("SongReport", "Green cymbal")};
	static const char* const FOUR_NAMES[] = {QT_TRANSLATE_NOOP("SongReport", "Bass drum"), QT_TRANSLATE_NOOP("SongReport", "Red"), QT_TRANSLATE_NOOP("SongReport", "Yellow"),
		QT_TRANSLATE_NOOP("SongReport", "Blue"), QT_TRANSLATE_NOOP("SongReport", "Green")};
	static const char* const FIVE_NAMES[] = {QT_TRANSLATE_NOOP("SongReport", "Bass drum"), QT_TRANSLATE_NOOP("SongReport", "Red"), QT_TRANSLATE_NOOP("SongReport", "Yellow cymbal"),
		QT_TRANSLATE_NOOP("SongReport", "Blue"), QT_TRANSLATE_NOOP("SongReport", "Orange cymbal"), QT_TRANSLATE_NOOP("SongReport", "Green")};
	const char* const* const pNames = mode==SongChart::PRO ? PRO_NAMES : mode==SongChart::FIVE_LANES ? FIVE_NAMES : FOUR_NAMES;
	const int count = int(mode==SongChart::PRO ? std::size(PRO_NAMES) : mode==SongChart::FIVE_LANES ? std::size(FIVE_NAMES) : std::size(FOUR_NAMES));
	return pad>=0 && pad<count ? tr(pNames[pad]) : tr("Other pad");
}

QColor SongReport::getPadColor(int pad, bool bFiveLanes)
{
	const QColor ORANGE(255, 165, 60);
	const QColor RED(255, 90, 90);
	const QColor YELLOW(255, 235, 95);
	const QColor BLUE(90, 160, 255);
	const QColor GREEN(85, 205, 120);
	const QColor KICK(200, 200, 205);
	if (bFiveLanes)
	{
		const QColor COLORS[] = {KICK, RED, YELLOW, BLUE, ORANGE, GREEN};
		return pad>=0 && pad<int(std::size(COLORS)) ? COLORS[pad] : QColor(Qt::gray);
	}
	const QColor COLORS[] = {ORANGE, RED, YELLOW, BLUE, GREEN, YELLOW, BLUE, GREEN};
	return pad>=0 && pad<int(std::size(COLORS)) ? COLORS[pad] : QColor(Qt::gray);
}

QString SongReport::getErrorText(const Group& group)
{
	QStringList texts;
	const int missedCount = group.getMissedCount();
	if (missedCount>0)
	{
		texts << (missedCount==1 ? tr("1 missed note") : tr("%1 missed notes").arg(missedCount));
	}
	if (group.extraHitCount>0)
	{
		texts << (group.extraHitCount==1 ? tr("1 extra hit") : tr("%1 extra hits").arg(group.extraHitCount));
	}
	return texts.isEmpty() ? tr("no error") : texts.join(", ");
}

QString SongReport::getBarsText(int firstBar, int lastBar, const QString& part)
{
	const QString bars = firstBar==lastBar ? tr("Bar %1").arg(firstBar) : tr("Bars %1 to %2").arg(firstBar).arg(lastBar);
	return part.isEmpty() ? bars : tr("%1 (%2)").arg(bars, part);
}

QString SongReport::findPart(double time) const
{
	QString name;
	for (const Part& part : parts)
	{
		name = part.start<=time+EPSILON ? part.name : name;
	}
	return name;
}

QStringList SongReport::getAdvice(bool bPassages) const
{
	QStringList advice;
	if (!bDetailed)
	{
		return advice;
	}

	// The bars
	for (size_t i=0; bPassages && i<passages.size(); ++i)
	{
		advice << tr("%1: %2.").arg(getBarsText(passages[i].firstBar, passages[i].lastBar, passages[i].part), getErrorText(passages[i]));
	}

	// The pads
	const auto itMissed = std::max_element(pads.begin(), pads.end(), [](const Pad& a, const Pad& b) {return a.getMissedCount()<b.getMissedCount();});
	const int missedCount = result.noteCount-result.rightCount;
	if (itMissed!=pads.end() && itMissed->getMissedCount()>=3 && 2*itMissed->getMissedCount()>=missedCount)
	{
		advice << tr("%1: %2 of your %3 missed notes.").arg(getPadName(itMissed->pad)).arg(itMissed->getMissedCount()).arg(missedCount);
	}
	const auto itExtra = std::max_element(pads.begin(), pads.end(), [](const Pad& a, const Pad& b) {return a.extraHitCount<b.extraHitCount;});
	if (itExtra!=pads.end() && itExtra->extraHitCount>=5 && 2*itExtra->extraHitCount>=result.extraHitCount)
	{
		advice << tr("%1: %2 of your %3 extra hits. If you did not play them, look for double hits in the graph.").arg(getPadName(itExtra->pad)).arg(itExtra->extraHitCount).arg(result.extraHitCount);
	}

	// Early or late
	if (timing.count>=MIN_ADVICE_HITS && std::abs(timing.average)>=MIN_AVERAGE)
	{
		advice << tr("You are %1 on average: if it is the same in all the songs, calibrate the audio of YARG again.").arg(getTimingText(timing.average));
	}
	else if (points.size()>2 && points.front().timing.count>=MIN_ADVICE_HITS && std::abs(points.front().timing.average-timing.average)>=MIN_DRIFT)
	{
		advice << tr("You begin the song %1.").arg(getTimingText(points.front().timing.average));
	}
	const Pad* pWorst = nullptr;
	for (const Pad& pad : pads)
	{
		const double difference = std::abs(pad.timing.average-timing.average);
		if (pad.timing.count>=MIN_ADVICE_HITS && difference>=MIN_AVERAGE && (!pWorst || difference>std::abs(pWorst->timing.average-timing.average)))
		{
			pWorst = &pad;
		}
	}
	if (pWorst)
	{
		advice << tr("%1: %2, not like the other pads.").arg(getPadName(pWorst->pad), getTimingText(pWorst->timing.average));
	}
	if (advice.isEmpty() && errors.empty())
	{
		advice << tr("Nothing: all the notes are right, without an extra hit.");
	}
	return advice;
}

QString SongReport::getCharter() const {return info.getCharter(result.instrument==SongResult::ELITE_DRUMS);}

QJsonObject SongReport::toJson() const
{
	QJsonObject object = result.toJson();
	if (result.date.isValid())
	{
		object["date"] = result.date.toString(Qt::ISODate);
	}
	QJsonArray attempts;
	for (const SongResult::Attempt& attempt : result.attempts)
	{
		attempts.append(QJsonObject{{"date", attempt.date.toString(Qt::ISODate)}, {"percent", std::round(100*attempt.percent)/100}, {"play_id", attempt.key}});
	}
	object["attempts"] = attempts;
	if (result.previousBest>=0)
	{
		object["previous_best_percent"] = std::round(100*result.previousBest)/100;
	}
	object["detailed"] = bDetailed;
	if (!info.year.isEmpty())
	{
		object["year"] = info.year;
	}
	if (!info.album.isEmpty())
	{
		object["album"] = info.album;
	}
	const QString& charter = getCharter();
	if (!charter.isEmpty())
	{
		object["charter"] = charter;
	}
	if (!bDetailed)
	{
		object["why_not_detailed"] = problem;
		return object;
	}

	object["longest_streak"] = longestStreak;
	object["length_s"] = roundTime(length);
	object["timing"] = ::toJson(timing);
	QJsonArray array;
	for (const Pad& pad : pads)
	{
		QJsonObject value = ::toJson(static_cast<const Group&>(pad));
		value["pad"] = getPadName(pad.pad);
		array.append(value);
	}
	object["pads"] = array;
	array = QJsonArray();
	for (const Part& part : parts)
	{
		QJsonObject value = ::toJson(static_cast<const Group&>(part));
		value["name"] = part.name;
		value["from_s"] = roundTime(part.start);
		value["to_s"] = roundTime(part.end);
		array.append(value);
	}
	object["parts"] = array;
	array = QJsonArray();
	for (const Passage& passage : passages)
	{
		QJsonObject value = ::toJson(static_cast<const Group&>(passage));
		value.remove("timing");
		value["from_bar"] = passage.firstBar;
		value["to_bar"] = passage.lastBar;
		value["from_s"] = roundTime(passage.start);
		value["to_s"] = roundTime(passage.end);
		value["part"] = passage.part;
		array.append(value);
	}
	object["hardest_bars"] = array;
	array = QJsonArray();
	for (const Point& point : points)
	{
		QJsonObject value = ::toJson(point.timing);
		value["time_s"] = roundTime(point.time);
		array.append(value);
	}
	object["timing_during_the_song"] = array;
	array = QJsonArray();
	for (size_t i=0; i<errors.size() && i<size_t(MAX_JSON_ERRORS); ++i)
	{
		array.append(QJsonObject{{"time_s", roundTime(errors[i].time)}, {"bar", errors[i].bar}, {"pad", getPadName(errors[i].pad)}, {"type", errors[i].bExtraHit ? "extra_hit" : "missed_note"}});
	}
	object["errors"] = array;
	object["error_count"] = int(errors.size());
	object["advice"] = QJsonArray::fromStringList(getAdvice());
	return object;
}
