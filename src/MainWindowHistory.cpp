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
#include "MainWindow.h"
#include "Exercises.h"
#include "HistoryDlg.h"
#include "PlayerDialogs.h"
#include "Players.h"
#include "Settings.h"
#include "Songs.h"
#include "YargListener.h"

#include <QtCore/QDir>
#include <QtCore/QFileInfo>
#include <QtCore/QSettings>
#include <QtCore/QStandardPaths>
#include <QtCore/QUrl>
#include <QtGui/QDesktopServices>
#include <QtWidgets/QFileDialog>
#include <QtWidgets/QMessageBox>
#include <QtWidgets/QPushButton>

/**
 * What was played on another computer is added to the statistics of the exercises and to the songs played in YARG.
 * @param bWrite false to know what would be added
 * @param chosen Who the players of the file are here. Empty: the current player
 */
QString MainWindow::importHistory(const QString& archive, HistoryImport::Result& rResult, bool bWrite, const Statistics::PlayerMap& chosen)
{
	Players& rPlayers = _pExercises->getPlayers();
	const bool bAll = rPlayers.hasAllProfiles();
	if (std::any_of(chosen.begin(), chosen.end(), [&rPlayers](const Statistics::PlayerMap::value_type& player) {return player.second.id>0 && !rPlayers.find(player.second.id);}))
	{
		return tr("The players have changed meanwhile: add this export again."); // An assistant had proposed it
	}
	Statistics::PlayerMap players = chosen;
	rPlayers.setFreeNames(players);
	const auto importStatistics = [this, &players](const QString& path, Statistics::Import& rImport, bool bWriteStatistics) {return _pExercises->importStatistics(path, rImport, bWriteStatistics, players);};
	QString error = HistoryImport::run(archive, importStatistics, _pYargListener->getSavedDirectories(), _pYargListener->getImportDirectory(), rResult, bWrite);
	std::vector<Statistics::Player>& rImported = rResult.exercises.players;
	if (error.isEmpty() && rImported.empty() && !bAll)
	{
		rImported = rPlayers.createRows(rResult.profiles); // Only songs: somebody must have them
	}
	if (bWrite)
	{
		Statistics::PlayerMap map = players;
		const bool bRead = error.isEmpty();
		const qint64 first = rPlayers.getPlayers().front().id;
		std::vector<Players::Profile> own = rResult.localProfiles;
		std::vector<Players::Profile> ignored;
		for (const Statistics::Player& row : rImported)
		{
			if (players.empty())
			{
				map[row.id].id = rPlayers.isGuest() ? rPlayers.getPlayers().front().id : rPlayers.getCurrent(); // As in Statistics::import()
			}
			else
			{
				const auto it = map.find(row.id);
				if (it==map.end() || it->second.id!=first)
				{
					// The songs of a previous import are here too: they are not mine
					const Players::Player other = Players::parse(row, 0);
					if (it==map.end())
					{
						ignored.insert(ignored.end(), other.profiles.begin(), other.profiles.end());
					}
					own.erase(std::remove_if(own.begin(), own.end(), [&other](const Players::Profile& profile) {return other.hasProfile(profile.id);}), own.end());
				}
				if (it!=map.end() && error.isEmpty() && row.id<0 && it->second.id<=0)
				{
					error = rPlayers.add(it->second.name, &it->second.id); // Not created with the exercises
				}
			}
		}
		if (bAll && (rPlayers.isSeveral() || (bRead && !ignored.empty()))) // The new players can be written although the songs are not
		{
			const QString& keepError = rPlayers.keepOwnProfiles(own, ignored, rResult.playedProfiles);
			error = error.isEmpty() ? keepError : error;
		}
		else if (!bAll)
		{
			rPlayers.ignoreProfiles(ignored);
		}
		if (bRead)
		{
			rPlayers.addProfiles(rImported, map); // Also the ones which are only in the songs
		}
	}
	if (bWrite && !rResult.songDirectory.isEmpty())
	{
		_pSongs->onDirectoryChanged(); // New plays, and the notes of their songs
	}
	return error;
}

void MainWindow::on_actionHistory_triggered()
{
	HistoryDlg::Actions actions;
	actions.getBackups = [this]() {return _pExercises->getStatistics().getBackups();};
	actions.backup = [this](QString* pPath) {return _pExercises->backupStatistics(pPath);};
	actions.restore = [this](const QString& path) {return _pExercises->restoreStatistics(path);};
	actions.import = [this](const QString& archive, HistoryImport::Result& rResult, bool bWrite, const Statistics::PlayerMap& players) {return importHistory(archive, rResult, bWrite, players);};
	actions.hasPlayers = [this](const HistoryImport::Result& found) {return ImportPlayersDlg::isNeeded(_pExercises->getPlayers(), found.exercises);};
	actions.choosePlayers = [this](const HistoryImport::Result& found, Statistics::PlayerMap& rPlayers)
	{
		ImportPlayersDlg dialog(_pExercises->getPlayers(), found.exercises, found.getLines(), this);
		const bool bAccepted = dialog.exec()==QDialog::Accepted;
		rPlayers = dialog.getPlayers();
		return bAccepted;
	};
	actions.openFolder = [this]()
	{
		const QString directory = _pExercises->getStatistics().getBackupDirectory();
		QDir().mkpath(directory);
		QDesktopServices::openUrl(QUrl::fromLocalFile(directory));
	};
	actions.chooseExport = [this]()
	{
		QSettings* pSettings = _pSettings->getQSettings();
		const QString& directory = pSettings->value("ExportDir", QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation)).toString();
		const QString& filePath = QFileDialog::getOpenFileName(this, tr("Add an export to your history"), directory, tr("Archive (*.zip)"));
		if (!filePath.isEmpty())
		{
			pSettings->setValue("ExportDir", QFileInfo(filePath).absolutePath());
		}
		return filePath;
	};
	actions.confirm = [this](const QString& title, const QString& text, const QString& button)
	{
		QMessageBox box(QMessageBox::Question, title, text, QMessageBox::Cancel, this);
		QPushButton* pButton = box.addButton(button, QMessageBox::AcceptRole);
		box.setDefaultButton(pButton);
		box.exec();
		return box.clickedButton()==pButton;
	};
	HistoryDlg dialog(actions, this);
	dialog.exec();
}
