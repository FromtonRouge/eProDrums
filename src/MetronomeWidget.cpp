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
#include "MetronomeWidget.h"
#include "Songs.h"
#include "ClickPatternWidget.h"
#include "ColumnFlow.h"
#include "GroupFrame.h"
#include "Icons.h"
#include "Metronome.h"
#include "MetronomeSoundsDlg.h"

#include <QtCore/QEvent>
#include <QtCore/QPoint>
#include <QtGui/QIcon>
#include <QtGui/QKeyEvent>
#include <QtWidgets/QButtonGroup>
#include <QtWidgets/QCheckBox>
#include <QtWidgets/QComboBox>
#include <QtWidgets/QGridLayout>
#include <QtWidgets/QHBoxLayout>
#include <QtWidgets/QLabel>
#include <QtWidgets/QLineEdit>
#include <QtWidgets/QPushButton>
#include <QtWidgets/QScrollArea>
#include <QtWidgets/QScrollBar>
#include <QtWidgets/QSlider>
#include <QtWidgets/QSpinBox>
#include <QtWidgets/QToolTip>
#include <QtWidgets/QVBoxLayout>

#include <algorithm>
#include <vector>

static const int TEMPO_STEP = 5;

/// 120 and not 120.00
class TempoSpinBox : public QDoubleSpinBox
{
public:
	TempoSpinBox(QWidget* pParent): QDoubleSpinBox(pParent) {setDecimals(2);}
	virtual QString textFromValue(double value) const {return locale().toString(value, 'g', 6);}
};

MetronomeWidget::MetronomeWidget(Metronome* pMetronome, QWidget* pParent): QWidget(pParent),
	_pMetronome(pMetronome),
	_tempo(0),
	_bPadsAvailable(false),
	_bPadTaps(false),
	_bListeningPads(false),
	_bExercise(false),
	_bCurrentSong(false)
{
	const Rhythm& rhythm = pMetronome->getUserRhythm();

	// What is used together is in the same frame: to play, what is played, how it sounds
	ColumnFlow* pFlow = new ColumnFlow(this, 6); // Side by side in a wide tab
	layout()->setContentsMargins(4, 4, 4, 4); // The frames have their own margins
	QVBoxLayout* pFrames = pFlow->getLayout();
	QGridLayout* pPlay = new QGridLayout;
	GroupFrame::add(pFrames, "frameMetronomePlay")->addLayout(pPlay);
	QGridLayout* pRhythm = new QGridLayout;
	pFlow->addBreak();
	GroupFrame::add(pFrames, "frameMetronomeRhythm", tr("Rhythm"))->addLayout(pRhythm);
	QGridLayout* pSound = new QGridLayout;
	pFlow->addBreak();
	GroupFrame::add(pFrames, "frameMetronomeSound", tr("Sound"))->addLayout(pSound);
	pFrames->addStretch(1);

	_pButtonPlay = new QPushButton(this);
	_pButtonPlay->setObjectName("pushButtonMetronome");
	_pButtonPlay->setCheckable(true);
	_pButtonPlay->setToolTip(tr("Play or stop the metronome (Ctrl+M). Its beats are displayed in the graph"));
	pPlay->addWidget(_pButtonPlay, 0, 0, 1, 2);

	_pSpinBoxBpm = new TempoSpinBox(this);
	_pSpinBoxBpm->setObjectName("spinBoxBpm");
	_pSpinBoxBpm->setRange(Rhythm::MIN_BPM, Rhythm::MAX_BPM);
	_pSpinBoxBpm->setSuffix(tr(" bpm"));
	_pSpinBoxBpm->setKeyboardTracking(false); // 120 is not 1, 12 then 120
	_pSpinBoxBpm->setToolTip(tr("Beats per minute. The basis is the note counted by the tempo"));
	_pSpinBoxBpm->setValue(rhythm.bpm);
	_pButtonTap = new QPushButton(tr("Tap"), this);
	_pButtonTap->setObjectName("pushButtonTap");
	_pButtonTap->setToolTip(tr("Tap on the beat to find the tempo: click several times, or click once then use any key or a pad of the drum kit"));
	pPlay->addWidget(new QLabel(tr("Tempo"), this), 3, 0);
	pPlay->addWidget(_pSpinBoxBpm, 3, 1);
	pPlay->addWidget(_pButtonTap, 0, 2);
	_pButtonTap->installEventFilter(this);

	_pTapPanel = new QWidget(this);
	_pLabelTaps = new QLabel(_pTapPanel);
	_pLabelTaps->setObjectName("labelTaps");
	_pButtonAverage = new QPushButton(_pTapPanel);
	_pButtonAverage->setObjectName("pushButtonAverage");
	_pButtonAverage->setToolTip(tr("Use the average of all the taps"));
	_pButtonWhole = new QPushButton(_pTapPanel);
	_pButtonWhole->setObjectName("pushButtonWhole");
	_pButtonWhole->setToolTip(tr("Use the nearest whole number: usually the real tempo of a song"));
	QButtonGroup* pTapGroup = new QButtonGroup(this);
	for (QPushButton* pButton : {_pButtonAverage, _pButtonWhole})
	{
		pButton->setCheckable(true);
		pButton->setFocusPolicy(Qt::NoFocus); // The keys are still for the taps
		pTapGroup->addButton(pButton);
	}
	_pButtonWhole->setChecked(true);
	_pComboBoxPause = new QComboBox(_pTapPanel);
	_pComboBoxPause->setObjectName("comboBoxPause");
	_pComboBoxPause->setToolTip(tr("After this time without any tap, the next one begins a new tempo"));
	for (int pause : {1, 2, 3, 4, 5, 10})
	{
		_pComboBoxPause->addItem(tr("%1 s").arg(pause), pause);
	}
	_pComboBoxPause->setCurrentIndex(_pComboBoxPause->findData(int(_tapTempo.getPause())));
	QPushButton* pButtonReset = new QPushButton(tr("Reset"), _pTapPanel);
	pButtonReset->setObjectName("pushButtonTapReset");
	pButtonReset->setToolTip(tr("Forget the taps (Escape)"));
	_pLabelTapHint = new QLabel(_pTapPanel);
	_pLabelTapHint->setObjectName("labelTapHint");
	_pLabelTapHint->setMinimumHeight(_pButtonWhole->sizeHint().height()); // The other controls do not move
	_padTimer.setSingleShot(true);
	connect(&_padTimer, &QTimer::timeout, this, [this]() {_bListeningPads = false;});
	QGridLayout* pTapLayout = new QGridLayout(_pTapPanel);
	pTapLayout->setContentsMargins(0, 0, 0, 0);
	pTapLayout->addWidget(_pLabelTaps, 0, 0);
	pTapLayout->addWidget(_pLabelTapHint, 0, 1, 1, 2);
	pTapLayout->addWidget(_pButtonAverage, 0, 1);
	pTapLayout->addWidget(_pButtonWhole, 0, 2);
	pTapLayout->addWidget(new QLabel(tr("Pause"), _pTapPanel), 1, 0);
	pTapLayout->addWidget(_pComboBoxPause, 1, 1);
	pTapLayout->addWidget(pButtonReset, 1, 2);
	pTapLayout->setColumnStretch(1, 1);
	pTapLayout->setColumnStretch(2, 1);
	_pTapPanel->hide();
	pPlay->addWidget(_pTapPanel, 2, 0, 1, 3);
	connect(_pButtonAverage, SIGNAL(clicked()), this, SLOT(onTapOptions()));
	connect(_pButtonWhole, SIGNAL(clicked()), this, SLOT(onTapOptions()));
	connect(_pComboBoxPause, SIGNAL(activated(int)), this, SLOT(onTapOptions()));
	connect(pButtonReset, SIGNAL(clicked()), this, SLOT(onTapReset()));

	_pSliderBpm = new QSlider(Qt::Horizontal, this);
	_pSliderBpm->setObjectName("sliderBpm");
	_pSliderBpm->setRange(40, 240); // Precise enough in a small dock
	_pSliderBpm->setPageStep(TEMPO_STEP);
	_pSliderBpm->setToolTip(tr("Tempo, from 40 to 240. The other ones can be typed above"));
	QHBoxLayout* pLayoutTempo = new QHBoxLayout;
	const auto createStep = [&](int step, const char* szName)
	{
		QPushButton* pButton = new QPushButton((step>0 ? "+" : "-")+QString::number(std::abs(step)), this);
		pButton->setObjectName(szName);
		pButton->setAutoRepeat(true);
		pButton->setFixedWidth(pButton->fontMetrics().horizontalAdvance("+55")+20);
		connect(pButton, &QPushButton::clicked, this, [this, step]() {_pSpinBoxBpm->setValue(_pSpinBoxBpm->value()+step);});
		return pButton;
	};
	_pButtonSlower = createStep(-TEMPO_STEP, "pushButtonSlower");
	_pButtonFaster = createStep(TEMPO_STEP, "pushButtonFaster");
	pLayoutTempo->addWidget(_pButtonSlower);
	pLayoutTempo->addWidget(_pSliderBpm, 1);
	pLayoutTempo->addWidget(_pButtonFaster);
	pPlay->addLayout(pLayoutTempo, 4, 0, 1, 3);
	showTempo();
	connect(_pSliderBpm, &QSlider::valueChanged, this, [this](int value) {_pSpinBoxBpm->setValue(value);});

	_pSpinBoxBeatCount = new QSpinBox(this);
	_pSpinBoxBeatCount->setObjectName("spinBoxBeatCount");
	_pSpinBoxBeatCount->setRange(1, ClickPattern::MAX_BEATS);
	_pSpinBoxBeatCount->setKeyboardTracking(false);
	_pSpinBoxBeatCount->setToolTip(tr("Beats in a measure"));
	_pSpinBoxBeatCount->setValue(rhythm.beatCount);
	_pComboBoxBeatUnit = new QComboBox(this);
	_pComboBoxBeatUnit->setObjectName("comboBoxBeatUnit");
	_pComboBoxBeatUnit->setToolTip(tr("Note of a beat: 4 is a quarter note, 8 an eighth note"));
	for (int unit=1; unit<=32; unit*=2)
	{
		_pComboBoxBeatUnit->addItem(QString::number(unit), unit);
	}
	_pComboBoxBeatUnit->setCurrentIndex(_pComboBoxBeatUnit->findData(rhythm.beatUnit));
	QHBoxLayout* pLayoutSignature = new QHBoxLayout;
	pLayoutSignature->addWidget(_pSpinBoxBeatCount, 1);
	pLayoutSignature->addWidget(new QLabel("/", this));
	pRhythm->addWidget(new QLabel(tr("Time signature"), this), 0, 0);
	pRhythm->addLayout(pLayoutSignature, 0, 1);
	pRhythm->addWidget(_pComboBoxBeatUnit, 0, 2);

	_pComboBoxBasis = new QComboBox(this);
	_pComboBoxBasis->setObjectName("comboBoxBasis");
	_pComboBoxBasis->setToolTip(tr("BPM basis: note counted by the tempo. In 6/8 it is usually the dotted quarter note"));
	_pComboBoxBasis->addItem(tr("1/8"), 0.5);
	_pComboBoxBasis->addItem(tr("1/8 dotted"), 0.75);
	_pComboBoxBasis->addItem(tr("1/4"), 1.);
	_pComboBoxBasis->addItem(tr("1/4 dotted"), 1.5);
	_pComboBoxBasis->addItem(tr("1/2"), 2.);
	_pComboBoxBasis->addItem(tr("1/2 dotted"), 3.);
	const int basis = _pComboBoxBasis->findData(rhythm.basis);
	_pComboBoxBasis->setCurrentIndex(basis<0 ? _pComboBoxBasis->findData(1.) : basis);
	_bCompound = rhythm.isCompound();
	pPlay->addWidget(_pComboBoxBasis, 3, 2);

	_pSliderVolume = new QSlider(Qt::Horizontal, this);
	_pSliderVolume->setObjectName("sliderVolume");
	_pSliderVolume->setRange(Rhythm::MIN_VOLUME, 0);
	_pSliderVolume->setValue(rhythm.volume);
	_pSliderVolume->setToolTip(tr("Volume"));
	_pSliderVolume->setEnabled(rhythm.bSound);
	_pCheckBoxSound = new QCheckBox(tr("Sound"), this);
	_pCheckBoxSound->setObjectName("checkBoxSound");
	_pCheckBoxSound->setToolTip(tr("Uncheck to only have the beats in the graph, without any sound"));
	_pCheckBoxSound->setChecked(rhythm.bSound);
	_pLabelVolume = new QLabel(this);
	_pLabelVolume->setMinimumWidth(_pLabelVolume->fontMetrics().horizontalAdvance("-60 dB "));
	_pLabelVolume->setAlignment(Qt::AlignRight|Qt::AlignVCenter);
	QPushButton* pButtonSounds = new QPushButton(tr("Sounds..."), this);
	pButtonSounds->setObjectName("pushButtonSounds");
	pButtonSounds->setToolTip(tr("Volume, frequency or sound file of the clicks A, B, C and D"));
	QHBoxLayout* pLayoutVolume = new QHBoxLayout;
	pLayoutVolume->addWidget(_pSliderVolume, 1);
	pLayoutVolume->addWidget(_pLabelVolume);
	pSound->addWidget(_pCheckBoxSound, 0, 0);
	pSound->addLayout(pLayoutVolume, 0, 1);
	pSound->addWidget(pButtonSounds, 0, 2);

	_pPattern = new ClickPatternWidget(this);
	_pPattern->setObjectName("clickPattern");
	_pPatternArea = new QScrollArea(this); // For the long measures
	_pPatternArea->setFrameShape(QFrame::NoFrame);
	_pPatternArea->setWidgetResizable(true);
	_pPatternArea->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
	_pPatternArea->setWidget(_pPattern);
	_pPatternArea->viewport()->setAutoFillBackground(false); // The color of the frame
	_pPattern->setAutoFillBackground(false);
	_pPatternArea->installEventFilter(this);
	pRhythm->addWidget(_pPatternArea, 1, 0, 1, 3);

	_pLineEditPattern = new QLineEdit(this);
	_pLineEditPattern->setObjectName("lineEditPattern");
	_pLineEditPattern->setToolTip(tr("The same pattern as a text: a letter per beat, a dot for a silent beat, brackets for a divided beat. For example A(BC)B."));
	_pComboBoxDivision = new QComboBox(this);
	_pComboBoxDivision->setObjectName("comboBoxDivision");
	_pComboBoxDivision->setPlaceholderText(tr("Mixed"));
	_pComboBoxDivision->setToolTip(tr("Clicks of all the beats: x2 for eighth notes in 4/4, x3 for triplets, x4 for sixteenth notes"));
	_pComboBoxDivision->addItem(tr("Beats"), 1);
	_pComboBoxDivision->addItem(tr("Beats x2"), 2);
	_pComboBoxDivision->addItem(tr("Beats x3"), 3);
	_pComboBoxDivision->addItem(tr("Beats x4"), 4);
	pRhythm->addWidget(new QLabel(tr("Pattern"), this), 2, 0);
	pRhythm->addWidget(_pLineEditPattern, 2, 1);
	pRhythm->addWidget(_pComboBoxDivision, 2, 2);

	_pComboBoxMuting = new QComboBox(this);
	_pComboBoxMuting->setObjectName("comboBoxMuting");
	_pComboBoxMuting->setToolTip(tr("Whole measures without any sound, to check that you keep the tempo alone. Their beats are still in the graph, with dashed lines"));
	_pComboBoxMuting->addItems({tr("Never"), tr("Regularly"), tr("Randomly")}); // See MeasureMuting::Mode
	_pComboBoxMuting->setCurrentIndex(rhythm.muting.mode);
	const auto createMuting = [&](const char* szName, int minimum, int maximum, int value, const QString& suffix, const QString& toolTip)
	{
		QSpinBox* pSpinBox = new QSpinBox(this);
		pSpinBox->setObjectName(szName);
		pSpinBox->setRange(minimum, maximum);
		pSpinBox->setSuffix(suffix);
		pSpinBox->setValue(value);
		pSpinBox->setKeyboardTracking(false);
		pSpinBox->setToolTip(toolTip);
		connect(pSpinBox, SIGNAL(valueChanged(int)), this, SLOT(onChanged()));
		return pSpinBox;
	};
	_pSpinBoxPlayed = createMuting("spinBoxPlayed", 1, MeasureMuting::MAX_MEASURES, rhythm.muting.playedCount, tr(" played"), tr("Measures with the sound"));
	_pSpinBoxMuted = createMuting("spinBoxMuted", 1, MeasureMuting::MAX_MEASURES, rhythm.muting.mutedCount, tr(" silent"), tr("Then measures without any sound"));
	_pSpinBoxPercent = createMuting("spinBoxPercent", MeasureMuting::MIN_PERCENT, MeasureMuting::MAX_PERCENT, rhythm.muting.percent, tr(" % silent"),
		tr("Average part of the measures without any sound, never more than %1 in a row").arg(int(MeasureMuting::MAX_RANDOM_MEASURES)));
	_pSpinBoxPercent->setSingleStep(5);
	QHBoxLayout* pLayoutMuting = new QHBoxLayout;
	pLayoutMuting->addWidget(_pSpinBoxPlayed, 1);
	pLayoutMuting->addWidget(_pSpinBoxMuted, 1);
	pLayoutMuting->addWidget(_pSpinBoxPercent, 1);
	pRhythm->addWidget(new QLabel(tr("Mute measures"), this), 3, 0);
	pRhythm->addWidget(_pComboBoxMuting, 3, 1, 1, 2);
	pRhythm->addLayout(pLayoutMuting, 4, 1, 1, 2);
	connect(_pComboBoxMuting, SIGNAL(currentIndexChanged(int)), this, SLOT(onChanged()));
	showMuting();

	_pSpinBoxDelay = new QSpinBox(this);
	_pSpinBoxDelay->setObjectName("spinBoxDelay");
	_pSpinBoxDelay->setRange(-100, 300);
	_pSpinBoxDelay->setSuffix(tr(" ms"));
	_pSpinBoxDelay->setKeyboardTracking(false);
	_pSpinBoxDelay->setToolTip(tr("The sound card plays the clicks a bit late. This time is added to the lines of the metronome in the graph and in the timing"));
	_pCheckBoxStop = new QCheckBox(tr("Stop with the drum kit"), this);
	_pCheckBoxStop->setObjectName("checkBoxStopWithDrums");
	_pCheckBoxStop->setToolTip(tr("The metronome also stops when you click on Running in the main window. Play and Ctrl+M can start it again alone"));
	_pCheckBoxStop->setChecked(true);
	pSound->addWidget(new GroupLine(this), 1, 0, 1, 3);
	pSound->addWidget(new QLabel(tr("Sound delay"), this), 2, 0);
	pSound->addWidget(_pSpinBoxDelay, 2, 1);
	_pButtonDelay = new QPushButton(tr("Use my average"), this);
	_pButtonDelay->setObjectName("pushButtonDelay");
	_pButtonDelay->setToolTip(tr("Play a simple rhythm, exactly on the clicks that you hear, then click here: your average becomes 0. Do not use it to hide a real delay of your hits"));
	_pButtonLearnDelay = new QPushButton(tr("Learn..."), this);
	_pButtonLearnDelay->setObjectName("pushButtonLearnDelay");
	_pButtonLearnDelay->setToolTip(tr("Play on the clicks at two tempos, eProDrums finds the sound delay and tells if the value can be trusted"));
	pSound->addWidget(_pButtonLearnDelay, 2, 2);
	pSound->addWidget(_pButtonDelay, 3, 1, 1, 2);
	connect(_pButtonDelay, &QPushButton::clicked, this, &MetronomeWidget::signalAverageRequested);
	connect(_pButtonLearnDelay, &QPushButton::clicked, this, &MetronomeWidget::signalLearnRequested);
	pPlay->addWidget(_pCheckBoxStop, 8, 0, 1, 3);
	const auto emitOptions = [this]() {emit signalOptionsChanged(_pSpinBoxDelay->value(), _pCheckBoxStop->isChecked());};
	connect(_pSpinBoxDelay, &QSpinBox::valueChanged, this, emitOptions);
	connect(_pCheckBoxStop, &QCheckBox::toggled, this, emitOptions);

	_pComboBoxClock = new QComboBox(this);
	_pComboBoxClock->setObjectName("comboBoxClock");
	_pComboBoxClock->setSizeAdjustPolicy(QComboBox::AdjustToMinimumContentsLengthWithIcon); // The names can be long
	_pComboBoxClock->setMinimumContentsLength(8);
	_pComboBoxClock->setToolTip(tr("Midi device that gives the tempo with its midi clock, and that starts and stops the metronome"));
	pPlay->addWidget(new GroupLine(this), 5, 0, 1, 3);
	pPlay->addWidget(new QLabel(tr("Midi clock"), this), 6, 0);
	pPlay->addWidget(_pComboBoxClock, 6, 1, 1, 2);
	_pLabelClock = new QLabel(this);
	_pLabelClock->setObjectName("labelClock");
	_pLabelClock->setWordWrap(true);
	pPlay->addWidget(_pLabelClock, 7, 1, 1, 2);

	_pLabelSongTitle = new QLabel(tr("Song"), this);
	_pLabelSong = new QLabel(this);
	_pLabelSong->setObjectName("labelSong");
	_pLabelSong->setTextFormat(Qt::RichText);
	Songs::connectLinks(_pLabelSong, [this](const QString& name) {emit signalSongClicked(name);});
	_pLabelSong->setWordWrap(true);
	_pLabelSong->setToolTip(tr("Tempo and time signature of the last song played in YARG"));
	_pButtonSong = new QPushButton(tr("Use"), this);
	_pButtonSong->setObjectName("pushButtonSong");
	_pButtonSong->setToolTip(tr("Practice this song: copy its tempo and its time signature to the metronome"));
	pPlay->addWidget(_pLabelSongTitle, 1, 0);
	pPlay->addWidget(_pLabelSong, 1, 1);
	pPlay->addWidget(_pButtonSong, 1, 2);
	connect(_pButtonSong, SIGNAL(clicked()), this, SLOT(onUseSong()));

	const std::vector<QWidget*> order = {_pButtonPlay, _pButtonTap, _pButtonSong, _pComboBoxPause, pButtonReset, _pSpinBoxBpm, _pComboBoxBasis, _pButtonSlower, _pSliderBpm, _pButtonFaster, _pComboBoxClock, _pCheckBoxStop, _pSpinBoxBeatCount, _pComboBoxBeatUnit, _pLineEditPattern, _pComboBoxDivision, _pComboBoxMuting, _pSpinBoxPlayed, _pSpinBoxMuted, _pSpinBoxPercent, _pCheckBoxSound, _pSliderVolume, pButtonSounds, _pSpinBoxDelay, _pButtonLearnDelay, _pButtonDelay};
	for (size_t i=1; i<order.size(); ++i)
	{
		setTabOrder(order[i-1], order[i]);
	}
	// The same columns in the three frames
	const std::vector<QGridLayout*> grids = {pPlay, pRhythm, pSound};
	for (const int column : {0, 2})
	{
		int width = 0;
		for (const QGridLayout* pGrid : grids)
		{
			for (int row=0; row<pGrid->rowCount(); ++row)
			{
				const QLayoutItem* pItem = pGrid->itemAtPosition(row, column);
				const bool bAlone = pItem && pItem!=pGrid->itemAtPosition(row, 1); // Not on several columns
				width = bAlone ? std::max(width, pItem->sizeHint().width()) : width;
			}
		}
		for (QGridLayout* pGrid : grids)
		{
			pGrid->setColumnMinimumWidth(column, width);
		}
	}
	for (QGridLayout* pGrid : grids)
	{
		pGrid->setColumnStretch(1, 1);
	}
	setClockDevices(QStringList(), QString());
	showPattern();
	onRunning(pMetronome->isRunning());

	connect(_pButtonPlay, SIGNAL(toggled(bool)), pMetronome, SLOT(setRunning(bool)));
	connect(pMetronome, SIGNAL(signalRunning(bool)), this, SLOT(onRunning(bool)));
	connect(pMetronome, SIGNAL(signalTempo(double)), this, SLOT(onTempo(double)));
	connect(_pComboBoxClock, &QComboBox::currentIndexChanged, this, [this]()
	{
		updateClockState();
		emit signalClockChanged(_pComboBoxClock->currentData().toString());
	});
	connect(_pSpinBoxBpm, SIGNAL(valueChanged(double)), this, SLOT(onChanged()));
	connect(_pComboBoxBasis, SIGNAL(currentIndexChanged(int)), this, SLOT(onChanged()));
	connect(_pSpinBoxBeatCount, SIGNAL(valueChanged(int)), this, SLOT(onSignatureChanged()));
	connect(_pComboBoxBeatUnit, SIGNAL(currentIndexChanged(int)), this, SLOT(onSignatureChanged()));
	connect(_pComboBoxDivision, SIGNAL(activated(int)), this, SLOT(onDivision()));
	connect(_pLineEditPattern, SIGNAL(editingFinished()), this, SLOT(onPatternText()));
	connect(_pSliderVolume, SIGNAL(valueChanged(int)), this, SLOT(onChanged()));
	connect(_pCheckBoxSound, SIGNAL(toggled(bool)), _pSliderVolume, SLOT(setEnabled(bool)));
	connect(_pCheckBoxSound, SIGNAL(toggled(bool)), this, SLOT(onChanged()));
	connect(_pPattern, SIGNAL(signalChanged()), this, SLOT(onPatternChanged()));
	connect(_pPattern, SIGNAL(signalDefault()), this, SLOT(onDefaultPattern()));
	connect(pButtonSounds, SIGNAL(clicked()), this, SLOT(onSounds()));
	connect(_pButtonTap, SIGNAL(pressed()), this, SLOT(onTap())); // Not at the release: the time must be exact
	_tapTimer.start();
}

MetronomeWidget::~MetronomeWidget()
{
}

bool MetronomeWidget::eventFilter(QObject* pObject, QEvent* pEvent)
{
	if (pObject==_pButtonTap && (pEvent->type()==QEvent::KeyPress || pEvent->type()==QEvent::ShortcutOverride))
	{
		const QKeyEvent* pKeyEvent = static_cast<QKeyEvent*>(pEvent);
		const int key = pKeyEvent->key();
		const bool bOther = key==Qt::Key_Tab || key==Qt::Key_Backtab || key==Qt::Key_Shift || key==Qt::Key_Control || key==Qt::Key_Alt || key==Qt::Key_AltGr || key==Qt::Key_Meta
			|| (pKeyEvent->modifiers()&(Qt::ControlModifier|Qt::AltModifier|Qt::MetaModifier));
		if (!bOther)
		{
			// Any key is a tap, not a shortcut
			pEvent->accept();
			if (pEvent->type()==QEvent::KeyPress && !pKeyEvent->isAutoRepeat())
			{
				key==Qt::Key_Escape ? onTapReset() : onTap();
			}
			return true;
		}
	}
	if (pObject==_pPatternArea && pEvent->type()==QEvent::Resize)
	{
		updatePatternHeight();
	}
	return QWidget::eventFilter(pObject, pEvent);
}

void MetronomeWidget::onRunning(bool state)
{
	_pButtonPlay->setChecked(state); // It can also stop because of an error
	if (state && _tapTempo.getCount()==1)
	{
		onTapReset(); // The user wants to play
	}
	_pButtonPlay->setText(state ? tr("Stop") : tr("Play"));
	_pButtonPlay->setIcon(Icons::get(state ? Icons::STOP : Icons::METRONOME));
	updateClockState();
}

void MetronomeWidget::onTempo(double tempo)
{
	_tempo = tempo;
	updateClockState();
}

void MetronomeWidget::setClockDevices(const QStringList& deviceNames, const QString& current)
{
	_pComboBoxClock->blockSignals(true);
	_pComboBoxClock->clear();
	_pComboBoxClock->addItem(tr("Off"), QString());
	for (const QString& name : deviceNames)
	{
		_pComboBoxClock->addItem(name, name);
	}
	if (!current.isEmpty() && !deviceNames.contains(current))
	{
		_pComboBoxClock->addItem(current, current); // Not connected today
	}
	_pComboBoxClock->setCurrentIndex(std::max(0, _pComboBoxClock->findData(current)));
	_pComboBoxClock->blockSignals(false);
	updateClockState();
}

void MetronomeWidget::setClockError(const QString& error)
{
	_clockError = error;
	updateClockState();
}

void MetronomeWidget::updateClockState()
{
	const bool bClock = _pComboBoxClock->currentIndex()>0;
	if (bClock)
	{
		onTapReset();
	}
	for (QWidget* pWidget : std::vector<QWidget*>{_pSpinBoxBpm, _pComboBoxBasis, _pSliderBpm, _pButtonSlower, _pButtonFaster, _pButtonTap})
	{
		pWidget->setEnabled(!bClock && !_bExercise);
	}
	for (QWidget* pWidget : std::vector<QWidget*>{_pComboBoxClock, _pSpinBoxBeatCount, _pComboBoxBeatUnit, _pComboBoxMuting, _pSpinBoxPlayed, _pSpinBoxMuted, _pSpinBoxPercent})
	{
		pWidget->setEnabled(!_bExercise);
	}
	showSong();
	_pButtonPlay->setEnabled(!bClock || _bExercise || _tempo>0 || _pButtonPlay->isChecked());
	_pLabelClock->setVisible(bClock || _bExercise);
	if (_bExercise)
	{
		_pLabelClock->setText(tr("Played by the exercise: your tempo comes back at the end"));
	}
	else if (!_clockError.isEmpty())
	{
		_pLabelClock->setText(_clockError);
	}
	else if (_tempo<=0)
	{
		_pLabelClock->setText(tr("No clock received"));
	}
	else if (_pButtonPlay->isChecked())
	{
		_pLabelClock->setText(tr("%1 bpm").arg(_tempo, 0, 'f', 1));
	}
	else
	{
		_pLabelClock->setText(tr("%1 bpm, waiting for the start").arg(_tempo, 0, 'f', 1));
	}
}

/// The patterns of 3/4 and 6/8 are not the same
static QString getPatternKey(int beatCount, int beatUnit)
{
	return QString("%1/%2").arg(beatCount).arg(beatUnit);
}

static QString getPatternKey(const Rhythm& rhythm)
{
	return getPatternKey(rhythm.beatCount, rhythm.beatUnit);
}

QString MetronomeWidget::getPattern(int beatCount, int beatUnit) const
{
	return _patterns.value(getPatternKey(beatCount, beatUnit)).toString();
}

Rhythm MetronomeWidget::readRhythm() const
{
	Rhythm rhythm;
	rhythm.bpm = _pSpinBoxBpm->value();
	rhythm.basis = _pComboBoxBasis->currentData().toDouble();
	rhythm.beatCount = _pSpinBoxBeatCount->value();
	rhythm.beatUnit = _pComboBoxBeatUnit->currentData().toInt();
	rhythm.volume = _pSliderVolume->value();
	rhythm.bSound = _pCheckBoxSound->isChecked();
	rhythm.muting.mode = _pComboBoxMuting->currentIndex();
	rhythm.muting.playedCount = _pSpinBoxPlayed->value();
	rhythm.muting.mutedCount = _pSpinBoxMuted->value();
	rhythm.muting.percent = _pSpinBoxPercent->value();
	rhythm.pattern = _patterns.value(getPatternKey(rhythm)).toString().toStdString();
	rhythm.pattern = rhythm.getPattern().toString();
	return rhythm;
}

Rhythm MetronomeWidget::readUserRhythm() const
{
	Rhythm rhythm = readRhythm();
	if (_bExercise)
	{
		rhythm.bpm = _pUserRhythm->bpm;
		rhythm.basis = _pUserRhythm->basis;
		rhythm.beatCount = _pUserRhythm->beatCount;
		rhythm.beatUnit = _pUserRhythm->beatUnit;
		rhythm.pattern = _patterns.value(getPatternKey(rhythm)).toString().toStdString();
		rhythm.pattern = rhythm.getPattern().toString();
	}
	return rhythm;
}

/// Its tempo and its time signature
void MetronomeWidget::showRhythm(const Rhythm& rhythm)
{
	const QSignalBlocker blockerBpm(_pSpinBoxBpm);
	const QSignalBlocker blockerBasis(_pComboBoxBasis);
	const QSignalBlocker blockerCount(_pSpinBoxBeatCount);
	const QSignalBlocker blockerUnit(_pComboBoxBeatUnit);
	_pSpinBoxBpm->setValue(rhythm.bpm);
	_pComboBoxBasis->setCurrentIndex(_pComboBoxBasis->findData(rhythm.basis));
	_pSpinBoxBeatCount->setValue(rhythm.beatCount);
	_pComboBoxBeatUnit->setCurrentIndex(_pComboBoxBeatUnit->findData(rhythm.beatUnit));
	_bCompound = rhythm.isCompound();
}

void MetronomeWidget::showExercise(const Rhythm* pRhythm)
{
	if (!pRhythm && !_bExercise)
	{
		return;
	}
	if (!_bExercise)
	{
		onTapReset();
		_pUserRhythm.reset(new Rhythm(readRhythm()));
	}
	_bExercise = pRhythm!=nullptr;
	showRhythm(pRhythm ? *pRhythm : *_pUserRhythm);
	showTempo();
	showPattern();
	updateClockState();
}

/**
 * The slider follows the tempo, without rounding it.
 */
void MetronomeWidget::showTempo()
{
	_pSliderBpm->blockSignals(true);
	_pSliderBpm->setValue(qRound(_pSpinBoxBpm->value()));
	_pSliderBpm->blockSignals(false);
}

/**
 * Only the settings of the current mode.
 */
void MetronomeWidget::showMuting()
{
	const int mode = _pComboBoxMuting->currentIndex();
	_pSpinBoxPlayed->setVisible(mode==MeasureMuting::REGULAR);
	_pSpinBoxMuted->setVisible(mode==MeasureMuting::REGULAR);
	_pSpinBoxPercent->setVisible(mode==MeasureMuting::RANDOM);
}

void MetronomeWidget::showPattern()
{
	const Rhythm rhythm = readRhythm();
	const ClickPattern pattern = rhythm.getPattern();
	if (pattern.beats!=_pPattern->getPattern().beats)
	{
		_pPattern->setPattern(pattern);
	}
	updatePatternHeight();
	_pLineEditPattern->setText(QString::fromStdString(rhythm.pattern));
	_pComboBoxDivision->setCurrentIndex(_pComboBoxDivision->findData(pattern.getDivision())); // -1 if the beats are not the same
	_pLabelVolume->setText(rhythm.volume<=Rhythm::MIN_VOLUME ? tr("Muted") : tr("%1 dB").arg(rhythm.volume));
}

/**
 * The scroll bar only takes some space when it is needed.
 */
void MetronomeWidget::updatePatternHeight()
{
	const QSize size = _pPattern->minimumSizeHint();
	const bool bScrollBar = size.width()>_pPatternArea->width();
	_pPatternArea->setFixedHeight(size.height()+(bScrollBar ? _pPatternArea->horizontalScrollBar()->sizeHint().height() : 0));
}

void MetronomeWidget::setPatterns(const QVariantMap& patterns)
{
	_patterns = patterns;
	showPattern();
	_pMetronome->setRhythm(readUserRhythm());
}

void MetronomeWidget::setPattern(const ClickPattern& pattern)
{
	_patterns[getPatternKey(readRhythm())] = QString::fromStdString(pattern.toString());
	emit signalPatternsChanged(_patterns);
	onChanged();
}

void MetronomeWidget::onPatternChanged()
{
	setPattern(_pPattern->getPattern());
}

void MetronomeWidget::onPatternText()
{
	ClickPattern pattern;
	if (ClickPattern::parse(_pLineEditPattern->text().toStdString(), pattern))
	{
		pattern.setBeatCount(_pSpinBoxBeatCount->value());
		if (pattern.beats!=_pPattern->getPattern().beats)
		{
			setPattern(pattern);
			return;
		}
	}
	showPattern(); // The previous one
}

void MetronomeWidget::onDivision()
{
	ClickPattern pattern = _pPattern->getPattern();
	pattern.setDivision(_pComboBoxDivision->currentData().toInt());
	setPattern(pattern);
}

void MetronomeWidget::onDefaultPattern()
{
	_patterns.remove(getPatternKey(readRhythm()));
	emit signalPatternsChanged(_patterns);
	onChanged();
}

/**
 * Like Reaper: the tempo counts the dotted quarter notes in 6/8, and the quarter notes again in 4/4.
 */
void MetronomeWidget::onSignatureChanged()
{
	const Rhythm rhythm = readRhythm();
	if (rhythm.isCompound()!=_bCompound)
	{
		_bCompound = rhythm.isCompound();
		const int index = _pComboBoxBasis->findData(rhythm.getDefaultBasis());
		if (index>=0)
		{
			_pComboBoxBasis->blockSignals(true);
			_pComboBoxBasis->setCurrentIndex(index);
			_pComboBoxBasis->blockSignals(false);
		}
	}
	onChanged();
}

/**
 * The previous song stays visible until the tempo of the new one is known: a restart of the game does not hide it.
 */
void MetronomeWidget::setSongName(const QString& name)
{
	_nextSongName = name;
	if (_bCurrentSong)
	{
		_songName = name;
		showSong();
	}
}

void MetronomeWidget::setSongRhythm(const SongRhythm& rhythm)
{
	if (rhythm.isValid())
	{
		_songRhythm = rhythm;
		_songName = _nextSongName;
		showSong();
	}
	else
	{
		_nextSongName.clear();
	}
	_bCurrentSong = rhythm.isValid();
}

void MetronomeWidget::showSong()
{
	const bool bVisible = _songRhythm.isValid();
	_pLabelSongTitle->setVisible(bVisible);
	_pLabelSong->setVisible(bVisible);
	_pButtonSong->setVisible(bVisible);
	if (!bVisible)
	{
		return;
	}

	const Rhythm song = _songRhythm.toRhythm();
	const Rhythm current = readRhythm();
	const QString text = _songRhythm.getText();
	const QString html = text.toHtmlEscaped().replace("  ", "&nbsp; ");
	_pLabelSong->setText(_songName.isEmpty() ? html : Songs::toLink(_songName, _songName, _songName)+"<br>"+html);
	const bool bUsed = song.bpm==current.bpm && song.basis==current.basis && song.beatCount==current.beatCount && song.beatUnit==current.beatUnit;
	_pButtonSong->setEnabled(!bUsed && !_bExercise && _pComboBoxClock->currentIndex()<=0);
}

void MetronomeWidget::onUseSong()
{
	const Rhythm song = _songRhythm.toRhythm();
	Rhythm rhythm = readRhythm();
	rhythm.bpm = song.bpm;
	rhythm.basis = song.basis;
	rhythm.beatCount = song.beatCount;
	rhythm.beatUnit = song.beatUnit;
	rhythm.pattern.clear();
	setRhythm(rhythm);
}

void MetronomeWidget::setRhythm(const Rhythm& rhythm)
{
	onTapReset();
	const std::vector<QWidget*> widgets = {_pSpinBoxBpm, _pComboBoxBasis, _pSpinBoxBeatCount, _pComboBoxBeatUnit, _pSliderVolume, _pCheckBoxSound,
			_pComboBoxMuting, _pSpinBoxPlayed, _pSpinBoxMuted, _pSpinBoxPercent};
	for (QWidget* pWidget : widgets)
	{
		pWidget->blockSignals(true);
	}
	_pSpinBoxBpm->setValue(rhythm.bpm);
	_pComboBoxBasis->setCurrentIndex(_pComboBoxBasis->findData(rhythm.basis));
	_pSpinBoxBeatCount->setValue(rhythm.beatCount);
	_pComboBoxBeatUnit->setCurrentIndex(_pComboBoxBeatUnit->findData(rhythm.beatUnit));
	_pSliderVolume->setValue(rhythm.volume);
	_pCheckBoxSound->setChecked(rhythm.bSound);
	_pComboBoxMuting->setCurrentIndex(rhythm.muting.mode);
	_pSpinBoxPlayed->setValue(rhythm.muting.playedCount);
	_pSpinBoxMuted->setValue(rhythm.muting.mutedCount);
	_pSpinBoxPercent->setValue(rhythm.muting.percent);
	for (QWidget* pWidget : widgets)
	{
		pWidget->blockSignals(false);
	}
	_bCompound = rhythm.isCompound();
	if (!rhythm.pattern.empty() && rhythm.pattern!=readRhythm().pattern)
	{
		_patterns[getPatternKey(rhythm)] = QString::fromStdString(rhythm.pattern);
		emit signalPatternsChanged(_patterns);
	}
	onChanged(); // Only once
}

void MetronomeWidget::setSounds(const MetronomeSounds& sounds)
{
	if (_pSoundsDlg)
	{
		_pSoundsDlg->close(); // It shows the previous ones
	}
	_pMetronome->setSounds(sounds);
	emit signalSoundsChanged(sounds);
}

void MetronomeWidget::onSounds()
{
	if (!_pSoundsDlg)
	{
		// The metronome can be played while the sounds are changed
		_pSoundsDlg = new MetronomeSoundsDlg(_pMetronome->getSounds(), window());
		_pSoundsDlg->setAttribute(Qt::WA_DeleteOnClose);
		connect(_pSoundsDlg, &MetronomeSoundsDlg::signalChanged, this, [this](const MetronomeSounds& sounds)
		{
			_pMetronome->setSounds(sounds);
			emit signalSoundsChanged(sounds);
		});
	}
	_pSoundsDlg->show();
	_pSoundsDlg->raise();
	_pSoundsDlg->activateWindow();
}

void MetronomeWidget::onChanged()
{
	showTempo();
	showMuting();
	const Rhythm rhythm = readUserRhythm();
	showPattern();
	showSong();
	_pMetronome->setRhythm(rhythm);
	emit signalRhythmChanged(rhythm);
}

void MetronomeWidget::onTap()
{
	addTap(_tapTimer.nsecsElapsed()/1e9, false);
}

void MetronomeWidget::onPadHit(int time)
{
	const double MIN_INTERVAL = 0.1; // Two pads hit together are only one tap
	const double seconds = time/1000.;
	const double interval = seconds-_tapTempo.getLast();
	const bool bSameTap = _bPadTaps && _tapTempo.getCount()>0 && interval>=0 && interval<MIN_INTERVAL;
	if (_bListeningPads && !bSameTap)
	{
		addTap(seconds, true);
	}
}

void MetronomeWidget::setPadsAvailable(bool state)
{
	_bPadsAvailable = state;
	if (_bPadTaps)
	{
		onTapReset(); // The time of the hits begins again
	}
	showTaps();
}

void MetronomeWidget::addTap(double time, bool bPad)
{
	if (bPad!=_bPadTaps)
	{
		_tapTempo.reset(); // The click on Tap is not on the beat of the pads
		_bPadTaps = bPad;
	}
	_tapTempo.tap(time);
	_bListeningPads = true;
	if (_tapTempo.getCount()>1)
	{
		_padTimer.start(int(_tapTempo.getPause()*1000));
	}
	else
	{
		_padTimer.stop(); // As long as necessary to take the sticks
	}
	showTaps();
	useTaps();
}

void MetronomeWidget::onTapReset()
{
	_tapTempo.reset();
	_bPadTaps = false;
	_bListeningPads = false;
	_padTimer.stop();
	showTaps();
}

void MetronomeWidget::onTapOptions()
{
	_tapTempo.setPause(_pComboBoxPause->currentData().toInt());
	useTaps();
	emit signalTapOptionsChanged(_pButtonAverage->isChecked(), _pComboBoxPause->currentData().toInt());
}

void MetronomeWidget::setTapOptions(bool bExact, int pause)
{
	(bExact ? _pButtonAverage : _pButtonWhole)->setChecked(true);
	const int index = _pComboBoxPause->findData(pause);
	if (index>=0)
	{
		_pComboBoxPause->setCurrentIndex(index);
		_tapTempo.setPause(pause);
	}
}

void MetronomeWidget::setOptions(int delay, bool bStopWithDrums)
{
	const QSignalBlocker blockerDelay(_pSpinBoxDelay);
	const QSignalBlocker blockerStop(_pCheckBoxStop);
	_pSpinBoxDelay->setValue(delay);
	_pCheckBoxStop->setChecked(bStopWithDrums);
}

void MetronomeWidget::addDelay(int average)
{
	_pSpinBoxDelay->setValue(_pSpinBoxDelay->value()+average);
	showDelayMessage(average==0 ? tr("Your average is already 0, the sound delay does not change") : tr("Sound delay: %1 ms").arg(_pSpinBoxDelay->value()));
}

void MetronomeWidget::showDelayMessage(const QString& text)
{
	QToolTip::showText(_pButtonDelay->mapToGlobal(QPoint(0, _pButtonDelay->height())), text, _pButtonDelay, QRect(), 5000);
}

void MetronomeWidget::showTaps()
{
	const int count = _tapTempo.getCount();
	const double average = _tapTempo.getAverage();
	_pTapPanel->setVisible(count>0);
	_pLabelTaps->setText(count==1 ? tr("First tap") : tr("%1 taps").arg(count));
	_pLabelTapHint->setText(_bPadsAvailable ? tr("Click, press a key or hit a pad") : tr("Click or press a key"));
	_pLabelTapHint->setVisible(average<=0);
	_pButtonAverage->setVisible(average>0);
	_pButtonWhole->setVisible(average>0);
	_pButtonAverage->setText(locale().toString(average, 'f', 2));
	_pButtonWhole->setText(QString::number(qRound(average)));
}

void MetronomeWidget::useTaps()
{
	const double average = _tapTempo.getAverage();
	if (average>0)
	{
		_pSpinBoxBpm->setValue(_pButtonAverage->isChecked() ? average : qRound(average)); // Bounded by the spin box
	}
}
