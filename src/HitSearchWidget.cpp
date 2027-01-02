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
#include "HitSearchWidget.h"
#include "HitText.h"
#include "Icons.h"
#include "MidiMessage.h"
#include "WrapLayout.h"
#include "Theme.h"

#include <QtCore/QAbstractListModel>
#include <QtCore/QTimer>
#include <QtGui/QMouseEvent>
#include <QtGui/QPainter>
#include <QtWidgets/QApplication>
#include <QtWidgets/QComboBox>
#include <QtWidgets/QFormLayout>
#include <QtWidgets/QHBoxLayout>
#include <QtWidgets/QLabel>
#include <QtWidgets/QListView>
#include <QtWidgets/QPushButton>
#include <QtWidgets/QSpinBox>
#include <QtWidgets/QStyledItemDelegate>
#include <QtWidgets/QToolButton>

#include <algorithm>

namespace
{
	const int SEARCH_DELAY(250);	// ms after the last key
	const int MAX_TIME(60000);		// ms
	const int MAX_ROWS(6);			// Displayed without the scroll bar
	const int DRAWING_WIDTH(84);
	const int MIN_DRAWING_TIME(60);	// ms, duration of the width of a drawing
	const int BAR_WIDTH(3);
	const int MARGIN(8);
	const int HIHAT_SPACING(4);		// Above the searches of the hi-hat: they are another group

	QComboBox* createCombo(const char* szName, QWidget* pParent)
	{
		QComboBox* pCombo = new QComboBox(pParent);
		pCombo->setObjectName(szName);
		pCombo->setFocusPolicy(Qt::StrongFocus); // The wheel changes it only after a click
		pCombo->setSizeAdjustPolicy(QComboBox::AdjustToMinimumContentsLengthWithIcon);
		pCombo->setMinimumContentsLength(10);
		return pCombo;
	}

	QSpinBox* createSpinBox(const char* szName, int minimum, int maximum, const QString& suffix, QWidget* pParent)
	{
		QSpinBox* pSpinBox = new QSpinBox(pParent);
		pSpinBox->setObjectName(szName);
		pSpinBox->setRange(minimum, maximum);
		pSpinBox->setSuffix(suffix);
		pSpinBox->setFocusPolicy(Qt::StrongFocus);
		return pSpinBox;
	}

	/// @return A widget with these ones beside each other
	QWidget* createRow(const std::vector<QWidget*>& widgets, QWidget* pParent)
	{
		QWidget* pRow = new QWidget(pParent);
		QHBoxLayout* pLayout = new QHBoxLayout(pRow);
		pLayout->setContentsMargins(0, 0, 0, 0);
		for (QWidget* pWidget : widgets)
		{
			pLayout->addWidget(pWidget);
		}
		pLayout->addStretch();
		return pRow;
	}

	void setData(QComboBox* pCombo, const QVariant& data)
	{
		pCombo->setCurrentIndex(std::max(0, pCombo->findData(data)));
	}
}

HitSearchForm::HitSearchForm(QWidget* pParent): BorderFrame(pParent)
{
	static const char* const TIPS[] =
	{
		QT_TR_NOOP("Hits of the same trigger, each one just after the previous one: double hits, flams, rolls"),
		QT_TR_NOOP("Ghost notes, or hits that the pad sends alone"),
		QT_TR_NOOP("Hits at the maximum: the drum module can have too much gain"),
		QT_TR_NOOP("Hits that the game did not receive, and why: to check that they were false hits"),
		QT_TR_NOOP("Two triggers nearly at the same time: a vibration which goes from one pad to the other, or two hands which are not together"),
		QT_TR_NOOP("A hit without any other one around it: a foot which rests on a pedal, a cable which moves"),
		QT_TR_NOOP("Far from the nearest note of the beats of the song or of the metronome"),
		QT_TR_NOOP("Missed notes and extra hits of the songs played in YARG. Their replays are needed"),
		QT_TR_NOOP("The open hits, the closed ones, one alone among the others, or the ones whose pedal was near the limit"),
		QT_TR_NOOP("The pedal sends a hit but the foot did not go down, or two hits for only one movement"),
		QT_TR_NOOP("One hit is missing in regular hits. What comes back at the same interval is a part of the rhythm: it is not listed"),
		QT_TR_NOOP("One hit in two is weaker in a fast run: a hand is probably weaker than the other one")
	};
	QVBoxLayout* pLayout = new QVBoxLayout(this);
	WrapLayout* pKinds = new WrapLayout;
	QLabel* pLabelHiHat = new QLabel(tr("Hi-hat"), this);
	WrapLayout* pHiHatKinds = new WrapLayout;
	for (int kind=0; kind<HitSearch::KIND_COUNT; ++kind)
	{
		_queries.push_back(HitSearch::Query(HitSearch::Kind(kind)));
		QToolButton* pButton = new QToolButton(this);
		pButton->setObjectName("buttonFind_"+HitSearch::getKey(kind));
		pButton->setText(HitSearch::getName(kind));
		_tips[kind] = tr(TIPS[kind]);
		pButton->setCheckable(true);
		connect(pButton, &QToolButton::clicked, this, [this, kind]()
		{
			readFields();
			setKind(kind);
			emit signalQueryChanged();
		});
		(HitSearch::isHiHatKind(kind) ? pHiHatKinds : pKinds)->addWidget(pButton);
		_buttons[kind] = pButton;
	}
	pLayout->addLayout(pKinds);
	pLayout->addSpacing(HIHAT_SPACING);
	pLayout->addWidget(pLabelHiHat);
	pLayout->addLayout(pHiHatKinds);

	_pComboTrigger = createCombo("comboFindTrigger", this);
	_pComboOther = createCombo("comboFindOther", this);
	_pLabelTime = new QLabel(this);
	_pSpinBoxTime = createSpinBox("spinBoxFindTime", 1, MAX_TIME, tr(" ms"), this);
	_pLabelTimeEnd = new QLabel(this);
	_pTime = createRow({_pSpinBoxTime, _pLabelTimeEnd}, this);
	_pComboSide = createCombo("comboFindSide", this);
	_pComboSide->addItem(tr("Early and late"), HitSearch::EARLY_AND_LATE);
	_pComboSide->addItem(tr("Early"), HitSearch::EARLY);
	_pComboSide->addItem(tr("Late"), HitSearch::LATE);
	_pComboHiHat = createCombo("comboFindHiHat", this);
	_pComboHiHat->addItem(tr("One alone among the others"), HitSearch::ONE_AMONG_OTHERS);
	_pComboHiHat->addItem(tr("Near the limit"), HitSearch::NEAR_LIMIT);
	_pComboHiHat->addItem(tr("All the open ones"), HitSearch::OPEN_HITS);
	_pComboHiHat->addItem(tr("All the half-open ones"), HitSearch::HALF_OPEN_HITS);
	_pComboHiHat->addItem(tr("All the closed ones"), HitSearch::CLOSED_HITS);
	_pLabelDifference = new QLabel(this);
	_pSpinBoxDifference = createSpinBox("spinBoxFindDifference", 1, 127, QString(), this);
	_pLabelDifferenceEnd = new QLabel(this);
	_pDifference = createRow({_pSpinBoxDifference, _pLabelDifferenceEnd}, this);
	_pComboReason = createCombo("comboFindReason", this);
	_pComboReason->addItem(tr("Any setting"), MidiMessage::NOT_IGNORED);
	for (int reason : {MidiMessage::IGNORED_BECAUSE_MASK_TIME, MidiMessage::IGNORED_BECAUSE_RETRIG, MidiMessage::IGNORED_BECAUSE_MINIMUM_VELOCITY, MidiMessage::IGNORED_BECAUSE_FOOT_CANCEL,
			MidiMessage::IGNORED_BECAUSE_PEDAL_HIT, MidiMessage::IGNORED_BECAUSE_OPEN, MidiMessage::IGNORED})
	{
		const QString text = HitText::getIgnoreReason(reason);
		_pComboReason->addItem(text.left(1).toUpper()+text.mid(1), reason);
	}
	_pComboError = createCombo("comboFindError", this);
	_pComboError->addItem(tr("Missed notes and extra hits"), HitSearch::ALL_ERRORS);
	_pComboError->addItem(tr("Missed notes"), HitSearch::MISSED_NOTES);
	_pComboError->addItem(tr("Extra hits"), HitSearch::EXTRA_HITS);
	_pSpinBoxMinimum = createSpinBox("spinBoxFindMinimum", 1, 127, QString(), this);
	_pSpinBoxMaximum = createSpinBox("spinBoxFindMaximum", 1, 127, QString(), this);
	_pVelocity = createRow({_pSpinBoxMinimum, new QLabel(tr("to"), this), _pSpinBoxMaximum}, this);
	_pComboPart = createCombo("comboFindPart", this);

	_pLayoutFields = new QFormLayout;
	_pLayoutFields->setFieldGrowthPolicy(QFormLayout::AllNonFixedFieldsGrow);
	_pLayoutFields->addRow(tr("Trigger"), _pComboTrigger);
	_pLayoutFields->addRow(tr("With"), _pComboOther);
	_pLayoutFields->addRow(tr("Hits"), _pComboHiHat);
	_pLayoutFields->addRow(_pLabelTime, _pTime);
	_pLayoutFields->addRow(_pLabelDifference, _pDifference);
	_pLayoutFields->addRow(tr("Side"), _pComboSide);
	_pLayoutFields->addRow(tr("Removed by"), _pComboReason);
	_pLayoutFields->addRow(tr("Error"), _pComboError);
	_pLayoutFields->addRow(tr("Velocity"), _pVelocity);
	_pLayoutFields->addRow(tr("In"), _pComboPart);
	pLayout->addLayout(_pLayoutFields);

	_pTimer = new QTimer(this);
	_pTimer->setSingleShot(true);
	_pTimer->setInterval(SEARCH_DELAY);
	connect(_pTimer, &QTimer::timeout, this, &HitSearchForm::signalQueryChanged);
	for (QComboBox* pCombo : {_pComboTrigger, _pComboOther, _pComboHiHat, _pComboSide, _pComboReason, _pComboError, _pComboPart})
	{
		connect(pCombo, &QComboBox::currentIndexChanged, this, [this]()
		{
			if (!_bUpdating)
			{
				readFields();
				updateFields(); // The limit is only for some hits of the hi-hat
				_pTimer->stop();
				emit signalQueryChanged();
			}
		});
	}
	for (QSpinBox* pSpinBox : {_pSpinBoxTime, _pSpinBoxDifference, _pSpinBoxMinimum, _pSpinBoxMaximum})
	{
		connect(pSpinBox, &QSpinBox::valueChanged, this, [this, pSpinBox]()
		{
			if (!_bUpdating)
			{
				readFields();
				_pTimer->start();
			}
		});
	}
	updateFields(); // Before they are read
	setSession(DrumKitMidiMap(), std::vector<Part>());
	setKind(HitSearch::CLOSE);
}

void HitSearchForm::setSession(const DrumKitMidiMap& kit, const std::vector<Part>& parts, bool bNew)
{
	const Trigger::List& triggers = kit.getTriggers();
	for (int kind=0; kind<HitSearch::KIND_COUNT; ++kind)
	{
		const QString& problem = HitSearch::getProblem(kind, kit);
		_buttons[kind]->setEnabled(problem.isEmpty());
		_buttons[kind]->setToolTip(problem.isEmpty() ? _tips[kind] : problem);
	}
	_bUpdating = true;
	const int begin = _pComboPart->count()>0 ? _parts[std::max(0, _pComboPart->currentIndex())].begin : 0;
	const QString part = _pComboPart->currentText();
	for (QComboBox* pCombo : {_pComboTrigger, _pComboOther})
	{
		const QVariant current = pCombo->currentData();
		pCombo->clear();
		pCombo->addItem(pCombo==_pComboTrigger ? tr("All") : tr("Any other one"), QString());
		for (const Trigger& trigger : triggers)
		{
			const QString pad = Pad::getName(trigger.padType);
			pCombo->addItem(trigger.name==pad ? pad : QString("%1 (%2)").arg(trigger.name, pad), trigger.name);
		}
		setData(pCombo, current);
	}
	_parts.assign(1, Part{tr("Whole session"), 0, -1});
	_parts.insert(_parts.end(), parts.begin(), parts.end());
	if (!bNew && !part.isEmpty() && part==_ownPart.name)
	{
		_parts.push_back(_ownPart);
	}
	_pComboPart->clear();
	int index = 0;
	for (size_t i=0; i<_parts.size(); ++i)
	{
		_pComboPart->addItem(_parts[i].name);
		index = _parts[i].begin==begin && _parts[i].name==part ? int(i) : index;
	}
	_pComboPart->setCurrentIndex(index);
	_bUpdating = false;
	if (_buttons[_kind]->isEnabled())
	{
		readFields();
	}
	else
	{
		setKind(HitSearch::CLOSE); // Another drum kit
	}
}

HitSearch::Query HitSearchForm::getQuery() const
{
	return _queries[_kind];
}

void HitSearchForm::setQuery(const HitSearch::Query& query)
{
	_bUpdating = true;
	setData(_pComboTrigger, query.trigger);
	setData(_pComboOther, query.otherTrigger);
	int part = query.end<query.begin ? 0 : -1;
	for (size_t i=0; i<_parts.size() && part<0; ++i)
	{
		part = _parts[i].begin==query.begin && _parts[i].end==query.end ? int(i) : -1;
	}
	if (part<0)
	{
		part = int(_parts.size());
		_ownPart = Part{tr("From %1 to %2").arg(HitSearch::getTimeText(query.begin), HitSearch::getTimeText(query.end)), query.begin, query.end};
		_parts.push_back(_ownPart);
		_pComboPart->addItem(_ownPart.name);
	}
	_pComboPart->setCurrentIndex(part);
	_bUpdating = false;
	_queries[query.kind] = query;
	setKind(query.kind);
}

void HitSearchForm::setKind(int kind)
{
	_kind = HitSearch::Kind(kind);
	for (int i=0; i<HitSearch::KIND_COUNT; ++i)
	{
		_buttons[i]->setChecked(i==kind);
	}
	updateFields();
	readFields(); // The trigger and the part are the same for all the kinds
}

void HitSearchForm::updateFields()
{
	_bUpdating = true;
	const HitSearch::Query& query = _queries[_kind];
	const bool bTime = _kind==HitSearch::CLOSE || _kind==HitSearch::TOGETHER || _kind==HitSearch::ALONE || _kind==HitSearch::OFF_BEAT || _kind==HitSearch::UNEVEN_HANDS;
	const bool bDifference = _kind==HitSearch::UNEVEN_HANDS || (_kind==HitSearch::OPEN_CLOSED && query.hiHat==HitSearch::NEAR_LIMIT);
	_pLayoutFields->setRowVisible(_pComboTrigger, !HitSearch::isHiHatKind(_kind));
	_pLayoutFields->setRowVisible(_pComboHiHat, _kind==HitSearch::OPEN_CLOSED);
	_pLayoutFields->setRowVisible(_pDifference, bDifference);
	_pLayoutFields->setRowVisible(_pComboOther, _kind==HitSearch::TOGETHER);
	_pLayoutFields->setRowVisible(_pTime, bTime);
	_pLayoutFields->setRowVisible(_pComboSide, _kind==HitSearch::OFF_BEAT);
	_pLayoutFields->setRowVisible(_pComboReason, _kind==HitSearch::REMOVED);
	_pLayoutFields->setRowVisible(_pComboError, _kind==HitSearch::YARG_ERROR);
	_pLayoutFields->setRowVisible(_pVelocity, _kind!=HitSearch::YARG_ERROR && _kind!=HitSearch::HOLE && _kind!=HitSearch::UNEVEN_HANDS);
	_pLabelDifference->setText(_kind==HitSearch::UNEVEN_HANDS ? tr("At least") : tr("Less than"));
	_pLabelDifferenceEnd->setText(_kind==HitSearch::UNEVEN_HANDS ? tr("between the velocities") : tr("from the limit, 127 is open"));
	_pLabelTime->setText(_kind==HitSearch::ALONE ? tr("Nothing for") : _kind==HitSearch::OFF_BEAT ? tr("At least") : tr("Less than"));
	_pLabelTimeEnd->setText(_kind==HitSearch::ALONE ? tr("before and after") : _kind==HitSearch::OFF_BEAT ? tr("from the note") : _kind==HitSearch::TOGETHER ? tr("between them") : _kind==HitSearch::UNEVEN_HANDS ? tr("between two hits") : tr("after the previous one"));
	_pVelocity->setToolTip(_kind==HitSearch::CLOSE ? tr("Of one of the hits after the first one") : _kind==HitSearch::TOGETHER ? tr("Of the weaker hit") : QString());
	if (bTime)
	{
		_pSpinBoxTime->setValue(query.time);
	}
	_pSpinBoxDifference->setValue(query.difference);
	setData(_pComboHiHat, query.hiHat);
	_pSpinBoxMinimum->setValue(query.minimumVelocity);
	_pSpinBoxMaximum->setValue(query.maximumVelocity);
	setData(_pComboSide, query.side);
	setData(_pComboReason, query.reason);
	setData(_pComboError, query.error);
	_bUpdating = false;
}

void HitSearchForm::readFields()
{
	HitSearch::Query& rQuery = _queries[_kind];
	rQuery.trigger = _pComboTrigger->currentData().toString();
	rQuery.otherTrigger = _pComboOther->currentData().toString();
	rQuery.hiHat = _pComboHiHat->currentData().toInt();
	rQuery.difference = _pSpinBoxDifference->value();
	rQuery.time = _pSpinBoxTime->value();
	rQuery.side = _pComboSide->currentData().toInt();
	rQuery.reason = _pComboReason->currentData().toInt();
	rQuery.error = _pComboError->currentData().toInt();
	rQuery.minimumVelocity = std::min(_pSpinBoxMinimum->value(), _pSpinBoxMaximum->value());
	rQuery.maximumVelocity = std::max(_pSpinBoxMinimum->value(), _pSpinBoxMaximum->value());
	const Part& part = _parts[std::max(0, _pComboPart->currentIndex())];
	rQuery.begin = part.begin;
	rQuery.end = part.end;
}

/// The results, without a copy
class HitList : public QAbstractListModel
{
public:
	HitList(const HitSearch::Items& items, QObject* pParent): QAbstractListModel(pParent), _items(items) {}

	int rowCount(const QModelIndex& parent=QModelIndex()) const override {return parent.isValid() ? 0 : _count;}

	QVariant data(const QModelIndex& index, int role) const override
	{
		if (!index.isValid() || index.row()>=_count)
		{
			return QVariant();
		}
		const HitSearch::Item& item = _items[index.row()];
		return role==Qt::DisplayRole || role==Qt::AccessibleTextRole || role==Qt::ToolTipRole ? QString("%1, %2\n%3").arg(HitSearch::getTimeText(item.begin), item.text, getPlace(item)) : QVariant();
	}

	void update(const std::function<void()>& change)
	{
		beginResetModel();
		change();
		_count = int(_items.size());
		endResetModel();
	}

	static QString getPlace(const HitSearch::Item& item)
	{
		return item.song.isEmpty() ? HitResults::tr("Not in a song") : item.song+getBar(item);
	}

	/// After the name of the song
	static QString getBar(const HitSearch::Item& item)
	{
		return item.bar>0 ? QString(" %1 ").arg(QChar(0xB7))+HitResults::tr("bar %1").arg(item.bar) : QString();
	}

	const HitSearch::Item& getItem(int row) const {return _items[row];}

private:
	const HitSearch::Items&	_items;
	int						_count = 0;
};

/// Each result: its time, a small drawing of its hits, what was found and the song, which is a link
class HitListView : public QListView
{
	class Delegate : public QStyledItemDelegate
	{
	public:
		explicit Delegate(HitListView* pView): QStyledItemDelegate(pView), _pView(pView) {}

		QSize sizeHint(const QStyleOptionViewItem&, const QModelIndex&) const override {return QSize(100, _pView->getRowHeight());}
		void paint(QPainter* pPainter, const QStyleOptionViewItem& option, const QModelIndex& index) const override {_pView->drawRow(pPainter, option, index);}

	private:
		HitListView* _pView;
	};

public:
	std::function<void(const QString&)>	onSong;
	std::map<int, QColor>				padColors;

	explicit HitListView(HitList* pList, QWidget* pParent): QListView(pParent), _pList(pList)
	{
		setModel(pList);
		setItemDelegate(new Delegate(this));
		setUniformItemSizes(true);
		setSelectionMode(QAbstractItemView::SingleSelection);
		setEditTriggers(QAbstractItemView::NoEditTriggers);
		setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
		setVerticalScrollMode(QAbstractItemView::ScrollPerPixel);
		setFrameShape(QFrame::NoFrame);
		viewport()->setMouseTracking(true);
	}

	int getRowHeight() const {return 2*fontMetrics().height()+10;}

	void drawRow(QPainter* pPainter, const QStyleOptionViewItem& option, const QModelIndex& index)
	{
		const HitSearch::Item& item = _pList->getItem(index.row());
		style()->drawPrimitive(QStyle::PE_PanelItemViewItem, &option, pPainter, this);
		const bool bSelected = option.state & QStyle::State_Selected;
		const bool bLightSelection = Theme::getStyleName().startsWith("windows", Qt::CaseInsensitive); // The rows stay clear in the styles of Windows
		const bool bHighlighted = bSelected && !bLightSelection;
		const QColor color = option.palette.color(bHighlighted ? QPalette::HighlightedText : QPalette::Text);
		const Places places = getPlaces(option.rect, item);
		pPainter->save();
		pPainter->setPen(color);
		pPainter->drawText(places.time, Qt::AlignLeft|Qt::AlignVCenter, HitSearch::getTimeText(item.begin));
		if (places.drawing.isValid())
		{
			drawHits(pPainter, places.drawing, item, color);
		}
		QFont bold = font();
		bold.setBold(true);
		pPainter->setFont(bold);
		pPainter->setPen(color);
		pPainter->drawText(places.text, Qt::AlignLeft|Qt::AlignVCenter, QFontMetrics(bold).elidedText(item.text, Qt::ElideRight, places.text.width()));
		pPainter->setFont(font());
		QColor lightColor = color;
		lightColor.setAlphaF(0.7f);
		if (places.song.isValid())
		{
			pPainter->setPen(bHighlighted ? color : option.palette.color(QPalette::Link));
			QFont link = font();
			link.setUnderline(index.row()==_hovered);
			pPainter->setFont(link);
			pPainter->drawText(places.song, Qt::AlignLeft|Qt::AlignVCenter, fontMetrics().elidedText(item.song, Qt::ElideRight, places.song.width()));
			pPainter->setFont(font());
			pPainter->setPen(lightColor);
			pPainter->drawText(places.bar, Qt::AlignLeft|Qt::AlignVCenter, HitList::getBar(item));
		}
		else
		{
			pPainter->setPen(lightColor);
			pPainter->drawText(places.bar, Qt::AlignLeft|Qt::AlignVCenter, HitList::getPlace(item));
		}
		pPainter->restore();
	}

protected:
	void mousePressEvent(QMouseEvent* pEvent) override
	{
		const int row = findSong(pEvent->pos());
		if (pEvent->button()==Qt::LeftButton && row>=0 && onSong)
		{
			onSong(_pList->getItem(row).song);
			return;
		}
		QListView::mousePressEvent(pEvent);
	}

	void mouseMoveEvent(QMouseEvent* pEvent) override
	{
		setHovered(findSong(pEvent->pos()));
		if (!(pEvent->buttons() & Qt::LeftButton)) // The mouse does not choose other results on its way
		{
			QListView::mouseMoveEvent(pEvent);
		}
	}

	void leaveEvent(QEvent* pEvent) override
	{
		setHovered(-1);
		QListView::leaveEvent(pEvent);
	}

private:
	struct Places
	{
		QRect time;
		QRect drawing;	///< Not valid without enough room
		QRect text;
		QRect song;		///< Not valid without a song
		QRect bar;
	};

	Places getPlaces(const QRect& row, const HitSearch::Item& item) const
	{
		Places places;
		const QRect area = row.adjusted(MARGIN, 4, -MARGIN, -4);
		const int timeWidth = fontMetrics().horizontalAdvance("00:00:00")+MARGIN;
		places.time = QRect(area.left(), area.top(), timeWidth, area.height());
		int left = places.time.right()+1;
		if (area.width()>=timeWidth+2*DRAWING_WIDTH+MARGIN)
		{
			places.drawing = QRect(left, area.top(), DRAWING_WIDTH, area.height());
			left += DRAWING_WIDTH+MARGIN;
		}
		const int width = area.right()+1-left;
		places.text = QRect(left, area.top(), width, area.height()/2);
		const QRect bottom(left, area.top()+area.height()/2, width, area.height()-area.height()/2);
		places.bar = bottom;
		if (!item.song.isEmpty())
		{
			const int barWidth = fontMetrics().horizontalAdvance(HitList::getBar(item));
			places.song = QRect(bottom.topLeft(), QSize(std::min(fontMetrics().horizontalAdvance(item.song)+1, std::max(20, width-barWidth)), bottom.height()));
			places.bar.setLeft(places.song.right()+1);
		}
		return places;
	}

	/// @return Row of the name of a song under the mouse, -1 if there is none
	int findSong(const QPoint& position) const
	{
		const QModelIndex index = indexAt(position);
		return index.isValid() && getPlaces(visualRect(index), _pList->getItem(index.row())).song.contains(position) ? index.row() : -1;
	}

	void setHovered(int row)
	{
		if (row!=_hovered)
		{
			_hovered = row;
			row>=0 ? viewport()->setCursor(Qt::PointingHandCursor) : viewport()->unsetCursor();
			viewport()->update();
		}
	}

	void drawHits(QPainter* pPainter, const QRect& area, const HitSearch::Item& item, const QColor& color) const
	{
		QColor line = color;
		line.setAlphaF(0.3f);
		pPainter->fillRect(QRect(area.left(), area.bottom(), area.width(), 1), line);
		if (item.hits.empty())
		{
			pPainter->setPen(QPen(color, 1, Qt::DotLine)); // A missed note
			pPainter->drawRect(QRect(area.left()+6, area.top()+area.height()/4, 2*BAR_WIDTH, area.height()*3/4-1));
			return;
		}
		const int duration = std::max(MIN_DRAWING_TIME, item.end-item.begin);
		int previous = area.left();
		for (const SessionReplay::Hit& hit : item.hits)
		{
			// Never one over the other
			const int x = std::max(previous+BAR_WIDTH+1, area.left()+6+(hit.time-item.begin)*(area.width()-12-BAR_WIDTH)/duration);
			if (x+BAR_WIDTH>area.right())
			{
				break;
			}
			const int height = std::max(2, area.height()*hit.velocity/127);
			const auto itColor = padColors.find(hit.padType);
			pPainter->fillRect(QRect(x, area.bottom()-height, BAR_WIDTH, height), itColor!=padColors.end() ? itColor->second : color);
			previous = x;
		}
	}

private:
	HitList*	_pList;
	int			_hovered = -1;
};

HitResults::HitResults(QWidget* pParent): BorderFrame(pParent)
{
	_pLabelTitle = new QLabel(this);
	_pLabelTitle->setObjectName("labelFoundHits");
	_pLabelTitle->setTextFormat(Qt::RichText);
	_pLabelTitle->setWordWrap(true);
	_pButtonPrevious = new QPushButton(Icons::get(Icons::PREVIOUS), QString(), this);
	_pButtonPrevious->setObjectName("buttonPreviousHit");
	_pButtonPrevious->setToolTip(tr("Previous result"));
	_pLabelPosition = new QLabel(this);
	_pLabelPosition->setObjectName("labelFoundPosition");
	_pButtonNext = new QPushButton(Icons::get(Icons::NEXT), QString(), this);
	_pButtonNext->setObjectName("buttonNextHit");
	_pButtonNext->setToolTip(tr("Next result"));
	_pButtonClose = new QToolButton(this);
	_pButtonClose->setObjectName("buttonCloseHits");
	_pButtonClose->setAutoRaise(true);
	_pButtonClose->setIcon(Icons::get(Icons::CLOSE));
	_pButtonClose->setToolTip(tr("Hide these hits"));
	_pList = new HitList(_items, this);
	_pView = new HitListView(_pList, this);
	_pView->setObjectName("listFoundHits");
	_pView->onSong = [this](const QString& name) {emit signalSongClicked(name);};
	_pLabelMessage = new QLabel(this);
	_pLabelMessage->setObjectName("labelFoundMessage");
	_pLabelMessage->setWordWrap(true);

	QHBoxLayout* pTop = new QHBoxLayout;
	pTop->addWidget(_pLabelTitle, 1);
	for (QWidget* pWidget : std::initializer_list<QWidget*>{_pButtonPrevious, _pLabelPosition, _pButtonNext, _pButtonClose})
	{
		pTop->addWidget(pWidget);
	}
	QVBoxLayout* pLayout = new QVBoxLayout(this);
	pLayout->addLayout(pTop);
	pLayout->addWidget(_pView);
	pLayout->addWidget(_pLabelMessage);

	connect(_pButtonPrevious, &QPushButton::clicked, this, [this]() {selectNext(-1);});
	connect(_pButtonNext, &QPushButton::clicked, this, [this]() {selectNext(1);});
	connect(_pButtonClose, &QToolButton::clicked, this, &HitResults::signalClosed);
	connect(_pView->selectionModel(), &QItemSelectionModel::currentChanged, this, [this](const QModelIndex& index)
	{
		updatePosition();
		if (!_bQuiet && index.isValid())
		{
			emit signalSelected(index.row());
		}
	});
	connect(_pView, &QListView::clicked, this, [this](const QModelIndex& index)
	{
		emit signalSelected(index.row()); // Also if it is already the current one: the graph can have moved
	});
	setItems(HitSearch::Items());
}

void HitResults::setItems(const HitSearch::Items& items, const QString& title, const QString& message, bool bClosable)
{
	_bQuiet = true;
	_pList->update([&]() {_items = items;});
	_bQuiet = false;
	const int count = int(items.size());
	const QString countText = count==0 ? tr("No result") : count==1 ? tr("1 result") : tr("%1 results").arg(count);
	_pLabelTitle->setText(QString("<b>%1</b>").arg(countText)+(title.isEmpty() ? QString() : QString("<br>%1").arg(title.toHtmlEscaped())));
	_pLabelMessage->setText(message);
	_pLabelMessage->setVisible(!message.isEmpty());
	_pButtonClose->setVisible(bClosable);
	_pView->setVisible(count>0);
	_pView->setFixedHeight(std::max(1, std::min(count, MAX_ROWS))*_pView->getRowHeight()+2);
	for (QWidget* pWidget : std::initializer_list<QWidget*>{_pButtonPrevious, _pLabelPosition, _pButtonNext})
	{
		pWidget->setVisible(count>0);
	}
	updatePosition();
}

int HitResults::getCurrent() const
{
	return _pView->currentIndex().isValid() ? _pView->currentIndex().row() : -1;
}

void HitResults::setCurrent(int index)
{
	_bQuiet = true;
	_pView->setCurrentIndex(_pList->index(index, 0));
	_bQuiet = false;
}

void HitResults::selectNext(int step)
{
	const int count = int(_items.size());
	if (count>0)
	{
		const int current = getCurrent();
		const int next = current<0 ? (step>0 ? 0 : count-1) : (current+step+count)%count;
		setCurrent(next);
		emit signalSelected(next);
	}
}

void HitResults::setPadColors(const std::map<int, QColor>& colors)
{
	_pView->padColors = colors;
	_pView->viewport()->update();
}

void HitResults::updatePosition()
{
	_pLabelPosition->setText(QString("%1 / %2").arg(getCurrent()<0 ? QString(QChar(0x2013)) : QString::number(getCurrent()+1)).arg(_items.size()));
}
