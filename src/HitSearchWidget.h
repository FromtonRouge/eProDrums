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

#include "BorderFrame.h"
#include "HitSearch.h"

#include <QtGui/QColor>

#include <array>
#include <map>
#include <vector>

class HitList;
class HitListView;
class QComboBox;
class QFormLayout;
class QLabel;
class QPushButton;
class QSpinBox;
class QTimer;
class QToolButton;

/**
 * Choice of the hits to find: one kind of search at a time, with its own fields only. Each kind keeps its values.
 */
class HitSearchForm : public BorderFrame
{
	Q_OBJECT

signals:
	/// Also if the current kind of search is clicked again
	void signalQueryChanged();

public:
	/// Part of the session where the hits are searched
	struct Part
	{
		QString	name;
		int		begin;	///< In ms
		int		end;	///< The whole session if it is before begin
	};

	explicit HitSearchForm(QWidget* pParent=nullptr);

	/// The choices of the user are kept if they still exist. signalQueryChanged() is not sent
	/// The searches which are not possible with this drum kit are disabled
	/// @param bNew Another session: the part given by setQuery() is forgotten
	void setSession(const DrumKitMidiMap& kit, const std::vector<Part>& parts, bool bNew=false);

	HitSearch::Query getQuery() const;

	/// signalQueryChanged() is not sent
	void setQuery(const HitSearch::Query& query);

private:
	void setKind(int kind);
	void updateFields();
	void readFields();

private:
	HitSearch::Kind			_kind = HitSearch::CLOSE;
	std::vector<HitSearch::Query>	_queries;	///< One for each kind
	std::vector<Part>		_parts;
	Part					_ownPart{QString(), 0, -1};	///< Given by setQuery(), if it is not a song
	bool					_bUpdating = false;
	std::array<QToolButton*, HitSearch::KIND_COUNT>	_buttons = {};
	std::array<QString, HitSearch::KIND_COUNT>		_tips;
	QFormLayout*			_pLayoutFields;
	QComboBox*				_pComboTrigger;
	QComboBox*				_pComboOther;
	QComboBox*				_pComboHiHat;
	QWidget*				_pDifference;
	QLabel*					_pLabelDifference;
	QSpinBox*				_pSpinBoxDifference;
	QLabel*					_pLabelDifferenceEnd;
	QWidget*				_pTime;
	QLabel*					_pLabelTime;
	QSpinBox*				_pSpinBoxTime;
	QLabel*					_pLabelTimeEnd;
	QComboBox*				_pComboSide;
	QComboBox*				_pComboReason;
	QComboBox*				_pComboError;
	QWidget*				_pVelocity;
	QSpinBox*				_pSpinBoxMinimum;
	QSpinBox*				_pSpinBoxMaximum;
	QComboBox*				_pComboPart;
	QTimer*					_pTimer;	///< The hits are not searched at each digit
};

/**
 * Hits which were found: a click on one shows it in the graph.
 */
class HitResults : public BorderFrame
{
	Q_OBJECT

signals:
	/// Chosen by the user
	void signalSelected(int index);

	/// @param name See SongResult
	void signalSongClicked(const QString& name);
	void signalClosed();

public:
	explicit HitResults(QWidget* pParent=nullptr);

	/**
	 * No result is selected.
	 * @param title Above the results, empty: only their count
	 * @param message Under them, for example why some are missing
	 * @param bClosable With a button to hide them
	 */
	void setItems(const HitSearch::Items& items, const QString& title=QString(), const QString& message=QString(), bool bClosable=false);

	const HitSearch::Items& getItems() const {return _items;}
	int getCurrent() const;		///< -1 if there is none

	/// signalSelected() is not sent
	void setCurrent(int index);

	/// As the two arrows, signalSelected() is sent. It begins again after the last one
	void selectNext(int step=1);

	void setPadColors(const std::map<int, QColor>& colors);

private:
	void updatePosition();

private:
	HitSearch::Items	_items;
	QLabel*				_pLabelTitle;
	QPushButton*		_pButtonPrevious;
	QLabel*				_pLabelPosition;
	QPushButton*		_pButtonNext;
	QToolButton*		_pButtonClose;
	HitList*			_pList;
	HitListView*		_pView;
	QLabel*				_pLabelMessage;
	bool				_bQuiet = false;
};
