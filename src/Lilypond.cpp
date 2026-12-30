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
#include "Lilypond.h"
#include "SvgText.h"

#include <QtCore/QCoreApplication>
#include <QtCore/QDir>
#include <QtCore/QFile>
#include <QtCore/QFileInfo>
#include <QtCore/QRegularExpression>
#include <QtCore/QStandardPaths>
#include <QtCore/QTemporaryDir>
#include <QtCore/QVersionNumber>

namespace
{
#ifdef Q_OS_WIN
	const char* const PROGRAM("lilypond.exe");
#else
	const char* const PROGRAM("lilypond");
#endif
	const int MAX_ERRORS(6);

	/// After the settings of the drawings: pages of the usual size, to print. The lines have the same width, so the same measures.
	/// A score which chooses its lines (\autoBreaksOff) would be on only one page: the pages stay free
	const char* const PDF_PAPER(
		"\n\\paper {\n"
		"  paper-width = 210\\mm\n"
		"  left-margin = 12\\mm\n"
		"  top-margin = 10\\mm\n"
		"  bottom-margin = 10\\mm\n"
		"  page-breaking = #ly:optimal-breaking\n"
		"}\n"
		"\nautoBreaksOff = \\autoLineBreaksOff\n");

	/// Around the settings in a score written for another program, see getDocument()
	const char* const SETTINGS_BEGIN("%% eProDrums: beginning of the settings");
	const char* const SETTINGS_END("%% eProDrums: end of the settings");

	bool write(const QString& path, const QByteArray& data)
	{
		QFile file(path);
		return file.open(QIODevice::WriteOnly) && file.write(data)==data.size();
	}

	QByteArray read(const QString& path)
	{
		QFile file(path);
		return file.open(QIODevice::ReadOnly) ? file.readAll() : QByteArray();
	}

	/// @param marker File that must be in the folder, empty if there is none
	/// @return The program in a folder lilypond-*, the last version if there are several ones
	QString findIn(const QString& directory, const QString& marker=QString())
	{
		const QDir dir(directory);
		for (const QString& name : dir.entryList({"lilypond*"}, QDir::Dirs, QDir::Name | QDir::Reversed | QDir::IgnoreCase))
		{
			if (!marker.isEmpty() && !dir.exists(name+'/'+marker))
			{
				continue;
			}
			for (const char* pBin : {"bin", "usr/bin"})
			{
				const QString path = dir.filePath(QString("%1/%2/%3").arg(name, pBin, PROGRAM));
				if (QFileInfo(path).isFile())
				{
					return path;
				}
			}
		}
		return QString();
	}

	/// The texts are above the score, as in the other scores of LilyPond. The ones of the file replace them
	QString getHeader(const QString& title, const QString& instructions)
	{
		const auto quote = [](QString text) {return '"'+text.replace('\\', "\\\\").replace('"', "\\\"")+'"';};
		QString header;
		if (!title.isEmpty())
		{
			header += "\n\\header { title = "+quote(title)+" }\n";
		}
		if (!instructions.isEmpty())
		{
			header += "\n#(set! epd-instructions "+quote(QString(instructions).replace('\n', "\n\n"))+")\n";
		}
		return header;
	}

	/// The messages for the user, without the progress of the program
	/// @param dir Temporary folder, not interesting for the user
	QString getErrors(const QString& output, const QString& dir)
	{
		static const QRegularExpression REASON("^(Unbound variable|Wrong type|Wrong number)"); // After "Guile signaled an error"
		QStringList errors;
		for (const QString& line : output.split('\n'))
		{
			if ((line.contains("error:", Qt::CaseInsensitive) || line.contains(REASON)) && errors.size()<MAX_ERRORS)
			{
				errors << line.trimmed().remove(dir+'/', Qt::CaseInsensitive);
			}
		}
		return errors.join('\n');
	}

	/// What LilyPond reads before a score: the notation of eProDrums, the texts above the score and the paper
	/// @param bPages Pages to print, not one page as high as the score
	QByteArray getSettings(const QString& title, const QString& instructions, bool bPages)
	{
		return read(":/lilypond/eprodrums.ily")+getHeader(title, instructions).toUtf8()+(bPages ? PDF_PAPER : "");
	}
}

const char* const Lilypond::OLDEST_VERSION("2.26.0");

Lilypond::Lilypond(QObject* pParent): QObject(pParent), _pProcess(nullptr), _bRetried(false)
{
	_timer.setSingleShot(true);
	connect(&_timer, &QTimer::timeout, this, [this]() {finish(Score(), tr("LilyPond takes too much time: the score is too long."));});
}

Lilypond::~Lilypond()
{
	_callback = Callback();
	cancel();
}

void Lilypond::setProgram(const QString& path)
{
	_path = path;
}

QString Lilypond::getDownloadDir()
{
	return QDir(QStandardPaths::writableLocation(QStandardPaths::AppLocalDataLocation)).filePath("lilypond");
}

QString Lilypond::getDownloadMarker()
{
	return "complete.txt";
}

QString Lilypond::getProgram() const
{
	if (!_path.isEmpty() && QFileInfo(_path).isFile())
	{
		return _path;
	}
	QString path = findIn(getDownloadDir(), getDownloadMarker());
	if (path.isEmpty())
	{
		path = QStandardPaths::findExecutable("lilypond");
	}
	for (const char* pVariable : {"ProgramFiles", "ProgramFiles(x86)"})
	{
		if (path.isEmpty() && qEnvironmentVariableIsSet(pVariable))
		{
			path = findIn(qEnvironmentVariable(pVariable));
		}
	}
	return path;
}

QString Lilypond::getVersion(const QString& program)
{
	const QString& version = SvgText::findFontDir(program).section('/', -3, -3); // share/lilypond/<version>/fonts/otf
	return QVersionNumber::fromString(version).segmentCount()>1 ? version : QString();
}

QString Lilypond::getCancelText()
{
	return tr("Cancelled.");
}

void Lilypond::cancel()
{
	if (_pProcess)
	{
		finish(Score(), getCancelText());
	}
}

void Lilypond::draw(const QString& source, const QString& title, const QString& instructions, const QString& includeDir, const Callback& callback)
{
	run(source, title, instructions, includeDir, QString(), callback);
}

void Lilypond::writePdf(const QString& source, const QString& title, const QString& instructions, const QString& includeDir, const QString& path, const FileCallback& callback)
{
	run(source, title, instructions, includeDir, path, [callback](const Score&, const QString& error) {callback(error);});
}

QString Lilypond::getDocument(const QString& source, const QString& title, const QString& instructions)
{
	const QString settings = QString::fromUtf8(getSettings(title, instructions, true));
	return QString("%1. eProDrums writes them in each score that it exports, so that LilyPond can read this file alone:\n"
			"%% the score is after them, at the end of the file. They are removed when eProDrums opens the file again.\n"
			"#(define epd-standalone #t)\n\\pointAndClickOff %% No link to this file in the document\n\n%2%3%4\n\n%5").arg(SETTINGS_BEGIN, settings, settings.endsWith('\n') ? "" : "\n", SETTINGS_END, removeSettings(source));
}

QString Lilypond::removeSettings(const QString& source)
{
	static const QRegularExpression SETTINGS(QString("^%1.*?^%2[^\n]*(\r?\n)*").arg(QRegularExpression::escape(SETTINGS_BEGIN), QRegularExpression::escape(SETTINGS_END)),
			QRegularExpression::MultilineOption | QRegularExpression::DotMatchesEverythingOption);
	return QString(source).remove(SETTINGS);
}

void Lilypond::run(const QString& source, const QString& title, const QString& instructions, const QString& includeDir, const QString& pdfPath, const Callback& callback)
{
	cancel();

	const QString& program = getProgram();
	_pDir.reset(new QTemporaryDir());
	const QDir dir(_pDir->path());
	if (program.isEmpty())
	{
		callback(Score(), tr("LilyPond is not installed."));
		return;
	}
	const QString& version = getVersion(program);
	if (!version.isEmpty() && QVersionNumber::fromString(version)<QVersionNumber::fromString(QString(OLDEST_VERSION)))
	{
		callback(Score(), tr("This version of LilyPond is too old: eProDrums needs LilyPond %1 or newer.").arg(QString(OLDEST_VERSION).section('.', 0, 1)));
		return;
	}
	if (!_pDir->isValid() || !write(dir.filePath("score.ly"), source.toUtf8()) || !write(dir.filePath("eprodrums.ily"), getSettings(title, instructions, !pdfPath.isEmpty())))
	{
		callback(Score(), tr("The temporary files can't be written."));
		return;
	}

	_source = source;
	_title = title;
	_instructions = instructions;
	_fontDir = SvgText::findFontDir(program);
	_pdfPath = pdfPath;
	_callback = callback;
	_pProcess = new QProcess(this);
	_pProcess->setWorkingDirectory(dir.path());
	_pProcess->setProcessChannelMode(QProcess::MergedChannels);
	QProcessEnvironment environment = QProcessEnvironment::systemEnvironment();
	for (const char* pVariable : {"LANG", "LC_ALL", "LANGUAGE"}) // Same messages everywhere
	{
		environment.insert(pVariable, "C");
	}
	_pProcess->setProcessEnvironment(environment);

	QStringList arguments = {pdfPath.isEmpty() ? "--svg" : "--pdf", "-dno-point-and-click", "-dinclude-settings=eprodrums.ily", "-I", QDir::fromNativeSeparators(dir.path())};
	if (!includeDir.isEmpty())
	{
		arguments << "-I" << QDir::fromNativeSeparators(includeDir);
	}
	_arguments = arguments << "-o" << "score" << "score.ly";
	_bRetried = false;
	connect(_pProcess, &QProcess::finished, this, [this](int exitCode, QProcess::ExitStatus status) {onFinished(status==QProcess::NormalExit ? exitCode : -1);});
	connect(_pProcess, &QProcess::errorOccurred, this, [this](QProcess::ProcessError error)
	{
		if (error==QProcess::FailedToStart)
		{
			finish(Score(), tr("LilyPond can't be started: %1").arg(_pProcess->errorString()));
		}
	});
	_timer.start(TIMEOUT);
	emit signalRunning(true);
	start();
}

void Lilypond::start()
{
	_pProcess->start(getProgram(), _arguments);
}

void Lilypond::onFinished(int exitCode)
{
	const QString& output = QString::fromUtf8(_pProcess->readAll());
	const QDir dir(_pDir->path());
	if (exitCode!=0)
	{
		const QString& errors = getErrors(output, QDir::fromNativeSeparators(dir.path()));
		if (errors.isEmpty() && !_bRetried)
		{
			_bRetried = true; // It can crash when several ones run at the same time
			QMetaObject::invokeMethod(_pProcess, [this]() {start();}, Qt::QueuedConnection);
			return;
		}
		finish(Score(), errors.isEmpty() ? tr("LilyPond has failed (%1).").arg(exitCode) : errors);
		return;
	}

	if (!_pdfPath.isEmpty())
	{
		QDir().mkpath(QFileInfo(_pdfPath).absolutePath());
		QFile::remove(_pdfPath);
		finish(Score(), QFile::copy(dir.filePath("score.pdf"), _pdfPath) ? QString() : tr("This file can't be written: %1").arg(QDir::toNativeSeparators(_pdfPath)));
		return;
	}

	const QByteArray& svg = read(dir.filePath("score.svg"));
	if (svg.isEmpty())
	{
		finish(Score(), tr("The score must have only one page: remove its page settings."));
		return;
	}
	Score score;
	const QString& error = score.load(SvgText::toOutlines(svg, _fontDir), read(dir.filePath("eprodrums.notes")));
	score.source = _source;
	score.title = _title;
	score.instructions = _instructions;
	score.bDrawnTexts = true;
	finish(error.isEmpty() ? score : Score(), error);
}

void Lilypond::finish(const Score& score, const QString& error)
{
	_timer.stop();
	if (_pProcess)
	{
		_pProcess->disconnect(this);
		if (_pProcess->state()!=QProcess::NotRunning)
		{
			_pProcess->kill();
			_pProcess->waitForFinished(2000); // Its folder is removed
		}
		_pProcess->deleteLater();
		_pProcess = nullptr;
	}
	_pDir.reset();

	Callback callback;
	callback.swap(_callback); // It can draw another score
	emit signalRunning(false);
	if (callback)
	{
		callback(score, error);
	}
}
