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
#include "ExerciseStatsWidget.h"
#include "ChartView.h"
#include "SongBarStrip.h"
#include "SongHardSpots.h"
#include "SongReport.h"

#include <QtCore/QLocale>
#include <QtGui/QContextMenuEvent>
#include <QtGui/QHelpEvent>
#include <QtGui/QPainter>
#include <QtWidgets/QGridLayout>
#include <QtWidgets/QHBoxLayout>
#include <QtWidgets/QLabel>
#include <QtWidgets/QPushButton>
#include <QtWidgets/QToolTip>
#include <QtWidgets/QVBoxLayout>

#include <algorithm>
#include <cmath>

namespace
{
	enum Card {CARD_TIME, CARD_ATTEMPTS, CARD_BEST, CARD_LAST, CARD_COUNT};
	const int MAX_POINTS = 60;		// Attempts in a chart: the last ones
	const double MIN_TIMING = 10;	// In ms: less is not said
	const int ROW_MARGIN = 4;		// Above and under the text of a pad
	const int BAR_HEIGHT = 10;
	const int BAR_RADIUS = 4;
	const int GAP = 8;				// Between the name, the bar and the numbers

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

	/// What to do: a colored line at its left
	class AdviceFrame : public QWidget
	{
	public:
		explicit AdviceFrame(QWidget* pParent):QWidget(pParent) {}

	protected:
		void paintEvent(QPaintEvent*) override
		{
			QPainter painter(this);
			const QColor color = ChartView::getColor(1, palette().color(QPalette::Window).lightness()<128);
			painter.fillRect(rect(), QColor(color.red(), color.green(), color.blue(), 36));
			painter.fillRect(QRect(0, 0, 3, height()), color);
		}
	};

	QLabel* createTitle(const QString& text, QWidget* pParent)
	{
		QLabel* pLabel = new QLabel(text, pParent);
		QFont font = pLabel->font();
		font.setBold(true);
		pLabel->setFont(font);
		pLabel->setWordWrap(true);
		return pLabel;
	}
}

PadBarsView::PadBarsView(QWidget* pParent):QWidget(pParent)
{
	setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
}

void PadBarsView::setRows(const std::vector<Row>& rows)
{
	_rows = rows;
	setMouseTracking(std::any_of(rows.begin(), rows.end(), [](const Row& row) {return row.bLink;}));
	updateGeometry();
	update();
}

int PadBarsView::getRowHeight() const
{
	return fontMetrics().height()+2*ROW_MARGIN;
}

/// The longest name, but the bars keep most of the width
int PadBarsView::getNameWidth() const
{
	int nameWidth = 0;
	for (const Row& row : _rows)
	{
		nameWidth = std::max(nameWidth, fontMetrics().horizontalAdvance(row.name));
	}
	return std::max(1, std::min(nameWidth, 2*width()/5));
}

int PadBarsView::getRowAt(const QPoint& position) const
{
	const int row = position.y()/getRowHeight();
	return position.y()>=0 && row<int(_rows.size()) ? row : -1;
}

QRect PadBarsView::getNameRect(int row) const
{
	return QRect(0, row*getRowHeight(), getNameWidth(), getRowHeight());
}

QSize PadBarsView::sizeHint() const
{
	return QSize(300, int(_rows.size())*getRowHeight());
}

QSize PadBarsView::minimumSizeHint() const
{
	return QSize(160, int(_rows.size())*getRowHeight());
}

bool PadBarsView::event(QEvent* pEvent)
{
	if (pEvent->type()==QEvent::ToolTip)
	{
		const QHelpEvent* pHelp = static_cast<QHelpEvent*>(pEvent);
		const int row = getRowAt(pHelp->pos());
		if (row<0 || _rows[size_t(row)].tip.isEmpty())
		{
			QToolTip::hideText();
			pEvent->ignore();
		}
		else
		{
			QToolTip::showText(pHelp->globalPos(), _rows[size_t(row)].tip, this);
		}
		return true;
	}
	return QWidget::event(pEvent);
}

QString PadBarsView::getValue(const Row& row) const
{
	return row.value.isEmpty() ? tr("%1 %").arg(row.percent) : row.value;
}

void PadBarsView::contextMenuEvent(QContextMenuEvent* pEvent)
{
	const int row = getRowAt(pEvent->pos());
	if (row>=0)
	{
		emit signalMenuRequested(row, pEvent->globalPos());
	}
}

/// @return Row whose name is a link here, -1 if there is none
int PadBarsView::getLinkAt(const QPoint& position) const
{
	const int row = getRowAt(position);
	return row>=0 && _rows[size_t(row)].bLink && getNameRect(row).contains(position) ? row : -1;
}

void PadBarsView::mouseMoveEvent(QMouseEvent* pEvent)
{
	setCursor(getLinkAt(pEvent->position().toPoint())>=0 ? Qt::PointingHandCursor : Qt::ArrowCursor);
}

void PadBarsView::mousePressEvent(QMouseEvent* pEvent)
{
	pEvent->setAccepted(pEvent->button()==Qt::LeftButton && getLinkAt(pEvent->position().toPoint())>=0); // Otherwise the release is not received
}

void PadBarsView::mouseReleaseEvent(QMouseEvent* pEvent)
{
	const int row = getLinkAt(pEvent->position().toPoint());
	if (row>=0 && pEvent->button()==Qt::LeftButton)
	{
		emit signalClicked(row);
	}
}

void PadBarsView::paintEvent(QPaintEvent*)
{
	QPainter painter(this);
	painter.setRenderHint(QPainter::Antialiasing);
	const QFontMetrics metrics = fontMetrics();
	const QColor ink = palette().color(QPalette::WindowText);
	QColor secondary = ink;
	secondary.setAlpha(165);
	QColor track = ink;
	track.setAlpha(28);
	const QColor color = ChartView::getColor(0, palette().color(QPalette::Window).lightness()<128);

	// The numbers are in columns, at the right of the bars
	int valueWidth = 0, detailWidth = 0;
	for (const Row& row : _rows)
	{
		valueWidth = std::max(valueWidth, metrics.horizontalAdvance(getValue(row)));
		detailWidth = std::max(detailWidth, metrics.horizontalAdvance(row.detail));
	}
	const int nameWidth = getNameWidth();
	const int textWidth = valueWidth+(detailWidth>0 ? GAP+detailWidth : 0);
	const int barLeft = nameWidth+GAP;
	const int barWidth = std::max(10, width()-barLeft-GAP-textWidth);
	const int rowHeight = getRowHeight();
	for (size_t i=0; i<_rows.size(); ++i)
	{
		const Row& row = _rows[i];
		const int top = int(i)*rowHeight;
		QFont nameFont = font();
		nameFont.setUnderline(row.bLink);
		painter.setFont(nameFont);
		painter.setPen(row.bLink ? palette().color(QPalette::Link) : ink);
		painter.drawText(getNameRect(int(i)), Qt::AlignLeft|Qt::AlignVCenter, metrics.elidedText(row.name, Qt::ElideRight, nameWidth));
		painter.setFont(font());

		// The bar begins at the left, only its end is round
		const QRectF bar(barLeft, top+(rowHeight-BAR_HEIGHT)/2., barWidth, BAR_HEIGHT);
		painter.setPen(Qt::NoPen);
		painter.setBrush(track);
		painter.drawRect(bar);
		const double length = barWidth*std::min(100, std::max(0, row.percent))/100.;
		if (length>0)
		{
			painter.save();
			painter.setClipRect(bar);
			painter.setBrush(row.bDone ? ChartView::getStateColor(ChartView::GOOD) : color);
			painter.drawRoundedRect(QRectF(bar.left()-BAR_RADIUS, bar.top(), length+BAR_RADIUS, BAR_HEIGHT), BAR_RADIUS, BAR_RADIUS);
			painter.restore();
		}
		if (row.target>=0)
		{
			// Higher than the bar, with a gap of the background color: it is seen on the bar and beside it
			const double x = bar.left()+barWidth*std::min(100, row.target)/100.;
			painter.setBrush(palette().color(QPalette::Window));
			painter.drawRect(QRectF(x-3, bar.top()-3, 6, BAR_HEIGHT+6));
			painter.setBrush(ink);
			painter.drawRect(QRectF(x-1, bar.top()-3, 2, BAR_HEIGHT+6));
		}
		const int textLeft = barLeft+barWidth+GAP;
		painter.setPen(ink);
		painter.drawText(QRect(textLeft, top, valueWidth, rowHeight), Qt::AlignRight|Qt::AlignVCenter, getValue(row));
		painter.setPen(secondary);
		painter.drawText(QRect(textLeft+valueWidth+GAP, top, detailWidth, rowHeight), Qt::AlignLeft|Qt::AlignVCenter, row.detail);
	}
}

ExerciseStatsWidget::ExerciseStatsWidget(QWidget* pParent):QWidget(pParent), _bPractice(true)
{
	QVBoxLayout* pLayout = new QVBoxLayout(this);
	_pLabelName = createTitle(QString(), this);
	_pLabelName->setObjectName("labelStatsName");
	_pLabelName->setTextFormat(Qt::PlainText);
	QFont font = _pLabelName->font();
	font.setPointSizeF(font.pointSizeF()*1.2);
	_pLabelName->setFont(font);
	pLayout->addWidget(_pLabelName);
	_pLabelMessage = new QLabel(this);
	_pLabelMessage->setObjectName("labelStatsMessage");
	_pLabelMessage->setWordWrap(true);
	_pLabelMessage->setTextFormat(Qt::PlainText);
	pLayout->addWidget(_pLabelMessage);

	_pCards = new QWidget(this);
	QGridLayout* pLayoutCards = new QGridLayout(_pCards);
	pLayoutCards->setContentsMargins(0, 0, 0, 0);
	const QStringList names = {tr("Time spent"), tr("Attempts"), tr("Best result"), tr("Last played")};
	const QStringList toolTips = {tr("Time of all the attempts of this exercise, with its bars played alone and the attempts stopped before the end"),
		tr("All the attempts of this exercise. Whole exercise: the ones played until their end, which give its result"),
		tr("The best whole attempt: the nearest to the goal, then the most right notes, then the fastest"), tr("Day of the last attempt")};
	const QStringList objectNames = {"labelStatsTime", "labelStatsAttempts", "labelStatsBest", "labelStatsLast"};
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
		QFont valueFont = pValue->font();
		valueFont.setPointSizeF(valueFont.pointSizeF()*1.25);
		valueFont.setBold(true);
		pValue->setFont(valueFont);
		pLayoutCard->addWidget(pValue);
		QLabel* pDetail = new QLabel(pFrame);
		pDetail->setObjectName(objectNames[i]+"Detail");
		pDetail->setWordWrap(true);
		pLayoutCard->addWidget(pDetail);
		_values.push_back(pValue);
		_details.push_back(pDetail);
		pLayoutCards->addWidget(pFrame, i/2, i%2);
	}
	pLayout->addWidget(_pCards);

	_pAdvice = new AdviceFrame(this);
	QVBoxLayout* pLayoutAdvice = new QVBoxLayout(_pAdvice);
	pLayoutAdvice->setContentsMargins(11, 6, 8, 6);
	_pLabelAdvice = new QLabel(_pAdvice);
	_pLabelAdvice->setObjectName("labelStatsAdvice");
	_pLabelAdvice->setWordWrap(true);
	_pLabelAdvice->setTextFormat(Qt::PlainText);
	pLayoutAdvice->addWidget(_pLabelAdvice);
	pLayout->addWidget(_pAdvice);

	_pChartTempo = new ChartView(this);
	_pChartTempo->setObjectName("chartStatsTempo");
	pLayout->addWidget(_pChartTempo);
	_pChartPercent = new ChartView(this);
	_pChartPercent->setObjectName("chartStatsPercent");
	pLayout->addWidget(_pChartPercent);

	// The bars which are missed
	_pBars = new QWidget(this);
	QVBoxLayout* pLayoutBars = new QVBoxLayout(_pBars);
	pLayoutBars->setContentsMargins(0, 4, 0, 0);
	_pTitleBars = createTitle(QString(), _pBars);
	pLayoutBars->addWidget(_pTitleBars);
	_pBarStrip = new SongBarStrip(_pBars);
	_pBarStrip->setObjectName("stripStatsBars");
	pLayoutBars->addWidget(_pBarStrip);
	QHBoxLayout* pLayoutWork = new QHBoxLayout();
	_pLabelBars = new QLabel(_pBars);
	_pLabelBars->setObjectName("labelStatsBars");
	_pLabelBars->setWordWrap(true);
	_pLabelBars->setTextFormat(Qt::PlainText);
	pLayoutWork->addWidget(_pLabelBars, 1);
	_pButtonPractice = new QPushButton(tr("Practice"), _pBars);
	_pButtonPractice->setObjectName("buttonStatsPractice");
	_pButtonPractice->setToolTip(tr("Plays these bars alone, several times, at the tempo of the Exercises tab"));
	connect(_pButtonPractice, &QPushButton::clicked, this, [this]()
	{
		if (_stats.hasWorkBars())
		{
			emit signalPractice(_stats.workFirstBar, _stats.workLastBar);
		}
	});
	pLayoutWork->addWidget(_pButtonPractice);
	pLayoutBars->addLayout(pLayoutWork);
	pLayout->addWidget(_pBars);

	_pTitlePads = createTitle(QString(), this);
	_pTitlePads->setToolTip(tr("From the worst pad to the best one. Early or late: average time between the note and the hit, when it is at least %1 ms").arg(MIN_TIMING));
	pLayout->addWidget(_pTitlePads);
	_pPadBars = new PadBarsView(this);
	_pPadBars->setObjectName("barsStatsPads");
	pLayout->addWidget(_pPadBars);
	pLayout->addStretch(1);
	setStats(QString(), ExerciseStats());
}

void ExerciseStatsWidget::setPracticeEnabled(bool state)
{
	_bPractice = state;
	_pButtonPractice->setEnabled(state);
}

void ExerciseStatsWidget::setStats(const QString& name, const ExerciseStats& stats)
{
	_stats = stats;
	_pLabelName->setText(name);
	_pLabelName->setVisible(!name.isEmpty());
	const bool bPlayed = !name.isEmpty() && stats.isPlayed();
	_pLabelMessage->setText(name.isEmpty() ? tr("No exercise is displayed.") : bPlayed ? QString() : tr("This exercise was not played yet. Goal: %1").arg(stats.goal.toText()));
	_pLabelMessage->setVisible(!bPlayed);
	_pCards->setVisible(bPlayed);

	const ExerciseStats::Point* pBest = stats.getBest();
	const QString none = QString::fromUtf8("\xE2\x80\x93");
	_values[CARD_TIME]->setText(ExerciseStats::getDurationText(stats.seconds));
	_details[CARD_TIME]->setText(tr("Days played: %1").arg(stats.days.size()));
	_values[CARD_ATTEMPTS]->setText(QString::number(stats.attemptCount));
	_details[CARD_ATTEMPTS]->setText(tr("Whole exercise: %1").arg(stats.points.size()));
	_values[CARD_BEST]->setText(pBest ? tr("%1 % at %2 bpm").arg(pBest->percent).arg(qRound(pBest->tempo)) : none);
	_details[CARD_BEST]->setText(tr("Goal: %1").arg(stats.goal.toText()));
	_values[CARD_LAST]->setText(stats.last.isValid() ? QLocale().toString(stats.last.date(), QLocale::ShortFormat) : none);
	_details[CARD_LAST]->setText(stats.daysSinceLast<0 ? QString() : stats.daysSinceLast==0 ? tr("Today") : stats.daysSinceLast==1 ? tr("Yesterday") : tr("%1 days ago").arg(stats.daysSinceLast));

	const QString advice = bPlayed ? stats.getAdvice() : QString();
	_pLabelAdvice->setText(advice);
	_pAdvice->setVisible(!advice.isEmpty());
	updateCharts();
	updateBars();
}

/// Tempo and right notes of each whole attempt: one alone says nothing
void ExerciseStatsWidget::updateCharts()
{
	const std::vector<ExerciseStats::Point>& points = _stats.points;
	const size_t first = points.size()-std::min<size_t>(points.size(), MAX_POINTS);
	ChartView::Chart tempo;
	tempo.kind = ChartView::LINES;
	tempo.title = first>0 ? tr("Tempo of your last %1 whole attempts").arg(int(MAX_POINTS)) : tr("Tempo of each whole attempt");
	tempo.unit = tr(" bpm");
	tempo.bFromZero = false;
	tempo.series.resize(1);
	ChartView::Chart percent = tempo;
	percent.title = first>0 ? tr("Right notes of your last %1 whole attempts").arg(int(MAX_POINTS)) : tr("Right notes of each whole attempt");
	percent.unit = tr(" %");
	if (_stats.goal.tempo>0)
	{
		tempo.reference = _stats.goal.tempo;
		tempo.referenceLabel = tr("Goal: %1 bpm").arg(qRound(_stats.goal.tempo));
	}
	percent.reference = _stats.goal.right;
	percent.referenceLabel = tr("Goal: %1 %").arg(_stats.goal.right);
	for (size_t i=first; i<points.size(); ++i)
	{
		const ExerciseStats::Point& point = points[i];
		const QString label = QString::number(i+1); // Number of the attempt
		const QString tip = tr("Attempt %1, %2\n%3 % at %4 bpm: %5").arg(QString::number(i+1), QLocale().toString(point.date, QLocale::ShortFormat), QString::number(point.percent),
			QString::number(qRound(point.tempo)), ExerciseReport::getGradeKey(point.grade));
		tempo.labels << label;
		tempo.tips << tip;
		tempo.series[0].values.push_back(point.tempo);
		percent.labels << label;
		percent.tips << tip;
		percent.series[0].values.push_back(point.percent);
	}
	if (!points.empty())
	{
		const ExerciseStats::Point& last = points.back();
		const ChartView::State state = last.grade==ExerciseReport::DONE ? ChartView::GOOD : ChartView::NORMAL;
		tempo.series[0].endLabel = last.grade==ExerciseReport::DONE ? tr("Done: %1 bpm").arg(qRound(last.tempo)) : tr("%1 bpm").arg(qRound(last.tempo));
		tempo.series[0].endState = state;
		percent.series[0].endLabel = tr("%1 %").arg(last.percent);
		percent.series[0].endState = state;
	}
	const bool bVisible = points.size()>=2;
	_pChartTempo->setChart(bVisible ? tempo : ChartView::Chart());
	_pChartTempo->setVisible(bVisible);
	_pChartPercent->setChart(bVisible ? percent : ChartView::Chart());
	_pChartPercent->setVisible(bVisible);
}

/// Where the notes are missed in the last whole attempts: the bars, then the pads
void ExerciseStatsWidget::updateBars()
{
	const int attemptCount = int(_stats.detailIds.size());
	int lastBar = 0;
	for (const Statistics::BarStats& bar : _stats.bars)
	{
		lastBar = std::max(lastBar, bar.bar);
	}
	const bool bBars = attemptCount>=2 && lastBar>=1;
	_pBars->setVisible(bBars);
	if (bBars)
	{
		// The same strip as the one of a song
		SongHardSpots spots;
		spots.attemptCount = attemptCount;
		spots.barCounts.assign(size_t(lastBar), 0);
		for (const Statistics::BarStats& bar : _stats.bars)
		{
			if (bar.bar>=1)
			{
				spots.barCounts[size_t(bar.bar-1)] = bar.attemptCount;
			}
		}
		const bool bWork = _stats.hasWorkBars();
		if (bWork && _stats.workFirstBar>=1)
		{
			SongHardSpots::Spot spot;
			spot.firstBar = _stats.workFirstBar;
			spot.lastBar = _stats.workLastBar;
			spots.spots.push_back(spot);
		}
		_pTitleBars->setText(tr("Where you miss, in your last %1 whole attempts").arg(attemptCount));
		_pBarStrip->setHardSpots(spots);
		_pLabelBars->setText(bWork ? tr("%1: errors in most of these attempts.").arg(SongReport::getBarsText(_stats.workFirstBar, _stats.workLastBar, QString()))
			: tr("No bar has an error in most of these attempts."));
		_pButtonPractice->setVisible(bWork);
		_pButtonPractice->setEnabled(_bPractice);
	}

	// One row for each pad: a column chart would not have the room to name them all
	std::vector<PadBarsView::Row> rows;
	for (const Statistics::PadStats& pad : _stats.pads)
	{
		if (pad.count<=0)
		{
			continue;
		}
		const int percent = int(100.*pad.right/pad.count); // Rounded down, as the result of an exercise
		const QString late = std::abs(pad.average)<0.5 ? tr("on time") : pad.average>0 ? tr("%1 ms late").arg(qRound(pad.average)) : tr("%1 ms early").arg(qRound(-pad.average));
		const QString tip = tr("%1\nRight notes: %2 of %3\nOn average: %4").arg(pad.pad, QString::number(pad.right), QString::number(pad.count), late);
		rows.push_back(PadBarsView::Row{pad.pad, percent, std::abs(pad.average)>=MIN_TIMING ? late : QString(), tip});
	}
	const bool bPads = attemptCount>=1 && !rows.empty();
	_pTitlePads->setText(tr("Right notes on each pad, in your last %1 whole attempts").arg(attemptCount));
	_pTitlePads->setVisible(bPads);
	_pPadBars->setRows(bPads ? rows : std::vector<PadBarsView::Row>());
	_pPadBars->setVisible(bPads);
}
