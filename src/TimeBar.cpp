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

#include "TimeBar.h"
#include "Icons.h"
#include "TimeSlider.h"
#include "TimeSpinBox.h"
#include "MidiMessage.h"

#include <QtCore/QTime>
#include <QtWidgets/QButtonGroup>
#include <QtWidgets/QHBoxLayout>
#include <QtWidgets/QLabel>
#include <QtWidgets/QPushButton>
#include <QtWidgets/QToolButton>

TimeBar::TimeBar(QWidget* pParent):QWidget(pParent)
{
	QHBoxLayout* pLayout = new QHBoxLayout;
	pLayout->setContentsMargins(8, 6, 8, 6);
	pLayout->setSpacing(10);

	_pTimeSpinBox = new TimeSpinBox(this);
	connect(_pTimeSpinBox, SIGNAL(signalValueChanged(int)), this, SLOT(onTimeSpinBoxChanged(int)));
	pLayout->addWidget(_pTimeSpinBox);

	_pTimeSlider = new TimeSlider(this);
	connect(_pTimeSlider, SIGNAL(valueChanged(int)), this, SLOT(onTimeSliderChanged(int)));
	pLayout->addWidget(_pTimeSlider, 1);

	_pLabelEnd = new QLabel(this);
	_pLabelEnd->setToolTip(tr("End of the session"));
	pLayout->addWidget(_pLabelEnd);
	setMaximum(_pTimeSlider->maximum());

	_pButtonLanes = new QPushButton(tr("Lanes"), this);
	_pButtonLanes->setObjectName("buttonLanes");
	_pButtonLanes->setToolTip(tr("Graph with one lane for each pad"));
	_pButtonClassic = new QPushButton(tr("Classic"), this);
	_pButtonClassic->setObjectName("buttonClassic");
	_pButtonClassic->setToolTip(tr("Graph with all the pads on the same scale, to compare the velocities"));
	_pButtonScore = new QPushButton(tr("Score"), this);
	_pButtonScore->setObjectName("buttonScore");
	_pButtonScore->setToolTip(tr("Score of the exercise"));
	_pButtonSongs = new QPushButton(tr("Songs"), this);
	_pButtonSongs->setObjectName("buttonSongs");
	_pButtonSongs->setToolTip(tr("Songs played in YARG, and setlists"));
	QButtonGroup* pGroup = new QButtonGroup(this);
	QHBoxLayout* pButtonLayout = new QHBoxLayout;
	pButtonLayout->setSpacing(0);
	for (QPushButton* pButton : {_pButtonLanes, _pButtonClassic, _pButtonScore, _pButtonSongs})
	{
		pButton->setCheckable(true);
		pGroup->addButton(pButton);
		pButtonLayout->addWidget(pButton);
	}
	pLayout->addLayout(pButtonLayout);
	_pButtonFullScreen = new QToolButton(this);
	_pButtonFullScreen->setObjectName("buttonFullScreen");
	_pButtonFullScreen->setIcon(Icons::get(Icons::ZOOM_RESET));
	_pButtonFullScreen->setAutoRaise(true);
	_pButtonFullScreen->setToolTip(tr("Score on the full screen (F11)"));
	_pButtonFullScreen->setEnabled(false);
	connect(_pButtonFullScreen, &QToolButton::clicked, this, &TimeBar::signalFullScreen);
	pLayout->addWidget(_pButtonFullScreen);
	const auto onChosen = [this]()
	{
		if (!_pButtonScore->isChecked())
		{
			emit signalLanesChanged(_pButtonLanes->isChecked());
		}
		emit signalScoreChanged(_pButtonScore->isChecked());
	};
	for (QPushButton* pButton : {_pButtonLanes, _pButtonClassic, _pButtonScore})
	{
		connect(pButton, &QPushButton::clicked, this, onChosen);
	}
	connect(_pButtonSongs, &QPushButton::clicked, this, &TimeBar::signalSongs);

	setLayout(pLayout);
}

TimeBar::~TimeBar()
{
}

void TimeBar::setMaximum(int maximum)
{
	_pTimeSlider->setMaximum(maximum);
	const QTime end = QTime::fromMSecsSinceStartOfDay(maximum);
	_pLabelEnd->setText(end.toString(end.hour()>0 ? "h:mm:ss" : "mm:ss"));
}

void TimeBar::setLanes(bool state)
{
	(state ? _pButtonLanes : _pButtonClassic)->setChecked(true);
}

void TimeBar::setScore()
{
	_pButtonScore->setChecked(true);
}

void TimeBar::setSongs()
{
	_pButtonSongs->setChecked(true);
}

void TimeBar::setFullScreenEnabled(bool state)
{
	_pButtonFullScreen->setEnabled(state);
}

void TimeBar::setTimes(int value, int maximum)
{
	_pTimeSlider->blockSignals(true);
	setMaximum(maximum);
	_pTimeSlider->setValue(value);
	_pTimeSlider->blockSignals(false);

	_pTimeSpinBox->blockSignals(true);
	_pTimeSpinBox->setMilliseconds(_pTimeSlider->value());
	_pTimeSpinBox->blockSignals(false);
}

void TimeBar::onMidiOut(const MidiMessage& midiMessage)
{
	setTimes(midiMessage.getSentTimestamp(), midiMessage.getSentTimestamp());
}

void TimeBar::onTimeOffset(int offset)
{
	_pTimeSlider->setValue(_pTimeSlider->value()+offset);
}

void TimeBar::onTimeSliderChanged(int t)
{
	_pTimeSpinBox->blockSignals(true);
	_pTimeSpinBox->setMilliseconds(t);
	_pTimeSpinBox->blockSignals(false);

	emit signalTimeChanged(t);
}

void TimeBar::onTimeSpinBoxChanged(int t)
{
	_pTimeSlider->blockSignals(true);
	_pTimeSlider->setValue(t);
	_pTimeSlider->blockSignals(false);

	emit signalTimeChanged(t);
}
