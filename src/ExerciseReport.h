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
#pragma once

#include "ExercisePlayer.h"

#include <QtCore/QCoreApplication>
#include <QtCore/QString>
#include <QtCore/QStringList>

#include <utility>
#include <vector>

/**
 * What must be played to finish an exercise. It is written in its instructions, for example: "Goal: 90 % at 80 bpm with x 4".
 */
struct ExerciseGoal
{
	ExerciseGoal(): right(90), tempo(0), passCount(1), bWritten(false) {}

	/// @param scoreTempo Used if there is no goal in the instructions, 0: any tempo
	static ExerciseGoal read(const QString& instructions, double scoreTempo);

	QString toText() const;

	int		right;		///< Notes, in %
	double	tempo;
	int		passCount;	///< Times in a row
	bool	bWritten;	///< In the instructions
};

/**
 * Explains the result of an exercise like a teacher: is the goal reached, where are the errors, what is the next step.
 */
class ExerciseReport
{
	Q_DECLARE_TR_FUNCTIONS(ExerciseReport)

public:
	enum Grade
	{
		NOT_PLAYED,	///< Or not until the end
		TO_WORK_ON,
		ALMOST,
		DONE
	};

	static const int MAX_PRACTICE_BARS = 4; ///< See isShortPractice()

	/// Less is TO_WORK_ON, in %
	static const int MIN_ALMOST = 70;

	/// Of the tempo of the goal: where the tempo ladder begins an exercise which was never played, see getLadderStart()
	static const int LADDER_START_PERCENT = 70;

	/// What was played, enough to know the grade
	struct Played
	{
		Played(): count(0), right(0), extraCount(0), restCount(0), tempo(0), passCount(0) {}

		int getPercent() const;
		bool hasTooManyExtras(const ExerciseGoal& goal) const;

		int		count;		///< Notes, and hits on the rests: each one is an error, like a missing note
		int		right;
		int		extraCount;	///< Hits which are not in the score
		int		restCount;	///< The ones on the rests. Not in the statistics
		double	tempo;
		int		passCount;	///< Complete ones, in a row
	};

	/// Measure of the drawing: with the repeats, it can be played several times
	struct Bar
	{
		int		number;	///< For the user, from 1. 0 for an incomplete measure at the beginning
		int		index;	///< In the drawing, from 0
		int		count;
		int		right;
	};

	enum Next
	{
		NEXT_WORK,		///< Some bars
		NEXT_AGAIN,		///< The whole exercise
		NEXT_EXERCISE
	};

	ExerciseReport();
	ExerciseReport(const ExerciseTake& take, const std::vector<ScoreMatcher::Hit>& hits, const ScoreMatcher::Report& report, const ExerciseGoal& goal);

	static Grade getGrade(const ExerciseGoal& goal, const Played& played);
	static QString getGradeKey(Grade grade);	///< For the assistant and the statistics

	/// @return true if the attempt counts for the exercise
	bool isComplete() const {return bHits && !bPractice && played.passCount>0;}

	/// Some bars to repeat, not a long passage chosen by the user
	bool isShortPractice() const {return bPractice && int(bars.size())<=MAX_PRACTICE_BARS;}

	/// @return "Bar 5" or "Bars 5-6", for the bars to work on
	QString getWorkText() const {return getBarsText(firstWorkBar, lastWorkBar);}

	/// @return Same thing for the bars which were played
	QString getPlayedText() const {return bars.empty() ? QString() : getBarsText(bars.front().index, bars.back().index);}

	/// @return First and last measures of the performance where these bars of the drawing are played for the first time
	static std::pair<int, int> findMeasures(const Score& score, int firstBar, int lastBar);

	/**
	 * @param lastBar -1: until the end
	 * @return First and last measures of the performance from this bar of the drawing, with the repeats. -1 if it is not played
	 */
	static std::pair<int, int> findPassage(const Score& score, int firstBar, int lastBar);

	/// @return This tempo, then the next ones until the goal, in the order of the advice
	static std::vector<int> getTempos(double tempo, double goalTempo);

	/// @return Tempo to play now after this result of the whole exercise
	static int getNextTempo(const ExerciseGoal& goal, const Played& played);

	/// @return First tempo of the tempo ladder for an exercise which was never played, a multiple of the step. 0 if the goal has no tempo
	static int getLadderStart(const ExerciseGoal& goal);

	/// @return Tempo to play now if this one is too easy: some steps are skipped until the goal, then there is no limit. 0 if it is not too easy
	static int getFasterTempo(const ExerciseGoal& goal, const Played& played);

	/// @return Measure of the drawing, from 0
	static int getBar(const Score& score, double drawnMoment) {return score.findDrawnMeasure(drawnMoment);}

	/// Same thing for a measure of the performance: a repeat is drawn once
	static int getDrawnBar(const Score& score, int measure);

	/// @return Number written on the score
	static int getBarNumber(const Score& score, int bar) {return bar+(score.getOffset()>0 ? 0 : 1);}

public:
	QString					title;
	ExerciseGoal			goal;
	Played					played;
	Grade					grade;
	bool					bHits;			///< The drum kit has sent something
	bool					bPractice;		///< Only some bars were played
	std::vector<Bar>		bars;			///< Only the ones with some notes
	std::vector<std::pair<int, ScoreMatcher::Stats>> pads;
	QStringList				errors;			///< Number of errors of each type
	QString					verdict;
	QStringList				advice;

	int						firstWorkBar;	///< Index in the drawing, -1 if no bar is worse than the others
	int						lastWorkBar;
	int						workTempo;
	int						againTempo;		///< For the whole exercise, 0: the one of the user
	int						againPassCount;	///< 0: the one of the user
	int						fasterTempo;	///< For the whole exercise if it is too easy, 0 if it is not
	Next					next;			///< Best thing to do now

private:
	QString getBarsText(int firstBar, int lastBar) const;
	void readBars(const ExerciseTake& take, const std::vector<ScoreMatcher::Hit>& hits, const ScoreMatcher::Report& report);
	void findWorkBars();
	void findAdvice(const ScoreMatcher::Report& report);
	void findNext();
};
