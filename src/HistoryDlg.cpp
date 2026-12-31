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
#include "HistoryDlg.h"
#include "Icons.h"

#include <QtCore/QDir>
#include <QtCore/QLocale>
#include <QtWidgets/QApplication>
#include <QtWidgets/QHBoxLayout>
#include <QtWidgets/QHeaderView>
#include <QtWidgets/QLabel>
#include <QtWidgets/QPushButton>
#include <QtWidgets/QTreeWidget>
#include <QtWidgets/QVBoxLayout>

namespace
{
	/// Without the time zone
	QString getDateText(const QDateTime& date)
	{
		const QLocale locale;
		return QCoreApplication::translate("HistoryDlg", "%1, %2").arg(locale.toString(date.date(), QLocale::LongFormat), locale.toString(date.time(), QLocale::ShortFormat));
	}

	QLabel* createText(const QString& text, QWidget* pParent)
	{
		QLabel* pLabel = new QLabel(text, pParent);
		pLabel->setWordWrap(true);
		return pLabel;
	}

	QLabel* createTitle(const QString& text, QWidget* pParent)
	{
		QLabel* pLabel = new QLabel(text, pParent);
		QFont font = pLabel->font();
		font.setBold(true);
		pLabel->setFont(font);
		return pLabel;
	}
}

HistoryDlg::HistoryDlg(const Actions& actions, QWidget* pParent): QDialog(pParent),
	_actions(actions),
	_pTree(new QTreeWidget(this)),
	_pButtonRestore(new QPushButton(Icons::get(Icons::UNDO), tr("Restore..."), this)),
	_pLabelMessage(new QLabel(this))
{
	setWindowTitle(tr("Backups and Import"));
	QVBoxLayout* pLayout = new QVBoxLayout(this);
	pLayout->addWidget(createTitle(tr("Copies of your statistics"), this));
	pLayout->addWidget(createText(tr("Every attempt of your exercises and your objectives are in one file. eProDrums copies it once a day when it starts, if something was played since the last copy. "
		"It keeps the last %1 copies, then one for each month.").arg(int(Statistics::KEPT_BACKUPS)), this));

	_pTree->setObjectName("treeBackups");
	_pTree->setRootIsDecorated(false);
	_pTree->setHeaderLabels({tr("Copy of"), tr("Size")});
	_pTree->header()->setStretchLastSection(false);
	_pTree->header()->setSectionResizeMode(0, QHeaderView::Stretch);
	_pTree->header()->setSectionResizeMode(1, QHeaderView::ResizeToContents);
	pLayout->addWidget(_pTree, 1);

	QHBoxLayout* pBackupButtons = new QHBoxLayout;
	QPushButton* pButtonBackup = new QPushButton(Icons::get(Icons::COPY), tr("Copy Now"), this);
	pButtonBackup->setObjectName("buttonBackupNow");
	_pButtonRestore->setObjectName("buttonRestoreBackup");
	_pButtonRestore->setToolTip(tr("The selected copy takes the place of your statistics. They are copied first: nothing is lost"));
	QPushButton* pButtonFolder = new QPushButton(Icons::get(Icons::OPEN), tr("Open the Folder"), this);
	pButtonFolder->setObjectName("buttonBackupFolder");
	pBackupButtons->addWidget(pButtonBackup);
	pBackupButtons->addWidget(_pButtonRestore);
	pBackupButtons->addStretch(1);
	pBackupButtons->addWidget(pButtonFolder);
	pLayout->addLayout(pBackupButtons);

	pLayout->addSpacing(12);
	pLayout->addWidget(createTitle(tr("What you have played on another computer"), this));
	pLayout->addWidget(createText(tr("On the other computer, use File, Export Everything. Here, its attempts of the exercises and its songs played in YARG are added to yours: "
		"your statistics, your progress and the report of each song then have both. What is already here is skipped, and your settings are not changed."), this));
	QHBoxLayout* pImportButtons = new QHBoxLayout;
	QPushButton* pButtonImport = new QPushButton(Icons::get(Icons::ADD), tr("Add an Export..."), this);
	pButtonImport->setObjectName("buttonImportHistory");
	pImportButtons->addWidget(pButtonImport);
	pImportButtons->addStretch(1);
	pLayout->addLayout(pImportButtons);

	_pLabelMessage->setObjectName("labelHistoryMessage");
	_pLabelMessage->setWordWrap(true);
	_pLabelMessage->setTextFormat(Qt::PlainText);
	_pLabelMessage->setVisible(false);
	pLayout->addSpacing(6);
	pLayout->addWidget(_pLabelMessage);

	QHBoxLayout* pButtons = new QHBoxLayout;
	QPushButton* pButtonClose = new QPushButton(tr("Close"), this);
	pButtonClose->setDefault(true);
	pButtons->addStretch(1);
	pButtons->addWidget(pButtonClose);
	pLayout->addLayout(pButtons);

	connect(pButtonBackup, &QPushButton::clicked, this, &HistoryDlg::backup);
	connect(_pButtonRestore, &QPushButton::clicked, this, &HistoryDlg::restore);
	connect(pButtonFolder, &QPushButton::clicked, this, [this]() {_actions.openFolder();});
	connect(pButtonImport, &QPushButton::clicked, this, &HistoryDlg::import);
	connect(pButtonClose, &QPushButton::clicked, this, &QDialog::accept);
	connect(_pTree, &QTreeWidget::itemSelectionChanged, this, [this]() {_pButtonRestore->setEnabled(!_backups.empty() && _pTree->currentItem());});
	updateBackups();
	resize(560, 480);
}

QString HistoryDlg::getMessage() const
{
	return _pLabelMessage->isHidden() ? QString() : _pLabelMessage->text();
}

void HistoryDlg::setMessage(const QString& text, bool bError)
{
	_pLabelMessage->setText(text);
	_pLabelMessage->setStyleSheet(bError ? "color: #dc3c3d;" : QString());
	_pLabelMessage->setVisible(!text.isEmpty());
}

void HistoryDlg::updateBackups()
{
	_backups = _actions.getBackups();
	_pTree->clear();
	const QLocale locale;
	for (const Statistics::Backup& copy : _backups)
	{
		QTreeWidgetItem* pItem = new QTreeWidgetItem(_pTree, {getDateText(copy.date), locale.formattedDataSize(copy.size)});
		pItem->setToolTip(0, QDir::toNativeSeparators(copy.path));
		pItem->setTextAlignment(1, Qt::AlignRight|Qt::AlignVCenter);
	}
	if (_backups.empty())
	{
		new QTreeWidgetItem(_pTree, {tr("No copy yet: nothing was played")});
	}
	else
	{
		_pTree->setCurrentItem(_pTree->topLevelItem(0));
	}
	_pTree->setEnabled(!_backups.empty());
	_pButtonRestore->setEnabled(!_backups.empty());
}

void HistoryDlg::backup()
{
	QString path;
	const QString& error = _actions.backup(&path);
	updateBackups();
	setMessage(!error.isEmpty() ? error : path.isEmpty() ? tr("Nothing has changed since the last copy.") : tr("Copied: %1").arg(QDir::toNativeSeparators(path)), !error.isEmpty());
}

void HistoryDlg::restore()
{
	const int row = _pTree->indexOfTopLevelItem(_pTree->currentItem());
	if (row<0 || row>=int(_backups.size()))
	{
		return;
	}
	const Statistics::Backup copy = _backups[size_t(row)];
	const QString date = getDateText(copy.date);
	if (!_actions.confirm(tr("Restore a Copy"), tr("Your statistics become the ones of %1: what you have played after is not in your results anymore.\n\n"
		"The statistics of today are copied first: you can restore them in the same way.").arg(date), tr("Restore")))
	{
		return;
	}
	QApplication::setOverrideCursor(Qt::WaitCursor);
	const QString& error = _actions.restore(copy.path);
	QApplication::restoreOverrideCursor();
	updateBackups();
	setMessage(error.isEmpty() ? tr("Your statistics are now the ones of %1.").arg(date) : error, !error.isEmpty());
}

void HistoryDlg::import()
{
	const QString archive = _actions.chooseExport();
	if (archive.isEmpty())
	{
		return;
	}
	QApplication::setOverrideCursor(Qt::WaitCursor);
	HistoryImport::Result found;
	QString error = _actions.import(archive, found, false, Statistics::PlayerMap());
	QApplication::restoreOverrideCursor();
	if (!error.isEmpty() || found.isEmpty())
	{
		setMessage(error.isEmpty() ? tr("%1: nothing to add.").arg(found.name)+"\n"+found.getLines().join("\n") : error, !error.isEmpty());
		return;
	}
	Statistics::PlayerMap players;
	if (_actions.hasPlayers(found) ? !_actions.choosePlayers(found, players) : !_actions.confirm(tr("Add an Export"), tr("%1 has:").arg(found.name)+"\n\n"+found.getLines().join("\n")+"\n\n"+tr("Your statistics are copied first. Add it to your history?"), tr("Add")))
	{
		return;
	}
	QApplication::setOverrideCursor(Qt::WaitCursor);
	HistoryImport::Result done;
	error = _actions.import(archive, done, true, players);
	QApplication::restoreOverrideCursor();
	updateBackups();
	setMessage(error.isEmpty() ? tr("%1 is added to your history.").arg(done.name)+"\n"+done.getLines().join("\n") : error, !error.isEmpty());
}
