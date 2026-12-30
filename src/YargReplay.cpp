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

#include "YargReplay.h"
#include "SongChart.h"

#include <QtCore/QCoreApplication>
#include <QtCore/QFile>
#include <QtCore/QtEndian>

#include <algorithm>
#include <cmath>
#include <cstring>
#include <limits>

namespace
{
	const qint64 MAX_SIZE = 200*1024*1024;
	const int MIN_VERSION = 9;
	const char* const FRAME_TAG = "RPFM";

	// Values of YARG
	const int MODE_FOUR_LANES = 5;
	const int MODE_FIVE_LANES = 6;
	const int INSTRUMENT_DRUMS = 20;
	const int INSTRUMENT_PRO = 21;
	const int INSTRUMENT_FIVE_LANES = 22;
	const quint64 MODIFIER_NO_KICKS = 1<<6;
	const int ALL_ACTIVATORS = 3;

	QString tr(const char* szText) {return QCoreApplication::translate("YargReplay", szText);}

	/// Never reads outside of the data: isOk() is false after that
	class Reader
	{
	public:
		Reader(const QByteArray& data, qint64 position): _data(data), _position(position), _bOk(true) {}

		bool isOk() const {return _bOk;}
		qint64 getPosition() const {return _position;}
		void fail() {_bOk = false;}

		QByteArray getBytes(qint64 count)
		{
			_bOk = _bOk && count>=0 && count<=_data.size()-_position;
			const QByteArray bytes = _bOk ? _data.mid(_position, count) : QByteArray();
			_position += _bOk ? count : 0;
			return bytes;
		}

		void skip(qint64 count)
		{
			_bOk = _bOk && count>=0 && count<=_data.size()-_position;
			_position += _bOk ? count : 0;
		}

		template<typename T> T get()
		{
			if (!_bOk || qint64(sizeof(T))>_data.size()-_position)
			{
				_bOk = false;
				return T();
			}
			const T value = qFromLittleEndian<T>(_data.constData()+_position);
			_position += sizeof(T);
			return value;
		}

		int getByte() {return get<quint8>();}
		int getInt() {return get<qint32>();}
		double getFloat() {return get<float>();}
		double getDouble()
		{
			const double value = get<double>();
			_bOk = _bOk && std::isfinite(value);
			return _bOk ? value : 0;
		}

		/// Length, then utf-8
		QString getString()
		{
			quint32 length = 0;
			for (int shift=0; shift<35; shift+=7)
			{
				const quint32 byte = getByte();
				length |= shift<32 ? (byte&0x7F)<<shift : 0;
				if (!(byte&0x80))
				{
					return QString::fromUtf8(getBytes(length));
				}
			}
			_bOk = false;
			return QString();
		}

		/// Length in one byte
		void skipList() {skip(getByte());}

	private:
		const QByteArray&	_data;
		qint64				_position;
		bool				_bOk;
	};

	const int GUID_SIZE = 16;

	/// The end of the profile is not read, it changes with the editions of YARG. @return Game mode
	int readProfile(Reader& rReader, YargReplay::Player& rPlayer)
	{
		int mode = MODE_FOUR_LANES;
		const int version = rReader.getInt();
		rPlayer.name = rReader.getString();
		rReader.skip((version>=2 ? 5 : 4)*GUID_SIZE);
		rPlayer.instrument = rReader.getByte();
		rPlayer.difficulty = rReader.getByte();
		rPlayer.bKicks = !(rReader.get<quint64>()&MODIFIER_NO_KICKS);
		rReader.skip(1+4+4+1); // Harmony, speed and length of the track, lefty
		rReader.skip((version>=3 ? 1 : 0)+(version>=4 ? 4 : 0));
		rPlayer.bAllActivators = version>=5 && rReader.getByte()==ALL_ACTIVATORS;
		if (version>=6)
		{
			mode = rReader.getByte();
		}
		rReader.skip(version>=7 ? 1 : 0);
		for (int i=0; i<3 && version>=8; ++i)
		{
			rReader.skipList();
		}
		return mode;
	}

	/// @return false if there is something else at this position
	bool readParameters(Reader& rReader, int version, YargReplay::Player& rPlayer)
	{
		const auto isInside = [](double value, double min, double max) {return value>=min && value<=max;};
		YargReplay::Window& rWindow = rPlayer.window;
		rWindow.max = rReader.getDouble();
		rWindow.min = rReader.getDouble();
		if (!rReader.isOk() || !isInside(rWindow.max, 0.001, 1) || !isInside(rWindow.min, 0.001, rWindow.max))
		{
			return false;
		}
		rWindow.ratio = rReader.getDouble();
		const int dynamic = rReader.getByte();
		rWindow.bDynamic = dynamic==1;
		rWindow.slope = rReader.getDouble();
		rWindow.scale = rReader.getDouble();
		rWindow.gamma = rReader.getDouble();
		if (dynamic>1 || !isInside(rWindow.ratio, 0, 2) || !isInside(rWindow.slope, 0, 100) || !isInside(rWindow.scale, 0, 100) || !isInside(rWindow.gamma, 0, 100))
		{
			return false;
		}
		if (version>=12)
		{
			rPlayer.laneTime = rReader.getDouble();
		}
		else if (version>=10)
		{
			rPlayer.laneTime = -rWindow.getFront(rWindow.max)*rReader.getDouble();
		}
		rPlayer.laneProtection = version>=15 ? rReader.getDouble() : 0;
		rReader.skip(4+8+8); // Multiplier, whammy and sustains
		const int FLOAT_SIZE = 4;
		for (int i=0; i<(version>=13 ? 2 : 1); ++i)
		{
			const int count = rReader.getInt();
			if (!isInside(count, 0, 100))
			{
				return false;
			}
			rReader.skip(count*FLOAT_SIZE); // Scores of the stars
		}
		rWindow.speed = rReader.getDouble();
		const int lanes = version>=10 ? rReader.getByte() : 0;
		rPlayer.bLanes = lanes==1;
		rReader.skip(1+4+4); // Drum mode, velocities
		const int noOverlap = rReader.getByte();
		rPlayer.bNoOverlap = noOverlap==1;
		return rReader.isOk() && lanes<=1 && noOverlap<=1 && isInside(rWindow.speed, 0.01, 100) && isInside(rPlayer.laneTime, 0, 10) && isInside(rPlayer.laneProtection, 0, 10);
	}

	/**
	 * @param bScore Also check the details of the score
	 * @return false if there is something else at this position
	 */
	bool readStatistics(Reader& rReader, int version, YargReplay::Player& rPlayer, bool bScore)
	{
		const int MAX_MULTIPLIER = 1000;
		const int MAX_FREE_NOTES = 50; // A note of the free ending played too early is right, but YARG does not count it in the notes of the song
		const qint64 committed = rReader.getInt();
		const qint64 pending = rReader.getInt();
		qint64 score = rReader.getInt(); // Of the notes
		rReader.skip(4);
		score += rReader.getInt(); // Of the multiplier
		rReader.skip(4+4);
		rPlayer.longestStreak = rReader.getInt();
		const int multiplier = rReader.getInt();
		const int bandMultiplier = rReader.getInt();
		rPlayer.rightCount = rReader.getInt();
		rPlayer.noteCount = rReader.getInt();
		rReader.skip(4+4+8+4+4+1+4+4+(version>=17 ? 4 : 0)); // Star power
		const qint64 soloBonus = rReader.getInt();
		score += rReader.getInt(); // Of the star power
		rReader.skip(version>=16 ? 4 : 0);
		rPlayer.extraHitCount = rReader.getInt();
		rReader.skip(4*4); // Ghost notes and accents
		const int bonus = rReader.getInt();

		// As YARG shows it and saves it in its scores: the bonus of the solos is not in the score of the notes
		const int MAX_SCORE = 100000000;
		if (pending<0 || soloBonus<0 || committed<0 || committed+pending+soloBonus>MAX_SCORE)
		{
			return false;
		}
		rPlayer.score = int(committed+pending+soloBonus);
		return rReader.isOk() && rPlayer.noteCount>0 && rPlayer.rightCount>=0 && rPlayer.rightCount<=rPlayer.noteCount+(bScore ? MAX_FREE_NOTES : 0) && rPlayer.longestStreak>=0
			&& rPlayer.longestStreak<=rPlayer.rightCount && rPlayer.extraHitCount>=0 && multiplier>0 && multiplier<=MAX_MULTIPLIER && bandMultiplier>=0
			&& bandMultiplier<=MAX_MULTIPLIER && (!bScore || committed==score || committed==score+bonus);
	}

	int getPad(int instrument, bool bElite, int action)
	{
		// Drums 1 to 4, cymbals 1 to 3, bass drum
		const int PRO[] = {SongChart::RED, SongChart::YELLOW, SongChart::BLUE, SongChart::GREEN, SongChart::YELLOW_CYMBAL, SongChart::BLUE_CYMBAL, SongChart::GREEN_CYMBAL, SongChart::KICK};
		const int DRUMS[] = {SongChart::RED, SongChart::YELLOW, SongChart::BLUE, SongChart::GREEN, SongChart::YELLOW, SongChart::BLUE, SongChart::GREEN, SongChart::KICK};
		const int FIVE_LANES[] = {SongChart::RED, -1, SongChart::FIVE_BLUE, SongChart::FIVE_GREEN, SongChart::FIVE_YELLOW, SongChart::FIVE_ORANGE, -1, SongChart::KICK};
		const int KICK = 7;
		if (bElite)
		{
			// The game mode of the elite drums can also play the other parts
			const int FIRST = 100;
			action = action==0 ? KICK : action>=FIRST && action<FIRST+KICK && instrument!=INSTRUMENT_FIVE_LANES ? action-FIRST : -1;
		}
		return action<0 || action>KICK ? -1 : (instrument==INSTRUMENT_PRO ? PRO : instrument==INSTRUMENT_DRUMS ? DRUMS : FIVE_LANES)[action];
	}

	/// The hits must stop where the next player or the end of the replay starts
	bool readHits(Reader& rReader, const QByteArray& data, bool bElite, YargReplay::Player& rPlayer)
	{
		const int HIT_SIZE = 16;
		const int TIME_SIZE = 8;
		const int count = rReader.getInt();
		const qint64 first = rReader.getPosition();
		if (!rReader.isOk() || count<0 || qint64(count)*HIT_SIZE>data.size()-first)
		{
			return false;
		}
		const qint64 end = first+qint64(count)*HIT_SIZE;
		if (Reader(data, end).getBytes(qint64(std::strlen(FRAME_TAG)))!=FRAME_TAG)
		{
			Reader times(data, end);
			const int timeCount = times.getInt();
			if (!times.isOk() || timeCount<0 || qint64(timeCount)*TIME_SIZE!=data.size()-times.getPosition())
			{
				return false;
			}
		}

		double last = std::numeric_limits<double>::lowest();
		for (int i=0; i<count; ++i)
		{
			last = std::max(last, rReader.getDouble());
			const int action = rReader.getInt();
			const double velocity = rReader.getFloat();
			if (velocity>0) // Otherwise the pad is released
			{
				rPlayer.hits.push_back({last, getPad(rPlayer.instrument, bElite, action), velocity});
			}
		}
		return rReader.isOk();
	}
}

const YargReplay::Player* YargReplay::findPlayer(int instrument, int difficulty, int score, int rightCount, int noteCount) const
{
	const Player* pLower = nullptr;
	int lowerCount = 0;
	for (const Player& player : players)
	{
		if (player.instrument==instrument && player.difficulty==difficulty && player.rightCount==rightCount && player.noteCount==noteCount)
		{
			if (player.score==score)
			{
				return &player;
			}
			if (player.score<score)
			{
				pLower = &player;
				++lowerCount;
			}
		}
	}
	return lowerCount==1 ? pLower : nullptr; // The bonus of a free ending is in the score of YARG, not in the replay
}

double YargReplay::Window::getLength(double distance) const
{
	if (!bDynamic)
	{
		return max;
	}
	const double MS = 1000;
	const double slopeMin = slope*min*MS;
	const double value = std::pow(std::max(0., distance*MS/(max*MS*scale)), gamma)*(max*MS-slopeMin)+slopeMin;
	return std::min(std::max(value/MS, min), max);
}

double YargReplay::Window::getFront(double length) const
{
	return -std::abs(length/2)*ratio*speed;
}

double YargReplay::Window::getBack(double length) const
{
	return std::abs(length/2)*(2-ratio)*speed;
}

bool YargReplay::read(const QString& path, YargReplay& rReplay, QString* pError)
{
	const auto fail = [&](const QString& error)
	{
		if (pError)
		{
			*pError = error;
		}
		return false;
	};
	QFile file(path);
	if (!file.open(QIODevice::ReadOnly) || file.size()>MAX_SIZE)
	{
		return fail(tr("%1 can not be read").arg(path));
	}
	const QByteArray data = file.readAll();
	const int CHECKSUM_SIZE = 20;
	const char* const TAG = "YAREPLAY";
	if (!data.startsWith(TAG))
	{
		return fail(tr("%1 is not a replay of YARG").arg(path));
	}

	Reader reader(data, qint64(std::strlen(TAG))+CHECKSUM_SIZE);
	const int headerSize = reader.getInt();
	const qint64 frames = reader.getPosition()+std::max(0, headerSize);
	YargReplay replay;
	const int version = reader.getInt();
	reader.skip(4+CHECKSUM_SIZE);
	replay.song = reader.getString();
	replay.artist = reader.getString();
	reader.getString();
	replay.songChecksum = reader.getBytes(CHECKSUM_SIZE);
	reader.skip(8);
	replay.speed = reader.getFloat();
	replay.length = reader.getDouble();
	if (!reader.isOk() || version<MIN_VERSION)
	{
		return fail(tr("%1 comes from a version of YARG which is not supported").arg(path));
	}

	// Some parts change with the editions of YARG, without another version number: they are skipped, and what follows is recognized
	const int MAX_PROFILE_SKIP = 32768;
	const int MAX_SKIP = 64;
	const auto readPlayer = [&](Reader profile, int mode, Player player)
	{
		const bool bElite = mode!=MODE_FOUR_LANES && mode!=MODE_FIVE_LANES;
		for (int skip=0; skip<=MAX_PROFILE_SKIP; ++skip)
		{
			Reader parameters = profile;
			parameters.skip(skip);
			if (!parameters.isOk())
			{
				break;
			}
			if (!readParameters(parameters, version, player))
			{
				continue;
			}
			for (int i=0; i<2*MAX_SKIP; ++i)
			{
				Reader statistics = parameters;
				statistics.skip(i%MAX_SKIP);
				if (!readStatistics(statistics, version, player, i<MAX_SKIP))
				{
					continue;
				}
				for (int j=0; j<MAX_SKIP; ++j)
				{
					Reader hits = statistics;
					hits.skip(j);
					if (readHits(hits, data, bElite, player))
					{
						replay.players.push_back(player);
						return;
					}
				}
			}
		}
	};

	// The presets of the players are before the frames, they are not needed
	for (qint64 position=data.indexOf(FRAME_TAG, frames); position>=0; position=data.indexOf(FRAME_TAG, position+1))
	{
		Reader frame(data, position+qint64(std::strlen(FRAME_TAG)));
		Player player;
		const int mode = readProfile(frame, player);
		if (frame.isOk() && player.instrument>=INSTRUMENT_DRUMS && player.instrument<=INSTRUMENT_FIVE_LANES)
		{
			readPlayer(frame, mode, player);
		}
	}
	if (replay.players.empty())
	{
		return fail(tr("%1 has no drums, or comes from a version of YARG which is not supported").arg(path));
	}
	rReplay = replay;
	return true;
}
