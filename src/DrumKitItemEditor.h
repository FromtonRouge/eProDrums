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

#include "PadNotesWidget.h"

#include <QtWidgets/QWidget>
#include <QtWidgets/QPushButton>
#include <QtWidgets/QColorDialog>
#include <QtWidgets/QHBoxLayout>
#include <QtWidgets/QSpinBox>
#include <QtCore/QModelIndex>
#include <QtCore/QSignalBlocker>

class DrumKitItemEditor : public QWidget
{
	Q_OBJECT

Q_SIGNALS:
	void editFinished(QWidget*);

public:
	DrumKitItemEditor(QWidget* pParent, const QModelIndex& index):
		QWidget(pParent),
		_pPushButtonEditColor(NULL),
		_pSpinBoxOutputNote(NULL)
	{
		QHBoxLayout* pLayout = new QHBoxLayout;
		pLayout->setContentsMargins(0,0,0,0);

		switch (index.column())
		{
		case 1:
			{
				_pPushButtonEditColor = new QPushButton("...", this);
				_pPushButtonEditColor->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
				connect(_pPushButtonEditColor, SIGNAL(clicked(bool)), this, SLOT(onEditColor()));
				pLayout->addWidget(_pPushButtonEditColor);
				break;
			}
		case 2:
			{
				_pSpinBoxOutputNote = new QSpinBox(this);
				_pSpinBoxOutputNote->setMaximum(127);
				_pSpinBoxOutputNote->installEventFilter(this);
				_pSpinBoxOutputNote->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
				connect(_pSpinBoxOutputNote, SIGNAL(valueChanged(int)), this, SLOT(onEditOutputNote(int)));
				pLayout->addWidget(_pSpinBoxOutputNote);
				break;
			}
		default:
			{
				break;
			}
		}

		setLayout(pLayout);
	}

	virtual ~DrumKitItemEditor() {}

	void setPadDescription(const Pad::MidiDescription& description)
   	{
		_padDescription = description;
		if (_pSpinBoxOutputNote)
		{
			const QSignalBlocker blocker(_pSpinBoxOutputNote);
			_pSpinBoxOutputNote->setValue(_padDescription.outputNote);
		}

		if (_pPushButtonEditColor)
		{
			// The button hides the cell, so it shows the color of the pad
			const QColor color(_padDescription.color);
			_pPushButtonEditColor->setStyleSheet(QString(
				"QPushButton {background-color: %1; color: %2; border: 1px solid transparent;}"
				"QPushButton:hover, QPushButton:focus {border-color: %2;}")
				.arg(color.name(), qGray(color.rgb()) >= 128 ? "black" : "white"));
		}
	}

	const Pad::MidiDescription& getPadDescription() const {return _padDescription;}

protected:
	/**
	 * The wheel scrolls the view, it never changes a value.
	 */
	virtual bool eventFilter(QObject* pObject, QEvent* pEvent)
	{
		if (pEvent->type()==QEvent::Wheel)
		{
			pEvent->ignore(); // Forwarded to the parent
			return true;
		}
		return QWidget::eventFilter(pObject, pEvent);
	}

private Q_SLOTS:

	void onEditColor()
	{
		QColorDialog dlg(QColor(_padDescription.color), this);
		if (dlg.exec())
		{
			_padDescription.color = dlg.selectedColor().name();
			emit editFinished(this);
		}
	}

	void onEditOutputNote(int value)
	{
		_padDescription.outputNote = value;
		emit editFinished(this);
	}

private:
	Pad::MidiDescription	_padDescription;

	QPushButton*			_pPushButtonEditColor;
	QSpinBox*				_pSpinBoxOutputNote;
};
