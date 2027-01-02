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
	const int MIN_WIDTH_BESIDE(42);	// Of the report with the actions beside the result, in lines of text
	const int MIN_WIDTH_ATTEMPTS(68);	// Same thing with the last attempts
	const int MIN_WIDTH_ACTIONS(22);	// Same unit
	const int MIN_WIDTH_VERDICT(28);	// With the result in %, beside the tempos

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

/**
 * From the tempo which was played to the goal: the user sees what is left.
 */
class ExerciseReportView::TempoSteps : public QWidget
{
public:
	explicit TempoSteps(QWidget* pParent): QWidget(pParent) {setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);}

	void setReport(const ExerciseReport& report)
	{
		steps.clear();
		if (report.bHits && !report.bPractice && report.played.passCount>0 && report.goal.tempo>0 && report.grade!=ExerciseReport::DONE)
		{
			const bool bRight = report.played.getPercent()>=report.goal.right;
			steps.push_back(Step{tr("%1 bpm").arg(qRound(report.played.tempo)), QString("%1%2 %").arg(bRight ? "\u2713 " : "").arg(report.played.getPercent()),
					getColor(bRight ? ExerciseReport::DONE : report.grade), false});
			const std::vector<int>& tempos = ExerciseReport::getTempos(report.againTempo, report.goal.tempo);
			for (size_t i=0; i<tempos.size(); ++i)
			{
				const bool bLast = i+1==tempos.size();
				if (i>0 && !bLast && tempos.size()>MAX_STEPS)
				{
					if (i==1) {steps.push_back(Step{"...", QString(), QColor(), false});}
					continue;
				}
				steps.push_back(Step{tr("%1 bpm").arg(tempos[i]), i==0 ? tr("next") : bLast ? tr("goal") : QString(), QColor(), i==0});
			}
		}
		updateGeometry();
		update();
	}

	bool isEmpty() const {return steps.empty();}

	virtual QSize sizeHint() const
	{
		int width = 0;
		for (const Step& step : steps) {width += getWidth(step)+getSpace();}
		return QSize(std::max(0, width-getSpace()), 2*fontMetrics().height()+4);
	}
	virtual QSize minimumSizeHint() const {return sizeHint();}

protected:
	virtual void paintEvent(QPaintEvent*)
	{
		QPainter painter(this);
		painter.setRenderHint(QPainter::Antialiasing);
		const QColor text = palette().color(QPalette::WindowText);
		int x = 0;
		for (size_t i=0; i<steps.size(); ++i)
		{
			const Step& step = steps[i];
			const QRectF box(x, 0, getWidth(step), height());
			if (i>0)
			{
				painter.setPen(palette().color(QPalette::PlaceholderText));
				painter.drawText(QRectF(x-getSpace(), 0, getSpace(), height()), Qt::AlignCenter, "\u2192");
			}
			const QColor frame = step.bNext ? palette().color(QPalette::Highlight) : step.color.isValid() ? step.color : palette().color(QPalette::PlaceholderText);
			if (!isDots(step))
			{
				QColor background = frame;
				background.setAlpha(step.bNext ? 70 : step.color.isValid() ? 40 : 0);
				painter.setPen(QPen(frame, step.bNext ? 1.5 : 1));
				painter.setBrush(background);
				painter.drawRoundedRect(box.adjusted(1, 1, -1, -1), 4, 4);
			}
			painter.setPen(step.bNext ? text : frame);
			if (step.detail.isEmpty())
			{
				painter.drawText(box, Qt::AlignCenter, step.tempo);
			}
			else
			{
				painter.drawText(box.adjusted(0, 2, 0, -height()/2.), Qt::AlignCenter, step.tempo);
				painter.drawText(box.adjusted(0, height()/2., 0, -2), Qt::AlignCenter, step.detail);
			}
			x += int(box.width())+getSpace();
		}
	}

private:
	static const size_t MAX_STEPS = 3; ///< Without the one which was played

	struct Step
	{
		QString	tempo;
		QString	detail;
		QColor	color;	///< Invalid if it is not played
		bool	bNext;
	};

	static bool isDots(const Step& step) {return step.tempo=="...";}
	int getSpace() const {return fontMetrics().height();}
	int getWidth(const Step& step) const {return std::max(fontMetrics().horizontalAdvance(step.tempo), fontMetrics().horizontalAdvance(step.detail))+(isDots(step) ? 0 : 14);}

private:
	std::vector<Step> steps;
};

ExerciseReportView::ExerciseReportView(QWidget* pParent): QFrame(pParent),
	_bReady(false),
	_bAttempts(false),
	_bReached(false),
	_bTab(false),
	_tabTempo(0)
{
	setObjectName("exerciseReport");
	setFrameShape(QFrame::StyledPanel);
	setAutoFillBackground(true);
	QHBoxLayout* pOuter = new QHBoxLayout(this);
	pOuter->setContentsMargins(14, 10, 10, 10);
	_pMain = new QBoxLayout(QBoxLayout::LeftToRight);
	_pMain->setSpacing(18);
	pOuter->addLayout(_pMain, 1);
	QVBoxLayout* pLayout = new QVBoxLayout;
	_pMain->addLayout(pLayout, 5);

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
	_pVerdict = new QBoxLayout(QBoxLayout::LeftToRight);
	_pVerdict->setSpacing(10);
	pTop->addLayout(_pVerdict, 1);
	_pVerdict->addLayout(pTexts, 1);
	_pTempoSteps = new TempoSteps(this);
	_pTempoSteps->setObjectName("tempoSteps");
	_pVerdict->addWidget(_pTempoSteps, 0, Qt::AlignTop | Qt::AlignLeft);
	pLayout->addLayout(pTop);
	_pButtonPlayer = new QToolButton(this);
	_pButtonPlayer->setObjectName("buttonReportPlayer");
	_pButtonPlayer->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
	_pButtonPlayer->setPopupMode(QToolButton::InstantPopup);
	_pButtonPlayer->setIconSize(QSize(20, 20));
	_pButtonPlayer->setFocusPolicy(Qt::NoFocus);
	_pButtonPlayer->setToolTip(tr("Somebody else has played? Choose who: the result is counted for them, and they become the player"));
	_pButtonPlayer->hide();
	pTop->addWidget(_pButtonPlayer, 0, Qt::AlignTop);
	QToolButton* pButtonClose = new QToolButton(this);
	pButtonClose->setObjectName("buttonCloseReport");
	pButtonClose->setIcon(Icons::get(Icons::CLOSE));
	pButtonClose->setToolTip(tr("Close the report"));
	pButtonClose->setAutoRaise(true);
	pButtonClose->setFocusPolicy(Qt::NoFocus);
	connect(pButtonClose, &QToolButton::clicked, this, &ExerciseReportView::signalClosed);
	pOuter->addWidget(pButtonClose, 0, Qt::AlignTop);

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

	pLayout->addStretch(1);

	_pActions = new ReportActions(this);
	_pMain->addWidget(_pActions, 3);
	connect(_pActions, &ReportActions::signalAction, this, [this](int action)
	{
		switch (action)
		{
		case ReportActions::AGAIN:
			emit signalAgain();
			break;
		case ReportActions::FASTER:
			emit signalFaster();
			break;
		case ReportActions::WORK:
			emit signalWork();
			break;
		case ReportActions::NEXT:
			emit signalNext();
			break;
		default:
			emit signalPrevious();
			break;
		}
	});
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

void ExerciseReportView::showReport(const ExerciseReport& report, const std::vector<Statistics::Attempt>& attempts, const Neighbor& previous, const Neighbor& next)
{
	_report = report;
	_bReady = false;
	_previous = previous;
	_next = next;

	const ExerciseReport::Played& played = report.played;
	_pLabelPercent->setText(toHtmlColor(report.grade, QString("<span style=\"font-size:x-large\"><b>%1 %</b></span>").arg(played.getPercent())));
	_pLabelVerdict->setText(toHtmlColor(report.grade, "<b>"+report.verdict.toHtmlEscaped()+"</b>"));
	QString text = report.bPractice ? tr("%1 of %2, at %3 bpm").arg(report.getPlayedText(), report.title).arg(qRound(played.tempo)) : tr("%1 at %2 bpm").arg(report.title).arg(qRound(played.tempo));
	text += tr(": %1 notes of %2.").arg(played.right).arg(played.count-played.restCount);
	_pLabelText->setText(report.bPractice ? text : text+" "+tr("Goal: %1").arg(report.goal.toText()));
	_pBarStrip->setBars(report.bars);
	_pTempoSteps->setReport(report);

	while (QLayoutItem* pItem = _pPads->takeAt(0))
	{
		delete pItem->widget();
		delete pItem;
	}
	const auto addCell = [this](int row, int column, const QString& cellText)
	{
		QLabel* pLabel = new QLabel(cellText, _pPads->parentWidget());
		pLabel->setAlignment(Qt::AlignVCenter | (column==0 ? Qt::AlignLeft : Qt::AlignHCenter));
		_pPads->addWidget(pLabel, row, column);
		pLabel->show(); // Now: a hidden label has no height in updateHeight()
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
	_bAttempts = !attempts.empty();
	_bReached = std::any_of(attempts.begin(), attempts.end(), [&report](const Statistics::Attempt& attempt) {return ExerciseReport::getGrade(report.goal, attempt.played)==ExerciseReport::DONE;});
	_pAttempts->setVisible(_bAttempts);
	_pLabelAdvice->setText(tr("<b>Advice:</b> %1").arg(report.advice.join(" ").toHtmlEscaped()));
	updateButtons();
}

void ExerciseReportView::showReady(const QString& title, const ExerciseGoal& goal, const Neighbor& previous, const Neighbor& next)
{
	_report = ExerciseReport();
	_report.next = ExerciseReport::NEXT_AGAIN;
	_report.goal = goal;
	_bReady = true;
	_previous = previous;
	_next = next;
	_pLabelPercent->clear();
	_pLabelVerdict->setText("<b>"+title.toHtmlEscaped()+"</b>");
	_pLabelText->setText(tr("Goal: %1").arg(goal.toText()));
	updateButtons();
}

QString ExerciseReportView::getTempoText(int tempo, const ExerciseGoal& goal)
{
	if (goal.tempo<=0)
	{
		return QString();
	}
	const std::vector<int>& tempos = ExerciseReport::getTempos(tempo, goal.tempo);
	const int left = int(tempos.size())-1;
	return left==0 ? tr("the tempo of the goal") : left==1 ? tr("one more tempo after this one: %1 bpm").arg(tempos.back()) : tr("%1 more tempos after this one, up to %2 bpm").arg(left).arg(tempos.back());
}

void ExerciseReportView::setCommands(const ReportActions::Commands& commands)
{
	const bool bChanged = (commands.state==ReportActions::Commands::OFF)!=(getCommands().state==ReportActions::Commands::OFF);
	_pActions->setCommands(commands);
	if (bChanged)
	{
		updateButtons();
	}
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
	return !_bTab || getCommands().state!=ReportActions::Commands::OFF || (_playText.isEmpty() && ((_report.againTempo>0 && _report.againTempo!=_tabTempo) || _report.againPassCount>1));
}

void ExerciseReportView::updateButtons()
{
	const bool bWork = !_bReady && _report.bHits && _report.firstWorkBar>=0;
	_pActions->setAction(ReportActions::WORK, bWork, bWork ? tr("Work on %1 at %2 bpm").arg(_report.getWorkText()).arg(_report.workTempo) : QString());
	QString again = _bReady ? tr("Play") : _report.bPractice ? tr("Play the Whole Exercise") : tr("Play Again");
	QString detail;
	const int tempo = _report.againTempo>0 ? _report.againTempo : _tabTempo;
	if (!_playText.isEmpty())
	{
		again = _playText;
	}
	else if (tempo>0)
	{
		again = tr("%1 at %2 bpm").arg(again).arg(tempo);
		detail = _report.grade==ExerciseReport::DONE && !_report.bPractice ? tr("the goal is reached") : getTempoText(tempo, _report.goal);
	}
	if (_playText.isEmpty() && _report.againPassCount>1)
	{
		again += tr(", x %1").arg(_report.againPassCount);
	}
	_pActions->setAction(ReportActions::AGAIN, isAgainVisible(), again, detail);
	const bool bFaster = !_bReady && _report.fasterTempo>0;
	_pActions->setAction(ReportActions::FASTER, bFaster, bFaster ? tr("Play Faster at %1 bpm").arg(_report.fasterTempo) : QString(),
			bFaster ? (_report.goal.tempo>0 && _report.fasterTempo>_report.goal.tempo+0.5 ? tr("faster than the goal") : getTempoText(_report.fasterTempo, _report.goal)) : QString());

	const bool bPads = getCommands().state!=ReportActions::Commands::OFF;
	const auto getDetail = [](const Neighbor& neighbor, const QString& state)
	{
		return neighbor.number.isEmpty() || state.isEmpty() ? neighbor.number+state : neighbor.number+QString::fromUtf8(" \xC2\xB7 ")+state;
	};
	const bool bLeft = !_bReady && !_report.bPractice && _report.bHits && _report.grade!=ExerciseReport::DONE && !_bReached;
	_pActions->setAction(ReportActions::NEXT, (!_bTab || bPads) && !_next.title.isEmpty(), tr("Next Exercise"), getDetail(_next, bLeft ? tr("the goal is not reached yet") : _next.title), _next.title);
	_pActions->setAction(ReportActions::PREVIOUS, (!_bTab || bPads) && !_previous.title.isEmpty(), tr("Previous Exercise"), getDetail(_previous, _previous.state), _previous.title);
	_pActions->setBest(_report.next==ExerciseReport::NEXT_WORK ? ReportActions::WORK : _report.next==ExerciseReport::NEXT_EXERCISE ? ReportActions::NEXT : ReportActions::AGAIN);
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
	_pTempoSteps->setVisible(!_bReady && !_pTempoSteps->isEmpty());
	_pDetails->setVisible(bPads && !_bReady);
	_pBars->setVisible(bBars && !_bReady && !_report.bars.empty());
	_pLabelAdvice->setVisible(bAdvice && !_bReady);
	_pLabelPercent->setVisible(!_bReady);
}

int ExerciseReportView::updateHeight(int width, int maxHeight)
{
	const auto getHeight = [this, width]()
	{
		_pActions->layout()->activate();
		_pActions->updateGeometry(); // The layout of the report keeps its old size until the next event
		layout()->invalidate();
		layout()->activate();
		return layout()->totalHeightForWidth(width); // Its minimum size is the one of the texts on many lines
	};
	const int line = fontMetrics().height();
	const bool bBeside = width>=MIN_WIDTH_BESIDE*line && _pActions->getVisibleCount()>1;
	const int actionsWidth = bBeside ? std::min(MIN_WIDTH_ACTIONS*line, width*2/5) : 0;
	_pActions->setMinimumWidth(actionsWidth);
	const bool bStepsBeside = width-std::max(actionsWidth, bBeside ? width*3/8 : 0)-_pTempoSteps->sizeHint().width()>=MIN_WIDTH_VERDICT*line;
	_pVerdict->setDirection(bStepsBeside ? QBoxLayout::LeftToRight : QBoxLayout::TopToBottom);
	_pMain->setDirection(bBeside ? QBoxLayout::LeftToRight : QBoxLayout::TopToBottom);
	_pAttempts->setVisible(_bAttempts && (!bBeside || width>=MIN_WIDTH_ATTEMPTS*line));

	// The second lines of the actions disappear first if the list alone is too high
	_pActions->setCompact(false);
	setSections(false, false, false);
	_pActions->setCompact(!bBeside || getHeight()>maxHeight);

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
