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

#include "ZipWriter.h"

#include <QtCore/QtEndian>

#include <array>

namespace
{
	const quint16 VERSION(20);			// 2.0: folders and deflate
	const quint16 FLAG_UTF8(0x0800);
	const quint16 STORED(0);
	const quint16 DEFLATED(8);

	template<class T> void append(QByteArray& rData, T value)
	{
		char bytes[sizeof(T)];
		qToLittleEndian(value, bytes);
		rData.append(bytes, sizeof(T));
	}

	quint32 getCrc(const QByteArray& data)
	{
		static const std::array<quint32, 256> TABLE = []()
		{
			std::array<quint32, 256> table;
			for (quint32 i=0; i<256; ++i)
			{
				quint32 value = i;
				for (int bit=0; bit<8; ++bit)
				{
					value = (value & 1) ? (value>>1)^0xEDB88320u : value>>1;
				}
				table[i] = value;
			}
			return table;
		}();
		quint32 crc = 0xFFFFFFFFu;
		for (const char c : data)
		{
			crc = TABLE[(crc^quint8(c)) & 0xFF]^(crc>>8);
		}
		return crc^0xFFFFFFFFu;
	}
}

void ZipWriter::add(const QString& name, const QByteArray& data, const QDateTime& date)
{
	// qCompress() adds the size (4 bytes) and the header of zlib (2 bytes) before the data, and a checksum (4 bytes) after
	const QByteArray& zlib = data.isEmpty() ? QByteArray() : qCompress(data);
	const bool bDeflated = zlib.size()>10 && zlib.size()-10<data.size();
	const QByteArray& content = bDeflated ? zlib.mid(6, zlib.size()-10) : data;

	const QByteArray& utf8 = name.toUtf8();
	const QDate& day = date.date();
	const QTime& time = date.time();

	QByteArray header; // Same fields in the directory
	append(header, VERSION);
	append(header, FLAG_UTF8);
	append(header, bDeflated ? DEFLATED : STORED);
	append(header, quint16(time.hour()<<11 | time.minute()<<5 | time.second()/2));
	append(header, quint16((day.year()-1980)<<9 | day.month()<<5 | day.day()));
	append(header, getCrc(data));
	append(header, quint32(content.size()));
	append(header, quint32(data.size()));
	append(header, quint16(utf8.size()));
	append(header, quint16(0)); // Extra field

	_directory.append("PK\x01\x02", 4);
	append(_directory, VERSION);
	_directory.append(header);
	append(_directory, quint16(0)); // Comment
	append(_directory, quint16(0)); // Disk
	append(_directory, quint16(0)); // Attributes
	append(_directory, quint32(0));
	append(_directory, quint32(_data.size()));
	_directory.append(utf8);

	_data.append("PK\x03\x04", 4);
	_data.append(header);
	_data.append(utf8);
	_data.append(content);
	++_count;
}

QByteArray ZipWriter::finish()
{
	const quint32 begin = quint32(_data.size());
	_data.append(_directory);
	_data.append("PK\x05\x06", 4);
	append(_data, quint16(0)); // Disks
	append(_data, quint16(0));
	append(_data, quint16(_count));
	append(_data, quint16(_count));
	append(_data, quint32(_directory.size()));
	append(_data, begin);
	append(_data, quint16(0)); // Comment
	return _data;
}
