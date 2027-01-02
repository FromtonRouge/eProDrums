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

#include <QtCore/QObject>

#include <functional>
#include <map>
#include <vector>

class Songs;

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

	YargCareerChooser createChooser(const YargCareer::Criteria& criteria) const;
	YargCareer::Numbers getNumbers(const YargCareer& career, int tier=-1) const;

	/// @return Error message, empty if it is done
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
	std::vector<YargCareer>							_careers;
	std::vector<YargRefusal>						_refusals;
	std::map<QString, QSet<QString>>				_replaced;	///< Songs already refused with replaceSong(), by career
	mutable std::map<QString, CachedProgress>		_progress;
};
