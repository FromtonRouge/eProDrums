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

#include "SvgText.h"

#include <QtCore/QDir>
#include <QtCore/QFile>
#include <QtCore/QFileInfo>
#include <QtCore/QHash>
#include <QtCore/QRegularExpression>
#include <QtCore/QXmlStreamReader>
#include <QtGui/QFont>
#include <QtGui/QFontDatabase>
#include <QtGui/QPainterPath>

namespace
{
	const int OUTLINE_SIZE(1000); // The outlines are precise, then they are scaled

	/// @return Beginning of the names of the files, empty if it is not a font of LilyPond
	QString getFontFiles(const QString& family)
	{
		static const QHash<QString, QString> FILES =
		{
			{"serif", "C059"}, {"lilypond serif", "C059"}, {"c059", "C059"},
			{"sans", "NimbusSans"}, {"sans-serif", "NimbusSans"}, {"lilypond sans serif", "NimbusSans"}, {"nimbus sans", "NimbusSans"},
			{"monospace", "NimbusMonoPS"}, {"lilypond monospace", "NimbusMonoPS"}, {"nimbus mono ps", "NimbusMonoPS"}
		};
		return FILES.value(family.section(',', 0, 0).remove('\'').remove('"').trimmed().toLower());
	}

	/// Only for eProDrums: nothing is installed
	/// @return Name of the family, empty if the files are not found
	QString loadFamily(const QString& fontDir, const QString& files)
	{
		static QHash<QString, QString> families;
		const QDir dir(fontDir);
		const QString& key = dir.filePath(files);
		const auto it = families.constFind(key);
		if (it!=families.constEnd())
		{
			return *it;
		}
		QString family;
		for (const QString& name : dir.entryList({files+"-*.otf"}, QDir::Files, QDir::Name))
		{
			QFile file(dir.filePath(name));
			if (file.open(QIODevice::ReadOnly)) // The file is not locked
			{
				const QStringList& names = QFontDatabase::applicationFontFamilies(QFontDatabase::addApplicationFontFromData(file.readAll()));
				family = names.isEmpty() ? family : names.front();
			}
		}
		families.insert(key, family);
		return family;
	}

	QString toData(const QPainterPath& path, double scale)
	{
		QString data;
		const auto addPoint = [&data, scale](const QPainterPath::Element& element)
		{
			data += QString::number(element.x*scale, 'f', 4)+' '+QString::number(element.y*scale, 'f', 4)+' ';
		};
		for (int i=0; i<path.elementCount(); ++i)
		{
			const QPainterPath::Element& element = path.elementAt(i);
			if (element.isMoveTo())
			{
				data += data.isEmpty() ? "M" : "ZM";
			}
			else if (element.isLineTo())
			{
				data += 'L';
			}
			else if (element.isCurveTo())
			{
				data += 'C';
			}
			addPoint(element);
		}
		return data.isEmpty() ? data : data+'Z';
	}

	/// @return Empty if the text can't be replaced
	QString toOutline(const QString& element, const QString& fontDir)
	{
		QXmlStreamReader reader(element);
		if (!reader.readNextStartElement())
		{
			return QString();
		}
		const QXmlStreamAttributes attributes = reader.attributes();
		const double size = attributes.value("font-size").toDouble();
		const QString& files = getFontFiles(attributes.value("font-family").toString());
		const bool bStart = !attributes.hasAttribute("text-anchor") || attributes.value("text-anchor")==QLatin1String("start");
		if (files.isEmpty() || size<=0 || !bStart || !reader.readNextStartElement() || reader.name()!=QLatin1String("tspan") || !reader.attributes().isEmpty())
		{
			return QString();
		}
		const QString& text = reader.readElementText();
		if (reader.readNextStartElement()) // Several parts
		{
			return QString();
		}
		const QString& family = loadFamily(fontDir, files);
		if (family.isEmpty())
		{
			return QString();
		}

		QFont font(family);
		font.setPixelSize(OUTLINE_SIZE);
		font.setBold(attributes.value("font-weight")==QLatin1String("bold"));
		font.setItalic(attributes.value("font-style")==QLatin1String("italic") || attributes.value("font-style")==QLatin1String("oblique"));
		font.setHintingPreference(QFont::PreferNoHinting);
		QPainterPath path;
		path.addText(0, 0, font, text);
		if (path.isEmpty())
		{
			return text.trimmed().isEmpty() ? QString("<g/>") : QString();
		}
		return QString("<path aria-label=\"%1\" fill=\"currentColor\" d=\"%2\"/>").arg(text.toHtmlEscaped(), toData(path, size/OUTLINE_SIZE));
	}
}

QString SvgText::findFontDir(const QString& lilypondProgram)
{
	const QString& program = QFileInfo(lilypondProgram).canonicalFilePath();
	if (program.isEmpty())
	{
		return QString();
	}
	const QDir share(QFileInfo(program).dir().filePath("../share/lilypond"));
	for (const QString& version : share.entryList(QDir::Dirs | QDir::NoDotAndDotDot, QDir::Name | QDir::Reversed))
	{
		const QString& path = QDir::cleanPath(share.filePath(version+"/fonts/otf"));
		if (QFileInfo(path).isDir())
		{
			return path;
		}
	}
	return QString();
}

QByteArray SvgText::toOutlines(const QByteArray& svg, const QString& fontDir)
{
	static const QRegularExpression TEXT("<text\\b.*?</text>", QRegularExpression::DotMatchesEverythingOption);
	const QString& source = QString::fromUtf8(svg);
	QString result;
	qsizetype end = 0;
	QRegularExpressionMatchIterator it = TEXT.globalMatch(source);
	while (it.hasNext())
	{
		const QRegularExpressionMatch match = it.next();
		const QString& outline = fontDir.isEmpty() ? QString() : toOutline(match.captured(), fontDir);
		result += source.mid(end, match.capturedStart()-end)+(outline.isEmpty() ? match.captured() : outline);
		end = match.capturedEnd();
	}
	result += source.mid(end);

	// Names that the other programs know
	return result.replace("\"LilyPond Serif\"", "\"serif\"").replace("\"LilyPond Sans Serif\"", "\"sans-serif\"").replace("\"LilyPond Monospace\"", "\"monospace\"").toUtf8();
}
