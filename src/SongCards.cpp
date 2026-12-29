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

#include "SongCards.h"
#include "Icons.h"
#include "SongTags.h"
#include "Songs.h"

#include <QtCore/QLocale>
#include <QtGui/QHelpEvent>
#include <QtGui/QMouseEvent>
#include <QtGui/QPainter>
#include <QtWidgets/QHBoxLayout>
#include <QtWidgets/QLabel>
#include <QtWidgets/QPushButton>
#include <QtWidgets/QToolTip>
#include <QtWidgets/QVBoxLayout>

#include <algorithm>
#include <functional>

namespace
{
	const QColor COLOR_WEAK(255, 150, 45);
	const int MARGIN = 5;

	class CardWidget : public QWidget
	{
	public:
		CardWidget(const SongCards::Card& card, const SongHistory::Song& song, Songs* pSongs, QWidget* pParent):QWidget(pParent),
			_card(card),
			_song(song),
			_pSongs(pSongs),
			_pButton(new QPushButton(Icons::get(Icons::ADD), SongCards::tr("Add"), this))
		{
			setObjectName("songCard");
			setAccessibleName(song.getName());
			setToolTip(song.getName());
			setCursor(Qt::PointingHandCursor);
			setMinimumWidth(260);
			setFixedHeight(2*fontMetrics().height()+2*MARGIN+4);
			_pButton->setObjectName("buttonAddSong");
			_pButton->setToolTip(SongCards::tr("Adds this song to a setlist"));
			_pButton->setCursor(Qt::ArrowCursor);
			QHBoxLayout* pLayout = new QHBoxLayout(this);
			pLayout->setContentsMargins(0, 0, 8, 0);
			pLayout->addStretch(1);
			pLayout->addWidget(_pButton);
		}

		QPushButton* getButton() const {return _pButton;}

		std::function<void()> onClick;
		std::function<void(int)> onTechnique;

	protected:
		void mouseReleaseEvent(QMouseEvent* pEvent) override
		{
			if (pEvent->button()==Qt::LeftButton && rect().contains(pEvent->position().toPoint()) && onClick)
			{
				// This card can be deleted
				const std::function<void()> click = onClick;
				const std::function<void(int)> clickTechnique = onTechnique;
				const int technique = getTags().find(pEvent->position().toPoint());
				technique>=0 ? clickTechnique(technique) : click();
			}
		}

		bool event(QEvent* pEvent) override
		{
			const QHelpEvent* pHelp = pEvent->type()==QEvent::ToolTip ? static_cast<QHelpEvent*>(pEvent) : nullptr;
			const QRect eliteRect = pHelp ? getEliteRect() : QRect();
			if (eliteRect.isValid() && eliteRect.adjusted(-2, -3, 2, 3).contains(pHelp->pos()))
			{
				QToolTip::showText(pHelp->globalPos(), SongTags::getEliteToolTip(), this, eliteRect);
				return true;
			}
			const int technique = pHelp ? getTags().find(pHelp->pos()) : -1;
			if (technique>=0)
			{
				QToolTip::showText(pHelp->globalPos(), SongTags::getToolTip(_song.techniques, technique, _pSongs->isTechniqueActive(technique)), this, getTags().getRect(technique));
				return true;
			}
			return QWidget::event(pEvent);
		}

		void paintEvent(QPaintEvent*) override
		{
			QPainter painter(this);
			painter.fillRect(rect(), palette().alternateBase());
			painter.fillRect(QRect(0, 0, 3, height()), COLOR_WEAK);
			const QColor color = palette().color(QPalette::WindowText);
			QColor lightColor = color;
			lightColor.setAlphaF(0.65f);
			const int coverSize = height()-2*MARGIN;
			_pSongs->getCovers().draw(painter, QRect(3+MARGIN, MARGIN, coverSize, coverSize), _song.path, color);

			const QRect area = getArea();
			const int width = area.width();
			const int titleWidth = getTitleWidth();
			const SongTags::Layout tags = getTags();
			tags.draw(painter);
			const int nameWidth = titleWidth-12-tags.getWidth();
			const int step = area.height()/2;
			QFont bold = font();
			bold.setBold(true);
			const auto draw = [&](int x, int line, int maxWidth, const QString& text, const QFont& textFont, const QColor& textColor)
			{
				painter.setFont(textFont);
				painter.setPen(textColor);
				const QFontMetrics metrics(textFont);
				const QString elided = metrics.elidedText(text, Qt::ElideRight, std::max(0, maxWidth));
				painter.drawText(QRect(x, area.top()+line*step, std::max(0, maxWidth), step), Qt::AlignLeft|Qt::AlignVCenter, elided);
				return x+metrics.horizontalAdvance(elided);
			};
			const QRect eliteRect = getEliteRect();
			draw(area.left(), 0, nameWidth-(eliteRect.isValid() ? SongTags::getEliteWidth(font()) : 0), _song.title, bold, color);
			if (eliteRect.isValid())
			{
				SongTags::drawElite(painter, eliteRect, font(), color);
			}
			draw(area.left(), 1, nameWidth, _song.artist, font(), lightColor);
			const int right = area.left()+width;
			int x = area.left()+titleWidth;
			x = draw(x, 0, right-x, _card.text, font(), color);
			x = _card.pattern.isEmpty() ? x : draw(x, 0, right-x, _card.pattern, bold, COLOR_WEAK);
			draw(x, 0, right-x, _card.end, font(), color);
			draw(area.left()+titleWidth, 1, width-titleWidth, _card.detail, font(), _card.bNew ? SongCards::getNewColor(palette()) : lightColor);
		}

	private:
		QRect getArea() const
		{
			const int left = 3+2*MARGIN+(height()-2*MARGIN)+5;
			return QRect(left, MARGIN, _pButton->x()-10-left, height()-2*MARGIN);
		}

		int getTitleWidth() const {return getArea().width()*36/100;}

		SongTags::Layout getTags() const
		{
			QFont bold = font();
			bold.setBold(true);
			const QRect area = getArea();
			const int titleWidth = QFontMetrics(bold).horizontalAdvance(_song.title)+(_song.eliteNotes>0 ? SongTags::getEliteWidth(font()) : 0);
			return SongTags::Layout(_pSongs->getTags(_song.id), QRect(area.left(), area.top(), getTitleWidth()-12, area.height()), std::max(titleWidth, fontMetrics().horizontalAdvance(_song.artist)));
		}

		/// Mark after the title of a song which has a track for the Elite Drums. @return Empty without this track
		QRect getEliteRect() const
		{
			if (_song.eliteNotes<=0)
			{
				return QRect();
			}
			QFont bold = font();
			bold.setBold(true);
			const QRect area = getArea();
			const QFontMetrics metrics(bold);
			const int nameWidth = getTitleWidth()-12-getTags().getWidth()-SongTags::getEliteWidth(font());
			return SongTags::getEliteRect(QRect(area.left(), area.top(), nameWidth, area.height()/2), metrics.horizontalAdvance(metrics.elidedText(_song.title, Qt::ElideRight, std::max(0, nameWidth))), font());
		}

	private:
		SongCards::Card		_card;
		SongHistory::Song	_song;
		Songs*				_pSongs;
		QPushButton*		_pButton;
	};
}

SongCards::SongCards(Songs* pSongs, int cardCount, QWidget* pParent):QWidget(pParent),
	_pSongs(pSongs),
	_cardCount(size_t(cardCount)),
	_first(0),
	_pLabelTitle(new QLabel(this)),
	_pButtonOthers(new QPushButton(tr("Others"), this)),
	_pLabelMessage(new QLabel(this)),
	_pContent(nullptr)
{
	QVBoxLayout* pLayout = new QVBoxLayout(this);
	pLayout->setContentsMargins(0, 0, 0, 0);
	pLayout->setSpacing(4);
	QHBoxLayout* pLayoutTitle = new QHBoxLayout();
	_pLabelTitle->setObjectName("labelSongCards");
	_pLabelTitle->setTextFormat(Qt::PlainText);
	QFont font = _pLabelTitle->font();
	font.setBold(true);
	_pLabelTitle->setFont(font);
	_pLabelTitle->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Preferred);
	_pLabelTitle->hide();
	pLayoutTitle->addWidget(_pLabelTitle, 1000);
	pLayoutTitle->addStretch(1); // The title can be hidden
	_pButtonOthers->setObjectName("buttonOtherSongs");
	_pButtonOthers->setToolTip(tr("Displays other songs"));
	_pButtonOthers->hide();
	connect(_pButtonOthers, &QPushButton::clicked, this, [this]()
	{
		_first = _first+_cardCount<_cards.size() ? _first+_cardCount : 0;
		updateCards();
	});
	pLayoutTitle->addWidget(_pButtonOthers);
	pLayout->addLayout(pLayoutTitle);
	_pLabelMessage->setObjectName("labelSongCardsMessage");
	_pLabelMessage->setTextFormat(Qt::PlainText);
	_pLabelMessage->setWordWrap(true);
	_pLabelMessage->hide();
	pLayout->addWidget(_pLabelMessage);
	setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Fixed);
	connect(&_pSongs->getCovers(), &SongCovers::signalLoaded, this, [this]()
	{
		if (_pContent)
		{
			for (QWidget* pCard : _pContent->findChildren<QWidget*>("songCard"))
			{
				pCard->update();
			}
		}
	});
}

void SongCards::setTitle(const QString& title)
{
	_pLabelTitle->setText(title);
	_pLabelTitle->setVisible(!title.isEmpty());
}

void SongCards::setCards(const std::vector<Card>& cards, const QString& message)
{
	const bool bSame = cards.size()==_cards.size() && std::equal(cards.begin(), cards.end(), _cards.begin(), [](const Card& a, const Card& b) {return a.songId==b.songId;});
	_first = bSame ? _first : 0;
	_cards = cards;
	_pLabelMessage->setText(message);
	_pLabelMessage->setVisible(cards.empty() && !message.isEmpty());
	updateCards();
}

QStringList SongCards::getVisibleIds() const
{
	QStringList ids;
	for (size_t i=_first; i<std::min(_cards.size(), _first+_cardCount); ++i)
	{
		ids << _cards[i].songId;
	}
	return ids;
}

void SongCards::updateCards()
{
	if (_pContent)
	{
		_pContent->hide();
		_pContent->deleteLater(); // The button can be the one which was clicked
		_pContent = nullptr;
	}
	_pButtonOthers->setVisible(_cards.size()>_cardCount);
	if (_cards.empty())
	{
		return;
	}
	_pContent = new QWidget(this);
	QVBoxLayout* pLayout = new QVBoxLayout(_pContent);
	pLayout->setContentsMargins(0, 0, 0, 0);
	pLayout->setSpacing(4);
	for (const QString& id : getVisibleIds())
	{
		const SongHistory::Song* pSong = _pSongs->getHistory().getData().find(id);
		const auto it = std::find_if(_cards.begin(), _cards.end(), [&id](const Card& card) {return card.songId==id;});
		if (!pSong)
		{
			continue;
		}
		CardWidget* pCard = new CardWidget(*it, *pSong, _pSongs, _pContent);
		QPushButton* pButton = pCard->getButton();
		pButton->setProperty("song", id);
		connect(pButton, &QPushButton::clicked, this, [this, id, pButton]() {emit signalAdd(id, pButton);});
		pCard->onClick = [this, id]() {emit signalClicked(id);};
		pCard->onTechnique = [this](int technique) {emit signalTechnique(technique);};
		pLayout->addWidget(pCard);
	}
	layout()->addWidget(_pContent);
	_pContent->show();
}

QColor SongCards::getNewColor(const QPalette& palette) {return palette.color(QPalette::Base).lightness()<128 ? QColor(76, 194, 255) : QColor(0, 95, 184);}

QString SongCards::getEstimateText(double estimate) {return tr("about %1 %").arg(std::max(0, std::min(99, qRound(estimate))));}

QString SongCards::getPercentText(const SongAnalysis::Song& song)
{
	return song.isPlayed() ? tr("best: %1").arg(song.best.getPercentText()) : song.bEstimate ? getEstimateText(song.estimate) : QString();
}

SongCards::Card SongCards::createCard(const SongAnalysis::Suggestion& suggestion)
{
	const SongAnalysis::Song& song = suggestion.song;
	Card card;
	card.songId = song.pSong->id;
	card.text = suggestion.reason;
	if (suggestion.bPattern)
	{
		card.text = tr("Your pattern")+" ";
		card.pattern = song.weakPoint;
		card.end = tr(": %1 times").arg(song.weakCount);
	}
	card.bNew = !song.isPlayed();
	card.detail = song.isPlayed() ? tr("Your best: %1").arg(song.best.getPercentText()) : song.bEstimate ? tr("You should play %1").arg(getEstimateText(song.estimate)) : tr("Not played");
	return card;
}

SongCards::Card SongCards::createCard(const SongAnalysis::Song& song)
{
	Card card;
	card.songId = song.pSong->id;
	QStringList texts;
	if (!song.pSong->style.isEmpty())
	{
		texts << song.pSong->style;
	}
	if (song.pSong->tempo>0)
	{
		texts << tr("%1 bpm").arg(qRound(song.pSong->tempo));
	}
	card.text = texts.join(", ");
	card.bNew = !song.isPlayed();
	const QString percent = getPercentText(song);
	card.detail = song.isPlayed() ? percent : percent.isEmpty() ? tr("not played") : tr("not played, %1").arg(percent);
	return card;
}
