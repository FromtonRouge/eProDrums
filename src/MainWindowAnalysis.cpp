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
#include "MainWindow.h"

#include "ApplicationTools.h"
#include "Exercises.h"
#include "ExportVisit.h"
#include "MetronomeWidget.h"
#include "MidiSession.h"
#include "Settings.h"
#include "SongReport.h"
#include "YargListener.h"
#include "SlotParameter.h"
#include "TimeBar.h"

#include <QtCore/QFileInfo>
#include <QtCore/QJsonArray>
#include <QtCore/QJsonObject>
#include <QtWidgets/QApplication>
#include <QtWidgets/QMessageBox>
#include <QtWidgets/QScrollArea>
#include <QtWidgets/QSpinBox>

#include <algorithm>
#include <iostream>

namespace
{
	const size_t MAX_SONG_REPORTS(30);
	const size_t MAX_ANALYSIS_SONGS(6);	// Each one is counted again with each suggestion
}

/**
 * Analysis of the session: what MainWindow does for the tab Analysis and for an assistant.
 */
void MainWindow::createAnalysisTab()
{
	_currentAnalysis = -1;
	_analysisCount = 0;
	_analysisSerial = 0;
	_pAnalysisWidget = new AnalysisWidget(this);
	delete dockWidgetAnalysis->widget();
	QScrollArea* pScroll = new QScrollArea(dockWidgetAnalysis);
	pScroll->setFrameShape(QFrame::NoFrame);
	pScroll->setWidgetResizable(true);
	pScroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
	pScroll->setWidget(_pAnalysisWidget);
	dockWidgetAnalysis->setWidget(pScroll);
	const auto report = [this](const QString& error)
	{
		if (!error.isEmpty())
		{
			QMessageBox::warning(this, tr("Analysis"), error);
		}
	};
	connect(_pAnalysisWidget, &AnalysisWidget::signalAnalyzeRequested, this, [this](bool bWhole)
	{
		const QString& error = analyzeSession(bWhole);
		if (!error.isEmpty())
		{
			_pAnalysisWidget->setMessage(error); // With the analysis which is displayed, if there is one
		}
	});
	connect(_pAnalysisWidget, &AnalysisWidget::signalSelected, this, &MainWindow::selectAnalysis);

	// The pads from one session to the next
	const QString& padError = _padHistory.open(_pSettings->getQSettings()->value("PadHistoryFile", PadHistory::getDefaultPath()).toString());
	if (!padError.isEmpty())
	{
		std::cout << padError.toStdString() << std::endl;
	}
	_pAnalysisWidget->setPadHistory(getPadState());
	connect(_pSession, &MidiSession::signalRecorded, this, &MainWindow::recordPads);
	_pSettings->signalKitDefined.connect([this](DrumKitMidiMap*, const boost::filesystem::path&) {_pAnalysisWidget->setPadHistory(getPadState());});
	connect(_pAnalysisWidget, &AnalysisWidget::signalSongClicked, this, [this](const QString& name) {showSongMenu(QString(), name);});
	connect(_pAnalysisWidget, &AnalysisWidget::signalExerciseClicked, this, [this](const QString& name) {showExercise(QStringList(), name);});
	connect(_pAnalysisWidget, &AnalysisWidget::signalShowRequested, this, &MainWindow::showAdvice);
	connect(_pAnalysisWidget, &AnalysisWidget::signalApplyRequested, this, [this, report](const QString& id) {report(applyAdvice(id));});
	connect(_pAnalysisWidget, &AnalysisWidget::signalRevertRequested, this, [this, report](const QString& id) {report(revertAdvice(id));});
	connect(_pAnalysisWidget, &AnalysisWidget::signalIgnoreRequested, this, &MainWindow::ignoreAdvice);
	connect(_pYargListener, &YargListener::signalReport, this, [this](const SongReport& report, int play)
	{
		// Only the song which has just been played, with the same count of right notes as YARG
		if (play<0 && report.bDetailed)
		{
			_songReports.push_back(report);
			if (_songReports.size()>MAX_SONG_REPORTS)
			{
				_songReports.erase(_songReports.begin());
			}
		}
	});
}

/**
 * The results of the songs are in the session. The replay and the notes of a song are read once.
 */
std::vector<SessionAdvisor::Song> MainWindow::findAnalysisSongs(int begin, int end)
{
	std::vector<SessionAdvisor::Song> songs;
	int songTime = -1;
	for (const MidiSession::Message& message : _pSession->getMessages())
	{
		if (message.status!=MidiSession::STATUS_SONG || message.time>end)
		{
			continue;
		}
		SongResult result;
		if (message.data1!=MidiSession::SONG_RESULT)
		{
			songTime = message.time;
			continue;
		}
		if (message.time<begin || songTime<0 || !SongResult::parse(message.text, result))
		{
			continue;
		}
		const auto itReport = std::find_if(_songReports.rbegin(), _songReports.rend(), [&result](const SongReport& report)
		{
			return report.result.song==result.song && report.result.score==result.score && report.result.rightCount==result.rightCount && report.result.noteCount==result.noteCount
				&& report.result.instrument==result.instrument && report.result.difficulty==result.difficulty;
		});
		if (itReport==_songReports.rend())
		{
			continue;
		}
		const QString key = itReport->result.replayPath;
		if (_analysisSongs.count(key)==0)
		{
			SessionAdvisor::Song song;
			YargReplay replay;
			if (YargReplay::read(key, replay) && replay.speed==1 && SongChart::read(itReport->songPath, song.chart))
			{
				const SongResult& played = itReport->result;
				const YargReplay::Player* pPlayer = replay.findPlayer(played.instrument, played.difficulty, played.score, played.rightCount, played.noteCount);
				if (pPlayer)
				{
					song.name = played.song;
					song.player = *pPlayer;
					song.track = song.chart.getTrack(SongChart::Mode(itReport->mode), played.difficulty, pPlayer->bAllActivators, pPlayer->bKicks);
				}
			}
			_analysisSongs[key] = song; // Also if it can't be read: not tried again
		}
		SessionAdvisor::Song song = _analysisSongs[key];
		if (!song.player.hits.empty())
		{
			song.begin = songTime;
			song.end = message.time;
			songs.push_back(song);
		}
	}
	if (songs.size()>MAX_ANALYSIS_SONGS)
	{
		songs.erase(songs.begin(), songs.end()-MAX_ANALYSIS_SONGS); // The last ones
	}
	return songs;
}

QString MainWindow::getSessionId() const
{
	const MidiSession::List& messages = _pSession->getMessages();
	return messages.empty() ? QString() : QString("%1/%2/%3/%4").arg(messages.front().time).arg(messages.front().status).arg(messages.front().data1).arg(messages.front().data2);
}

/**
 * Another session has its own analyses: the marks of the previous one are not at the right place in the graph.
 */
void MainWindow::forgetAnalyses(bool bNew)
{
	const MidiSession::List& messages = _pSession->getMessages();
	if (!_analyses.empty() && (bNew || getSessionId()!=_analysisSession || messages.empty() || _analyses.back().result.end>messages.back().time))
	{
		_analyses.clear();
		_analysisCount = 0;
		_currentAnalysis = -1;
		_shownAdvice.clear();
		updateAnalyses();
	}
}

SessionAnalysis* MainWindow::getAnalysis()
{
	return _currentAnalysis>=0 && _currentAnalysis<int(_analyses.size()) ? &_analyses[_currentAnalysis] : nullptr;
}

/**
 * The hits are played again with the settings of the moment of the analysis: the result does not change when a suggestion is applied.
 */
SessionAdvisor::Result MainWindow::runAdvisor(const SessionAnalysis& analysis, int begin, int end)
{
	SessionAdvisor::Input input;
	input.messages = _pSession->getMessages();
	input.begin = begin;
	input.end = end;
	input.pKit = analysis.pKit.get();
	input.pSlot = analysis.pSlotCopy;
	input.settings = analysis.settings;
	for (const std::pair<QString, ExerciseTake>& take : _pExercises->getPlayedTakes())
	{
		input.exercises.push_back(SessionAdvisor::Exercise{take.first, take.second});
	}
	input.ignored = _ignoredAdvice;
	input.start = _pSession->getDate(0);
	QApplication::setOverrideCursor(Qt::WaitCursor);
	input.songs = findAnalysisSongs(begin, end);
	const SessionAdvisor::Result& result = SessionAdvisor::analyze(input);
	QApplication::restoreOverrideCursor();
	return result;
}

QString MainWindow::getKitName() const
{
	return QFileInfo(QString::fromStdString(_pSettings->getDrumKitConfigPath().generic_string())).completeBaseName();
}

PadHistory::State MainWindow::getPadState(const QString& kit) const
{
	// The sessions of an export were played with the drum kit of its user
	return _padHistory.getState(!kit.isEmpty() ? kit : ExportVisit::isActive() ? QString() : getKitName());
}

void MainWindow::recordPads(const QString& recordingPath)
{
	const MidiSession::List& messages = _pSession->getMessages();
	const Slot::Ptr pSlot = getSelectedSlot();
	if (messages.empty() || !pSlot || ExportVisit::isActive()) // The sessions of an export were not played here
	{
		return;
	}
	const DrumKitMidiMap kit(*_pSettings->getDrumKitMidiMap());
	SessionAdvisor::Input input;
	input.messages = messages;
	input.begin = messages.front().time;
	input.end = messages.back().time;
	input.pKit = &kit;
	input.pSlot.reset(new Slot(*pSlot));
	input.settings = SessionReplay::Settings{_pSpinBoxInputBuffer->value(), _pSettings->getMetronomeDelay(), _pSettings->getBeatOffset()};
	input.start = _pSession->getDate(0);

	PadHistory::Session session;
	session.id = QFileInfo(recordingPath).fileName();
	session.date = input.start.isValid() ? input.start : QDateTime::currentDateTime();
	session.kit = getKitName();
	session.duration = (input.end-input.begin)/1000;
	for (const SessionAdvisor::PadCount& count : SessionAdvisor::measure(input))
	{
		PadHistory::Pad pad;
		pad.trigger = count.trigger;
		pad.hits = count.hits;
		pad.doubleHits = count.doubleHits;
		pad.weakHits = count.weakHits;
		pad.clipped = count.clipped;
		session.pads.push_back(pad);
	}
	if (session.pads.empty())
	{
		return;
	}
	const QString& error = _padHistory.record(session);
	if (!error.isEmpty())
	{
		std::cout << "The history of the pads is not written: " << error.toStdString() << std::endl;
	}
	_pAnalysisWidget->setPadHistory(getPadState());
}

QString MainWindow::analyzeSession(bool bWhole)
{
	const MidiSession::List& messages = _pSession->getMessages();
	const Slot::Ptr pSlot = getSelectedSlot();
	if (messages.empty() || !pSlot)
	{
		return tr("There is nothing to analyze yet: play something first, or open a session.");
	}

	forgetAnalyses(false);
	_analysisSession = getSessionId();
	int begin = messages.front().time;
	const SessionAnalysis* pPrevious = nullptr;
	for (const SessionAnalysis& analysis : _analyses)
	{
		if (!bWhole && analysis.number>0)
		{
			pPrevious = &analysis;
			begin = analysis.result.end+1; // The last message is not counted twice
		}
	}
	const int end = messages.back().time;
	if (end<begin)
	{
		_currentAnalysis = _analyses.empty() ? -1 : int(_analyses.size())-1;
		updateAnalyses();
		return tr("Nothing was played since the last analysis.");
	}

	SessionAnalysis analysis;
	analysis.serial = ++_analysisSerial;
	analysis.time = QTime::currentTime();
	analysis.previous = pPrevious ? pPrevious->number : 0;
	analysis.pKit.reset(new DrumKitMidiMap(*_pSettings->getDrumKitMidiMap()));
	analysis.pSlot = pSlot;
	analysis.pSlotCopy.reset(new Slot(*pSlot));
	analysis.settings = SessionReplay::Settings{_pSpinBoxInputBuffer->value(), _pSettings->getMetronomeDelay(), _pSettings->getBeatOffset()};
	analysis.result = runAdvisor(analysis, begin, end);

	// What the applied suggestions of the previous analysis have given
	if (pPrevious)
	{
		const QString arrow(QChar(0x2192));
		for (const SessionAdvisor::Suggestion& suggestion : pPrevious->result.suggestions)
		{
			if (!pPrevious->isApplied(suggestion.id))
			{
				continue;
			}
			const bool bCounted = suggestion.id!="late_hits" && suggestion.id!="beat_offset";
			if (suggestion.id=="hihat" && analysis.result.references.empty())
			{
				continue; // Only the exercises say it
			}
			const auto it = analysis.result.counts.find(suggestion.id);
			const int now = it==analysis.result.counts.end() ? 0 : it->second;
			const bool bGone = bCounted ? now==0 : analysis.result.find(suggestion.id)==nullptr;
			QString line = QString("<b>%1</b>").arg(suggestion.title.toHtmlEscaped());
			if (bCounted)
			{
				line += QString(": %1 %2 %3").arg(suggestion.count).arg(arrow).arg(now);
			}
			analysis.comparisons << line+". "+(bGone ? tr("The setting applied after the previous analysis works.") : bCounted && now<suggestion.count ? tr("Better, but not gone.") : tr("Still there."));
		}
	}

	if (bWhole)
	{
		// Only one for the whole session
		_analyses.erase(std::remove_if(_analyses.begin(), _analyses.end(), [](const SessionAnalysis& other) {return other.number==0;}), _analyses.end());
	}
	else
	{
		analysis.number = ++_analysisCount;
	}
	_analyses.push_back(analysis);
	_currentAnalysis = int(_analyses.size())-1;
	_shownAdvice.clear();
	updateAnalyses();
	dockWidgetAnalysis->show();
	dockWidgetAnalysis->raise();
	return QString();
}

void MainWindow::selectAnalysis(int index)
{
	_currentAnalysis = index;
	SessionAnalysis* pAnalysis = getAnalysis();
	if (pAnalysis && pAnalysis->bStale)
	{
		pAnalysis->result = runAdvisor(*pAnalysis, pAnalysis->result.begin, pAnalysis->result.end);
		pAnalysis->bStale = false;
	}
	updateAnalyses();
}

void MainWindow::updateAnalyses()
{
	_pAnalysisWidget->setAnalyses(_analyses, _currentAnalysis);
	std::vector<std::pair<int, QString>> marks;
	for (const SessionAnalysis& analysis : _analyses)
	{
		if (analysis.number>0)
		{
			marks.push_back(std::make_pair(analysis.result.end, QString("%1 %2 %3").arg(analysis.getName(), QString(QChar(0xB7)), analysis.time.toString("HH:mm"))));
		}
	}
	const SessionAnalysis* pAnalysis = getAnalysis();
	_pGrapSubWindow->setAnalyses(marks, pAnalysis ? pAnalysis->result.begin : 0, pAnalysis ? pAnalysis->result.end : 0);
	const int count = pAnalysis ? int(pAnalysis->getWaiting().size()) : 0;
	dockWidgetAnalysis->setWindowTitle(count>0 ? tr("Analysis (%1)").arg(count) : tr("Analysis"));
}

QString MainWindow::applyChanges(const SessionAdvisor::Changes& changes, const Slot::Ptr& pSlot)
{
	// The slot of the analysis can have been removed since
	bool bSlot = false;
	for (int row=0; row<_pSlotItemModel->rowCount(); ++row)
	{
		bSlot = bSlot || _pSlotItemModel->index(row, 0).data(SlotItemModel::SLOT_ROLE).value<Slot::Ptr>()==pSlot;
	}
	const bool bSlotChange = std::any_of(changes.begin(), changes.end(), [](const SessionAdvisor::Change& change) {return change.target==SessionAdvisor::Change::SLOT;});
	if (bSlotChange && !bSlot)
	{
		return tr("The slot of this analysis does not exist anymore.");
	}

	// The triggers first: their file can be refused, and nothing must be half changed
	std::map<QString, QJsonObject> triggers;
	for (const SessionAdvisor::Change& change : changes)
	{
		if (change.target==SessionAdvisor::Change::TRIGGER)
		{
			QJsonObject& rTrigger = triggers[change.name];
			rTrigger["trigger"] = change.name;
			rTrigger[change.key] = change.after;
		}
	}
	if (!triggers.empty())
	{
		QJsonArray list;
		for (const auto& trigger : triggers)
		{
			list.append(trigger.second);
		}
		const QString& error = _pTools->applyKit(QJsonObject{{"triggers", list}});
		if (!error.isEmpty())
		{
			return error;
		}
	}

	std::vector<std::pair<AnyProperty::Ptr, AnyProperty::Value>> slotChanges;
	const SlotParameter::List& parameters = SlotParameter::getAll(*pSlot);
	for (const SessionAdvisor::Change& change : changes)
	{
		const SlotParameter* pParameter = change.target==SessionAdvisor::Change::SLOT ? SlotParameter::find(parameters, change.name) : nullptr;
		AnyProperty::Value value;
		if (pParameter && pParameter->convert(change.after, value).isEmpty())
		{
			slotChanges.push_back(std::make_pair(pParameter->pProperty, value));
		}
		else if (change.target==SessionAdvisor::Change::METRONOME_DELAY)
		{
			_pMetronomeWidget->setOptions(change.after.toInt(), _pSettings->isMetronomeStopped());
			_pSettings->setMetronomeDelay(change.after.toInt());
		}
		else if (change.target==SessionAdvisor::Change::BEAT_OFFSET)
		{
			_pSettings->setBeatOffset(change.after.toInt());
		}
	}
	if (!slotChanges.empty())
	{
		applySettings(pSlot, slotChanges);
	}
	return QString();
}

QString MainWindow::applyAdvice(const QString& id)
{
	SessionAnalysis* pAnalysis = getAnalysis();
	if (!pAnalysis)
	{
		return tr("There is no analysis.");
	}
	std::vector<const SessionAdvisor::Suggestion*> suggestions = pAnalysis->getWaiting();
	if (!id.isEmpty())
	{
		const SessionAdvisor::Suggestion* pSuggestion = pAnalysis->result.find(id);
		suggestions.clear();
		if (pSuggestion && !pSuggestion->changes.empty() && !pAnalysis->isApplied(id))
		{
			suggestions.push_back(pSuggestion);
		}
	}
	SessionAdvisor::Changes changes;
	for (const SessionAdvisor::Suggestion* pSuggestion : suggestions)
	{
		changes.insert(changes.end(), pSuggestion->changes.begin(), pSuggestion->changes.end());
	}
	if (changes.empty())
	{
		return tr("This suggestion is already applied, or it has no setting.");
	}
	const QString& error = applyChanges(changes, pAnalysis->pSlot);
	if (!error.isEmpty())
	{
		return error;
	}
	for (const SessionAdvisor::Suggestion* pSuggestion : suggestions)
	{
		SessionAdvisor::Changes previous = pSuggestion->changes;
		for (SessionAdvisor::Change& rChange : previous)
		{
			std::swap(rChange.before, rChange.after);
			std::swap(rChange.beforeText, rChange.afterText);
		}
		pAnalysis->applied[pSuggestion->id] = previous;
	}
	updateAnalyses();
	return QString();
}

QString MainWindow::revertAdvice(const QString& id)
{
	SessionAnalysis* pAnalysis = getAnalysis();
	const auto it = pAnalysis ? pAnalysis->applied.find(id) : std::map<QString, SessionAdvisor::Changes>::iterator();
	if (!pAnalysis || it==pAnalysis->applied.end())
	{
		return tr("This suggestion is not applied.");
	}
	const QString& error = applyChanges(it->second, pAnalysis->pSlot);
	if (error.isEmpty())
	{
		pAnalysis->applied.erase(it);
		updateAnalyses();
	}
	return error;
}

/**
 * All the analyses forget the suggestion: the result of all the changes is computed again without it.
 */
void MainWindow::ignoreAdvice(const QString& id, bool bIgnored)
{
	_ignoredAdvice.removeAll(id);
	if (bIgnored)
	{
		_ignoredAdvice << id;
	}
	for (size_t i=0; i<_analyses.size(); ++i)
	{
		SessionAnalysis& rAnalysis = _analyses[i];
		if (int(i)==_currentAnalysis)
		{
			rAnalysis.result = runAdvisor(rAnalysis, rAnalysis.result.begin, rAnalysis.result.end);
			rAnalysis.bStale = false;
			continue;
		}
		// Not in its Apply All at once, the result of all its changes when it is displayed
		for (SessionAdvisor::Suggestion& rSuggestion : rAnalysis.result.suggestions)
		{
			if (rSuggestion.id==id && rSuggestion.bIgnored!=bIgnored)
			{
				rSuggestion.bIgnored = bIgnored;
				rAnalysis.bStale = true;
			}
		}
	}
	updateAnalyses();
}

void MainWindow::showAdvice(const QString& id)
{
	const SessionAnalysis* pAnalysis = getAnalysis();
	const SessionAdvisor::Suggestion* pSuggestion = pAnalysis ? pAnalysis->result.find(id) : nullptr;
	if (!pSuggestion || pSuggestion->times.empty())
	{
		return;
	}
	int& rNext = _shownAdvice[id];
	const int time = pSuggestion->times[rNext%pSuggestion->times.size()];
	++rNext;
	showScore(false);
	const MidiSession::List& messages = _pSession->getMessages();
	_pTimeBar->setTimes(time, std::max(time, messages.empty() ? 0 : messages.back().time));
	_pGrapSubWindow->showMoment(time);
}
