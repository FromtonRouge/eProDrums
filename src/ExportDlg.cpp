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

#include "ExportDlg.h"
#include "Icons.h"
#include "PlayerChoice.h"
#include "Players.h"

#include <QtCore/QLocale>
#include <QtWidgets/QCheckBox>
#include <QtWidgets/QGridLayout>
#include <QtWidgets/QHBoxLayout>
#include <QtWidgets/QHeaderView>
#include <QtWidgets/QLabel>
#include <QtWidgets/QPushButton>
#include <QtWidgets/QTreeWidget>
#include <QtWidgets/QVBoxLayout>

#include <algorithm>

ExportDlg::ExportDlg(const Export::List& items, const QString& settings, QWidget* pParent): QDialog(pParent),
	_items(items),
	_pTree(new QTreeWidget(this)),
	_pCheckBoxYarg(new QCheckBox(tr("The songs played in YARG in these sessions: their scores, their replays and their notes, without the sound"), this))
{
	setWindowTitle(tr("Export Everything"));
	QVBoxLayout* pLayout = new QVBoxLayout(this);
	QLabel* pLabel = new QLabel(tr("One file with what you have played and your settings, to study them on another computer. Choose the sessions and the results of the exercises:"), this);
	pLabel->setWordWrap(true);
	pLayout->addWidget(pLabel);

	_pTree->setObjectName("treeExport");
	_pTree->setRootIsDecorated(false);
	_pTree->setHeaderLabels({tr("File"), tr("Content"), tr("Date")});
	for (const Export::Item& item : _items)
	{
		QTreeWidgetItem* pItem = new QTreeWidgetItem(_pTree, {item.name.section('/', -1), item.text, QLocale().toString(item.date, QLocale::ShortFormat)});
		pItem->setFlags(Qt::ItemIsEnabled|Qt::ItemIsSelectable|Qt::ItemIsUserCheckable);
		pItem->setCheckState(0, item.bSelected ? Qt::Checked : Qt::Unchecked);
		pItem->setToolTip(1, item.text);
	}
	if (_items.empty())
	{
		new QTreeWidgetItem(_pTree, {tr("Nothing was played yet")});
		_pTree->setEnabled(false);
	}
	_pTree->header()->setStretchLastSection(false);
	_pTree->header()->setSectionResizeMode(0, QHeaderView::ResizeToContents);
	_pTree->header()->setSectionResizeMode(1, QHeaderView::Stretch);
	_pTree->header()->setSectionResizeMode(2, QHeaderView::ResizeToContents);
	pLayout->addWidget(_pTree, 1);

	_pCheckBoxYarg->setObjectName("checkBoxYargSongs");
	_pCheckBoxYarg->setChecked(true);
	_pCheckBoxYarg->setToolTip(tr("For the report of each song on the other computer: which notes were missed, and where.\n"
		"The replays have the names of the players. Uncheck it if you give the file to someone who should not have them, or the notes of your songs."));
	pLayout->addWidget(_pCheckBoxYarg);

	QLabel* pLabelSettings = new QLabel(tr("Always exported: %1.").arg(settings), this);
	pLabelSettings->setWordWrap(true);
	pLayout->addWidget(pLabelSettings);

	QHBoxLayout* pButtons = new QHBoxLayout;
	QPushButton* pButtonExport = _pButtonExport = new QPushButton(Icons::get(Icons::EXPORT), tr("Export..."), this);
	pButtonExport->setObjectName("buttonExport");
	pButtonExport->setDefault(true);
	QPushButton* pButtonCancel = new QPushButton(tr("Cancel"), this);
	pButtons->addStretch(1);
	pButtons->addWidget(pButtonExport);
	pButtons->addWidget(pButtonCancel);
	pLayout->addLayout(pButtons);
	connect(pButtonExport, &QPushButton::clicked, this, &QDialog::accept);
	connect(pButtonCancel, &QPushButton::clicked, this, &QDialog::reject);
	resize(680, 420);
}

void ExportDlg::setPlayers(const Players& players, const std::function<QString(qint64)>& getPlayed)
{
	if (!players.isSeveral())
	{
		return;
	}
	QWidget* pPlayers = new QWidget(this);
	QGridLayout* pGrid = new QGridLayout(pPlayers);
	pGrid->setContentsMargins(0, 0, 0, 8);
	pGrid->setColumnStretch(1, 1);
	QLabel* pTitle = new QLabel(tr("Whose results are in the file?"), pPlayers);
	QFont font = pTitle->font();
	font.setBold(true);
	pTitle->setFont(font);
	pGrid->addWidget(pTitle, 0, 0, 1, 2);
	const qint64 current = players.isGuest() ? players.getLast() : players.getCurrent();
	int row = 1;
	for (const Players::Player& player : players.getPlayers())
	{
		QCheckBox* pCheckBox = new QCheckBox(QString(player.name).replace("&", "&&"), pPlayers);
		pCheckBox->setObjectName(QString("checkBoxExportPlayer%1").arg(row-1));
		pCheckBox->setIcon(PlayerChoice::getIcon(players, player.id, 22));
		pCheckBox->setIconSize(QSize(22, 22));
		pCheckBox->setChecked(player.id==current);
		connect(pCheckBox, &QCheckBox::toggled, this, [this]()
		{
			_pButtonExport->setEnabled(!getPlayers().empty());
			updateItems();
		});
		_players.emplace_back(player.id, pCheckBox);
		pGrid->addWidget(pCheckBox, row, 0);
		pGrid->addWidget(new QLabel(getPlayed(player.id), pPlayers), row, 1, Qt::AlignLeft|Qt::AlignVCenter);
		++row;
	}
	QLabel* pHelp = new QLabel(tr("The pictures of the players are never in the file. The sessions have everything that was played on the drum kit."), pPlayers);
	pHelp->setWordWrap(true);
	pHelp->setForegroundRole(QPalette::PlaceholderText);
	pGrid->addWidget(pHelp, row, 0, 1, 2);
	static_cast<QVBoxLayout*>(layout())->insertWidget(0, pPlayers);
	updateItems();
}

bool ExportDlg::isPlayer(const Export::Item& item) const
{
	const std::vector<qint64> players = getPlayers();
	return _players.empty() || item.player==Export::ANYBODY || std::find(players.begin(), players.end(), item.player)!=players.end();
}

/// The results of the players who are not in the file are hidden
void ExportDlg::updateItems()
{
	for (size_t i=0; i<_items.size(); ++i)
	{
		_pTree->topLevelItem(int(i))->setHidden(!isPlayer(_items[i]));
	}
}

std::vector<qint64> ExportDlg::getPlayers() const
{
	std::vector<qint64> players;
	for (const auto& player : _players)
	{
		if (player.second->isChecked())
		{
			players.push_back(player.first);
		}
	}
	return players;
}

bool ExportDlg::isYargSongs() const
{
	return _pCheckBoxYarg->isChecked();
}

Export::List ExportDlg::getItems() const
{
	Export::List items = _items;
	for (size_t i=0; i<items.size(); ++i)
	{
		items[i].bSelected = isPlayer(items[i]) && _pTree->topLevelItem(int(i))->checkState(0)==Qt::Checked;
	}
	return items;
}
