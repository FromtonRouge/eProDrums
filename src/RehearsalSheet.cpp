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

#include "RehearsalSheet.h"
#include "MusicKey.h"
#include "Rehearsal.h"

#include <QtCore/QCoreApplication>
#include <QtCore/QFileInfo>
#include <QtGui/QTextDocument>
#include <QtPrintSupport/QPrinter>

#include <cmath>

namespace
{
	const int MARGIN(15); ///< In mm

	QString tr(const char* pText) {return QCoreApplication::translate("RehearsalSheet", pText);}
}

QString RehearsalSheet::createHtml(const SongHistory::Setlist& setlist, const std::function<int(const QString&)>& getSongKey)
{
	const auto getLength = [](double length) {const int seconds = int(std::lround(length)); return QString("%1:%2").arg(seconds/60).arg(seconds%60, 2, 10, QChar('0'));};
	QString html = "<html><body style=\"color: black; font-family: sans-serif; font-size: 12pt;\">";
	html += QString("<p style=\"font-size: 20pt; font-weight: bold; margin-bottom: 2px;\">%1</p>").arg(setlist.name.toHtmlEscaped());
	QStringList details(tr("%1 songs").arg(setlist.items.size()));
	if (setlist.getLength()>0)
	{
		details << tr("%1 min").arg(int(std::ceil(setlist.getLength()/60)));
	}
	const QString band = Rehearsal::getBandText(setlist.band);
	if (!band.isEmpty())
	{
		details << tr("who plays: %1").arg(band);
	}
	html += QString("<p style=\"color: #555555; margin-top: 0px;\">%1</p>").arg(details.join(", ").toHtmlEscaped());
	html += "<table width=\"100%\" cellspacing=\"0\" cellpadding=\"6\" border=\"0\">";
	html += QString("<tr style=\"color: #555555;\"><td></td><td>%1</td><td>%2</td><td>%3</td><td align=\"right\">%4</td></tr>").arg(tr("Song"), tr("Key"), tr("Tempo"), tr("Length"));
	for (size_t i=0; i<setlist.items.size(); ++i)
	{
		const SongHistory::Setlist::Item& item = setlist.items[i];
		const QString background = i%2==0 ? " bgcolor=\"#f0f0f0\"" : "";
		const int songKey = getSongKey ? getSongKey(item.songId) : int(MusicKey::UNKNOWN);
		const QString key = MusicKey::getText(songKey, item.key).toHtmlEscaped();
		const QString note = item.note.isEmpty() ? QString() : QString("<br><i>%1</i>").arg(item.note.toHtmlEscaped());
		const QString artist = item.artist.isEmpty() ? QString() : QString("<br><span style=\"color: #555555; font-size: 10pt;\">%1</span>").arg(item.artist.toHtmlEscaped());
		html += QString("<tr%1><td>%2</td><td><b>%3</b>%4%5</td>").arg(background).arg(i+1).arg(item.title.toHtmlEscaped(), artist, note);
		html += QString("<td>%1</td>").arg(item.key==0 ? key : "<b>"+key+"</b>");
		html += QString("<td>%1</td>").arg(item.speed==100 ? QString() : "<b>"+tr("%1 %").arg(item.speed)+"</b>");
		html += QString("<td align=\"right\">%1</td></tr>").arg(item.length>0 ? getLength(item.length*100/item.speed) : QString());
	}
	return html+"</table></body></html>";
}

void RehearsalSheet::print(const QString& html, QPrinter& rPrinter)
{
	QTextDocument document;
	document.setHtml(html);
	document.print(&rPrinter);
}

QString RehearsalSheet::writePdf(const QString& html, const QString& title, const QString& path)
{
	QPrinter printer(QPrinter::HighResolution);
	printer.setOutputFormat(QPrinter::PdfFormat);
	printer.setPageSize(QPageSize(QPageSize::A4));
	printer.setPageMargins(QMarginsF(MARGIN, MARGIN, MARGIN, MARGIN), QPageLayout::Millimeter);
	printer.setDocName(title);
	printer.setOutputFileName(path);
	print(html, printer);
	return QFileInfo(path).size()>0 && printer.printerState()!=QPrinter::Error ? QString() : tr("The file \"%1\" can not be written.").arg(path);
}
