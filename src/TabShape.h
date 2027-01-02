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
#pragma once

#include <QtCore/QObject>
#include <QtCore/QPointer>

#include <functional>
#include <map>

class QWidget;

/**
 * The shape of a tab chooses how its content is placed: one below the other, or beside each other if the tab is wider than high, for example at the bottom of the window.
 */
class TabShape : public QObject
{
public:
	/**
	 * @param pOwner Content of the tab, or a part of it
	 * @param maxColumns Each column has 350 pixels or more
	 * @param onChanged Called when there are not as many columns as before. At the beginning, there is one
	 */
	TabShape(QWidget* pOwner, int maxColumns, const std::function<void(int columns)>& onChanged);

	static bool isWide(const QWidget* pArea);

	/// What is visible of a tab: the area which scrolls, or the widget itself
	static QWidget* findArea(QWidget* pOwner);

	bool eventFilter(QObject* pObject, QEvent* pEvent) override;

private:
	QWidget*					_pOwner;
	QPointer<QWidget>			_pArea;
	std::function<void(int)>	_onChanged;
	int							_maxColumns;
	int							_columns;
	std::map<int, int>			_minimumWidths;	///< For a count of columns
};
