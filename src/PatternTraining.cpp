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

#include "PatternTraining.h"
#include "SongInfo.h"

#include <QtCore/QCoreApplication>

#include <algorithm>
#include <cmath>

namespace
{
	QString tr(const char* szText) {return QCoreApplication::translate("PatternTraining", szText);}

	const int BEAT = SongPattern::BEAT;
	const int BEATS = 4;				// In a bar
	const double START_TEMPO = 0.6;		// Of the songs
	const int TEMPO_STEP = 5;
	const int MIN_TEMPO = 40;
	const int REPEAT_COUNT = 4;
	const int MAX_SONGS = 3;
	const int MIN_SONG_NOTES = 30;		// To know if a pattern is right in the songs
	const int MIN_SONGS = 2;
	const double MAX_RATIO = 1.3;		// Compared with the other notes
	const double LOST_RATIO = 1.6;

	enum Beat
	{
		SILENCE,
		KICK_BEAT,
		SNARE_BEAT,
		CRASH_BEAT,
		PATTERN
	};

	/// The cymbal of the pattern is also the one of the groove
	int getCymbal(const SongPattern& pattern)
	{
		for (int pad : {SongChart::BLUE_CYMBAL, SongChart::YELLOW_CYMBAL})
		{
			if (pattern.has(pad))
			{
				return pad;
			}
		}
		return SongChart::YELLOW_CYMBAL;
	}

	/// @param note Written in orange, -1 for none
	SongPassage::PatternBar createBar(const std::vector<int>& beats, const SongPattern& pattern, int note)
	{
		SongPassage::PatternBar bar;
		const int cymbal = getCymbal(pattern);
		for (size_t i=0; i<beats.size(); ++i)
		{
			const int start = int(i)*BEAT;
			if (beats[i]==PATTERN)
			{
				for (size_t j=0; j<pattern.getNotes().size(); ++j)
				{
					bar.push_back({start+pattern.getNotes()[j].position, pattern.getNotes()[j].pad, int(j)==note});
				}
			}
			else if (beats[i]!=SILENCE)
			{
				bar.push_back({start, beats[i]==CRASH_BEAT ? int(SongChart::GREEN_CYMBAL) : cymbal, false});
				bar.push_back({start+BEAT/2, cymbal, false});
				bar.push_back({start, beats[i]==SNARE_BEAT ? SongChart::RED : SongChart::KICK, false});
			}
		}
		return bar;
	}

	PatternTraining::Bars createBars(const std::vector<std::vector<int>>& bars, const SongPattern& pattern, int note)
	{
		PatternTraining::Bars result;
		for (const std::vector<int>& beats : bars)
		{
			result.push_back(createBar(beats, pattern, note));
		}
		return result;
	}

	/// @return true if a drum is hit on the last sixteenth note of the beat, or later
	bool endsWithDrum(const SongPattern& pattern)
	{
		const int LAST = BEAT-BEAT/4;
		return std::any_of(pattern.getNotes().begin(), pattern.getNotes().end(), [LAST](const SongPattern::Note& note)
		{
			return note.position>=LAST && (note.pad==SongChart::RED || SongPattern::isTom(note.pad));
		});
	}

	int getSlowTempo(int tempo, double ratio) {return std::min(tempo, std::max(MIN_TEMPO, int(std::lround(ratio*tempo/TEMPO_STEP))*TEMPO_STEP));}

	QString getAdvice(int cause)
	{
		switch (cause)
		{
			case SongAnalysis::SPEED: return tr("You play it right when it is slower: stay relaxed, and only go faster when it is easy.");
			case SongAnalysis::TIMING: return tr("You hit the right pads, but too early or too late: count aloud, and listen to the metronome.");
			case SongAnalysis::TRANSITION: return tr("You often miss it when it begins: think about it one beat before.");
			case SongAnalysis::READING: return tr("You often hit another pad: look at the next notes, not at the one that you play.");
			default: return tr("Slowly at first: each hand and each foot must know its place.");
		}
	}
}

PatternTraining::Bars PatternTraining::createAlone(const SongPattern& pattern, int note)
{
	return createBars({{PATTERN, SILENCE, PATTERN, SILENCE}, {PATTERN, SILENCE, PATTERN, SILENCE}, {PATTERN, PATTERN, SILENCE, SILENCE}, {PATTERN, PATTERN, PATTERN, SILENCE}}, pattern, note);
}

PatternTraining::Bars PatternTraining::createGroove(const SongPattern& pattern)
{
	const int P = PATTERN;
	const int K = KICK_BEAT;
	const int S = SNARE_BEAT;
	const int C = CRASH_BEAT;
	if (pattern.isFill())
	{
		return createBars({{C, S, K, S}, {K, S, K, P}, {C, S, P, P}, {P, P, P, P}}, pattern, -1);
	}
	if (endsWithDrum(pattern))
	{
		// As in the songs, this drum leads to the kick of the next beat. Before a snare under the cymbal, the same hand would hit twice in a row
		return createBars({{K, S, K, S}, {K, S, K, P}, {K, P, K, S}, {K, P, K, P}}, pattern, -1);
	}
	return createBars({{K, S, K, S}, {K, S, P, S}, {P, S, P, S}, {P, S, P, P}}, pattern, -1);
}

/**
 * The pads move, not the rhythm: the eyes must find them.
 */
PatternTraining::Bars PatternTraining::createReading(const SongPattern& pattern)
{
	std::vector<int> pads;
	for (int pad : {SongChart::RED, SongChart::YELLOW, SongChart::BLUE, SongChart::GREEN})
	{
		if (pattern.has(pad))
		{
			pads.push_back(pad);
		}
	}
	if (!pattern.isFill() || pads.empty())
	{
		return Bars();
	}
	for (int pad : {SongChart::RED, SongChart::YELLOW, SongChart::BLUE, SongChart::GREEN}) // At least three
	{
		if (pads.size()<3 && std::find(pads.begin(), pads.end(), pad)==pads.end())
		{
			pads.push_back(pad);
		}
	}
	const int count = int(pads.size());
	Bars bars;
	const int BAR_COUNT = 4;
	for (int i=0; i<BAR_COUNT*BEATS; ++i)
	{
		if (i%BEATS==0)
		{
			bars.push_back(SongPassage::PatternBar());
		}
		const int start = i%BEATS*BEAT;
		if (i%8==0)
		{
			bars.back().push_back({start, SongChart::KICK, false});
			bars.back().push_back({start, SongChart::GREEN_CYMBAL, false});
			continue; // To breathe
		}
		// Other pads in the same places: the order turns, and changes its direction
		const int shift = i%count;
		const bool bReversed = (i/count)%2==1;
		for (const SongPattern::Note& note : pattern.getNotes())
		{
			const auto it = std::find(pads.begin(), pads.end(), note.pad);
			int pad = note.pad;
			if (it!=pads.end())
			{
				const int index = int(it-pads.begin());
				pad = pads[size_t(((bReversed ? count-1-index : index)+shift)%count)];
			}
			bars.back().push_back({start+note.position, pad, false});
		}
	}
	return bars;
}

std::vector<SongPassage::Exercise> PatternTraining::createExercises(const SongAnalysis::WeakPattern& pattern, const SongHistory::Data& data, QString* pError)
{
	std::vector<SongPassage::Exercise> exercises;
	if (pattern.pattern.isEmpty())
	{
		if (pError)
		{
			*pError = tr("This pattern is not known.");
		}
		return exercises;
	}
	const QString name = pattern.getName();
	const int tempo = std::max(MIN_TEMPO, int(std::lround(pattern.tempo)));
	const auto add = [&](const SongPassage& passage, const QString& title, const QString& instructions, int startTempo, int goalTempo)
	{
		exercises.push_back({QString("%1. %2").arg(exercises.size()+1).arg(title), passage.getText(QString("%1: %2").arg(name, title.left(1).toLower()+title.mid(1)),
			QString("%1 %2").arg(instructions, tr("Goal: 90 % at %1 bpm.").arg(goalTempo)), startTempo), startTempo, REPEAT_COUNT});
	};
	const double slow = pattern.cause==SongAnalysis::SPEED ? 0.7 : START_TEMPO;
	add(SongPassage(createAlone(pattern.pattern, pattern.note), tempo), tr("Alone"),
		getAdvice(pattern.cause)+" "+tr("Orange: the note that you miss the most. When it is easy, use Play Faster until the tempo of your songs."), getSlowTempo(tempo, slow), tempo);
	if (pattern.cause==SongAnalysis::READING)
	{
		const Bars& bars = createReading(pattern.pattern);
		if (!bars.empty())
		{
			add(SongPassage(bars, tempo), tr("Read the pads"), tr("Always the same rhythm, but the pads change: say their names before you hit them."), getSlowTempo(tempo, 0.5), tempo);
		}
	}
	add(SongPassage(createGroove(pattern.pattern), tempo), tr("In a groove"),
		tr("The pattern comes more and more often. The groove around it must not change: arrive in the pattern and leave it without a stop."), getSlowTempo(tempo, 0.8), tempo);

	// The real bars, at their tempo
	int songCount = 0;
	for (const SongAnalysis::Place& place : pattern.places)
	{
		const SongHistory::Song* pSong = data.find(place.songId);
		SongChart chart;
		if (songCount>=MAX_SONGS || !pSong || pSong->path.isEmpty() || !SongChart::read(pSong->path, chart))
		{
			continue;
		}
		const SongChart::Track& track = chart.getScoreTrack(SongChart::PRO, place.difficulty);
		const int barCount = SongPassage::getBarCount(chart, track);
		if (place.bar<0 || place.bar>=barCount)
		{
			continue;
		}
		const SongPassage passage(chart, track, std::max(0, place.bar-1), std::min(barCount-1, place.bar+2));
		if (!passage.hasNotes(SongPassage::PART_ALL))
		{
			continue;
		}
		++songCount;
		const int songTempo = std::max(1, int(std::lround(passage.getTempo())));
		add(passage, tr("In \"%1\"").arg(pSong->title.simplified()), tr("The bars of the song where you missed it the most, around the bar %1. At the tempo of the song.").arg(place.bar+1), songTempo, songTempo);
	}
	return exercises;
}

QString PatternTraining::getStateText(int state)
{
	const QStringList TEXTS = {tr("To work on"), tr("In progress"), tr("To confirm"), tr("Acquired")};
	return TEXTS.value(state);
}

QString PatternTraining::getStateKey(int state)
{
	const QStringList KEYS = {"to_work_on", "in_progress", "to_confirm", "acquired"};
	return KEYS.value(state);
}

const std::vector<int>& PatternTraining::getReviewDays()
{
	static const std::vector<int> DAYS = {1, 3, 7, 16, 35};
	return DAYS;
}

/**
 * Nothing is written: everything is found again in the attempts. A review counts only on its day or later, and a failure brings the next one closer.
 */
PatternTraining::Progress PatternTraining::getProgress(const SongHistory::Practice& practice, const std::vector<Statistics::Attempt>& attempts, const SongAnalysis::Plays& plays, const QString& kit, const QDate& today)
{
	Progress progress;
	progress.exerciseCount = int(practice.exercises.size());
	std::map<QString, QDate> done; // First day
	std::map<QDate, bool> days; // true if a goal is reached
	int attemptCount = 0;
	for (const Statistics::Attempt& attempt : attempts)
	{
		if (!practice.exercises.contains(attempt.exercise) || attempt.isPractice() || attempt.played.passCount<=0 || (!kit.isEmpty() && attempt.kit!=kit))
		{
			continue;
		}
		++attemptCount;
		const bool bDone = ExerciseReport::getGrade(attempt.goal, attempt.played)==ExerciseReport::DONE;
		bool& rDay = days[attempt.date.date()];
		rDay = rDay || bDone;
		if (bDone)
		{
			const QDate day = attempt.date.date();
			const auto it = done.insert({attempt.exercise, day}).first;
			it->second = std::min(it->second, day);
		}
	}
	progress.doneCount = int(done.size());
	const bool bAllDone = progress.exerciseCount>0 && progress.doneCount>=progress.exerciseCount;

	// The pattern is learned when the last exercise is done: the days before are not reviews
	QDate learned;
	for (const auto& item : done)
	{
		learned = learned.isValid() ? std::max(learned, item.second) : item.second;
	}
	days.erase(days.begin(), bAllDone ? days.lower_bound(learned) : days.end());

	int step = 0;
	for (const auto& day : days)
	{
		const std::vector<int>& reviewDays = getReviewDays();
		if (day.second && (step==0 || day.first>=progress.review))
		{
			progress.review = day.first.addDays(reviewDays[size_t(std::min(step, int(reviewDays.size())-1))]);
			++step;
		}
		else if (!day.second && step>0)
		{
			step = std::max(1, step-1);
			progress.review = day.first.addDays(1);
		}
	}

	progress.songs = SongAnalysis::getRate(plays, practice.family, practice.date.addDays(1).startOfDay());
	const bool bSongs = progress.songs.noteCount>=MIN_SONG_NOTES && progress.songs.songCount>=MIN_SONGS;
	const double ratio = progress.songs.usualRate>0 ? progress.songs.rate/progress.songs.usualRate : progress.songs.rate>0 ? LOST_RATIO : 0;
	if (bAllDone)
	{
		progress.state = !bSongs || ratio>MAX_RATIO ? TO_CONFIRM : ACQUIRED;
		const int DAYS_BEFORE_LOST = 14;
		if (bSongs && ratio>LOST_RATIO && practice.date.daysTo(today)>=DAYS_BEFORE_LOST && progress.review<today)
		{
			progress.state = TO_WORK_ON;
		}
	}
	else
	{
		progress.state = attemptCount>0 ? IN_PROGRESS : TO_WORK_ON;
	}
	return progress;
}
