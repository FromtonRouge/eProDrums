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
#include "MixerWidget.h"
#include "PortMidiLibrary.h"
#include "SoundMixer.h"
#include "SoundProgram.h"

#include <QtCore/QJsonArray>
#include <QtCore/QTimer>

#include <algorithm>
#include <cmath>

/**
 * Tools of the assistant for the mixer, the plugin and the sound card. See ApplicationTools.
 */
namespace
{
	const QStringList NOTE_MODES = {"kit", "general_midi", "own"};	// KitNotes::Mode
	const QStringList SITUATIONS = {"in_yarg", "in_exercises", "elsewhere"}; // SoundProgram::Situation
	const QStringList ACTIONS = {"play_note", "test_output", "open_plugin_window", "search_plugins", "search_sound_cards", "reset_loudest"};

	QJsonObject text(const QString& description) {return QJsonObject{{"type", "string"}, {"description", description}};}
	QJsonObject integer(const QString& description) {return QJsonObject{{"type", "integer"}, {"description", description}};}
	QJsonObject boolean(const QString& description) {return QJsonObject{{"type", "boolean"}, {"description", description}};}
	QJsonObject choice(const QStringList& values, const QString& description) {return QJsonObject{{"type", "string"}, {"enum", QJsonArray::fromStringList(values)}, {"description", description}};}
	QJsonObject list(const QJsonObject& properties, const QStringList& required, const QString& description)
	{
		return QJsonObject{{"type", "array"}, {"description", description},
			{"items", QJsonObject{{"type", "object"}, {"properties", properties}, {"required", QJsonArray::fromStringList(required)}, {"additionalProperties", false}}}};
	}

	double toDecibels(float peak) {return std::round(200*std::log10(double(peak)))/10;}

	QStringList getSounds()
	{
		QStringList sounds;
		for (int i=0; i<SoundMixer::CHANNEL_COUNT; ++i)
		{
			sounds << SoundMixer::getKey(i);
		}
		return sounds;
	}
}

QJsonObject ApplicationTools::getMixer() const
{
	SoundMixer& mixer = *_pWindow->_pSoundMixer;
	SoundProgram& program = *_pWindow->_pSoundProgram;
	program.takePeaks();
	QJsonArray sounds;
	for (int i=0; i<SoundMixer::CHANNEL_COUNT; ++i)
	{
		const SoundMixer::Line line = mixer.getLine(i);
		QJsonObject sound{{"sound", SoundMixer::getKey(i)}, {"volume_db", line.volume}, {"muted", line.bMuted}, {"solo", mixer.isSolo(i)},
			{"output", line.pair==SoundMixer::SAME ? QJsonValue("same") : QJsonValue(line.pair+1)}};
		mixer.takePeak(i);
		if (mixer.getLoudest(i)>0)
		{
			sound["loudest_db"] = toDecibels(mixer.getLoudest(i));
		}
		sounds.append(sound);
	}
	QJsonArray loudest;
	for (int i=0; i<std::max(1, program.getPairCount()); ++i)
	{
		const float peak = program.getLoudest(i);
		QJsonObject level{{"output", i+1}, {"clipped", peak>1}};
		if (peak>0)
		{
			level["loudest_db"] = toDecibels(peak);
		}
		loudest.append(level);
	}
	QJsonObject result{{"sounds", sounds}, {"levels", loudest}, {"plugins_possible", SoundProgram::isSupported()}};
	if (!SoundProgram::isSupported())
	{
		return result;
	}

	const SoundProgram::State& state = program.getState();
	const SoundProgram::Card& card = program.getCard();
	QJsonArray plugins;
	for (const SoundProgram::Plugin& plugin : program.getPlugins())
	{
		plugins.append(plugin.name);
	}
	QJsonObject heard;
	for (int i=0; i<SoundProgram::SITUATION_COUNT; ++i)
	{
		heard[SITUATIONS[i]] = program.isHeard(SoundProgram::Situation(i));
	}
	QJsonObject plugin{{"name", program.getPlugin().name}, {"ready", state.bPluginReady}, {"notes", NOTE_MODES[program.getNoteMode()]}, {"heard", heard}, {"installed", plugins}, {"searching", program.isSearching()}};
	if (program.getNoteMode()==KitNotes::CUSTOM)
	{
		QJsonArray notes;
		for (auto it=program.getCustomNotes().begin(); it!=program.getCustomNotes().end(); ++it)
		{
			notes.append(QJsonObject{{"note", it.key()}, {"sent", it.value()}});
		}
		plugin["own_notes"] = notes;
	}
	result["plugin"] = plugin;

	QJsonArray outputs;
	for (int i=0; i<program.getPairCount(); ++i)
	{
		outputs.append(QJsonObject{{"output", i+1}, {"channels", QString("%1-%2").arg(2*i+1).arg(2*i+2)}, {"name", program.getOutputName(i)}});
	}
	QJsonObject sound{{"driver", card.bAsio ? "asio" : "windows"}, {"name", card.device}, {"open", state.bRunning}, {"outputs", outputs},
		{"windows_cards", QJsonArray::fromStringList(program.getDevices(false))}, {"asio_cards", QJsonArray::fromStringList(program.getDevices(true))}};
	if (state.bRunning)
	{
		sound["rate"] = state.rate;
		sound["delay_ms"] = state.latency;
	}
	result["sound_card"] = sound;
	if (!state.error.isEmpty())
	{
		result["problem"] = state.error;
	}
	return result;
}

/// @return Empty if everything is right: nothing is changed otherwise
QString ApplicationTools::setMixer(const QJsonObject& arguments)
{
	SoundMixer& mixer = *_pWindow->_pSoundMixer;
	SoundProgram& program = *_pWindow->_pSoundProgram;
	if (!SoundProgram::isSupported() && (arguments.size()>1 || !arguments.contains("sounds")))
	{
		return "The plugins and the choice of the sound card are only on Windows.";
	}

	std::vector<std::pair<int, SoundMixer::Line>> lines;
	std::vector<std::pair<int, bool>> solos;
	for (const QJsonValue& value : arguments["sounds"].toArray())
	{
		const QJsonObject object = value.toObject();
		const int channel = int(getSounds().indexOf(object["sound"].toString()));
		if (channel<0)
		{
			return QString("\"%1\" is not a sound of the mixer: %2.").arg(object["sound"].toString(), getSounds().join(", "));
		}
		SoundMixer::Line line = mixer.getLine(channel);
		line.volume = object["volume_db"].toInt(line.volume);
		line.bMuted = object["muted"].toBool(line.bMuted);
		if (line.volume<SoundMixer::MIN_VOLUME || line.volume>mixer.getMaximum(channel))
		{
			return QString("The volume of %1 is between %2 and %3 dB.").arg(SoundMixer::getKey(channel)).arg(int(SoundMixer::MIN_VOLUME)).arg(mixer.getMaximum(channel));
		}
		if (object.contains("output"))
		{
			const int output = object["output"].toInt(-1);
			if (output<0 || output>program.getPairCount() || (output==0 && SoundMixer::isMain(channel)))
			{
				return QString("The outputs of the sound card are 1 to %1 (1: channels 1-2, 2: channels 3-4...). 0, the same as the group, is not for kit, click and music.").arg(program.getPairCount());
			}
			line.pair = output-1;
		}
		lines.emplace_back(channel, line);
		solos.emplace_back(channel, object["solo"].toBool(mixer.isSolo(channel)));
	}

	SoundProgram::Plugin plugin = program.getPlugin();
	if (arguments.contains("plugin"))
	{
		const QString name = arguments["plugin"].toString();
		const QList<SoundProgram::Plugin>& plugins = program.getPlugins();
		const auto it = std::find_if(plugins.begin(), plugins.end(), [&name](const SoundProgram::Plugin& other) {return other.name.compare(name, Qt::CaseInsensitive)==0;});
		if (!name.isEmpty() && it==plugins.end())
		{
			return QString("The plugin \"%1\" is not found. Use search_plugins of try_mixer, then get_mixer a few seconds later.").arg(name);
		}
		plugin = name.isEmpty() ? SoundProgram::Plugin() : *it;
	}
	const int mode = arguments.contains("notes") ? int(NOTE_MODES.indexOf(arguments["notes"].toString())) : int(program.getNoteMode());
	if (mode<0)
	{
		return QString("notes is one of these: %1.").arg(NOTE_MODES.join(", "));
	}
	QMap<int, int> notes = program.getCustomNotes();
	for (const QJsonValue& value : arguments["own_notes"].toArray())
	{
		const int note = value["note"].toInt(-1);
		const int sent = value["sent"].toInt(-1);
		if (note<0 || note>127 || sent<0 || sent>127)
		{
			return "The notes are from 0 to 127.";
		}
		notes[note] = sent;
	}
	SoundProgram::Card card = program.getCard();
	if (arguments.contains("driver"))
	{
		card.bAsio = arguments["driver"].toString()=="asio";
		card.device.clear();
	}
	if (arguments.contains("sound_card"))
	{
		card.device = arguments["sound_card"].toString();
	}
	if ((arguments.contains("driver") || arguments.contains("sound_card")) && (card.bAsio || !card.device.isEmpty()) && !program.getDevices(card.bAsio).contains(card.device))
	{
		return QString("This sound card is not found. Use search_sound_cards of try_mixer, then get_mixer: %1.").arg(card.bAsio ? "asio_cards" : "windows_cards");
	}

	program.resetLoudest();
	for (const auto& line : lines)
	{
		mixer.setLine(line.first, line.second);
	}
	for (const auto& solo : solos)
	{
		mixer.setSolo(solo.first, solo.second);
	}
	program.setPlugin(plugin);
	if (arguments.contains("notes") || arguments.contains("own_notes"))
	{
		program.setNotes(KitNotes::Mode(mode), notes);
	}
	program.setCard(card);
	for (int i=0; i<SoundProgram::SITUATION_COUNT; ++i)
	{
		const QJsonValue value = arguments["heard"][SITUATIONS[i]];
		program.setHeard(SoundProgram::Situation(i), value.toBool(program.isHeard(SoundProgram::Situation(i))));
	}
	for (const QJsonValue& value : arguments["output_names"].toArray())
	{
		program.setOutputName(std::clamp(value["output"].toInt(1), 1, int(SoundLink::PAIRS))-1, value["name"].toString());
	}
	return QString();
}

void ApplicationTools::addMixerTools()
{
	add("get_mixer", "The Mixer tab: volume, mute and output of each sound of eProDrums, the VST3 plugin played by the hits of the user, and the sound card. "
		"kit: the plugin. click: the metronome, the same volume as in its tab. score: the notes of a score played by eProDrums, the same as exercises.hear_drums and exercises.drums_volume. music: the whole song in the exercises made from a song, drums included. drums: the drums of the song, then kick, snare and other_drums if the song has a file for each one. "
		"band: everything but the drums at once, then guitar, bass, keys, vocals and others, the other files of the song: the volume of band is added to the one of each file. "
		"An output is a stereo pair: 1 for the channels 1-2, 2 for 3-4, same for the one of the group: drums or band for their files, music for drums and band. "
		"solo: if a sound is solo, the ones which are not solo are silent, the kit and the click too. The solo of music, drums or band is also for what is in it. "
		"levels: the loudest sound of each output since the last change of a volume, or since reset_loudest of try_mixer. 0 dB is the limit: clipped is true above it, it crackles, so lower a volume by at least this number of dB. loudest_db of a sound is the same for this sound alone, after its volume: it tells which one to lower. YARG has its own volumes.",
		Exercises::createSchema(QJsonObject()), true, [this](const QJsonObject&, const Reply& reply) {reply(getMixer(), QString());});

	add("set_mixer", "Changes the Mixer tab, see get_mixer. Only what is given is changed, at once. To hear the plugin in YARG, the user must set the volume of the drums of YARG to 0, otherwise they hear both. "
		"Another sound card, above all with ASIO, can stop the sound of the other programs on some cards: ask the user first.",
		Exercises::createSchema(QJsonObject{
			{"sounds", list(QJsonObject{{"sound", choice(getSounds(), "See get_mixer")}, {"volume_db", integer("From -40, silent, to 6. At most 0 for click, score, music and drums")}, {"muted", boolean("Not heard, its volume is kept")},
				{"solo", boolean("Only the solo sounds are heard, even if they are muted. Never saved. Put it back to false when the user has finished: their hits are silent too, also in YARG")},
				{"output", integer("From 1. 0: the same as the group")}}, {"sound"}, "Sounds to change")},
			{"plugin", text("Name of an installed VST3 instrument, empty for none")},
			{"notes", choice(NOTE_MODES, "Notes that the plugin receives. kit: the ones of the drum kit, the user chooses the model of their kit in the plugin. general_midi: for the plugins without this choice. own: see own_notes")},
			{"own_notes", list(QJsonObject{{"note", integer("Note of the drum kit")}, {"sent", integer("Note received by the plugin")}}, {"note", "sent"}, "Added to the ones already given, used with notes: own")},
			{"heard", QJsonObject{{"type", "object"}, {"description", "When the plugin is heard"}, {"additionalProperties", false}, {"properties", QJsonObject{
				{"in_yarg", boolean("While a song is played in YARG")}, {"in_exercises", boolean("While an exercise or a song is played in eProDrums")}, {"elsewhere", boolean("The rest of the time")}}}}},
			{"driver", choice({"windows", "asio"}, "ASIO has a shorter delay, if the sound card has such a driver")},
			{"sound_card", text("One of windows_cards or asio_cards. Empty: the default one of Windows")},
			{"output_names", list(QJsonObject{{"output", integer("From 1")}, {"name", text("For example Headphones")}}, {"output", "name"}, "Names shown in the mixer")}}),
		false, [this](const QJsonObject& arguments, const Reply& reply)
		{
			const QString& error = setMixer(arguments);
			reply(error.isEmpty() ? getMixer() : QJsonObject(), error);
		});

	add("try_mixer", "Something to hear or to find. reset_loudest: starts a new measure of the levels, see get_mixer. play_note: one hit in the plugin, as if the user had hit the pad which sends this note. The answer tells how loud it was, 0 if nothing was heard: kit is muted, or another sound is solo. "
		"test_output: a short sound on one output. open_plugin_window: for the user, who chooses the drum kit there. search_plugins and search_sound_cards: the results are in get_mixer some seconds later.",
		Exercises::createSchema(QJsonObject{{"action", choice(ACTIONS, "What to do")}, {"note", integer("Note of the drum kit, for play_note")}, {"velocity", integer("From 1 to 127, 100 by default")}, {"output", integer("From 1, for test_output")}}, {"action"}),
		false, [this](const QJsonObject& arguments, const Reply& reply)
		{
			SoundProgram* pProgram = _pWindow->_pSoundProgram;
			const QString action = arguments["action"].toString();
			if (action=="reset_loudest")
			{
				pProgram->resetLoudest();
				reply(getMixer(), QString());
			}
			else if (!SoundProgram::isSupported())
			{
				reply(QJsonObject(), "The plugins and the choice of the sound card are only on Windows.");
			}
			else if (action=="search_plugins" || action=="search_sound_cards")
			{
				action=="search_plugins" ? pProgram->findPlugins(true) : pProgram->findDevices();
				reply(QJsonObject{{"searching", true}}, QString());
			}
			else if (!pProgram->getState().bRunning || (action!="test_output" && !pProgram->getState().bPluginReady))
			{
				reply(QJsonObject(), "The plugin is not ready, see get_mixer. Without a plugin and with the default sound card, the sound program of eProDrums is not started.");
			}
			else if (action=="test_output")
			{
				pProgram->playTest(std::clamp(arguments["output"].toInt(1), 1, pProgram->getPairCount())-1);
				reply(getMixer(), QString());
			}
			else if (action=="open_plugin_window")
			{
				pProgram->showPluginWindow();
				reply(getMixer(), QString());
			}
			else
			{
				const int note = std::clamp(arguments["note"].toInt(38), 0, 127);
				pProgram->takePeak();
				pProgram->send(0x99, note, std::clamp(arguments["velocity"].toInt(100), 1, 127), PortMidiLibrary::now());
				QTimer::singleShot(300, this, [pProgram, note, reply]()
				{
					pProgram->send(0x89, note, 0, PortMidiLibrary::now());
					reply(QJsonObject{{"note", note}, {"peak", double(pProgram->takePeak())}}, QString());
				});
			}
		});
}
