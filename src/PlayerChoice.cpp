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
#include "PlayerChoice.h"
#include "Players.h"

#include <QtGui/QKeyEvent>
#include <QtGui/QMouseEvent>
#include <QtGui/QPainter>
#include <QtGui/QTransform>
#include <QtWidgets/QMenu>

#include <algorithm>
#include <cmath>

namespace
{
	const double CARD_WIDTH(156);
	const double CARD_HEIGHT(206);
	const double SPACE(16);
	const double TITLE_HEIGHT(92);	///< Title and explanation
	const double FOOT_HEIGHT(34);
	const int PICTURE(96);
}

PlayerChoice::PlayerChoice(const Players& players, const std::vector<Command>& commands, QWidget* pParent):QWidget(pParent),
	_players(players),
	_hovered(-1),
	_bChosen(false)
{
	setObjectName("playerChoice");
	setMouseTracking(true);
	setFocusPolicy(Qt::StrongFocus);
	const auto add = [&](qint64 id, const QString& detail)
	{
		const size_t index = _cards.size();
		_cards.push_back(Card{id, players.getName(id), detail, index<commands.size() ? commands[index] : Command{-1, QString(), QColor()}});
	};
	for (const Players::Player& player : players.getPlayers())
	{
		add(player.id, player.id==players.getLast() ? tr("last player") : QString());
	}
	add(Players::GUEST, tr("not counted"));
	resize(pParent->size());
	pParent->installEventFilter(this);
}

bool PlayerChoice::onPad(int padType)
{
	for (size_t i=0; i<_cards.size(); ++i)
	{
		if (!_cards[i].command.name.isEmpty() && _cards[i].command.padType==padType)
		{
			choose(int(i));
			return true;
		}
	}
	return false;
}

void PlayerChoice::choose(int index)
{
	if (!_bChosen && index>=0 && index<getCount())
	{
		_bChosen = true;
		emit signalChosen(_cards[size_t(index)].player);
	}
}

QIcon PlayerChoice::getIcon(const Players& players, qint64 player, int size)
{
	QIcon icon;
	for (double ratio : {1., 1.5, 2.})
	{
		icon.addPixmap(players.getPixmap(player, size, ratio));
	}
	return icon;
}

void PlayerChoice::fillMenu(QMenu* pMenu, const Players& players, qint64 checked, const std::function<void(qint64)>& function)
{
	const int size = 20;
	const auto add = [&](qint64 id, const QString& text)
	{
		QAction* pAction = pMenu->addAction(getIcon(players, id, size), text, pMenu, [function, id]() {function(id);});
		pAction->setObjectName(QString("actionPlayer%1").arg(id));
		pAction->setData(id);
		QFont font = pAction->font();
		font.setBold(id==checked);
		pAction->setFont(font); // Some styles draw the mark on the picture: this is visible with all of them
		pAction->setCheckable(true);
		pAction->setChecked(id==checked);
		pAction->setIconVisibleInMenu(true);
	};
	for (const Players::Player& player : players.getPlayers())
	{
		add(player.id, QString(player.name).replace("&", "&&"));
	}
	pMenu->addSeparator();
	add(Players::GUEST, tr("Guest (not counted)"));
}

double PlayerChoice::getScale() const
{
	// As large as possible in a full screen, one line of cards as long as they stay readable
	const int columns = std::min(getCount(), 5);
	const int rows = (getCount()+columns-1)/columns;
	const double wantedWidth = columns*(CARD_WIDTH+SPACE)+SPACE;
	const double wantedHeight = TITLE_HEIGHT+rows*(CARD_HEIGHT+SPACE)+FOOT_HEIGHT;
	return std::max(0.35, std::min({width()/wantedWidth, height()/wantedHeight, 1.6}));
}

std::vector<QRectF> PlayerChoice::getRects(double* pTop) const
{
	const double scale = getScale();
	const int columns = std::min(getCount(), 5);
	const int rows = (getCount()+columns-1)/columns;
	const double top = std::max(0., (height()/scale-TITLE_HEIGHT-rows*(CARD_HEIGHT+SPACE)-FOOT_HEIGHT)/2);
	if (pTop)
	{
		*pTop = top;
	}
	std::vector<QRectF> rects;
	for (int i=0; i<getCount(); ++i)
	{
		const int row = i/columns;
		const int count = row+1==rows ? getCount()-row*columns : columns;
		const double left = (width()/scale-count*CARD_WIDTH-(count-1)*SPACE)/2;
		rects.push_back(QRectF(left+(i%columns)*(CARD_WIDTH+SPACE), top+TITLE_HEIGHT+row*(CARD_HEIGHT+SPACE), CARD_WIDTH, CARD_HEIGHT));
	}
	return rects;
}

int PlayerChoice::getCardAt(const QPointF& position) const
{
	const std::vector<QRectF>& rects = getRects();
	const QPointF point = position/getScale();
	const auto it = std::find_if(rects.begin(), rects.end(), [&point](const QRectF& rect) {return rect.contains(point);});
	return it==rects.end() ? -1 : int(it-rects.begin());
}

void PlayerChoice::paintEvent(QPaintEvent*)
{
	QPainter painter(this);
	painter.setRenderHint(QPainter::Antialiasing);
	painter.setRenderHint(QPainter::SmoothPixmapTransform);
	QColor background = palette().color(QPalette::Window);
	background.setAlpha(242);
	painter.fillRect(rect(), background);
	const double scale = getScale();
	const double ratio = devicePixelRatioF();
	double top = 0;
	const std::vector<QRectF>& rects = getRects(&top);
	painter.scale(scale, scale);
	const double fullWidth = width()/scale;
	const QColor text = palette().color(QPalette::WindowText);
	QColor soft = text;
	soft.setAlpha(165);
	const auto setFont = [&painter, this](int size, bool bBold)
	{
		QFont font = this->font();
		font.setPixelSize(size);
		font.setBold(bBold);
		painter.setFont(font);
	};
	setFont(26, true);
	painter.setPen(text);
	painter.drawText(QRectF(0, top+6, fullWidth, 36), Qt::AlignCenter, tr("Who plays?"));
	setFont(14, false);
	painter.setPen(soft);
	const bool bPads = std::any_of(_cards.begin(), _cards.end(), [](const Card& card) {return !card.command.name.isEmpty();});
	painter.drawText(QRectF(0, top+46, fullWidth, 24), Qt::AlignCenter, bPads ? tr("Hit the pad under your picture, or click on it.") : tr("Click on your picture."));

	for (int i=0; i<getCount(); ++i)
	{
		const Card& card = _cards[size_t(i)];
		const QRectF& rect = rects[size_t(i)];
		const bool bLast = card.player==_players.getCurrent();
		QColor frame = palette().color(i==_hovered || bLast ? QPalette::Highlight : QPalette::Mid);
		painter.setPen(QPen(frame, i==_hovered ? 2.5 : 1.5));
		painter.setBrush(palette().color(QPalette::Base));
		painter.drawRoundedRect(rect, 10, 10);
		const QRectF picture(rect.center().x()-PICTURE/2., rect.top()+14, PICTURE, PICTURE);
		painter.drawPixmap(picture, _players.getPixmap(card.player, PICTURE, ratio*scale), QRectF(QPointF(0, 0), QSizeF(PICTURE, PICTURE)*ratio*scale));
		setFont(16, true);
		painter.setPen(palette().color(QPalette::Text));
		painter.drawText(QRectF(rect.left()+6, rect.top()+114, rect.width()-12, 24), Qt::AlignCenter, painter.fontMetrics().elidedText(card.name, Qt::ElideRight, int(rect.width())-12));
		setFont(12, false);
		painter.setPen(soft);
		painter.drawText(QRectF(rect.left()+6, rect.top()+138, rect.width()-12, 18), Qt::AlignCenter, card.detail);
		if (!card.command.name.isEmpty())
		{
			setFont(13, true);
			const QRectF pad(rect.left()+26, rect.bottom()-42, rect.width()-52, 28);
			painter.setPen(Qt::NoPen);
			painter.setBrush(card.command.color);
			painter.drawRoundedRect(pad, 14, 14);
			painter.setPen(qGray(card.command.color.rgb())>150 ? Qt::black : Qt::white);
			painter.drawText(pad, Qt::AlignCenter, card.command.name);
		}
	}
	setFont(12, false);
	painter.setPen(soft);
	const double bottom = rects.empty() ? top : rects.back().bottom();
	painter.drawText(QRectF(0, bottom+8, fullWidth, 22), Qt::AlignCenter, _players.isGuest() ? tr("Esc: the guest still plays.") : tr("Esc: %1 stays the player.").arg(_players.getCurrentName()));
}

void PlayerChoice::mousePressEvent(QMouseEvent* pEvent)
{
	if (pEvent->button()==Qt::LeftButton)
	{
		choose(getCardAt(pEvent->position()));
	}
}

void PlayerChoice::mouseMoveEvent(QMouseEvent* pEvent)
{
	const int card = getCardAt(pEvent->position());
	setCursor(card<0 ? Qt::ArrowCursor : Qt::PointingHandCursor);
	if (card!=_hovered)
	{
		_hovered = card;
		update();
	}
}

void PlayerChoice::leaveEvent(QEvent*)
{
	_hovered = -1;
	update();
}

bool PlayerChoice::event(QEvent* pEvent)
{
	// Not the shortcut of the full screen
	if (pEvent->type()==QEvent::ShortcutOverride && static_cast<QKeyEvent*>(pEvent)->key()==Qt::Key_Escape)
	{
		pEvent->accept();
		return true;
	}
	return QWidget::event(pEvent);
}

void PlayerChoice::keyPressEvent(QKeyEvent* pEvent)
{
	if (pEvent->key()==Qt::Key_Escape)
	{
		const auto it = std::find_if(_cards.begin(), _cards.end(), [this](const Card& card) {return card.player==_players.getCurrent();});
		choose(it==_cards.end() ? getCount()-1 : int(it-_cards.begin()));
		return;
	}
	QWidget::keyPressEvent(pEvent);
}

bool PlayerChoice::eventFilter(QObject* pObject, QEvent* pEvent)
{
	if (pObject==parent() && pEvent->type()==QEvent::Resize)
	{
		resize(parentWidget()->size());
	}
	return QWidget::eventFilter(pObject, pEvent);
}
