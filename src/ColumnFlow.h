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

#include <array>
#include <vector>

class QBoxLayout;
class QHBoxLayout;
class QSpacerItem;
class QVBoxLayout;
class QWidget;

/**
 * Content of a tab, one thing below the other. If the tab is wider than high, the same things are in several columns, as in a newspaper: what follows the bottom of a column is at the top of the next one.
 */
class ColumnFlow : public QObject
{
public:
	static const int MAX_COLUMNS = 4;

	/**
	 * @param pOwner Its layout is created
	 * @param gap Between two columns, in pixels
	 */
	explicit ColumnFlow(QWidget* pOwner, int gap=16);

	/// To add the widgets, and the layouts
	QVBoxLayout* getLayout() const {return _columns[0];}

	/**
	 * What is added next can be at the top of a column. Without it, it always stays below what was added before.
	 * @param bTitle It is never the last thing of a column: the next call is ignored if nothing else was added after it
	 */
	void addBreak(bool bTitle=false);

	/// Everything is in getLayout() again, without any break: to replace the content
	void reset();

	int getColumnCount() const {return int(_starts.size());}

	/**
	 * Share some blocks between columns which are as low as possible.
	 * @param heights Of the blocks, 0 if it is hidden
	 * @param count Less columns are used if there are not enough blocks
	 * @return First block of each column
	 */
	static std::vector<int> balance(const std::vector<int>& heights, int spacing, int count);

	bool eventFilter(QObject* pObject, QEvent* pEvent) override;

private:
	void arrange();
	void gather();
	std::vector<int> computeStarts() const;	///< First item of each column

private:
	QWidget*							_pOwner;
	QPointer<QWidget>					_pArea;
	QHBoxLayout*						_pLayout;
	std::array<QVBoxLayout*, MAX_COLUMNS> _columns;
	std::vector<int>					_breaks;	///< Items, in their order, which can be at the top of a column
	std::vector<int>					_starts;
	int									_title;		///< Last item added as a title, or -1
};
