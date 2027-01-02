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

#include "Players.h"

#include <QtWidgets/QWidget>

class Songs;
class QCheckBox;
class QLabel;
class QPushButton;
class QSpinBox;
class QTableWidget;

/**
 * Page Players of the settings. Its changes are written at once: they are not cancelled with the window.
 */
class PlayersPage : public QWidget
{
	Q_OBJECT

public:
	PlayersPage(Songs& rSongs, QWidget* pParent=nullptr);

	/// Profiles that this player has in the menu of its row, as a click. @param bChecked New state
	void toggleProfile(qint64 player, const QString& profile, bool bChecked);

private:
	void updatePlayers();
	void addPlayer();
	void removePlayer();
	void giveAttempts();
	void rename(int row, const QString& name);
	void showError(const QString& error);
	qint64 getSelected() const;

protected:
	bool eventFilter(QObject* pObject, QEvent* pEvent) override;
	void showEvent(QShowEvent* pEvent) override;

private:
	Songs&			_rSongs;
	Players&		_rPlayers;
	QTableWidget*	_pTable;
	QPushButton*	_pButtonRemove;
	QPushButton*	_pButtonGive;
	QCheckBox*		_pCheckBoxAsk;
	QSpinBox*		_pSpinBoxPause;
	QCheckBox*		_pCheckBoxRanking;
	QLabel*			_pLabelNobody;
	bool			_bUpdating;
	bool			_bWaiting = false;	///< updatePlayers() when the menu of the profiles is closed
};
