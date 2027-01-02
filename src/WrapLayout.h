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

#include <QtWidgets/QLayout>

#include <vector>

/**
 * Widgets beside each other, on other lines when there is not enough room. In each line, the expanding ones take the room which is left.
 */
class WrapLayout : public QLayout
{
public:
	explicit WrapLayout(QWidget* pParent=nullptr);
	virtual ~WrapLayout();

	void addStretch();

	void addItem(QLayoutItem* pItem) override;
	int count() const override {return int(_items.size());}
	QLayoutItem* itemAt(int index) const override;
	QLayoutItem* takeAt(int index) override;
	Qt::Orientations expandingDirections() const override {return Qt::Horizontal;}
	bool hasHeightForWidth() const override {return true;}
	int heightForWidth(int width) const override;
	QSize sizeHint() const override;
	QSize minimumSize() const override;
	void setGeometry(const QRect& rect) override;

private:
	int place(const QRect& rect, bool bMove) const;	///< @return Height

private:
	std::vector<QLayoutItem*>	_items;
};
