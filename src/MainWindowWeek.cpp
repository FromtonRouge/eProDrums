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
#include "ObjectiveDlg.h"
#include "SongAnalysis.h"
#include "Players.h"
#include "RankingWidget.h"
#include "Songs.h"
#include "SongsWidget.h"
#include "WeekWidget.h"

#include <QtCore/QTimer>
#include <QtGui/QCursor>
#include <QtWidgets/QMenu>
#include <QtWidgets/QMessageBox>
#include <QtWidgets/QScrollArea>

#include <algorithm>

/**
 * Tab Progress: it is only computed when it is displayed, the patterns of all the songs are compared.
 */
void MainWindow::createWeekTab()
{
	_weekPeriod = WeekReport::WEEK;
	_weeksAgo = 0;
	_bWeekDirty = true;
	_pWeekWidget = new WeekWidget(_pExercises->getPlayers(), this);
	delete dockWidgetWeek->widget();
	QScrollArea* pScroll = new QScrollArea(dockWidgetWeek);
	pScroll->setFrameShape(QFrame::NoFrame);
	pScroll->setWidgetResizable(true);
	pScroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
	pScroll->setWidget(_pWeekWidget);
	dockWidgetWeek->setWidget(pScroll);
	connect(_pWeekWidget, &WeekWidget::signalRequested, this, [this](int period, int ago, const QString& kit)
	{
		_weekPeriod = period;
		_weeksAgo = ago;
		_weekKit = kit;
		updateWeek();
	});
	connect(_pWeekWidget, &WeekWidget::signalSongClicked, this, [this](const QString& songId)
	{
		QMenu menu;
		menu.setObjectName("menuWeekSong");
		_pSongs->getWidget()->fillSongMenu(&menu, songId);
		menu.addSeparator();
		menu.addAction(tr("Show in Songs"), this, [this, songId]()
		{
			showSongs();
			_pSongs->getWidget()->showInList(songId);
		})->setObjectName("actionShowInSongs");
		menu.exec(QCursor::pos());
	});
	connect(dockWidgetWeek, &QDockWidget::visibilityChanged, this, [this](bool bVisible)
	{
		if (!bVisible)
		{
			return;
		}

		// Later: Qt also says it while the docks are moved, when the tab is still behind another one
		QTimer::singleShot(0, this, [this]()
		{
			if (_pWeekWidget->isVisible())
			{
				_pSongs->use(); // The songs of YARG are read the first time
				if (_bWeekDirty)
				{
					updateWeek();
				}
			}
		});
	});
	const auto onChanged = [this]()
	{
		_bWeekDirty = true;
		if (_pWeekWidget->isVisible())
		{
			updateWeek();
		}
	};
	connect(&_pSongs->getHistory(), &SongHistory::signalChanged, this, onChanged);
	connect(_pExercises, &Exercises::signalAttemptRecorded, this, onChanged);
	connect(&_pExercises->getPlayers(), &Players::signalChanged, this, onChanged);
	connect(_pExercises, &Exercises::signalObjectivesChanged, this, [this, onChanged]()
	{
		onChanged();
		statusbar->showMessage(tr("Your objectives are in the tab Progress"), 8000);
	});
	connect(_pWeekWidget, &WeekWidget::signalObjectiveRemoved, this, [this](qint64 id)
	{
		const QString& error = _pExercises->removeObjective(id);
		if (!error.isEmpty())
		{
			QMessageBox::critical(this, tr("Objective"), error);
		}
	});
	connect(_pSongs, &Songs::signalObjectiveRequested, this, &MainWindow::chooseSongObjective);
}

TechniqueSpeed::Report MainWindow::createSpeedReport(const WeekReport& report) const
{
	// The songs: computed again only when they change
	const SongHistory& history = _pSongs->getHistory();
	const SongHistory::Data& data = history.getData();
	if (_speedRevision!=history.getRevision())
	{
		_speedRevision = history.getRevision();
		_songSpeedPlays.clear();
		_songSpeeds.clear();
		for (const SongHistory::Play& play : data.plays)
		{
			if (play.bRead)
			{
				_songSpeedPlays.push_back(TechniqueSpeed::Play{play.result.date.date(), play.kit, TechniqueSpeed::fromBeats(play.beats)});
			}
		}
		for (const auto& song : data.songs)
		{
			if (song.second.hasNotes())
			{
				_songSpeeds[song.first] = TechniqueSpeed::getSongSpeeds(song.second.beats);
			}
		}
	}

	// The exercises: every attempt, also the bars played alone
	TechniqueSpeed::Plays plays = _songSpeedPlays;
	const Statistics& statistics = _pExercises->getStatistics();
	std::map<qint64, size_t> indexes;
	for (const Statistics::Attempt& attempt : statistics.getAttempts())
	{
		indexes[attempt.id] = plays.size();
		plays.push_back(TechniqueSpeed::Play{attempt.date.date(), attempt.kit, std::vector<Statistics::Speed>()});
	}
	for (const Statistics::AttemptSpeed& speed : statistics.getSpeeds())
	{
		const auto it = indexes.find(speed.attempt);
		if (it!=indexes.end())
		{
			plays[it->second].speeds.push_back(speed.speed);
		}
	}

	std::vector<std::pair<QDate, QDate>> periods;
	for (const WeekReport::Bucket& bucket : report.curveBuckets)
	{
		periods.emplace_back(bucket.first, bucket.last);
	}
	const QDate last = report.last.isValid() ? report.last : QDate::currentDate();
	const QDate first = report.first.isValid() ? report.first : last;
	return TechniqueSpeed::create(plays, first, last, report.kit, periods, &data, &_songSpeeds);
}

std::vector<Objective::State> MainWindow::getObjectiveStates()
{
	const SongHistory& history = _pSongs->getHistory();
	const QDate today = QDate::currentDate();
	std::vector<Objective::State> states;
	for (const Objective::Item& item : _pExercises->getObjectives())
	{
		Objective::State state = item.kind==Objective::SONG ? Objective::getSongState(item, history.getData())
			: Objective::getExerciseState(item, _pExercises->countDone(item.exercises), today);
		if (item.kind==Objective::SONG && !history.isRead() && !state.bReached)
		{
			state.detail = tr("%1, the songs of YARG are not read yet").arg(item.getTarget());
		}
		// When the player changes, the songs can still be the ones of the player before
		if (state.bReached && !item.reached.isValid() && history.getPlayer()==_pExercises->getPlayers().getCurrent())
		{
			state.item.reached = state.day.isValid() ? state.day : today;
			_pExercises->setObjectiveReached(item.id, state.item.reached);
		}
		states.push_back(state);
	}
	return states;
}

QString MainWindow::addSongObjective(const QString& songId, int percent, Objective::Item* pItem)
{
	const SongHistory::Song* pSong = _pSongs->getHistory().getData().find(songId);
	if (!pSong)
	{
		return tr("This song is not in the folders of YARG.");
	}
	Objective::Item item;
	item.kind = Objective::SONG;
	item.songId = songId;
	item.name = pSong->getName();
	item.percent = percent;
	const QString& error = _pExercises->addObjective(item);
	if (pItem)
	{
		*pItem = item;
	}
	return error;
}

void MainWindow::chooseSongObjective(const QString& songId)
{
	const SongHistory::Data& data = _pSongs->getHistory().getData();
	const SongHistory::Song* pSong = data.find(songId);
	if (!pSong)
	{
		return;
	}

	// One percent more than the best result, or a full combo when it is near
	Objective::Item item;
	item.kind = Objective::SONG;
	item.songId = songId;
	item.name = pSong->getName();
	item.percent = Objective::MAX_PERCENT;
	const Objective::State state = Objective::getSongState(item, data);
	const QString best = state.percent>0 ? state.value : QString();
	const int proposed = std::min(int(Objective::MAX_PERCENT), std::max(int(Objective::MIN_PERCENT), state.percent>0 ? state.percent+1 : 90));
	ObjectiveDlg dialog(pSong->getName(), best, proposed, this);
	if (dialog.exec()==QDialog::Accepted)
	{
		const QString& error = addSongObjective(songId, dialog.getPercent());
		if (!error.isEmpty())
		{
			QMessageBox::critical(this, tr("Objective"), error);
		}
	}
}

WeekReport MainWindow::createWeekReport(int period, int ago, const QString& kit) const
{
	return WeekReport::create(_pSongs->getHistory().getData(), _pExercises->getStatistics().getAttempts(), QDate::currentDate(), WeekReport::Period(period), ago, kit);
}

QStringList MainWindow::getWeekKits() const
{
	QStringList kits = _pSongs->getHistory().getKits();
	for (const Statistics::Attempt& attempt : _pExercises->getStatistics().getAttempts())
	{
		if (!attempt.kit.isEmpty() && !kits.contains(attempt.kit))
		{
			kits << attempt.kit;
		}
	}
	kits.sort(Qt::CaseInsensitive);
	return kits;
}

void MainWindow::updateWeek()
{
	_bWeekDirty = false;
	const QStringList kits = getWeekKits();
	_weekKit = kits.contains(_weekKit) ? _weekKit : QString(); // Another player does not always have the same drum kits
	const WeekReport report = createWeekReport(_weekPeriod, _weeksAgo, _weekKit);
	_pWeekWidget->setReport(report, kits, _pSongs->getHistory().isRead());
	_pWeekWidget->setSpeeds(createSpeedReport(report));
	_pWeekWidget->setObjectives(getObjectiveStates());
	const Players& players = _pExercises->getPlayers();
	_pWeekWidget->setRankingVisible(players.isSeveral() && players.isRanking());
	if (_pWeekWidget->isRankingShown())
	{
		_pWeekWidget->getRankingWidget()->setRanking(createRanking(_weekPeriod, _weeksAgo));
	}
}
