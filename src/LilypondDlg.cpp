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
#include "LilypondDlg.h"
#include "Icons.h"
#include "Lilypond.h"

#include <QtCore/QDir>
#include <QtCore/QProcess>
#include <QtCore/QStandardPaths>
#include <QtCore/QSysInfo>
#include <QtCore/QVersionNumber>
#include <QtNetwork/QNetworkAccessManager>
#include <QtNetwork/QNetworkReply>
#include <QtWidgets/QFileDialog>
#include <QtWidgets/QHBoxLayout>
#include <QtWidgets/QLabel>
#include <QtWidgets/QMessageBox>
#include <QtWidgets/QProgressBar>
#include <QtWidgets/QPushButton>
#include <QtWidgets/QVBoxLayout>

namespace
{
	const char* const VERSION("2.26.0"); // Last stable version known to work: the second number is even
	const int SIZE(46); // MB

	/// Folder in the archive
	QString getFolderName()
	{
		return QString("lilypond-%1").arg(VERSION);
	}
}

QString LilypondDlg::getArchiveName()
{
	const QString prefix = QString("lilypond-%1-").arg(VERSION);
#if defined(Q_OS_WIN)
	return prefix+"mingw-x86_64.zip";
#elif defined(Q_OS_MACOS)
	return prefix+(QSysInfo::currentCpuArchitecture()=="arm64" ? "darwin-arm64.tar.gz" : "darwin-x86_64.tar.gz");
#elif defined(Q_OS_LINUX)
	return QSysInfo::currentCpuArchitecture()=="x86_64" ? prefix+"linux-x86_64.tar.gz" : QString();
#else
	return QString();
#endif
}

bool LilypondDlg::isOld(const QString& program)
{
	return QVersionNumber::fromString(Lilypond::getVersion(program))<QVersionNumber::fromString(QString(VERSION));
}

LilypondDlg::LilypondDlg(QWidget* pParent, const QString& used): QDialog(pParent),
	_pNetwork(new QNetworkAccessManager(this)),
	_pReply(nullptr),
	_pProcess(nullptr)
{
	setWindowTitle(tr("LilyPond"));
	QVBoxLayout* pLayout = new QVBoxLayout(this);
	const QString reason = used.isEmpty() ? tr("LilyPond is needed to draw this score. It is a free program, and it is not on this computer.")
			: tr("eProDrums draws the scores with this LilyPond %1:\n%2\n\nAnother version can be used instead. The current one stays on your computer.").arg(Lilypond::getVersion(used), QDir::toNativeSeparators(used));
	_pLabel = new QLabel(reason+"\n\n"+tr("eProDrums can download LilyPond %1 (about %2 MB) from gitlab.com, the site of its authors. "
			"It is only used by eProDrums and nothing is installed.").arg(VERSION).arg(SIZE), this);
	_pLabel->setObjectName("labelLilypond");
	_pLabel->setWordWrap(true);
	_pLabel->setMinimumWidth(440);
	pLayout->addWidget(_pLabel);
	_pProgress = new QProgressBar(this);
	_pProgress->hide();
	pLayout->addWidget(_pProgress);

	QHBoxLayout* pButtons = new QHBoxLayout;
	_pButtonDownload = new QPushButton(tr("Download"), this);
	_pButtonDownload->setObjectName("buttonDownload");
	_pButtonDownload->setIcon(Icons::get(Icons::MOVE_DOWN));
	_pButtonDownload->setEnabled(!getArchiveName().isEmpty());
	_pButtonChoose = new QPushButton(used.isEmpty() ? tr("I Already Have It...") : tr("Choose Another One..."), this);
	_pButtonChoose->setObjectName("buttonChoose");
	_pButtonChoose->setIcon(Icons::get(Icons::OPEN));
	QPushButton* pButtonCancel = new QPushButton(tr("Cancel"), this);
	pButtons->addStretch(1);
	for (QPushButton* pButton : {_pButtonDownload, _pButtonChoose, pButtonCancel})
	{
		pButtons->addWidget(pButton);
	}
	pLayout->addLayout(pButtons);
	connect(_pButtonDownload, &QPushButton::clicked, this, &LilypondDlg::download);
	connect(_pButtonChoose, &QPushButton::clicked, this, &LilypondDlg::choose);
	connect(pButtonCancel, &QPushButton::clicked, this, &QDialog::reject);
}

LilypondDlg::~LilypondDlg()
{
	if (_pReply)
	{
		_pReply->disconnect(this);
		_pReply->abort();
	}
	if (_pProcess)
	{
		_pProcess->disconnect(this);
		_pProcess->kill();
		_pProcess->waitForFinished(2000);
		QDir(QDir(Lilypond::getDownloadDir()).filePath(getFolderName())).removeRecursively(); // Not complete
	}
	if (!_archive.fileName().isEmpty())
	{
		_archive.close();
		_archive.remove();
	}
}

void LilypondDlg::setBusy(bool state)
{
	_pProgress->setVisible(state);
	_pButtonDownload->setEnabled(!state);
	_pButtonChoose->setEnabled(!state);
}

void LilypondDlg::fail(const QString& error)
{
	setBusy(false);
	_archive.close();
	_archive.remove();
	QMessageBox::critical(this, windowTitle(), error);
}

void LilypondDlg::choose()
{
#ifdef Q_OS_WIN
	const QString filter = tr("LilyPond (lilypond.exe)");
#else
	const QString filter = tr("LilyPond (lilypond)");
#endif
	const QString& path = QFileDialog::getOpenFileName(this, tr("Choose the program lilypond, in the folder bin"), QString(), filter);
	if (!path.isEmpty())
	{
		_program = path;
		accept();
	}
}

void LilypondDlg::download()
{
	const QDir dir(Lilypond::getDownloadDir());
	_archive.setFileName(dir.filePath(getArchiveName()));
	if (!dir.mkpath(".") || !_archive.open(QIODevice::WriteOnly))
	{
		fail(tr("The folder %1 can't be written.").arg(QDir::toNativeSeparators(dir.path())));
		return;
	}

	setBusy(true);
	_pProgress->setRange(0, 100);
	_pProgress->setValue(0);
	QNetworkRequest request(QUrl(QString("https://gitlab.com/lilypond/lilypond/-/releases/v%1/downloads/%2").arg(VERSION, getArchiveName())));
	request.setAttribute(QNetworkRequest::RedirectPolicyAttribute, QNetworkRequest::NoLessSafeRedirectPolicy);
	request.setTransferTimeout(30000); // Without any data
	_pReply = _pNetwork->get(request);
	connect(_pReply, &QNetworkReply::readyRead, this, [this]() {_archive.write(_pReply->readAll());});
	connect(_pReply, &QNetworkReply::downloadProgress, this, [this](qint64 received, qint64 total)
	{
		if (total>0)
		{
			_pProgress->setValue(int(received*100/total));
		}
	});
	connect(_pReply, &QNetworkReply::finished, this, [this]()
	{
		QNetworkReply* pReply = _pReply;
		_pReply = nullptr;
		pReply->deleteLater();
		_archive.write(pReply->readAll());
		if (pReply->error()!=QNetworkReply::NoError)
		{
			fail(tr("LilyPond can't be downloaded: %1").arg(pReply->errorString()));
			return;
		}
		_archive.close();
		if (_archive.error()!=QFileDevice::NoError)
		{
			fail(tr("The file can't be written: %1").arg(_archive.errorString()));
			return;
		}
		extract();
	});
}

void LilypondDlg::extract()
{
	_pProgress->setRange(0, 0);
#ifdef Q_OS_WIN
	const QString tar = QDir(qEnvironmentVariable("SystemRoot", "C:/Windows")).filePath("System32/tar.exe"); // Also reads the zip files
#else
	const QString tar = QStandardPaths::findExecutable("tar");
#endif
	_pProcess = new QProcess(this);
	_pProcess->setWorkingDirectory(Lilypond::getDownloadDir());
	const auto onEnd = [this](bool bRight)
	{
		_pProcess->deleteLater();
		_pProcess = nullptr;
		QFile marker(QDir(Lilypond::getDownloadDir()).filePath(getFolderName()+'/'+Lilypond::getDownloadMarker()));
		bRight = bRight && marker.open(QIODevice::WriteOnly) && marker.write(getArchiveName().toLatin1())>0;
		marker.close();
		if (!bRight || Lilypond().getProgram().isEmpty())
		{
			fail(tr("The downloaded file can't be opened."));
			return;
		}
		accept();
	};
	connect(_pProcess, &QProcess::finished, this, [onEnd](int exitCode, QProcess::ExitStatus status) {onEnd(status==QProcess::NormalExit && exitCode==0);});
	connect(_pProcess, &QProcess::errorOccurred, this, [onEnd](QProcess::ProcessError error)
	{
		if (error==QProcess::FailedToStart)
		{
			onEnd(false);
		}
	});
	_pProcess->start(tar, {"-xf", getArchiveName()});
}
