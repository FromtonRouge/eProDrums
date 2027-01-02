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

#include "TimingWidget.h"
#include "EProPlot.h"
#include "MidiMessage.h"
#include "Pad.h"
#include "TabShape.h"

#include <QtCore/QTimer>
#include <QtGui/QPainter>
#include <QtGui/QPixmap>
#include <QtWidgets/QGridLayout>
#include <QtWidgets/QHeaderView>
#include <QtWidgets/QLabel>
#include <QtWidgets/QPushButton>
#include <QtWidgets/QTreeWidget>

#include <algorithm>
#include <cmath>

namespace
{
	const int MIN_HITS(4);			// Nothing is displayed before
	const int REFRESH_PERIOD(300);	// ms
	const int ON_THE_BEAT(10);		// ms, green part of the distribution
	const int MIN_RANGE(40);		// ms
	const int MAX_RANGE(200);		// ms
	const int HALF_BIN_COUNT(12);	// On each side of the beat

	const QColor COLOR_EARLY(255, 165, 60);
	const QColor COLOR_GOOD(85, 205, 120);
	const QColor COLOR_LATE(90, 170, 255);

	QString getDivisionText(const TimingStats::Report& report)
	{
		const QString beat = report.bMetronome ? TimingWidget::tr("click of the metronome") : TimingWidget::tr("beat of the song");
		return report.division==1 ? TimingWidget::tr("Compared with each %1.").arg(beat) :
			TimingWidget::tr("Compared with %1 notes for each %2.").arg(report.division).arg(beat);
	}
}

TimingDistribution::TimingDistribution(QWidget* pParent):QWidget(pParent),
	_range(MIN_RANGE)
{
	setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
}

void TimingDistribution::setReport(const TimingStats::Report& report)
{
	_report = report;

	// Some isolated hits must not flatten the others
	std::vector<double> values;
	for (double difference : report.differences)
	{
		values.push_back(std::abs(difference));
	}
	_range = MIN_RANGE;
	if (!values.empty())
	{
		const size_t index = (values.size()-1)*95/100;
		std::nth_element(values.begin(), values.begin()+index, values.end());
		_range = std::max(MIN_RANGE, std::min(MAX_RANGE, int(std::ceil(values[index]*1.1/20))*20));
	}
	update();
}

QSize TimingDistribution::sizeHint() const
{
	return QSize(240, 100);
}

QSize TimingDistribution::minimumSizeHint() const
{
	return QSize(160, 100);
}

void TimingDistribution::paintEvent(QPaintEvent*)
{
	QPainter painter(this);
	painter.setRenderHint(QPainter::Antialiasing);
	painter.fillRect(rect(), EProPlot::COLOR_BACKGROUND);

	const int textHeight = fontMetrics().height();
	const QRectF area = QRectF(rect()).adjusted(8, textHeight+6, -8, -textHeight-4);
	const double center = area.center().x();
	const double scale = area.width()/2/_range;

	// Count of hits for each duration, the bin in the middle is centered on the beat
	const double binLength = _range/(HALF_BIN_COUNT+0.5);
	std::vector<int> bins(2*HALF_BIN_COUNT+1, 0);
	for (double difference : _report.differences)
	{
		const int bin = int(std::floor(difference/binLength+0.5))+HALF_BIN_COUNT;
		if (bin>=0 && bin<int(bins.size()))
		{
			++bins[bin];
		}
	}
	const int maxCount = *std::max_element(bins.begin(), bins.end());
	for (int i=0; i<int(bins.size()); ++i)
	{
		if (bins[i]>0)
		{
			const double value = (i-HALF_BIN_COUNT)*binLength;
			const double height = std::max(2., area.height()*bins[i]/maxCount);
			const QRectF bar(center+(value-binLength/2)*scale+1, area.bottom()-height, binLength*scale-2, height);
			painter.fillRect(bar, std::abs(value)<=ON_THE_BEAT ? COLOR_GOOD : value<0 ? COLOR_EARLY : COLOR_LATE);
		}
	}

	// The beat and the average
	painter.setPen(QColor(110, 115, 125));
	painter.drawLine(area.bottomLeft(), area.bottomRight());
	painter.setPen(QPen(QColor(230, 230, 230), 1));
	painter.drawLine(QPointF(center, area.top()), QPointF(center, area.bottom()+3));
	if (_report.all.count>0)
	{
		const double x = center+std::max(-double(_range), std::min(double(_range), _report.all.average))*scale;
		painter.setPen(QPen(QColor(255, 90, 90), 2, Qt::DashLine));
		painter.drawLine(QPointF(x, area.top()), QPointF(x, area.bottom()));
	}

	const QRectF top(area.left(), 3, area.width(), textHeight);
	painter.setPen(COLOR_EARLY);
	painter.drawText(top, Qt::AlignLeft|Qt::AlignVCenter, tr("Early"));
	painter.setPen(COLOR_LATE);
	painter.drawText(top, Qt::AlignRight|Qt::AlignVCenter, tr("Late"));

	const QRectF bottom(area.left(), area.bottom()+3, area.width(), textHeight);
	painter.setPen(QColor(200, 200, 200));
	painter.drawText(bottom, Qt::AlignLeft|Qt::AlignVCenter, tr("-%1 ms").arg(_range));
	painter.drawText(bottom, Qt::AlignHCenter|Qt::AlignVCenter, "0");
	painter.drawText(bottom, Qt::AlignRight|Qt::AlignVCenter, tr("+%1 ms").arg(_range));
}

TimingWidget::TimingWidget(QWidget* pParent):QWidget(pParent),
	_pTimer(new QTimer(this))
{
	_pLabelAverage = new QLabel(this);
	_pLabelAverage->setObjectName("labelTimingAverage");
	_pLabelAverage->setToolTip(tr("Average of all the hits"));
	QFont font = _pLabelAverage->font();
	font.setPointSizeF(font.pointSizeF()*1.7);
	font.setBold(true);
	_pLabelAverage->setFont(font);

	_pLabelRegularity = new QLabel(this);
	_pLabelRegularity->setObjectName("labelTimingRegularity");
	_pLabelRegularity->setToolTip(tr("About two thirds of the hits are within this distance of your average. The smaller it is, the more regular you are, even if you are always early or late"));

	QPushButton* pButtonClear = new QPushButton(tr("Clear"), this);
	pButtonClear->setObjectName("pushButtonTimingClear");
	pButtonClear->setToolTip(tr("Forget the previous hits. A new start of the metronome or a new song does it too"));
	pButtonClear->setAutoDefault(false);
	connect(pButtonClear, &QPushButton::clicked, this, &TimingWidget::clear);

	_pDistribution = new TimingDistribution(this);
	_pDistribution->setToolTip(tr("Count of hits before and after the beat. The dashed line is the average"));

	_pTree = new QTreeWidget(this);
	_pTree->setObjectName("treeTiming");
	_pTree->setHeaderLabels({tr("Pad"), tr("Hits"), tr("Average"), tr("Regularity")});
	_pTree->setRootIsDecorated(false);
	_pTree->setSelectionMode(QAbstractItemView::NoSelection);
	_pTree->setFocusPolicy(Qt::NoFocus);
	_pTree->header()->setStretchLastSection(false);
	_pTree->header()->setSectionsMovable(false);
	_pTree->header()->setSectionResizeMode(QHeaderView::ResizeToContents);
	_pTree->header()->setSectionResizeMode(0, QHeaderView::Stretch);
	_pTree->header()->setMinimumSectionSize(30);

	_pLabelDetails = new QLabel(this);
	_pLabelDetails->setObjectName("labelTimingDetails");
	_pLabelDetails->setWordWrap(true);
	_pTree->setMinimumHeight(60); // The other docks keep their space

	QGridLayout* pLayout = new QGridLayout(this);
	pLayout->setColumnStretch(0, 1);
	const auto place = [=](bool bWide)
	{
		while (QLayoutItem* pItem = pLayout->takeAt(0))
		{
			delete pItem; // Not its widget
		}
		pLayout->addWidget(_pLabelAverage, 0, 0);
		pLayout->addWidget(_pLabelRegularity, 0, 1, Qt::AlignRight|Qt::AlignVCenter);
		pLayout->addWidget(_pDistribution, 1, 0, 1, 2);
		pLayout->addWidget(_pTree, bWide ? 0 : 2, bWide ? 2 : 0, bWide ? 4 : 1, bWide ? 1 : 2); // Beside the distribution
		pLayout->addWidget(_pLabelDetails, 3, 0);
		pLayout->addWidget(pButtonClear, 3, 1, Qt::AlignRight|Qt::AlignBottom);
		_pDistribution->setSizePolicy(QSizePolicy::Expanding, bWide ? QSizePolicy::Expanding : QSizePolicy::Fixed);
		pLayout->setRowStretch(1, bWide ? 1 : 0);
		pLayout->setRowStretch(2, bWide ? 0 : 1);
		pLayout->setColumnStretch(2, bWide ? 1 : 0);
	};
	place(false);
	new TabShape(this, 2, [place](int columns) {place(columns>1);});

	_pTimer->setSingleShot(true);
	_pTimer->setInterval(REFRESH_PERIOD);
	connect(_pTimer, &QTimer::timeout, this, &TimingWidget::updateReport);
	updateReport();
}

void TimingWidget::setPadColors(const std::map<int, QColor>& colors)
{
	_padColors = colors;
	scheduleUpdate();
}

void TimingWidget::setMetronomeOffset(int offset)
{
	_stats.setMetronomeOffset(offset);
	scheduleUpdate();
}

void TimingWidget::setSongOffset(int offset)
{
	_stats.setSongOffset(offset);
	scheduleUpdate();
}

bool TimingWidget::getMetronomeAverage(double& rAverage) const
{
	const TimingStats::Report& report = _stats.compute();
	const TimingStats::Stats& stats = report.silent.count>0 ? report.sound : report.all;
	rAverage = stats.average;
	return report.bMetronome && stats.count>=MIN_DELAY_HITS;
}

QString TimingWidget::getText(double average)
{
	const int value = qRound(average);
	return value==0 ? tr("On the beat") : value<0 ? tr("%1 ms early").arg(-value) : tr("%1 ms late").arg(value);
}

QString TimingWidget::getSongText() const
{
	const TimingStats::Report& report = _stats.compute();
	return report.bMetronome || report.all.count<MIN_DELAY_HITS ? QString() : tr("%1, regularity \xC2\xB1 %2 ms").arg(getText(report.all.average).toLower()).arg(qRound(report.all.deviation));
}

void TimingWidget::clear()
{
	_stats.clear();
	updateReport();
}

/**
 * All the hits sent to the game: the ignored ones are not used.
 */
void TimingWidget::onHit(const MidiMessage& message)
{
	if (message.isNoteOnMsg() && message.getValue()>0 && !message.isIgnored())
	{
		_stats.addHit(int(message.getTimestamp()), message.inputPadType);
		scheduleUpdate();
	}
}

void TimingWidget::onBeat(int time, int type, int source)
{
	_stats.addBeat(time, type, source);
	scheduleUpdate();
}

void TimingWidget::onSong()
{
	_stats.onSong();
	scheduleUpdate();
}

/**
 * The timer is not started again: the result is also updated while playing.
 */
void TimingWidget::scheduleUpdate()
{
	if (isVisible() && !window()->isMinimized() && !_pTimer->isActive()) // Nothing is displayed in a minimized window: showEvent() updates the result
	{
		_pTimer->start();
	}
}

void TimingWidget::showEvent(QShowEvent* pEvent)
{
	QWidget::showEvent(pEvent);
	updateReport();
}

void TimingWidget::updateReport()
{
	_pTimer->stop();

	TimingStats::Report report = _stats.compute();
	const bool bEnough = report.all.count>=MIN_HITS;
	if (!bEnough)
	{
		report = TimingStats::Report();
	}

	_pLabelAverage->setText(bEnough ? getText(report.all.average) : tr("No result yet"));
	_pLabelRegularity->setText(bEnough ? tr("Regularity: \xC2\xB1 %1 ms").arg(qRound(report.all.deviation)) : QString(" "));
	_pDistribution->setReport(report);

	_pTree->setUpdatesEnabled(false);
	_pTree->clear();
	if (report.silent.count>0)
	{
		addRow(tr("With the sound"), report.sound);
		addRow(tr("Silent measures"), report.silent);
	}
	for (const auto& pad : report.pads)
	{
		const std::map<int, QColor>::const_iterator itColor = _padColors.find(pad.first);
		addRow(Pad::getName(Pad::Type(pad.first)), pad.second, itColor!=_padColors.end() ? itColor->second : QColor(Qt::gray));
	}
	_pTree->setUpdatesEnabled(true);

	QString details = tr("Click on Start, play the metronome (Ctrl+M) and hit your pads. It also works with the beats of a song of YARG, and with a session.");
	if (bEnough)
	{
		details = getDivisionText(report);
		if (report.betweenCount>0)
		{
			details += " "+tr("Hits between two notes, not counted: %1.").arg(report.betweenCount);
		}
	}
	_pLabelDetails->setText(details);
}

/**
 * @param color Not valid for a group of pads
 */
void TimingWidget::addRow(const QString& name, const TimingStats::Stats& stats, const QColor& color)
{
	QTreeWidgetItem* pItem = new QTreeWidgetItem(_pTree);
	pItem->setText(0, name);
	pItem->setText(1, QString::number(stats.count));
	if (stats.count>0)
	{
		pItem->setText(2, getText(stats.average));
	}
	if (stats.count>1)
	{
		pItem->setText(3, tr("\xC2\xB1 %1 ms").arg(qRound(stats.deviation)));
	}
	for (int column=1; column<4; ++column)
	{
		pItem->setTextAlignment(column, Qt::AlignRight|Qt::AlignVCenter);
	}

	if (color.isValid())
	{
		QPixmap pixmap(12, 12);
		pixmap.fill(color);
		pItem->setIcon(0, QIcon(pixmap));
	}
	else
	{
		QFont font = pItem->font(0);
		font.setBold(true);
		pItem->setFont(0, font);
	}
}
