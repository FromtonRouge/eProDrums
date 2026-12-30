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
#include "ReportActions.h"
#include "CenteredText.h"
#include "Icons.h"

#include <QtGui/QPainter>
#include <QtGui/QPaintEvent>
#include <QtWidgets/QVBoxLayout>

#include <algorithm>
#include <utility>

namespace
{
	const int PADDING(7);
	const int SPACE(4);				// Between two buttons
	const double SMALL_FONT(0.85);
	const QColor COLOR_WAITING(222, 138, 20);
	const QColor COLOR_READY(46, 160, 67);

	QFont getSmallFont(const QFont& font)
	{
		QFont small = font;
		small.setPointSizeF(font.pointSizeF()*SMALL_FONT);
		return small;
	}

	/// Between two colors of the theme
	QColor mix(const QColor& a, const QColor& b, double share)
	{
		return QColor::fromRgbF(float(a.redF()*(1-share)+b.redF()*share), float(a.greenF()*(1-share)+b.greenF()*share), float(a.blueF()*(1-share)+b.blueF()*share));
	}

	int getChipWidth(const QFontMetrics& metrics, const QString& name)
	{
		return metrics.horizontalAdvance(name)+metrics.height()*3/2;
	}

	/// Name of a pad in a frame of its color
	void drawChip(QPainter& rPainter, const QRectF& rect, const ReportActions::Commands::Pad& pad)
	{
		const QColor text = rPainter.pen().color();
		const double radius = rect.height()/2;
		rPainter.save();
		rPainter.setPen(QPen(pad.color, 1.5));
		rPainter.setBrush(Qt::NoBrush);
		rPainter.drawRoundedRect(rect.adjusted(1, 1, -1, -1), radius-1, radius-1);
		rPainter.setPen(Qt::NoPen);
		rPainter.setBrush(pad.color);
		// The same margin on the left of the disc and on the right of the name
		const double disc = radius*0.33;
		const double space = radius*0.45;
		const QRectF& bounds = QFontMetricsF(rPainter.font(), rPainter.device()).tightBoundingRect(pad.name);
		const double left = rect.center().x()-(2*disc+space+bounds.width())/2;
		rPainter.drawEllipse(QPointF(left+disc, rect.center().y()), disc, disc);
		rPainter.setPen(text);
		CenteredText::draw(rPainter, left+2*disc+space-bounds.left(), rect.center().y(), pad.name);
		rPainter.restore();
	}
}

/**
 * A line of the list: title, detail, and the pad to hit if it is selected.
 */
class ReportActions::Button : public QPushButton
{
public:
	Button(const QIcon& icon, QWidget* pParent): QPushButton(icon, QString(), pParent), bSelected(false), bCompact(false)
	{
		setFocusPolicy(Qt::NoFocus); // Space plays the exercise on the full screen
		setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
	}

	virtual QSize sizeHint() const
	{
		const int height = 2*PADDING+fontMetrics().height()+(hasDetail() ? QFontMetrics(getSmallFont(font())).height() : 0);
		return QSize(getTextLeft()+fontMetrics().horizontalAdvance(text())+getBadgeWidth()+PADDING, height);
	}
	virtual QSize minimumSizeHint() const {return QSize(10*fontMetrics().height(), sizeHint().height());}

protected:
	virtual void paintEvent(QPaintEvent*)
	{
		QPainter painter(this);
		painter.setRenderHint(QPainter::Antialiasing);
		const QColor window = palette().color(QPalette::Window);
		const QColor textColor = palette().color(QPalette::WindowText);
		const QColor highlight = palette().color(QPalette::Highlight);
		painter.setPen(QPen(bSelected ? highlight : mix(window, textColor, 0.2), bSelected ? 2 : 1));
		painter.setBrush(bSelected ? mix(window, highlight, isDown() ? 0.4 : 0.22) : mix(window, textColor, isDown() ? 0.2 : underMouse() ? 0.12 : 0.04));
		painter.drawRoundedRect(QRectF(rect()).adjusted(1, 1, -1, -1), 5, 5);

		const int size = getIconSize();
		icon().paint(&painter, QRect(PADDING+2, (height()-size)/2, size, size));
		const int textWidth = width()-getTextLeft()-getBadgeWidth()-PADDING;
		QFont titleFont = font();
		titleFont.setBold(bSelected);
		painter.setFont(titleFont);
		painter.setPen(textColor);
		const QString& title = painter.fontMetrics().elidedText(text(), Qt::ElideRight, textWidth);
		if (hasDetail())
		{
			// As much place above the capitals of the title as under the baseline of the detail
			const QFontMetricsF titleMetrics(titleFont, this);
			const QFontMetricsF detailMetrics(getSmallFont(font()), this);
			const double step = titleMetrics.descent()+detailMetrics.ascent();
			const double baseline = (height()-titleMetrics.capHeight()-step)/2+titleMetrics.capHeight();
			painter.drawText(QPointF(getTextLeft(), baseline), title);
			painter.setFont(getSmallFont(font()));
			painter.setPen(mix(window, textColor, 0.65));
			painter.drawText(QPointF(getTextLeft(), baseline+step), painter.fontMetrics().elidedText(detail, Qt::ElideRight, textWidth));
		}
		else
		{
			CenteredText::draw(painter, getTextLeft(), height()/2., title);
		}
		if (!bSelected)
		{
			return;
		}

		const int badgeHeight = fontMetrics().height()+4;
		if (commands.state==Commands::WAITING)
		{
			const QRectF circle(width()-PADDING-badgeHeight-2, (height()-badgeHeight)/2., badgeHeight, badgeHeight);
			painter.setPen(QPen(COLOR_WAITING, 2));
			painter.setBrush(Qt::NoBrush);
			painter.drawEllipse(circle.adjusted(1, 1, -1, -1));
			painter.setFont(titleFont);
			CenteredText::draw(painter, circle, QString::number(commands.seconds));
		}
		else if (commands.state==Commands::READY && !commands.choose.name.isEmpty())
		{
			painter.setFont(font());
			painter.setPen(textColor);
			const int chipWidth = getChipWidth(fontMetrics(), commands.choose.name);
			drawChip(painter, QRectF(width()-PADDING-chipWidth-2, (height()-badgeHeight)/2., chipWidth, badgeHeight), commands.choose);
		}
	}

private:
	bool hasDetail() const {return !bCompact && !detail.isEmpty();}
	int getIconSize() const {return fontMetrics().height()*4/5;}
	int getTextLeft() const {return 2*PADDING+getIconSize()+6;}
	int getBadgeWidth() const {return commands.state==Commands::OFF ? 0 : std::max(getChipWidth(fontMetrics(), commands.choose.name), fontMetrics().height()+4)+PADDING;}

public:
	QString		detail;
	bool		bSelected;
	bool		bCompact;
	Commands	commands;
};

/**
 * What each pad does, and if they are ready. Its height does not change with the state: the report would move.
 */
class ReportActions::Legend : public QWidget
{
public:
	explicit Legend(QWidget* pParent): QWidget(pParent)
	{
		QSizePolicy policy(QSizePolicy::Expanding, QSizePolicy::Fixed);
		policy.setHeightForWidth(true);
		setSizePolicy(policy);
	}

	virtual bool hasHeightForWidth() const {return true;}
	virtual int heightForWidth(int width) const {return layOut(width, getStatus(Commands::WAITING), nullptr);}
	virtual QSize sizeHint() const {return QSize(20*fontMetrics().height(), heightForWidth(20*fontMetrics().height()));}
	virtual QSize minimumSizeHint() const {return QSize(8*fontMetrics().height(), fontMetrics().height());}

protected:
	virtual void paintEvent(QPaintEvent*)
	{
		QPainter painter(this);
		painter.setRenderHint(QPainter::Antialiasing);
		layOut(width(), getStatus(commands.state), &painter);
	}

private:
	QString getStatus(Commands::State state) const
	{
		switch (state)
		{
		case Commands::WAITING:
			return tr("Pads in %1 s, the mouse already works").arg(std::max(1, commands.seconds));
		case Commands::INACTIVE:
			return tr("Click on eProDrums to use the pads");
		case Commands::READY:
			return tr("Pads ready");
		default:
			return QString();
		}
	}

	/// @return Height
	int layOut(int width, const QString& status, QPainter* pPainter) const
	{
		const QFontMetrics metrics(fontMetrics());
		const int line = metrics.height()+6;
		const int space = metrics.height()*2/3;
		int x = metrics.height();
		int y = 0;
		if (pPainter)
		{
			const QColor color = commands.state==Commands::READY ? COLOR_READY : COLOR_WAITING;
			pPainter->setPen(Qt::NoPen);
			pPainter->setBrush(color);
			pPainter->drawEllipse(QPointF(metrics.height()*0.4, line/2.), metrics.height()*0.18, metrics.height()*0.18);
			pPainter->setPen(color);
			CenteredText::draw(*pPainter, x, y+line/2., metrics.elidedText(status, Qt::ElideRight, width-x));
		}
		x += metrics.horizontalAdvance(status)+space;
		const std::pair<const Commands::Pad*, QString> pads[] = {{&commands.up, tr("up")}, {&commands.down, tr("down")}, {&commands.choose, tr("choose")}, {&commands.cancel, tr("close")}};
		// All the pads are on the same line if it is possible: the next one, always the same for all the states
		int padsWidth = 0;
		for (const auto& pad : pads) {padsWidth += pad.first->name.isEmpty() ? 0 : getChipWidth(metrics, pad.first->name)+5+metrics.horizontalAdvance(pad.second)+space;}
		const int longest = metrics.height()+metrics.horizontalAdvance(getStatus(Commands::WAITING))+space;
		if (longest+padsWidth-space>width)
		{
			x = 0;
			y += line;
		}
		for (const auto& pad : pads)
		{
			if (pad.first->name.isEmpty())
			{
				continue;
			}
			const int chipWidth = getChipWidth(metrics, pad.first->name);
			const int textWidth = metrics.horizontalAdvance(pad.second);
			if (x>0 && x+chipWidth+5+textWidth>width)
			{
				x = 0;
				y += line;
			}
			if (pPainter)
			{
				pPainter->setPen(palette().color(QPalette::WindowText));
				drawChip(*pPainter, QRectF(x, y+1.5, chipWidth, line-3), *pad.first);
				pPainter->setPen(mix(palette().color(QPalette::Window), palette().color(QPalette::WindowText), 0.65));
				CenteredText::draw(*pPainter, x+chipWidth+5, y+line/2., pad.second);
			}
			x += chipWidth+5+textWidth+space;
		}
		return y+line;
	}

public:
	Commands commands;
};

ReportActions::ReportActions(QWidget* pParent): QWidget(pParent),
	_best(AGAIN),
	_selected(AGAIN),
	_bMoved(false)
{
	setObjectName("reportActions");
	QVBoxLayout* pLayout = new QVBoxLayout(this);
	pLayout->setContentsMargins(0, 0, 0, 0);
	pLayout->setSpacing(SPACE);
	const std::pair<const char*, Icons::Type> NAMES[ACTION_COUNT] = {{"buttonReportAgain", Icons::PLAY}, {"buttonReportFaster", Icons::METRONOME}, {"buttonReportWork", Icons::SESSION_REPLAY},
			{"buttonReportNext", Icons::NEXT}, {"buttonReportPrevious", Icons::PREVIOUS}};
	for (int i=0; i<ACTION_COUNT; ++i)
	{
		Button* pButton = new Button(Icons::get(NAMES[i].second), this);
		pButton->setObjectName(NAMES[i].first);
		connect(pButton, &QPushButton::clicked, this, [this, i]() {emit signalAction(i);});
		pLayout->addWidget(pButton);
		_buttons.push_back(pButton);
	}
	_pLegend = new Legend(this);
	_pLegend->hide();
	pLayout->addWidget(_pLegend);
	pLayout->addStretch(1);
}

ReportActions::~ReportActions()
{
}

void ReportActions::setAction(Action action, bool bVisible, const QString& title, const QString& detail, const QString& toolTip)
{
	Button* pButton = _buttons[action];
	pButton->setVisible(bVisible);
	pButton->setText(title);
	pButton->setToolTip(toolTip.isEmpty() ? QString() : "<p>"+toolTip.toHtmlEscaped()+"</p>");
	pButton->detail = detail;
	pButton->updateGeometry();
}

void ReportActions::setBest(Action action)
{
	_best = action;
	if (!_bMoved)
	{
		_selected = action;
	}
	updateButtons();
}

void ReportActions::selectBest()
{
	_bMoved = false;
	select(_best);
}

std::vector<ReportActions::Action> ReportActions::getVisibleActions() const
{
	std::vector<Action> actions;
	for (int i=0; i<ACTION_COUNT; ++i)
	{
		if (!_buttons[i]->isHidden())
		{
			actions.push_back(Action(i));
		}
	}
	return actions;
}

void ReportActions::select(Action action)
{
	_selected = action;
	updateButtons();
}

void ReportActions::move(int step)
{
	const std::vector<Action>& actions = getVisibleActions();
	if (!actions.empty())
	{
		const int count = int(actions.size());
		const int index = int(std::find(actions.begin(), actions.end(), _selected)-actions.begin())%count;
		_bMoved = true;
		select(actions[(index+step+count)%count]);
	}
}

void ReportActions::choose()
{
	if (!_buttons[_selected]->isHidden())
	{
		emit signalAction(_selected);
	}
}

void ReportActions::setCommands(const Commands& commands)
{
	if (!(commands==_commands))
	{
		_commands = commands;
		_pLegend->commands = commands;
		_pLegend->setVisible(commands.state!=Commands::OFF);
		_pLegend->update();
		updateButtons();
	}
}

void ReportActions::setCompact(bool state)
{
	for (Button* pButton : _buttons)
	{
		if (pButton->bCompact!=state)
		{
			pButton->bCompact = state;
			pButton->updateGeometry();
		}
	}
}

void ReportActions::updateButtons()
{
	const std::vector<Action>& actions = getVisibleActions();
	const bool bPads = _commands.state!=Commands::OFF;
	if (bPads && !actions.empty() && std::find(actions.begin(), actions.end(), _selected)==actions.end())
	{
		_selected = std::find(actions.begin(), actions.end(), _best)==actions.end() ? actions.front() : _best;
	}
	for (int i=0; i<ACTION_COUNT; ++i)
	{
		_buttons[i]->bSelected = i==(bPads ? _selected : _best); // With the mouse only, the best action can be a button of the Exercises tab
		_buttons[i]->commands = _commands;
		_buttons[i]->update();
	}
}
