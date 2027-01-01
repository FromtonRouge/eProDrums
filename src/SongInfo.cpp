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

#include "SongInfo.h"
#include "ConFile.h"
#include "SngFile.h"
#include "SongChart.h"

#include <QtCore/QBuffer>
#include <QtCore/QDir>
#include <QtCore/QFile>
#include <QtCore/QRegularExpression>
#include <QtGui/QImageReader>

#include <algorithm>
#include <map>
#include <vector>

namespace
{
	const int MAX_TEXT_SIZE = 4*1024*1024;
	const int MAX_IMAGE_SIZE = 32*1024*1024;
	const int MAX_LENGTH = 80;
	const char* const LIST_NAME = "songs/songs.dta";
	const int MAX_DRUMS = 6;
	const int RANKS[MAX_DRUMS] = {124, 151, 178, 242, 345, 448}; // As in YARG: first rank of each difficulty

	/// The names are often written with colors for the game: "<color=#ff0000>Name</color>"
	QString clean(const QString& text) {return SongInfo::clean(text).left(MAX_LENGTH);}

	/// ", 2006" in the files .chart
	QString cleanYear(const QString& text)
	{
		static const QRegularExpression YEAR("\\d{4}");
		return YEAR.match(text).captured(0);
	}

	/// "classicrock" in the packages, and any text in the other songs
	QString cleanStyle(const QString& text)
	{
		static const std::map<QString, QString> NAMES = {{"classicrock", "Classic Rock"}, {"hiphoprap", "Hip-Hop/Rap"}, {"indierock", "Indie Rock"}, {"jrock", "J-Rock"}, {"newwave", "New Wave"},
			{"popdanceelectronic", "Pop/Dance/Electronic"}, {"poprock", "Pop-Rock"}, {"rbsoulfunk", "R&B/Soul/Funk"}, {"reggaeska", "Reggae/Ska"}, {"southernrock", "Southern Rock"}, {"urban", "Hip-Hop/Rap"}, {"world", "World"}};
		const QString name = clean(text);
		const auto it = NAMES.find(name.toLower());
		return it!=NAMES.end() ? it->second : name.left(1).toUpper()+name.mid(1);
	}

	QByteArray readFile(const QString& path, int maxSize)
	{
		QFile file(path);
		return file.size()<=maxSize && file.open(QIODevice::ReadOnly) ? file.readAll() : QByteArray();
	}

	QImage limitSize(const QImage& image)
	{
		return image.width()>SongInfo::MAX_COVER || image.height()>SongInfo::MAX_COVER ? image.scaled(SongInfo::MAX_COVER, SongInfo::MAX_COVER, Qt::KeepAspectRatio, Qt::SmoothTransformation) : image;
	}

	QImage readCover(QByteArray data)
	{
		QBuffer buffer(&data);
		QImageReader reader(&buffer);
		reader.setDecideFormatFromContent(true);
		return limitSize(reader.read());
	}

	/// Lines "key = value"
	void readLines(const QString& text, SongInfo& rInfo)
	{
		QString frets; // Old name of the charter
		for (const QString& line : text.split('\n'))
		{
			const QString key = line.section('=', 0, 0).trimmed().toLower();
			QString value = line.section('=', 1).trimmed();
			value = value.size()>1 && value.startsWith('"') && value.endsWith('"') ? value.mid(1, value.size()-2) : value;
			if (key=="name" && rInfo.title.isEmpty())
			{
				rInfo.title = clean(value);
			}
			else if (key=="artist" && rInfo.artist.isEmpty())
			{
				rInfo.artist = clean(value);
			}
			else if (key=="year" && rInfo.year.isEmpty())
			{
				rInfo.year = cleanYear(value);
			}
			else if (key=="album" && rInfo.album.isEmpty())
			{
				rInfo.album = clean(value);
			}
			else if (key=="charter" && rInfo.charter.isEmpty())
			{
				rInfo.charter = clean(value);
			}
			else if (key=="charter_drums" && rInfo.drumCharter.isEmpty())
			{
				rInfo.drumCharter = clean(value);
			}
			else if (key=="charter_elite_drums" && rInfo.eliteCharter.isEmpty())
			{
				rInfo.eliteCharter = clean(value);
			}
			else if (key=="genre" && rInfo.style.isEmpty())
			{
				rInfo.style = cleanStyle(value);
			}
			else if ((key=="diff_drums" && rInfo.drums<0) || (key=="diff_drums_real" && value.toInt()>=0)) // The second one is for Pro Drums
			{
				bool bNumber = false;
				const int drums = value.toInt(&bNumber);
				rInfo.drums = bNumber && drums>=0 ? std::min(drums, MAX_DRUMS) : rInfo.drums;
			}
			else if (key=="frets")
			{
				frets = clean(value);
			}
		}
		rInfo.charter = rInfo.charter.isEmpty() ? frets : rInfo.charter;
	}

	/// List of the songs of a package: (name (key value) (key value)...)
	struct Item
	{
		QString				text;	///< Empty for a list
		std::vector<Item>	items;

		/// @return Null if this list has no such key
		const Item* find(const QString& key) const
		{
			const auto it = std::find_if(items.begin(), items.end(), [&key](const Item& item) {return !item.items.empty() && item.items[0].text==key;});
			return it!=items.end() ? &*it : nullptr;
		}

		QString getValue(const QString& key) const
		{
			const Item* pItem = find(key);
			return pItem && pItem->items.size()>1 ? pItem->items[1].text : QString();
		}
	};

	Item readItems(const QString& text, int& rPosition, int depth)
	{
		const int MAX_DEPTH = 30;
		Item list;
		while (rPosition<text.size())
		{
			const QChar c = text[rPosition++];
			if (c==')')
			{
				break;
			}
			else if (c==';')
			{
				const int end = int(text.indexOf('\n', rPosition));
				rPosition = end<0 ? int(text.size()) : end;
			}
			else if (c=='(')
			{
				if (depth>MAX_DEPTH)
				{
					rPosition = int(text.size());
					break;
				}
				list.items.push_back(readItems(text, rPosition, depth+1));
			}
			else if (c=='"' || c=='\'')
			{
				const int end = int(text.indexOf(c, rPosition));
				Item item;
				item.text = text.mid(rPosition, end<0 ? -1 : end-rPosition);
				rPosition = end<0 ? int(text.size()) : end+1;
				list.items.push_back(item);
			}
			else if (!c.isSpace())
			{
				const int start = rPosition-1;
				while (rPosition<text.size() && !text[rPosition].isSpace() && !QString("()\"';").contains(text[rPosition]))
				{
					++rPosition;
				}
				Item item;
				item.text = text.mid(start, rPosition-start);
				list.items.push_back(item);
			}
		}
		return list;
	}

	/// @param midi Like "songs/title/title.mid"
	void readPackage(ConFile& file, const QString& midi, bool bCover, SongInfo& rInfo)
	{
		const QString base = midi.left(midi.lastIndexOf('.'));
		int position = 0;
		const Item& songs = readItems(SongChart::decode(file.read(LIST_NAME).left(MAX_TEXT_SIZE)), position, 0);
		for (const Item& song : songs.items)
		{
			const Item* pFiles = song.find("song");
			if (pFiles && pFiles->getValue("name").compare(base, Qt::CaseInsensitive)==0)
			{
				const QString year = song.getValue("year_released");
				rInfo.year = cleanYear(year.isEmpty() ? song.getValue("year_recorded") : year);
				rInfo.title = clean(song.getValue("name"));
				rInfo.artist = clean(song.getValue("artist"));
				rInfo.album = clean(song.getValue("album_name"));
				rInfo.charter = clean(song.getValue("author"));
				rInfo.eliteCharter = clean(song.getValue("elite_drums_author"));
				rInfo.style = cleanStyle(song.getValue("genre"));
				const Item* pRanks = song.find("rank");
				const int rank = pRanks ? pRanks->getValue("drum").toInt() : 0;
				rInfo.drums = rank>0 ? int(std::upper_bound(RANKS, RANKS+MAX_DRUMS, rank)-RANKS) : -1;
			}
		}
		rInfo.cover = !bCover ? QImage() : SongInfo::readXboxImage(file.read(base.section('/', 0, -2)+"/gen/"+base.section('/', -1)+"_keep.png_xbox"));
	}

	int getNumber(const QByteArray& data, int position, int size)
	{
		int result = 0;
		for (int i=0; i<size; ++i)
		{
			result |= int(quint8(data[position+i]))<<(8*i);
		}
		return result;
	}

	QRgb toRgb(int color)
	{
		return qRgb((color>>11)*255/31, ((color>>5)&63)*255/63, (color&31)*255/31);
	}

	QRgb mix(QRgb a, QRgb b, int first, int second)
	{
		const int sum = first+second;
		return qRgb((first*qRed(a)+second*qRed(b))/sum, (first*qGreen(a)+second*qGreen(b))/sum, (first*qBlue(a)+second*qBlue(b))/sum);
	}
}

QString SongInfo::getStyleKey(const QString& style)
{
	QString key;
	for (const QChar& c : style.toCaseFolded())
	{
		if (c.isLetterOrNumber())
		{
			key += c;
		}
	}
	return key.isEmpty() ? style : key;
}

QString SongInfo::clean(const QString& text)
{
	static const QRegularExpression TAGS("<[^<>]*>");
	return QString(text).remove(TAGS).simplified();
}

QString SongInfo::getCharter(bool bElite) const
{
	const QString& drums = bElite && !eliteCharter.isEmpty() ? eliteCharter : drumCharter;
	return drums.isEmpty() ? charter : drums;
}

SongInfo SongInfo::read(const QString& songPath, bool bCover)
{
	SongInfo info;
	if (SngFile::isSong(songPath))
	{
		SngFile song(songPath);
		if (!song.open())
		{
			return info;
		}
		readLines(song.getIni(), info);
		if ((info.year.isEmpty() || info.charter.isEmpty() || info.title.isEmpty()) && song.findNotes().endsWith(".chart"))
		{
			const QString text = SongChart::decode(song.read(song.findNotes(), MAX_IMAGE_SIZE));
			readLines(text.left(text.indexOf('}')), info); // Only [Song]
		}
		for (const char* szImage : {"album.png", "album.jpg", "album.jpeg", "album.bmp"})
		{
			if (bCover && info.cover.isNull() && song.contains(szImage))
			{
				info.cover = readCover(song.read(szImage, MAX_IMAGE_SIZE));
			}
		}
		return info;
	}
	QString name;
	const QString package = ConFile::split(songPath, name);
	if (!package.isEmpty())
	{
		ConFile file(package);
		if (file.open())
		{
			readPackage(file, name.isEmpty() ? file.getMidiNames().value(0) : name, bCover, info);
		}
		return info;
	}

	const QDir dir(songPath);
	if (songPath.isEmpty() || !dir.exists())
	{
		return info;
	}
	readLines(SongChart::decode(readFile(dir.filePath("song.ini"), MAX_TEXT_SIZE)), info);
	if (info.year.isEmpty() || info.charter.isEmpty() || info.title.isEmpty())
	{
		const QString notes = SongChart::findNotes(songPath);
		const QString text = notes.endsWith(".chart") ? SongChart::decode(readFile(notes, MAX_IMAGE_SIZE)) : QString();
		readLines(text.left(text.indexOf('}')), info); // Only [Song]
	}
	if (!bCover)
	{
		return info;
	}
	for (const QString& image : dir.entryList({"album.png", "album.jpg", "album.jpeg", "album.bmp"}, QDir::Files))
	{
		info.cover = readCover(readFile(dir.filePath(image), MAX_IMAGE_SIZE));
		if (!info.cover.isNull())
		{
			break;
		}
	}
	return info;
}

/**
 * Header of 32 bytes, then blocks of 4 x 4 pixels: two colors, and the mix of them for each pixel. The bytes are exchanged two by two.
 */
QImage SongInfo::readXboxImage(const QByteArray& data)
{
	const int HEADER_SIZE = 32;
	const int MAX_SIZE = 4096;
	if (data.size()<=HEADER_SIZE)
	{
		return QImage();
	}
	const bool bAlpha = quint8(data[1])!=4 || getNumber(data, 2, 4)!=8; // 8 more bytes in each block
	const int width = getNumber(data, 7, 2);
	const int height = getNumber(data, 9, 2);
	const int blockSize = bAlpha ? 16 : 8;
	const qint64 size = qint64(width/4)*(height/4)*blockSize;
	if (width<4 || height<4 || width%4 || height%4 || width>MAX_SIZE || height>MAX_SIZE || data.size()<HEADER_SIZE+size)
	{
		return QImage();
	}
	QImage image(width, height, QImage::Format_RGB32);
	const auto getWord = [&data](int position) {return int(quint8(data[position]))<<8 | int(quint8(data[position+1]));};
	for (int block=0; block<width/4*(height/4); ++block)
	{
		const int position = HEADER_SIZE+block*blockSize+(bAlpha ? 8 : 0);
		const int first = getWord(position);
		const int second = getWord(position+2);
		const QRgb a = toRgb(first);
		const QRgb b = toRgb(second);
		const bool bFour = bAlpha || first>second;
		const QRgb colors[] = {a, b, bFour ? mix(a, b, 2, 1) : mix(a, b, 1, 1), bFour ? mix(a, b, 1, 2) : qRgb(0, 0, 0)};
		for (int y=0; y<4; ++y)
		{
			const int row = getWord(position+4+y/2*2)>>(y%2*8);
			QRgb* pLine = reinterpret_cast<QRgb*>(image.scanLine(block/(width/4)*4+y))+block%(width/4)*4;
			for (int x=0; x<4; ++x)
			{
				pLine[x] = colors[(row>>(2*x))&3];
			}
		}
	}
	return limitSize(image);
}
