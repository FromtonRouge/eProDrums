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
#include "PlayersPage.h"
#include "Exercises.h"
#include "Icons.h"
#include "PictureDlg.h"
#include "PlayerChoice.h"
#include "PlayerDialogs.h"
#include "Songs.h"

#include <QtCore/QMimeData>
#include <QtCore/QPointer>
#include <QtCore/QTimer>
#include <QtCore/QUrl>
#include <QtGui/QDragEnterEvent>
#include <QtGui/QDropEvent>
#include <QtGui/QMouseEvent>
#include <QtWidgets/QCheckBox>
#include <QtWidgets/QHBoxLayout>
#include <QtWidgets/QHeaderView>
#include <QtWidgets/QLabel>
#include <QtWidgets/QLineEdit>
#include <QtWidgets/QMenu>
#include <QtWidgets/QMessageBox>
#include <QtWidgets/QPushButton>
#include <QtWidgets/QSpinBox>
#include <QtWidgets/QTableWidget>
#include <QtWidgets/QToolButton>
#include <QtWidgets/QVBoxLayout>

#include <functional>

namespace
{
	const int PICTURE(28);

	enum Column
	{
		COLUMN_PLAYER,
		COLUMN_PROFILES,
		COLUMN_PLAYED,
		COLUMN_COUNT
	};

	/// The picture of a player: a click changes it, and a file can be dropped on it
	class PictureButton : public QToolButton
	{
	public:
		PictureButton(const std::function<void(const QString&)>& edit, QWidget* pParent):QToolButton(pParent), _edit(edit)
		{
			setAutoRaise(true);
			setAcceptDrops(true);
			setIconSize(QSize(PICTURE, PICTURE));
			connect(this, &QToolButton::clicked, this, [this]() {_edit(QString());});
		}

	protected:
		void dragEnterEvent(QDragEnterEvent* pEvent) override
		{
			if (!getFile(pEvent->mimeData()).isEmpty())
			{
				pEvent->acceptProposedAction();
			}
		}

		void dropEvent(QDropEvent* pEvent) override
		{
			const QString file = getFile(pEvent->mimeData());
			pEvent->acceptProposedAction();
			const std::function<void(const QString&)> edit = _edit;
			QTimer::singleShot(0, window(), [edit, file]() {edit(file);}); // The other application waits for the end of the drop
		}

	private:
		static QString getFile(const QMimeData* pData) {return pData->urls().size()==1 ? pData->urls().front().toLocalFile() : QString();}

	private:
		std::function<void(const QString&)>	_edit;
	};

	/// It stays open: several profiles can be checked
	class ProfilesMenu : public QMenu
	{
	public:
		explicit ProfilesMenu(QWidget* pParent):QMenu(pParent) {}

	protected:
		void mouseReleaseEvent(QMouseEvent* pEvent) override
		{
			QAction* pAction = actionAt(pEvent->position().toPoint());
			if (pAction && pAction->isEnabled() && pAction->isCheckable())
			{
				pAction->trigger();
				return;
			}
			QMenu::mouseReleaseEvent(pEvent);
		}
	};
}

PlayersPage::PlayersPage(Songs& rSongs, QWidget* pParent):QWidget(pParent),
	_rSongs(rSongs),
	_rPlayers(rSongs.getExercises().getPlayers()),
	_pTable(new QTableWidget(0, COLUMN_COUNT, this)),
	_bUpdating(false)
{
	setObjectName("pagePlayers");
	QVBoxLayout* pLayout = new QVBoxLayout(this);
	QLabel* pHelp = new QLabel(tr("Each player has their own results, objectives and last settings. The drum kit, the songs and the list of exercises are the same for everybody. "
		"With only one player, nothing is displayed in the main window."), this);
	pHelp->setWordWrap(true);
	pLayout->addWidget(pHelp);

	_pTable->setObjectName("tablePlayers");
	_pTable->setHorizontalHeaderLabels({tr("Player"), tr("Profiles of YARG"), tr("Played")});
	_pTable->verticalHeader()->hide();
	_pTable->verticalHeader()->setDefaultSectionSize(PICTURE+10);
	_pTable->horizontalHeader()->setSectionResizeMode(COLUMN_PLAYER, QHeaderView::Stretch);
	_pTable->horizontalHeader()->setSectionResizeMode(COLUMN_PROFILES, QHeaderView::Stretch);
	_pTable->horizontalHeader()->setSectionResizeMode(COLUMN_PLAYED, QHeaderView::ResizeToContents);
	_pTable->horizontalHeader()->setHighlightSections(false);
	_pTable->setSelectionBehavior(QAbstractItemView::SelectRows);
	_pTable->setSelectionMode(QAbstractItemView::SingleSelection);
	_pTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
	_pTable->setShowGrid(false);
	pLayout->addWidget(_pTable, 1);

	QHBoxLayout* pButtons = new QHBoxLayout;
	const auto addButton = [this, pButtons](const char* szName, Icons::Type icon, const QString& text)
	{
		QPushButton* pButton = new QPushButton(Icons::get(icon), text, this);
		pButton->setObjectName(szName);
		pButton->setAutoDefault(false);
		pButtons->addWidget(pButton);
		return pButton;
	};
	QPushButton* pButtonAdd = addButton("buttonPlayerAdd", Icons::ADD, tr("Add"));
	_pButtonRemove = addButton("buttonPlayerRemove", Icons::REMOVE, tr("Remove..."));
	pButtons->addStretch(1);
	_pButtonGive = addButton("buttonPlayerGive", Icons::MOVE_UP, tr("Give Attempts to Another Player..."));
	_pButtonGive->setIcon(QIcon());
	_pButtonGive->setToolTip(tr("Exercises which were played by somebody else"));
	pLayout->addLayout(pButtons);

	QHBoxLayout* pAsk = new QHBoxLayout;
	_pCheckBoxAsk = new QCheckBox(tr("Before an exercise, ask who plays after a pause of"), this);
	_pCheckBoxAsk->setObjectName("checkBoxAskPlayer");
	_pCheckBoxAsk->setToolTip(tr("Each player hits the pad under their picture. Never asked while a song of YARG is played"));
	_pSpinBoxPause = new QSpinBox(this);
	_pSpinBoxPause->setObjectName("spinBoxAskPause");
	_pSpinBoxPause->setRange(Players::MIN_PAUSE, Players::MAX_PAUSE);
	_pSpinBoxPause->setSuffix(tr(" min"));
	pAsk->addWidget(_pCheckBoxAsk);
	pAsk->addWidget(_pSpinBoxPause);
	pAsk->addStretch(1);
	pLayout->addLayout(pAsk);
	_pCheckBoxRanking = new QCheckBox(tr("Ranking between the players"), this);
	_pCheckBoxRanking->setObjectName("checkBoxRanking");
	_pCheckBoxRanking->setToolTip(tr("In the tab Progress and under the result of a song"));
	pLayout->addWidget(_pCheckBoxRanking);
	_pLabelNobody = new QLabel(this);
	_pLabelNobody->setObjectName("labelProfilesNobody");
	_pLabelNobody->setWordWrap(true);
	_pLabelNobody->setTextFormat(Qt::PlainText);
	_pLabelNobody->setForegroundRole(QPalette::PlaceholderText);
	pLayout->addWidget(_pLabelNobody);

	connect(pButtonAdd, &QPushButton::clicked, this, &PlayersPage::addPlayer);
	connect(_pButtonRemove, &QPushButton::clicked, this, &PlayersPage::removePlayer);
	connect(_pButtonGive, &QPushButton::clicked, this, &PlayersPage::giveAttempts);
	connect(_pCheckBoxAsk, &QCheckBox::clicked, this, [this](bool bChecked) {_rPlayers.setAsk(bChecked);});
	connect(_pSpinBoxPause, &QSpinBox::valueChanged, this, [this](int minutes)
	{
		if (!_bUpdating)
		{
			_rPlayers.setAskPause(minutes);
		}
	});
	connect(_pCheckBoxRanking, &QCheckBox::clicked, this, [this](bool bChecked) {_rPlayers.setRanking(bChecked);});

	// Queued: a widget of the table can be at the origin of the change
	connect(&_rPlayers, &Players::signalChanged, this, &PlayersPage::updatePlayers, Qt::QueuedConnection);
	connect(&_rSongs.getHistory(), &SongHistory::signalChanged, this, &PlayersPage::updatePlayers, Qt::QueuedConnection);
	updatePlayers();
}

void PlayersPage::showEvent(QShowEvent* pEvent)
{
	QWidget::showEvent(pEvent);
	_rSongs.use(); // The profiles are in the scores of YARG
}

qint64 PlayersPage::getSelected() const
{
	const int row = _pTable->currentRow();
	const std::vector<Players::Player>& players = _rPlayers.getPlayers();
	return row>=0 && row<int(players.size()) ? players[size_t(row)].id : qint64(Players::GUEST);
}

void PlayersPage::showError(const QString& error)
{
	if (!error.isEmpty())
	{
		QMessageBox::warning(this, tr("Players"), error);
	}
}

void PlayersPage::updatePlayers()
{
	// The name which is typed is not lost
	const QLineEdit* pEdit = qobject_cast<QLineEdit*>(focusWidget());
	if (pEdit && pEdit->isModified() && pEdit->hasFocus())
	{
		return;
	}

	// Nor the menu where several profiles can be checked
	const QList<QMenu*> menus = _pTable->findChildren<QMenu*>();
	_bWaiting = std::any_of(menus.begin(), menus.end(), [](const QMenu* pMenu) {return pMenu->isVisible();});
	if (_bWaiting)
	{
		return;
	}
	_bUpdating = true;
	const int current = _pTable->currentRow();
	const std::vector<Players::Player>& players = _rPlayers.getPlayers();
	const std::vector<SongHistory::Profile>& profiles = _rSongs.getHistory().getProfiles();
	const bool bSeveral = _rPlayers.isSeveral();
	const bool bAll = _rPlayers.hasAllProfiles();
	_pTable->setRowCount(0);
	_pTable->setRowCount(int(players.size()));
	for (size_t i=0; i<players.size(); ++i)
	{
		const Players::Player& player = players[i];
		const int row = int(i);
		const qint64 id = player.id;
		for (int column=0; column<COLUMN_COUNT; ++column) {_pTable->setItem(row, column, new QTableWidgetItem());}

		QWidget* pCell = new QWidget(_pTable);
		QHBoxLayout* pCellLayout = new QHBoxLayout(pCell);
		pCellLayout->setContentsMargins(4, 0, 4, 0);
		PictureButton* pPicture = new PictureButton([this, id](const QString& file) {PictureDlg::edit(_rPlayers, id, window(), file);}, pCell);
		pPicture->setObjectName(QString("buttonPicture%1").arg(row));
		pPicture->setIcon(PlayerChoice::getIcon(_rPlayers, id, PICTURE));
		pPicture->setToolTip(tr("Change the picture. You can also drop an image here"));
		pCellLayout->addWidget(pPicture);
		QLineEdit* pName = new QLineEdit(player.name, pCell);
		pName->setObjectName(QString("lineEditPlayer%1").arg(row));
		pName->setMaxLength(Players::MAX_NAME);
		pName->setToolTip(tr("Name of the player"));
		pName->installEventFilter(this);
		pName->setProperty("row", row);
		connect(pName, &QLineEdit::editingFinished, this, [this, row, pName]()
		{
			if (pName->isModified())
			{
				pName->setModified(false);
				rename(row, pName->text());
			}
		});
		pCellLayout->addWidget(pName, 1);
		_pTable->setCellWidget(row, COLUMN_PLAYER, pCell);

		QPushButton* pProfiles = new QPushButton(_pTable);
		pProfiles->setObjectName(QString("buttonProfiles%1").arg(row));
		pProfiles->setAutoDefault(false);
		ProfilesMenu* pMenu = new ProfilesMenu(pProfiles);
		connect(pMenu, &QMenu::aboutToHide, this, [this]()
		{
			if (_bWaiting)
			{
				QMetaObject::invokeMethod(this, &PlayersPage::updatePlayers, Qt::QueuedConnection);
			}
		});
		QStringList names;
		for (const SongHistory::Profile& profile : profiles)
		{
			const QString name = PlayerDialogs::getProfileName(profile);
			const bool bOwn = _rPlayers.getProfileOwner(profile.id)==player.id;
			if (bOwn)
			{
				names << name;
			}
			QAction* pAction = pMenu->addAction(QString(name).replace("&", "&&")+"\t"+PlayerDialogs::getProfileText(profile));
			pAction->setCheckable(true);
			pAction->setChecked(bOwn);
			const QString profileId = profile.id;
			connect(pAction, &QAction::triggered, this, [this, id, profileId](bool bChecked) {toggleProfile(id, profileId, bChecked);});
		}
		pProfiles->setText(names.isEmpty() ? tr("None") : !bAll ? names.join(", ").replace("&", "&&") : tr("All"));
		pProfiles->setToolTip(names.join("\n"));
		pProfiles->setEnabled(!bAll && !profiles.empty());
		pProfiles->setMenu(pMenu);
		_pTable->setCellWidget(row, COLUMN_PROFILES, pProfiles);
		QLabel* pPlayed = new QLabel(PlayerDialogs::getPlayedText(int(_rSongs.getHistory().getPlays(id).size()), int(_rSongs.getExercises().getStatistics().getAttempts(id).size())), _pTable);
		pPlayed->setContentsMargins(8, 0, 8, 0); // Beside the mark of the selected row
		_pTable->setCellWidget(row, COLUMN_PLAYED, pPlayed);
	}
	_pTable->selectRow(std::clamp(current, 0, int(players.size())-1));
	_pButtonRemove->setEnabled(bSeveral);
	_pButtonGive->setEnabled(bSeveral);
	_pCheckBoxAsk->setEnabled(bSeveral);
	_pCheckBoxAsk->setChecked(_rPlayers.isAsk());
	_pSpinBoxPause->setEnabled(bSeveral);
	_pSpinBoxPause->setValue(_rPlayers.getAskPause());
	_pCheckBoxRanking->setEnabled(bSeveral);
	_pCheckBoxRanking->setChecked(_rPlayers.isRanking());

	QStringList nobody;
	for (const SongHistory::Profile& profile : profiles)
	{
		if (_rPlayers.getProfileOwner(profile.id)==Players::GUEST)
		{
			nobody << tr("%1 (%2, not counted)").arg(PlayerDialogs::getProfileName(profile), PlayerDialogs::getProfileText(profile));
		}
	}
	_pLabelNobody->setText(nobody.isEmpty() ? QString() : nobody.size()==1 ? tr("Profile of YARG without a player: %1.").arg(nobody.first()) : tr("Profiles of YARG without a player: %1.").arg(nobody.join(", ")));
	_pLabelNobody->setVisible(!nobody.isEmpty());
	_bUpdating = false;
}

void PlayersPage::toggleProfile(qint64 player, const QString& profile, bool bChecked)
{
	_rSongs.resolveProfiles();
	const Players::Player* pPlayer = _rPlayers.find(player);
	if (!pPlayer)
	{
		return;
	}
	std::vector<Players::Profile> profiles;
	for (const Players::Profile& own : pPlayer->profiles)
	{
		if (own.id!=profile)
		{
			profiles.push_back(own);
		}
	}
	if (bChecked)
	{
		for (const Players::Profile& known : Songs::toProfiles(_rSongs.getHistory().getProfiles()))
		{
			if (known.id==profile)
			{
				profiles.push_back(known);
			}
		}
	}
	showError(_rPlayers.setProfiles(player, profiles));
}

void PlayersPage::rename(int row, const QString& name)
{
	const std::vector<Players::Player>& players = _rPlayers.getPlayers();
	if (row<int(players.size()) && players[size_t(row)].name!=name.simplified())
	{
		showError(_rPlayers.rename(players[size_t(row)].id, name));
	}
	updatePlayers();
}

void PlayersPage::addPlayer()
{
	// The user types the name in the table
	QString error;
	for (int i=int(_rPlayers.getPlayers().size())+1; i<1000; ++i)
	{
		const QString name = tr("Player %1").arg(i);
		if (!_rPlayers.find(name))
		{
			error = _rPlayers.add(name);
			break;
		}
	}
	showError(error);
	updatePlayers();
	const int row = _pTable->rowCount()-1;
	if (error.isEmpty() && row>0)
	{
		_pTable->selectRow(row);
		QPointer<PlayersPage> pThis(this);
		QTimer::singleShot(0, this, [this, row]() // After the other changes of the table
		{
			if (QLineEdit* pName = findChild<QLineEdit*>(QString("lineEditPlayer%1").arg(row)))
			{
				pName->setFocus();
				pName->selectAll();
			}
		});
	}
}

void PlayersPage::removePlayer()
{
	const qint64 player = getSelected();
	if (player==Players::GUEST || !_rPlayers.isSeveral())
	{
		return;
	}
	RemovePlayerDlg dialog(_rPlayers, player, int(_rSongs.getHistory().getPlays(player).size()), int(_rSongs.getExercises().getStatistics().getAttempts(player).size()), this);
	if (dialog.exec()==QDialog::Accepted)
	{
		showError(_rSongs.removePlayer(player, dialog.getGiveTo()));
	}
}

void PlayersPage::giveAttempts()
{
	GiveAttemptsDlg dialog(_rPlayers, getSelected(), _rSongs.getExercises().getStatistics(), this);
	if (dialog.exec()==QDialog::Accepted)
	{
		showError(_rPlayers.giveAttempts(dialog.getAttempts(), dialog.getPlayer()));
	}
}

/// The row of the name which is typed is the selected one
bool PlayersPage::eventFilter(QObject* pObject, QEvent* pEvent)
{
	if (pEvent->type()==QEvent::FocusIn && !_bUpdating)
	{
		_pTable->selectRow(pObject->property("row").toInt());
	}
	return QWidget::eventFilter(pObject, pEvent);
}
