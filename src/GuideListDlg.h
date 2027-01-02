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

#include "Guide.h"

#include <QtWidgets/QDialog>

class QLabel;
class QLineEdit;
class QPushButton;
class QTreeWidget;
class QTreeWidgetItem;

/**
 * All the guides, by category, with a search in their titles, their keywords and the texts of their steps.
 * The dialog is accepted when the user chooses a guide.
 */
class GuideListDlg : public QDialog
{
	Q_OBJECT

public:
	/// @param provided With their categories
	/// @param saved Kept by the user or by an assistant: in a category of their own
	GuideListDlg(const Guide::Documents& provided, const Guide::Documents& saved, QWidget* pParent=nullptr);

	/// The guide to start, once the dialog is accepted
	const Guide::Document& getDocument() const {return _document;}

	void setSearch(const QString& text);

protected:
	/// The arrows move in the list while the user types, and jump over the categories
	virtual bool eventFilter(QObject* pWatched, QEvent* pEvent) override;

private:
	void update();
	void updateDetails();
	QTreeWidgetItem* addGuide(QTreeWidgetItem* pParent, int index, const QString& detail);
	/// @return Index in the guides, -1 for a category
	int getCurrent() const;
	void startCurrent();

private:
	Guide::Documents	_documents;
	Guide::Document		_document;
	QLineEdit*			_pEditSearch;
	QTreeWidget*		_pTree;
	QLabel*				_pLabelCount;
	QLabel*				_pLabelDetails;
	QPushButton*		_pButtonStart;
};
