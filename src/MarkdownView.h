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
#pragma once

#include <QtWidgets/QTextBrowser>

/**
 * Small text in Markdown, which can come from someone else: the HTML is displayed as a text, the images are ignored, and a link is opened only by a click.
 * The height follows the text until a limit.
 */
class MarkdownView : public QTextBrowser
{
	Q_OBJECT

public:
	/// @param maxLines The text scrolls if it has more lines
	explicit MarkdownView(int maxLines, QWidget* pParent=nullptr);
	virtual ~MarkdownView();

	/// The lines are kept: a single line break is enough
	void setText(const QString& markdown);

	/// @return true if it can be opened: a page of the web
	static bool isLinkAccepted(const QUrl& url);

protected:
	virtual QVariant loadResource(int type, const QUrl& name);
	virtual void changeEvent(QEvent* pEvent);

private:
	void updateHeight();

private:
	int		_maxLines;
	QString	_text;
};
