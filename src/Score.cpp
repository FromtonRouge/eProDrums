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
		std::vector<QStringList> signatures;
		std::vector<double>		tempos;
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
			drawings.back().signatures.push_back(words.mid(2));
		}
		else if (type=="tempo")
		{
			drawings.back().tempos.push_back(words.value(2).toDouble());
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

	int beatCount = 4, beatUnit = 4;
	for (size_t i=0; i<drawing->signatures.size(); ++i)
	{
		const int count = drawing->signatures[i].value(0).toInt();
		const int unit = drawing->signatures[i].value(1).toInt();
		if (i>0 && (count!=beatCount || unit!=beatUnit))
		{
			return tr("The time signature changes in this score: the metronome can't follow it yet.");
		}
		beatCount = count;
		beatUnit = unit;
	}
	if (beatCount<1 || beatCount>32 || beatUnit<1 || beatUnit>32)
	{
		return tr("This time signature is not supported: %1/%2.").arg(beatCount).arg(beatUnit);
	}
	for (double tempo : drawing->tempos)
	{
		if (std::abs(tempo-drawing->tempos.front())>0.01)
		{
			return tr("The tempo changes in this score: the metronome can't follow it yet.");
		}
	}

	_svg = makeUniqueIds(svg);
	_text = text;
	_tempo = drawing->tempos.empty() ? 0 : drawing->tempos.front();
	_beatCount = beatCount;
	_beatUnit = beatUnit;
	_pickup = drawing->pickup;
	_drawnNotes = drawing->notes;
	_drawnLength = music->length;
	_segments = computeSegments(drawing->repeats, music->length);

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
						padType==Pad::HIHAT ? getHiHat(written.drum, written.articulations) : HIHAT_ANY, written.bGrace});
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
 * Same jumps as a musician: repeats, endings, D.S., coda and fine.
 */
std::vector<Score::Segment> Score::computeSegments(const std::vector<Repeat>& repeats, double length)
{
	struct Frame
	{
		double	start;
		int		count;
		int		pass;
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
				frames.push_back(Frame{repeat.moment, repeat.value, 1});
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
				}
			}
			break;
		case Repeat::ALTERNATIVE:
			if (repeat.value>0)
			{
				if (!frames.empty())
				{
					frames.pop_back();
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

int Score::getMeasureCount() const
{
	return std::max(1, int(std::ceil((getOffset()+_length)/getMeasureLength()-EPSILON)));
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

QString Score::complete(const QString& source, double tempo, int beatCount, int beatUnit)
{
	if (source.contains(QRegularExpression("\\\\(score|new|context|drummode|drums)(?![A-Za-z])")))
	{
		return source;
	}
	return QString("\\version \"2.24.0\"\n\\score {\n  \\new DrumStaff \\drummode {\n    \\numericTimeSignature \\time %1/%2 \\tempo 4 = %3\n    %4\n  }\n  \\layout { }\n}\n")
			.arg(QString::number(beatCount), QString::number(beatUnit), QString::number(qRound(tempo)), source);
}
