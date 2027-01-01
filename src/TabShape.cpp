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
#include "TabShape.h"

#include <QtCore/QEvent>
#include <QtWidgets/QScrollArea>
#include <QtWidgets/QStyle>

#include <algorithm>

namespace
{
	const int MIN_COLUMN = 350; // In pixels
	const int MIN_WIDE_TAB = 2*MIN_COLUMN;
}

TabShape::TabShape(QWidget* pOwner, int maxColumns, const std::function<void(int columns)>& onChanged):QObject(pOwner),
	_pOwner(pOwner),
	_onChanged(onChanged),
	_maxColumns(maxColumns),
	_columns(1)
{
	_pOwner->installEventFilter(this);
}

bool TabShape::isWide(const QWidget* pArea)
{
	return pArea->width()>=MIN_WIDE_TAB && pArea->width()>pArea->height();
}

QWidget* TabShape::findArea(QWidget* pOwner)
{
	for (QWidget* p = pOwner; p; p = p->parentWidget())
	{
		if (qobject_cast<QScrollArea*>(p))
		{
			return p;
		}
		if (p->isWindow())
		{
			break;
		}
	}
	return pOwner;
}

bool TabShape::eventFilter(QObject* pObject, QEvent* pEvent)
{
	if (pEvent->type()==QEvent::Resize || pEvent->type()==QEvent::Show)
	{
		QWidget* pArea = findArea(_pOwner);
		if (pArea!=_pArea)
		{
			if (_pArea && _pArea!=_pOwner)
			{
				_pArea->removeEventFilter(this);
			}
			_pArea = pArea;
			_pArea->installEventFilter(this); // Its height can change without the one of its content
		}
		const int width = _pArea->width()-(_pArea==_pOwner ? 0 : _pArea->style()->pixelMetric(QStyle::PM_ScrollBarExtent));
		int columns = isWide(_pArea) ? std::min(_maxColumns, _pArea->width()/MIN_COLUMN) : 1;
		while (columns>1 && _minimumWidths[columns]>width)
		{
			--columns;
		}
		while (columns!=_columns)
		{
			_columns = columns;
			_onChanged(columns);

			// Large characters can need more room: nothing must be cut
			_minimumWidths[columns] = _pOwner->minimumSizeHint().width();
			columns -= columns>1 && _minimumWidths[columns]>width;
		}
	}
	return QObject::eventFilter(pObject, pEvent);
}
