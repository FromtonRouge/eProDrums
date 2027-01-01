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
#include "Score.h"
#include "Pad.h"

#include <QtCore/QCoreApplication>
#include <QtCore/QHash>
#include <QtCore/QRegularExpression>
#include <QtCore/QStringList>

#include <algorithm>
#include <cmath>
#include <set>

namespace
{
	const double EPSILON(1e-6);
	const size_t MAX_SEGMENTS(2000);	// A wrong score must not be played forever
	const size_t MAX_NOTES(20000);

	/// Written in the drawing, used until the next one
	struct Change
	{
		double	moment;
		int		beatCount;
		int		beatUnit;
		double	tempo;
	};

	/// @return Last change before this moment, or the first one
	const Change& findChange(const std::vector<Change>& changes, double moment)
	{
		const auto next = std::find_if(changes.begin(), changes.end(), [moment](const Change& change) {return change.moment>moment+EPSILON;});
		return next==changes.begin() ? *next : *std::prev(next);
	}

	Score::Force getForce(const QStringList& articulations)
	{
		return articulations.contains("ghost") ? Score::FORCE_GHOST : articulations.contains("accent") || articulations.contains("marcato") ? Score::FORCE_ACCENT : Score::FORCE_ANY;
	}

	double getRoll(const QStringList& articulations)
	{
		const QStringList& rolls = articulations.filter(QRegularExpression("^roll="));
		return rolls.isEmpty() ? 0 : rolls[0].mid(5).toDouble();
	}

	/// Other changes at the same moment are ignored
	void addChange(std::vector<Change>& rChanges, const Change& change)
	{
		if (rChanges.empty() || change.moment>rChanges.back().moment+EPSILON)
		{
			rChanges.push_back(change);
		}
	}

	/**
	 * The next change of the time signature can be before the end of the measure.
	 * @param begin In the drawing
	 * @param length Until the next jump
	 * @return false if the metronome can't play it
	 */
	bool createMeasure(const std::vector<Change>& signatures, const std::vector<Change>& tempos, double begin, double length, Score::Measure& rMeasure)
	{
		const Change& signature = findChange(signatures, begin);
		rMeasure.beatCount = signature.beatCount;
		rMeasure.beatUnit = signature.beatUnit;
		rMeasure.length = double(signature.beatCount)/signature.beatUnit;
		rMeasure.tempo = tempos.empty() ? 0 : findChange(tempos, begin).tempo;
		for (const Change& next : signatures)
		{
			const double distance = next.moment-begin;
			if (distance>EPSILON && distance<rMeasure.length-EPSILON && distance<length+EPSILON)
			{
				rMeasure.length = distance;
				while (std::abs(distance*rMeasure.beatUnit-std::round(distance*rMeasure.beatUnit))>EPSILON*rMeasure.beatUnit)
				{
					rMeasure.beatUnit *= 2;
					if (rMeasure.beatUnit>32)
					{
						return false;
					}
				}
				rMeasure.beatCount = int(std::round(distance*rMeasure.beatUnit));
				break;
			}
		}
		return true;
	}

	QString tr(const char* text) {return QCoreApplication::translate("Score", text);}

	int getPadType(const QString& drum)
	{
		static const QHash<QString, int> PADS =
		{
			{"bassdrum", Pad::BASS_DRUM}, {"acousticbassdrum", Pad::BASS_DRUM},
			{"snare", Pad::SNARE}, {"acousticsnare", Pad::SNARE}, {"electricsnare", Pad::SNARE}, {"sidestick", Pad::SNARE},
			{"hihat", Pad::HIHAT}, {"closedhihat", Pad::HIHAT}, {"openhihat", Pad::HIHAT}, {"halfopenhihat", Pad::HIHAT},
			{"pedalhihat", Pad::HIHAT_PEDAL},
			{"hightom", Pad::TOM1}, {"himidtom", Pad::TOM1},
			{"lowmidtom", Pad::TOM2}, {"lowtom", Pad::TOM2},
			{"highfloortom", Pad::TOM3}, {"lowfloortom", Pad::TOM3},
			{"crashcymbal", Pad::RIGHT_CRASH}, {"crashcymbala", Pad::RIGHT_CRASH}, {"crashcymbalb", Pad::RIGHT_CRASH},
			{"splashcymbal", Pad::RIGHT_CRASH}, {"chinesecymbal", Pad::RIGHT_CRASH},
			{"ridecymbal", Pad::RIDE}, {"ridecymbala", Pad::RIDE}, {"ridecymbalb", Pad::RIDE}, {"ridebell", Pad::RIDE}
		};
		return PADS.value(drum, Pad::UNKNOWN);
	}

	DrumSound::Type getSound(const QString& drum, const QStringList& articulations)
	{
		static const QHash<QString, DrumSound::Type> SOUNDS =
		{
			{"sidestick", DrumSound::CROSS_STICK}, {"ridebell", DrumSound::BELL}, {"splashcymbal", DrumSound::SPLASH}, {"chinesecymbal", DrumSound::CHINA}
		};
		return articulations.contains("rimshot") ? DrumSound::RIMSHOT : SOUNDS.value(drum, DrumSound::NORMAL);
	}

	Score::HiHat getHiHat(const QString& drum, const QStringList& articulations)
	{
		if (drum=="closedhihat" || articulations.contains("stopped"))
		{
			return Score::HIHAT_CLOSED;
		}
		if (drum=="halfopenhihat" || articulations.contains("halfopen"))
		{
			return Score::HIHAT_HALF_OPEN;
		}
		return drum=="openhihat" || articulations.contains("open") ? Score::HIHAT_OPEN : Score::HIHAT_ANY;
	}

	/**
	 * A list which is only data: #'((0 . 1) (2 . 3))
	 * @return 0 if it is something else
	 */
	int getListLength(const QString& text, int begin)
	{
		static const QRegularExpression DATA("\\G(?:[A-Za-z0-9.\\s-]|#[tf]\\b|\"\")");
		if (text.mid(begin, 3)!="#'(")
		{
			return 0;
		}
		int depth = 0;
		for (int i=begin+2; i<text.size();)
		{
			if (text[i]=='(' || text[i]==')')
			{
				depth += text[i]=='(' ? 1 : -1;
				++i;
				if (depth==0)
				{
					return i-begin;
				}
				continue;
			}
			const QRegularExpressionMatch match = DATA.match(text, i);
			if (!match.hasMatch())
			{
				return 0;
			}
			i += int(match.capturedLength());
		}
		return 0;
	}

	/// An object drawn in several parts has the same id everywhere
	/// LilyPond writes rgba(94.1%, 47.1%, 0%, 100%): Qt does not know it, and the notes would be black
	QByteArray convertColors(const QByteArray& svg)
	{
		static const QRegularExpression COLOR("\"rgba\\(\\s*([\\d.]+)%\\s*,\\s*([\\d.]+)%\\s*,\\s*([\\d.]+)%\\s*,[^)\"]*\\)\"");
		if (!svg.contains("\"rgba("))
		{
			return svg;
		}
		const QString text = QString::fromUtf8(svg);
		QString result;
		qsizetype position = 0;
		for (const QRegularExpressionMatch& match : COLOR.globalMatch(text))
		{
			result += text.mid(position, match.capturedStart()-position)+'"';
			result += '#';
			for (int i=1; i<=3; ++i)
			{
				result += QString("%1").arg(std::min(255, int(std::lround(match.captured(i).toDouble()*2.55))), 2, 16, QChar('0'));
			}
			result += '"';
			position = match.capturedEnd();
		}
		return (result+text.mid(position)).toUtf8();
	}

	QByteArray makeUniqueIds(const QByteArray& svg)
	{
		static const QByteArray BEGIN(" id=\"");
		QByteArray result;
		result.reserve(svg.size()+svg.size()/50);
		QHash<QByteArray, int> counts;
		int position = 0;
		while (true)
		{
			const int begin = int(svg.indexOf(BEGIN, position));
			const int end = begin<0 ? -1 : int(svg.indexOf('"', begin+BEGIN.size()));
			if (end<0)
			{
				break;
			}
			const int count = ++counts[svg.mid(begin+BEGIN.size(), end-begin-BEGIN.size())];
			result += svg.mid(position, end-position);
			if (count>1)
			{
				result += '_'+QByteArray::number(count);
			}
			position = end;
		}
		return result+svg.mid(position);
	}
}

QString Score::load(const QByteArray& svg, const QByteArray& text)
{
	struct Written
	{
		double		moment;
		double		shift;
		int			index;
		bool		bGrace;
		QString		drum;
		QStringList	articulations;
	};
	struct Music
	{
		double				length = 0;
		std::vector<Written> notes;
	};
	struct Drawing
	{
		std::vector<DrawnNote>	notes;
		std::vector<Repeat>		repeats;
		std::vector<Change>		signatures;
		std::vector<Change>		tempos;
		double					pickup = 0;
	};

	std::vector<Music> musics;
	std::vector<Drawing> drawings;
	for (const QString& line : QString::fromUtf8(text).split('\n'))
	{
		const QStringList words = line.split(' ', Qt::SkipEmptyParts);
		const QString& type = words.value(0);
		if (type=="music")
		{
			musics.push_back(Music());
		}
		else if (type=="score")
		{
			drawings.push_back(Drawing());
		}
		else if (type=="written" && words.size()>=6 && !musics.empty())
		{
			musics.back().notes.push_back(Written{words[1].toDouble(), words[3].toDouble(), words[2].toInt(), words[4]=="1", words[5], words.mid(6)});
		}
		else if (type=="length" && !musics.empty())
		{
			musics.back().length = words.value(1).toDouble();
		}
		else if (drawings.empty())
		{
			continue;
		}
		else if (type=="note")
		{
			drawings.back().notes.push_back(DrawnNote{words.value(1).toInt(), words.value(2).toDouble()});
		}
		else if (type=="signature")
		{
			addChange(drawings.back().signatures, Change{words.value(1).toDouble(), words.value(2).toInt(), words.value(3).toInt(), 0});
		}
		else if (type=="tempo")
		{
			addChange(drawings.back().tempos, Change{words.value(1).toDouble(), 0, 0, words.value(2).toDouble()});
		}
		else if (type=="pickup")
		{
			drawings.back().pickup = words.value(1).toDouble();
		}
		else if (type=="repeat")
		{
			static const QStringList NAMES = {"start", "end", "alternative", "segno", "coda", "fine", "dal-segno"};
			const int repeatType = int(NAMES.indexOf(words.value(2)));
			if (repeatType>=0)
			{
				Repeat repeat = {words[1].toDouble(), Repeat::Type(repeatType), words.value(3).toInt(), {}};
				for (int i=4; i<words.size(); ++i) {repeat.passes.push_back(words[i].toInt());}
				drawings.back().repeats.push_back(repeat);
			}
		}
	}

	// A legend is also a score: only the longest one is played
	const auto music = std::max_element(musics.begin(), musics.end(), [](const Music& a, const Music& b) {return a.notes.size()<b.notes.size();});
	if (music==musics.end() || music->notes.empty())
	{
		return tr("There is no note in this score.");
	}
	std::set<int> indexes;
	for (const Written& written : music->notes) {indexes.insert(written.index);}
	const auto drawing = std::find_if(drawings.begin(), drawings.end(), [&indexes](const Drawing& d) {return !d.notes.empty() && indexes.count(d.notes.front().index)>0;});
	if (drawing==drawings.end())
	{
		return tr("The notes of this score are not drawn.");
	}

	std::vector<Change> signatures = drawing->signatures;
	if (signatures.empty())
	{
		signatures.push_back(Change{0, 4, 4, 0});
	}
	for (const Change& signature : signatures)
	{
		if (signature.beatCount<1 || signature.beatCount>32 || signature.beatUnit<1 || signature.beatUnit>32)
		{
			return tr("This time signature is not supported: %1/%2.").arg(signature.beatCount).arg(signature.beatUnit);
		}
	}
	std::vector<Change> tempos = drawing->tempos;
	tempos.erase(std::remove_if(tempos.begin(), tempos.end(), [](const Change& change) {return change.tempo<=0;}), tempos.end());

	// Measures of the drawing, then the ones of the performance: a repeat can begin in the middle of a measure
	const double firstLength = double(signatures.front().beatCount)/signatures.front().beatUnit;
	const double offset = drawing->pickup>0 && drawing->pickup<firstLength ? firstLength-drawing->pickup : 0;
	std::vector<Round> rounds;
	const std::vector<Segment> segments = computeSegments(removeCopies(drawing->repeats), music->length, rounds);
	const auto createMeasures = [&](const std::vector<Segment>& parts, std::vector<Measure>& rMeasures)
	{
		double length = 0;
		for (const Segment& part : parts) {length += part.end-part.begin;}
		size_t index = 0;
		double partBegin = 0;
		double begin = -offset;
		do
		{
			Measure measure = {begin, firstLength, signatures.front().beatCount, signatures.front().beatUnit, tempos.empty() ? 0 : tempos.front().tempo};
			if (begin>-EPSILON)
			{
				while (index+1<parts.size() && begin>=partBegin+parts[index].end-parts[index].begin-EPSILON)
				{
					partBegin += parts[index].end-parts[index].begin;
					++index;
				}
				const double drawnMoment = parts[index].begin+begin-partBegin;
				if (!createMeasure(signatures, tempos, drawnMoment, parts[index].end-drawnMoment, measure))
				{
					return false;
				}
				measure.begin = begin;
			}
			rMeasures.push_back(measure);
			begin += measure.length;
		}
		while (begin<length-EPSILON && rMeasures.size()<MAX_NOTES);
		return true;
	};
	std::vector<Measure> measures, drawnMeasures;
	if (!createMeasures({Segment{0, music->length}}, drawnMeasures) || !createMeasures(segments, measures))
	{
		return tr("A measure is not complete before a new time signature: the metronome can't follow it.");
	}

	_svg = convertColors(makeUniqueIds(svg));
	_text = text;
	_measures = measures;
	_drawnMeasures = drawnMeasures;
	_drawnNotes = drawing->notes;
	_segments = segments;
	_rounds = rounds;

	std::set<int> drawnIndexes;
	for (const DrawnNote& note : _drawnNotes) {drawnIndexes.insert(note.index);}

	_notes.clear();
	_length = 0;
	std::vector<Written> notes = music->notes;
	std::stable_sort(notes.begin(), notes.end(), [](const Written& a, const Written& b) {return a.moment<b.moment;});
	for (const Segment& segment : _segments)
	{
		for (const Written& written : notes)
		{
			if (written.moment>=segment.begin-EPSILON && written.moment<segment.end-EPSILON
				&& drawnIndexes.count(written.index)>0 // LilyPond has other notes in the ornaments, they are not drawn
				&& _notes.size()<MAX_NOTES)
			{
				const int padType = getPadType(written.drum);
				_notes.push_back(Note{_length+written.moment-segment.begin, written.moment, written.index, padType,
						padType==Pad::HIHAT ? getHiHat(written.drum, written.articulations) : HIHAT_ANY, written.bGrace, written.articulations.contains("second-hit"),
						getForce(written.articulations), getRoll(written.articulations), getSound(written.drum, written.articulations), written.articulations.contains("strong")});
			}
		}
		_length += segment.end-segment.begin;
	}
	if (std::none_of(_notes.begin(), _notes.end(), [](const Note& note) {return note.padType!=Pad::UNKNOWN;}))
	{
		return tr("There is no drum note in this score.");
	}
	return QString();
}

/**
 * The same repeats are written in the voice of the hands and in the one of the feet: LilyPond tells them once for each voice.
 */
std::vector<Score::Repeat> Score::removeCopies(const std::vector<Repeat>& repeats)
{
	const auto isSame = [](const Repeat& a, const Repeat& b) {return a.type==b.type && a.value==b.value && a.passes==b.passes && std::abs(a.moment-b.moment)<EPSILON;};
	size_t copyCount = 0;
	for (const Repeat& repeat : repeats)
	{
		const size_t count = size_t(std::count_if(repeats.begin(), repeats.end(), [&](const Repeat& other) {return isSame(repeat, other);}));
		copyCount = copyCount==0 ? count : std::min(copyCount, count);
	}
	std::vector<Repeat> result;
	for (size_t i=0; i<repeats.size(); ++i)
	{
		const size_t before = size_t(std::count_if(repeats.begin(), repeats.begin()+i, [&](const Repeat& other) {return isSame(repeats[i], other);}));
		if (before%copyCount==0)
		{
			result.push_back(repeats[i]);
		}
	}
	return result;
}

/**
 * Same jumps as a musician: repeats, endings, D.S., coda and fine.
 */
std::vector<Score::Segment> Score::computeSegments(const std::vector<Repeat>& repeats, double length, std::vector<Round>& rRounds)
{
	struct Frame
	{
		double	start;
		int		count;
		int		pass;
		int		repeat;
	};

	const std::vector<Segment> linear(1, Segment{0, length});
	std::vector<Segment> segments;
	std::vector<Frame> frames;
	double begin = 0;
	double segno = 0;
	int segnoPass = 1;
	int segnoCount = 1;
	for (const Repeat& repeat : repeats)
	{
		segnoCount = std::max(segnoCount, repeat.type==Repeat::DAL_SEGNO ? repeat.value+1 : 1);
	}

	const auto jump = [&](double from, double to)
	{
		if (from>begin+EPSILON)
		{
			segments.push_back(Segment{begin, from});
		}
		begin = to;
	};
	int repeatCount = 0;
	rRounds.clear();
	const auto addRound = [&](double drawnMoment) // From here, the current repeat is another one, or it is played another time
	{
		double moment = std::max(0., drawnMoment-begin);
		for (const Segment& segment : segments) {moment += segment.end-segment.begin;}
		const Round round = frames.empty() ? Round{moment, 0, 1, 1} : Round{moment, frames.back().repeat, frames.back().pass, frames.back().count};
		if (!rRounds.empty() && std::abs(rRounds.back().begin-moment)<EPSILON)
		{
			rRounds.pop_back();
		}
		rRounds.push_back(round);
	};
	const auto find = [&repeats](double moment) // First event at this moment
	{
		return size_t(std::lower_bound(repeats.begin(), repeats.end(), moment-EPSILON, [](const Repeat& r, double m) {return r.moment<m;})-repeats.begin());
	};

	size_t i = 0;
	bool bReturned = false; // Back at the start of the current repeat
	while (i<repeats.size())
	{
		if (segments.size()>MAX_SEGMENTS)
		{
			rRounds.clear();
			return linear;
		}

		const Repeat& repeat = repeats[i];
		switch (repeat.type)
		{
		case Repeat::START:
			if (bReturned && !frames.empty() && std::abs(frames.back().start-repeat.moment)<EPSILON)
			{
				bReturned = false;
			}
			else
			{
				frames.push_back(Frame{repeat.moment, repeat.value, 1, ++repeatCount});
				addRound(repeat.moment);
			}
			break;
		case Repeat::END:
			if (!frames.empty())
			{
				Frame& rFrame = frames.back();
				if (rFrame.pass<rFrame.count)
				{
					++rFrame.pass;
					jump(repeat.moment, rFrame.start);
					addRound(begin);
					bReturned = true;
					for (i=find(rFrame.start); i<repeats.size() && repeats[i].type!=Repeat::START; ++i) {}
					continue;
				}

				// With endings, the repeat ends after the last one
				const bool bEndings = i+1<repeats.size() && repeats[i+1].type==Repeat::ALTERNATIVE && repeats[i+1].value>=0 // Otherwise they are the endings of the repeat around this one
						&& std::abs(repeats[i+1].moment-repeat.moment)<EPSILON;
				if (!bEndings)
				{
					frames.pop_back();
					addRound(repeat.moment);
				}
			}
			break;
		case Repeat::ALTERNATIVE:
			if (repeat.value>0)
			{
				if (!frames.empty())
				{
					frames.pop_back();
					addRound(repeat.moment);
				}
			}
			else
			{
				// The endings of a D.S. have no frame
				const int pass = frames.empty() ? segnoPass : frames.back().pass;
				if (!repeat.passes.empty() && std::find(repeat.passes.begin(), repeat.passes.end(), pass)==repeat.passes.end())
				{
					size_t next = i+1;
					while (next<repeats.size() && repeats[next].type!=Repeat::ALTERNATIVE) {++next;}
					if (next<repeats.size())
					{
						jump(repeat.moment, repeats[next].moment);
						i = next;
						continue;
					}
				}
			}
			break;
		case Repeat::SEGNO:
			if (segnoPass==1)
			{
				segno = repeat.moment;
			}
			break;
		case Repeat::DAL_SEGNO:
			if (segnoPass<segnoCount)
			{
				++segnoPass;
				jump(repeat.moment, segno);
				frames.clear();
				addRound(begin);
				i = find(segno);
				continue;
			}
			segnoPass = segnoCount = 1; // Another one can follow
			break;
		case Repeat::CODA:
			if (segnoPass>1 && segnoPass==segnoCount)
			{
				size_t end = i+1;
				while (end<repeats.size() && repeats[end].type!=Repeat::DAL_SEGNO) {++end;}
				if (end<repeats.size())
				{
					jump(repeat.moment, repeats[end].moment);
					i = end+1;
					segnoPass = segnoCount = 1;
					continue;
				}
			}
			break;
		case Repeat::FINE:
			{
				// Only the last time
				const bool bLast = segnoPass==segnoCount && std::all_of(frames.begin(), frames.end(), [](const Frame& frame) {return frame.pass>=frame.count;});
				if (bLast && repeat.moment<length-EPSILON)
				{
					jump(repeat.moment, repeat.moment);
					return segments.empty() ? linear : segments;
				}
				break;
			}
		}
		++i;
	}
	jump(length, length);
	return segments.empty() ? linear : segments;
}

int Score::find(const std::vector<Measure>& measures, double moment)
{
	const auto next = std::upper_bound(measures.begin(), measures.end(), moment+EPSILON, [](double value, const Measure& measure) {return value<measure.begin;});
	return std::max(0, int(next-measures.begin())-1);
}

bool Score::isTempoChanged() const
{
	return std::any_of(_measures.begin(), _measures.end(), [this](const Measure& measure) {return std::abs(measure.tempo-getTempo())>0.01;});
}

QString Score::Song::write() const
{
	QStringList texts;
	for (double time : times)
	{
		texts << QString::number(time, 'f', 4);
	}
	return QString("%% song: %1\n%% song-tempo: %2\n%% song-times: %3\n").arg(id, QString::number(tempo, 'g', 8), texts.join(' '));
}

namespace
{
	const QRegularExpression SONG_LINES("^%+[ \\t]*song(?:-tempo|-times)?:.*\\n?", QRegularExpression::MultilineOption);
}

QString Score::Song::readId(const QString& source)
{
	const QString key = "%% song:"; // As it is written, see write()
	const qsizetype position = source.indexOf(key);
	const qsizetype begin = position+key.size();
	return position<0 || (position>0 && source[position-1]!='\n') ? QString() : source.mid(begin, std::max<qsizetype>(-1, source.indexOf('\n', begin)-begin)).trimmed();
}

QString Score::Song::remove(const QString& source)
{
	return source.contains("song") ? QString(source).remove(SONG_LINES) : source;
}

QString Score::Song::copy(const QString& from, const QString& to)
{
	QString lines;
	for (QRegularExpressionMatchIterator it=SONG_LINES.globalMatch(from); it.hasNext();)
	{
		const QString line = it.next().captured(0);
		lines += line.endsWith('\n') ? line : line+"\n";
	}
	QString source = remove(to);
	const qsizetype version = source.indexOf("\\version"); // Where SongPassage writes them: after the texts
	return source.insert(version<0 || (version>0 && source[version-1]!='\n') ? 0 : version, lines);
}

const Score::Song& Score::getSong() const
{
	// Asked for each measure of each hit: the same text is first known by its shared characters, without reading them
	if (_bSongRead && _songMeasures==_measures.size() && _songSource.size()==source.size() && (_songSource.constData()==source.constData() || _songSource==source))
	{
		return _song;
	}
	_bSongRead = true;
	_songMeasures = _measures.size();
	_songSource = source;
	_song = Song();
	if (!source.contains("song-times:"))
	{
		return _song;
	}
	const auto find = [this](const char* pattern) {return QRegularExpression(pattern, QRegularExpression::MultilineOption).match(source).captured(1).trimmed();};
	Song song;
	song.id = find("^%+\\s*song:(.*)$");
	song.tempo = find("^%+\\s*song-tempo:(.*)$").toDouble();
	bool bOk = !song.id.isEmpty() && song.tempo>0;
	for (const QString& text : find("^%+\\s*song-times:(.*)$").split(' ', Qt::SkipEmptyParts))
	{
		bool bNumber = false;
		const double time = text.toDouble(&bNumber);
		bOk = bOk && bNumber && (song.times.empty() || time>song.times.back());
		song.times.push_back(time);
	}
	if (bOk && !_measures.empty() && song.times.size()==_measures.size()+1)
	{
		_song = song;
	}
	return _song;
}

double Score::getDuration(int measure, double tempo) const
{
	const Song& song = getSong();
	if (!song.isEmpty())
	{
		return (song.times[size_t(measure)+1]-song.times[size_t(measure)])*song.tempo/tempo;
	}
	const Measure& current = _measures[measure];
	return current.length*4*60/(tempo*(current.tempo>0 ? current.tempo/getTempo() : 1));
}

double Score::getDuration(double tempo) const
{
	double duration = 0;
	for (int i=0; i<getMeasureCount(); ++i) {duration += getDuration(i, tempo);}
	return duration;
}

double Score::getDrawnMoment(double moment) const
{
	double begin = 0;
	for (const Segment& segment : _segments)
	{
		const double length = segment.end-segment.begin;
		if (moment<begin+length-EPSILON)
		{
			return segment.begin+std::max(0., moment-begin);
		}
		begin += length;
	}
	return _segments.empty() ? moment : _segments.back().end;
}

double Score::getPassageEnd(double moment) const
{
	double begin = 0;
	for (size_t i=0; i<_segments.size(); ++i)
	{
		const Segment& segment = _segments[i];
		begin += segment.end-segment.begin;
		const bool bJump = i+1==_segments.size() || std::abs(_segments[i+1].begin-segment.end)>EPSILON;
		if (moment<begin-EPSILON && bJump)
		{
			return segment.end;
		}
	}
	return _segments.empty() ? _length : _segments.back().end;
}

Score::Round Score::getRound(double moment, int firstMeasure, int lastMeasure) const
{
	const Round none = {0, 0, 1, 1};
	const auto next = std::upper_bound(_rounds.begin(), _rounds.end(), moment+EPSILON, [](double value, const Round& round) {return value<round.begin;});
	if (next==_rounds.begin() || std::prev(next)->count<2 || firstMeasure<0 || firstMeasure>=getMeasureCount())
	{
		return none;
	}
	const Round& round = *std::prev(next);

	// If only some bars are played, perhaps they are not repeated
	const Measure& last = _measures[std::clamp(lastMeasure, firstMeasure, getMeasureCount()-1)];
	const double begin = _measures[firstMeasure].begin;
	const double end = last.begin+last.length;
	for (size_t i=0; i<_rounds.size(); ++i)
	{
		const double roundEnd = i+1<_rounds.size() ? _rounds[i+1].begin : _length;
		if (_rounds[i].repeat==round.repeat && _rounds[i].number!=round.number && _rounds[i].begin<end-EPSILON && roundEnd>begin+EPSILON)
		{
			return round;
		}
	}
	return none;
}

QJsonObject Score::toJson() const
{
	QJsonObject object;
	object["title"] = title;
	object["instructions"] = instructions;
	object["lilypond"] = source;
	object["drawn_texts"] = bDrawnTexts;
	object["notes"] = QString::fromUtf8(_text);
	object["svg"] = QString::fromLatin1(qCompress(_svg, 9).toBase64());
	return object;
}

QString Score::fromJson(const QJsonObject& object)
{
	const QString& error = load(qUncompress(QByteArray::fromBase64(object["svg"].toString().toLatin1())), object["notes"].toString().toUtf8());
	title = object["title"].toString();
	instructions = object["instructions"].toString();
	source = object["lilypond"].toString();
	bDrawnTexts = object["drawn_texts"].toBool();
	return error;
}

void Score::readTexts()
{
	const auto find = [this](const char* pattern) {return QRegularExpression(pattern, QRegularExpression::MultilineOption).match(source).captured(1).trimmed();};
	title = find("^%+\\s*title:(.*)$");
	instructions = find("^%+\\s*instructions:(.*)$");
	if (title.isEmpty())
	{
		title = find("^[^%\\n]*\\btitle\\s*=\\s*\"([^\"]*)\"");
		const QString composer = find("^[^%\\n]*\\bcomposer\\s*=\\s*\"([^\"]*)\"");
		if (!title.isEmpty() && !composer.isEmpty())
		{
			title = composer+" - "+title;
		}
	}
}

QString Score::findProgram(const QString& source)
{
	// Without the comments and the texts
	QString music;
	for (int i=0; i<source.size(); ++i)
	{
		if (source[i]=='%')
		{
			const bool bBlock = source.mid(i, 2)=="%{";
			const int end = int(source.indexOf(bBlock ? "%}" : "\n", i));
			if (end<0)
			{
				break;
			}
			i = end + (bBlock ? 1 : 0);
			music += ' ';
		}
		else if (source[i]=='"')
		{
			for (++i; i<source.size() && source[i]!='"'; ++i)
			{
				i += source[i]=='\\' ? 1 : 0;
			}
			music += "\"\"";
		}
		else
		{
			music += source[i];
		}
	}

	// Only the values are allowed: numbers, texts, #t, #f and names
	static const QRegularExpression VALUE("\\G#(?:-?[0-9.]+(?:/[0-9]+)?|\"\"|#[tf]\\b|'?[A-Za-z][A-Za-z:-]*)");
	for (int i=int(music.indexOf(QRegularExpression("[#$]"))); i>=0; i=int(music.indexOf(QRegularExpression("[#$]"), i)))
	{
		const QRegularExpressionMatch match = VALUE.match(music, i);
		const int length = match.hasMatch() ? int(match.capturedLength()) : getListLength(music, i);
		if (length==0)
		{
			return music.mid(i, 30).simplified();
		}
		i += length;
	}

	static const QRegularExpression COMMAND("\\\\(?:include|maininput|sourcefilename|sourcefileline|verbatim-file|epsfile|image|postscript|with-url|bookOutputName|bookOutputSuffix)(?![A-Za-z])");
	const QRegularExpressionMatch match = COMMAND.match(music);
	return match.hasMatch() ? match.captured() : QString();
}

/// @return true if everything is between the first << and the last >>
static bool isOneGroup(const QString& source)
{
	int depth = 0;
	for (int i=0; i+1<source.size(); ++i)
	{
		const QString symbol = source.mid(i, 2);
		if (symbol=="<<" || symbol==">>")
		{
			depth += symbol=="<<" ? 1 : -1;
			++i;
			if (depth==0)
			{
				return i==source.size()-1;
			}
		}
		else if (depth==0)
		{
			return false;
		}
	}
	return false;
}

QString Score::complete(const QString& source, double tempo, int beatCount, int beatUnit)
{
	// Only the voices: without a staff around them, LilyPond draws each one on its own staff
	const QString voices = source.trimmed();
	if (voices.contains("\\new DrumVoice") && !voices.contains(QRegularExpression("\\\\(score|header|book|DrumStaff)(?![A-Za-z])|DrumStaff|StaffGroup")) && isOneGroup(voices))
	{
		const QString signature = voices.contains("\\time") ? QString() : QString("\\time %1/%2 ").arg(beatCount).arg(beatUnit);
		const QString speed = voices.contains("\\tempo") ? QString() : QString("\\tempo 4 = %1").arg(qRound(tempo));
		return "\\version \"2.24.0\"\n\\score {\n  \\new DrumStaff <<\n    \\numericTimeSignature "+signature+speed+voices.mid(2)+"\n  \\layout { }\n}\n";
	}
	if (source.contains(QRegularExpression("\\\\(score|new|context|drummode|drums)(?![A-Za-z])")))
	{
		return source;
	}
	return QString("\\version \"2.24.0\"\n\\score {\n  \\new DrumStaff \\drummode {\n    \\numericTimeSignature \\time %1/%2 \\tempo 4 = %3\n    %4\n  }\n  \\layout { }\n}\n")
			.arg(QString::number(beatCount), QString::number(beatUnit), QString::number(qRound(tempo)), source);
}
