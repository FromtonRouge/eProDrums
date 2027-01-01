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

#include "SongWidget.h"
#include "Songs.h"
#include "ColumnFlow.h"
#include "EProPlot.h"
#include "MidiMessage.h"
#include "SongBarStrip.h"
#include "SongPassage.h"

#include <QtCore/QLocale>
#include <QtGui/QHelpEvent>
#include <QtGui/QMouseEvent>
#include <QtGui/QPainter>
#include <QtGui/QPixmap>
#include <QtWidgets/QComboBox>
#include <QtWidgets/QGridLayout>
#include <QtWidgets/QHeaderView>
#include <QtWidgets/QLabel>
#include <QtWidgets/QPushButton>
#include <QtWidgets/QToolButton>
#include <QtWidgets/QToolTip>
#include <QtWidgets/QTreeWidget>

#include <algorithm>
#include <cmath>

namespace
{
	const int BAR_COLUMN_COUNT = 3; // Text about some bars, Show Score, Practice
	const int ON_THE_BEAT(10);	// ms, green zone
	const int MIN_RANGE(30);	// ms
	const int GOLD_STARS(6);
	const int STAR_COUNT(5);
	const char* const GOLD_COLOR("#ffb300");
	const int COVER_SIZE(84);

	const QColor COLOR_EARLY(255, 165, 60);
	const QColor COLOR_GOOD(85, 205, 120);
	const QColor COLOR_LATE(90, 170, 255);
	const QColor COLOR_ATTEMPT(62, 112, 145);
	const QColor COLOR_MISSED(255, 90, 90);
	const QColor COLOR_EXTRA(255, 200, 70);
	const QColor COLOR_TEXT(210, 210, 210);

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

	class AdviceFrame : public QWidget
	{
	public:
		explicit AdviceFrame(QWidget* pParent):QWidget(pParent) {}

	protected:
		void paintEvent(QPaintEvent*) override
		{
			QPainter painter(this);
			painter.fillRect(rect(), QColor(COLOR_GOOD.red(), COLOR_GOOD.green(), COLOR_GOOD.blue(), 40));
			painter.fillRect(QRect(0, 0, 3, height()), COLOR_GOOD);
		}
	};

	class HardSpotsFrame : public QWidget
	{
	public:
		explicit HardSpotsFrame(QWidget* pParent):QWidget(pParent) {}

	protected:
		void paintEvent(QPaintEvent*) override
		{
			QPainter painter(this);
			painter.fillRect(rect(), QColor(COLOR_EARLY.red(), COLOR_EARLY.green(), COLOR_EARLY.blue(), 36));
			painter.fillRect(QRect(0, 0, 3, height()), COLOR_EARLY);
		}
	};

	class ComparisonFrame : public QWidget
	{
	public:
		explicit ComparisonFrame(QWidget* pParent):QWidget(pParent) {}

	protected:
		void paintEvent(QPaintEvent*) override
		{
			QPainter painter(this);
			painter.fillRect(rect(), QColor(COLOR_LATE.red(), COLOR_LATE.green(), COLOR_LATE.blue(), 36));
			painter.fillRect(QRect(0, 0, 3, height()), COLOR_LATE);
		}
	};

	enum Card {CARD_NOTES, CARD_EXTRA, CARD_STREAK, CARD_REGULARITY, CARD_COUNT};

	QString getAttemptText(const SongResult::Attempt& attempt);

	QString getPercentText(double percent)
	{
		return SongWidget::tr("%1 %").arg(QLocale().toString(std::floor(10*percent+0.001)/10, 'f', percent>=100 ? 0 : 1));
	}

	QString getTimingText(double average)
	{
		const int value = qRound(average);
		return value==0 ? SongWidget::tr("On time") : value<0 ? SongWidget::tr("%1 ms early").arg(-value) : SongWidget::tr("%1 ms late").arg(value);
	}

	QString getTimeText(double time)
	{
		const int seconds = int(std::max(0., time));
		return QString("%1:%2").arg(seconds/60).arg(seconds%60, 2, 10, QChar('0'));
	}

	/// The tab scrolls, not the table
	void adjustHeight(QTreeWidget* pTree)
	{
		int height = pTree->header()->sizeHint().height()+2*pTree->frameWidth();
		for (int i=0; i<pTree->topLevelItemCount(); ++i)
		{
			height += pTree->visualItemRect(pTree->topLevelItem(i)).height();
		}
		pTree->setFixedHeight(height);
	}

	QTreeWidget* createTree(const QString& name, const QStringList& headers, QWidget* pParent)
	{
		QTreeWidget* pTree = new QTreeWidget(pParent);
		pTree->setObjectName(name);
		pTree->setHeaderLabels(headers);
		pTree->setRootIsDecorated(false);
		pTree->setUniformRowHeights(true);
		pTree->setSelectionMode(QAbstractItemView::NoSelection);
		pTree->setFocusPolicy(Qt::NoFocus);
		pTree->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
		pTree->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
		pTree->header()->setStretchLastSection(false);
		pTree->header()->setSectionsMovable(false);
		pTree->header()->setSectionResizeMode(QHeaderView::ResizeToContents);
		pTree->header()->setSectionResizeMode(0, QHeaderView::Stretch);
		pTree->header()->setMinimumSectionSize(30);
		for (int column=1; column<headers.size(); ++column)
		{
			pTree->headerItem()->setTextAlignment(column, (column==2 ? Qt::AlignHCenter : Qt::AlignRight)|Qt::AlignVCenter);
		}
		return pTree;
	}

	QString getAttemptText(const SongResult::Attempt& attempt)
	{
		return SongWidget::tr("%1, %2").arg(QLocale().toString(attempt.date, QLocale::ShortFormat), getPercentText(attempt.percent));
	}

	/// Name, right notes, extra hits, average, regularity
	/// @param pChange With the right notes won or lost since another attempt, can be nullptr
	QTreeWidgetItem* addRow(QTreeWidget* pTree, const QString& name, const SongReport::Group& group, const SongComparison::Change* pChange)
	{
		QTreeWidgetItem* pItem = new QTreeWidgetItem(pTree);
		pItem->setText(0, name);
		pItem->setToolTip(0, name);
		const QString change = pChange ? SongComparison::getRightText(*pChange) : QString();
		pItem->setText(1, QString("%1 / %2").arg(group.rightCount).arg(group.noteCount)+(change.isEmpty() ? QString() : QString("  (%1)").arg(change)));
		if (pChange)
		{
			pItem->setToolTip(1, SongWidget::tr("In the other attempt: %1 / %2, extra hits: %3").arg(pChange->noteCount-pChange->missedBefore).arg(pChange->noteCount).arg(pChange->extraBefore));
			if (!change.isEmpty())
			{
				pItem->setForeground(1, pChange->missedAfter<pChange->missedBefore ? COLOR_GOOD : COLOR_EARLY);
			}
		}
		pItem->setText(2, group.extraHitCount>0 ? QString::number(group.extraHitCount) : QString());
		if (group.timing.count>0)
		{
			pItem->setText(3, getTimingText(group.timing.average));
		}
		if (group.timing.count>1)
		{
			pItem->setText(4, QString("\xC2\xB1 %1 ms").arg(qRound(group.timing.deviation)));
		}
		for (int column=1; column<5; ++column)
		{
			pItem->setTextAlignment(column, (column==2 ? Qt::AlignHCenter : Qt::AlignRight)|Qt::AlignVCenter);
		}
		if (group.getMissedCount()>0)
		{
			QFont font = pItem->font(1);
			font.setBold(true);
			pItem->setFont(1, font);
		}
		return pItem;
	}
}

SongAttemptsView::SongAttemptsView(QWidget* pParent):QWidget(pParent),
	_compared(-1),
	_bComparable(false)
{
	setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
}

void SongAttemptsView::setAttempts(const std::vector<SongResult::Attempt>& attempts)
{
	_attempts = attempts;
	_compared = -1;
	update();
}

void SongAttemptsView::setCompared(int index)
{
	_compared = index;
	update();
}

void SongAttemptsView::getBars(QRectF& rArea, double& rLeft, double& rStep) const
{
	rArea = QRectF(rect()).adjusted(4, fontMetrics().height()+6, -4, -4);
	rStep = rArea.width()/std::max<size_t>(5, _attempts.size());
	rLeft = rArea.center().x()-rStep*_attempts.size()/2;
}

int SongAttemptsView::getAttempt(const QPoint& position) const
{
	QRectF area;
	double left = 0;
	double step = 0;
	getBars(area, left, step);
	const int index = step>0 && position.x()>=left ? int((position.x()-left)/step) : -1;
	return index<int(_attempts.size()) ? index : -1;
}

QString SongAttemptsView::getToolTip(const QPoint& position) const
{
	const int index = getAttempt(position);
	if (index<0)
	{
		return QString();
	}
	const QString text = getAttemptText(_attempts[size_t(index)]);
	if (!_bComparable || index+1==int(_attempts.size()))
	{
		return text; // The last one is the song itself
	}
	return text+"\n"+(index==_compared ? tr("Click to stop the comparison") : tr("Click to compare it with the last one"));
}

void SongAttemptsView::mouseReleaseEvent(QMouseEvent* pEvent)
{
	const int index = getAttempt(pEvent->pos());
	if (pEvent->button()==Qt::LeftButton && index>=0 && _bComparable)
	{
		emit signalClicked(index);
	}
}

bool SongAttemptsView::event(QEvent* pEvent)
{
	if (pEvent->type()==QEvent::ToolTip)
	{
		QHelpEvent* pHelpEvent = static_cast<QHelpEvent*>(pEvent);
		QToolTip::showText(pHelpEvent->globalPos(), getToolTip(pHelpEvent->pos()), this);
		return true;
	}
	return QWidget::event(pEvent);
}

QSize SongAttemptsView::sizeHint() const {return QSize(240, 90);}
QSize SongAttemptsView::minimumSizeHint() const {return QSize(160, 90);}

void SongAttemptsView::paintEvent(QPaintEvent*)
{
	QPainter painter(this);
	painter.fillRect(rect(), EProPlot::COLOR_BACKGROUND);
	if (_attempts.empty())
	{
		return;
	}

	// The differences are small: the bars do not begin at 0
	double min = 100;
	double max = 0;
	for (const SongResult::Attempt& attempt : _attempts)
	{
		min = std::min(min, attempt.percent);
		max = std::max(max, attempt.percent);
	}
	const double range = std::max(2., (max-min)*1.4);
	const int textHeight = fontMetrics().height();
	QRectF area;
	double left = 0;
	double step = 0;
	getBars(area, left, step);
	for (size_t i=0; i<_attempts.size(); ++i)
	{
		const double height = std::max(3., area.height()*(1-(max-_attempts[i].percent)/range));
		const double x = left+i*step;
		const bool bLast = i+1==_attempts.size();
		const QRectF bar(x+step*0.15, area.bottom()-height, step*0.7, height);
		painter.fillRect(bar, bLast ? COLOR_GOOD : COLOR_ATTEMPT);
		if (int(i)==_compared)
		{
			painter.setPen(QPen(COLOR_LATE, 2));
			painter.setBrush(Qt::NoBrush);
			painter.drawRect(bar.adjusted(1, 1, -1, -1));
		}
		painter.setPen(bLast ? QColor(Qt::white) : COLOR_TEXT);
		const double value = std::floor(10*_attempts[i].percent+0.001)/10;
		painter.drawText(QRectF(x, area.bottom()-height-textHeight-2, step, textHeight), Qt::AlignCenter, QLocale().toString(value, 'f', value>=100 ? 0 : 1));
	}
}

SongCurveView::SongCurveView(QWidget* pParent):QWidget(pParent),
	_range(MIN_RANGE)
{
	setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
}

void SongCurveView::setReport(const SongReport& report)
{
	_report = report;
	double max = 0;
	for (const SongReport::Point& point : _report.points)
	{
		max = std::max(max, std::abs(point.timing.average));
	}
	_range = std::max(MIN_RANGE, int(std::ceil(max*1.6/10))*10);
	update();
}

QSize SongCurveView::sizeHint() const {return QSize(240, 140);}
QSize SongCurveView::minimumSizeHint() const {return QSize(160, 140);}

QRectF SongCurveView::getArea() const
{
	return QRectF(rect()).adjusted(10, 6, -10, -4);
}

double SongCurveView::getX(double time) const
{
	const QRectF& area = getArea();
	return area.left()+area.width()*std::max(0., std::min(1., time/std::max(1., _report.length)));
}

/**
 * The curve is at the top. The errors are below: one line for the missed notes and one line for the extra hits.
 */
void SongCurveView::paintEvent(QPaintEvent*)
{
	QPainter painter(this);
	painter.setRenderHint(QPainter::Antialiasing);
	painter.fillRect(rect(), EProPlot::COLOR_BACKGROUND);

	const QRectF area = getArea();
	const int textHeight = fontMetrics().height();
	const double errorHeight = 12;
	const QRectF curve = area.adjusted(0, 0, 0, -textHeight-2*errorHeight-8);
	const double scale = curve.height()/2/_range;
	const double center = curve.center().y();

	painter.fillRect(QRectF(curve.left(), center-ON_THE_BEAT*scale, curve.width(), 2*ON_THE_BEAT*scale), QColor(32, 58, 45));
	painter.setPen(QColor(200, 200, 200));
	painter.drawLine(QPointF(curve.left(), center), QPointF(curve.right(), center));

	// Average of the whole song: a dashed line, with its value at the top
	const QString averageText = getAverageText();
	if (!averageText.isEmpty())
	{
		const double average = _report.timing.average;
		const QColor color = std::abs(average)<=ON_THE_BEAT ? COLOR_GOOD : average<0 ? COLOR_EARLY : COLOR_LATE;
		const double y = center-std::max(-double(_range), std::min(double(_range), average))*scale;
		painter.setPen(QPen(color, 1, Qt::DashLine));
		painter.drawLine(QPointF(curve.left(), y), QPointF(curve.right(), y));
		const double margin = fontMetrics().horizontalAdvance(tr("+%1 ms").arg(_range)+"  ");
		const QRectF textRect = curve.adjusted(margin, 0, -margin, 0);
		if (fontMetrics().horizontalAdvance(averageText)<=textRect.width())
		{
			painter.setPen(color);
			painter.drawText(textRect, Qt::AlignHCenter|Qt::AlignTop, averageText);
		}
	}

	// Late at the top
	QPolygonF line;
	for (const SongReport::Point& point : _report.points)
	{
		line << QPointF(getX(point.time), center-point.timing.average*scale);
	}
	painter.setPen(QPen(COLOR_LATE, 2));
	painter.drawPolyline(line);
	painter.setPen(Qt::NoPen);
	for (size_t i=0; i<_report.points.size(); ++i)
	{
		const double average = _report.points[i].timing.average;
		painter.setBrush(std::abs(average)<=ON_THE_BEAT ? COLOR_GOOD : average<0 ? COLOR_EARLY : COLOR_LATE);
		painter.drawEllipse(line[int(i)], 3.5, 3.5);
	}
	painter.setPen(COLOR_LATE);
	painter.drawText(curve, Qt::AlignLeft|Qt::AlignTop, tr("Late"));
	painter.setPen(COLOR_EARLY);
	painter.drawText(curve, Qt::AlignLeft|Qt::AlignBottom, tr("Early"));
	painter.setPen(COLOR_TEXT);
	painter.drawText(curve, Qt::AlignRight|Qt::AlignTop, tr("+%1 ms").arg(_range));
	painter.drawText(curve, Qt::AlignRight|Qt::AlignBottom, tr("-%1 ms").arg(_range));

	const double missedTop = curve.bottom()+4;
	const double extraTop = missedTop+errorHeight+2;
	painter.setPen(Qt::NoPen);
	painter.setRenderHint(QPainter::Antialiasing, false);
	painter.fillRect(QRectF(area.left(), missedTop, area.width(), errorHeight), QColor(40, 45, 51));
	painter.fillRect(QRectF(area.left(), extraTop, area.width(), errorHeight), QColor(40, 45, 51));
	for (const SongReport::Error& error : _report.errors)
	{
		painter.fillRect(QRectF(getX(error.time)-1, error.bExtraHit ? extraTop : missedTop, 2, errorHeight), error.bExtraHit ? COLOR_EXTRA : COLOR_MISSED);
	}

	const QRectF bottom(area.left(), area.bottom()-textHeight, area.width(), textHeight);
	const QString missed = tr("Missed notes");
	painter.setPen(COLOR_MISSED);
	painter.drawText(bottom, Qt::AlignLeft|Qt::AlignVCenter, missed);
	painter.setPen(COLOR_EXTRA);
	painter.drawText(bottom.adjusted(fontMetrics().horizontalAdvance(missed+"   "), 0, 0, 0), Qt::AlignLeft|Qt::AlignVCenter, tr("Extra hits"));
	painter.setPen(COLOR_TEXT);
	painter.drawText(bottom, Qt::AlignRight|Qt::AlignVCenter, getTimeText(_report.length));
}

QString SongCurveView::getAverageText() const
{
	return _report.bDetailed && _report.timing.count>0 ? tr("Average: %1").arg(getTimingText(_report.timing.average).toLower()) : QString();
}

QString SongCurveView::getText(const QPoint& position) const
{
	const int DISTANCE = 4; // Pixels
	const QRectF& area = getArea();
	if (!_report.bDetailed || !area.adjusted(-DISTANCE, 0, DISTANCE, 0).contains(position))
	{
		return QString();
	}
	const double time = _report.length*std::max(0., std::min(1., (position.x()-area.left())/area.width()));
	QStringList lines;
	QString name;
	for (const SongReport::Part& part : _report.parts)
	{
		name = part.start<=time ? part.name : name;
	}
	lines << (name.isEmpty() ? getTimeText(time) : tr("%1, %2").arg(getTimeText(time), name));
	const QString averageText = getAverageText();
	if (!averageText.isEmpty())
	{
		lines << tr("%1 for the whole song").arg(averageText);
	}

	const int MAX_LINES = 8;
	for (const SongReport::Error& error : _report.errors)
	{
		if (std::abs(getX(error.time)-position.x())<=DISTANCE && lines.size()<MAX_LINES)
		{
			lines << (error.bExtraHit ? tr("Bar %1: extra hit, %2") : tr("Bar %1: missed note, %2")).arg(error.bar).arg(_report.getPadName(error.pad).toLower());
		}
	}
	return lines.join('\n');
}

bool SongCurveView::event(QEvent* pEvent)
{
	if (pEvent->type()==QEvent::ToolTip)
	{
		QHelpEvent* pHelpEvent = static_cast<QHelpEvent*>(pEvent);
		QToolTip::showText(pHelpEvent->globalPos(), getText(pHelpEvent->pos()), this);
		return true;
	}
	return QWidget::event(pEvent);
}

SongWidget::SongWidget(QWidget* pParent):QWidget(pParent),
	_play(0),
	_requestedPlay(-1),
	_ignoredCount(0),
	_reportIgnoredCount(-1),
	_bRequested(false),
	_bComparing(false),
	_bHardSpots(false),
	_pFlow(new ColumnFlow(this)),
	_pLayout(_pFlow->getLayout())
{
	const auto setFont = [](QLabel* pLabel, double size, bool bBold)
	{
		QFont font = pLabel->font();
		font.setPointSizeF(font.pointSizeF()*size);
		font.setBold(bBold);
		pLabel->setFont(font);
	};

	// Name of the song
	_pLabelSong = new QLabel(this);
	_pLabelSong->setObjectName("labelSongName");
	_pLabelSong->setWordWrap(true);
	_pLabelSong->setTextFormat(Qt::RichText);
	Songs::connectLinks(_pLabelSong, [this](const QString&) {emit signalSongClicked();});
	setFont(_pLabelSong, 1.2, true);
	const auto createButton = [this](const QString& name, Qt::ArrowType arrow, const QString& toolTip)
	{
		QToolButton* pButton = new QToolButton(this);
		pButton->setObjectName(name);
		pButton->setArrowType(arrow);
		pButton->setAutoRaise(true);
		pButton->setToolTip(toolTip);
		return pButton;
	};
	_pButtonPrevious = createButton("toolButtonPreviousSong", Qt::LeftArrow, tr("Song played before this one"));
	_pButtonNext = createButton("toolButtonNextSong", Qt::RightArrow, tr("Song played after this one"));
	connect(_pButtonPrevious, &QToolButton::clicked, this, [this]() {request(_play+1);});
	connect(_pButtonNext, &QToolButton::clicked, this, [this]() {request(_play-1);});
	_pLabelCover = new QLabel(this);
	_pLabelCover->setObjectName("labelSongCover");
	_pLabelCover->setFixedSize(COVER_SIZE, COVER_SIZE);
	_pLabelCover->setAlignment(Qt::AlignCenter);
	QHBoxLayout* pLayoutHeader = new QHBoxLayout();
	QVBoxLayout* pLayoutTexts = new QVBoxLayout();
	pLayoutHeader->addWidget(_pLabelCover, 0, Qt::AlignTop);
	pLayoutHeader->addLayout(pLayoutTexts, 1);
	_pLayout->addLayout(pLayoutHeader);
	QHBoxLayout* pLayoutSong = new QHBoxLayout();
	pLayoutSong->addWidget(_pLabelSong, 1);
	pLayoutSong->addWidget(_pButtonPrevious, 0, Qt::AlignTop);
	pLayoutSong->addWidget(_pButtonNext, 0, Qt::AlignTop);
	pLayoutTexts->addLayout(pLayoutSong);
	_pLabelMode = new QLabel(this);
	_pLabelMode->setObjectName("labelSongMode");
	_pLabelMode->setWordWrap(true);
	_pLabelInfo = new QLabel(this);
	_pLabelInfo->setObjectName("labelSongInfo");
	_pLabelInfo->setWordWrap(true);
	_pLabelInfo->setTextFormat(Qt::PlainText);
	_pLabelInfo->setToolTip(tr("Year of the song, and who has written its notes for the game"));
	pLayoutTexts->addWidget(_pLabelInfo);
	pLayoutTexts->addWidget(_pLabelMode);
	_pButtonScore = new QPushButton(tr("Full Score"), this);
	_pButtonScore->setObjectName("buttonSongScore");
	_pButtonScore->setToolTip(tr("Writes all the drums of the song: its parts, its tempo, and the repeats. The score is added to My Scores, in the folder My Songs"));
	connect(_pButtonScore, &QPushButton::clicked, this, [this]() {emit signalScore();});
	pLayoutTexts->addWidget(_pButtonScore, 0, Qt::AlignLeft);
	pLayoutTexts->addStretch(1);

	// Result
	_pLabelPercent = new QLabel(this);
	_pLabelPercent->setObjectName("labelSongPercent");
	setFont(_pLabelPercent, 2.4, true);
	_pLabelStars = new QLabel(this);
	_pLabelStars->setObjectName("labelSongStars");
	setFont(_pLabelStars, 1.5, false);
	_pLabelRecord = new QLabel(this);
	_pLabelRecord->setObjectName("labelSongRecord");
	_pLabelRecord->setWordWrap(true);
	QHBoxLayout* pLayoutResult = new QHBoxLayout();
	pLayoutResult->addWidget(_pLabelPercent);
	pLayoutResult->addWidget(_pLabelStars);
	pLayoutResult->addWidget(_pLabelRecord, 1);
	_pLayout->addLayout(pLayoutResult);

	_pCards = new QWidget(this);
	QGridLayout* pLayoutCards = new QGridLayout(_pCards);
	pLayoutCards->setContentsMargins(0, 0, 0, 0);
	const QStringList names = {tr("Right notes"), tr("Extra hits"), tr("Longest streak"), tr("Regularity")};
	const QStringList toolTips = {tr("Hits which have their note"), tr("Hits without a note: they break the streak"), tr("Greatest count of right notes in a row"),
		tr("About two thirds of the hits are within this distance of your average. The smaller it is, the more regular you are")};
	const QStringList objectNames = {"labelSongNotes", "labelSongExtraHits", "labelSongStreak", "labelSongRegularity"};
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
		setFont(pValue, 1.25, true);
		pLayoutCard->addWidget(pValue);
		_values.push_back(pValue);
		pLayoutCards->addWidget(pFrame, i/2, i%2);
	}
	_pLayout->addWidget(_pCards);

	_pAdvice = new AdviceFrame(this);
	_pAdvice->setObjectName("songAdvice");
	QVBoxLayout* pLayoutAdvice = new QVBoxLayout(_pAdvice);
	pLayoutAdvice->setContentsMargins(11, 6, 8, 6);
	QLabel* pTitleAdvice = new QLabel(tr("To work on"), _pAdvice);
	setFont(pTitleAdvice, 1, true);
	pLayoutAdvice->addWidget(pTitleAdvice);
	_pLayoutPassages = new QGridLayout();
	_pLayoutPassages->setColumnStretch(0, 1);
	pLayoutAdvice->addLayout(_pLayoutPassages);
	_pLabelAdvice = new QLabel(_pAdvice);
	_pLabelAdvice->setObjectName("labelSongAdvice");
	_pLabelAdvice->setWordWrap(true);
	_pLabelAdvice->setTextFormat(Qt::PlainText);
	pLayoutAdvice->addWidget(_pLabelAdvice);
	_pFlow->addBreak();
	_pLayout->addWidget(_pAdvice);

	_pTitleCurve = addTitle(tr("Early or late, from the beginning to the end"));
	_pCurve = new SongCurveView(this);
	_pCurve->setObjectName("songCurve");
	_pLayout->addWidget(_pCurve);

	_pTitleAttempts = addTitle(tr("Your last attempts, in percent"));
	_pAttempts = new SongAttemptsView(this);
	_pAttempts->setObjectName("songAttempts");
	_pLayout->addWidget(_pAttempts);
	connect(_pAttempts, &SongAttemptsView::signalClicked, this, [this](int index)
	{
		const std::vector<SongResult::Attempt>& attempts = _report.result.attempts;
		if (_report.bDetailed && index>=0 && index<int(attempts.size()))
		{
			const QString& key = attempts[size_t(index)].key;
			compare(index+1==int(attempts.size()) || key==_comparisonKey ? QString() : key);
		}
	});

	// Bars missed in most of the attempts
	_pHardSpots = new HardSpotsFrame(this);
	_pHardSpots->setObjectName("songHardSpots");
	_pHardSpots->setToolTip(tr("The bars with a missed note or an extra hit in at least two thirds of your last attempts of this song, the ones missed the most often first"));
	QVBoxLayout* pLayoutHardSpots = new QVBoxLayout(_pHardSpots);
	pLayoutHardSpots->setContentsMargins(11, 6, 8, 6);
	QLabel* pTitleHardSpots = new QLabel(tr("Hard spots"), _pHardSpots);
	setFont(pTitleHardSpots, 1, true);
	pLayoutHardSpots->addWidget(pTitleHardSpots);
	_pLabelHardSpots = new QLabel(_pHardSpots);
	_pLabelHardSpots->setObjectName("labelSongHardSpots");
	_pLabelHardSpots->setWordWrap(true);
	_pLabelHardSpots->setTextFormat(Qt::PlainText);
	pLayoutHardSpots->addWidget(_pLabelHardSpots);
	_pBarStrip = new SongBarStrip(_pHardSpots);
	_pBarStrip->setObjectName("songBarStrip");
	pLayoutHardSpots->addWidget(_pBarStrip);
	_pLayoutHardSpots = new QGridLayout();
	_pLayoutHardSpots->setColumnStretch(0, 1);
	pLayoutHardSpots->addLayout(_pLayoutHardSpots);
	_pFlow->addBreak();
	_pLayout->addWidget(_pHardSpots);

	// Comparison with an older attempt
	_pLabelCompare = new QLabel(tr("Compare with"), this);
	_pComboCompare = new QComboBox(this);
	_pComboCompare->setObjectName("comboBoxSongCompare");
	_pComboCompare->setToolTip(tr("Another attempt of this song: what is better and what is worse since it, in the whole song, in its bars, on each pad and in each part"));
	connect(_pComboCompare, &QComboBox::activated, this, [this](int index) {compare(_pComboCompare->itemData(index).toString());});
	QHBoxLayout* pLayoutCompare = new QHBoxLayout();
	pLayoutCompare->addWidget(_pLabelCompare);
	pLayoutCompare->addWidget(_pComboCompare, 1);
	_pFlow->addBreak();
	_pLayout->addLayout(pLayoutCompare);
	_pComparison = new ComparisonFrame(this);
	_pComparison->setObjectName("songComparison");
	QVBoxLayout* pLayoutComparison = new QVBoxLayout(_pComparison);
	pLayoutComparison->setContentsMargins(11, 6, 8, 6);
	_pLabelComparison = new QLabel(_pComparison);
	_pLabelComparison->setObjectName("labelSongComparison");
	_pLabelComparison->setWordWrap(true);
	_pLabelComparison->setTextFormat(Qt::PlainText);
	pLayoutComparison->addWidget(_pLabelComparison);
	_pLayoutChanges = new QGridLayout();
	_pLayoutChanges->setColumnStretch(0, 1);
	pLayoutComparison->addLayout(_pLayoutChanges);
	_pLayout->addWidget(_pComparison);

	_pTitlePads = addTitle(tr("Pads"));
	_pTreePads = createTree("treeSongPads", {tr("Pad"), tr("Right notes"), tr("Extra"), tr("Average"), tr("Regularity")}, this);
	_pLayout->addWidget(_pTreePads);
	_pTitleParts = addTitle(tr("Parts of the song"));
	_pTreeParts = createTree("treeSongParts", {tr("Part"), tr("Right notes"), tr("Extra"), tr("Average"), tr("Regularity")}, this);
	_pLayout->addWidget(_pTreeParts);

	_pLabelDetails = new QLabel(this);
	_pLabelDetails->setObjectName("labelSongDetails");
	_pLabelDetails->setWordWrap(true);
	_pLabelDetails->setTextFormat(Qt::PlainText);
	_pLayout->addWidget(_pLabelDetails);
	_pLayout->addStretch(1);
	updateReport();
}

QLabel* SongWidget::addTitle(const QString& text)
{
	QLabel* pLabel = new QLabel(text, this);
	QFont font = pLabel->font();
	font.setBold(true);
	pLabel->setFont(font);
	pLabel->setWordWrap(true);
	pLabel->setContentsMargins(0, 6, 0, 0);
	_pFlow->addBreak(true);
	_pLayout->addWidget(pLabel);
	return pLabel;
}

void SongWidget::onSong()
{
	_ignoredCount = 0;
}

void SongWidget::onHitIgnored(const MidiMessage& message)
{
	_ignoredCount += message.isNoteOnMsg() && message.getValue()>0;
}

/**
 * The files of YARG are only read when the user needs them.
 */
void SongWidget::showEvent(QShowEvent* pEvent)
{
	QWidget::showEvent(pEvent);
	if (!_bRequested && !_report.isValid())
	{
		request(0);
	}
}

void SongWidget::request(int play)
{
	_bRequested = true;
	_requestedPlay = play;
	_requestedKey.clear();
	updateReport();
	emit signalReportRequested(play);
}

void SongWidget::request(const SongResult& result)
{
	_bRequested = true;
	_requestedPlay = 0;
	_requestedKey = result.getKey();
	updateReport();
	emit signalResultRequested(result);
}

void SongWidget::setReport(const SongReport& report, int play, const QString& key)
{
	if (play>=0 && (_requestedPlay<0 || key!=_requestedKey || (key.isEmpty() && play!=_requestedPlay)))
	{
		return; // Too late, another one is expected
	}
	_requestedPlay = -1;
	_requestedKey.clear();
	if (play>0 && !report.isValid())
	{
		_pButtonPrevious->setEnabled(false); // No older song: the same one stays displayed
		updateReport();
		return;
	}
	_report = report;
	_play = std::max(0, play);
	_reportIgnoredCount = play<0 ? _ignoredCount : -1;
	_pButtonPrevious->setEnabled(true);
	updateAttempts();
	_hardSpots = SongHardSpots();
	_hardSpotsKey = _report.result.getKey();
	QStringList olderKeys;
	for (size_t i=0; i+1<_report.result.attempts.size() && _report.bDetailed; ++i)
	{
		if (!_report.result.attempts[i].key.isEmpty())
		{
			olderKeys << _report.result.attempts[i].key;
		}
	}
	_bHardSpots = !olderKeys.isEmpty();
	updateReport();
	emit signalReport();
	if (_bComparing)
	{
		emit signalComparisonRequested(_comparisonKey);
	}
	if (_bHardSpots)
	{
		emit signalHardSpotsRequested(olderKeys, _report.songPath);
	}
}

void SongWidget::setHardSpots(const std::vector<SongReport>& older, const QString& key)
{
	if (!_bHardSpots || key!=_hardSpotsKey || key!=_report.result.getKey())
	{
		return; // Too late: another song
	}
	_bHardSpots = false;
	_hardSpots = SongHardSpots::create(older, _report);
	updateReport();
}

/// One line and one button for each group of bars
void SongWidget::updateHardSpots()
{
	while (QLayoutItem* pItem = _pLayoutHardSpots->takeAt(0))
	{
		pItem->widget()->hide();
		pItem->widget()->deleteLater(); // The button can be the one which was clicked
		delete pItem;
	}
	const bool bVisible = _report.isValid() && _report.bDetailed && (_bHardSpots || _hardSpots.attemptCount>=SongHardSpots::MIN_ATTEMPTS);
	_pHardSpots->setVisible(bVisible);
	_pBarStrip->setVisible(bVisible && !_bHardSpots && !_hardSpots.barCounts.empty());
	if (!bVisible)
	{
		return;
	}
	if (_bHardSpots)
	{
		_pLabelHardSpots->setText(tr("Reading your other attempts..."));
		return;
	}
	_pLabelHardSpots->setText(_hardSpots.getSummary());
	_pBarStrip->setHardSpots(_hardSpots);
	for (const SongHardSpots::Spot& spot : _hardSpots.spots)
	{
		const int row = _pLayoutHardSpots->rowCount();
		const int firstBar = spot.firstBar;
		const int lastBar = std::min(spot.lastBar, firstBar+SongPassage::MAX_BARS-1);
		QLabel* pLabel = new QLabel(_hardSpots.getText(spot), _pHardSpots);
		pLabel->setObjectName("labelSongHardSpot");
		pLabel->setTextFormat(Qt::PlainText);
		pLabel->setWordWrap(true);
		_pLayoutHardSpots->addWidget(pLabel, row, 0);
		addBarButtons(_pLayoutHardSpots, row, firstBar, lastBar, "HardSpot");
	}
}

/**
 * The older attempts of the song in the list. The comparison stays with the same attempt when the song is played again:
 * it is read again, because the report has changed.
 */
void SongWidget::updateAttempts()
{
	const std::vector<SongResult::Attempt>& attempts = _report.result.attempts;
	_pComboCompare->clear();
	_pComboCompare->addItem(tr("Nothing"), QString());
	for (size_t i=attempts.size(); i-->0 && _report.bDetailed;)
	{
		if (i+1<attempts.size() && !attempts[i].key.isEmpty())
		{
			_pComboCompare->addItem(getAttemptText(attempts[i]), attempts[i].key);
		}
	}
	const int index = _comparisonKey.isEmpty() ? -1 : _pComboCompare->findData(_comparisonKey);
	_comparison = SongComparison();
	_comparisonKey = index>0 ? _comparisonKey : QString();
	_comparedKey = _report.result.getKey();
	_bComparing = index>0;
	_pComboCompare->setCurrentIndex(std::max(0, index));
}

void SongWidget::compare(const QString& key)
{
	const int index = _pComboCompare->findData(key);
	if (!key.isEmpty() && index<=0)
	{
		return; // Not an older attempt of this song
	}
	_comparison = SongComparison();
	_comparisonKey = key;
	_comparedKey = _report.result.getKey();
	_bComparing = !key.isEmpty();
	_pComboCompare->setCurrentIndex(std::max(0, index));
	updateReport();
	if (_bComparing)
	{
		emit signalComparisonRequested(key);
	}
}

void SongWidget::setComparison(const SongReport& before, const QString& key)
{
	if (!_bComparing || key!=_comparisonKey || _comparedKey!=_report.result.getKey())
	{
		return; // Too late: another attempt or another song
	}
	_bComparing = false;
	_comparison = SongComparison::create(before, _report);
	updateReport();
}

/// What has changed since the other attempt, and the bars: the ones which are worse have a button to work on them
void SongWidget::updateComparison()
{
	while (QLayoutItem* pItem = _pLayoutChanges->takeAt(0))
	{
		pItem->widget()->hide();
		pItem->widget()->deleteLater(); // The button can be the one which was clicked
		delete pItem;
	}
	const std::vector<SongResult::Attempt>& attempts = _report.result.attempts;
	const bool bPossible = _report.isValid() && _report.bDetailed && _pComboCompare->count()>1;
	_pLabelCompare->setVisible(bPossible);
	_pComboCompare->setVisible(bPossible);
	_pAttempts->setComparable(bPossible);
	const bool bCompared = bPossible && !_comparisonKey.isEmpty();
	_pComparison->setVisible(bCompared);
	const auto itAttempt = std::find_if(attempts.begin(), attempts.end(), [this](const SongResult::Attempt& attempt) {return attempt.key==_comparisonKey;});
	_pAttempts->setCompared(bCompared && itAttempt!=attempts.end() ? int(itAttempt-attempts.begin()) : -1);
	if (!bCompared)
	{
		return;
	}
	if (!_comparison.isValid())
	{
		_pLabelComparison->setText(_bComparing ? tr("Reading the other attempt...") : _comparison.problem);
		return;
	}

	_pLabelComparison->setText(_comparison.getSummary().join('\n'));
	const auto addTitle = [this](const QString& text, const QColor& color)
	{
		QLabel* pLabel = new QLabel(QString("<b style=\"color:%1\">%2</b>").arg(color.name(), text.toHtmlEscaped()), _pComparison);
		_pLayoutChanges->addWidget(pLabel, _pLayoutChanges->rowCount(), 0, 1, BAR_COLUMN_COUNT);
	};
	const auto addBars = [this](const SongComparison::Change& change, bool bPractice)
	{
		const int row = _pLayoutChanges->rowCount();
		QLabel* pLabel = new QLabel(SongComparison::getBarsText(change), _pComparison);
		pLabel->setObjectName("labelSongChange");
		pLabel->setTextFormat(Qt::PlainText);
		pLabel->setWordWrap(true);
		_pLayoutChanges->addWidget(pLabel, row, 0, 1, bPractice ? 1 : BAR_COLUMN_COUNT);
		if (bPractice)
		{
			const int firstBar = change.firstBar;
			const int lastBar = std::min(change.lastBar, firstBar+SongPassage::MAX_BARS-1);
			addBarButtons(_pLayoutChanges, row, firstBar, lastBar, "Change");
		}
	};
	if (!_comparison.better.empty())
	{
		addTitle(tr("Better"), COLOR_GOOD);
		for (const SongComparison::Change& change : _comparison.better)
		{
			addBars(change, false);
		}
	}
	if (!_comparison.worse.empty())
	{
		addTitle(tr("Worse"), COLOR_EARLY);
		for (const SongComparison::Change& change : _comparison.worse)
		{
			addBars(change, true);
		}
	}
	if (_comparison.better.empty() && _comparison.worse.empty())
	{
		QLabel* pLabel = new QLabel(tr("No bar has changed by more than one error."), _pComparison);
		pLabel->setWordWrap(true);
		_pLayoutChanges->addWidget(pLabel, _pLayoutChanges->rowCount(), 0, 1, BAR_COLUMN_COUNT);
	}
}

/// To read some bars, or to work on them. @param szName End of the names of the buttons
void SongWidget::addBarButtons(QGridLayout* pLayout, int row, int firstBar, int lastBar, const char* szName)
{
	QWidget* pParent = pLayout->parentWidget();
	QPushButton* pButtonScore = new QPushButton(tr("Show Score"), pParent);
	pButtonScore->setObjectName(QString("buttonSongBars")+szName);
	pButtonScore->setToolTip(tr("Only shows the score of these bars, at the tempo of the song: nothing is added to My Scores"));
	connect(pButtonScore, &QPushButton::clicked, this, [this, firstBar, lastBar]() {emit signalBars(firstBar, lastBar);});
	pLayout->addWidget(pButtonScore, row, 1);
	QPushButton* pButton = new QPushButton(tr("Practice"), pParent);
	pButton->setObjectName(QString("buttonSongPractice")+szName);
	pButton->setToolTip(tr("Adds the score of these bars to My Scores, in the folder My Songs: the hands only, then with the feet, then with the bars around them at the tempo of the song"));
	connect(pButton, &QPushButton::clicked, this, [this, firstBar, lastBar]() {emit signalPractice(firstBar, lastBar);});
	pLayout->addWidget(pButton, row, 2);
}

/// One line and its buttons for each of the hardest bars
void SongWidget::updatePassages()
{
	while (QLayoutItem* pItem = _pLayoutPassages->takeAt(0))
	{
		pItem->widget()->hide();
		pItem->widget()->deleteLater(); // The button can be the one which was clicked
		delete pItem;
	}
	for (const SongReport::Passage& passage : _report.passages)
	{
		const int row = _pLayoutPassages->rowCount();
		const int firstBar = passage.firstBar;
		const int lastBar = passage.lastBar;
		QLabel* pLabel = new QLabel(QString("%1\n%2").arg(SongReport::getBarsText(firstBar, lastBar, passage.part), SongReport::getErrorText(passage)), _pAdvice);
		pLabel->setObjectName("labelSongPassage");
		pLabel->setTextFormat(Qt::PlainText);
		pLabel->setWordWrap(true);
		_pLayoutPassages->addWidget(pLabel, row, 0);
		addBarButtons(_pLayoutPassages, row, firstBar, lastBar, "");
	}
}

void SongWidget::updateReport()
{
	const SongResult& result = _report.result;
	const bool bValid = _report.isValid();
	const bool bDetailed = _report.bDetailed;
	const bool bWaiting = _requestedPlay>=0;
	for (QWidget* pWidget : std::initializer_list<QWidget*>({_pLabelMode, _pLabelPercent, _pLabelStars, _pLabelRecord, _pCards, _pButtonPrevious, _pButtonNext}))
	{
		pWidget->setVisible(bValid);
	}
	for (QWidget* pWidget : std::initializer_list<QWidget*>({_pTitleCurve, _pCurve, _pTitlePads, _pTreePads, _pTitleParts, _pTreeParts, _pAdvice}))
	{
		pWidget->setVisible(bValid && bDetailed);
	}
	_pTitleAttempts->setVisible(bValid && result.attempts.size()>1);
	_pAttempts->setVisible(bValid && result.attempts.size()>1);
	_pButtonNext->setEnabled(_play>0);
	if (bValid)
	{
		_pAttempts->setAttempts(result.attempts); // Before the comparison, which frames one of them
	}
	updateComparison();
	updateHardSpots();
	if (!bValid)
	{
		_pLabelCover->hide();
		_pLabelInfo->hide();
		_pButtonScore->hide();
		_pLabelSong->setText(bWaiting ? tr("Reading the last song...") : tr("No song yet"));
		_pLabelDetails->setText(bWaiting ? QString() : tr("Play a song in YARG until its end: your missed notes, your extra hits and the bars to work on are displayed here. "
			"The songs played slower than 100 % are not saved by YARG."));
		return;
	}

	const QImage& cover = _report.info.cover;
	_pLabelCover->setVisible(!cover.isNull());
	if (!cover.isNull())
	{
		const double ratio = devicePixelRatioF();
		QPixmap pixmap = QPixmap::fromImage(cover.scaled(QSize(COVER_SIZE, COVER_SIZE)*ratio, Qt::KeepAspectRatio, Qt::SmoothTransformation));
		pixmap.setDevicePixelRatio(ratio);
		_pLabelCover->setPixmap(pixmap);
	}
	const QString& name = _report.getCharter();
	const QString charter = name.isEmpty() ? QString() : tr("charter: %1").arg(name);
	const QString info = _report.info.year+(_report.info.year.isEmpty() || charter.isEmpty() ? "" : ", ")+charter;
	QStringList lines = {_report.info.album.simplified(), info.left(1).toUpper()+info.mid(1)};
	lines.removeAll(QString());
	_pLabelInfo->setText(lines.join('\n'));
	_pLabelInfo->setVisible(!lines.isEmpty());
	_pButtonScore->setVisible(bDetailed && !_report.songPath.isEmpty());

	_pLabelSong->setText(Songs::toLink(result.song, result.song, result.song));
	QStringList mode(result.getModeText());
	if (result.date.isValid())
	{
		mode << QLocale().toString(result.date, QLocale::ShortFormat);
	}
	mode.removeAll(QString());
	_pLabelMode->setText(mode.join(", "));
	_pLabelPercent->setText(getPercentText(result.percent));
	const int stars = std::max(0, std::min(STAR_COUNT, result.stars));
	// As in YARG, the stars are gold only for the gold stars: the others have the colour of the text
	const QString filled(stars, QChar(0x2605));
	_pLabelStars->setText((result.stars>=GOLD_STARS ? QString("<span style=\"color:%1\">%2</span>").arg(GOLD_COLOR, filled) : filled)
		+QString("<span style=\"color:gray\">%1</span>").arg(QString(STAR_COUNT-stars, QChar(0x2606))));
	_pLabelStars->setToolTip(result.stars>=GOLD_STARS ? tr("Gold stars") : QString());

	const double difference = result.percent-result.previousBest;
	QString record;
	if (result.previousBest>=0 && difference>0.005)
	{
		record = QString("<span style=\"color:%1\">%2</span>").arg(COLOR_GOOD.name(), tr("New record: +%1 %").arg(QLocale().toString(difference, 'f', difference<0.1 ? 2 : 1)));
	}
	else if (result.previousBest>=0)
	{
		record = tr("Your record: %1").arg(getPercentText(result.previousBest));
	}
	_pLabelRecord->setText(result.bFullCombo ? record+(record.isEmpty() ? "" : "<br>")+tr("Full combo") : record);

	_values[CARD_NOTES]->setText(QString("%1 / %2").arg(result.rightCount).arg(result.noteCount));
	_values[CARD_EXTRA]->setText(result.extraHitCount>=0 ? QString::number(result.extraHitCount) : QString("?"));
	_values[CARD_STREAK]->setText(bDetailed ? QString::number(_report.longestStreak) : QString("?"));
	_values[CARD_REGULARITY]->setText(bDetailed ? QString("\xC2\xB1 %1 ms").arg(qRound(_report.timing.deviation)) : QString("?"));

	QStringList details;
	if (bDetailed)
	{
		_pCurve->setReport(_report);
		updatePassages();
		const QStringList& advice = _report.getAdvice(false);
		_pLabelAdvice->setText(advice.isEmpty() && _report.passages.empty() ? tr("Nothing special: your errors are isolated.") : advice.join('\n'));
		_pLabelAdvice->setVisible(!_pLabelAdvice->text().isEmpty());

		_pTreePads->clear();
		for (const SongReport::Pad& pad : _report.pads)
		{
			QPixmap pixmap(12, 12);
			pixmap.fill(SongReport::getPadColor(pad.pad, _report.mode==SongChart::FIVE_LANES));
			addRow(_pTreePads, _report.getPadName(pad.pad), pad, _comparison.isValid() ? _comparison.findPad(pad.pad) : nullptr)->setIcon(0, QIcon(pixmap));
		}
		adjustHeight(_pTreePads);
		_pTreeParts->clear();
		for (const SongReport::Part& part : _report.parts)
		{
			addRow(_pTreeParts, part.name.isEmpty() ? tr("Beginning") : part.name, part, _comparison.isValid() ? _comparison.findPart(part) : nullptr);
		}
		adjustHeight(_pTreeParts);
		const bool bParts = _report.parts.size()>1;
		_pTitleParts->setVisible(bParts);
		_pTreeParts->setVisible(bParts);
	}
	else
	{
		details << tr("No details for this song. %1").arg(_report.problem);
	}
	if (_reportIgnoredCount>0)
	{
		details << (_reportIgnoredCount==1 ? tr("False hits removed by eProDrums: 1.") : tr("False hits removed by eProDrums: %1.").arg(_reportIgnoredCount));
	}
	if (bWaiting)
	{
		details << tr("Reading another song...");
	}
	_pLabelDetails->setText(details.join("\n"));
	_pLabelDetails->setVisible(!details.isEmpty());
}
