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
#include "RankingWidget.h"
#include "ColumnFlow.h"
#include "Icons.h"
#include "Players.h"

#include <QtCore/QLocale>
#include <QtGui/QMouseEvent>
#include <QtGui/QPainter>
#include <QtGui/QResizeEvent>
#include <QtWidgets/QGridLayout>
#include <QtWidgets/QHBoxLayout>
#include <QtWidgets/QLabel>
#include <QtWidgets/QVBoxLayout>

#include <algorithm>

namespace
{
	const int SMALL_PICTURE(22);

	QString getPercentText(double percent) {return QLocale().toString(std::floor(percent*10+1e-6)/10, 'f', 1)+" %";}

	QString toBold(const QString& text) {return "<b>"+text.toHtmlEscaped()+"</b>";}

	/// The three best players
	class PodiumView : public QWidget
	{
	public:
		PodiumView(const Ranking& ranking, const Players& players, QWidget* pParent):QWidget(pParent), _players(players)
		{
			for (const Ranking::Line& line : ranking.lines)
			{
				if (line.getPoints()>0 && _lines.size()<3)
				{
					_lines.push_back(line);
				}
			}
			setObjectName("viewPodium");
			setFixedHeight(206);
			QStringList texts;
			for (const Ranking::Line& line : _lines) {texts << QString("%1. %2").arg(line.rank).arg(players.getName(line.player));}
			setAccessibleName(texts.join(", "));
		}

	protected:
		void paintEvent(QPaintEvent*) override
		{
			QPainter painter(this);
			painter.setRenderHint(QPainter::Antialiasing);
			painter.setPen(Qt::NoPen);
			painter.setBrush(palette().alternateBase());
			painter.drawRoundedRect(rect(), 5, 5);
			const int pictures[] = {68, 52, 52};
			const int heights[] = {62, 42, 28};
			const double positions[] = {0, -1, 1}; // The second one on the left
			const double column = std::min(130., width()/3.2);
			for (size_t i=0; i<_lines.size(); ++i)
			{
				const Ranking::Line& line = _lines[i];
				const int place = std::clamp(line.rank, 1, 3)-1;
				const double center = width()/2.+positions[i]*column;
				const double bottom = height()-26;
				const QRectF step(center-column*0.38, bottom-heights[place], column*0.76, heights[place]);
				QColor color = palette().color(QPalette::Highlight);
				color.setAlpha(place==0 ? 255 : 110);
				painter.setPen(Qt::NoPen);
				painter.setBrush(color);
				painter.drawRoundedRect(step, 4, 4);
				QFont font = this->font();
				font.setBold(true);
				font.setPixelSize(16);
				painter.setFont(font);
				painter.setPen(place==0 ? palette().color(QPalette::HighlightedText) : palette().color(QPalette::WindowText));
				painter.drawText(step, Qt::AlignCenter, QString::number(line.rank));
				font.setPixelSize(12);
				painter.setFont(font);
				painter.setPen(palette().color(QPalette::WindowText));
				const QString points = QCoreApplication::translate("RankingWidget", line.getPoints()==1 ? "1 point" : "%1 points");
				painter.drawText(QRectF(center-column/2, bottom+3, column, 18), Qt::AlignCenter, line.getPoints()==1 ? points : points.arg(line.getPoints()));
				const QRectF name(center-column/2+2, step.top()-20, column-4, 18);
				painter.drawText(name, Qt::AlignCenter, painter.fontMetrics().elidedText(_players.getName(line.player), Qt::ElideRight, int(name.width())));
				const int size = pictures[place];
				const QPointF corner(center-size/2., name.top()-size-2);
				painter.drawPixmap(corner, _players.getPixmap(line.player, size, devicePixelRatioF()));
				if (place==0)
				{
					Icons::get(Icons::TROPHY).paint(&painter, QRect(int(center+size/2.-4), int(corner.y())+20, 28, 28));
				}
			}
		}

	private:
		const Players&				_players;
		std::vector<Ranking::Line>	_lines;
	};

	/// A song or an exercise, and the best result of each player
	class ComparisonView : public QWidget
	{
	public:
		ComparisonView(const Ranking::Comparison& comparison, bool bPercent, const Players& players, const std::function<void()>& onClick, QWidget* pParent):QWidget(pParent), _name(comparison.name), _players(players), _onClick(onClick)
		{
			if (_onClick)
			{
				setCursor(Qt::PointingHandCursor);
			}
			setObjectName("viewComparison");
			QStringList lines;
			lines << comparison.name;
			if (!comparison.mode.isEmpty())
			{
				lines << comparison.mode;
			}
			for (const Ranking::Result& result : comparison.results)
			{
				const QString text = bPercent ? getPercentText(result.value) : QCoreApplication::translate("RankingWidget", "%1 bpm").arg(result.value);
				_results.push_back(std::make_pair(result.player, text));
				lines << QString("%1: %2, %3").arg(players.getName(result.player), text, QLocale().toString(result.date, QLocale::ShortFormat));
			}
			_best = comparison.results.empty() ? 0 : comparison.results.front().value;
			for (const Ranking::Result& result : comparison.results) {_bestCount += result.value==_best;}
			setToolTip(lines.join("\n"));
			setAccessibleName(lines.join(", "));
			QSizePolicy policy(QSizePolicy::Expanding, QSizePolicy::Fixed);
			policy.setHeightForWidth(true);
			setSizePolicy(policy);
		}

		virtual bool hasHeightForWidth() const override {return true;}
		virtual int heightForWidth(int width) const override {return 8+LINE*(1+(int(_results.size())+getColumns(width)-1)/getColumns(width)*!isOneLine(width));}
		virtual QSize sizeHint() const override {return QSize(320, heightForWidth(320));}
		virtual QSize minimumSizeHint() const override {return QSize(160, 8+LINE);}

	protected:
		void mouseReleaseEvent(QMouseEvent* pEvent) override
		{
			if (_onClick && pEvent->button()==Qt::LeftButton && rect().contains(pEvent->position().toPoint()))
			{
				_onClick();
			}
		}

		// Otherwise the release is not received
		void mousePressEvent(QMouseEvent* pEvent) override {pEvent->setAccepted(_onClick && pEvent->button()==Qt::LeftButton);}

		void paintEvent(QPaintEvent*) override
		{
			QPainter painter(this);
			painter.setRenderHint(QPainter::Antialiasing);
			painter.setPen(Qt::NoPen);
			painter.setBrush(palette().alternateBase());
			painter.drawRoundedRect(rect(), 5, 5);
			const bool bOneLine = isOneLine(width());
			const int cell = getCell();
			const int left = bOneLine ? width()-cell*int(_results.size()) : MARGIN;
			const int nameWidth = (bOneLine ? left : width()-MARGIN)-MARGIN-4;
			QFont nameFont = font();
			nameFont.setUnderline(bool(_onClick));
			painter.setFont(nameFont);
			painter.setPen(palette().color(_onClick ? QPalette::Link : QPalette::WindowText));
			painter.drawText(QRect(MARGIN, 4, nameWidth, LINE), Qt::AlignLeft|Qt::AlignVCenter, fontMetrics().elidedText(_name, Qt::ElideRight, nameWidth));
			painter.setPen(palette().color(QPalette::WindowText));
			for (size_t i=0; i<_results.size(); ++i)
			{
				const int column = bOneLine ? int(i) : int(i)%getColumns(width());
				const int row = bOneLine ? 0 : 1+int(i)/getColumns(width());
				const QPoint corner(left+column*cell, 4+row*LINE);
				painter.drawPixmap(corner+QPoint(0, (LINE-SMALL_PICTURE)/2), _players.getPixmap(_results[i].first, SMALL_PICTURE, devicePixelRatioF()));
				QFont font = this->font();
				font.setBold(int(i)<_bestCount);
				painter.setFont(font);
				painter.drawText(QRect(corner.x()+SMALL_PICTURE+5, corner.y(), cell-SMALL_PICTURE-7, LINE), Qt::AlignLeft|Qt::AlignVCenter, _results[i].second);
			}
		}

	private:
		static const int LINE = 24;
		static const int MARGIN = 8;

		int getCell() const
		{
			QFont font = this->font();
			font.setBold(true);
			int width = 0;
			for (const auto& result : _results) {width = std::max(width, QFontMetrics(font).horizontalAdvance(result.second));}
			return width+SMALL_PICTURE+16;
		}

		int getColumns(int width) const {return std::max(1, (width-MARGIN)/getCell());}

		/// The name keeps enough space
		bool isOneLine(int width) const {return width-getCell()*int(_results.size())>=std::min(190, fontMetrics().horizontalAdvance(_name)+2*MARGIN+4);}

	private:
		QString									_name;
		const Players&							_players;
		std::function<void()>					_onClick;
		std::vector<std::pair<qint64, QString>>	_results;
		double									_best = 0;
		int										_bestCount = 0;
	};
}

RankingWidget::RankingWidget(const Players& players, QWidget* pParent):QWidget(pParent),
	_players(players),
	_pContent(nullptr),
	_pFlow(nullptr),
	_pLayoutContent(nullptr)
{
	setObjectName("widgetRanking");
	QVBoxLayout* pLayout = new QVBoxLayout(this);
	pLayout->setContentsMargins(0, 0, 0, 0);
}

QWidget* RankingWidget::createComparison(const Ranking::Comparison& comparison, bool bPercent, const Players& players, QWidget* pParent, const std::function<void()>& onClick)
{
	return new ComparisonView(comparison, bPercent, players, onClick, pParent);
}

void RankingWidget::addTitle(const QString& title, const QString& detail)
{
	QLabel* pLabel = new QLabel(toBold(title)+" "+detail.toHtmlEscaped(), _pContent);
	pLabel->setWordWrap(true);
	pLabel->setContentsMargins(0, 6, 0, 0);
	_pFlow->addBreak(true);
	_pLayoutContent->addWidget(pLabel);
}

void RankingWidget::addComparisons(const std::vector<Ranking::Comparison>& comparisons, bool bPercent)
{
	for (size_t i=0; i<std::min(size_t(MAX_LINES), comparisons.size()); ++i)
	{
		_pLayoutContent->addWidget(createComparison(comparisons[i], bPercent, _players, _pContent, [this, bPercent, id = comparisons[i].id]()
		{
			if (bPercent)
			{
				emit signalSongClicked(id);
			}
			else
			{
				emit signalExerciseClicked(id);
			}
		}));
	}
	if (comparisons.size()>size_t(MAX_LINES))
	{
		_pLayoutContent->addWidget(new QLabel(tr("and %1 more").arg(comparisons.size()-MAX_LINES), _pContent));
	}
}

void RankingWidget::setRanking(const Ranking& ranking)
{
	_ranking = ranking;
	delete _pContent;
	_pContent = new QWidget(this);
	layout()->addWidget(_pContent);
	_pFlow = new ColumnFlow(_pContent);
	_pContent->layout()->setContentsMargins(0, 0, 0, 0);
	_pLayoutContent = _pFlow->getLayout();
	_pLayoutContent->setSpacing(6);
	if (_ranking.isEmpty())
	{
		QLabel* pLabel = new QLabel(tr("Nobody has played in this period."), _pContent);
		pLabel->setObjectName("labelRankingEmpty");
		_pLayoutContent->addWidget(pLabel);
	}
	else
	{
		_pLayoutContent->addWidget(new PodiumView(_ranking, _players, _pContent));
	}
	QLabel* pLabelRule = new QLabel(tr("One point for each day played, each record beaten and each goal reached. Everybody plays against their own results, so a beginner can win."), _pContent);
	pLabelRule->setWordWrap(true);
	pLabelRule->setForegroundRole(QPalette::PlaceholderText);
	_pLayoutContent->addWidget(pLabelRule);

	// The table
	_pFlow->addBreak();
	QGridLayout* pGrid = new QGridLayout;
	pGrid->setHorizontalSpacing(10);
	pGrid->setVerticalSpacing(4);
	pGrid->setColumnStretch(1, 1);
	const auto addCell = [this, pGrid](int row, int column, const QString& text, bool bBold, const QString& toolTip=QString())
	{
		QLabel* pLabel = new QLabel(text, _pContent);
		pLabel->setTextFormat(Qt::PlainText);
		pLabel->setAlignment((column>1 ? Qt::AlignRight : Qt::AlignLeft)|Qt::AlignVCenter);
		pLabel->setToolTip(toolTip);
		QFont font = pLabel->font();
		font.setBold(bBold);
		pLabel->setFont(font);
		pGrid->addWidget(pLabel, row, column);
	};
	addCell(0, 1, tr("Player"), true);
	addCell(0, 2, tr("Days"), true, tr("Days with a song or an exercise"));
	addCell(0, 3, tr("Records"), true, tr("Songs with a better percentage than ever, and exercises whose goal is reached at a faster tempo than ever.\nOnce a day for the same song or exercise"));
	addCell(0, 4, tr("Goals"), true, tr("Exercises whose goal is reached for the first time, and objectives"));
	addCell(0, 5, tr("Points"), true);
	int row = 0;
	for (const Ranking::Line& line : _ranking.lines)
	{
		++row;
		QLabel* pPicture = new QLabel(_pContent);
		pPicture->setPixmap(_players.getPixmap(line.player, SMALL_PICTURE, devicePixelRatioF()));
		pGrid->addWidget(pPicture, row, 0);
		addCell(row, 1, _players.getName(line.player), false);
		addCell(row, 2, QString::number(line.days), false);
		addCell(row, 3, QString::number(line.records), false);
		addCell(row, 4, QString::number(line.goals), false);
		addCell(row, 5, QString::number(line.getPoints()), true);
	}
	_pLayoutContent->addLayout(pGrid);

	if (!_ranking.weeksWon.empty())
	{
		QHBoxLayout* pWeeks = new QHBoxLayout;
		QLabel* pTitle = new QLabel(toBold(tr("Weeks won")), _pContent);
		pTitle->setToolTip(tr("From Monday to Sunday, only the weeks where several players have some points"));
		pWeeks->addWidget(pTitle);
		std::vector<std::pair<int, qint64>> winners;
		for (const auto& item : _ranking.weeksWon) {winners.emplace_back(-item.second, item.first);}
		std::sort(winners.begin(), winners.end());
		for (const auto& winner : winners)
		{
			QLabel* pPicture = new QLabel(_pContent);
			pPicture->setPixmap(_players.getPixmap(winner.second, SMALL_PICTURE, devicePixelRatioF()));
			pPicture->setToolTip(_players.getName(winner.second));
			pWeeks->addSpacing(6);
			pWeeks->addWidget(pPicture);
			pWeeks->addWidget(new QLabel(QString::number(-winner.first), _pContent));
		}
		pWeeks->addStretch(1);
		_pLayoutContent->addSpacing(4);
		_pLayoutContent->addLayout(pWeeks);
	}
	if (!_ranking.songs.empty())
	{
		addTitle(tr("Songs"), tr("best result, same difficulty"));
		addComparisons(_ranking.songs, true);
	}
	if (!_ranking.exercises.empty())
	{
		addTitle(tr("Exercises"), tr("best tempo with the goal reached"));
		addComparisons(_ranking.exercises, false);
	}
	_pContent->show();
}
