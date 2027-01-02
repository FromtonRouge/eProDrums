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

#include "ExerciseReport.h"
#include "Pad.h"

#include <QtCore/QRegularExpression>

#include <algorithm>
#include <cmath>
#include <map>
#include <numeric>

namespace
{
	/// @return Like "Bell: 8 on the bow"
	QString getSoundErrors(const ScoreMatcher::Report& report, int instrument)
	{
		QStringList texts;
		for (const ScoreMatcher::SoundError& error : report.soundErrors)
		{
			if (error.instrument==instrument) {texts << error.getText();}
		}
		return texts.join(", ");
	}

	const int MIN_ERRORS(3);			// To say that some bars are worse than the others
	const double MIN_SHARE(0.4);		// Of the errors, in these bars
	const double MIN_RATIO(1.5);		// More errors than an average bar
	const int MIN_EXTRA_HITS(3);		// Always accepted
	const int MIN_TIMED_NOTES(4);
	const double MIN_AVERAGE(20);		// ms, early or late
	const double MAX_DEVIATION(35);		// ms, not regular
	const int TEMPO_STEP(5);
	const int SLOWER_STEP(10);
	const int MIN_EASY(98);				// %, the user can skip some tempos
	const int EASY_STEP(10);
	const int LAST_STEP(15);			// Directly to the goal
	const double WORK_TEMPO(0.85);		// Of the exercise
	const int MAX_ADVICE(2);
	const double EPSILON(1e-6);

	int limitTempo(double tempo)
	{
		return std::clamp(int(std::round(tempo)), int(ExercisePlayer::MIN_TEMPO), int(ExercisePlayer::MAX_TEMPO));
	}
}

ExerciseGoal ExerciseGoal::read(const QString& instructions, double scoreTempo)
{
	// Only numbers and units: the instructions of an assistant are in the language of the user
	static const QRegularExpression EXPRESSION("(\\d{1,3})\\s*%[^.%\\d]{1,30}(\\d{2,3})\\s*bpm(?:[^.%\\d]{0,20}\\bx\\s*(\\d{1,2}))?", QRegularExpression::CaseInsensitiveOption);
	ExerciseGoal goal;
	goal.tempo = scoreTempo;
	QRegularExpressionMatchIterator it = EXPRESSION.globalMatch(instructions);
	while (it.hasNext()) // The last one: the goal is at the end
	{
		const QRegularExpressionMatch match = it.next();
		goal.right = std::clamp(match.captured(1).toInt(), 1, 100);
		goal.tempo = match.captured(2).toInt();
		goal.passCount = std::max(1, match.captured(3).toInt());
		goal.bWritten = true;
	}
	return goal;
}

QString ExerciseGoal::toText() const
{
	QString text = QString("%1 %").arg(right);
	if (tempo>0)
	{
		text = ExerciseReport::tr("%1 at %2 bpm").arg(text).arg(tempo);
	}
	return passCount>1 ? ExerciseReport::tr("%1, %2 times in a row").arg(text).arg(passCount) : text;
}

int ExerciseReport::Played::getPercent() const
{
	return count>0 ? qRound(100.*right/count) : 0;
}

bool ExerciseReport::Played::hasTooManyExtras(const ExerciseGoal& goal) const
{
	return extraCount>std::max(MIN_EXTRA_HITS, count*(100-goal.right)/100);
}

ExerciseReport::Grade ExerciseReport::getGrade(const ExerciseGoal& goal, const Played& played)
{
	if (played.count==0 || played.passCount==0)
	{
		return NOT_PLAYED;
	}
	const int percent = played.getPercent();
	if (percent<goal.right)
	{
		return percent>=MIN_ALMOST ? ALMOST : TO_WORK_ON;
	}
	return played.tempo>=goal.tempo-0.5 && played.passCount>=goal.passCount && !played.hasTooManyExtras(goal) ? DONE : ALMOST;
}

QString ExerciseReport::getGradeKey(Grade grade)
{
	static const char* const KEYS[] = {"not played", "to work on", "almost", "done"};
	return KEYS[grade];
}

/// @param measure Of the performance
int ExerciseReport::getDrawnBar(const Score& score, int measure)
{
	return ExerciseReport::getBar(score, score.getDrawnMoment(std::max(0., score.getMeasures()[measure].begin)+10*EPSILON));
}

std::pair<int, int> ExerciseReport::findPassage(const Score& score, int firstBar, int lastBar)
{
	const int count = score.getMeasureCount();
	int first = 0;
	while (first<count && getDrawnBar(score, first)!=firstBar) {++first;}
	if (firstBar<0 || first==count)
	{
		return std::make_pair(-1, -1);
	}
	int last = first;
	while (last<count && getDrawnBar(score, last)!=lastBar) {++last;}
	return std::make_pair(first, lastBar<0 ? count-1 : last<count ? last : first);
}

std::pair<int, int> ExerciseReport::findMeasures(const Score& score, int firstBar, int lastBar)
{
	const int count = score.getMeasureCount();
	int first = -1;
	for (int measure=0; measure<count; ++measure)
	{
		if (getDrawnBar(score, measure)!=firstBar)
		{
			continue;
		}
		int last = measure;
		while (last+1<count && getDrawnBar(score, last+1)==firstBar+last+1-measure && firstBar+last+1-measure<=lastBar) {++last;}
		if (firstBar+last-measure==lastBar)
		{
			return std::make_pair(measure, last);
		}
		first = first<0 ? measure : first;
	}
	return std::make_pair(first, first); // A repeat separates them: only the first one
}

ExerciseReport::ExerciseReport():
	grade(NOT_PLAYED),
	bHits(false),
	bPractice(false),
	firstWorkBar(-1),
	lastWorkBar(-1),
	workTempo(0),
	againTempo(0),
	againPassCount(0),
	fasterTempo(0),
	next(NEXT_AGAIN)
{
}

ExerciseReport::ExerciseReport(const ExerciseTake& take, const std::vector<ScoreMatcher::Hit>& hits, const ScoreMatcher::Report& report, const ExerciseGoal& exerciseGoal): ExerciseReport()
{
	title = take.score.title;
	goal = exerciseGoal;
	bHits = !hits.empty();
	bPractice = take.isPractice();
	played.restCount = int(report.restHits.size());
	played.count = report.all.count>0 ? report.all.count+played.restCount : 0;
	played.right = report.all.right;
	played.extraCount = int(report.extraHits.size());
	played.tempo = take.tempo;
	played.passCount = take.getPassCount();
	pads.assign(report.pads.begin(), report.pads.end());
	readBars(take, hits, report);
	grade = bHits ? getGrade(goal, played) : NOT_PLAYED;
	if (bPractice && grade!=NOT_PLAYED) // The tempo is lower on purpose
	{
		grade = played.getPercent()>=goal.right && !played.hasTooManyExtras(goal) ? DONE : played.getPercent()>=MIN_ALMOST ? ALMOST : TO_WORK_ON;
	}

	const auto addError = [this](int count, const QString& text)
	{
		if (count>0)
		{
			errors << text.arg(count);
		}
	};
	addError(report.counts[ScoreMatcher::MISSING], tr("No hit: %1"));
	addError(report.counts[ScoreMatcher::WRONG_HIHAT], tr("Open/closed: %1"));
	for (const ScoreMatcher::SoundError& error : report.soundErrors) {errors << error.getText();}
	addError(report.counts[ScoreMatcher::WRONG_PAD], tr("Other pad: %1"));
	addError(report.counts[ScoreMatcher::REMOVED], tr("Removed by the settings: %1"));
	addError(report.counts[ScoreMatcher::TOO_LOUD], tr("Too loud: %1"));
	addError(report.counts[ScoreMatcher::TOO_SOFT], tr("Not loud enough: %1"));
	addError(played.restCount, tr("On a rest: %1"));
	addError(played.extraCount-played.restCount, tr("Extra hits: %1"));

	const int percent = played.getPercent();
	const bool bSlow = played.tempo<goal.tempo-0.5;
	if (!bHits)
	{
		verdict = tr("eProDrums has received no hit");
	}
	else if (played.passCount==0)
	{
		verdict = tr("Stopped before the end: this attempt does not count");
	}
	else if (percent>=goal.right && played.hasTooManyExtras(goal))
	{
		verdict = tr("The notes are right, but there are too many extra hits");
	}
	else if (grade==DONE)
	{
		verdict = bPractice ? tr("These bars are right") : tr("Done! The goal is reached");
	}
	else if (grade==TO_WORK_ON)
	{
		verdict = tr("To work on: play it more slowly");
	}
	else if (percent<goal.right)
	{
		verdict = bSlow && !bPractice ? tr("Almost! First %1 %, then a little faster").arg(goal.right) : tr("Almost! %1 % more and it is right").arg(goal.right-percent);
	}
	else
	{
		verdict = bSlow ? tr("Good! Now a little faster, up to %1 bpm").arg(goal.tempo) : tr("Good! Now play it %1 times in a row").arg(goal.passCount);
	}

	findWorkBars();
	findAdvice(report);
	findNext();
}

void ExerciseReport::readBars(const ExerciseTake& take, const std::vector<ScoreMatcher::Hit>& hits, const ScoreMatcher::Report& report)
{
	std::map<int, Bar> barsByIndex;
	const auto getReportBar = [&](double drawnMoment) -> Bar&
	{
		const int index = getBar(take.score, drawnMoment);
		return barsByIndex.insert(std::make_pair(index, Bar{getBarNumber(take.score, index), index, 0, 0})).first->second;
	};
	const std::vector<Score::Note>& notes = take.score.getNotes();
	for (size_t i=0; i<report.notes.size() && !notes.empty(); ++i)
	{
		if (report.notes[i].status!=ScoreMatcher::PENDING)
		{
			Bar& rBar = getReportBar(notes[i%notes.size()].drawnMoment);
			++rBar.count;
			rBar.right += report.notes[i].status==ScoreMatcher::RIGHT ? 1 : 0;
		}
	}
	for (int hit : report.restHits) {++getReportBar(take.score.getDrawnMoment(take.getMoment(hits[hit].time-take.begin))).count;}
	for (const auto& bar : barsByIndex) {bars.push_back(bar.second);}
}

/**
 * One or two bars which have much more errors than the others.
 */
void ExerciseReport::findWorkBars()
{
	const int errorCount = played.count-played.right;
	if (isShortPractice())
	{
		if (!bars.empty())
		{
			firstWorkBar = bars.front().index;
			lastWorkBar = bars.back().index;
		}
		return;
	}
	if (errorCount<MIN_ERRORS || bars.size()<3)
	{
		return;
	}
	double bestShare = 0;
	for (size_t size=1; size<=2; ++size)
	{
		for (size_t i=0; i+size<=bars.size(); ++i)
		{
			if (bars[i+size-1].index!=bars[i].index+int(size)-1)
			{
				continue;
			}
			int count = 0;
			for (size_t j=i; j<i+size; ++j) {count += bars[j].count-bars[j].right;}
			const double share = double(count)/errorCount;
			// Two bars only if the second one is as difficult
			if (share>=std::max(MIN_SHARE, MIN_RATIO*size/bars.size()) && share>bestShare*(size==2 ? 1.3 : 1))
			{
				bestShare = share;
				firstWorkBar = bars[i].index;
				lastWorkBar = bars[i+size-1].index;
			}
		}
	}
}

QString ExerciseReport::getBarsText(int firstBar, int lastBar) const
{
	const auto getNumber = [this](int index)
	{
		const auto it = std::find_if(bars.begin(), bars.end(), [index](const Bar& bar) {return bar.index==index;});
		return it==bars.end() ? index+1 : it->number;
	};
	return firstBar==lastBar ? tr("Bar %1").arg(getNumber(firstBar)) : tr("Bars %1-%2").arg(getNumber(firstBar)).arg(getNumber(lastBar));
}

void ExerciseReport::findAdvice(const ScoreMatcher::Report& report)
{
	if (!bHits)
	{
		advice << tr("Is the drum kit connected? Click on Start, then hit a pad: it must be visible in the graph.");
		return;
	}
	const int errorCount = played.count-played.right;

	if (played.right*5<played.count && played.extraCount*2>=played.count)
	{
		advice << tr("Many hits, but nearly none of them on time. Start on the first beat after the count. If you have done it, set the Sound delay of the metronome.");
		return;
	}

	// Another drum kit, or another pad: the other advice would be useless
	for (const std::pair<int, ScoreMatcher::Stats>& pad : pads)
	{
		const int soundCount = std::accumulate(report.soundErrors.begin(), report.soundErrors.end(), 0, [&pad](int count, const ScoreMatcher::SoundError& error) {return count+(error.instrument==pad.first ? error.count : 0);});
		if (soundCount>=MIN_ERRORS && 2*soundCount>=pad.second.count)
		{
			advice << tr("%1: often the right pad, but not at the right place (%2). If you did hit the right place, look at the element and at the zones of its notes in the settings, page Triggers.").arg(Pad::DICT_NAMES[pad.first], getSoundErrors(report, pad.first));
		}
		else if (pad.second.right==0 && pad.second.forceErrors==0 && soundCount==0 && pad.second.count>=MIN_TIMED_NOTES && played.right>0)
		{
			advice << tr("%1: none of the %2 notes is right. Look at this pad in the graph when you hit it.").arg(Pad::DICT_NAMES[pad.first]).arg(pad.second.count);
		}
	}
	if (!isShortPractice() && firstWorkBar>=0)
	{
		int count = 0;
		for (const Bar& bar : bars) {count += bar.index>=firstWorkBar && bar.index<=lastWorkBar ? bar.count-bar.right : 0;}
		advice << tr("%1 of your %2 errors are in %3.").arg(count).arg(errorCount).arg(getWorkText().toLower());
	}

	// Errors which do not come from the user
	if (report.counts[ScoreMatcher::REMOVED]>=MIN_ERRORS)
	{
		advice << tr("eProDrums has removed %1 hits: look at the settings against the double hits, and at the limit of the ghost notes.").arg(report.counts[ScoreMatcher::REMOVED]);
	}
	if (report.counts[ScoreMatcher::WRONG_HIHAT]>=MIN_ERRORS && 2*report.counts[ScoreMatcher::WRONG_HIHAT]>=errorCount)
	{
		advice << tr("The hi-hat is often in the wrong state. If your foot is right, use Find Hi-hat Settings, in the details of the result.");
	}

	if (report.counts[ScoreMatcher::TOO_LOUD]>=MIN_ERRORS)
	{
		advice << tr("%1 ghost notes are too loud: start with the stick a few centimetres above the pad, and let it fall.").arg(report.counts[ScoreMatcher::TOO_LOUD]);
	}
	if (report.counts[ScoreMatcher::TOO_SOFT]>=MIN_ERRORS)
	{
		advice << tr("%1 accents are not loud enough: raise the stick higher for them, and play the other notes softer.").arg(report.counts[ScoreMatcher::TOO_SOFT]);
	}
	if (played.restCount>=MIN_ERRORS)
	{
		advice << tr("%1 hits are on a rest: count aloud, the rests too.").arg(played.restCount);
	}

	// Timing
	const std::pair<int, ScoreMatcher::Stats>* pWorst = nullptr;
	const std::pair<int, ScoreMatcher::Stats>* pIrregular = nullptr;
	int padCount = 0, sameSideCount = 0;
	for (const std::pair<int, ScoreMatcher::Stats>& pad : pads)
	{
		if (pad.second.right<MIN_TIMED_NOTES)
		{
			continue;
		}
		++padCount;
		sameSideCount += std::abs(pad.second.average)>=MIN_AVERAGE && (pad.second.average>0)==(report.all.average>0) ? 1 : 0;
		pWorst = !pWorst || std::abs(pad.second.average)>std::abs(pWorst->second.average) ? &pad : pWorst;
		pIrregular = !pIrregular || pad.second.deviation>pIrregular->second.deviation ? &pad : pIrregular;
	}
	if (padCount>=2 && sameSideCount==padCount)
	{
		advice << (report.all.average>0 ? tr("You are late on all the pads (%1 ms). If it is always the case, set the Sound delay of the metronome.")
				: tr("You are early on all the pads (%1 ms). If it is always the case, set the Sound delay of the metronome.")).arg(std::abs(qRound(report.all.average)));
	}
	else if (pWorst && std::abs(pWorst->second.average)>=MIN_AVERAGE)
	{
		advice << (pWorst->second.average>0 ? tr("%1: %2 ms late. Think of it a little earlier.") : tr("%1: %2 ms early. Wait for the click."))
				.arg(Pad::DICT_NAMES[pWorst->first]).arg(std::abs(qRound(pWorst->second.average)));
	}
	else if (pIrregular && pIrregular->second.deviation>=MAX_DEVIATION)
	{
		advice << tr("%1: the hits are not regular. Count aloud, and play more slowly.").arg(Pad::DICT_NAMES[pIrregular->first]);
	}

	// Pad with the most errors
	const auto itPad = std::max_element(pads.begin(), pads.end(), [](const std::pair<int, ScoreMatcher::Stats>& a, const std::pair<int, ScoreMatcher::Stats>& b)
	{
		return a.second.count-a.second.right<b.second.count-b.second.right;
	});
	if (errorCount>=MIN_ERRORS && itPad!=pads.end() && pads.size()>1 && itPad->second.right>0)
	{
		const int padErrorCount = itPad->second.count-itPad->second.right;
		if (2*padErrorCount>=errorCount)
		{
			advice << tr("%1: %2 of your %3 errors. Play the score once with this pad only.").arg(Pad::DICT_NAMES[itPad->first]).arg(padErrorCount).arg(errorCount);
		}
	}
	advice = advice.mid(0, MAX_ADVICE);
	if (advice.isEmpty())
	{
		advice << (grade==DONE ? tr("Your hits are on time and regular. Go on like this!") : errorCount==0 ? tr("All the notes are right.") : tr("The errors are everywhere in the score: play it again without stopping."));
	}
	for (const DrumSound::Type sound : report.missingSounds)
	{
		if (advice.size()<MAX_ADVICE)
		{
			advice << DrumSound::getMissingText(sound);
		}
	}
	if (advice.size()<MAX_ADVICE && report.bOneCrash)
	{
		advice << DrumSound::getOneCrashText();
	}
	if (advice.size()<MAX_ADVICE && report.saturatedCount>=MIN_ERRORS)
	{
		advice << tr("The accents are not checked: your other hits already have the maximum velocity. Lower the gain of this pad in the drum module.");
	}
}

std::vector<int> ExerciseReport::getTempos(double tempo, double goalTempo)
{
	std::vector<int> tempos(1, limitTempo(tempo));
	const int last = limitTempo(goalTempo);
	while (goalTempo>0 && tempos.back()<last)
	{
		tempos.push_back(std::min(last, tempos.back()+TEMPO_STEP));
	}
	return tempos;
}

int ExerciseReport::getNextTempo(const ExerciseGoal& goal, const Played& played)
{
	const Grade grade = getGrade(goal, played);
	if (grade!=DONE && played.passCount>0 && played.getPercent()>=goal.right)
	{
		return limitTempo(played.tempo<goal.tempo ? std::min(goal.tempo, played.tempo+TEMPO_STEP) : played.tempo);
	}
	return limitTempo(grade==TO_WORK_ON ? played.tempo-SLOWER_STEP : played.tempo);
}

int ExerciseReport::getLadderStart(const ExerciseGoal& goal)
{
	return goal.tempo>0 ? limitTempo(std::min(goal.tempo, std::round(goal.tempo*LADDER_START_PERCENT/100/TEMPO_STEP)*TEMPO_STEP)) : 0;
}

int ExerciseReport::getFasterTempo(const ExerciseGoal& goal, const Played& played)
{
	int tempo = 0;
	if (getGrade(goal, played)==DONE)
	{
		tempo = limitTempo(played.tempo+TEMPO_STEP);
	}
	else if (played.passCount>0 && played.getPercent()>=std::max(MIN_EASY, goal.right) && !played.hasTooManyExtras(goal) && played.tempo<goal.tempo)
	{
		tempo = limitTempo(goal.tempo-played.tempo<=LAST_STEP ? goal.tempo : played.tempo+EASY_STEP);
	}
	return tempo>getNextTempo(goal, played) ? tempo : 0;
}

void ExerciseReport::findNext()
{
	const int percent = played.getPercent();
	const bool bRight = percent>=goal.right;
	if (bPractice && !isShortPractice())
	{
		workTempo = limitTempo(std::round(played.tempo*WORK_TEMPO/TEMPO_STEP)*TEMPO_STEP);
		next = !bRight && firstWorkBar>=0 ? NEXT_WORK : NEXT_AGAIN;
		return;
	}
	if (bPractice)
	{
		workTempo = limitTempo(bRight ? played.tempo+TEMPO_STEP : percent<MIN_ALMOST ? played.tempo-SLOWER_STEP : played.tempo);
		next = bRight && played.tempo>=goal.tempo-0.5 ? NEXT_AGAIN : NEXT_WORK;
		return;
	}

	workTempo = limitTempo(std::round(played.tempo*WORK_TEMPO/TEMPO_STEP)*TEMPO_STEP);
	againTempo = bHits ? getNextTempo(goal, played) : limitTempo(played.tempo);
	fasterTempo = bHits ? getFasterTempo(goal, played) : 0;
	if (!bHits || played.passCount==0)
	{
		next = NEXT_AGAIN;
	}
	else if (grade==DONE)
	{
		next = NEXT_EXERCISE;
	}
	else if (bRight)
	{
		againPassCount = played.passCount<goal.passCount && played.tempo>=goal.tempo-0.5 ? goal.passCount : 0;
		next = NEXT_AGAIN;
	}
	else
	{
		next = firstWorkBar>=0 ? NEXT_WORK : NEXT_AGAIN;
	}
}
