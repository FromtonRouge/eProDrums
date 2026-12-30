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
#include "ObjectiveDlg.h"
#include "Objective.h"

#include <QtWidgets/QDialogButtonBox>
#include <QtWidgets/QHBoxLayout>
#include <QtWidgets/QLabel>
#include <QtWidgets/QPushButton>
#include <QtWidgets/QRadioButton>
#include <QtWidgets/QSpinBox>
#include <QtWidgets/QVBoxLayout>

ObjectiveDlg::ObjectiveDlg(const QString& song, const QString& best, int percent, QWidget* pParent): QDialog(pParent),
	_pRadioFullCombo(new QRadioButton(tr("A full combo"), this)),
	_pRadioPercent(new QRadioButton(tr("Right notes:"), this)),
	_pSpinPercent(new QSpinBox(this))
{
	setWindowTitle(tr("Objective"));
	QVBoxLayout* pLayout = new QVBoxLayout(this);
	QLabel* pLabelSong = new QLabel(song, this);
	pLabelSong->setTextFormat(Qt::PlainText);
	pLabelSong->setWordWrap(true);
	QFont font = pLabelSong->font();
	font.setBold(true);
	pLabelSong->setFont(font);
	pLayout->addWidget(pLabelSong);
	QLabel* pLabelBest = new QLabel(best.isEmpty() ? tr("You have not played it yet.") : tr("Your best result: %1").arg(best), this);
	pLabelBest->setObjectName("labelObjectiveBest");
	pLabelBest->setTextFormat(Qt::PlainText);
	pLabelBest->setWordWrap(true);
	pLayout->addWidget(pLabelBest);
	pLayout->addSpacing(6);
	pLayout->addWidget(new QLabel(tr("What do you want to reach in this song?"), this));

	_pRadioFullCombo->setObjectName("radioObjectiveFullCombo");
	_pRadioPercent->setObjectName("radioObjectivePercent");
	_pSpinPercent->setObjectName("spinObjectivePercent");
	_pSpinPercent->setRange(Objective::MIN_PERCENT, Objective::MAX_PERCENT);
	_pSpinPercent->setSuffix(tr(" %"));
	_pSpinPercent->setValue(percent);
	_pRadioPercent->setChecked(true);
	pLayout->addWidget(_pRadioFullCombo);
	QHBoxLayout* pLayoutPercent = new QHBoxLayout();
	pLayoutPercent->addWidget(_pRadioPercent);
	pLayoutPercent->addWidget(_pSpinPercent);
	pLayoutPercent->addStretch(1);
	pLayout->addLayout(pLayoutPercent);
	connect(_pRadioPercent, &QRadioButton::toggled, _pSpinPercent, &QWidget::setEnabled);

	QLabel* pLabelHelp = new QLabel(tr("With the hardest difficulty that you play, at the normal speed. It is followed in the tab Progress."), this);
	pLabelHelp->setWordWrap(true);
	pLayout->addSpacing(6);
	pLayout->addWidget(pLabelHelp);

	QDialogButtonBox* pButtons = new QDialogButtonBox(QDialogButtonBox::Cancel, this);
	QPushButton* pButtonSet = pButtons->addButton(tr("Set as an Objective"), QDialogButtonBox::AcceptRole);
	pButtonSet->setObjectName("buttonSetObjective");
	pButtonSet->setDefault(true);
	pLayout->addWidget(pButtons);
	connect(pButtons, &QDialogButtonBox::accepted, this, &QDialog::accept);
	connect(pButtons, &QDialogButtonBox::rejected, this, &QDialog::reject);
}

int ObjectiveDlg::getPercent() const
{
	return _pRadioFullCombo->isChecked() ? int(Objective::FULL_COMBO) : _pSpinPercent->value();
}
