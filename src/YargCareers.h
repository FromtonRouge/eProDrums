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

#include "YargCareer.h"
#include "YargCareerChooser.h"
#include "YargCareerFile.h"
#include "YargCareerLevels.h"
#include "YargCareerPictures.h"
#include "YargCareerTraining.h"

#include <QtCore/QObject>

#include <functional>
#include <map>
#include <vector>

class Songs;

/// What a new career is made with
struct YargTheme
{
	enum Kind
	{
		ALL,		///< From the easiest songs to the hardest
		YEARS,		///< One tier for each decade
		STYLE,
		ARTIST,
		SETLIST,	///< The same songs, in tiers
		KIND_COUNT
	};
	static constexpr int DECADE = 10;
	static constexpr int MIN_ARTIST_SONGS = 12;

	int		kind = ALL;
	int		firstYear = 0;	///< First decade, with YEARS: 1970
	int		lastYear = 0;	///< Last decade
	QString	value;			///< Name of the style or of the artist, id of the setlist
};

/**
 * The careers for YARG made in eProDrums. They stay here when they are not in YARG, and they are written again in YARG at each change.
 */
class YargCareers : public QObject
{
	Q_OBJECT

signals:
	/// A career, or what the user never wants
	void signalChanged();

public:
	explicit YargCareers(Songs* pSongs);

	const std::vector<YargCareer>& getCareers() const {return _careers;}

	/// @return Null if it does not exist
	const YargCareer* find(const QString& id) const;
	const YargCareer* findByName(const QString& name) const;	///< Upper case and lower case are the same

	/// The name of a new career, with a number if it already exists. @param id The career which can have this name
	QString getFreeName(const QString& name, const QString& id=QString()) const;

	/// With songs chosen by eProDrums. @param model Its settings. @return Id
	QString create(const YargCareer& model=YargCareer());

	/// @param theme The settings are chosen for it. @param pError Why it is impossible. @return Id, empty if it is impossible
	QString create(const YargTheme& theme, QString* pError);

	/// Another one with the same songs, which is not in YARG
	QString duplicate(const QString& id);
	void rename(const QString& id, const QString& name);

	/// Also in YARG. @return Error message, empty if it is done
	QString remove(const QString& id);

	/// Replaces the one with the same id
	void set(const YargCareer& career);

	/// As set(), and the songs are chosen again. The ones changed by the user stay, as the ones already finished in this career, also by another player
	/// @return false if no song is possible, for example when the songs are not read yet: nothing changes
	bool choose(const YargCareer& career);

	/// Another song instead of this one. @return false if there is no other one
	bool replaceSong(const QString& id, size_t tier, size_t song);
	void removeSong(const QString& id, size_t tier, size_t song);

	/// @return false if the career already has this song, or if YARG can not find it
	bool addSong(const QString& id, size_t tier, const QString& songId);

	/// @param name Empty for the usual one
	void renameTier(const QString& id, size_t tier, const QString& name);

	/// Adds the tier after the last one, changes it or removes it. The other songs stay. @param bonus See YargCareer::Bonus @return false if no song is possible, as choose()
	bool setBonus(const QString& id, int bonus);

	YargCareerPictures& getPictures() {return _pictures;}

	/// @param bForMe See YargCareer
	YargCareerChooser createChooser(const YargCareer::Criteria& criteria, bool bForMe) const;

	/// Difficulty of all the songs for the current player
	const YargCareerLevels& getLevels() const;

	/// What YARG says when a tier opens, even if the messages are not sent
	QString getMessage(const YargCareer& career, size_t tier) const;

	/// The next tier to open, or the one which is not finished. @return -1 if everything is finished
	static int findNextTier(const YargCareer& career, const YargCareerProgress& progress);

	/// What to practice before this tier
	const YargCareerTraining& getTraining(const YargCareer& career, size_t tier) const;

	/// Songs to replace after a tier which was too easy or too hard
	struct Adaptation
	{
		struct Change
		{
			size_t				tier;
			size_t				song;	///< Index in this tier
			YargCareer::Song	newSong;
		};

		size_t				finishedTier = 0;
		int					direction = 0;		///< 1 for harder songs, -1 for easier ones, 0 if there is nothing to change
		bool				bFiveStars = false;	///< In all the songs of the finished tier
		std::vector<Change>	changes;
		int					otherCount = 0;		///< Songs of the next tiers which stay
	};
	const Adaptation& getAdaptation(const YargCareer& career) const;

	/// Answer of the user. @param pKept Ids of the songs of the career which do not change. All of them if it is null
	void adapt(const QString& id, const QSet<QString>* pKept);
	YargCareer::Numbers getNumbers(const YargCareer& career, int tier=-1) const;

	/// The pictures are written later, in the background. @return Error message, empty if it is done
	QString setInYarg(const QString& id, bool state);

	/// YARG has the last changes, or the career is not in YARG. YARG can have written the previous version again when it was closed
	bool isUpToDate(const YargCareer& career) const;

	/// Of the current player. The scores of YARG are only read again when they have changed
	const YargCareerProgress& getProgress(const YargCareer& career) const;

	/// Never in a career
	const std::vector<YargRefusal>& getRefusals() const {return _refusals;}
	void addRefusal(const YargRefusal& refusal);
	void removeRefusal(const YargRefusal& refusal);

	/// Styles of all the songs, the most frequent one first
	QStringList getStyles() const;

	/// Up to three techniques whose songs are played worse than the other ones with the same difficulty. Empty if it is not clear
	QList<int> findWeakTechniques() const;

private:
	YargCareer* findCareer(const QString& id);
	void updateMessages(YargCareer& rCareer) const;
	QString getSongsKey() const;	///< Changes with the songs and the plays
	QString getProgressKey(const YargCareer& career) const;
	Adaptation createAdaptation(const YargCareer& career) const;
	QString write(const QString& edition, YargCareer& rCareer);	///< @return Error message
	void save();	///< With signalChanged()

	/// Folder of YARG with this career, empty if it is not there. The copies of an export never change YARG
	QString getEdition(const YargCareer& career) const;

	/// Folder of YARG with its scores. A career removed from YARG still has its progress
	QString getScoresEdition(const YargCareer& career) const;

private:
	struct CachedProgress
	{
		QString				key;	///< Changes with the scores of YARG, the career and the player
		YargCareerProgress	progress;
	};

	Songs*											_pSongs;
	YargCareerPictures								_pictures;
	std::vector<YargCareer>							_careers;
	std::vector<YargRefusal>						_refusals;
	std::map<QString, QSet<QString>>				_replaced;	///< Songs already refused with replaceSong(), by career
	mutable std::map<QString, CachedProgress>		_progress;
	mutable std::pair<QString, YargCareerLevels>	_levels;		///< With its key, as the next ones
	mutable std::pair<QString, std::vector<TechniqueSpeed::Level>>	_speeds;
	mutable std::pair<QString, YargCareerTraining>	_training;
	mutable std::map<QString, std::pair<QString, Adaptation>>	_adaptations;
};
