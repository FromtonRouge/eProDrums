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

#include "TrainingSongDlg.h"
#include "Songs.h"

#include <QtCore/QDir>
#include <QtCore/QUrl>
#include <QtGui/QDesktopServices>
#include <QtWidgets/QCheckBox>
#include <QtWidgets/QComboBox>
#include <QtWidgets/QDialogButtonBox>
#include <QtWidgets/QFileDialog>
#include <QtWidgets/QFormLayout>
#include <QtWidgets/QHBoxLayout>
#include <QtWidgets/QLabel>
#include <QtWidgets/QLineEdit>
#include <QtWidgets/QMenu>
#include <QtWidgets/QPushButton>
#include <QtWidgets/QSpinBox>

TrainingSongDlg::TrainingSongDlg(Songs* pSongs, QWidget* pParent):QDialog(pParent),
	_pSongs(pSongs)
{
	setWindowTitle(tr("Song for YARG"));
	const TrainingSong::Options& options = _pSongs->getTrainingOptions();
	QVBoxLayout* pLayout = new QVBoxLayout(this);
	QLabel* pLabel = new QLabel(tr("eProDrums makes a song with what you miss the most often: you learn to read it on the highway, with the colors of YARG."), this);
	pLabel->setWordWrap(true);
	pLayout->addWidget(pLabel);
	QFormLayout* pForm = new QFormLayout();
	pLayout->addLayout(pForm);

	_pEditTitle = new QLineEdit(options.title, this);
	_pEditTitle->setObjectName("editTrainingTitle");
	pForm->addRow(tr("Title"), _pEditTitle);
	_pSpinTempo = new QSpinBox(this);
	_pSpinTempo->setObjectName("spinTrainingTempo");
	_pSpinTempo->setRange(TrainingSong::MIN_TEMPO, TrainingSong::MAX_TEMPO);
	_pSpinTempo->setValue(options.tempo);
	_pSpinTempo->setSuffix(tr(" bpm"));
	_pSpinTempo->setToolTip(tr("Slower than your songs: YARG can also change the speed of the song"));
	pForm->addRow(tr("Tempo"), _pSpinTempo);

	QStringList names;
	for (const SongPattern& pattern : options.patterns)
	{
		names << pattern.getName();
	}
	_pCheckPatterns = new QCheckBox(names.isEmpty() ? tr("No pattern to work on yet") : names.join('\n'), this);
	_pCheckPatterns->setObjectName("checkTrainingPatterns");
	_pCheckPatterns->setChecked(!names.isEmpty());
	_pCheckPatterns->setEnabled(!names.isEmpty());
	pForm->addRow(tr("Your patterns"), _pCheckPatterns);
	_pSpinFills = new QSpinBox(this);
	_pSpinFills->setObjectName("spinTrainingFills");
	_pSpinFills->setRange(0, TrainingSong::MAX_FILLS);
	_pSpinFills->setValue(options.fillCount);
	QStringList confusions;
	for (const auto& confusion : options.confusions)
	{
		confusions << tr("%1 and %2").arg(SongPattern::getPadName(confusion.first), SongPattern::getPadName(confusion.second));
	}
	QHBoxLayout* pLayoutFills = new QHBoxLayout();
	pLayoutFills->addWidget(_pSpinFills);
	pLayoutFills->addWidget(new QLabel(confusions.isEmpty() ? tr("each one is played three times") : tr("often with the pads that you mix up: %1").arg(confusions.join(", ")), this), 1);
	pForm->addRow(tr("Fills to read"), pLayoutFills);

	const QString sounds = _pSongs->getTrainingSounds();
	_pComboSounds = new QComboBox(this);
	_pComboSounds->setObjectName("comboTrainingSounds");
	_pComboSounds->addItems({tr("Drums of YARG"), tr("Simple sounds"), tr("My sounds")});
	pForm->addRow(tr("Sounds"), _pComboSounds);
	QHBoxLayout* pLayoutSounds = new QHBoxLayout();
	_pEditSounds = new QLineEdit(this);
	_pEditSounds->setObjectName("editTrainingSounds");
	_pEditSounds->setPlaceholderText(tr("Folder with kick.wav, snare.wav, tom1.wav..."));
	_pButtonSounds = new QPushButton(tr("Browse"), this);
	QMenu* pMenu = new QMenu(_pButtonSounds);
	const auto setSounds = [this](const QString& path)
	{
		if (!path.isEmpty())
		{
			_pEditSounds->setText(QDir::toNativeSeparators(path));
		}
	};
	pMenu->addAction(tr("Folder with a file for each pad..."), this, [this, setSounds]() {setSounds(QFileDialog::getExistingDirectory(this, tr("Drum sounds"), _pEditSounds->text()));});
	pMenu->addAction(tr("One file with a hit every 4 seconds..."), this, [this, setSounds]() {setSounds(QFileDialog::getOpenFileName(this, tr("Drum sounds"), _pEditSounds->text(), tr("Sounds (*.wav *.flac *.mp3 *.opus)")));});
	_pButtonSounds->setMenu(pMenu);
	pLayoutSounds->addWidget(_pEditSounds, 1);
	pLayoutSounds->addWidget(_pButtonSounds);
	pForm->addRow(QString(), pLayoutSounds);
	if (sounds==Songs::SIMPLE_SOUNDS)
	{
		_pComboSounds->setCurrentIndex(SOUNDS_SIMPLE);
	}
	else if (!sounds.isEmpty())
	{
		_pComboSounds->setCurrentIndex(SOUNDS_USER);
		_pEditSounds->setText(QDir::toNativeSeparators(sounds));
	}
	connect(_pComboSounds, &QComboBox::currentIndexChanged, this, [this]() {updateWidgets();});

	QHBoxLayout* pLayoutDirectory = new QHBoxLayout();
	_pEditDirectory = new QLineEdit(QDir::toNativeSeparators(_pSongs->getTrainingDirectory()), this);
	_pEditDirectory->setObjectName("editTrainingDirectory");
	QPushButton* pButtonDirectory = new QPushButton(tr("Browse..."), this);
	connect(pButtonDirectory, &QPushButton::clicked, this, [this]()
	{
		const QString path = QFileDialog::getExistingDirectory(this, tr("Folder of the songs"), _pEditDirectory->text());
		if (!path.isEmpty())
		{
			_pEditDirectory->setText(QDir::toNativeSeparators(path));
		}
	});
	pLayoutDirectory->addWidget(_pEditDirectory, 1);
	pLayoutDirectory->addWidget(pButtonDirectory);
	pForm->addRow(tr("Folder"), pLayoutDirectory);

	_pLabelState = new QLabel(this);
	_pLabelState->setObjectName("labelTrainingState");
	_pLabelState->setWordWrap(true);
	_pLabelState->setTextFormat(Qt::PlainText);
	_pLabelState->setMinimumHeight(3*fontMetrics().lineSpacing());
	pLayout->addWidget(_pLabelState, 1);

	QDialogButtonBox* pButtons = new QDialogButtonBox(QDialogButtonBox::Close, this);
	_pButtonCreate = pButtons->addButton(tr("Make the Song"), QDialogButtonBox::ActionRole);
	_pButtonCreate->setObjectName("buttonTrainingCreate");
	_pButtonCreate->setDefault(true);
	_pButtonOpen = pButtons->addButton(tr("Open the Folder"), QDialogButtonBox::ActionRole);
	_pButtonOpen->hide();
	connect(_pButtonCreate, &QPushButton::clicked, this, [this]() {create();});
	connect(_pButtonOpen, &QPushButton::clicked, this, [this]() {QDesktopServices::openUrl(QUrl::fromLocalFile(_directory));});
	connect(pButtons, &QDialogButtonBox::rejected, this, &QDialog::reject);
	pLayout->addWidget(pButtons);
	resize(600, sizeHint().height());
	updateWidgets();
}

void TrainingSongDlg::updateWidgets()
{
	const bool bUser = _pComboSounds->currentIndex()==SOUNDS_USER;
	_pEditSounds->setEnabled(bUser);
	_pButtonSounds->setEnabled(bUser);
}

void TrainingSongDlg::create()
{
	const int sounds = _pComboSounds->currentIndex();
	if (sounds==SOUNDS_USER && _pEditSounds->text().trimmed().isEmpty())
	{
		_pLabelState->setText(tr("Choose your sounds first."));
		return;
	}
	_pSongs->setTrainingSounds(sounds==SOUNDS_YARG ? QString() : sounds==SOUNDS_SIMPLE ? QString(Songs::SIMPLE_SOUNDS) : QDir::fromNativeSeparators(_pEditSounds->text().trimmed()));
	_pSongs->setTrainingDirectory(QDir::fromNativeSeparators(_pEditDirectory->text().trimmed()));
	TrainingSong::Options options = _pSongs->getTrainingOptions();
	options.title = _pEditTitle->text();
	options.tempo = _pSpinTempo->value();
	options.fillCount = _pSpinFills->value();
	if (!_pCheckPatterns->isChecked())
	{
		options.patterns.clear();
	}
	_pButtonCreate->setEnabled(false);
	_pButtonOpen->hide();
	_pLabelState->setText(tr("The song is being made..."));
	_pSongs->makeTrainingSong(options, this, [this](const QString& error, const QString& text, const TrainingSong::Result& result)
	{
		_pButtonCreate->setEnabled(true);
		_directory = result.directory;
		_pButtonOpen->setVisible(error.isEmpty());
		_pLabelState->setText(error.isEmpty() ? text : error);
	});
}
