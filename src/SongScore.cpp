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

#include "SongScore.h"

#include <algorithm>
#include <cmath>
#include <functional>
#include <numeric>

namespace
{
	const double TEMPO_CHANGE = 0.05;		// The songs played without a click are never exactly regular
	const double TEMPO_JUMP = 0.15;			// Even for only one bar
	const int TEMPO_BARS = 4;				// To know the tempo of a part
	const int MAX_PERIOD = 64;				// Bars
	const int MAX_ENDING = 8;
	const size_t MAX_ENDINGS = 3;
	const double REPEAT_COST = 1;			// In bars: a repeat must be useful
	const double ENDING_COST = 0.5;
	const double SEGNO_COST = 6;			// It is harder to read than a repeat
	const int MIN_SEGNO = 8;				// Bars

	bool isCompound(const SongPassage::WrittenBar& bar) {return bar.beatUnit==8 && bar.beatCount%3==0 && bar.beatCount>3;}
	QString quote(QString text) {return "\""+text.replace('\\', "\\\\").replace('"', "\\\"")+"\"";}
}

SongScore::SongScore(const SongChart& chart, const SongChart::Track& track, int barCount):
	_bExact(true),
	_segno(-1),
	_return(-1)
{
	const SongPassage passage(chart, track, 0, barCount-1);
	_bExact = passage.isExact();
	_times = passage.getTimes();
	for (const SongPassage::WrittenBar& written : passage.getWrittenBars())
	{
		_bars.push_back({written, 0, QString(), 0});
	}
	readTempos(chart);
	for (const SongChart::Section& section : chart.getSections())
	{
		// The nearest beginning of a bar
		const double place = chart.getMeasure(section.time);
		const auto it = std::find_if(_bars.begin(), _bars.end(), [place](const Bar& bar) {return place<(bar.written.first+bar.written.last)/2;});
		if (it!=_bars.end())
		{
			it->section = section.name.simplified(); // The last one if there are several ones
		}
	}

	std::map<QString, int> keys;
	for (Bar& rBar : _bars)
	{
		const QString text = QString("%1/%2 %3 %4 | %5").arg(rBar.written.beatCount).arg(rBar.written.beatUnit).arg(rBar.tempo).arg(SongPassage::removeMarks(rBar.written.hands), rBar.written.feet); // The accent of a crash depends on the bars around it
		rBar.key = keys.insert({text, int(keys.size())}).first->second;
	}
	findRepeats();
}

std::vector<SongPassage::Exercise> SongScore::createExercises(const SongReport& report, QString* pError)
{
	SongChart chart;
	SongChart::Track track;
	if (!SongPassage::readSong(report, chart, track, pError))
	{
		return {};
	}
	const SongScore score(chart, track, SongPassage::getSongBarCount(chart, track));
	SongResult written = report.result;
	written.instrument = track.bElite ? int(SongResult::ELITE_DRUMS) : written.instrument; // The score has the drums of this track, whatever the pads of the player
	const QString mode = written.getModeText().section(',', 0, 0); // Not the speed
	QStringList texts;
	if (!report.info.album.isEmpty())
	{
		const QString album = report.info.album.simplified();
		texts << album+(album.endsWith('.') || album.endsWith('?') || album.endsWith('!') ? "" : ".");
	}
	const QString& charter = report.info.getCharter(track.bElite);
	if (!charter.isEmpty())
	{
		texts << tr("Charter: %1.").arg(charter);
	}
	texts << (mode.isEmpty() ? QString() : mode+".");
	texts.removeAll(QString());
	if (score.hasRepeatsInReturn())
	{
		texts << tr("After the D.S., the repeats are played again.");
	}
	if (!score.isExact())
	{
		texts << tr("The rhythm of the song is irregular in some bars: their notes are written on the nearest usual division of the beat.");
	}
	const QString title = report.result.song.simplified();
	return {{mode.isEmpty() ? tr("Full score") : tr("Full score (%1)").arg(mode), score.getText(title, texts.join(' '), SongPassage::getSongId(report)), score.getTempo(), 1}};
}

bool SongScore::hasRepeatsInReturn() const
{
	return std::any_of(_blocks[1].begin(), _blocks[1].end(), [this](const Block& block) {return block.count>1 && !isRest(block);});
}

std::vector<int> SongScore::Block::getAllPasses() const
{
	std::vector<int> passes(count);
	std::iota(passes.begin(), passes.end(), 0);
	return passes;
}

/// Only one bar of rest, or several ones written together
bool SongScore::isRest(const Block& block) const
{
	return block.length==1 && !block.ending && _bars[block.first].written.bEmpty;
}

/// Without the last rests
int SongScore::getPlayedCount() const
{
	return int(_bars.rend()-std::find_if(_bars.rbegin(), _bars.rend(), [](const Bar& bar) {return !bar.written.bEmpty;}));
}

/// A new tempo is only written when it is really another one
void SongScore::readTempos(const SongChart& chart)
{
	const int playedCount = getPlayedCount();
	const auto getTempo = [&](int first, int last)
	{
		const quint32 start = _bars[first].written.start;
		const quint32 end = _bars[last].written.end;
		const double seconds = chart.toTime(end)-chart.toTime(start);
		return seconds>0 ? 60.*(end-start)/chart.getResolution()/seconds : 120.;
	};
	std::vector<int> tempos;
	for (int i=0; i<getBarCount(); ++i)
	{
		const int count = i<playedCount ? playedCount : getBarCount(); // The last rests don't change the tempo of what is played, and only one long rest is easier to read
		const double tempo = getTempo(i, i);
		const auto isOther = [&](double other, double limit) {return std::abs(other/tempos.back()-1)>limit;};
		const bool bChange = tempos.empty() || isOther(tempo, TEMPO_JUMP) || (i<playedCount && isOther(tempo, TEMPO_CHANGE) && (i+1==count || isOther(getTempo(i+1, i+1), TEMPO_CHANGE)));
		if (bChange)
		{
			// The bars with the same tempo as this one
			int last = i;
			while (last+1<count && last+1<i+TEMPO_BARS && std::abs(getTempo(last+1, last+1)/tempo-1)<=TEMPO_CHANGE) {++last;}
			const int newTempo = std::max(1, int(std::lround(getTempo(i, last))));
			const auto it = std::find_if(tempos.begin(), tempos.end(), [newTempo](int other) {return std::abs(double(newTempo)/other-1)<=TEMPO_CHANGE/2;});
			const int value = it!=tempos.end() ? *it : newTempo; // Back to the tempo of a part before
			tempos.push_back(value);
		}
		_bars[i].tempo = tempos.back();
	}
}

int SongScore::getTempo() const
{
	const auto it = std::find_if(_bars.begin(), _bars.end(), [](const Bar& bar) {return !bar.written.bEmpty;});
	return it!=_bars.end() ? it->tempo : 120;
}

/// The parts must begin at the same places in each pass, or a part only begins with the first pass
bool SongScore::hasSameSections(int first, int length, int period, int count) const
{
	bool bInside = false;
	for (int pass=1; pass<count; ++pass)
	{
		bInside = bInside || !_bars[first+pass*period].section.isEmpty();
	}
	for (int i=bInside ? 0 : 1; i<length; ++i)
	{
		for (int pass=1; pass<count; ++pass)
		{
			if (_bars[first+i].section.isEmpty()!=_bars[first+pass*period+i].section.isEmpty())
			{
				return false;
			}
		}
	}
	return true;
}

/// From the last bar to the first one: the cheapest way to write the rest is already known
const SongScore::Plan& SongScore::getPlan(int end)
{
	const auto it = _plans.find(end);
	if (it!=_plans.end())
	{
		return it->second;
	}
	Plan plan;
	plan.costs.assign(size_t(end)+1, 0);
	plan.blocks.assign(size_t(end)+1, Block{0, 1, 1, 0, {}});
	for (int i=end-1; i>=0; --i)
	{
		double best = 1+plan.costs[i+1];
		Block bestBlock = {i, 1, 1, 0, {}};
		const auto compare = [&](const Block& block, double cost)
		{
			const double total = cost+plan.costs[i+block.getPlayedCount()];
			if (total<best-1e-6)
			{
				best = total;
				bestBlock = block;
			}
		};

		// Only one long rest
		int empty = 0;
		while (i+empty<end && _bars[i+empty].written.bEmpty && _bars[i+empty].key==_bars[i].key && (!empty || _bars[i+empty].section.isEmpty())) {++empty;}
		if (empty>1)
		{
			compare(Block{i, 1, empty, 0, {}}, 1);
		}
		int silent = 0;
		while (i+silent<end && _bars[i+silent].written.bEmpty) {++silent;}

		for (int period=1; period<=MAX_PERIOD && i+2*period<=end; ++period)
		{
			if (silent>=period)
			{
				continue; // No repeat of rests: the names of the parts stay at their places
			}
			int common = period;
			for (int count=2; i+count*period<=end; ++count)
			{
				common = std::min(common, _same[i][i+(count-1)*period]);
				if (common<1 || !hasSameSections(i, period, period, count))
				{
					break;
				}
				if (common==period)
				{
					compare(Block{i, period, count, 0, {}}, period+REPEAT_COST);
					continue;
				}

				// The end of the repeated part is not always the same one
				Block block = {i, common, count, period-common, {}};
				if (block.ending>MAX_ENDING || block.ending>=common)
				{
					break;
				}
				for (int pass=0; pass<count; ++pass)
				{
					const int start = i+pass*period+common;
					const auto itEnding = std::find_if(block.endings.begin(), block.endings.end(), [&](const std::vector<int>& passes) {return _same[i+passes[0]*period+common][start]>=block.ending;});
					if (itEnding!=block.endings.end())
					{
						itEnding->push_back(pass);
					}
					else
					{
						block.endings.push_back({pass});
					}
				}
				if (block.endings.size()<=MAX_ENDINGS)
				{
					compare(block, block.getWrittenCount()+REPEAT_COST+ENDING_COST*block.endings.size());
				}
			}
		}
		plan.costs[i] = best;
		plan.blocks[i] = bestBlock;
	}
	return _plans.insert({end, plan}).first->second;
}

double SongScore::getCost(int begin, int end) {return getPlan(end).costs[begin];}

SongScore::Blocks SongScore::getBlocks(int begin, int end)
{
	Blocks blocks;
	const Plan& plan = getPlan(end);
	for (int i=begin; i<end; i+=blocks.back().getPlayedCount())
	{
		blocks.push_back(plan.blocks[i]);
	}
	return blocks;
}

/// A repeat with endings, or played two times, just before a jump of the D.S.: hard to read, and LilyPond takes the coda for an ending of this repeat
bool SongScore::isReadable(int begin, int end)
{
	const Block last = getBlocks(begin, end).back();
	return !last.ending && (last.count!=2 || isRest(last));
}

void SongScore::findRepeats()
{
	const int barCount = getBarCount();
	_same.assign(size_t(barCount)+1, std::vector<int>(size_t(barCount)+1, 0));
	for (int i=barCount-1; i>=0; --i)
	{
		for (int j=barCount-1; j>=0; --j)
		{
			_same[i][j] = _bars[i].key==_bars[j].key ? _same[i+1][j+1]+1 : 0;
		}
	}

	const int count = getPlayedCount(); // The last rests never change how the other bars are written
	double best = getCost(0, count);
	int bestLength = 0;
	for (int segno=0; segno<count; ++segno)
	{
		if (_bars[segno].section.isEmpty())
		{
			continue;
		}
		for (int second=segno+MIN_SEGNO+1; second<count; ++second)
		{
			if (_bars[second].section.isEmpty())
			{
				continue;
			}
			const int longest = std::min({_same[segno][second], second-segno-1, count-second-1}); // Something is played before the return, and after it
			for (int length=longest; length>=MIN_SEGNO; --length)
			{
				const bool bSection = !_bars[segno+length].section.isEmpty() || !_bars[second+length].section.isEmpty(); // Or as long as possible
				if ((length<longest && !bSection) || !hasSameSections(segno, length, second-segno, 2))
				{
					continue;
				}
				const double cost = SEGNO_COST+getCost(0, segno)+getCost(segno, segno+length)+getCost(segno+length, second)+getCost(second+length, count);
				if (cost<best-1e-6 && isReadable(segno, segno+length) && isReadable(segno+length, second))
				{
					best = cost;
					_segno = segno;
					_return = second;
					bestLength = length;
				}
			}
		}
	}
	if (_segno<0)
	{
		_blocks[0] = getBlocks(0, count);
	}
	else
	{
		_blocks[0] = getBlocks(0, _segno);
		_blocks[1] = getBlocks(_segno, _segno+bestLength);
		_blocks[2] = getBlocks(_segno+bestLength, _return);
		_blocks[3] = getBlocks(_return+bestLength, count);
	}
	const Blocks& rests = getBlocks(count, barCount);
	Blocks& rLast = _blocks[_segno<0 ? 0 : 3];
	rLast.insert(rLast.end(), rests.begin(), rests.end());
}

int SongScore::getWrittenCount() const
{
	int count = 0;
	for (const Blocks& blocks : _blocks)
	{
		for (const Block& block : blocks) {count += block.getWrittenCount();}
	}
	return count;
}

/// "Verse 1", or "1. Verse 1  2. Verse 2" if these bars are played several times
QString SongScore::getSection(int first, int period, const std::vector<int>& passes) const
{
	QStringList names;
	for (int pass : passes)
	{
		names << _bars[first+pass*period].section;
	}
	if (names.count(names[0])==names.size() || names.count(QString())==names.size()-1)
	{
		return names[0];
	}
	for (int i=0; i<names.size(); ++i)
	{
		names[i] = QString("%1. %2").arg(passes[i]+1).arg(names[i]);
	}
	return names.join("  ");
}

QString SongScore::getText(const QString& title, const QString& instructions, const QString& songId) const
{
	QString hands;
	QString feet;
	const Bar* pDrawn = nullptr;	// The bar before, on the paper
	std::vector<const Bar*> played;	// And the ones for the musician: there are several ones where a repeat begins
	bool bBegin = true;				// Nothing but rests: no line break
	const auto addBar = [&](int index, const QString& section, int restCount)
	{
		const Bar& bar = _bars[index];
		const auto isNew = [&](const std::function<bool(const Bar&, const Bar&)>& isOther) {return !pDrawn || isOther(*pDrawn, bar) || std::any_of(played.begin(), played.end(), [&](const Bar* pBar) {return isOther(*pBar, bar);});};
		if (!section.isEmpty())
		{
			hands += QString(bBegin ? "" : "\\break ")+"\\textMark \\markup \\bold "+quote(section)+"\n    ";
		}
		bBegin = bBegin && bar.written.bEmpty;
		if (isNew([](const Bar& a, const Bar& b) {return a.written.beatCount!=b.written.beatCount || a.written.beatUnit!=b.written.beatUnit;}))
		{
			hands += QString("\\time %1/%2 ").arg(bar.written.beatCount).arg(bar.written.beatUnit);
		}
		if (isNew([](const Bar& a, const Bar& b) {return a.tempo!=b.tempo;}))
		{
			hands += isCompound(bar.written) ? QString("\\tempo 4. = %1 ").arg(std::lround(bar.tempo/1.5)) : QString("\\tempo 4 = %1 ").arg(bar.tempo);
		}
		const QString rest = QString("%1*%2 ").arg(bar.written.beatUnit).arg(bar.written.beatCount*std::max(1, restCount));
		hands += (restCount || bar.written.bEmpty ? "\\oneVoice R"+rest+"\\voiceOne " : bar.written.hands)+"|\n    ";
		feet += (restCount || bar.written.bEmpty ? "s"+rest : bar.written.feet)+"|\n    ";
		pDrawn = &bar;
		played = {&bar};
	};
	const auto addBlock = [&](const Block& block, int otherPass) // The passes of a D.S. are the ones of the parts of the song
	{
		const int period = block.length+block.ending;
		const auto getName = [&](int bar, const std::vector<int>& passes)
		{
			if (_bars[bar].section.isEmpty())
			{
				return QString();
			}
			const QString& name = getSection(bar, period, passes);
			const QString& other = otherPass ? getSection(bar+otherPass, period, passes) : name;
			return name==other ? name : name+" / "+other;
		};
		if (block.count==1 || isRest(block))
		{
			addBar(block.first, getName(block.first, {0}), block.count>1 ? block.count : 0);
			return;
		}

		// The musician comes back to the first bar with the tempo and the time signature of the last one
		const std::vector<int>& allPasses = block.getAllPasses();
		for (int pass : allPasses)
		{
			if (pass+1<block.count)
			{
				played.push_back(&_bars[block.first+(pass+1)*period-1]);
			}
		}
		if (!_bars[block.first].section.isEmpty())
		{
			hands += bBegin ? "" : "\\break ";
			bBegin = true;
		}
		hands += QString("\\repeat volta %1 {\n    ").arg(block.count);
		for (int i=0; i<block.length; ++i)
		{
			addBar(block.first+i, getName(block.first+i, allPasses), 0);
		}
		if (block.ending)
		{
			hands += "\\alternative {\n    ";
			for (const std::vector<int>& passes : block.endings)
			{
				QStringList numbers;
				for (int pass : passes) {numbers << QString::number(pass+1);}
				hands += QString("\\volta %1 {\n    ").arg(numbers.join(','));
				played = {&_bars[block.first+block.length-1]};
				for (int i=0; i<block.ending; ++i)
				{
					const int bar = block.first+block.length+i;
					addBar(bar+passes[0]*period, getName(bar, passes), 0);
				}
				hands += "}\n    ";
			}
			hands += "}\n    ";
			played = {&_bars[block.first+block.getPlayedCount()-1]}; // Not always in the last ending of the paper
		}
		hands += "}\n    ";
		if (block.count>2 && !block.ending)
		{
			hands += QString("\\textEndMark \\markup \\bold \"%1%2\"\n    ").arg(QChar(0xD7)).arg(block.count);
		}
	};
	const auto addBlocks = [&](const Blocks& blocks, int otherPass)
	{
		for (const Block& block : blocks) {addBlock(block, otherPass);}
	};

	addBlocks(_blocks[0], 0);
	if (_segno>=0)
	{
		hands += "\\repeat segno 2 {\n    ";
		played.push_back(&_bars[_return-1]);
		addBlocks(_blocks[1], _return-_segno);
		const std::vector<const Bar*> coda = played;
		hands += "\\alternative {\n    \\volta 1 {\n    ";
		addBlocks(_blocks[2], 0);
		hands += "}\n    \\volta 2 \\volta #'() { \\section }\n    }\n    }\n    ";
		played = coda;
		hands += "\\break \\textMark \\markup { \\musicglyph \"scripts.coda\" \\bold \"Coda\" }\n    ";
		bBegin = true; // Already on another line
		addBlocks(_blocks[3], 0);
	}
	// The tempo written on the first bar is the one of the exercise
	const double songTempo = _bars.empty() ? 0 : isCompound(_bars.front().written) ? 1.5*std::lround(_bars.front().tempo/1.5) : _bars.front().tempo;
	return QString("%% title: %1\n%% instructions: %2\n%5\\version \"2.26.0\"\n\\score {\n  \\new DrumStaff <<\n    \\new DrumVoice \\drummode {\n    \\voiceOne \\numericTimeSignature \\compressEmptyMeasures\n    %3\\bar \"|.\"\n    }\n"
			"    \\new DrumVoice \\drummode {\n    \\voiceTwo\n    %4}\n  >>\n  \\layout { }\n}\n").arg(title, instructions, hands, feet, SongPassage::writeSong(songId, songTempo, _times, _bars.size()));
}
