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

#include "MarkdownView.h"

#include <QtCore/QEvent>
#include <QtCore/QUrl>
#include <QtGui/QAbstractTextDocumentLayout>
#include <QtGui/QDesktopServices>
#include <QtGui/QTextDocument>

#include <algorithm>
#include <cmath>

MarkdownView::MarkdownView(int maxLines, QWidget* pParent): QTextBrowser(pParent),
	_maxLines(maxLines)
{
	setOpenLinks(false);
	setTabChangesFocus(true);
	setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Fixed);
	document()->setDocumentMargin(4);
	connect(document()->documentLayout(), &QAbstractTextDocumentLayout::documentSizeChanged, this, &MarkdownView::updateHeight);
	connect(this, &QTextBrowser::highlighted, this, [this](const QUrl& url) {setToolTip(url.isEmpty() ? QString() : url.toDisplayString().toHtmlEscaped());}); // The text can be something else
	connect(this, &QTextBrowser::anchorClicked, this, [](const QUrl& url)
	{
		if (isLinkAccepted(url))
		{
			QDesktopServices::openUrl(url);
		}
	});
	updateHeight();
}

MarkdownView::~MarkdownView()
{
}

bool MarkdownView::isLinkAccepted(const QUrl& url)
{
	return (url.scheme()=="https" || url.scheme()=="http") && !url.host().isEmpty();
}

void MarkdownView::setText(const QString& markdown)
{
	_text = markdown;
	QString text = markdown;
	text.replace("\r\n", "\n").replace("\n", "  \n"); // Two spaces: the line break is kept
	document()->setMarkdown(text, QTextDocument::MarkdownFeatures(QTextDocument::MarkdownNoHTML) | QTextDocument::MarkdownDialectCommonMark);
	updateHeight();
}

/// No image, neither from this computer nor from another one
QVariant MarkdownView::loadResource(int, const QUrl&)
{
	return QVariant();
}

void MarkdownView::changeEvent(QEvent* pEvent)
{
	QTextBrowser::changeEvent(pEvent);
	if (pEvent->type()==QEvent::FontChange || pEvent->type()==QEvent::PaletteChange)
	{
		setText(_text); // The size of the titles and the color of the links are in the document
	}
}

void MarkdownView::updateHeight()
{
	const int maxHeight = _maxLines*fontMetrics().lineSpacing();
	const int height = std::clamp(int(std::ceil(document()->size().height())), fontMetrics().lineSpacing()+int(2*document()->documentMargin()), maxHeight);
	setFixedHeight(height+2*frameWidth());
}
