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
#include "Rehearsal.h"
#include "RehearsalSheet.h"
#include "RehearsalView.h"
#include "SongCovers.h"
#include "SongScore.h"
#include "Songs.h"
#include "SongsWidget.h"

#include <QtPrintSupport/QPrintDialog>
#include <QtPrintSupport/QPrinter>
#include <QtWidgets/QMessageBox>

void MainWindow::createRehearsal()
{
	Rehearsal::Environment environment;
	environment.pExercises = _pExercises;
	environment.pHistory = &_pSongs->getHistory();
	environment.pMixer = _pSoundMixer;
	environment.findSongPath = [this](const QString& songId) {return _pSongs->findSongPath(songId);};
	environment.createScore = [this](const QString& songId, SongPassage::Exercise& rExercise, QString& rName)
	{
		const SongReport report = _pSongs->createReport(songId);
		QString error;
		const std::vector<SongPassage::Exercise>& exercises = SongScore::createExercises(report, &error);
		if (!exercises.empty())
		{
			_pSongs->rememberSongPath(report);
			rExercise = exercises.front();
			rName = report.result.song;
		}
		return error;
	};
	environment.showFullScreen = [this]()
	{
		if (!isFullScreenScore())
		{
			showFullScreenScore(true, true);
		}
	};
	_pRehearsal = new Rehearsal(environment, this);
	_pSongs->getWidget()->getSongKey = [this](const QString& songId) {return _pExercises->getSongKey(songId);};
	connect(_pSongs->getWidget(), &SongsWidget::signalSongKey, _pExercises, &Exercises::setSongKey);
	connect(_pExercises, &Exercises::signalKeyChanged, _pSongs->getWidget(), &SongsWidget::updateSetlists);
	_pRehearsal->getView()->getCover = [this](const QString& songId, int size) {return _pSongs->getCovers().get(_pSongs->findSongPath(songId), size);};
	connect(&_pSongs->getCovers(), &SongCovers::signalLoaded, _pRehearsal->getView(), &RehearsalView::updateContent);
	connect(_pRehearsal, &Rehearsal::signalChanged, this, [this]()
	{
		if (!_pRehearsal->isActive() && _bRehearsing)
		{
			showFullScreenScore(false);
		}
		_bRehearsing = _pRehearsal->isActive();
	});
	connect(_pSongs->getWidget(), &SongsWidget::signalRehearse, this, [this](const QString& setlistId, int index)
	{
		const QString& error = startRehearsal(setlistId, index);
		if (!error.isEmpty())
		{
			QMessageBox::warning(this, tr("Rehearsal"), error);
		}
	});
	connect(_pSongs->getWidget(), &SongsWidget::signalPrintRehearsal, this, [this](const QString& setlistId)
	{
		const SongHistory::Setlist* pSetlist = _pSongs->getHistory().findSetlist(setlistId);
		if (!pSetlist)
		{
			return;
		}
		const QString html = createRehearsalSheet(*pSetlist);
		QPrinter printer(QPrinter::HighResolution);
		printer.setPageMargins(QMarginsF(15, 15, 15, 15), QPageLayout::Millimeter);
		printer.setDocName(pSetlist->name);
		QPrintDialog dialog(&printer, this);
		if (dialog.exec()==QDialog::Accepted)
		{
			RehearsalSheet::print(html, printer);
		}
	});
}

QString MainWindow::createRehearsalSheet(const SongHistory::Setlist& setlist) const
{
	return RehearsalSheet::createHtml(setlist, [this](const QString& songId) {return _pExercises->getSongKey(songId);});
}

/// @return Error message, empty if the song is presented, or if the songs are read before
QString MainWindow::startRehearsal(const QString& setlistId, int index, bool bFullScreen)
{
	if (!_pExercises->findLilypond())
	{
		return tr("The scores are drawn by LilyPond, which is not on this computer.");
	}
	const auto start = [this, setlistId, index, bFullScreen]()
	{
		dockWidgetExercises->show();
		showScore(true);
		return _pRehearsal->start(setlistId, index, bFullScreen);
	};
	if (_pSongs->getHistory().isRead())
	{
		return start();
	}
	useSongs([this, start]()
	{
		const QString& error = start();
		if (!error.isEmpty())
		{
			statusbar->showMessage(error);
		}
	});
	return QString();
}
