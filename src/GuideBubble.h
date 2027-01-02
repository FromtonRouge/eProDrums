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

#include <QtCore/QStringList>
#include <QtGui/QIcon>
#include <QtWidgets/QWidget>

class QBoxLayout;
class QLabel;
class QLineEdit;
class QPropertyAnimation;
class QPushButton;
class QToolButton;

/**
 * Bubble of a guide: a title, a text, and an arrow towards what it shows. With several steps it has the buttons
 * Back and Next. An assistant can also ask a question in it: the user answers with a button or with a text.
 * It is a small window of its own, so it can be bigger than a menu or go out of the window that it explains.
 */
class GuideBubble : public QWidget
{
	Q_OBJECT

signals:
	void signalNext();
	void signalBack();
	void signalClosed();
	/// @param answer Text of the button, empty for a text typed by the user
	void signalAnswered(const QString& answer, const QString& text);

public:
	struct Content
	{
		QString		title;
		QString		text;
		QString		style;			///< info, success, warning or error: color of the bubble and icon. Empty: as info, without icon
		QString		icon;			///< One of getIconNames(), instead of the icon of the style
		QString		counter;		///< "Step 2 of 5", empty for a single bubble
		bool		bBack = false;
		QString		next;			///< Text of the button which goes on, empty without it
		QStringList	answers;		///< Buttons of a question
		bool		bList = false;	///< The answers are one under the other, even if they are short
		bool		bInput = false;	///< The user can type an answer
	};

	enum Side
	{
		AUTO,
		BELOW,
		ABOVE,
		RIGHT,
		LEFT,
		CORNER	///< Bottom right corner of the window, without arrow
	};

	GuideBubble();
	virtual ~GuideBubble();

	void setContent(const Content& content);
	const Content& getContent() const {return _content;}

	/**
	 * Shows the bubble beside its target.
	 * @param pHost Window of the target: the bubble stays over it
	 * @param target On the screen, null to put the bubble in the corner of the window
	 * @param preferred Tried first
	 */
	void place(QWidget* pHost, const QRectF& target, Side preferred=AUTO);

	Side getSide() const {return _side;}
	/// Where the arrow ends, on the screen
	QPoint getTip() const {return mapToGlobal(_tip);}
	/// The box without the room of the arrow and of the shadow, on the screen
	QRect getBox() const;

	static Side toSide(const QString& name);
	/// For the tests, whose screen is smaller than a window: where a bubble can be. Null for the screen of the window
	static void setScreen(const QRect& screen);

	static const QStringList STYLES;
	static const int MAX_ANSWERS = 6;
	/// Icons of the application that a bubble can have
	static QStringList getIconNames();
	/// @return Null if the name is not one of getIconNames()
	static QIcon getIcon(const QString& name);
	/// "**bold**", "*italic*", "`name`" and lines which begin with "- " as a list. Nothing else is read: the text of an assistant is never html
	static QString toHtml(const QString& text);

protected:
	virtual void paintEvent(QPaintEvent* pEvent) override;

private:
	void fadeIn();
	void sendText();

private:
	Content				_content;
	Side				_side;
	QPoint				_tip;			///< In the bubble
	QWidget*			_pHost;
	QLabel*				_pIcon;
	QLabel*				_pTitle;
	QLabel*				_pText;
	QLabel*				_pCounter;
	QToolButton*		_pClose;
	QPushButton*		_pBack;
	QPushButton*		_pNext;
	QWidget*			_pAnswers;
	QBoxLayout*			_pAnswersLayout;
	QWidget*			_pInput;
	QLineEdit*			_pEdit;
	QPropertyAnimation*	_pFade;
};
