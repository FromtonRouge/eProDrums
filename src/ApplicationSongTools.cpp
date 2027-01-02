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
#include "ExercisePlayer.h"
#include "ExercisesWidget.h"
#include "LyricsWindow.h"
#include "MainWindow.h"
#include "MusicKey.h"
#include "Rehearsal.h"
#include "RehearsalSheet.h"
#include "RehearsalView.h"
#include "SongReport.h"
#include "Songs.h"
#include "SongMusic.h"
#include "SoundMixer.h"
#include "SongsWidget.h"

#include <QtCore/QDir>
#include <QtCore/QFileInfo>
#include <QtCore/QJsonArray>
#include <QtConcurrent/QtConcurrentRun>

#include <algorithm>
#include <cmath>
#include <map>
#include <memory>
#include <set>

/**
 * Tools of the assistant for all the songs played in YARG: list, patterns, setlists and exercises for YARG. See ApplicationTools.
 */
namespace
{
	const int MAX_SONGS(300);
	const int DEFAULT_SONGS(50);
	const int MAX_PATTERNS(12);
	const int DEFAULT_SUGGESTIONS(10);
	const int MAX_SUGGESTIONS(50);
	const int MAX_REASON(2000);
	const int MAX_NOTE(200);	///< As in the window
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

	/// "drums", "vocals"...
	QJsonArray getMusicians()
	{
		QJsonArray keys;
		for (int channel : Rehearsal::getChannels()) {keys.append(SoundMixer::getKey(channel));}
		return keys;
	}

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
			if (item.key!=0)
			{
				object["key_semitones"] = item.key;
			}
			if (item.speed!=100)
			{
				object["tempo_percent"] = item.speed;
			}
			if (!item.note.isEmpty())
			{
				object["note"] = item.note;
			}
			items.append(object);
		}
		QJsonObject result{{"name", setlist.name}, {"minutes", int(std::ceil(setlist.getLength()/60))}, {"followed", setlist.bStarted}, {"in_yarg", !setlist.edition.isEmpty()}, {"songs", items},
			{"who_plays", QJsonArray::fromStringList(setlist.band)}, {"clicks_during_the_songs", setlist.bClicks}};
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
		"fast_kick: with one foot, in Expert. hard_to_read: more different rhythms than half of the songs. tom_and_cymbal_rolls and two_pad_rolls: the other special lanes. "
		"fills_with_kick: the bass drum alone between the hands. blast_beats: the snare very fast with a bass drum for each hit. offbeat_kick: on the second or the last sixteenth note. "
		"shuffle: the first and the last note of a triplet");
	const QJsonObject aLotOf = techniques("More often than in three quarters of the songs which have it");
	const QJsonObject without = techniques("Only the songs without any of them");
	const QJsonObject length = choice(LENGTHS, "Length of the songs");
	const QJsonObject elite = choice(ELITE, "Only the songs with a track for the Elite Drums, or without it");

	add("list_songs", "The songs of YARG. played (by default): the ones that the user has played with the drums; not_played: the other ones of the folders of YARG; all. Best result, difficulty of the drums (0 to 6), tempo, style, and the pattern which is missed the most in each one. "
		"compared_with_your_level: best percentage compared with the other songs of the same difficulty, negative for the songs to work on. Also the averages by style and by tempo. "
		"For a song that was never played: probable_percent in Expert, computed with what the user misses in the other songs, and how many times a pattern that they miss is in it. Same thing as the button Songs under the graph. "
		"contains: how many times each technique is in the song, in beats for tom_grooves, fast_hi_hat_or_ride, blast_beats, disco_beats, offbeat_kick, triplets, shuffle and hard_to_read, in bars for not_in_4_4. stands_out_for: the icons of the song. "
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
		Exercises::createSchema(QJsonObject{{"family", text("In find_patterns")},
			{"only_show", QJsonObject{{"type", "boolean"}, {"description", "Only shows the score of this exercise, as the button Show Score: nothing is added to My Scores"}}}}, {"family"}), false,
		[this](const QJsonObject& arguments, const Reply& reply) {useSongs([this, arguments, reply]() {practicePattern(arguments, reply);});});

	add("edit_setlist", "Setlists of eProDrums, with any song of list_songs, played or not. list: all of them. create: with these songs, or with a proposal. add, remove, move (one song, to a position from 1), rename, delete. "
		"follow: eProDrums shows the next song and ticks each song played in YARG, the user still chooses them in YARG; stop. "
		"send_to_yarg: it becomes a playlist of YARG, which reads it at its next start; the user must accept it, as delete. "
		"set_rehearsal: for a band which plays these songs with the tool rehearse: who_plays and clicks for the whole setlist, then key_semitones, tempo_percent, note and song_key for the given songs. "
		"rehearsal_sheet: writes the page to print for the musicians (order, keys, tempos, notes) in a PDF document.",
		Exercises::createSchema(QJsonObject
		{
			{"action", choice({"list", "create", "add", "remove", "move", "rename", "delete", "follow", "stop", "send_to_yarg", "set_rehearsal", "rehearsal_sheet"}, "list by default")},
			{"name", text("Name of the setlist")},
			{"new_name", text("rename")},
			{"songs", texts("create, add, remove, move: names or id of list_songs, in the right order")},
			{"proposal", choice(PROPOSALS, "create: songs chosen by eProDrums. to_work_on: under the usual level of the user, one_pattern: with the pattern of family, session: easy songs, then songs to work on and new ones, then a good one, new_songs: never played, with patterns to work on, technique: songs with the technique below, from the easiest one to the hardest one")},
			{"technique", choice(getTechniques(), "technique: see contains in list_songs")},
			{"family", text("one_pattern: see find_patterns")},
			{"minutes", integer("Length of the proposal, 30 by default")},
			{"position", integer("move: from 1")},
			{"who_plays", QJsonObject{{"type", "array"}, {"items", QJsonObject{{"type", "string"}, {"enum", getMusicians()}}}, {"description", "set_rehearsal: the musicians of the band. Their sound is removed from the music of the songs"}}},
			{"clicks", boolean("set_rehearsal: the metronome during the songs. The bar of clicks before a song is always heard")},
			{"key_semitones", integer("set_rehearsal: the music is higher or lower for the singer, from -12 to 12. 0: original key. The score does not change")},
			{"tempo_percent", integer("set_rehearsal: 100 is the tempo of the song, from 50 to 150")},
			{"note", text("set_rehearsal: shown before the song, for example \"Chorus twice at the end\". Empty: no note")},
			{"song_key", text("set_rehearsal: key of the original song if the user tells it, as C, F#, Bb or Am: the new one is then written beside it. Empty: unknown")},
			{"path", text("rehearsal_sheet: complete path of the .pdf document. An existing file is never replaced")},
			{"reason", reason}
		}), false, [this](const QJsonObject& arguments, const Reply& reply) {useSongs([this, arguments, reply]() {editSetlist(arguments, reply);});}, true);

	add("rehearse", "For a band in a rehearsal room, often with an acoustic drum kit: the songs of a setlist one after the other. Each song is presented on the full screen, then one bar of clicks, then the score scrolls with the music, without the instruments of the musicians and in the key of the singer. "
		"Nothing is checked and there is no result. At the end of a song, the next one is presented. Prepare the setlist with edit_setlist, set_rehearsal. "
		"start: presents the first song, or the one of number. play: starts the song which is presented, from its beginning or from a part, only when the user is ready; with loop, this part again and again. "
		"stop: stops the music, the song is presented again. next, previous, show: another song. end: the rehearsal is finished. state: nothing changes. The answer tells the state, the parts of the song and what is still heard.",
		Exercises::createSchema(QJsonObject
		{
			{"action", choice({"state", "start", "play", "stop", "next", "previous", "show", "end"}, "state by default")},
			{"setlist", text("start: name of the setlist, the one which is displayed by default")},
			{"number", integer("start, show: number of the song in the setlist, from 1")},
			{"part", text("play: name of a part in sections. By default the last one which was chosen, \"beginning\" for the whole song")},
			{"loop", boolean("play: this part again and again until stop. The bars of clicks between two repetitions are the setting exercises.clicks_between")},
			{"full_screen", boolean("start: true by default")},
			{"lyrics", boolean("The window of the lyrics for the singer, on the second screen if there is one. Also without a rehearsal")}
		}), false, [this](const QJsonObject& arguments, const Reply& reply) {rehearse(arguments, reply);});

	addYargExerciseTools();
}

void ApplicationTools::rehearse(const QJsonObject& arguments, const Reply& reply)
{
	Rehearsal& rRehearsal = *_pWindow->_pRehearsal;
	const QString action = arguments["action"].toString("state");
	const auto replyState = [this, &rRehearsal, reply]()
	{
		QJsonObject state = rRehearsal.toJson();
		state["lyrics_window"] = rRehearsal.getLyricsWindow()->isVisible();
		reply(state, QString());
	};
	if (arguments.contains("lyrics"))
	{
		arguments["lyrics"].toBool() ? rRehearsal.getLyricsWindow()->open() : rRehearsal.getLyricsWindow()->hide();
	}
	if (action=="start")
	{
		useSongs([this, arguments, reply, replyState]()
		{
			const std::vector<SongHistory::Setlist>& setlists = _pWindow->_pSongs->getHistory().getSetlists();
			const QString name = arguments["setlist"].toString();
			const QString displayed = _pWindow->_pSongs->getWidget()->getSetlist();
			const auto it = std::find_if(setlists.begin(), setlists.end(), [&](const SongHistory::Setlist& setlist) {return name.isEmpty() ? setlist.id==displayed : setlist.name.compare(name, Qt::CaseInsensitive)==0;});
			const int number = arguments["number"].toInt(1);
			if (it==setlists.end() || number<1 || number>int(it->items.size()))
			{
				reply(QJsonObject(), it==setlists.end() ? QString("This setlist does not exist.") : QString("This setlist has %1 songs.").arg(it->items.size()));
				return;
			}
			if (!_pExercises->hasLilypond())
			{
				reply(QJsonObject(), "LilyPond is not on this computer: the scores can not be drawn.");
				return;
			}
			const QString& error = _pWindow->startRehearsal(it->id, number-1, arguments["full_screen"].toBool(true));
			if (!error.isEmpty())
			{
				reply(QJsonObject(), error);
				return;
			}
			replyState();
		});
		return;
	}
	if (action=="state")
	{
		replyState();
		return;
	}
	if (!rRehearsal.isActive())
	{
		reply(QJsonObject(), "There is no rehearsal: use start.");
		return;
	}
	const int count = int(rRehearsal.getSetlist()->items.size());
	const int index = action=="next" ? rRehearsal.getIndex()+1 : action=="previous" ? rRehearsal.getIndex()-1 : arguments["number"].toInt(0)-1;
	QString error;
	if (action=="end")
	{
		rRehearsal.stop();
	}
	else if (action=="stop")
	{
		_pExercises->stop();
	}
	else if (action=="next" || action=="previous" || action=="show")
	{
		error = index<0 || index>=count ? QString("There is no such song: the setlist has %1 songs.").arg(count) : QString();
		if (error.isEmpty())
		{
			rRehearsal.show(index);
		}
	}
	else if (action=="play")
	{
		const QString part = arguments["part"].toString();
		const std::vector<SongSections::Section>& sections = rRehearsal.getSections();
		const auto it = std::find_if(sections.begin(), sections.end(), [&part](const SongSections::Section& section) {return section.name.compare(part, Qt::CaseInsensitive)==0;});
		const bool bBeginning = part.compare("beginning", Qt::CaseInsensitive)==0;
		if (rRehearsal.getState()!=Rehearsal::READY)
		{
			error = rRehearsal.getState()==Rehearsal::PLAYING ? "The song is already played." : rRehearsal.getState()==Rehearsal::PREPARING ? "LilyPond still draws the score: try again in some seconds." : rRehearsal.getProblem();
		}
		else if (!part.isEmpty() && !bBeginning && it==sections.end())
		{
			error = "This song has no such part: see sections.";
		}
		else
		{
			rRehearsal.setLoop(arguments["loop"].toBool(rRehearsal.isLoop()));
			rRehearsal.play(part.isEmpty() ? rRehearsal.getSection() : bBeginning || it==sections.end() ? int(Rehearsal::BEGINNING) : int(it-sections.begin()));
			error = rRehearsal.getState()==Rehearsal::PLAYING ? QString() : QString("The song can not be played: the metronome has no sound.");
		}
	}
	else
	{
		error = QString("The action \"%1\" does not exist.").arg(action);
	}
	error.isEmpty() ? replyState() : reply(QJsonObject(), error);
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
	if (arguments["only_show"].toBool())
	{
		const QString& error = _pWindow->_pSongs->showScore(arguments["family"].toString(), [this, reply](const QString& drawError)
		{
			reply(drawError.isEmpty() ? _pExercises->getScoreSummary() : QJsonObject(), drawError);
		});
		if (!error.isEmpty())
		{
			reply(QJsonObject(), error);
		}
		return;
	}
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
	else if (action=="set_rehearsal")
	{
		const QStringList band = toTexts(arguments["who_plays"]);
		const int key = arguments["key_semitones"].toInt(0);
		const int speed = arguments["tempo_percent"].toInt(100);
		const QString songKey = arguments["song_key"].toString().trimmed();
		const bool bSongs = arguments.contains("key_semitones") || arguments.contains("tempo_percent") || arguments.contains("note") || arguments.contains("song_key");
		const auto isIn = [&setlist](const QString& songId) {return std::any_of(setlist.items.begin(), setlist.items.end(), [&songId](const SongHistory::Setlist::Item& item) {return item.songId==songId;});};
		error = std::any_of(band.begin(), band.end(), [](const QString& musician) {return !getMusicians().contains(musician);}) ? "who_plays: this musician does not exist."
			: std::abs(key)>SongMusic::MAX_KEY ? QString("key_semitones must be from -%1 to %1.").arg(int(SongMusic::MAX_KEY))
			: speed<SongHistory::MIN_SPEED || speed>SongHistory::MAX_SPEED ? QString("tempo_percent must be from %1 to %2.").arg(int(SongHistory::MIN_SPEED)).arg(int(SongHistory::MAX_SPEED))
			: !songKey.isEmpty() && MusicKey::find(songKey)==MusicKey::UNKNOWN ? QString("song_key must be a key as C, F#, Bb or Am.")
			: bSongs && ids.isEmpty() ? QString("songs is missing: which songs of the setlist have these settings?")
			: !std::all_of(ids.begin(), ids.end(), isIn) ? QString("One of these songs is not in the setlist.") : QString();
		if (!error.isEmpty())
		{
			refuse(error);
			return;
		}
		if (arguments.contains("who_plays"))
		{
			setlist.band = band;
			setlist.band.removeDuplicates();
		}
		setlist.bClicks = arguments["clicks"].toBool(setlist.bClicks);
		for (SongHistory::Setlist::Item& rItem : setlist.items)
		{
			if (ids.contains(rItem.songId))
			{
				rItem.key = arguments["key_semitones"].toInt(rItem.key);
				rItem.speed = arguments["tempo_percent"].toInt(rItem.speed);
				rItem.note = arguments["note"].toString(rItem.note).simplified().left(MAX_NOTE);
				if (arguments.contains("song_key"))
				{
					_pExercises->setSongKey(rItem.songId, songKey.isEmpty() ? int(MusicKey::UNKNOWN) : MusicKey::find(songKey));
				}
			}
		}
		rHistory.setSetlist(setlist);
		pSongs->getWidget()->showSetlist(id);
	}
	else if (action=="rehearsal_sheet")
	{
		const QFileInfo info(arguments["path"].toString());
		if (!info.isAbsolute() || info.suffix().compare("pdf", Qt::CaseInsensitive)!=0 || info.exists() || !info.dir().exists())
		{
			refuse(info.exists() ? "This file already exists." : "path must be the complete path of a new .pdf file, in a folder which exists.");
			return;
		}
		error = RehearsalSheet::writePdf(_pWindow->createRehearsalSheet(setlist), setlist.name, info.absoluteFilePath());
		if (!error.isEmpty())
		{
			refuse(error);
			return;
		}
		reply(QJsonObject{{"path", info.absoluteFilePath()}}, QString());
		return;
	}
	else
	{
		refuse(QString("The action \"%1\" does not exist.").arg(action));
		return;
	}
	replySetlist(id);
}

namespace
{
	const QStringList LINKS({"count", "silence", "groove", "nothing"});
	const QStringList PART_KINDS({"pattern", "song_bars", "fill", "exercise"});

	QJsonObject partToJson(const YargExercise::Part& part, bool bInExercise)
	{
		return QJsonObject{{"key", part.key}, {"kind", PART_KINDS.value(part.kind)}, {"name", part.name}, {"detail", part.detail}, {"bars", int(part.bars.size())}, {"notes", part.getNoteCount()},
			{"repeat", part.repeatCount}, {"in_exercise", bInExercise}};
	}

	QJsonObject soundsToJson(const Songs::ExerciseSounds& sounds)
	{
		const char* const SOURCES[] = {"yarg", "simple", "mine", "plugin"};
		return QJsonObject{{"sounds", SOURCES[sounds.source]}, {"found", sounds.bFound}, {"folder", QDir::toNativeSeparators(sounds.directory)}, {"files", sounds.fileCount},
			{"pads_with_simple_sounds", QJsonArray::fromStringList(sounds.missing)}, {"text", sounds.bFound ? sounds.getText() : sounds.source==Songs::ExerciseSounds::YARG ? sounds.getText() : sounds.error}};
	}

	QJsonObject recipeToJson(const YargExercise::Recipe& recipe)
	{
		QJsonArray parts;
		for (const YargExercise::Part& part : recipe.parts)
		{
			parts.append(partToJson(part, true));
		}
		return QJsonObject{{"title", recipe.title}, {"tempo", recipe.tempo}, {"parts", parts}, {"between_parts", LINKS.value(recipe.link)}, {"between_bars", recipe.linkBars}, {"repeat", recipe.repeatCount},
			{"random_parts", recipe.randomCount}, {"percentage_after_each_part", recipe.bSolos}, {"tempo_step", recipe.tempoStep}, {"listen_first", recipe.bListen}};
	}

	QJsonObject exerciseToJson(const Songs::WrittenExercise& exercise)
	{
		const YargExercise::Info& info = exercise.info;
		QJsonObject result{{"title", info.title}, {"folder", QDir::toNativeSeparators(info.directory)}, {"made", info.date.toString(Qt::ISODate)}, {"seconds", int(std::lround(info.length))}, {"notes", info.noteCount},
			{"sounds", info.sounds}, {"can_be_changed", info.bRecipe}, {"plays_in_yarg", exercise.playCount}};
		if (info.bRecipe)
		{
			result["tempo"] = info.recipe.tempo;
			result["parts"] = int(info.recipe.parts.size());
		}
		if (exercise.playCount>0)
		{
			result["last_percent"] = getResult(exercise.lastPercent);
			result["best_percent"] = getResult(exercise.bestPercent);
			result["last_play"] = exercise.lastResult.date.toString(Qt::ISODate);
		}
		return result;
	}

	/// @return Null if no exercise has this title
	const Songs::WrittenExercise* findExercise(const std::vector<Songs::WrittenExercise>& exercises, const QString& title)
	{
		const auto it = std::find_if(exercises.begin(), exercises.end(), [&title](const Songs::WrittenExercise& exercise) {return exercise.info.title.compare(title.trimmed(), Qt::CaseInsensitive)==0;});
		return it!=exercises.end() ? &*it : nullptr;
	}
}

void ApplicationTools::addYargExerciseTools()
{
	const QJsonObject reason = text("Why, in one or two sentences: the user reads it before they accept");
	add("prepare_yarg_exercise", "What eProDrums proposes for an exercise that the user plays in YARG: drums and metronome only, no music, YARG shows it in its list of songs. Nothing is written. "
		"The parts are written by eProDrums around the patterns that the user misses (kind pattern), are the real bars of their songs where they miss them (song_bars), are short invented fills with the pads "
		"that they mix up (fill), or are exercises of their list (exercise). The parts with in_exercise true are the ones of the exercise by default, the other ones are only proposed. "
		"The answer also says which drum sounds would be used and if they are found, the folder of the exercises and if YARG reads it. Keep the keys of the parts for write_yarg_exercise.",
		Exercises::createSchema(QJsonObject
		{
			{"exercises", QJsonObject{{"type", "array"}, {"items", QJsonObject{{"type", "integer"}}}, {"description", "Ids of exercises or folders of the list (list_exercises): they become the parts of the exercise, "
				"and what the user misses in their songs is only proposed. The full score of a song is left out: this song is already in YARG"}}},
			{"other_fills", boolean("Other invented fills than the last time")}
		}), true, [this](const QJsonObject& arguments, const Reply& reply) {useSongs([this, arguments, reply]() {prepareYargExercise(arguments, reply);});});

	add("write_yarg_exercise", "Writes an exercise for YARG in the folder of the exercises: song.ini, notes.mid with the four lanes and the Elite Drums, the recipe of the exercise, and the sounds of the metronome and of each part of the drum kit. "
		"By default it has the parts of the last prepare_yarg_exercise which have in_exercise true. The user must accept it. Nothing is written if the chosen sounds are not found: the answer says it. "
		"The sounds take some seconds to write, more for a long exercise: get_state has yarg_exercise_being_written meanwhile, then last_yarg_exercise; the user must then scan the songs in YARG.",
		Exercises::createSchema(QJsonObject
		{
			{"title", text("Title of the exercise in YARG")},
			{"tempo", integer(QString("%1 to %2 bpm").arg(int(YargExercise::MIN_TEMPO)).arg(int(YargExercise::MAX_TEMPO)))},
			{"parts", QJsonObject{{"type", "array"}, {"description", "The parts in their order, with the keys of prepare_yarg_exercise or of list_yarg_exercises"},
				{"items", QJsonObject{{"type", "object"}, {"properties", QJsonObject{{"key", text("Key of the part")}, {"repeat", integer(QString("How many times it is played before the next one, 1 to %1").arg(int(YargExercise::MAX_REPEATS)))}}},
					{"required", QJsonArray{"key"}}}}}},
			{"between_parts", choice(LINKS, "Between two parts and before the first one: a count with the sticks, a silence with the metronome, a simple groove to play, or nothing. count by default")},
			{"between_bars", integer("Bars between two parts: 1, 2 or 4")},
			{"repeat", integer(QString("How many times all the parts are played, in the same order: 1 to %1").arg(int(YargExercise::MAX_REPEATS)))},
			{"random_parts", integer(QString("Random parts at the end, 0 to %1: in each one, each part comes back once in another order").arg(int(YargExercise::MAX_RANDOM)))},
			{"percentage_after_each_part", boolean("Each part is a solo for YARG, which shows the percentage of the part. true by default")},
			{"tempo_step", integer(QString("bpm added at each repetition of a part, 0 to %1").arg(int(YargExercise::MAX_TEMPO_STEP)))},
			{"listen_first", boolean("Each part is heard once, with nothing to play, before it is played")},
			{"sounds", choice({"yarg", "simple", "plugin"}, "Drum sounds: the ones of YARG, the simple sounds of eProDrums, or the drum kit of the plugin chosen in the Mixer tab, see get_mixer. By default the ones of the settings, which can also be the own sounds of the user")},
			{"replace", text("Title of an exercise of list_yarg_exercises: it is written again with these values, and the previous one goes to the recycle bin. Its parts are kept if parts is not given")},
			{"one_for_each", boolean("One exercise for YARG for each part, with the name of the part and its own tempo, instead of one exercise with all the parts")},
			{"reason", reason}
		}), false, [this](const QJsonObject& arguments, const Reply& reply) {useSongs([this, arguments, reply]() {writeYargExercise(arguments, reply, false);});});

	add("list_yarg_exercises", "The exercises that eProDrums wrote for YARG, the last one first, with what the user did with them in YARG: number of plays, last and best percentage. The real songs of the user are never in this list. "
		"With title: the recipe of this exercise (its parts and how they are played), the result of each part in the last play (read in its replay), and its score as a LilyPond text with score.",
		Exercises::createSchema(QJsonObject
		{
			{"title", text("Title of one exercise, for its details")},
			{"score", boolean("With title: the LilyPond text of the whole exercise")}
		}), true, [this](const QJsonObject& arguments, const Reply& reply) {useSongs([this, arguments, reply]() {listYargExercises(arguments, reply);});});

	add("remove_yarg_exercises", "Removes exercises written by eProDrums from the folder of the exercises for YARG: they go to the recycle bin. A real song is never removed. "
		"The scores of these exercises stay in YARG. The user must accept it, then scan the songs in YARG.",
		Exercises::createSchema(QJsonObject
		{
			{"titles", texts("Titles of the exercises, see list_yarg_exercises")},
			{"all", boolean("All the exercises")},
			{"reason", reason}
		}), false, [this](const QJsonObject& arguments, const Reply& reply) {useSongs([this, arguments, reply]() {removeYargExercises(arguments, reply);});}); // Not destructive: the recycle bin gives them back
}

void ApplicationTools::prepareYargExercise(const QJsonObject& arguments, const Reply& reply)
{
	Songs* pSongs = _pWindow->_pSongs;
	std::vector<int> ids;
	for (const QJsonValue& id : arguments["exercises"].toArray())
	{
		ids.push_back(id.toInt(-1));
	}
	const bool bOtherFills = arguments["other_fills"].toBool(false);
	pSongs->prepareExercise(this, [this, pSongs, ids, bOtherFills, reply](const Songs::ExerciseProposal& proposal)
	{
		struct State
		{
			Songs::ExerciseProposal	proposal;
			QStringList				problems;
			int						pendingCount = 0;
		};
		const std::shared_ptr<State> pState = std::make_shared<State>();
		pState->proposal = proposal;
		pState->problems = proposal.problems;
		if (!bOtherFills && !_yargFills.empty())
		{
			// The same fills as the last time: their keys do not change between two calls
			const auto isFill = [](const YargExercise::Part& part) {return part.kind==YargExercise::Part::FILL;};
			for (std::vector<YargExercise::Part>* pParts : {&pState->proposal.recipe.parts, &pState->proposal.others})
			{
				pParts->erase(std::remove_if(pParts->begin(), pParts->end(), isFill), pParts->end());
			}
			for (const auto& fill : _yargFills)
			{
				(fill.second ? pState->proposal.recipe.parts : pState->proposal.others).push_back(fill.first);
			}
		}
		const auto finish = [this, pSongs, pState, reply]()
		{
			_yargProposal = pState->proposal;
			_yargFills.clear();
			QJsonArray parts;
			for (const YargExercise::Part& part : _yargProposal.recipe.parts)
			{
				parts.append(partToJson(part, true));
				if (part.kind==YargExercise::Part::FILL)
				{
					_yargFills.push_back({part, true});
				}
			}
			for (const YargExercise::Part& part : _yargProposal.others)
			{
				parts.append(partToJson(part, false));
				if (part.kind==YargExercise::Part::FILL)
				{
					_yargFills.push_back({part, false});
				}
			}
			QJsonObject result{{"title", _yargProposal.recipe.title}, {"tempo", _yargProposal.recipe.tempo}, {"parts", parts}, {"problems", QJsonArray::fromStringList(pState->problems)},
				{"folder", QDir::toNativeSeparators(pSongs->getExerciseDirectory())}, {"folder_read_by_yarg", pSongs->isKnownByYarg(pSongs->getExerciseDirectory())}};
			if (_yargProposal.minTempo>0)
			{
				result["tempos_of_the_songs"] = QJsonObject{{"min", _yargProposal.minTempo}, {"max", _yargProposal.maxTempo}};
			}
			const YargExercise::Layout& layout = YargExercise::createLayout(_yargProposal.recipe);
			result["summary"] = _yargProposal.recipe.parts.empty() ? QString("Nothing to play yet.") : YargExercise::getSummary(_yargProposal.recipe, layout);
			pSongs->loadSounds(this, [reply, result](const Songs::ExerciseSounds& sounds) mutable
			{
				result["sounds"] = soundsToJson(sounds);
				reply(result, QString());
			});
		};
		Exercises& rExercises = pSongs->getExercises();
		int fullScores = 0;
		std::vector<Exercises::ListedExercise> listed = rExercises.getListedExercises(ids, &fullScores);
		if (fullScores>0)
		{
			pState->problems << QString("%1 full score(s) of songs left out: these songs are already in YARG.").arg(fullScores);
		}
		if (listed.size()>size_t(YargExercise::MAX_PARTS))
		{
			// The score of the other ones is not even drawn
			pState->problems << QString("%1 exercise(s) left out: an exercise for YARG has %2 parts at most. Give fewer exercises, or write several exercises for YARG.").arg(listed.size()-size_t(YargExercise::MAX_PARTS)).arg(int(YargExercise::MAX_PARTS));
			listed.resize(size_t(YargExercise::MAX_PARTS));
		}
		if (!ids.empty() && listed.empty() && fullScores==0)
		{
			reply(QJsonObject(), "These exercises are not in the list: see list_exercises.");
			return;
		}
		if (listed.empty())
		{
			finish();
			return;
		}

		// As in the window: the exercises of the list are the parts, what is missed in the songs is only proposed
		Songs::ExerciseProposal& rProposal = pState->proposal;
		rProposal.others.insert(rProposal.others.begin(), rProposal.recipe.parts.begin(), rProposal.recipe.parts.end());
		rProposal.recipe.parts.clear();
		pState->pendingCount = int(listed.size());
		for (const Exercises::ListedExercise& exercise : listed)
		{
			rExercises.requestScore(exercise.id, this, [pState, exercise, finish](const Score& score, const QString& error)
			{
				YargExercise::Part part;
				if (!error.isEmpty())
				{
					pState->problems << error;
				}
				else if (!YargExercise::createScorePart(score, exercise.name, part))
				{
					pState->problems << QString("\"%1\" has no note that YARG can show.").arg(exercise.name);
				}
				else
				{
					const int MIN_BARS = 4;
					part.repeatCount = std::max(1, MIN_BARS/int(std::max<size_t>(1, part.bars.size())));
					part.tempo = exercise.tempo>0 ? exercise.tempo : score.getTempo();
					part.detail = QString("From the list of exercises%1.%2").arg(exercise.path.isEmpty() ? QString() : ": "+exercise.path,
						part.tempo<=0 ? QString() : exercise.tempo>0 ? QString(" Best tempo of the user: %1 bpm.").arg(qRound(part.tempo)) : QString(" Written at %1 bpm.").arg(qRound(part.tempo)));
					pState->proposal.recipe.parts.push_back(part);
					double tempo = 0;
					for (const YargExercise::Part& other : pState->proposal.recipe.parts)
					{
						tempo = other.tempo>0 && (tempo<=0 || other.tempo<tempo) ? other.tempo : tempo;
					}
					if (tempo>0)
					{
						pState->proposal.recipe.tempo = std::max(int(YargExercise::MIN_TEMPO), std::min(int(YargExercise::MAX_TEMPO), qRound(tempo))); // The slowest one
					}
				}
				if (--pState->pendingCount==0)
				{
					finish();
				}
			});
		}
	});
}

void ApplicationTools::writeYargExercise(const QJsonObject& arguments, const Reply& reply, bool bPrepared)
{
	Songs* pSongs = _pWindow->_pSongs;
	const auto refuse = [&reply](const QString& error) {reply(QJsonObject(), error);};
	const bool bReplace = arguments.contains("replace");
	if (_bYargWriting)
	{
		refuse("An exercise for YARG is being written: wait until get_state has last_yarg_exercise.");
		return;
	}
	if (!bPrepared && !bReplace && _yargProposal.recipe.parts.empty() && _yargProposal.others.empty())
	{
		// Without a call to prepare_yarg_exercise: what eProDrums proposes by default
		prepareYargExercise(QJsonObject(), [this, arguments, reply](const QJsonObject&, const QString& error)
		{
			if (error.isEmpty())
			{
				writeYargExercise(arguments, reply, true);
			}
			else
			{
				reply(QJsonObject(), error);
			}
		});
		return;
	}
	YargExercise::Recipe recipe = _yargProposal.recipe;
	QString replaced;
	std::vector<YargExercise::Part> known = _yargProposal.recipe.parts;
	known.insert(known.end(), _yargProposal.others.begin(), _yargProposal.others.end());
	if (bReplace)
	{
		const std::vector<Songs::WrittenExercise>& exercises = pSongs->getWrittenExercises();
		const Songs::WrittenExercise* pExercise = findExercise(exercises, arguments["replace"].toString());
		if (!pExercise || !pExercise->info.bRecipe)
		{
			refuse(pExercise ? "This exercise was made by an older version of eProDrums: it can't be changed." : "No exercise has this title: see list_yarg_exercises.");
			return;
		}
		recipe = pExercise->info.recipe;
		recipe.title = pExercise->info.title;
		replaced = pExercise->info.directory;
		known.insert(known.begin(), recipe.parts.begin(), recipe.parts.end());
	}
	else if (!arguments.contains("title"))
	{
		recipe.title = pSongs->getNewExerciseTitle();
	}
	if (arguments.contains("parts"))
	{
		recipe.parts.clear();
		for (const QJsonValue& value : arguments["parts"].toArray())
		{
			const QString key = value.toObject()["key"].toString();
			const auto it = std::find_if(known.begin(), known.end(), [&key](const YargExercise::Part& part) {return part.key==key;});
			if (it==known.end())
			{
				refuse(QString("No part has the key \"%1\": see prepare_yarg_exercise.").arg(key));
				return;
			}
			YargExercise::Part part = *it;
			part.repeatCount = value.toObject()["repeat"].toInt(part.repeatCount);
			if (part.repeatCount<1 || part.repeatCount>YargExercise::MAX_REPEATS)
			{
				refuse(QString("repeat of a part: 1 to %1.").arg(int(YargExercise::MAX_REPEATS)));
				return;
			}
			recipe.parts.push_back(part);
		}
	}
	recipe.title = arguments["title"].toString(recipe.title).trimmed();
	recipe.tempo = arguments["tempo"].toInt(recipe.tempo);
	recipe.link = arguments.contains("between_parts") ? int(LINKS.indexOf(arguments["between_parts"].toString())) : recipe.link;
	recipe.linkBars = arguments["between_bars"].toInt(recipe.linkBars);
	recipe.repeatCount = arguments["repeat"].toInt(recipe.repeatCount);
	recipe.randomCount = arguments["random_parts"].toInt(recipe.randomCount);
	recipe.bSolos = arguments["percentage_after_each_part"].toBool(recipe.bSolos);
	recipe.tempoStep = arguments["tempo_step"].toInt(recipe.tempoStep);
	recipe.bListen = arguments["listen_first"].toBool(recipe.bListen);
	const bool bSeparate = arguments["one_for_each"].toBool(false);
	const QString soundsName = arguments["sounds"].toString();
	if (recipe.parts.empty() || recipe.parts.size()>size_t(YargExercise::MAX_PARTS))
	{
		refuse(recipe.parts.empty() ? "There is nothing to play: no pattern is missed yet. Give parts, or exercises of the list to prepare_yarg_exercise." : QString("%1 parts at most.").arg(int(YargExercise::MAX_PARTS)));
		return;
	}
	if (recipe.title.isEmpty() || recipe.tempo<YargExercise::MIN_TEMPO || recipe.tempo>YargExercise::MAX_TEMPO || recipe.link<0 || (recipe.linkBars!=1 && recipe.linkBars!=2 && recipe.linkBars!=4)
		|| recipe.repeatCount<1 || recipe.repeatCount>YargExercise::MAX_REPEATS || recipe.randomCount<0 || recipe.randomCount>YargExercise::MAX_RANDOM || recipe.tempoStep<0 || recipe.tempoStep>YargExercise::MAX_TEMPO_STEP
		|| (!soundsName.isEmpty() && soundsName!="yarg" && soundsName!="simple" && soundsName!="plugin") || (bSeparate && bReplace))
	{
		refuse("A value is not possible: see the limits of the title, tempo, between_parts, between_bars, repeat, random_parts, tempo_step and sounds. one_for_each can't be used with replace.");
		return;
	}

	// One exercise, or one for each part with its own tempo
	std::vector<YargExercise::Recipe> recipes;
	if (bSeparate)
	{
		for (const YargExercise::Part& part : recipe.parts)
		{
			YargExercise::Recipe one = recipe;
			one.parts = {part};
			one.title = part.name;
			one.tempo = arguments.contains("tempo") || part.tempo<=0 ? recipe.tempo : std::max(int(YargExercise::MIN_TEMPO), std::min(int(YargExercise::MAX_TEMPO), qRound(part.tempo)));
			recipes.push_back(one);
		}
	}
	else
	{
		recipes.push_back(recipe);
	}
	double length = 0;
	for (const YargExercise::Recipe& one : recipes)
	{
		const double oneLength = YargExercise::createLayout(one).length;
		if (oneLength>YargExercise::MAX_MINUTES*60)
		{
			refuse(QString("The exercise \"%1\" would last %2: %3 minutes at most. Remove parts or repetitions.").arg(one.title, YargExercise::getLengthText(oneLength)).arg(int(YargExercise::MAX_MINUTES)));
			return;
		}
		length += oneLength;
	}

	// The sounds are read before the user is asked: nothing is written with other sounds than the chosen ones
	const QString sounds = soundsName.isEmpty() ? pSongs->getExerciseSounds() : soundsName=="simple" ? QString(Songs::SIMPLE_SOUNDS) : soundsName=="plugin" ? QString(Songs::PLUGIN_SOUNDS) : QString();
	const Songs::SoundsSource source = pSongs->getSoundsSource(sounds, soundsName.isEmpty() && pSongs->isFilledWithYarg());
	QtConcurrent::run([source]() {return Songs::readSounds(source);}).then(this, [=](const Songs::ExerciseSounds& loaded)
	{
		if (!loaded.bFound)
		{
			reply(QJsonObject(), loaded.source==Songs::ExerciseSounds::YARG
				? "The sounds of YARG are not found on this computer: nothing is written. Use sounds \"simple\", or tell the user to show where YARG is in the window Exercise for YARG."
				: QString("%1 Nothing is written. Use sounds \"simple\" or \"yarg\".").arg(loaded.error));
			return;
		}
		QStringList names;
		for (const YargExercise::Part& part : recipe.parts)
		{
			names << part.name.toHtmlEscaped()+(part.repeatCount>1 ? QString(" %1 %2").arg(QChar(0xD7)).arg(part.repeatCount) : QString());
		}
		const QString directory = QDir::toNativeSeparators(pSongs->getExerciseDirectory()).toHtmlEscaped();
		const QString what = bSeparate ? tr("%1 exercises for YARG in the folder %2, one for each part, about %3 in all.").arg(recipes.size()).arg(directory, YargExercise::getLengthText(length))
			: !replaced.isEmpty() ? tr("The exercise <b>%1</b> is written again at %2 bpm, about %3. The previous one goes to the recycle bin.").arg(recipe.title.toHtmlEscaped()).arg(recipe.tempo).arg(YargExercise::getLengthText(length))
			: tr("New exercise <b>%1</b> at %2 bpm in the folder %3, about %4.").arg(recipe.title.toHtmlEscaped()).arg(recipe.tempo).arg(directory, YargExercise::getLengthText(length));
		reply(_pExercises->ask(tr("The assistant wants to write an exercise for YARG"), getReason(arguments)+"<p>"+what+"</p><p>"+tr("Parts: %1.").arg(names.join(", "))+" "
			+tr("Sounds: %1.").arg(loaded.getName().toHtmlEscaped())+"</p>", true, [this, pSongs, recipes, replaced, soundsName, sounds]()
		{
			if (!soundsName.isEmpty())
			{
				pSongs->setExerciseSounds(sounds);
				pSongs->setFilledWithYarg(false);
			}
			struct Writer
			{
				std::vector<YargExercise::Recipe>	recipes;	///< The next one is the last one
				QJsonArray							written;
				std::function<void()>				next;
			};
			const std::shared_ptr<Writer> pWriter = std::make_shared<Writer>();
			pWriter->recipes.assign(recipes.rbegin(), recipes.rend());
			pWriter->next = [this, pSongs, pWriter, replaced]()
			{
				const YargExercise::Recipe one = pWriter->recipes.back();
				pWriter->recipes.pop_back();
				pSongs->writeExercise(one, replaced, this, [this, pWriter](const QString& error, const QString& text, const YargExercise::Result& result)
				{
					if (error.isEmpty())
					{
						pWriter->written.append(QJsonObject{{"title", result.title}, {"folder", QDir::toNativeSeparators(result.directory)}, {"notes", result.noteCount}, {"seconds", int(std::lround(result.length))}});
					}
					if (!error.isEmpty() || pWriter->recipes.empty())
					{
						_bYargWriting = false;
						_yargExercise = QJsonObject{{"exercises", pWriter->written}};
						_yargExercise[error.isEmpty() ? "text" : "error"] = error.isEmpty() ? text : error;
						emit _pWindow->_pSongs->signalSetlist(error.isEmpty() ? text : error); // In the status bar
						pWriter->next = nullptr; // It holds itself
						return;
					}
					pWriter->next();
				});
			};
			if (_bYargWriting)
			{
				return tr("Another exercise for YARG is being written.");
			}
			_bYargWriting = true;
			pWriter->next();
			return QString();
		}), QString());
	});
}

void ApplicationTools::listYargExercises(const QJsonObject& arguments, const Reply& reply)
{
	Songs* pSongs = _pWindow->_pSongs;
	const std::vector<Songs::WrittenExercise>& exercises = pSongs->getWrittenExercises();
	const QString directory = pSongs->getExerciseDirectory();
	if (!arguments.contains("title"))
	{
		QJsonArray list;
		for (const Songs::WrittenExercise& exercise : exercises)
		{
			list.append(exerciseToJson(exercise));
		}
		reply(QJsonObject{{"exercises", list}, {"folder", QDir::toNativeSeparators(directory)}, {"folder_read_by_yarg", pSongs->isKnownByYarg(directory)}}, QString());
		return;
	}
	const Songs::WrittenExercise* pExercise = findExercise(exercises, arguments["title"].toString());
	if (!pExercise)
	{
		reply(QJsonObject(), "No exercise has this title: call list_yarg_exercises without a title.");
		return;
	}
	QJsonObject result = exerciseToJson(*pExercise);
	const YargExercise::Info info = pExercise->info;
	if (info.bRecipe)
	{
		result["recipe"] = recipeToJson(info.recipe);
		if (arguments["score"].toBool(false))
		{
			QString error;
			const QString& score = YargExercise::createScore(info.recipe, &error);
			result[score.isEmpty() ? "score_error" : "score"] = score.isEmpty() ? error : score;
		}
	}
	pSongs->readExerciseResults(*pExercise, this, [reply, result, info](const std::vector<YargExercise::PartResult>& results) mutable
	{
		if (results.size()==info.recipe.parts.size() && !results.empty())
		{
			QJsonArray parts;
			for (size_t i=0; i<results.size(); ++i)
			{
				parts.append(QJsonObject{{"key", info.recipe.parts[i].key}, {"name", info.recipe.parts[i].name}, {"notes", results[i].noteCount}, {"missed", results[i].missedCount},
					{"percent", results[i].getPercent()}, {"mastered", results[i].isGood()}});
			}
			result["last_play_part_by_part"] = parts;
		}
		reply(result, QString());
	});
}

void ApplicationTools::removeYargExercises(const QJsonObject& arguments, const Reply& reply)
{
	Songs* pSongs = _pWindow->_pSongs;
	const std::vector<Songs::WrittenExercise>& exercises = pSongs->getWrittenExercises();
	QStringList directories;
	QStringList titles;
	if (arguments["all"].toBool(false))
	{
		for (const Songs::WrittenExercise& exercise : exercises)
		{
			directories << exercise.info.directory;
			titles << exercise.info.title;
		}
	}
	for (const QString& title : toTexts(arguments["titles"]))
	{
		const Songs::WrittenExercise* pExercise = findExercise(exercises, title);
		if (!pExercise)
		{
			reply(QJsonObject(), QString("No exercise has the title \"%1\": see list_yarg_exercises.").arg(title));
			return;
		}
		if (!directories.contains(pExercise->info.directory))
		{
			directories << pExercise->info.directory;
			titles << pExercise->info.title;
		}
	}
	if (directories.isEmpty())
	{
		reply(QJsonObject(), "Nothing to remove: give titles, or all.");
		return;
	}
	reply(_pExercises->ask(tr("The assistant wants to remove exercises from YARG"), getReason(arguments)+"<p>"+(titles.size()==1 ? tr("The exercise <b>%1</b> goes to the recycle bin.").arg(titles[0].toHtmlEscaped())
		: tr("%1 exercises go to the recycle bin: %2.").arg(titles.size()).arg(titles.join(", ").toHtmlEscaped()))+" "+tr("Your scores of these exercises stay in YARG.")+"</p>", true, [pSongs, directories]()
	{
		return pSongs->removeExercises(directories);
	}), QString());
}
