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

#include "PatternsWidget.h"
#include "ColumnFlow.h"
#include "Icons.h"
#include "PatternView.h"
#include "SongPreview.h"
#include "SongTags.h"
#include "Players.h"
#include "Ranking.h"
#include "SongWidget.h"

#include <QtCore/QEvent>
#include <QtCore/QLocale>
#include <QtCore/QPointer>
#include <QtCore/QSet>
#include <QtGui/QPainter>
#include <QtCore/QTimer>
#include <QtWidgets/QButtonGroup>
#include <QtWidgets/QComboBox>
#include <QtWidgets/QGridLayout>
#include <QtWidgets/QLabel>
#include <QtWidgets/QMessageBox>
#include <QtWidgets/QPushButton>
#include <QtWidgets/QVBoxLayout>

#include <algorithm>

namespace
{
	const QColor COLOR_WEAK(255, 150, 45);
	const QColor COLOR_GOOD(85, 205, 120);
	const double FULL_RATE = 0.5;	// Missed notes when the bar is full

	QString getPercentText(double rate) {return PatternsWidget::tr("%1 %").arg(qRound(100*rate));}

	/// With a colored line on the left
	class CardFrame : public QWidget
	{
	public:
		CardFrame(const QColor& color, QWidget* pParent):QWidget(pParent), _color(color) {}

	protected:
		void paintEvent(QPaintEvent*) override
		{
			QPainter painter(this);
			painter.fillRect(rect(), palette().alternateBase());
			painter.fillRect(QRect(0, 0, 3, height()), _color);
		}

	private:
		QColor _color;
	};

	/// Missed notes, and a line for the other notes at the same speed
	class RateBar : public QWidget
	{
	public:
		RateBar(double rate, double usualRate, QWidget* pParent):QWidget(pParent), _rate(rate), _usualRate(usualRate)
		{
			setFixedHeight(12);
			setMinimumWidth(80);
		}

	protected:
		void paintEvent(QPaintEvent*) override
		{
			QPainter painter(this);
			painter.setRenderHint(QPainter::Antialiasing);
			painter.setPen(Qt::NoPen);
			const double full = std::max(FULL_RATE, _rate);
			QColor background = palette().color(QPalette::WindowText);
			const QColor lineColor = background;
			background.setAlphaF(0.15f);
			QRectF bar(0, 3, width(), 6);
			painter.setBrush(background);
			painter.drawRoundedRect(bar, 3, 3);
			bar.setWidth(width()*_rate/full);
			painter.setBrush(COLOR_WEAK);
			painter.drawRoundedRect(bar, 3, 3);
			painter.fillRect(QRectF(width()*std::min(1., _usualRate/full)-1, 0, 2.5, height()), lineColor);
		}

	private:
		double _rate;
		double _usualRate;
	};

	QLabel* createLabel(const char* szName, const QString& text, bool bRich, QWidget* pParent)
	{
		QLabel* pLabel = new QLabel(text, pParent);
		pLabel->setObjectName(szName);
		pLabel->setWordWrap(true);
		pLabel->setTextFormat(bRich ? Qt::RichText : Qt::PlainText);
		return pLabel;
	}

	QLabel* createBold(const char* szName, const QString& text, QWidget* pParent)
	{
		QLabel* pLabel = createLabel(szName, text, false, pParent);
		QFont font = pLabel->font();
		font.setBold(true);
		pLabel->setFont(font);
		return pLabel;
	}
}

PatternsWidget::PatternsWidget(Songs* pSongs, QWidget* pParent):QWidget(pParent),
	_pSongs(pSongs),
	_scope(Songs::SCOPE_ALL),
	_bUpdating(false),
	_pContent(nullptr),
	_pFlow(nullptr),
	_pLayoutContent(nullptr)
{
	QVBoxLayout* pLayout = new QVBoxLayout(this);
	pLayout->setContentsMargins(0, 0, 0, 0);
	_pFilter = new QWidget(this);
	QHBoxLayout* pLayoutFilter = new QHBoxLayout(_pFilter);
	pLayoutFilter->setContentsMargins(0, 0, 0, 0);
	const auto createCombo = [&](const char* szName)
	{
		QComboBox* pCombo = new QComboBox(_pFilter);
		pCombo->setObjectName(szName);
		pCombo->setFocusPolicy(Qt::StrongFocus);
		pCombo->installEventFilter(this);
		pCombo->setSizeAdjustPolicy(QComboBox::AdjustToMinimumContentsLengthWithIcon);
		pCombo->setMinimumContentsLength(9);
		pLayoutFilter->addWidget(pCombo, 1);
		return pCombo;
	};
	_pComboDays = createCombo("comboPatternDays");
	for (const auto& period : std::initializer_list<std::pair<QString, int>>({{tr("All the time"), 0}, {tr("Last month"), 31}, {tr("Last 3 months"), 92}, {tr("Last year"), 366}}))
	{
		_pComboDays->addItem(period.first, period.second);
	}
	_pComboKit = createCombo("comboPatternKit");
	_pComboKit->setToolTip(tr("Drum kit of eProDrums when the song was played. It is not known for the songs played without eProDrums"));
	for (QComboBox* pCombo : {_pComboDays, _pComboKit})
	{
		connect(pCombo, &QComboBox::currentIndexChanged, this, [this]()
		{
			if (!_bUpdating)
			{
				SongAnalysis::Filter filter = _pSongs->getFilter();
				filter.days = _pComboDays->currentData().toInt();
				filter.kit = _pComboKit->currentIndex()>0 ? _pComboKit->currentText() : QString();
				_pSongs->setFilter(filter);
			}
		});
	}
	pLayout->addWidget(_pFilter);
	_pLabelCount = createLabel("labelPatternCount", QString(), false, this);
	pLayout->addWidget(_pLabelCount);
	_pLabelMessage = createLabel("labelPatternMessage", QString(), false, this);
	_pLabelMessage->hide();
	pLayout->addWidget(_pLabelMessage);
	pLayout->addStretch(1);
	connect(_pSongs, &Songs::signalChanged, this, &PatternsWidget::updatePatterns);
	connect(_pSongs, &Songs::signalExercisesChanged, this, &PatternsWidget::updatePatterns);
	connect(_pSongs, &Songs::signalProgress, this, [this](const QString& text)
	{
		_pLabelMessage->setText(text);
		_pLabelMessage->setVisible(!text.isEmpty());
	});
}

void PatternsWidget::setScope(Songs::Scope scope)
{
	_scope = scope;
	updatePatterns();
}

void PatternsWidget::showEvent(QShowEvent* pEvent)
{
	QWidget::showEvent(pEvent);
	_pSongs->use();
	updatePatterns(); // Some exercises may have been played
}

bool PatternsWidget::eventFilter(QObject* pObject, QEvent* pEvent)
{
	QWidget* pWidget = qobject_cast<QWidget*>(pObject);
	if (pEvent->type()==QEvent::Wheel && pWidget && !pWidget->hasFocus())
	{
		pEvent->ignore();
		return true;
	}
	return QWidget::eventFilter(pObject, pEvent);
}

QLabel* PatternsWidget::addTitle(const QString& text)
{
	QLabel* pLabel = createBold("labelPatternTitle", text, _pContent);
	pLabel->setContentsMargins(0, 8, 0, 0);
	_pFlow->addBreak(true);
	_pLayoutContent->addWidget(pLabel);
	return pLabel;
}

QLabel* PatternsWidget::addText(const QString& name, const QString& text, bool bRich)
{
	QLabel* pLabel = createLabel(name.toLatin1().constData(), text, bRich, _pContent);
	_pFlow->addBreak();
	_pLayoutContent->addWidget(pLabel);
	return pLabel;
}

/// The names of the songs of a label are links, see getSongLinks()
void PatternsWidget::connectSongs(QLabel* pLabel)
{
	Songs::connectLinks(pLabel, [this](const QString& songId) {emit _pSongs->signalSongClicked(songId);});
}

QLayout* PatternsWidget::createButtons(Songs* pSongs, const QString& family, const QString& name, QWidget* pParent)
{
	QVBoxLayout* pLayout = new QVBoxLayout();
	pLayout->setSpacing(3);
	pLayout->addStretch(1);
	QPushButton* pButtonScore = new QPushButton(tr("Show Score"), pParent);
	pButtonScore->setObjectName("button"+name+"Score");
	pButtonScore->setToolTip(tr("Only shows the score of the next exercise of this pattern: nothing is added to My Scores"));
	connect(pButtonScore, &QPushButton::clicked, pSongs, [pSongs, family, pWindow = QPointer<QWidget>(pParent->window())]()
	{
		const QString& error = pSongs->showScore(family);
		if (!error.isEmpty())
		{
			QMessageBox::warning(pWindow, tr("Show Score"), error);
		}
	});
	pLayout->addWidget(pButtonScore);
	QPushButton* pButton = new QPushButton(tr("Practice"), pParent);
	pButton->setObjectName("button"+name+"Practice");
	pButton->setToolTip(tr("Displays the next exercise of this pattern: alone, in a groove, then in your songs. They are in My Scores, in the folder My Patterns"));
	connect(pButton, &QPushButton::clicked, pSongs, [pSongs, family, pWindow = QPointer<QWidget>(pParent->window())]()
	{
		const QString& error = pSongs->practice(family);
		if (!error.isEmpty())
		{
			QMessageBox::warning(pWindow, tr("Practice"), error);
		}
	});
	pLayout->addWidget(pButton);
	pLayout->addStretch(1);
	return pLayout;
}

void PatternsWidget::addTask(const Songs::Task& task)
{
	QWidget* pFrame = new CardFrame(task.bReview ? COLOR_GOOD : COLOR_WEAK, _pContent);
	pFrame->setObjectName("patternTask");
	QHBoxLayout* pLayout = new QHBoxLayout(pFrame);
	pLayout->setContentsMargins(11, 5, 8, 5);
	QVBoxLayout* pLayoutTexts = new QVBoxLayout();
	pLayoutTexts->setSpacing(1);
	pLayoutTexts->addWidget(createBold("labelTaskName", task.name, pFrame));
	pLayoutTexts->addWidget(createLabel("labelTaskReason", task.reason, false, pFrame));
	pLayout->addLayout(pLayoutTexts, 1);
	pLayout->addLayout(createButtons(_pSongs, task.family, "Pattern", pFrame));
	_pFlow->addBreak();
	_pLayoutContent->addWidget(pFrame);
}

void PatternsWidget::addPattern(const SongAnalysis::WeakPattern& pattern)
{
	QWidget* pFrame = new CardFrame(COLOR_WEAK, _pContent);
	pFrame->setObjectName("patternCard");
	QHBoxLayout* pLayout = new QHBoxLayout(pFrame);
	pLayout->setContentsMargins(9, 5, 8, 5);
	PatternView* pView = new PatternView(pFrame);
	pView->setPattern(pattern.pattern, pattern.note);
	pLayout->addWidget(pView);

	QVBoxLayout* pLayoutTexts = new QVBoxLayout();
	pLayoutTexts->setSpacing(2);
	pLayoutTexts->addWidget(createBold("labelPatternName", pattern.getName(), pFrame));
	pLayoutTexts->addWidget(new RateBar(pattern.rate, pattern.usualRate, pFrame));
	pLayoutTexts->addWidget(createLabel("labelPatternRate", QString("<b><span style=\"color:%1\">%2</span></b> &nbsp;%3").arg(COLOR_WEAK.name(), tr("%1 missed").arg(getPercentText(pattern.rate)),
		tr("other notes at this speed: %1").arg(getPercentText(pattern.usualRate))), true, pFrame));
	QString trend;
	if (pattern.trend==SongAnalysis::BETTER)
	{
		trend = QString(", <span style=\"color:%1\">\xE2\x96\xBC</span> ").arg(COLOR_GOOD.name())+tr("better, was %1").arg(getPercentText(pattern.previousRate));
	}
	else if (pattern.trend==SongAnalysis::WORSE)
	{
		trend = QString(", <span style=\"color:%1\">\xE2\x96\xB2</span> ").arg(COLOR_WEAK.name())+tr("worse, was %1").arg(getPercentText(pattern.previousRate));
	}
	QStringList songIds;
	for (const SongAnalysis::Place& place : pattern.places)
	{
		songIds << place.songId;
	}
	const QString songs = getSongLinks(songIds);
	QLabel* pLabelSongs = createLabel("labelPatternSongs", (pattern.songCount==1 ? tr("%1 times in 1 song").arg(pattern.count) : tr("%1 times in %2 songs").arg(pattern.count).arg(pattern.songCount))
		+(songs.isEmpty() ? QString() : ": "+songs)+(songs.isEmpty() || trend.isEmpty() ? trend : "<br>"+trend.mid(2).trimmed()), true, pFrame);
	connectSongs(pLabelSongs);
	pLayoutTexts->addWidget(pLabelSongs);
	QString cause = SongAnalysis::getCauseText(pattern.cause);
	cause = cause.left(1).toUpper()+cause.mid(1);
	const SongHistory::Practice* pPractice = _pSongs->findPractice(pattern.family);
	if (pPractice)
	{
		const PatternTraining::Progress& progress = _pSongs->getProgress(*pPractice);
		cause += tr(". %1: %2 of %3 exercises done").arg(PatternTraining::getStateText(progress.state)).arg(progress.doneCount).arg(progress.exerciseCount);
	}
	pLayoutTexts->addWidget(createLabel("labelPatternCause", cause, false, pFrame));
	pLayout->addLayout(pLayoutTexts, 1);
	pLayout->addLayout(createButtons(_pSongs, pattern.family, "Pattern", pFrame));
	_pFlow->addBreak();
	_pLayoutContent->addWidget(pFrame);
}

/**
 * The names of the songs tell where a pattern comes from: the first ones are the ones where it is missed the most.
 * @return Rich text, see connectSongs()
 */
QString PatternsWidget::getSongLinks(const QStringList& songIds) const
{
	const int MAX_NAMES = 3;
	QStringList names;
	QStringList links;
	for (const QString& id : songIds)
	{
		const SongHistory::Song* pSong = _pSongs->getHistory().getData().find(id);
		const QString name = pSong ? (pSong->title.isEmpty() ? pSong->getName() : pSong->title) : QString();
		if (!name.isEmpty() && !names.contains(name))
		{
			names << name;
			links << Songs::toLink(id, name, name);
		}
	}
	const bool bMore = links.size()>MAX_NAMES;
	links = links.mid(0, MAX_NAMES);
	return links.join(", ")+(bMore ? QString(QChar(0x2026)) : QString());
}

/**
 * What eProDrums can write for YARG: the user knows what it is before the window opens.
 */
void PatternsWidget::addYargExercise()
{
	QFrame* pFrame = new QFrame(_pContent);
	pFrame->setObjectName("frameYargExercise");
	pFrame->setFrameShape(QFrame::StyledPanel);
	QVBoxLayout* pLayout = new QVBoxLayout(pFrame);
	pLayout->addWidget(createBold("labelYargExerciseTitle", tr("Exercise for YARG"), pFrame));
	pLayout->addWidget(createLabel("labelYargExerciseText", tr("eProDrums can write an exercise that you play in YARG, to read these patterns on the highway. Drums and metronome only, no music. "
		"YARG shows it in its list of songs. It stays on this computer."), false, pFrame));
	const Songs::ExerciseProposal& idea = _pSongs->getExerciseIdea();
	QStringList lines;
	const auto count = [&idea](int kind)
	{
		return int(std::count_if(idea.recipe.parts.begin(), idea.recipe.parts.end(), [kind](const YargExercise::Part& part) {return part.kind==kind;}));
	};
	const int patternCount = count(YargExercise::Part::PATTERN);
	const int fillCount = count(YargExercise::Part::FILL);
	if (patternCount>0)
	{
		lines << (patternCount==1 ? tr("1 part written by eProDrums around a pattern that you miss") : tr("%1 parts written by eProDrums around the patterns that you miss").arg(patternCount));
		lines << tr("the real bars of your songs where you miss them the most");
	}
	if (fillCount>0)
	{
		lines << (fillCount==1 ? tr("1 short fill invented by eProDrums, with the pads that you mix up") : tr("%1 short fills invented by eProDrums, with the pads that you mix up").arg(fillCount));
	}
	if (!lines.isEmpty())
	{
		QString text = tr("What the exercise would have:").toHtmlEscaped()+"<ul style=\"margin-top:2px; margin-bottom:2px\">";
		for (const QString& line : lines)
		{
			text += "<li>"+line.toHtmlEscaped()+"</li>";
		}
		text += "</ul>"+tr("About %1 at %2 bpm. You choose each part in the next window, and you can add exercises of your list.")
			.arg(YargExercise::getLengthText(YargExercise::createLayout(idea.recipe).length)).arg(idea.recipe.tempo).toHtmlEscaped();
		pLayout->addWidget(createLabel("labelYargExerciseContent", text, true, pFrame));
	}
	QHBoxLayout* pLayoutButtons = new QHBoxLayout();
	QPushButton* pButton = new QPushButton(Icons::get(Icons::GAME), tr("Prepare the Exercise..."), pFrame);
	pButton->setObjectName("buttonYargExercise");
	pButton->setToolTip(tr("Nothing is written yet: you choose what you play, how, and with which sounds"));
	// Not in the click: the panel is written again while the window is open
	connect(pButton, &QPushButton::clicked, this, [this]() {QTimer::singleShot(0, this, [this]() {_pSongs->showExerciseWindow({}, false);});});
	pLayoutButtons->addWidget(pButton);
	const int exerciseCount = _pSongs->getExerciseCount();
	QPushButton* pButtonManager = new QPushButton(tr("My Exercises (%1)...").arg(exerciseCount), pFrame);
	pButtonManager->setObjectName("buttonYargManager");
	pButtonManager->setToolTip(tr("The exercises which are already written for YARG: your results, and the way to change or to remove them"));
	connect(pButtonManager, &QPushButton::clicked, this, [this]() {QTimer::singleShot(0, this, [this]() {_pSongs->showExerciseWindow({}, true);});});
	pLayoutButtons->addWidget(pButtonManager);
	pLayoutButtons->addStretch(1);
	pLayout->addLayout(pLayoutButtons);
	_pFlow->addBreak();
	_pLayoutContent->addWidget(pFrame);
}

void PatternsWidget::addPractice(const SongHistory::Practice& practice)
{
	const PatternTraining::Progress& progress = _pSongs->getProgress(practice);
	QWidget* pFrame = new CardFrame(progress.state==PatternTraining::ACQUIRED ? COLOR_GOOD : COLOR_WEAK, _pContent);
	pFrame->setObjectName("patternPractice");
	QHBoxLayout* pLayout = new QHBoxLayout(pFrame);
	pLayout->setContentsMargins(11, 5, 8, 5);
	QVBoxLayout* pLayoutTexts = new QVBoxLayout();
	pLayoutTexts->setSpacing(1);
	pLayoutTexts->addWidget(createBold("labelPracticeName", SongPattern::fromKey(practice.pattern).getName(practice.note), pFrame));
	QStringList texts(PatternTraining::getStateText(progress.state));
	texts << tr("%1 of %2 exercises done").arg(progress.doneCount).arg(progress.exerciseCount);
	if (progress.review.isValid())
	{
		texts << tr("next review: %1").arg(QLocale().toString(progress.review, QLocale::ShortFormat));
	}
	QString songs = progress.songs.noteCount>0 ? tr("In your songs since then: %1 missed, it was %2.").arg(getPercentText(progress.songs.rate), getPercentText(practice.rate))
		: tr("Not played in your songs since then.");
	pLayoutTexts->addWidget(createLabel("labelPracticeState", texts.join(", ")+".\n"+songs, false, pFrame));
	pLayout->addLayout(pLayoutTexts, 1);
	pLayout->addLayout(createButtons(_pSongs, practice.family, "Pattern", pFrame));
	_pFlow->addBreak();
	_pLayoutContent->addWidget(pFrame);
}

void PatternsWidget::updatePatterns()
{
	if (!isVisible())
	{
		return;
	}
	const SongAnalysis::Filter& filter = _pSongs->getFilter();
	_bUpdating = true;
	_pComboDays->setCurrentIndex(std::max(0, _pComboDays->findData(filter.days)));
	QStringList kits(tr("All drum kits"));
	kits << _pSongs->getHistory().getKits();
	if (!filter.kit.isEmpty() && !kits.contains(filter.kit))
	{
		kits << filter.kit;
	}
	_pComboKit->clear();
	_pComboKit->addItems(kits);
	_pComboKit->setCurrentIndex(filter.kit.isEmpty() ? 0 : std::max(0, _pComboKit->findText(filter.kit)));
	_bUpdating = false;

	if (_pContent)
	{
		_pContent->hide();
		_pContent->deleteLater(); // The button can be the one which was clicked
	}
	_pContent = new QWidget(this);
	_pFlow = new ColumnFlow(_pContent);
	_pContent->layout()->setContentsMargins(0, 0, 0, 0);
	_pLayoutContent = _pFlow->getLayout();
	QVBoxLayout* pLayout = static_cast<QVBoxLayout*>(layout());
	pLayout->insertWidget(pLayout->count()-1, _pContent);

	const SongAnalysis::Plays& plays = _pSongs->getPlays(_scope);
	QSet<QString> songs;
	int unreadCount = 0;
	for (const SongHistory::Play* pPlay : plays)
	{
		songs.insert(pPlay->songId);
		unreadCount += !pPlay->bRead;
	}
	_pLabelCount->setText(tr("%1 songs, %2 plays").arg(songs.size()).arg(plays.size()));

	if (_scope==Songs::SCOPE_ALL)
	{
		const std::vector<Songs::Task>& tasks = _pSongs->getToday();
		if (!tasks.empty())
		{
			addTitle(tr("Today"));
			for (const Songs::Task& task : tasks)
			{
				addTask(task);
			}
		}
	}
	std::vector<SongAnalysis::WeakPattern> patterns = _pSongs->findPatterns(_scope);
	patterns.resize(std::min(patterns.size(), size_t(MAX_PATTERNS)));
	addTitle(_scope==Songs::SCOPE_ALL ? tr("What you miss the most often") : tr("What you miss in these songs"));
	for (const SongAnalysis::WeakPattern& pattern : patterns)
	{
		addPattern(pattern);
	}
	if (patterns.empty())
	{
		addText("labelPatternEmpty", plays.empty() ? tr("No song yet: play one in YARG until its end.")
			: _scope==Songs::SCOPE_ALL ? tr("Nothing special: no pattern is missed more often than your other notes. A pattern must be in three songs at least, and the more you play, the more exact it is.")
			: tr("Nothing in common: no pattern of two of these songs is missed more often than your other notes."));
	}

	const std::vector<SongAnalysis::Confusion>& confusions = SongAnalysis::findConfusions(plays);
	if (!confusions.empty())
	{
		const size_t MAX_CONFUSIONS = 5;
		QStringList texts;
		for (size_t i=0; i<std::min(MAX_CONFUSIONS, confusions.size()); ++i)
		{
			const QString songs = getSongLinks(confusions[i].songIds);
			texts << tr("%1: %2 times in %3 songs").arg(confusions[i].getText()).arg(confusions[i].count).arg(confusions[i].songCount).toHtmlEscaped()+(songs.isEmpty() ? QString() : ": "+songs);
		}
		addTitle(tr("Pads that you mix up"));
		connectSongs(addText("labelConfusions", texts.join("<br>"), true));
	}

	// The other ones, not missed so often anymore
	bool bTitle = false;
	for (const SongHistory::Practice& practice : _pSongs->getHistory().getPractices())
	{
		if (_scope==Songs::SCOPE_ALL && std::none_of(patterns.begin(), patterns.end(), [&practice](const SongAnalysis::WeakPattern& pattern) {return pattern.family==practice.family;}))
		{
			if (!bTitle)
			{
				addTitle(tr("Your other patterns"));
				bTitle = true;
			}
			addPractice(practice);
		}
	}

	if (_scope==Songs::SCOPE_ALL)
	{
		addYargExercise();
	}

	QStringList legend;
	if (!patterns.empty())
	{
		legend << tr("Orange note: the one that you miss the most. Vertical line: your other notes at the same speed.");
	}
	if (unreadCount>0)
	{
		legend << (unreadCount==1 ? tr("1 play is not used: its song was not found on this computer, or YARG has not saved its replay.")
			: tr("%1 plays are not used: their song was not found on this computer, or YARG has not saved their replay.").arg(unreadCount));
	}
	if (!legend.isEmpty())
	{
		addText("labelPatternLegend", legend.join('\n'));
	}
	_pContent->show();
}

SongTab::SongTab(Songs* pSongs, SongWidget* pSongWidget, QWidget* pParent):QWidget(pParent),
	_pSongs(pSongs),
	_pSongWidget(pSongWidget),
	_pPreview(new SongPreview(pSongs, this)),
	_pPatterns(new PatternsWidget(pSongs, this))
{
	QVBoxLayout* pLayout = new QVBoxLayout(this);
	QHBoxLayout* pLayoutButtons = new QHBoxLayout();
	pLayoutButtons->setSpacing(0);
	QButtonGroup* pGroup = new QButtonGroup(this);
	const auto createButton = [&](const char* szName, const QString& text, const QString& toolTip)
	{
		QPushButton* pButton = new QPushButton(text, this);
		pButton->setObjectName(szName);
		pButton->setToolTip(toolTip);
		pButton->setCheckable(true);
		pGroup->addButton(pButton);
		pLayoutButtons->addWidget(pButton);
		return pButton;
	};
	_pButtonSong = createButton("buttonThisSong", tr("This song"), tr("Report of one song"));
	_pButtonAll = createButton("buttonAllSongs", tr("All my songs"), tr("What you miss the most often, in all the songs that you have played"));
	_pButtonSelected = createButton("buttonSelectedSongs", QString(), tr("What you miss in the songs which are selected in the list"));
	_pButtonSelected->hide();
	pLayoutButtons->addStretch(1);
	pLayout->addLayout(pLayoutButtons);
	_pSongWidget->setParent(this);
	_pSongWidget->layout()->setContentsMargins(0, 0, 0, 0);
	_pTags = new SongTagsView(this);
	_pTags->setObjectName("songTags");
	_pBanner = new CardFrame(COLOR_GOOD, this);
	_pBanner->setObjectName("bannerPlayer");
	QHBoxLayout* pLayoutBanner = new QHBoxLayout(_pBanner);
	pLayoutBanner->setContentsMargins(8, 5, 8, 5);
	_pLabelBannerPicture = new QLabel(_pBanner);
	pLayoutBanner->addWidget(_pLabelBannerPicture);
	_pLabelBanner = new QLabel(_pBanner);
	_pLabelBanner->setObjectName("labelSongPlayer");
	_pLabelBanner->setTextFormat(Qt::RichText);
	_pLabelBanner->setWordWrap(true);
	pLayoutBanner->addWidget(_pLabelBanner, 1);
	_pButtonBanner = new QPushButton(_pBanner);
	_pButtonBanner->setObjectName("buttonSongPlayer");
	pLayoutBanner->addWidget(_pButtonBanner);
	connect(_pButtonBanner, &QPushButton::clicked, this, [this]()
	{
		const qint64 owner = _pSongs->getPlayers().getOwner(_pSongWidget->getReport().result);
		if (owner==Players::GUEST)
		{
			emit _pSongs->signalPlayersRequested();
			return;
		}
		const QString& error = _pSongs->getPlayers().select(owner);
		if (!error.isEmpty())
		{
			QMessageBox::warning(this, tr("Players"), error);
		}
	});
	pLayout->addWidget(_pBanner);
	_pRanking = new CardFrame(COLOR_GOOD, this);
	_pRanking->setObjectName("rankingSong");
	_pLayoutRanking = new QGridLayout(_pRanking);
	_pLayoutRanking->setContentsMargins(8, 6, 8, 6);
	_pLayoutRanking->setHorizontalSpacing(8);
	_pLayoutRanking->setVerticalSpacing(3);
	_pLayoutRanking->setColumnStretch(2, 1);
	pLayout->addWidget(_pSongWidget, 1);
	pLayout->addWidget(_pRanking);
	pLayout->addWidget(_pPreview, 1);
	pLayout->addWidget(_pPatterns, 1);
	pLayout->addWidget(_pTags);
	connect(_pSongs, &Songs::signalChanged, this, [this]()
	{
		updateContains();
		if (!_pPreview->getSong().isEmpty() && _pSongs->findPlay(_pPreview->getSong()))
		{
			_pSongs->showReport(_pPreview->getSong()); // It was played meanwhile
			showReport();
		}
	});
	connect(_pSongWidget, &SongWidget::signalReport, this, &SongTab::updateContains);
	connect(&_pSongs->getPlayers(), &Players::signalChanged, this, &SongTab::updatePlayers);
	connect(_pButtonSong, &QPushButton::clicked, this, [this]() {showPage(PAGE_SONG);});
	connect(_pButtonAll, &QPushButton::clicked, this, [this]() {showPage(PAGE_ALL);});
	connect(_pButtonSelected, &QPushButton::clicked, this, [this]() {showPage(PAGE_SELECTED);});
	showPage(PAGE_SONG);
}

void SongTab::showPage(Page page)
{
	(page==PAGE_SONG ? _pButtonSong : page==PAGE_ALL ? _pButtonAll : _pButtonSelected)->setChecked(true);
	_pSongWidget->setVisible(page==PAGE_SONG && _pPreview->getSong().isEmpty());
	_pPreview->setVisible(page==PAGE_SONG && !_pPreview->getSong().isEmpty());
	_pPatterns->setVisible(page!=PAGE_SONG);
	if (page!=PAGE_SONG)
	{
		_pPatterns->setScope(page==PAGE_ALL ? Songs::SCOPE_ALL : Songs::SCOPE_SELECTED);
	}
	updateContains();
}

void SongTab::updateContains()
{
	const QString id = _pPreview->getSong().isEmpty() ? SongHistory::getSongId(_pSongWidget->getReport().result) : _pPreview->getSong();
	const SongHistory::Song* pSong = _pSongs->getHistory().getData().find(id);
	std::vector<int> shown;
	for (int i=0; pSong && i<SongTechniques::COUNT; ++i)
	{
		// Every song has something to read
		if (pSong->techniques.has(i) && (!SongTechniques::isRelative(i) || _pSongs->getLevels().match(*pSong, i, SongAnalysis::A_LOT)))
		{
			shown.push_back(i);
		}
	}
	_pTags->setTechniques(pSong ? pSong->techniques : SongTechniques(), shown);
	_pTags->setVisible(getPage()==PAGE_SONG && !shown.empty());
	updatePlayers();
}

/// Who has played this song, and the best result of each player. Nothing with only one player
void SongTab::updatePlayers()
{
	const Players& players = _pSongs->getPlayers();
	const SongResult& result = _pSongWidget->getReport().result;
	const bool bReport = getPage()==PAGE_SONG && _pPreview->getSong().isEmpty() && result.isValid() && !players.hasAllProfiles();
	const qint64 owner = bReport ? players.getOwner(result) : players.getCurrent();
	const bool bBanner = bReport && owner!=players.getCurrent();
	if (bBanner)
	{
		const QString name = players.getName(owner);
		_pLabelBannerPicture->setPixmap(players.getPixmap(owner, 28, devicePixelRatioF()));
		const QString profile = result.profileName.isEmpty() ? tr("a profile without a name") : result.profileName;
		const QString title = owner==Players::GUEST ? tr("Not counted: played with %1").arg(profile) : tr("Played by %1").arg(name);
		const QString detail = owner==Players::GUEST ? tr("This profile of YARG has no player")
			: players.isGuest() ? tr("Counted for %1, the guest is still the player").arg(name) : tr("Counted for %1, %2 is still the player").arg(name, players.getCurrentName());
		_pLabelBanner->setText("<b>"+title.toHtmlEscaped()+"</b><br>"+detail.toHtmlEscaped());
		_pButtonBanner->setText(owner==Players::GUEST ? tr("Players...") : tr("Switch to %1").arg(QString(name).replace("&", "&&")));
	}
	_pBanner->setVisible(bBanner);

	while (QLayoutItem* pItem = _pLayoutRanking->takeAt(0))
	{
		delete pItem->widget();
		delete pItem;
	}
	const Ranking::Comparison& comparison = bReport && players.isSeveral() && players.isRanking() ? Ranking::compareSong(_pSongs->getRankingInputs(), SongHistory::getSongId(result), result) : Ranking::Comparison();
	const bool bRanking = comparison.results.size()>1;
	if (bRanking)
	{
		QLabel* pTitle = new QLabel(tr("Ranking of this song, %1").arg(comparison.mode), _pRanking);
		pTitle->setObjectName("labelSongRanking");
		QFont font = pTitle->font();
		font.setBold(true);
		pTitle->setFont(font);
		_pLayoutRanking->addWidget(pTitle, 0, 0, 1, 5);
		int rank = 1;
		for (size_t i=0; i<comparison.results.size(); ++i)
		{
			const Ranking::Result& line = comparison.results[i];
			rank = i>0 && line.value==comparison.results[i-1].value ? rank : int(i)+1;
			const int row = int(i)+1;
			const auto add = [this, row](int column, const QString& text, bool bBold)
			{
				QLabel* pLabel = new QLabel(text, _pRanking);
				pLabel->setTextFormat(Qt::PlainText);
				QFont font = pLabel->font();
				font.setBold(bBold);
				pLabel->setFont(font);
				_pLayoutRanking->addWidget(pLabel, row, column, column>2 ? Qt::AlignRight|Qt::AlignVCenter : Qt::AlignLeft|Qt::AlignVCenter);
			};
			add(0, QString::number(rank), true);
			QLabel* pPicture = new QLabel(_pRanking);
			pPicture->setPixmap(players.getPixmap(line.player, 22, devicePixelRatioF()));
			_pLayoutRanking->addWidget(pPicture, row, 1);
			add(2, players.getName(line.player), line.player==owner);
			SongResult percent;
			percent.percent = line.value;
			add(3, percent.getPercentText(), true);
			add(4, line.date==QDate::currentDate() ? tr("today") : QLocale().toString(line.date, line.date.year()==QDate::currentDate().year() ? "d MMM" : "d MMM yyyy"), false);
		}
	}
	_pRanking->setVisible(bRanking);
}

void SongTab::showReport()
{
	_pPreview->setSong(QString());
	showPage(getPage());
}

SongTab::Page SongTab::getPage() const {return _pButtonAll->isChecked() ? PAGE_ALL : _pButtonSelected->isChecked() ? PAGE_SELECTED : PAGE_SONG;}

void SongTab::onSelectionChanged()
{
	const QStringList& selection = _pSongs->getSelection();
	const bool bSeveral = selection.size()>1;
	_pButtonSelected->setVisible(bSeveral);
	_pButtonSelected->setText(tr("%1 selected songs").arg(selection.size()));
	if (bSeveral)
	{
		showPage(PAGE_SELECTED);
	}
	else if (selection.size()==1)
	{
		_pPreview->setSong(_pSongs->showReport(selection[0]) ? QString() : selection[0]);
		showPage(PAGE_SONG);
	}
	else if (getPage()==PAGE_SELECTED)
	{
		showPage(PAGE_ALL);
	}
}
