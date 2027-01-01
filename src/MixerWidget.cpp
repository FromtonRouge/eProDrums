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
#include "MixerWidget.h"

#include "GroupFrame.h"
#include "Icons.h"
#include "OutputMeter.h"
#include "PluginDlg.h"
#include "SoundCardDlg.h"
#include "SoundProgram.h"
#include "VolumeField.h"

#include <QtCore/QEvent>
#include <QtCore/QSettings>
#include <QtCore/QSignalBlocker>
#include <QtCore/QTimer>
#include <QtGui/QKeyEvent>
#include <QtWidgets/QComboBox>
#include <QtWidgets/QGridLayout>
#include <QtWidgets/QHBoxLayout>
#include <QtWidgets/QLabel>
#include <QtWidgets/QPushButton>
#include <QtWidgets/QSlider>
#include <QtWidgets/QToolButton>
#include <QtWidgets/QVBoxLayout>

#include <algorithm>

namespace
{
	const int INDENT = 16;	// In pixels
	const int METER_PERIOD = 33;		// In ms
	const int QUIET_METER_PERIOD = 100;	// Nothing is lost: the loudest sample waits
	const int METER_CHECK = 30;			// In ticks: painted from time to time, to know if the meters are still seen

	/// For the names of the widgets
	QString getSuffix(int channel)
	{
		QString key = SoundMixer::getKey(channel);
		key[0] = key[0].toUpper();
		return key;
	}
}

MixerWidget::MixerWidget(SoundMixer* pMixer, SoundProgram* pProgram, QWidget* pParent):QWidget(pParent),
	_pMixer(pMixer),
	_pProgram(pProgram),
	_pButtonDrums(nullptr),
	_pButtonBand(nullptr),
	_pMeterTimer(new QTimer(this)),
	_meterTicks(0),
	_bPluginsFound(false)
{
	QVBoxLayout* pFrames = new QVBoxLayout(this);
	pFrames->setContentsMargins(4, 4, 4, 4);

	// The plugin which is played by the hits
	QVBoxLayout* pKit = GroupFrame::add(pFrames, "frameMixerKit", tr("My Drum Kit"));
	pKit->parentWidget()->setVisible(SoundProgram::isSupported());
	QGridLayout* pKitLines = new QGridLayout;
	pKit->addLayout(pKitLines);
	QHBoxLayout* pPlugin = new QHBoxLayout;
	pPlugin->addWidget(new QLabel(tr("Plugin"), this));
	_pComboBoxPlugin = new QComboBox(this);
	_pComboBoxPlugin->setObjectName("comboBoxPlugin");
	_pComboBoxPlugin->setSizeAdjustPolicy(QComboBox::AdjustToMinimumContentsLengthWithIcon);
	_pComboBoxPlugin->setMinimumContentsLength(12);
	_pComboBoxPlugin->setToolTip(tr("VST3 instrument played by your hits: you hear your drum kit without any other program, also while you play in YARG"));
	pPlugin->addWidget(_pComboBoxPlugin, 1);
	pKit->addLayout(pPlugin);
	QHBoxLayout* pButtons = new QHBoxLayout;
	pButtons->addStretch(1);
	_pButtonOpen = new QPushButton(tr("Open..."), this);
	_pButtonOpen->setObjectName("buttonOpenPlugin");
	_pButtonOpen->setToolTip(tr("Window of the plugin: choice of the drum kit, its own mixer... Everything that you change there is saved"));
	pButtons->addWidget(_pButtonOpen);
	_pButtonSettings = new QPushButton(tr("Settings..."), this);
	_pButtonSettings->setObjectName("buttonPluginSettings");
	_pButtonSettings->setToolTip(tr("Notes sent to the plugin, and when it is heard"));
	pButtons->addWidget(_pButtonSettings);
	pKit->addLayout(pButtons);
	_pLabelError = new QLabel(this);
	_pLabelError->setObjectName("labelSoundError");
	_pLabelError->setTextFormat(Qt::PlainText);
	_pLabelError->setWordWrap(true);
	pKit->addWidget(_pLabelError);
	addLine(pKitLines, SoundMixer::KIT);

	QGridLayout* pClick = new QGridLayout;
	GroupFrame::add(pFrames, "frameMixerMetronome", tr("Metronome"))->addLayout(pClick);
	addLine(pClick, SoundMixer::CLICK);

	QVBoxLayout* pSong = GroupFrame::add(pFrames, "frameMixerSong", tr("Music of the Song"));
	pSong->parentWidget()->setToolTip(tr("The songs played by eProDrums: Practice, Full Score, Follow the Score. YARG has its own volumes"));
	QGridLayout* pMusic = new QGridLayout;
	pSong->addLayout(pMusic);
	addLine(pMusic, SoundMixer::MUSIC);
	pMusic->addWidget(new GroupLine(this), pMusic->rowCount(), 0, 1, 6);
	_pButtonDrums = addGroup(pMusic, SoundMixer::DRUMS, tr("Shows the kick, the snare and the other drums: some songs have a file for each one"));
	_pButtonBand = addGroup(pMusic, SoundMixer::BAND, tr("Everything but the drums. Shows each instrument"));
	_pButtonBand->setArrowType(Qt::DownArrow);
	_lines[SoundMixer::OTHERS].pName->setToolTip(tr("Everything else. Also the whole song if it only has one file"));

	QVBoxLayout* pOutput = GroupFrame::add(pFrames, "frameMixerOutput", tr("Output"));
	QGridLayout* pMeters = new QGridLayout;
	pMeters->setColumnStretch(1, 1);
	pOutput->addLayout(pMeters);
	for (int i=0; i<SoundLink::PAIRS; ++i)
	{
		_meterNames[size_t(i)] = new QLabel(this);
		_meterNames[size_t(i)]->setTextFormat(Qt::PlainText);
		_meters[size_t(i)] = new OutputMeter(false, this);
		_meters[size_t(i)]->setObjectName(QString("meterOutput%1").arg(i+1));
		pMeters->addWidget(_meterNames[size_t(i)], i, 0);
		pMeters->addWidget(_meters[size_t(i)], i, 1);
		connect(_meters[size_t(i)], &OutputMeter::signalReset, _pProgram, &SoundProgram::resetLoudest);
	}
	connect(_pMeterTimer, &QTimer::timeout, this, &MixerWidget::updateMeters);

	QHBoxLayout* pCard = new QHBoxLayout;
	_pLabelCard = new QLabel(this);
	_pLabelCard->setObjectName("labelSoundCard");
	_pLabelCard->setTextFormat(Qt::PlainText);
	_pLabelCard->setWordWrap(true);
	pCard->addWidget(_pLabelCard, 1);
	QPushButton* pButtonCard = new QPushButton(tr("Sound Card..."), this);
	pButtonCard->setObjectName("buttonSoundCard");
	pButtonCard->setToolTip(tr("Windows or ASIO, and the names of the outputs"));
	pButtonCard->setVisible(SoundProgram::isSupported());
	pCard->addWidget(pButtonCard);
	pOutput->addLayout(pCard);
	pFrames->addStretch(1);

	connect(_pMixer, &SoundMixer::signalChanged, this, &MixerWidget::updateLine);
	connect(_pProgram, &SoundProgram::signalChanged, this, &MixerWidget::updateState);
	connect(_pProgram, &SoundProgram::signalPluginsChanged, this, &MixerWidget::updatePlugins);
	for (QToolButton* pButton : {_pButtonDrums, _pButtonBand})
	{
		connect(pButton, &QToolButton::clicked, this, [this, pButton]() {openGroup(pButton, pButton->arrowType()!=Qt::DownArrow);});
	}
	connect(_pButtonOpen, &QPushButton::clicked, _pProgram, &SoundProgram::showPluginWindow);
	connect(_pButtonSettings, &QPushButton::clicked, this, &MixerWidget::openPluginSettings);
	connect(pButtonCard, &QPushButton::clicked, this, &MixerWidget::openSoundCard);
	connect(_pComboBoxPlugin, &QComboBox::activated, this, [this](int index)
	{
		const QVariant data = _pComboBoxPlugin->itemData(index);
		if (!data.isValid()) // Search again
		{
			_pProgram->findPlugins(true);
			updatePlugins();
			return;
		}
		const int plugin = data.toInt();
		if (plugin!=-2) // The current one, which is not found
		{
			_pProgram->setPlugin(plugin<0 ? SoundProgram::Plugin() : _pProgram->getPlugins().value(plugin));
		}
	});

	updateGroups();
	updatePlugins();
	updateState();
}

/// A line for the group, then the ones of what is in it
QToolButton* MixerWidget::addGroup(QGridLayout* pLayout, int group, const QString& toolTip)
{
	QToolButton* pButton = new QToolButton(this);
	pButton->setObjectName("buttonMixer"+getSuffix(group));
	pButton->setAutoRaise(true);
	pButton->setArrowType(Qt::RightArrow);
	pButton->setText(SoundMixer::getName(group));
	pButton->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
	pButton->setToolTip(toolTip);
	_lines[size_t(group)].pName = pButton;
	addLine(pLayout, group);
	for (int i=0; i<SoundMixer::CHANNEL_COUNT; ++i)
	{
		if (SoundMixer::getGroup(i)==group)
		{
			addLine(pLayout, i, INDENT);
		}
	}
	return pButton;
}

void MixerWidget::addLine(QGridLayout* pLayout, int channel, int indent)
{
	Line& rLine = _lines[size_t(channel)];
	const QString suffix = getSuffix(channel);
	const int row = pLayout->rowCount();
	if (!rLine.pName)
	{
		QLabel* pLabel = new QLabel(SoundMixer::getName(channel), this);
		pLabel->setContentsMargins(indent, 0, 0, 0);
		rLine.pName = pLabel;
	}
	rLine.pMute = new QToolButton(this);
	rLine.pMute->setObjectName("buttonMute"+suffix);
	rLine.pMute->setAutoRaise(true);
	rLine.pMute->setToolTip(tr("Heard or muted"));
	rLine.pSolo = new QToolButton(this);
	rLine.pSolo->setObjectName("buttonSolo"+suffix);
	rLine.pSolo->setAutoRaise(true);
	rLine.pSolo->setToolTip(tr("Solo: only this sound is heard, with the other ones which are solo"));
	rLine.pSlider = new QSlider(Qt::Horizontal, this);
	rLine.pSlider->setObjectName("sliderMixer"+suffix);
	rLine.pSlider->setRange(SoundMixer::MIN_VOLUME, _pMixer->getMaximum(channel));
	rLine.pSlider->setPageStep(3);
	rLine.pSlider->setToolTip(tr("Volume. Double click: 0 dB"));
	rLine.pSlider->installEventFilter(this);
	rLine.pSlider->setMinimumWidth(40);
	rLine.pMeter = new OutputMeter(true, this);
	rLine.pMeter->setObjectName("meter"+suffix);
	connect(rLine.pMeter, &OutputMeter::signalReset, _pProgram, &SoundProgram::resetLoudest);
	rLine.pLevel = new QWidget(this);
	QVBoxLayout* pLevelLayout = new QVBoxLayout(rLine.pLevel);
	pLevelLayout->setContentsMargins(0, 0, 0, 0);
	pLevelLayout->setSpacing(0);
	pLevelLayout->addWidget(rLine.pSlider);
	pLevelLayout->addWidget(rLine.pMeter);
	rLine.pVolume = new VolumeField(this);
	rLine.pVolume->setObjectName("labelMixer"+suffix);
	rLine.pVolume->setAlignment(Qt::AlignRight|Qt::AlignVCenter);
	rLine.pVolume->setMinimumWidth(rLine.pVolume->fontMetrics().horizontalAdvance("Muted "));
	rLine.pOutput = new QComboBox(this);
	rLine.pOutput->setObjectName("comboBoxOutput"+suffix);
	rLine.pOutput->setSizeAdjustPolicy(QComboBox::AdjustToMinimumContentsLengthWithIcon);
	rLine.pOutput->setMinimumContentsLength(9);
	rLine.pOutput->setToolTip(tr("Output of the sound card"));
	pLayout->addWidget(rLine.pName, row, 0);
	pLayout->addWidget(rLine.pMute, row, 1);
	pLayout->addWidget(rLine.pSolo, row, 2);
	pLayout->addWidget(rLine.pLevel, row, 3);
	pLayout->addWidget(rLine.pVolume, row, 4);
	pLayout->addWidget(rLine.pOutput, row, 5);
	pLayout->setColumnStretch(3, 1);

	connect(rLine.pMute, &QToolButton::clicked, this, [this, channel]()
	{
		SoundMixer::Line line = _pMixer->getLine(channel);
		line.bMuted = !line.bMuted;
		_pProgram->resetLoudest();
		_pMixer->setLine(channel, line);
		updateLine(channel);
	});
	connect(rLine.pSolo, &QToolButton::clicked, this, [this, channel]() {_pMixer->setSolo(channel, !_pMixer->isSolo(channel));});
	connect(rLine.pSlider, &QSlider::valueChanged, this, [this, channel](int value) {setVolume(channel, value);});
	connect(rLine.pVolume, &VolumeField::signalVolume, this, [this, channel](int volume) {setVolume(channel, volume);});
	connect(rLine.pVolume, &VolumeField::signalFinished, rLine.pSlider, [pSlider = rLine.pSlider]() {pSlider->setFocus();}); // For the next number, or the arrows
	connect(rLine.pOutput, &QComboBox::activated, this, [this, channel](int index)
	{
		SoundMixer::Line line = _pMixer->getLine(channel);
		line.pair = _lines[size_t(channel)].pOutput->itemData(index).toInt();
		_pMixer->setLine(channel, line);
	});
	updateLine(channel);
}

void MixerWidget::setVolume(int channel, int volume)
{
	SoundMixer::Line line = _pMixer->getLine(channel);
	line.volume = volume;
	line.bMuted = false; // Heard at once
	_pProgram->resetLoudest(); // The user corrects what was too loud
	_pMixer->setLine(channel, line);
	updateLine(channel);
}

void MixerWidget::updateLine(int channel)
{
	Line& rLine = _lines[size_t(channel)];
	if (!rLine.pOutput)
	{
		return;
	}
	const SoundMixer::Line line = _pMixer->getLine(channel);
	const QSignalBlocker blocker(rLine.pSlider);
	rLine.pSlider->setMaximum(_pMixer->getMaximum(channel));
	rLine.pVolume->setRange(SoundMixer::MIN_VOLUME, _pMixer->getMaximum(channel));
	rLine.pSlider->setValue(line.volume);
	rLine.pMute->setIcon(Icons::get(line.bMuted ? Icons::MUTED : Icons::SOUND));
	fillOutputs(rLine.pOutput, *_pProgram, SoundMixer::isMain(channel) ? QString() : SoundMixer::getName(SoundMixer::getGroup(channel)), line.pair);
	updateOutputs();
	updateSolos();
}

/// One solo changes what is heard of the other lines
void MixerWidget::updateSolos()
{
	for (int i=0; i<SoundMixer::CHANNEL_COUNT; ++i)
	{
		const Line& line = _lines[size_t(i)];
		if (!line.pOutput)
		{
			continue;
		}
		line.pSolo->setIcon(Icons::get(_pMixer->isSolo(i) ? Icons::SOLO_ON : Icons::SOLO));
		line.pVolume->setSilenced(_pMixer->isSilenced(i));
		SoundMixer::Line shown = _pMixer->getLine(i);
		shown.bMuted = shown.bMuted && !_pMixer->isForced(i);
		line.pVolume->setText(SoundMixer::toText(shown));
		if (_pMixer->isSolo(i) && !isShown(i)) // A solo is never hidden
		{
			openGroup(SoundMixer::isDrumFile(i) ? _pButtonDrums : _pButtonBand, true);
		}
	}
}

/// The outputs are only shown if there is a choice
void MixerWidget::updateOutputs()
{
	bool bVisible = _pProgram->getPairCount()>1;
	for (int i=0; i<SoundMixer::CHANNEL_COUNT; ++i)
	{
		bVisible = bVisible || _pMixer->getLine(i).pair>0;
	}
	for (int i=0; i<SoundMixer::CHANNEL_COUNT; ++i)
	{
		if (_lines[size_t(i)].pOutput)
		{
			_lines[size_t(i)].pOutput->setVisible(bVisible && SoundProgram::isSupported() && isShown(i));
		}
	}

	// One meter for each output which is used
	std::array<bool, SoundLink::PAIRS> used = {};
	for (const std::atomic<int>& pair : _pMixer->getLevels()->pairs)
	{
		used[size_t(pair<_pProgram->getPairCount() ? pair.load() : 0)] = true;
	}
	for (int i=0; i<SoundLink::PAIRS && _meters.back(); ++i) // They are created after the lines
	{
		_meterNames[size_t(i)]->setText(_pProgram->getOutputText(i));
		_meterNames[size_t(i)]->setVisible(used[size_t(i)] && _pProgram->getPairCount()>1);
		_meters[size_t(i)]->setVisible(used[size_t(i)]);
	}
}

void MixerWidget::updateMeters()
{
	const SoundProgram::Peaks peaks = _pProgram->takePeaks();
	const bool bCheck = ++_meterTicks%METER_CHECK==0;
	bool bMoving = false;
	std::array<OutputMeter*, SoundLink::PAIRS+SoundMixer::CHANNEL_COUNT> meters;
	for (int i=0; i<SoundLink::PAIRS; ++i)
	{
		meters[size_t(i)] = _meters[size_t(i)];
		meters[size_t(i)]->setPeaks(peaks[size_t(2*i)], peaks[size_t(2*i+1)], _pProgram->getLoudest(i));
	}
	for (int i=0; i<SoundMixer::CHANNEL_COUNT; ++i)
	{
		const float peak = _pMixer->takePeak(i);
		meters[size_t(SoundLink::PAIRS+i)] = _lines[size_t(i)].pMeter;
		_lines[size_t(i)].pMeter->setPeaks(peak, peak, _pMixer->getLoudest(i));
	}
	for (OutputMeter* pMeter : meters)
	{
		bMoving = bMoving || pMeter->isMoving();
		if (pMeter->takePainted())
		{
			_meterTicks = 0;
		}
		else if (bCheck)
		{
			pMeter->update();
		}
	}
	if (_meterTicks>2*METER_CHECK)
	{
		_pMeterTimer->stop(); // Behind another tab, or the window is hidden: see paintEvent()
	}
	else
	{
		_pMeterTimer->setInterval(bMoving ? METER_PERIOD : QUIET_METER_PERIOD);
	}
}

void MixerWidget::fillOutputs(QComboBox* pComboBox, const SoundProgram& program, const QString& group, int pair)
{
	const QSignalBlocker blocker(pComboBox);
	pComboBox->clear();
	if (!group.isEmpty())
	{
		pComboBox->addItem(tr("Same as %1").arg(group), int(SoundMixer::SAME));
	}
	for (int i=0; i<std::max(program.getPairCount(), pair+1); ++i)
	{
		const QString text = program.getOutputText(i);
		pComboBox->addItem(i<program.getPairCount() ? text : tr("%1 (not there)").arg(text), i);
	}
	pComboBox->setCurrentIndex(pComboBox->findData(pair));
}

bool MixerWidget::isShown(int channel) const
{
	const int group = SoundMixer::getGroup(channel);
	const QToolButton* pButton = group==SoundMixer::DRUMS ? _pButtonDrums : group==SoundMixer::BAND ? _pButtonBand : nullptr;
	return !pButton || pButton->arrowType()==Qt::DownArrow;
}

void MixerWidget::openGroup(QToolButton* pButton, bool bOpen)
{
	pButton->setArrowType(bOpen ? Qt::DownArrow : Qt::RightArrow);
	updateGroups();
}

void MixerWidget::updateGroups()
{
	for (int i=0; i<SoundMixer::CHANNEL_COUNT; ++i)
	{
		const Line& line = _lines[size_t(i)];
		for (QWidget* pWidget : {line.pName, static_cast<QWidget*>(line.pMute), static_cast<QWidget*>(line.pSolo), line.pLevel, static_cast<QWidget*>(line.pVolume)})
		{
			pWidget->setVisible(isShown(i));
		}
	}
	updateOutputs();
}

void MixerWidget::updatePlugins()
{
	const QSignalBlocker blocker(_pComboBoxPlugin);
	const SoundProgram::Plugin& current = _pProgram->getPlugin();
	const QList<SoundProgram::Plugin>& plugins = _pProgram->getPlugins();
	_pComboBoxPlugin->clear();
	_pComboBoxPlugin->addItem(tr("None"), -1);
	for (int i=0; i<plugins.size(); ++i)
	{
		_pComboBoxPlugin->addItem(plugins[i].name, i);
		_pComboBoxPlugin->setItemData(i+1, plugins[i].vendor.isEmpty() ? plugins[i].path : tr("%1, by %2").arg(plugins[i].name, plugins[i].vendor), Qt::ToolTipRole);
	}
	int index = current.isEmpty() ? 0 : int(plugins.indexOf(current))+1;
	if (index==0 && !current.isEmpty())
	{
		_pComboBoxPlugin->addItem(current.name, -2);
		index = _pComboBoxPlugin->count()-1;
	}
	_pComboBoxPlugin->insertSeparator(_pComboBoxPlugin->count());
	_pComboBoxPlugin->addItem(_pProgram->isSearching() ? tr("Searching...") : tr("Search Again"));
	_pComboBoxPlugin->setCurrentIndex(index);
}

void MixerWidget::updateState()
{
	const SoundProgram::State& state = _pProgram->getState();
	const SoundProgram::Card& card = _pProgram->getCard();
	_pButtonOpen->setEnabled(state.bPluginReady);
	_pButtonSettings->setEnabled(!_pProgram->getPlugin().isEmpty());
	_pLabelError->setText(state.error);
	_pLabelError->setVisible(!state.error.isEmpty());
	QString text = card.device.isEmpty() ? tr("Default sound card") : card.device;
	if (card.bAsio)
	{
		text = tr("%1 (ASIO)").arg(text);
	}
	if (state.bRunning)
	{
		text = tr("%1, %2 kHz, %3 ms").arg(text).arg(state.rate/1000.).arg(qRound(state.latency));
	}
	_pLabelCard->setText(text);
	updatePlugins();
	for (int i=0; i<SoundMixer::CHANNEL_COUNT; ++i)
	{
		updateLine(i);
	}
}

/// On the sliders: a double click puts the volume back to 0 dB, and the user can type a number
bool MixerWidget::eventFilter(QObject* pObject, QEvent* pEvent)
{
	const auto it = std::find_if(_lines.begin(), _lines.end(), [pObject](const Line& line) {return line.pSlider==pObject;});
	if (it==_lines.end())
	{
		return QWidget::eventFilter(pObject, pEvent);
	}
	if (pEvent->type()==QEvent::MouseButtonDblClick)
	{
		setVolume(int(it-_lines.begin()), 0);
		return true; // Otherwise it is also one more click, which moves the slider
	}
	if (pEvent->type()==QEvent::KeyPress || pEvent->type()==QEvent::ShortcutOverride)
	{
		const QKeyEvent* pKeyEvent = static_cast<QKeyEvent*>(pEvent);
		const QString text = pKeyEvent->text();
		const bool bNumber = text.size()==1 && ((text[0]>='0' && text[0]<='9') || text[0]=='-' || text[0]=='+');
		if (bNumber && !(pKeyEvent->modifiers()&(Qt::ControlModifier|Qt::AltModifier|Qt::MetaModifier)))
		{
			if (pEvent->type()==QEvent::KeyPress)
			{
				it->pVolume->edit(text);
			}
			pEvent->accept();
			return true;
		}
	}
	return QWidget::eventFilter(pObject, pEvent);
}

/// The plugins are read the first time that the tab is seen, not when eProDrums starts. Qt also "shows" a tab which is behind another one, but never paints it
void MixerWidget::paintEvent(QPaintEvent* pEvent)
{
	QWidget::paintEvent(pEvent);
	if (!_pMeterTimer->isActive())
	{
		_meterTicks = 0;
		_pProgram->takePeaks(); // Old ones, only a sound which was too loud is kept
		for (int i=0; i<SoundMixer::CHANNEL_COUNT; ++i)
		{
			_pMixer->takePeak(i);
		}
		_pMeterTimer->start(METER_PERIOD);
	}
	if (!_bPluginsFound)
	{
		_bPluginsFound = true;
		QTimer::singleShot(0, _pProgram, [pProgram = _pProgram]() {pProgram->findPlugins();});
	}
}

void MixerWidget::openPluginSettings()
{
	PluginDlg(_pProgram, this).exec();
}

void MixerWidget::openSoundCard()
{
	SoundCardDlg(_pProgram, this).exec();
}
