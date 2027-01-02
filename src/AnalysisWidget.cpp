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
#include "AnalysisWidget.h"

#include "BorderFrame.h"
#include "ChartView.h"
#include "ColumnFlow.h"
#include "HitSearchWidget.h"
#include "Songs.h"
#include "Icons.h"
#include "WrapLayout.h"

#include <QtCore/QLocale>
#include <QtWidgets/QComboBox>
#include <QtWidgets/QFrame>
#include <QtWidgets/QGridLayout>
#include <QtWidgets/QHBoxLayout>
#include <QtWidgets/QLabel>
#include <QtWidgets/QPushButton>
#include <QtWidgets/QVBoxLayout>

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <functional>

namespace
{
	const char* const SETTING_COLOR("#c9a227");	// Same color as the marks of the analyses in the graph
	const char* const MODULE_COLOR("#808080");
	const char* const COMPUTER_COLOR("#d9534f");
	const char* const PLAYING_COLOR("#5b9bd5");
	const char* const DONE_COLOR("#3fa45b");
	const int MAX_REFERENCES(6);
	const int MAX_SOURCES(2);
	const int MAX_PAD_CHARTS(4);

	const QChar ARROW(0x2192);
	const QChar CHECK(0x2713);

	QLabel* createLabel(const QString& text, QWidget* pParent)
	{
		QLabel* pLabel = new QLabel(text, pParent);
		pLabel->setWordWrap(true);
		pLabel->setTextFormat(Qt::RichText);
		pLabel->setTextInteractionFlags(Qt::TextSelectableByMouse);
		return pLabel;
	}

	int getPercent(int right, int count)
	{
		return count>0 ? (200*right+count)/(2*count) : 0;
	}

	/// As in the tab Song: one decimal, never rounded up
	QString getSongPercent(int right, int count)
	{
		const double percent = count>0 ? 100.0*right/count : 0;
		return AnalysisWidget::tr("%1 %").arg(QLocale().toString(std::floor(10*percent+0.001)/10, 'f', percent>=100 ? 0 : 1));
	}

	/// "1 song, 2 exercises"
	QString getCountText(int songs, int exercises)
	{
		QStringList parts;
		if (songs>0)
		{
			parts << (songs==1 ? AnalysisWidget::tr("1 song") : AnalysisWidget::tr("%1 songs").arg(songs));
		}
		if (exercises>0)
		{
			parts << (exercises==1 ? AnalysisWidget::tr("1 exercise") : AnalysisWidget::tr("%1 exercises").arg(exercises));
		}
		return parts.join(", ");
	}

	/// "+3 notes", "-1 note"
	QString getNotesText(int difference)
	{
		const QString sign = difference>0 ? "+" : "";
		return std::abs(difference)==1 ? sign+AnalysisWidget::tr("%1 note").arg(difference) : sign+AnalysisWidget::tr("%1 notes").arg(difference);
	}
}

QString SessionAnalysis::getName() const
{
	return number>0 ? AnalysisWidget::tr("Analysis %1").arg(number) : AnalysisWidget::tr("Whole session");
}

std::vector<const SessionAdvisor::Suggestion*> SessionAnalysis::getWaiting() const
{
	std::vector<const SessionAdvisor::Suggestion*> waiting;
	for (const SessionAdvisor::Suggestion& suggestion : result.suggestions)
	{
		if (!suggestion.changes.empty() && !suggestion.bIgnored && !suggestion.bConflict && !isApplied(suggestion.id))
		{
			waiting.push_back(&suggestion);
		}
	}
	return waiting;
}

AnalysisWidget::AnalysisWidget(QWidget* pParent): QWidget(pParent)
{
	_pButtonAnalyze = new QPushButton(Icons::get(Icons::GRAPH), tr("Analyze"), this);
	_pButtonAnalyze->setObjectName("buttonAnalyze");
	_pButtonAnalyze->setToolTip(tr("Looks at what was played since the last analysis, and proposes the settings which correct the problems"));
	_pButtonWhole = new QPushButton(tr("Analyze Whole Session"), this);
	_pButtonWhole->setObjectName("buttonAnalyzeWhole");
	_pButtonFind = new QPushButton(Icons::get(Icons::ANALYSIS), tr("Find Hits"), this);
	_pButtonFind->setObjectName("buttonFindHits");
	_pButtonFind->setCheckable(true);
	_pButtonFind->setToolTip(tr("Looks for some hits in the session: too close, weak, removed, early, wrong in YARG... A click on a result shows it in the graph"));
	_pCombo = new QComboBox(this);
	_pCombo->setObjectName("comboAnalyses");
	_pCombo->setToolTip(tr("The analyses of this session"));
	_pCombo->setFocusPolicy(Qt::StrongFocus); // The wheel changes it only after a click
	_pLabelRange = createLabel(QString(), this);
	_pLabelRange->setObjectName("labelAnalysisRange");
	_pCards = new QWidget(this);
	_pCards->setObjectName("analysisCards");
	_pFlow = new ColumnFlow(_pCards);
	_pCards->layout()->setContentsMargins(0, 0, 0, 0);
	_pSearchForm = new HitSearchForm(_pCards);
	_pSearchForm->setObjectName("hitSearchForm");
	_pSearchForm->hide();
	_pHitResults = new HitResults(_pCards);
	_pHitResults->setObjectName("hitResults");
	_pHitResults->hide();
	_pFrameResults = new BorderFrame(_pCards, QColor(), QColor(DONE_COLOR));
	QVBoxLayout* pLayoutResults = new QVBoxLayout(_pFrameResults);
	pLayoutResults->setContentsMargins(6, 6, 6, 6);
	_pLabelResults = createLabel(QString(), _pFrameResults);
	_pLabelResults->setObjectName("labelAnalysisResults");
	connectNames(_pLabelResults);
	pLayoutResults->addWidget(_pLabelResults);
	_pLabelMessage = createLabel(QString(), _pCards);
	_pLabelMessage->setObjectName("labelAnalysisMessage");

	WrapLayout* pButtons = new WrapLayout;
	pButtons->addWidget(_pButtonAnalyze);
	pButtons->addWidget(_pButtonWhole);
	pButtons->addWidget(_pButtonFind);
	pButtons->addStretch();
	pButtons->addWidget(_pCombo);
	QVBoxLayout* pLayout = new QVBoxLayout(this);
	pLayout->addLayout(pButtons);
	pLayout->addWidget(_pLabelRange);
	pLayout->addWidget(_pCards);
	_pPads = new QWidget(_pCards);
	QVBoxLayout* pLayoutPads = new QVBoxLayout(_pPads);
	pLayoutPads->setContentsMargins(0, 0, 0, 0);
	_pTitlePads = createLabel(QString("<b>%1</b>").arg(tr("Pads, from one session to the next").toHtmlEscaped()), _pPads);
	_pTitlePads->setObjectName("labelPadHistoryTitle");
	_pTitlePads->setContentsMargins(0, 8, 0, 0);
	_pLabelPads = createLabel(QString(), _pPads);
	_pLabelPads->setObjectName("labelPadHistory");
	_pLabelPads->setToolTip(tr("Counted each time a session is recorded, with the settings of that moment. A pad, a cable or a setting of the drum module which gets worse is seen here"));
	_pPadCharts = new QWidget(_pPads);
	QGridLayout* pLayoutCharts = new QGridLayout(_pPadCharts);
	pLayoutCharts->setContentsMargins(0, 4, 0, 0);
	pLayoutCharts->setHorizontalSpacing(12);
	_pLabelPadTable = createLabel(QString(), _pCards);
	_pLabelPadTable->setObjectName("labelPadHistoryTable");
	_pLabelPadTable->setToolTip(tr("In parentheses: what the same count of hits usually gives with this drum kit"));
	pLayoutPads->addWidget(_pTitlePads);
	pLayoutPads->addWidget(_pLabelPads);
	pLayoutPads->addWidget(_pPadCharts);
	pLayout->addStretch();

	connect(_pButtonAnalyze, &QPushButton::clicked, this, [this]() {emit signalAnalyzeRequested(false);});
	connect(_pButtonWhole, &QPushButton::clicked, this, [this]() {emit signalAnalyzeRequested(true);});
	connect(_pCombo, QOverload<int>::of(&QComboBox::activated), this, &AnalysisWidget::signalSelected);
	connect(_pButtonFind, &QPushButton::toggled, this, [this](bool bVisible)
	{
		if (!bVisible && _shownSuggestion.isEmpty())
		{
			_bResults = false;
		}
		placeCards();
		emit signalFindVisible(bVisible);
	});
	connect(_pHitResults, &HitResults::signalSongClicked, this, &AnalysisWidget::signalSongClicked);
	setAnalyses(std::vector<SessionAnalysis>(), -1);
}

void AnalysisWidget::setPadHistory(const PadHistory::State& state)
{
	QString text = state.getSummary().toHtmlEscaped();
	for (const PadHistory::Trend& trend : state.trends)
	{
		text += QString("<br><span style=\"color:%1\"><b>%2</b></span> %3").arg(trend.bWorse ? COMPUTER_COLOR : DONE_COLOR, (trend.bWorse ? tr("Worse") : tr("Better")).toHtmlEscaped(), PadHistory::getText(trend).toHtmlEscaped());
	}
	_pLabelPads->setText(text);

	// One curve for each pad which has changed: its sessions, the usual value, and the last session in color
	QGridLayout* pLayoutCharts = static_cast<QGridLayout*>(_pPadCharts->layout());
	while (QLayoutItem* pItem = pLayoutCharts->takeAt(0))
	{
		if (pItem->widget())
		{
			pItem->widget()->hide();
			pItem->widget()->deleteLater();
		}
		delete pItem;
	}
	int chartCount = 0;
	for (const PadHistory::Trend& trend : state.trends)
	{
		if (chartCount>=MAX_PAD_CHARTS || trend.points.size()<2)
		{
			continue;
		}
		ChartView::Chart chart;
		chart.kind = ChartView::LINES;
		chart.title = tr("%1: %2").arg(trend.trigger, PadHistory::getKindName(trend.kind).toLower());
		chart.reference = trend.usualRate;
		chart.referenceLabel = tr("Usually %1 for 1000 hits").arg(PadHistory::getRateText(trend.usualRate));
		ChartView::Series series;
		series.name = PadHistory::getKindName(trend.kind);
		for (const PadHistory::Point& point : trend.points)
		{
			chart.labels << QLocale().toString(point.date.date(), "d MMM");
			chart.tips << tr("%1\n%2 for 1000 hits").arg(QLocale().toString(point.date, QLocale::ShortFormat), PadHistory::getRateText(point.rate));
			series.values.push_back(point.rate);
		}
		series.endLabel = (trend.bWorse ? tr("Worse: %1") : tr("Better: %1")).arg(PadHistory::getRateText(trend.rate));
		series.endState = trend.bWorse ? ChartView::BAD : ChartView::GOOD;
		chart.series.push_back(series);
		ChartView* pChart = new ChartView(_pPadCharts);
		pChart->setObjectName("chartPadHistory");
		pChart->setChart(chart);
		pLayoutCharts->addWidget(pChart, chartCount/2, chartCount%2);
		++chartCount;
	}
	if (chartCount==1)
	{
		pLayoutCharts->addItem(new QSpacerItem(0, 0, QSizePolicy::Expanding, QSizePolicy::Minimum), 0, 1); // Not as wide as the tab
	}
	pLayoutCharts->setColumnStretch(0, 1);
	pLayoutCharts->setColumnStretch(1, 1);
	_pPadCharts->setVisible(chartCount>0);

	text.clear();
	if (!state.rows.empty())
	{
		// What the same count of hits usually gives
		const auto getCell = [](const PadHistory::Row& row, int count, int kind)
		{
			const QString usual = row.bUsual ? QString(" <small>(%1)</small>").arg(qRound(row.usual[kind]*row.pad.hits/1000)) : QString();
			return QString("<td align=\"right\">%1%2</td>").arg(count).arg(usual);
		};
		text += QString("<table cellspacing=\"0\" cellpadding=\"3\"><tr><th align=\"left\">%1</th><th align=\"right\">%2</th><th align=\"right\">%3</th><th align=\"right\">%4</th><th align=\"right\">%5</th></tr>")
			.arg(tr("Last session").toHtmlEscaped(), tr("Hits").toHtmlEscaped(), tr("Double").toHtmlEscaped(), tr("Very weak").toHtmlEscaped(), tr("At 127").toHtmlEscaped());
		for (const PadHistory::Row& row : state.rows)
		{
			text += QString("<tr><td>%1</td><td align=\"right\">%2</td>%3%4%5</tr>").arg(row.pad.trigger.toHtmlEscaped()).arg(row.pad.hits)
				.arg(getCell(row, row.pad.doubleHits, PadHistory::DOUBLE_HITS), getCell(row, row.pad.weakHits, PadHistory::WEAK_HITS), getCell(row, row.pad.clipped, PadHistory::CLIPPED));
		}
		text += "</table>";
	}
	_pLabelPadTable->setText(text);
	_pLabelPadTable->setVisible(!text.isEmpty());
}

void AnalysisWidget::clearCards()
{
	for (const auto& card : _cards)
	{
		card.first->hide(); // Deleted later: a click on one of its buttons can be the reason
		card.first->deleteLater();
	}
	_cards.clear();
	placeCards();
}

bool AnalysisWidget::isFindVisible() const
{
	return _pButtonFind->isChecked();
}

void AnalysisWidget::setFindVisible(bool bVisible)
{
	_pButtonFind->setChecked(bVisible);
}

void AnalysisWidget::showHitResults(const QString& id)
{
	if (!_bResults || _shownSuggestion!=id)
	{
		_bResults = true;
		_shownSuggestion = id;
		placeCards();
	}
}

void AnalysisWidget::hideHitResults()
{
	_bResults = false;
	_shownSuggestion.clear();
	placeCards();
}

/// The cards, then what does not depend on the analysis
void AnalysisWidget::placeCards()
{
	_pFlow->reset();
	QVBoxLayout* pLayout = _pFlow->getLayout();
	while (QLayoutItem* pItem = pLayout->takeAt(0))
	{
		delete pItem; // Not its widget
	}
	const auto add = [&](QWidget* pWidget, bool bTitle)
	{
		_pFlow->addBreak(bTitle);
		pLayout->addWidget(pWidget);
	};
	bool bPlaced = false;
	const auto addResults = [&]()
	{
		add(_pHitResults, false);
		bPlaced = true;
	};
	add(_pSearchForm, false);
	if (_bResults && _shownSuggestion.isEmpty() && isFindVisible())
	{
		addResults();
	}
	add(_pFrameResults, false);
	add(_pLabelMessage, false);
	for (const auto& card : _cards)
	{
		add(card.first, card.second);
		if (_bResults && !_shownSuggestion.isEmpty() && card.first->property("suggestion").toString()==_shownSuggestion)
		{
			addResults();
		}
	}
	_pSearchForm->setVisible(isFindVisible());
	_pHitResults->setVisible(bPlaced);
	add(_pPads, false);
	add(_pLabelPadTable, false);
}

/// The songs and the exercises are links
void AnalysisWidget::connectNames(QLabel* pLabel)
{
	Songs::connectLinks(pLabel, [this](const QString& name) {emit signalSongClicked(name);}, [this](const QString& name) {emit signalExerciseClicked(name);});
}

void AnalysisWidget::setMessage(const QString& text)
{
	_pLabelMessage->setText(text);
	_pLabelMessage->setVisible(!text.isEmpty());
}

void AnalysisWidget::addTitle(const QString& text, QWidget* pButton)
{
	QWidget* pRow = new QWidget(_pCards);
	QHBoxLayout* pLayout = new QHBoxLayout(pRow);
	pLayout->setContentsMargins(0, 6, 0, 0);
	QLabel* pLabel = new QLabel(text.toUpper(), pRow);
	QFont small = pLabel->font();
	small.setPointSizeF(small.pointSizeF()*0.85);
	small.setBold(true);
	pLabel->setFont(small);
	pLabel->setEnabled(false); // Gray in both themes
	pLayout->addWidget(pLabel);
	pLayout->addStretch();
	if (pButton)
	{
		pButton->setParent(pRow);
		pLayout->addWidget(pButton);
	}
	_cards.emplace_back(pRow, true);
}

QFrame* AnalysisWidget::createCard(const SessionAnalysis& analysis, const SessionAdvisor::Suggestion& suggestion)
{
	const bool bApplied = analysis.isApplied(suggestion.id);
	const QString id = suggestion.id;
	const char* pColor = bApplied ? DONE_COLOR : suggestion.group==SessionAdvisor::MODULE ? MODULE_COLOR : suggestion.group==SessionAdvisor::COMPUTER ? COMPUTER_COLOR : suggestion.group==SessionAdvisor::PLAYING ? PLAYING_COLOR : SETTING_COLOR;
	QFrame* pCard = new BorderFrame(_pCards, QColor(pColor));
	pCard->setObjectName("analysisCard");
	pCard->setProperty("suggestion", id);
	QVBoxLayout* pLayout = new QVBoxLayout(pCard);
	pLayout->setContentsMargins(9+BorderFrame::EDGE_WIDTH, 7, 9, 7);
	pLayout->setSpacing(3);

	// Where it was seen, and what it is worth
	QStringList sources = suggestion.sources.mid(0, MAX_SOURCES);
	if (suggestion.sources.size()>MAX_SOURCES)
	{
		sources << "...";
	}
	for (QString& rSource : sources)
	{
		rSource = analysis.result.songNames.contains(rSource) ? Songs::toLink(rSource, rSource, rSource) : rSource=="..." ? rSource : Songs::toExerciseLink(rSource, rSource);
	}
	QString side = sources.isEmpty() ? QString() : tr("in %1").arg(sources.join(", "));
	if (suggestion.bGain && suggestion.gain>0)
	{
		side += QString("%1<span style=\"color:%2\"><b>%3</b></span>").arg(side.isEmpty() ? "" : " &nbsp; ", DONE_COLOR, getNotesText(suggestion.gain).toHtmlEscaped());
	}
	QLabel* pLabelTitle = createLabel(QString("<b>%1</b>").arg(suggestion.title.toHtmlEscaped())+(side.isEmpty() ? QString() : QString("<br><small>%1</small>").arg(side)), pCard);
	pLabelTitle->setObjectName("labelSuggestionTitle");
	connectNames(pLabelTitle);
	pLayout->addWidget(pLabelTitle);
	if (suggestion.bIgnored)
	{
		QPushButton* pRestore = new QPushButton(tr("Restore"), pCard);
		pRestore->setObjectName("buttonRestore");
		connect(pRestore, &QPushButton::clicked, this, [this, id]() {emit signalIgnoreRequested(id, false);});
		QHBoxLayout* pRow = new QHBoxLayout;
		pRow->addWidget(pRestore);
		pRow->addStretch();
		pLayout->addLayout(pRow);
		return pCard;
	}
	pLayout->addWidget(createLabel(suggestion.evidence.toHtmlEscaped(), pCard));
	for (const SessionAdvisor::Change& change : suggestion.changes)
	{
		pLayout->addWidget(createLabel(QString("%1: <s>%2</s> %3 <b>%4</b>").arg(change.label.toHtmlEscaped(), change.beforeText.toHtmlEscaped(), QString(ARROW), change.afterText.toHtmlEscaped()), pCard));
	}
	if (!suggestion.check.isEmpty())
	{
		pLayout->addWidget(createLabel(QString("<span style=\"color:%1\">%2 %3</span>").arg(DONE_COLOR, QString(CHECK), suggestion.check.toHtmlEscaped()), pCard));
	}
	if (suggestion.bConflict && !bApplied)
	{
		pLayout->addWidget(createLabel(tr("Not in Apply All: with the other changes, the result is worse."), pCard));
	}
	if (bApplied)
	{
		pLayout->addWidget(createLabel(QString("<span style=\"color:%1\"><b>%2 %3</b></span>").arg(DONE_COLOR, QString(CHECK), tr("Applied").toHtmlEscaped()), pCard));
	}

	QHBoxLayout* pRow = new QHBoxLayout;
	const auto addButton = [&](const QString& text, const char* pName, const QString& toolTip, const std::function<void()>& onClick)
	{
		QPushButton* pButton = new QPushButton(text, pCard);
		pButton->setObjectName(pName);
		pButton->setToolTip(toolTip);
		connect(pButton, &QPushButton::clicked, this, onClick);
		pRow->addWidget(pButton);
		return pButton;
	};
	if (bApplied)
	{
		addButton(tr("Revert"), "buttonRevert", tr("Puts the previous values back"), [this, id]() {emit signalRevertRequested(id);});
	}
	else if (!suggestion.changes.empty())
	{
		addButton(tr("Apply"), "buttonApply", tr("Changes these settings now"), [this, id]() {emit signalApplyRequested(id);})->setDefault(true);
	}
	if (!suggestion.times.empty())
	{
		addButton(tr("Show"), "buttonShow", tr("Lists these hits and shows one of them in the graph, the next one at each click"), [this, id]() {emit signalShowRequested(id);});
	}
	if (!bApplied)
	{
		addButton(tr("Ignore"), "buttonIgnore", tr("Not proposed anymore, and not in Apply All"), [this, id]() {emit signalIgnoreRequested(id, true);});
	}
	pRow->addStretch();
	pLayout->addLayout(pRow);
	return pCard;
}

void AnalysisWidget::setAnalyses(const std::vector<SessionAnalysis>& analyses, int current)
{
	_pCombo->clear();
	for (const SessionAnalysis& analysis : analyses)
	{
		_pCombo->addItem(QString("%1 (%2)").arg(analysis.getName(), analysis.time.toString("HH:mm")));
	}
	_pCombo->setCurrentIndex(current);
	_pCombo->setVisible(analyses.size()>1);
	clearCards();
	const bool bAnalysis = current>=0 && current<int(analyses.size());
	_pLabelRange->setVisible(bAnalysis);
	_pFrameResults->setVisible(false);
	setMessage(bAnalysis ? QString() : tr("Play some songs or some exercises, then click on Analyze: eProDrums looks for the double hits, the false weak hits, the wrong states of the hi-hat "
				"and the hits which are all late, and proposes the settings which correct them. Each setting is tried with your hits before it is proposed."));
	if (!bAnalysis)
	{
		return;
	}

	const SessionAnalysis& analysis = analyses[current];
	const SessionAdvisor::Result& result = analysis.result;
	QStringList parts;
	parts << (analysis.number==0 ? tr("Whole session") : analysis.previous>0 ? tr("Since <b>Analysis %1</b>").arg(analysis.previous) : tr("Since the beginning of the session"));
	parts << SessionAdvisor::getDurationText(result.end-result.begin).toHtmlEscaped();
	const int songCount = int(std::count_if(result.references.begin(), result.references.end(), [](const SessionAdvisor::Reference& reference) {return reference.bSong;}));
	if (!result.references.empty())
	{
		parts << getCountText(songCount, int(result.references.size())-songCount);
	}
	parts << (result.hitCount==1 ? tr("1 hit") : tr("%1 hits").arg(result.hitCount));
	_pLabelRange->setText(parts.join(QString(" %1 ").arg(QChar(0xB7))));

	// What the exercises would have given with the changes: the ones which change first
	QStringList lines;
	int changed = 0;
	for (const SessionAdvisor::Reference& reference : result.references)
	{
		if (reference.rightAfter==reference.rightBefore)
		{
			continue;
		}
		if (++changed>MAX_REFERENCES)
		{
			continue;
		}
		const QString gain = QString("<span style=\"color:%1\"><b>%2</b></span>").arg(DONE_COLOR, getNotesText(reference.rightAfter-reference.rightBefore).toHtmlEscaped());
		if (reference.bSong)
		{
			// The percentage of YARG, and an estimate: the drummer would not play exactly the same thing
			lines << tr("%1: <b>%2</b> in YARG %3 about <b>%4</b> %5").arg(Songs::toLink(reference.name, reference.name, reference.name), getSongPercent(reference.rightBefore, reference.count), QString(ARROW),
					getSongPercent(reference.rightAfter, reference.count), gain);
		}
		else
		{
			lines << QString("%1: <b>%2 %</b> %3 <b>%4 %</b> %5").arg(Songs::toExerciseLink(reference.name, reference.name)).arg(getPercent(reference.rightBefore, reference.count))
				.arg(QString(ARROW)).arg(getPercent(reference.rightAfter, reference.count)).arg(gain);
		}
	}
	if (changed>MAX_REFERENCES)
	{
		lines << "...";
	}
	const int same = int(result.references.size())-changed;
	if (same>0)
	{
		const int sameSongs = int(std::count_if(result.references.begin(), result.references.end(), [](const SessionAdvisor::Reference& reference) {return reference.bSong && reference.rightAfter==reference.rightBefore;}));
		lines << (changed==0 ? tr("%1: the same result.") : tr("Also %1: the same result.")).arg(getCountText(sameSongs, same-sameSongs));
	}
	const std::vector<const SessionAdvisor::Suggestion*>& waiting = analysis.getWaiting();
	if (changed>0 || (!lines.isEmpty() && (!waiting.empty() || !analysis.applied.empty())))
	{
		_pLabelResults->setText(QString("<small>%1</small><br>").arg(tr("With these settings").toUpper().toHtmlEscaped())+lines.join("<br>"));
		_pFrameResults->setVisible(true);
	}

	static const char* const TITLES[] = {QT_TR_NOOP("Settings to change"), QT_TR_NOOP("On the drum module"), QT_TR_NOOP("On the computer"), QT_TR_NOOP("Your playing")};
	int count = 0;
	for (int group=SessionAdvisor::SETTINGS; group<=SessionAdvisor::PLAYING; ++group)
	{
		bool bTitle = false;
		for (const SessionAdvisor::Suggestion& suggestion : result.suggestions)
		{
			if (suggestion.group!=group || suggestion.bIgnored)
			{
				continue;
			}
			if (!bTitle)
			{
				QPushButton* pButtonAll = nullptr;
				if (group==SessionAdvisor::SETTINGS && waiting.size()>1)
				{
					pButtonAll = new QPushButton(tr("Apply All (%1)").arg(waiting.size()));
					pButtonAll->setObjectName("buttonApplyAll");
					pButtonAll->setToolTip(tr("All these changes were tried together with your hits"));
					connect(pButtonAll, &QPushButton::clicked, this, [this]() {emit signalApplyRequested(QString());});
				}
				addTitle(tr(TITLES[group]), pButtonAll);
				bTitle = true;
			}
			_cards.emplace_back(createCard(analysis, suggestion), false);
			++count;
		}
	}
	if (!analysis.comparisons.isEmpty())
	{
		addTitle(analysis.previous>0 ? tr("Compared with Analysis %1").arg(analysis.previous) : tr("Compared with the previous analysis"));
		QFrame* pFrame = new BorderFrame(_pCards, QColor(DONE_COLOR));
		QVBoxLayout* pLayoutFrame = new QVBoxLayout(pFrame);
		pLayoutFrame->setContentsMargins(6+BorderFrame::EDGE_WIDTH, 6, 6, 6);
		QLabel* pLabel = createLabel(analysis.comparisons.join("<br>"), pFrame);
		pLabel->setObjectName("labelAnalysisComparisons");
		pLayoutFrame->addWidget(pLabel);
		_cards.emplace_back(pFrame, false);
	}
	bool bIgnored = false;
	for (const SessionAdvisor::Suggestion& suggestion : result.suggestions)
	{
		if (suggestion.bIgnored)
		{
			if (!bIgnored)
			{
				addTitle(tr("Ignored"));
				bIgnored = true;
			}
			_cards.emplace_back(createCard(analysis, suggestion), false);
		}
	}
	placeCards();
	setMessage(count>0 ? QString() : result.hitCount==0 ? tr("No hit in this part of the session.")
			: tr("Nothing to change: no double hit, no false weak hit, and the hits are not all early or all late."));
}
