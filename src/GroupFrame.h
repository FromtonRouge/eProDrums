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

#include <QtCore/QString>
#include <QtWidgets/QWidget>

class QLabel;
class QVBoxLayout;

/**
 * Frame around what is used together. It is painted: with a style sheet, the texts inside would keep their color when the theme changes.
 */
class GroupFrame : public QWidget
{
public:
	explicit GroupFrame(QWidget* pParent=nullptr);

	/// Adds a frame to a layout which already has its widget. @param title Empty for a frame without a title. @return Layout of the frame
	static QVBoxLayout* add(QVBoxLayout* pLayout, const char* szName, const QString& title=QString(), int stretch=0);

protected:
	void paintEvent(QPaintEvent* pEvent) override;
};

/// Line between two groups of the same frame
class GroupLine : public QWidget
{
public:
	explicit GroupLine(QWidget* pParent=nullptr);

	void setOrientation(Qt::Orientation orientation);

protected:
	void paintEvent(QPaintEvent* pEvent) override;

private:
	Qt::Orientation	_orientation;
};
