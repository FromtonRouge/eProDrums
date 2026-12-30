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
 */
QString MainWindow::importHistory(const QString& archive, HistoryImport::Result& rResult, bool bWrite)
{
	const auto importStatistics = [this](const QString& path, Statistics::Import& rImport, bool bWriteStatistics) {return _pExercises->importStatistics(path, rImport, bWriteStatistics);};
	const QString& error = HistoryImport::run(archive, importStatistics, _pYargListener->getSavedDirectories(), _pYargListener->getImportDirectory(), rResult, bWrite);
	if (error.isEmpty() && bWrite && !rResult.songDirectory.isEmpty())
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
	actions.import = [this](const QString& archive, HistoryImport::Result& rResult, bool bWrite) {return importHistory(archive, rResult, bWrite);};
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
