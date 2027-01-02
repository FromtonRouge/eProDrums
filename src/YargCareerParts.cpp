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

#include "YargCareerParts.h"

#include "Songs.h"

#include <QtCore/QCoreApplication>
#include <QtGui/QKeyEvent>
#include <QtGui/QMouseEvent>
#include <QtGui/QPainter>
#include <QtWidgets/QVBoxLayout>

#include <algorithm>
#include <cmath>

namespace
{
	const int DOT_SIZE = 7;
	const int DOT_STEP = 10;
	const QColor COLOR_WORK(26, 138, 58);
	const QColor COLOR_AVOID(192, 57, 43);
	const int HANDLE = 6;	// Radius

	QString tr(const char* szText) {return QCoreApplication::translate("YargCareerParts", szText);}

	QColor getLightColor(const QPalette& palette, float alpha)
	{
		QColor color = palette.color(QPalette::WindowText);
		color.setAlphaF(alpha);
		return color;
	}
}

QString YargCareerParts::getTimeText(double seconds)
{
	const int minutes = seconds>0 ? std::max(1, qRound(seconds/60)) : 0;
	return minutes<60 ? tr("%1 min").arg(minutes) : tr("%1 h %2 min").arg(minutes/60).arg(minutes%60, 2, 10, QChar('0'));
}

QString YargCareerParts::getLengthText(double length)
{
	const int seconds = qRound(length);
	return QString("%1:%2").arg(seconds/60).arg(seconds%60, 2, 10, QChar('0'));
}

QString YargCareerParts::getRangeText(double min, double max, const std::function<QString(double)>& getText)
{
	const QString first = getText(min);
	const QString last = getText(max);
	return max<=0 ? QString("-") : first==last ? first : tr("%1 to %2").arg(first, last);
}

QString YargCareerParts::getDrumsText(int drums)
{
	const int count = YargCareer::MAX_DRUMS;
	return QString(std::min(drums, count), QChar(0x25CF))+QString(std::max(0, count-drums), QChar(0x25CB));
}

QLabel* YargCareerParts::createLabel(const QString& text, QWidget* pParent, bool bBold, bool bLight)
{
	QLabel* pLabel = new QLabel(text, pParent);
	pLabel->setTextFormat(Qt::PlainText);
	if (bBold)
	{
		QFont font = pLabel->font();
		font.setBold(true);
		pLabel->setFont(font);
	}
	pLabel->setEnabled(!bLight); // The gray of the theme
	return pLabel;
}

namespace
{
	class Notice : public QLabel
	{
	public:
		using QLabel::QLabel;

	protected:
		void paintEvent(QPaintEvent* pEvent) override
		{
			QPainter painter(this);
			QColor color = COLOR_WORK;
			painter.fillRect(QRect(0, 0, 4, height()), color);
			color.setAlphaF(0.12f);
			painter.fillRect(rect(), color);
			painter.end();
			QLabel::paintEvent(pEvent);
		}
	};
}

QLabel* YargCareerParts::createNotice(const char* szName, QWidget* pParent)
{
	QLabel* pLabel = new Notice(pParent);
	pLabel->setObjectName(szName);
	pLabel->setWordWrap(true);
	pLabel->setContentsMargins(12, 7, 8, 7);
	pLabel->hide();
	return pLabel;
}

void YargCareerParts::drawNumber(QPainter& rPainter, const QRectF& disc, int number, const QFont& font)
{
	QFont bold = font;
	bold.setBold(true);
	rPainter.setPen(Qt::NoPen);
	rPainter.setBrush(number>0 ? COLOR_DONE : QColor(140, 92, 0));
	rPainter.drawEllipse(disc);
	rPainter.setFont(bold);
	rPainter.setPen(Qt::white);
	rPainter.drawText(disc, Qt::AlignCenter, number>0 ? QString::number(number) : QString(QChar(0x2605)));
}

QString YargCareerParts::getSongsText(int count) {return count==1 ? tr("1 song") : tr("%1 songs").arg(count);}

YargCareerParts::ElidedLabel::ElidedLabel(const QString& text, bool bLight, QWidget* pParent):QLabel(text, pParent)
{
	setTextFormat(Qt::PlainText);
	setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Preferred);
	setToolTip(text.toHtmlEscaped());
	setEnabled(!bLight);
}

YargCareerParts::ElidedLabel* YargCareerParts::ElidedLabel::createTitle(const char* szName, QWidget* pParent)
{
	ElidedLabel* pLabel = new ElidedLabel(QString(), false, pParent);
	pLabel->setObjectName(szName);
	pLabel->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Preferred);
	pLabel->setMinimumWidth(60);
	QFont font = pLabel->font();
	font.setBold(true);
	pLabel->setFont(font);
	return pLabel;
}

void YargCareerParts::ElidedLabel::setName(const QString& name)
{
	setText(name);
	setToolTip(name.toHtmlEscaped());
}

void YargCareerParts::ElidedLabel::paintEvent(QPaintEvent*)
{
	QPainter painter(this);
	painter.setPen(palette().color(isEnabled() ? QPalette::Active : QPalette::Disabled, QPalette::WindowText));
	painter.drawText(rect(), Qt::AlignLeft|Qt::AlignVCenter, fontMetrics().elidedText(text(), Qt::ElideRight, width()));
}

YargCareerParts::Dots::Dots(QWidget* pParent):QWidget(pParent) {setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);}

void YargCareerParts::Dots::setDrums(double drums)
{
	_drums = drums;
	setToolTip(drums<0 ? QString() : tr("Difficulty of the drums: %1 of 6").arg(QLocale().toString(drums, 'f', drums==std::floor(drums) ? 0 : 1)));
	update();
}

void YargCareerParts::Dots::setEditable(const std::function<void(int)>& onChanged)
{
	_onChanged = onChanged;
	setFocusPolicy(Qt::StrongFocus);
	setCursor(Qt::PointingHandCursor);
}

void YargCareerParts::Dots::choose(int drums)
{
	drums = std::clamp(drums, 0, int(YargCareer::MAX_DRUMS));
	if (drums!=qRound(_drums))
	{
		setDrums(drums);
		_onChanged(drums);
	}
}

/// The first dot can also be removed: the easiest songs have none
void YargCareerParts::Dots::mousePressEvent(QMouseEvent* pEvent)
{
	if (!_onChanged || pEvent->button()!=Qt::LeftButton)
	{
		pEvent->ignore();
		return;
	}
	const int drums = 1+int(pEvent->position().x())/DOT_STEP;
	choose(drums==1 && qRound(_drums)==1 ? 0 : drums);
}

void YargCareerParts::Dots::keyPressEvent(QKeyEvent* pEvent)
{
	if (_onChanged && (pEvent->key()==Qt::Key_Left || pEvent->key()==Qt::Key_Right))
	{
		choose(qRound(_drums)+(pEvent->key()==Qt::Key_Right ? 1 : -1));
		return;
	}
	QWidget::keyPressEvent(pEvent);
}

QSize YargCareerParts::Dots::sizeHint() const {return QSize(YargCareer::MAX_DRUMS*DOT_STEP, DOT_SIZE+(_onChanged ? 12 : 4));}

void YargCareerParts::Dots::paintEvent(QPaintEvent*)
{
	QPainter painter(this);
	painter.setRenderHint(QPainter::Antialiasing);
	if (hasFocus())
	{
		painter.setPen(palette().color(QPalette::Highlight));
		painter.drawRoundedRect(QRectF(rect()).adjusted(0.5, 0.5, -0.5, -0.5), 3, 3);
	}
	painter.setPen(Qt::NoPen);
	painter.setOpacity(isEnabled() ? 1 : 0.5);
	for (int i=0; i<YargCareer::MAX_DRUMS && _drums>=0; ++i)
	{
		painter.setBrush(i<qRound(_drums) ? COLOR_DRUMS : getLightColor(palette(), 0.2f));
		painter.drawEllipse(QRectF(1+i*DOT_STEP, (height()-DOT_SIZE)/2., DOT_SIZE, DOT_SIZE));
	}
}

YargCareerParts::Bar::Bar(QWidget* pParent):QWidget(pParent) {setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);}

void YargCareerParts::Bar::setValue(double value)
{
	_value = std::clamp(value, 0., 1.);
	update();
}

void YargCareerParts::Bar::paintEvent(QPaintEvent*)
{
	QPainter painter(this);
	painter.setRenderHint(QPainter::Antialiasing);
	painter.setPen(Qt::NoPen);
	painter.setBrush(getLightColor(palette(), 0.15f));
	painter.drawRoundedRect(QRectF(rect()), height()/2., height()/2.);
	if (_value>0)
	{
		painter.setBrush(COLOR_DONE);
		painter.drawRoundedRect(QRectF(0, 0, std::max<double>(height(), _value*width()), height()), height()/2., height()/2.);
	}
}

YargCareerParts::Tile::Tile(const QString& title, const QString& value, QWidget* pParent):QWidget(pParent)
{
	QVBoxLayout* pLayout = new QVBoxLayout(this);
	pLayout->setContentsMargins(8, 5, 8, 5);
	pLayout->setSpacing(1);
	pLayout->addWidget(createLabel(title, this, false, true));
	QLabel* pValue = createLabel(value, this, true);
	pValue->setObjectName("labelTileValue");
	QFont font = pValue->font();
	font.setPointSizeF(font.pointSizeF()*1.2);
	pValue->setFont(font);
	pLayout->addWidget(pValue);
	setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
}

void YargCareerParts::Tile::paintEvent(QPaintEvent*)
{
	QPainter painter(this);
	painter.setRenderHint(QPainter::Antialiasing);
	painter.setPen(Qt::NoPen);
	painter.setBrush(getLightColor(palette(), 0.05f));
	painter.drawRoundedRect(QRectF(rect()), 4, 4);
}

YargCareerParts::SongLink::SongLink(Songs* pSongs, const YargCareer::Song& song, bool bArtist, QWidget* pParent):QLabel(pParent), _song(song), _bArtist(bArtist)
{
	setObjectName("labelCareerSong");
	setTextFormat(Qt::RichText);
	setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
	setToolTip(song.getName().toHtmlEscaped());
	Songs::connectLinks(this, [pSongs](const QString& songId) {emit pSongs->signalSongClicked(songId);});
	updateText();
}

void YargCareerParts::SongLink::resizeEvent(QResizeEvent* pEvent)
{
	QLabel::resizeEvent(pEvent);
	updateText();
}

void YargCareerParts::SongLink::updateText()
{
	const auto elide = [this](const QString& text) {return fontMetrics().elidedText(text, Qt::ElideRight, std::max(20, width()-4));};
	const QString title = elide(_song.title);
	setText(Songs::toLink(_song.songId, title, title)+(_bArtist ? "<br>"+elide(_song.artist).toHtmlEscaped() : QString()));
}

YargCareerParts::Cover::Cover(Songs* pSongs, const QString& songId, QWidget* pParent):QWidget(pParent), _pSongs(pSongs), _songId(songId)
{
	const int size = 2*fontMetrics().height()+2;
	setFixedSize(size, size);
	connect(&_pSongs->getCovers(), &SongCovers::signalLoaded, this, [this]() {update();});
}

void YargCareerParts::Cover::paintEvent(QPaintEvent*)
{
	QPainter painter(this);
	_pSongs->getCovers().draw(painter, rect(), _pSongs->getHistory().findPath(_songId), palette().color(QPalette::WindowText));
}

YargCareerParts::WishControl::WishControl(QWidget* pParent):ChoiceControl({tr("Any"), tr("Work on"), tr("Avoid")}, {QColor(), COLOR_WORK, COLOR_AVOID}, pParent) {}

YargCareerParts::ChoiceControl::ChoiceControl(const QStringList& texts, const QList<QColor>& colors, QWidget* pParent):QWidget(pParent), _texts(texts), _colors(colors)
{
	setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
	setFocusPolicy(Qt::StrongFocus);
}

QSize YargCareerParts::ChoiceControl::sizeHint() const
{
	int width = 0;
	for (const QString& text : _texts) {width = std::max(width, fontMetrics().horizontalAdvance(text));}
	return QSize((width+14)*int(_texts.size()), fontMetrics().height()+6);
}

void YargCareerParts::ChoiceControl::setChoice(int choice)
{
	_choice = choice;
	setAccessibleName(_texts.value(choice));
	update();
}

void YargCareerParts::ChoiceControl::choose(int choice)
{
	if (choice!=_choice && choice>=0 && choice<_texts.size())
	{
		setChoice(choice);
		if (onChanged) {onChanged();}
	}
}

void YargCareerParts::ChoiceControl::mousePressEvent(QMouseEvent* pEvent)
{
	if (pEvent->button()==Qt::LeftButton) {choose(int(pEvent->position().x()*double(_texts.size())/std::max(1, width())));}
}

void YargCareerParts::ChoiceControl::keyPressEvent(QKeyEvent* pEvent)
{
	if (pEvent->key()==Qt::Key_Left || pEvent->key()==Qt::Key_Right)
	{
		choose(_choice+(pEvent->key()==Qt::Key_Right ? 1 : -1));
		return;
	}
	QWidget::keyPressEvent(pEvent);
}

void YargCareerParts::ChoiceControl::paintEvent(QPaintEvent*)
{
	QPainter painter(this);
	painter.setRenderHint(QPainter::Antialiasing);
	painter.setOpacity(isEnabled() ? 1 : 0.45);
	const QRectF frame = QRectF(rect()).adjusted(0.5, 0.5, -0.5, -0.5);
	const double width = frame.width()/double(_texts.size());
	for (int i=0; i<_texts.size(); ++i)
	{
		const QRectF area(frame.left()+i*width, frame.top(), width, frame.height());
		const QColor color = _colors.value(i);
		if (i==_choice)
		{
			painter.setPen(Qt::NoPen);
			painter.setBrush(color.isValid() ? color : getLightColor(palette(), 0.13f));
			painter.drawRoundedRect(area, 3, 3);
		}
		painter.setPen(i==_choice && color.isValid() ? QColor(Qt::white) : palette().color(QPalette::WindowText));
		painter.drawText(area, Qt::AlignCenter, _texts[i]);
	}
	painter.setBrush(Qt::NoBrush);
	painter.setPen(hasFocus() ? palette().color(QPalette::Highlight) : getLightColor(palette(), 0.25f));
	painter.drawRoundedRect(frame, 3, 3);
}

YargCareerParts::Tag::Tag(const QString& text, bool bGood, QWidget* pParent):QLabel(text, pParent), _text(text), _bGood(bGood)
{
	setTextFormat(Qt::PlainText);
	setContentsMargins(7, 1, 7, 2);
	setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Fixed);
	setToolTip(text.toHtmlEscaped());
}

void YargCareerParts::Tag::paintEvent(QPaintEvent*)
{
	const int MARGIN = 7;
	const bool bDark = palette().color(QPalette::Window).lightness()<128;
	const QString text = fontMetrics().elidedText(_text, Qt::ElideRight, width()-2*MARGIN);
	QPainter painter(this);
	painter.setRenderHint(QPainter::Antialiasing);
	painter.setPen(Qt::NoPen);
	painter.setBrush(_bGood ? QColor(40, 170, 90, bDark ? 55 : 45) : QColor(232, 136, 28, bDark ? 70 : 60));
	painter.drawRoundedRect(QRectF(0, 0, fontMetrics().horizontalAdvance(text)+2*MARGIN, height()), 3, 3);
	painter.setPen(_bGood ? QColor(bDark ? "#7fdc9b" : "#14602e") : QColor(bDark ? "#ffb45e" : "#804300"));
	painter.drawText(QRect(MARGIN, 0, width()-MARGIN, height()), Qt::AlignLeft|Qt::AlignVCenter, text);
}

YargCareerParts::RangeControl::RangeControl(int min, int max, int step, QWidget* pParent):QWidget(pParent),
	_min(min), _max(max), _step(step)
{
	_values[0] = min;
	_values[1] = max;
	setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
	setFocusPolicy(Qt::StrongFocus);
}

void YargCareerParts::RangeControl::setRange(int min, int max)
{
	_values[0] = min<=0 ? _min : std::clamp(min, _min, _max);
	_values[1] = max<=0 ? _max : std::clamp(max, _values[0], _max);
	update();
}

double YargCareerParts::RangeControl::toX(int value) const {return HANDLE+1+double(value-_min)/(_max-_min)*(width()-2*HANDLE-2);}

/// One limit does not go beyond the other one
void YargCareerParts::RangeControl::move(int value)
{
	value = _current==0 ? std::clamp(value, _min, _values[1]) : std::clamp(value, _values[0], _max);
	if (value!=_values[_current])
	{
		_values[_current] = value;
		update();
		if (onChanged) {onChanged();}
	}
}

void YargCareerParts::RangeControl::mousePressEvent(QMouseEvent* pEvent)
{
	if (pEvent->button()==Qt::LeftButton)
	{
		const double x = pEvent->position().x();
		const double first = std::abs(x-toX(_values[0]));
		const double second = std::abs(x-toX(_values[1]));
		_current = first<second || (first==second && x<toX(_values[0])) ? 0 : 1;
		mouseMoveEvent(pEvent);
	}
}

void YargCareerParts::RangeControl::mouseMoveEvent(QMouseEvent* pEvent)
{
	if (pEvent->buttons()&Qt::LeftButton)
	{
		const double value = (pEvent->position().x()-HANDLE-1)/std::max(1, width()-2*HANDLE-2)*(_max-_min);
		move(_min+qRound(value/_step)*_step);
	}
}

/// Tab and Space choose the limit, the arrows move it
void YargCareerParts::RangeControl::keyPressEvent(QKeyEvent* pEvent)
{
	switch (pEvent->key())
	{
		case Qt::Key_Left: move(_values[_current]-_step); break;
		case Qt::Key_Right: move(_values[_current]+_step); break;
		case Qt::Key_Space: _current = 1-_current; update(); break;
		default: QWidget::keyPressEvent(pEvent);
	}
}

void YargCareerParts::RangeControl::paintEvent(QPaintEvent*)
{
	QPainter painter(this);
	painter.setRenderHint(QPainter::Antialiasing);
	const double y = height()/2.;
	const double left = toX(_values[0]);
	const double right = toX(_values[1]);
	painter.setPen(QPen(getLightColor(palette(), 0.2f), 3, Qt::SolidLine, Qt::RoundCap));
	painter.drawLine(QPointF(toX(_min), y), QPointF(toX(_max), y));
	painter.setPen(QPen(palette().color(QPalette::Highlight), 3, Qt::SolidLine, Qt::RoundCap));
	painter.drawLine(QPointF(left, y), QPointF(right, y));
	for (int i=0; i<2; ++i)
	{
		painter.setPen(QPen(hasFocus() && i==_current ? palette().color(QPalette::WindowText) : palette().color(QPalette::Base), 1.5));
		painter.setBrush(palette().color(QPalette::Highlight));
		painter.drawEllipse(QPointF(i==0 ? left : right, y), HANDLE, HANDLE);
	}
}

YargCareerParts::CountsView::CountsView(QWidget* pParent):QWidget(pParent) {setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Fixed);}

QSize YargCareerParts::CountsView::sizeHint() const {return QSize(230, fontMetrics().height()+28);}

void YargCareerParts::CountsView::setCounts(const std::vector<int>& counts)
{
	_counts = counts;
	QStringList lines;
	for (size_t i=0; i<counts.size(); ++i) {lines << QString("%1  %2").arg(getDrumsText(int(i)), tr("%1 songs").arg(counts[i]));}
	setToolTip(lines.join("<br>"));
	update();
}

void YargCareerParts::CountsView::paintEvent(QPaintEvent*)
{
	if (_counts.empty())
	{
		return;
	}
	QPainter painter(this);
	QFont small = font();
	small.setPointSizeF(small.pointSizeF()*0.85);
	painter.setFont(small);
	const double step = double(width())/double(_counts.size());
	const int highest = std::max(1, *std::max_element(_counts.begin(), _counts.end()));
	const double textHeight = QFontMetrics(small).height();
	for (size_t i=0; i<_counts.size(); ++i)
	{
		const double size = _counts[i]>0 ? std::max(2., (height()-textHeight)*_counts[i]/highest) : 0;
		const QRectF bar(double(i)*step+step*0.15, height()-size, step*0.7, size);
		painter.fillRect(bar, COLOR_DRUMS);
		painter.setPen(palette().color(QPalette::WindowText));
		painter.drawText(QRectF(double(i)*step, bar.top()-textHeight, step, textHeight), Qt::AlignCenter, QString::number(_counts[i]));
	}
}
