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
#include "Metronome.h"
#include "MidiSession.h"
#include "PortMidiLibrary.h"

#include <algorithm>
#include <chrono>
#include <cmath>

int Rhythm::getBeatType(int beat) const
{
	if (beat==0)
	{
		return MidiSession::BEAT_MEASURE;
	}
	if (beatUnit<8)
	{
		return MidiSession::BEAT_STRONG;
	}

	// Eighth notes: groups of 3 (6/8, 9/8, 12/8), or groups of 2 and a last group of 3 (5/8, 7/8)
	const bool bGroup = beatCount%3==0 ? beat%3==0 : beat%2==0 && (beatCount%2==0 || beat<=beatCount-3);
	return bGroup ? MidiSession::BEAT_STRONG : MidiSession::BEAT_WEAK;
}

ClickPattern Rhythm::getDefaultPattern() const
{
	ClickPattern result;
	for (int beat=0; beat<beatCount; ++beat)
	{
		result.beats.push_back(std::string(1, "ABC"[getBeatType(beat)]));
	}
	return result;
}

ClickPattern Rhythm::getPattern() const
{
	ClickPattern result;
	if (!ClickPattern::parse(pattern, result))
	{
		return getDefaultPattern();
	}
	result.setBeatCount(beatCount);
	return result;
}

std::vector<Rhythm::Click> Rhythm::getClicks() const
{
	std::vector<Click> clicks;
	const ClickPattern clickPattern = getPattern();
	for (int beat=0; beat<beatCount; ++beat)
	{
		const std::string& sounds = clickPattern.beats[beat];
		for (size_t i=0; i<sounds.size(); ++i)
		{
			const int sound = sounds[i]=='.' ? -1 : sounds[i]-'A';
			clicks.push_back(Click{beat+double(i)/sounds.size(), sound, i==0 ? getBeatType(beat) : int(MidiSession::BEAT_WEAK)});
		}
	}
	return clicks;
}

MetronomeRenderer::MetronomeRenderer():
	_program(Rhythm()),
	_clicks(1, Rhythm().getClicks()),
	_measure(_clicks.front()),
	_measureIndex(0),
	_nextClick(0),
	_wait(START_WAIT),
	_startCount(0),
	_nextPosition(0),
	_sampleCount(0)
{
}

void MetronomeRenderer::setProgram(const RhythmProgram& program)
{
	const double EPSILON = 1e-6;
	_program = program;
	_clicks.clear();
	for (const Rhythm& rhythm : _program.measures) {_clicks.push_back(rhythm.getClicks());}
	const size_t index = _program.find(_measureIndex);
	const Rhythm rhythm = _program.measures[index];
	const std::vector<Rhythm::Click> measure = _clicks[index];
	if (rhythm.beatCount!=_rhythm.beatCount || rhythm.beatUnit!=_rhythm.beatUnit)
	{
		_nextClick = 0;
		_muter.restart();
	}
	else
	{
		// The same click if it still exists, otherwise the next beat of the same measure
		const auto find = [&measure, EPSILON](double position)
		{
			return int(std::find_if(measure.begin(), measure.end(), [=](const Rhythm::Click& click) {return std::abs(click.position-position)<EPSILON;})-measure.begin());
		};
		const double position = _measure[_nextClick].position;
		_nextClick = find(position);
		if (_nextClick==int(measure.size()))
		{
			const double beat = std::ceil(position);
			_wait += (beat-position)*_rhythm.getBeatLength();
			const bool bNextMeasure = int(beat)>=rhythm.beatCount;
			_measureIndex += bNextMeasure;
			_nextClick = bNextMeasure ? 0 : find(beat);
			if (bNextMeasure)
			{
				changeRhythm(_program.find(_measureIndex));
				return;
			}
		}
	}
	changeRhythm(index);
}

void MetronomeRenderer::changeRhythm(size_t index)
{
	_rhythm = _program.measures[index];
	_measure = _clicks[index];
	_muter.setMuting(_rhythm.muting);
}

std::pair<MetronomeRenderer::Sound, int> MetronomeRenderer::play(const Rhythm::Click& click, long long measure)
{
	const bool bMuted = _muter.isMuted(measure);
	return std::make_pair(Sound{bMuted ? -1 : click.sound, 0}, click.type|(bMuted ? int(MidiSession::BEAT_SILENT) : 0));
}

void MetronomeRenderer::render(float* pSamples, int count, int rate, const ClickHandler& clickHandler)
{
	// The time is never rounded, otherwise the tempo would be a bit wrong
	NewSounds newSounds;
	while (_wait*rate+0.5<count) // Rounded to the nearest sample
	{
		const Rhythm::Click click = _measure[_nextClick];
		const int offset = std::max(0, int(_wait*rate+0.5));
		const std::pair<Sound, int> sound = play(click, _measureIndex);
		newSounds.push_back(std::make_pair(offset, sound.first));
		clickHandler(offset, sound.second);
		_nextClick = (_nextClick+1)%int(_measure.size());
		_measureIndex += _nextClick==0;
		const double nextPosition = _nextClick==0 ? _rhythm.beatCount : _measure[_nextClick].position;
		_wait += (nextPosition-click.position)*_rhythm.getBeatLength();
		if (_nextClick==0 && _program.measures.size()>1)
		{
			changeRhythm(_program.find(_measureIndex));
		}
	}
	_wait -= double(count)/rate;
	_sampleCount += count;
	mix(pSamples, count, rate, newSounds);
}

void MetronomeRenderer::render(float* pSamples, int count, int rate, const ClickHandler& clickHandler, const MidiClock& clock, long long time)
{
	const long long MAX_LATE = 15000000; // Small correction of the clock. After that, no sound is better than a wrong one
	const double EPSILON = 0.01; // Far less than the distance between two clicks

	if (_startCount!=clock.getStartCount())
	{
		_startCount = clock.getStartCount();
		_nextPosition = clock.getStartPosition();
		_muter.restart();
	}

	NewSounds newSounds;
	const double beatLength = MidiClock::TICKS_PER_QUARTER*4./_rhythm.beatUnit;
	const double measureLength = beatLength*_rhythm.beatCount;
	while (true)
	{
		double measureStart = std::floor(_nextPosition/measureLength)*measureLength;
		auto itClick = std::find_if(_measure.begin(), _measure.end(), [&](const Rhythm::Click& click)
		{
			return measureStart+click.position*beatLength>=_nextPosition-EPSILON;
		});
		if (itClick==_measure.end())
		{
			itClick = _measure.begin();
			measureStart += measureLength;
		}

		const double position = measureStart+itClick->position*beatLength;
		long long clickTime = 0;
		if (!clock.getTime(position, clickTime))
		{
			break;
		}
		const int offset = int(std::floor(double(clickTime-time)*rate/1e9+0.5));
		if (offset>=count)
		{
			break;
		}
		_nextPosition = position+2*EPSILON;
		if (time-clickTime<=MAX_LATE)
		{
			const std::pair<Sound, int> sound = play(*itClick, std::llround(measureStart/measureLength));
			newSounds.push_back(std::make_pair(std::max(0, offset), sound.first));
			clickHandler(std::max(0, offset), sound.second);
		}
	}
	mix(pSamples, count, rate, newSounds);
}

void MetronomeRenderer::mix(float* pSamples, int count, int rate, NewSounds& rNewSounds)
{
	std::fill(pSamples, pSamples+count, 0.f);
	for (const Sound& sound : _playing)
	{
		rNewSounds.push_back(std::make_pair(0, sound));
	}

	_playing.clear();
	const double volume = !_rhythm.bSound || _rhythm.volume<=Rhythm::MIN_VOLUME ? 0 : 0.7*std::pow(10., _rhythm.volume/20.); // Several clicks can be mixed
	for (std::pair<int, Sound>& rItem : rNewSounds)
	{
		Sound& rSound = rItem.second;
		const int length = rSound.sound<0 ? 0 : _sounds.getLength(rSound.sound, rate);
		for (int i=rItem.first; i<count && rSound.position<length; ++i, ++rSound.position)
		{
			pSamples[i] += float(volume*_sounds.getSample(rSound.sound, rSound.position, rate));
		}
		if (rSound.position<length)
		{
			_playing.push_back(rSound);
		}
	}
	for (int i=0; i<count; ++i)
	{
		pSamples[i] = std::min(1.f, std::max(-1.f, pSamples[i]));
	}
}

Metronome::Metronome(QObject* pParent): QObject(pParent),
	_bRunning(false),
	_bClockMode(false),
	_bFirstBeat(false),
	_tempo(0),
	_program(_rhythm),
	_run(0),
	_companionPosition(0),
	_bCompanionPosition(false)
{
	_clockTimer.setInterval(100);
	connect(&_clockTimer, SIGNAL(timeout()), this, SLOT(updateClock()));
}

Metronome::~Metronome()
{
	closeOutput();
	_closings.clear(); // Waits for the end: the outputs use this object
}

void Metronome::changeOutput()
{
	if (_pOutput)
	{
		closeOutput();
		_bFirstBeat = _bRunning;
		if (_bRunning)
		{
			emit signalOutputChanged(); // Nothing is played now
		}
		openOutput();
	}
}

void Metronome::closeOutput()
{
	{
		std::lock_guard<std::mutex> lock(_mutex);
		++_run;
	}
	if (_pOutput)
	{
		_closings.erase(std::remove_if(_closings.begin(), _closings.end(), [](const std::future<void>& closing)
		{
			return closing.wait_for(std::chrono::seconds(0))==std::future_status::ready;
		}), _closings.end());
		_closings.push_back(std::async(std::launch::async, [pOutput = std::shared_ptr<AudioOutput>(std::move(_pOutput))]() mutable {pOutput.reset();}));
	}
}

void Metronome::setRhythm(const Rhythm& rhythm)
{
	_userRhythm = rhythm;
	updateRhythm();
	emit signalRhythmChanged();
}

void Metronome::lend(const Borrower& borrower)
{
	_borrower = borrower;
	updateRhythm();
}

void Metronome::updateRhythm()
{
	Rhythm rhythm = _userRhythm;
	rhythm.bSound = rhythm.bSound || _bSoundForced;
	const RhythmProgram program = _borrower ? _borrower(rhythm) : RhythmProgram(rhythm);
	_rhythm = program.measures.front();
	std::lock_guard<std::mutex> lock(_mutex);
	_program = program;
	_renderer.setProgram(program);
}

void Metronome::setSoundForced(bool state)
{
	if (_bSoundForced!=state)
	{
		_bSoundForced = state;
		updateRhythm();
	}
}

void Metronome::setSounds(const MetronomeSounds& sounds)
{
	_sounds = sounds;
	std::lock_guard<std::mutex> lock(_mutex);
	_renderer.setSounds(sounds);
}

void Metronome::setCompanion(const Companion& companion)
{
	Companion previous = companion; // Destroyed after the lock
	std::lock_guard<std::mutex> lock(_mutex);
	std::swap(_companion, previous);
}

void Metronome::resetRenderer()
{
	_renderer = MetronomeRenderer();
	_renderer.setProgram(_program);
	_renderer.setSounds(_sounds);
}

void Metronome::setRunning(bool state)
{
	if (_bClockMode)
	{
		const long long now = PortMidiLibrary::now();
		{
			std::lock_guard<std::mutex> lock(_mutex);
			if (!state || (!_clock.isRunning() && _clock.isReceiving(now)))
			{
				_clock.process(state ? MidiClock::START : MidiClock::STOP, 0, 0, now);
			}
		}
		updateClock();
		emit signalRunning(_bRunning); // Nothing is received: the button must not stay down
		return;
	}

	if (state==_bRunning)
	{
		return;
	}
	_bRunning = state;
	_bFirstBeat = state;
	if (state)
	{
		openOutput();
	}
	else
	{
		closeOutput();
	}
	emit signalRunning(state);
}

void Metronome::setClockMode(bool state)
{
	if (state==_bClockMode)
	{
		return;
	}
	setRunning(false);
	closeOutput();
	_bClockMode = state;
	resetClock();
	if (state)
	{
		openOutput();
		_clockTimer.start();
	}
	else
	{
		_clockTimer.stop();
	}
}

void Metronome::resetClock()
{
	{
		std::lock_guard<std::mutex> lock(_mutex);
		_clock = MidiClock();
		resetRenderer();
	}
	updateClock();
}

void Metronome::onClock(int status, int data1, int data2, qint64 time)
{
	if (_bClockMode)
	{
		{
			std::lock_guard<std::mutex> lock(_mutex);
			_clock.process(status, data1, data2, time);
		}
		updateClock();
	}
}

void Metronome::updateClock()
{
	const long long now = PortMidiLibrary::now();
	bool bRunning = false;
	double tempo = 0;
	{
		std::lock_guard<std::mutex> lock(_mutex);
		const bool bReceiving = _clock.isReceiving(now);
		if (_clock.isRunning() && _bRunning && !bReceiving)
		{
			_clock.process(MidiClock::STOP, 0, 0, now); // Unplugged
		}
		bRunning = _clock.isRunning() && (bReceiving || _bRunning);
		tempo = bReceiving ? _clock.getTempo() : 0;
	}

	if (std::abs(tempo-_tempo)>=0.05 || (tempo==0)!=(_tempo==0))
	{
		_tempo = tempo;
		emit signalTempo(tempo);
	}
	if (_bClockMode && bRunning!=_bRunning)
	{
		_bRunning = bRunning;
		_bFirstBeat = bRunning;
		if (bRunning && !_pOutput)
		{
			openOutput(); // Second try after an error
		}
		emit signalRunning(bRunning);
	}
}

void Metronome::openOutput()
{
	_pOutput = AudioOutput::create();
	int run = 0;
	{
		std::lock_guard<std::mutex> lock(_mutex);
		run = ++_run;
		resetRenderer();
	}
	_pOutput->setMonoPair(_pair);
	_pOutput->setStereoRender([this, run](const AudioOutput::Pairs& pairs, int count, int)
	{
		std::lock_guard<std::mutex> lock(_mutex);
		if (run==_run && _bCompanionPosition && _companion)
		{
			_companion(pairs, count, _companionPosition);
		}
	});
	_pOutput->start([this, run](float* pSamples, int count, int rate, long long time)
	{
		std::lock_guard<std::mutex> lock(_mutex);
		_bCompanionPosition = false;
		if (run!=_run)
		{
			std::fill(pSamples, pSamples+count, 0.f);
			return;
		}
		const MetronomeRenderer::ClickHandler clickHandler = [this, run, rate, time](int offset, int type)
		{
			const qint64 clickTime = time+qint64(offset)*1000000000/rate;
			QMetaObject::invokeMethod(this, [this, run, clickTime, type]()
			{
				if (run==_run)
				{
					emit signalBeat(clickTime, type|(_bFirstBeat ? int(MidiSession::BEAT_START) : 0));
					_bFirstBeat = false;
				}
			}, Qt::QueuedConnection);
		};
		if (_bClockMode)
		{
			_renderer.render(pSamples, count, rate, clickHandler, _clock, time);
		}
		else
		{
			_companionPosition = _renderer.getPosition(rate);
			_bCompanionPosition = rate==AudioOutput::RATE;
			_renderer.render(pSamples, count, rate, clickHandler);
		}
		if (_filter)
		{
			_filter(pSamples, count);
		}
	},
	[this, run](const std::string& error)
	{
		const QString text = QString::fromStdString(error);
		QMetaObject::invokeMethod(this, [this, run, text]()
		{
			if (run==_run)
			{
				setRunning(false);
				closeOutput();
				emit signalError(tr("The metronome can't play its sound: %1").arg(text));
			}
		}, Qt::QueuedConnection);
	});
}
