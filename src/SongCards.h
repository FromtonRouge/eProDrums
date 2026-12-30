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

#include "SongAnalysis.h"

#include <QtCore/QString>
#include <QtGui/QColor>
#include <QtWidgets/QWidget>

#include <vector>

class QBoxLayout;
class QLabel;
class QPushButton;
class Songs;

/**
 * Some songs with their cover, why they are there, and a button to add them to a setlist.
 */
class SongCards : public QWidget
{
	Q_OBJECT

signals:
	/// @param pButton To open a menu
	void signalAdd(const QString& songId, QPushButton* pButton);

	void signalClicked(const QString& songId);

	/// Click on an icon, see SongTechniques
	void signalTechnique(int technique);

public:
	struct Card
	{
		QString	songId;
		QString	text;		///< In front of the pattern
		QString	pattern;	///< Orange, can be empty
		QString	end;		///< After the pattern
		QString	detail;		///< Second line
		bool	bNew;		///< The detail is about a song that was never played
	};

	/// @param cardCount Cards which are displayed, a button displays the next ones
	SongCards(Songs* pSongs, int cardCount, QWidget* pParent);

	void setTitle(const QString& title);

	/// @param message Displayed if there is no card
	void setCards(const std::vector<Card>& cards, const QString& message=QString());
	const std::vector<Card>& getCards() const {return _cards;}

	/// Songs which are displayed now
	QStringList getVisibleIds() const;

	/// Why this song, and its result
	static Card createCard(const SongAnalysis::Suggestion& suggestion);

	/// "Rock, 124 bpm", and its result
	static Card createCard(const SongAnalysis::Song& song);

	/// Color of the songs which were never played, on a light or on a dark background
	static QColor getNewColor(const QPalette& palette);

	/// "about 88 %"
	static QString getEstimateText(double estimate);

	/// "about 88 %" or "best: 95.2 %", empty if nothing is known
	static QString getPercentText(const SongAnalysis::Song& song);

private:
	void updateCards();

private:
	Songs*				_pSongs;
	size_t				_cardCount;
	size_t				_first;		///< First card displayed
	std::vector<Card>	_cards;
	QLabel*				_pLabelTitle;
	QPushButton*		_pButtonOthers;
	QLabel*				_pLabelMessage;
	QWidget*			_pContent;	///< Replaced each time
};
