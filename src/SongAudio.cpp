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

#include "SongAudio.h"
#include "SngFile.h"
#include "SongChart.h"

#include <QtCore/QDir>
#include <QtCore/QFile>
#include <QtCore/QFileInfo>
#include <QtCore/QtEndian>

#include <ogg/ogg.h>
#include <opus.h>
#include <vorbis/vorbisfile.h>

#include <algorithm>
#include <cmath>
#include <cstring>

namespace
{
	const int BLOCK = 4096;					// Frames read at once
	const qint64 MAX_INI_SIZE = 1<<20;
	const qint64 MAX_HEAD_SIZE = 1<<16;		// The first section of a chart file is at its beginning

	// As in YARG, without the drums and the crowd
	const char* const NAMES[] = {"song", "guitar", "bass", "rhythm", "keys", "vocals", "vocals_1", "vocals_2"};
	const char* const DRUMS[] = {"drums", "drums_1", "drums_2", "drums_3", "drums_4"};
	const char* const FORMATS[] = {"opus", "ogg", "mp3", "wav", "flac"};

	/// The first format which exists, as YARG does
	template<class Exists>
	QString findFormat(const QString& name, const Exists& exists)
	{
		for (const char* pFormat : FORMATS)
		{
			const QString file = name+"."+pFormat;
			if (exists(file))
			{
				return file;
			}
		}
		return QString();
	}

	/// "delay" in ms or "delay_seconds" of song.ini, in s
	double readDelay(const QString& ini)
	{
		double seconds = 0;
		for (const QString& line : ini.split('\n'))
		{
			const QString key = line.section('=', 0, 0).trimmed().toLower();
			const double value = line.section('=', 1).trimmed().toDouble();
			if (key=="delay" && value!=0)
			{
				return value/1000;
			}
			seconds = key=="delay_seconds" ? value : seconds;
		}
		return seconds;
	}

	/// "Offset" of the section [Song] of a chart file, in s: YARG takes it as "delay_seconds" when song.ini gives no delay
	double readChartOffset(const QByteArray& head)
	{
		const QString text = SongChart::decode(head);
		const qsizetype begin = text.indexOf("[Song]");
		const qsizetype end = begin<0 ? -1 : text.indexOf('}', begin);
		for (const QString& line : text.mid(std::max<qsizetype>(0, begin), end<0 ? 0 : end-begin).split('\n'))
		{
			if (line.section('=', 0, 0).trimmed()=="Offset")
			{
				return line.section('=', 1).trimmed().remove('"').toDouble();
			}
		}
		return 0;
	}

	QByteArray readHead(const QString& path, qint64 size)
	{
		QFile file(path);
		return file.open(QIODevice::ReadOnly) ? file.read(size) : QByteArray();
	}

	/// Mono or more channels to stereo: the first two channels of a file with more of them
	void toStereo(float** pChannels, int channelCount, int frameCount, float* pSamples)
	{
		const float* pLeft = pChannels[0];
		const float* pRight = pChannels[channelCount>1 ? 1 : 0];
		for (int i=0; i<frameCount; ++i)
		{
			pSamples[2*i] = pLeft[i];
			pSamples[2*i+1] = pRight[i];
		}
	}

	class VorbisReader : public SongAudio::Reader
	{
	public:
		explicit VorbisReader(const QString& path):_pFile(SngFile::openDevice(path)), _bOpen(false), _rate(0), _channelCount(0)
		{
			if (!_pFile)
			{
				return;
			}
			const ov_callbacks callbacks = {&VorbisReader::onRead, &VorbisReader::onSeek, nullptr, &VorbisReader::onTell};
			_bOpen = ov_open_callbacks(_pFile.get(), &_vorbis, nullptr, 0, callbacks)==0;
			if (_bOpen)
			{
				const vorbis_info* pInfo = ov_info(&_vorbis, -1);
				_rate = pInfo ? int(pInfo->rate) : 0;
				_channelCount = pInfo ? pInfo->channels : 0;
			}
		}

		virtual ~VorbisReader()
		{
			if (_bOpen)
			{
				ov_clear(&_vorbis);
			}
		}

		bool isOpen() const {return _bOpen && _rate>0 && _channelCount>0;}
		virtual int getRate() const {return _rate;}
		virtual bool seek(long long frame) {return ov_pcm_seek(&_vorbis, ogg_int64_t(std::max(0LL, frame)))==0;}

		virtual int read(float* pSamples, int frameCount)
		{
			int count = 0;
			while (count<frameCount)
			{
				float** pChannels = nullptr;
				int section = 0;
				const long read = ov_read_float(&_vorbis, &pChannels, frameCount-count, &section);
				if (read==OV_HOLE)
				{
					continue; // Damaged part: the next one is read
				}
				if (read<=0)
				{
					break;
				}
				const vorbis_info* pInfo = ov_info(&_vorbis, section);
				toStereo(pChannels, pInfo ? pInfo->channels : _channelCount, int(read), pSamples+2*count);
				count += int(read);
			}
			return count;
		}

	private:
		static size_t onRead(void* pData, size_t size, size_t count, void* pSource)
		{
			const qint64 read = static_cast<QIODevice*>(pSource)->read(static_cast<char*>(pData), qint64(size*count));
			return read>0 && size>0 ? size_t(read)/size : 0;
		}

		static int onSeek(void* pSource, ogg_int64_t offset, int origin)
		{
			QIODevice* pFile = static_cast<QIODevice*>(pSource);
			const qint64 base = origin==SEEK_SET ? 0 : origin==SEEK_CUR ? pFile->pos() : pFile->size();
			return pFile->seek(base+offset) ? 0 : -1;
		}

		static long onTell(void* pSource) {return long(static_cast<QIODevice*>(pSource)->pos());}

		std::unique_ptr<QIODevice>			_pFile;
		OggVorbis_File	_vorbis;
		bool			_bOpen;
		int				_rate;
		int				_channelCount;
	};

	/**
	 * Opus in an Ogg file, see OpusFile. A jump reads the file again from its beginning without decoding it: only the last pages before the place are decoded.
	 */
	class OpusReader : public SongAudio::Reader
	{
	public:
		explicit OpusReader(const QString& path):_pFile(SngFile::openDevice(path)), _pDecoder(nullptr), _bOpen(false), _preSkip(0), _gain(1), _packetCount(0), _position(0), _target(0), _bEnd(false)
		{
			ogg_sync_init(&_sync);
			ogg_stream_init(&_stream, 0);
			if (_pFile && _pFile->peek(4)=="OggS") // Another kind of file is not read until its end to know it
			{
				int error = OPUS_OK;
				_pDecoder = opus_decoder_create(SongAudio::RATE, SongAudio::CHANNELS, &error);
				_bOpen = error==OPUS_OK && seek(0) && fill() && _packetCount>0;
			}
		}

		virtual ~OpusReader()
		{
			if (_pDecoder)
			{
				opus_decoder_destroy(_pDecoder);
			}
			ogg_stream_clear(&_stream);
			ogg_sync_clear(&_sync);
		}

		bool isOpen() const {return _bOpen;}
		virtual int getRate() const {return SongAudio::RATE;}

		virtual bool seek(long long frame)
		{
			if (!_pDecoder || !_pFile->seek(0))
			{
				return false;
			}
			ogg_sync_reset(&_sync);
			ogg_stream_reset(&_stream);
			opus_decoder_ctl(_pDecoder, OPUS_RESET_STATE);
			_packetCount = 0;
			_position = 0;
			_target = std::max(0LL, frame);
			_bEnd = false;
			_decoded.clear();
			return true;
		}

		virtual int read(float* pSamples, int frameCount)
		{
			int count = 0;
			while (count<frameCount)
			{
				if (_decoded.empty() && !fill())
				{
					break;
				}
				const int copied = std::min(frameCount-count, int(_decoded.size()/2));
				std::copy(_decoded.begin(), _decoded.begin()+2*copied, pSamples+2*count);
				_decoded.erase(_decoded.begin(), _decoded.begin()+2*copied);
				count += copied;
			}
			return count;
		}

	private:
		/// Decodes the next page which has something to play. @return false at the end of the file
		bool fill()
		{
			const int HEAD_SIZE = 19;
			const int MAX_FRAME = 5760;			// 120 ms
			const long long PRE_ROLL = 3840;	// 80 ms: the decoder needs them after a jump
			const long READ_SIZE = 16384;
			std::vector<float> frame(size_t(MAX_FRAME)*2);
			while (_decoded.empty() && !_bEnd)
			{
				ogg_page page;
				const int state = ogg_sync_pageout(&_sync, &page);
				if (state==0)
				{
					char* pBuffer = ogg_sync_buffer(&_sync, READ_SIZE);
					const qint64 read = pBuffer ? _pFile->read(pBuffer, READ_SIZE) : 0;
					if (read<=0)
					{
						_bEnd = true;
						break;
					}
					ogg_sync_wrote(&_sync, long(read));
					continue;
				}
				if (state<0)
				{
					continue; // Not a page here
				}
				if (_packetCount==0)
				{
					ogg_stream_reset_serialno(&_stream, ogg_page_serialno(&page));
				}
				if (ogg_stream_pagein(&_stream, &page)!=0)
				{
					continue; // Another stream
				}

				// A page far before the place is not decoded
				const ogg_int64_t end = ogg_page_granulepos(&page);
				const bool bSkipped = _packetCount>=2 && end>=0 && end-_preSkip<_target-PRE_ROLL;
				ogg_packet packet;
				while (ogg_stream_packetout(&_stream, &packet)==1)
				{
					++_packetCount;
					if (_packetCount==1)
					{
						if (packet.bytes<HEAD_SIZE || std::memcmp(packet.packet, "OpusHead", 8)!=0 || packet.packet[18]!=0) // Mono or stereo only
						{
							_bEnd = true;
							_packetCount = 0;
							return false;
						}
						_preSkip = qFromLittleEndian<quint16>(packet.packet+10);
						_gain = std::pow(10.f, qFromLittleEndian<qint16>(packet.packet+16)/(20.f*256));
						_position = -_preSkip;
					}
					else if (_packetCount>2 && !bSkipped) // The second one has the tags
					{
						const int count = opus_decode_float(_pDecoder, packet.packet, opus_int32(packet.bytes), frame.data(), MAX_FRAME, 0);
						for (int i=0; i<count; ++i, ++_position)
						{
							if (_position>=_target)
							{
								_decoded.push_back(_gain*frame[2*size_t(i)]);
								_decoded.push_back(_gain*frame[2*size_t(i)+1]);
							}
						}
					}
				}
				if (bSkipped)
				{
					_position = end-_preSkip;
				}
				else if (ogg_page_eos(&page) && end>=0)
				{
					// The last page says where the sound really ends
					const long long extra = _position-(end-_preSkip);
					if (extra>0)
					{
						_decoded.resize(_decoded.size()-2*size_t(std::min<long long>(extra, (long long)(_decoded.size()/2))));
					}
					_bEnd = true;
				}
			}
			return !_decoded.empty();
		}

		std::unique_ptr<QIODevice>				_pFile;
		ogg_sync_state		_sync;
		ogg_stream_state	_stream;
		OpusDecoder*		_pDecoder;
		bool				_bOpen;
		int					_preSkip;
		float				_gain;
		int					_packetCount;
		long long			_position;	///< Of the next decoded frame
		long long			_target;	///< The frames before it are not kept
		bool				_bEnd;
		std::vector<float>	_decoded;
	};

	/// wav, flac and mp3, at RATE
	class OtherReader : public SongAudio::Reader
	{
	public:
		explicit OtherReader(const QString& path):_pFile(SngFile::openDevice(path))
		{
			if (_pFile)
			{
				AudioOutput::Source source;
				source.read = [this](void* pData, size_t size) {return size_t(std::max<qint64>(0, _pFile->read(static_cast<char*>(pData), qint64(size))));};
				source.seek = [this](long long offset, int origin) {return _pFile->seek((origin==0 ? 0 : origin==1 ? _pFile->pos() : _pFile->size())+offset);};
				_pStream = AudioOutput::open(source);
			}
		}

		bool isOpen() const {return _pStream!=nullptr;}
		virtual int getRate() const {return SongAudio::RATE;}
		virtual bool seek(long long frame) {return _pStream->seek(frame);}
		virtual int read(float* pSamples, int frameCount) {return _pStream->read(pSamples, frameCount);}

	private:
		std::unique_ptr<QIODevice>									_pFile;
		std::unique_ptr<AudioOutput::Stream>	_pStream;
	};

	template<typename Type>
	std::unique_ptr<SongAudio::Reader> create(const QString& path)
	{
		std::unique_ptr<Type> pReader(new Type(path));
		return pReader->isOpen() ? std::unique_ptr<SongAudio::Reader>(std::move(pReader)) : std::unique_ptr<SongAudio::Reader>();
	}
}

SongAudio::Files SongAudio::find(const QString& songPath)
{
	Files files;
	const QDir dir(songPath);
	SngFile song(songPath);
	const bool bSong = SngFile::isSong(songPath) && song.open();
	if (songPath.isEmpty() || (!bSong && !QFileInfo(songPath).isDir()))
	{
		return files;
	}
	const auto exists = [&](const QString& name) {return bSong ? song.contains(name) : QFileInfo(dir.filePath(name)).isFile();};
	for (const char* pName : NAMES)
	{
		const QString name = findFormat(pName, exists);
		if (!name.isEmpty())
		{
			files.paths << dir.filePath(name); // In a song in one file too: see SngFile::openDevice()
		}
	}
	for (const char* pName : DRUMS)
	{
		const QString name = findFormat(pName, exists);
		if (!name.isEmpty())
		{
			files.drumPaths << dir.filePath(name);
		}
	}
	if (files.paths.isEmpty())
	{
		files.drumPaths.clear(); // Not a song to play with
		return files;
	}

	files.delay = readDelay(bSong ? song.getIni() : SongChart::decode(readHead(dir.filePath("song.ini"), MAX_INI_SIZE)));
	if (files.delay==0 && !exists("notes.mid") && !exists("notes.midi"))
	{
		files.delay = readChartOffset(bSong ? song.read("notes.chart").left(MAX_HEAD_SIZE) : readHead(dir.filePath("notes.chart"), MAX_HEAD_SIZE));
	}
	return files;
}

std::unique_ptr<SongAudio::Reader> SongAudio::openFile(const QString& path)
{
	// The name does not always tell the truth: an ".ogg" file can contain Opus
	std::unique_ptr<Reader> pReader = create<VorbisReader>(path);
	pReader = pReader ? std::move(pReader) : create<OpusReader>(path);
	return pReader ? std::move(pReader) : create<OtherReader>(path);
}

SongAudio::SongAudio():_silence(0)
{
}

SongAudio::~SongAudio()
{
}

bool SongAudio::open(const QStringList& paths)
{
	_tracks.clear();
	for (const QString& path : paths)
	{
		Track track;
		track.pReader = openFile(path);
		if (track.pReader && track.pReader->getRate()>0)
		{
			if (track.pReader->getRate()!=RATE)
			{
				track.pResampler.reset(new AudioOutput::Resampler(CHANNELS, track.pReader->getRate(), RATE));
			}
			_tracks.push_back(std::move(track));
		}
	}
	seek(0);
	return !_tracks.empty();
}

void SongAudio::seek(double time)
{
	_silence = time<0 ? std::llround(-time*RATE) : 0;
	for (Track& rTrack : _tracks)
	{
		rTrack.seek(std::max(0., time));
	}
}

void SongAudio::read(float* pSamples, int frameCount)
{
	std::fill(pSamples, pSamples+size_t(frameCount)*CHANNELS, 0.f);
	const int silent = int(std::min<long long>(_silence, frameCount));
	_silence -= silent;
	const int count = frameCount-silent;
	if (count<=0)
	{
		return;
	}
	_buffer.resize(size_t(count)*CHANNELS);
	float* pOut = pSamples+size_t(silent)*CHANNELS;
	for (Track& rTrack : _tracks)
	{
		rTrack.read(_buffer.data(), count);
		for (size_t i=0; i<_buffer.size(); ++i)
		{
			pOut[i] += _buffer[i];
		}
	}
}

void SongAudio::Track::seek(double time)
{
	bEnd = !pReader->seek(std::llround(time*pReader->getRate()));
	input.clear();
	used = 0;
	if (pResampler)
	{
		pResampler->reset();
	}
}

void SongAudio::Track::read(float* pSamples, int frameCount)
{
	std::fill(pSamples, pSamples+size_t(frameCount)*CHANNELS, 0.f);
	if (!pResampler)
	{
		if (!bEnd)
		{
			bEnd = pReader->read(pSamples, frameCount)<frameCount;
		}
		return;
	}
	int count = 0;
	while (count<frameCount)
	{
		if (used>=input.size()/CHANNELS)
		{
			if (bEnd)
			{
				break;
			}
			input.resize(size_t(BLOCK)*CHANNELS);
			const int read = pReader->read(input.data(), BLOCK);
			bEnd = read<BLOCK;
			input.resize(size_t(read)*CHANNELS);
			used = 0;
			if (read==0)
			{
				break;
			}
		}
		int given = int(input.size()/CHANNELS-used);
		const int written = pResampler->process(input.data()+used*CHANNELS, given, pSamples+size_t(count)*CHANNELS, frameCount-count);
		used += size_t(given);
		count += written;
		if (given==0 && written==0)
		{
			break; // Nothing more can be done
		}
	}
}
