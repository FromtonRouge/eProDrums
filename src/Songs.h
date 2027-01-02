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

#include "PatternTraining.h"
#include "SongAnalysis.h"
#include "SongCovers.h"
#include "Players.h"
#include "PluginSounds.h"
#include "Ranking.h"
#include "SongHistory.h"
#include "SongReport.h"
#include "YargExercise.h"

#include <QtCore/QObject>
#include <QtCore/QString>
#include <QtCore/QStringList>

#include <functional>
#include <map>
#include <memory>
#include <vector>

class Exercises;
class PatternsWidget;
class QLabel;
class SongTab;
class SongWidget;
class SongsWidget;
class YargCareers;
class YargListener;

/**
 * The songs played in YARG: their list, the setlists, and the patterns to work on. The files of YARG are only read when the user looks at them.
 */
class Songs : public QObject
{
	Q_OBJECT

signals:
	/// The history, the filter, the selection or the setlists have changed
	void signalChanged();

	/// Only the list of the songs has changed, not the patterns: a text is typed...
	void signalListChanged();

	/// See SongHistory::signalProgress()
	void signalProgress(const QString& text);

	/// A song of a setlist is finished. @param text For the user
	void signalSetlist(const QString& text);

	/// An exercise is displayed
	void signalPractice();

	/// The user wants to choose what to reach in this song, see Objective
	void signalObjectiveRequested(const QString& songId);

	/// The score of a whole song which was never played is needed, see createReport()
	void signalScore(const QString& songId);

	/// The user wants some bars of a song which can be not played yet. @param bPractice false only to read them
	void signalBars(const QString& songId, int firstBar, int lastBar, bool bPractice);

	/// The name of a song is clicked in a text, see connectLinks()
	void signalSongClicked(const QString& songId);

	/// The user wants to see the page Players of the settings
	void signalPlayersRequested();

	/// An exercise for YARG is written or removed
	void signalExercisesChanged();

public:
	/// Songs used to find the patterns
	enum Scope
	{
		SCOPE_ALL,		///< With the period and the drum kit of the filter
		SCOPE_SELECTED
	};

	Songs(YargListener* pListener, Exercises* pExercises, SongWidget* pSongWidget, const std::function<QString()>& getKitName, QWidget* pParent);
	virtual ~Songs();

	SongsWidget* getWidget() const {return _pWidget;}	///< In the center
	SongTab* getTab() const {return _pTab;}				///< In the tab Song

	SongHistory& getHistory() {return _history;}
	const SongHistory& getHistory() const {return _history;}
	Exercises& getExercises() const {return *_pExercises;}
	SongCovers& getCovers() {return _covers;}
	Players& getPlayers() const;
	YargCareers& getYargCareers() const {return *_pYargCareers;}

	/// What each player has played, for the ranking
	std::vector<Ranking::Input> getRankingInputs() const;
	static std::vector<Players::Profile> toProfiles(const std::vector<SongHistory::Profile>& profiles);

	/// See Players::resolveProfiles()
	void resolveProfiles();

	/// With their setlists and their practices. @param giveTo Players::GUEST: everything is deleted. @return Error message, empty if it is done
	QString removePlayer(qint64 player, qint64 giveTo);

	/// The history is needed: it is read if it is not known yet
	void use();
	void refresh();

	/// The songs are searched again if they were already needed
	void onDirectoryChanged();

	/// Only the period and the drum kit are common to the list and to the patterns
	const SongAnalysis::Filter& getFilter() const {return _filter;}
	void setFilter(const SongAnalysis::Filter& filter);

	/// Songs selected in the list. The tab displays the report of the first one, or their common patterns
	const QStringList& getSelection() const {return _selection;}
	void setSelection(const QStringList& songIds);

	SongAnalysis::Plays getPlays(Scope scope) const;
	std::vector<SongAnalysis::WeakPattern> findPatterns(Scope scope) const;

	/// What the user plays well or not, with the drum kit of the filter
	const SongAnalysis::Profile& getProfile() const;

	/// Compares the techniques of a song with the whole library
	const SongAnalysis::TechniqueLevels& getLevels() const;

	/// Icons of a song, see SongAnalysis::TechniqueLevels::getTags()
	const std::vector<int>& getTags(const QString& songId) const;

	/// Only the songs with the icon of this technique, or all of them if it was already the case
	void toggleTechnique(int technique);
	bool isTechniqueActive(int technique) const;

	/// With the profile. @param filter Its drum kit is the one of getFilter()
	std::vector<SongAnalysis::Song> getSongs(const SongAnalysis::Filter& filter) const;

	/// For a field where the user types a title or an artist: all the songs, the best match first. Empty without a text
	std::vector<SongAnalysis::Song> searchSongs(const QString& text) const;

	/// For the score of a song which was never played: only its files. @return Not detailed if they are not known
	SongReport createReport(const QString& songId) const;

	/// Folder of a song, or its file in a package, for the music of its exercises. Empty if it is not known
	QString findSongPath(const QString& songId) const;

	/// @param name Name of the song, for the scores which do not have its id: several songs can have the same one
	/// @return Empty if the files are not known
	std::vector<SongReport> findReports(const QString& songId, const QString& name) const;

	/// Where the song of a report is, for findSongPath(): it is not always in the folders of YARG
	void rememberSongPath(const SongReport& report);

	/// The report of the last play of this song is displayed in the tab. @return false if it is not known
	bool showReport(const QString& songId);

	/// @return Last play of this song, null if it was never played
	const SongHistory::Play* findPlay(const QString& songId) const;

	/// Exercises of a pattern: they are written the first time, then the next one to play is displayed
	/// @param family See SongPattern::getFamily(). @param pIds Exercises of this pattern
	/// @return Error message, empty if an exercise is displayed
	QString practice(const QString& family, const std::function<void(const QString&)>& callback=std::function<void(const QString&)>(), std::vector<int>* pIds=nullptr);

	/// The exercises of several patterns are in the list, and the first one which is not done is displayed. @return Error message if there is none
	QString practiceAll(const QStringList& families, const std::function<void(const QString&)>& callback=std::function<void(const QString&)>(), std::vector<int>* pIds=nullptr);

	/// Only to read the exercise that practice() would display: nothing is written in the list
	/// @return Error message, empty if the score is displayed
	QString showScore(const QString& family, const std::function<void(const QString&)>& callback=std::function<void(const QString&)>());

	/// The name of a song in a rich text, for connectLinks(). @param text Begins with this name
	static QString toLink(const QString& songId, const QString& name, const QString& text);

	/// Same thing for an exercise. @param key See ExerciseList::Node::getKey()
	static QString toExerciseLink(const QString& key, const QString& name);

	/// Same thing for a pattern. @param family See SongPattern::getFamily()
	static QString toPatternLink(const QString& family, const QString& name, const QString& text);

	/// @param onSong Receives the id of the song which is clicked. @param onExercise Same thing with the key of an exercise. @param onPattern And with the family of a pattern
	typedef std::function<void(const QString&)> OnLink;
	static void connectLinks(QLabel* pLabel, const OnLink& onSong, const OnLink& onExercise=OnLink(), const OnLink& onPattern=OnLink());

	const SongHistory::Practice* findPractice(const QString& family) const;
	PatternTraining::Progress getProgress(const SongHistory::Practice& practice) const;

	/// What to do now
	struct Task
	{
		QString	family;
		QString	name;
		QString	reason;		///< "Review: last time 3 days ago"
		bool	bReview;
	};
	std::vector<Task> getToday() const;

	/// @return Id of the setlist
	QString createSetlist(const QString& name, const std::vector<SongAnalysis::Song>& songs, int technique=-1);

	/// A number is added if another setlist has this name
	void renameSetlist(const QString& id, const QString& name);

	/// The songs which are already there are not added again. @return Count of the new ones
	int addToSetlist(const QString& id, const QStringList& songIds);

	/// The previous results of the setlist are forgotten, and the other setlists are stopped
	void startSetlist(const QString& id);
	void stopSetlist(const QString& id);

	/// The playlist is written for the edition of YARG which was played the last. @return Error message, empty if it is written
	QString sendToYarg(const QString& id, QString* pText=nullptr);

	/// Also in YARG if it was sent there. @return Error message, empty if it is done
	QString removeSetlist(const QString& id);

	// ----- Exercises for YARG

	/// Value of the setting of the sounds for the computed ones
	static const char* const SIMPLE_SOUNDS;

	/// And for the ones of the plugin of the mixer
	static const char* const PLUGIN_SOUNDS;
	void setPluginSounds(const std::function<PluginSounds()>& getSounds) {_getPluginSounds = getSounds;}
	PluginSounds getPluginSounds() const {return _getPluginSounds ? _getPluginSounds() : PluginSounds();}

	/// See DrumSamples::load(). Empty for the sounds of YARG, or SIMPLE_SOUNDS, or PLUGIN_SOUNDS
	QString getExerciseSounds() const;
	void setExerciseSounds(const QString& path);

	/// Folder shown by the user to find the sounds of YARG, empty if it was never needed
	QString getYargFolder() const;
	void setYargFolder(const QString& directory);

	/// The pads which are missing in the sounds of the user have the ones of YARG
	bool isFilledWithYarg() const;
	void setFilledWithYarg(bool bFilled);

	/// Folder of the exercises, YARG must know it
	QString getExerciseDirectory() const;
	void setExerciseDirectory(const QString& directory);

	/// @return true if this folder is in the folders of songs of YARG
	bool isKnownByYarg(const QString& directory) const;

	/// Where the sounds of an exercise come from: the user knows it before anything is written
	struct ExerciseSounds
	{
		enum Source
		{
			YARG,
			SIMPLE,
			USER,
			PLUGIN
		};

		int									source = YARG;
		bool								bFound = true;	///< False: the sounds of YARG, or the ones of the user, are not there. The simple ones would be used
		QString								directory;		///< Where they are
		int									fileCount = 0;
		QStringList							missing;		///< Pads without a sound: they have the simple ones
		QString								pluginName;
		QString								error;			///< Why the sounds of the user can not be read
		std::shared_ptr<const DrumSamples>	pSamples;		///< Never null

		bool isSimple() const {return source==SIMPLE || !bFound;}
		bool canBeFilled() const {return source==USER || source==PLUGIN;} ///< With the ones of YARG
		QString getName() const;	///< "Drums of YARG"
		QString getText() const;	///< One sentence for the user
	};

	/// What is needed to read them in another thread
	struct SoundsSource
	{
		QString			sounds;		///< See getExerciseSounds()
		QString			yargFolder;
		bool			bFilled = false;
		PluginSounds	plugin;
	};
	SoundsSource getSoundsSource() const {return getSoundsSource(getExerciseSounds(), isFilledWithYarg());}
	SoundsSource getSoundsSource(const QString& sounds, bool bFilled) const;

	/// The files are read: not in the thread of the windows
	static ExerciseSounds readSounds(const SoundsSource& source);

	/// In another thread, with the settings. @param pContext The callback is not called if this object is deleted before the end
	void loadSounds(QObject* pContext, const std::function<void(const ExerciseSounds&)>& callback) const;

	/// What eProDrums proposes for a new exercise
	struct ExerciseProposal
	{
		YargExercise::Recipe			recipe;			///< With the parts chosen by default
		std::vector<YargExercise::Part>	others;			///< Proposed, but not in the exercise
		int								minTempo = 0;	///< Of the songs where the patterns are missed, 0 if there is none
		int								maxTempo = 0;
		QStringList						problems;		///< Songs whose bars can not be read
	};

	/// Without the real bars of the songs: nothing is read, it is fast
	ExerciseProposal getExerciseIdea() const;

	/// With the real bars of the songs where the patterns are missed: the songs are read in another thread
	void prepareExercise(QObject* pContext, const std::function<void(const ExerciseProposal&)>& callback) const;

	/// Other invented fills, with the pads that the user mixes up. @param firstNumber Of their names
	std::vector<YargExercise::Part> createFills(int count, unsigned int seed, int firstNumber) const;

	/// How many exercises are in the folder. It is only read again when eProDrums changes it, or with bRead
	int getExerciseCount(bool bRead=false) const;

	/**
	 * Window of the exercises for YARG.
	 * @param exerciseIds Exercises and folders of the list for a new exercise. Empty: what the user misses the most in their songs
	 * @param bManager The exercises which are already written are displayed first
	 */
	void showExerciseWindow(const std::vector<int>& exerciseIds, bool bManager);

	/// "Drum Exercise 2": the first one which is not in the folder
	QString getNewExerciseTitle() const;

	/**
	 * In another thread.
	 * @param replaced Folder of the exercise which is written again, empty for a new one
	 * @param callback Error message, then text for the user if there is no error
	 */
	void writeExercise(const YargExercise::Recipe& recipe, const QString& replaced, QObject* pContext,
		const std::function<void(const QString&, const QString&, const YargExercise::Result&)>& callback);

	/// An exercise of the folder, with its plays in YARG
	struct WrittenExercise
	{
		YargExercise::Info	info;
		int					playCount = 0;
		double				lastPercent = 0;
		double				bestPercent = 0;
		SongResult			lastResult;		///< Not valid if it was never played
	};

	/// The last one first
	std::vector<WrittenExercise> getWrittenExercises() const;

	/// Result of each part in the last play: its replay is read in another thread. Empty if it is not known
	void readExerciseResults(const WrittenExercise& exercise, QObject* pContext, const std::function<void(const std::vector<YargExercise::PartResult>&)>& callback) const;

	/// To the recycle bin. @param pRemoved Receives how many are removed. @return Error messages, empty if all of them are removed
	QString removeExercises(const QStringList& directories, int* pRemoved=nullptr);

	/// @return Folder of the edition of YARG which was played the last, or of the only one that knows songs. Empty if it is not known
	QString getEdition() const;

private:
	int findNextExercise(const SongHistory::Practice& practice) const;
	SongAnalysis::WeakPattern describePattern(const QString& family) const;
	void updatePlayer();

	/// @param id The setlist which can already have this name
	QString getSetlistName(const QString& name, const QString& id=QString()) const;

private:
	std::function<PluginSounds()>	_getPluginSounds;
	SongHistory					_history;
	std::map<QString, QString>	_songPaths;		///< See rememberSongPath()
	SongCovers					_covers;
	YargCareers*				_pYargCareers;
	YargListener*				_pListener;
	mutable int					_exerciseCount;	///< -1 if it is not read
	Exercises*					_pExercises;
	SongWidget*					_pSongWidget;
	std::function<QString()>	_getKitName;
	SongsWidget*				_pWidget;
	SongTab*					_pTab;
	SongAnalysis::Filter		_filter;
	QStringList					_selection;
	bool						_bUsed;

	/// The last patterns of all the songs, long to find
	mutable std::vector<SongAnalysis::WeakPattern>	_patterns;
	mutable QDate									_patternsDate;	///< Not valid if they must be found again
	int												_revision;		///< Data of these patterns
	mutable SongAnalysis::Profile					_profile;
	mutable std::unique_ptr<SongAnalysis::TechniqueLevels>	_pLevels;
	mutable std::map<QString, std::vector<int>>		_tags;			///< With the same revision as the levels
	mutable int										_levelsRevision = -1;
	mutable std::pair<int, QString>					_profileKey;	///< Revision of the history, and drum kit
};
