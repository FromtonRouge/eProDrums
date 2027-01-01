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
#include "SoundCardDlg.h"

#include "GroupFrame.h"
#include "Icons.h"
#include "SoundProgram.h"

#include <QtCore/QSignalBlocker>
#include <QtWidgets/QComboBox>
#include <QtWidgets/QDialogButtonBox>
#include <QtWidgets/QGridLayout>
#include <QtWidgets/QHBoxLayout>
#include <QtWidgets/QHeaderView>
#include <QtWidgets/QLabel>
#include <QtWidgets/QPushButton>
#include <QtWidgets/QRadioButton>
#include <QtWidgets/QTableWidget>
#include <QtWidgets/QToolButton>
#include <QtWidgets/QVBoxLayout>

SoundCardDlg::SoundCardDlg(SoundProgram* pProgram, QWidget* pParent):QDialog(pParent),
	_pProgram(pProgram)
{
	setObjectName("dialogSoundCard");
	setWindowTitle(tr("Sound Card"));
	QVBoxLayout* pLayout = new QVBoxLayout(this);

	QGridLayout* pCard = new QGridLayout;
	GroupFrame::add(pLayout, "frameSoundCard")->addLayout(pCard);
	pCard->addWidget(new QLabel(tr("Driver"), this), 0, 0);
	QHBoxLayout* pDrivers = new QHBoxLayout;
	_pRadioWindows = new QRadioButton(tr("Windows"), this);
	_pRadioWindows->setObjectName("radioWindows");
	_pRadioAsio = new QRadioButton(tr("ASIO (shorter delay)"), this);
	_pRadioAsio->setObjectName("radioAsio");
	(_pProgram->getCard().bAsio ? _pRadioAsio : _pRadioWindows)->setChecked(true);
	pDrivers->addWidget(_pRadioWindows);
	pDrivers->addWidget(_pRadioAsio);
	pDrivers->addStretch(1);
	pCard->addLayout(pDrivers, 0, 1, 1, 2);
	pCard->addWidget(new QLabel(tr("Sound card"), this), 1, 0);
	_pComboBoxDevice = new QComboBox(this);
	_pComboBoxDevice->setObjectName("comboBoxSoundCard");
	_pComboBoxDevice->setSizeAdjustPolicy(QComboBox::AdjustToMinimumContentsLengthWithIcon);
	_pComboBoxDevice->setMinimumContentsLength(28);
	pCard->addWidget(_pComboBoxDevice, 1, 1);
	_pButtonPanel = new QPushButton(tr("Its Settings..."), this);
	_pButtonPanel->setObjectName("buttonCardSettings");
	_pButtonPanel->setToolTip(tr("Window of the ASIO driver: a smaller buffer gives a shorter delay, until the sound crackles"));
	pCard->addWidget(_pButtonPanel, 1, 2);
	pCard->setColumnStretch(1, 1);
	_pLabelDelay = new QLabel(this);
	_pLabelDelay->setObjectName("labelDelay");
	_pLabelDelay->setWordWrap(true);
	pCard->addWidget(_pLabelDelay, 2, 0, 1, 3);

	QVBoxLayout* pOutputs = GroupFrame::add(pLayout, "frameOutputs", tr("Names of the outputs"), 1);
	_pTable = new QTableWidget(0, 3, this);
	_pTable->setObjectName("tableOutputs");
	_pTable->setHorizontalHeaderLabels({tr("Output"), tr("Name"), QString()});
	_pTable->verticalHeader()->hide();
	_pTable->horizontalHeader()->setSectionResizeMode(1, QHeaderView::Stretch);
	_pTable->setSelectionMode(QAbstractItemView::NoSelection);
	_pTable->setMinimumHeight(150);
	pOutputs->addWidget(_pTable, 1);

	_pLabelWarning = new QLabel(tr("YARG has no sound any more? Some sound cards only accept one program in ASIO. Choose \"Windows\", or another sound card for YARG."), this);
	_pLabelWarning->setObjectName("labelAsioWarning");
	_pLabelWarning->setWordWrap(true);
	pLayout->addWidget(_pLabelWarning);

	QDialogButtonBox* pButtons = new QDialogButtonBox(QDialogButtonBox::Close, this);
	for (QAbstractButton* pButton : pButtons->buttons())
	{
		static_cast<QPushButton*>(pButton)->setAutoDefault(false); // Enter finishes the name of an output
	}
	_pButtonPanel->setAutoDefault(false);
	connect(pButtons, &QDialogButtonBox::rejected, this, &QDialog::reject);
	pLayout->addWidget(pButtons);

	connect(_pRadioAsio, &QRadioButton::toggled, this, [this](bool state)
	{
		// The first ASIO card, or the default one of Windows
		_pProgram->setCard(SoundProgram::Card{state, state ? _pProgram->getDevices(true).value(0) : QString()});
		updateDevices();
	});
	connect(_pComboBoxDevice, &QComboBox::activated, this, [this](int index)
	{
		_pProgram->setCard(SoundProgram::Card{_pRadioAsio->isChecked(), _pComboBoxDevice->itemData(index).toString()});
	});
	connect(_pButtonPanel, &QPushButton::clicked, _pProgram, &SoundProgram::showCardPanel);
	connect(_pTable, &QTableWidget::cellChanged, this, [this](int row, int column)
	{
		if (column==1)
		{
			_pProgram->setOutputName(row, _pTable->item(row, 1)->text());
		}
	});
	connect(_pProgram, &SoundProgram::signalDevicesChanged, this, &SoundCardDlg::updateDevices);
	connect(_pProgram, &SoundProgram::signalChanged, this, &SoundCardDlg::updateState);
	updateDevices();
	updateState();
	_pProgram->setNeeded(true); // The outputs are the ones of the card which is open
	_pProgram->findDevices();
	resize(520, 440);
}

SoundCardDlg::~SoundCardDlg()
{
	_pProgram->setNeeded(false);
}

void SoundCardDlg::updateDevices()
{
	const SoundProgram::Card& card = _pProgram->getCard();
	const QStringList& devices = _pProgram->getDevices(card.bAsio);
	const QSignalBlocker blocker(_pComboBoxDevice);
	_pComboBoxDevice->clear();
	if (!card.bAsio)
	{
		_pComboBoxDevice->addItem(tr("Default sound card"), QString());
	}
	for (const QString& device : devices)
	{
		_pComboBoxDevice->addItem(device, device);
	}
	if (_pComboBoxDevice->findData(card.device)<0)
	{
		_pComboBoxDevice->addItem(card.device.isEmpty() ? tr("No ASIO driver") : tr("%1 (not connected)").arg(card.device), card.device);
	}
	_pComboBoxDevice->setCurrentIndex(_pComboBoxDevice->findData(card.device));
	_pRadioAsio->setEnabled(card.bAsio || !_pProgram->getDevices(true).isEmpty());
	_pRadioAsio->setToolTip(_pRadioAsio->isEnabled() ? QString() : tr("No ASIO driver is installed: see the site of the maker of your sound card"));
}

void SoundCardDlg::updateState()
{
	const SoundProgram::State& state = _pProgram->getState();
	const bool bAsio = _pProgram->getCard().bAsio;
	_pButtonPanel->setVisible(bAsio);
	_pButtonPanel->setEnabled(state.bRunning);
	_pLabelWarning->setVisible(bAsio);
	_pLabelDelay->setText(!state.error.isEmpty() ? state.error : !state.bRunning ? tr("The sound card is being opened...")
		: tr("Delay from a hit to its sound: about %1 ms, and the one of the drum kit").arg(qRound(state.latency)));
	updateOutputs();
}

void SoundCardDlg::updateOutputs()
{
	const int count = _pProgram->getPairCount();
	const QSignalBlocker blocker(_pTable);
	if (_pTable->rowCount()!=count)
	{
		_pTable->setRowCount(0);
		for (int i=0; i<count; ++i)
		{
			_pTable->insertRow(i);
			QTableWidgetItem* pItem = new QTableWidgetItem(QString("%1-%2").arg(2*i+1).arg(2*i+2));
			pItem->setFlags(Qt::ItemIsEnabled);
			_pTable->setItem(i, 0, pItem);
			_pTable->setItem(i, 1, new QTableWidgetItem());
			QToolButton* pButton = new QToolButton(_pTable);
			pButton->setObjectName(QString("buttonTestOutput%1").arg(i));
			pButton->setAutoRaise(true);
			pButton->setIcon(Icons::get(Icons::PLAY));
			pButton->setText(tr("Test"));
			pButton->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
			connect(pButton, &QToolButton::clicked, this, [this, i]() {_pProgram->playTest(i);});
			_pTable->setCellWidget(i, 2, pButton);
		}
	}
	for (int i=0; i<count; ++i)
	{
		_pTable->item(i, 1)->setText(_pProgram->getOutputName(i));
		_pTable->cellWidget(i, 2)->setEnabled(_pProgram->getState().bRunning);
	}
}
