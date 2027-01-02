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
#include "ApplicationTools.h"
#include "Exercises.h"
#include "MainWindow.h"
#include "PlayerDialogs.h"
#include "Players.h"
#include "Ranking.h"
#include "WeekReport.h"

#include <QtCore/QFileInfo>
#include <QtCore/QJsonArray>

#include <algorithm>
#include <iterator>

/**
 * Tools of the assistant for the players of the drum kit and their ranking. See ApplicationTools.
 */
namespace
{
	const char* const GUEST_NAME = "guest";

	QJsonObject text(const QString& description) {return QJsonObject{{"type", "string"}, {"description", description}};}
	QJsonObject integer(const QString& description) {return QJsonObject{{"type", "integer"}, {"description", description}};}
	QJsonObject boolean(const QString& description) {return QJsonObject{{"type", "boolean"}, {"description", description}};}
	QJsonObject texts(const QString& description) {return QJsonObject{{"type", "array"}, {"items", QJsonObject{{"type", "string"}}}, {"description", description}};}
	QJsonObject choice(const QStringList& values, const QString& description) {return QJsonObject{{"type", "string"}, {"enum", QJsonArray::fromStringList(values)}, {"description", description}};}

	QString getUnknownPlayer(const QString& name)
	{
		return name.isEmpty() ? QString("Give the name of a player, see get_players.") : QString("The player \"%1\" does not exist, see get_players.").arg(name);
	}
}

void ApplicationTools::addPlayerTools()
{
	add("get_players", "The persons who use this drum kit, for example a family: each one has their own exercises results, objectives, songs of YARG (by their profile of YARG) and last settings. "
		"All the other tools give and change what the current player has played. With several players, the user can also choose guest: nothing is counted. "
		"With sessions_of, the answer also has the exercises of this player as sessions (attempts played one after the other), to give them to another one with edit_players. The first call can take one minute: the songs of YARG are read.",
		Exercises::createSchema(QJsonObject{{"sessions_of", text("Name of a player")}}), true, [this](const QJsonObject& arguments, const Reply& reply)
		{
			const QString name = arguments["sessions_of"].toString();
			const Players::Player* pPlayer = _pExercises->getPlayers().find(name);
			if (!name.isEmpty() && !pPlayer)
			{
				reply(QJsonObject(), getUnknownPlayer(name));
				return;
			}
			const qint64 id = pPlayer ? pPlayer->id : qint64(Players::GUEST);
			useSongs([this, id, reply]()
			{
				QJsonObject result = getPlayers();
				if (id!=Players::GUEST)
				{
					QJsonArray sessions;
					for (const GiveAttemptsDlg::Session& session : GiveAttemptsDlg::getSessions(_pExercises->getStatistics().getAttempts(id)))
					{
						sessions.append(QJsonObject{{"session", session.first.toString(Qt::ISODate)}, {"until", session.last.toString(Qt::ISODate)}, {"attempts", int(session.attempts.size())}, {"exercises", QJsonArray::fromStringList(session.exercises)}});
					}
					result["sessions"] = sessions;
				}
				reply(result, QString());
			});
		});

	add("edit_players", "Changes the players, as the page Players of the settings and the button of the toolbar. select: another player plays now (guest: not counted). played_by: the result of the exercise which is displayed was played by this player, who is then the current one. "
		"add: a new player. change: name, picture or profiles of YARG of a player. options: the question before an exercise and the ranking. They are done at once: ask the user first. Only played_by with guest waits for the agreement of the user: this result is deleted from the statistics. "
		"give_attempts: some sessions of exercises were played by somebody else. remove: everything that the player has done goes to give_to, or is deleted if delete is true; the user must always accept it. Not while an exercise is played. The answer has the players, as get_players.",
		Exercises::createSchema(QJsonObject
		{
			{"action", choice({"select", "played_by", "add", "change", "give_attempts", "remove", "options"}, "What to do")},
			{"player", text("Name of the player. guest is possible for select and played_by")},
			{"name", text("New name, for change")},
			{"picture", text("For add and change: one of pictures in get_players, initial for the first letter of the name, or the complete path of an image of this computer. eProDrums keeps a small copy of it")},
			{"profiles", texts("For add and change: names of all the profiles of YARG of this player, see yarg_profiles in get_players. Their id if several profiles have the same name and are not of the same player. The other players do not have them anymore")},
			{"give_to", text("For give_attempts and remove: name of the player who receives them")},
			{"sessions", texts("For give_attempts: session of the sessions of get_players")},
			{"delete", boolean("For remove, without give_to: the results of the player are deleted. The scores of YARG are not changed")},
			{"ask", boolean("For options: before an exercise, after a pause, eProDrums asks who plays")},
			{"ask_after_minutes", integer(QString("For options: length of this pause, %1 to %2").arg(int(Players::MIN_PAUSE)).arg(int(Players::MAX_PAUSE)))},
			{"ranking", boolean("For options: the ranking is displayed")},
			{"reason", text("Why, in one sentence for the user")}
		}, {"action"}), false, [this](const QJsonObject& arguments, const Reply& reply)
		{
			if (arguments["action"].toString()=="played_by")
			{
				editPlayers(arguments, reply); // At once: another result can be displayed when the songs are read
				return;
			}

			// The profiles of YARG must be known: the ones of the first player are written when there is another one
			useSongs([this, arguments, reply]() {editPlayers(arguments, reply);});
		}, true);

	add("get_ranking", "Ranking of the players in a period, as the tab Progress: one point for each day played, each record beaten and each goal reached, so everybody plays against their own results. "
		"It also has the weeks won, and the best result of each player for the songs (same difficulty) and the exercises that several players have done. Be kind with the last one, and find what each one does well. The first call can take one minute.",
		Exercises::createSchema(QJsonObject
		{
			{"period", choice({"week", "month", "year", "all"}, "week by default: the last seven days, today included. month: the last 30 days. year: the last 12 months")},
			{"ago", integer("0 by default: the last period. 1: the same time before, 2... Not used with all")}
		}), true, [this](const QJsonObject& arguments, const Reply& reply)
		{
			const int ago = arguments["ago"].toInt(0);
			const WeekReport::Period period = WeekReport::findPeriod(arguments["period"].toString("week"));
			const Players& players = _pExercises->getPlayers();
			const QString error = ago<0 ? "ago must be 0 or more." : period==WeekReport::PERIOD_COUNT ? "period must be week, month, year or all."
				: !players.isSeveral() ? "There is only one player." : !players.isRanking() ? "The user does not want a ranking between the players: see the options of edit_players." : "";
			if (!error.isEmpty())
			{
				reply(QJsonObject(), error);
				return;
			}
			useSongs([this, period, ago, reply]() {reply(_pWindow->createRanking(period, ago).toJson([this](qint64 id) {return _pExercises->getPlayers().getName(id);}), QString());});
		});
}

QJsonObject ApplicationTools::getPlayers() const
{
	const Players& players = _pExercises->getPlayers();
	const SongHistory& history = _pWindow->_pSongs->getHistory();
	QJsonArray items;
	for (const Players::Player& player : players.getPlayers())
	{
		QStringList profiles;
		for (const Players::Profile& profile : player.profiles) {profiles << profile.name;}
		QJsonObject item{{"name", player.name}, {"current", player.id==players.getCurrent()}, {"picture", player.picture.key}, {"songs_played", int(history.getPlays(player.id).size())},
			{"attempts", int(_pExercises->getStatistics().getAttempts(player.id).size())}, {"yarg_profiles", QJsonArray::fromStringList(profiles)}};
		if (players.hasAllProfiles())
		{
			item["yarg_profiles"] = "all"; // The only player
		}
		items.append(item);
	}
	QJsonArray profiles;
	for (const SongHistory::Profile& profile : history.getProfiles())
	{
		SongResult result;
		result.profile = profile.id;
		profiles.append(QJsonObject{{"name", profile.name}, {"id", profile.id}, {"songs_played", profile.playCount}, {"elite_drums", profile.eliteCount}, {"player", players.getName(players.getOwner(result))}});
	}
	return QJsonObject{{"players", items}, {"current", players.isGuest() ? QString(GUEST_NAME) : players.getCurrentName()}, {"yarg_profiles", profiles},
		{"options", QJsonObject{{"ask", players.isAsk()}, {"ask_after_minutes", players.getAskPause()}, {"ranking", players.isRanking()}}}, {"pictures", QJsonArray::fromStringList(Players::getPictureKeys())}};
}

void ApplicationTools::editPlayers(const QJsonObject& arguments, const Reply& reply)
{
	Players& rPlayers = _pExercises->getPlayers();
	const QString action = arguments["action"].toString();
	const QString name = arguments["player"].toString();
	const Players::Player* pPlayer = rPlayers.find(name);
	const Players::Player* pReceiver = rPlayers.find(arguments["give_to"].toString());
	const QString reason = arguments["reason"].toString().left(500);
	const QString html = reason.isEmpty() ? QString() : "<p>"+reason.toHtmlEscaped()+"</p>";
	const auto finish = [this, reply](const QString& error) {reply(error.isEmpty() ? getPlayers() : QJsonObject(), error);};
	const bool bGuest = name.compare(GUEST_NAME, Qt::CaseInsensitive)==0 && !pPlayer;
	if (action!="add" && action!="options" && !pPlayer && !(bGuest && (action=="select" || action=="played_by")))
	{
		finish(getUnknownPlayer(name));
		return;
	}
	const qint64 id = pPlayer ? pPlayer->id : qint64(Players::GUEST);
	if (action=="select")
	{
		const QString& error = rPlayers.select(id);
		if (error.isEmpty())
		{
			_pExercises->skipPlayerQuestion();
		}
		finish(error);
	}
	else if (action=="played_by")
	{
		const qint64 attempt = _pExercises->getRecordedId();
		if (id==Players::GUEST && attempt>0 && !rPlayers.isGuest() && _pExercises->getPlayer().getState()==ExercisePlayer::FINISHED)
		{
			const QString question = tr("The displayed result of <b>%1</b> was played by the guest: it is <b>deleted</b> from the statistics of %2.").arg(_pExercises->getPlayer().getScore().title.toHtmlEscaped(), rPlayers.getCurrentName().toHtmlEscaped());
			reply(_pExercises->ask(tr("The assistant wants to delete a result"), html+"<p>"+question+"</p>", true, [this, attempt, player=rPlayers.getCurrent()]()
			{
				const bool bSame = _pExercises->getRecordedId()==attempt && _pExercises->getPlayers().getCurrent()==player; // It can have been given to somebody else
				return bSame ? _pExercises->setPlayedBy(Players::GUEST) : tr("This result is not displayed anymore.");
			}), QString());
			return;
		}
		const QString& error = _pExercises->setPlayedBy(id);
		if (!error.isEmpty())
		{
			finish(error);
			return;
		}
		useSongs([finish]() {finish(QString());});
	}
	else if (action=="options")
	{
		const int minutes = arguments["ask_after_minutes"].toInt(rPlayers.getAskPause());
		if (minutes<Players::MIN_PAUSE || minutes>Players::MAX_PAUSE)
		{
			finish(QString("ask_after_minutes must be from %1 to %2.").arg(int(Players::MIN_PAUSE)).arg(int(Players::MAX_PAUSE)));
			return;
		}
		rPlayers.setAskPause(minutes);
		rPlayers.setAsk(arguments["ask"].toBool(rPlayers.isAsk()));
		rPlayers.setRanking(arguments["ranking"].toBool(rPlayers.isRanking()));
		finish(QString());
	}
	else if (action=="add" || action=="change")
	{
		// Everything is checked before the first change
		const QString newName = action=="add" ? name : arguments["name"].toString();
		const Players::Player* pSame = rPlayers.find(newName);
		QString error = action=="add" || !newName.isEmpty() ? Players::checkNewName(newName) : QString();
		error = error.isEmpty() && pSame && pSame!=pPlayer ? QString("There is already a player \"%1\".").arg(pSame->name) : error;
		std::vector<Players::Profile> profiles;
		for (const QJsonValue& value : arguments["profiles"].toArray())
		{
			const std::vector<SongHistory::Profile>& known = _pWindow->_pSongs->getHistory().getProfiles();
			const QString text = value.toString();
			std::vector<SongHistory::Profile> found;
			std::copy_if(known.begin(), known.end(), std::back_inserter(found), [&text](const SongHistory::Profile& profile) {return profile.id==text;});
			if (found.empty())
			{
				// Two editions of YARG can have the same name. The ones of the other players are only taken if there is no other one
				std::copy_if(known.begin(), known.end(), std::back_inserter(found), [&text](const SongHistory::Profile& profile) {return profile.name.compare(text, Qt::CaseInsensitive)==0;});
				const auto isTaken = [&rPlayers, id](const SongHistory::Profile& profile)
				{
					SongResult result;
					result.profile = profile.id;
					const qint64 owner = rPlayers.getOwner(result);
					return owner!=id && owner!=Players::GUEST;
				};
				if (!std::all_of(found.begin(), found.end(), isTaken))
				{
					found.erase(std::remove_if(found.begin(), found.end(), isTaken), found.end());
				}
			}
			if (found.empty())
			{
				error = error.isEmpty() ? QString("The profile \"%1\" has played no song of the drums in YARG, see yarg_profiles in get_players.").arg(text) : error;
				break;
			}
			for (const SongHistory::Profile& profile : found)
			{
				if (std::none_of(profiles.begin(), profiles.end(), [&profile](const Players::Profile& other) {return other.id==profile.id;}))
				{
					profiles.push_back(Players::Profile{profile.id, profile.name});
				}
			}
		}
		Players::Picture picture = pPlayer && action=="change" ? pPlayer->picture : Players::Picture(); // The own one is kept for later
		const QString key = arguments["picture"].toString();
		if (error.isEmpty() && !key.isEmpty())
		{
			picture.key = key;
			if (key!=Players::Picture::INITIAL && !Players::getPictureKeys().contains(key))
			{
				picture.key = Players::Picture::OWN;
				error = ExerciseList::isLocalPath(key) && QFileInfo(key).isFile() ? rPlayers.importPicture(key, picture.file) : QString("picture must be one of pictures in get_players, initial, or the complete path of an image of this computer.");
				picture.crop = error.isEmpty() ? Players::getDefaultCrop(rPlayers.readPicture(picture.file).size()) : QRectF();
			}
		}
		qint64 changed = id;
		if (error.isEmpty())
		{
			error = action=="add" ? rPlayers.add(newName, &changed) : newName.isEmpty() ? QString() : rPlayers.rename(id, newName);
		}
		if (error.isEmpty() && !key.isEmpty())
		{
			error = rPlayers.setPicture(changed, picture);
		}
		if (error.isEmpty() && arguments.contains("profiles"))
		{
			std::vector<Players::Profile> others = Songs::toProfiles(_pWindow->_pSongs->getHistory().getProfiles());
			_pWindow->_pSongs->resolveProfiles();
			if (rPlayers.hasAllProfiles())
			{
				others.erase(std::remove_if(others.begin(), others.end(), [&profiles](const Players::Profile& other) {return std::any_of(profiles.begin(), profiles.end(), [&other](const Players::Profile& profile) {return profile.id==other.id;});}), others.end());
				error = others.empty() ? QString() : rPlayers.keepOwnProfiles(profiles, others, profiles); // Alone, without the other ones
			}
			else
			{
				error = rPlayers.setProfiles(changed, profiles);
			}
		}
		rPlayers.removeUnusedPictures();
		finish(error);
	}
	else if (action=="give_attempts")
	{
		QStringList sessions;
		for (const QJsonValue& value : arguments["sessions"].toArray()) {sessions << value.toString();}
		std::vector<qint64> attempts;
		for (const GiveAttemptsDlg::Session& session : GiveAttemptsDlg::getSessions(_pExercises->getStatistics().getAttempts(id)))
		{
			if (sessions.removeAll(session.first.toString(Qt::ISODate))>0)
			{
				attempts.insert(attempts.end(), session.attempts.begin(), session.attempts.end());
			}
		}
		if (!pReceiver || pReceiver==pPlayer || !sessions.isEmpty() || attempts.empty())
		{
			finish(!pReceiver || pReceiver==pPlayer ? QString("give_to must be another player of get_players.") : sessions.isEmpty() ? QString("Give at least one session.") : QString("The session \"%1\" does not exist, see sessions_of in get_players.").arg(sessions.first()));
			return;
		}
		const qint64 receiver = pReceiver->id;
		const QString question = tr("Give %1 attempts of exercises of <b>%2</b> to <b>%3</b>").arg(attempts.size()).arg(pPlayer->name.toHtmlEscaped(), pReceiver->name.toHtmlEscaped());
		reply(_pExercises->ask(tr("The assistant wants to give attempts to another player"), html+"<p>"+question+"</p>", false, [this, attempts, id, receiver]()
		{
			// Some of them can have been given to somebody else meanwhile
			std::vector<qint64> own = attempts;
			const Statistics& statistics = _pExercises->getStatistics();
			own.erase(std::remove_if(own.begin(), own.end(), [&statistics, id](qint64 attempt) {return !statistics.find(attempt) || statistics.find(attempt)->player!=id;}), own.end());
			return own.empty() ? tr("These attempts do not belong to this player anymore.") : _pExercises->getPlayers().giveAttempts(own, receiver);
		}), QString());
	}
	else if (action=="remove")
	{
		const bool bDelete = arguments["delete"].toBool();
		if (!rPlayers.isSeveral() || pReceiver==pPlayer || !pReceiver==!bDelete)
		{
			finish(!rPlayers.isSeveral() ? "The only player can't be removed." : "Give either give_to, with the name of another player, or delete: true.");
			return;
		}
		const qint64 receiver = pReceiver ? pReceiver->id : qint64(Players::GUEST);
		const QString played = PlayerDialogs::getPlayedText(int(_pWindow->_pSongs->getHistory().getPlays(id).size()), int(_pExercises->getStatistics().getAttempts(id).size()));
		const QString question = pReceiver ? tr("Remove the player <b>%1</b>. Their results (%2) are given to <b>%3</b>.").arg(pPlayer->name.toHtmlEscaped(), played, pReceiver->name.toHtmlEscaped())
			: tr("Remove the player <b>%1</b> and <b>delete their results</b> (%2). The scores of YARG are not changed.").arg(pPlayer->name.toHtmlEscaped(), played);
		reply(_pExercises->ask(tr("The assistant wants to remove a player"), html+"<p>"+question+"</p>", true, [this, id, receiver]() {return _pWindow->_pSongs->removePlayer(id, receiver);}), QString());
	}
	else
	{
		finish("Unknown action.");
	}
}
