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

#include "MidiDevicesWidget.h"
#include "Icons.h"

#include <QtCore/QEvent>
#include <QtGui/QPainter>
#include <QtWidgets/QHBoxLayout>
#include <QtWidgets/QLabel>
#include <QtWidgets/QComboBox>
#include <QtWidgets/QPushButton>
#include <QtWidgets/QMessageBox>
#include <QtCore/QString>

#include <algorithm>

MidiDevicesWidget::MidiDevicesWidget(QWidget* pParent):QWidget(pParent),
	_bRunning(false)
{
	const int COMBO_BOX_WIDTH(170);

	QHBoxLayout* pLayout = new QHBoxLayout;
	pLayout->setContentsMargins(4,2,4,2);
	pLayout->setSpacing(8);

	_pPushButtonRun = new QPushButton(this);
	_pPushButtonRun->setObjectName("pushButtonRun");
	_pPushButtonRun->installEventFilter(this);
	connect(_pPushButtonRun, &QPushButton::clicked, this, [this]()
	{
		if (_bRunning)
		{
			onMidiStop();
		}
		else
		{
			onMidiStart();
		}
	});
	pLayout->addWidget(_pPushButtonRun);

	_pComboBoxMidiIn = new QComboBox(this);
	_pComboBoxMidiIn->setObjectName("comboBoxMidiIn");
	_pComboBoxMidiIn->setMaximumWidth(COMBO_BOX_WIDTH);
	_pComboBoxMidiIn->setToolTip(tr("Midi in: your drum kit"));
	pLayout->addWidget(_pComboBoxMidiIn);

	_pComboBoxMidiOut = new QComboBox(this);
	_pComboBoxMidiOut->setObjectName("comboBoxMidiOut");
	_pComboBoxMidiOut->setMaximumWidth(COMBO_BOX_WIDTH);
	_pComboBoxMidiOut->setToolTip(tr("Midi out: the port used by the game"));
	pLayout->addWidget(_pComboBoxMidiOut);

	_pLabelDevices = new QLabel(this);
	_pLabelDevices->setObjectName("labelDevices");
	_pLabelDevices->setTextFormat(Qt::PlainText);
	_pLabelDevices->setToolTip(tr("Midi in and midi out. Stop eProDrums to change them"));
	pLayout->addWidget(_pLabelDevices);

	setLayout(pLayout);
	setEngineReadyState();
}

MidiDevicesWidget::~MidiDevicesWidget()
{
}

void MidiDevicesWidget::updateButton(bool bHover)
{
	// The width never changes
	int width = 0;
	for (const QString& text : {tr("Start"), tr("Stop"), tr("Running")})
	{
		width = std::max(width, _pPushButtonRun->fontMetrics().horizontalAdvance(text));
	}
	_pPushButtonRun->setFixedWidth(width+60);

	// The color of the text is written because a style sheet keeps the one of the previous theme
	const QString style = QString("QPushButton {color: %1; background-color: rgba(%2); border: none; border-radius: 6px; padding: 6px 8px;}")
		.arg(palette().color(_pPushButtonRun->isEnabled() ? QPalette::Active : QPalette::Disabled, QPalette::WindowText).name());
	if (!_bRunning)
	{
		_pPushButtonRun->setText(tr("Start"));
		_pPushButtonRun->setIcon(Icons::get(Icons::PLAY));
		_pPushButtonRun->setToolTip(tr("Listen to the drum kit and send the notes to the game"));
		_pPushButtonRun->setStyleSheet(style.arg("128, 128, 128, 60"));
	}
	else if (bHover)
	{
		_pPushButtonRun->setText(tr("Stop"));
		_pPushButtonRun->setIcon(Icons::get(Icons::STOP));
		_pPushButtonRun->setStyleSheet(style.arg("239, 68, 68, 80"));
	}
	else
	{
		QPixmap pixmap(32, 32);
		pixmap.fill(Qt::transparent);
		{
			QPainter painter(&pixmap);
			painter.setRenderHint(QPainter::Antialiasing);
			painter.setPen(Qt::NoPen);
			painter.setBrush(QColor(34, 197, 94));
			painter.drawEllipse(QRectF(7, 7, 18, 18));
		}
		_pPushButtonRun->setText(tr("Running"));
		_pPushButtonRun->setIcon(QIcon(pixmap));
		_pPushButtonRun->setToolTip(tr("eProDrums is listening to the drum kit. Click to stop"));
		_pPushButtonRun->setStyleSheet(style.arg("34, 197, 94, 70"));
	}
}

bool MidiDevicesWidget::eventFilter(QObject* pObject, QEvent* pEvent)
{
	if (pObject==_pPushButtonRun && (pEvent->type()==QEvent::Enter || pEvent->type()==QEvent::Leave))
	{
		updateButton(pEvent->type()==QEvent::Enter);
	}
	return QWidget::eventFilter(pObject, pEvent);
}

/**
 * The theme has changed.
 */
void MidiDevicesWidget::changeEvent(QEvent* pEvent)
{
	if (pEvent->type()==QEvent::PaletteChange)
	{
		updateButton(false);
	}
	QWidget::changeEvent(pEvent);
}

void MidiDevicesWidget::updateStartable()
{
	_pPushButtonRun->setEnabled(_bRunning || (_pComboBoxMidiIn->count()>0 && _pComboBoxMidiOut->count()>0));
	updateButton(false); // The color of the text depends on the state
}

void MidiDevicesWidget::setEngineReadyState()
{
	_bRunning = false;
	_pLabelDevices->hide();
	_pComboBoxMidiIn->show();
	_pComboBoxMidiOut->show();
	updateStartable();
}

void MidiDevicesWidget::setEngineRunningState()
{
	_bRunning = true;
	_pLabelDevices->setText(_pComboBoxMidiIn->currentText()+" "+QChar(0x2192)+" "+_pComboBoxMidiOut->currentText());
	_pComboBoxMidiIn->hide();
	_pComboBoxMidiOut->hide();
	_pLabelDevices->show();
	updateStartable();
}

void MidiDevicesWidget::onMidiStart()
{
	if (getMidiInId() >= 0 && getMidiOutId() >= 0)
	{
		emit signalStart(
			_pComboBoxMidiIn->currentText(),
			_pComboBoxMidiOut->currentText(),
			getMidiInId(),
			getMidiOutId());
	}
	else
	{
		QMessageBox::critical(this, tr("Invalid devices"), tr("Invalid devices"));
	}
}

void MidiDevicesWidget::onMidiStop()
{
	emit signalStop();
}

void MidiDevicesWidget::onEngineStarted()
{
	setEngineRunningState();
}

void MidiDevicesWidget::onEngineStartFailed()
{
	setEngineReadyState();
}

void MidiDevicesWidget::onEngineStopped()
{
	setEngineReadyState();
}

bool MidiDevicesWidget::setMidiIn(const std::string& szMidiIn)
{
	int index = _pComboBoxMidiIn->findText(QString::fromUtf8(szMidiIn.c_str()));
	if (index>=0)
	{
		_pComboBoxMidiIn->setCurrentIndex(index);

		return true;
	}
	return false;
}

bool MidiDevicesWidget::setMidiOut(const std::string& szMidiOut)
{
	int index = _pComboBoxMidiOut->findText(QString::fromUtf8(szMidiOut.c_str()));
	if (index>=0)
	{
		_pComboBoxMidiOut->setCurrentIndex(index);
		return true;
	}
	return false;
}

int MidiDevicesWidget::getMidiInId() const
{
	int index = _pComboBoxMidiIn->currentIndex();
	if (index>=0)
	{
		return _pComboBoxMidiIn->itemData(index).toInt();
	}
	return -1;
}

int MidiDevicesWidget::getMidiOutId() const
{
	int index = _pComboBoxMidiOut->currentIndex();
	if (index>=0)
	{
		return _pComboBoxMidiOut->itemData(index).toInt();
	}
	return -1;
}

std::string MidiDevicesWidget::getMidiInString() const
{
	return _pComboBoxMidiIn->currentText().toStdString();
}

std::string MidiDevicesWidget::getMidiOutString() const
{
	return _pComboBoxMidiOut->currentText().toStdString();
}

void MidiDevicesWidget::setMidiInDevices(const MidiDevice::List& devices)
{
	_pComboBoxMidiIn->blockSignals(true);
	MidiDevice::List::const_iterator it = devices.begin();
	while (it!=devices.end())
	{
		const MidiDevice& device = *(it++);
		_pComboBoxMidiIn->addItem(QString::fromUtf8(device.szName.c_str()), device.id);
	}
	_pComboBoxMidiIn->blockSignals(false);

	updateStartable();
}

void MidiDevicesWidget::setMidiOutDevices(const MidiDevice::List& devices)
{
	_pComboBoxMidiOut->blockSignals(true);
	MidiDevice::List::const_iterator it = devices.begin();
	while (it!=devices.end())
	{
		const MidiDevice& device = *(it++);
		_pComboBoxMidiOut->addItem(QString::fromUtf8(device.szName.c_str()), device.id);
	}
	_pComboBoxMidiOut->blockSignals(false);

	updateStartable();
}
