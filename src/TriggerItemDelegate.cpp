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

#include "TriggerItemDelegate.h"
#include "TriggerItemModel.h"
#include "PadNotesWidget.h"

#include <QtCore/QEvent>
#include <QtCore/QSignalBlocker>
#include <QtWidgets/QAbstractItemView>
#include <QtWidgets/QComboBox>
#include <QtWidgets/QSpinBox>

TriggerItemDelegate::TriggerItemDelegate(QObject* pParent): QStyledItemDelegate(pParent)
{
}

TriggerItemDelegate::~TriggerItemDelegate()
{
}

QWidget* TriggerItemDelegate::createEditor(QWidget* pParent, const QStyleOptionViewItem& option, const QModelIndex& index) const
{
	TriggerItemDelegate* pThis = const_cast<TriggerItemDelegate*>(this);
	switch (index.column())
	{
	case TriggerItemModel::COLUMN_ELEMENT:
		{
			QComboBox* pComboBox = new QComboBox(pParent);
			for (int element=0; element<Trigger::ELEMENT_COUNT; ++element)
			{
				pComboBox->addItem(Trigger::getElementName(Trigger::Element(element)), element);
			}
			connect(pComboBox, QOverload<int>::of(&QComboBox::currentIndexChanged), pThis, [pThis, pComboBox]() {emit pThis->commitData(pComboBox);});
			return pComboBox;
		}
	case TriggerItemModel::COLUMN_PAD:
		{
			QComboBox* pComboBox = new QComboBox(pParent);
			pComboBox->setIconSize(QSize(12, 12));

			// Same order as the drum kit map
			const DrumKitMidiMap::Description description;
			for (const Pad::MidiDescription& pad : description.pads)
			{
				pComboBox->addItem(Pad::getName(pad.type), static_cast<int>(pad.type));
			}
			pComboBox->insertSeparator(pComboBox->count());
			for (int type : {Pad::NEXT_SLOT, Pad::PREVIOUS_SLOT})
			{
				pComboBox->addItem(Pad::getName(Pad::Type(type)), type);
			}
			connect(pComboBox, QOverload<int>::of(&QComboBox::currentIndexChanged), pThis, [pThis, pComboBox]() {emit pThis->commitData(pComboBox);});
			return pComboBox;
		}
	case TriggerItemModel::COLUMN_NOTES:
		{
			PadNotesWidget* pEditor = new PadNotesWidget(pParent);
			connect(this, SIGNAL(onMidiIn(const MidiMessage&)), pEditor, SIGNAL(onMidiIn(const MidiMessage&)));
			connect(pEditor, SIGNAL(editFinished(QWidget*)), this, SIGNAL(commitData(QWidget*)));
			return pEditor;
		}
	case TriggerItemModel::COLUMN_MINIMUM_VELOCITY:
	case TriggerItemModel::COLUMN_MASK_TIME:
	case TriggerItemModel::COLUMN_RETRIG_WINDOW:
	case TriggerItemModel::COLUMN_RETRIG_LEVEL:
		{
			QSpinBox* pSpinBox = new QSpinBox(pParent);
			pSpinBox->setContextMenuPolicy(Qt::NoContextMenu); // Use the menu of the list
			if (index.column()==TriggerItemModel::COLUMN_MINIMUM_VELOCITY)
			{
				pSpinBox->setRange(0, 127);
			}
			else if (index.column()==TriggerItemModel::COLUMN_MASK_TIME)
			{
				pSpinBox->setRange(0, 200);
				pSpinBox->setSuffix(tr(" ms"));
			}
			else if (index.column()==TriggerItemModel::COLUMN_RETRIG_WINDOW)
			{
				pSpinBox->setRange(0, 1000);
				pSpinBox->setSingleStep(10);
				pSpinBox->setSuffix(tr(" ms"));
			}
			else
			{
				pSpinBox->setRange(0, 100);
				pSpinBox->setSingleStep(5);
				pSpinBox->setSuffix(tr(" %"));
			}

			if (index.column()!=TriggerItemModel::COLUMN_RETRIG_WINDOW)
			{
				pSpinBox->setSpecialValueText(tr("Off"));
			}
			connect(pSpinBox, QOverload<int>::of(&QSpinBox::valueChanged), pThis, [pThis, pSpinBox]() {emit pThis->commitData(pSpinBox);});
			return pSpinBox;
		}
	default:
		{
			break;
		}
	}
	return QStyledItemDelegate::createEditor(pParent, option, index);
}

void TriggerItemDelegate::setEditorData(QWidget* pEditor, const QModelIndex& index) const
{
	const TriggerItemModel* pModel = static_cast<const TriggerItemModel*>(index.model());
	switch (index.column())
	{
	case TriggerItemModel::COLUMN_ELEMENT:
		{
			QComboBox* pComboBox = static_cast<QComboBox*>(pEditor);
			const QSignalBlocker blocker(pComboBox);
			pComboBox->setCurrentIndex(pComboBox->findData(index.data(Qt::EditRole)));
			break;
		}
	case TriggerItemModel::COLUMN_PAD:
		{
			QComboBox* pComboBox = static_cast<QComboBox*>(pEditor);
			const QSignalBlocker blocker(pComboBox);
			for (int i=0; i<pComboBox->count(); ++i)
			{
				if (!pComboBox->itemData(i).isValid())
				{
					continue; // Separator
				}
				pComboBox->setItemIcon(i, QIcon(TriggerItemModel::createColorIcon(pModel->getPadColor(pComboBox->itemData(i).toInt()))));
			}
			pComboBox->setCurrentIndex(pComboBox->findData(index.data(Qt::EditRole)));
			break;
		}
	case TriggerItemModel::COLUMN_NOTES:
		{
			const Trigger& trigger = pModel->getTriggers()[index.row()];
			static_cast<PadNotesWidget*>(pEditor)->setNotes(trigger.name, trigger.getZonePadType(), trigger.inputNotes, pModel->getConflicts(index.row()));
			break;
		}
	case TriggerItemModel::COLUMN_MINIMUM_VELOCITY:
	case TriggerItemModel::COLUMN_MASK_TIME:
	case TriggerItemModel::COLUMN_RETRIG_WINDOW:
	case TriggerItemModel::COLUMN_RETRIG_LEVEL:
		{
			QSpinBox* pSpinBox = static_cast<QSpinBox*>(pEditor);
			const int value = index.data(Qt::EditRole).toInt();
			if (pSpinBox->value()!=value) // Do not move the cursor while the user is typing
			{
				const QSignalBlocker blocker(pSpinBox);
				pSpinBox->setValue(value);
			}
			break;
		}
	default:
		{
			QStyledItemDelegate::setEditorData(pEditor, index);
			break;
		}
	}
}

void TriggerItemDelegate::setModelData(QWidget* pEditor, QAbstractItemModel* pModel, const QModelIndex& index) const
{
	switch (index.column())
	{
	case TriggerItemModel::COLUMN_ELEMENT:
	case TriggerItemModel::COLUMN_PAD:
		{
			pModel->setData(index, static_cast<QComboBox*>(pEditor)->currentData());
			break;
		}
	case TriggerItemModel::COLUMN_NOTES:
		{
			static_cast<TriggerItemModel*>(pModel)->setNotes(index.row(), static_cast<PadNotesWidget*>(pEditor)->getNotes());
			break;
		}
	case TriggerItemModel::COLUMN_MINIMUM_VELOCITY:
	case TriggerItemModel::COLUMN_MASK_TIME:
	case TriggerItemModel::COLUMN_RETRIG_WINDOW:
	case TriggerItemModel::COLUMN_RETRIG_LEVEL:
		{
			pModel->setData(index, static_cast<QSpinBox*>(pEditor)->value());
			break;
		}
	default:
		{
			QStyledItemDelegate::setModelData(pEditor, pModel, index);
			break;
		}
	}
}

void TriggerItemDelegate::initStyleOption(QStyleOptionViewItem* pOption, const QModelIndex& index) const
{
	QStyledItemDelegate::initStyleOption(pOption, index);
	if (index.column()!=TriggerItemModel::COLUMN_NAME && index.column()!=TriggerItemModel::COLUMN_IGNORED)
	{
		pOption->text.clear(); // The value is displayed by the editor, always opened
	}
}

bool TriggerItemDelegate::eventFilter(QObject* pObject, QEvent* pEvent)
{
	if (pEvent->type()==QEvent::FocusIn)
	{
		// Select the edited trigger
		const QWidget* pEditor = qobject_cast<QWidget*>(pObject);
		QAbstractItemView* pView = pEditor && pEditor->parentWidget()?qobject_cast<QAbstractItemView*>(pEditor->parentWidget()->parentWidget()):NULL;
		const QModelIndex& index = pView?pView->indexAt(pEditor->geometry().center()):QModelIndex();
		if (index.isValid() && index.row()!=pView->currentIndex().row())
		{
			pView->selectionModel()->setCurrentIndex(index, QItemSelectionModel::ClearAndSelect|QItemSelectionModel::Rows);
		}
	}
	return QStyledItemDelegate::eventFilter(pObject, pEvent);
}
