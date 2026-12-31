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
#include "MainWindow.h"

#include "Exercises.h"
#include "ExportVisit.h"
#include "Icons.h"
#include "PlayerChoice.h"
#include "PlayerDialogs.h"
#include "Players.h"
#include "Settings.h"
#include "SettingsDlg.h"
#include "SlotItemModel.h"
#include "Songs.h"

#include <QtWidgets/QMenu>
#include <QtWidgets/QMessageBox>
#include <QtWidgets/QToolButton>

/**
 * Several persons on the same drum kit: the button of the toolbar, and what comes back with each player.
 */
void MainWindow::createPlayers()
{
	Players& rPlayers = _pExercises->getPlayers();
	_pButtonPlayer->setObjectName("buttonPlayer");
	_pButtonPlayer->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
	_pButtonPlayer->setPopupMode(QToolButton::InstantPopup);
	_pButtonPlayer->setToolTip(tr("Who plays: the exercises are counted for this player. The songs of YARG are counted for the player of their profile"));
	QMenu* pMenu = new QMenu(_pButtonPlayer);
	pMenu->setObjectName("menuPlayer");
	_pButtonPlayer->setMenu(pMenu);
	connect(pMenu, &QMenu::aboutToShow, this, [this, pMenu]()
	{
		pMenu->clear();
		const Players& players = _pExercises->getPlayers();
		PlayerChoice::fillMenu(pMenu, players, players.getCurrent(), [this](qint64 player) {selectPlayer(player);});
		pMenu->addSeparator();
		pMenu->addAction(Icons::get(Icons::PLAYERS), tr("Players..."), this, [this]() {openSettings(nullptr, SettingsDlg::SETTING_PLAYERS);})->setObjectName("actionPlayers");
	});
	connect(&rPlayers, &Players::signalPlayer, this, &MainWindow::updatePlayerButton);
	connect(&rPlayers, &Players::signalChanged, this, &MainWindow::updatePlayerButton);
	connect(_pSongs, &Songs::signalPlayersRequested, this, [this]() {openSettings(nullptr, SettingsDlg::SETTING_PLAYERS);});
	rPlayers.setSettingFunctions([this]() {return getPlayerSettings();}, [this](const QJsonObject& settings) {applyPlayerSettings(settings);});
	const Players::Player* pPlayer = rPlayers.find(rPlayers.getCurrent());
	const QJsonObject settings = pPlayer ? pPlayer->settings : QJsonObject();
	if (rPlayers.takeGuestBefore() && !settings.isEmpty())
	{
		applyPlayerSettings(settings); // The last slot and the last options are the ones of the guest
	}
	else if (settings.contains("hand"))
	{
		selectHand(settings["hand"].toInt()); // The slot and the options are already the last ones, but the file of the drum kit does not know the player
	}
	updatePlayerButton();
	connect(&_pSongs->getHistory(), &SongHistory::signalChanged, this, &MainWindow::askProfiles, Qt::QueuedConnection);
}

void MainWindow::selectPlayer(qint64 player)
{
	Players& rPlayers = _pExercises->getPlayers();
	const QString& error = rPlayers.select(player);
	if (!error.isEmpty())
	{
		QMessageBox::warning(this, tr("Players"), error);
		return;
	}
	_pExercises->skipPlayerQuestion();
	statusbar->showMessage(rPlayers.isGuest() ? tr("The guest plays: the exercises are not counted") : tr("%1 plays").arg(rPlayers.getCurrentName()), 8000);
}

void MainWindow::updatePlayerButton()
{
	const Players& players = _pExercises->getPlayers();
	_pActionPlayer->setVisible(players.isSeveral());
	if (players.isSeveral())
	{
		const QString name = players.isGuest() ? tr("Guest") : players.getCurrentName();
		_pButtonPlayer->setIcon(PlayerChoice::getIcon(players, players.getCurrent(), toolBar->iconSize().width()));
		_pButtonPlayer->setText(_pButtonPlayer->fontMetrics().elidedText(name, Qt::ElideRight, 140).replace("&", "&&"));
	}
}

/**
 * Several profiles of YARG have played on this computer: are they different persons? The window does not take the keyboard,
 * a song can be played now.
 */
void MainWindow::askProfiles()
{
	Players& rPlayers = _pExercises->getPlayers();
	const SongHistory& history = _pSongs->getHistory();
	if (!isVisible() || !history.isRead() || ExportVisit::isActive() || rPlayers.isSeveral() || rPlayers.isQuestionAnswered() || _bProfilesAsked)
	{
		return;
	}
	const std::vector<SongHistory::Profile>& profiles = history.getProfiles();
	if (profiles.size()<2)
	{
		return;
	}
	_bProfilesAsked = true; // Until the next start of eProDrums if the answer is "Later"
	ProfilesDlg* pDialog = new ProfilesDlg(rPlayers, profiles, this);
	pDialog->setAttribute(Qt::WA_DeleteOnClose);
	pDialog->setAttribute(Qt::WA_ShowWithoutActivating);
	pDialog->show();
}

/// The file of the drum kit is not written: the hand is the one of the player
void MainWindow::selectHand(int hand)
{
	_pSettings->changeHand(hand);
}

QJsonObject MainWindow::getPlayerSettings() const
{
	QJsonObject settings{{"hand", int(_pSettings->getDrumKitMidiMap()->getSelectedId())}, {"exercises", _pExercises->getPlayerSettings()}};
	if (const Slot::Ptr& pSlot = getSelectedSlot())
	{
		settings["slot"] = pSlot->getName();
		settings["slot_row"] = getSelectedSlotRow();
	}
	return settings;
}

void MainWindow::applyPlayerSettings(const QJsonObject& settings)
{
	// The slot with the same name, at the same place if there are several ones. It can have been removed
	const Slot::List& configSlots = _userSettings.configSlots;
	const QString name = settings["slot"].toString();
	const int previousRow = settings["slot_row"].toInt(-1);
	int row = -1;
	for (int i=0; i<int(configSlots.size()) && !name.isEmpty(); ++i)
	{
		if (configSlots[size_t(i)]->getName()==name && (row<0 || i==previousRow))
		{
			row = i;
		}
	}
	if (row>=0 && row!=getSelectedSlotRow())
	{
		listViewSlots->selectionModel()->setCurrentIndex(_pSlotItemModel->index(row, 0), QItemSelectionModel::ClearAndSelect);
	}
	if (settings.contains("hand"))
	{
		selectHand(settings["hand"].toInt());
	}
	_pExercises->applyPlayerSettings(settings["exercises"].toObject());
	if (_pTimerReplay->isActive())
	{
		// Now, because the result of the exercise does not become better with the settings of a player who comes back
		_pExercises->refresh(false);
		_bOnlySession = true;
	}
}

Ranking MainWindow::createRanking(int period, int ago) const
{
	// The same days as the report. Everything: since the first day
	const WeekReport report = WeekReport::create(SongHistory::Data(), std::vector<Statistics::Attempt>(), QDate::currentDate(), WeekReport::Period(period), ago, QString(), false);
	const QDate first = report.period==WeekReport::ALL ? QDate(2000, 1, 1) : report.first;
	return Ranking::create(_pSongs->getRankingInputs(), _pSongs->getHistory().getData(), first, report.last, QDate::currentDate());
}
