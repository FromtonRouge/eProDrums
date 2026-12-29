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

#include "ConFile.h"

#include <QtCore/QFileInfo>

#include <algorithm>

namespace
{
	const int BLOCK_SIZE = 0x1000;
	const int FIRST_BLOCK = 0xC000;			// Position in the file
	const int BLOCKS_PER_TABLE = 170;
	const int ENTRY_SIZE = 0x40;			// In the list of the files
	const int TABLE_ENTRY_SIZE = 0x18;		// In the tables of the blocks
	const int MAX_LIST_BLOCKS = 256;
	const int MAX_FILE_SIZE = 64*1024*1024;	// Only the notes are read, not the music

	int getNumber(const QByteArray& data, int position, int size, bool bBigEndian)
	{
		int result = 0;
		for (int i=0; i<size; ++i)
		{
			result |= int(quint8(data[position+i]))<<(8*(bBigEndian ? size-1-i : i));
		}
		return result;
	}
}

ConFile::ConFile(const QString& path):_file(path), _shift(0)
{
}

bool ConFile::open()
{
	const int HEADER_SIZE = 0x381;
	_entries.clear();
	if (_file.isOpen() || !_file.open(QIODevice::ReadOnly))
	{
		return false;
	}
	const QByteArray header = _file.read(HEADER_SIZE);
	if (header.size()<HEADER_SIZE || !(header.startsWith("CON ") || header.startsWith("LIVE") || header.startsWith("PIRS")))
	{
		_file.close();
		return false;
	}
	_shift = ((getNumber(header, 0x340, 4, true)+0xFFF)&0xF000)==0xB000 ? 0 : 1;

	// As in YARG: the blocks of the list follow each other
	const int count = std::min(getNumber(header, 0x37C, 2, false), MAX_LIST_BLOCKS);
	_file.seek(getPosition(getNumber(header, 0x37E, 3, false)));
	const QByteArray list = _file.read(qint64(count)*BLOCK_SIZE);
	for (int position=0; position+ENTRY_SIZE<=list.size() && list[position]!=0; position+=ENTRY_SIZE)
	{
		const int NAME_SIZE = 0x28;
		const int flags = quint8(list[position+NAME_SIZE]);
		const int parent = getNumber(list, position+0x32, 2, true);
		const int NO_PARENT = 0x8000;
		QString directory;
		if (parent<NO_PARENT)
		{
			if (parent>=int(_entries.size()))
			{
				break; // Damaged
			}
			directory = _entries[size_t(parent)].name+"/";
		}
		_entries.push_back({directory+QString::fromUtf8(list.mid(position, std::min(flags&0x3F, NAME_SIZE))), (flags&0x80)!=0, (flags&0x40)!=0,
			getNumber(list, position+0x2F, 3, false), getNumber(list, position+0x34, 4, true)});
	}
	return !_entries.empty();
}

QStringList ConFile::getMidiNames() const
{
	QStringList names;
	for (const Entry& entry : _entries)
	{
		if (!entry.bDirectory && entry.name.startsWith("songs/") && entry.name.endsWith(".mid", Qt::CaseInsensitive))
		{
			names << entry.name;
		}
	}
	return names;
}

QByteArray ConFile::read(const QString& name)
{
	const auto it = std::find_if(_entries.begin(), _entries.end(), [&name](const Entry& entry) {return !entry.bDirectory && entry.name==name;});
	if (it==_entries.end() || it->size<=0 || it->size>MAX_FILE_SIZE)
	{
		return QByteArray();
	}
	QByteArray data;
	int block = it->start;
	while (data.size()<it->size)
	{
		const int size = std::min(BLOCK_SIZE, it->size-int(data.size()));
		if (!_file.seek(getPosition(block)))
		{
			return QByteArray();
		}
		const QByteArray part = _file.read(size);
		if (part.size()<size)
		{
			return QByteArray();
		}
		data += part;
		block = it->bContiguous ? block+1 : getNextBlock(block);
	}
	return data;
}

/**
 * A table is before each group of 170 blocks, another one before each group of 170 tables.
 */
qint64 ConFile::getPosition(int block) const
{
	qint64 tables = 0;
	if (block>=BLOCKS_PER_TABLE)
	{
		tables += qint64(block/BLOCKS_PER_TABLE+1)<<_shift;
		const int group = BLOCKS_PER_TABLE*BLOCKS_PER_TABLE;
		tables += block>=group ? qint64(block/group+1)<<_shift : 0;
	}
	return FIRST_BLOCK+(tables+block)*BLOCK_SIZE;
}

int ConFile::getNextBlock(int block)
{
	const int index = block%BLOCKS_PER_TABLE;
	const int NEXT_POSITION = 0x15;
	const int NEXT_SIZE = 3;
	_file.seek(getPosition(block)-qint64(index+1)*BLOCK_SIZE+index*TABLE_ENTRY_SIZE+NEXT_POSITION);
	const QByteArray next = _file.read(NEXT_SIZE);
	return next.size()==NEXT_SIZE ? getNumber(next, 0, NEXT_SIZE, true) : block;
}

QString ConFile::split(const QString& path, QString& rName)
{
	rName.clear();
	const QString clean = QString(path).replace('\\', '/');
	if (QFileInfo(clean).isFile())
	{
		return clean;
	}
	for (int position=clean.lastIndexOf("/songs/"); position>0; position=clean.lastIndexOf("/songs/", position-1))
	{
		if (QFileInfo(clean.left(position)).isFile())
		{
			rName = clean.mid(position+1);
			return clean.left(position);
		}
	}
	return QString();
}
