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

#include <QtCore/QLocale>
#include <QtWidgets/QCheckBox>
#include <QtWidgets/QHBoxLayout>
#include <QtWidgets/QHeaderView>
#include <QtWidgets/QLabel>
#include <QtWidgets/QPushButton>
#include <QtWidgets/QTreeWidget>
#include <QtWidgets/QVBoxLayout>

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
	QPushButton* pButtonExport = new QPushButton(Icons::get(Icons::EXPORT), tr("Export..."), this);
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

bool ExportDlg::isYargSongs() const
{
	return _pCheckBoxYarg->isChecked();
}

Export::List ExportDlg::getItems() const
{
	Export::List items = _items;
	for (size_t i=0; i<items.size(); ++i)
	{
		items[i].bSelected = _pTree->topLevelItem(int(i))->checkState(0)==Qt::Checked;
	}
	return items;
}
