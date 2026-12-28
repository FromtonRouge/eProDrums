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

class QWidget;

/**
 * Same behavior for all the fields of the application (values, lists, sliders):
 * - the wheel changes the value of the field where the user has clicked. Over the other ones, it scrolls the panel
 * - Space is not a character of a number: it is still a shortcut
 */
class FieldFilter : public QObject
{
public:
	/// Used by the whole application until it is deleted
	explicit FieldFilter(QObject* pParent);

	virtual bool eventFilter(QObject* pObject, QEvent* pEvent) override;

private:
	QPointer<QWidget> _pClicked;	///< Until it loses the focus
};
