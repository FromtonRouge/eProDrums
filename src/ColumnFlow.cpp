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
#include "ColumnFlow.h"
#include "TabShape.h"

#include <QtCore/QEvent>
#include <QtWidgets/QBoxLayout>
#include <QtWidgets/QStyle>
#include <QtWidgets/QWidget>

#include <algorithm>

namespace
{
	const int MIN_COLUMN = 300;			// In pixels
	const int MIN_SMALL_COLUMN = 380;	// If there are more than two: the names in the tables of a song are not cut

	void moveItem(QBoxLayout* pFrom, int index, QBoxLayout* pTo)
	{
		const int stretch = pFrom->stretch(index);
		QLayoutItem* pItem = pFrom->takeAt(index);
		if (pItem->layout())
		{
			pTo->addLayout(pItem->layout()); // Its parent changes too
		}
		else
		{
			pTo->addItem(pItem);
		}
		pTo->setStretch(pTo->count()-1, stretch);
	}

	/// @return Count of columns if none is higher than this. The first ones are filled first
	std::vector<int> fill(const std::vector<int>& heights, int spacing, int height)
	{
		std::vector<int> starts = {0};
		int used = heights[0];
		for (size_t i=1; i<heights.size(); ++i)
		{
			const int added = heights[i]>0 ? heights[i]+(used>0 ? spacing : 0) : 0;
			if (used+added>height)
			{
				starts.push_back(int(i));
				used = heights[i];
			}
			else
			{
				used += added;
			}
		}
		return starts;
	}
}

ColumnFlow::ColumnFlow(QWidget* pOwner, int gap):QObject(pOwner),
	_pOwner(pOwner),
	_pLayout(new QHBoxLayout(pOwner)),
	_starts{0},
	_title(-1)
{
	const int spacing = pOwner->style()->pixelMetric(QStyle::PM_LayoutVerticalSpacing, nullptr, pOwner);
	_pLayout->setSpacing(gap);
	for (QVBoxLayout*& rpColumn : _columns)
	{
		rpColumn = new QVBoxLayout;
		_pLayout->addLayout(rpColumn);
		if (spacing>=0)
		{
			rpColumn->setSpacing(spacing); // Otherwise it would be the gap
		}
	}
	_pLayout->setStretch(0, 1);
	_pOwner->installEventFilter(this);
}

void ColumnFlow::addBreak(bool bTitle)
{
	const int count = _columns[0]->count();
	if (_title<0 || count>_title+1)
	{
		_breaks.push_back(count);
	}
	_title = bTitle ? count : -1;
}

void ColumnFlow::reset()
{
	gather();
	_breaks.clear();
	_title = -1;
}

void ColumnFlow::gather()
{
	if (_starts.size()>1)
	{
		for (size_t i=0; i<_starts.size(); ++i)
		{
			delete _columns[i]->takeAt(_columns[i]->count()-1); // See arrange()
			while (i>0 && _columns[i]->count()>0)
			{
				moveItem(_columns[i], 0, _columns[0]);
			}
			_pLayout->setStretch(int(i), i==0 ? 1 : 0);
		}
	}
	_starts = {0};
}

std::vector<int> ColumnFlow::balance(const std::vector<int>& heights, int spacing, int count)
{
	if (heights.empty() || count<2)
	{
		return {0};
	}

	// The lowest columns which are enough for everything
	int low = *std::max_element(heights.begin(), heights.end());
	int high = spacing*int(heights.size());
	for (int height : heights) {high += height;}
	while (low<high)
	{
		const int middle = (low+high)/2;
		if (int(fill(heights, spacing, middle).size())<=count)
		{
			high = middle;
		}
		else
		{
			low = middle+1;
		}
	}
	std::vector<int> starts = fill(heights, spacing, high);

	// One thing can be as high as several other ones: the column which has the most is cut, no column is empty
	while (int(starts.size())<count)
	{
		int best = -1;
		int bestHeight = 0;
		for (size_t i=0; i<starts.size(); ++i)
		{
			const int end = i+1<starts.size() ? starts[i+1] : int(heights.size());
			int height = 0;
			int last = -1; // The last one which is visible and is not the first one
			for (int j=starts[i]; j<end; ++j)
			{
				last = heights[size_t(j)]>0 && height>0 ? j : last;
				height += heights[size_t(j)];
			}
			if (last>=0 && height>bestHeight)
			{
				best = last;
				bestHeight = height;
			}
		}
		if (best<0)
		{
			break;
		}
		starts.insert(std::upper_bound(starts.begin(), starts.end(), best), best);
	}
	return starts;
}

std::vector<int> ColumnFlow::computeStarts() const
{
	// Not the width of the owner: it changes with the scroll bar
	int width = _pArea->width()-_pArea->style()->pixelMetric(QStyle::PM_ScrollBarExtent);
	for (const QWidget* p = _pOwner; p && p!=_pArea; p = p->parentWidget())
	{
		if (p->layout())
		{
			width -= p->layout()->contentsMargins().left()+p->layout()->contentsMargins().right();
		}
	}
	const int gap = _pLayout->spacing();

	// What is between two breaks stays together
	struct Block
	{
		int							first;
		std::vector<QLayoutItem*>	items;
	};
	std::vector<Block> blocks;
	int index = 0;
	int minimum = MIN_COLUMN;
	for (size_t i=0; i<_starts.size(); ++i)
	{
		const int count = _columns[i]->count()-(_starts.size()>1 ? 1 : 0); // See arrange()
		for (int j=0; j<count; ++j, ++index)
		{
			if (blocks.empty() || std::find(_breaks.begin(), _breaks.end(), index)!=_breaks.end())
			{
				blocks.push_back(Block{index, {}});
			}
			QLayoutItem* pItem = _columns[i]->itemAt(j);
			if (!pItem->isEmpty() || pItem->spacerItem())
			{
				blocks.back().items.push_back(pItem);
				minimum = std::max(minimum, pItem->minimumSize().width());
			}
		}
	}
	const int visible = int(std::count_if(blocks.begin(), blocks.end(), [](const Block& block)
	{
		return std::any_of(block.items.begin(), block.items.end(), [](QLayoutItem* pItem) {return !pItem->isEmpty();});
	}));
	int possible = (width+gap)/(minimum+gap);
	if (possible>2)
	{
		possible = std::max(2, (width+gap)/(std::max(minimum, MIN_SMALL_COLUMN)+gap));
	}
	const int count = std::min({int(MAX_COLUMNS), visible, possible});
	if (count<2)
	{
		return {0};
	}

	const int columnWidth = (width-(count-1)*gap)/count;
	const int spacing = std::max(0, _columns[0]->spacing());
	std::vector<int> heights;
	for (const Block& block : blocks)
	{
		int height = 0;
		for (QLayoutItem* pItem : block.items)
		{
			const int itemHeight = pItem->hasHeightForWidth() ? pItem->heightForWidth(columnWidth) : pItem->sizeHint().height();
			height += itemHeight+(height>0 && !pItem->isEmpty() ? spacing : 0);
		}
		heights.push_back(height);
	}

	std::vector<int> starts = balance(heights, spacing, count);
	for (int& rStart : starts) {rStart = blocks[size_t(rStart)].first;}
	return starts;
}

void ColumnFlow::arrange()
{
	QWidget* pArea = TabShape::findArea(_pOwner);
	if (pArea!=_pArea)
	{
		if (_pArea && _pArea!=_pOwner)
		{
			_pArea->removeEventFilter(this);
		}
		_pArea = pArea;
		_pArea->installEventFilter(this);
	}
	const std::vector<int> starts = TabShape::isWide(pArea) ? computeStarts() : std::vector<int>{0};
	if (starts==_starts)
	{
		return;
	}
	gather();
	if (starts.size()>1)
	{
		const int count = _columns[0]->count();
		for (size_t i=1; i<starts.size(); ++i)
		{
			const int end = i+1<starts.size() ? starts[i+1] : count;
			for (int j=starts[i]; j<end; ++j)
			{
				moveItem(_columns[0], starts[1], _columns[i]);
			}
		}
		for (size_t i=0; i<starts.size(); ++i)
		{
			_columns[i]->addStretch(1); // Everything is at the top, see gather()
			_pLayout->setStretch(int(i), 1);
		}
	}
	_starts = starts;
}

bool ColumnFlow::eventFilter(QObject* pObject, QEvent* pEvent)
{
	if (pEvent->type()==QEvent::Resize || pEvent->type()==QEvent::Show || (pEvent->type()==QEvent::LayoutRequest && pObject==_pOwner))
	{
		arrange();
	}
	return QObject::eventFilter(pObject, pEvent);
}
