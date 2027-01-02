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
#include "WrapLayout.h"

#include <QtWidgets/QSpacerItem>
#include <QtWidgets/QStyle>
#include <QtWidgets/QWidget>

#include <algorithm>

WrapLayout::WrapLayout(QWidget* pParent):QLayout(pParent)
{
	setContentsMargins(0, 0, 0, 0);
}

WrapLayout::~WrapLayout()
{
	for (QLayoutItem* pItem : _items)
	{
		delete pItem;
	}
}

void WrapLayout::addItem(QLayoutItem* pItem)
{
	_items.push_back(pItem);
	invalidate();
}

void WrapLayout::addStretch()
{
	addItem(new QSpacerItem(0, 0, QSizePolicy::Expanding, QSizePolicy::Minimum));
}

QLayoutItem* WrapLayout::itemAt(int index) const
{
	return index>=0 && index<count() ? _items[size_t(index)] : nullptr;
}

QLayoutItem* WrapLayout::takeAt(int index)
{
	QLayoutItem* pItem = itemAt(index);
	if (pItem)
	{
		_items.erase(_items.begin()+index);
		invalidate();
	}
	return pItem;
}

int WrapLayout::heightForWidth(int width) const
{
	return place(QRect(0, 0, width, 0), false);
}

/// Everything in one line
QSize WrapLayout::sizeHint() const
{
	QSize size;
	for (QLayoutItem* pItem : _items)
	{
		if (!pItem->isEmpty())
		{
			const QSize hint = pItem->sizeHint();
			size = QSize(size.width()+hint.width()+(size.width()>0 ? spacing() : 0), std::max(size.height(), hint.height()));
		}
	}
	return size;
}

QSize WrapLayout::minimumSize() const
{
	QSize size;
	for (QLayoutItem* pItem : _items)
	{
		if (!pItem->isEmpty())
		{
			size = size.expandedTo(pItem->minimumSize());
		}
	}
	return size;
}

void WrapLayout::setGeometry(const QRect& rect)
{
	QLayout::setGeometry(rect);
	place(rect, true);
}

int WrapLayout::place(const QRect& rect, bool bMove) const
{
	const auto isStretch = [](QLayoutItem* pItem) {return pItem->spacerItem()!=nullptr;};
	int top = rect.top();
	for (size_t first=0; first<_items.size();)
	{
		// The items of this line
		std::vector<QLayoutItem*> line;
		int width = 0;
		int height = 0;
		int expandingCount = 0;
		size_t next = first;
		for (; next<_items.size(); ++next)
		{
			QLayoutItem* pItem = _items[next];
			if (isStretch(pItem))
			{
				line.push_back(pItem);
				++expandingCount;
				continue;
			}
			if (pItem->isEmpty()) // Hidden
			{
				continue;
			}
			const QSize hint = pItem->sizeHint();
			const int added = hint.width()+(width>0 ? spacing() : 0);
			if (width>0 && width+added>rect.width())
			{
				break;
			}
			line.push_back(pItem);
			width += added;
			height = std::max(height, hint.height());
			expandingCount += pItem->expandingDirections() & Qt::Horizontal ? 1 : 0;
		}
		first = next;
		if (height==0)
		{
			continue;
		}
		if (bMove)
		{
			int room = std::max(0, rect.width()-width);
			int left = rect.left();
			for (QLayoutItem* pItem : line)
			{
				int added = 0;
				if (expandingCount>0 && (isStretch(pItem) || (pItem->expandingDirections() & Qt::Horizontal)))
				{
					added = room/expandingCount--;
					room -= added;
				}
				if (isStretch(pItem))
				{
					left += added;
					continue;
				}
				const QSize hint = pItem->sizeHint();
				const int itemWidth = std::min(hint.width()+added, rect.width());
				const QRect place(left, top, itemWidth, height);
				pItem->setGeometry(QStyle::visualRect(parentWidget() ? parentWidget()->layoutDirection() : Qt::LeftToRight, rect, place));
				left += itemWidth+spacing();
			}
		}
		top += height+spacing();
	}
	return std::max(0, top-rect.top()-spacing());
}
