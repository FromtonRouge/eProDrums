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

#include <QtCore/QDate>

#include <QtWidgets/QTreeWidget>

#include <map>
#include <set>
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
	void signalUndo();
	void signalRedo();

public:
	explicit ExerciseTree(QWidget* pParent=nullptr);
	virtual ~ExerciseTree();

	/// The selection does not change if it is still in the list
	/// @param root First level of the pack or of "My Scores"
	void setList(const ExerciseList::Node& root);

	/// @return Id of the first level which is displayed
	int getRoot() const {return _root;}

	/// @return Id of this folder, the first level if there is no item
	int getFolderId(const QTreeWidgetItem* pItem) const {return pItem ? getId(pItem) : _root;}

	/// Best attempt of an exercise
	struct Result
	{
		ExerciseReport::Grade	grade;
		QString					text;
		bool					bMarked;	///< By the user, see Exercises::setDone()
	};

	/// Color of each exercise, and number of the ones which are done in each folder
	void setResults(const std::map<int, Result>& results);

	/// What was played of an exercise
	struct Stats
	{
		int					attemptCount = 0;
		int					seconds = 0;
		std::vector<QDate>	days;				///< With an attempt
		QStringList			lines;				///< For its tooltip, see ExerciseStats::getSummary()
		bool				bStuck = false;
		bool				bPlayAgain = false;
	};

	/// Tooltip of each exercise which was played, and totals in the one of each folder. Before setResults()
	void setStats(const std::map<int, Stats>& stats);

	/// Exercises that the drum kit can't play: gray, and not counted in their folder. Before setResults()
	/// @param reason For the user
	void setSkipped(const std::set<int>& ids, const QString& reason);
	bool isSkipped(int id) const {return _skipped.count(id)>0;}

	/// Exercises which are played with the music of their song: another icon, and a line in the tooltip. Before setResults()
	void setSounds(const std::set<int>& ids);
	bool hasSound(int id) const {return _sounds.count(id)>0;}

	enum StateFilter
	{
		ALL,
		TO_WORK_ON,		///< Red or orange
		NOT_PLAYED,
		DONE,
		STUCK,			///< See ExerciseStats::bStuck
		PLAY_AGAIN		///< See ExerciseStats::bPlayAgain
	};

	/// Hides the other exercises, and opens the folders. They are closed again without a filter
	/// @param text Words in any order: name, folder, instructions
	void setFilter(const QString& text, StateFilter state);
	bool isFiltered() const {return !_words.isEmpty() || _stateFilter!=ALL;}

	/// @return false if the filter hides it, or if it does not exist
	bool isListed(int id) const {return _listed.count(id)>0;}
	bool isEmpty() const {return _listed.empty();}	///< No exercise is visible

	/// Their score is being drawn
	void setDrawnExercises(const std::set<int>& ids);

	/// What can be done with the selection
	struct Selection
	{
		bool	bNotDone;	///< An exercise is not green
		bool	bMarked;
		bool	bResult;	///< An exercise is played or marked
		int		count;		///< Exercises
	};
	Selection getSelection() const;

	/// Exercise which is displayed: its name is bold
	void setCurrentExercise(int id);

	/// @return ExerciseList::ROOT if there is no item
	static int getId(const QTreeWidgetItem* pItem);
	static bool isFolder(const QTreeWidgetItem* pItem);

	/// @return Null if it does not exist
	QTreeWidgetItem* findItem(int id) const;

	/// Without the ones which are in a selected folder
	std::vector<int> getSelectedIds() const;

	/// The minimum: the area which scrolls would keep the preferred height in a small window, and hide what is below the tree
	QSize sizeHint() const override {return QSize(QTreeWidget::sizeHint().width(), minimumHeight());}

protected:
	virtual bool event(QEvent* pEvent);
	virtual void keyPressEvent(QKeyEvent* pEvent);
	virtual void dragEnterEvent(QDragEnterEvent* pEvent);
	virtual void dragMoveEvent(QDragMoveEvent* pEvent);
	virtual void dropEvent(QDropEvent* pEvent);

private:
	void addItems(QTreeWidgetItem* pParent, const ExerciseList::Node& folder);
	void updateFonts();
	void updateIcon(QTreeWidgetItem* pItem) const;

	/// Also in the tab, if it is too small for the whole list
	void showItem(QTreeWidgetItem* pItem);
	void updateResults();

	/// @param bChanged false: the exercise which is displayed stays visible, even if its state has changed
	void applyFilter(bool bChanged);
	bool applyFilter(QTreeWidgetItem* pFolder, bool bChanged, std::set<int>& rListed);
	bool isAccepted(const QTreeWidgetItem* pItem, bool bChanged) const;

	/// Exercises of a folder and of its sub-folders
	struct Totals
	{
		int				count = 0;
		int				doneCount = 0;
		int				attemptCount = 0;
		int				seconds = 0;
		std::set<QDate>	days;
	};
	Totals updateFolder(QTreeWidgetItem* pFolder);

private:
	int						_root;
	int						_current;
	std::map<int, Result>	_results;
	std::map<int, Stats>	_stats;			///< See setStats()
	std::set<int>			_skipped;		///< See setSkipped()
	QString					_skipReason;
	std::set<int>			_sounds;		///< See setSounds()
	QStringList				_words;			///< Of the filter
	StateFilter				_stateFilter;
	std::set<int>			_listed;		///< Visible exercises
	std::set<int>			_drawn;			///< See setDrawnExercises()
};
