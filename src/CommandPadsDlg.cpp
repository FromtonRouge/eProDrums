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
#include "CommandPadsDlg.h"
#include "Exercises.h"
#include "Pad.h"

#include <QtCore/QEvent>
#include <QtCore/QSignalBlocker>
#include <QtGui/QIcon>
#include <QtGui/QPixmap>
#include <QtWidgets/QComboBox>
#include <QtWidgets/QDialogButtonBox>
#include <QtWidgets/QGridLayout>
#include <QtWidgets/QLabel>
#include <QtWidgets/QPushButton>

CommandPadsDlg::CommandPadsDlg(Exercises& rExercises, QWidget* pParent): QDialog(pParent),
	_rExercises(rExercises)
{
	setWindowTitle(tr("Commands from the Drum Kit"));
	QGridLayout* pLayout = new QGridLayout(this);
	QLabel* pHelp = new QLabel(tr("At the end of an exercise, these pads are used in the list of the report. They do nothing while you play."), this);
	pHelp->setWordWrap(true);
	pLayout->addWidget(pHelp, 0, 0, 1, 2);

	const std::pair<QString, const char*> ROWS[Exercises::COMMAND_COUNT] = {{tr("Up"), "comboBoxUp"}, {tr("Down"), "comboBoxDown"}, {tr("Choose"), "comboBoxChoose"},
			{tr("Close the report"), "comboBoxCancel"}};
	for (int i=0; i<Exercises::COMMAND_COUNT; ++i)
	{
		QComboBox* pComboBox = new QComboBox(this);
		pComboBox->setObjectName(ROWS[i].second);
		for (const int padType : Exercises::getCommandPads())
		{
			QPixmap pixmap(12, 12);
			pixmap.fill(QColor(Pad::getDefaultColor(Pad::Type(padType))));
			pComboBox->addItem(QIcon(pixmap), Exercises::getCommandPadName(padType), padType);
		}
		pComboBox->installEventFilter(this);
		connect(pComboBox, &QComboBox::activated, this, [this, i, pComboBox]()
		{
			_rExercises.setPad(Exercises::DrumCommand(i), pComboBox->currentData().toInt());
			updateControls();
		});
		QLabel* pLabel = new QLabel(ROWS[i].first, this);
		pLabel->setBuddy(pComboBox);
		pLayout->addWidget(pLabel, i+1, 0);
		pLayout->addWidget(pComboBox, i+1, 1);
		_comboBoxes.push_back(pComboBox);
	}

	QDialogButtonBox* pButtons = new QDialogButtonBox(QDialogButtonBox::RestoreDefaults|QDialogButtonBox::Close, this);
	pButtons->button(QDialogButtonBox::RestoreDefaults)->setAutoDefault(false); // Not with the Enter key
	pButtons->button(QDialogButtonBox::RestoreDefaults)->setToolTip(tr("Same pads as in the menus of Rock Band"));
	pButtons->button(QDialogButtonBox::Close)->setDefault(true);
	connect(pButtons, &QDialogButtonBox::rejected, this, &QDialog::close);
	connect(pButtons->button(QDialogButtonBox::RestoreDefaults), &QPushButton::clicked, this, [this]()
	{
		for (int i=0; i<Exercises::COMMAND_COUNT; ++i)
		{
			_rExercises.setPad(Exercises::DrumCommand(i), Exercises::getDefaultPad(Exercises::DrumCommand(i)));
		}
		updateControls();
	});
	pLayout->setColumnStretch(1, 1);
	pLayout->setRowStretch(Exercises::COMMAND_COUNT+1, 1);
	pLayout->addWidget(pButtons, Exercises::COMMAND_COUNT+2, 0, 1, 2);
	updateControls();
}

void CommandPadsDlg::updateControls()
{
	for (int i=0; i<Exercises::COMMAND_COUNT; ++i)
	{
		const QSignalBlocker blocker(_comboBoxes[i]);
		_comboBoxes[i]->setCurrentIndex(_comboBoxes[i]->findData(_rExercises.getPad(Exercises::DrumCommand(i))));
	}
}

bool CommandPadsDlg::eventFilter(QObject* pObject, QEvent* pEvent)
{
	if (pEvent->type()==QEvent::Wheel)
	{
		pEvent->ignore();
		return true;
	}
	return QDialog::eventFilter(pObject, pEvent);
}
