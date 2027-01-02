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

#include "SongChart.h"
#include "SongPassage.h"

#include <QtCore/QCoreApplication>
#include <QtCore/QString>
#include <QtCore/QStringList>

#include <map>
#include <vector>

/**
 * All the drums of a song written as a LilyPond score. The bars played again are written once: repeats, with endings if they are not the same ones, and a D.S. al Coda when a long part comes back later.
 * The parts of the song are always visible: a repeat never hides the beginning of one of them.
 */
class SongScore
{
	Q_DECLARE_TR_FUNCTIONS(SongScore)

public:
	/**
	 * The song is read again.
	 * @param pError Why there is no score
	 * @return Only one exercise, empty if there is an error
	 */
	static std::vector<SongPassage::Exercise> createExercises(const SongReport& report, QString* pError=nullptr);

	SongScore(const SongChart& chart, const SongChart::Track& track, int barCount);

	/// @param songId To play the music of the song with the score, see Score::Song. Empty without it
	/// @return Content of a file .ly
	QString getText(const QString& title, const QString& instructions, const QString& songId=QString()) const;

	/// Bars of the song
	int getBarCount() const {return int(_bars.size());}

	/// Bars in the score
	int getWrittenCount() const;

	/// False if some notes are written on the nearest usual division of the beat
	bool isExact() const {return _bExact;}

	/// A D.S. al Coda, with repeats in the part played again
	bool hasRepeatsInReturn() const;

	/// Quarter notes per minute, at the beginning
	int getTempo() const;

private:
	struct Bar
	{
		SongPassage::WrittenBar	written;
		int						tempo;
		QString					section;	///< Name of the part which begins here
		int						key;		///< Same number: same bar
	};

	/// Bars written once
	struct Block
	{
		int							first;
		int							length;		///< Without the endings
		int							count;		///< How many times it is played
		int							ending;		///< Length of each ending, 0 without them
		std::vector<std::vector<int>> endings;	///< Passes of each ending, from 0

		int getWrittenCount() const {return length+ending*int(endings.size());}
		int getPlayedCount() const {return count*(length+ending);}
		std::vector<int> getAllPasses() const;
	};
	typedef std::vector<Block> Blocks;

	/// Best way to write the bars until a given one
	struct Plan
	{
		std::vector<double>	costs;
		std::vector<Block>	blocks;	///< The first one from each bar
	};

	int getPlayedCount() const;
	void readTempos(const SongChart& chart);
	void findRepeats();
	const Plan& getPlan(int end);
	double getCost(int begin, int end);
	Blocks getBlocks(int begin, int end);
	bool isReadable(int begin, int end);
	bool hasSameSections(int first, int length, int period, int count) const;
	bool isRest(const Block& block) const;
	QString getSection(int first, int period, const std::vector<int>& passes) const;

	std::vector<Bar>				_bars;
	std::vector<std::vector<int>>	_same;		///< Count of the same bars from two given ones
	std::map<int, Plan>				_plans;		///< For each end
	bool							_bExact;
	std::vector<double>				_times;		///< See SongPassage::getTimes()

	// The blocks: beginning, part played two times, part before the return, coda. Only the first one without a D.S.
	Blocks							_blocks[4];
	int								_segno;		///< First bar of the part played two times, -1 without a D.S.
	int								_return;	///< The same bar, the second time
};
