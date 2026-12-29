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

#include "Score.h"

#include <QtCore/QElapsedTimer>
#include <QtCore/QObject>
#include <QtCore/QProcess>
#include <QtCore/QTimer>

#include <functional>
#include <memory>

class QTemporaryDir;

/**
 * Draws the scores with LilyPond, which is another program: it can be missing.
 */
class Lilypond : public QObject
{
	Q_OBJECT

signals:
	void signalRunning(bool);

public:
	/// @param error Empty if the score is drawn
	typedef std::function<void(const Score& score, const QString& error)> Callback;

	explicit Lilypond(QObject* pParent=nullptr);
	virtual ~Lilypond();

	/// @param path Chosen by the user, empty to only search in the usual places
	void setProgram(const QString& path);

	/// @return Empty if LilyPond is not found
	QString getProgram() const;

	/// The older versions are not used: the notation is not complete
	static const char* const OLDEST_VERSION;

	/// @return For example "2.26.0", empty if it is not known
	static QString getVersion(const QString& program);

	/// Folder where eProDrums can put LilyPond
	static QString getDownloadDir();

	/// File in the folder of a downloaded LilyPond when all its files are there: the extraction can be interrupted
	static QString getDownloadMarker();

	bool isRunning() const {return _pProcess!=nullptr;}

	/**
	 * The previous drawing is cancelled if it is not finished: its callback receives an error.
	 * @param includeDir Folder of the file, empty if there is none
	 */
	void draw(const QString& source, const QString& title, const QString& instructions, const QString& includeDir, const Callback& callback);
	void cancel();

	/// @param error Empty if the file is written
	typedef std::function<void(const QString& error)> FileCallback;

	/**
	 * Writes the score as a PDF document, with pages to print. As draw(), only one at a time.
	 * @param path File to write, replaced if it exists
	 */
	void writePdf(const QString& source, const QString& title, const QString& instructions, const QString& includeDir, const QString& path, const FileCallback& callback);

	/**
	 * Text of a score for another program: LilyPond reads it alone, and draws it as writePdf() does. The settings of eProDrums
	 * (notation, legend, title and instructions, pages) are written before the score, between two lines that removeSettings() knows.
	 */
	static QString getDocument(const QString& source, const QString& title, const QString& instructions);

	/// @return The text without the settings of getDocument(): eProDrums gives its own ones to LilyPond, and they are never read from a file
	static QString removeSettings(const QString& source);

	/// Error message of a cancelled drawing
	static QString getCancelText();

private:
	void run(const QString& source, const QString& title, const QString& instructions, const QString& includeDir, const QString& pdfPath, const Callback& callback);
	void start();
	void onFinished(int exitCode);
	void finish(const Score& score, const QString& error);

	static const int TIMEOUT = 120000; ///< In ms

private:
	QString							_path;
	QString							_source;
	QString							_title;
	QString							_instructions;
	QString							_fontDir;
	QString							_pdfPath;	///< Empty for a drawing
	Callback						_callback;
	std::unique_ptr<QTemporaryDir>	_pDir;
	QProcess*						_pProcess;
	QStringList						_arguments;
	bool							_bRetried;
	QTimer							_timer;
};
