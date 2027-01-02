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

#include "SongHistory.h"
#include "SongPassage.h"
#include "SongSections.h"

#include <QtCore/QJsonObject>
#include <QtCore/QObject>
#include <QtCore/QPointer>
#include <QtCore/QString>
#include <QtCore/QTimer>

#include <functional>
#include <vector>

class Exercises;
class LyricsWindow;
class RehearsalView;
class SoundMixer;

/**
 * The songs of a setlist one after the other, for a band in a rehearsal room: the score scrolls, nothing is checked, and the music
 * is played without the instruments of the musicians, in the key of the singer. Each song is presented before it is started.
 */
class Rehearsal : public QObject
{
	Q_OBJECT

signals:
	/// Another song, another state, or a setting of the song
	void signalChanged();

public:
	enum State
	{
		OFF,
		PREPARING,	///< The score is being drawn
		READY,
		PLAYING,
		PROBLEM		///< This song can not be played, see getProblem()
	};

	/// What the main window does
	struct Environment
	{
		Exercises*		pExercises = nullptr;
		SongHistory*	pHistory = nullptr;
		SoundMixer*		pMixer = nullptr;
		std::function<QString(const QString& songId)>												findSongPath;
		std::function<QString(const QString& songId, SongPassage::Exercise& rExercise, QString& rName)>	createScore;	///< Full score of a song. @return Error message
		std::function<void()>																		showFullScreen;
	};

	static constexpr int BEGINNING = -1;
	static constexpr int SPEED_STEP = 5;

	explicit Rehearsal(const Environment& environment, QObject* pParent=nullptr);
	virtual ~Rehearsal();

	/// @return Error message, empty if the first song is presented
	QString start(const QString& setlistId, int index=0, bool bFullScreen=true);
	void stop();
	bool isActive() const {return _state!=OFF;}
	State getState() const {return _state;}

	/// Presents a song, the one which is played stops
	void show(int index);
	void next();
	void previous();

	/// One bar of clicks, then the song from a section. With the loop, this section only, again and again
	/// @param section Index in getSections(), or BEGINNING
	void play(int section);
	void play() {play(_section);}

	/// The user reads the score or chooses bars on it: the presentation is hidden until showPresentation()
	void hidePresentation();
	void showPresentation();
	bool isPresented() const;

	void setLoop(bool state);
	bool isLoop() const {return _bLoop;}

	const SongHistory::Setlist* getSetlist() const {return _environment.pHistory->findSetlist(_setlistId);}
	const SongHistory::Setlist::Item* getItem() const;
	int getIndex() const {return _index;}
	const QString& getProblem() const {return _problem;}
	const std::vector<SongSections::Section>& getSections() const {return _sections;}
	int getSection() const {return _section;}		///< From where the song is played
	void setSection(int section);
	bool isFinished() const {return _bFinished;}	///< The last song was played until its end

	/// Of the song, kept in the setlist
	void setKey(int semitones);
	void setSpeed(int percent);
	int getTempo() const;	///< In quarter notes per minute, 0 without a score
	int getSongKey() const;	///< See MusicKey
	bool hasMusic() const;

	LyricsWindow* getLyricsWindow() const;
	RehearsalView* getView() const;

	/// Instruments which can play, in the order of the buttons
	static const std::vector<int>& getChannels();

	/// "drums, vocals, guitar"
	static QString getBandText(const QStringList& band);

	/// @return Names of the musicians whose sound stays in the music of this song: it has no file for it
	static QStringList getNotRemoved(const QString& songPath, const QStringList& band);
	QStringList getNotRemoved() const;

	/// For the assistant
	QJsonObject toJson() const;

private:
	void setState(State state);
	bool playInstead(bool bLoop);
	void onScore(int request, const QString& error);
	void onShown();
	QString getExerciseKey() const;
	void onStateChanged();
	void changeItem(const std::function<void(SongHistory::Setlist::Item&)>& change);
	void updateBand();
	void prepareNext();	///< One song, see _timerPrepare
	void updateLyricsWindow();

private:
	Environment				_environment;
	QPointer<Exercises>		_pExercises;
	QPointer<RehearsalView>	_pView;
	QPointer<LyricsWindow>	_pLyrics;
	State					_state;
	QString					_setlistId;
	int						_index;
	int						_request;		///< The answers of the previous songs are ignored
	QString					_songId;
	QString					_problem;
	std::vector<SongSections::Section>	_sections;
	int						_section;
	bool					_bLoop;
	bool					_bFinished;
	bool					_bHidden;		///< See hidePresentation()
	bool					_bWasFollowing;
	bool					_bWasMusic;
	bool					_bShowing;		///< The exercise is changed by show()
	QString					_exerciseKey;	///< The one of the song, or the one which was displayed if there is a problem
	int						_lastMeasure;	///< Where the song is
	int						_speed = 100;	///< Last one of the item, see updateBand()
	QTimer					_timerPrepare;	///< One song after the other: the window still answers
	size_t					_prepared;		///< Next one to prepare
	QTimer					_timer;
};
