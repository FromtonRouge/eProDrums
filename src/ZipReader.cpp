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

#include "ZipReader.h"

#include <QtCore/QCoreApplication>
#include <QtCore/QStringList>
#include <QtCore/QtEndian>

#include <boost/iostreams/copy.hpp>
#include <boost/iostreams/device/array.hpp>
#include <boost/iostreams/device/back_inserter.hpp>
#include <boost/iostreams/filter/zlib.hpp>
#include <boost/iostreams/filtering_stream.hpp>

#include <array>
#include <exception>
#include <string>

namespace
{
	const qsizetype END_SIZE = 22;				// Without its comment
	const qsizetype MAX_COMMENT_SIZE = 0xFFFF;
	const qsizetype ENTRY_SIZE = 46;			// In the directory, without the name
	const qsizetype LOCAL_SIZE = 30;
	const quint16 STORED(0);
	const quint16 DEFLATED(8);
	const quint16 FLAG_ENCRYPTED(0x0001);
	const quint32 NO_SIZE(0xFFFFFFFFu);			// The size is somewhere else: archives of more than 4 GB

	QString tr(const char* szText) {return QCoreApplication::translate("ZipReader", szText);}

	template<class T> T get(const QByteArray& data, qsizetype position)
	{
		return qFromLittleEndian<T>(data.constData()+position);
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

	/// @return false if the file would not stay in the folder where the archive is extracted
	bool isSafe(const QString& name)
	{
		if (name.isEmpty() || name.startsWith('/') || name.contains('\\') || name.contains(':') || name.contains(QChar(0)))
		{
			return false;
		}
		for (const QString& part : name.split('/'))
		{
			if (part.isEmpty() || part=="." || part==".." || part.endsWith('.') || part.endsWith(' '))
			{
				return false;
			}
		}
		return true;
	}

	/// @return false if the data are damaged
	bool inflate(const QByteArray& data, qint64 size, QByteArray& rContent)
	{
		try
		{
			boost::iostreams::zlib_params params;
			params.noheader = true;
			std::string content;
			content.reserve(size_t(size));
			boost::iostreams::filtering_istream stream;
			stream.push(boost::iostreams::zlib_decompressor(params));
			stream.push(boost::iostreams::array_source(data.constData(), size_t(data.size())));

			// Not more than what is announced: a small archive can not fill the memory
			char buffer[65536];
			while (stream.read(buffer, sizeof(buffer)) || stream.gcount()>0)
			{
				content.append(buffer, size_t(stream.gcount()));
				if (qint64(content.size())>size)
				{
					return false;
				}
			}
			rContent = QByteArray(content.data(), qsizetype(content.size()));
			return true;
		}
		catch (const std::exception&)
		{
			return false;
		}
	}
}

QString ZipReader::read(const QByteArray& zip, Files& rFiles, qint64 maxSize)
{
	rFiles.clear();
	const QString damaged = tr("This file is not a zip archive, or it is damaged.");

	// The directory is at the end, before a comment
	qsizetype end = -1;
	for (qsizetype position=zip.size()-END_SIZE; position>=0 && position>=zip.size()-END_SIZE-MAX_COMMENT_SIZE; --position)
	{
		if (zip.mid(position, 4)==QByteArray("PK\x05\x06", 4))
		{
			end = position;
			break;
		}
	}
	if (end<0)
	{
		return damaged;
	}
	const int count = get<quint16>(zip, end+10);
	const quint32 directorySize = get<quint32>(zip, end+12);
	qsizetype position = get<quint32>(zip, end+16);
	if (count==0xFFFF || directorySize==NO_SIZE || quint32(position)==NO_SIZE)
	{
		return tr("This archive is too big.");
	}
	if (position+qsizetype(directorySize)>end)
	{
		return damaged;
	}

	Files files;
	qint64 total = 0;
	for (int i=0; i<count; ++i)
	{
		if (position+ENTRY_SIZE>end || zip.mid(position, 4)!=QByteArray("PK\x01\x02", 4))
		{
			return damaged;
		}
		const quint16 flags = get<quint16>(zip, position+8);
		const quint16 method = get<quint16>(zip, position+10);
		const quint32 crc = get<quint32>(zip, position+16);
		const quint32 packedSize = get<quint32>(zip, position+20);
		const quint32 size = get<quint32>(zip, position+24);
		const qsizetype nameSize = get<quint16>(zip, position+28);
		const qsizetype extraSize = get<quint16>(zip, position+30);
		const qsizetype commentSize = get<quint16>(zip, position+32);
		const qsizetype local = get<quint32>(zip, position+42);
		if (position+ENTRY_SIZE+nameSize+extraSize+commentSize>end)
		{
			return damaged;
		}
		const QString name = QString::fromUtf8(zip.mid(position+ENTRY_SIZE, nameSize));
		position += ENTRY_SIZE+nameSize+extraSize+commentSize;
		if (name.endsWith('/') && size==0)
		{
			continue; // A folder
		}
		if (!isSafe(name))
		{
			return tr("This archive has a file with a name which is not allowed: %1").arg(name);
		}
		if (flags & FLAG_ENCRYPTED)
		{
			return tr("This archive is protected by a password.");
		}
		if (packedSize==NO_SIZE || size==NO_SIZE || quint32(local)==NO_SIZE || (total += size)>maxSize)
		{
			return tr("This archive is too big.");
		}
		if (method!=STORED && method!=DEFLATED)
		{
			return tr("%1 is compressed with a method which is not known.").arg(name);
		}
		if (local+LOCAL_SIZE>end || zip.mid(local, 4)!=QByteArray("PK\x03\x04", 4))
		{
			return damaged;
		}
		const qsizetype data = local+LOCAL_SIZE+get<quint16>(zip, local+26)+get<quint16>(zip, local+28);
		if (data+qsizetype(packedSize)>end)
		{
			return damaged;
		}
		QByteArray content = zip.mid(data, packedSize);
		if ((method==DEFLATED && !inflate(zip.mid(data, packedSize), size, content)) || quint32(content.size())!=size || getCrc(content)!=crc)
		{
			return tr("%1 is damaged in this archive.").arg(name);
		}
		files.push_back(std::make_pair(name, content));
	}
	rFiles = files;
	return QString();
}
