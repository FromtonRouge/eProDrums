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

#include "GuideBubble.h"
#include "GuideMarker.h"
#include "GuideTarget.h"
#include "Icons.h"

#include <QtCore/QPropertyAnimation>
#include <QtCore/QRegularExpression>
#include <QtGui/QPainter>
#include <QtGui/QPainterPath>
#include <QtGui/QScreen>
#include <QtGui/QTextDocument>
#include <QtGui/QWindow>
#include <QtWidgets/QApplication>
#include <QtWidgets/QHBoxLayout>
#include <QtWidgets/QLabel>
#include <QtWidgets/QLineEdit>
#include <QtWidgets/QMenu>
#include <QtWidgets/QPushButton>
#include <QtWidgets/QToolButton>
#include <QtWidgets/QVBoxLayout>

namespace
{
	const int MARGIN = 16;			// Around the box: room of the arrow and of the shadow
	const int PADDING = 14;
	const int GAP = 11;				// Between the target and the box: length of the arrow
	const int ARROW = 10;			// Half of its width
	const int CORNER = 9;
	const int TEXT_WIDTH = 330;
	const int MIN_TEXT_WIDTH = 200;
	const int MAX_ROW = 4;			// Answers side by side
	const int ROW_WIDTH = 420;		// When they are not wider than this
	const int SCREEN_MARGIN = 6;
	const int FADE_TIME = 160;		// ms
	const int ICON_SIZE = 20;
	QRect testScreen;

	const std::vector<std::pair<QString, Icons::Type>> ICONS =
	{
		{"help", Icons::HELP}, {"settings", Icons::SETTINGS}, {"play", Icons::PLAY}, {"stop", Icons::STOP}, {"metronome", Icons::METRONOME}, {"trigger", Icons::TRIGGER}, {"drum", Icons::DRUM},
		{"graph", Icons::GRAPH}, {"slots", Icons::SLOTS}, {"game", Icons::GAME}, {"edit", Icons::EDIT}, {"assistant", Icons::ASSISTANT}, {"score", Icons::SCORE_PDF}, {"pad_settings", Icons::PAD_SETTINGS},
		{"timing", Icons::TIMING}, {"song", Icons::SONG}, {"analysis", Icons::ANALYSIS}, {"progress", Icons::PROGRESS}, {"export", Icons::EXPORT}, {"open", Icons::OPEN}, {"save", Icons::SAVE},
		{"hi_hat", Icons::HI_HAT}, {"crashes", Icons::CRASHES}, {"foot_splash", Icons::FOOT_SPLASH}, {"flams", Icons::FLAMS}, {"mixer", Icons::MIXER}, {"sound", Icons::SOUND}, {"players", Icons::PLAYERS},
		{"trophy", Icons::TROPHY}, {"session", Icons::SESSION_REPLAY}, {"undo", Icons::UNDO}, {"theme", Icons::THEME}, {"pack", Icons::PACK}, {"copy", Icons::COPY}, {"guide", Icons::GUIDE}, {"layout", Icons::LAYOUT}
	};

	/// Sign of a style: "i", check mark, "!" in a triangle or cross
	QPixmap drawStyleIcon(const QString& style, const QColor& color, double ratio)
	{
		QPixmap pixmap(QSize(ICON_SIZE, ICON_SIZE)*ratio);
		pixmap.setDevicePixelRatio(ratio);
		pixmap.fill(Qt::transparent);
		QPainter painter(&pixmap);
		painter.setRenderHint(QPainter::Antialiasing);
		painter.setPen(Qt::NoPen);
		painter.setBrush(color);
		const QColor sign = color.lightness()>140 ? QColor(20, 20, 20) : QColor(255, 255, 255);
		if (style=="warning")
		{
			QPainterPath triangle;
			triangle.moveTo(10, 1.5);
			triangle.lineTo(19, 17.5);
			triangle.lineTo(1, 17.5);
			triangle.closeSubpath();
			painter.setPen(QPen(color, 2, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
			painter.drawPath(triangle);
		}
		else
		{
			painter.drawEllipse(QRectF(1, 1, 18, 18));
		}
		painter.setBrush(Qt::NoBrush);
		painter.setPen(QPen(sign, 2, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
		if (style=="success")
		{
			painter.drawPolyline(QPolygonF({QPointF(5.5, 10.5), QPointF(8.8, 13.6), QPointF(14.5, 6.8)}));
		}
		else if (style=="error")
		{
			painter.drawLine(QPointF(6.5, 6.5), QPointF(13.5, 13.5));
			painter.drawLine(QPointF(13.5, 6.5), QPointF(6.5, 13.5));
		}
		else
		{
			const double shift = style=="warning" ? 1.5 : 0;
			const bool bInfo = style!="warning"; // The dot is above the line of the "i", under the one of the "!"
			painter.drawLine(QPointF(10, (bInfo ? 9.5 : 6)+shift), QPointF(10, (bInfo ? 14 : 10.5)+shift));
			painter.drawPoint(QPointF(10, (bInfo ? 6 : 14)+shift));
		}
		return pixmap;
	}
}

void GuideBubble::setScreen(const QRect& screen)
{
	testScreen = screen;
}

const QStringList GuideBubble::STYLES({"info", "success", "warning", "error"});

QStringList GuideBubble::getIconNames()
{
	QStringList names;
	for (const auto& icon : ICONS)
	{
		names << icon.first;
	}
	return names;
}

QIcon GuideBubble::getIcon(const QString& name)
{
	const auto icon = std::find_if(ICONS.begin(), ICONS.end(), [&name](const std::pair<QString, Icons::Type>& one) {return one.first==name;});
	return icon==ICONS.end() ? QIcon() : Icons::get(icon->second);
}

QString GuideBubble::toHtml(const QString& text)
{
	static const QRegularExpression bold("\\*\\*([^*\n]+)\\*\\*");
	static const QRegularExpression italic("\\*([^*\n]+)\\*");
	static const QRegularExpression code("`([^`\n]+)`");
	QString html;
	bool bList = false;
	for (const QString& line : text.split('\n'))
	{
		// Everything is escaped first: only the marks below become html
		QString content = line.trimmed().toHtmlEscaped();
		const bool bItem = content.startsWith("- ");
		content = bItem ? content.mid(2) : content;
		content.replace(bold, "<b>\\1</b>");
		content.replace(italic, "<i>\\1</i>");
		content.replace(code, "<b>\\1</b>");
		if (bItem!=bList)
		{
			html += bItem ? "<ul style=\"margin-top:4px; margin-bottom:4px; margin-left:14px; -qt-list-indent:0;\">" : "</ul>";
			bList = bItem;
		}
		else if (!bItem && !html.isEmpty() && !html.endsWith("</ul>"))
		{
			html += "<br>";
		}
		html += bItem ? "<li>"+content+"</li>" : content;
	}
	return html+(bList ? "</ul>" : "");
}

GuideBubble::GuideBubble():
	QWidget(nullptr, Qt::Tool|Qt::FramelessWindowHint|Qt::WindowDoesNotAcceptFocus|Qt::NoDropShadowWindowHint),
	_side(CORNER),
	_pHost(nullptr),
	_pIcon(new QLabel(this)),
	_pTitle(new QLabel(this)),
	_pText(new QLabel(this)),
	_pCounter(new QLabel(this)),
	_pClose(new QToolButton(this)),
	_pBack(new QPushButton(tr("Back"), this)),
	_pNext(new QPushButton(this)),
	_pAnswers(new QWidget(this)),
	_pAnswersLayout(new QBoxLayout(QBoxLayout::LeftToRight, _pAnswers)),
	_pInput(new QWidget(this)),
	_pEdit(new QLineEdit(_pInput)),
	_pFade(new QPropertyAnimation(this, "windowOpacity", this))
{
	setProperty(GuideTarget::OWN_PROPERTY, true);
	setObjectName("guideBubble");
	setAttribute(Qt::WA_TranslucentBackground);
	setAttribute(Qt::WA_ShowWithoutActivating);
	setFocusPolicy(Qt::NoFocus);

	QFont bold = font();
	bold.setBold(true);
	bold.setPointSizeF(bold.pointSizeF()+1);
	_pTitle->setFont(bold);
	_pTitle->setObjectName("labelGuideTitle");
	_pTitle->setTextFormat(Qt::PlainText); // The text of an assistant is never read as html
	_pText->setObjectName("labelGuideText");
	_pText->setTextFormat(Qt::RichText); // Only what toHtml() writes
	_pIcon->setObjectName("labelGuideIcon");
	_pIcon->setFixedSize(ICON_SIZE, ICON_SIZE);
	_pText->setWordWrap(true);
	_pText->setAlignment(Qt::AlignLeft|Qt::AlignTop);
	_pCounter->setObjectName("labelGuideCounter");
	_pCounter->setEnabled(false); // Lighter
	_pClose->setObjectName("buttonGuideClose");
	_pClose->setText(QString(QChar(0xD7)));
	_pClose->setAutoRaise(true);
	_pClose->setToolTip(tr("Close the guide (Esc)"));
	_pBack->setObjectName("buttonGuideBack");
	_pNext->setObjectName("buttonGuideNext");
	_pEdit->setObjectName("editGuideAnswer");
	for (QAbstractButton* pButton : {static_cast<QAbstractButton*>(_pClose), static_cast<QAbstractButton*>(_pBack), static_cast<QAbstractButton*>(_pNext)})
	{
		pButton->setFocusPolicy(Qt::NoFocus);
	}
	_pBack->setAutoDefault(false);
	_pNext->setAutoDefault(false);
	_pNext->setDefault(true); // The button to click on

	QHBoxLayout* pTop = new QHBoxLayout;
	pTop->addWidget(_pIcon, 0, Qt::AlignTop);
	pTop->addWidget(_pTitle, 1);
	pTop->addWidget(_pClose, 0, Qt::AlignTop);
	_pAnswersLayout->setContentsMargins(0, 0, 0, 0);
	QHBoxLayout* pInputLayout = new QHBoxLayout(_pInput);
	pInputLayout->setContentsMargins(0, 0, 0, 0);
	QPushButton* pSend = new QPushButton(tr("Send"), _pInput);
	pSend->setObjectName("buttonGuideSend");
	pSend->setAutoDefault(false);
	pInputLayout->addWidget(_pEdit, 1);
	pInputLayout->addWidget(pSend);
	QHBoxLayout* pBottom = new QHBoxLayout;
	pBottom->addWidget(_pCounter);
	pBottom->addStretch(1);
	pBottom->addWidget(_pBack);
	pBottom->addWidget(_pNext);
	QVBoxLayout* pLayout = new QVBoxLayout(this);
	pLayout->setContentsMargins(MARGIN+PADDING, MARGIN+PADDING-4, MARGIN+PADDING-4, MARGIN+PADDING-4);
	pLayout->setSpacing(8);
	pLayout->addLayout(pTop);
	pLayout->addWidget(_pText);
	pLayout->addWidget(_pAnswers);
	pLayout->addWidget(_pInput);
	pLayout->addLayout(pBottom);
	pLayout->setSizeConstraint(QLayout::SetFixedSize);

	connect(_pClose, &QToolButton::clicked, this, &GuideBubble::signalClosed);
	connect(_pBack, &QPushButton::clicked, this, &GuideBubble::signalBack);
	connect(_pNext, &QPushButton::clicked, this, &GuideBubble::signalNext);
	connect(pSend, &QPushButton::clicked, this, &GuideBubble::sendText);
	connect(_pEdit, &QLineEdit::returnPressed, this, &GuideBubble::sendText);
	_pFade->setDuration(FADE_TIME);
	_pFade->setEndValue(1.);
}

GuideBubble::~GuideBubble()
{
}

GuideBubble::Side GuideBubble::toSide(const QString& name)
{
	return name=="below" ? BELOW : name=="above" ? ABOVE : name=="right" ? RIGHT : name=="left" ? LEFT : name=="corner" ? CORNER : AUTO;
}

void GuideBubble::sendText()
{
	const QString text = _pEdit->text().trimmed();
	if (!text.isEmpty())
	{
		_pEdit->clear();
		emit signalAnswered(QString(), text);
	}
}

void GuideBubble::setContent(const Content& content)
{
	_content = content;
	_pTitle->setText(content.title);
	_pTitle->setVisible(!content.title.isEmpty());
	_pText->setText(toHtml(content.text));
	// The width of a short text, or several lines of the widest bubble
	QTextDocument document;
	document.setDefaultFont(_pText->font());
	document.setDocumentMargin(0);
	document.setHtml(toHtml(content.text));
	const int width = qBound(MIN_TEXT_WIDTH, int(document.idealWidth())+2, TEXT_WIDTH);
	document.setTextWidth(width);
	_pText->setFixedSize(width, int(document.size().height())+2);
	_pText->setVisible(!content.text.isEmpty());
	const QIcon icon = getIcon(content.icon);
	if (!icon.isNull())
	{
		_pIcon->setPixmap(icon.pixmap(QSize(ICON_SIZE, ICON_SIZE), devicePixelRatioF()));
	}
	else if (!content.style.isEmpty())
	{
		_pIcon->setPixmap(drawStyleIcon(content.style, GuideMarker::getStyleColor(content.style, false), devicePixelRatioF()));
	}
	_pIcon->setVisible(!icon.isNull() || !content.style.isEmpty());
	_pCounter->setText(content.counter);
	_pCounter->setVisible(!content.counter.isEmpty());
	_pBack->setVisible(content.bBack);
	_pNext->setText(content.next);
	_pNext->setVisible(!content.next.isEmpty());
	while (QLayoutItem* pItem = _pAnswersLayout->takeAt(0))
	{
		delete pItem->widget();
		delete pItem;
	}
	for (const QString& answer : content.answers)
	{
		QPushButton* pButton = new QPushButton(answer, _pAnswers);
		pButton->setObjectName("buttonGuideAnswer");
		pButton->setAutoDefault(false);
		pButton->setFocusPolicy(Qt::NoFocus);
		_pAnswersLayout->addWidget(pButton);
		connect(pButton, &QPushButton::clicked, this, [this, answer]() {emit signalAnswered(answer, QString());});
	}
	// Side by side when they fit in the width of the text, or else one under the other, as a list of choices
	int answersWidth = _pAnswersLayout->spacing()*int(content.answers.size()-1);
	for (const QPushButton* pButton : _pAnswers->findChildren<QPushButton*>())
	{
		answersWidth += pButton->sizeHint().width();
	}
	const bool bRow = !content.bList && answersWidth<=ROW_WIDTH && content.answers.size()<=MAX_ROW;
	_pAnswersLayout->setDirection(bRow ? QBoxLayout::LeftToRight : QBoxLayout::TopToBottom);
	_pAnswersLayout->setSpacing(bRow ? 6 : 4);
	if (bRow)
	{
		_pAnswersLayout->addStretch(1);
	}
	_pAnswers->setVisible(!content.answers.isEmpty());
	_pInput->setVisible(content.bInput);
	_pEdit->clear();

	// A field needs the keyboard: only then the bubble can take it from the window
	const bool bFocus = !windowFlags().testFlag(Qt::WindowDoesNotAcceptFocus);
	if (bFocus!=content.bInput)
	{
		const bool bVisible = isVisible();
		setWindowFlag(Qt::WindowDoesNotAcceptFocus, !content.bInput);
		setVisible(bVisible);
	}
	layout()->activate();
	adjustSize();
	update();
	fadeIn();
}

void GuideBubble::fadeIn()
{
	_pFade->stop();
	_pFade->setStartValue(0.);
	setWindowOpacity(isVisible() ? 0.25 : 0.);
	_pFade->setStartValue(windowOpacity());
	_pFade->start();
}

QRect GuideBubble::getBox() const
{
	return QRect(mapToGlobal(QPoint(MARGIN, MARGIN)), size()-QSize(2*MARGIN, 2*MARGIN));
}

void GuideBubble::place(QWidget* pHost, const QRectF& target, Side preferred)
{
	if (!pHost)
	{
		hide();
		return;
	}
	layout()->activate();
	const QSize box = sizeHint()-QSize(2*MARGIN, 2*MARGIN);
	const QScreen* pScreen = pHost->screen();
	const QRect screen = (!testScreen.isNull() ? testScreen : pScreen ? pScreen->availableGeometry() : QRect(0, 0, 1920, 1080)).adjusted(SCREEN_MARGIN, SCREEN_MARGIN, -SCREEN_MARGIN, -SCREEN_MARGIN);
	const QRect window(pHost->mapToGlobal(QPoint(0, 0)), pHost->size());
	const QRect rect = target.toAlignedRect();
	const auto clamp = [](int value, int minimum, int maximum) {return maximum<minimum ? minimum : qBound(minimum, value, maximum);};

	Side side = CORNER;
	QPoint corner(window.right()-box.width()-MARGIN, window.bottom()-box.height()-MARGIN);
	QPoint tip;
	if (target.isNull() && pHost->isModal())
	{
		// A window that the user must answer has its buttons in this corner: the bubble is beside it, or at its top when the screen has no room
		const QRect frame = pHost->frameGeometry().united(window);
		const int x = clamp(window.right()-box.width(), screen.left(), screen.right()-box.width());
		const int y = clamp(window.bottom()-box.height(), screen.top(), screen.bottom()-box.height());
		corner = QPoint(screen.right()-box.width(), window.top()+MARGIN);
		for (const QPoint& position : {QPoint(frame.right()+GAP, y), QPoint(frame.left()-GAP-box.width(), y), QPoint(x, frame.bottom()+GAP), QPoint(x, frame.top()-GAP-box.height())})
		{
			if (screen.contains(QRect(position, box)))
			{
				corner = position;
				break;
			}
		}
	}
	if (!target.isNull() && preferred!=CORNER)
	{
		const int x = clamp(rect.center().x()-box.width()/2, screen.left(), screen.right()-box.width());
		const int y = clamp(rect.center().y()-box.height()/2, screen.top(), screen.bottom()-box.height());
		QList<Side> sides({BELOW, ABOVE, RIGHT, LEFT});
		if (preferred!=AUTO)
		{
			// Then the other side of the target
			sides.prepend(preferred==RIGHT ? LEFT : preferred==LEFT ? RIGHT : preferred==BELOW ? ABOVE : BELOW);
			sides.prepend(preferred);
		}
		// A wide target as a panel has the bubble beside it
		else if (rect.height()>rect.width() && rect.height()>200)
		{
			sides = {LEFT, RIGHT, BELOW, ABOVE};
		}
		for (Side candidate : sides)
		{
			const QPoint position = candidate==BELOW ? QPoint(x, rect.bottom()+GAP) : candidate==ABOVE ? QPoint(x, rect.top()-GAP-box.height())
				: candidate==RIGHT ? QPoint(rect.right()+GAP, y) : QPoint(rect.left()-GAP-box.width(), y);
			if (screen.contains(QRect(position, box)))
			{
				side = candidate;
				corner = position;
				break;
			}
		}
		if (side==CORNER)
		{
			// Too big for a bubble beside it: inside, in its corner
			corner = QPoint(rect.right()-box.width()-MARGIN, rect.bottom()-box.height()-MARGIN);
		}
		const QRect placed(corner, box);
		const int along = side==BELOW || side==ABOVE ? clamp(rect.center().x(), placed.left()+CORNER+ARROW, placed.right()-CORNER-ARROW) : clamp(rect.center().y(), placed.top()+CORNER+ARROW, placed.bottom()-CORNER-ARROW);
		tip = side==BELOW ? QPoint(along, rect.bottom()+2) : side==ABOVE ? QPoint(along, rect.top()-2) : side==RIGHT ? QPoint(rect.right()+2, along) : QPoint(rect.left()-2, along);
	}
	corner.setX(clamp(corner.x(), screen.left(), screen.right()-box.width()));
	corner.setY(clamp(corner.y(), screen.top(), screen.bottom()-box.height()));

	const QPoint position = corner-QPoint(MARGIN, MARGIN);
	const QPoint localTip = tip-position;
	if (side!=_side || localTip!=_tip)
	{
		_side = side;
		_tip = localTip;
		update();
	}
	if (pHost!=_pHost || !isVisible())
	{
		// The bubble belongs to the window of its target: it stays over it, and it can be used over a window that the user must answer
		_pHost = pHost;
		hide();
		// A menu is over all the windows: its bubble too, or the menu would hide it
		setWindowFlag(Qt::WindowStaysOnTopHint, qobject_cast<QMenu*>(pHost)!=nullptr);
		winId();
		pHost->winId();
		windowHandle()->setTransientParent(pHost->windowHandle());
		move(position);
		show();
		fadeIn();
	}
	else if (pos()!=position)
	{
		move(position);
	}
	raise();
}

void GuideBubble::paintEvent(QPaintEvent*)
{
	QPainter painter(this);
	painter.setRenderHint(QPainter::Antialiasing);
	const QRectF box = QRectF(rect()).adjusted(MARGIN, MARGIN, -MARGIN, -MARGIN);

	// Shadow
	painter.setPen(Qt::NoPen);
	for (int i=6; i>=1; --i)
	{
		painter.setBrush(QColor(0, 0, 0, 9));
		painter.drawRoundedRect(box.adjusted(-i, -i+3, i, i+3), CORNER+i, CORNER+i);
	}

	QPainterPath path;
	path.addRoundedRect(box, CORNER, CORNER);
	if (_side!=CORNER)
	{
		const QPointF tip = _tip;
		QPolygonF arrow;
		if (_side==BELOW || _side==ABOVE)
		{
			const double edge = _side==BELOW ? box.top()+1 : box.bottom()-1;
			arrow << QPointF(tip.x()-ARROW, edge) << tip << QPointF(tip.x()+ARROW, edge);
		}
		else
		{
			const double edge = _side==RIGHT ? box.left()+1 : box.right()-1;
			arrow << QPointF(edge, tip.y()-ARROW) << tip << QPointF(edge, tip.y()+ARROW);
		}
		QPainterPath arrowPath;
		arrowPath.addPolygon(arrow);
		arrowPath.closeSubpath();
		path = path.united(arrowPath);
	}
	const QPalette palette = QApplication::palette();
	painter.setBrush(palette.color(QPalette::Window));
	painter.setPen(QPen(GuideMarker::getStyleColor(_content.style, false), 2));
	painter.drawPath(path);
}
