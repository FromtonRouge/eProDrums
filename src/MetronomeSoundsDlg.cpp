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
#include "MetronomeSoundsDlg.h"
#include "ClickPatternWidget.h"
#include "Icons.h"

#include <QtCore/QDir>
#include <QtCore/QEvent>
#include <QtCore/QFileInfo>
#include <QtGui/QIcon>
#include <QtWidgets/QComboBox>
#include <QtWidgets/QDialogButtonBox>
#include <QtWidgets/QFileDialog>
#include <QtWidgets/QGridLayout>
#include <QtWidgets/QLabel>
#include <QtWidgets/QLineEdit>
#include <QtWidgets/QPushButton>
#include <QtWidgets/QSpinBox>

MetronomeSoundsDlg::MetronomeSoundsDlg(const MetronomeSounds& sounds, QWidget* pParent): QDialog(pParent),
	_sounds(sounds),
	_bUpdating(false)
{
	setWindowTitle(tr("Sounds of the Metronome"));

	QGridLayout* pLayout = new QGridLayout(this);
	pLayout->addWidget(new QLabel(tr("Volume"), this), 0, 1);
	pLayout->addWidget(new QLabel(tr("Frequency"), this), 0, 2);
	pLayout->addWidget(new QLabel(tr("Or sound file (wav, flac, mp3)"), this), 0, 3);

	const QString descriptions[] = {tr("First beat of a measure"), tr("Other beats"), tr("Between the beats"), tr("Not used by the default patterns")};
	for (int i=0; i<MetronomeSounds::COUNT; ++i)
	{
		const char letter = char('A'+i);
		const QString suffix = QString(QChar(letter));
		QLabel* pLetter = new QLabel(suffix, this);
		pLetter->setAlignment(Qt::AlignCenter);
		pLetter->setFixedSize(26, 22);
		pLetter->setStyleSheet(QString("background-color: %1; color: white; border-radius: 3px;").arg(ClickPatternWidget::getColor(letter).name()));
		pLetter->setToolTip(descriptions[i]);
		pLayout->addWidget(pLetter, i+1, 0);

		Row& rRow = _rows[i];
		rRow.pGain = new QSpinBox(this);
		rRow.pGain->setObjectName("spinBoxGain"+suffix);
		rRow.pGain->setRange(ClickSound::MIN_GAIN, ClickSound::MAX_GAIN);
		rRow.pGain->setSuffix(tr(" dB"));
		pLayout->addWidget(rRow.pGain, i+1, 1);

		rRow.pFrequency = new QSpinBox(this);
		rRow.pFrequency->setObjectName("spinBoxFrequency"+suffix);
		rRow.pFrequency->setRange(ClickSound::MIN_FREQUENCY, ClickSound::MAX_FREQUENCY);
		rRow.pFrequency->setSingleStep(10);
		rRow.pFrequency->setSuffix(tr(" Hz"));
		rRow.pFrequency->setKeyboardTracking(false);
		pLayout->addWidget(rRow.pFrequency, i+1, 2);

		rRow.pFile = new QLineEdit(this);
		rRow.pFile->setObjectName("lineEditFile"+suffix);
		rRow.pFile->setReadOnly(true);
		rRow.pFile->setMinimumWidth(170);
		pLayout->addWidget(rRow.pFile, i+1, 3);

		QPushButton* pBrowse = new QPushButton(tr("Browse..."), this);
		pBrowse->setAutoDefault(false);
		pLayout->addWidget(pBrowse, i+1, 4);

		rRow.pRemove = new QPushButton(Icons::get(Icons::CLOSE), QString(), this);
		rRow.pRemove->setObjectName("pushButtonRemove"+suffix);
		rRow.pRemove->setAutoDefault(false);
		rRow.pRemove->setToolTip(tr("Use the frequency"));
		pLayout->addWidget(rRow.pRemove, i+1, 5);

		connect(rRow.pGain, &QSpinBox::valueChanged, this, &MetronomeSoundsDlg::onChanged);
		connect(rRow.pFrequency, &QSpinBox::valueChanged, this, &MetronomeSoundsDlg::onChanged);
		connect(pBrowse, &QPushButton::clicked, this, [this, i]() {browse(i);});
		connect(rRow.pRemove, &QPushButton::clicked, this, [this, i]() {setFile(i, QString());});
		rRow.pGain->installEventFilter(this);
		rRow.pFrequency->installEventFilter(this);
	}

	_pLabelError = new QLabel(this);
	_pLabelError->setObjectName("labelError");
	_pLabelError->setWordWrap(true);
	pLayout->addWidget(_pLabelError, 5, 1, 1, 5);

	pLayout->addWidget(new QLabel(tr("Without a sound file"), this), 6, 1, 1, 2);
	_pComboBoxShape = new QComboBox(this);
	_pComboBoxShape->setObjectName("comboBoxShape");
	_pComboBoxShape->addItems({tr("Wood"), tr("Sine"), tr("Triangle"), tr("Square")}); // See MetronomeSounds::Shape
	pLayout->addWidget(_pComboBoxShape, 6, 3);
	_pSpinBoxLength = new QSpinBox(this);
	_pSpinBoxLength->setObjectName("spinBoxLength");
	_pSpinBoxLength->setRange(MetronomeSounds::MIN_LENGTH, MetronomeSounds::MAX_LENGTH);
	_pSpinBoxLength->setSuffix(tr(" ms"));
	_pSpinBoxLength->setToolTip(tr("Length of the sound"));
	pLayout->addWidget(_pSpinBoxLength, 6, 4);
	connect(_pComboBoxShape, &QComboBox::currentIndexChanged, this, &MetronomeSoundsDlg::onChanged);
	connect(_pSpinBoxLength, &QSpinBox::valueChanged, this, &MetronomeSoundsDlg::onChanged);
	_pComboBoxShape->installEventFilter(this);
	_pSpinBoxLength->installEventFilter(this);

	QDialogButtonBox* pButtons = new QDialogButtonBox(QDialogButtonBox::RestoreDefaults|QDialogButtonBox::Close, this);
	pButtons->button(QDialogButtonBox::RestoreDefaults)->setAutoDefault(false); // Not with the Enter key
	pButtons->button(QDialogButtonBox::Close)->setDefault(true);
	connect(pButtons, &QDialogButtonBox::rejected, this, &QDialog::close);
	connect(pButtons->button(QDialogButtonBox::RestoreDefaults), &QPushButton::clicked, this, [this]()
	{
		_sounds = MetronomeSounds();
		_pLabelError->clear();
		updateControls();
		emit signalChanged(_sounds);
	});
	pLayout->setColumnStretch(3, 1);
	pLayout->setRowStretch(7, 1);
	pLayout->addWidget(pButtons, 8, 0, 1, 6);
	updateControls();

	for (int i=0; i<MetronomeSounds::COUNT; ++i)
	{
		if (!_sounds.clicks[i].path.isEmpty() && !_sounds.clicks[i].samples)
		{
			_pLabelError->setText(tr("%1: this file can't be read, the frequency is used").arg(QChar('A'+i)));
		}
	}
}

bool MetronomeSoundsDlg::eventFilter(QObject* pObject, QEvent* pEvent)
{
	if (pEvent->type()==QEvent::Wheel)
	{
		pEvent->ignore();
		return true;
	}
	return QDialog::eventFilter(pObject, pEvent);
}

void MetronomeSoundsDlg::updateControls()
{
	_bUpdating = true;
	for (int i=0; i<MetronomeSounds::COUNT; ++i)
	{
		const ClickSound& sound = _sounds.clicks[i];
		const Row& row = _rows[i];
		row.pGain->setValue(sound.gain);
		row.pFrequency->setValue(sound.frequency);
		row.pFrequency->setEnabled(!sound.samples);
		row.pFile->setText(QFileInfo(sound.path).fileName());
		row.pFile->setToolTip(QDir::toNativeSeparators(sound.path));
		row.pRemove->setEnabled(!sound.path.isEmpty());
	}
	_pComboBoxShape->setCurrentIndex(_sounds.shape);
	_pSpinBoxLength->setValue(_sounds.length);
	_bUpdating = false;
}

void MetronomeSoundsDlg::onChanged()
{
	if (_bUpdating)
	{
		return;
	}
	for (int i=0; i<MetronomeSounds::COUNT; ++i)
	{
		_sounds.clicks[i].gain = _rows[i].pGain->value();
		_sounds.clicks[i].frequency = _rows[i].pFrequency->value();
	}
	_sounds.shape = _pComboBoxShape->currentIndex();
	_sounds.length = _pSpinBoxLength->value();
	emit signalChanged(_sounds);
}

void MetronomeSoundsDlg::setFile(int sound, const QString& path)
{
	ClickSound click = _sounds.clicks[sound];
	const QString error = click.setFile(path);
	_pLabelError->setText(error.isEmpty() ? QString() : QString("%1: %2").arg(QFileInfo(path).fileName(), error));
	if (error.isEmpty()) // Otherwise the previous sound is kept
	{
		_sounds.clicks[sound] = click;
		updateControls();
		emit signalChanged(_sounds);
	}
}

void MetronomeSoundsDlg::browse(int sound)
{
	QString directory;
	for (const ClickSound& click : _sounds.clicks)
	{
		directory = directory.isEmpty() ? QFileInfo(click.path).path() : directory;
		directory = directory=="." ? QString() : directory;
	}
	const QString path = QFileDialog::getOpenFileName(this, tr("Sound of the click %1").arg(QChar('A'+sound)), directory, tr("Sounds (*.wav *.flac *.mp3)"));
	if (!path.isEmpty())
	{
		setFile(sound, path);
	}
}
