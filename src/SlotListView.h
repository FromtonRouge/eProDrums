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

#include "Slot.h"

#include <QtWidgets/QListView>
#include <QtGui/QAction>
#include <QtGui/QKeySequence>

class SlotListView : public QListView
{
	Q_OBJECT

signals:
	void signalSlotChanged(const Slot::Ptr& p);

public:
	SlotListView(QWidget* pParent = NULL);
	~SlotListView();

private slots:
	void onAddSlot();
	void onRemoveSlot();
	void onCopySlot();
	void onPasteSlot();
	void onMoveSlotUp();
	void onMoveSlotDown();

private:
	QAction* createAction(const QString& szIcon, const QString& szText, const char* szSlot, const QKeySequence& shortcut = QKeySequence());
	void moveSelectedSlot(int offset);

private:
	QAction* _pActionAdd;
	QAction* _pActionCopy;
	QAction* _pActionPaste;
	QAction* _pActionMoveUp;
	QAction* _pActionMoveDown;
	QAction* _pActionRemove;

protected:
	virtual void contextMenuEvent(QContextMenuEvent* pEvent);
	virtual void selectionChanged(const QItemSelection& selected, const QItemSelection& deselected);
};
