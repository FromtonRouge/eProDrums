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
#include "Players.h"

#include <QtCore/QDir>
#include <QtCore/QFile>
#include <QtCore/QFileInfo>
#include <QtCore/QJsonArray>
#include <QtCore/QJsonDocument>
#include <QtCore/QSaveFile>
#include <QtCore/QSettings>
#include <QtCore/QUuid>
#include <QtGui/QGuiApplication>
#include <QtGui/QImageReader>
#include <QtGui/QPainter>
#include <QtGui/QPainterPath>
#include <QtSvg/QSvgRenderer>

#include <algorithm>
#include <cmath>
#include <iterator>
#include <set>

namespace
{
	const char* const KEY_CURRENT("Player");
	const char* const KEY_GUEST("PlayersGuest");
	const char* const KEY_ASK("PlayersAsk");
	const char* const KEY_PAUSE("PlayersAskPause");
	const char* const KEY_RANKING("PlayersRanking");
	const char* const KEY_ANSWERED("PlayersQuestionAnswered");
	const int DEFAULT_PAUSE(20);
	const int JPEG_QUALITY(90);

	/// Behind the first letter of the name, readable with a white letter
	const QRgb COLORS[] = {0xff3b78c3, 0xffc0504d, 0xff4d8f4a, 0xff8a5bb0, 0xffb8741a, 0xff2f8f97, 0xffb04a85, 0xff64748b};
}

const char* const Players::Picture::INITIAL = "initial";
const char* const Players::Picture::OWN = "own";

bool Players::Player::hasProfile(const QString& profileId) const
{
	return std::any_of(profiles.begin(), profiles.end(), [&profileId](const Profile& profile) {return profile.id==profileId;});
}

Players::Players(QSettings* pSettings, Statistics& rStatistics, QObject* pParent):QObject(pParent),
	_pSettings(pSettings),
	_rStatistics(rStatistics),
	_last(Statistics::FIRST_PLAYER),
	_bAsk(pSettings->value(KEY_ASK, true).toBool()),
	_askPause(qBound(int(MIN_PAUSE), pSettings->value(KEY_PAUSE, DEFAULT_PAUSE).toInt(), int(MAX_PAUSE))),
	_bRanking(pSettings->value(KEY_RANKING, true).toBool())
{
	_rStatistics.setPlayer(pSettings->value(KEY_CURRENT, Statistics::FIRST_PLAYER).toLongLong());
	read();
}

Players::~Players()
{
}

const QStringList& Players::getPictureKeys()
{
	static const QStringList KEYS = {"cat", "fox", "panda", "rabbit", "lion", "monkey", "owl", "chick", "penguin", "frog", "octopus", "shark", "dinosaur", "unicorn", "ghost", "robot", "alien", "astronaut", "ninja", "skull",
		"drum", "cymbal", "guitar", "amplifier", "piano", "microphone", "headphones", "vinyl", "cassette", "notes"};
	return KEYS;
}

Players::Player Players::parse(const Statistics::Player& row, int number)
{
	const QJsonObject object = QJsonDocument::fromJson(row.data.toUtf8()).object();
	Player player;
	player.id = row.id;
	player.name = row.name.isEmpty() ? tr("Player %1").arg(number) : row.name;
	for (const QJsonValue& value : object["profiles"].toArray())
	{
		player.profiles.push_back(Profile{value["id"].toString(), value["name"].toString()});
	}
	const QJsonObject picture = object["picture"].toObject();
	player.picture.key = picture["key"].toString(Picture::INITIAL);
	player.picture.file = QFileInfo(picture["file"].toString()).fileName(); // Never another folder
	const QJsonArray crop = picture["crop"].toArray();
	player.picture.crop = QRectF(crop.at(0).toDouble(), crop.at(1).toDouble(), crop.at(2).toDouble(), crop.at(3).toDouble());
	if (player.picture.key!=Picture::INITIAL && player.picture.key!=Picture::OWN && !getPictureKeys().contains(player.picture.key))
	{
		player.picture.key = Picture::INITIAL; // Of a newer version
	}
	player.settings = object["settings"].toObject();
	player.bOthers = object["other_profiles"].toBool();
	player.bNoProfile = object["no_profile"].toBool();
	for (const QJsonValue& value : object["refused_profiles"].toArray()) {player.refused << value.toString();}
	return player;
}

Statistics::Player Players::toRow(const Player& player, bool bPictures)
{
	QJsonArray profiles;
	for (const Profile& profile : player.profiles)
	{
		profiles.append(QJsonObject{{"id", profile.id}, {"name", profile.name}});
	}
	const bool bOwn = player.picture.key==Picture::OWN;
	QJsonObject picture{{"key", bOwn && !bPictures ? QString(Picture::INITIAL) : player.picture.key}};
	if (bPictures && !player.picture.file.isEmpty())
	{
		const QRectF& crop = player.picture.crop;
		picture["file"] = player.picture.file;
		picture["crop"] = QJsonArray{crop.x(), crop.y(), crop.width(), crop.height()};
	}
	QJsonObject object{{"profiles", profiles}, {"picture", picture}, {"settings", player.settings}};
	if (player.bOthers)
	{
		object["other_profiles"] = true;
	}
	if (player.bNoProfile)
	{
		object["no_profile"] = true;
	}
	if (!player.refused.isEmpty())
	{
		object["refused_profiles"] = QJsonArray::fromStringList(player.refused);
	}
	Statistics::Player row;
	row.id = player.id;
	row.name = player.name;
	row.data = QString::fromUtf8(QJsonDocument(object).toJson(QJsonDocument::Compact));
	return row;
}

void Players::read()
{
	_players.clear();
	for (const Statistics::Player& row : _rStatistics.getPlayers())
	{
		_players.push_back(parse(row, int(_players.size())+1));
	}
	if (!isSeveral())
	{
		_rStatistics.setPlayer(_players.front().id); // The guest is only a choice between several players
	}
	if (!isGuest())
	{
		_last = getCurrent();
	}
	else if (!find(_last))
	{
		_last = _players.front().id;
	}
	clearPixmaps();
}

void Players::reload(qint64 previous)
{
	const std::vector<Player> players = _players;
	read();
	if (getCurrent()!=previous)
	{
		keepCurrent();
		emit signalPlayer();

		// The file can be older than their settings
		const qint64 id = getCurrent();
		const Player* pPlayer = find(id);
		const auto it = std::find_if(players.begin(), players.end(), [id](const Player& player) {return player.id==id;});
		const QJsonObject settings = !pPlayer ? QJsonObject() : pPlayer->settings.isEmpty() && it!=players.end() ? it->settings : pPlayer->settings;
		if (!settings.isEmpty() && _applySettings)
		{
			_applySettings(settings);
		}
	}
	emit signalChanged();
}

const Players::Player* Players::find(qint64 id) const
{
	const auto it = std::find_if(_players.begin(), _players.end(), [id](const Player& player) {return player.id==id;});
	return it==_players.end() ? nullptr : &*it;
}

const Players::Player* Players::find(const QString& name) const
{
	const QString text = name.simplified();
	const auto it = std::find_if(_players.begin(), _players.end(), [&text](const Player& player) {return player.name.compare(text, Qt::CaseInsensitive)==0;});
	return it==_players.end() ? nullptr : &*it;
}

Players::Player* Players::findPlayer(qint64 id) {return const_cast<Player*>(find(id));}

QString Players::getName(qint64 id) const
{
	const Player* pPlayer = find(id);
	return pPlayer ? pPlayer->name : tr("Guest");
}

QString Players::write(const Player& player)
{
	Statistics::Player row = toRow(player, true);
	const QString& error = _rStatistics.writePlayer(row);
	if (error.isEmpty())
	{
		if (Player* pPlayer = findPlayer(player.id))
		{
			*pPlayer = player;
		}
		clearPixmaps();
	}
	return error.isEmpty() ? QString() : tr("The player can't be written: %1").arg(error);
}

void Players::setSettingFunctions(const std::function<QJsonObject()>& read, const std::function<void(const QJsonObject&)>& apply)
{
	_readSettings = read;
	_applySettings = apply;
}

void Players::saveSettings()
{
	const Player* pPlayer = find(getCurrent());
	if (pPlayer && _readSettings && (isSeveral() || !pPlayer->settings.isEmpty())) // Also the last one of several players
	{
		Player player = *pPlayer;
		player.settings = _readSettings();
		if (player.settings!=pPlayer->settings)
		{
			write(player); // Not said if it fails: they are only the last settings
		}
	}
}

QString Players::select(qint64 id)
{
	if (id==getCurrent())
	{
		return QString();
	}
	if (id==GUEST ? !isSeveral() : !find(id))
	{
		return tr("This player does not exist.");
	}
	const QString& refusal = getRefusal();
	if (!refusal.isEmpty())
	{
		return refusal;
	}
	saveSettings();
	_rStatistics.setPlayer(id);
	_last = id==GUEST ? _last : id;
	keepCurrent();
	emit signalPlayer();
	const Player* pPlayer = find(id);
	if (pPlayer && !pPlayer->settings.isEmpty() && _applySettings)
	{
		_applySettings(pPlayer->settings);
	}
	return QString();
}

/// The guest does not come back the next time: nothing would be kept, without a reason
void Players::keepCurrent()
{
	_pSettings->setValue(KEY_CURRENT, _last);
	_pSettings->setValue(KEY_GUEST, isGuest());
}

bool Players::takeGuestBefore()
{
	const bool bGuest = _pSettings->value(KEY_GUEST, false).toBool();
	_pSettings->remove(KEY_GUEST);
	return bGuest;
}

QString Players::checkName(const QString& name, qint64 id) const
{
	const Player* pOther = find(name);
	const QString& error = checkNewName(name);
	return !error.isEmpty() ? error : pOther && pOther->id!=id ? tr("There is already a player named %1.").arg(pOther->name) : QString();
}

bool Players::isDefaultName(qint64 id) const
{
	const Statistics::Player* pRow = _rStatistics.findPlayer(id);
	return pRow && pRow->name.isEmpty();
}

bool Players::isPictureChosen(qint64 id) const
{
	const Statistics::Player* pRow = _rStatistics.findPlayer(id);
	return pRow && !pRow->data.isEmpty();
}

QString Players::checkNewName(const QString& name)
{
	return name.isEmpty() ? tr("The name is empty.") : name.size()>MAX_NAME ? tr("The name is too long.") : name.compare(tr("Guest"), Qt::CaseInsensitive)==0 ? tr("\"%1\" is already the name of the guest.").arg(name) : QString();
}

QString Players::getFreePicture() const
{
	for (const QString& key : getPictureKeys())
	{
		if (std::none_of(_players.begin(), _players.end(), [&key](const Player& player) {return player.picture.key==key;}))
		{
			return key;
		}
	}
	return Picture::INITIAL;
}

QString Players::add(const QString& name, qint64* pId)
{
	Player player;
	player.name = name.simplified();
	QString error = checkName(player.name, 0);
	if (!error.isEmpty())
	{
		return error;
	}
	if (!isSeveral())
	{
		// The first player has all the songs of YARG until now. With a drawing too: the pictures are displayed from now on
		Player first = _players.front();
		first.bOthers = first.bOthers || hasAllProfiles();
		first.bNoProfile = false;
		first.picture.key = _rStatistics.getPlayers().front().data.isEmpty() ? getFreePicture() : first.picture.key;
		error = write(first);
		if (!error.isEmpty())
		{
			return error;
		}
	}
	player.picture.key = getFreePicture();
	Statistics::Player row = toRow(player, true);
	error = _rStatistics.writePlayer(row);
	if (!error.isEmpty())
	{
		return tr("The player can't be written: %1").arg(error);
	}
	if (pId)
	{
		*pId = row.id;
	}
	read();
	emit signalChanged();
	return QString();
}

QString Players::rename(qint64 id, const QString& name)
{
	const Player* pPlayer = find(id);
	if (!pPlayer)
	{
		return tr("This player does not exist.");
	}
	Player player = *pPlayer;
	player.name = name.simplified();
	QString error = checkName(player.name, id);
	error = error.isEmpty() ? write(player) : error;
	if (error.isEmpty())
	{
		emit signalChanged();
	}
	return error;
}

QString Players::setProfiles(qint64 id, const std::vector<Profile>& profiles)
{
	if (!find(id))
	{
		return tr("This player does not exist.");
	}
	std::vector<Profile> lost = find(id)->profiles;
	lost.erase(std::remove_if(lost.begin(), lost.end(), [&profiles](const Profile& own) {return std::any_of(profiles.begin(), profiles.end(), [&own](const Profile& profile) {return profile.id==own.id;});}), lost.end());
	const bool bAll = hasAllProfiles();
	QString error;
	for (Player player : std::vector<Player>(_players))
	{
		if (player.id==id)
		{
			player.profiles = profiles;
			player.bOthers = player.bOthers && !bAll; // Everything before: exactly this list
			player.bNoProfile = !isSeveral() && profiles.empty() && !player.bOthers;
		}
		else
		{
			const auto isTaken = [&profiles](const Profile& own) {return std::any_of(profiles.begin(), profiles.end(), [&own](const Profile& profile) {return profile.id==own.id;});};
			const auto it = std::remove_if(player.profiles.begin(), player.profiles.end(), isTaken);
			if (it==player.profiles.end())
			{
				continue;
			}
			player.profiles.erase(it, player.profiles.end());
		}
		error = error.isEmpty() ? write(player) : error;
	}
	refuse(lost);
	emit signalChanged();
	return error;
}

QString Players::setAllProfiles(const std::map<qint64, std::vector<Profile>>& profiles)
{
	QString error;
	for (Player player : std::vector<Player>(_players))
	{
		const auto it = profiles.find(player.id);
		player.profiles = it==profiles.end() ? std::vector<Profile>() : it->second;
		player.bOthers = false;
		error = error.isEmpty() ? write(player) : error;
	}
	emit signalChanged();
	return error;
}

/// @param played On this computer
bool Players::hasPlayed(const Player& player, const std::vector<Profile>& played)
{
	return std::any_of(played.begin(), played.end(), [&player](const Profile& profile) {return player.hasProfile(profile.id);});
}

void Players::resolveProfiles(const std::vector<Profile>& known, const std::vector<Profile>& played)
{
	const auto it = std::find_if(_players.begin(), _players.end(), [](const Player& player) {return player.bOthers;});
	if (hasAllProfiles() || it==_players.end() || known.empty())
	{
		return;
	}
	Player player = *it;
	for (const Profile& profile : known)
	{
		if (getProfileOwner(profile.id)==player.id && !player.hasProfile(profile.id))
		{
			player.profiles.push_back(profile);
		}
	}
	const bool bFound = player.profiles.size()>it->profiles.size();
	player.bOthers = !isSeveral() || !hasPlayed(player, played); // They have not played yet: their first profile will be theirs, although an import has given them other ones
	if (!bFound && player.bOthers)
	{
		return; // Nothing new: the history of the songs asks it again after each change
	}
	if (write(player).isEmpty()) // Otherwise it would be asked again for ever
	{
		emit signalChanged();
	}
}

/// @return true if something has changed
bool Players::refuse(const std::vector<Profile>& profiles)
{
	bool bChanged = false;
	for (Player player : std::vector<Player>(_players))
	{
		const qsizetype count = player.refused.size();
		for (const Profile& profile : profiles)
		{
			if (player.bOthers && !player.hasProfile(profile.id) && !player.refused.contains(profile.id))
			{
				player.refused << profile.id;
			}
		}
		if (player.refused.size()!=count)
		{
			write(player);
			bChanged = true;
		}
	}
	return bChanged;
}

void Players::ignoreProfiles(const std::vector<Profile>& profiles)
{
	if (refuse(profiles))
	{
		emit signalChanged();
	}
}

QString Players::keepOwnProfiles(const std::vector<Profile>& own, const std::vector<Profile>& ignored, const std::vector<Profile>& played)
{
	QString error = setProfiles(_players.front().id, own);
	Player first = _players.front();
	first.bOthers = !isSeveral() || !hasPlayed(first, played); // The first songs of this computer will be theirs, and all the next ones if they are alone
	first.bNoProfile = false;
	error = error.isEmpty() ? write(first) : error;
	ignoreProfiles(ignored);
	setQuestionAnswered(); // The user has just said who the persons are
	return error;
}

QString Players::takeAllProfiles()
{
	if (isSeveral())
	{
		return tr("The players have changed. Choose them in the settings, page Players.");
	}
	QString error;
	if (!hasAllProfiles())
	{
		Player player = _players.front();
		player.profiles.clear();
		player.refused.clear();
		player.bNoProfile = false;
		error = write(player);
		emit signalChanged();
	}
	if (error.isEmpty())
	{
		setQuestionAnswered();
	}
	return error;
}

std::vector<Statistics::Player> Players::createRows(const std::vector<Profile>& profiles) const
{
	std::vector<Statistics::Player> rows;
	std::set<QString> names;
	for (const Profile& profile : profiles)
	{
		if (std::none_of(_players.begin(), _players.end(), [&profile](const Player& player) {return player.hasProfile(profile.id);}))
		{
			Player player;
			player.id = -1-qint64(rows.size());
			player.name = profile.name.simplified().left(MAX_NAME);
			player.name = player.name.isEmpty() ? tr("Player %1").arg(rows.size()+1) : player.name;
			const QString name = player.name.left(MAX_NAME-5);
			for (int i=2; !names.insert(player.name.toLower()).second; ++i) // Another edition of YARG can have the same name
			{
				player.name = QString("%1 %2").arg(name).arg(i);
			}
			player.profiles.push_back(profile);
			player.picture.key = Picture::INITIAL;
			rows.push_back(toRow(player, false));
		}
	}
	return rows;
}

void Players::addProfiles(const std::vector<Statistics::Player>& imported, const Statistics::PlayerMap& players)
{
	bool bChanged = false;
	if (hasAllProfiles())
	{
		return;
	}
	for (const Statistics::Player& row : imported)
	{
		const auto it = players.find(row.id);
		const Player* pPlayer = it==players.end() ? nullptr : find(it->second.id); // The new ones already have them, see createRow()
		if (!pPlayer)
		{
			continue;
		}
		Player player = *pPlayer;
		for (const Profile& profile : parse(row, 0).profiles)
		{
			if (std::none_of(_players.begin(), _players.end(), [&profile](const Player& other) {return other.hasProfile(profile.id);}))
			{
				player.profiles.push_back(profile);
				bChanged = true;
			}
		}
		write(player);
	}
	if (bChanged)
	{
		emit signalChanged();
	}
}

QString Players::remove(qint64 id, qint64 giveTo, const std::vector<Profile>& known)
{
	const QString& refusal = getRefusal();
	if (!refusal.isEmpty())
	{
		return refusal;
	}
	const Player* pRemoved = find(id);
	const Player* pReceiver = find(giveTo);
	const std::vector<Profile> profiles = pRemoved ? pRemoved->profiles : std::vector<Profile>();
	const qint64 previous = getCurrent();

	// The player who changes is written with the removal: both are done or nothing is
	const auto itLast = std::find_if(_players.begin(), _players.end(), [id](const Player& player) {return player.id!=id;});
	const bool bAlone = pRemoved && _players.size()==2;
	const Player* pChanged = !pRemoved || giveTo==id ? nullptr : bAlone ? &*itLast : pReceiver;
	Statistics::Player changed;
	if (pChanged)
	{
		Player player = *pChanged;
		if (pReceiver)
		{
			player.profiles.insert(player.profiles.end(), profiles.begin(), profiles.end());
			player.bOthers = player.bOthers || pRemoved->bOthers;
		}
		player.refused += pRemoved->refused;
		if (bAlone)
		{
			// Alone again: also the next profiles, but not the ones of the removed player nor the ones which belong to nobody
			player.bOthers = true;
			player.bNoProfile = false;
			for (const Profile& profile : pReceiver ? std::vector<Profile>() : profiles) {player.refused << profile.id;}
			for (const Profile& profile : known)
			{
				if (getProfileOwner(profile.id)==GUEST) {player.refused << profile.id;}
			}
		}
		player.refused.removeDuplicates();
		player.refused.removeIf([&player](const QString& profile) {return player.hasProfile(profile);});
		if (bAlone && player.refused.isEmpty())
		{
			player.profiles.clear(); // As if there was never somebody else, see hasAllProfiles()
		}
		changed = toRow(player, true);
	}
	const QString& error = _rStatistics.removePlayer(id, giveTo, pChanged ? &changed : nullptr);
	if (!error.isEmpty())
	{
		return error;
	}
	read();
	if (!pReceiver)
	{
		refuse(profiles); // Their songs belong to nobody
	}
	removeUnusedPictures();
	keepCurrent();
	emit signalPlayer(); // Also when the current one has received the attempts
	emit signalRemoved(id, giveTo);
	const Player* pPlayer = find(getCurrent());
	if (previous!=getCurrent() && pPlayer && !pPlayer->settings.isEmpty() && _applySettings)
	{
		_applySettings(pPlayer->settings);
	}
	emit signalChanged();
	return QString();
}

QString Players::giveAttempts(const std::vector<qint64>& attempts, qint64 player)
{
	const QString& refusal = getRefusal();
	if (!refusal.isEmpty())
	{
		return refusal;
	}
	const QString& error = _rStatistics.giveAttempts(attempts, player);
	if (error.isEmpty())
	{
		emit signalPlayer();
	}
	return error;
}

QString Players::getDirectory() const
{
	const QString& backups = _rStatistics.getBackupDirectory();
	return backups.isEmpty() ? QString() : QFileInfo(backups).dir().filePath("players");
}

QImage Players::readPicture(const QString& file) const
{
	return file.isEmpty() || getDirectory().isEmpty() ? QImage() : QImage(QDir(getDirectory()).filePath(file));
}

QString Players::importPicture(const QString& path, QString& rFile) const
{
	QImageReader reader(path);
	reader.setDecideFormatFromContent(true);
	reader.setAutoTransform(true); // Turned as the camera was
	const QSize size = reader.size();
	if (size.width()>PICTURE_SIZE || size.height()>PICTURE_SIZE)
	{
		reader.setScaledSize(size.scaled(PICTURE_SIZE, PICTURE_SIZE, Qt::KeepAspectRatio).expandedTo(QSize(1, 1)));
	}
	QImage image = reader.read();
	if (image.isNull())
	{
		const QString suffix = QFileInfo(path).suffix().toLower();
		if (suffix=="heic" || suffix=="heif")
		{
			return tr("%1 is a HEIC picture, as the ones of an iPhone: eProDrums can't read it. Save it as JPEG first, for example with the Photos application.").arg(QFileInfo(path).fileName());
		}
		return tr("%1 can't be read as a picture. Use a JPEG or PNG file.").arg(QFileInfo(path).fileName());
	}
	if (image.width()>PICTURE_SIZE || image.height()>PICTURE_SIZE)
	{
		image = image.scaled(PICTURE_SIZE, PICTURE_SIZE, Qt::KeepAspectRatio, Qt::SmoothTransformation);
	}
	QImage opaque(image.size(), QImage::Format_RGB32); // A new image has nothing of the file, for example the place of the photo
	opaque.fill(Qt::white);
	{
		QPainter painter(&opaque);
		painter.drawImage(0, 0, image);
	}
	const QString file = QUuid::createUuid().toString(QUuid::WithoutBraces)+".jpg";
	const QString directory = getDirectory();
	if (directory.isEmpty() || !QDir().mkpath(directory))
	{
		return tr("The picture can't be copied in %1.").arg(directory);
	}
	QSaveFile copy(QDir(directory).filePath(file));
	if (!copy.open(QIODevice::WriteOnly) || !opaque.save(&copy, "JPG", JPEG_QUALITY) || !copy.commit())
	{
		return tr("The picture can't be copied in %1.").arg(directory);
	}
	rFile = file;
	return QString();
}

void Players::removeUnusedPictures() const
{
	const QString directory = getDirectory();
	if (directory.isEmpty() || !_rStatistics.isOpen())
	{
		return;
	}
	for (const QFileInfo& file : QDir(directory).entryInfoList(QStringList("*.jpg"), QDir::Files))
	{
		const bool bCopy = !QUuid::fromString(file.completeBaseName()).isNull(); // Only what importPicture() has written
		if (bCopy && std::none_of(_players.begin(), _players.end(), [&file](const Player& player) {return player.picture.file==file.fileName();}))
		{
			QFile::remove(file.filePath());
		}
	}
}

QRectF Players::getDefaultCrop(const QSize& size)
{
	if (size.isEmpty())
	{
		return QRectF(0, 0, 1, 1);
	}
	const double side = std::min(size.width(), size.height());
	const double width = side/size.width();
	const double height = side/size.height();
	return QRectF((1-width)/2, (1-height)/3, width, height); // A face is often in the upper part
}

QString Players::setPicture(qint64 id, const Picture& picture)
{
	const Player* pPlayer = find(id);
	if (!pPlayer)
	{
		return tr("This player does not exist.");
	}
	if (picture.key!=Picture::INITIAL && picture.key!=Picture::OWN && !getPictureKeys().contains(picture.key))
	{
		return tr("There is no picture named %1.").arg(picture.key);
	}
	Player player = *pPlayer;
	player.picture = picture;
	const QString& error = write(player);
	if (error.isEmpty())
	{
		removeUnusedPictures();
		emit signalChanged();
	}
	return error;
}

QPixmap Players::createPixmap(const QImage& image, const QRectF& crop, int size, double ratio)
{
	QPixmap pixmap(QSize(size, size)*ratio);
	pixmap.setDevicePixelRatio(ratio);
	pixmap.fill(Qt::transparent);
	const QRect source = QRectF(crop.x()*image.width(), crop.y()*image.height(), crop.width()*image.width(), crop.height()*image.height()).toRect().intersected(image.rect());
	if (source.isEmpty())
	{
		return pixmap;
	}
	const int side = std::max(1, int(std::lround(size*ratio)));
	QPainter painter(&pixmap);
	painter.setRenderHint(QPainter::Antialiasing);
	painter.setRenderHint(QPainter::SmoothPixmapTransform);
	QPainterPath circle;
	circle.addEllipse(QRectF(0, 0, size, size));
	painter.setPen(Qt::NoPen);
	QBrush brush(image.copy(source).scaled(side, side, Qt::IgnoreAspectRatio, Qt::SmoothTransformation)); // The edge of a brush is smooth, not the one of a clip
	brush.setTransform(QTransform::fromScale(1/ratio, 1/ratio));
	painter.fillPath(circle, brush);
	return pixmap;
}

QPixmap Players::getPixmap(const Picture& picture, const QString& name, int size, double ratio) const
{
	const QString id = QString("%1|%2|%3|%4,%5,%6,%7|%8|%9").arg(picture.key, picture.file, name).arg(picture.crop.x()).arg(picture.crop.y()).arg(picture.crop.width()).arg(picture.crop.height()).arg(size).arg(ratio);
	const auto it = _pixmaps.constFind(id);
	if (it!=_pixmaps.constEnd())
	{
		return *it;
	}
	QPixmap pixmap;
	if (picture.key==Picture::OWN)
	{
		const QImage& image = readPicture(picture.file);
		if (!image.isNull())
		{
			pixmap = createPixmap(image, picture.crop, size, ratio);
		}
	}
	else if (getPictureKeys().contains(picture.key))
	{
		QImage image(QSize(size, size)*ratio, QImage::Format_ARGB32_Premultiplied);
		image.fill(Qt::transparent);
		{
			QPainter painter(&image);
			QSvgRenderer(QString(":/players/%1.svg").arg(picture.key)).render(&painter);
		}
		pixmap = createPixmap(image, QRectF(0, 0, 1, 1), size, ratio);
	}
	if (pixmap.isNull()) // The first letter, also if the file was deleted
	{
		pixmap = QPixmap(QSize(size, size)*ratio);
		pixmap.setDevicePixelRatio(ratio);
		pixmap.fill(Qt::transparent);
		uint sum = 0;
		for (const QChar& character : name) {sum = sum*31+character.unicode();}
		QPainter painter(&pixmap);
		painter.setRenderHint(QPainter::Antialiasing);
		painter.setPen(Qt::NoPen);
		painter.setBrush(QColor(COLORS[sum%std::size(COLORS)]));
		painter.drawEllipse(QRectF(0, 0, size, size));
		QFont font = QGuiApplication::font();
		font.setPixelSize(std::max(1, qRound(size*0.5)));
		font.setBold(true);
		painter.setFont(font);
		painter.setPen(Qt::white);
		painter.drawText(QRectF(0, 0, size, size), Qt::AlignCenter, name.left(name.size()>1 && name.at(0).isHighSurrogate() ? 2 : 1).toUpper());
	}
	_pixmaps.insert(id, pixmap);
	return pixmap;
}

QPixmap Players::getPixmap(qint64 id, int size, double ratio) const
{
	if (const Player* pPlayer = find(id))
	{
		return getPixmap(pPlayer->picture, pPlayer->name, size, ratio);
	}

	// The guest: somebody without a face
	QPixmap pixmap(QSize(size, size)*ratio);
	pixmap.setDevicePixelRatio(ratio);
	pixmap.fill(Qt::transparent);
	QPainter painter(&pixmap);
	painter.setRenderHint(QPainter::Antialiasing);
	painter.scale(size/100., size/100.);
	QPainterPath circle;
	circle.addEllipse(QRectF(0, 0, 100, 100));
	QPainterPath body;
	body.addEllipse(QRectF(18, 62, 64, 64));
	painter.setPen(Qt::NoPen);
	painter.fillPath(circle, QColor(138, 143, 152));
	painter.fillPath(circle.intersected(body), Qt::white);
	painter.setBrush(Qt::white);
	painter.drawEllipse(QRectF(34, 22, 32, 34));
	return pixmap;
}

qint64 Players::getOwner(const SongResult& result) const
{
	if (hasAllProfiles() || result.profile.isEmpty())
	{
		return _players.front().id;
	}
	return getProfileOwner(result.profile);
}

qint64 Players::getProfileOwner(const QString& profile) const
{
	if (hasAllProfiles())
	{
		return _players.front().id;
	}
	const auto it = std::find_if(_players.begin(), _players.end(), [&profile](const Player& player) {return player.hasProfile(profile);});
	if (it!=_players.end())
	{
		return it->id;
	}
	const auto itOthers = std::find_if(_players.begin(), _players.end(), [&profile](const Player& player) {return player.bOthers && !player.refused.contains(profile);});
	return itOthers==_players.end() ? GUEST : itOthers->id;
}

void Players::setAsk(bool state)
{
	_bAsk = state;
	_pSettings->setValue(KEY_ASK, state);
}

void Players::setAskPause(int minutes)
{
	_askPause = qBound(int(MIN_PAUSE), minutes, int(MAX_PAUSE));
	_pSettings->setValue(KEY_PAUSE, _askPause);
}

void Players::setRanking(bool state)
{
	if (state!=_bRanking)
	{
		_bRanking = state;
		_pSettings->setValue(KEY_RANKING, state);
		emit signalChanged();
	}
}

bool Players::isQuestionAnswered() const {return _pSettings->value(KEY_ANSWERED, false).toBool();}
void Players::setQuestionAnswered() {_pSettings->setValue(KEY_ANSWERED, true);}

std::vector<Statistics::Player> Players::getExported(const std::vector<qint64>& ids) const
{
	std::vector<Statistics::Player> rows;
	for (const Player& player : _players)
	{
		if (std::find(ids.begin(), ids.end(), player.id)!=ids.end())
		{
			rows.push_back(toRow(player, false));
			if (!isSeveral() && _rStatistics.getPlayers().front().name.isEmpty())
			{
				rows.back().name.clear();
			}
		}
	}
	return rows;
}

void Players::completeProfiles(std::vector<Statistics::Player>& rPlayers, const std::vector<Profile>& profiles)
{
	std::vector<Player> players;
	for (const Statistics::Player& row : rPlayers) {players.push_back(parse(row, 0));}
	const bool bAlone = players.size()==1 && players.front().profiles.empty() && !players.front().bNoProfile && players.front().refused.isEmpty();
	const auto it = std::find_if(players.begin(), players.end(), [bAlone](const Player& player) {return bAlone || player.bOthers;});
	if (it==players.end())
	{
		return;
	}
	Player owner = *it;
	for (const Profile& profile : profiles)
	{
		if (!owner.hasProfile(profile.id) && !owner.refused.contains(profile.id) && std::none_of(players.begin(), players.end(), [&profile](const Player& other) {return other.hasProfile(profile.id);}))
		{
			owner.profiles.push_back(profile);
		}
	}
	Statistics::Player& rRow = rPlayers[size_t(it-players.begin())];
	rRow.data = toRow(owner, false).data;
}

Statistics::PlayerMap Players::propose(const std::vector<Statistics::Player>& players) const
{
	Statistics::PlayerMap map;
	std::set<qint64> used;
	for (const Statistics::Player& row : players)
	{
		const Player* pPlayer = row.id!=Statistics::FIRST_PLAYER ? find(row.id) : nullptr; // The first player of each computer has the same id
		pPlayer = pPlayer || row.name.isEmpty() ? pPlayer : find(row.name);
		pPlayer = !pPlayer && players.size()==1 && !isSeveral() ? &_players.front() : pPlayer;
		if (pPlayer && used.insert(pPlayer->id).second)
		{
			map[row.id].id = pPlayer->id;
		}
		else
		{
			map[row.id] = createRow(row);
		}
	}
	return map;
}

QString Players::getFreeName(const QString& name, std::set<QString>& rOthers) const
{
	QString result = name;
	for (int i=2; (!checkName(result, 0).isEmpty() || rOthers.count(result.toLower())>0) && i<1000; ++i)
	{
		result = QString("%1 %2").arg(name.left(MAX_NAME-5)).arg(i);
	}
	rOthers.insert(result.toLower());
	return result;
}

void Players::setFreeNames(Statistics::PlayerMap& rPlayers) const
{
	std::set<QString> names;
	for (auto& rPlayer : rPlayers)
	{
		if (rPlayer.second.id<=0)
		{
			rPlayer.second.name = getFreeName(rPlayer.second.name.simplified(), names);
		}
	}
}

Statistics::Player Players::createRow(const Statistics::Player& imported) const
{
	Player player = parse(imported, int(_players.size())+1);
	player.id = 0;
	player.settings = QJsonObject(); // Its slots are not here
	player.bOthers = false;
	player.bNoProfile = false;
	player.refused.clear();
	std::set<QString> names;
	player.name = getFreeName(player.name, names);
	const auto isTaken = [this](const Profile& profile) {return std::any_of(_players.begin(), _players.end(), [&profile](const Player& other) {return other.hasProfile(profile.id);});};
	player.profiles.erase(std::remove_if(player.profiles.begin(), player.profiles.end(), isTaken), player.profiles.end());
	return toRow(player, false);
}
