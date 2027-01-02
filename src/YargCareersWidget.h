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

#include <QtWidgets/QWidget>

class QLabel;
class QListWidget;
class QPushButton;
class QStackedWidget;
class Songs;
struct YargCareer;
class YargCareerCriteriaWidget;
class YargCareerNewWidget;
class YargCareerView;
class YargCareers;

/**
 * Tab of the careers for YARG: the list of all of them, then the page of one career, and its criteria. A new one has its own page.
 */
class YargCareersWidget : public QWidget
{
	Q_OBJECT

public:
	enum Page
	{
		PAGE_LIST,
		PAGE_CAREER,
		PAGE_CRITERIA,
		PAGE_NEW
	};

	YargCareersWidget(Songs* pSongs, QWidget* pParent);

	/// @param id See YargCareer
	void showCareer(const QString& id);
	Page getPage() const;

protected:
	void showEvent(QShowEvent* pEvent) override;

private:
	QWidget* createList();
	QWidget* createRow(const YargCareer& career);
	void updatePage();		///< Only if it is visible
	void updateList();
	void updateButtons();
	void showPage(Page page);
	QString getSelected() const;	///< Id, empty if there is none

private:
	Songs*						_pSongs;
	YargCareers&				_rCareers;
	bool						_bUpdating;
	QStackedWidget*				_pPages;
	QListWidget*				_pList;
	QWidget*					_pHeader;		///< Titles of the columns
	QLabel*						_pLabelEmpty;	///< Instead of the list
	QLabel*						_pLabelNotice;
	QPushButton*				_pButtonDuplicate;
	QPushButton*				_pButtonRename;
	QPushButton*				_pButtonDelete;
	QPushButton*				_pButtonOpen;
	YargCareerView*				_pView;
	YargCareerCriteriaWidget*	_pCriteria;
	YargCareerNewWidget*		_pNew;
};
