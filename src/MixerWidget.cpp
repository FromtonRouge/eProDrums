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
#include "TabShape.h"
#include "VolumeField.h"

#include <QtCore/QEvent>
#include <QtCore/QSettings>
#include <QtCore/QSignalBlocker>
#include <QtCore/QTimer>
#include <QtGui/QKeyEvent>
#include <QtGui/QPainter>
#include <QtWidgets/QAbstractItemView>
#include <QtWidgets/QComboBox>
#include <QtWidgets/QGridLayout>
#include <QtWidgets/QHBoxLayout>
#include <QtWidgets/QLabel>
#include <QtWidgets/QPushButton>
#include <QtWidgets/QScrollArea>
#include <QtWidgets/QSlider>
#include <QtWidgets/QStyleOptionComboBox>
#include <QtWidgets/QStylePainter>
#include <QtWidgets/QToolButton>
#include <QtWidgets/QVBoxLayout>

#include <algorithm>

namespace
{
	const int INDENT = 16;	// In pixels
	const int METER_PERIOD = 33;		// In ms
	const int QUIET_METER_PERIOD = 100;	// Nothing is lost: the loudest sample waits
	const int METER_CHECK = 30;			// In ticks: painted from time to time, to know if the meters are still seen

	const int ICON_SIZE = 16;
	const int STRIP_WIDTH = 62;
	const int BODY_SPACING = 12;
	const int MIN_SLIDER = 36;
	const int CARD_WIDTH = 130;
	const int ARROW_WIDTH = 42;			// Of the list of the outputs, with its margins
	const int SHORT_TEXT_ROLE = Qt::UserRole+1;

	Icons::Type getIcon(int channel)
	{
		switch (channel)
		{
		case SoundMixer::KIT: return Icons::TRIGGER;
		case SoundMixer::CLICK: return Icons::METRONOME;
		case SoundMixer::SCORE: return Icons::SCORE_TEXT;
		case SoundMixer::MUSIC: return Icons::SONG;
		case SoundMixer::DRUMS: return Icons::DRUM;
		case SoundMixer::KICK: return Icons::KICK_DRUM;
		case SoundMixer::SNARE: return Icons::SNARE_DRUM;
		case SoundMixer::OTHER_DRUMS: return Icons::CRASHES;
		case SoundMixer::BAND: return Icons::BAND;
		case SoundMixer::GUITAR: return Icons::GUITAR;
		case SoundMixer::BASS: return Icons::BASS;
		case SoundMixer::KEYS: return Icons::KEYS;
		case SoundMixer::VOCALS: return Icons::VOCALS;
		default: return Icons::OTHER_SOUNDS;
		}
	}

	/// Painted: a picture in a label would keep its colors when the theme changes
	class LineIcon : public QWidget
	{
	public:
		LineIcon(int channel, QWidget* pParent):QWidget(pParent), _icon(Icons::get(getIcon(channel))) {setFixedSize(ICON_SIZE, ICON_SIZE);}

	protected:
		void paintEvent(QPaintEvent*) override
		{
			QPainter painter(this);
			_icon.paint(&painter, rect());
		}

	private:
		QIcon	_icon;
	};

	/// Behind the strips of what is in a group
	class GroupBack : public QWidget
	{
	public:
		using QWidget::QWidget;

	protected:
		void paintEvent(QPaintEvent*) override
		{
			QPainter painter(this);
			painter.setRenderHint(QPainter::Antialiasing);
			painter.setPen(Qt::NoPen);
			QColor color = palette().color(QPalette::WindowText);
			color.setAlpha(14);
			painter.setBrush(color);
			painter.drawRoundedRect(rect(), 4, 4);
		}
	};

	/// The names of the outputs are too long for a strip: there, only the list has them
	class OutputBox : public QComboBox
	{
	public:
		using QComboBox::QComboBox;

		void setShort(bool state)
		{
			_bShort = state;
			setMinimumContentsLength(state ? 3 : 9);
			updateGeometry();
			update();
		}

		QSize sizeHint() const override {return _bShort ? minimumSizeHint() : QComboBox::sizeHint();}
		QSize minimumSizeHint() const override
		{
			QSize size = QComboBox::minimumSizeHint();
			if (_bShort)
			{
				int width = 0;
				for (int i=0; i<count(); ++i)
				{
					width = std::max(width, fontMetrics().horizontalAdvance(itemData(i, SHORT_TEXT_ROLE).toString()));
				}
				size.setWidth(width+ARROW_WIDTH);
			}
			return size;
		}

	protected:
		void paintEvent(QPaintEvent* pEvent) override
		{
			if (!_bShort)
			{
				QComboBox::paintEvent(pEvent);
				return;
			}
			QStylePainter painter(this);
			QStyleOptionComboBox option;
			initStyleOption(&option);
			option.currentText = currentData(SHORT_TEXT_ROLE).toString();
			painter.drawComplexControl(QStyle::CC_ComboBox, option);
			painter.drawControl(QStyle::CE_ComboBoxLabel, option);
		}
		void showPopup() override
		{
			view()->setMinimumWidth(_bShort ? view()->sizeHintForColumn(0)+2*ICON_SIZE : 0);
			QComboBox::showPopup();
		}

	private:
		bool	_bShort = false;
	};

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
	_groupCount(0),
	_bVertical(false),
	_pArea(nullptr),
	_pMeterTimer(new QTimer(this)),
	_meterTicks(0),
	_bPluginsFound(false)
{
	QVBoxLayout* pFrames = new QVBoxLayout(this);
	pFrames->setContentsMargins(4, 4, 4, 4);
	_pFrames = pFrames;

	// @param rBoxes The direction of the new layout changes with the shape of the tab
	const auto addBox = [](QBoxLayout* pParentLayout, std::vector<QBoxLayout*>& rBoxes, QBoxLayout::Direction direction, int stretch=0)
	{
		QBoxLayout* pBox = new QBoxLayout(direction);
		pParentLayout->addLayout(pBox, stretch);
		rBoxes.push_back(pBox);
		return pBox;
	};

	// The plugin which is played by the hits
	QVBoxLayout* pKit = GroupFrame::add(pFrames, "frameMixerKit", tr("My Drum Kit"));
	pKit->parentWidget()->setVisible(SoundProgram::isSupported());
	QBoxLayout* pKitBody = addBox(pKit, _bodies, QBoxLayout::TopToBottom, 1);
	Group& rKitLines = addLines(pKitBody);
	QVBoxLayout* pKitPlugin = new QVBoxLayout;
	pKitBody->addLayout(pKitPlugin);
	QBoxLayout* pPlugin = addBox(pKitPlugin, _rows, QBoxLayout::LeftToRight);
	pPlugin->addWidget(new QLabel(tr("Plugin"), this));
	_pComboBoxPlugin = new QComboBox(this);
	_pComboBoxPlugin->setObjectName("comboBoxPlugin");
	_pComboBoxPlugin->setSizeAdjustPolicy(QComboBox::AdjustToMinimumContentsLengthWithIcon);
	_pComboBoxPlugin->setMinimumContentsLength(12);
	_pComboBoxPlugin->setToolTip(tr("VST3 instrument played by your hits: you hear your drum kit without any other program, also while you play in YARG"));
	pPlugin->addWidget(_pComboBoxPlugin, 1);
	QBoxLayout* pButtons = addBox(pKitPlugin, _rows, QBoxLayout::LeftToRight);
	pButtons->addStretch(1);
	_pButtonOpen = new QPushButton(tr("Open..."), this);
	_pButtonOpen->setObjectName("buttonOpenPlugin");
	_pButtonOpen->setToolTip(tr("Window of the plugin: choice of the drum kit, its own mixer... Everything that you change there is saved"));
	pButtons->addWidget(_pButtonOpen);
	_pButtonSettings = new QPushButton(tr("Settings..."), this);
	_pButtonSettings->setObjectName("buttonPluginSettings");
	_pButtonSettings->setToolTip(tr("Notes sent to the plugin, and when it is heard"));
	pButtons->addWidget(_pButtonSettings);
	_pLabelError = new QLabel(this);
	_pLabelError->setObjectName("labelSoundError");
	_pLabelError->setTextFormat(Qt::PlainText);
	_pLabelError->setWordWrap(true);
	pKitPlugin->addWidget(_pLabelError);
	pKitPlugin->addStretch(1);
	addLine(rKitLines, SoundMixer::KIT);

	addLine(addLines(GroupFrame::add(pFrames, "frameMixerMetronome", tr("Metronome"))), SoundMixer::CLICK);

	QVBoxLayout* pScore = GroupFrame::add(pFrames, "frameMixerScore", tr("Score"));
	pScore->parentWidget()->setToolTip(tr("The notes of a score played by eProDrums: the button Drums of the tab Exercises, which also has their sounds"));
	addLine(addLines(pScore), SoundMixer::SCORE);

	QVBoxLayout* pSong = GroupFrame::add(pFrames, "frameMixerSong", tr("Music of the Song"));
	pSong->parentWidget()->setToolTip(tr("The songs played by eProDrums: Practice, Full Score, Follow the Score. YARG has its own volumes"));
	Group& rMusic = addLines(pSong);
	addLine(rMusic, SoundMixer::MUSIC);
	_pButtonDrums = addGroup(rMusic, SoundMixer::DRUMS, tr("Shows the kick, the snare and the other drums: some songs have a file for each one"));
	_pButtonBand = addGroup(rMusic, SoundMixer::BAND, tr("Everything but the drums. Shows each instrument"));
	_pButtonBand->setArrowType(Qt::DownArrow);
	_lines[SoundMixer::OTHERS].pName->setToolTip(tr("Everything else. Also the whole song if it only has one file"));

	QVBoxLayout* pOutput = GroupFrame::add(pFrames, "frameMixerOutput", tr("Output"));
	QBoxLayout* pOutputBody = addBox(pOutput, _bodies, QBoxLayout::TopToBottom, 1);
	_pMetersLayout = new QGridLayout;
	pOutputBody->addLayout(_pMetersLayout);
	for (int i=0; i<SoundLink::PAIRS; ++i)
	{
		_meterNames[size_t(i)] = new QLabel(this);
		_meterNames[size_t(i)]->setTextFormat(Qt::PlainText);
		_meters[size_t(i)] = new OutputMeter(false, this);
		_meters[size_t(i)]->setObjectName(QString("meterOutput%1").arg(i+1));
		connect(_meters[size_t(i)], &OutputMeter::signalReset, _pProgram, &SoundProgram::resetLoudest);
	}
	connect(_pMeterTimer, &QTimer::timeout, this, &MixerWidget::updateMeters);

	QBoxLayout* pCard = addBox(pOutputBody, _rows, QBoxLayout::LeftToRight);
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
	pCard->addStretch(0);
	_pCardLayout = pCard;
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

	setVertical(false);
	updatePlugins();
	updateState();
}

MixerWidget::Group& MixerWidget::addLines(QBoxLayout* pLayout)
{
	Group& rGroup = _groups[_groupCount++];
	rGroup.pWidget = new QWidget(this);
	pLayout->addWidget(rGroup.pWidget, 1);
	return rGroup;
}

void MixerWidget::setArea(QScrollArea* pArea)
{
	_pArea = pArea;
	_pArea->installEventFilter(this);
}

/// The same widgets are placed in another way: nothing else changes
void MixerWidget::setVertical(bool bVertical)
{
	_bVertical = bVertical;
	const Qt::Orientation orientation = bVertical ? Qt::Vertical : Qt::Horizontal;
	_pFrames->setDirection(bVertical ? QBoxLayout::LeftToRight : QBoxLayout::TopToBottom);
	_pFrames->setStretch(3, bVertical ? 1 : 0); // The song has the most strips
	_pFrames->setStretch(_pFrames->count()-1, bVertical ? 0 : 1);
	for (QBoxLayout* pBody : _bodies)
	{
		pBody->setDirection(bVertical ? QBoxLayout::LeftToRight : QBoxLayout::TopToBottom);
		pBody->setSpacing(bVertical ? BODY_SPACING : -1);
	}
	for (QBoxLayout* pRow : _rows) {pRow->setDirection(bVertical ? QBoxLayout::TopToBottom : QBoxLayout::LeftToRight);}
	_pCardLayout->setStretch(0, bVertical ? 0 : 1); // The text, and what is after the button
	_pCardLayout->setStretch(_pCardLayout->count()-1, bVertical ? 1 : 0);
	_pLabelCard->setMinimumWidth(bVertical ? CARD_WIDTH : 0);
	_pLabelCard->setMaximumWidth(bVertical ? CARD_WIDTH : QWIDGETSIZE_MAX);

	for (Line& rLine : _lines)
	{
		QBoxLayout* pLevel = static_cast<QBoxLayout*>(rLine.pLevel->layout());
		pLevel->setDirection(bVertical ? QBoxLayout::LeftToRight : QBoxLayout::TopToBottom);
		pLevel->setSpacing(bVertical ? 4 : 0);
		pLevel->setAlignment(rLine.pSlider, bVertical ? Qt::AlignRight : Qt::Alignment());
		pLevel->setAlignment(rLine.pMeter, bVertical ? Qt::AlignLeft : Qt::Alignment());
		rLine.pLevel->setMinimumWidth(bVertical ? STRIP_WIDTH : 0);
		rLine.pSlider->setOrientation(orientation);
		rLine.pSlider->setMinimumSize(bVertical ? QSize(0, MIN_SLIDER) : QSize(40, 0));
		rLine.pMeter->setOrientation(orientation);
		rLine.pVolume->setAlignment((bVertical ? Qt::AlignHCenter : Qt::AlignRight)|Qt::AlignVCenter);
		static_cast<OutputBox*>(rLine.pOutput)->setShort(bVertical);
	}
	for (const Group& group : _groups) {placeLines(group);}

	for (int i=0; i<SoundLink::PAIRS; ++i)
	{
		QLabel* pName = _meterNames[size_t(i)];
		OutputMeter* pMeter = _meters[size_t(i)];
		pMeter->setOrientation(orientation);
		_pMetersLayout->removeWidget(pName);
		_pMetersLayout->removeWidget(pMeter);
		_pMetersLayout->addWidget(pName, bVertical ? 0 : i, bVertical ? i : 0, bVertical ? Qt::AlignHCenter : Qt::Alignment());
		_pMetersLayout->addWidget(pMeter, bVertical ? 1 : i, bVertical ? i : 1);
	}
	_pMetersLayout->setColumnStretch(1, bVertical ? 0 : 1);
	_pMetersLayout->setRowStretch(1, bVertical ? 1 : 0);
	updateGroups();
	updateOutputs();
}

/// One row for each sound, or one strip of two columns
void MixerWidget::placeLines(const Group& group)
{
	delete group.pWidget->layout(); // A grid never forgets its old rows
	QGridLayout* pLayout = new QGridLayout(group.pWidget);
	pLayout->setContentsMargins(0, 0, 0, 0);
	enum Row {ICON, NAME, BUTTONS, LEVEL, VOLUME, OUTPUT, ROW_COUNT};
	int position = 0;
	size_t separator = 0;
	std::pair<int, int> drumFiles(-1, -1);
	std::pair<int, int> instruments(-1, -1);
	for (int channel : group.channels)
	{
		const Line& line = _lines[size_t(channel)];
		const bool bGroup = channel==SoundMixer::DRUMS || channel==SoundMixer::BAND;
		if (bGroup && separator<group.separators.size())
		{
			GroupLine* pSeparator = group.separators[separator++];
			pSeparator->setOrientation(_bVertical ? Qt::Vertical : Qt::Horizontal);
			pSeparator->setVisible(_bVertical || separator==1);
			if (_bVertical)
			{
				pLayout->addWidget(pSeparator, 0, position++, ROW_COUNT, 1);
			}
			else
			{
				pLayout->addWidget(pSeparator, position++, 0, 1, 7);
			}
		}
		if (!_bVertical)
		{
			int column = 0;
			for (QWidget* pWidget : {line.pIcon, line.pName, static_cast<QWidget*>(line.pMute), static_cast<QWidget*>(line.pSolo), line.pLevel, static_cast<QWidget*>(line.pVolume), static_cast<QWidget*>(line.pOutput)})
			{
				pLayout->addWidget(pWidget, position, column++);
			}
			++position;
			continue;
		}
		if (!SoundMixer::isMain(channel) && !bGroup)
		{
			std::pair<int, int>& rColumns = SoundMixer::isDrumFile(channel) ? drumFiles : instruments;
			rColumns = {rColumns.first<0 ? position : rColumns.first, position+1};
		}
		pLayout->addWidget(line.pIcon, ICON, position, 1, 2, Qt::AlignHCenter);
		pLayout->addWidget(line.pName, NAME, position, 1, 2, Qt::AlignHCenter);
		pLayout->addWidget(line.pMute, BUTTONS, position, Qt::AlignRight);
		pLayout->addWidget(line.pSolo, BUTTONS, position+1, Qt::AlignLeft);
		pLayout->addWidget(line.pLevel, LEVEL, position, 1, 2);
		pLayout->addWidget(line.pVolume, VOLUME, position, 1, 2);
		pLayout->addWidget(line.pOutput, OUTPUT, position, 1, 2);
		position += 2;
	}
	if (!_bVertical)
	{
		pLayout->setColumnStretch(4, 1);
		return;
	}
	pLayout->setHorizontalSpacing(4);
	pLayout->setVerticalSpacing(3);
	pLayout->setRowStretch(LEVEL, 1);
	pLayout->setColumnStretch(position, 1); // The strips are at the left
	for (const auto& back : {std::make_pair(group.pDrumFiles, drumFiles), std::make_pair(group.pInstruments, instruments)})
	{
		if (back.first)
		{
			pLayout->addWidget(back.first, 0, back.second.first, ROW_COUNT, back.second.second-back.second.first+1);
			back.first->lower();
		}
	}
}

/// A line for the group, then the ones of what is in it
QToolButton* MixerWidget::addGroup(Group& rGroup, int group, const QString& toolTip)
{
	rGroup.separators.push_back(new GroupLine(this));
	QWidget* pBack = new GroupBack(this);
	pBack->setObjectName("backMixer"+getSuffix(group));
	(group==SoundMixer::DRUMS ? rGroup.pDrumFiles : rGroup.pInstruments) = pBack;
	QToolButton* pButton = new QToolButton(this);
	pButton->setObjectName("buttonMixer"+getSuffix(group));
	pButton->setAutoRaise(true);
	pButton->setArrowType(Qt::RightArrow);
	pButton->setText(SoundMixer::getName(group));
	pButton->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
	pButton->setToolTip(toolTip);
	_lines[size_t(group)].pName = pButton;
	addLine(rGroup, group);
	for (int i=0; i<SoundMixer::CHANNEL_COUNT; ++i)
	{
		if (SoundMixer::getGroup(i)==group)
		{
			addLine(rGroup, i);
		}
	}
	return pButton;
}

void MixerWidget::addLine(Group& rGroup, int channel)
{
	rGroup.channels.push_back(channel);
	Line& rLine = _lines[size_t(channel)];
	const QString suffix = getSuffix(channel);
	if (!rLine.pName)
	{
		rLine.pName = new QLabel(SoundMixer::getName(channel), this);
	}
	rLine.pIcon = new LineIcon(channel, this);
	rLine.pIcon->setObjectName("iconMixer"+suffix);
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
	rLine.pVolume->setMinimumWidth(rLine.pVolume->fontMetrics().horizontalAdvance("Muted "));
	rLine.pOutput = new OutputBox(this);
	rLine.pOutput->setObjectName("comboBoxOutput"+suffix);
	rLine.pOutput->setSizeAdjustPolicy(QComboBox::AdjustToMinimumContentsLengthWithIcon);
	rLine.pOutput->setToolTip(tr("Output of the sound card"));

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
		pComboBox->setItemData(0, "= "+group, SHORT_TEXT_ROLE);
	}
	for (int i=0; i<std::max(program.getPairCount(), pair+1); ++i)
	{
		const QString text = program.getOutputText(i);
		pComboBox->addItem(i<program.getPairCount() ? text : tr("%1 (not there)").arg(text), i);
		pComboBox->setItemData(pComboBox->count()-1, QString("%1-%2").arg(2*i+1).arg(2*i+2), SHORT_TEXT_ROLE);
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
		for (QWidget* pWidget : {line.pIcon, line.pName, static_cast<QWidget*>(line.pMute), static_cast<QWidget*>(line.pSolo), line.pLevel, static_cast<QWidget*>(line.pVolume)})
		{
			pWidget->setVisible(isShown(i));
		}
		if (QLabel* pLabel = qobject_cast<QLabel*>(line.pName))
		{
			pLabel->setContentsMargins(SoundMixer::isMain(i) || _bVertical ? 0 : INDENT, 0, 0, 0);
		}
	}
	for (const Group& group : _groups)
	{
		if (group.pInstruments)
		{
			group.pDrumFiles->setVisible(_bVertical && isShown(SoundMixer::KICK));
			group.pInstruments->setVisible(_bVertical && isShown(SoundMixer::GUITAR));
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
	if (pObject==_pArea)
	{
		const bool bVertical = TabShape::isWide(_pArea);
		if (pEvent->type()==QEvent::Resize && bVertical!=_bVertical)
		{
			_pArea->setHorizontalScrollBarPolicy(bVertical ? Qt::ScrollBarAsNeeded : Qt::ScrollBarAlwaysOff); // All the groups can be open
			setVertical(bVertical);
		}
		return false;
	}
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
