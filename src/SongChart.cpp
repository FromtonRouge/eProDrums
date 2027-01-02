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

#include "SongChart.h"
#include "ConFile.h"
#include "SngFile.h"

#include <QtCore/QCoreApplication>
#include <QtCore/QCryptographicHash>
#include <QtCore/QFile>
#include <QtCore/QFileInfo>
#include <QtCore/QMap>
#include <QtCore/QRegularExpression>
#include <QtCore/QStringDecoder>

#include <algorithm>
#include <cmath>
#include <limits>
#include <map>
#include <optional>
#include <set>

namespace
{
	const qint64 MAX_SIZE = 100*1024*1024;
	const quint32 PACKAGE_SNAP = 10; // Ticks, as in YARG: only for the packages for Rock Band
	const quint32 NO_END = std::numeric_limits<quint32>::max();
	const double DEFAULT_QUARTER = 0.5; // In s, 120 bpm

	QString tr(const char* szText) {return QCoreApplication::translate("SongChart", szText);}

	/// [prc_verse_1] and [section Verse 1] are the same event
	QString withoutBrackets(const QString& text)
	{
		const int start = text.indexOf('[');
		const int end = text.indexOf(']', start+1);
		return (start>=0 && end>start ? text.mid(start+1, end-start-1) : text).trimmed();
	}

	/// The tom and the cymbal of the same color, -1 if there is none
	int getSameColor(int pad)
	{
		return pad>=SongChart::YELLOW && pad<=SongChart::GREEN ? pad+3 : pad>=SongChart::YELLOW_CYMBAL && pad<=SongChart::GREEN_CYMBAL ? pad-3 : -1;
	}

	using Notes = std::vector<SongChart::Note*>;
	using Chords = std::vector<SongChart::Chord*>;

	/// A roll on one pad: the one which comes back first
	int findTremoloPad(const Chords& chords, bool bColors)
	{
		if (chords.size()<2)
		{
			return -1;
		}
		std::vector<int> pads;
		for (const SongChart::Note& note : chords[0]->notes)
		{
			if (note.pad!=SongChart::KICK)
			{
				pads.push_back(note.pad);
			}
		}
		if (pads.empty())
		{
			return -1;
		}

		const bool bOne = pads.size()==1;
		for (size_t i=1; i<chords.size(); ++i)
		{
			std::vector<int> repeated;
			for (const SongChart::Note& note : chords[i]->notes)
			{
				if (bOne)
				{
					if (bColors && getSameColor(pads[0])==note.pad)
					{
						return -1;
					}
					if (note.pad==pads[0])
					{
						return note.pad;
					}
				}
				else if (std::find(pads.begin(), pads.end(), note.pad)!=pads.end())
				{
					repeated.push_back(note.pad);
				}
				else if (bColors && getSameColor(note.pad)>=0)
				{
					pads.erase(std::remove(pads.begin(), pads.end(), getSameColor(note.pad)), pads.end());
				}
			}
			if (repeated.size()==1)
			{
				return repeated[0];
			}
		}
		return -1;
	}

	Notes findTremolo(const Chords& chords, bool bColors)
	{
		Notes result;
		const int pad = findTremoloPad(chords, bColors);
		if (pad<0)
		{
			return result;
		}
		for (SongChart::Chord* pChord : chords)
		{
			for (SongChart::Note& note : pChord->notes)
			{
				if (bColors && note.pad==getSameColor(pad))
				{
					return result;
				}
				if (note.pad==pad)
				{
					note.bTremolo = true;
					result.push_back(&note);
				}
			}
		}
		return result;
	}

	/// @return The only pad played with the hands, -1 for the bass drum alone, -2 for two hands
	int getHandPad(const SongChart::Chord& chord)
	{
		int pad = -1;
		for (const SongChart::Note& note : chord.notes)
		{
			if (note.pad!=SongChart::KICK)
			{
				if (pad>=0)
				{
					return -2;
				}
				pad = note.pad;
			}
		}
		return pad;
	}

	/// A roll on two pads, one after the other. The bass drum can be played with it
	Notes findTrill(const Chords& chords, bool bColors)
	{
		Notes result;
		if (chords.size()<3)
		{
			return result;
		}
		const int first = getHandPad(*chords[0]);
		size_t index = 1;
		while (index<chords.size() && getHandPad(*chords[index])==-1)
		{
			++index;
		}
		const int second = index<chords.size() ? getHandPad(*chords[index]) : -1;
		if (first<0 || second<0 || first==second || (bColors && second==getSameColor(first)))
		{
			return result;
		}
		size_t third = std::max<size_t>(2, index);
		while (third<chords.size() && getHandPad(*chords[third])==-1)
		{
			++third;
		}
		if (third>=chords.size() || getHandPad(*chords[third])!=first)
		{
			return result;
		}

		for (SongChart::Chord* pChord : chords)
		{
			for (const SongChart::Note& note : pChord->notes)
			{
				if (note.pad!=SongChart::KICK && ((note.pad!=first && note.pad!=second) || (!result.empty() && note.pad==result.back()->pad)))
				{
					return result;
				}
			}
			for (SongChart::Note& note : pChord->notes)
			{
				if (note.pad!=SongChart::KICK)
				{
					note.bTrill = true;
					result.push_back(&note);
					break;
				}
			}
		}
		return result;
	}

	Notes findKickLane(const Chords& chords)
	{
		Notes result;
		for (SongChart::Chord* pChord : chords)
		{
			for (SongChart::Note& note : pChord->notes)
			{
				if (note.pad==SongChart::KICK)
				{
					result.push_back(&note);
				}
			}
		}
		if (result.size()<2)
		{
			result.clear();
		}
		for (SongChart::Note* pNote : result)
		{
			pNote->bKickLane = true;
		}
		return result;
	}
}

/**
 * notes.mid
 */
class SongChart::Midi
{
public:
	Midi(SongChart& rChart, const QByteArray& data): _rChart(rChart), _data(data) {}

	/// @return false if the file is damaged
	bool read(QString& rError)
	{
		if (_data.size()<14 || !_data.startsWith("MThd"))
		{
			rError = tr("it is not a midi file");
			return false;
		}
		const int trackCount = get16(10);
		const int resolution = get16(12);
		if (resolution<=0 || resolution>=0x8000)
		{
			rError = tr("its tempo is not supported");
			return false;
		}
		_rChart._resolution = resolution;

		qint64 position = 8+get32(4);
		bool bFound = false;
		for (int i=0; i<trackCount && position+8<=_data.size(); ++i)
		{
			const qint64 size = get32(position+4);
			const bool bTrack = _data.mid(position, 4)=="MTrk";
			position += 8;
			if (bTrack && !readTrack(position, std::min<qint64>(position+size, _data.size()), i==0, bFound))
			{
				rError = tr("it is damaged");
				return false;
			}
			position += size;
		}
		if (!bFound && !_bElite)
		{
			rError = tr("it has no track PART DRUMS");
		}
		return bFound || _bElite;
	}

private:
	struct Marker
	{
		quint32 tick;
		quint32 end;
		int lane;
	};

	int get8(qint64 position) const {return position<_data.size() ? static_cast<unsigned char>(_data[position]) : 0;}
	int get16(qint64 position) const {return get8(position)<<8|get8(position+1);}
	qint64 get32(qint64 position) const {return qint64(get16(position))<<16|get16(position+2);}

	bool readTrack(qint64 position, qint64 end, bool bTempo, bool& rbFound)
	{
		quint64 tick = 0;
		int status = 0;
		int running = 0; // Last status of a note
		QString name;
		bool bDrums = false;
		bool bElite = false;
		int other = -1; // Another instrument
		bool bVocals = false;
		bool bDynamics = false;
		bool bToms = false;
		std::map<int, std::pair<quint32, int>> notes; // Pitch and channel: start and velocity
		std::vector<Marker> markers;

		const auto getLength = [&]()
		{
			quint32 value = 0;
			for (int i=0; i<4 && position<end; ++i)
			{
				const int byte = get8(position++);
				value = value<<7|(byte&0x7F);
				if (!(byte&0x80))
				{
					break;
				}
			}
			return value;
		};

		while (position<end)
		{
			tick += getLength();
			if (position>=end || tick>=NO_END)
			{
				return position>=end;
			}
			if (get8(position)&0x80)
			{
				status = get8(position++);
				running = status<0xF0 ? status : running;
			}
			else if (!running)
			{
				return false;
			}
			else
			{
				status = running; // Some files go on with the last status after a text, as the songs of Rock Band
			}

			if (status==0xFF)
			{
				const int type = get8(position++);
				const quint32 length = getLength();
				if (position+length>end)
				{
					return false;
				}
				const QByteArray data = _data.mid(position, length);
				position += length;
				if (type==0x2F)
				{
					break;
				}
				else if (type==0x03 && name.isEmpty())
				{
					name = QString::fromLatin1(data).trimmed();
					bDrums = !rbFound && (name=="PART DRUMS" || name=="PART DRUM");
					rbFound = rbFound || bDrums;
					bElite = !_bElite && name=="PART ELITE_DRUMS";
					_bElite = _bElite || bElite;
					bVocals = _rChart._bLyrics && _rChart._rawLyrics.empty() && (name=="PART VOCALS" || name=="HARM1" || name=="PART HARM1");
					other = findOther(name);
					if (name=="PART GUITAR") // It replaces the guitar of the first songs
					{
						_rChart._others[other].clear();
					}
					else if (other>=0 && _otherTracks.count(other)>0 && !name.startsWith("PART REAL_KEYS")) // One track for each difficulty of these ones
					{
						other = -1;
					}
					_otherTracks.insert(other);
				}
				else if (type==0x51 && bTempo && length==3)
				{
					_rChart.addTempo(quint32(tick), (get8(position-3)<<16|get16(position-2))/1000.f/1000.f); // Same precision as YARG
				}
				else if (type==0x58 && bTempo && length>=2)
				{
					_rChart.addSignature(quint32(tick), static_cast<unsigned char>(data[0]), 1<<std::min(static_cast<unsigned char>(data[1])&0xFF, 10));
				}
				else if (bVocals && (type==0x01 || type==0x05))
				{
					_rChart._rawLyrics.push_back({quint32(tick), SongChart::decode(data)});
				}
				else if (type>=0x01 && type<=0x07 && bElite)
				{
					// As in YARG: for the notes which end after it, in all the difficulties
					_bStrictHat = _bStrictHat || withoutBrackets(SongChart::decode(data))=="STRICT_HAT_PEDAL_STATE";
				}
				else if (type>=0x01 && type<=0x07 && (bDrums || name=="EVENTS"))
				{
					const QString text = SongChart::decode(data);
					if (!bDrums)
					{
						_rChart.addEvent(quint32(tick), withoutBrackets(text));
					}
					else if (withoutBrackets(text)=="ENABLE_CHART_DYNAMICS")
					{
						bDynamics = true;
						_rChart._hints.bDynamics = true;
					}
					else
					{
						_rChart.addText(quint32(tick), withoutBrackets(text));
					}
				}
			}
			else if (status==0xF0 || status==0xF7)
			{
				position += getLength();
				status = 0;
			}
			else
			{
				const int type = status&0xF0;
				const int pitch = get8(position++);
				const int velocity = type==0xC0 || type==0xD0 ? 0 : get8(position++);
				if (type==0x80 || type==0x90)
				{
					_rChart._lastNote = std::max(_rChart._lastNote, quint32(tick));
				}
				const bool bOther = other>=0 && pitch==_rChart._starPowerNote;
				const bool bPhrase = bVocals && (pitch==105 || pitch==106);
				const bool bSung = bVocals && pitch>=36 && pitch<=84;
				if ((!bDrums && !bElite && !bOther && !bPhrase && !bSung) || (type!=0x80 && type!=0x90))
				{
					continue;
				}
				const int key = (status&0x0F)<<8|pitch;
				const auto it = notes.find(key);
				if (type==0x90 && velocity>0)
				{
					if (it==notes.end())
					{
						notes[key] = {quint32(tick), velocity};
					}
				}
				else if (it!=notes.end() && bPhrase)
				{
					_rChart._rawPhrases.push_back({it->second.first, quint32(tick)});
					notes.erase(it);
				}
				else if (it!=notes.end() && bSung)
				{
					_rChart._rawVocals[it->second.first] = quint32(tick);
					notes.erase(it);
				}
				else if (it!=notes.end() && bOther)
				{
					_rChart._others[other].push_back({it->second.first, quint32(tick)});
					notes.erase(it);
				}
				else if (it!=notes.end() && bElite)
				{
					addEliteNote(pitch, it->second.first, quint32(tick), it->second.second, status&0x0F);
					notes.erase(it);
				}
				else if (it!=notes.end())
				{
					addNote(pitch, it->second.first, quint32(tick), it->second.second, bDynamics, markers, bToms);
					notes.erase(it);
				}
			}
		}

		if (bDrums)
		{
			// All the notes are known now
			for (const Marker& marker : markers)
			{
				const quint32 start = marker.tick>=_rChart._snap ? marker.tick-_rChart._snap : marker.tick;
				for (RawTrack& rTrack : _rChart._tracks)
				{
					for (RawNote& rNote : rTrack.notes)
					{
						if (rNote.lane==marker.lane && rNote.tick>=start && (rNote.tick<marker.end || rNote.tick==marker.tick))
						{
							rNote.bCymbal = !rNote.bCymbal;
						}
					}
				}
			}
			if (_rChart._drums==DRUMS_UNKNOWN)
			{
				_rChart._drums = !bToms && _bGreen ? DRUMS_FIVE_LANES : DRUMS_FOUR_LANES;
			}
		}
		return true;
	}

	void addPhrase(int type, quint32 tick, quint32 end, int minDifficulty=0)
	{
		for (int i=minDifficulty; i<DIFFICULTY_COUNT; ++i)
		{
			_rChart._tracks[i].phrases.push_back({tick, end, type});
		}
	}

	void addNote(int pitch, quint32 tick, quint32 end, int velocity, bool bDynamics, std::vector<Marker>& rMarkers, bool& rbToms)
	{
		const int FIRST_NOTE = 60;	// Bass drum of the easy difficulty
		const int OCTAVE = 12;
		const int LANES[] = {LANE_KICK, LANE_KICK, LANE_RED, LANE_YELLOW, LANE_BLUE, LANE_ORANGE, LANE_GREEN}; // The first one is the second pedal
		const int ACCENT = 127;
		const int GHOST = 1;
		const int SOLO = 103;
		const int HI_HAT_OPEN = 25; // Moves of the drummer on the screen
		const int FIRST_SNARE_HAND = 26; // Left hand, right hand, then the same ones for a soft hit
		const int LAST_SNARE_HAND = 29;
		const int HI_HAT_LEFT_HAND = 30;
		const int HI_HAT_RIGHT_HAND = 31;
		const int RIDE_RIGHT_HAND = 42;
		const int RIDE_LEFT_HAND = 43;
		const int LEFT_CRASH[] = {34, 35, 36, 37, 40}; // Near the hi-hat: hard or soft hit, each hand, choke
		const int RIGHT_CRASH[] = {38, 39, 41, 44, 45}; // Near the ride
		const int FIRST_TOM_HAND = 46; // Two hands for each tom
		const int LAST_TOM_HAND = 51;
		if (pitch==_rChart._starPowerNote)
		{
			addPhrase(PHRASE_STAR_POWER, tick, end);
		}
		else if (pitch==SOLO)
		{
			_rChart._hints.solos.push_back({tick, end});
		}
		else if (pitch==HI_HAT_OPEN)
		{
			_rChart._hints.hiHatOpen.push_back({tick, end});
		}
		else if (pitch==HI_HAT_LEFT_HAND || pitch==HI_HAT_RIGHT_HAND)
		{
			_rChart._hints.hiHatHits.push_back(tick);
		}
		else if (pitch==RIDE_RIGHT_HAND || pitch==RIDE_LEFT_HAND)
		{
			_rChart._hints.rideHits.push_back(tick);
		}
		else if (std::find(std::begin(LEFT_CRASH), std::end(LEFT_CRASH), pitch)!=std::end(LEFT_CRASH))
		{
			_rChart._hints.crashHits[0].push_back(tick);
		}
		else if (std::find(std::begin(RIGHT_CRASH), std::end(RIGHT_CRASH), pitch)!=std::end(RIGHT_CRASH))
		{
			_rChart._hints.crashHits[1].push_back(tick);
		}
		else if (pitch>=FIRST_SNARE_HAND && pitch<=LAST_SNARE_HAND)
		{
			_rChart._hints.snareHits.push_back(tick);
		}
		else if (pitch>=FIRST_TOM_HAND && pitch<=LAST_TOM_HAND)
		{
			_rChart._hints.tomHits[(pitch-FIRST_TOM_HAND)/2].push_back(tick);
		}
		else if (pitch>=110 && pitch<=112)
		{
			rMarkers.push_back({tick, end, LANE_YELLOW+pitch-110});
			rbToms = true;
		}
		else if (pitch>=120 && pitch<=124)
		{
			addPhrase(PHRASE_FILL, tick, end);
		}
		else if (pitch>=125 && pitch<=127)
		{
			// The velocity gives the lowest difficulty
			const int difficulty = velocity<21 || velocity>50 ? 3 : velocity<=30 ? 0 : velocity<=40 ? 1 : 2;
			addPhrase(pitch==125 ? PHRASE_KICK_LANE : pitch==126 ? PHRASE_TREMOLO : PHRASE_TRILL, tick, end, difficulty);
		}
		else if (pitch>=FIRST_NOTE-1 && pitch<FIRST_NOTE-1+OCTAVE*DIFFICULTY_COUNT && (pitch-FIRST_NOTE+1)%OCTAVE<int(std::size(LANES)))
		{
			const int index = (pitch-FIRST_NOTE+1)%OCTAVE;
			const int lane = LANES[index];
			_bGreen = _bGreen || lane==LANE_GREEN;
			_rChart._tracks[(pitch-FIRST_NOTE+1)/OCTAVE].notes.push_back({tick, lane, lane>=LANE_YELLOW && lane<=LANE_ORANGE, index==0, bDynamics && velocity==ACCENT, bDynamics && velocity==GHOST});
		}
	}

	/// Track of the Elite Drums, as in YARG: 24 notes for each difficulty, from the pedal of the hi-hat. The force of the hits is always written. @param channel From 0
	void addEliteNote(int pitch, quint32 tick, quint32 end, int velocity, int channel)
	{
		const int GROUP = 24;
		const int PADS[] = {ELITE_HAT_PEDAL, ELITE_KICK, ELITE_KICK, ELITE_SNARE, ELITE_HI_HAT, ELITE_LEFT_CRASH, ELITE_TOM_1, ELITE_TOM_2, ELITE_TOM_3, ELITE_RIDE, ELITE_RIGHT_CRASH}; // The second one is the second pedal
		const int SECOND_PEDAL = 1;
		const int FLAM = 15;
		const int ANY_HI_HAT = 16;
		const int DISCO = 18;
		const int FIRST_LANE = 108;
		const int LANES[] = {ELITE_HAT_PEDAL, -1, ELITE_KICK, ELITE_SNARE, ELITE_HI_HAT, ELITE_LEFT_CRASH, ELITE_TOM_1, ELITE_TOM_2, ELITE_TOM_3, ELITE_RIDE, ELITE_RIGHT_CRASH};
		const int FILL = 120;
		const int ACCENT = 127;
		const int GHOST = 1;
		const int FLAT_FLAM_CHANNEL = 1;
		const int FIRST_COLOR_CHANNEL = 10; // Red, then yellow, blue and green
		if (pitch<GROUP*DIFFICULTY_COUNT)
		{
			EliteTrack& rTrack = _rChart._elite[pitch/GROUP];
			const int index = pitch%GROUP;
			if (index<int(std::size(PADS)))
			{
				// The author chooses the color of a note for the four lanes: never for the bass drum, and red only for a drum
				const int pad = PADS[index];
				const bool bDrum = pad==ELITE_SNARE || pad==ELITE_TOM_1 || pad==ELITE_TOM_2 || pad==ELITE_TOM_3;
				const int color = channel-FIRST_COLOR_CHANNEL;
				const bool bColor = pad!=ELITE_KICK && color>=(bDrum ? 0 : 1) && color<=3;
				rTrack.notes.push_back({tick, end, pad, index==SECOND_PEDAL, velocity==ACCENT, velocity==GHOST, bColor ? color : -1, _bStrictHat});
			}
			else if (index==FLAM || index==ANY_HI_HAT || index==DISCO)
			{
				(index==FLAM ? (channel==FLAT_FLAM_CHANNEL ? rTrack.flatFlams : rTrack.flams) : index==ANY_HI_HAT ? rTrack.anyHiHat : rTrack.disco).push_back({tick, end});
			}
		}
		else if (pitch>=FIRST_LANE && pitch<FIRST_LANE+int(std::size(LANES)) && LANES[pitch-FIRST_LANE]>=0)
		{
			_rChart._eliteLanes.push_back({tick, end, LANES[pitch-FIRST_LANE]});
		}
		else if (pitch==FILL)
		{
			_rChart._eliteFills.push_back({tick, end});
		}
	}

	SongChart&			_rChart;
	const QByteArray&	_data;
	bool				_bGreen = false;
	bool				_bElite = false;	///< The track of the Elite Drums is found
	std::set<int>		_otherTracks;		///< Instruments already read
	bool				_bStrictHat = false;	///< Its author keeps the pedal of the hi-hat under a note of the hi-hat
};

/**
 * notes.chart
 */
class SongChart::Text
{
public:
	Text(SongChart& rChart, const QByteArray& data): _rChart(rChart), _text(decode(data)) {}

	bool read(QString& rError)
	{
		static const QRegularExpression LINE("^\\s*(\\S+)\\s*=\\s*(.*?)\\s*$");
		const QStringList DIFFICULTIES = {"[EasyDrums]", "[MediumDrums]", "[HardDrums]", "[ExpertDrums]"};
		QString section;
		bool bFound = false;
		_rChart._resolution = 192;
		for (const QStringView view : QStringView(_text).split('\n'))
		{
			const QString line = view.trimmed().toString();
			if (line.startsWith('['))
			{
				section = line;
				bFound = bFound || DIFFICULTIES.contains(section);
				continue;
			}
			const QRegularExpressionMatch match = LINE.match(line);
			if (!match.hasMatch())
			{
				continue;
			}
			const QString value = match.captured(2);
			if (section=="[Song]")
			{
				if (match.captured(1)=="Resolution")
				{
					_rChart._resolution = std::max(1, value.toInt());
				}
				else if (match.captured(1)=="Offset" && _rChart._delay==0)
				{
					_rChart._delay = QString(value).remove('"').toDouble();
				}
				continue;
			}
			bool bTick = false;
			const quint32 tick = match.captured(1).toUInt(&bTick);
			if (!bTick)
			{
				continue;
			}
			const QStringList words = value.split(' ', Qt::SkipEmptyParts);
			if (section=="[SyncTrack]")
			{
				if (words.value(0)=="B" && words.value(1).toInt()>0)
				{
					_rChart.addTempo(tick, 60000./words[1].toInt());
				}
				else if (words.value(0)=="TS" && words.value(1).toInt()>0)
				{
					_rChart.addSignature(tick, words[1].toInt(), 1<<qBound(0, words.value(2, "2").toInt(), 10));
				}
			}
			if (words.value(0)=="N")
			{
				_rChart._lastNote = std::max(_rChart._lastNote, tick);
			}
			if (section=="[Events]" && words.value(0)=="E")
			{
				_rChart.addEvent(tick, withoutBrackets(value.mid(1).trimmed().remove('"')));
			}
			else if (section.startsWith("[Easy") && words.value(0)=="S" && words.value(1)=="2" && findOther(section.mid(5).chopped(1))>=0) // YARG looks only at the first difficulty
			{
				_rChart._others[findOther(section.mid(5).chopped(1))].push_back({tick, quint32(std::min<quint64>(quint64(tick)+words.value(2).toUInt(), NO_END-1))});
			}
			else if (DIFFICULTIES.contains(section))
			{
				addDrums(DIFFICULTIES.indexOf(section), tick, words, value);
			}
		}
		if (!bFound)
		{
			rError = tr("it has no drums");
		}
		for (int i=0; i<DIFFICULTY_COUNT; ++i)
		{
			for (const Flag& flag : _flags[i])
			{
				for (RawNote& rNote : _rChart._tracks[i].notes)
				{
					if (rNote.tick==flag.tick && rNote.lane==flag.lane)
					{
						(flag.type==FLAG_CYMBAL ? rNote.bCymbal : flag.type==FLAG_ACCENT ? rNote.bAccent : rNote.bGhost) = true;
					}
				}
			}
		}
		if (_rChart._drums==DRUMS_UNKNOWN)
		{
			_rChart._drums = !_bCymbals && _bGreen ? DRUMS_FIVE_LANES : DRUMS_FOUR_LANES;
		}
		return bFound;
	}

private:
	enum FlagType {FLAG_CYMBAL, FLAG_ACCENT, FLAG_GHOST};
	struct Flag
	{
		quint32	tick;
		int		lane;
		int		type;
	};

	void addDrums(int difficulty, quint32 tick, const QStringList& words, const QString& value)
	{
		const int LANES[] = {LANE_KICK, LANE_RED, LANE_YELLOW, LANE_BLUE, LANE_ORANGE, LANE_GREEN};
		const int SECOND_PEDAL = 32;
		const int ACCENT = 33;
		const int GHOST = 39;
		const int CYMBAL = 64;
		RawTrack& rTrack = _rChart._tracks[difficulty];
		const int number = words.value(1).toInt();
		const quint32 end = quint32(std::min<quint64>(quint64(tick)+words.value(2).toUInt(), NO_END-1));
		if (words.value(0)=="N")
		{
			if ((number>=0 && number<int(std::size(LANES))) || number==SECOND_PEDAL)
			{
				_bGreen = _bGreen || number==5;
				rTrack.notes.push_back({tick, number==SECOND_PEDAL ? int(LANE_KICK) : LANES[number], false, number==SECOND_PEDAL, false, false});
			}
			else if (number>=ACCENT && number<ACCENT+6)
			{
				_rChart._hints.bDynamics = true;
				_flags[difficulty].push_back({tick, LANES[number-ACCENT], FLAG_ACCENT});
			}
			else if (number>=GHOST && number<GHOST+6)
			{
				_rChart._hints.bDynamics = true;
				_flags[difficulty].push_back({tick, LANES[number-GHOST], FLAG_GHOST});
			}
			else if (number>=CYMBAL+2 && number<=CYMBAL+4)
			{
				_bCymbals = true;
				_flags[difficulty].push_back({tick, LANES[number-CYMBAL], FLAG_CYMBAL});
			}
		}
		else if (words.value(0)=="S")
		{
			static const QMap<int, int> TYPES = {{2, PHRASE_STAR_POWER}, {64, PHRASE_FILL}, {65, PHRASE_TREMOLO}, {66, PHRASE_TRILL}, {67, PHRASE_KICK_LANE}};
			if (TYPES.contains(number))
			{
				if (!rTrack.phrases.empty() && rTrack.phrases.back().tick==tick && rTrack.phrases.back().type==TYPES[number])
				{
					rTrack.phrases.pop_back(); // Written twice: the last one is right
				}
				rTrack.phrases.push_back({tick, end, TYPES[number]});
			}
		}
		else if (words.value(0)=="E")
		{
			const QString text = withoutBrackets(value.mid(1).trimmed().remove('"'));
			_rChart.addText(tick, text);
			std::vector<Hints::Part>& rSolos = _rChart._hints.solos;
			if (difficulty==DIFFICULTY_COUNT-1 && text=="solo")
			{
				rSolos.push_back({tick, NO_END});
			}
			else if (difficulty==DIFFICULTY_COUNT-1 && text=="soloend" && !rSolos.empty())
			{
				rSolos.back().end = tick;
			}
		}
	}

	SongChart&			_rChart;
	const QString		_text;
	std::vector<Flag>	_flags[DIFFICULTY_COUNT];
	bool				_bGreen = false;
	bool				_bCymbals = false;
};

int SongChart::Track::getNoteCount() const
{
	int count = 0;
	for (const Chord& chord : chords)
	{
		count += int(chord.notes.size());
	}
	return count;
}

namespace
{
	/// @param name Empty for the first song
	QByteArray readPackage(const QString& path, const QString& name)
	{
		ConFile file(path);
		return file.open() ? file.read(name.isEmpty() ? file.getMidiNames().value(0) : name) : QByteArray();
	}
}

QString SongChart::decode(const QByteArray& data)
{
	const std::optional<QStringConverter::Encoding> encoding = QStringConverter::encodingForData(data);
	QStringDecoder decoder(encoding.value_or(QStringConverter::Utf8));
	const QString text = decoder.decode(data);
	return decoder.hasError() ? QString::fromLatin1(data) : text;
}

QString SongChart::findNotes(const QString& path)
{
	for (const char* szName : {"notes.mid", "notes.midi", "notes.chart"}) // Order of YARG
	{
		const QString file = path+"/"+szName;
		if (QFileInfo(file).isFile())
		{
			return file;
		}
	}
	return QString();
}

const char* const SongChart::PACKAGE_KEY = "eprodrums_package";

QByteArray SongChart::readNotes(const QString& path, QString& rFileName, bool& rbPackage)
{
	rbPackage = false;
	if (SngFile::isSong(path))
	{
		SngFile song(path);
		rFileName = song.open() ? song.findNotes() : QString();
		return rFileName.isEmpty() ? QByteArray() : song.read(rFileName, MAX_SIZE);
	}
	QString name;
	const QString package = ConFile::split(path, name);
	rbPackage = !package.isEmpty();
	if (rbPackage)
	{
		rFileName = "notes.mid";
		return readPackage(package, name);
	}
	QFile file(findNotes(path));
	rFileName = QFileInfo(file.fileName()).fileName();
	return !rFileName.isEmpty() && file.open(QIODevice::ReadOnly) && file.size()<=MAX_SIZE ? file.readAll() : QByteArray();
}

QString SongChart::readIni(const QString& path)
{
	if (SngFile::isSong(path))
	{
		SngFile song(path);
		return song.open() ? song.getIni() : QString();
	}
	const int MAX_INI_SIZE = 1024*1024;
	QFile ini(path+"/song.ini");
	return ini.open(QIODevice::ReadOnly) ? decode(ini.read(MAX_INI_SIZE)) : QString();
}

QByteArray SongChart::computeChecksum(const QString& path)
{
	if (SngFile::isSong(path))
	{
		QString fileName;
		bool bPackage = false;
		const QByteArray& data = readNotes(path, fileName, bPackage);
		return data.isEmpty() ? QByteArray() : QCryptographicHash::hash(data, QCryptographicHash::Sha1); // As YARG does
	}
	QString name;
	const QString package = ConFile::split(path, name);
	if (!package.isEmpty())
	{
		const QByteArray& data = readPackage(package, name);
		return data.isEmpty() ? QByteArray() : QCryptographicHash::hash(data, QCryptographicHash::Sha1);
	}
	QFile file(findNotes(path));
	QCryptographicHash hash(QCryptographicHash::Sha1);
	return !file.fileName().isEmpty() && file.open(QIODevice::ReadOnly) && hash.addData(&file) ? hash.result() : QByteArray();
}

QString SongChart::findSong(const QString& path, const QByteArray& checksum)
{
	QString name;
	const QString package = SngFile::isSong(path) ? QString() : ConFile::split(path, name);
	if (package.isEmpty())
	{
		return !checksum.isEmpty() && computeChecksum(path)==checksum ? path : QString();
	}
	ConFile file(package);
	if (!checksum.isEmpty() && file.open())
	{
		for (const QString& midi : file.getMidiNames())
		{
			if (QCryptographicHash::hash(file.read(midi), QCryptographicHash::Sha1)==checksum)
			{
				return package+"/"+midi;
			}
		}
	}
	return QString();
}

bool SongChart::read(const QString& path, SongChart& rChart, QString* pError, bool bLyrics)
{
	QString error;
	SongChart chart;
	chart._bLyrics = bLyrics;
	QString name;
	const bool bOneFile = SngFile::isSong(path);
	const QString package = bOneFile ? QString() : ConFile::split(path, name);
	QFile file(package.isEmpty() && !bOneFile ? findNotes(path) : QString());
	bool bOk = false;
	const auto readSettings = [&chart](const QString& ini)
	{
		for (const QString& line : ini.split('\n'))
		{
			const QString key = line.section('=', 0, 0).trimmed().toLower();
			const QString value = line.section('=', 1).trimmed().toLower();
			if (key=="five_lane_drums" && !value.isEmpty())
			{
				chart._drums = value=="true" || value.toInt()!=0 ? DRUMS_FIVE_LANES : DRUMS_FOUR_LANES;
			}
			else if ((key=="multiplier_note" || key=="star_power_note") && value.toInt()==103)
			{
				chart._starPowerNote = 103; // Old songs
			}
			else if (key=="song_length")
			{
				chart._soundLength = std::max(0., value.toDouble()/1000);
			}
			else if (key=="delay" && value.toDouble()!=0)
			{
				chart._delay = value.toDouble()/1000;
			}
			else if (key=="delay_seconds" && chart._delay==0)
			{
				chart._delay = value.toDouble();
			}
			else if (key==PACKAGE_KEY && value=="true")
			{
				chart._drums = DRUMS_FOUR_LANES;
				chart._snap = PACKAGE_SNAP;
			}
		}
	};
	if (bOneFile)
	{
		QString fileName;
		bool bPackage = false;
		const QByteArray data = readNotes(path, fileName, bPackage);
		readSettings(readIni(path));
		bOk = !data.isEmpty() && (fileName.endsWith(".chart") ? Text(chart, data).read(error) : Midi(chart, data).read(error));
		if (!bOk)
		{
			error = fileName.isEmpty() ? tr("There is no notes.mid nor notes.chart in %1").arg(path) : data.isEmpty() ? tr("%1 can not be read").arg(path) : tr("%1 can not be used: %2").arg(path, error);
		}
	}
	else if (!package.isEmpty())
	{
		const QByteArray data = readPackage(package, name);
		chart._drums = DRUMS_FOUR_LANES;
		chart._snap = PACKAGE_SNAP;
		bOk = !data.isEmpty() && Midi(chart, data).read(error);
		if (!bOk)
		{
			error = data.isEmpty() ? tr("There is no song for Rock Band in %1").arg(path) : tr("%1 can not be used: %2").arg(path, error);
		}
	}
	else if (file.fileName().isEmpty())
	{
		error = tr("There is no notes.mid nor notes.chart in %1").arg(path);
	}
	else if (!file.open(QIODevice::ReadOnly) || file.size()>MAX_SIZE)
	{
		error = tr("%1 can not be read").arg(file.fileName());
	}
	else
	{
		readSettings(readIni(path));
		const QByteArray data = file.readAll();
		bOk = file.fileName().endsWith(".chart") ? Text(chart, data).read(error) : Midi(chart, data).read(error);
		if (!bOk)
		{
			error = tr("%1 can not be used: %2").arg(file.fileName(), error);
		}
	}

	if (bOk)
	{
		chart.finish();
		rChart = chart;
	}
	else if (pError)
	{
		*pError = error;
	}
	return bOk;
}

void SongChart::addTempo(quint32 tick, double secondsPerQuarter)
{
	_tempos.push_back({tick, 0, std::max(secondsPerQuarter, 1e-4)});
}

void SongChart::addSignature(quint32 tick, int numerator, int denominator)
{
	if (numerator>0)
	{
		_signatures.push_back({tick, 0, quint32(4*_resolution/denominator*numerator), false, numerator, denominator});
	}
}

void SongChart::addText(quint32 tick, const QString& text)
{
	// "mix 3 drums0d": the snare and the hi-hat are exchanged in the expert difficulty
	static const QRegularExpression MIX("^mix[ _]*([0-3])[ _]*drums[ _]*[0-5][ _]*(.*)$");
	const QRegularExpressionMatch match = MIX.match(text);
	if (match.hasMatch())
	{
		_tracks[match.captured(1).toInt()].flips.push_back({tick, match.captured(2)=="d", match.captured(2)=="dnoflip"});
	}
}

void SongChart::addEvent(quint32 tick, const QString& text)
{
	if (_bLyrics && text.startsWith("lyric ")) // notes.chart
	{
		_rawLyrics.push_back({tick, text.mid(6)});
		return;
	}
	if (_bLyrics && text=="phrase_start")
	{
		_rawPhrases.push_back({tick, NO_END});
		return;
	}
	if (_bLyrics && text=="phrase_end" && !_rawPhrases.empty())
	{
		_rawPhrases.back().end = tick;
		return;
	}
	_events.push_back({tick, text});
}

/// The tempos, then all the rest
void SongChart::finish()
{
	const auto byTick = [](const auto& a, const auto& b) {return a.tick<b.tick;};
	std::stable_sort(_tempos.begin(), _tempos.end(), byTick);
	std::stable_sort(_signatures.begin(), _signatures.end(), byTick);
	if (_tempos.empty() || _tempos[0].tick>0)
	{
		_tempos.insert(_tempos.begin(), Tempo{0, 0, DEFAULT_QUARTER});
	}
	if (_signatures.empty() || _signatures[0].tick>0)
	{
		_signatures.insert(_signatures.begin(), Signature{0, 0, quint32(4*_resolution), false, 4, 4});
	}
	for (size_t i=0; i<_tempos.size(); ++i)
	{
		_tempos[i].secondsPerTick /= _resolution;
		if (i>0)
		{
			const Tempo& previous = _tempos[i-1];
			_tempos[i].time = previous.time+(_tempos[i].tick-previous.tick)*previous.secondsPerTick;
		}
	}

	// A measure can be cut by a new signature: it still counts as one measure
	std::vector<Signature> signatures;
	for (Signature signature : _signatures)
	{
		signature.ticksPerMeasure = std::max(signature.ticksPerMeasure, 1u);
		if (!signatures.empty() && signatures.back().tick==signature.tick)
		{
			signatures.pop_back();
		}
		if (!signatures.empty())
		{
			const Signature previous = signatures.back();
			const quint32 length = signature.tick-previous.tick;
			const quint32 count = length/previous.ticksPerMeasure;
			signature.measureTick = previous.measureTick+count*getMeasureResolution();
			if (length%previous.ticksPerMeasure)
			{
				signatures.push_back({previous.tick+count*previous.ticksPerMeasure, signature.measureTick, previous.ticksPerMeasure, true, previous.beatCount, previous.beatUnit});
				signature.measureTick += getMeasureResolution();
			}
		}
		signatures.push_back(signature);
	}
	_signatures = signatures;

	std::stable_sort(_rawLyrics.begin(), _rawLyrics.end(), [](const auto& a, const auto& b) {return a.first<b.first;});
	for (const auto& lyric : _rawLyrics)
	{
		const auto it = _rawVocals.find(lyric.first);
		_lyrics.push_back(Lyric{toTime(lyric.first), lyric.second, it!=_rawVocals.end() ? toTime(it->second) : -1});
	}
	std::stable_sort(_rawPhrases.begin(), _rawPhrases.end(), [](const Hints::Part& a, const Hints::Part& b) {return a.start<b.start;});
	for (size_t i=0; i<_rawPhrases.size(); ++i) // Some songs have no end, or two players with the same phrases
	{
		const quint32 next = i+1<_rawPhrases.size() ? _rawPhrases[i+1].start : NO_END;
		if (next>_rawPhrases[i].start)
		{
			_lyricPhrases.push_back(Range{toTime(_rawPhrases[i].start), toTime(std::min(_rawPhrases[i].end, next))});
		}
	}

	std::stable_sort(_events.begin(), _events.end(), [](const auto& a, const auto& b) {return a.first<b.first;});

	// A length shorter than the notes is a wrong one
	_end = toTime(_lastNote);
	const double soundEnd = _soundLength-_delay;
	const auto itEnd = std::find_if(_events.rbegin(), _events.rend(), [](const auto& event) {return event.second=="end";});
	if (itEnd!=_events.rend())
	{
		const double end = toTime(itEnd->first);
		_end = _soundLength>0 && soundEnd>=_end ? std::min(end, soundEnd) : end;
	}
	else if (_soundLength>0)
	{
		_end = std::max(_end, soundEnd);
	}
	std::vector<std::pair<quint32, quint32>> endings;
	bool bError = false;	// YARG ignores the endings if one of them is not finished
	bool bLastEnding = false;
	for (const auto& event : _events)
	{
		static const QRegularExpression SECTION("^(?:section|prc)[ _]+(.+)$");
		const QRegularExpressionMatch match = SECTION.match(event.second);
		if (match.hasMatch())
		{
			QString name = match.captured(1).replace('_', ' ').simplified();
			name = name.left(1).toUpper()+name.mid(1);
			_sections.push_back({toTime(event.first), name});
		}
		else if (!bLastEnding && (event.second=="coda" || event.second=="midcoda"))
		{
			const bool bOpen = !endings.empty() && endings.back().second==NO_END;
			if (event.second=="midcoda")
			{
				bError = bError || bOpen;
			}
			else if (bOpen)
			{
				endings.clear();
			}
			endings.push_back({event.first, NO_END});
			if (event.second=="coda" || bError)
			{
				bLastEnding = true;
			}
		}
		else if (!bLastEnding && event.second=="midcoda_end" && !endings.empty())
		{
			endings.back().second = event.first;
		}
	}

	if (bError)
	{
		endings.clear();
	}
	_endingEnd = endings.empty() ? NO_END : endings[0].second;

	for (RawTrack& rTrack : _tracks)
	{
		// The notes of a chord stay in the order of the file: the first one has a special role in the rolls
		std::stable_sort(rTrack.notes.begin(), rTrack.notes.end(), byTick);
		std::vector<RawNote> notes;
		for (const RawNote& note : rTrack.notes)
		{
			bool bDouble = false;
			for (auto it=notes.rbegin(); it!=notes.rend() && it->tick==note.tick && !bDouble; ++it)
			{
				bDouble = it->lane==note.lane && it->bPlus==note.bPlus;
			}
			if (!bDouble)
			{
				notes.push_back(note);
			}
		}
		rTrack.notes = notes;
		std::stable_sort(rTrack.phrases.begin(), rTrack.phrases.end(), byTick);
		std::stable_sort(rTrack.flips.begin(), rTrack.flips.end(), byTick);
		for (Phrase& rPhrase : rTrack.phrases)
		{
			const bool bEnding = std::any_of(endings.begin(), endings.end(), [&](const auto& ending) {return rPhrase.tick>=ending.first && rPhrase.tick<=ending.second;});
			if (rPhrase.type==PHRASE_FILL && bEnding)
			{
				rPhrase.type = PHRASE_ENDING;
			}
		}
	}

	for (std::vector<Hints::Part>& rParts : _others)
	{
		std::stable_sort(rParts.begin(), rParts.end(), [](const Hints::Part& a, const Hints::Part& b) {return a.start<b.start;});
		rParts.erase(std::unique(rParts.begin(), rParts.end(), [](const Hints::Part& a, const Hints::Part& b) {return a.start==b.start;}), rParts.end()); // The first one is right
	}
	for (EliteTrack& rTrack : _elite)
	{
		std::stable_sort(rTrack.notes.begin(), rTrack.notes.end(), byTick);
	}
	_eliteFills.erase(std::remove_if(_eliteFills.begin(), _eliteFills.end(), [&endings](const Hints::Part& fill)
	{
		return std::none_of(endings.begin(), endings.end(), [&fill](const auto& ending) {return fill.start>=ending.first && fill.start<=ending.second;});
	}), _eliteFills.end());
	_hints.disco = _elite[DIFFICULTY_COUNT-1].disco;

	std::sort(_hints.hiHatHits.begin(), _hints.hiHatHits.end());
	std::sort(_hints.rideHits.begin(), _hints.rideHits.end());
	std::sort(_hints.crashHits[0].begin(), _hints.crashHits[0].end());
	std::sort(_hints.crashHits[1].begin(), _hints.crashHits[1].end());
	std::sort(_hints.snareHits.begin(), _hints.snareHits.end());
	for (std::vector<quint32>& rHits : _hints.tomHits)
	{
		std::sort(rHits.begin(), rHits.end());
	}
	const std::vector<Flip>& flips = _tracks[DIFFICULTY_COUNT-1].flips;
	for (size_t i=0; i<flips.size(); ++i)
	{
		if (flips[i].bDisco || flips[i].bNoFlip)
		{
			_hints.disco.push_back({flips[i].tick, i+1<flips.size() ? flips[i+1].tick : NO_END});
		}
	}
}

double SongChart::toTime(quint32 tick) const
{
	auto it = std::upper_bound(_tempos.begin(), _tempos.end(), tick, [](quint32 value, const Tempo& tempo) {return value<tempo.tick;});
	--it; // The first one is at 0
	return it->time+(tick-it->tick)*it->secondsPerTick;
}

double SongChart::getMeasure(double time) const
{
	return double(getMeasureTick(time))/getMeasureResolution();
}

quint32 SongChart::getMeasureTick(double time) const
{
	if (time<0)
	{
		return 0;
	}
	auto it = std::upper_bound(_tempos.begin(), _tempos.end(), time, [](double value, const Tempo& tempo) {return value<tempo.time;});
	--it;
	return toMeasureTick(it->tick+quint32(std::nearbyint((time-it->time)/it->secondsPerTick)));
}

quint32 SongChart::toMeasureTick(quint32 tick) const
{
	auto it = std::upper_bound(_signatures.begin(), _signatures.end(), tick, [](quint32 value, const Signature& signature) {return value<signature.tick;});
	const auto next = it--;
	const quint32 resolution = getMeasureResolution();
	if (it->bShort && next!=_signatures.end())
	{
		return it->measureTick+quint32(resolution*double(tick-it->tick)/(next->tick-it->tick));
	}
	return it->measureTick+quint32(std::nearbyint(double(tick-it->tick)/it->ticksPerMeasure*resolution));
}

SongChart::Measure SongChart::getMeasureAt(int index) const
{
	const quint32 tick = quint32(std::max(0, index))*getMeasureResolution();
	auto it = std::upper_bound(_signatures.begin(), _signatures.end(), tick, [](quint32 value, const Signature& signature) {return value<signature.measureTick;});
	const auto next = it--;
	Measure measure;
	measure.start = it->tick+(tick-it->measureTick)/getMeasureResolution()*it->ticksPerMeasure;
	measure.end = measure.start+it->ticksPerMeasure;
	measure.beatCount = it->beatCount;
	measure.beatUnit = it->beatUnit;
	const bool bCut = it->bShort && next!=_signatures.end();
	const int SMALLEST_UNIT = 32;
	if (bCut)
	{
		measure.end = next->tick;
	}
	if (bCut || it->beatUnit>SMALLEST_UNIT)
	{
		// 3/4 or 7/8 instead of 4/4. The next signature can be a little before or after its place: the written measure is long enough for all the notes
		const double TOLERANCE = 1./120; // A thirtieth of a quarter note
		const double length = (measure.end-measure.start)/(4.*_resolution);
		const int unit = it->beatUnit>SMALLEST_UNIT ? 4 : it->beatUnit;
		const auto getCount = [&]() {return std::max(1, int(std::ceil((length-TOLERANCE)*measure.beatUnit)));};
		for (measure.beatUnit=unit; measure.beatUnit<SMALLEST_UNIT && double(getCount())/measure.beatUnit-length>TOLERANCE; measure.beatUnit*=2) {}
		measure.beatCount = getCount();
		for (; measure.beatUnit>unit && measure.beatCount%2==0; measure.beatUnit/=2) {measure.beatCount /= 2;}
	}
	return measure;
}

double SongChart::getTempo(quint32 tick) const
{
	auto it = std::upper_bound(_tempos.begin(), _tempos.end(), tick, [](quint32 value, const Tempo& tempo) {return value<tempo.tick;});
	--it;
	return 60/(it->secondsPerTick*_resolution);
}

int SongChart::findOther(const QString& name)
{
	static const std::map<QString, int> NAMES =
	{
		{"PART GUITAR", 0}, {"T1 GEMS", 0}, {"PART GUITAR COOP", 1}, {"PART RHYTHM", 2}, {"PART BASS", 3}, {"PART KEYS", 4},
		{"PART GUITAR GHL", 5}, {"PART GUITAR COOP GHL", 6}, {"PART RHYTHM GHL", 7}, {"PART BASS GHL", 8},
		{"PART REAL_KEYS_X", 9}, {"PART REAL_KEYS_H", 9}, {"PART REAL_KEYS_M", 9}, {"PART REAL_KEYS_E", 9}, // YARG gives the star power of each one to all of them: it is usually only in the first one
		{"Single", 0}, {"DoubleGuitar", 1}, {"DoubleRhythm", 2}, {"DoubleBass", 3}, {"Keyboard", 4},
		{"GHLGuitar", 5}, {"GHLCoop", 6}, {"GHLRhythm", 7}, {"GHLBass", 8}
	};
	const auto it = NAMES.find(name);
	return it==NAMES.end() ? -1 : it->second;
}

/// As EngineManager::GetUnisonPhrases() of YARG. This bonus is also given to a drummer who plays alone
std::set<const SongChart::Phrase*> SongChart::findUnisons(const std::vector<Phrase>& phrases) const
{
	const quint32 tolerance = quint32(std::max(_resolution/4-1, 0));
	const auto isNear = [tolerance](quint32 a, quint32 b) {return std::max(a, b)-std::min(a, b)<=tolerance;};
	const auto isSame = [&](const std::vector<Hints::Part>& a, const std::vector<Hints::Part>& b)
	{
		return std::equal(a.begin(), a.end(), b.begin(), b.end(), [&](const Hints::Part& x, const Hints::Part& y) {return isNear(x.start, y.start) && isNear(x.end, y.end);});
	};
	std::vector<std::vector<Hints::Part>> tracks(1);
	for (const Phrase& phrase : phrases)
	{
		if (phrase.type==PHRASE_STAR_POWER)
		{
			tracks[0].push_back({phrase.tick, phrase.end});
		}
	}
	for (const std::vector<Hints::Part>& other : _others)
	{
		// An instrument with exactly the same phrases as another one is its copy, also if it is the one of the drums
		if (std::none_of(tracks.begin(), tracks.end(), [&](const std::vector<Hints::Part>& track) {return isSame(other, track);}))
		{
			tracks.push_back(other);
		}
	}

	std::set<const Phrase*> unisons;
	for (const Phrase& phrase : phrases)
	{
		if (phrase.type!=PHRASE_STAR_POWER)
		{
			continue;
		}
		std::vector<Hints::Part> group{{phrase.tick, phrase.end}};
		for (size_t i=1; i<tracks.size(); ++i)
		{
			std::copy_if(tracks[i].begin(), tracks[i].end(), std::back_inserter(group), [&](const Hints::Part& part) {return isNear(part.start, phrase.tick);});
		}
		const Hints::Part first = *std::min_element(group.begin(), group.end(), [](const Hints::Part& a, const Hints::Part& b) {return a.start<b.start;});
		if (std::count_if(group.begin(), group.end(), [&](const Hints::Part& part) {return isNear(part.end, first.end);})>=2)
		{
			unisons.insert(&phrase);
		}
	}
	return unisons;
}

SongChart::Track SongChart::getTrack(Mode mode, int difficulty, bool bAllActivators, bool bKicks) const
{
	if (mode==ELITE)
	{
		return getEliteTrack(difficulty, bKicks);
	}
	Track track;
	track.bFiveLanes = mode==FIVE_LANES;
	const int index = std::min(difficulty, int(EXPERT))-EASY;
	if (index<0 || difficulty>EXPERT_PLUS)
	{
		return track;
	}
	const RawTrack& raw = _tracks[index];

	const std::set<const Phrase*> unisons = findUnisons(raw.phrases);

	// Notes
	size_t flip = 0;
	bool bDisco = false;
	const Phrase* pStarPower = nullptr;
	const Phrase* pPrevious = nullptr;
	int phraseCount = 0;
	for (size_t i=0; i<raw.notes.size();)
	{
		Chord chord;
		chord.tick = raw.notes[i].tick;
		chord.time = toTime(chord.tick);
		for (; flip<raw.flips.size() && raw.flips[flip].tick<=chord.tick; ++flip)
		{
			bDisco = raw.flips[flip].bDisco;
		}

		const size_t begin = i;
		size_t end = i;
		for (; end<raw.notes.size() && raw.notes[end].tick==chord.tick; ++end) {}
		const auto has = [&](int lane) {return std::any_of(raw.notes.begin()+begin, raw.notes.begin()+end, [lane](const RawNote& note) {return note.lane==lane;});};

		// Color of a note with 4 lanes, before the changes for the 5 lanes
		const auto getFourLanes = [&](const RawNote& note)
		{
			int lane = note.lane;
			bool bCymbal = note.bCymbal;
			if (bDisco && mode!=FOUR_LANES && (lane==LANE_RED || lane==LANE_YELLOW))
			{
				bCymbal = lane==LANE_RED;
				lane = lane==LANE_RED ? LANE_YELLOW : LANE_RED;
			}
			if (lane==LANE_KICK)
			{
				return int(KICK);
			}
			const int pad = std::min(RED+lane, int(GREEN));
			return bCymbal && mode!=FOUR_LANES && lane>=LANE_YELLOW && lane<=LANE_ORANGE ? pad+3 : pad;
		};

		std::set<int> pads;
		for (; i<end; ++i)
		{
			const RawNote& rawNote = raw.notes[i];
			if (rawNote.bPlus && difficulty!=EXPERT_PLUS)
			{
				continue;
			}
			Note note;
			note.bAccent = rawNote.bAccent;
			note.bGhost = rawNote.bGhost && !rawNote.bAccent;
			if (_drums==DRUMS_FIVE_LANES)
			{
				if (mode==FIVE_LANES)
				{
					note.pad = rawNote.lane==LANE_KICK ? int(KICK) : RED+rawNote.lane;
				}
				else
				{
					const int PADS[] = {RED, YELLOW_CYMBAL, BLUE, GREEN_CYMBAL, GREEN, KICK};
					note.pad = rawNote.lane==LANE_ORANGE && has(LANE_GREEN) ? int(BLUE_CYMBAL) : PADS[rawNote.lane];
					if (mode==FOUR_LANES && note.pad>=YELLOW_CYMBAL)
					{
						note.pad -= 3;
					}
				}
			}
			else
			{
				note.pad = getFourLanes(rawNote);
				if (mode==FIVE_LANES)
				{
					const int PADS[] = {KICK, RED, FIVE_BLUE, FIVE_BLUE, FIVE_GREEN, FIVE_YELLOW, FIVE_ORANGE, FIVE_ORANGE};
					const int pad = note.pad;
					note.pad = PADS[pad];
					for (size_t j=begin; j<end && (pad==YELLOW || pad==BLUE_CYMBAL); ++j)
					{
						// Two toms, or two cymbals, on the same pad
						if (getFourLanes(raw.notes[j])==(pad==YELLOW ? BLUE : GREEN_CYMBAL))
						{
							note.pad = pad==YELLOW ? int(RED) : int(FIVE_YELLOW);
							break;
						}
					}
				}
			}
			if (pads.insert(note.pad).second) // The two pedals at the same time, or two colors on the same pad: one note
			{
				chord.notes.push_back(note);
			}
		}
		if (chord.notes.empty())
		{
			continue;
		}

		// Star power, and free ending
		for (const Phrase& phrase : raw.phrases)
		{
			if (phrase.tick>chord.tick)
			{
				break;
			}
			if (phrase.type==PHRASE_STAR_POWER)
			{
				pStarPower = &phrase;
			}
			else if (phrase.type==PHRASE_ENDING && chord.tick<=phrase.end)
			{
				chord.bFreeEnding = true;
			}
		}
		if (pStarPower && (chord.tick<pStarPower->end || chord.tick==pStarPower->tick))
		{
			phraseCount += pStarPower!=pPrevious;
			chord.phrase = phraseCount-1;
			chord.bUnison = unisons.count(pStarPower)>0;
			pPrevious = pStarPower;
		}
		if (_snap>0 && !track.chords.empty() && chord.tick-track.chords.back().tick<=_snap)
		{
			// Nearly at the same time: they become one chord
			Chord& rPrevious = track.chords.back();
			for (const Note& note : chord.notes)
			{
				if (std::none_of(rPrevious.notes.begin(), rPrevious.notes.end(), [&note](const Note& other) {return other.pad==note.pad;}))
				{
					rPrevious.notes.push_back(note);
				}
			}
			continue;
		}
		track.chords.push_back(chord);
	}
	for (size_t i=0; i<track.chords.size(); ++i)
	{
		Chord& rChord = track.chords[i];
		rChord.bPhraseEnd = rChord.phrase>=0 && (i+1==track.chords.size() || track.chords[i+1].phrase!=rChord.phrase);
	}
	if (track.chords.empty())
	{
		return track;
	}

	// Rolls and endings
	std::vector<double> fills;
	for (const Phrase& phrase : raw.phrases)
	{
		if (phrase.type==PHRASE_ENDING)
		{
			if (track.endings.empty() || track.endings.back().start!=toTime(phrase.tick))
			{
				track.endings.push_back({toTime(phrase.tick), toTime(phrase.end)});
			}
		}
		else if (phrase.type==PHRASE_FILL)
		{
			fills.push_back(toTime(phrase.end));
		}
		else if (phrase.type!=PHRASE_STAR_POWER)
		{
			// The next roll has the note between them
			const bool bNext = std::any_of(raw.phrases.begin(), raw.phrases.end(), [&phrase](const Phrase& next)
			{
				return next.tick==phrase.end && next.end>phrase.tick && &next!=&phrase && (next.type==PHRASE_TREMOLO || next.type==PHRASE_TRILL);
			});
			Chords chords;
			for (Chord& rChord : track.chords)
			{
				if (rChord.tick>=phrase.tick && rChord.tick<=phrase.end && !(bNext && rChord.tick==phrase.end))
				{
					chords.push_back(&rChord);
				}
			}
			const Notes& notes = phrase.type==PHRASE_KICK_LANE ? findKickLane(chords) : phrase.type==PHRASE_TREMOLO ? findTremolo(chords, mode!=FIVE_LANES) : findTrill(chords, mode!=FIVE_LANES);
			if (!notes.empty())
			{
				const bool bKick = phrase.type==PHRASE_KICK_LANE;
				(bKick ? notes.front()->bKickLaneStart : notes.front()->bLaneStart) = true;
				(bKick ? notes.back()->bKickLaneEnd : notes.back()->bLaneEnd) = true;
			}
		}
	}

	if (!bKicks)
	{
		for (Chord& rChord : track.chords)
		{
			rChord.notes.erase(std::remove_if(rChord.notes.begin(), rChord.notes.end(), [](const Note& note) {return note.pad==KICK;}), rChord.notes.end());
		}
		track.chords.erase(std::remove_if(track.chords.begin(), track.chords.end(), [](const Chord& chord) {return chord.notes.empty();}), track.chords.end());
		if (track.chords.empty())
		{
			return track;
		}
	}

	for (double end : fills)
	{
		// The first chord after the fill, or the last one of the song
		const auto it = std::find_if(track.chords.begin(), track.chords.end(), [end](const Chord& chord) {return chord.time>=end;});
		Chord& rChord = it==track.chords.end() ? track.chords.back() : *it;
		Note* pRight = &rChord.notes[0];
		for (Note& rNote : rChord.notes)
		{
			pRight = rNote.pad>pRight->pad ? &rNote : pRight;
			rNote.bActivator = rNote.bActivator || bAllActivators;
		}
		pRight->bActivator = true;
	}
	const auto end = std::lower_bound(track.chords.begin(), track.chords.end(), _endingEnd, [](const Chord& chord, quint32 tick) {return chord.tick<tick;});
	track.lastFree = int(end-track.chords.begin())-1;
	return track;
}

SongChart::Track SongChart::getEliteTrack(int difficulty, bool bKicks) const
{
	Track track;
	track.bElite = true;
	const int index = std::min(difficulty, int(EXPERT))-EASY;
	if (index<0 || difficulty>EXPERT_PLUS)
	{
		return track;
	}
	const EliteTrack& raw = _elite[index];

	// A mark does not have its last tick, and it also takes a note which is a little before it, as in YARG
	const auto countMarks = [this](const std::vector<Hints::Part>& parts, quint32 tick)
	{
		return std::count_if(parts.begin(), parts.end(), [&](const Hints::Part& part)
		{
			return tick>=(part.start>=_snap ? part.start-_snap : part.start) && (tick<part.end || tick==part.start);
		});
	};
	std::vector<Hints::Part> closed; // The foot is on the pedal
	for (const EliteNote& note : raw.notes)
	{
		if (note.pad==ELITE_HAT_PEDAL)
		{
			closed.push_back({note.tick, note.end});
		}
	}

	// As in YARG: under a note of the hi-hat which is open or closed, the pedal has nothing to play, unless the author asks for it
	std::set<quint32> hiHatTicks;
	for (const EliteNote& note : raw.notes)
	{
		if (note.pad==ELITE_HI_HAT && countMarks(raw.anyHiHat, note.tick)==0)
		{
			hiHatTicks.insert(note.tick);
		}
	}

	for (const EliteNote& rawNote : raw.notes)
	{
		const bool bPedal = rawNote.pad==ELITE_HAT_PEDAL;
		if ((rawNote.bPlus && difficulty!=EXPERT_PLUS) || (bPedal && rawNote.bGhost) || (!bKicks && rawNote.pad==ELITE_KICK))
		{
			continue;
		}
		if (bPedal && !rawNote.bStrict && hiHatTicks.count(rawNote.tick)>0)
		{
			continue;
		}
		if (track.chords.empty() || track.chords.back().tick!=rawNote.tick)
		{
			Chord chord;
			chord.tick = rawNote.tick;
			chord.time = toTime(chord.tick);
			chord.bFreeEnding = std::any_of(_eliteFills.begin(), _eliteFills.end(), [&chord](const Hints::Part& fill) {return chord.tick>=fill.start && chord.tick<=fill.end;});
			track.chords.push_back(chord);
		}
		Chord& rChord = track.chords.back();
		const auto same = std::find_if(rChord.notes.begin(), rChord.notes.end(), [&rawNote](const Note& note) {return note.pad==rawNote.pad;});
		if (same!=rChord.notes.end())
		{
			// The two pedals of the bass drum at the same time: one note which is a flam, with the force of the first pedal
			if (rawNote.pad==ELITE_KICK)
			{
				same->bFlam = true;
				if (!rawNote.bPlus)
				{
					same->bAccent = rawNote.bAccent;
					same->bGhost = rawNote.bGhost;
				}
			}
			continue;
		}
		Note note;
		note.pad = rawNote.pad;
		if (bPedal)
		{
			note.bOpen = rawNote.bAccent;
		}
		else
		{
			note.bAccent = rawNote.bAccent;
			note.bGhost = rawNote.bGhost;
		}
		if (rawNote.pad==ELITE_HI_HAT)
		{
			note.bAnyHiHat = countMarks(raw.anyHiHat, rawNote.tick)>0;
			note.bOpen = !note.bAnyHiHat && std::none_of(closed.begin(), closed.end(), [&rawNote](const Hints::Part& part) {return rawNote.tick>=part.start && rawNote.tick<part.end;});
		}
		const bool bHand = !bPedal && rawNote.pad!=ELITE_KICK;
		note.bFlam = bHand && countMarks(raw.flams, rawNote.tick)%2==1; // A second mark removes the flam
		note.bFlatFlam = bHand && !note.bFlam && countMarks(raw.flatFlams, rawNote.tick)%2==1;
		note.forcedColor = rawNote.forcedColor;
		rChord.notes.push_back(note);
	}

	// Rolls: a flam is an ordinary note in the roll of its pad
	for (const Phrase& lane : _eliteLanes)
	{
		std::vector<Note*> notes;
		for (Chord& rChord : track.chords)
		{
			for (Note& rNote : rChord.notes)
			{
				if (rNote.pad==lane.type && rChord.tick>=lane.tick && rChord.tick<=lane.end)
				{
					notes.push_back(&rNote);
				}
			}
		}
		if (notes.empty())
		{
			continue;
		}
		const bool bKick = lane.type==ELITE_KICK;
		for (Note* pNote : notes)
		{
			(bKick ? pNote->bKickLane : pNote->bTremolo) = true;
			pNote->bFlam = false;
			pNote->bFlatFlam = false;
		}
		(bKick ? notes.front()->bKickLaneStart : notes.front()->bLaneStart) = true;
		(bKick ? notes.back()->bKickLaneEnd : notes.back()->bLaneEnd) = true;
	}
	const auto end = std::lower_bound(track.chords.begin(), track.chords.end(), _endingEnd, [](const Chord& chord, quint32 tick) {return chord.tick<tick;});
	track.lastFree = int(end-track.chords.begin())-1;
	return track;
}

SongChart::Track SongChart::getScoreTrack(Mode mode, int difficulty, bool bKicks) const
{
	if (mode!=FIVE_LANES)
	{
		const Track& elite = getTrack(ELITE, difficulty, false, bKicks);
		if (!elite.chords.empty())
		{
			return elite;
		}
	}
	Track track = getTrack(mode, difficulty, false, bKicks);
	if (mode==PRO)
	{
		markScore(track);
	}
	return track;
}

void SongChart::markScore(Track& rTrack) const
{
	if (rTrack.bElite || rTrack.bFiveLanes)
	{
		return;
	}
	const quint32 resolution = quint32(_resolution);
	const quint32 margin = resolution/32; // The moves are not always exactly at the time of the notes
	const auto count = [](const std::vector<quint32>& hits, quint32 start, quint32 end)
	{
		return int(std::lower_bound(hits.begin(), hits.end(), end)-std::lower_bound(hits.begin(), hits.end(), start));
	};
	const auto find = [](Chord& rChord, int pad)
	{
		const auto it = std::find_if(rChord.notes.begin(), rChord.notes.end(), [pad](const Note& note) {return note.pad==pad;});
		return it!=rChord.notes.end() ? &*it : nullptr;
	};

	// For each color of cymbal, from yellow: the cymbals of a real kit, from the most usual one
	const int COLOR_COUNT = 3;
	const int CHOICE_COUNT = 4;
	const int CHOICES[COLOR_COUNT][CHOICE_COUNT] =
	{
		{CYMBAL_HI_HAT, CYMBAL_LEFT_CRASH, CYMBAL_RIGHT_CRASH, CYMBAL_RIDE},
		{CYMBAL_RIDE, CYMBAL_HI_HAT, CYMBAL_LEFT_CRASH, CYMBAL_RIGHT_CRASH},
		{CYMBAL_RIGHT_CRASH, CYMBAL_LEFT_CRASH, CYMBAL_RIDE, CYMBAL_HI_HAT}
	};

	struct TomChord // To guess a flam where the hands of the drummer are not written
	{
		size_t	index;
		bool	bSnare;
		bool	bGuess;
	};
	std::vector<TomChord> tomChords;
	for (size_t i=0; i<rTrack.chords.size(); ++i)
	{
		Chord& rChord = rTrack.chords[i];
		const quint32 tick = rChord.tick;
		const quint32 start = tick>margin ? tick-margin : 0;

		// The cymbals hit by the drummer: the notes take the ones which are the nearest to their colors, the best choices first
		bool hit[CYMBAL_RIGHT_CRASH+1] = {};
		hit[CYMBAL_HI_HAT] = count(_hints.hiHatHits, start, tick+margin+1)>0;
		hit[CYMBAL_RIDE] = count(_hints.rideHits, start, tick+margin+1)>0;
		hit[CYMBAL_LEFT_CRASH] = count(_hints.crashHits[0], start, tick+margin+1)>0;
		hit[CYMBAL_RIGHT_CRASH] = count(_hints.crashHits[1], start, tick+margin+1)>0;
		Note* const cymbals[] = {find(rChord, YELLOW_CYMBAL), find(rChord, BLUE_CYMBAL), find(rChord, GREEN_CYMBAL)};
		for (int choice=0; choice<CHOICE_COUNT; ++choice)
		{
			for (int color=0; color<COLOR_COUNT; ++color)
			{
				const int cymbal = CHOICES[color][choice];
				if (cymbals[color] && cymbals[color]->cymbal==CYMBAL_OF_COLOR && hit[cymbal])
				{
					cymbals[color]->cymbal = cymbal;
					hit[cymbal] = false;
				}
			}
		}
		if (cymbals[0] && cymbals[0]->cymbal==CYMBAL_OF_COLOR && _hints.hiHatHits.empty())
		{
			cymbals[0]->cymbal = CYMBAL_HI_HAT; // Only the pedal is written: the yellow cymbal is the hi-hat
		}
		for (Note* pCymbal : cymbals)
		{
			if (pCymbal && pCymbal->cymbal==CYMBAL_HI_HAT)
			{
				pCymbal->bOpen = std::any_of(_hints.hiHatOpen.begin(), _hints.hiHatOpen.end(), [tick, margin](const Hints::Part& part) {return tick+margin>=part.start && tick+margin<part.end;});
			}
		}

		// A flam: the second hand comes a little after the first one, before the next note
		Note* const pSnare = find(rChord, RED);
		Note* const toms[] = {find(rChord, YELLOW), find(rChord, BLUE), find(rChord, GREEN)};
		const int tomCount = int(std::count_if(std::begin(toms), std::end(toms), [](const Note* pTom) {return pTom!=nullptr;}));
		const int handCount = int(std::count_if(rChord.notes.begin(), rChord.notes.end(), [](const Note& note) {return note.pad!=KICK;}));
		const quint32 next = i+1<rTrack.chords.size() ? rTrack.chords[i+1].tick : tick+resolution;
		const quint32 after = std::min(resolution/8, next-tick);
		const quint32 end = tick+(after>2*margin ? after-margin : margin+1);
		const int snareHits = count(_hints.snareHits, start, end);
		int tomHits[Hints::TOM_COUNT];
		int allTomHits = 0;
		for (int tom=0; tom<Hints::TOM_COUNT; ++tom)
		{
			tomHits[tom] = count(_hints.tomHits[tom], start, end);
			allTomHits += tomHits[tom];
		}
		const bool bWritten = snareHits+allTomHits>=2; // The two hands
		const bool bSnareFlam = handCount==2 && pSnare && toms[0];
		if (bSnareFlam && bWritten && allTomHits==0)
		{
			pSnare->bFlam = true;
			toms[0]->bSecondHand = true;
		}
		else if (handCount==2 && tomCount==2 && toms[1] && bWritten && snareHits==0)
		{
			// The two hands on the same tom: the author needs a second pad, the next one
			for (int tom=0; tom<Hints::TOM_COUNT; ++tom)
			{
				if (tomHits[tom]>=2 && allTomHits==tomHits[tom])
				{
					Note* const pFirst = toms[0] ? toms[0] : toms[1];
					Note* const pLast = toms[2] ? toms[2] : toms[1];
					Note* const pFlam = toms[tom] ? toms[tom] : tom==0 ? pFirst : pLast;
					pFlam->bFlam = true;
					(pFlam==pFirst ? pLast : pFirst)->bSecondHand = true;
				}
			}
		}
		if (tomCount>0)
		{
			tomChords.push_back({i, pSnare!=nullptr, bSnareFlam && !bWritten});
		}
	}

	// Guessed: the snare and the first tom together. But not when the other hand plays the rhythm on the toms, before and after the snare
	const auto isRhythm = [&](const TomChord& chord, const TomChord& other)
	{
		const quint32 a = rTrack.chords[chord.index].tick;
		const quint32 b = rTrack.chords[other.index].tick;
		const quint32 distance = a>b ? a-b : b-a;
		return !chord.bSnare && distance>resolution*3/10 && distance<=resolution*11/10; // Slower than the sixteenth notes: a flam can also be in a fast fill on the toms
	};
	for (size_t i=0; i<tomChords.size(); ++i)
	{
		const bool bRhythm = i>0 && i+1<tomChords.size() && isRhythm(tomChords[i-1], tomChords[i]) && isRhythm(tomChords[i+1], tomChords[i]);
		if (tomChords[i].bGuess && !bRhythm)
		{
			Chord& rChord = rTrack.chords[tomChords[i].index];
			find(rChord, RED)->bFlam = true;
			find(rChord, YELLOW)->bSecondHand = true;
		}
	}
}

SongChart::Track SongChart::toPro(const Track& elite)
{
	// Colors: 0 for red to 3 for green. As in YARG
	const int RED_COLOR = 0;
	const int YELLOW_COLOR = 1;
	const int BLUE_COLOR = 2;
	const int GREEN_COLOR = 3;
	const int COLORS[] = {-1, RED_COLOR, YELLOW_COLOR, BLUE_COLOR, YELLOW_COLOR, BLUE_COLOR, GREEN_COLOR, BLUE_COLOR, GREEN_COLOR, -1};
	struct Gem
	{
		Note	note;
		int		elitePad;
		int		color;
		bool	bCymbal;
	};
	const auto getOrder = [](int pad) {return pad==ELITE_HAT_PEDAL ? -1 : pad;}; // The pedal of the hi-hat is the first one in YARG
	const auto clear = [](Note& rNote)
	{
		rNote.bFlam = false;
		rNote.bFlatFlam = false;
		rNote.bOpen = false;
		rNote.bAnyHiHat = false;
		rNote.forcedColor = -1;
	};

	Track track = elite;
	track.bElite = false;
	for (Chord& rChord : track.chords)
	{
		std::vector<Note> sorted = rChord.notes;
		std::stable_sort(sorted.begin(), sorted.end(), [&getOrder](const Note& a, const Note& b) {return getOrder(a.pad)<getOrder(b.pad);});
		std::vector<Note> notes;
		std::vector<Gem> gems; // The two hands
		for (Note note : sorted)
		{
			if (note.pad<0 || note.pad>=int(std::size(COLORS)))
			{
				continue;
			}
			const int pad = note.pad;
			if (pad==ELITE_KICK)
			{
				if (notes.empty())
				{
					// The bass drum of the usual kits does not send the force of the hits
					clear(note);
					note.pad = KICK;
					note.bAccent = false;
					note.bGhost = false;
					notes.push_back(note);
				}
				continue;
			}
			const int color = note.forcedColor>=0 ? note.forcedColor : COLORS[pad];
			if (color<0 || gems.size()>=2)
			{
				continue; // The pedal of the hi-hat is not played, unless the author gives it a color: it is a cymbal then
			}
			const bool bCymbal = pad==ELITE_HI_HAT || pad==ELITE_LEFT_CRASH || pad==ELITE_RIDE || pad==ELITE_RIGHT_CRASH || pad==ELITE_HAT_PEDAL;
			gems.push_back({note, pad, color, bCymbal});
		}

		if (gems.size()==2)
		{
			Gem& rLeft = gems[0];
			Gem& rRight = gems[1];
			if (rLeft.color!=rRight.color)
			{
				// The two crashes together are on the yellow and green cymbals
				if (rLeft.note.forcedColor<0 && rRight.note.forcedColor<0 && rLeft.elitePad==ELITE_LEFT_CRASH && rRight.elitePad==ELITE_RIGHT_CRASH)
				{
					rLeft.color = YELLOW_COLOR;
				}
			}
			else if (rLeft.bCymbal==rRight.bCymbal)
			{
				// Two drums or two cymbals of the same color: the one which is on the left in the Elite Drums stays on the left
				const int color = rLeft.color;
				rLeft.color = color==GREEN_COLOR ? int(BLUE_COLOR) : color;
				rRight.color = color==GREEN_COLOR ? int(GREEN_COLOR) : color+1;
			}
			else if (rLeft.color>RED_COLOR)
			{
				// A drum and a cymbal of the same color: the drum goes to the left
				(rLeft.bCymbal ? rRight : rLeft).color -= 1;
			}
		}
		for (Gem& rGem : gems)
		{
			clear(rGem.note);
			rGem.note.pad = rGem.bCymbal && rGem.color>RED_COLOR ? YELLOW_CYMBAL+rGem.color-YELLOW_COLOR : RED+rGem.color;
			notes.push_back(rGem.note);
		}
		std::stable_sort(notes.begin(), notes.end(), [](const Note& a, const Note& b) {return a.pad<b.pad;});
		rChord.notes = notes;
	}
	track.chords.erase(std::remove_if(track.chords.begin(), track.chords.end(), [](const Chord& chord) {return chord.notes.empty();}), track.chords.end());
	return track;
}
