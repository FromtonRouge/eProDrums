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

#include "AnalysisWidget.h"
#include "GraphSubWindow.h"
#include "HitSearchWidget.h"
#include "MidiSession.h"
#include "Settings.h"
#include "SongReport.h"
#include "Songs.h"
#include "TimeBar.h"
#include "YargExport.h"
#include "YargListener.h"

#include <QtConcurrent/QtConcurrentRun>
#include <QtCore/QSignalBlocker>
#include <QtCore/QTimer>
#include <QtWidgets/QSpinBox>

#include <algorithm>

/**
 * Search of hits in the session: what MainWindow does for the button Find Hits of the tab Analysis and for an assistant.
 */
void MainWindow::createHitSearch()
{
	HitSearchForm* pForm = _pAnalysisWidget->getSearchForm();
	HitResults* pResults = _pAnalysisWidget->getHitResults();
	connect(_pAnalysisWidget, &AnalysisWidget::signalFindVisible, this, [this](bool bVisible)
	{
		if (bVisible)
		{
			updateHitSearch();
			showFoundHits();
		}
		else if (_pAnalysisWidget->getShownSuggestion().isEmpty())
		{
			_pGrapSubWindow->hideHits();
		}
	});
	connect(pForm, &HitSearchForm::signalQueryChanged, this, [this]()
	{
		updateHitSearch(); // What was played meanwhile
		showFoundHits();
	});
	connect(pResults, &HitResults::signalSelected, this, &MainWindow::showFoundHit);
	connect(pResults, &HitResults::signalClosed, this, [this]()
	{
		hideAdvice();
		if (_pAnalysisWidget->isFindVisible())
		{
			showFoundHits();
		}
	});
	_pSettings->signalKitDefined.connect([this, pResults](DrumKitMidiMap* pKit, const boost::filesystem::path&)
	{
		std::map<int, QColor> colors;
		for (const Pad::MidiDescription& description : pKit->getDescription().pads)
		{
			colors[description.type] = QColor(description.color);
		}
		pResults->setPadColors(colors);
		if (_szSessionName.isEmpty()) // Otherwise the session is replayed
		{
			QTimer::singleShot(0, this, [this]() {refreshFoundHits(false);}); // What this drum kit can't do
		}
	});
}

/**
 * Reads the session with the settings of now, for the form and for the next search.
 */
void MainWindow::updateHitSearch()
{
	const MidiSession::List& messages = _pSession->getMessages();
	const Slot::Ptr pSlot = getSelectedSlot();
	const QString& session = getSessionId();
	const bool bNew = session!=_searchSession;
	if (bNew)
	{
		_searchSession = session;
		_searchSongs.clear();
	}
	if (messages.empty() || !pSlot)
	{
		_hitSearch.clear();
	}
	else
	{
		_hitSearch.load(messages, *_pSettings->getDrumKitMidiMap(), *pSlot, SessionReplay::Settings{_pSpinBoxInputBuffer->value(), _pSettings->getMetronomeDelay(), _pSettings->getBeatOffset()});
	}

	std::vector<HitSearchForm::Part> parts;
	const SessionAnalysis* pAnalysis = getAnalysis();
	if (pAnalysis && pAnalysis->number>0)
	{
		parts.push_back(HitSearchForm::Part{pAnalysis->getName(), pAnalysis->result.begin, pAnalysis->result.end});
	}
	for (const HitSearch::Song& song : _hitSearch.getSongs())
	{
		parts.push_back(HitSearchForm::Part{QString("%1  %2").arg(HitSearch::getTimeText(song.begin), song.name.isEmpty() ? tr("New song") : song.name), song.begin, song.end});
	}
	_pAnalysisWidget->getSearchForm()->setSession(*_pSettings->getDrumKitMidiMap(), parts, bNew);
}

/// The result of the form, under it
void MainWindow::showFoundHits(const FoundHits& answer)
{
	HitResults* pResults = _pAnalysisWidget->getHitResults();
	_pGrapSubWindow->hideHits();
	const HitSearch::Query query = _pAnalysisWidget->getSearchForm()->getQuery();
	const int serial = ++_searchSerial;
	const bool bErrors = query.kind==HitSearch::YARG_ERROR;
	if (bErrors && !getUnreadSongs().empty())
	{
		pResults->setItems(HitSearch::Items(), QString(), tr("The replays of YARG are being read..."));
	}
	_pAnalysisWidget->showHitResults();
	findHits(query, [this, serial, answer](const HitSearch::Items& items, const QString& message)
	{
		if (serial==_searchSerial && _pAnalysisWidget->getShownSuggestion().isEmpty()) // Otherwise something else is displayed
		{
			_pAnalysisWidget->getHitResults()->setItems(items, QString(), _pSession->getMessages().empty() ? tr("There is nothing to search yet: play something first, or open a session.") : message);
		}
		if (answer)
		{
			answer(items, message);
		}
	});
}

void MainWindow::searchHits(const HitSearch::Query& query, const FoundHits& answer)
{
	hideAdvice();
	updateHitSearch();
	{
		const QSignalBlocker blocker(_pAnalysisWidget); // Only one search
		_pAnalysisWidget->setFindVisible(true);
	}
	_pAnalysisWidget->getSearchForm()->setQuery(query);
	dockWidgetAnalysis->show();
	dockWidgetAnalysis->raise();
	showFoundHits(answer);
}

/// @return The songs of the session with a result whose replay was not searched yet
std::vector<HitSearch::Song> MainWindow::getUnreadSongs() const
{
	std::vector<HitSearch::Song> songs;
	for (const HitSearch::Song& song : _hitSearch.getSongs())
	{
		if (song.result>=0 && _searchSongs.count(song.result)==0)
		{
			songs.push_back(song);
		}
	}
	return songs;
}

/**
 * The replays and the notes of the songs are read in another thread, once.
 */
void MainWindow::findHits(const HitSearch::Query& query, const FoundHits& answer)
{
	if (query.kind!=HitSearch::YARG_ERROR)
	{
		answer(_hitSearch.find(query), _hitSearch.getSessionProblem(query));
		return;
	}
	const std::vector<HitSearch::Song>& unread = getUnreadSongs();
	if (unread.empty())
	{
		findErrors(query, answer);
		return;
	}

	struct Play
	{
		HitSearch::Song	song;
		SongResult		result;
		SongReport		report;	///< If it is already known
	};
	std::vector<Play> plays;
	for (const HitSearch::Song& song : unread)
	{
		Play play{song, SongResult(), SongReport()};
		for (const MidiSession::Message& message : _pSession->getMessages())
		{
			if (message.time==song.result && message.status==MidiSession::STATUS_SONG && message.data1==MidiSession::SONG_RESULT)
			{
				SongResult::parse(message.text, play.result);
			}
		}
		for (const SongReport& report : _songReports)
		{
			if (YargExport::isSamePlay(report.result, play.result))
			{
				play.report = report;
			}
		}
		plays.push_back(play);
	}
	std::map<QString, QString> paths; // Of the songs, if they are known: otherwise they are searched in the folders of YARG
	for (const auto& song : _pSongs->getHistory().getData().songs)
	{
		paths[song.first] = song.second.path;
	}
	const QStringList directories = _pYargListener->getSavedDirectories();
	const QString session = _searchSession;
	const auto read = [plays, paths, directories]()
	{
		std::map<int, SessionAdvisor::Song> songs;
		const bool bAllKnown = std::all_of(plays.begin(), plays.end(), [](const Play& play) {return !play.result.isValid() || play.report.bDetailed;});
		const std::vector<SongResult>& all = bAllKnown ? std::vector<SongResult>() : SongResult::readAll(directories);
		std::vector<bool> used(all.size(), false);
		for (size_t i=plays.size(); i>0; --i) // From the last one, as in the scores: the same score twice is very rare
		{
			const Play& play = plays[i-1];
			SongReport report = play.report;
			for (size_t j=all.size(); j>0 && play.result.isValid() && !report.bDetailed; --j)
			{
				if (!used[j-1] && YargExport::isSamePlay(all[j-1], play.result))
				{
					used[j-1] = true;
					const auto itPath = paths.find(SongHistory::getSongId(all[j-1]));
					report = SongReport::create(all[j-1], itPath==paths.end() ? QString() : itPath->second);
					break;
				}
			}
			SessionAdvisor::Song& rSong = songs[play.song.result]; // Empty if it can't be read: not tried again
			if (report.bDetailed)
			{
				rSong = readPlayedSong(report);
			}
			rSong.begin = play.song.begin;
			rSong.end = play.song.result;
		}
		return songs;
	};
	QtConcurrent::run(read).then(this, [this, session, query, answer](const std::map<int, SessionAdvisor::Song>& songs)
	{
		if (session!=_searchSession || session!=getSessionId())
		{
			answer(HitSearch::Items(), tr("Another session is open now."));
			return;
		}
		_searchSongs.insert(songs.begin(), songs.end());
		updateHitSearch(); // Something can have been played meanwhile
		findErrors(query, answer);
	});
}

/// The songs are already read
void MainWindow::findErrors(const HitSearch::Query& query, const FoundHits& answer)
{
	int count = 0;
	int unknown = 0;
	HitSearch search(_hitSearch);
	for (const HitSearch::Song& song : _hitSearch.getSongs())
	{
		if (query.end>=query.begin && (song.end<query.begin || song.begin>query.end))
		{
			continue;
		}
		++count;
		const auto it = _searchSongs.find(song.result);
		unknown += song.result<0 || it==_searchSongs.end() || !search.addErrors(it->second);
	}
	QString message;
	if (count==0)
	{
		message = tr("No song of YARG in this part of the session.");
	}
	else if (unknown>0)
	{
		message = (unknown==1 ? tr("The errors of 1 song are not known") : tr("The errors of %1 songs are not known").arg(unknown))+": "+tr("it was not played until its end, its replay or its notes are not found, the settings have changed since, or eProDrums does not count it exactly as YARG.");
	}
	answer(search.find(query), message);
}

void MainWindow::showFoundHit(int index)
{
	const HitSearch::Items& items = _pAnalysisWidget->getHitResults()->getItems();
	const MidiSession::List& messages = _pSession->getMessages();
	if (index<0 || index>=int(items.size()) || messages.empty())
	{
		return;
	}
	const HitSearch::Item& item = items[index];
	showScore(false);
	_pTimeBar->setTimes(item.begin, std::max(item.begin, messages.back().time));
	_pGrapSubWindow->showHits(item.begin, item.end, item.around, item.pads, item.text);
}

/**
 * The button Show of a suggestion: all its hits are in the list, and the next one is displayed at each click.
 */
void MainWindow::showAdvice(const QString& id)
{
	const SessionAnalysis* pAnalysis = getAnalysis();
	const SessionAdvisor::Suggestion* pSuggestion = pAnalysis ? pAnalysis->result.find(id) : nullptr;
	if (!pSuggestion || pSuggestion->times.empty())
	{
		return;
	}
	HitResults* pResults = _pAnalysisWidget->getHitResults();
	if (_pAnalysisWidget->getShownSuggestion()!=id)
	{
		updateHitSearch();
		++_searchSerial;
		pResults->setItems(_hitSearch.find(*pSuggestion), pSuggestion->title, QString(), true);
		_pAnalysisWidget->showHitResults(id);
	}
	pResults->selectNext();
}

void MainWindow::hideAdvice()
{
	if (!_pAnalysisWidget->getShownSuggestion().isEmpty())
	{
		_pGrapSubWindow->hideHits();
		_pAnalysisWidget->hideHitResults();
	}
}

/// Another session, or other settings
/// @param bNew The hits which are displayed do not exist anymore
void MainWindow::refreshFoundHits(bool bNew)
{
	if (bNew)
	{
		_pGrapSubWindow->hideHits();
		_pAnalysisWidget->hideHitResults();
		_hitSearch.clear();
	}
	else if (_pAnalysisWidget->isFindVisible() && _pAnalysisWidget->getShownSuggestion().isEmpty())
	{
		// The same result stays in its frame if it still exists
		HitResults* pResults = _pAnalysisWidget->getHitResults();
		const int current = pResults->getCurrent();
		const int time = current>=0 ? pResults->getItems()[current].begin : -1;
		updateHitSearch();
		showFoundHits();
		const HitSearch::Items& items = pResults->getItems();
		for (int i=0; time>=0 && i<int(items.size()); ++i)
		{
			if (items[i].begin==time)
			{
				pResults->setCurrent(i);
				_pGrapSubWindow->frameHits(items[i].begin, items[i].end, items[i].pads, items[i].text);
				break;
			}
		}
	}
}
