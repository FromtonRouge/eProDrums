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

#include "HistoryImport.h"
#include "Statistics.h"

#include <QtWidgets/QDialog>

#include <functional>
#include <vector>

class QLabel;
class QPushButton;
class QTreeWidget;

/**
 * The copies of the statistics of the exercises (one is made each day), and the history of another computer to add to this one.
 */
class HistoryDlg : public QDialog
{
	Q_OBJECT

public:
	/// What the dialog does: the questions to the user are here too, so that they can be answered by a test
	struct Actions
	{
		std::function<std::vector<Statistics::Backup>()>							getBackups;
		std::function<QString(QString* pPath)>										backup;
		std::function<QString(const QString& path)>									restore;
		std::function<QString(const QString& archive, HistoryImport::Result& rResult, bool bWrite, const Statistics::PlayerMap& players)>	import;
		std::function<bool(const HistoryImport::Result& found)>						hasPlayers;		///< The user must say who the players of the file are
		std::function<bool(const HistoryImport::Result& found, Statistics::PlayerMap& rPlayers)>	choosePlayers;	///< false if the user cancels
		std::function<void()>														openFolder;
		std::function<QString()>													chooseExport;	///< Empty if the user cancels
		std::function<bool(const QString& title, const QString& text, const QString& button)>	confirm;
	};

	HistoryDlg(const Actions& actions, QWidget* pParent=nullptr);

	/// Message of the last action
	QString getMessage() const;

private:
	void updateBackups();
	void backup();
	void restore();
	void import();
	void setMessage(const QString& text, bool bError=false);

private:
	Actions			_actions;
	QTreeWidget*	_pTree;
	QPushButton*	_pButtonRestore;
	QLabel*			_pLabelMessage;
	std::vector<Statistics::Backup>	_backups;
};
