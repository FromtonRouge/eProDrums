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

#include "ExerciseReportView.h"
#include "Icons.h"
#include "Pad.h"

#include <QtCore/QEvent>
#include <QtGui/QPainter>
#include <QtGui/QPainterPath>
#include <QtWidgets/QGridLayout>
#include <QtWidgets/QHBoxLayout>
#include <QtWidgets/QLabel>
#include <QtWidgets/QPushButton>
#include <QtWidgets/QToolButton>
#include <QtWidgets/QVBoxLayout>

#include <algorithm>
#include <cmath>

namespace
{
	const int MAX_ATTEMPTS(8);
	const int CELL_SPACE(4);
	const double GOOD_BAR(0.9);
	const double LATE(20);			// ms
	const double IRREGULAR(35);		// ms

	/// Every part of a widget with a label above
	QVBoxLayout* createSection(QWidget* pSection, const QString& title)
	{
		QVBoxLayout* pLayout = new QVBoxLayout(pSection);
		pLayout->setContentsMargins(0, 0, 0, 0);
		pLayout->setSpacing(4);
		QLabel* pLabel = new QLabel("<b>"+title+"</b>", pSection);
		pLayout->addWidget(pLabel);
		return pLayout;
	}

	QString toHtmlColor(ExerciseReport::Grade grade, const QString& text)
	{
		return QString("<span style=\"color:%1\">%2</span>").arg(ExerciseReportView::getColor(grade).name(), text);
	}
}

/**
 * One cell for each bar, on several lines if there are many.
 */
class ExerciseReportView::BarStrip : public QWidget
{
public:
	explicit BarStrip(QWidget* pParent): QWidget(pParent)
	{
		QSizePolicy policy(QSizePolicy::Expanding, QSizePolicy::Fixed);
		policy.setHeightForWidth(true);
		setSizePolicy(policy);
	}

	void setBars(const std::vector<ExerciseReport::Bar>& newBars)
	{
		bars = newBars;
		updateGeometry();
		update();
	}

	virtual bool hasHeightForWidth() const {return true;}
	virtual int heightForWidth(int width) const
	{
		const int columns = getColumnCount(width);
		const int lines = std::max(1, (int(bars.size())+columns-1)/columns);
		return lines*(getCellHeight()+CELL_SPACE)-CELL_SPACE;
	}
	virtual QSize sizeHint() const {return QSize(400, heightForWidth(400));}

protected:
	virtual void paintEvent(QPaintEvent*)
	{
		QPainter painter(this);
		painter.setRenderHint(QPainter::Antialiasing);
		const int columns = getColumnCount(width());
		const double cellWidth = double(width()+CELL_SPACE)/std::min(columns, std::max(1, int(bars.size())))-CELL_SPACE;
		QFont small = font();
		small.setPointSizeF(font().pointSizeF()*0.8);
		QFont big = font();
		big.setBold(true);
		for (size_t i=0; i<bars.size(); ++i)
		{
			const ExerciseReport::Bar& bar = bars[i];
			const QRectF cell(int(i)%columns*(cellWidth+CELL_SPACE)+0.5, int(i)/columns*(getCellHeight()+CELL_SPACE)+0.5, cellWidth-1, getCellHeight()-1);
			const double share = double(bar.right)/std::max(1, bar.count);
			QColor color = getColor(share>=GOOD_BAR ? ExerciseReport::DONE : 100*share>=ExerciseReport::MIN_ALMOST ? ExerciseReport::ALMOST : ExerciseReport::TO_WORK_ON);
			painter.setPen(color);
			color.setAlpha(50);
			painter.setBrush(color);
			painter.drawRoundedRect(cell, 4, 4);
			painter.setPen(palette().color(QPalette::WindowText));
			painter.setFont(big);
			painter.drawText(cell.adjusted(0, 2, 0, -cell.height()*0.42), Qt::AlignCenter, QString("%1/%2").arg(bar.right).arg(bar.count));
			painter.setFont(small);
			painter.drawText(cell.adjusted(0, cell.height()*0.55, 0, -1), Qt::AlignCenter, QString::number(bar.number));
		}
	}

private:
	int getCellHeight() const {return fontMetrics().height()*2+4;}
	int getColumnCount(int width) const {return std::max(1, (width+CELL_SPACE)/(fontMetrics().horizontalAdvance("00/00")+14+CELL_SPACE));}

private:
	std::vector<ExerciseReport::Bar> bars;
};

/**
 * Last attempts: result, with the tempo under it.
 */
class ExerciseReportView::AttemptChart : public QWidget
{
public:
	explicit AttemptChart(QWidget* pParent): QWidget(pParent) {setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Expanding);}

	void setAttempts(const std::vector<Statistics::Attempt>& newAttempts, const ExerciseGoal& newGoal)
	{
		attempts.assign(newAttempts.end()-std::min(newAttempts.size(), size_t(MAX_ATTEMPTS)), newAttempts.end());
		goal = newGoal;
		updateGeometry();
		update();
	}

	virtual QSize sizeHint() const {return QSize(MAX_ATTEMPTS*getColumnWidth(), fontMetrics().height()*5);}
	virtual QSize minimumSizeHint() const {return QSize(4*getColumnWidth(), fontMetrics().height()*4);}

protected:
	virtual void paintEvent(QPaintEvent*)
	{
		QPainter painter(this);
		const int line = fontMetrics().height();
		const int columnWidth = getColumnWidth();
		const int chartHeight = height()-2*line;
		const size_t count = std::min(attempts.size(), size_t(std::max(1, width()/columnWidth)));
		for (size_t i=0; i<count; ++i)
		{
			const Statistics::Attempt& attempt = attempts[attempts.size()-count+i];
			const int percent = attempt.played.getPercent();
			const int barHeight = std::max(2, chartHeight*percent/100);
			const QRect column(int(i)*columnWidth, 0, columnWidth, height());
			const QRect bar(column.left()+4, line+chartHeight-barHeight, columnWidth-8, barHeight);
			painter.fillRect(bar, getColor(ExerciseReport::getGrade(goal, attempt.played)));
			painter.setPen(palette().color(QPalette::WindowText));
			painter.drawText(QRect(column.left(), bar.top()-line, columnWidth, line), Qt::AlignCenter, QString::number(percent));
			painter.setPen(palette().color(QPalette::PlaceholderText));
			painter.drawText(QRect(column.left(), height()-line, columnWidth, line), Qt::AlignCenter, QString::number(qRound(attempt.played.tempo)));
		}
	}

private:
	int getColumnWidth() const {return fontMetrics().horizontalAdvance("100")+16;}

private:
	std::vector<Statistics::Attempt>	attempts;
	ExerciseGoal						goal;
};

ExerciseReportView::ExerciseReportView(QWidget* pParent): QFrame(pParent),
	_bReady(false),
	_bTab(false),
	_tabTempo(0)
{
	setObjectName("exerciseReport");
	setFrameShape(QFrame::StyledPanel);
	setAutoFillBackground(true);
	QVBoxLayout* pLayout = new QVBoxLayout(this);
	pLayout->setContentsMargins(14, 10, 14, 10);

	QHBoxLayout* pTop = new QHBoxLayout;
	pTop->setSpacing(16);
	_pLabelPercent = new QLabel(this);
	_pLabelPercent->setObjectName("labelReportPercent");
	pTop->addWidget(_pLabelPercent);
	QVBoxLayout* pTexts = new QVBoxLayout;
	pTexts->setSpacing(2);
	_pLabelVerdict = new QLabel(this);
	_pLabelVerdict->setObjectName("labelReportVerdict");
	_pLabelVerdict->setWordWrap(true);
	pTexts->addWidget(_pLabelVerdict);
	_pLabelText = new QLabel(this);
	_pLabelText->setObjectName("labelReportText");
	_pLabelText->setTextFormat(Qt::PlainText);
	_pLabelText->setWordWrap(true);
	pTexts->addWidget(_pLabelText);
	pTop->addLayout(pTexts, 1);
	QToolButton* pButtonClose = new QToolButton(this);
	pButtonClose->setObjectName("buttonCloseReport");
	pButtonClose->setIcon(Icons::get(Icons::CLOSE));
	pButtonClose->setToolTip(tr("Close the report"));
	pButtonClose->setAutoRaise(true);
	pButtonClose->setFocusPolicy(Qt::NoFocus);
	connect(pButtonClose, &QToolButton::clicked, this, &ExerciseReportView::signalClosed);
	pTop->addWidget(pButtonClose, 0, Qt::AlignTop);
	pLayout->addLayout(pTop);

	_pBars = new QWidget(this);
	_pBarStrip = new BarStrip(_pBars);
	createSection(_pBars, tr("Bar by bar"))->addWidget(_pBarStrip);
	pLayout->addWidget(_pBars);

	_pDetails = new QWidget(this);
	QHBoxLayout* pDetails = new QHBoxLayout(_pDetails);
	pDetails->setContentsMargins(0, 0, 0, 0);
	pDetails->setSpacing(24);
	QWidget* pPads = new QWidget(_pDetails);
	QVBoxLayout* pPadsLayout = createSection(pPads, tr("Pads"));
	_pPads = new QGridLayout;
	_pPads->setHorizontalSpacing(18);
	_pPads->setVerticalSpacing(2);
	pPadsLayout->addLayout(_pPads);
	_pLabelErrors = new QLabel(pPads);
	_pLabelErrors->setObjectName("labelReportErrors");
	_pLabelErrors->setWordWrap(true);
	pPadsLayout->addWidget(_pLabelErrors);
	pPadsLayout->addStretch(1);
	pDetails->addWidget(pPads, 3);
	_pAttempts = new QWidget(_pDetails);
	_pAttemptChart = new AttemptChart(_pAttempts);
	_pAttemptChart->setToolTip(tr("Right notes in %, and tempo in bpm"));
	createSection(_pAttempts, tr("Your last attempts"))->addWidget(_pAttemptChart, 1);
	pDetails->addWidget(_pAttempts, 2);
	pLayout->addWidget(_pDetails);

	_pLabelAdvice = new QLabel(this);
	_pLabelAdvice->setObjectName("labelReportAdvice");
	_pLabelAdvice->setWordWrap(true);
	pLayout->addWidget(_pLabelAdvice);

	QHBoxLayout* pButtons = new QHBoxLayout;
	const auto addButton = [this, pButtons](const char* pName, Icons::Type icon, void (ExerciseReportView::*pSignal)())
	{
		QPushButton* pButton = new QPushButton(Icons::get(icon), QString(), this);
		pButton->setObjectName(pName);
		pButton->setFocusPolicy(Qt::NoFocus); // Space plays the exercise on the full screen
		connect(pButton, &QPushButton::clicked, this, pSignal);
		pButtons->addWidget(pButton);
		return pButton;
	};
	_pButtonWork = addButton("buttonReportWork", Icons::SESSION_REPLAY, &ExerciseReportView::signalWork);
	_pButtonAgain = addButton("buttonReportAgain", Icons::PLAY, &ExerciseReportView::signalAgain);
	_pButtonNext = addButton("buttonReportNext", Icons::MOVE_DOWN, &ExerciseReportView::signalNext);
	pButtons->addStretch(1);
	pLayout->addLayout(pButtons);
	hide();
}

ExerciseReportView::~ExerciseReportView()
{
}

QColor ExerciseReportView::getColor(ExerciseReport::Grade grade)
{
	switch (grade)
	{
	case ExerciseReport::DONE:
		return QColor(46, 160, 67);
	case ExerciseReport::ALMOST:
		return QColor(222, 138, 20);
	case ExerciseReport::TO_WORK_ON:
		return QColor(218, 64, 54);
	default:
		return QColor(128, 128, 128);
	}
}

/// The shape is also different: the colors are not the same for everybody
QPixmap ExerciseReportView::createIcon(ExerciseReport::Grade grade, int size, double ratio)
{
	QPixmap pixmap(QSize(size, size)*ratio);
	pixmap.setDevicePixelRatio(ratio);
	pixmap.fill(Qt::transparent);
	QPainter painter(&pixmap);
	painter.setRenderHint(QPainter::Antialiasing);
	painter.scale(size/16., size/16.);
	if (grade==ExerciseReport::NOT_PLAYED) // An empty circle
	{
		painter.setPen(QPen(getColor(grade), 1.5));
		painter.drawEllipse(QRectF(1.75, 1.75, 12.5, 12.5));
		return pixmap;
	}
	painter.setPen(Qt::NoPen);
	painter.setBrush(getColor(grade));
	painter.drawEllipse(QRectF(1, 1, 14, 14));
	painter.setPen(QPen(Qt::white, 2, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
	painter.setBrush(Qt::NoBrush);
	switch (grade)
	{
	case ExerciseReport::DONE:
		painter.drawPolyline(QPolygonF({QPointF(4.6, 8.4), QPointF(7, 10.8), QPointF(11.4, 5.6)}));
		break;
	case ExerciseReport::ALMOST:
		painter.drawLine(QPointF(4.8, 8), QPointF(11.2, 8));
		break;
	default:
		painter.drawLine(QPointF(5.4, 5.4), QPointF(10.6, 10.6));
		painter.drawLine(QPointF(10.6, 5.4), QPointF(5.4, 10.6));
		break;
	}
	return pixmap;
}

void ExerciseReportView::showReport(const ExerciseReport& report, const std::vector<Statistics::Attempt>& attempts, const QString& nextTitle)
{
	_report = report;
	_bReady = false;
	_nextTitle = nextTitle;

	const ExerciseReport::Played& played = report.played;
	_pLabelPercent->setText(toHtmlColor(report.grade, QString("<span style=\"font-size:x-large\"><b>%1 %</b></span>").arg(played.getPercent())));
	_pLabelVerdict->setText(toHtmlColor(report.grade, "<b>"+report.verdict.toHtmlEscaped()+"</b>"));
	QString text = report.bPractice ? tr("%1 of %2, at %3 bpm").arg(report.getPlayedText(), report.title).arg(qRound(played.tempo)) : tr("%1 at %2 bpm").arg(report.title).arg(qRound(played.tempo));
	text += tr(": %1 notes of %2.").arg(played.right).arg(played.count);
	_pLabelText->setText(report.bPractice ? text : text+" "+tr("Goal: %1").arg(report.goal.toText()));
	_pBarStrip->setBars(report.bars);

	while (QLayoutItem* pItem = _pPads->takeAt(0))
	{
		delete pItem->widget();
		delete pItem;
	}
	const auto addCell = [this](int row, int column, const QString& cellText)
	{
		QLabel* pLabel = new QLabel(cellText, this);
		pLabel->setAlignment(column==0 ? Qt::AlignLeft : Qt::AlignCenter);
		_pPads->addWidget(pLabel, row, column);
	};
	addCell(0, 1, tr("Right"));
	addCell(0, 2, tr("Average"));
	addCell(0, 3, tr("Spread"));
	int row = 1;
	for (const std::pair<int, ScoreMatcher::Stats>& pad : report.pads)
	{
		const ScoreMatcher::Stats& stats = pad.second;
		addCell(row, 0, Pad::DICT_NAMES[pad.first].toHtmlEscaped());
		addCell(row, 1, QString("%1 / %2").arg(stats.right).arg(stats.count));
		if (stats.right>0)
		{
			const int average = qRound(stats.average);
			const bool bLate = std::abs(stats.average)>=LATE;
			const bool bIrregular = stats.deviation>=IRREGULAR;
			addCell(row, 2, tr("%1%2 ms").arg(average>0 ? "+" : "").arg(average));
			addCell(row, 3, tr("%1 ms").arg(qRound(stats.deviation)));
			addCell(row, 4, bLate ? toHtmlColor(ExerciseReport::TO_WORK_ON, average>0 ? tr("late") : tr("early")) : bIrregular ? toHtmlColor(ExerciseReport::ALMOST, tr("not regular"))
					: toHtmlColor(ExerciseReport::DONE, tr("on time")));
		}
		++row;
	}
	_pPads->setColumnStretch(5, 1);
	_pLabelErrors->setText(report.errors.join(", "));
	_pLabelErrors->setVisible(!report.errors.isEmpty());
	_pAttemptChart->setAttempts(attempts, report.goal);
	_pAttempts->setVisible(!attempts.empty());
	_pLabelAdvice->setText(tr("<b>Advice:</b> %1").arg(report.advice.join(" ").toHtmlEscaped()));
	updateButtons();
}

void ExerciseReportView::showReady(const QString& title, const ExerciseGoal& goal, const QString& nextTitle)
{
	_report = ExerciseReport();
	_report.next = ExerciseReport::NEXT_AGAIN;
	_bReady = true;
	_nextTitle = nextTitle;
	_pLabelPercent->clear();
	_pLabelVerdict->setText("<b>"+title.toHtmlEscaped()+"</b>");
	_pLabelText->setText(tr("Goal: %1").arg(goal.toText()));
	updateButtons();
}

void ExerciseReportView::setCommands(const Commands& commands)
{
	_commands = commands;
	updateButtons();
}

void ExerciseReportView::setTab(bool bVisible, int tempo)
{
	_bTab = bVisible;
	_tabTempo = tempo;
	updateButtons();
}

void ExerciseReportView::setPlayText(const QString& text)
{
	_playText = text;
	updateButtons();
}

bool ExerciseReportView::isAgainVisible() const
{
	return !_bTab || (_playText.isEmpty() && ((_report.againTempo>0 && _report.againTempo!=_tabTempo) || _report.againPassCount>1));
}

void ExerciseReportView::updateButtons()
{
	const auto setButton = [](QPushButton* pButton, const QString& text, const QString& pad, bool bBest)
	{
		pButton->setText(pad.isEmpty() ? text : text+"  ("+tr("hit: %1").arg(pad)+")");
		QFont buttonFont = pButton->parentWidget()->font();
		buttonFont.setBold(bBest);
		pButton->setFont(buttonFont);
	};
	const bool bWork = !_bReady && _report.bHits && _report.firstWorkBar>=0;
	_pButtonWork->setVisible(bWork);
	if (bWork)
	{
		setButton(_pButtonWork, tr("Work on %1 at %2 bpm").arg(_report.getWorkText()).arg(_report.workTempo), _commands.work, _report.next==ExerciseReport::NEXT_WORK);
	}
	QString again = _bReady ? tr("Play") : _report.bPractice ? tr("Play the Whole Exercise") : tr("Play Again");
	if (!_playText.isEmpty())
	{
		again = _playText;
	}
	else if (_report.againTempo>0)
	{
		again = tr("%1 at %2 bpm").arg(again).arg(_report.againTempo);
	}
	if (_playText.isEmpty() && _report.againPassCount>1)
	{
		again += tr(", x %1").arg(_report.againPassCount);
	}
	setButton(_pButtonAgain, again, _commands.again, _report.next==ExerciseReport::NEXT_AGAIN);
	_pButtonAgain->setVisible(isAgainVisible());
	_pButtonNext->setVisible(!_bTab && !_nextTitle.isEmpty());
	_pButtonNext->setToolTip(_nextTitle.toHtmlEscaped().prepend("<p>").append("</p>"));
	setButton(_pButtonNext, tr("Next Exercise"), _commands.next, _report.next==ExerciseReport::NEXT_EXERCISE);
}

void ExerciseReportView::changeEvent(QEvent* pEvent)
{
	QFrame::changeEvent(pEvent);
	if (pEvent->type()==QEvent::FontChange)
	{
		updateButtons();
	}
}

void ExerciseReportView::setSections(bool bPads, bool bBars, bool bAdvice)
{
	_pDetails->setVisible(bPads && !_bReady);
	_pBars->setVisible(bBars && !_bReady && !_report.bars.empty());
	_pLabelAdvice->setVisible(bAdvice && !_bReady);
	_pLabelPercent->setVisible(!_bReady);
}

int ExerciseReportView::updateHeight(int width, int maxHeight)
{
	const auto getHeight = [this, width]()
	{
		layout()->invalidate();
		layout()->activate();
		return layout()->totalHeightForWidth(width); // Its minimum size is the one of the texts on many lines
	};
	// The bars are also colored in the score: they disappear before the advice
	int height = 0;
	for (const int level : {3, 2, 1, 0})
	{
		setSections(level>=3, level>=2, level>=1);
		height = getHeight();
		if (height<=maxHeight)
		{
			break;
		}
	}
	return height;
}
