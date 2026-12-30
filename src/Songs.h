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
#include "SongHistory.h"
#include "SongReport.h"
#include "TrainingSong.h"

#include <QtCore/QObject>
#include <QtCore/QString>
#include <QtCore/QStringList>

#include <functional>
#include <map>
#include <memory>
#include <vector>

class Exercises;
class PatternsWidget;
class SongTab;
class SongWidget;
class SongsWidget;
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

	/// For the score of a song which was never played: only its files. @return Not detailed if they are not known
	SongReport createReport(const QString& songId) const;

	/// The report of the last play of this song is displayed in the tab. @return false if it is not known
	bool showReport(const QString& songId);

	/// @return Last play of this song, null if it was never played
	const SongHistory::Play* findPlay(const QString& songId) const;

	/// Exercises of a pattern: they are written the first time, then the next one to play is displayed
	/// @param family See SongPattern::getFamily(). @param pIds Exercises of this pattern
	/// @return Error message, empty if an exercise is displayed
	QString practice(const QString& family, const std::function<void(const QString&)>& callback=std::function<void(const QString&)>(), std::vector<int>* pIds=nullptr);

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

	/// Usual sounds of the training songs: the computed ones
	static const char* const SIMPLE_SOUNDS;

	/// What the user misses the most: patterns, and pads that are mixed up
	TrainingSong::Options getTrainingOptions() const;

	/// See DrumSamples::load(). Empty for the sounds of YARG, or SIMPLE_SOUNDS
	QString getTrainingSounds() const;
	void setTrainingSounds(const QString& path);

	/// Folder of the training songs, YARG must know it
	QString getTrainingDirectory() const;
	void setTrainingDirectory(const QString& directory);

	/**
	 * In another thread.
	 * @param pContext The callback is not called if this object is deleted before the end
	 * @param callback Error message, then text for the user if there is no error
	 */
	void makeTrainingSong(const TrainingSong::Options& options, QObject* pContext, const std::function<void(const QString&, const QString&, const TrainingSong::Result&)>& callback);

	/// @return Folder of the edition of YARG which was played the last, or of the only one that knows songs. Empty if it is not known
	QString getEdition() const;

private:
	/// @param id The setlist which can already have this name
	QString getSetlistName(const QString& name, const QString& id=QString()) const;

private:
	SongHistory					_history;
	SongCovers					_covers;
	YargListener*				_pListener;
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
