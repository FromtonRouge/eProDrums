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
#include "ExercisePlayer.h"
#include "DrumKitMidiMap.h"
#include "MidiEngine.h"
#include "MidiMessage.h"
#include "Pad.h"
#include "PortMidiLibrary.h"
#include "ScoreDrums.h"
#include "SongMusic.h"

#include <QtCore/QJsonArray>

#include <algorithm>
#include <cmath>

namespace
{
	const int TIMER_PERIOD(30);		// ms
	const int CLICK_MARGIN(60);		// ms, the first click after the exercise must not be heard
	const int PEDAL_CC(4);			// Same number for all the drum kits after the engine
	const int FORMAT_VERSION(1);
	const size_t MAX_MESSAGES(500000);

	QJsonObject noteToJson(const ScoreMatcher::Expected& note)
	{
		QJsonObject object{{"time", note.time}, {"pad", note.padType}, {"hihat", int(note.hiHat)}, {"grace", note.bGrace}};
		if (note.rollEnd>0)
		{
			object["roll_end"] = note.rollEnd;
		}
		return object;
	}
}

bool ExerciseTake::contains(const Score::Note& note) const
{
	const int measure = score.findMeasure(note.moment);
	return !isPractice() || (measure>=firstMeasure && measure<=lastMeasure);
}

int ExerciseTake::getPassCount() const
{
	const std::vector<Score::Note>& notes = score.getNotes();
	int count = 0;
	for (size_t begin=0; !notes.empty() && begin+notes.size()<=expected.size(); begin+=notes.size())
	{
		bool bComplete = true;
		for (size_t i=0; i<notes.size() && bComplete; ++i)
		{
			bComplete = expected[begin+i].padType!=Pad::UNKNOWN || notes[i].padType==Pad::UNKNOWN || !contains(notes[i]);
		}
		count += bComplete ? 1 : 0;
	}
	return count;
}

std::vector<ScoreMatcher::Hit> ExerciseTake::play(DrumKitMidiMap& rKit, const Slot& slot, int buffer, std::vector<QPoint>* pPedal) const
{
	std::vector<ScoreMatcher::Hit> hits;
	const Slot::Ptr pSlot(new Slot(slot)); // The state of the pedal is in the slot
	MidiEngine engine; // Never started: nothing is sent
	pSlot->onDrumKitLoaded(&rKit, "");
	engine.onDrumKitLoaded(&rKit, "");
	engine.onSlotChanged(pSlot);
	engine.onInputBufferChanged(buffer);
	const auto onMessage = [this, &hits, pPedal](const MidiMessage& message)
	{
		if (pPedal && message.isControllerMsg() && message.getOutputNote()==PEDAL_CC)
		{
			pPedal->push_back(QPoint(int(message.getTimestamp()), 127-message.getValue()));
		}
		ScoreMatcher::Hit hit;
		if (ScoreMatcher::read(message, hit) && hit.time>=begin-ScoreMatcher::WINDOW && hit.time<=end+ScoreMatcher::WINDOW && !isInGap(hit.time))
		{
			hits.push_back(hit);
		}
	};
	QObject::connect(&engine, &MidiEngine::signalMidiOut, &engine, onMessage);
	QObject::connect(&engine, &MidiEngine::signalHitIgnored, &engine, onMessage);
	engine.replay(messages);
	return hits;
}

double ExerciseTake::getMoment(double time, int* pPass) const
{
	const int count = isPractice() ? lastMeasure-firstMeasure+1 : score.getMeasureCount();
	const double gap = gapCount*score.getDuration(firstMeasure, tempo);
	double left = std::max(0., time/1000);
	int measure = 0;
	double duration = score.getDuration(firstMeasure, tempo);
	while (left>=duration && duration>0)
	{
		left -= duration;
		++measure;
		if (measure%count==0)
		{
			left = std::max(0., left-gap); // The clicks are the beginning of the next repetition
		}
		duration = score.getDuration(firstMeasure+measure%count, tempo);
	}
	if (pPass)
	{
		*pPass = measure/count;
	}
	const Score::Measure& scoreMeasure = score.getMeasures()[firstMeasure+measure%count];
	return std::max(0., scoreMeasure.begin+(duration>0 ? left/duration : 0)*scoreMeasure.length);
}

double ExerciseTake::getMeasurePosition(int time) const
{
	const int count = isPractice() ? lastMeasure-firstMeasure+1 : score.getMeasureCount();
	const double gap = gapCount*score.getDuration(firstMeasure, tempo);
	double left = (time-begin)/1000.;
	int measure = 0;
	double duration = score.getDuration(firstMeasure, tempo);
	while (left>=duration)
	{
		left -= duration;
		++measure;
		if (measure%count==0 && gap>0)
		{
			left = left<gap/2 ? 0 : left-gap; // A late hit of the last bar, or an early one of the next repetition
		}
		duration = score.getDuration(firstMeasure+measure%count, tempo);
	}
	return std::round((measure+left/duration)*100)/100+1+firstMeasure;
}

bool ExerciseTake::isInGap(double time) const
{
	if (gapCount<=0 || score.isEmpty())
	{
		return false;
	}
	double duration = 0;
	for (int i=firstMeasure; i<=(isPractice() ? lastMeasure : score.getMeasureCount()-1); ++i) {duration += 1000*score.getDuration(i, tempo);}
	const double cycle = duration+gapCount*1000*score.getDuration(firstMeasure, tempo);
	const double left = std::fmod(std::max(0., time-begin), cycle);
	return left>duration+ScoreMatcher::WINDOW && left<cycle-ScoreMatcher::WINDOW;
}

ScoreMatcher::Report ExerciseTake::compare(const std::vector<ScoreMatcher::Hit>& hits) const
{
	ScoreMatcher::Options options;
	options.force = force;
	options.bPrecise = bPrecise;
	options.bNoPedal = bNoPedal;
	options.bNoControl = bNoControl;
	options.missingSounds = missingSounds;
	options.bOneCrash = bOneCrash;
	options.begin = begin;
	options.end = end;
	return ScoreMatcher::compare(expected, hits, end+10*ScoreMatcher::WINDOW, options);
}

QJsonObject ExerciseTake::toJson() const
{
	QJsonArray notes, list;
	for (const ScoreMatcher::Expected& note : expected) {notes.append(noteToJson(note));}
	for (const MidiSession::Message& message : messages) {list.append(QJsonArray({message.time, message.status, message.data1, message.data2}));}
	QJsonObject object{{"format", "eProDrums exercise"}, {"version", FORMAT_VERSION}, {"score", score.toJson()}, {"tempo", tempo},
		{"begin", begin}, {"end", end}, {"notes", notes}, {"messages", list}};
	if (isPractice())
	{
		object["first_measure"] = firstMeasure;
		object["last_measure"] = lastMeasure;
	}
	if (gapCount>0)
	{
		object["gap_measures"] = gapCount;
	}
	return object;
}

QString ExerciseTake::fromJson(const QJsonObject& object)
{
	if (object["format"].toString()!="eProDrums exercise" || object["version"].toInt()>FORMAT_VERSION)
	{
		return QObject::tr("This file is not an exercise of eProDrums, or it comes from a newer version.");
	}
	const QString& error = score.fromJson(object["score"].toObject());
	if (!error.isEmpty())
	{
		return error;
	}
	tempo = object["tempo"].toDouble();
	begin = object["begin"].toInt();
	end = object["end"].toInt();
	lastMeasure = std::clamp(object["last_measure"].toInt(-1), -1, score.getMeasureCount()-1);
	firstMeasure = std::clamp(object["first_measure"].toInt(), 0, std::max(0, lastMeasure));
	gapCount = std::clamp(object["gap_measures"].toInt(), 0, int(ExercisePlayer::MAX_GAP));
	expected.clear();
	for (const QJsonValue& note : object["notes"].toArray())
	{
		expected.push_back(ScoreMatcher::Expected{note["time"].toDouble(), std::clamp(note["pad"].toInt(), int(Pad::UNKNOWN), Pad::TYPE_COUNT-1),
				Score::HiHat(std::clamp(note["hihat"].toInt(), int(Score::HIHAT_ANY), int(Score::HIHAT_OPEN))), note["grace"].toBool(),
				Score::FORCE_ANY, note["roll_end"].toDouble()});
		const Score::Note& scoreNote = score.getNotes()[(expected.size()-1)%score.getNotes().size()]; // Also for an older file
		expected.back().force = scoreNote.force;
		expected.back().sound = scoreNote.sound;
	}
	messages.clear();
	int time = 0;
	for (const QJsonValue& message : object["messages"].toArray())
	{
		time = std::max(time, message[0].toInt()); // Never decreases
		messages.push_back(MidiSession::Message{time, message[1].toInt() & 0xFF, message[2].toInt() & 0x7F, message[3].toInt() & 0x7F, QString()});
	}
	if (expected.empty() || expected.size()%score.getNotes().size()!=0)
	{
		return QObject::tr("The notes of this exercise are not complete.");
	}
	return QString();
}

ExercisePlayer::ExercisePlayer(Metronome* pMetronome, MidiEngine* pEngine, QObject* pParent):
	QObject(pParent),
	_metronome(pMetronome),
	_pMetronome(pMetronome),
	_pEngine(pEngine),
	_state(EMPTY),
	_bEngine(false),
	_bStopped(false),
	_metronomeDelay(0),
	_tempo(0),
	_countDuration(0),
	_passTimes(2, 0),
	_passCount(0),
	_startedPasses(0),
	_bReportDirty(false),
	_bPrecise(false),
	_bNoPedal(false),
	_missingSounds(0),
	_bOneCrash(false),
	_bNoControl(false),
	_bMusic(false),
	_musicVolume(1),
	_songDrumsVolume(0),
	_drumsVolume(0),
	_bFollowing(false),
	_bFollowed(false)
{
	_timer.setInterval(TIMER_PERIOD);
	connect(&_timer, &QTimer::timeout, this, &ExercisePlayer::onTimeout);
	connect(pMetronome, &Metronome::signalBeat, this, &ExercisePlayer::onBeat);
	connect(pMetronome, &Metronome::signalOutputChanged, this, &ExercisePlayer::restart);
	connect(pMetronome, &Metronome::signalRunning, this, [this](bool state)
	{
		if (!state && isPlaying() && _metronome.isUsed()) // The user has stopped the metronome, or it has no sound
		{
			stop();
		}
	});
	const auto onEngine = [this]()
	{
		if (!_bFollowed) // Its clock is not the same
		{
			stop();
		}
	};
	connect(pEngine, &MidiEngine::signalStarted, this, onEngine);
	connect(pEngine, &MidiEngine::signalStopped, this, onEngine);
}

ExercisePlayer::~ExercisePlayer()
{
	stopSounds();
	_pMetronome->disconnect(this);
}

void ExercisePlayer::setState(State state)
{
	if (state!=_state)
	{
		_state = state;
		emit signalStateChanged();
	}
}

void ExercisePlayer::setScore(const Score& score)
{
	stop();
	_bFollowed = false;
	_score = score;
	_take = ExerciseTake();
	_hits.clear();
	_report = ScoreMatcher::Report();
	_startedPasses = 0;
	_state = score.isEmpty() ? EMPTY : READY;
	emit signalScoreChanged();
	emit signalStateChanged();
	emit signalReportChanged();
}

void ExercisePlayer::setTake(const ExerciseTake& take, const std::vector<ScoreMatcher::Hit>& hits)
{
	stop();
	const bool bSameScore = &take==&_take || take.score.getSvg()==_score.getSvg();
	const ExerciseTake newTake = take;
	_score = newTake.score;
	_tempo = newTake.tempo;
	_take = newTake;
	_hits = hits;
	_startedPasses = int(_take.expected.size()/_score.getNotes().size());
	_bEngine = true;
	_bFollowed = false;
	_state = FINISHED;
	_take.force = _force;
	_take.bPrecise = _bPrecise;
	_take.bNoPedal = _bNoPedal;
	_take.bNoControl = _bNoControl;
	_take.missingSounds = _missingSounds;
	_take.bOneCrash = _bOneCrash;
	_report = _take.compare(_hits);
	if (!bSameScore)
	{
		emit signalScoreChanged();
	}
	emit signalStateChanged();
	emit signalReportChanged();
}

int ExercisePlayer::getNow() const
{
	return _bEngine ? _pEngine->getTime() : int(_clock.elapsed());
}

bool ExercisePlayer::isEngineRunning() const
{
	return _pEngine->isRunning();
}

int ExercisePlayer::getScoreMeasure(int measure) const
{
	return _take.firstMeasure+(measure<=0 || isGap(measure) ? 0 : (measure-1)%getCycleLength());
}

bool ExercisePlayer::isGap(int measure) const
{
	return measure>0 && (measure-1)%getCycleLength()>=getPassLength();
}

int ExercisePlayer::getEndMeasure() const
{
	return 1+_passCount*getCycleLength()-_take.gapCount;
}

/// Since the beginning of the count, if the tempo is exact
double ExercisePlayer::getTheoreticalTime(int measure) const
{
	const int length = getPassLength();
	const int pass = std::max(0, measure-1)/getCycleLength();
	const int index = std::max(0, measure-1)%getCycleLength();
	return measure<=0 ? 0 : _countDuration+pass*(_passTimes[length]+_take.gapCount*_countDuration)+_passTimes[std::min(index, length)]+std::max(0, index-length)*_countDuration;
}

double ExercisePlayer::getMeasureTime(int measure) const
{
	if (_measures.empty())
	{
		return getNow()+_countDuration+getTheoreticalTime(measure); // The sound is not started yet
	}
	const int last = int(_measures.size())-1;
	return measure<=last ? _measures[std::max(0, measure)] : _measures[last]+getTheoreticalTime(measure)-getTheoreticalTime(last);
}

double ExercisePlayer::getTime(int pass, double moment) const
{
	const int index = std::clamp(_score.findMeasure(moment), _take.firstMeasure, _take.firstMeasure+getPassLength()-1);
	const Score::Measure& scoreMeasure = _score.getMeasures()[index];
	const int measure = 1+pass*getCycleLength()+index-_take.firstMeasure;
	const double time = getMeasureTime(measure);
	return time+(moment-scoreMeasure.begin)/scoreMeasure.length*(getMeasureTime(measure+1)-time);
}

int ExercisePlayer::getPassLength() const
{
	return _take.isPractice() ? _take.lastMeasure-_take.firstMeasure+1 : _score.getMeasureCount();
}

double ExercisePlayer::getFirstMoment() const
{
	return _score.getMeasures()[_take.firstMeasure].begin;
}

double ExercisePlayer::getLastMoment() const
{
	const Score::Measure& last = _score.getMeasures()[_take.firstMeasure+getPassLength()-1];
	return last.begin+last.length;
}

/**
 * One measure of count, then the measures of the score: the time signature and the tempo can change.
 * The clicks are the ones of the user.
 */
RhythmProgram ExercisePlayer::createProgram(const Rhythm& userRhythm) const
{
	RhythmProgram program;
	for (int measure=0; measure<=getCycleLength(); ++measure)
	{
		Rhythm rhythm = createRhythm(measure);
		rhythm.volume = userRhythm.volume;
		rhythm.bSound = userRhythm.bSound && _bBarClicks;
		if (isGap(measure) || (measure==0 && (_take.gapCount>0 || _bCountHeard))) // Asked by the user, even without the clicks during the bars
		{
			rhythm.bSound = true;
			rhythm.volume = rhythm.volume<=Rhythm::MIN_VOLUME ? Rhythm().volume : rhythm.volume;
		}
		if (_getPattern)
		{
			rhythm.pattern = _getPattern(rhythm.beatCount, rhythm.beatUnit).toStdString();
		}
		program.measures.push_back(rhythm);
	}
	program.loopStart = 1;
	return program;
}

Rhythm ExercisePlayer::createRhythm(int measure) const
{
	const int index = getScoreMeasure(measure);
	const Score::Measure& scoreMeasure = _score.getMeasures()[index];
	Rhythm rhythm;
	rhythm.bpm = scoreMeasure.length*4*60/_score.getDuration(index, _tempo);
	rhythm.beatCount = scoreMeasure.beatCount;
	rhythm.beatUnit = scoreMeasure.beatUnit;
	return rhythm;
}

void ExercisePlayer::start(double tempo, int passCount, int firstMeasure, int lastMeasure)
{
	stop();
	if (_score.isEmpty())
	{
		return;
	}

	_tempo = std::clamp(tempo, double(MIN_TEMPO), double(MAX_TEMPO));
	_bStopped = false;
	_passCount = passCount;
	_startedPasses = 0;
	_measures.clear();
	_hits.clear();
	_report = ScoreMatcher::Report();
	_bReportDirty = false;
	_take = ExerciseTake();
	_take.score = _score;
	_take.tempo = _tempo;
	_take.gapCount = passCount==1 ? 0 : _gapCount;
	if (lastMeasure>=0)
	{
		_take.lastMeasure = std::min(lastMeasure, _score.getMeasureCount()-1);
		_take.firstMeasure = std::clamp(firstMeasure, 0, _take.lastMeasure);
	}
	_countDuration = 1000*_score.getDuration(getScoreMeasure(0), _tempo);
	_passTimes.assign(1, 0);
	for (int i=0; i<getPassLength(); ++i) {_passTimes.push_back(_passTimes.back()+1000*_score.getDuration(_take.firstMeasure+i, _tempo));}
	_bFollowed = _bFollowing;
	_bEngine = _pEngine->isRunning() && !_bFollowed;
	_clock.start();
	keepControls();

	_rhythm = createRhythm(0);
	startMusic();
	startDrums();
	updateCompanion();
	_metronome.start([this](const Rhythm& userRhythm) {return createProgram(userRhythm);});
	if (!_pMetronome->isRunning())
	{
		stopSounds();
		_metronome.restore();
		return;
	}
	_timer.start();
	setState(COUNTING);
	emit signalReportChanged();
}

/// The first position of the pedal
void ExercisePlayer::keepControls()
{
	for (const auto& control : _controls)
	{
		MidiSession::Message message = control.second;
		message.time = getNow();
		_take.messages.push_back(message);
	}
}

/// The sound goes to another output: the clicks begin again with the count, and everything else with them
void ExercisePlayer::restart()
{
	if (!isPlaying() || !_metronome.isUsed())
	{
		return;
	}
	_startedPasses = 0;
	_measures.clear();
	_hits.clear();
	_report = ScoreMatcher::Report();
	_bReportDirty = false;
	_take.expected.clear();
	_take.messages.clear();
	keepControls();
	_rhythm = createRhythm(0);
	_pMusic.reset();
	startMusic();
	startDrums();
	updateCompanion();
	setState(COUNTING);
	emit signalReportChanged();
}

/// The music follows the samples of the clicks: its first sample is the one of the first click of the count
void ExercisePlayer::startMusic()
{
	const Score::Song& song = _score.getSong();
	if (!_bMusic || song.isEmpty() || !_findMusic)
	{
		return;
	}
	const SongAudio::Files files = _findMusic(song.id);
	if (files.isEmpty())
	{
		return;
	}
	SongMusic::Plan plan;
	plan.paths = files.paths;
	plan.drumPaths = files.drumPaths;
	plan.delay = files.delay;
	plan.begin = song.times[size_t(_take.firstMeasure)];
	plan.end = song.times[size_t(_take.firstMeasure+getPassLength())];
	plan.speed = _tempo/song.tempo;
	plan.count = _countDuration/1000;
	plan.passCount = _passCount;
	plan.gap = _take.gapCount*plan.count;
	plan.key = _key;
	_pMusic.reset(new SongMusic(plan, _pLevels));
	updateMusicVolume();
	_pMusic->setDrumsVolume(_songDrumsVolume);
}

void ExercisePlayer::startDrums()
{
	_pDrums.reset();
	if (_pSamples)
	{
		ScoreDrums::Plan plan = ScoreDrums::createPlan(_score, _tempo, _passCount, _take.firstMeasure, getPassLength());
		plan.gap = _take.gapCount*plan.count;
		_pDrums.reset(new ScoreDrums(plan, _pSamples));
		_pDrums->setVolume(_drumsVolume);
	}
}

void ExercisePlayer::updateCompanion()
{
	const std::shared_ptr<SongMusic> pMusic = _pMusic;
	const std::shared_ptr<ScoreDrums> pDrums = _pDrums;
	_pMetronome->setCompanion(!pMusic && !pDrums ? Metronome::Companion() : [pMusic, pDrums, pLevels = _pLevels](const AudioOutput::Pairs& pairs, int count, long long position)
	{
		if (pMusic)
		{
			pMusic->render(pairs, count, position);
		}
		if (pDrums && pLevels->gains[SoundMixer::SCORE]>0) // Silent if another sound is solo
		{
			pLevels->addPeak(SoundMixer::SCORE, pDrums->render(pairs.get(pLevels->pairs[SoundMixer::SCORE]), count, position));
		}
	});
}

void ExercisePlayer::setDrumSamples(const std::shared_ptr<const DrumSamples>& pSamples)
{
	_pSamples = pSamples;
	if (isPlaying()) // The sounds were not read yet, or the user has chosen other ones
	{
		startDrums();
		updateCompanion();
	}
}

void ExercisePlayer::setDrumsVolume(double volume)
{
	_drumsVolume = std::clamp(volume, 0., 1.);
	if (_pDrums)
	{
		_pDrums->setVolume(_drumsVolume);
	}
}

void ExercisePlayer::setSource(const QString& source)
{
	if (!isPlaying() && !_score.isEmpty() && source!=_score.source)
	{
		_score.source = source;
		emit signalScoreChanged();
	}
}

void ExercisePlayer::stopSounds()
{
	if (_pMusic || _pDrums)
	{
		_pMetronome->setCompanion(Metronome::Companion());
		_pMusic.reset();
		_pDrums.reset();
	}
}

/// Also while playing, from the mixer: the music which was not prepared is heard as soon as it is at the right place
void ExercisePlayer::setMusic(bool state)
{
	_bMusic = state;
	if (state && !_pMusic && isPlaying())
	{
		startMusic();
		updateCompanion();
	}
	updateMusicVolume();
}

/// The music is read again from the place where it is: it is silent for a short time
void ExercisePlayer::setKey(int semitones)
{
	semitones = std::clamp(semitones, -SongMusic::MAX_KEY, int(SongMusic::MAX_KEY));
	if (semitones==_key)
	{
		return;
	}
	_key = semitones;
	if (_pMusic && isPlaying())
	{
		_pMetronome->setCompanion(Metronome::Companion());
		_pMusic.reset();
		startMusic();
		updateCompanion();
	}
}

void ExercisePlayer::setMusicVolume(double volume)
{
	_musicVolume = std::clamp(volume, 0., 1.);
	updateMusicVolume();
}

void ExercisePlayer::updateMusicVolume()
{
	if (_pMusic)
	{
		_pMusic->setVolume(_bMusic ? _musicVolume : 0);
	}
}

void ExercisePlayer::setSongDrumsVolume(double volume)
{
	_songDrumsVolume = std::clamp(volume, 0., 1.);
	if (_pMusic)
	{
		_pMusic->setDrumsVolume(_songDrumsVolume);
	}
}

void ExercisePlayer::stop()
{
	if (isPlaying())
	{
		_bStopped = true;
		finish();
	}
}

void ExercisePlayer::finish()
{
	_timer.stop();
	const bool bPlayed = _state==PLAYING;
	const int now = getNow();
	updateReport();
	_state = bPlayed && _bEngine ? FINISHED : READY; // First: the metronome sends a signal
	stopSounds();
	_metronome.restore();
	if (_state==FINISHED)
	{
		_take.begin = int(getTime(0, getFirstMoment()));
		_take.end = now;
		if (_passCount>0)
		{
			_take.end = std::min(now, int(getMeasureTime(getEndMeasure())));
		}

		// Stopped before the end: the last notes were not played
		const size_t noteCount = _score.getNotes().size();
		size_t played = _take.expected.size();
		if (_take.end>=now)
		{
			while (played>0 && _take.expected[played-1].time>now-ScoreMatcher::WINDOW) {--played;}
		}
		_take.expected.resize((played+noteCount-1)/noteCount*noteCount);
		for (size_t i=played; i<_take.expected.size(); ++i)
		{
			_take.expected[i].padType = Pad::UNKNOWN; // Not compared
		}
		_startedPasses = int(_take.expected.size()/noteCount);
		const bool bNote = std::any_of(_take.expected.begin(), _take.expected.end(), [](const ScoreMatcher::Expected& note) {return note.padType!=Pad::UNKNOWN;});
		if (played==0 || (_take.isPractice() && !bNote))
		{
			_take = ExerciseTake();
			_startedPasses = 0;
			_state = READY;
		}
		_take.force = _force;
		_take.bPrecise = _bPrecise;
		_take.bNoPedal = _bNoPedal;
		_take.bNoControl = _bNoControl;
		_take.missingSounds = _missingSounds;
		_take.bOneCrash = _bOneCrash;
		_report = _take.compare(_hits);
	}
	else
	{
		_take = ExerciseTake();
		_startedPasses = 0;
		_report = ScoreMatcher::Report();
	}
	emit signalStateChanged();
	emit signalReportChanged();
}

void ExercisePlayer::addPass()
{
	_take.expected.resize(_take.expected.size()+_score.getNotes().size());
	computeExpected(_startedPasses++);
}

/// Of a repetition which is started
void ExercisePlayer::computeExpected(int pass)
{
	const std::vector<Score::Note>& notes = _score.getNotes();
	const double begin = getFirstMoment();
	const double end = getLastMoment();
	for (size_t i=0; i<notes.size(); ++i)
	{
		const bool bPlayed = _take.contains(notes[i]);
		double time = getTime(pass, bPlayed ? notes[i].moment : std::clamp(notes[i].moment, begin, end));
		if (notes[i].bGrace && bPlayed)
		{
			time -= ScoreMatcher::GRACE_TIME;
		}
		_take.expected[pass*notes.size()+i] = ScoreMatcher::Expected{time, bPlayed ? notes[i].padType : int(Pad::UNKNOWN), notes[i].hiHat, notes[i].bGrace, notes[i].force,
				notes[i].roll>0 && bPlayed ? getTime(pass, std::min(notes[i].moment+notes[i].roll, end)) : 0, notes[i].sound};
	}
}

void ExercisePlayer::onBeat(qint64 time, int type)
{
	if (isPlaying() && MidiSession::getBeatType(type)==MidiSession::BEAT_MEASURE)
	{
		if ((type & MidiSession::BEAT_START)!=0)
		{
			_measures.clear();
		}
		else if (_measures.empty())
		{
			return;
		}
		_measures.push_back(getNow()+(time-PortMidiLibrary::now())/1e6+_metronomeDelay);

		// The sound may have stopped for a moment: the notes from the previous click are where they are really heard
		const int previous = std::max(0, int(_measures.size())-3); // From 0, without the count
		for (int pass=previous/getCycleLength(); pass<_startedPasses; ++pass)
		{
			computeExpected(pass);
			_bReportDirty = true;
		}
	}
}

void ExercisePlayer::onMidiIn(const MidiMessage& message)
{
	const MidiSession::Message raw = {int(message.getTimestamp()), int(message.getStatus()), message.getOriginalNote(), message.getValue(), QString()};
	if (message.isControllerMsg())
	{
		_controls[message.getStatus()<<8 | message.getOriginalNote()] = raw;
	}
	if (isPlaying() && _bEngine && _take.messages.size()<MAX_MESSAGES)
	{
		_take.messages.push_back(raw);
		_take.messages.back().time = std::max(raw.time, _take.messages.size()>1 ? _take.messages[_take.messages.size()-2].time : 0);
	}
}

void ExercisePlayer::onMessage(const MidiMessage& message)
{
	ScoreMatcher::Hit hit;
	if (isPlaying() && _bEngine && !_measures.empty() && ScoreMatcher::read(message, hit) && hit.time>=getMeasureTime(1)-ScoreMatcher::WINDOW // Not the hits of the count
		&& (!isGap(getMeasure(hit.time-ScoreMatcher::WINDOW)) || !isGap(getMeasure(hit.time+ScoreMatcher::WINDOW))))
	{
		_hits.push_back(hit);
		_bReportDirty = true;
	}
}

void ExercisePlayer::updateReport()
{
	_bReportDirty = false;
	if (_bEngine)
	{
		ScoreMatcher::Options options;
		options.force = _force;
		options.bPrecise = _bPrecise;
		options.bNoPedal = _bNoPedal;
		options.bNoControl = _bNoControl;
		options.missingSounds = _missingSounds;
		options.bOneCrash = _bOneCrash;
		options.begin = _measures.empty() ? options.begin : getMeasureTime(1);
		options.end = _measures.empty() || _passCount==0 ? options.end : getMeasureTime(getEndMeasure());
		_report = ScoreMatcher::compare(_take.expected, _hits, getNow(), options);
	}
}

void ExercisePlayer::setForceCheck(const ScoreMatcher::ForceCheck& check)
{
	if (check==_force)
	{
		return;
	}
	_force = check;
	if (_state==FINISHED)
	{
		_take.force = _force;
		_report = _take.compare(_hits);
		emit signalStateChanged();
		emit signalReportChanged();
	}
	else
	{
		_bReportDirty = true;
	}
}

void ExercisePlayer::setPreciseTime(bool state)
{
	if (state==_bPrecise)
	{
		return;
	}
	_bPrecise = state;
	if (_state==FINISHED)
	{
		_take.bPrecise = _bPrecise;
		_report = _take.compare(_hits);
		emit signalStateChanged();
		emit signalReportChanged();
	}
	else
	{
		_bReportDirty = true;
	}
}

void ExercisePlayer::setKit(bool bNoPedal, bool bNoControl, int missingSounds, bool bOneCrash)
{
	if (bNoPedal==_bNoPedal && bNoControl==_bNoControl && missingSounds==_missingSounds && bOneCrash==_bOneCrash)
	{
		return;
	}
	_bNoPedal = bNoPedal;
	_bNoControl = bNoControl;
	_missingSounds = missingSounds;
	_bOneCrash = bOneCrash;
	if (_state==FINISHED)
	{
		_take.bNoPedal = _bNoPedal;
		_take.bNoControl = _bNoControl;
		_take.missingSounds = _missingSounds;
		_take.bOneCrash = _bOneCrash;
		_report = _take.compare(_hits);
		emit signalStateChanged();
		emit signalReportChanged();
	}
	else
	{
		_bReportDirty = true;
	}
}

void ExercisePlayer::onTimeout()
{
	if (_measures.empty())
	{
		return;
	}

	// The notes of the next repetition are known before their first hit
	const int now = getNow();
	while ((_passCount==0 || _startedPasses<_passCount) && now>=getMeasureTime(1+_startedPasses*getCycleLength())-3*ScoreMatcher::WINDOW)
	{
		addPass();
		_bReportDirty = true;
	}
	if (_state==COUNTING && now>=getMeasureTime(1)-ScoreMatcher::WINDOW)
	{
		setState(PLAYING);
	}
	const Rhythm rhythm = createRhythm(getMeasure(now));
	if (std::abs(rhythm.bpm-_rhythm.bpm)>0.01 || rhythm.beatCount!=_rhythm.beatCount || rhythm.beatUnit!=_rhythm.beatUnit)
	{
		_rhythm = rhythm;
		emit signalRhythmChanged();
	}

	if (_passCount>0)
	{
		const double end = getMeasureTime(getEndMeasure());
		if (now>=end-CLICK_MARGIN && _metronome.isUsed() && _pMetronome->isRunning())
		{
			const State state = _state;
			_state = READY; // The end of the sound is not a stop from the user
			_pMetronome->setRunning(false);
			_state = state;
		}
		if (now>=end+2*ScoreMatcher::WINDOW)
		{
			finish();
			return;
		}
	}
	if (_bEngine && (_bReportDirty || (_report.counts[ScoreMatcher::PENDING]>0 && _state==PLAYING)))
	{
		updateReport();
		emit signalReportChanged();
	}
}

int ExercisePlayer::getMeasure(double now) const
{
	if (_measures.empty() || now<getMeasureTime(1))
	{
		return 0;
	}
	int measure = std::max(1, int(std::upper_bound(_measures.begin(), _measures.end(), now)-_measures.begin())-1);
	while (now>=getMeasureTime(measure+1)) {++measure;} // The click is late
	return measure;
}

ExercisePlayer::Position ExercisePlayer::getPosition() const
{
	if (!isPlaying())
	{
		return Position{0, 0, 0};
	}

	const double now = getNow();
	const double start = getMeasureTime(1);
	if (_measures.empty() || now<start)
	{
		const int beatCount = _score.getMeasures()[getScoreMeasure(0)].beatCount;
		const double beat = _countDuration/beatCount;
		return Position{_measures.empty() ? beatCount : std::clamp(int(std::ceil((start-now)/beat)), 1, beatCount), 0, std::max(0., getFirstMoment())};
	}

	const int measure = getMeasure(now);
	const int pass = (measure-1)/getCycleLength();
	if (_passCount>0 && measure>=getEndMeasure())
	{
		return Position{0, _passCount-1, std::min(_score.getLength(), getLastMoment())};
	}
	if (isGap(measure)) // As the first count
	{
		const int beatCount = _score.getMeasures()[getScoreMeasure(0)].beatCount*(getCycleLength()-(measure-1)%getCycleLength());
		const double next = getMeasureTime(1+(pass+1)*getCycleLength());
		const double beat = _countDuration/_score.getMeasures()[getScoreMeasure(0)].beatCount;
		return Position{std::clamp(int(std::ceil((next-now)/beat)), 1, beatCount), pass+1, std::max(0., getFirstMoment())};
	}
	const Score::Measure& scoreMeasure = _score.getMeasures()[getScoreMeasure(measure)];
	const double time = getMeasureTime(measure);
	return Position{0, pass, std::max(0., scoreMeasure.begin+(now-time)/(getMeasureTime(measure+1)-time)*scoreMeasure.length)};
}

double ExercisePlayer::getSongTime() const
{
	return toSongTime(_score, getPosition().moment);
}

double ExercisePlayer::toSongTime(const Score& score, double moment)
{
	const Score::Song& song = score.getSong();
	if (song.isEmpty() || score.isEmpty())
	{
		return -1;
	}
	const size_t index = size_t(score.findMeasure(moment));
	const Score::Measure& measure = score.getMeasures()[index];
	const double part = measure.length>0 ? std::clamp((moment-measure.begin)/measure.length, 0., 1.) : 0;
	return song.times[index]+part*(song.times[index+1]-song.times[index]);
}

std::vector<ScoreMatcher::Result> ExercisePlayer::getLastResults() const
{
	const size_t count = _score.getNotes().size();
	if (_startedPasses==0 || _report.notes.size()<count)
	{
		return std::vector<ScoreMatcher::Result>();
	}
	const size_t passes = _report.notes.size()/count;
	std::vector<ScoreMatcher::Result> results(_report.notes.begin()+(passes-1)*count, _report.notes.end());
	if (passes>1 && isPlaying())
	{
		for (size_t i=0; i<count; ++i) // The last repetition stays visible until the notes are played again
		{
			if (results[i].status==ScoreMatcher::PENDING)
			{
				results[i] = _report.notes[(passes-2)*count+i];
			}
		}
	}
	return results;
}

std::vector<ExercisePlayer::RestHit> ExercisePlayer::getLastRestHits() const
{
	std::vector<RestHit> hits;
	if (_startedPasses==0 || _report.restHits.empty())
	{
		return hits;
	}
	const bool bLive = isPlaying();
	const double begin = bLive ? getTime(0, getFirstMoment()) : _take.begin;
	const int last = _startedPasses-1;
	const double now = bLive ? getNow() : 0;
	for (int hit : _report.restHits)
	{
		int pass = 0;
		const double moment = _take.getMoment(_hits[hit].time-begin, &pass);
		if (pass==last || (bLive && pass==last-1 && now<getTime(last, moment))) // Until this moment is played again
		{
			hits.push_back(RestHit{moment, hit});
		}
	}
	return hits;
}
