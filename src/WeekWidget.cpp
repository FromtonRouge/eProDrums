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
#include "WeekWidget.h"
#include "Songs.h"
#include "RankingWidget.h"
#include "ChartView.h"
#include "ColumnFlow.h"
#include "ExerciseStatsWidget.h"
#include "Icons.h"
#include "WrapLayout.h"

#include <QtCore/QLocale>
#include <QtGui/QPainter>
#include <QtWidgets/QButtonGroup>
#include <QtWidgets/QComboBox>
#include <QtWidgets/QGridLayout>
#include <QtWidgets/QLabel>
#include <QtWidgets/QMenu>
#include <QtWidgets/QPushButton>
#include <QtWidgets/QToolButton>

#include <cmath>

#include <algorithm>

namespace
{
	const int MAX_LINES = 8;	// In each list
	const QColor COLOR_WORSE(255, 165, 60);
	const QColor COLOR_BETTER(85, 205, 120);

	/// Not a style sheet: the texts inside would keep their color when the theme changes
	class CardFrame : public QWidget
	{
	public:
		explicit CardFrame(QWidget* pParent):QWidget(pParent) {}

	protected:
		void paintEvent(QPaintEvent*) override
		{
			QPainter painter(this);
			painter.setRenderHint(QPainter::Antialiasing);
			painter.setPen(Qt::NoPen);
			painter.setBrush(palette().alternateBase());
			painter.drawRoundedRect(rect(), 5, 5);
		}
	};

	QLabel* createTitle(const QString& text, const char* pName, QWidget* pParent)
	{
		QLabel* pLabel = new QLabel(text, pParent);
		pLabel->setObjectName(pName);
		QFont font = pLabel->font();
		font.setBold(true);
		pLabel->setFont(font);
		return pLabel;
	}

	QLabel* createText(const char* pName, QWidget* pParent)
	{
		QLabel* pLabel = new QLabel(pParent);
		pLabel->setObjectName(pName);
		pLabel->setWordWrap(true);
		return pLabel;
	}

	/// A title and its lines, in rich text
	QString getList(const QString& title, const QStringList& lines, const QColor& color=QColor())
	{
		if (lines.isEmpty())
		{
			return QString();
		}
		QStringList shown;
		for (const QString& line : lines.mid(0, MAX_LINES))
		{
			shown << line;
		}
		if (lines.size()>MAX_LINES)
		{
			shown << QCoreApplication::translate("WeekWidget", "and %1 more").arg(lines.size()-MAX_LINES);
		}
		const QString style = color.isValid() ? QString(" style=\"color:%1\"").arg(color.name()) : QString();
		return QString("<p><b%1>%2</b><br>%3</p>").arg(style, title.toHtmlEscaped(), shown.join("<br>"));
	}
}

WeekWidget::WeekWidget(const Players& players, QWidget* pParent):QWidget(pParent)
{
	QVBoxLayout* pLayout = new QVBoxLayout(this);
	WrapLayout* pTop = new WrapLayout; // Only one line if the tab is wide
	pLayout->addLayout(pTop);

	// The user or all the players
	_pModes = new QWidget(this);
	QHBoxLayout* pLayoutModes = new QHBoxLayout(_pModes);
	pLayoutModes->setContentsMargins(0, 0, 0, 0);
	pLayoutModes->setSpacing(4);
	QButtonGroup* pModes = new QButtonGroup(this);
	QPushButton* pButtonOwn = new QPushButton(tr("My Progress"), _pModes);
	pButtonOwn->setObjectName("buttonMyProgress");
	_pButtonRanking = new QPushButton(tr("Ranking"), _pModes);
	_pButtonRanking->setObjectName("buttonRanking");
	_pButtonRanking->setToolTip(tr("Between the players of this drum kit"));
	for (QPushButton* pButton : {pButtonOwn, _pButtonRanking})
	{
		pButton->setCheckable(true);
		pModes->addButton(pButton);
		pLayoutModes->addWidget(pButton);
	}
	pButtonOwn->setChecked(true);
	_pModes->hide();
	pTop->addWidget(_pModes);
	connect(pModes, &QButtonGroup::buttonToggled, this, [this](QAbstractButton* pButton, bool bChecked)
	{
		if (pButton==_pButtonRanking)
		{
			_pBody->setVisible(!bChecked);
			_pRanking->setVisible(bChecked);
			request(_report.period, _report.ago);
		}
	});

	// The period
	_pPeriods = new QButtonGroup(this);
	QHBoxLayout* pLayoutPeriods = new QHBoxLayout();
	pLayoutPeriods->setSpacing(4);
	const QStringList periodNames = {tr("Week"), tr("Month"), tr("Year"), tr("All")};
	const QStringList periodToolTips = {tr("The last seven days"), tr("The last 30 days"), tr("The last 12 months"), tr("Everything that you have played")};
	for (int period=0; period<WeekReport::PERIOD_COUNT; ++period)
	{
		QPushButton* pButton = new QPushButton(periodNames[period], this);
		pButton->setObjectName("buttonPeriod"+QString(WeekReport::getPeriodKey(WeekReport::Period(period))).replace(0, 1, WeekReport::getPeriodKey(WeekReport::Period(period)).left(1).toUpper()));
		pButton->setToolTip(periodToolTips[period]);
		pButton->setCheckable(true);
		_pPeriods->addButton(pButton, period);
		pLayoutPeriods->addWidget(pButton);
	}
	pTop->addItem(pLayoutPeriods);
	connect(_pPeriods, &QButtonGroup::idClicked, this, [this](int period) {request(period, 0);});

	_pButtonPrevious = new QToolButton(this);
	_pButtonPrevious->setObjectName("buttonWeekPrevious");
	_pButtonPrevious->setIcon(Icons::get(Icons::PREVIOUS));
	_pButtonPrevious->setToolTip(tr("The same time before"));
	_pButtonPrevious->setAutoRaise(true);
	connect(_pButtonPrevious, &QToolButton::clicked, this, [this]() {request(_report.period, _report.ago+1);});
	_pButtonNext = new QToolButton(this);
	_pButtonNext->setObjectName("buttonWeekNext");
	_pButtonNext->setIcon(Icons::get(Icons::NEXT));
	_pButtonNext->setToolTip(tr("The same time after"));
	_pButtonNext->setAutoRaise(true);
	connect(_pButtonNext, &QToolButton::clicked, this, [this]() {request(_report.period, _report.ago-1);});
	_pLabelPeriod = new QLabel(this);
	_pLabelPeriod->setObjectName("labelWeekPeriod");
	_pLabelPeriod->setAlignment(Qt::AlignCenter);
	_pLabelPeriod->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
	QFont bold = _pLabelPeriod->font();
	bold.setBold(true);
	_pLabelPeriod->setFont(bold);
	QHBoxLayout* pLayoutPeriod = new QHBoxLayout();
	pLayoutPeriod->addWidget(_pButtonPrevious);
	pLayoutPeriod->addWidget(_pLabelPeriod, 1);
	pLayoutPeriod->addWidget(_pButtonNext);
	pTop->addItem(pLayoutPeriod);

	_pComboKit = new QComboBox(this);
	_pComboKit->setObjectName("comboBoxWeekKit");
	_pComboKit->setToolTip(tr("Only what was played with this drum kit. The songs played while eProDrums was closed have no drum kit"));
	connect(_pComboKit, &QComboBox::activated, this, [this]() {request(_report.period, _report.ago);});
	_pBody = new QWidget(this);
	ColumnFlow* pFlow = new ColumnFlow(_pBody);
	_pBody->layout()->setContentsMargins(0, 0, 0, 0);
	QVBoxLayout* pBody = pFlow->getLayout();
	pLayout->addWidget(_pBody);
	_pRanking = new RankingWidget(players, this);
	connect(_pRanking, &RankingWidget::signalSongClicked, this, &WeekWidget::signalSongClicked);
	connect(_pRanking, &RankingWidget::signalExerciseClicked, this, [this](const QString& key) {emit signalExerciseClicked(QStringList(key));});
	_pRanking->hide();
	pLayout->addWidget(_pRanking);
	pBody->addWidget(_pComboKit);

	_pCards = new QWidget(this);
	QGridLayout* pLayoutCards = new QGridLayout(_pCards);
	pLayoutCards->setContentsMargins(0, 0, 0, 0);
	const QStringList names = {tr("Songs played"), tr("Exercises"), tr("Days played"), tr("Records beaten")};
	const QStringList toolTips = {tr("Songs played until their end in YARG with the drums, without the songs made by eProDrums"), tr("Time spent playing the exercises"),
		tr("Days with a song or an exercise"), tr("Songs already played before, with a better percentage than ever with the same instrument and the same difficulty")};
	const QStringList objectNames = {"labelWeekSongs", "labelWeekExercises", "labelWeekDays", "labelWeekRecords"};
	for (int i=0; i<CARD_COUNT; ++i)
	{
		QWidget* pFrame = new CardFrame(_pCards);
		pFrame->setToolTip(toolTips[i]);
		QVBoxLayout* pLayoutCard = new QVBoxLayout(pFrame);
		pLayoutCard->setContentsMargins(8, 5, 8, 5);
		pLayoutCard->setSpacing(1);
		pLayoutCard->addWidget(new QLabel(names[i], pFrame));
		QLabel* pValue = new QLabel(pFrame);
		pValue->setObjectName(objectNames[i]);
		QFont font = pValue->font();
		font.setPointSizeF(font.pointSizeF()*1.25);
		font.setBold(true);
		pValue->setFont(font);
		pLayoutCard->addWidget(pValue);
		QLabel* pDetail = new QLabel(pFrame);
		pDetail->setObjectName(objectNames[i]+"Detail");
		pDetail->setWordWrap(true);
		pLayoutCard->addWidget(pDetail);
		_values.push_back(pValue);
		_details.push_back(pDetail);
		pLayoutCards->addWidget(pFrame, i/2, i%2);
	}
	pBody->addWidget(_pCards);

	_pLabelMessage = new QLabel(this);
	_pLabelMessage->setObjectName("labelWeekMessage");
	_pLabelMessage->setWordWrap(true);
	pBody->addWidget(_pLabelMessage);

	// What the user wants to reach
	_pLabelObjectives = createTitle(tr("Your objectives"), "labelWeekObjectives", this);
	pFlow->addBreak();
	pBody->addWidget(_pLabelObjectives);
	_pObjectives = new PadBarsView(this);
	_pObjectives->setObjectName("barsWeekObjectives");
	pBody->addWidget(_pObjectives);
	_pLabelObjectivesHelp = createText("labelWeekObjectivesHelp", this);
	_pLabelObjectivesHelp->setText(tr("None yet. To set one: right-click on a song in the tab Songs, or on a folder in the list of the exercises."));
	pBody->addWidget(_pLabelObjectivesHelp);
	connect(_pObjectives, &PadBarsView::signalClicked, this, [this](int row)
	{
		const Objective::Item item = _objectives[size_t(row)].item;
		if (item.kind==Objective::SONG)
		{
			emit signalSongClicked(item.songId);
		}
		else
		{
			emit signalExerciseClicked(item.exercises);
		}
	});
	connect(_pObjectives, &PadBarsView::signalMenuRequested, this, [this](int row, const QPoint& position)
	{
		QMenu menu;
		menu.addAction(Icons::get(Icons::REMOVE), tr("Remove This Objective"), this, [this, row]() {removeObjective(row);});
		menu.exec(position);
	});

	// The charts
	_pChartTime = new ChartView(this);
	_pChartTime->setObjectName("chartWeekTime");
	pFlow->addBreak();
	pBody->addWidget(_pChartTime);
	_pResults = new QWidget(this);
	QHBoxLayout* pLayoutResults = new QHBoxLayout(_pResults);
	pLayoutResults->setContentsMargins(0, 0, 0, 0);
	pLayoutResults->setSpacing(12);
	_pChartResult = new ChartView(_pResults);
	_pChartResult->setObjectName("chartWeekResult");
	_pChartDifficulty = new ChartView(_pResults);
	_pChartDifficulty->setObjectName("chartWeekDifficulty");
	pLayoutResults->addWidget(_pChartResult, 1);
	pLayoutResults->addWidget(_pChartDifficulty, 1);
	_pResults->setToolTip(tr("Read them together: the same result with harder songs is a progress"));
	pFlow->addBreak();
	pBody->addWidget(_pResults);
	_pChartPatterns = new ChartView(this);
	_pChartPatterns->setObjectName("chartWeekPatterns");
	pFlow->addBreak();
	pBody->addWidget(_pChartPatterns);

	// How fast each technique is played
	_pLabelSpeeds = createTitle(tr("Fastest tempo of each technique"), "labelWeekSpeeds", this);
	pFlow->addBreak();
	pBody->addWidget(_pLabelSpeeds);
	_pLabelSpeedsHelp = createText("labelWeekSpeedsHelp", this);
	pBody->addWidget(_pLabelSpeedsHelp);
	_pSpeeds = new PadBarsView(this);
	_pSpeeds->setObjectName("barsWeekSpeeds");
	pBody->addWidget(_pSpeeds);
	_pChartSpeeds = new ChartView(this);
	_pChartSpeeds->setObjectName("chartWeekSpeeds");
	pFlow->addBreak();
	pBody->addWidget(_pChartSpeeds);
	_pLabelSpeedSongs = createText("labelWeekSpeedSongs", this);
	_pLabelSpeedSongs->setTextFormat(Qt::RichText);
	connectSongs(_pLabelSpeedSongs);
	pFlow->addBreak();
	pBody->addWidget(_pLabelSpeedSongs);

	_pLabelLists = new QLabel(this);
	_pLabelLists->setObjectName("labelWeekLists");
	_pLabelLists->setWordWrap(true);
	_pLabelLists->setTextFormat(Qt::RichText);
	connectSongs(_pLabelLists);
	pFlow->addBreak();
	pBody->addWidget(_pLabelLists);
	pLayout->addStretch(1);
	setReport(WeekReport(), QStringList(), false);
	setObjectives(std::vector<Objective::State>());
	setSpeeds(TechniqueSpeed::Report());
}

/// The names of the songs of a label are links
void WeekWidget::connectSongs(QLabel* pLabel)
{
	Songs::connectLinks(pLabel, [this](const QString& songId) {emit signalSongClicked(songId);}, [this](const QString& key) {emit signalExerciseClicked(QStringList(key));},
		[this](const QString& family) {emit signalPatternClicked(family);});
}

void WeekWidget::setObjectives(const std::vector<Objective::State>& objectives)
{
	_objectives = objectives;
	std::vector<PadBarsView::Row> rows;
	for (const Objective::State& state : objectives)
	{
		PadBarsView::Row row{state.item.name, state.percent, state.detail, state.tip};
		row.value = state.value;
		row.target = state.item.kind==Objective::SONG ? state.target : -1;
		row.bDone = state.bReached;
		row.bLink = true;
		rows.push_back(row);
	}
	_pObjectives->setRows(rows);
	_pObjectives->setVisible(!rows.empty());
	_pLabelObjectivesHelp->setVisible(rows.empty());
}

void WeekWidget::removeObjective(int row)
{
	if (row>=0 && row<int(_objectives.size()))
	{
		emit signalObjectiveRemoved(_objectives[size_t(row)].item.id);
	}
}

void WeekWidget::setSpeeds(const TechniqueSpeed::Report& speeds)
{
	_speeds = speeds;
	const bool bKnown = !speeds.isEmpty();
	_pLabelSpeeds->setVisible(bKnown);
	_pLabelSpeedsHelp->setVisible(bKnown);
	_pLabelSpeedsHelp->setText(tr("The tempo at which its notes would be sixteenth notes, with %1 % of right notes or more. Songs and exercises played from %2 to %3.")
		.arg(int(TechniqueSpeed::MIN_PERCENT)).arg(QLocale().toString(speeds.first, QLocale::ShortFormat), QLocale().toString(speeds.last, QLocale::ShortFormat)));

	// One scale for the four bars
	int highest = 1;
	for (const TechniqueSpeed::Level& level : speeds.levels)
	{
		highest = std::max({highest, level.comfort, level.limit});
	}
	std::vector<PadBarsView::Row> rows;
	QString songs;
	for (const TechniqueSpeed::Level& level : speeds.levels)
	{
		const QString name = TechniqueSpeed::getName(level.technique);
		PadBarsView::Row row{name, 0, QString(), name+"\n"+level.getText()};
		if (level.isKnown())
		{
			row.percent = 100*level.comfort/highest;
			row.value = tr("%1 bpm").arg(level.comfort);
			QStringList details;
			if (level.before>0 && level.before!=level.comfort)
			{
				details << tr("%1 before").arg(level.before);
				row.tip += "\n"+tr("In the same time before: %1 bpm.").arg(level.before);
			}
			if (level.limit>0)
			{
				details << tr("%1 % at %2").arg(level.limitPercent).arg(level.limit);
				row.target = 100*level.limit/highest;
				row.tip += "\n"+tr("The mark on the bar is this faster speed.");
			}
			row.detail = details.join(", ");
		}
		else
		{
			row.value = tr("-");
			row.detail = level.getText();
		}
		rows.push_back(row);
		QStringList names;
		for (const TechniqueSpeed::SongLine& song : level.songs)
		{
			names << Songs::toLink(song.songId, song.name, (song.bPlayed ? tr("%1 (%2 bpm, already played)") : tr("%1 (%2 bpm)")).arg(song.name).arg(song.speed));
		}
		if (!names.isEmpty())
		{
			songs += QString("<p>%1<br>&nbsp;&nbsp;&nbsp;%2</p>").arg(name.toHtmlEscaped(), names.join("<br>&nbsp;&nbsp;&nbsp;")); // One group of lines for each technique
		}
	}
	_pSpeeds->setRows(bKnown ? rows : std::vector<PadBarsView::Row>());
	_pSpeeds->setVisible(bKnown);
	_pLabelSpeedSongs->setText(QString("<p><b>%1</b></p>").arg(tr("Songs a little faster, to try").toHtmlEscaped())+songs);
	_pLabelSpeedSongs->setVisible(bKnown && !songs.isEmpty());

	// Over the time: only the techniques known in two periods
	ChartView::Chart chart;
	chart.kind = ChartView::LINES;
	chart.title = tr("Fastest tempo with right notes");
	chart.unit = tr(" bpm");
	chart.bFromZero = false;
	for (const WeekReport::Bucket& bucket : _report.curveBuckets)
	{
		chart.labels << bucket.label;
		chart.tips << QString();
	}
	for (const TechniqueSpeed::Curve& curve : speeds.curves)
	{
		ChartView::Series series;
		series.name = TechniqueSpeed::getName(curve.technique);
		series.color = curve.technique; // The same color when another technique is missing
		for (size_t i=0; i<curve.speeds.size() && i<size_t(chart.tips.size()); ++i)
		{
			const double speed = curve.speeds[i];
			series.values.push_back(speed>0 ? speed : ChartView::none());
			if (speed>0)
			{
				series.endLabel = tr("%1 bpm").arg(qRound(speed));
				QString& rTip = chart.tips[int(i)];
				rTip += (rTip.isEmpty() ? QString(_report.curveBuckets[i].label).replace('\n', ' ') : QString())+"\n"+tr("%1: %2 bpm").arg(series.name).arg(qRound(speed));
			}
		}
		chart.series.push_back(series);
	}
	const bool bChart = bKnown && !chart.series.empty() && !chart.labels.isEmpty();
	_pChartSpeeds->setChart(bChart ? chart : ChartView::Chart());
	_pChartSpeeds->setVisible(bChart);
}

void WeekWidget::setRankingVisible(bool bVisible)
{
	_pModes->setVisible(bVisible);
	if (!bVisible)
	{
		findChild<QPushButton*>("buttonMyProgress")->setChecked(true);
	}
}

void WeekWidget::showRanking(bool state) {(state ? _pButtonRanking : findChild<QPushButton*>("buttonMyProgress"))->setChecked(true);}
bool WeekWidget::isRankingShown() const {return _pButtonRanking->isChecked();}

void WeekWidget::request(int period, int ago)
{
	emit signalRequested(period, std::max(0, ago), _pComboKit->currentData().toString());
}

/**
 * Time played, result and difficulty of the songs, weak patterns: one point for each day, month or year of the report.
 */
void WeekWidget::updateCharts(bool bSongs)
{
	const std::vector<WeekReport::Bucket>& buckets = _report.buckets;
	int longest = 0; // In days: what a column is
	for (const WeekReport::Bucket& bucket : buckets)
	{
		longest = std::max(longest, int(bucket.first.daysTo(bucket.last))+1);
	}
	const bool bDays = longest<=1;
	const bool bYears = longest>31;
	const auto getDate = [bDays, bYears](const WeekReport::Bucket& bucket)
	{
		return bDays ? QLocale().toString(bucket.first, QLocale::ShortFormat) : bYears ? QString::number(bucket.first.year()) : QLocale().toString(bucket.first, "MMMM yyyy");
	};
	const auto getNumber = [](double value) {return QLocale().toString(value, 'f', 1);};

	// Time: minutes for the days, hours for the months and the years
	ChartView::Chart time;
	time.title = bDays ? tr("Minutes played each day") : bYears ? tr("Hours played each year") : tr("Hours played each month");
	time.unit = bDays ? tr(" min") : tr(" h");
	time.separator = _report.firstBucket;
	time.series.resize(2);
	time.series[0].name = tr("Songs in YARG");
	time.series[1].name = tr("Exercises");
	ChartView::Chart result;
	result.kind = ChartView::LINES;
	result.title = tr("Average result");
	result.unit = tr(" %");
	result.bFromZero = false;
	result.separator = _report.firstBucket;
	result.series.resize(1);
	ChartView::Chart difficulty = result;
	difficulty.title = tr("Difficulty, from 0 to 6");
	difficulty.unit.clear();
	int resultCount = 0;
	int difficultyCount = 0;
	for (const WeekReport::Bucket& bucket : buckets)
	{
		const double divisor = bDays ? 60 : 3600;
		const QString date = getDate(bucket);
		time.labels << bucket.label;
		time.series[0].values.push_back(bucket.songSeconds/divisor);
		time.series[1].values.push_back(bucket.exerciseSeconds/divisor);
		time.tips << (bucket.songSeconds+bucket.exerciseSeconds>0 ? tr("%1\nSongs in YARG: %2\nExercises: %3").arg(date, WeekReport::getDurationText(bucket.songSeconds), WeekReport::getDurationText(bucket.exerciseSeconds))
			: QString());
		result.labels << bucket.label;
		result.series[0].values.push_back(bucket.percent>=0 ? bucket.percent : ChartView::none());
		result.tips << (bucket.percent>=0 ? tr("%1\n%2 % on average, songs: %3").arg(date, getNumber(std::floor(10*bucket.percent+0.001)/10)).arg(bucket.playCount) : QString());
		difficulty.labels << bucket.label;
		difficulty.series[0].values.push_back(bucket.difficulty>=0 ? bucket.difficulty : ChartView::none());
		difficulty.tips << (bucket.difficulty>=0 ? tr("%1\nDifficulty: %2 on average, songs: %3").arg(date, getNumber(bucket.difficulty)).arg(bucket.playCount) : QString());
		if (bucket.percent>=0)
		{
			++resultCount;
			result.series[0].endLabel = tr("%1 %").arg(getNumber(std::floor(10*bucket.percent+0.001)/10));
		}
		if (bucket.difficulty>=0)
		{
			++difficultyCount;
			difficulty.series[0].endLabel = getNumber(bucket.difficulty);
		}
	}
	_pChartTime->setChart(time);
	_pChartTime->setVisible(!time.isEmpty());

	// One point alone says nothing
	const bool bResults = bSongs && resultCount>=2;
	_pChartResult->setChart(bResults ? result : ChartView::Chart());
	_pChartDifficulty->setChart(bResults && difficultyCount>=2 ? difficulty : ChartView::Chart());
	_pChartDifficulty->setVisible(bResults && difficultyCount>=2);
	_pResults->setVisible(bResults);

	// The patterns which are missed the most often
	ChartView::Chart patterns;
	patterns.kind = ChartView::LINES;
	patterns.title = tr("Missed notes of your weak patterns");
	patterns.unit = tr(" %");
	for (const WeekReport::Bucket& bucket : _report.curveBuckets)
	{
		patterns.labels << bucket.label;
		patterns.tips << QString();
	}
	for (const WeekReport::Curve& curve : _report.curves)
	{
		ChartView::Series series;
		series.name = curve.name;
		for (size_t i=0; i<curve.rates.size() && i<size_t(patterns.tips.size()); ++i)
		{
			const double rate = curve.rates[i];
			series.values.push_back(rate>=0 ? 100*rate : ChartView::none());
			if (rate>=0)
			{
				series.endLabel = tr("%1 %").arg(qRound(100*rate));
				QString& rTip = patterns.tips[int(i)];
				rTip += (rTip.isEmpty() ? QString(_report.curveBuckets[i].label).replace('\n', ' ') : QString())+"\n"+tr("%1: %2 %").arg(curve.name).arg(qRound(100*rate));
			}
		}
		patterns.series.push_back(series);
	}
	_pChartPatterns->setChart(patterns);
	_pChartPatterns->setVisible(bSongs && !patterns.series.empty());
}

void WeekWidget::setReport(const WeekReport& report, const QStringList& kits, bool bSongs)
{
	_report = report;
	_pLabelPeriod->setText(report.getPeriodTitle());
	_pButtonNext->setEnabled(report.ago>0);
	_pButtonPrevious->setEnabled(report.first.isValid() && report.period!=WeekReport::ALL);
	if (QAbstractButton* pButton = _pPeriods->button(report.period))
	{
		pButton->setChecked(true);
	}

	_pComboKit->clear();
	_pComboKit->addItem(tr("All the drum kits"), QString());
	for (const QString& kit : kits)
	{
		_pComboKit->addItem(kit, kit);
	}
	_pComboKit->setCurrentIndex(std::max(0, _pComboKit->findData(report.kit)));
	_pComboKit->setVisible(kits.size()>1 || !report.kit.isEmpty());

	const WeekReport::Totals& week = report.week;
	const WeekReport::Totals& previous = report.previous;
	const QString unknown = QString::fromUtf8("\xE2\x80\x93"); // The songs are not read yet
	_values[CARD_SONGS]->setText(bSongs ? QString::number(week.playCount) : unknown);
	const QString before = report.getBeforeTitle(); // Empty: there is nothing before
	const auto getDetail = [&before](const QString& text, const QString& previous)
	{
		return before.isEmpty() ? text : text.isEmpty() ? tr("%1: %2").arg(before, previous) : tr("%1. %2: %3").arg(text, before, previous);
	};
	_details[CARD_SONGS]->setText(bSongs ? getDetail(tr("%1 different ones").arg(week.songCount), QString::number(previous.playCount)) : QString());
	_values[CARD_EXERCISES]->setText(WeekReport::getDurationText(week.exerciseSeconds));
	_details[CARD_EXERCISES]->setText(getDetail(tr("%1 attempts").arg(week.attemptCount), WeekReport::getDurationText(previous.exerciseSeconds)));
	_values[CARD_DAYS]->setText(tr("%1 of %2").arg(week.dayCount).arg(std::max(1, report.dayCount)));
	_details[CARD_DAYS]->setText(getDetail(QString(), QString::number(previous.dayCount)));
	_values[CARD_RECORDS]->setText(bSongs ? QString::number(report.records.size()) : unknown);
	_details[CARD_RECORDS]->setText(bSongs ? tr("First full combos: %1").arg(report.fullCombos.size()) : QString());

	_pLabelMessage->setText(!bSongs ? tr("Reading the songs played in YARG...") : report.isEmpty() ? report.getEmptyText() : QString());
	_pLabelMessage->setVisible(!_pLabelMessage->text().isEmpty());
	updateCharts(bSongs);

	const auto getSongs = [](const std::vector<WeekReport::SongLine>& lines)
	{
		QStringList texts;
		for (const WeekReport::SongLine& line : lines)
		{
			texts << Songs::toLink(line.songId, line.name, WeekReport::getRecordText(line));
		}
		return texts;
	};
	const auto getPatterns = [](const std::vector<WeekReport::PatternLine>& lines)
	{
		QStringList texts;
		for (const WeekReport::PatternLine& line : lines)
		{
			texts << Songs::toPatternLink(line.family, line.name, WeekReport::getPatternText(line));
		}
		return texts;
	};
	QStringList fullCombos;
	for (const WeekReport::SongLine& line : report.fullCombos)
	{
		fullCombos << Songs::toLink(line.songId, line.name, line.name);
	}
	QStringList goals;
	for (int i=0; i<int(report.goals.size()); ++i)
	{
		goals << Songs::toExerciseLink(report.goalKeys[i], report.goals[i]);
	}
	const QString lists = getList(tr("Records beaten"), getSongs(report.records), COLOR_BETTER)+getList(tr("First full combos"), fullCombos, COLOR_BETTER)+getList(tr("New songs"), getSongs(report.newSongs))
		+getList(tr("Exercises: goal reached for the first time"), goals, COLOR_BETTER)+getList(tr("Patterns which are better"), getPatterns(report.better), COLOR_BETTER)
		+getList(tr("Patterns which are worse"), getPatterns(report.worse), COLOR_WORSE);
	_pLabelLists->setText(lists);
	_pLabelLists->setVisible(!lists.isEmpty());
}
