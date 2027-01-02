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
#include "TechniqueSpeed.h"
#include "SongPattern.h"

#include <QtCore/QJsonArray>

#include <algorithm>
#include <cmath>
#include <set>
#include <unordered_map>

namespace
{
	const double MIN_GAP(0.1);			// In quarter notes: closer notes are played together, a flam for example
	const int TRAILING_DAYS(60);		// Read for each point of the chart
	const int MAX_SONG_STEPS(3);		// Songs to try: up to this many steps faster

	const char* const KEYS[] = {"cymbals", "snare", "toms", "bass_drum"};

	/// Hits played together, on the pads of one limb
	struct Stroke
	{
		double				position;
		bool				bTom;
		std::vector<size_t>	hits;
	};

	int toSpeed(double tempo, double distance)
	{
		const double speed = tempo*0.25/distance;
		return int(std::floor(speed/TechniqueSpeed::STEP+1e-6))*TechniqueSpeed::STEP;
	}

	void addSpeed(std::vector<Statistics::Speed>& rSpeeds, int technique, int speed, int count, int missed)
	{
		const QString& key = TechniqueSpeed::getKey(technique);
		const auto it = std::find_if(rSpeeds.begin(), rSpeeds.end(), [&](const Statistics::Speed& other) {return other.speed==speed && other.technique==key;});
		if (it==rSpeeds.end())
		{
			rSpeeds.push_back(Statistics::Speed{key, speed, count, missed});
		}
		else
		{
			it->count += count;
			it->missed += missed;
		}
	}

	struct Bin
	{
		int count = 0;
		int missed = 0;

		int getPercent() const {return count>0 ? int(100.*(count-missed)/count) : 0;}
	};
}

std::vector<TechniqueSpeed::Class> TechniqueSpeed::classify(const std::vector<Hit>& hits, double tempo)
{
	std::vector<Class> classes(hits.size());
	if (tempo<=0)
	{
		return classes;
	}

	// The cymbals, the drums and the bass drum are played by different limbs: each one has its own speed
	enum Limb {LIMB_CYMBALS, LIMB_DRUMS, LIMB_FOOT, LIMB_COUNT};
	for (int limb=0; limb<LIMB_COUNT; ++limb)
	{
		std::vector<size_t> indices;
		for (size_t i=0; i<hits.size(); ++i)
		{
			const int group = hits[i].group;
			if (limb==LIMB_CYMBALS ? group==GROUP_CYMBAL : limb==LIMB_FOOT ? group==GROUP_KICK : group==GROUP_SNARE || group==GROUP_TOM)
			{
				indices.push_back(i);
			}
		}
		std::stable_sort(indices.begin(), indices.end(), [&hits](size_t a, size_t b) {return hits[a].position<hits[b].position;});
		std::vector<Stroke> strokes;
		for (size_t index : indices)
		{
			if (strokes.empty() || hits[index].position-strokes.back().position>=MIN_GAP)
			{
				strokes.push_back(Stroke{hits[index].position, false, {}});
			}
			strokes.back().bTom = strokes.back().bTom || hits[index].group==GROUP_TOM;
			strokes.back().hits.push_back(index);
		}
		for (size_t i=0; i<strokes.size(); ++i)
		{
			// The nearest note before or after. A note on a tom makes a fill, also for the snare beside it
			double distances[COUNT];
			std::fill(distances, distances+COUNT, 0.);
			for (int side=-1; side<=1; side+=2)
			{
				if ((side<0 && i==0) || (side>0 && i+1==strokes.size()))
				{
					continue;
				}
				const Stroke& other = strokes[size_t(int(i)+side)];
				const int technique = limb==LIMB_CYMBALS ? CYMBALS : limb==LIMB_FOOT ? KICK : strokes[i].bTom || other.bTom ? TOMS : SNARE;
				const double distance = std::abs(other.position-strokes[i].position);
				distances[technique] = distances[technique]>0 ? std::min(distances[technique], distance) : distance;
			}
			const int technique = limb==LIMB_CYMBALS ? CYMBALS : limb==LIMB_FOOT ? KICK : distances[TOMS]>0 ? TOMS : SNARE;
			if (distances[technique]<=0)
			{
				continue;
			}
			const int speed = toSpeed(tempo, distances[technique]);
			if (speed<MIN_SPEED || speed>MAX_SPEED)
			{
				continue;
			}
			for (size_t index : strokes[i].hits)
			{
				classes[index].technique = technique;
				classes[index].speed = speed;
			}
		}
	}
	return classes;
}

void TechniqueSpeed::add(const std::vector<Hit>& hits, double tempo, std::vector<Statistics::Speed>& rSpeeds)
{
	const std::vector<Class>& classes = classify(hits, tempo);
	for (size_t i=0; i<hits.size(); ++i)
	{
		if (classes[i].technique!=COUNT)
		{
			addSpeed(rSpeeds, classes[i].technique, classes[i].speed, 1, hits[i].bMissed ? 1 : 0);
		}
	}
}

std::vector<Statistics::Speed> TechniqueSpeed::fromNotes(const std::vector<Statistics::Note>& notes, double tempo, int beatUnit)
{
	std::vector<Statistics::Speed> speeds;
	if (beatUnit<=0)
	{
		return speeds;
	}
	std::map<std::pair<int, int>, std::vector<Hit>> bars; // By repetition and bar: the length of a bar is not known
	for (const Statistics::Note& note : notes)
	{
		if (note.status=="on a rest" || note.status=="pending")
		{
			continue;
		}
		const bool bMissed = note.status=="missing" || note.status=="other pad" || note.status=="removed by eProDrums";
		bars[std::make_pair(note.pass, note.bar)].push_back(Hit{(note.beat-1)*4/beatUnit, getGroup(note.pad), bMissed});
	}
	for (const auto& bar : bars)
	{
		add(bar.second, tempo, speeds);
	}
	return speeds;
}

std::vector<Statistics::Speed> TechniqueSpeed::fromBeats(const SongBeats& beats)
{
	std::vector<Statistics::Speed> speeds;
	for (const SongBeats::Row& row : beats.rows)
	{
		// The same patterns come back in all the songs: they are only read once
		static thread_local std::unordered_map<QString, std::vector<Hit>> patterns;
		auto it = patterns.find(row.pattern);
		if (it==patterns.end())
		{
			it = patterns.insert({row.pattern, std::vector<Hit>()}).first;
			const SongPattern pattern = SongPattern::fromKey(row.pattern);
			for (const SongPattern::Note& note : pattern.getNotes())
			{
				it->second.push_back(Hit{double(note.position)/SongPattern::BEAT, getSongGroup(note.pad), false});
			}
		}
		const std::vector<Hit>& hits = it->second;
		if (hits.empty() || row.count<=0)
		{
			continue;
		}
		const std::vector<Class>& classes = classify(hits, row.tempo);
		for (size_t i=0; i<hits.size(); ++i)
		{
			if (classes[i].technique!=COUNT)
			{
				addSpeed(speeds, classes[i].technique, classes[i].speed, row.count, i<row.missedNotes.size() ? std::min(row.count, row.missedNotes[i]) : 0);
			}
		}
	}
	return speeds;
}

int TechniqueSpeed::getGroup(Pad::Type pad)
{
	switch (pad)
	{
	case Pad::HIHAT:
	case Pad::OPEN_HIHAT:
	case Pad::SIZZLE_HIHAT:
	case Pad::RIDE:			return GROUP_CYMBAL;
	case Pad::SNARE:		return GROUP_SNARE;
	case Pad::TOM1:
	case Pad::TOM2:
	case Pad::TOM3:			return GROUP_TOM;
	case Pad::BASS_DRUM:	return GROUP_KICK;
	default:				return GROUP_NONE;
	}
}

int TechniqueSpeed::getGroup(const QString& padName)
{
	for (const auto& name : Pad::DICT_NAMES)
	{
		if (name.second==padName)
		{
			return getGroup(Pad::Type(name.first));
		}
	}
	return GROUP_NONE;
}

int TechniqueSpeed::getSongGroup(int songPad)
{
	return songPad==SongChart::KICK ? GROUP_KICK : songPad==SongChart::RED ? GROUP_SNARE : SongPattern::isTom(songPad) ? GROUP_TOM : SongPattern::isCymbal(songPad) ? GROUP_CYMBAL : GROUP_NONE;
}

QString TechniqueSpeed::getKey(int technique)
{
	return technique>=0 && technique<COUNT ? KEYS[technique] : QString();
}

int TechniqueSpeed::fromKey(const QString& key)
{
	for (int technique=0; technique<COUNT; ++technique)
	{
		if (key==KEYS[technique])
		{
			return technique;
		}
	}
	return COUNT;
}

QString TechniqueSpeed::getName(int technique)
{
	switch (technique)
	{
	case CYMBALS:	return tr("Hi-hat and ride");
	case SNARE:		return tr("Snare");
	case TOMS:		return tr("Fills on the toms");
	case KICK:		return tr("Bass drum");
	default:		return QString();
	}
}

QString TechniqueSpeed::Level::getText() const
{
	if (noteCount==0)
	{
		return tr("No note yet.");
	}
	if (fastest==0)
	{
		return tr("Too few notes at the same speed.");
	}
	QString text = isKnown() ? tr("Right up to %1 bpm (%2 %).").arg(comfort).arg(comfortPercent) : tr("Under %1 % of right notes at every speed.").arg(int(MIN_PERCENT));
	if (limit>0)
	{
		text += " "+tr("At %1 bpm: %2 %.").arg(limit).arg(limitPercent);
	}
	else if (isKnown())
	{
		text += " "+tr("Nothing faster was played enough.");
	}
	return text;
}

QJsonObject TechniqueSpeed::Level::toJson() const
{
	QJsonObject object{{"technique", getKey(technique)}, {"name", getName(technique)}, {"notes", noteCount}, {"text", getText()}};
	if (isKnown())
	{
		object["right_up_to_bpm"] = comfort;
		object["right_notes_percent"] = comfortPercent;
	}
	if (limit>0)
	{
		object["too_fast_bpm"] = limit;
		object["too_fast_right_notes_percent"] = limitPercent;
	}
	if (fastest>0)
	{
		object["fastest_played_bpm"] = fastest;
	}
	if (before>0)
	{
		object["right_up_to_bpm_before"] = before;
	}
	QJsonArray songArray;
	for (const SongLine& song : songs)
	{
		songArray.append(QJsonObject{{"song_id", song.songId}, {"name", song.name}, {"bpm", song.speed}, {"played", song.bPlayed}});
	}
	if (!songArray.isEmpty())
	{
		object["songs_a_little_faster"] = songArray;
	}
	return object;
}

bool TechniqueSpeed::Report::isEmpty() const
{
	return std::none_of(levels.begin(), levels.end(), [](const Level& level) {return level.fastest>0;});
}

QJsonObject TechniqueSpeed::Report::toJson() const
{
	QJsonArray levelArray;
	for (const Level& level : levels)
	{
		levelArray.append(level.toJson());
	}
	return QJsonObject{{"first_day", first.toString(Qt::ISODate)}, {"last_day", last.toString(Qt::ISODate)}, {"techniques", levelArray},
		{"help", tr("Speeds in bpm of sixteenth notes: eighth notes at 200 bpm are 100 bpm here. A speed is right with %1 % of right notes or more, on %2 notes or more.").arg(int(MIN_PERCENT)).arg(int(MIN_NOTES))}};
}

TechniqueSpeed::SongSpeeds TechniqueSpeed::getSongSpeeds(const SongBeats& beats)
{
	SongSpeeds result;
	result.fill(0);
	std::map<int, int> counts[COUNT]; // By speed
	for (const Statistics::Speed& speed : fromBeats(beats))
	{
		counts[fromKey(speed.technique)][speed.speed] += speed.count;
	}
	for (int technique=0; technique<COUNT; ++technique)
	{
		// Some notes are not enough: the fastest speed with enough notes at this speed or faster
		int count = 0;
		for (auto it=counts[technique].rbegin(); it!=counts[technique].rend(); ++it)
		{
			count += it->second;
			if (count>=MIN_SONG_NOTES)
			{
				result[size_t(technique)] = it->first;
				break;
			}
		}
	}
	return result;
}

TechniqueSpeed::Level TechniqueSpeed::getLevel(const Plays& plays, int technique, const QDate& first, const QDate& last, const QString& kit)
{
	Level level;
	level.technique = technique;
	const QString& key = getKey(technique);
	std::map<int, Bin> bins;
	for (const Play& play : plays)
	{
		if (play.date<first || play.date>last || (!kit.isEmpty() && play.kit!=kit))
		{
			continue;
		}
		for (const Statistics::Speed& speed : play.speeds)
		{
			if (speed.technique==key)
			{
				Bin& rBin = bins[speed.speed];
				rBin.count += speed.count;
				rBin.missed += speed.missed;
				level.noteCount += speed.count;
			}
		}
	}
	for (const auto& bin : bins)
	{
		if (bin.second.count<MIN_NOTES)
		{
			continue;
		}
		level.fastest = bin.first;
		if (bin.second.getPercent()>=MIN_PERCENT)
		{
			level.comfort = bin.first;
			level.comfortPercent = bin.second.getPercent();
			level.limit = 0;
		}
		else if (level.limit==0)
		{
			level.limit = bin.first;
			level.limitPercent = bin.second.getPercent();
		}
	}
	return level;
}

TechniqueSpeed::Report TechniqueSpeed::create(const Plays& plays, const QDate& first, const QDate& last, const QString& kit, const std::vector<std::pair<QDate, QDate>>& periods,
	const SongHistory::Data* pData, const std::map<QString, SongSpeeds>* pSongs)
{
	Report report;
	report.last = last;
	report.first = std::min(first, last.addDays(1-MIN_DAYS));
	const qint64 dayCount = report.first.daysTo(last)+1;
	const QDate beforeLast = first.addDays(-1); // The period before ends where this one begins
	for (int technique=0; technique<COUNT; ++technique)
	{
		Level level = getLevel(plays, technique, report.first, last, kit);
		level.before = getLevel(plays, technique, beforeLast.addDays(1-dayCount), beforeLast, kit).comfort;
		if (level.isKnown() && pData && pSongs)
		{
			for (const auto& song : *pSongs)
			{
				const int speed = song.second[size_t(technique)];
				const SongHistory::Song* pSong = pData->find(song.first);
				if (pSong && !pSong->isTraining() && speed>level.comfort && speed<=level.comfort+MAX_SONG_STEPS*STEP)
				{
					const bool bPlayed = std::any_of(pData->plays.begin(), pData->plays.end(), [&song](const SongHistory::Play& play) {return play.songId==song.first;});
					level.songs.push_back(SongLine{song.first, pSong->getName(), speed, bPlayed});
				}
			}

			// The nearest speeds first, and the songs which are already known before the other ones
			std::sort(level.songs.begin(), level.songs.end(), [](const SongLine& a, const SongLine& b)
			{
				return a.speed!=b.speed ? a.speed<b.speed : a.bPlayed!=b.bPlayed ? a.bPlayed : a.name.compare(b.name, Qt::CaseInsensitive)<0;
			});
			// The same song can be there twice, from two charters: the first one is enough
			std::set<QString> names;
			level.songs.erase(std::remove_if(level.songs.begin(), level.songs.end(), [&names](const SongLine& song) {return !names.insert(song.name.simplified().toCaseFolded()).second;}), level.songs.end());
			if (level.songs.size()>size_t(MAX_SONGS))
			{
				level.songs.resize(size_t(MAX_SONGS));
			}
		}
		report.levels.push_back(level);

		Curve curve;
		curve.technique = technique;
		int knownCount = 0;
		for (const std::pair<QDate, QDate>& period : periods)
		{
			// One month has few notes of each speed: the days before it are read too
			const int comfort = getLevel(plays, technique, std::min(period.first, period.second.addDays(1-TRAILING_DAYS)), period.second, kit).comfort;
			curve.speeds.push_back(comfort>0 ? comfort : -1);
			knownCount += comfort>0;
		}
		if (knownCount>=2)
		{
			report.curves.push_back(curve);
		}
	}
	return report;
}
