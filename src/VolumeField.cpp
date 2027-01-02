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
#include "VolumeField.h"

#include <QtCore/QEvent>
#include <QtGui/QHideEvent>
#include <QtGui/QKeyEvent>
#include <QtGui/QMouseEvent>
#include <QtWidgets/QLineEdit>

#include <algorithm>
#include <cmath>

VolumeField::VolumeField(QWidget* pParent):QLabel(pParent),
	_pEditor(nullptr),
	_minimum(0),
	_maximum(0)
{
	setCursor(Qt::IBeamCursor);
	setToolTip(tr("Click and type a volume in dB, then Enter. You can also type it when the slider is selected"));
	setForegroundRole(QPalette::WindowText);
}

void VolumeField::setRange(int minimum, int maximum)
{
	_minimum = minimum;
	_maximum = maximum;
}

void VolumeField::setSilenced(bool state)
{
	setForegroundRole(state ? QPalette::PlaceholderText : QPalette::WindowText);
}

bool VolumeField::isSilenced() const
{
	return foregroundRole()==QPalette::PlaceholderText;
}

std::optional<int> VolumeField::parse(const QString& text, int minimum, int maximum)
{
	QString number = text.trimmed();
	if (number.endsWith("dB", Qt::CaseInsensitive))
	{
		number = number.chopped(2).trimmed();
	}
	number.replace(',', '.').replace(QChar(0x2212), '-');
	bool bNumber = false;
	double value = number.toDouble(&bNumber);
	if (!bNumber || !(std::abs(value)<1000))
	{
		return std::nullopt;
	}
	if (value>maximum && !number.startsWith('+'))
	{
		value = -value;
	}
	return std::clamp(qRound(value), minimum, maximum);
}

void VolumeField::edit(const QString& text)
{
	if (_pEditor)
	{
		return;
	}
	_pEditor = new QLineEdit(parentWidget());
	_pEditor->setObjectName(objectName()+"Editor");
	_pEditor->setAlignment(Qt::AlignRight);
	_pEditor->setText(text.isEmpty() ? QString(this->text()).remove(tr(" dB")) : text);
	_first = text.isEmpty() ? _pEditor->text() : QString();
	placeEditor();
	_pEditor->installEventFilter(this);
	connect(_pEditor, &QLineEdit::returnPressed, this, [this]() {finish(ACCEPTED);});
	_pEditor->show();
	update();
	_pEditor->raise();
	_pEditor->setFocus();
	if (text.isEmpty())
	{
		_pEditor->selectAll();
	}
}

void VolumeField::placeEditor()
{
	if (_pEditor)
	{
		QRect area = geometry();
		area.setLeft(area.right()+1-std::max(area.width(), fontMetrics().horizontalAdvance("-40")+30));
		const int height = std::max(area.height(), _pEditor->sizeHint().height());
		_pEditor->setGeometry(area.left(), area.center().y()-height/2, area.width(), height);
	}
}

void VolumeField::finish(End end)
{
	if (!_pEditor)
	{
		return;
	}
	QLineEdit* pEditor = _pEditor;
	_pEditor = nullptr; // Hiding it takes its focus: this function is called again
	const bool bUsed = end==ACCEPTED || (end==LEFT && pEditor->text()!=_first);
	const std::optional<int> volume = bUsed ? parse(pEditor->text(), _minimum, _maximum) : std::nullopt;
	pEditor->hide();
	pEditor->deleteLater();
	update();
	if (volume)
	{
		emit signalVolume(*volume);
	}
	if (end!=LEFT)
	{
		emit signalFinished();
	}
}

/// The editor is not in the layout
void VolumeField::moveEvent(QMoveEvent* pEvent)
{
	QLabel::moveEvent(pEvent);
	placeEditor();
}

void VolumeField::resizeEvent(QResizeEvent* pEvent)
{
	QLabel::resizeEvent(pEvent);
	placeEditor();
}

void VolumeField::hideEvent(QHideEvent* pEvent)
{
	QLabel::hideEvent(pEvent);
	if (!pEvent->spontaneous())
	{
		finish(LEFT);
	}
}

void VolumeField::mousePressEvent(QMouseEvent* pEvent)
{
	if (pEvent->button()==Qt::LeftButton)
	{
		edit();
	}
}

/// Nothing under the editor: its background is not opaque with the style of Windows 11
void VolumeField::paintEvent(QPaintEvent* pEvent)
{
	if (!_pEditor)
	{
		QLabel::paintEvent(pEvent);
	}
}

bool VolumeField::eventFilter(QObject* pObject, QEvent* pEvent)
{
	if (pObject==_pEditor)
	{
		const bool bEscape = (pEvent->type()==QEvent::KeyPress || pEvent->type()==QEvent::ShortcutOverride) && static_cast<QKeyEvent*>(pEvent)->key()==Qt::Key_Escape;
		if (bEscape && pEvent->type()==QEvent::ShortcutOverride)
		{
			pEvent->accept(); // Not the one of the window
			return true;
		}
		if (bEscape)
		{
			finish(CANCELLED);
			return true;
		}
		if (pEvent->type()==QEvent::FocusOut && static_cast<QFocusEvent*>(pEvent)->reason()!=Qt::PopupFocusReason)
		{
			finish(LEFT);
		}
	}
	return QLabel::eventFilter(pObject, pEvent);
}
