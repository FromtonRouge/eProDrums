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

#include "Songs.h"

#include <QtWidgets/QWidget>

#include <vector>

class QCheckBox;
class QLabel;
class QPushButton;
class QVBoxLayout;

/**
 * The exercises that eProDrums wrote for YARG: what the user did with them, and the way to change or to remove them.
 */
class YargExercisesPage : public QWidget
{
	Q_OBJECT

signals:
	void signalEdit(const YargExercise::Info& info);

	/// A new exercise with the parts which are not mastered yet
	void signalNext(const YargExercise::Recipe& recipe, const QString& title);

	void signalScore(const YargExercise::Recipe& recipe);

	void signalCountChanged(int count);

public:
	YargExercisesPage(Songs* pSongs, QWidget* pParent);

	/// The folder is read again
	void refresh();

	int getCount() const {return int(_rows.size());}

	/// Result of each part of an exercise in its last play, in the order of its recipe. @param index In the list
	void setResults(size_t index, const std::vector<YargExercise::PartResult>& results);

private:
	struct Row
	{
		Songs::WrittenExercise	exercise;
		QCheckBox*				pCheck = nullptr;
		QLabel*					pLabelResults = nullptr;
		QPushButton*			pButtonNext = nullptr;
		bool					bMastered = false;
		std::vector<YargExercise::PartResult> results;
	};

	void remove();
	void updateWidgets();

private:
	Songs*				_pSongs;
	std::vector<Row>	_rows;
	int					_run;		///< The results which are read for an older list are not used
	QLabel*				_pLabelIntro;
	QWidget*			_pContent;
	QVBoxLayout*		_pLayoutContent;
	QPushButton*		_pButtonAll;
	QPushButton*		_pButtonMastered;
	QPushButton*		_pButtonRemove;
	QLabel*				_pLabelState;
};
