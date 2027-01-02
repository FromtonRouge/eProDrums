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

#include "SongResult.h"
#include "Statistics.h"

#include <QtCore/QHash>
#include <QtCore/QJsonObject>
#include <QtCore/QObject>
#include <QtCore/QRectF>
#include <QtCore/QStringList>
#include <QtGui/QImage>
#include <QtGui/QPixmap>

#include <functional>
#include <map>
#include <set>
#include <vector>

class QSettings;

/**
 * The persons who play on this drum kit: each one has their own results, objectives and last settings. The guest is one of the choices,
 * but nothing is kept for them. They are written with their results, see Statistics; their own pictures are in a folder beside this file.
 */
class Players : public QObject
{
	Q_OBJECT

signals:
	/// Another one plays: their results take the place of the other ones
	void signalPlayer();

	/// After signalPlayer(). @param giveTo Has received everything, GUEST if it is deleted
	void signalRemoved(qint64 removed, qint64 giveTo);

	/// The list, a name, a picture, a profile of YARG or an option
	void signalChanged();

public:
	static const qint64 GUEST = Statistics::GUEST;

	static const int MAX_NAME = 40;

	/// Biggest side of the copy of a picture, in pixels
	static const int PICTURE_SIZE = 1024;

	/// Limits of getAskPause(), in minutes
	static const int MIN_PAUSE = 1;
	static const int MAX_PAUSE = 240;

	/// Round picture of a player
	struct Picture
	{
		static const char* const INITIAL;	///< Key of the first letter of the name on a color
		static const char* const OWN;		///< Key of the picture of the player

		QString	key;		///< INITIAL, OWN, or one of getPictureKeys()
		QString	file;		///< Of the picture of the player, in getDirectory(). Kept when another one is chosen
		QRectF	crop;		///< Square in this file, from 0 to 1 in both directions

		bool operator==(const Picture& other) const {return key==other.key && file==other.file && crop==other.crop;}
	};

	/// Profile of YARG
	struct Profile
	{
		QString	id;
		QString	name;
	};

	struct Player
	{
		qint64					id = 0;
		QString					name;		///< Never empty in getPlayers()
		std::vector<Profile>	profiles;
		Picture					picture;
		QJsonObject				settings;	///< The last ones, see setSettingFunctions()
		bool					bOthers = false;	///< The profiles which belong to nobody are theirs: see resolveProfiles()
		bool					bNoProfile = false;	///< The only player, when their list of profiles is really empty: see hasAllProfiles()
		QStringList				refused;	///< Ids of the profiles which are not theirs, although they belong to nobody: only used with bOthers

		bool hasProfile(const QString& profileId) const;
	};

	Players(QSettings* pSettings, Statistics& rStatistics, QObject* pParent=nullptr);
	virtual ~Players();

	/// To call when the file of the statistics is replaced
	/// @param previous Who was playing: the settings of another one are applied if they are not in the file
	void reload(qint64 previous);

	/// The first one first, never empty
	const std::vector<Player>& getPlayers() const {return _players;}
	bool isSeveral() const {return _players.size()>1;}

	/// The only player has all the songs, whatever the profile of YARG. Not if some profiles are refused, for example after the removal of another player
	bool hasAllProfiles() const {return _players.size()==1 && _players.front().profiles.empty() && !_players.front().bNoProfile && _players.front().refused.isEmpty();}

	/// @return Null for the guest
	const Player* find(qint64 id) const;

	/// Upper case and lower case are the same. @return Null if there is none
	const Player* find(const QString& name) const;

	/// Also of the guest
	QString getName(qint64 id) const;

	qint64 getCurrent() const {return _rStatistics.getPlayer();}
	bool isGuest() const {return getCurrent()==GUEST;}
	QString getCurrentName() const {return getName(getCurrent());}

	/// @return The last one who was not the guest
	qint64 getLast() const {return _last;}

	/// The guest was playing at the end of the last time: the slot and the options are theirs. @return true only once
	bool takeGuestBefore();

	/// @param id GUEST or a player
	/// @return Error message, empty if it is done
	QString select(qint64 id);

	/// Why the player can't be changed now, for example during an exercise. Empty if they can
	void setRefusalFunction(const std::function<QString()>& getRefusal) {_getRefusal = getRefusal;}
	QString getRefusal() const {return _getRefusal ? _getRefusal() : QString();}

	/**
	 * The slot, the hand and other settings which are found again when the player comes back. Nothing is done if there was always only one player.
	 * @param read The current ones
	 * @param apply Never called with an empty object: the settings of a new player are the ones of the player before
	 */
	void setSettingFunctions(const std::function<QJsonObject()>& read, const std::function<void(const QJsonObject&)>& apply);

	/// The settings of the current player are written: before the end
	void saveSettings();

	/**
	 * All these functions return an error message, empty if it is done.
	 * @param pId Receives the id of the new player
	 */
	QString add(const QString& name, qint64* pId=nullptr);
	QString rename(qint64 id, const QString& name);

	/// "Player 1": the user has not chosen it
	bool isDefaultName(qint64 id) const;
	bool isPictureChosen(qint64 id) const;	///< false for the only player, until there is another one

	/// @return Why nobody can have this name, empty if it is possible. The name of a player who already exists is possible too
	static QString checkNewName(const QString& name);

	/// @param profiles The other players do not have them anymore. The previous ones which are not in this list belong to nobody
	QString setProfiles(qint64 id, const std::vector<Profile>& profiles);

	/// All of them at once, by player: the other profiles belong to nobody
	QString setAllProfiles(const std::map<qint64, std::vector<Profile>>& profiles);

	/**
	 * The only player of a computer has all the songs, whatever the profile. When there is another one, they keep the profiles which
	 * already exist. To call when the songs of YARG are read. As long as they have not played, the first profile will be theirs.
	 * @param known Of all the songs
	 * @param played Of the songs which were played on this computer: not the ones of an import
	 */
	void resolveProfiles(const std::vector<Profile>& known, const std::vector<Profile>& played);

	/// The only player has all the profiles, also the ones which were refused before. The question about them is answered
	QString takeAllProfiles();

	/// These profiles never become the ones of the player who has the unknown ones, until they are given to somebody
	void ignoreProfiles(const std::vector<Profile>& profiles);

	/// After Statistics::import(): the profiles of the other computer are the ones of the same persons here
	void addProfiles(const std::vector<Statistics::Player>& imported, const Statistics::PlayerMap& players);

	/**
	 * An import has added other persons, or ignored some of them: the only player does not have all the profiles anymore.
	 * @param own The profiles of this computer before the import, without the ones of the other persons of the file
	 * @param ignored The profiles of the persons of the file who are nobody here
	 * @param played See resolveProfiles()
	 */
	QString keepOwnProfiles(const std::vector<Profile>& own, const std::vector<Profile>& ignored, const std::vector<Profile>& played);

	/// The players of a file which only has songs: one for each profile which has no player here. Their id is negative, see add()
	std::vector<Statistics::Player> createRows(const std::vector<Profile>& profiles) const;

	/// @param giveTo Receives everything, GUEST if it is deleted
	/// @param known All the profiles of YARG: the last player does not have the ones which belong to nobody now
	QString remove(qint64 id, qint64 giveTo, const std::vector<Profile>& known=std::vector<Profile>());
	QString giveAttempts(const std::vector<qint64>& attempts, qint64 player);

	/// The predefined ones
	static const QStringList& getPictureKeys();
	QString setPicture(qint64 id, const Picture& picture);

	/// Copies a smaller picture in getDirectory(), without the information of the camera. The file is not changed
	/// @param[out] rFile Name of the copy, see Picture::file. A copy which is not used is removed by setPicture() or by removeUnusedPictures()
	QString importPicture(const QString& path, QString& rFile) const;
	void removeUnusedPictures() const;

	/// The square in the middle, a bit above it for a portrait
	static QRectF getDefaultCrop(const QSize& size);

	/// Folder of the pictures, beside the file of the statistics
	QString getDirectory() const;
	QImage readPicture(const QString& file) const;

	/// Round, sharp on a screen with this ratio
	QPixmap getPixmap(qint64 id, int size, double ratio) const;
	QPixmap getPixmap(const Picture& picture, const QString& name, int size, double ratio) const;
	static QPixmap createPixmap(const QImage& image, const QRectF& crop, int size, double ratio);

	/// Who has played a song
	/// @return GUEST if the profile belongs to nobody
	qint64 getOwner(const SongResult& result) const;
	qint64 getProfileOwner(const QString& profile) const;

	/// "Who plays?" before an exercise, after a pause
	bool isAsk() const {return _bAsk;}
	void setAsk(bool state);
	int getAskPause() const {return _askPause;}	///< In minutes
	void setAskPause(int minutes);

	bool isRanking() const {return _bRanking;}
	void setRanking(bool state);

	/// The question about several profiles of YARG was answered
	bool isQuestionAnswered() const;
	void setQuestionAnswered();

	/// What is written in an export: without the names of the files of the pictures
	/// @param ids The guest is ignored
	std::vector<Statistics::Player> getExported(const std::vector<qint64>& ids) const;

	/// The only player of a computer has no profile in the file of an export: they have all the ones of its songs
	/// @param rPlayers Of the file. @param profiles Of its songs
	static void completeProfiles(std::vector<Statistics::Player>& rPlayers, const std::vector<Profile>& profiles);

	/// A player of the file of another computer. The own pictures are not in it
	static Player parse(const Statistics::Player& row, int number);

	/// Who the players of a file are here: the same id or the same name, otherwise a new one. With one player here and one there, they are the same
	Statistics::PlayerMap propose(const std::vector<Statistics::Player>& players) const;

	/// A player of a file for Statistics::import(), with a predefined picture if they had their own one
	Statistics::Player createRow(const Statistics::Player& imported) const;

	/// Before anything is written: two new players of the same file can't have the same name
	void setFreeNames(Statistics::PlayerMap& rPlayers) const;

private:
	void read();
	Player* findPlayer(qint64 id);
	QString write(const Player& player);
	static Statistics::Player toRow(const Player& player, bool bPictures);
	QString checkName(const QString& name, qint64 id) const;

	/// "Drums 2" if somebody already has this name, here or in the other ones
	/// @param[in,out] rOthers Lower case. The new name is added
	QString getFreeName(const QString& name, std::set<QString>& rOthers) const;
	QString getFreePicture() const;
	void keepCurrent();
	void clearPixmaps() {_pixmaps.clear();}
	bool refuse(const std::vector<Profile>& profiles);
	static bool hasPlayed(const Player& player, const std::vector<Profile>& played);

private:
	QSettings*							_pSettings;
	Statistics&							_rStatistics;
	std::vector<Player>					_players;
	qint64								_last;
	std::function<QString()>			_getRefusal;
	std::function<QJsonObject()>		_readSettings;
	std::function<void(const QJsonObject&)>	_applySettings;
	bool								_bAsk;
	int									_askPause;
	bool								_bRanking;
	mutable QHash<QString, QPixmap>		_pixmaps;
};
