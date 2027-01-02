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
#include "Songs.h"
#include "SongsWidget.h"
#include "YargCareers.h"

#include <QtCore/QJsonArray>

#include <algorithm>
#include <cmath>

namespace
{
	const int MAX_REASON(2000);
	const QStringList KINDS = {"played", "not_played", "all"}; // In the order of SongAnalysis::Kind
	const QStringList UNLOCKS = {"stars", "finished_songs"};

	QJsonObject text(const QString& description) {return QJsonObject{{"type", "string"}, {"description", description}};}
	QJsonObject integer(const QString& description) {return QJsonObject{{"type", "integer"}, {"description", description}};}
	QJsonObject boolean(const QString& description) {return QJsonObject{{"type", "boolean"}, {"description", description}};}
	QJsonObject texts(const QString& description) {return QJsonObject{{"type", "array"}, {"items", QJsonObject{{"type", "string"}}}, {"description", description}};}
	QJsonObject choice(const QStringList& values, const QString& description) {return QJsonObject{{"type", "string"}, {"enum", QJsonArray::fromStringList(values)}, {"description", description}};}

	QStringList toTexts(const QJsonValue& value)
	{
		QStringList result;
		for (const QJsonValue& item : value.toArray()) {result << item.toString();}
		return result;
	}

	/// Shown to the user with the proposal
	QString getReason(const QJsonObject& arguments)
	{
		const QString reason = arguments["reason"].toString().left(MAX_REASON);
		return reason.isEmpty() ? QString() : "<p>"+reason.toHtmlEscaped().replace('\n', "<br>")+"</p>";
	}

	double round1(double value) {return std::round(value*10)/10;}

	QJsonObject toJson(const YargCareer::Numbers& numbers)
	{
		QJsonArray techniques;
		for (int technique : numbers.techniques) {techniques.append(SongTechniques::getKey(technique));}
		return QJsonObject{{"songs", numbers.songCount}, {"minutes", round1(numbers.length/60)}, {"not_played", numbers.notPlayedCount}, {"artists", numbers.artistCount}, {"styles", QJsonArray::fromStringList(numbers.styles)},
			{"slowest_bpm", qRound(numbers.minTempo)}, {"fastest_bpm", qRound(numbers.maxTempo)}, {"average_difficulty", round1(numbers.drums)}, {"songs_to_work_on", numbers.workCount}, {"techniques", techniques}};
	}

	QJsonObject toJson(const YargCareer::Criteria& criteria)
	{
		const auto getKeys = [&criteria](int wish)
		{
			QJsonArray keys;
			for (int technique : criteria.getTechniques(wish)) {keys.append(SongTechniques::getKey(technique));}
			return keys;
		};
		return QJsonObject{{"work_on", getKeys(YargCareer::WORK_ON)}, {"avoid", getKeys(YargCareer::AVOID)}, {"songs_to_work_on", criteria.workCount}, {"min_bpm", criteria.minTempo}, {"max_bpm", criteria.maxTempo},
			{"min_minutes", criteria.minLength}, {"max_minutes", criteria.maxLength}, {"min_year", criteria.minYear}, {"max_year", criteria.maxYear}, {"which", KINDS.value(criteria.kind)}, {"more_styles", QJsonArray::fromStringList(criteria.moreStyles)},
			{"no_styles", QJsonArray::fromStringList(criteria.refusedStyles)}, {"tempo_goes_up", criteria.bTempoUp}, {"artist_once", criteria.bArtistOnce}, {"elite_drums", criteria.bElite}};
	}

	/// @param bDetails With the tiers and their songs
	QJsonObject toJson(const YargCareers& careers, const YargCareer& career, bool bDetails)
	{
		const YargCareerProgress& progress = careers.getProgress(career);
		QJsonObject result{{"name", career.name}, {"in_yarg", !career.edition.isEmpty()}, {"contents", toJson(careers.getNumbers(career))}, {"started", progress.isStarted()}};
		if (!careers.isUpToDate(career))
		{
			result["warning"] = "YARG does not have the last changes: the user must close YARG, then use send_to_yarg again.";
		}
		if (progress.isStarted())
		{
			result["progress"] = QJsonObject{{"finished_songs", progress.finishedCount}, {"stars", progress.stars}, {"open_tiers", progress.openCount}, {"average_percent", progress.percent<0 ? QJsonValue() : QJsonValue(round1(progress.percent))},
				{"played_minutes", round1(progress.playedTime/60)}, {"minutes_left", round1(progress.remainingTime/60)}, {"started", progress.started.toString(Qt::ISODate)}, {"last_played", progress.last.toString(Qt::ISODate)}};
		}
		if (!bDetails)
		{
			return result;
		}
		QJsonArray tiers;
		for (size_t i=0; i<career.tiers.size(); ++i)
		{
			QJsonArray songs;
			for (size_t j=0; j<career.tiers[i].songs.size(); ++j)
			{
				const YargCareer::Song& song = career.tiers[i].songs[j];
				const YargCareerProgress::Song& state = progress.tiers[i].songs[j];
				QJsonObject item{{"id", song.songId}, {"name", song.getName()}, {"length", qRound(song.length)}, {"chosen_by_user", song.bChosen}};
				if (state.isFinished())
				{
					item["stars"] = state.stars;
					item["times"] = state.playCount;
					item["percent"] = state.percent<0 ? QJsonValue() : QJsonValue(round1(state.percent));
				}
				songs.append(item);
			}
			tiers.append(QJsonObject{{"number", int(i)+1}, {"name", career.getTierName(i)}, {"opens_with", career.getUnlockCount(i)}, {"open", progress.tiers[i].bOpen}, {"contents", toJson(careers.getNumbers(career, int(i)))}, {"songs", songs}});
		}
		result["tiers"] = tiers;
		result["songs_in_each_tier"] = career.songCount;
		result["first_difficulty"] = career.firstDrums;
		result["last_difficulty"] = career.lastDrums;
		result["opens_with"] = career.unlock==YargCareer::STARS ? "stars" : "finished_songs";
		result["needed"] = career.unlock==YargCareer::STARS ? career.stars : career.finishedSongs;
		result["criteria"] = toJson(career.criteria);
		return result;
	}

	/// Changes the settings which are given. @return Error message
	QString read(const QJsonObject& arguments, YargCareer& rCareer, const QStringList& allStyles)
	{
		const auto readNumber = [&arguments](const char* szName, int& rValue, int min, int max, bool bZero=false)
		{
			const int value = arguments[QLatin1String(szName)].toInt(rValue);
			const bool bValid = (value>=min && value<=max) || (bZero && value==0);
			rValue = bValid ? value : rValue;
			return bValid ? QString() : QString("%1 must be from %2 to %3.").arg(szName).arg(min).arg(max);
		};
		YargCareer::Criteria& rCriteria = rCareer.criteria;
		for (const auto& item : {std::make_pair(QString("which"), KINDS), std::make_pair(QString("opens_with"), UNLOCKS)})
		{
			if (arguments.contains(item.first) && !item.second.contains(arguments[item.first].toString()))
			{
				return QString("%1 must be one of: %2.").arg(item.first, item.second.join(", "));
			}
		}
		if (arguments.contains("opens_with"))
		{
			rCareer.unlock = arguments["opens_with"].toString()=="finished_songs" ? YargCareer::FINISHED_SONGS : YargCareer::STARS;
		}
		const bool bStars = rCareer.unlock==YargCareer::STARS;
		for (const QString& error : {readNumber("tiers", rCareer.tierCount, 1, YargCareer::MAX_TIERS), readNumber("songs_in_each_tier", rCareer.songCount, 1, YargCareer::MAX_SONGS),
			readNumber("first_difficulty", rCareer.firstDrums, 0, YargCareer::MAX_DRUMS), readNumber("last_difficulty", rCareer.lastDrums, 0, YargCareer::MAX_DRUMS),
			readNumber("needed", bStars ? rCareer.stars : rCareer.finishedSongs, 1, bStars ? int(YargCareer::MAX_STARS) : int(YargCareer::MAX_SONGS)),
			readNumber("songs_to_work_on", rCriteria.workCount, 1, YargCareer::MAX_SONGS), readNumber("min_bpm", rCriteria.minTempo, 20, 400, true), readNumber("max_bpm", rCriteria.maxTempo, 20, 400, true),
			readNumber("min_minutes", rCriteria.minLength, 0, 60), readNumber("max_minutes", rCriteria.maxLength, 0, 60), readNumber("min_year", rCriteria.minYear, 1900, 2100, true), readNumber("max_year", rCriteria.maxYear, 1900, 2100, true)})
		{
			if (!error.isEmpty())
			{
				return error;
			}
		}
		for (const auto& limits : {std::make_pair(rCriteria.minTempo, rCriteria.maxTempo), std::make_pair(rCriteria.minLength, rCriteria.maxLength), std::make_pair(rCriteria.minYear, rCriteria.maxYear)})
		{
			if (limits.second>0 && limits.first>limits.second)
			{
				return "A minimum is higher than its maximum.";
			}
		}
		for (const auto& item : {std::make_pair("work_on", YargCareer::WORK_ON), std::make_pair("avoid", YargCareer::AVOID)})
		{
			const QLatin1String key(item.first);
			if (!arguments.contains(key))
			{
				continue;
			}
			for (int& rWish : rCriteria.techniques) {rWish = rWish==item.second ? int(YargCareer::ANY) : rWish;}
			for (const QString& name : toTexts(arguments[key]))
			{
				const int technique = SongTechniques::fromKey(name);
				if (technique<0)
				{
					return QString("The technique \"%1\" does not exist.").arg(name);
				}
				rCriteria.techniques[size_t(technique)] = item.second;
			}
		}
		for (const auto& item : {std::make_pair("more_styles", &rCriteria.moreStyles), std::make_pair("no_styles", &rCriteria.refusedStyles)})
		{
			const QLatin1String key(item.first);
			if (!arguments.contains(key))
			{
				continue;
			}
			item.second->clear();
			for (const QString& name : toTexts(arguments[key]))
			{
				const auto it = std::find_if(allStyles.begin(), allStyles.end(), [&name](const QString& style) {return style.compare(name, Qt::CaseInsensitive)==0;});
				if (it==allStyles.end())
				{
					return QString("No song has the style \"%1\". Styles: %2.").arg(name, allStyles.mid(0, 40).join(", "));
				}
				*item.second << *it;
			}
		}
		rCriteria.kind = arguments.contains("which") ? int(KINDS.indexOf(arguments["which"].toString())) : rCriteria.kind;
		rCriteria.bTempoUp = arguments["tempo_goes_up"].toBool(rCriteria.bTempoUp);
		rCriteria.bArtistOnce = arguments["artist_once"].toBool(rCriteria.bArtistOnce);
		rCriteria.bElite = arguments["elite_drums"].toBool(rCriteria.bElite);
		return QString();
	}
}

void ApplicationTools::addYargCareerTools()
{
	QStringList keys;
	for (int i=0; i<SongTechniques::COUNT; ++i) {keys << SongTechniques::getKey(i);}
	const auto techniques = [&keys](const QString& description) {return QJsonObject{{"type", "array"}, {"items", QJsonObject{{"type", "string"}, {"enum", QJsonArray::fromStringList(keys)}}}, {"description", description}};};
	add("edit_yarg_career", "Careers for YARG 0.16 or later, made with the songs of the user: tiers from the easiest songs to the hardest ones, and a tier opens in YARG with the stars or the finished songs of the ones before. eProDrums chooses the songs with the criteria, then the user changes them. "
		"list: all of them, with their progress in YARG. show: one career, with its tiers and its songs. create, duplicate, rename, delete. set: other settings or criteria, the songs are chosen again if it is needed, except the ones changed by the user or already finished. "
		"choose_again: other songs. another_song: eProDrums replaces this song. add, remove: songs of a tier. rename_tier. send_to_yarg, remove_from_yarg: YARG must be closed, and started again after it; the user must accept it, as delete. "
		"weak_techniques: what the user misses the most, good for work_on. never_choose, accept_again: songs, or all the songs of artists, for all the careers; without songs and artists, tells the ones which are refused. "
		"The progress is only in YARG: a song counts when it is played from the career of the game.",
		Exercises::createSchema(QJsonObject
		{
			{"action", choice({"list", "show", "create", "set", "choose_again", "duplicate", "rename", "delete", "another_song", "add", "remove", "rename_tier", "send_to_yarg", "remove_from_yarg", "weak_techniques", "never_choose", "accept_again"}, "list by default")},
			{"name", text("Name of the career")},
			{"new_name", text("rename, duplicate, rename_tier. Empty for rename_tier: the usual name")},
			{"songs", texts("another_song, add, remove, never_choose, accept_again: names or id of list_songs")},
			{"artists", texts("never_choose, accept_again")},
			{"tier", integer("add, rename_tier: from 1")},
			{"tiers", integer("create, set: 6 by default, as for the next ones")},
			{"songs_in_each_tier", integer("5 by default")},
			{"first_difficulty", integer("Of the drums in the first tier, from 0 to 6. 1 by default")},
			{"last_difficulty", integer("5 by default")},
			{"opens_with", choice(UNLOCKS, "What opens the next tier, stars by default")},
			{"needed", integer("Stars for each song on average, 3 by default, or finished songs of each tier")},
			{"work_on", techniques("Songs with these techniques in each tier, see songs_to_work_on. Replaces the previous ones, as avoid")},
			{"avoid", techniques("No song with these techniques")},
			{"songs_to_work_on", integer("In each tier, 3 by default. There can be less of them: a rare technique is not in the easy songs")},
			{"min_bpm", integer("0: no limit, as for the next ones")},
			{"max_bpm", integer("Tempo of the songs")},
			{"min_minutes", integer("Length of the songs")},
			{"max_minutes", integer("Length of the songs")},
			{"min_year", integer("Year of the songs")},
			{"max_year", integer("Year of the songs")},
			{"which", choice(KINDS, "Already played or not, all by default")},
			{"more_styles", texts("Chosen first, for example Metal")},
			{"no_styles", texts("No song of these styles")},
			{"tempo_goes_up", boolean("The slow songs first, the fast ones at the end")},
			{"artist_once", boolean("true by default")},
			{"elite_drums", boolean("Only the songs with a track for the Elite Drums")},
			{"reason", text("Why, for the user. Needed by delete, send_to_yarg and remove_from_yarg")}
		}), false, [this](const QJsonObject& arguments, const Reply& reply) {useSongs([this, arguments, reply]() {editYargCareer(arguments, reply);});}, true);
}

void ApplicationTools::editYargCareer(const QJsonObject& arguments, const Reply& reply)
{
	Songs* pSongs = _pWindow->_pSongs;
	YargCareers& rCareers = pSongs->getYargCareers();
	const QString action = arguments["action"].toString("list");
	const QString newName = arguments["new_name"].toString().simplified();
	const auto refuse = [&reply](const QString& error) {reply(QJsonObject(), error);};
	const auto show = [&](const QString& id)
	{
		const YargCareer* pCareer = rCareers.find(id);
		pSongs->getWidget()->showYargCareer(id);
		reply(pCareer ? toJson(rCareers, *pCareer, true) : QJsonObject(), QString());
	};
	if (action=="list")
	{
		QJsonArray careers;
		for (const YargCareer& career : rCareers.getCareers()) {careers.append(toJson(rCareers, career, false));}
		reply(QJsonObject{{"careers", careers}}, QString());
		return;
	}
	if (action=="weak_techniques")
	{
		QJsonArray keys;
		for (int technique : rCareers.findWeakTechniques()) {keys.append(SongTechniques::getKey(technique));}
		reply(QJsonObject{{"techniques", keys}, {"note", keys.isEmpty() ? "No technique is clearly missed more than the other ones in the songs of the user." : "The songs with these techniques are played worse than the other ones with the same difficulty."}}, QString());
		return;
	}

	QString error;
	const SongHistory::Data& data = pSongs->getHistory().getData();
	QStringList ids;
	QStringList names;
	const YargCareer* pChanged = action=="remove" || action=="another_song" ? rCareers.findByName(arguments["name"].toString()) : nullptr;
	for (const QString& name : toTexts(arguments["songs"]))
	{
		// First the songs of the career: their files can be deleted
		QStringList found;
		for (const YargCareer::Tier& tier : pChanged ? pChanged->tiers : std::vector<YargCareer::Tier>())
		{
			for (const YargCareer::Song& song : tier.songs)
			{
				if (song.songId==name || song.title.compare(name, Qt::CaseInsensitive)==0 || song.getName().compare(name, Qt::CaseInsensitive)==0) {found << song.songId;}
			}
		}
		(found.size()==1 ? ids : names) << (found.size()==1 ? found[0] : name);
	}
	ids << findSongs(data, names, error);
	ids.removeDuplicates();
	if (!error.isEmpty())
	{
		refuse(error);
		return;
	}
	if (action=="never_choose" || action=="accept_again")
	{
		std::vector<YargRefusal> refusals;
		for (const QString& id : ids) {refusals.push_back({id, data.find(id)->title, data.find(id)->artist});}
		for (const QString& artist : toTexts(arguments["artists"]))
		{
			if (!artist.simplified().isEmpty()) {refusals.push_back({QString(), QString(), artist.simplified()});}
		}
		for (const YargRefusal& refusal : refusals) {action=="never_choose" ? rCareers.addRefusal(refusal) : rCareers.removeRefusal(refusal);}
		QJsonArray songs;
		QJsonArray artists;
		for (const YargRefusal& refusal : rCareers.getRefusals()) {(refusal.songId.isEmpty() ? artists : songs).append(refusal.getName());}
		reply(QJsonObject{{"never_songs", songs}, {"never_artists", artists}, {"note", "The careers do not change before choose_again."}}, QString());
		return;
	}
	if (action=="create")
	{
		YargCareer career;
		career.name = arguments["name"].toString();
		error = read(arguments, career, rCareers.getStyles());
		if (error.isEmpty() && rCareers.createChooser(career.criteria).getCount()==0)
		{
			error = "No song is possible with these criteria.";
		}
		error.isEmpty() ? show(rCareers.create(career)) : refuse(error);
		return;
	}

	const YargCareer* pCareer = rCareers.findByName(arguments["name"].toString());
	if (!pCareer)
	{
		refuse(QString("The career \"%1\" does not exist.").arg(arguments["name"].toString()));
		return;
	}
	YargCareer career = *pCareer;
	const QString id = career.id;
	const int tier = arguments["tier"].toInt(0)-1;
	const auto findSong = [&career](const QString& songId)
	{
		for (size_t i=0; i<career.tiers.size(); ++i)
		{
			for (size_t j=0; j<career.tiers[i].songs.size(); ++j)
			{
				if (career.tiers[i].songs[j].songId==songId) {return std::make_pair(int(i), j);}
			}
		}
		return std::make_pair(-1, size_t(0));
	};
	if (action=="set" || action=="choose_again")
	{
		const YargCareer before = career;
		error = read(arguments, career, rCareers.getStyles());
		if (!error.isEmpty())
		{
			refuse(error);
			return;
		}
		const bool bChoose = action=="choose_again" || career.tierCount!=before.tierCount || career.songCount!=before.songCount || career.firstDrums!=before.firstDrums || career.lastDrums!=before.lastDrums
			|| career.toJson()["criteria"]!=before.toJson()["criteria"];
		if (bChoose && rCareers.createChooser(career.criteria).getCount()==0)
		{
			refuse("No song is possible with these criteria.");
			return;
		}
		if (bChoose)
		{
			rCareers.choose(career);
		}
		else
		{
			rCareers.set(career);
		}
	}
	else if (action=="duplicate")
	{
		const QString copy = rCareers.duplicate(id);
		if (!newName.isEmpty()) {rCareers.rename(copy, newName);}
		show(copy);
		return;
	}
	else if (action=="rename")
	{
		const YargCareer* pOther = rCareers.findByName(newName);
		if (newName.isEmpty() || (pOther && pOther->id!=id))
		{
			refuse(newName.isEmpty() ? "new_name is missing." : "Another career has this name.");
			return;
		}
		rCareers.rename(id, newName);
	}
	else if (action=="rename_tier")
	{
		if (tier<0 || tier>=int(career.tiers.size()))
		{
			refuse("This tier does not exist: tier is from 1.");
			return;
		}
		rCareers.renameTier(id, size_t(tier), newName);
	}
	else if (action=="add" || action=="remove" || action=="another_song")
	{
		if (ids.isEmpty())
		{
			refuse("songs is missing.");
			return;
		}
		if (action=="add" && (tier<0 || tier>=int(career.tiers.size())))
		{
			refuse("This tier does not exist: tier is from 1.");
			return;
		}
		for (const QString& songId : ids)
		{
			if (career.contains(songId)==(action=="add"))
			{
				refuse(QString(action=="add" ? "\"%1\" is already in this career." : "\"%1\" is not in this career.").arg(data.find(songId)->getName()));
				return;
			}
		}
		for (const QString& songId : ids)
		{
			career = *rCareers.find(id);
			const std::pair<int, size_t> place = findSong(songId);
			if (action=="add" && !rCareers.addSong(id, size_t(tier), songId))
			{
				refuse(QString("YARG can not find \"%1\": its files are not in the folders of YARG.").arg(data.find(songId)->getName()));
				return;
			}
			if (action=="another_song" && !rCareers.replaceSong(id, size_t(place.first), place.second))
			{
				refuse("There is no other song with the criteria of this career.");
				return;
			}
			if (action=="remove") {rCareers.removeSong(id, size_t(place.first), place.second);}
		}
	}
	else if (action=="delete")
	{
		reply(_pExercises->ask(tr("The assistant wants to delete a career"), getReason(arguments)+"<p>"+(career.edition.isEmpty() ? tr("Delete the career <b>%1</b>") : tr("Delete the career <b>%1</b>, also in YARG. Close YARG before")).arg(career.name.toHtmlEscaped())+"</p>", true,
			[&rCareers, id]() {return rCareers.remove(id);}), QString());
		return;
	}
	else if (action=="send_to_yarg" || action=="remove_from_yarg")
	{
		const bool bSend = action=="send_to_yarg";
		reply(_pExercises->ask(bSend ? tr("The assistant wants to send a career to YARG") : tr("The assistant wants to remove a career from YARG"), getReason(arguments)+"<p>"
			+(bSend ? tr("The career <b>%1</b> is copied in YARG 0.16 or later. Close YARG before, then start it again.") : tr("The career <b>%1</b> is removed from YARG, and stays here with its stars. Close YARG before, then start it again.")).arg(career.name.toHtmlEscaped())+"</p>", true,
			[&rCareers, id, bSend]() {return rCareers.setInYarg(id, bSend);}), QString());
		return;
	}
	else if (action!="show")
	{
		refuse(QString("The action \"%1\" does not exist.").arg(action));
		return;
	}
	show(id);
}
