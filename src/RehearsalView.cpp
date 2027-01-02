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

#include "RehearsalView.h"
#include "Exercises.h"
#include "Icons.h"
#include "LyricsWindow.h"
#include "MusicKey.h"
#include "Rehearsal.h"
#include "WrapLayout.h"

#include <QtGui/QKeyEvent>
#include <QtGui/QPainter>
#include <QtWidgets/QCheckBox>
#include <QtWidgets/QHBoxLayout>
#include <QtWidgets/QLabel>
#include <QtWidgets/QMenu>
#include <QtWidgets/QPushButton>
#include <QtWidgets/QStyle>
#include <QtWidgets/QVBoxLayout>

#include <algorithm>
#include <cmath>

namespace
{
	/// The box is as large as its text: the styles have only a small one
	class LargeCheckBox : public QCheckBox
	{
	public:
		using QCheckBox::QCheckBox;

		QSize sizeHint() const override {return QSize(getBox()+getGap()+fontMetrics().horizontalAdvance(text())+4, fontMetrics().height()+4);}
		QSize minimumSizeHint() const override {return sizeHint();}

	protected:
		bool hitButton(const QPoint& position) const override {return rect().contains(position);}

		void paintEvent(QPaintEvent*) override
		{
			const int box = getBox();
			const QRect area = QStyle::visualRect(layoutDirection(), rect(), rect().adjusted(2, 0, -2, 0));
			const QRectF square = QRectF(QStyle::alignedRect(layoutDirection(), Qt::AlignLeft|Qt::AlignVCenter, QSize(box, box), area)).adjusted(1, 1, -1, -1);
			const QPalette::ColorGroup group = isEnabled() ? QPalette::Active : QPalette::Disabled;
			const QColor color = palette().color(group, QPalette::WindowText);
			QPainter painter(this);
			painter.setRenderHint(QPainter::Antialiasing);
			painter.setPen(QPen(isChecked() ? palette().color(group, QPalette::Highlight) : color, std::max(1., box*0.07)));
			painter.setBrush(isChecked() ? QBrush(palette().color(group, QPalette::Highlight)) : QBrush(Qt::NoBrush));
			painter.drawRoundedRect(square, box*0.15, box*0.15);
			if (isChecked())
			{
				painter.setPen(QPen(palette().color(group, QPalette::HighlightedText), std::max(1.5, box*0.12), Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
				const auto at = [&square](double x, double y) {return QPointF(square.left()+x*square.width(), square.top()+y*square.height());};
				painter.drawPolyline(QPolygonF({at(0.24, 0.52), at(0.43, 0.71), at(0.77, 0.31)}));
			}
			painter.setPen(color);
			const int offset = box+getGap();
			painter.drawText(isRightToLeft() ? area.adjusted(0, 0, -offset, 0) : area.adjusted(offset, 0, 0, 0), Qt::AlignLeft|Qt::AlignVCenter, text());
		}

	private:
		int getBox() const {return fontMetrics().ascent();}
		int getGap() const {return getBox()/3;}
	};

	const double LINES(21);			///< Lines of text in the height of the view
	const double COLUMNS(44);		///< Same thing for its width, in heights of text
	const double COVER_SIZE(7.5);	///< In heights of text
	const int SPEED_RANGE(50);		///< Choices of the menu, in percent under 100

	QString getNumberText(int value) {return value>0 ? QString("+%1").arg(value) : QString(value<0 ? QString(QChar(0x2212)) : QString())+QString::number(std::abs(value));}
}

RehearsalView::RehearsalView(Rehearsal* pRehearsal, QWidget* pParent): QWidget(pParent),
	_pRehearsal(pRehearsal)
{
	setObjectName("rehearsalView");
	setFocusPolicy(Qt::StrongFocus);
	setCursor(Qt::ArrowCursor); // Hidden on the full screen
	const auto createLabel = [this](const char* pName)
	{
		QLabel* pLabel = new QLabel(this);
		pLabel->setObjectName(pName);
		pLabel->setTextFormat(Qt::PlainText);
		_texts.push_back(pLabel);
		return pLabel;
	};
	QVBoxLayout* pLayout = new QVBoxLayout(this);
	pLayout->addStretch(1);
	QHBoxLayout* pTop = new QHBoxLayout();
	_pCover = new QLabel(this);
	_pCover->setObjectName("labelRehearsalCover");
	_pCover->setAlignment(Qt::AlignCenter);
	pTop->addWidget(_pCover, 0, Qt::AlignTop);
	QVBoxLayout* pTexts = new QVBoxLayout();
	pTexts->setSpacing(0);
	_pNumber = createLabel("labelRehearsalNumber");
	_pTitle = createLabel("labelRehearsalTitle");
	_pTitle->setWordWrap(true);
	_pArtist = createLabel("labelRehearsalArtist");
	for (QLabel* pLabel : {_pNumber, _pTitle, _pArtist}) {pTexts->addWidget(pLabel);}
	WrapLayout* pSettings = new WrapLayout();
	_pSettingsLayout = pSettings;
	_pKey = new KeyControl("Rehearsal", this);
	_pKey->setObjectName("keyRehearsal");
	_texts.push_back(_pKey);
	for (QWidget* pChild : _pKey->findChildren<QWidget*>())
	{
		pChild->setFocusPolicy(Qt::NoFocus);
		_texts.push_back(pChild);
	}
	connect(_pKey, &KeyControl::signalChanged, this, [this](int semitones) {_pRehearsal->setKey(semitones);});
	_pKeyText = createLabel("labelRehearsalKey");
	pSettings->addWidget(_pKeyText);
	pSettings->addWidget(_pKey);
	_pTempo = createButton("buttonRehearsalTempo", QString(), tr("Tempo of this song for the rehearsal"), nullptr);
	_pMenuSpeeds = new QMenu(_pTempo);
	_pMenuSpeeds->setObjectName("menuRehearsalTempo");
	connect(_pMenuSpeeds, &QMenu::aboutToShow, this, &RehearsalView::fillSpeeds);
	_pTempo->setMenu(_pMenuSpeeds);
	pSettings->addWidget(_pTempo);
	_pBand = createLabel("labelRehearsalBand");
	pSettings->addWidget(_pBand);
	pTexts->addLayout(pSettings);
	pTop->addLayout(pTexts, 1);
	pLayout->addLayout(pTop);

	_pNote = createLabel("labelRehearsalNote");
	_pNote->setWordWrap(true);
	pLayout->addWidget(_pNote);
	_pMessage = createLabel("labelRehearsalMessage");
	_pMessage->setWordWrap(true);
	pLayout->addWidget(_pMessage);

	WrapLayout* pSections = new WrapLayout();
	_pFrom = createLabel("labelRehearsalFrom");
	_pFrom->setText(tr("Start from:"));
	pSections->addWidget(_pFrom);
	_pSection = createButton("buttonRehearsalSection", QString(), tr("Left and right arrows: previous or next section"), nullptr);
	_pMenuSections = new QMenu(_pSection);
	_pMenuSections->setObjectName("menuRehearsalSections");
	connect(_pMenuSections, &QMenu::aboutToShow, this, &RehearsalView::fillSections);
	_pSection->setMenu(_pMenuSections);
	pSections->addWidget(_pSection);
	_pLoop = new LargeCheckBox(tr("In a Loop"), this);
	_pLoop->setObjectName("checkBoxRehearsalLoop");
	_pLoop->setToolTip(tr("Only this section, or the whole song from the beginning, again and again until Space is pressed (L)"));
	_pLoop->setFocusPolicy(Qt::NoFocus);
	_texts.push_back(_pLoop);
	connect(_pLoop, &QCheckBox::toggled, this, [this](bool state) {_pRehearsal->setLoop(state);});
	pSections->addWidget(_pLoop);
	pLayout->addLayout(pSections);

	WrapLayout* pButtons = new WrapLayout();
	_pStart = createButton("buttonRehearsalStart", tr("Start (Space)"), tr("One bar of clicks, then the song"), [this]() {_pRehearsal->play();});
	_pStart->setIcon(Icons::get(Icons::PLAY));
	_pPrevious = createButton("buttonRehearsalPrevious", tr("Previous"), tr("Previous song (Page Up)"), [this]() {_pRehearsal->previous();});
	_pSkip = createButton("buttonRehearsalNext", tr("Skip"), tr("Next song (Page Down)"), [this]() {_pRehearsal->next();});
	_pScore = createButton("buttonRehearsalScore", tr("See the Score"), tr("To read it, or to choose the bars to play in a loop"), [this]() {_pRehearsal->hidePresentation();});
	_pLyrics = createButton("buttonRehearsalLyrics", tr("Lyrics"), tr("For the singer, on the other screen if there is one"), nullptr);
	_pLyrics->setCheckable(true);
	connect(_pLyrics, &QPushButton::clicked, this, [this](bool state) {state ? _pRehearsal->getLyricsWindow()->open() : _pRehearsal->getLyricsWindow()->hide();});
	_pEnd = createButton("buttonRehearsalEnd", tr("End"), tr("The rehearsal is finished"), [this]() {_pRehearsal->stop();});
	for (QPushButton* pButton : {_pStart, _pPrevious, _pSkip, _pScore, _pLyrics, _pEnd}) {pButtons->addWidget(pButton);}
	pLayout->addLayout(pButtons);
	_pNext = createLabel("labelRehearsalNext");
	_pNext->setWordWrap(true);
	pLayout->addWidget(_pNext);
	pLayout->addStretch(1);

	_pBack = new QPushButton(Icons::get(Icons::PREVIOUS), tr("Back to the Song"), pParent);
	_pBack->setObjectName("buttonRehearsalBack");
	_pBack->setFocusPolicy(Qt::NoFocus);
	_pBack->setCursor(Qt::ArrowCursor);
	_pBack->setAutoFillBackground(true);
	_pBack->hide();
	connect(_pBack, &QPushButton::clicked, this, [this]() {_pRehearsal->showPresentation();});

	connect(pRehearsal, &Rehearsal::signalChanged, this, &RehearsalView::updateContent);
	resize(pParent->size());
	pParent->installEventFilter(this);
	hide();
}

QPushButton* RehearsalView::createButton(const char* pName, const QString& text, const QString& toolTip, const std::function<void()>& function)
{
	QPushButton* pButton = new QPushButton(text, this);
	pButton->setObjectName(pName);
	pButton->setToolTip(toolTip);
	pButton->setFocusPolicy(Qt::NoFocus); // Space always starts the song
	if (function)
	{
		connect(pButton, &QPushButton::clicked, this, function);
	}
	_texts.push_back(pButton);
	return pButton;
}

void RehearsalView::showBack(bool state)
{
	_pBack->setVisible(state);
	if (state)
	{
		_pBack->adjustSize();
		_pBack->move(12, 12);
		_pBack->raise();
	}
}

void RehearsalView::updateContent()
{
	const SongHistory::Setlist* pSetlist = _pRehearsal->getSetlist();
	const SongHistory::Setlist::Item* pItem = _pRehearsal->getItem();
	if (!_pRehearsal->isActive() || !pItem)
	{
		return;
	}
	const Rehearsal::State state = _pRehearsal->getState();
	const int index = _pRehearsal->getIndex();
	const int count = int(pSetlist->items.size());
	_pNumber->setText(tr("Song %1 of %2").arg(index+1).arg(count));
	_pTitle->setText(pItem->title);
	_pArtist->setText(pItem->artist);
	_pArtist->setVisible(!pItem->artist.isEmpty());
	_pKey->setValue(pItem->key);
	const int songKey = _pRehearsal->getSongKey();
	_pKey->setSongKey(songKey);
	_pKeyText->setText(songKey==MusicKey::UNKNOWN ? QString() : MusicKey::getName(MusicKey::transpose(songKey, pItem->key)));
	_pKeyText->setVisible(songKey!=MusicKey::UNKNOWN);
	_pKey->setShort(songKey!=MusicKey::UNKNOWN);
	const int tempo = _pRehearsal->getTempo();
	const QString speed = tr("%1 %").arg(pItem->speed);
	_pTempo->setText(tempo==0 ? speed : pItem->speed==100 ? tr("%1 bpm").arg(tempo) : tr("%1 bpm (%2)").arg(tempo).arg(speed));
	const QString band = Rehearsal::getBandText(pSetlist->band);
	_pBand->setText(band.isEmpty() ? tr("With all the instruments") : tr("Without %1").arg(band));
	_pNote->setText(pItem->note);
	_pNote->setVisible(!pItem->note.isEmpty());

	QStringList messages;
	if (state==Rehearsal::PREPARING)
	{
		messages << tr("LilyPond draws the score...");
	}
	else if (state==Rehearsal::PROBLEM)
	{
		messages << _pRehearsal->getProblem();
	}
	if (_pRehearsal->isFinished())
	{
		messages << tr("That was the last song of the setlist.");
	}
	if (!_pRehearsal->hasMusic())
	{
		messages << tr("The sound files of this song are not found: only the score scrolls.");
	}
	else if (!_pRehearsal->getNotRemoved().isEmpty())
	{
		messages << tr("Still heard: %1. They have no sound file of their own in this song.").arg(_pRehearsal->getNotRemoved().join(", "));
	}
	_pMessage->setText(messages.join('\n'));
	_pMessage->setVisible(!messages.isEmpty());

	const std::vector<SongSections::Section>& sections = _pRehearsal->getSections();
	const int section = _pRehearsal->getSection();
	_pSection->setText(section<0 ? tr("Beginning") : QString(sections[size_t(section)].name).replace("&", "&&"));
	for (QWidget* pWidget : std::initializer_list<QWidget*>{_pFrom, _pSection}) // The loop is also for a whole song
	{
		pWidget->setVisible(!sections.empty());
	}
	_pLoop->setChecked(_pRehearsal->isLoop());
	_pStart->setEnabled(state==Rehearsal::READY);
	_pScore->setEnabled(state==Rehearsal::READY);
	_pPrevious->setEnabled(index>0);
	_pSkip->setEnabled(index+1<count);
	_pLyrics->setChecked(_pRehearsal->getLyricsWindow()->isVisible());
	if (index+1<count)
	{
		const SongHistory::Setlist::Item& next = pSetlist->items[size_t(index)+1];
		_pNext->setText(next.key==0 ? tr("Then: %1").arg(next.title) : tr("Then: %1, %2").arg(next.title, getNumberText(next.key)));
	}
	else
	{
		_pNext->setText(tr("Last song"));
	}
	updateSizes();
	update();
}

/// As large as possible: the musicians are far from the screen
void RehearsalView::updateSizes()
{
	const double unit = std::clamp(std::min(height()/LINES, width()/COLUMNS), 9., 60.);
	const auto setSize = [unit](QWidget* pWidget, double factor, bool bBold)
	{
		QFont font = pWidget->font();
		const int size = std::max(9, int(std::lround(unit*factor)));
		if (font.pixelSize()!=size || font.bold()!=bBold)
		{
			font.setPixelSize(size);
			font.setBold(bBold);
			pWidget->setFont(font);
		}
	};
	for (QWidget* pWidget : _texts)
	{
		setSize(pWidget, pWidget==_pTitle ? 2 : pWidget==_pArtist || pWidget==_pNote ? 1.1 : 0.85, pWidget==_pTitle || pWidget==_pStart || pWidget==_pKeyText);
		if (QAbstractButton* pButton = qobject_cast<QAbstractButton*>(pWidget))
		{
			pButton->setIconSize(QSize(int(unit), int(unit)));
			if (QPushButton* pPushButton = qobject_cast<QPushButton*>(pWidget))
			{
				const double added = 1.4+(pButton->icon().isNull() ? 0 : 1.2)+(pPushButton->menu() ? 1 : 0);
				pButton->setMinimumWidth(pButton->fontMetrics().horizontalAdvance(pButton->text())+int(unit*added));
			}
		}
	}
	_pKey->setValue(_pKey->getValue()); // Its widths with this font
	layout()->setContentsMargins(int(unit*1.5), int(unit*0.5), int(unit*1.5), int(unit*0.5));
	layout()->setSpacing(int(unit*0.7));
	_pSettingsLayout->setSpacing(int(unit*0.7));
	_pNote->setMargin(int(unit*0.5));
	const QColor text = palette().color(QPalette::WindowText);
	const QString style = QString("QLabel {background-color: rgba(234, 179, 8, 50); border-radius: 4px; color: %1;}").arg(text.name());
	if (_pNote->styleSheet()!=style)
	{
		_pNote->setStyleSheet(style);
	}
	const QString startStyle = QString("QPushButton {color: %1; background-color: rgba(%2); border: none; border-radius: 4px; padding: 6px 14px;} QPushButton:hover {background-color: rgba(%3);}")
		.arg(palette().color(_pStart->isEnabled() ? QPalette::Active : QPalette::Disabled, QPalette::WindowText).name(), _pStart->isEnabled() ? "34, 197, 94, 70" : "128, 128, 128, 40", _pStart->isEnabled() ? "34, 197, 94, 110" : "128, 128, 128, 40");
	if (_pStart->styleSheet()!=startStyle)
	{
		_pStart->setStyleSheet(startStyle);
	}

	const SongHistory::Setlist::Item* pItem = _pRehearsal->getItem();
	const int size = int(unit*COVER_SIZE);
	const double ratio = devicePixelRatioF();
	QPixmap cover = pItem && getCover ? getCover(pItem->songId, int(std::lround(size*ratio))) : QPixmap();
	cover.setDevicePixelRatio(ratio);
	_pCover->setPixmap(cover);
	_pCover->setFixedWidth(size);
	_pCover->setVisible(!cover.isNull());
}

void RehearsalView::fillSections()
{
	_pMenuSections->clear();
	_pMenuSections->setFont(_pSection->font());
	const std::vector<SongSections::Section>& sections = _pRehearsal->getSections();
	for (int i=Rehearsal::BEGINNING; i<int(sections.size()); ++i)
	{
		QAction* pAction = _pMenuSections->addAction(i<0 ? tr("Beginning") : QString(sections[size_t(i)].name).replace("&", "&&"), this, [this, i]() {_pRehearsal->setSection(i);});
		pAction->setCheckable(true);
		pAction->setChecked(i==_pRehearsal->getSection());
	}
}

void RehearsalView::fillSpeeds()
{
	_pMenuSpeeds->clear();
	_pMenuSpeeds->setFont(_pTempo->font());
	const SongHistory::Setlist::Item* pItem = _pRehearsal->getItem();
	for (int speed=110; speed>=100-SPEED_RANGE; speed-=Rehearsal::SPEED_STEP)
	{
		QAction* pAction = _pMenuSpeeds->addAction(speed==100 ? tr("100 % (tempo of the song)") : tr("%1 %").arg(speed), this, [this, speed]() {_pRehearsal->setSpeed(speed);});
		pAction->setCheckable(true);
		pAction->setChecked(pItem && pItem->speed==speed);
	}
}

bool RehearsalView::eventFilter(QObject* pObject, QEvent* pEvent)
{
	if (pObject==parent() && pEvent->type()==QEvent::Resize)
	{
		resize(parentWidget()->size());
	}
	return QWidget::eventFilter(pObject, pEvent);
}

bool RehearsalView::event(QEvent* pEvent)
{
	if (pEvent->type()==QEvent::ShortcutOverride && static_cast<QKeyEvent*>(pEvent)->key()==Qt::Key_Space) // Also a shortcut of the score
	{
		pEvent->accept();
		return true;
	}
	return QWidget::event(pEvent);
}

void RehearsalView::keyPressEvent(QKeyEvent* pEvent)
{
	if (pEvent->isAutoRepeat() && (pEvent->key()==Qt::Key_Space || pEvent->key()==Qt::Key_L))
	{
		return;
	}
	switch (pEvent->key())
	{
	case Qt::Key_Space:
	case Qt::Key_Return:
	case Qt::Key_Enter:
		_pRehearsal->play();
		break;
	case Qt::Key_Left:
		_pRehearsal->setSection(_pRehearsal->getSection()-1);
		break;
	case Qt::Key_Right:
		_pRehearsal->setSection(_pRehearsal->getSection()+1);
		break;
	case Qt::Key_L:
		_pRehearsal->setLoop(!_pRehearsal->isLoop());
		break;
	case Qt::Key_PageUp:
		_pRehearsal->previous();
		break;
	case Qt::Key_PageDown:
		_pRehearsal->next();
		break;
	default:
		QWidget::keyPressEvent(pEvent);
	}
}

void RehearsalView::paintEvent(QPaintEvent*)
{
	QPainter painter(this);
	painter.fillRect(rect(), palette().color(QPalette::Window));
}

void RehearsalView::resizeEvent(QResizeEvent*)
{
	updateSizes();
}

void RehearsalView::changeEvent(QEvent* pEvent)
{
	if (pEvent->type()==QEvent::PaletteChange && isVisible())
	{
		updateSizes();
	}
	QWidget::changeEvent(pEvent);
}

/// The score is behind
void RehearsalView::wheelEvent(QWheelEvent* pEvent) {pEvent->accept();}
void RehearsalView::mousePressEvent(QMouseEvent* pEvent) {pEvent->accept();}
