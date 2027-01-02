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
#include "KitRecorder.h"

#include "Vst3Plugin.h"

#include <QtCore/QCoreApplication>
#include <QtCore/QElapsedTimer>
#include <QtCore/QFile>
#include <QtCore/QJsonArray>
#include <QtCore/QJsonDocument>
#include <QtCore/QThread>

#include <algorithm>
#include <cmath>
#include <map>

namespace
{
	const double MAX_LENGTH = 6;		// Of a sound, in s
	const double MIN_LENGTH = 0.3;
	const double HIT_LENGTH = 0.1;		// A drum kit sends the end of the note just after the hit
	const double STEP = 0.1;
	const double FADE = 0.05;
	const float SILENCE = 0.00002f;
	const float SMALL = 0.0007f;		// Compared with the loudest part of a sound: it is not heard after it
	const float LOUDEST = 0.9f;
	const int LOADING_TIME = 90000;		// In ms: a big drum kit is read from the disk after the start of the plugin
	const int MIN_LOADING_TIME = 1500;
	const int STABLE_COUNT = 3;
	const int TRY_COUNT = 3;
	const int TRY_TIME = 45000;			// In ms: no other try after it, eProDrums does not wait for ever

	float getPeak(const std::vector<float>& sound, size_t begin=0)
	{
		float peak = 0;
		for (size_t i=begin; i<sound.size(); ++i)
		{
			peak = std::max(peak, std::abs(sound[i]));
		}
		return peak;
	}

	bool writeWav(const QString& path, const std::vector<float>& sound, float gain, int rate)
	{
		QByteArray samples(qsizetype(sound.size()*2), 0);
		qint16* pSamples = reinterpret_cast<qint16*>(samples.data());
		for (size_t i=0; i<sound.size(); ++i)
		{
			pSamples[i] = qint16(std::lround(std::clamp(sound[i]*gain, -1.f, 1.f)*32767));
		}
		QByteArray data;
		const auto add = [&data](quint32 value, int size) {data.append(reinterpret_cast<const char*>(&value), size);};
		data += "RIFF";
		add(quint32(36+samples.size()), 4);
		data += "WAVEfmt ";
		add(16, 4);
		add(1, 2);
		add(2, 2);
		add(quint32(rate), 4);
		add(quint32(rate*4), 4);
		add(4, 2);
		add(16, 2);
		data += "data";
		add(quint32(samples.size()), 4);
		QFile file(path);
		return file.open(QIODevice::WriteOnly) && file.write(data)==data.size() && file.write(samples)==samples.size();
	}
}

KitRecorder::KitRecorder(Vst3Plugin& rPlugin, int rate, int loadingTime):
	_rPlugin(rPlugin),
	_rate(rate),
	_loadingTime(std::max(MIN_LOADING_TIME, loadingTime)), // A plugin can still play its first drum kit while it reads the one of the user
	_pedal(-1)
{
}

bool KitRecorder::record(const QJsonObject& job)
{
	const QString directory = job["directory"].toString();
	std::vector<Hit> hits;
	for (const QJsonValue& value : job["hits"].toArray())
	{
		hits.push_back(Hit{value["name"].toString(), value["note"].toInt(), value["velocity"].toInt(), value["pedal"].toInt(), value["open"].toBool()});
	}
	std::vector<int> openNotes;
	for (const QJsonValue& note : job["openHiHat"].toArray())
	{
		openNotes.push_back(note.toInt());
	}
	const int rate = job["rate"].toInt();
	int count = 0;
	QString error;
	Vst3Plugin* pPlugin = new Vst3Plugin(); // Never deleted: some plugins crash then
	if (pPlugin->open(job["plugin"].toString(), error) && pPlugin->create(job["id"].toString(), error))
	{
		QFile state(job["state"].toString());
		if (state.open(QIODevice::ReadOnly))
		{
			pPlugin->setState(state.readAll());
		}
		if (pPlugin->start(rate, true, error))
		{
			error = KitRecorder(*pPlugin, rate, job["loadingTime"].toInt()).run(hits, job["closedHiHat"].toInt(), openNotes, directory, count);
		}
	}
	QFile file(directory+"/result.json");
	return file.open(QIODevice::WriteOnly) && file.write(QJsonDocument(QJsonObject{{"error", error}, {"key", job["key"]}, {"count", count}}).toJson(QJsonDocument::Compact))>0;
}

QString KitRecorder::run(std::vector<Hit> hits, int closedNote, const std::vector<int>& openNotes, const QString& directory, int& rCount)
{
	if (!waitForSounds(hits))
	{
		return QCoreApplication::translate("KitRecorder", "The plugin plays nothing: open its window in the Mixer tab and choose a drum kit.");
	}
	const auto itOpen = std::find_if(hits.begin(), hits.end(), [](const Hit& hit) {return hit.bOpen;});
	if (itOpen!=hits.end())
	{
		const int note = findOpenHiHat(*itOpen, closedNote, openNotes);
		if (note<0) // eProDrums makes it with the closed hi-hat and the crash
		{
			hits.erase(std::remove_if(hits.begin(), hits.end(), [](const Hit& hit) {return hit.bOpen;}), hits.end());
		}
		for (Hit& rHit : hits)
		{
			rHit.note = rHit.bOpen ? note : rHit.note;
		}
	}
	std::vector<Sound> sounds;
	float peak = 0;
	Peaks before = getPeaks(hits);
	waitForSilence();
	QElapsedTimer timer;
	timer.start();
	for (int i=0; i<TRY_COUNT && (i==0 || timer.elapsed()<TRY_TIME); ++i)
	{
		sounds.clear();
		peak = 0;
		for (const Hit& hit : hits)
		{
			sounds.push_back(getSound(hit));
			peak = std::max(peak, getPeak(sounds.back()));
		}
		const Peaks after = getPeaks(hits);
		waitForSilence();
		if (isSame(before, after))
		{
			break;
		}
		before = after; // The drum kit was still being read
	}
	for (size_t i=0; i<hits.size(); ++i) // The same volume for all of them: the kit keeps its balance
	{
		if (!sounds[i].empty())
		{
			if (!writeWav(directory+"/"+hits[i].name+".wav", sounds[i], LOUDEST/peak, _rate))
			{
				return QCoreApplication::translate("KitRecorder", "The sounds of the plugin can't be written on the disk.");
			}
			++rCount;
		}
	}
	return QString();
}

/// @param pSound What is played is added to it, can be null
void KitRecorder::play(int frameCount, Sound* pSound)
{
	while (frameCount>0)
	{
		const int count = std::min(frameCount, 512);
		const float* const* ppSamples = _rPlugin.process(count);
		for (int i=0; pSound && i<count; ++i)
		{
			pSound->push_back(ppSamples ? ppSamples[0][i] : 0);
			pSound->push_back(ppSamples ? ppSamples[1][i] : 0);
		}
		frameCount -= count;
	}
	QCoreApplication::processEvents();
}

void KitRecorder::hit(const Hit& hit)
{
	_rPlugin.send(0, 0xB9, 4, hit.pedal);
	if (hit.pedal!=_pedal) // The pedal moves before the hit, and its own sound is not the one of the hit
	{
		_pedal = hit.pedal;
		waitForSilence();
	}
	_rPlugin.send(0, 0x99, hit.note, hit.velocity);
}

void KitRecorder::release(const Hit& hit)
{
	_rPlugin.send(0, 0x89, hit.note, 0);
}

void KitRecorder::waitForSilence()
{
	for (double time=0; time<MAX_LENGTH; time+=STEP)
	{
		Sound sound;
		play(int(STEP*_rate), &sound);
		if (getPeak(sound)<=SILENCE)
		{
			return;
		}
	}
}

/// Each note is played once
KitRecorder::Peaks KitRecorder::getPeaks(const std::vector<Hit>& hits)
{
	Peaks peaks;
	for (const Hit& one : hits)
	{
		const std::pair<int, int> key(one.note, one.pedal);
		if (peaks.count(key)==0)
		{
			Hit loud = one;
			loud.velocity = 110;
			Sound sound;
			hit(loud);
			play(int(HIT_LENGTH*_rate), &sound);
			release(loud);
			play(int(HIT_LENGTH*_rate), &sound);
			peaks[key] = getPeak(sound);
		}
	}
	return peaks;
}

bool KitRecorder::isSame(const Peaks& first, const Peaks& second)
{
	return first.size()==second.size() && std::equal(first.begin(), first.end(), second.begin(), [](const auto& a, const auto& b)
	{
		return (a.second>SILENCE)==(b.second>SILENCE) && a.second<=3*b.second+SILENCE && b.second<=3*a.second+SILENCE;
	});
}

/// @return false if no pad is heard
bool KitRecorder::waitForSounds(const std::vector<Hit>& hits)
{
	Peaks previous;
	int stableCount = 0;
	QElapsedTimer timer;
	timer.start();
	while (timer.elapsed()<LOADING_TIME)
	{
		const Peaks peaks = getPeaks(hits);
		const bool bHeard = std::any_of(peaks.begin(), peaks.end(), [](const auto& peak) {return peak.second>SILENCE;});
		stableCount = bHeard && isSame(peaks, previous) ? stableCount+1 : 0;
		if (stableCount>=STABLE_COUNT && timer.elapsed()>=_loadingTime)
		{
			break;
		}
		previous = peaks;
		for (int i=0; i<10; ++i) // The plugin reads its files with other threads, or with its timers
		{
			QCoreApplication::processEvents();
			QThread::msleep(20);
		}
	}
	waitForSilence();
	return std::any_of(previous.begin(), previous.end(), [](const auto& peak) {return peak.second>SILENCE;});
}

/// @return What is still heard just after the hit, compared with the hit: an open hi-hat rings
double KitRecorder::getRing(const Hit& one)
{
	const double BEGIN = 0.15; // In s
	const double END = 0.5;
	const Sound sound = getSound(one);
	const float peak = getPeak(sound);
	double sum = 0;
	const size_t begin = size_t(BEGIN*_rate)*2;
	const size_t end = size_t(END*_rate)*2;
	for (size_t i=begin; i<std::min(end, sound.size()); ++i)
	{
		sum += double(sound[i])*sound[i];
	}
	return peak>SILENCE ? std::sqrt(sum/double(end-begin))/peak : 0;
}

/// @return First note which rings much longer than the closed hi-hat, -1 if there is none
int KitRecorder::findOpenHiHat(const Hit& open, int closedNote, const std::vector<int>& openNotes)
{
	const double MIN_RATIO = 3;
	const double MIN_RING = 0.003; // 50 dB under the hit: nobody hears it
	const int CLOSED = 127;
	const int VELOCITY = 100;
	const double closed = getRing(Hit{QString(), closedNote, VELOCITY, CLOSED, false});
	for (int note : openNotes)
	{
		if (getRing(Hit{QString(), note, VELOCITY, open.pedal, true})>std::max(MIN_RING, MIN_RATIO*closed))
		{
			return note;
		}
	}
	return -1;
}

/// @return Empty if nothing is heard
KitRecorder::Sound KitRecorder::getSound(const Hit& one)
{
	Sound sound;
	hit(one);
	play(int(HIT_LENGTH*_rate), &sound);
	release(one);
	const size_t latency = size_t(std::max(0, _rPlugin.getLatency()))*2;
	bool bSilent = false;
	while (!bSilent && sound.size()<latency+size_t(MAX_LENGTH*_rate)*2)
	{
		const size_t begin = sound.size();
		play(int(STEP*_rate), &sound);
		bSilent = sound.size()>=latency+size_t(MIN_LENGTH*_rate)*2 && getPeak(sound, begin)<=std::max(SILENCE, SMALL*getPeak(sound));
	}
	waitForSilence();
	sound.erase(sound.begin(), sound.begin()+ptrdiff_t(std::min(latency, sound.size())));
	if (getPeak(sound)<=SILENCE)
	{
		return Sound();
	}
	const size_t fade = std::min(sound.size(), size_t(FADE*_rate)*2);
	for (size_t i=0; i<fade; ++i)
	{
		sound[sound.size()-1-i] *= float(i)/float(fade);
	}
	return sound;
}
