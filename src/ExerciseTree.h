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

#include "ExerciseList.h"
#include "ExerciseReport.h"

#include <QtWidgets/QTreeWidget>

#include <map>
#include <utility>
#include <vector>

/**
 * Displays an ExerciseList. The list is only changed by the owner, after the signals.
 */
class ExerciseTree : public QTreeWidget
{
	Q_OBJECT

signals:
	void signalMoved(const std::vector<int>& ids, int folder, int position);
	void signalFilesDropped(const QStringList& paths, int folder, int position);

public:
	explicit ExerciseTree(QWidget* pParent=nullptr);
	virtual ~ExerciseTree();

	/// The selection does not change if it is still in the list
	void setList(const ExerciseList& list);

	/// Best attempt of an exercise
	struct Result
	{
		ExerciseReport::Grade	grade;
		QString					text;
	};

	/// Color of each exercise, and number of the ones which are done in each folder
	void setResults(const std::map<int, Result>& results);

	/// Exercise which is displayed: its name is bold
	void setCurrentExercise(int id);

	/// @return ExerciseList::ROOT if there is no item
	static int getId(const QTreeWidgetItem* pItem);
	static bool isFolder(const QTreeWidgetItem* pItem);

	/// @return Null if it does not exist
	QTreeWidgetItem* findItem(int id) const;

	/// Without the ones which are in a selected folder
	std::vector<int> getSelectedIds() const;

protected:
	virtual void dragEnterEvent(QDragEnterEvent* pEvent);
	virtual void dragMoveEvent(QDragMoveEvent* pEvent);
	virtual void dropEvent(QDropEvent* pEvent);

private:
	void addItems(QTreeWidgetItem* pParent, const ExerciseList::Node& folder);
	void updateFonts();

	/// Also in the tab, if it is too small for the whole list
	void showItem(QTreeWidgetItem* pItem);
	void updateResults();

	/// @return Number of exercises in this folder and in its sub-folders, and of the ones which are done
	std::pair<int, int> updateFolder(QTreeWidgetItem* pFolder);

private:
	int						_current;
	std::map<int, Result>	_results;
};
