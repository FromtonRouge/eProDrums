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
#include "PatternsWidget.h"
#include "SongInfo.h"
#include "SongWidget.h"
#include "SongsWidget.h"
#include "YargListener.h"
#include "YargPlaylist.h"

#include <QtCore/QDir>
#include <QtCore/QFileInfo>
#include <QtCore/QRandomGenerator>
#include <QtCore/QSettings>
#include <QtCore/QStandardPaths>
#include <QtConcurrent/QtConcurrentRun>

#include <algorithm>
#include <cmath>
#include <iostream>

const char* const Songs::SIMPLE_SOUNDS = "simple";

Songs::Songs(YargListener* pListener, Exercises* pExercises, SongWidget* pSongWidget, const std::function<QString()>& getKitName, QWidget* pParent):QObject(pParent),
	_pListener(pListener),
	_pExercises(pExercises),
	_pSongWidget(pSongWidget),
	_getKitName(getKitName),
	_pWidget(nullptr),
	_pTab(nullptr),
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
	});
	connect(&_history, &SongHistory::signalProgress, this, &Songs::signalProgress);
	connect(_pListener, &YargListener::signalResult, this, [this](const SongResult& result)
	{
		_pTab->showReport();
		_history.setKit(result, _getKitName());
		const SongHistory::Setlist* pSetlist = _history.findSetlist(_history.onResult(result));
		if (pSetlist)
		{
			const int next = pSetlist->getNext();
			emit signalSetlist(next<0 ? tr("Setlist \"%1\" finished").arg(pSetlist->name) : tr("Next song of the setlist: %1").arg(pSetlist->items[size_t(next)].title));
		}
		if (_bUsed)
		{
			refresh();
		}
	});
	_pWidget = new SongsWidget(this, pParent);
	_pTab = new SongTab(this, pSongWidget, pParent);
}

Songs::~Songs()
{
	delete _pWidget;
	delete _pTab;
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
		// The next one to play: the first which is not done, or the one that was played a long time ago
		std::vector<int> ids;
		int next = ExerciseList::ROOT;
		int oldest = ExerciseList::ROOT;
		QDateTime oldestDate;
		for (const QString& key : pPractice->exercises)
		{
			const ExerciseList::Node* pNode = _pExercises->find(key);
			if (!pNode)
			{
				ids.clear();
				break;
			}
			ids.push_back(pNode->id);
			const Exercises::Progress& progress = _pExercises->getProgress(*pNode);
			next = next==ExerciseList::ROOT && progress.grade!=ExerciseReport::DONE ? pNode->id : next;
			QDateTime date;
			for (const Statistics::Attempt& attempt : _pExercises->getStatistics().getAttempts())
			{
				date = attempt.exercise==key ? attempt.date : date;
			}
			if (oldest==ExerciseList::ROOT || date<oldestDate)
			{
				oldest = pNode->id;
				oldestDate = date;
			}
		}
		if (!ids.empty())
		{
			if (pIds)
			{
				*pIds = ids;
			}
			return show(next!=ExerciseList::ROOT ? next : oldest);
		}
	}

	SongAnalysis::WeakPattern pattern = SongAnalysis::describe(getPlays(_selection.size()>1 ? SCOPE_SELECTED : SCOPE_ALL), family);
	pattern = pattern.pattern.isEmpty() ? SongAnalysis::describe(getPlays(SCOPE_ALL), family) : pattern;
	if (pattern.pattern.isEmpty() && pPractice)
	{
		pattern.family = family;
		pattern.pattern = SongPattern::fromKey(pPractice->pattern);
		pattern.note = pPractice->note;
		pattern.tempo = pPractice->tempo;
		pattern.cause = pPractice->cause;
	}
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
	const auto isImported = [&importDirectory](const QString& edition)
	{
		return !importDirectory.isEmpty() && QDir::cleanPath(edition).startsWith(QDir::cleanPath(importDirectory)+"/", Qt::CaseInsensitive);
	};
	const std::vector<SongHistory::Play>& plays = _history.getData().plays;
	const auto itLast = std::find_if(plays.rbegin(), plays.rend(), [&](const SongHistory::Play& play) {return !isImported(play.result.editionDirectory);});
	if (itLast!=plays.rend())
	{
		return itLast->result.editionDirectory;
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

TrainingSong::Options Songs::getTrainingOptions() const
{
	const size_t MAX_PATTERNS = 4;
	const size_t MAX_CONFUSIONS = 3;
	const double RATIO = 0.8;	// Slower than the songs
	const int STEP = 5;
	const int DEFAULT_TEMPO = 90;
	TrainingSong::Options options;
	std::vector<double> tempos;
	for (const SongAnalysis::WeakPattern& pattern : findPatterns(SCOPE_ALL))
	{
		if (options.patterns.size()<MAX_PATTERNS)
		{
			options.patterns.push_back(pattern.pattern);
			tempos.push_back(pattern.tempo);
		}
	}
	for (const SongAnalysis::Confusion& confusion : SongAnalysis::findConfusions(getPlays(SCOPE_ALL)))
	{
		if (options.confusions.size()<MAX_CONFUSIONS)
		{
			options.confusions.push_back({confusion.expected, confusion.played});
		}
	}
	options.tempo = DEFAULT_TEMPO;
	if (!tempos.empty())
	{
		options.tempo = int(std::lround(RATIO**std::min_element(tempos.begin(), tempos.end())/STEP))*STEP;
		options.tempo = std::max(int(TrainingSong::MIN_TEMPO), std::min(int(TrainingSong::MAX_TEMPO), options.tempo));
	}

	// Other fills in each song
	const QDir dir(getTrainingDirectory());
	unsigned int number = 1;
	while (dir.exists(tr("Training Song %1").arg(number)))
	{
		++number;
	}
	options.title = tr("Training Song %1").arg(number);
	options.seed = QRandomGenerator::global()->generate(); // Not the number: the user can choose another title
	return options;
}

QString Songs::getTrainingSounds() const {return QSettings().value("TrainingSongs/Sounds").toString();}
void Songs::setTrainingSounds(const QString& path) {QSettings().setValue("TrainingSongs/Sounds", path);}

QString Songs::getTrainingDirectory() const
{
	const QString directory = QSettings().value("TrainingSongs/Directory").toString();
	return directory.isEmpty() ? QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation)+"/eProDrums/YARG Songs" : directory;
}

void Songs::setTrainingDirectory(const QString& directory) {QSettings().setValue("TrainingSongs/Directory", directory);}

void Songs::makeTrainingSong(const TrainingSong::Options& options, QObject* pContext, const std::function<void(const QString&, const QString&, const TrainingSong::Result&)>& callback)
{
	struct Output
	{
		QString					error;
		QString					text;
		TrainingSong::Result	result;
	};
	const QString sounds = getTrainingSounds();
	const QString directory = getTrainingDirectory();
	const QString edition = getEdition();
	QtConcurrent::run([options, sounds, directory, edition]()
	{
		Output output;
		DrumSamples samples;
		const QString path = sounds.isEmpty() ? DrumSamples::findYarg() : sounds==SIMPLE_SOUNDS ? QString() : sounds;
		output.error = path.isEmpty() ? QString() : samples.load(path);
		output.error = output.error.isEmpty() ? TrainingSong::write(options, samples, directory, output.result) : output.error;
		if (!output.error.isEmpty())
		{
			return output;
		}
		const int seconds = int(std::lround(output.result.length));
		QStringList texts(tr("The song is ready: %1 notes, %2 min %3 s.").arg(output.result.noteCount).arg(seconds/60).arg(seconds%60, 2, 10, QChar('0')));
		if (sounds.isEmpty() && path.isEmpty())
		{
			texts << tr("The drums of YARG were not found: the simple sounds are used.");
		}
		else if (!path.isEmpty() && !samples.getMissing().isEmpty())
		{
			texts << tr("Simple sounds are used for: %1.").arg(samples.getMissing().join(", "));
		}
		const QStringList& folders = edition.isEmpty() ? QStringList() : SongReport::getSongDirectories(edition);
		const QString clean = QDir::cleanPath(directory)+"/";
		const bool bKnown = std::any_of(folders.begin(), folders.end(), [&clean](const QString& folder) {return clean.startsWith(QDir::cleanPath(folder)+"/", Qt::CaseInsensitive);});
		texts << (bKnown ? tr("Scan the songs in YARG to see it.") : tr("Only once: add the folder %1 in the settings of YARG, then scan the songs.").arg(QDir::toNativeSeparators(directory)));
		output.text = texts.join(' ');
		return output;
	}).then(pContext, [callback](const Output& output) {callback(output.error, output.text, output.result);});
}
