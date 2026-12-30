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
#include "FieldFilter.h"

#include <QtGui/QFocusEvent>
#include <QtGui/QKeyEvent>
#include <QtWidgets/QAbstractSpinBox>
#include <QtWidgets/QApplication>
#include <QtWidgets/QComboBox>
#include <QtWidgets/QDateTimeEdit>
#include <QtWidgets/QLineEdit>
#include <QtWidgets/QScrollBar>
#include <QtWidgets/QSlider>

namespace
{
	/// @return nullptr if the wheel does not change the value of this object
	QWidget* findField(QObject* pObject)
	{
		if (!pObject->isWidgetType())
		{
			return nullptr;
		}
		QObject* pField = qobject_cast<QLineEdit*>(pObject) && pObject->parent() ? pObject->parent() : pObject; // Text of a spin box
		const bool bField = qobject_cast<QAbstractSpinBox*>(pField) || qobject_cast<QComboBox*>(pField) || qobject_cast<QSlider*>(pField);
		return bField ? static_cast<QWidget*>(pField) : nullptr;
	}
}

FieldFilter::FieldFilter(QObject* pParent): QObject(pParent)
{
	qApp->installEventFilter(this);
}

bool FieldFilter::eventFilter(QObject* pObject, QEvent* pEvent)
{
	switch (pEvent->type())
	{
	case QEvent::Polish:
		if (QWidget* pField = findField(pObject))
		{
			if (pField->focusPolicy()==Qt::WheelFocus) // The wheel would take the focus from the field where the user has clicked
			{
				pField->setFocusPolicy(Qt::StrongFocus);
			}
		}
		break;
	case QEvent::MouseButtonPress:
		if (QWidget* pField = findField(pObject))
		{
			_pClicked = pField->isEnabled() ? pField : nullptr; // Qt also sends the clicks on a disabled field
		}
		break;
	case QEvent::FocusOut:
		if (_pClicked && pObject==_pClicked)
		{
			const Qt::FocusReason reason = static_cast<QFocusEvent*>(pEvent)->reason();
			if (reason!=Qt::PopupFocusReason && reason!=Qt::ActiveWindowFocusReason)
			{
				_pClicked = nullptr;
			}
		}
		break;
	case QEvent::Wheel:
		{
			const QWidget* pField = findField(pObject);
			if (pField && pField!=_pClicked)
			{
				pEvent->ignore(); // Forwarded to the parent
				return true;
			}
		}
		break;
	case QEvent::ShortcutOverride:
		{
			const QWidget* pField = findField(pObject);
			if (pField && qobject_cast<const QAbstractSpinBox*>(pField) && !qobject_cast<const QDateTimeEdit*>(pField) && static_cast<QKeyEvent*>(pEvent)->key()==Qt::Key_Space)
			{
				pEvent->ignore();
				return true;
			}
		}
		break;
	default:
		break;
	}
	return QObject::eventFilter(pObject, pEvent);
}
