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

#include "Rehearsal.h"
#include "ExercisePlayer.h"
#include "Exercises.h"
#include "ExercisesWidget.h"
#include "LyricsWindow.h"
#include "MusicKey.h"
#include "RehearsalView.h"
#include "ScoreView.h"
#include "SongAudio.h"
#include "SongMusic.h"
#include "SoundMixer.h"

#include <QtCore/QJsonArray>

#include <algorithm>
#include <cmath>

namespace
{
	const int PERIOD(200);	///< In ms, to know where the song is when it is stopped
	const int PREPARE_PERIOD(50);

	const char* const STATES[] = {"off", "score being drawn", "waiting to start", "playing", "problem"};
}

Rehearsal::Rehearsal(const Environment& environment, QObject* pParent): QObject(pParent),
	_environment(environment),
	_pExercises(environment.pExercises),
	_pView(new RehearsalView(this, environment.pExercises->getView())),
	_pLyrics(new LyricsWindow(&environment.pExercises->getPlayer(), qobject_cast<QWidget*>(pParent))),
	_state(OFF),
	_index(0),
	_request(0),
	_section(BEGINNING),
	_bLoop(false),
	_bFinished(false),
	_bHidden(false),
	_bWasFollowing(false),
	_bWasMusic(false),
	_bShowing(false),
	_lastMeasure(0),
	_prepared(0)
{
	_pLyrics->findSongPath = _environment.findSongPath;
	ExercisePlayer* pPlayer = &_environment.pExercises->getPlayer();
	connect(pPlayer, &ExercisePlayer::signalStateChanged, this, &Rehearsal::onStateChanged, Qt::QueuedConnection); // The player has finished its work
	connect(_environment.pExercises, &Exercises::signalShown, this, &Rehearsal::onShown); // Before this exercise is played
	connect(_environment.pExercises, &Exercises::signalKeyChanged, this, [this](const QString& songId)
	{
		if (isActive() && songId==_songId) // Also changed with the menu of the music, or on the full screen
		{
			const int key = _environment.pExercises->getMusicKey(songId);
			if (getItem() && getItem()->key==key) // Changed by the setlist, or only the key of the song is known now
			{
				emit signalChanged();
				return;
			}
			changeItem([key](SongHistory::Setlist::Item& rItem) {rItem.key = key;});
		}
		updateLyricsWindow();
	});
	connect(_environment.pHistory, &SongHistory::signalChanged, this, [this]()
	{
		if (!isActive())
		{
			return;
		}
		const SongHistory::Setlist* pSetlist = getSetlist();
		const auto it = !pSetlist ? std::vector<SongHistory::Setlist::Item>::const_iterator()
			: std::find_if(pSetlist->items.begin(), pSetlist->items.end(), [this](const SongHistory::Setlist::Item& item) {return item.songId==_songId;});
		if (!pSetlist || it==pSetlist->items.end()) // Removed
		{
			stop();
			return;
		}
		_index = int(it-pSetlist->items.begin()); // The songs can be moved
		updateBand();
		emit signalChanged();
	});
	connect(this, &Rehearsal::signalChanged, this, &Rehearsal::updateLyricsWindow);
	_environment.pExercises->playInstead = [this](bool bLoop) {return playInstead(bLoop);};
	connect(_pLyrics, &LyricsWindow::signalPlay, _environment.pExercises->getWidget(), &ExercisesWidget::togglePlay);
	connect(_pLyrics, &LyricsWindow::signalVisible, this, &Rehearsal::signalChanged);
	_timerPrepare.setInterval(PREPARE_PERIOD);
	connect(&_timerPrepare, &QTimer::timeout, this, &Rehearsal::prepareNext);
	_timer.setInterval(PERIOD);
	connect(&_timer, &QTimer::timeout, this, [this]()
	{
		const ExercisePlayer& player = _environment.pExercises->getPlayer();
		if (player.isPlaying())
		{
			_lastMeasure = player.getScore().findMeasure(player.getPosition().moment);
		}
	});
}

Rehearsal::~Rehearsal()
{
	if (_pExercises) // The main window deletes its children in any order
	{
		_pExercises->playInstead = nullptr;
	}
	disconnect(_pLyrics, nullptr, this, nullptr);
	delete _pView; // In the score of the exercises
	delete _pLyrics;
}

LyricsWindow* Rehearsal::getLyricsWindow() const {return _pLyrics;}
RehearsalView* Rehearsal::getView() const {return _pView;}

const std::vector<int>& Rehearsal::getChannels()
{
	static const std::vector<int> CHANNELS = {SoundMixer::DRUMS, SoundMixer::VOCALS, SoundMixer::GUITAR, SoundMixer::BASS, SoundMixer::KEYS};
	return CHANNELS;
}

QString Rehearsal::getBandText(const QStringList& band)
{
	QStringList names;
	for (int channel : getChannels())
	{
		if (band.contains(SoundMixer::getKey(channel))) {names << SoundMixer::getName(channel).toLower();}
	}
	return names.join(", ");
}

QStringList Rehearsal::getNotRemoved(const QString& songPath, const QStringList& band)
{
	const SongAudio::Files files = SongAudio::find(songPath);
	QStringList names;
	if (files.isEmpty())
	{
		return names;
	}
	SongMusic::Plan plan;
	plan.paths = files.paths;
	plan.drumPaths = files.drumPaths;
	const std::vector<SongMusic::Plan::Part> parts = plan.getParts();
	for (int channel : getChannels())
	{
		const bool bPart = std::any_of(parts.begin(), parts.end(), [channel](const SongMusic::Plan::Part& part) {return part.channel==channel || (channel==SoundMixer::DRUMS && SoundMixer::isDrumFile(part.channel));});
		if (!bPart && band.contains(SoundMixer::getKey(channel)))
		{
			names << SoundMixer::getName(channel).toLower();
		}
	}
	return names;
}

QStringList Rehearsal::getNotRemoved() const
{
	const SongHistory::Setlist* pSetlist = getSetlist();
	return pSetlist && _environment.findSongPath ? getNotRemoved(_environment.findSongPath(_songId), pSetlist->band) : QStringList();
}

const SongHistory::Setlist::Item* Rehearsal::getItem() const
{
	const SongHistory::Setlist* pSetlist = getSetlist();
	return pSetlist && _index>=0 && _index<int(pSetlist->items.size()) ? &pSetlist->items[size_t(_index)] : nullptr;
}

void Rehearsal::setState(State state)
{
	_state = state;
	state==PLAYING ? _timer.start() : _timer.stop();
	_pView->setVisible(isPresented());
	_pView->showBack(_bHidden && (_state==READY || _state==PROBLEM || _state==PREPARING));
	if (isPresented())
	{
		_pView->raise();
		_pView->setFocus();
	}
	emit signalChanged();
}

bool Rehearsal::isPresented() const
{
	return _state!=OFF && _state!=PLAYING && !_bHidden;
}

QString Rehearsal::start(const QString& setlistId, int index, bool bFullScreen)
{
	const SongHistory::Setlist* pSetlist = _environment.pHistory->findSetlist(setlistId);
	if (!pSetlist || pSetlist->items.empty())
	{
		return tr("This setlist has no song.");
	}
	if (!isActive())
	{
		_bWasFollowing = _environment.pExercises->getWidget()->isFollowing();
		_bWasMusic = _environment.pExercises->getWidget()->isMusic();
	}
	_setlistId = setlistId;
	_bLoop = false;
	_bHidden = false;
	_environment.pExercises->getWidget()->setFollowing(true);
	_environment.pExercises->getWidget()->setMusic(true);
	show(std::clamp(index, 0, int(pSetlist->items.size())-1));
	_prepared = size_t(_index)+1;
	_timerPrepare.start();
	if (bFullScreen && _environment.showFullScreen)
	{
		_environment.showFullScreen();
	}
	return QString();
}

void Rehearsal::stop()
{
	if (!isActive())
	{
		return;
	}
	++_request;
	Exercises& rExercises = *_environment.pExercises;
	ExercisePlayer& rPlayer = rExercises.getPlayer();
	_songId.clear();
	_bHidden = false;
	setState(OFF);
	_pLyrics->hide();
	rExercises.stop();
	rPlayer.setBarClicks(true);
	rPlayer.setCountHeard(false);
	rExercises.setRehearsal(Exercises::RehearsedSong());
	rExercises.getWidget()->setFollowing(_bWasFollowing);
	rExercises.getWidget()->setMusic(_bWasMusic);
	_environment.pMixer->setBand(SoundMixer::Band());
}

void Rehearsal::show(int index)
{
	const SongHistory::Setlist* pSetlist = getSetlist();
	if (!pSetlist || index<0 || index>=int(pSetlist->items.size()))
	{
		return;
	}
	Exercises& rExercises = *_environment.pExercises;
	const int request = ++_request;
	_songId.clear(); // Nothing which happens now is about the new song
	rExercises.stop();
	_index = index;
	const SongHistory::Setlist::Item item = pSetlist->items[size_t(index)];
	_songId = item.songId;
	_problem.clear();
	_sections.clear();
	_section = BEGINNING;
	_bLoop = false;
	_bFinished = false;
	_bHidden = false;
	rExercises.setRehearsal(Exercises::RehearsedSong{_songId, item.key});
	updateBand();
	setState(PREPARING);

	SongPassage::Exercise exercise;
	QString name;
	QString error = _environment.createScore(_songId, exercise, name);
	if (error.isEmpty())
	{
		_bShowing = true;
		error = rExercises.showSong(name.isEmpty() ? item.title : name, exercise.name, exercise, [this, request](const QString& result) {onScore(request, result);});
		_bShowing = false;
	}
	_exerciseKey = getExerciseKey();
	if (!error.isEmpty() && request==_request)
	{
		_problem = error;
		setState(PROBLEM);
	}
}

/// The scores of the other songs are drawn while the musicians look at the first one
void Rehearsal::prepareNext()
{
	const SongHistory::Setlist* pSetlist = getSetlist();
	if (!isActive() || !pSetlist || _prepared>=pSetlist->items.size())
	{
		_timerPrepare.stop();
		return;
	}
	if (_state==PLAYING)
	{
		return; // Later: nothing must disturb the music
	}
	SongPassage::Exercise exercise;
	QString name;
	if (_environment.createScore(pSetlist->items[_prepared++].songId, exercise, name).isEmpty())
	{
		_environment.pExercises->prepareScores({exercise});
	}
}

void Rehearsal::onScore(int request, const QString& error)
{
	if (request!=_request || _state!=PREPARING)
	{
		return;
	}
	const Score& score = _environment.pExercises->getPlayer().getScore();
	if (!error.isEmpty() || score.isEmpty())
	{
		_problem = error.isEmpty() ? tr("The score of this song could not be drawn.") : error;
		setState(PROBLEM);
		return;
	}
	_sections = _environment.pExercises->getSections();
	_environment.pExercises->getWidget()->setTempo(getTempo());
	setState(READY);
}

QString Rehearsal::getExerciseKey() const
{
	const ExerciseList::Node* pNode = _environment.pExercises->getCurrentNode();
	return pNode ? pNode->getKey() : QString();
}

/// The user has chosen another exercise in the list: they do something else
void Rehearsal::onShown()
{
	if (isActive() && !_bShowing && getExerciseKey()!=_exerciseKey)
	{
		stop();
	}
}

int Rehearsal::getTempo() const
{
	const Score& score = _environment.pExercises->getPlayer().getScore();
	const SongHistory::Setlist::Item* pItem = getItem();
	if (!pItem || score.isEmpty() || score.getSong().id!=_songId)
	{
		return 0;
	}
	return std::clamp(int(std::lround(score.getSong().tempo*pItem->speed/100.)), int(ExercisePlayer::MIN_TEMPO), int(ExercisePlayer::MAX_TEMPO));
}

void Rehearsal::play(int section)
{
	if (_state!=READY)
	{
		return;
	}
	Exercises& rExercises = *_environment.pExercises;
	_section = section>=0 && section<int(_sections.size()) ? section : int(BEGINNING);
	_bFinished = false;
	_bHidden = false;
	const int count = rExercises.getPlayer().getScore().getMeasureCount();
	const int first = _section<0 ? 0 : _sections[size_t(_section)].measure;
	const int end = _bLoop && _section>=0 ? _sections[size_t(_section)].end : count;
	_lastMeasure = first;
	rExercises.getWidget()->setTempo(getTempo()); // Some bars can have been played slower
	rExercises.practice(first, std::max(first, end-1), getTempo(), _bLoop ? 0 : 1, true);
	if (rExercises.getPlayer().isPlaying())
	{
		setState(PLAYING);
	}
}

void Rehearsal::onStateChanged()
{
	const ExercisePlayer& player = _environment.pExercises->getPlayer();
	if (!isActive() || _state==PREPARING)
	{
		return;
	}
	if (player.isPlaying())
	{
		if (_state==READY) // With the button of the full screen: some bars of the score
		{
			setState(PLAYING);
		}
		return;
	}
	if (_state!=PLAYING)
	{
		return;
	}
	const bool bWhole = player.getTake().lastMeasure<0 || player.getTake().lastMeasure==player.getScore().getMeasureCount()-1;
	if (player.isStopped() || !bWhole || _bHidden)
	{
		// From the section where the musicians have stopped
		if (player.isStopped() && !_bHidden && !_bLoop)
		{
			const auto it = std::upper_bound(_sections.begin(), _sections.end(), _lastMeasure, [](int measure, const SongSections::Section& section) {return measure<section.measure;});
			_section = it==_sections.begin() ? int(BEGINNING) : int(it-_sections.begin())-1;
		}
		updateBand(); // The tempo can have been changed during the song
		setState(READY);
		return;
	}
	const SongHistory::Setlist* pSetlist = getSetlist();
	if (pSetlist && _index+1<int(pSetlist->items.size()))
	{
		next();
		return;
	}
	_section = BEGINNING;
	_bFinished = true;
	setState(READY);
}

void Rehearsal::next()
{
	show(_index+1);
}

void Rehearsal::previous()
{
	show(_index-1);
}

void Rehearsal::hidePresentation()
{
	if (isPresented())
	{
		_bHidden = true;
		setState(_state);
		_environment.pExercises->getView()->setFocus();
	}
}

void Rehearsal::showPresentation()
{
	if (_bHidden)
	{
		_bHidden = false;
		updateBand(); // The tempo of the song comes back
		setState(_state);
	}
}

/// Space or the button of the exercises. The bars that the user has chosen on the score are played as usual
bool Rehearsal::playInstead(bool bLoop)
{
	if (!isActive() || (_bHidden && _environment.pExercises->getSelectedMeasures().first>=0))
	{
		return false;
	}
	const int tempo = _environment.pExercises->getWidget()->getTempo();
	if (_bHidden && _state==READY && tempo!=getTempo()) // Chosen by the user beside the score: the one of this song from now on
	{
		setSpeed(int(std::lround(100*tempo/_environment.pExercises->getPlayer().getScore().getSong().tempo)));
	}
	setLoop(_bLoop || bLoop);
	play();
	return true;
}

void Rehearsal::setSection(int section)
{
	section = std::clamp(section, int(BEGINNING), int(_sections.size())-1);
	if (_state==READY && section!=_section)
	{
		_section = section;
		_bFinished = false;
		emit signalChanged();
	}
}

int Rehearsal::getSongKey() const
{
	return _environment.pExercises->getSongKey(_songId);
}

bool Rehearsal::hasMusic() const
{
	return !_environment.pExercises->findMusic(_songId).isEmpty();
}

void Rehearsal::setLoop(bool state)
{
	if (state!=_bLoop)
	{
		_bLoop = state;
		emit signalChanged();
	}
}

void Rehearsal::changeItem(const std::function<void(SongHistory::Setlist::Item&)>& change)
{
	const SongHistory::Setlist* pSetlist = getSetlist();
	if (getItem())
	{
		SongHistory::Setlist setlist = *pSetlist;
		change(setlist.items[size_t(_index)]);
		_environment.pHistory->setSetlist(setlist); // See signalChanged() of the history
	}
}

void Rehearsal::setKey(int semitones)
{
	if (isActive())
	{
		semitones = std::clamp(semitones, -SongMusic::MAX_KEY, int(SongMusic::MAX_KEY));
		changeItem([semitones](SongHistory::Setlist::Item& rItem) {rItem.key = semitones;});
	}
}

void Rehearsal::setSpeed(int percent)
{
	if (isActive())
	{
		percent = std::clamp(percent, SongHistory::MIN_SPEED, SongHistory::MAX_SPEED);
		changeItem([percent](SongHistory::Setlist::Item& rItem) {rItem.speed = percent;});
	}
}

/// The settings of the setlist and of the song are used at once, the ones of the mixer and of the exercises stay as they are
void Rehearsal::updateBand()
{
	const SongHistory::Setlist* pSetlist = getSetlist();
	const SongHistory::Setlist::Item* pItem = getItem();
	if (!pItem)
	{
		return;
	}
	SoundMixer::Band band;
	band.bActive = true;
	for (int channel : getChannels())
	{
		if (pSetlist->band.contains(SoundMixer::getKey(channel))) {band.played.insert(channel);}
	}
	_environment.pMixer->setBand(band);
	Exercises& rExercises = *_environment.pExercises;
	rExercises.getPlayer().setBarClicks(pSetlist->bClicks);
	rExercises.getPlayer().setCountHeard(true);
	rExercises.setRehearsal(Exercises::RehearsedSong{_songId, pItem->key});
	if (getTempo()>0 && !rExercises.getPlayer().isPlaying() && (!_bHidden || pItem->speed!=_speed)) // Beside the score, the user can choose another one
	{
		rExercises.getWidget()->setTempo(getTempo());
	}
	_speed = pItem->speed;
}

void Rehearsal::updateLyricsWindow()
{
	const SongHistory::Setlist::Item* pItem = isActive() ? getItem() : nullptr;
	const Exercises& exercises = *_environment.pExercises;
	const QString songId = pItem ? pItem->songId : _environment.pExercises->getPlayer().getScore().getSong().id;
	const SongHistory::Song* pSong = _environment.pHistory->getData().find(songId);
	const int key = exercises.getMusicKey(songId);
	const int songKey = exercises.getSongKey(songId);
	_pLyrics->setTexts(pItem ? pItem->title : pSong ? pSong->title : QString(), key==0 && songKey==MusicKey::UNKNOWN ? QString() : MusicKey::getText(songKey, key));
}

QJsonObject Rehearsal::toJson() const
{
	QJsonObject object{{"state", STATES[_state]}};
	const SongHistory::Setlist* pSetlist = getSetlist();
	const SongHistory::Setlist::Item* pItem = getItem();
	if (!isActive() || !pItem)
	{
		return object;
	}
	object["setlist"] = pSetlist->name;
	object["song"] = pItem->title;
	object["artist"] = pItem->artist;
	object["number"] = _index+1;
	object["count"] = int(pSetlist->items.size());
	object["key_semitones"] = pItem->key;
	object["speed_percent"] = pItem->speed;
	object["note"] = pItem->note;
	object["tempo"] = getTempo();
	object["loop"] = _bLoop;
	object["who_plays"] = QJsonArray::fromStringList(pSetlist->band);
	const QStringList notRemoved = getNotRemoved();
	if (!notRemoved.isEmpty())
	{
		object["still_heard"] = QJsonArray::fromStringList(notRemoved);
	}
	if (_state==PROBLEM)
	{
		object["problem"] = _problem;
	}
	QJsonArray sections;
	for (const SongSections::Section& section : _sections) {sections.append(section.name);}
	object["sections"] = sections;
	object["section"] = _section<0 ? QJsonValue() : QJsonValue(_sections[size_t(_section)].name);
	object["finished"] = _bFinished;
	object["lyrics_window"] = _pLyrics->isVisible();
	return object;
}
