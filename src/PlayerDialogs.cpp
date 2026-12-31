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
#include "PlayerDialogs.h"
#include "PlayerChoice.h"

#include <QtCore/QLocale>
#include <QtCore/QScopedValueRollback>
#include <QtCore/QSet>
#include <QtWidgets/QComboBox>
#include <QtWidgets/QDialogButtonBox>
#include <QtWidgets/QGridLayout>
#include <QtWidgets/QHBoxLayout>
#include <QtWidgets/QHeaderView>
#include <QtWidgets/QLabel>
#include <QtWidgets/QMessageBox>
#include <QtWidgets/QPushButton>
#include <QtWidgets/QRadioButton>
#include <QtWidgets/QTreeWidget>
#include <QtWidgets/QVBoxLayout>

#include <algorithm>
#include <set>

namespace
{
	const int ICON(22);
	const qint64 NEW_PLAYER(-1);
	const qint64 SKIPPED(-2);

	QLabel* createText(const QString& text, QWidget* pParent, bool bSoft=false)
	{
		QLabel* pLabel = new QLabel(text, pParent);
		pLabel->setWordWrap(true);
		pLabel->setTextFormat(Qt::PlainText);
		if (bSoft)
		{
			pLabel->setForegroundRole(QPalette::PlaceholderText);
		}
		return pLabel;
	}

	QIcon getIcon(const Players& players, const Players::Picture& picture, const QString& name)
	{
		QIcon icon;
		for (double ratio : {1., 1.5, 2.}) {icon.addPixmap(players.getPixmap(picture, name, ICON, ratio));}
		return icon;
	}
}

QString PlayerDialogs::getPlayedText(int songCount, int attemptCount)
{
	return QCoreApplication::translate("PlayerDialogs", "%1, %2").arg(songCount==1 ? QCoreApplication::translate("PlayerDialogs", "1 song") : QCoreApplication::translate("PlayerDialogs", "%1 songs").arg(songCount),
		attemptCount==1 ? QCoreApplication::translate("PlayerDialogs", "1 attempt") : QCoreApplication::translate("PlayerDialogs", "%1 attempts").arg(attemptCount));
}

QString PlayerDialogs::getProfileText(const SongHistory::Profile& profile)
{
	const QString text = profile.playCount==1 ? QCoreApplication::translate("PlayerDialogs", "1 song") : QCoreApplication::translate("PlayerDialogs", "%1 songs").arg(profile.playCount);
	return 2*profile.eliteCount>profile.playCount ? QCoreApplication::translate("PlayerDialogs", "%1, Elite Drums").arg(text) : text;
}

QString PlayerDialogs::getProfileName(const SongHistory::Profile& profile)
{
	return profile.name.isEmpty() ? QCoreApplication::translate("PlayerDialogs", "Unknown profile") : profile.name;
}

void PlayerDialogs::fillCombo(QComboBox* pCombo, const Players& players, qint64 without)
{
	pCombo->setIconSize(QSize(ICON, ICON));
	for (const Players::Player& player : players.getPlayers())
	{
		if (player.id!=without)
		{
			pCombo->addItem(PlayerChoice::getIcon(players, player.id, ICON), player.name, player.id);
		}
	}
}

QWidget* PlayerDialogs::createTitle(const QString& text, QWidget* pParent)
{
	QLabel* pLabel = createText(text, pParent);
	QFont font = pLabel->font();
	font.setBold(true);
	font.setPointSizeF(font.pointSizeF()*1.15);
	pLabel->setFont(font);
	return pLabel;
}

// ----- ProfilesDlg

ProfilesDlg::ProfilesDlg(Players& rPlayers, const std::vector<SongHistory::Profile>& profiles, QWidget* pParent):QDialog(pParent),
	_rPlayers(rPlayers),
	_profiles(profiles)
{
	setObjectName("dialogProfiles");
	setWindowTitle(tr("Players"));
	const Players::Player& first = _rPlayers.getPlayers().front();
	const bool bNamed = !_rPlayers.isDefaultName(first.id);

	// One person for each profile. The first player has played the most
	QStringList pictures = Players::getPictureKeys();
	for (size_t i=0; i<_profiles.size(); ++i)
	{
		const QString name = i==0 && bNamed ? first.name : _profiles[i].name.simplified();
		const bool bKnown = std::any_of(_candidates.begin(), _candidates.end(), [&name](const Candidate& candidate) {return candidate.name.compare(name, Qt::CaseInsensitive)==0;});
		if (i==0)
		{
			const bool bPicture = _rPlayers.isPictureChosen(first.id);
			_candidates.push_back(Candidate{first.id, _rPlayers.checkNewName(name).isEmpty() ? name : first.name, bPicture ? first.picture : Players::Picture{pictures.first(), QString(), QRectF()}});
			pictures.removeAll(_candidates.back().picture.key);
		}
		else if (!bKnown && _rPlayers.checkNewName(name).isEmpty())
		{
			_candidates.push_back(Candidate{Players::GUEST, name, Players::Picture{pictures.isEmpty() ? QString(Players::Picture::INITIAL) : pictures.takeFirst(), QString(), QRectF()}});
		}
	}

	QVBoxLayout* pLayout = new QVBoxLayout(this);
	pLayout->setSpacing(10);
	pLayout->addWidget(PlayerDialogs::createTitle(tr("Several players?"), this));
	pLayout->addWidget(createText(tr("%1 profiles of YARG have played drums on this computer. Who uses them? One person can have several.").arg(_profiles.size()), this));
	QGridLayout* pGrid = new QGridLayout;
	pGrid->setColumnStretch(1, 1);
	pGrid->setColumnMinimumWidth(2, 200);
	pGrid->setHorizontalSpacing(12);
	for (size_t i=0; i<_profiles.size(); ++i)
	{
		const SongHistory::Profile& profile = _profiles[i];
		const int row = int(i);
		QLabel* pName = createText(PlayerDialogs::getProfileName(profile), this);
		pName->setWordWrap(false);
		pGrid->addWidget(pName, row, 0);
		pGrid->addWidget(createText(PlayerDialogs::getProfileText(profile), this, true), row, 1);
		QComboBox* pCombo = new QComboBox(this);
		pCombo->setObjectName(QString("comboBoxProfile%1").arg(i));
		pCombo->setIconSize(QSize(ICON, ICON));
		int selected = i==0 ? 0 : -1;
		for (size_t j=0; j<_candidates.size(); ++j)
		{
			pCombo->addItem(getIcon(_rPlayers, _candidates[j].picture, _candidates[j].name), _candidates[j].name);
			selected = selected<0 && _candidates[j].name.compare(profile.name.simplified(), Qt::CaseInsensitive)==0 ? int(j) : selected;
		}
		pCombo->addItem(PlayerChoice::getIcon(_rPlayers, Players::GUEST, ICON), tr("Nobody, not counted"));
		pCombo->setCurrentIndex(selected<0 ? pCombo->count()-1 : selected);
		_combos.push_back(pCombo);
		pGrid->addWidget(pCombo, row, 2);
	}
	pLayout->addLayout(pGrid);
	pLayout->addWidget(createText(tr("The exercises already played stay with the first player, %1. You can give them to another player later.").arg(_candidates.front().name), this, true));

	QHBoxLayout* pButtons = new QHBoxLayout;
	QPushButton* pButtonAlone = new QPushButton(tr("I Am Alone"), this);
	pButtonAlone->setObjectName("buttonAlone");
	pButtonAlone->setToolTip(tr("All these profiles are yours: nothing changes in eProDrums"));
	pButtonAlone->setAutoDefault(false);
	QPushButton* pButtonOk = new QPushButton(tr("OK"), this);
	pButtonOk->setObjectName("buttonProfilesOk");
	pButtonOk->setDefault(true);
	QPushButton* pButtonLater = new QPushButton(tr("Later"), this);
	pButtonLater->setObjectName("buttonLater");
	pButtonLater->setToolTip(tr("It is asked again the next time. You can also do it in the settings, page Players"));
	pButtonLater->setAutoDefault(false);
	pButtons->addWidget(pButtonAlone);
	pButtons->addStretch(1);
	pButtons->addWidget(pButtonOk);
	pButtons->addWidget(pButtonLater);
	pLayout->addLayout(pButtons);
	connect(pButtonAlone, &QPushButton::clicked, this, [this]()
	{
		const QString& error = _rPlayers.takeAllProfiles();
		if (!error.isEmpty())
		{
			QMessageBox::warning(this, windowTitle(), error);
			return;
		}
		accept();
	});
	connect(pButtonOk, &QPushButton::clicked, this, [this]()
	{
		const QString& error = apply();
		if (!error.isEmpty())
		{
			QMessageBox::warning(this, windowTitle(), error);
			return;
		}
		accept();
		emit signalAnswered();
	});
	connect(pButtonLater, &QPushButton::clicked, this, &QDialog::reject);
	connect(&_rPlayers, &Players::signalChanged, this, [this]()
	{
		if (_rPlayers.isSeveral() && !_bApplying)
		{
			reject(); // The user has answered in another window, for example the settings
		}
	});
}

QString ProfilesDlg::apply()
{
	std::set<int> used;
	for (const QComboBox* pCombo : _combos) {used.insert(pCombo->currentIndex());}
	const int nobody = int(_candidates.size());
	std::set<int> persons = used;
	persons.erase(nobody);
	persons.insert(0); // The first player keeps the exercises
	if (persons.size()==1)
	{
		if (used.count(nobody)==0)
		{
			return _rPlayers.takeAllProfiles(); // One person
		}
		std::vector<Players::Profile> own, ignored;
		for (size_t i=0; i<_profiles.size(); ++i)
		{
			(_combos[i]->currentIndex()==nobody ? ignored : own).push_back(Players::Profile{_profiles[i].id, _profiles[i].name});
		}
		return _rPlayers.keepOwnProfiles(own, ignored, own);
	}
	const Players::Player* pFirst = _rPlayers.find(_candidates.front().id);
	if (!pFirst)
	{
		return tr("The players have changed. Choose them in the settings, page Players.");
	}
	const QScopedValueRollback<bool> applying(_bApplying, true);
	QString error = pFirst->name==_candidates.front().name ? QString() : _rPlayers.rename(_candidates.front().id, _candidates.front().name);
	for (const int index : persons)
	{
		Candidate& rCandidate = _candidates[size_t(index)];
		error = error.isEmpty() && rCandidate.id==Players::GUEST ? _rPlayers.add(rCandidate.name, &rCandidate.id) : error;
		error = error.isEmpty() ? _rPlayers.setPicture(rCandidate.id, rCandidate.picture) : error;
	}
	std::map<qint64, std::vector<Players::Profile>> profiles;
	for (size_t i=0; i<_profiles.size(); ++i)
	{
		const int index = _combos[i]->currentIndex();
		if (index<nobody)
		{
			profiles[_candidates[size_t(index)].id].push_back(Players::Profile{_profiles[i].id, _profiles[i].name});
		}
	}
	error = error.isEmpty() ? _rPlayers.setAllProfiles(profiles) : error;
	if (error.isEmpty())
	{
		_rPlayers.setQuestionAnswered();
	}
	return error;
}

// ----- RemovePlayerDlg

RemovePlayerDlg::RemovePlayerDlg(const Players& players, qint64 player, int songCount, int attemptCount, QWidget* pParent):QDialog(pParent),
	_pRadioGive(new QRadioButton(tr("Give them to"), this)),
	_pCombo(new QComboBox(this))
{
	const QString name = players.getName(player);
	setWindowTitle(tr("Remove a Player"));
	QVBoxLayout* pLayout = new QVBoxLayout(this);
	pLayout->setSpacing(10);
	QHBoxLayout* pTitle = new QHBoxLayout;
	QLabel* pPicture = new QLabel(this);
	pPicture->setPixmap(players.getPixmap(player, 28, devicePixelRatioF()));
	pTitle->addWidget(pPicture);
	pTitle->addWidget(PlayerDialogs::createTitle(tr("Remove %1?").arg(name), this), 1);
	pLayout->addLayout(pTitle);
	pLayout->addWidget(createText(tr("%1 has %2 of exercises.").arg(name, PlayerDialogs::getPlayedText(songCount, attemptCount)), this));
	_pRadioGive->setObjectName("radioButtonGive");
	_pRadioGive->setChecked(true);
	PlayerDialogs::fillCombo(_pCombo, players, player);
	_pCombo->setObjectName("comboBoxGiveTo");
	QHBoxLayout* pGive = new QHBoxLayout;
	pGive->addWidget(_pRadioGive);
	pGive->addWidget(_pCombo);
	pGive->addStretch(1);
	pLayout->addLayout(pGive);
	QRadioButton* pRadioDelete = new QRadioButton(tr("Delete them. This cannot be undone."), this);
	pRadioDelete->setObjectName("radioButtonDelete");
	pLayout->addWidget(pRadioDelete);
	pLayout->addWidget(createText(tr("The scores stay in YARG. A copy of the statistics is made first, see File, Backups and Import."), this, true));
	QDialogButtonBox* pButtons = new QDialogButtonBox(QDialogButtonBox::Cancel, this);
	QPushButton* pButtonRemove = pButtons->addButton(tr("Remove"), QDialogButtonBox::AcceptRole);
	pButtonRemove->setObjectName("buttonRemovePlayer");
	pLayout->addWidget(pButtons);
	connect(_pRadioGive, &QRadioButton::toggled, _pCombo, &QWidget::setEnabled);
	connect(pButtons, &QDialogButtonBox::accepted, this, &QDialog::accept);
	connect(pButtons, &QDialogButtonBox::rejected, this, &QDialog::reject);
}

qint64 RemovePlayerDlg::getGiveTo() const {return _pRadioGive->isChecked() ? _pCombo->currentData().toLongLong() : qint64(Players::GUEST);}

// ----- GiveAttemptsDlg

std::vector<GiveAttemptsDlg::Session> GiveAttemptsDlg::getSessions(const std::vector<Statistics::Attempt>& attempts)
{
	std::vector<const Statistics::Attempt*> sorted;
	for (const Statistics::Attempt& attempt : attempts) {sorted.push_back(&attempt);}
	std::stable_sort(sorted.begin(), sorted.end(), [](const Statistics::Attempt* pA, const Statistics::Attempt* pB) {return pA->date<pB->date;});
	std::vector<Session> sessions;
	for (const Statistics::Attempt* pAttempt : sorted)
	{
		if (sessions.empty() || sessions.back().last.secsTo(pAttempt->date)>60*PAUSE)
		{
			sessions.push_back(Session{pAttempt->date, pAttempt->date, std::vector<qint64>(), QStringList()});
		}
		Session& rSession = sessions.back();
		rSession.last = pAttempt->date;
		rSession.attempts.push_back(pAttempt->id);
		if (!rSession.exercises.contains(pAttempt->name))
		{
			rSession.exercises << pAttempt->name;
		}
	}
	std::reverse(sessions.begin(), sessions.end());
	if (sessions.size()>size_t(MAX_SESSIONS))
	{
		sessions.resize(MAX_SESSIONS);
	}
	return sessions;
}

GiveAttemptsDlg::GiveAttemptsDlg(const Players& players, qint64 from, const Statistics& statistics, QWidget* pParent):QDialog(pParent),
	_players(players),
	_statistics(statistics),
	_pComboFrom(new QComboBox(this)),
	_pComboTo(new QComboBox(this)),
	_pTree(new QTreeWidget(this))
{
	setWindowTitle(tr("Give Attempts to Another Player"));
	QVBoxLayout* pLayout = new QVBoxLayout(this);
	QHBoxLayout* pFrom = new QHBoxLayout;
	pFrom->addWidget(new QLabel(tr("Exercises played by"), this));
	_pComboFrom->setObjectName("comboBoxAttemptsFrom");
	PlayerDialogs::fillCombo(_pComboFrom, players);
	_pComboFrom->setCurrentIndex(std::max(0, _pComboFrom->findData(from)));
	pFrom->addWidget(_pComboFrom);
	pFrom->addStretch(1);
	pLayout->addLayout(pFrom);
	_pTree->setObjectName("treeSessions");
	_pTree->setRootIsDecorated(false);
	_pTree->setHeaderLabels({tr("Date"), tr("Hours"), tr("Attempts"), tr("Exercises")});
	_pTree->header()->setStretchLastSection(true);
	for (int column=0; column<3; ++column)
	{
		_pTree->header()->setSectionResizeMode(column, QHeaderView::ResizeToContents);
	}
	pLayout->addWidget(_pTree, 1);
	QHBoxLayout* pTo = new QHBoxLayout;
	pTo->addWidget(new QLabel(tr("Give to"), this));
	_pComboTo->setObjectName("comboBoxAttemptsTo");
	pTo->addWidget(_pComboTo);
	pTo->addStretch(1);
	QDialogButtonBox* pButtons = new QDialogButtonBox(QDialogButtonBox::Cancel, this);
	_pButtonGive = pButtons->addButton(QString(), QDialogButtonBox::AcceptRole);
	_pButtonGive->setObjectName("buttonGiveAttempts");
	pTo->addWidget(pButtons);
	pLayout->addLayout(pTo);
	connect(_pComboFrom, &QComboBox::currentIndexChanged, this, &GiveAttemptsDlg::updateSessions);
	connect(_pTree, &QTreeWidget::itemChanged, this, &GiveAttemptsDlg::updateButton);
	connect(pButtons, &QDialogButtonBox::accepted, this, &QDialog::accept);
	connect(pButtons, &QDialogButtonBox::rejected, this, &QDialog::reject);
	updateSessions();
	resize(620, 400);
}

void GiveAttemptsDlg::updateSessions()
{
	const qint64 from = _pComboFrom->currentData().toLongLong();
	const QVariant to = _pComboTo->currentData();
	_pComboTo->clear();
	PlayerDialogs::fillCombo(_pComboTo, _players, from);
	_pComboTo->setCurrentIndex(std::max(0, _pComboTo->findData(to)));
	_sessions = getSessions(_statistics.getAttempts(from));
	const QSignalBlocker blocker(_pTree);
	_pTree->clear();
	const QLocale locale;
	for (const Session& session : _sessions)
	{
		const QString hours = session.first==session.last ? locale.toString(session.first.time(), QLocale::ShortFormat)
			: QString("%1 - %2").arg(locale.toString(session.first.time(), QLocale::ShortFormat), locale.toString(session.last.time(), QLocale::ShortFormat));
		QTreeWidgetItem* pItem = new QTreeWidgetItem(_pTree, {locale.toString(session.first.date(), QLocale::ShortFormat), hours, QString::number(session.attempts.size()), session.exercises.join(", ")});
		pItem->setFlags(Qt::ItemIsEnabled|Qt::ItemIsSelectable|Qt::ItemIsUserCheckable);
		pItem->setCheckState(0, Qt::Unchecked);
		pItem->setTextAlignment(2, Qt::AlignRight|Qt::AlignVCenter);
		pItem->setToolTip(3, session.exercises.join("\n"));
	}
	updateButton();
}

std::vector<qint64> GiveAttemptsDlg::getAttempts() const
{
	std::vector<qint64> attempts;
	for (size_t i=0; i<_sessions.size(); ++i)
	{
		if (_pTree->topLevelItem(int(i))->checkState(0)==Qt::Checked)
		{
			attempts.insert(attempts.end(), _sessions[i].attempts.begin(), _sessions[i].attempts.end());
		}
	}
	return attempts;
}

qint64 GiveAttemptsDlg::getPlayer() const {return _pComboTo->currentData().toLongLong();}

void GiveAttemptsDlg::updateButton()
{
	const size_t count = getAttempts().size();
	_pButtonGive->setText(count==1 ? tr("Give 1 Attempt") : tr("Give %1 Attempts").arg(count));
	_pButtonGive->setEnabled(count>0);
}

// ----- ImportPlayersDlg

bool ImportPlayersDlg::isNeeded(const Players& players, const Statistics::Import& found)
{
	return found.players.size()>1 || (!found.players.empty() && players.isSeveral());
}

ImportPlayersDlg::ImportPlayersDlg(const Players& players, const Statistics::Import& found, const QStringList& lines, QWidget* pParent):QDialog(pParent),
	_players(players),
	_imported(found.players)
{
	setWindowTitle(tr("Add an Export"));
	QVBoxLayout* pLayout = new QVBoxLayout(this);
	pLayout->setSpacing(10);
	pLayout->addWidget(createText(_imported.size()==1 ? tr("This file has the results of one player of another computer. Who are they here?")
		: tr("This file has the results of %1 players of another computer. Who are they here?").arg(_imported.size()), this));
	const Statistics::PlayerMap& proposed = players.propose(_imported);
	QGridLayout* pGrid = new QGridLayout;
	pGrid->setColumnStretch(1, 1);
	pGrid->setColumnMinimumWidth(2, 200);
	pGrid->setHorizontalSpacing(12);
	for (size_t i=0; i<_imported.size(); ++i)
	{
		const Statistics::Player& row = _imported[i];
		const Players::Player& player = Players::parse(row, int(i)+1);
		const auto itCount = found.counts.find(row.id);
		pGrid->addWidget(createText(player.name, this), int(i), 0);
		pGrid->addWidget(createText(itCount==found.counts.end() ? QString() : itCount->second==1 ? tr("1 attempt") : tr("%1 attempts").arg(itCount->second), this, true), int(i), 1);
		QComboBox* pCombo = new QComboBox(this);
		pCombo->setObjectName(QString("comboBoxImported%1").arg(i));
		PlayerDialogs::fillCombo(pCombo, players);
		pCombo->addItem(tr("New player: %1").arg(Players::parse(players.createRow(row), 0).name), NEW_PLAYER);
		pCombo->addItem(tr("Nobody, not added"), SKIPPED);
		const auto itProposed = proposed.find(row.id);
		pCombo->setCurrentIndex(std::max(0, pCombo->findData(itProposed==proposed.end() || itProposed->second.id==0 ? NEW_PLAYER : itProposed->second.id)));
		_combos.push_back(pCombo);
		pGrid->addWidget(pCombo, int(i), 2);
	}
	pLayout->addLayout(pGrid);
	pLayout->addWidget(createText(lines.join("\n")+"\n"+tr("Your statistics are copied first."), this, true));
	QDialogButtonBox* pButtons = new QDialogButtonBox(QDialogButtonBox::Cancel, this);
	QPushButton* pButtonAdd = pButtons->addButton(tr("Add"), QDialogButtonBox::AcceptRole);
	pButtonAdd->setObjectName("buttonAddImported");
	for (QComboBox* pCombo : _combos)
	{
		connect(pCombo, &QComboBox::currentIndexChanged, this, [this, pButtonAdd]() {pButtonAdd->setEnabled(!getPlayers().empty());});
	}
	pLayout->addWidget(pButtons);
	connect(pButtons, &QDialogButtonBox::accepted, this, &QDialog::accept);
	connect(pButtons, &QDialogButtonBox::rejected, this, &QDialog::reject);
}

Statistics::PlayerMap ImportPlayersDlg::getPlayers() const
{
	Statistics::PlayerMap map;
	for (size_t i=0; i<_imported.size(); ++i)
	{
		const qint64 id = _combos[i]->currentData().toLongLong();
		if (id==NEW_PLAYER)
		{
			map[_imported[i].id] = _players.createRow(_imported[i]);
		}
		else if (id!=SKIPPED)
		{
			map[_imported[i].id].id = id;
		}
	}
	return map;
}
