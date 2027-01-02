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

#include <QtGui/QIcon>
#include <QtWidgets/QWidget>

#include <functional>
#include <vector>

class Players;
class QMenu;

/**
 * "Who plays?", over the score: each player and the guest have a card, with the pad to hit.
 */
class PlayerChoice : public QWidget
{
	Q_OBJECT

signals:
	/// The answer. It is the current player if the user has pressed Esc
	void signalChosen(qint64 player);

public:
	/// Something to hit on the drum kit
	struct Command
	{
		int		padType;
		QString	name;
		QColor	color;
	};

	/// @param commands One for each player, then the guest. The last players have none if there are not enough pads
	/// @param pParent The view is as large as this widget
	PlayerChoice(const Players& players, const std::vector<Command>& commands, QWidget* pParent);

	/// @return true if this pad is the one of a player
	bool onPad(int padType);

	/// As a click on the card
	void choose(int index);

	int getCount() const {return int(_cards.size());}

	/// Icon of a player for the buttons and the menus
	static QIcon getIcon(const Players& players, qint64 player, int size);

	/// The players, then the guest
	/// @param checked Player with a mark
	static void fillMenu(QMenu* pMenu, const Players& players, qint64 checked, const std::function<void(qint64)>& function);

protected:
	bool event(QEvent* pEvent) override;
	void paintEvent(QPaintEvent*) override;
	void mousePressEvent(QMouseEvent* pEvent) override;
	void mouseMoveEvent(QMouseEvent* pEvent) override;
	void leaveEvent(QEvent*) override;
	void keyPressEvent(QKeyEvent* pEvent) override;
	bool eventFilter(QObject* pObject, QEvent* pEvent) override;

private:
	struct Card
	{
		qint64	player;
		QString	name;
		QString	detail;
		Command	command;	///< Without a name if there is no pad
	};

	std::vector<QRectF> getRects(double* pTop=nullptr) const;
	int getCardAt(const QPointF& position) const;
	double getScale() const;

private:
	const Players&		_players;
	std::vector<Card>	_cards;
	int					_hovered;
	bool				_bChosen;
};
