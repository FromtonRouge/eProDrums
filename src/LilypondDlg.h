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

#include <QtCore/QFile>
#include <QtWidgets/QDialog>

class QLabel;
class QNetworkAccessManager;
class QNetworkReply;
class QProcess;
class QProgressBar;
class QPushButton;

/**
 * LilyPond is not found, or its version is too old: the user can download it or choose it.
 */
class LilypondDlg : public QDialog
{
	Q_OBJECT

public:
	/// @param used Program to replace, empty if there is none
	explicit LilypondDlg(QWidget* pParent=nullptr, const QString& used=QString());
	virtual ~LilypondDlg();

	/// @return Empty if it is in the folder of eProDrums
	const QString& getProgram() const {return _program;}

	/// @return true if it is older than the version that can be downloaded, or if its version is not known
	static bool isOld(const QString& program);

	/// @return Archive for this computer, empty if there is none
	static QString getArchiveName();

private:
	void download();
	void choose();
	void extract();
	void fail(const QString& error);
	void setBusy(bool state);

private:
	QString					_program;
	QNetworkAccessManager*	_pNetwork;
	QNetworkReply*			_pReply;
	QProcess*				_pProcess;
	QFile					_archive;
	QLabel*					_pLabel;
	QProgressBar*			_pProgress;
	QPushButton*			_pButtonDownload;
	QPushButton*			_pButtonChoose;
};
