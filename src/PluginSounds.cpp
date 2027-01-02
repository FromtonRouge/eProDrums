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
#include "PluginSounds.h"

#include "DrumSamples.h"
#include "OpusFile.h"
#include "SongChart.h"
#include "SoundProgram.h"

#include <QtCore/QCoreApplication>
#include <QtCore/QCryptographicHash>
#include <QtCore/QDateTime>
#include <QtCore/QDir>
#include <QtCore/QFile>
#include <QtCore/QFileInfo>
#include <QtCore/QJsonArray>
#include <QtCore/QJsonDocument>
#include <QtCore/QMutex>
#include <QtCore/QProcess>

namespace
{
	const int TURN_COUNT = 3;				// Two hits of a drummer are never the same
	const int MAX_TIME = 4*60*1000;			// Some plugins read a big drum kit first
	const int PEDAL_CLOSED = 127;
	const int PEDAL_OPEN = 0;
	const char* const RESULT_FILE = "result.json"; // Written at the end

	QString tr(const char* szText) {return QCoreApplication::translate("PluginSounds", szText);}

	bool isPlayedBy(const Trigger& trigger, int pad)
	{
		switch (pad)
		{
		case SongChart::KICK:			return trigger.element==Trigger::BASS_DRUM;
		case SongChart::RED:			return trigger.element==Trigger::SNARE;
		case SongChart::YELLOW:			return trigger.element==Trigger::TOM && trigger.padType==Pad::TOM1;
		case SongChart::BLUE:			return trigger.element==Trigger::TOM && trigger.padType==Pad::TOM2;
		case SongChart::GREEN:			return trigger.element==Trigger::TOM && trigger.padType==Pad::TOM3;
		case SongChart::YELLOW_CYMBAL:	return trigger.element==Trigger::HIHAT;
		case SongChart::BLUE_CYMBAL:	return trigger.element==Trigger::RIDE;
		default:						return trigger.element==Trigger::CRASH;
		}
	}

	/// The one of the drum kit, or the usual one if the drum kit does not have this pad
	int getNote(const SoundProgram& program, int pad, bool bOpen)
	{
		const DrumNote::HitZone zone = pad==SongChart::GREEN_CYMBAL || bOpen ? DrumNote::EDGE : pad<=SongChart::GREEN ? DrumNote::HEAD : DrumNote::BOW;
		KitNotes notes;
		notes.set(program.getNoteMode(), program.getTriggers(), program.getCustomNotes());
		notes.convert(0xB9, 4, bOpen ? PEDAL_OPEN : PEDAL_CLOSED);
		int found = -1;
		for (const Trigger& trigger : program.getTriggers())
		{
			for (size_t i=0; isPlayedBy(trigger, pad) && i<trigger.inputNotes.size(); ++i)
			{
				const DrumNote& note = trigger.inputNotes.at(i);
				if (note.midiNote>=0 && note.midiNote<128 && (found<0 || note.hitZone==zone))
				{
					found = note.midiNote;
					if (note.hitZone==zone)
					{
						return notes.convert(0x99, found, 100);
					}
				}
			}
		}
		if (found>=0)
		{
			return notes.convert(0x99, found, 100);
		}
		switch (pad)
		{
		case SongChart::KICK:			return 36;
		case SongChart::RED:			return 38;
		case SongChart::YELLOW:			return 48;
		case SongChart::BLUE:			return 45;
		case SongChart::GREEN:			return 43;
		case SongChart::YELLOW_CYMBAL:	return bOpen ? 46 : 42;
		case SongChart::BLUE_CYMBAL:	return 51;
		default:						return 49;
		}
	}

	/**
	 * The open hi-hat of many kits is the note of the closed one with another position of the pedal, and some plugins always play this note closed.
	 * The others are the one of General MIDI, as the kit sends it then as it is.
	 */
	QJsonArray getOpenNotes(const SoundProgram& program)
	{
		const int GENERAL_MIDI = 46;
		KitNotes kit;
		kit.set(program.getNoteMode(), program.getTriggers(), program.getCustomNotes());
		QJsonArray notes;
		for (int note : {getNote(program, SongChart::YELLOW_CYMBAL, true), kit.convert(0x99, GENERAL_MIDI, 100), GENERAL_MIDI})
		{
			if (!notes.contains(note))
			{
				notes.append(note);
			}
		}
		return notes;
	}

	QJsonArray getHits(const SoundProgram& program)
	{
		const char* const STRENGTHS[DrumSamples::STRENGTH_COUNT] = {" soft", "", " accent"};
		const int VELOCITIES[DrumSamples::STRENGTH_COUNT] = {40, 90, 122};
		QJsonArray hits;
		const auto add = [&](int pad, bool bOpen)
		{
			for (int strength=0; strength<DrumSamples::STRENGTH_COUNT; ++strength)
			{
				for (int turn=0; turn<TURN_COUNT; ++turn)
				{
					hits.append(QJsonObject{{"name", QString("%1%2%3 %4").arg(DrumSamples::getFileName(pad), bOpen ? " open" : "", STRENGTHS[strength]).arg(turn+1)}, {"note", getNote(program, pad, bOpen)},
						{"velocity", VELOCITIES[strength]+2*(turn-1)}, {"pedal", bOpen ? PEDAL_OPEN : PEDAL_CLOSED}, {"open", bOpen}});
				}
			}
		};
		for (int pad : DrumSamples::getPads())
		{
			add(pad, false);
		}
		add(SongChart::YELLOW_CYMBAL, true);

		// Between the beats of a roll: softer, and never the same hit
		const int LIGHT[] = {74, 62, 70, 58, 77, 66};
		for (int pad : {int(SongChart::RED), int(SongChart::YELLOW), int(SongChart::BLUE), int(SongChart::GREEN)})
		{
			for (size_t i=0; i<std::size(LIGHT)/(pad==SongChart::RED ? 1 : 2); ++i)
			{
				hits.append(QJsonObject{{"name", QString("%1 light %2").arg(DrumSamples::getFileName(pad)).arg(i+1)}, {"note", getNote(program, pad, false)},
					{"velocity", LIGHT[i]}, {"pedal", PEDAL_CLOSED}, {"open", false}});
			}
		}
		return hits;
	}

	/// @return Error message, empty if the files are in this folder
	QString record(const QString& program, QJsonObject job, const QString& directory, const QString& name)
	{
		const QString work = directory+".new";
		QDir(work).removeRecursively(); // Of a recording which was stopped
		const QString jobPath = work+"/job.json";
		job["directory"] = work;
		QFile file(jobPath);
		if (!QDir().mkpath(work) || !file.open(QIODevice::WriteOnly) || file.write(QJsonDocument(job).toJson(QJsonDocument::Compact))<=0)
		{
			return tr("The sounds of %1 can't be written in %2.").arg(name, QDir::toNativeSeparators(directory));
		}
		file.close();
		QProcess process;
		process.setStandardOutputFile(QProcess::nullDevice());
		process.setStandardErrorFile(QProcess::nullDevice());
		process.start(program, QStringList{"--record", jobPath});
		const bool bFinished = process.waitForFinished(MAX_TIME);
		if (!bFinished)
		{
			process.kill();
			process.waitForFinished();
		}
		QString error;
		QFile result(work+"/"+RESULT_FILE);
		if (!result.open(QIODevice::ReadOnly))
		{
			error = bFinished ? tr("%1 has stopped while its sounds were recorded.").arg(name) : tr("%1 is too slow: its sounds are not recorded.").arg(name);
		}
		else
		{
			error = QJsonDocument::fromJson(result.readAll()).object()["error"].toString();
			result.close();
		}
		QFile::remove(jobPath);
		if (error.isEmpty() && ((QDir(directory).exists() && !QDir(directory).removeRecursively()) || !QDir().rename(work, directory)))
		{
			error = tr("The sounds of %1 can't be written in %2.").arg(name, QDir::toNativeSeparators(directory));
		}
		if (!error.isEmpty())
		{
			QDir(work).removeRecursively();
		}
		return error;
	}
}

int PluginSounds::loadingTime = 6000;

PluginSounds PluginSounds::get(const SoundProgram& program)
{
	PluginSounds sounds;
	const SoundProgram::Plugin& plugin = program.getPlugin();
	if (!SoundProgram::isSupported() || plugin.isEmpty())
	{
		return sounds;
	}
	const QString state = SoundProgram::getStatePath(plugin);
	const auto getTime = [](const QString& path) {return QFileInfo(path).lastModified().toString(Qt::ISODateWithMs);};
	const QJsonObject job{{"plugin", plugin.path}, {"id", plugin.id}, {"state", state}, {"rate", int(OpusFile::RATE)}, {"hits", getHits(program)},
		{"closedHiHat", getNote(program, SongChart::YELLOW_CYMBAL, false)}, {"openHiHat", getOpenNotes(program)}, {"loadingTime", loadingTime}};
	QCryptographicHash hash(QCryptographicHash::Sha1);
	hash.addData(QJsonDocument(job).toJson(QJsonDocument::Compact));
	hash.addData((getTime(state)+getTime(plugin.path)).toUtf8());
	sounds.name = plugin.name;
	sounds.key = QString::fromLatin1(hash.result().toHex().left(16));

	// Only the last recording is kept
	const QString directory = state.left(state.size()-int(qstrlen(".state")))+".sounds";
	sounds.load = [job, directory, program = SoundProgram::programPath(), name = plugin.name, key = sounds.key](DrumSamples& rSamples)
	{
		static QMutex mutex; // The exercises and the score can ask for them at the same time
		const QMutexLocker<QMutex> lock(&mutex);
		const auto isRecorded = [&]()
		{
			QFile file(directory+"/"+RESULT_FILE);
			return file.open(QIODevice::ReadOnly) && QJsonDocument::fromJson(file.readAll()).object()["key"].toString()==key;
		};
		if (!isRecorded())
		{
			QJsonObject keyJob = job;
			keyJob["key"] = key;
			const QString error = record(program, keyJob, directory, name);
			if (!error.isEmpty())
			{
				return error;
			}
		}
		return rSamples.load(directory);
	};
	return sounds;
}
