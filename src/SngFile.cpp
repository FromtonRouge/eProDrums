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

#include "SngFile.h"

#include <QtCore/QFileInfo>

#include <algorithm>

namespace
{
	const char* const TAG = "SNGPKG";
	const int TAG_SIZE = 6;
	const int VERSION_SIZE = 4;
	const int KEY_COUNT = 16;
	const int NUMBER_SIZE = 8;
	const qint64 MAX_HEADER_SIZE = 16*1024*1024; // Texts, or list of the files

	/// Little endian
	qint64 getNumber(const QByteArray& data, qsizetype position, int size)
	{
		quint64 result = 0;
		for (int i=0; i<size; ++i)
		{
			result |= quint64(quint8(data[position+i]))<<(8*i);
		}
		return qint64(result);
	}

	/// @param offset Place of the first byte in its file
	void unmask(char* pData, qint64 size, qint64 offset, const QByteArray& keys)
	{
		for (qint64 i=0; i<size; ++i)
		{
			const qint64 place = offset+i;
			pData[i] = char(quint8(pData[i])^quint8(keys[place%KEY_COUNT])^quint8(place));
		}
	}

	/// A list written as its size in bytes, the count of its items, then the items
	bool readList(QFile& rFile, QByteArray& rData, qint64& rCount)
	{
		const QByteArray size = rFile.read(NUMBER_SIZE);
		const qint64 length = size.size()==NUMBER_SIZE ? getNumber(size, 0, NUMBER_SIZE) : -1;
		if (length<NUMBER_SIZE || length>MAX_HEADER_SIZE)
		{
			return false;
		}
		rData = rFile.read(length);
		rCount = rData.size()==length ? getNumber(rData, 0, NUMBER_SIZE) : -1;
		return rCount>=0 && rCount<=length;
	}

	/// One file of a song
	class Part : public QIODevice
	{
	public:
		Part(const QString& path, qint64 position, qint64 size, const QByteArray& keys):_file(path), _position(position), _size(size), _keys(keys) {}

		virtual bool open(OpenMode mode)
		{
			return mode==ReadOnly && _file.open(ReadOnly) && QIODevice::open(ReadOnly|Unbuffered); // The file has its own buffer
		}

		virtual bool isSequential() const {return false;}
		virtual qint64 size() const {return _size;}

	protected:
		virtual qint64 readData(char* pData, qint64 maxSize)
		{
			const qint64 offset = pos();
			const qint64 count = std::min(maxSize, _size-offset);
			if (count<=0)
			{
				return 0;
			}
			if (_file.pos()!=_position+offset && !_file.seek(_position+offset))
			{
				return -1;
			}
			const qint64 read = _file.read(pData, count);
			unmask(pData, std::max<qint64>(0, read), offset, _keys);
			return read;
		}

		virtual qint64 writeData(const char*, qint64) {return -1;}

	private:
		QFile		_file;
		qint64		_position;
		qint64		_size;
		QByteArray	_keys;
	};
}

SngFile::SngFile(const QString& path):_file(path)
{
}

bool SngFile::open()
{
	_entries.clear();
	_texts.clear();
	if (_file.isOpen() || !_file.open(QIODevice::ReadOnly))
	{
		return false;
	}
	const QByteArray head = _file.read(TAG_SIZE+VERSION_SIZE+KEY_COUNT);
	if (head.size()!=TAG_SIZE+VERSION_SIZE+KEY_COUNT || !head.startsWith(TAG))
	{
		return false;
	}
	_keys = head.mid(TAG_SIZE+VERSION_SIZE);

	// Lines of song.ini: sizes on 4 bytes
	const int TEXT_SIZE = 4;
	QByteArray data;
	qint64 count = 0;
	if (!readList(_file, data, count))
	{
		return false;
	}
	qsizetype position = NUMBER_SIZE;
	for (qint64 i=0; i<count; ++i)
	{
		QString texts[2];
		for (QString& rText : texts)
		{
			const qint64 size = position+TEXT_SIZE<=data.size() ? qint32(getNumber(data, position, TEXT_SIZE)) : -1;
			position += TEXT_SIZE;
			if (size<0 || position+size>data.size())
			{
				return false;
			}
			rText = QString::fromUtf8(data.constData()+position, size);
			position += size;
		}
		_texts.push_back(std::make_pair(texts[0], texts[1]));
	}

	// Files: the size of the name on 1 byte
	if (!readList(_file, data, count))
	{
		return false;
	}
	position = NUMBER_SIZE;
	for (qint64 i=0; i<count; ++i)
	{
		const int nameSize = position<data.size() ? quint8(data[position]) : -1;
		++position;
		if (nameSize<0 || position+nameSize+2*NUMBER_SIZE>data.size())
		{
			return false;
		}
		const QString name = QString::fromUtf8(data.constData()+position, nameSize).toLower();
		position += nameSize;
		Entry entry;
		entry.size = getNumber(data, position, NUMBER_SIZE);
		entry.position = getNumber(data, position+NUMBER_SIZE, NUMBER_SIZE);
		position += 2*NUMBER_SIZE;
		if (entry.size<0 || entry.position<0 || entry.size>_file.size() || entry.position>_file.size()-entry.size)
		{
			return false;
		}
		_entries[name] = entry;
	}
	return true;
}

QStringList SngFile::getNames() const
{
	QStringList names;
	for (const auto& rEntry : _entries)
	{
		names << rEntry.first;
	}
	return names;
}

QString SngFile::findNotes() const
{
	for (const char* szName : {"notes.mid", "notes.midi", "notes.chart"})
	{
		if (contains(szName))
		{
			return szName;
		}
	}
	return QString();
}

QByteArray SngFile::read(const QString& name, qint64 maxSize)
{
	const auto it = _entries.find(name.toLower());
	if (it==_entries.end() || it->second.size>maxSize || !_file.seek(it->second.position))
	{
		return QByteArray();
	}
	QByteArray data = _file.read(it->second.size);
	if (data.size()!=it->second.size)
	{
		return QByteArray();
	}
	unmask(data.data(), data.size(), 0, _keys);
	return data;
}

QString SngFile::getIni() const
{
	QString text = "[song]\n";
	for (const auto& rText : _texts)
	{
		text += QString(rText.first).replace('\n', ' ')+" = "+QString(rText.second).replace('\n', ' ')+"\n";
	}
	return text;
}

std::unique_ptr<QIODevice> SngFile::openFile(const QString& name) const
{
	const auto it = _entries.find(name.toLower());
	std::unique_ptr<QIODevice> pPart(it!=_entries.end() ? new Part(_file.fileName(), it->second.position, it->second.size, _keys) : nullptr);
	return pPart && pPart->open(QIODevice::ReadOnly) ? std::move(pPart) : nullptr;
}

bool SngFile::isSong(const QString& path)
{
	return path.endsWith(".sng", Qt::CaseInsensitive) && QFileInfo(path).isFile();
}

QString SngFile::split(const QString& path, QString& rName)
{
	rName.clear();
	const QString clean = QString(path).replace('\\', '/');
	if (isSong(clean))
	{
		return clean;
	}
	const qsizetype position = clean.lastIndexOf('/');
	if (position>0 && isSong(clean.left(position)))
	{
		rName = clean.mid(position+1);
		return clean.left(position);
	}
	return QString();
}

std::unique_ptr<QIODevice> SngFile::openDevice(const QString& path)
{
	QString name;
	const QString song = split(path, name);
	if (!name.isEmpty())
	{
		SngFile file(song);
		return file.open() ? file.openFile(name) : nullptr;
	}
	std::unique_ptr<QIODevice> pFile(new QFile(path));
	return pFile->open(QIODevice::ReadOnly) ? std::move(pFile) : nullptr;
}
