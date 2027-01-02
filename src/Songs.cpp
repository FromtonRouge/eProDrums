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

#include "Songs.h"
#include "DrumSamples.h"
#include "Exercises.h"
#include "HistoryImport.h"
#include "PatternsWidget.h"
#include "SongInfo.h"
#include "SongWidget.h"
#include "SongsWidget.h"
#include "YargCareers.h"
#include "YargExerciseDlg.h"
#include "YargListener.h"
#include "YargPlaylist.h"

#include <QtCore/QDir>
#include <QtCore/QEvent>
#include <QtCore/QFileInfo>
#include <QtCore/QPointer>
#include <QtWidgets/QLabel>
#include <QtCore/QRandomGenerator>
#include <QtCore/QSettings>
#include <QtCore/QStandardPaths>
#include <QtCore/QTimer>
#include <QtConcurrent/QtConcurrentRun>

#include <algorithm>
#include <cmath>
#include <iostream>

const char* const Songs::SIMPLE_SOUNDS = "simple";
const char* const Songs::PLUGIN_SOUNDS = "plugin";

Songs::Songs(YargListener* pListener, Exercises* pExercises, SongWidget* pSongWidget, const std::function<QString()>& getKitName, QWidget* pParent):QObject(pParent),
	_pListener(pListener),
	_pExercises(pExercises),
	_pSongWidget(pSongWidget),
	_getKitName(getKitName),
	_pYargCareers(nullptr),
	_pWidget(nullptr),
	_pTab(nullptr),
	_exerciseCount(-1),
	_bUsed(false),
	_revision(-1),
	_profileKey(-1, QString())
{
	_filter.kind = SongAnalysis::ALL;
	const QString path = QSettings().value("SongHistoryFile").toString();
	const QString& error = _history.open(path.isEmpty() ? SongHistory::getDefaultPath() : path);
	if (!error.isEmpty())
	{
		std::cout << error.toStdString() << std::endl; // The results are displayed, but they are read again each time
	}
	_pListener->setImportDirectory(_history.getImportDirectory());
	connect(&_history, &SongHistory::signalChanged, this, [this]()
	{
		if (_revision!=_history.getRevision())
		{
			_revision = _history.getRevision();
			_patternsDate = QDate();
		}
		emit signalChanged();
		if (_history.isRead())
		{
			resolveProfiles();
		}
	});
	updatePlayer();
	connect(&getPlayers(), &Players::signalPlayer, this, &Songs::updatePlayer);
	connect(&getPlayers(), &Players::signalChanged, this, &Songs::updatePlayer);
	connect(&_history, &SongHistory::signalProgress, this, &Songs::signalProgress);
	connect(_pExercises, &Exercises::signalPlayInYarg, this, [this](const std::vector<int>& ids) {showExerciseWindow(ids, false);});
	connect(_pListener, &YargListener::signalResult, this, [this](const SongResult& result)
	{
		_pTab->showReport();
		_history.setKit(result, _getKitName());
		const SongHistory::Setlist* pSetlist = _history.findSetlist(_history.onResult(result));
		if (pSetlist)
		{
			SongHistory::Setlist setlist = *pSetlist; // Of the one who has played the song, who can be another one than the current player
			setlist.setPlayer(_history.getPlayer(), getPlayers().getOwner(result));
			const int next = setlist.getNext();
			emit signalSetlist(next<0 ? tr("Setlist \"%1\" finished").arg(setlist.name) : tr("Next song of the setlist: %1").arg(setlist.items[size_t(next)].title));
		}
		if (_bUsed)
		{
			refresh();
		}
	});
	_pYargCareers = new YargCareers(this);
	_pWidget = new SongsWidget(this, pParent);
	_pTab = new SongTab(this, pSongWidget, pParent);
}

Songs::~Songs()
{
	delete _pWidget;
	delete _pTab;
}

Players& Songs::getPlayers() const {return _pExercises->getPlayers();}

/// The plays, the setlists and the practices of the current player
void Songs::updatePlayer()
{
	const Players* pPlayers = &getPlayers();
	_history.setPlayer(pPlayers->getCurrent(), [pPlayers](const SongResult& result) {return pPlayers->getOwner(result);});
}

std::vector<Ranking::Input> Songs::getRankingInputs() const
{
	const Statistics& statistics = _pExercises->getStatistics();
	std::vector<Ranking::Input> inputs;
	for (const Players::Player& player : getPlayers().getPlayers())
	{
		inputs.push_back(Ranking::Input{player.id, &_history.getPlays(player.id), &statistics.getAttempts(player.id), &statistics.getObjectives(player.id)});
	}
	return inputs;
}

std::vector<Players::Profile> Songs::toProfiles(const std::vector<SongHistory::Profile>& profiles)
{
	std::vector<Players::Profile> result;
	for (const SongHistory::Profile& profile : profiles) {result.push_back(Players::Profile{profile.id, profile.name});}
	return result;
}

void Songs::resolveProfiles()
{
	const QString& importDirectory = _pListener->getImportDirectory();
	const auto isPlayedHere = [&importDirectory](const SongHistory::Play& play) {return !HistoryImport::isImported(play.result.editionDirectory, importDirectory);};
	getPlayers().resolveProfiles(toProfiles(_history.getProfiles()), toProfiles(_history.getProfiles(isPlayedHere)));
}

QString Songs::removePlayer(qint64 player, qint64 giveTo)
{
	const Players::Player* pPlayer = getPlayers().find(player);
	const std::vector<Players::Player>& players = getPlayers().getPlayers();
	const bool bDeleted = giveTo==Players::GUEST && pPlayer && pPlayer->bOthers; // Whose songs are deleted is not known
	const bool bNobody = players.size()==2 && std::none_of(players.begin(), players.end(), [](const Players::Player& other) {return other.bOthers;}); // The last player must not receive the songs of nobody
	if ((bDeleted || bNobody) && !_history.isRead())
	{
		use();
		return tr("The songs of YARG are still being read. Try again in a moment.");
	}
	const std::vector<Players::Profile>& profiles = toProfiles(_history.getProfiles());
	resolveProfiles(); // The profiles of a removed player must be known
	const QString& error = getPlayers().remove(player, giveTo, profiles);
	if (error.isEmpty())
	{
		_history.removePlayer(player, giveTo);
	}
	return error;
}

void Songs::use()
{
	if (!_bUsed)
	{
		_bUsed = true;
		refresh();
	}
}

void Songs::refresh() {_history.refresh(_pListener->getSavedDirectories());}

void Songs::onDirectoryChanged()
{
	if (_bUsed)
	{
		_history.refresh(_pListener->getSavedDirectories(), true);
	}
}

void Songs::setFilter(const SongAnalysis::Filter& filter)
{
	const bool bPatterns = filter.days!=_filter.days || filter.kit!=_filter.kit;
	_filter = filter;
	if (bPatterns)
	{
		_patternsDate = QDate();
		emit signalChanged();
	}
	else
	{
		emit signalListChanged();
	}
}

void Songs::setSelection(const QStringList& songIds)
{
	if (songIds!=_selection)
	{
		_selection = songIds;
		_pTab->onSelectionChanged();
	}
}

SongAnalysis::Plays Songs::getPlays(Scope scope) const
{
	SongAnalysis::Filter filter;
	if (scope==SCOPE_SELECTED)
	{
		filter.songIds = _selection;
	}
	filter.days = _filter.days;
	filter.kit = _filter.kit;
	filter.today = QDate::currentDate();
	return SongAnalysis::select(_history.getData(), filter);
}

std::vector<SongAnalysis::WeakPattern> Songs::findPatterns(Scope scope) const 
{
	const int SELECTED_COUNT = 2; // The user has chosen these songs: a pattern which is in two of them is common enough
	if (scope==SCOPE_SELECTED)
	{
		return SongAnalysis::findPatterns(getPlays(scope), SELECTED_COUNT);
	}
	const QDate today = QDate::currentDate();
	if (_patternsDate!=today)
	{
		_patterns = SongAnalysis::findPatterns(getPlays(scope));
		_patternsDate = today;
	}
	return _patterns;
}

const SongAnalysis::Profile& Songs::getProfile() const
{
	const std::pair<int, QString> key(_history.getRevision(), _filter.kit);
	if (_profileKey!=key)
	{
		SongAnalysis::Filter filter;
		filter.kit = _filter.kit;
		_profile = SongAnalysis::Profile(SongAnalysis::select(_history.getData(), filter));
		_profileKey = key;
	}
	return _profile;
}

const SongAnalysis::TechniqueLevels& Songs::getLevels() const
{
	if (!_pLevels || _levelsRevision!=_history.getRevision())
	{
		_pLevels.reset(new SongAnalysis::TechniqueLevels(_history.getData()));
		_tags.clear();
		_levelsRevision = _history.getRevision();
	}
	return *_pLevels;
}

const std::vector<int>& Songs::getTags(const QString& songId) const
{
	const SongAnalysis::TechniqueLevels& levels = getLevels();
	const auto it = _tags.find(songId);
	if (it!=_tags.end())
	{
		return it->second;
	}
	const SongHistory::Song* pSong = _history.getData().find(songId);
	return _tags[songId] = pSong ? levels.getTags(*pSong) : std::vector<int>();
}

bool Songs::isTechniqueActive(int technique) const {return _filter.contains[size_t(technique)]==SongAnalysis::TechniqueLevels::getTagLevel(technique);}

void Songs::toggleTechnique(int technique)
{
	SongAnalysis::Filter filter = _filter;
	filter.contains[size_t(technique)] = isTechniqueActive(technique) ? int(SongAnalysis::ANY) : SongAnalysis::TechniqueLevels::getTagLevel(technique);
	setFilter(filter);
}

std::vector<SongAnalysis::Song> Songs::getSongs(const SongAnalysis::Filter& filter) const {return SongAnalysis::getSongs(_history.getData(), filter, &getProfile());}

std::vector<SongAnalysis::Song> Songs::searchSongs(const QString& text) const
{
	SongAnalysis::Filter filter;
	filter.kind = SongAnalysis::ALL;
	filter.search = text.simplified();
	if (filter.search.isEmpty())
	{
		return std::vector<SongAnalysis::Song>();
	}
	std::vector<SongAnalysis::Song> songs = getSongs(filter);
	const auto getRank = [&filter](const SongAnalysis::Song& song)
	{
		return song.pSong->title.startsWith(filter.search, Qt::CaseInsensitive) ? 0 : song.pSong->title.contains(filter.search, Qt::CaseInsensitive) ? 1 : 2;
	};
	std::stable_sort(songs.begin(), songs.end(), [&getRank](const SongAnalysis::Song& a, const SongAnalysis::Song& b) {return getRank(a)<getRank(b);});
	const size_t MAX_SONGS = 100;
	songs.resize(std::min(songs.size(), MAX_SONGS));
	return songs;
}

SongReport Songs::createReport(const QString& songId) const
{
	SongReport report;
	const SongHistory::Song* pSong = _history.getData().find(songId);
	if (pSong)
	{
		report.result.song = pSong->getName();
		report.result.title = pSong->title;
		report.result.artist = pSong->artist;
		report.result.checksum = pSong->checksum;
		report.result.instrument = 21; // Pro Drums
		report.result.difficulty = SongChart::EXPERT;
		report.songPath = pSong->path;
		report.info = SongInfo::read(pSong->path, false);
		report.bDetailed = !pSong->path.isEmpty();
	}
	return report;
}

std::vector<SongReport> Songs::findReports(const QString& songId, const QString& name) const
{
	std::vector<SongReport> reports;
	if (songId.isEmpty())
	{
		for (const auto& item : _history.getData().songs)
		{
			if (!item.second.path.isEmpty() && ExerciseList::toName(item.second.getName())==name)
			{
				reports.push_back(createReport(item.first));
			}
		}
		return reports;
	}
	SongReport report = createReport(songId);
	if (report.bDetailed)
	{
		return {report};
	}
	const QString path = findSongPath(songId);
	if (!path.isEmpty()) // The songs of YARG are not read yet, but this one is known
	{
		const QByteArray checksum = QByteArray::fromHex(songId.toLatin1());
		report.result.checksum = QString::fromLatin1(checksum.toHex())==songId ? checksum : QByteArray();
		report.result.song = report.result.checksum.isEmpty() ? songId : name;
		report.result.instrument = 21; // Pro Drums
		report.result.difficulty = SongChart::EXPERT;
		report.songPath = path;
		report.info = SongInfo::read(path, false);
		report.bDetailed = true;
		reports.push_back(report);
	}
	return reports;
}

QString Songs::findSongPath(const QString& songId) const
{
	const auto it = _songPaths.find(songId);
	return it!=_songPaths.end() ? it->second : _history.findPath(songId);
}

void Songs::rememberSongPath(const SongReport& report)
{
	if (!report.songPath.isEmpty())
	{
		_songPaths[SongPassage::getSongId(report)] = report.songPath;
	}
}

const SongHistory::Play* Songs::findPlay(const QString& songId) const
{
	const std::vector<SongHistory::Play>& plays = _history.getData().plays;
	const auto it = std::find_if(plays.rbegin(), plays.rend(), [&songId](const SongHistory::Play& play) {return play.songId==songId;});
	return it!=plays.rend() ? &*it : nullptr;
}

bool Songs::showReport(const QString& songId)
{
	const SongHistory::Play* pPlay = findPlay(songId);
	if (pPlay)
	{
		_pSongWidget->request(pPlay->result);
	}
	return pPlay;
}

const SongHistory::Practice* Songs::findPractice(const QString& family) const
{
	const std::vector<SongHistory::Practice>& practices = _history.getPractices();
	const auto it = std::find_if(practices.begin(), practices.end(), [&family](const SongHistory::Practice& practice) {return practice.family==family;});
	return it!=practices.end() ? &*it : nullptr;
}

PatternTraining::Progress Songs::getProgress(const SongHistory::Practice& practice) const
{
	return PatternTraining::getProgress(practice, _pExercises->getStatistics().getAttempts(), getPlays(SCOPE_ALL), _filter.kit);
}

namespace
{
	const char* const SONG_LINK = "song:";
	const char* const EXERCISE_LINK = "exercise:";
	const char* const PATTERN_LINK = "pattern:";

	QString createLink(const char* szScheme, const QString& id, const QString& name, const QString& text)
	{
		return QString("<a href=\"%1%2\">%3</a>%4").arg(szScheme, id.toHtmlEscaped(), name.toHtmlEscaped(), text.mid(name.size()).toHtmlEscaped());
	}

	/// The color of a link is read once, when its text is set: it is set again when the theme changes
	class LinkColorUpdater : public QObject
	{
	public:
		LinkColorUpdater(QLabel* pLabel):QObject(pLabel), _pLabel(pLabel) {pLabel->installEventFilter(this);}

	protected:
		bool eventFilter(QObject* pObject, QEvent* pEvent) override
		{
			if (pObject==_pLabel && pEvent->type()==QEvent::PaletteChange)
			{
				QTimer::singleShot(0, _pLabel, [pLabel = _pLabel]()
				{
					const QString text = pLabel->text();
					pLabel->setText(QString()); // Nothing is done with the same text
					pLabel->setText(text);
				});
			}
			return QObject::eventFilter(pObject, pEvent);
		}

	private:
		QLabel* _pLabel;
	};
}

QString Songs::toLink(const QString& songId, const QString& name, const QString& text)
{
	return songId.isEmpty() ? text.toHtmlEscaped() : createLink(SONG_LINK, songId, name, text);
}

QString Songs::toExerciseLink(const QString& key, const QString& name) {return createLink(EXERCISE_LINK, key, name, name);}
QString Songs::toPatternLink(const QString& family, const QString& name, const QString& text) {return createLink(PATTERN_LINK, family, name, text);}

void Songs::connectLinks(QLabel* pLabel, const OnLink& onSong, const OnLink& onExercise, const OnLink& onPattern)
{
	pLabel->setTextInteractionFlags(Qt::TextBrowserInteraction);
	new LinkColorUpdater(pLabel);
	connect(pLabel, &QLabel::linkActivated, pLabel, [onSong, onExercise, onPattern](const QString& link)
	{
		for (const auto& item : {std::make_pair(SONG_LINK, onSong), std::make_pair(EXERCISE_LINK, onExercise), std::make_pair(PATTERN_LINK, onPattern)})
		{
			if (item.second && link.startsWith(item.first))
			{
				item.second(link.mid(int(qstrlen(item.first))));
				return;
			}
		}
	});
}

/**
 * The next one to play: the first which is not done, or the one that was played a long time ago.
 * @return Index in the exercises of the practice, -1 if it has none. Some of them can be removed from the list
 */
int Songs::findNextExercise(const SongHistory::Practice& practice) const
{
	int oldest = -1;
	QDateTime oldestDate;
	for (int i=0; i<int(practice.exercises.size()); ++i)
	{
		const QString& key = practice.exercises[i];
		const ExerciseList::Node* pNode = _pExercises->find(key);
		if (pNode ? _pExercises->getProgress(*pNode).grade!=ExerciseReport::DONE : size_t(i)>=practice.scores.size() || !_pExercises->isDone(practice.scores[size_t(i)]))
		{
			return i;
		}
		QDateTime date;
		for (const Statistics::Attempt& attempt : _pExercises->getStatistics().getAttempts())
		{
			date = attempt.exercise==key ? attempt.date : date;
		}
		if (oldest<0 || date<oldestDate)
		{
			oldest = i;
			oldestDate = date;
		}
	}
	return oldest;
}

/// A pattern to write its exercises. It is empty if it is not known
SongAnalysis::WeakPattern Songs::describePattern(const QString& family) const
{
	SongAnalysis::WeakPattern pattern = SongAnalysis::describe(getPlays(_selection.size()>1 ? SCOPE_SELECTED : SCOPE_ALL), family);
	pattern = pattern.pattern.isEmpty() ? SongAnalysis::describe(getPlays(SCOPE_ALL), family) : pattern;
	pattern = pattern.pattern.isEmpty() ? SongAnalysis::describe(SongAnalysis::select(_history.getData(), SongAnalysis::Filter()), family) : pattern; // The tab Progress has another period and another drum kit
	const SongHistory::Practice* pPractice = findPractice(family);
	if (pattern.pattern.isEmpty() && pPractice)
	{
		pattern.family = family;
		pattern.pattern = SongPattern::fromKey(pPractice->pattern);
		pattern.note = pPractice->note;
		pattern.tempo = pPractice->tempo;
		pattern.cause = pPractice->cause;
	}
	return pattern;
}

QString Songs::showScore(const QString& family, const std::function<void(const QString&)>& callback)
{
	const SongHistory::Practice* pPractice = findPractice(family);
	if (pPractice)
	{
		const int next = findNextExercise(*pPractice);
		const ExerciseList::Node* pNode = next>=0 ? _pExercises->find(pPractice->exercises[next]) : nullptr;
		if (pNode)
		{
			return _pExercises->select(pNode->id, callback);
		}
		if (next>=0 && size_t(next)<pPractice->scores.size()) // Removed from the list, or another exercise pack is open
		{
			return _pExercises->showPattern(SongPattern::fromKey(pPractice->pattern).getName(pPractice->note), pPractice->scores[size_t(next)], callback);
		}
	}
	const SongAnalysis::WeakPattern& pattern = describePattern(family);
	QString error;
	const std::vector<SongPassage::Exercise>& exercises = PatternTraining::createExercises(pattern, _history.getData(), &error);
	return exercises.empty() ? error : _pExercises->showPattern(pattern.getName(), exercises[0], callback);
}

QString Songs::practiceAll(const QStringList& families, const std::function<void(const QString&)>& callback, std::vector<int>* pIds)
{
	QStringList sorted = families;
	std::stable_partition(sorted.begin(), sorted.end(), [this](const QString& family)
	{
		const SongHistory::Practice* pPractice = findPractice(family);
		const PatternTraining::Progress& progress = pPractice ? getProgress(*pPractice) : PatternTraining::Progress();
		return !pPractice || progress.doneCount<progress.exerciseCount;
	});
	QString error;
	for (qsizetype i=sorted.size()-1; i>=0; --i) // The last one is displayed
	{
		std::vector<int> ids;
		error = practice(sorted[i], i==0 ? callback : std::function<void(const QString&)>(), &ids);
		if (pIds)
		{
			pIds->insert(pIds->begin(), ids.begin(), ids.end());
		}
	}
	return error;
}

QString Songs::practice(const QString& family, const std::function<void(const QString&)>& callback, std::vector<int>* pIds)
{
	const auto show = [&](int id)
	{
		const QString& error = _pExercises->select(id, callback);
		if (error.isEmpty())
		{
			emit signalPractice();
		}
		return error;
	};
	const SongHistory::Practice* pPractice = findPractice(family);
	const auto isLost = [this](const QString& key) {return !_pExercises->find(key);};
	if (pPractice && !pPractice->scores.empty() && std::any_of(pPractice->exercises.begin(), pPractice->exercises.end(), isLost))
	{
		// Another exercise pack is open: the same exercises, their results are still known
		const QString& error = _pExercises->addPattern(SongPattern::fromKey(pPractice->pattern).getName(pPractice->note), pPractice->scores, std::function<void(const QString&)>(), nullptr, false);
		if (!error.isEmpty())
		{
			return error;
		}
	}
	if (pPractice)
	{
		std::vector<int> ids;
		for (const QString& key : pPractice->exercises)
		{
			const ExerciseList::Node* pNode = _pExercises->find(key);
			if (!pNode)
			{
				ids.clear();
				break;
			}
			ids.push_back(pNode->id);
		}
		if (!ids.empty())
		{
			if (pIds)
			{
				*pIds = ids;
			}
			return show(ids[size_t(findNextExercise(*pPractice))]);
		}
	}

	const SongAnalysis::WeakPattern& pattern = describePattern(family);
	QString error;
	const std::vector<SongPassage::Exercise>& exercises = PatternTraining::createExercises(pattern, _history.getData(), &error);
	if (exercises.empty())
	{
		return error;
	}
	std::vector<int> ids;
	error = _pExercises->addPattern(pattern.getName(), exercises, callback, &ids);
	if (pIds)
	{
		*pIds = ids;
	}
	if (!error.isEmpty())
	{
		return error;
	}
	SongHistory::Practice practice;
	if (pPractice)
	{
		practice = *pPractice; // Its beginning does not change
	}
	else
	{
		practice.family = family;
		practice.date = QDate::currentDate();
		practice.rate = pattern.rate;
		practice.usualRate = pattern.usualRate;
	}
	practice.pattern = pattern.pattern.getKey();
	practice.note = pattern.note;
	practice.tempo = pattern.tempo;
	practice.cause = pattern.cause;
	practice.exercises.clear();
	practice.scores = exercises;
	for (int id : ids)
	{
		const ExerciseList::Node* pNode = _pExercises->getList().find(id);
		if (pNode)
		{
			practice.exercises << pNode->getKey();
		}
	}
	_history.setPractice(practice);
	emit signalPractice();
	return QString();
}

std::vector<Songs::Task> Songs::getToday() const
{
	const int MAX_TASKS = 5;
	const QDate today = QDate::currentDate();
	std::vector<Task> reviews;
	std::vector<Task> works;
	for (const SongHistory::Practice& practice : _history.getPractices())
	{
		const PatternTraining::Progress& progress = getProgress(practice);
		const QString name = SongPattern::fromKey(practice.pattern).getName(practice.note);
		if (progress.state==PatternTraining::IN_PROGRESS) // Even if some exercises are done: the other ones come first
		{
			works.push_back({practice.family, name, tr("Started: %1 of %2 exercises done").arg(progress.doneCount).arg(progress.exerciseCount), false});
		}
		else if (progress.state==PatternTraining::TO_WORK_ON && progress.exerciseCount>0)
		{
			works.push_back({practice.family, name, progress.doneCount>0 ? tr("Missed again in your songs") : tr("Not played yet"), false});
		}
		else if (progress.review.isValid() && progress.review<=today)
		{
			reviews.push_back({practice.family, name, tr("Review: to keep it"), true});
		}
	}
	reviews.insert(reviews.end(), works.begin(), works.end());
	if (works.empty()) // Not too many patterns at the same time
	{
		for (const SongAnalysis::WeakPattern& pattern : findPatterns(SCOPE_ALL))
		{
			if (!findPractice(pattern.family))
			{
				reviews.push_back({pattern.family, pattern.getName(), tr("New: the one that you miss the most"), false});
				break;
			}
		}
	}
	reviews.resize(std::min(reviews.size(), size_t(MAX_TASKS)));
	return reviews;
}

/// The assistant finds the setlists with their names, without the case
QString Songs::getSetlistName(const QString& name, const QString& id) const
{
	const int MAX_LENGTH = 60;
	const QString text = name.simplified().left(MAX_LENGTH);
	const QString base = text.isEmpty() ? tr("My setlist") : text;
	const std::vector<SongHistory::Setlist>& setlists = _history.getSetlists();
	QString result = base;
	for (int i=2; std::any_of(setlists.begin(), setlists.end(), [&](const SongHistory::Setlist& other) {return other.id!=id && other.name.compare(result, Qt::CaseInsensitive)==0;}); ++i)
	{
		result = QString("%1 %2").arg(base).arg(i);
	}
	return result;
}

void Songs::renameSetlist(const QString& id, const QString& name)
{
	const SongHistory::Setlist* pSetlist = _history.findSetlist(id);
	if (pSetlist && !name.simplified().isEmpty())
	{
		SongHistory::Setlist setlist = *pSetlist;
		setlist.name = getSetlistName(name, id);
		_history.setSetlist(setlist);
	}
}

QString Songs::createSetlist(const QString& name, const std::vector<SongAnalysis::Song>& songs, int technique)
{
	SongHistory::Setlist setlist;
	setlist.technique = technique;
	setlist.id = SongHistory::createSetlistId();
	setlist.name = getSetlistName(name);
	for (const SongAnalysis::Song& song : songs)
	{
		setlist.items.push_back({song.pSong->id, song.pSong->checksum, song.pSong->title, song.pSong->artist, song.pSong->length, -1});
	}
	_history.setSetlist(setlist);
	return setlist.id;
}

int Songs::addToSetlist(const QString& id, const QStringList& songIds)
{
	const SongHistory::Setlist* pSetlist = _history.findSetlist(id);
	if (!pSetlist)
	{
		return 0;
	}
	SongHistory::Setlist setlist = *pSetlist;
	int count = 0;
	for (const QString& songId : songIds)
	{
		const SongHistory::Song* pSong = _history.getData().find(songId);
		if (pSong && !setlist.contains(songId))
		{
			setlist.items.push_back({pSong->id, pSong->checksum, pSong->title, pSong->artist, pSong->length, -1});
			++count;
		}
	}
	if (count>0)
	{
		_history.setSetlist(setlist);
	}
	return count;
}

void Songs::startSetlist(const QString& id)
{
	const std::vector<SongHistory::Setlist> setlists = _history.getSetlists();
	for (SongHistory::Setlist setlist : setlists)
	{
		if (setlist.id==id)
		{
			for (SongHistory::Setlist::Item& rItem : setlist.items)
			{
				rItem.percent = -1;
			}
			setlist.bStarted = !setlist.items.empty();
			_history.setSetlist(setlist);
		}
		else if (setlist.bStarted)
		{
			stopSetlist(setlist.id);
		}
	}
}

void Songs::stopSetlist(const QString& id)
{
	const SongHistory::Setlist* pSetlist = _history.findSetlist(id);
	if (pSetlist && pSetlist->bStarted)
	{
		SongHistory::Setlist setlist = *pSetlist;
		setlist.bStarted = false;
		_history.setSetlist(setlist);
	}
}

QString Songs::getEdition() const
{
	// Not a folder of the songs played on another computer: YARG does not read it
	const QString& importDirectory = _pListener->getImportDirectory();
	const auto isImported = [&importDirectory](const QString& edition) {return HistoryImport::isImported(edition, importDirectory);};
	const SongHistory::Play* pLast = _history.findLastPlay([&isImported](const SongHistory::Play& play) {return !isImported(play.result.editionDirectory);});
	if (pLast)
	{
		return pLast->result.editionDirectory;
	}
	QStringList editions;
	for (const QString& directory : _pListener->getSavedDirectories())
	{
		for (const QString& edition : SongResult::getEditions(directory))
		{
			if (!isImported(edition) && directory!=importDirectory && !SongReport::getSongDirectories(edition).isEmpty() && !editions.contains(edition))
			{
				editions << edition;
			}
		}
	}
	return editions.size()==1 ? editions[0] : QString();
}

QString Songs::sendToYarg(const QString& id, QString* pText)
{
	const SongHistory::Setlist* pSetlist = _history.findSetlist(id);
	if (!pSetlist)
	{
		return tr("This setlist does not exist.");
	}
	SongHistory::Setlist setlist = *pSetlist;
	const QString edition = getEdition();
	int count = 0;
	const QString& error = YargPlaylist::write(edition, setlist, &count);
	if (!error.isEmpty())
	{
		return error;
	}
	if (!setlist.edition.isEmpty() && QDir(setlist.edition)!=QDir(edition))
	{
		YargPlaylist::remove(setlist.edition, setlist); // Not the same edition as the last time
	}
	setlist.edition = edition;
	_history.setSetlist(setlist);
	if (pText)
	{
		*pText = tr("\"%1\" is now a playlist of YARG with %2 songs. YARG reads its playlists when it starts: start it again if it is already open.").arg(setlist.name).arg(count);
		const int missingCount = int(setlist.items.size())-count;
		*pText += missingCount>0 ? " "+tr("%1 songs are not in it: YARG had not saved their checksum when they were played.").arg(missingCount) : QString();
	}
	return QString();
}

QString Songs::removeSetlist(const QString& id)
{
	const SongHistory::Setlist* pSetlist = _history.findSetlist(id);
	if (!pSetlist)
	{
		return tr("This setlist does not exist.");
	}
	const QString& error = pSetlist->edition.isEmpty() ? QString() : YargPlaylist::remove(pSetlist->edition, *pSetlist);
	if (error.isEmpty())
	{
		_history.removeSetlist(id);
	}
	return error;
}

namespace
{
	/// A place of a song where a pattern is missed
	struct SongSource
	{
		size_t	pattern;		///< Index of the part of the pattern in the recipe
		bool	bFirst;			///< In the exercise by default
		QString	path;
		QString	name;
		QString	patternName;
		int		difficulty;
		int		bar;
		int		missedCount;
		double	tempo;
	};

	const int EXERCISE_FILLS = 4;	///< In a new exercise
	const int OTHER_FILLS = 4;		///< Proposed in the window

	std::vector<std::pair<int, int>> getConfusedPads(const SongAnalysis::Plays& plays)
	{
		const size_t MAX_CONFUSIONS = 3;
		std::vector<std::pair<int, int>> pads;
		for (const SongAnalysis::Confusion& confusion : SongAnalysis::findConfusions(plays))
		{
			if (pads.size()<MAX_CONFUSIONS)
			{
				pads.push_back({confusion.expected, confusion.played});
			}
		}
		return pads;
	}
}

QString Songs::getExerciseSounds() const {return QSettings().value("TrainingSongs/Sounds").toString();}
void Songs::setExerciseSounds(const QString& path) {QSettings().setValue("TrainingSongs/Sounds", path);}

QString Songs::getYargFolder() const {return QSettings().value("TrainingSongs/YargFolder").toString();}
void Songs::setYargFolder(const QString& directory) {QSettings().setValue("TrainingSongs/YargFolder", directory);}

bool Songs::isFilledWithYarg() const {return QSettings().value("TrainingSongs/FilledWithYarg", false).toBool();}
void Songs::setFilledWithYarg(bool bFilled) {QSettings().setValue("TrainingSongs/FilledWithYarg", bFilled);}

QString Songs::getExerciseDirectory() const
{
	const QString directory = QSettings().value("TrainingSongs/Directory").toString();
	return directory.isEmpty() ? QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation)+"/eProDrums/YARG Songs" : directory;
}

void Songs::setExerciseDirectory(const QString& directory)
{
	QSettings().setValue("TrainingSongs/Directory", directory);
	_exerciseCount = -1;
	emit signalExercisesChanged();
}

int Songs::getExerciseCount(bool bRead) const
{
	if (_exerciseCount<0 || bRead)
	{
		_exerciseCount = int(YargExercise::list(getExerciseDirectory()).size());
	}
	return _exerciseCount;
}

void Songs::showExerciseWindow(const std::vector<int>& exerciseIds, bool bManager)
{
	YargExerciseDlg dialog(this, qobject_cast<QWidget*>(parent()));
	if (exerciseIds.empty())
	{
		dialog.prepare();
	}
	else
	{
		dialog.setExercises(exerciseIds);
	}
	if (bManager)
	{
		dialog.showManager();
	}
	dialog.exec();
	getExerciseCount(true); // The user can also have removed folders by hand
	emit signalExercisesChanged();
}

bool Songs::isKnownByYarg(const QString& directory) const
{
	const QString edition = getEdition();
	const QStringList& folders = edition.isEmpty() ? QStringList() : SongReport::getSongDirectories(edition);
	const QString clean = QDir::cleanPath(directory)+"/";
	return std::any_of(folders.begin(), folders.end(), [&clean](const QString& folder) {return clean.startsWith(QDir::cleanPath(folder)+"/", Qt::CaseInsensitive);});
}

QString Songs::ExerciseSounds::getName() const
{
	return isSimple() ? tr("Simple sounds") : source==YARG ? tr("Drums of YARG") : source==PLUGIN ? pluginName : tr("My sounds");
}

QString Songs::ExerciseSounds::getText() const
{
	if (source==SIMPLE)
	{
		return tr("The simple sounds of eProDrums: you recognize each pad, but they do not sound like a drum kit.");
	}
	if (!bFound)
	{
		return source==YARG ? tr("The sounds of YARG are not found on this computer.") : error;
	}
	if (missing.isEmpty() && source==PLUGIN)
	{
		return tr("Found: the drum kit of %1, with what you have chosen in its window").arg(pluginName);
	}
	if (missing.isEmpty())
	{
		return source==YARG ? tr("Found: the %1 sounds of YARG").arg(fileCount) : fileCount==1 ? tr("Found: one sound with all the pads") : tr("Found: %1 sounds, for all the pads").arg(fileCount);
	}
	const int padCount = int(DrumSamples::getPads().size());
	return tr("%1 pads found, %2 missing: %3.").arg(padCount-int(missing.size())).arg(missing.size()).arg(missing.join(", "));
}

Songs::SoundsSource Songs::getSoundsSource(const QString& sounds, bool bFilled) const
{
	return SoundsSource{sounds, getYargFolder(), bFilled, sounds==PLUGIN_SOUNDS ? getPluginSounds() : PluginSounds()};
}

Songs::ExerciseSounds Songs::readSounds(const SoundsSource& source)
{
	const QString& sounds = source.sounds;
	ExerciseSounds result;
	std::shared_ptr<DrumSamples> pSamples = std::make_shared<DrumSamples>();
	result.pSamples = pSamples;
	result.source = sounds.isEmpty() ? ExerciseSounds::YARG : sounds==SIMPLE_SOUNDS ? ExerciseSounds::SIMPLE : sounds==PLUGIN_SOUNDS ? ExerciseSounds::PLUGIN : ExerciseSounds::USER;
	if (result.source==ExerciseSounds::SIMPLE)
	{
		return result;
	}
	const QString yarg = result.source==ExerciseSounds::YARG || source.bFilled ? DrumSamples::findYarg(source.yargFolder) : QString();
	if (!yarg.isEmpty())
	{
		pSamples->load(yarg); // Before the sounds of the user: theirs replace them
	}
	if (result.source==ExerciseSounds::YARG)
	{
		result.bFound = !yarg.isEmpty() && pSamples->getFileCount()>0;
		result.directory = result.bFound ? yarg : QString();
	}
	else if (result.source==ExerciseSounds::PLUGIN)
	{
		result.pluginName = source.plugin.name;
		result.error = source.plugin.load ? source.plugin.load(*pSamples) : tr("No drum plugin is chosen in the Mixer tab.");
		result.bFound = result.error.isEmpty();
	}
	else
	{
		result.error = pSamples->load(sounds);
		result.bFound = result.error.isEmpty();
		result.directory = sounds;
	}
	result.fileCount = pSamples->getFileCount();
	result.missing = result.bFound ? pSamples->getMissing() : QStringList();
	if (!result.bFound)
	{
		// Never half of a drum kit: the simple sounds for all the pads
		result.pSamples = std::make_shared<DrumSamples>();
	}
	return result;
}

void Songs::loadSounds(QObject* pContext, const std::function<void(const ExerciseSounds&)>& callback) const
{
	const SoundsSource source = getSoundsSource();
	QtConcurrent::run([source]() {return readSounds(source);}).then(pContext, callback);
}

QString Songs::getNewExerciseTitle() const
{
	const QDir dir(getExerciseDirectory());
	unsigned int number = 1;
	while (dir.exists(tr("Drum Exercise %1").arg(number)))
	{
		++number;
	}
	return tr("Drum Exercise %1").arg(number);
}

std::vector<YargExercise::Part> Songs::createFills(int count, unsigned int seed, int firstNumber) const
{
	std::vector<YargExercise::Part> fills = YargExercise::createFills(getConfusedPads(getPlays(SCOPE_ALL)), count, seed);
	for (size_t i=0; i<fills.size(); ++i)
	{
		fills[i].name = tr("Fill %1").arg(firstNumber+int(i));
	}
	return fills;
}

Songs::ExerciseProposal Songs::getExerciseIdea() const
{
	const size_t MAX_PATTERNS = 4;
	const double RATIO = 0.8;	// Slower than the songs
	const int STEP = 5;
	const int DEFAULT_TEMPO = 90;
	ExerciseProposal proposal;
	std::vector<double> tempos;
	for (const SongAnalysis::WeakPattern& pattern : findPatterns(SCOPE_ALL))
	{
		if (proposal.recipe.parts.size()<MAX_PATTERNS)
		{
			YargExercise::Part part = YargExercise::createPatternPart(pattern.pattern, pattern.note);
			part.detail = pattern.songCount==1 ? tr("Written by eProDrums around your pattern. You miss %1 % of its notes, in 1 song.").arg(qRound(100*pattern.rate))
				: tr("Written by eProDrums around your pattern. You miss %1 % of its notes, in %2 songs.").arg(qRound(100*pattern.rate)).arg(pattern.songCount);
			part.tempo = pattern.tempo;
			proposal.recipe.parts.push_back(part);
			tempos.push_back(pattern.tempo);
		}
	}
	const std::vector<std::pair<int, int>>& confusions = getConfusedPads(getPlays(SCOPE_ALL));
	for (const auto& confusion : confusions)
	{
		if (SongPattern::isCymbal(confusion.first) && SongPattern::isCymbal(confusion.second))
		{
			proposal.recipe.parts.push_back(YargExercise::createCymbalPart(confusion.first, confusion.second));
		}
	}
	proposal.recipe.seed = QRandomGenerator::global()->generate();
	const std::vector<YargExercise::Part>& fills = YargExercise::createFills(confusions, EXERCISE_FILLS+OTHER_FILLS, proposal.recipe.seed);
	for (size_t i=0; i<fills.size(); ++i)
	{
		(i<size_t(EXERCISE_FILLS) ? proposal.recipe.parts : proposal.others).push_back(fills[i]);
	}
	proposal.recipe.tempo = DEFAULT_TEMPO;
	if (!tempos.empty())
	{
		proposal.minTempo = int(std::lround(*std::min_element(tempos.begin(), tempos.end())));
		proposal.maxTempo = int(std::lround(*std::max_element(tempos.begin(), tempos.end())));
		proposal.recipe.tempo = int(std::lround(RATIO**std::min_element(tempos.begin(), tempos.end())/STEP))*STEP;
		proposal.recipe.tempo = std::max(int(YargExercise::MIN_TEMPO), std::min(int(YargExercise::MAX_TEMPO), proposal.recipe.tempo));
	}
	proposal.recipe.title = getNewExerciseTitle();
	return proposal;
}

void Songs::prepareExercise(QObject* pContext, const std::function<void(const ExerciseProposal&)>& callback) const
{
	// The two songs where each pattern is missed the most: the first one is in the exercise
	const size_t MAX_PLACES = 2;
	const ExerciseProposal idea = getExerciseIdea();
	std::vector<SongSource> sources;
	const std::vector<SongAnalysis::WeakPattern>& patterns = findPatterns(SCOPE_ALL);
	for (size_t i=0; i<patterns.size() && i<idea.recipe.parts.size() && idea.recipe.parts[i].kind==YargExercise::Part::PATTERN; ++i)
	{
		const SongAnalysis::WeakPattern& pattern = patterns[i];
		if (idea.recipe.parts[i].key!="pattern:"+pattern.pattern.getKey())
		{
			break;
		}
		size_t count = 0;
		for (const SongAnalysis::Place& place : pattern.places)
		{
			const SongHistory::Song* pSong = _history.getData().find(place.songId);
			if (pSong && !pSong->path.isEmpty() && !pSong->isTraining() && count<MAX_PLACES)
			{
				sources.push_back({i, count==0, pSong->path, pSong->title.isEmpty() ? pSong->getName() : pSong->title, pattern.getName(), place.difficulty, place.bar, place.missedCount, place.tempo});
				++count;
			}
		}
	}
	QtConcurrent::run([idea, sources]()
	{
		ExerciseProposal proposal = idea;
		std::vector<std::pair<size_t, YargExercise::Part>> added; // After the part of their pattern
		for (const SongSource& source : sources)
		{
			// The bar where it is missed and the next one: where the pattern leads
			YargExercise::Part part;
			QString error;
			const int difficulty = source.difficulty>=0 ? source.difficulty : int(SongChart::EXPERT);
			if (!YargExercise::createSongPart(source.path, source.name, difficulty, source.bar, 2, part, &error)
				&& !YargExercise::createSongPart(source.path, source.name, difficulty, source.bar, 1, part, &error))
			{
				proposal.problems << error;
				continue;
			}
			part.repeatCount = 3;
			const QString missed = source.missedCount==1 ? tr("1 note missed") : tr("%1 notes missed").arg(source.missedCount);
			part.detail = tr("The real bars of the song, where you miss \"%1\" the most: %2. %3 bpm there.").arg(source.patternName, missed).arg(qRound(part.tempo>0 ? part.tempo : source.tempo));
			if (source.bFirst)
			{
				added.push_back({source.pattern, part});
			}
			else
			{
				proposal.others.insert(proposal.others.begin(), part);
			}
		}
		for (auto it=added.rbegin(); it!=added.rend(); ++it)
		{
			proposal.recipe.parts.insert(proposal.recipe.parts.begin()+qsizetype(it->first)+1, it->second);
		}
		return proposal;
	}).then(pContext, callback);
}

void Songs::writeExercise(const YargExercise::Recipe& recipe, const QString& replaced, QObject* pContext, const std::function<void(const QString&, const QString&, const YargExercise::Result&)>& callback)
{
	struct Output
	{
		QString					error;
		QString					text;
		YargExercise::Result	result;
	};
	const SoundsSource source = getSoundsSource();
	const QString directory = getExerciseDirectory();
	const bool bKnown = isKnownByYarg(directory);
	QtConcurrent::run([recipe, replaced, source, directory, bKnown]()
	{
		Output output;
		const ExerciseSounds& loaded = readSounds(source);
		if (!loaded.bFound && loaded.source!=ExerciseSounds::SIMPLE)
		{
			// Never other sounds than the ones that the user chose
			output.error = loaded.source==ExerciseSounds::YARG ? tr("The sounds of YARG are not found on this computer: nothing is written.") : tr("%1 Nothing is written.").arg(loaded.error);
			return output;
		}
		output.error = YargExercise::write(recipe, *loaded.pSamples, loaded.getName(), directory, replaced, output.result);
		if (!output.error.isEmpty())
		{
			return output;
		}
		QStringList texts(tr("The exercise \"%1\" is written: %2 notes, %3.").arg(output.result.title).arg(output.result.noteCount).arg(YargExercise::getLengthText(output.result.length)));
		if (!loaded.missing.isEmpty())
		{
			texts << tr("Simple sounds are used for: %1.").arg(loaded.missing.join(", "));
		}
		texts << (bKnown ? tr("Scan the songs in YARG to see it.") : tr("Only once: add the folder %1 in the settings of YARG, then scan the songs.").arg(QDir::toNativeSeparators(directory)));
		output.text = texts.join(' ');
		return output;
	}).then(this, [this, callback, pAsker = QPointer<QObject>(pContext)](const Output& output)
	{
		// Also when the window which asked for it is closed
		_exerciseCount = -1;
		if (pAsker)
		{
			callback(output.error, output.text, output.result);
		}
		emit signalExercisesChanged();
	});
}

std::vector<Songs::WrittenExercise> Songs::getWrittenExercises() const
{
	std::vector<WrittenExercise> exercises;
	for (const YargExercise::Info& info : YargExercise::list(getExerciseDirectory()))
	{
		WrittenExercise exercise;
		exercise.info = info;
		for (const SongHistory::Play& play : _history.getData().plays)
		{
			if (!info.checksum.isEmpty() && play.result.checksum==info.checksum)
			{
				++exercise.playCount;
				exercise.bestPercent = std::max(exercise.bestPercent, play.result.percent);
				exercise.lastPercent = play.result.percent;
				exercise.lastResult = play.result; // The oldest one is the first one
			}
		}
		exercises.push_back(exercise);
	}
	return exercises;
}

void Songs::readExerciseResults(const WrittenExercise& exercise, QObject* pContext, const std::function<void(const std::vector<YargExercise::PartResult>&)>& callback) const
{
	if (!exercise.info.bRecipe || !exercise.lastResult.isValid())
	{
		callback({});
		return;
	}
	QtConcurrent::run([exercise]()
	{
		return YargExercise::getResults(exercise.info.recipe, SongReport::create(exercise.lastResult, exercise.info.directory));
	}).then(pContext, callback);
}

QString Songs::removeExercises(const QStringList& directories, int* pRemoved)
{
	QStringList errors;
	int count = 0;
	for (const QString& directory : directories)
	{
		const QString& error = YargExercise::remove(directory);
		if (error.isEmpty())
		{
			++count;
		}
		else
		{
			errors << error;
		}
	}
	if (pRemoved)
	{
		*pRemoved = count;
	}
	if (count>0)
	{
		_exerciseCount = -1;
		emit signalExercisesChanged();
	}
	return errors.join('\n');
}
