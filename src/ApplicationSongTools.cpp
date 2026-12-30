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
#include "SongReport.h"
#include "Songs.h"
#include "SongsWidget.h"

#include <QtCore/QDir>
#include <QtCore/QJsonArray>

#include <algorithm>
#include <cmath>
#include <map>
#include <memory>
#include <set>

/**
 * Tools of the assistant for all the songs played in YARG: list, patterns, setlists and training songs. See ApplicationTools.
 */
namespace
{
	const int MAX_SONGS(300);
	const int DEFAULT_SONGS(50);
	const int MAX_PATTERNS(12);
	const int DEFAULT_SUGGESTIONS(10);
	const int MAX_SUGGESTIONS(50);
	const int MAX_REASON(2000);
	const QStringList TEMPOS({"under_100", "100_to_130", "130_to_160", "over_160"});
	const QStringList PROPOSALS({"to_work_on", "one_pattern", "nearly_perfect", "forgotten", "session", "new_songs", "technique"});
	const QStringList LENGTHS({"under_3_min", "3_to_5_min", "over_5_min"});
	const QStringList KINDS({"played", "not_played", "all"});
	const QStringList ELITE({"with", "without"});
	const QStringList CAUSES({"missed_at_any_speed", "too_fast", "early_or_late", "missed_when_it_begins", "another_pad_is_hit"});

	QJsonObject text(const QString& description) {return QJsonObject{{"type", "string"}, {"description", description}};}
	QJsonObject integer(const QString& description) {return QJsonObject{{"type", "integer"}, {"description", description}};}
	QJsonObject boolean(const QString& description) {return QJsonObject{{"type", "boolean"}, {"description", description}};}
	QJsonObject choice(const QStringList& values, const QString& description) {return QJsonObject{{"type", "string"}, {"enum", QJsonArray::fromStringList(values)}, {"description", description}};}
	QJsonObject texts(const QString& description) {return QJsonObject{{"type", "array"}, {"items", QJsonObject{{"type", "string"}}}, {"description", description}};}

	double round1(double value) {return std::round(value*10)/10;}
	double toPercent(double rate) {return round1(100*rate);}
	double getResult(double percent) {return std::floor(10*percent+0.001)/10;}	///< As in the windows: 100 only for all the notes

	QStringList toTexts(const QJsonValue& value)
	{
		QStringList result;
		for (const QJsonValue& item : value.toArray())
		{
			result << item.toString();
		}
		return result;
	}

	QStringList getTechniques()
	{
		QStringList keys;
		for (int i=0; i<SongTechniques::COUNT; ++i)
		{
			keys << SongTechniques::getKey(i);
		}
		return keys;
	}

	QJsonObject techniques(const QString& description) {return QJsonObject{{"type", "array"}, {"items", QJsonObject{{"type", "string"}, {"enum", QJsonArray::fromStringList(getTechniques())}}}, {"description", description}};}

	/// The arguments contains, a_lot_of, without, length and elite_drums. @return Error message
	QString readContains(const QJsonObject& arguments, SongAnalysis::Filter& rFilter)
	{
		const std::initializer_list<std::pair<const char*, int>> KEYS = {{"contains", SongAnalysis::WITH}, {"a_lot_of", SongAnalysis::A_LOT}, {"without", SongAnalysis::WITHOUT}};
		for (const auto& key : KEYS)
		{
			for (const QString& name : toTexts(arguments[key.first]))
			{
				const int technique = SongTechniques::fromKey(name);
				if (technique<0)
				{
					return QString("%1 does not exist. Possible values: %2.").arg(name, getTechniques().join(", "));
				}
				rFilter.contains[size_t(technique)] = key.second;
			}
		}
		const int elite = int(ELITE.indexOf(arguments["elite_drums"].toString()));
		if (arguments.contains("elite_drums") && elite<0)
		{
			return "elite_drums must be "+ELITE.join(", ")+".";
		}
		rFilter.elite = elite==0 ? SongAnalysis::WITH : elite==1 ? SongAnalysis::WITHOUT : SongAnalysis::ANY;
		rFilter.length = int(LENGTHS.indexOf(arguments["length"].toString()));
		return arguments.contains("length") && rFilter.length<0 ? "length must be "+LENGTHS.join(", ")+"." : QString();
	}

	QString getReason(const QJsonObject& arguments)
	{
		const QString reason = arguments["reason"].toString().left(MAX_REASON);
		return reason.isEmpty() ? QString() : "<p>"+reason.toHtmlEscaped().replace('\n', "<br>")+"</p>";
	}

	/// The last play of a song, for get_song_report. Not its number: it changes with each new song
	QString getPlayId(const Songs& songs, const QString& songId)
	{
		const SongHistory::Play* pPlay = songs.findPlay(songId);
		return pPlay ? pPlay->result.getKey() : QString();
	}

	QJsonObject toJson(const SongAnalysis::Song& song, const Songs& songs)
	{
		QJsonObject result{{"id", song.pSong->id}, {"song", song.pSong->title}, {"artist", song.pSong->artist}, {"plays", song.playCount}};
		if (song.isPlayed())
		{
			result["best_percent"] = getResult(song.best.percent);
			result["best_mode"] = song.best.getModeText();
			result["last"] = song.last.toString(Qt::ISODate);
			result["play_id"] = getPlayId(songs, song.pSong->id);
		}
		else if (song.bEstimate)
		{
			result["probable_percent"] = qRound(song.estimate);
		}
		if (song.weakCount>0)
		{
			result["weak_point_times"] = song.weakCount;
		}
		if (song.bLevel)
		{
			result["compared_with_your_level"] = round1(song.level);
		}
		if (song.pSong->drums>=0)
		{
			result["drums_difficulty"] = song.pSong->drums;
		}
		if (song.pSong->eliteNotes>0)
		{
			result["elite_drums"] = true;
		}
		if (song.pSong->tempo>0)
		{
			result["bpm"] = qRound(song.pSong->tempo);
		}
		if (!song.pSong->style.isEmpty())
		{
			result["style"] = song.pSong->style;
		}
		if (song.best.bFullCombo || song.isNearFullCombo())
		{
			result["notes_from_the_full_combo"] = song.best.bFullCombo ? 0 : song.getMissedCount();
		}
		if (!song.weakPoint.isEmpty())
		{
			result["weak_point"] = song.weakPoint;
		}
		QJsonObject contents;
		for (int i=0; i<SongTechniques::COUNT; ++i)
		{
			if (song.pSong->techniques.has(i))
			{
				contents[SongTechniques::getKey(i)] = song.pSong->techniques.get(i);
			}
		}
		if (!contents.isEmpty())
		{
			result["contains"] = contents;
		}
		QJsonArray tags;
		for (int technique : songs.getTags(song.pSong->id))
		{
			tags.append(SongTechniques::getKey(technique));
		}
		if (!tags.isEmpty())
		{
			result["stands_out_for"] = tags;
		}
		if (song.pSong->length>0)
		{
			result["seconds"] = qRound(song.pSong->length);
		}
		return result;
	}

	QJsonArray toJson(const std::vector<SongAnalysis::Group>& groups)
	{
		QJsonArray result;
		for (const SongAnalysis::Group& group : groups)
		{
			result.append(QJsonObject{{"name", group.name}, {"songs", group.songCount}, {"average_best_percent", round1(group.percent)}});
		}
		return result;
	}

	QJsonObject toJson(const SongHistory::Setlist& setlist)
	{
		QJsonArray items;
		for (const SongHistory::Setlist::Item& item : setlist.items)
		{
			QJsonObject object{{"id", item.songId}, {"song", item.title}, {"artist", item.artist}};
			if (item.percent>=0)
			{
				object["percent"] = getResult(item.percent);
			}
			items.append(object);
		}
		QJsonObject result{{"name", setlist.name}, {"minutes", int(std::ceil(setlist.getLength()/60))}, {"followed", setlist.bStarted}, {"in_yarg", !setlist.edition.isEmpty()}, {"songs", items}};
		const int next = setlist.getNext();
		if (setlist.bStarted && next>=0)
		{
			result["next_song"] = setlist.items[size_t(next)].title;
		}
		return result;
	}
}

QStringList ApplicationTools::findSongs(const SongHistory::Data& data, const QStringList& names, QString& rError)
{
	std::set<QString> played;
	for (const SongHistory::Play& play : data.plays)
	{
		played.insert(play.songId);
	}
	QStringList ids;
	for (const QString& name : names)
	{
		QStringList found;
		for (const auto& song : data.songs)
		{
			if (song.first==name)
			{
				found = QStringList(name);
				break;
			}
			if (!song.second.isTraining() && (song.second.title.compare(name, Qt::CaseInsensitive)==0 || song.second.getName().compare(name, Qt::CaseInsensitive)==0))
			{
				found << song.first;
			}
		}
		if (found.size()>1) // The same song can be there several times, with other notes: the one that the user plays
		{
			QStringList playedOnes;
			std::copy_if(found.begin(), found.end(), std::back_inserter(playedOnes), [&played](const QString& id) {return played.count(id)>0;});
			found = playedOnes.size()==1 ? playedOnes : found;
		}
		if (found.size()!=1)
		{
			rError = found.isEmpty() ? QString("The song \"%1\" is not known: see list_songs.").arg(name) : QString("Several songs have the name \"%1\": use the id of list_songs.").arg(name);
			return QStringList();
		}
		ids << found;
	}
	return ids;
}

void ApplicationTools::addSongTools()
{
	const QJsonObject days = integer("Only the last days. All the time by default");
	const QJsonObject kit = text("Only this drum kit of eProDrums, if the user has several ones. The drum kit is only known for the songs played while eProDrums was open");
	const QJsonObject reason = text("Why, for the user. In their language");
	const QJsonObject contains = techniques("Only the songs with all of them. snare_rolls: the special lanes of YARG, the extra hits are free. fast_snare: the fast parts outside these lanes. double_pedal: with an Expert+ mode. hi_hat_openings: probable ones, not known in all the songs. "
		"fast_kick: with one foot, in Expert. hard_to_read: more different rhythms than half of the songs");
	const QJsonObject aLotOf = techniques("More often than in three quarters of the songs which have it");
	const QJsonObject without = techniques("Only the songs without any of them");
	const QJsonObject length = choice(LENGTHS, "Length of the songs");
	const QJsonObject elite = choice(ELITE, "Only the songs with a track for the Elite Drums, or without it");

	add("list_songs", "The songs of YARG. played (by default): the ones that the user has played with the drums; not_played: the other ones of the folders of YARG; all. Best result, difficulty of the drums (0 to 6), tempo, style, and the pattern which is missed the most in each one. "
		"compared_with_your_level: best percentage compared with the other songs of the same difficulty, negative for the songs to work on. Also the averages by style and by tempo. "
		"For a song that was never played: probable_percent in Expert, computed with what the user misses in the other songs, and how many times a pattern that they miss is in it. Same thing as the button Songs under the graph. "
		"contains: how many times each technique is in the song, in beats for tom_grooves, fast_hi_hat_or_ride, disco_beats, triplets and hard_to_read, in bars for not_in_4_4. stands_out_for: the icons of the song. "
		"elite_drums: the song has a track for the Elite Drums, the drums of a real kit, and its scores are written with it. "
		"play_id is the last play, for get_song_report and practice_song. The first call can take one minute.",
		Exercises::createSchema(QJsonObject
		{
			{"which", choice(KINDS, "played by default")},
			{"search", text("Words of the title and the artist")},
			{"style", text("For example Metal")},
			{"drums_difficulty", integer(QString("0 to 6. %1: the songs without any drum note, which are hidden otherwise").arg(SongAnalysis::WITHOUT_DRUMS))},
			{"tempo", choice(TEMPOS, "bpm")},
			{"contains", contains},
			{"a_lot_of", aLotOf},
			{"without", without},
			{"length", length},
			{"elite_drums", elite},
			{"days", days},
			{"kit", kit},
			{"sort", choice({"last", "best", "level", "drums_difficulty", "bpm", "plays"}, "last by default: the last ones first. level and best: the worst ones first. The other ones: the greatest first")},
			{"limit", integer(QString("%1 by default, %2 at most").arg(DEFAULT_SONGS).arg(MAX_SONGS))}
		}), true, [this](const QJsonObject& arguments, const Reply& reply) {useSongs([this, arguments, reply]() {listSongs(arguments, reply);});});

	add("get_progress_report", "What the user did in a period, compared with the same time before, as the tab Progress: songs played in YARG, records beaten, first full combos, new songs, "
		"time spent on the exercises, exercises whose goal is reached for the first time, days played, and the patterns of the songs which are better or worse. "
		"chart: the numbers of its charts, one entry for each day (week, month), month (year) or month or year (all) where something was played: time played, songs, average result and average difficulty of the songs; "
		"read the result with the difficulty, the same result with harder songs is a progress. weak_patterns_during_the_period: missed notes of the patterns missed the most often, not for a week. "
		"technique_speeds: for the hi-hat and the ride, the snare, the fills on the toms and the bass drum, the fastest tempo with enough right notes in the songs and the exercises "
		"(the tempo at which the notes would be sixteenth notes), the faster tempo where too many notes are missed, the same in the time before, and songs a little faster to try; "
		"it reads at least the last 30 days of the period. objectives: what the user wants to reach and where they are, see edit_objectives. "
		"Use it to tell the user their progress, or to choose what to work on. The first call can take one minute: the songs of YARG are read.",
		Exercises::createSchema(QJsonObject
		{
			{"period", choice({"week", "month", "year", "all"}, "week by default: the last seven days, today included. month: the last 30 days. year: the last 12 months. all: everything that was played")},
			{"ago", integer("0 by default: the last period. 1: the same time before, 2... Not used with all")},
			{"kit", kit}
		}), true, [this](const QJsonObject& arguments, const Reply& reply)
		{
			const int ago = arguments["ago"].toInt(0);
			const WeekReport::Period period = WeekReport::findPeriod(arguments["period"].toString("week"));
			if (ago<0 || period==WeekReport::PERIOD_COUNT)
			{
				reply(QJsonObject(), ago<0 ? "ago must be 0 or more." : "period must be week, month, year or all.");
				return;
			}
			const QString kitName = arguments["kit"].toString();
			useSongs([this, period, ago, kitName, reply]()
			{
				const WeekReport report = _pWindow->createWeekReport(period, ago, kitName);
				QJsonObject result = report.toJson();
				result["drum_kits"] = QJsonArray::fromStringList(_pWindow->getWeekKits());
				result["technique_speeds"] = _pWindow->createSpeedReport(report).toJson();
				result["objectives"] = getObjectives();
				reply(result, QString());
			});
		});

	add("edit_objectives", "The objectives of the user, shown in the tab Progress: a result to reach in a song of YARG (a full combo, or a percentage of right notes, "
		"with the hardest difficulty played at the normal speed), or exercises to do (their goal reached, or marked as done). An objective stays reached once it is. "
		"action \"add_song\" with song_id and full_combo or right_notes_percent, \"add_exercises\" with ids (folders or exercises), \"remove\" with objective_id. "
		"It is done at once: ask the user first, they are their objectives. The answer has all the objectives, as objectives in get_progress_report.",
		Exercises::createSchema(QJsonObject
		{
			{"action", choice({"add_song", "add_exercises", "remove"}, "What to do")},
			{"song_id", text("Id in list_songs")},
			{"full_combo", boolean("For add_song")},
			{"right_notes_percent", integer(QString("For add_song, without full_combo: from %1 to %2").arg(int(Objective::MIN_PERCENT)).arg(int(Objective::MAX_PERCENT)))},
			{"ids", QJsonObject{{"type", "array"}, {"items", QJsonObject{{"type", "integer"}}}, {"description", "For add_exercises: ids of list_exercises"}}},
			{"objective_id", integer("For remove: id in objectives")}
		}, {"action"}), false, [this](const QJsonObject& arguments, const Reply& reply)
		{
			const QString action = arguments["action"].toString();
			const auto done = [this, reply](const QString& error) {reply(error.isEmpty() ? QJsonObject{{"objectives", getObjectives()}} : QJsonObject(), error);};
			if (action=="add_song")
			{
				const bool bFullCombo = arguments["full_combo"].toBool();
				if (bFullCombo==arguments.contains("right_notes_percent"))
				{
					reply(QJsonObject(), "Give full_combo or right_notes_percent, not both.");
					return;
				}
				const QString songId = arguments["song_id"].toString();
				const int percent = bFullCombo ? int(Objective::FULL_COMBO) : arguments["right_notes_percent"].toInt(-1);
				useSongs([this, songId, percent, done]()
				{
					const QString& error = _pWindow->addSongObjective(songId, percent);
					done(error.isEmpty() || _pWindow->_pSongs->getHistory().getData().find(songId) ? error : "This song does not exist: the ids are in list_songs.");
				});
			}
			else if (action=="add_exercises")
			{
				std::vector<int> ids;
				for (const QJsonValue& id : arguments["ids"].toArray())
				{
					if (!_pExercises->getList().find(id.toInt(-1)))
					{
						reply(QJsonObject(), "An id does not exist: the ids are in list_exercises.");
						return;
					}
					ids.push_back(id.toInt());
				}
				Objective::Item item;
				const QString& error = _pExercises->createObjective(ids, item);
				done(error.isEmpty() ? _pExercises->addObjective(item) : error);
			}
			else if (action=="remove")
			{
				const QString& error = _pExercises->removeObjective(arguments["objective_id"].toInteger(-1));
				done(error.isEmpty() ? error : "This objective does not exist: the ids are in objectives of get_progress_report.");
			}
			else
			{
				reply(QJsonObject(), "action must be add_song, add_exercises or remove.");
			}
		});

	add("suggest_songs", "Songs to try in the folders of YARG, and why. By default: songs that were never played, not too hard, with a pattern that the user misses. "
		"like: the songs with the closest drum rhythms, played or not (similarity from 0 to 1). Several songs, or a setlist: also with the same style, tempo and difficulty. pattern: only the new songs with this pattern. "
		"Then edit_setlist, if the user likes some of them.",
		Exercises::createSchema(QJsonObject
		{
			{"like", texts("Names or id of list_songs")},
			{"setlist", text("Songs that go well with this setlist")},
			{"pattern", text("family of find_patterns")},
			{"which", choice(KINDS, "Only with like or setlist, all by default")},
			{"style", text("Only without like and setlist, for example Metal")},
			{"contains", techniques("Only without like and setlist, as in list_songs")},
			{"a_lot_of", techniques("Same thing")},
			{"without", techniques("Same thing")},
			{"length", length},
			{"elite_drums", elite},
			{"limit", integer(QString("%1 by default, %2 at most").arg(DEFAULT_SUGGESTIONS).arg(MAX_SUGGESTIONS))}
		}), true, [this](const QJsonObject& arguments, const Reply& reply) {useSongs([this, arguments, reply]() {suggestSongs(arguments, reply);});});

	add("find_patterns", "What the user misses in several songs, and not only in one: the patterns of one beat which are missed more often than the other notes played at the same speed, why, if it is better than before, and the pads which are mixed up. "
		"Also the patterns already practiced (to_work_on, in_progress, to_confirm, acquired: the exercises are done and the songs show it) and what to do today, with the reviews. Same thing as All my songs in the tab Song. "
		"Then use practice_pattern: one or two patterns at the same time are enough.",
		Exercises::createSchema(QJsonObject{{"songs", texts("Only these songs, at least two: names or id of list_songs")}, {"days", days}, {"kit", kit}}), true,
		[this](const QJsonObject& arguments, const Reply& reply) {useSongs([this, arguments, reply]() {findPatterns(arguments, reply);});});

	add("practice_pattern", "Shows the next exercise of a pattern of find_patterns: the pattern alone, in a groove, then the real bars of the songs. The exercises are written the first time, in the folder My Patterns of My Scores (my_scores in list_exercises): the exercise pack does not change. "
		"Then play_exercise when the user is ready. A few minutes each day are better than one long session: find_patterns gives the days of the reviews.",
		Exercises::createSchema(QJsonObject{{"family", text("In find_patterns")}}, {"family"}), false,
		[this](const QJsonObject& arguments, const Reply& reply) {useSongs([this, arguments, reply]() {practicePattern(arguments, reply);});});

	add("edit_setlist", "Setlists of eProDrums, with any song of list_songs, played or not. list: all of them. create: with these songs, or with a proposal. add, remove, move (one song, to a position from 1), rename, delete. "
		"follow: eProDrums shows the next song and ticks each song played in YARG, the user still chooses them in YARG; stop. "
		"send_to_yarg: it becomes a playlist of YARG, which reads it at its next start; the user must accept it, as delete.",
		Exercises::createSchema(QJsonObject
		{
			{"action", choice({"list", "create", "add", "remove", "move", "rename", "delete", "follow", "stop", "send_to_yarg"}, "list by default")},
			{"name", text("Name of the setlist")},
			{"new_name", text("rename")},
			{"songs", texts("create, add, remove, move: names or id of list_songs, in the right order")},
			{"proposal", choice(PROPOSALS, "create: songs chosen by eProDrums. to_work_on: under the usual level of the user, one_pattern: with the pattern of family, session: easy songs, then songs to work on and new ones, then a good one, new_songs: never played, with patterns to work on, technique: songs with the technique below, from the easiest one to the hardest one")},
			{"technique", choice(getTechniques(), "technique: see contains in list_songs")},
			{"family", text("one_pattern: see find_patterns")},
			{"minutes", integer("Length of the proposal, 30 by default")},
			{"position", integer("move: from 1")},
			{"reason", reason}
		}), false, [this](const QJsonObject& arguments, const Reply& reply) {useSongs([this, arguments, reply]() {editSetlist(arguments, reply);});}, true);

	add("make_training_song", "Makes a new song for YARG (song.ini, notes.mid and one sound file for each part of the drum kit) with the patterns that the user misses and short fills with the pads that they mix up, to learn to read them on the highway. "
		"The user must accept it. The folder of these songs must be added once in the settings of YARG: the answer of get_state says it.",
		Exercises::createSchema(QJsonObject
		{
			{"title", text("Title of the song")},
			{"tempo", integer(QString("%1 to %2 bpm, by default a little slower than the songs where the patterns are missed").arg(int(TrainingSong::MIN_TEMPO)).arg(int(TrainingSong::MAX_TEMPO)))},
			{"fills", integer(QString("Number of fills to read, 0 to %1, 8 by default").arg(int(TrainingSong::MAX_FILLS)))},
			{"patterns", boolean("With the patterns of find_patterns, true by default")},
			{"reason", reason}
		}), false, [this](const QJsonObject& arguments, const Reply& reply) {useSongs([this, arguments, reply]() {makeTrainingSong(arguments, reply);});});
}

/// The files of YARG are read in another thread the first time
void ApplicationTools::useSongs(const std::function<void()>& function)
{
	Songs* pSongs = _pWindow->_pSongs;
	pSongs->use();
	if (pSongs->getHistory().isRead())
	{
		function();
		return;
	}
	const std::shared_ptr<QMetaObject::Connection> pConnection = std::make_shared<QMetaObject::Connection>();
	*pConnection = connect(pSongs, &Songs::signalChanged, this, [pSongs, pConnection, function]()
	{
		if (pSongs->getHistory().isRead())
		{
			disconnect(*pConnection);
			function();
		}
	});
}

QJsonArray ApplicationTools::getObjectives()
{
	QJsonArray objectives;
	for (const Objective::State& state : _pWindow->getObjectiveStates())
	{
		objectives.append(state.toJson());
	}
	return objectives;
}

void ApplicationTools::listSongs(const QJsonObject& arguments, const Reply& reply)
{
	const Songs& songs = *_pWindow->_pSongs;
	SongAnalysis::Filter filter;
	filter.kind = int(KINDS.indexOf(arguments["which"].toString(KINDS[0])));
	filter.search = arguments["search"].toString();
	filter.style = arguments["style"].toString();
	filter.drums = arguments["drums_difficulty"].toInt(-1);
	filter.tempo = int(TEMPOS.indexOf(arguments["tempo"].toString()));
	filter.days = arguments["days"].toInt(0);
	filter.kit = arguments["kit"].toString();
	const QString containsError = readContains(arguments, filter);
	if (!containsError.isEmpty())
	{
		reply(QJsonObject(), containsError);
		return;
	}
	const QString sort = arguments["sort"].toString("last");
	std::vector<SongAnalysis::Song> list = SongAnalysis::getSongs(songs.getHistory().getData(), filter);
	const double UNKNOWN = 1000;
	const std::map<QString, std::function<double(const SongAnalysis::Song&)>> keys = {{"last", [](const SongAnalysis::Song& song) {return song.isPlayed() ? -double(song.last.toMSecsSinceEpoch()) : 0;}}, {"best", [UNKNOWN](const SongAnalysis::Song& song) {return song.hasPercent() ? song.getPercent() : UNKNOWN;}},
		{"level", [UNKNOWN](const SongAnalysis::Song& song) {return song.bLevel ? song.level : UNKNOWN;}}, {"drums_difficulty", [](const SongAnalysis::Song& song) {return -double(song.pSong->drums);}},
		{"bpm", [](const SongAnalysis::Song& song) {return -song.pSong->tempo;}}, {"plays", [](const SongAnalysis::Song& song) {return -double(song.playCount);}}};
	const auto key = keys.find(sort);
	if (filter.kind<0)
	{
		reply(QJsonObject(), "which must be "+KINDS.join(", ")+".");
		return;
	}
	if (key==keys.end() || (arguments.contains("tempo") && filter.tempo<0) || filter.days<0)
	{
		reply(QJsonObject(), key==keys.end() ? "This sort does not exist." : filter.days<0 ? "days must be 0 or more." : "tempo must be "+TEMPOS.join(", ")+".");
		return;
	}
	std::stable_sort(list.begin(), list.end(), [&key](const SongAnalysis::Song& a, const SongAnalysis::Song& b) {return key->second(a)<key->second(b);});
	const size_t limit = size_t(std::max(1, std::min(MAX_SONGS, arguments["limit"].toInt(DEFAULT_SONGS))));
	QJsonArray array;
	for (size_t i=0; i<std::min(limit, list.size()); ++i)
	{
		array.append(toJson(list[i], songs));
	}
	reply(QJsonObject{{"count", int(list.size())}, {"songs", array}, {"by_style", toJson(SongAnalysis::getStyles(list))}, {"by_tempo", toJson(SongAnalysis::getTempos(list))},
		{"drum_kits", QJsonArray::fromStringList(songs.getHistory().getKits())}}, QString());
}

void ApplicationTools::suggestSongs(const QJsonObject& arguments, const Reply& reply)
{
	const Songs& songs = *_pWindow->_pSongs;
	const SongHistory::Data& data = songs.getHistory().getData();
	const SongAnalysis::Profile profile(SongAnalysis::select(data, SongAnalysis::Filter()));
	const int count = std::max(1, std::min(MAX_SUGGESTIONS, arguments["limit"].toInt(DEFAULT_SUGGESTIONS)));
	const int kind = int(KINDS.indexOf(arguments["which"].toString("all")));
	const QString setlistName = arguments["setlist"].toString();
	QString error = kind<0 ? "which must be "+KINDS.join(", ")+"." : QString();
	QStringList ids = error.isEmpty() ? findSongs(data, toTexts(arguments["like"]), error) : QStringList();
	if (error.isEmpty() && !setlistName.isEmpty())
	{
		const std::vector<SongHistory::Setlist>& setlists = songs.getHistory().getSetlists();
		const auto it = std::find_if(setlists.begin(), setlists.end(), [&setlistName](const SongHistory::Setlist& setlist) {return setlist.name.compare(setlistName, Qt::CaseInsensitive)==0;});
		if (it==setlists.end())
		{
			error = QString("The setlist \"%1\" does not exist.").arg(setlistName);
		}
		else
		{
			for (const SongHistory::Setlist::Item& item : it->items)
			{
				ids << item.songId;
			}
			error = ids.isEmpty() ? QString("This setlist is empty.") : QString();
		}
	}
	const QString family = arguments["pattern"].toString();
	if (error.isEmpty() && !ids.isEmpty() && !family.isEmpty())
	{
		error = "Give the pattern, or the songs.";
	}
	if (error.isEmpty() && ids.isEmpty() && !profile.isValid())
	{
		error = QString("The user must play %1 songs in YARG before, to know what they miss. like works now.").arg(int(SongAnalysis::Profile::MIN_SONGS));
	}
	if (!error.isEmpty())
	{
		reply(QJsonObject(), error);
		return;
	}
	SongAnalysis::Filter filter;
	filter.style = arguments["style"].toString();
	error = readContains(arguments, filter);
	if (!error.isEmpty())
	{
		reply(QJsonObject(), error);
		return;
	}
	QJsonArray array;
	for (const SongAnalysis::Suggestion& suggestion : ids.isEmpty() ? SongAnalysis::findToProgress(data, profile, filter, count, family) : SongAnalysis::findSimilar(data, profile, ids, count, kind))
	{
		QJsonObject object = toJson(suggestion.song, songs);
		object["reason"] = suggestion.reason;
		if (!ids.isEmpty())
		{
			object["similarity"] = std::round(100*suggestion.similarity)/100;
		}
		array.append(object);
	}
	reply(QJsonObject{{"songs", array}}, QString());
}

void ApplicationTools::findPatterns(const QJsonObject& arguments, const Reply& reply)
{
	const Songs& songs = *_pWindow->_pSongs;
	const SongHistory& history = songs.getHistory();
	SongAnalysis::Filter filter;
	filter.days = arguments["days"].toInt(0);
	filter.kit = arguments["kit"].toString();
	QString error;
	filter.songIds = findSongs(history.getData(), toTexts(arguments["songs"]), error);
	if (error.isEmpty() && (filter.songIds.size()==1 || filter.days<0))
	{
		error = filter.days<0 ? "days must be 0 or more." : "Two songs at least are needed. For one song, use get_song_report.";
	}
	if (!error.isEmpty())
	{
		reply(QJsonObject(), error);
		return;
	}
	const SongAnalysis::Plays& plays = SongAnalysis::select(history.getData(), filter);
	const int SELECTED_COUNT = 2;
	const std::vector<SongAnalysis::WeakPattern>& patterns = filter.songIds.isEmpty() ? SongAnalysis::findPatterns(plays) : SongAnalysis::findPatterns(plays, SELECTED_COUNT);
	QJsonArray patternArray;
	for (size_t i=0; i<std::min(patterns.size(), size_t(MAX_PATTERNS)); ++i)
	{
		const SongAnalysis::WeakPattern& pattern = patterns[i];
		QJsonArray places;
		for (const SongAnalysis::Place& place : pattern.places)
		{
			const SongHistory::Song* pSong = history.getData().find(place.songId);
			if (pSong)
			{
				places.append(QJsonObject{{"song", pSong->title}, {"bar", place.bar+1}, {"play_id", getPlayId(songs, place.songId)}});
			}
		}
		QJsonObject object{{"family", pattern.family}, {"name", pattern.getName()}, {"missed_percent", toPercent(pattern.rate)}, {"other_notes_at_this_speed_missed_percent", toPercent(pattern.usualRate)}, {"times", pattern.count},
			{"songs", pattern.songCount}, {"bpm", qRound(pattern.tempo)}, {"why", CAUSES.value(pattern.cause)}, {"where", places}};
		if (pattern.trend!=SongAnalysis::NO_CHANGE)
		{
			object["trend"] = pattern.trend==SongAnalysis::BETTER ? "better" : "worse";
			object["missed_percent_before"] = toPercent(pattern.previousRate);
		}
		patternArray.append(object);
	}
	QJsonArray confusions;
	for (const SongAnalysis::Confusion& confusion : SongAnalysis::findConfusions(plays))
	{
		confusions.append(QJsonObject{{"expected", SongPattern::getPadName(confusion.expected)}, {"played", SongPattern::getPadName(confusion.played)}, {"times", confusion.count}, {"songs", confusion.songCount}});
	}
	const auto unreadCount = std::count_if(plays.begin(), plays.end(), [](const SongHistory::Play* pPlay) {return !pPlay->bRead;});
	QJsonObject result{{"plays", int(plays.size())}, {"plays_not_used", int(unreadCount)}, {"patterns", patternArray}, {"pads_mixed_up", confusions}};
	if (unreadCount>0)
	{
		result["why_not_used"] = "The song was not found on this computer, or YARG has not saved its replay.";
	}
	if (filter.songIds.isEmpty())
	{
		QJsonArray practices;
		for (const SongHistory::Practice& practice : history.getPractices())
		{
			const PatternTraining::Progress& progress = PatternTraining::getProgress(practice, _pExercises->getStatistics().getAttempts(), plays, filter.kit);
			QJsonObject object{{"family", practice.family}, {"name", SongPattern::fromKey(practice.pattern).getName(practice.note)}, {"state", PatternTraining::getStateKey(progress.state)}, {"exercises_done", progress.doneCount},
				{"exercises", progress.exerciseCount}, {"since", practice.date.toString(Qt::ISODate)}, {"missed_percent_at_the_beginning", toPercent(practice.rate)}};
			if (progress.songs.noteCount>0)
			{
				object["missed_percent_in_the_songs_since"] = toPercent(progress.songs.rate);
			}
			if (progress.review.isValid())
			{
				object["next_review"] = progress.review.toString(Qt::ISODate);
			}
			practices.append(object);
		}
		QJsonArray today;
		for (const Songs::Task& task : songs.getToday())
		{
			today.append(QJsonObject{{"family", task.family}, {"name", task.name}, {"reason", task.reason}});
		}
		result["practiced"] = practices;
		result["today"] = today;
	}
	reply(result, QString());
}

void ApplicationTools::practicePattern(const QJsonObject& arguments, const Reply& reply)
{
	const std::shared_ptr<std::vector<int>> pIds = std::make_shared<std::vector<int>>();
	const QString& error = _pWindow->_pSongs->practice(arguments["family"].toString(), [this, reply, pIds](const QString& drawError)
	{
		if (!drawError.isEmpty())
		{
			reply(QJsonObject(), "The exercises are in My Scores, but the score is not shown. The user sees this message, with a button if they can do something: "+drawError);
			return;
		}
		QJsonObject result = _pExercises->getScoreSummary();
		QJsonArray exercises;
		for (int id : *pIds)
		{
			const ExerciseList::Node* pNode = _pExercises->getList().find(id);
			exercises.append(QJsonObject{{"id", id}, {"name", pNode ? pNode->name : QString()}});
		}
		result["exercises"] = exercises;
		reply(result, QString());
	}, pIds.get());
	if (!error.isEmpty())
	{
		reply(QJsonObject(), error);
	}
}

void ApplicationTools::editSetlist(const QJsonObject& arguments, const Reply& reply)
{
	Songs* pSongs = _pWindow->_pSongs;
	SongHistory& rHistory = pSongs->getHistory();
	const QString action = arguments["action"].toString("list");
	const QString name = arguments["name"].toString();
	const auto replySetlist = [&](const QString& id)
	{
		const SongHistory::Setlist* pSetlist = rHistory.findSetlist(id);
		reply(pSetlist ? toJson(*pSetlist) : QJsonObject(), QString());
	};
	const auto refuse = [&reply](const QString& error) {reply(QJsonObject(), error);};
	if (action=="list")
	{
		QJsonArray setlists;
		for (const SongHistory::Setlist& setlist : rHistory.getSetlists())
		{
			setlists.append(toJson(setlist));
		}
		reply(QJsonObject{{"setlists", setlists}}, QString());
		return;
	}

	QString error;
	const QStringList ids = findSongs(rHistory.getData(), toTexts(arguments["songs"]), error);
	if (!error.isEmpty())
	{
		refuse(error);
		return;
	}
	if (action=="create")
	{
		std::vector<SongAnalysis::Song> songs;
		if (arguments.contains("proposal"))
		{
			const int proposal = int(PROPOSALS.indexOf(arguments["proposal"].toString()));
			const QString family = arguments["family"].toString();
			const int DEFAULT_MINUTES = 30;
			const int MAX_MINUTES = 600;
			if (proposal<0 || (proposal==SongAnalysis::ONE_PATTERN && family.isEmpty()) || !ids.isEmpty())
			{
				refuse(proposal<0 ? "This proposal does not exist." : !ids.isEmpty() ? "Give the songs or a proposal, not both." : "family is missing: see find_patterns.");
				return;
			}
			const int technique = SongTechniques::fromKey(arguments["technique"].toString());
			if (proposal==SongAnalysis::TECHNIQUE && technique<0)
			{
				refuse("technique must be "+getTechniques().join(", ")+".");
				return;
			}
			songs = SongAnalysis::propose(rHistory.getData(), SongAnalysis::Filter(), proposal, std::max(1, std::min(MAX_MINUTES, arguments["minutes"].toInt(DEFAULT_MINUTES))), family, nullptr, technique);
			if (songs.empty())
			{
				refuse("There is no song for this proposal.");
				return;
			}
		}
		const QString id = pSongs->createSetlist(name, songs, arguments["proposal"].toString()==PROPOSALS[SongAnalysis::TECHNIQUE] ? SongTechniques::fromKey(arguments["technique"].toString()) : -1);
		pSongs->addToSetlist(id, ids);
		pSongs->getWidget()->showSetlist(id);
		replySetlist(id);
		return;
	}

	const std::vector<SongHistory::Setlist>& setlists = rHistory.getSetlists();
	const auto it = std::find_if(setlists.begin(), setlists.end(), [&name](const SongHistory::Setlist& setlist) {return setlist.name.compare(name, Qt::CaseInsensitive)==0;});
	if (it==setlists.end())
	{
		refuse(QString("The setlist \"%1\" does not exist.").arg(name));
		return;
	}
	SongHistory::Setlist setlist = *it;
	const QString id = setlist.id;
	if (action=="add")
	{
		pSongs->addToSetlist(id, ids);
	}
	else if (action=="remove")
	{
		setlist.items.erase(std::remove_if(setlist.items.begin(), setlist.items.end(), [&ids](const SongHistory::Setlist::Item& item) {return ids.contains(item.songId);}), setlist.items.end());
		setlist.bStarted = setlist.bStarted && setlist.getNext()>=0;
		rHistory.setSetlist(setlist);
	}
	else if (action=="move")
	{
		const int position = arguments["position"].toInt(0);
		const auto item = std::find_if(setlist.items.begin(), setlist.items.end(), [&ids](const SongHistory::Setlist::Item& other) {return ids.size()==1 && other.songId==ids[0];});
		if (item==setlist.items.end() || position<1 || position>int(setlist.items.size()))
		{
			refuse("move needs one song of the setlist, and a position from 1.");
			return;
		}
		const SongHistory::Setlist::Item moved = *item;
		setlist.items.erase(item);
		setlist.items.insert(setlist.items.begin()+position-1, moved);
		rHistory.setSetlist(setlist);
	}
	else if (action=="rename")
	{
		const QString newName = arguments["new_name"].toString().simplified();
		if (newName.isEmpty() || std::any_of(setlists.begin(), setlists.end(), [&](const SongHistory::Setlist& other) {return other.id!=id && other.name.compare(newName, Qt::CaseInsensitive)==0;}))
		{
			refuse(newName.isEmpty() ? "new_name is missing." : "Another setlist has this name.");
			return;
		}
		pSongs->renameSetlist(id, newName);
	}
	else if (action=="follow")
	{
		pSongs->startSetlist(id);
		pSongs->getWidget()->showSetlist(id);
	}
	else if (action=="stop")
	{
		pSongs->stopSetlist(id);
	}
	else if (action=="delete")
	{
		reply(_pExercises->ask(tr("The assistant wants to delete a setlist"), getReason(arguments)+"<p>"+(setlist.edition.isEmpty() ? tr("Delete the setlist <b>%1</b>") : tr("Delete the setlist <b>%1</b>, and its playlist in YARG")).arg(setlist.name.toHtmlEscaped())+"</p>", true,
			[pSongs, id]() {return pSongs->removeSetlist(id);}), QString());
		return;
	}
	else if (action=="send_to_yarg")
	{
		reply(_pExercises->ask(tr("The assistant wants to send a setlist to YARG"), getReason(arguments)+"<p>"+tr("The setlist <b>%1</b> becomes a playlist of YARG, at its next start. Your favorites and your other playlists do not change.").arg(setlist.name.toHtmlEscaped())+"</p>", true,
			[pSongs, id]() {return pSongs->sendToYarg(id);}), QString());
		return;
	}
	else
	{
		refuse(QString("The action \"%1\" does not exist.").arg(action));
		return;
	}
	replySetlist(id);
}

void ApplicationTools::makeTrainingSong(const QJsonObject& arguments, const Reply& reply)
{
	Songs* pSongs = _pWindow->_pSongs;
	TrainingSong::Options options = pSongs->getTrainingOptions();
	options.title = arguments["title"].toString(options.title);
	options.tempo = arguments["tempo"].toInt(options.tempo);
	options.fillCount = arguments["fills"].toInt(options.fillCount);
	if (!arguments["patterns"].toBool(true))
	{
		options.patterns.clear();
	}
	if (options.tempo<TrainingSong::MIN_TEMPO || options.tempo>TrainingSong::MAX_TEMPO || options.fillCount<0 || options.fillCount>TrainingSong::MAX_FILLS || (options.patterns.empty() && options.fillCount==0))
	{
		reply(QJsonObject(), "The tempo or the number of fills is not possible, or there is nothing to play.");
		return;
	}
	QStringList names;
	for (const SongPattern& pattern : options.patterns)
	{
		names << pattern.getName().toHtmlEscaped();
	}
	const QString content = names.isEmpty() ? QString() : tr("Patterns: %1.").arg(names.join(", "))+" ";
	reply(_pExercises->ask(tr("The assistant wants to make a song for YARG"), getReason(arguments)+"<p>"+tr("New song <b>%1</b> at %2 bpm in the folder %3. %4Fills to read: %5.").arg(options.title.toHtmlEscaped()).arg(options.tempo)
		.arg(QDir::toNativeSeparators(pSongs->getTrainingDirectory()).toHtmlEscaped(), content).arg(options.fillCount)+"</p>", true, [this, pSongs, options]()
	{
		pSongs->makeTrainingSong(options, this, [this](const QString& error, const QString& text, const TrainingSong::Result& result)
		{
			_trainingSong = error.isEmpty() ? QJsonObject{{"folder", result.directory}, {"notes", result.noteCount}, {"seconds", int(std::lround(result.length))}, {"text", text}} : QJsonObject{{"error", error}};
			emit _pWindow->_pSongs->signalSetlist(error.isEmpty() ? text : error); // In the status bar
		});
		return QString();
	}), QString());
}
