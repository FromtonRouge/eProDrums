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

#include "OpusFile.h"

#include <ogg/ogg.h>
#include <opus/opus.h>

#include <QtCore/QtEndian>

#include <algorithm>
#include <cmath>
#include <cstring>
#include <memory>

namespace
{
	const int FRAME = OpusFile::RATE/50; // 20 ms
	const int MAX_FRAME = 5760;
	const int SERIAL = 1;

	struct Stream
	{
		Stream() {ogg_stream_init(&state, SERIAL);}
		~Stream() {ogg_stream_clear(&state);}
		ogg_stream_state state;
	};

	struct Sync
	{
		Sync() {ogg_sync_init(&state);}
		~Sync() {ogg_sync_clear(&state);}
		ogg_sync_state state;
	};

	typedef std::unique_ptr<OpusDecoder, void(*)(OpusDecoder*)> Decoder;
	typedef std::unique_ptr<OpusEncoder, void(*)(OpusEncoder*)> Encoder;

	template<typename Value>
	void append(QByteArray& rData, Value value)
	{
		const Value little = qToLittleEndian(value);
		rData.append(reinterpret_cast<const char*>(&little), sizeof(little));
	}
}

bool OpusFile::read(const QByteArray& data, std::vector<float>& rSamples)
{
	const int HEAD_SIZE = 19;
	const qsizetype MAX_COUNT = qsizetype(RATE)*CHANNELS*60*20;
	rSamples.clear();
	Sync sync;
	char* pBuffer = ogg_sync_buffer(&sync.state, long(data.size()));
	if (!pBuffer)
	{
		return false;
	}
	std::memcpy(pBuffer, data.constData(), size_t(data.size()));
	ogg_sync_wrote(&sync.state, long(data.size()));

	Stream stream;
	Decoder pDecoder(nullptr, opus_decoder_destroy);
	int packetCount = 0;
	int skip = 0;
	float gain = 1;
	ogg_int64_t end = -1;
	std::vector<float> frame(size_t(MAX_FRAME*CHANNELS));
	ogg_page page;
	int state = 0;
	while ((state = ogg_sync_pageout(&sync.state, &page))!=0)
	{
		if (state<0)
		{
			continue; // Not a page here
		}
		if (packetCount==0)
		{
			ogg_stream_reset_serialno(&stream.state, ogg_page_serialno(&page));
		}
		if (ogg_stream_pagein(&stream.state, &page)!=0)
		{
			continue; // Another stream
		}
		if (ogg_page_eos(&page))
		{
			end = ogg_page_granulepos(&page);
		}
		ogg_packet packet;
		while (ogg_stream_packetout(&stream.state, &packet)==1)
		{
			++packetCount;
			if (packetCount==1)
			{
				if (packet.bytes<HEAD_SIZE || std::memcmp(packet.packet, "OpusHead", 8)!=0 || packet.packet[18]!=0) // Mono or stereo only
				{
					return false;
				}
				skip = qFromLittleEndian<quint16>(packet.packet+10);
				gain = std::pow(10.f, qFromLittleEndian<qint16>(packet.packet+16)/(20.f*256));
				int error = OPUS_OK;
				pDecoder.reset(opus_decoder_create(RATE, CHANNELS, &error));
				if (error!=OPUS_OK)
				{
					return false;
				}
			}
			else if (packetCount>2) // The second one has the tags
			{
				const int count = opus_decode_float(pDecoder.get(), packet.packet, opus_int32(packet.bytes), frame.data(), MAX_FRAME, 0);
				if (count>0 && qsizetype(rSamples.size())<MAX_COUNT)
				{
					rSamples.insert(rSamples.end(), frame.begin(), frame.begin()+count*CHANNELS);
				}
			}
		}
	}
	if (end>=0)
	{
		rSamples.resize(std::min(rSamples.size(), size_t(end)*CHANNELS));
	}
	rSamples.erase(rSamples.begin(), rSamples.begin()+std::min(rSamples.size(), size_t(skip)*CHANNELS));
	for (float& rSample : rSamples)
	{
		rSample *= gain;
	}
	return !rSamples.empty();
}

QByteArray OpusFile::write(const std::vector<float>& samples, int bitRate, const QString& title)
{
	const int MAX_PACKET = 4000;
	int error = OPUS_OK;
	Encoder pEncoder(opus_encoder_create(RATE, CHANNELS, OPUS_APPLICATION_AUDIO, &error), opus_encoder_destroy);
	if (error!=OPUS_OK || opus_encoder_ctl(pEncoder.get(), OPUS_SET_BITRATE(bitRate))!=OPUS_OK)
	{
		return QByteArray();
	}
	opus_int32 skip = 0;
	opus_encoder_ctl(pEncoder.get(), OPUS_GET_LOOKAHEAD(&skip));

	QByteArray result;
	Stream stream;
	const auto flush = [&](bool bAll)
	{
		ogg_page page;
		while (bAll ? ogg_stream_flush(&stream.state, &page) : ogg_stream_pageout(&stream.state, &page))
		{
			result.append(reinterpret_cast<const char*>(page.header), page.header_len);
			result.append(reinterpret_cast<const char*>(page.body), page.body_len);
		}
	};
	ogg_int64_t number = 0;
	const auto add = [&](unsigned char* pData, long size, ogg_int64_t position, bool bLast)
	{
		ogg_packet packet = {};
		packet.packet = pData;
		packet.bytes = size;
		packet.b_o_s = number==0;
		packet.e_o_s = bLast;
		packet.granulepos = position;
		packet.packetno = number++;
		ogg_stream_packetin(&stream.state, &packet);
	};

	QByteArray head("OpusHead");
	append<quint8>(head, 1);
	append<quint8>(head, CHANNELS);
	append<quint16>(head, quint16(skip));
	append<quint32>(head, RATE);
	append<qint16>(head, 0);
	append<quint8>(head, 0);
	add(reinterpret_cast<unsigned char*>(head.data()), long(head.size()), 0, false);
	flush(true);
	QByteArray tags("OpusTags");
	const QByteArray vendor(opus_get_version_string());
	append<quint32>(tags, quint32(vendor.size()));
	tags += vendor;
	const QByteArray comment = "TITLE="+title.toUtf8();
	append<quint32>(tags, 1);
	append<quint32>(tags, quint32(comment.size()));
	tags += comment;
	add(reinterpret_cast<unsigned char*>(tags.data()), long(tags.size()), 0, false);
	flush(true);

	const ogg_int64_t count = ogg_int64_t(samples.size()/CHANNELS);
	const ogg_int64_t frameCount = (count+skip+FRAME-1)/FRAME;
	std::vector<float> frame(size_t(FRAME*CHANNELS));
	std::vector<unsigned char> packet(static_cast<size_t>(MAX_PACKET));
	for (ogg_int64_t i=0; i<frameCount; ++i)
	{
		const size_t begin = std::min(samples.size(), size_t(i*FRAME*CHANNELS));
		const size_t end = std::min(samples.size(), size_t((i+1)*FRAME*CHANNELS));
		std::fill(std::copy(samples.begin()+qsizetype(begin), samples.begin()+qsizetype(end), frame.begin()), frame.end(), 0.f);
		const opus_int32 size = opus_encode_float(pEncoder.get(), frame.data(), FRAME, packet.data(), MAX_PACKET);
		if (size<0)
		{
			return QByteArray();
		}
		const bool bLast = i+1==frameCount;
		add(packet.data(), size, bLast ? count+skip : (i+1)*FRAME, bLast);
		flush(bLast);
	}
	return result;
}
