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

#include "SongPassage.h"
#include "SongPattern.h"
#include "SongResult.h"
#include "SongTechniques.h"

#include <QtCore/QByteArray>
#include <QtCore/QDate>
#include <QtCore/QObject>
#include <QtCore/QString>
#include <QtCore/QStringList>

#include <atomic>
#include <functional>
#include <map>
#include <memory>
#include <vector>

struct sqlite3;

/**
 * All the songs played with the drums in YARG, and what was missed in each of them. YARG only keeps the scores and the replays:
 * they are compared with the notes of the songs once, then what is found is kept in a small database of eProDrums. Nothing is changed in YARG.
 */
class SongHistory : public QObject
{
	Q_OBJECT

public:
	/// Charter of the songs made by eProDrums
	static const char* const CHARTER;

signals:
	/// The songs are read again, or a setlist has changed
	void signalChanged();

	/// @param text Empty when it is finished
	void signalProgress(const QString& text);

public:
	/// A song, played or not
	struct Song
	{
		QString		id;			///< See getSongId()
		QByteArray	checksum;	///< Empty if YARG does not know it
		QString		title;
		QString		artist;
		QString		path;		///< Folder, or file in a package. Empty if the song is not found on this computer
		QString		style;
		QString		year;
		QString		charter;
		int			drums = -1;	///< Difficulty from 0 to 6
		double		tempo = 0;	///< Quarter notes per minute, on average. 0 if it is not known
		double		length = 0;	///< In s, time of the last note
		SongBeats	beats;		///< Its patterns, without any missed note. Empty if they can not be read
		SongTechniques	techniques;	///< Fills, rolls, double pedal...
		int			eliteNotes = 0;	///< Notes of its track for the Elite Drums in Expert, 0 without this track

		QString getName() const {return artist.isEmpty() ? title : title+" - "+artist;}

		/// false if the song has no drums, or if they can not be read
		bool hasNotes() const {return length>0;}

		/// Made by eProDrums: it does not count in the averages
		bool isTraining() const;
	};

	struct Play
	{
		SongResult	result;
		QString		songId;
		QString		kit;			///< Drum kit of eProDrums, empty if it is not known
		bool		bRead = false;	///< The beats are known
		QString		problem;		///< Why they are not
		SongBeats	beats;
	};

	struct Data
	{
		std::vector<Play>		plays;		///< The oldest one first
		std::map<QString, Song>	songs;		///< By id. The ones which were played, and all the other ones of the folders of YARG
		QStringList				missing;	///< Songs which were played, but are not in these folders

		const Song* find(const QString& songId) const;
	};

	/// Songs to play one after the other
	struct Setlist
	{
		struct Item
		{
			QString		songId;
			QByteArray	checksum;
			QString		title;
			QString		artist;
			double		length = 0;		///< In s, 0 if it is not known
			double		percent = -1;	///< Result since the setlist was started, -1 if it is not played
		};

		QString				id;			///< Unique: the file of YARG has the same one
		QString				name;
		std::vector<Item>	items;
		bool				bStarted = false;
		QString				edition;	///< Folder of YARG where it was sent, empty if it is not there
		int					technique = -1;	///< See SongTechniques, if the songs were chosen for it

		/// @return Index of the first song which is not played, -1 if there is none
		int getNext() const;
		bool contains(const QString& songId) const;
		double getLength() const;
	};

	/// A pattern that the user has practiced: its exercises stay the same, their results are found with their notes
	struct Practice
	{
		QString		family;			///< See SongPattern::getFamily()
		QString		pattern;
		int			note = -1;		///< Index of the missed note
		QDate		date;			///< First exercise
		double		rate = 0;		///< Missed notes at this moment, from 0 to 1
		double		usualRate = 0;	///< Other notes at the same speed
		double		tempo = 120;
		int			cause = 0;		///< See SongAnalysis::Cause
		QStringList	exercises;		///< Keys, see ExerciseList::Node::getKey()
		std::vector<SongPassage::Exercise>	scores;	///< The same ones, to write them in another exercise pack
	};

public:
	explicit SongHistory(QObject* pParent=nullptr);
	virtual ~SongHistory();

	static QString getDefaultPath();

	/// Folder of the songs played on other computers, beside the file. Empty if the file is not open
	QString getImportDirectory() const;

	/// @return Error message, empty if it is open
	QString open(const QString& path);

	/// Checksum of the notes, or name of the song without it
	static QString getSongId(const SongResult& result);

	/// The files of YARG are read in another thread, see signalChanged(). Fast when there is nothing new
	/// @param directories Folders of the saved data of YARG
	/// @param bAll The folders of the songs are also read again. It is always the case the first time
	void refresh(const QStringList& directories, bool bAll=false);
	bool isReading() const {return _bReading;}

	/// At least once since eProDrums is started
	bool isRead() const {return _bRead;}

	const Data& getData() const {return *_pData;}

	/// Folder of a song, or its file in a package: in the songs which are read, otherwise in the library found the last time. Empty if it is not known
	QString findPath(const QString& songId) const;

	/// Another number when the songs or the plays have changed, and not only the setlists
	int getRevision() const {return _revision;}

	/// Only for the tests and the images of the help: nothing is read
	void setData(const Data& data);

	/// The drum kit is only known when the song is played while eProDrums is open
	void setKit(const SongResult& result, const QString& kit);
	QStringList getKits() const;

	const std::vector<Setlist>& getSetlists() const {return _setlists;}
	const Setlist* findSetlist(const QString& id) const;

	/// @param setlist Replaces the one with the same id, or is added
	void setSetlist(const Setlist& setlist);
	void removeSetlist(const QString& id);
	static QString createSetlistId();

	/// The song is ticked in the setlists which are started
	/// @return Id of the setlist, empty if the song is in none of them
	QString onResult(const SongResult& result);

	const std::vector<Practice>& getPractices() const {return _practices;}
	void setPractice(const Practice& practice);

	/// Called from time to time. @return Stops if it is false
	typedef std::function<bool(const QString& text)> Progress;

	/**
	 * What refresh() does, without another thread.
	 * @param bSearch The folders of the songs are read again. Otherwise only if a song which was played is not known
	 * @param missing Songs which were not found the last time: they are not searched again
	 */
	static Data read(const QString& path, const QStringList& directories, const Progress& progress=Progress(), bool bSearch=true, const QStringList& missing=QStringList());

private:
	SongHistory(const SongHistory&);
	SongHistory& operator=(const SongHistory&);

	void readSetlists();
	void onRead(const std::shared_ptr<Data>& pData);

private:
	sqlite3*				_pDatabase;
	QString					_path;
	std::shared_ptr<Data>	_pData;
	int						_revision;
	std::vector<Setlist>	_setlists;
	std::vector<Practice>	_practices;
	bool					_bReading;
	bool					_bRead;
	QStringList				_nextDirectories;	///< Asked while the files were read
	bool					_bNextAll;			///< Same thing
	std::shared_ptr<std::atomic<bool>>	_pCancelled;
};
