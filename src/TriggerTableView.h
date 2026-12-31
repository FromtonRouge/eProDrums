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

#include "Icons.h"

#include <QtWidgets/QTableView>

class QAction;
class TriggerItemModel;

/**
 * Trigger list, with the same menu and shortcuts as the slot list.
 */
class TriggerTableView : public QTableView
{
	Q_OBJECT

public:
	TriggerTableView(QWidget* pParent=NULL);
	virtual ~TriggerTableView();

	/**
	 * The editors are always opened, except the name.
	 */
	void openEditors();

	/**
	 * @return row of the selected trigger, -1 if there is no selection
	 */
	int getSelectedRow() const;

signals:
	/// Find the correction of the double hits of the selected trigger
	void learnRequested();

	/// Find the minimum velocity of the selected trigger
	void learnMinimumRequested();

protected:
	virtual void contextMenuEvent(QContextMenuEvent* pEvent);
	virtual void resizeEvent(QResizeEvent* pEvent);

private slots:
	void onAdd();
	void onCopy();
	void onPaste();
	void onMoveUp();
	void onMoveDown();
	void onRemove();

private:
	QAction* createAction(Icons::Type icon, const QString& text, const char* szSlot, const QKeySequence& shortcut);
	TriggerItemModel* getTriggerModel() const;
	void moveSelected(int offset);

	/// The notes and their zones have the width which is left, never too small to read them
	void updateNotesWidth();

private:
	QAction*	_pActionLearn;
	QAction*	_pActionLearnMinimum;
	QAction*	_pActionAdd;
	QAction*	_pActionCopy;
	QAction*	_pActionPaste;
	QAction*	_pActionMoveUp;
	QAction*	_pActionMoveDown;
	QAction*	_pActionRemove;
};
