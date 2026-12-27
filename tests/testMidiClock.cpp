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
#include "Test.h"
#include "Bench.h"
#include "FakeAudioOutput.h"
#include "Metronome.h"
#include "MidiClock.h"
#include "MidiSession.h"
#include "PortMidiLibrary.h"

#include <QtCore/QElapsedTimer>
#include <QtWidgets/QApplication>

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <vector>

typedef std::vector<int> Types;

static const int RATE = 48000;
static const double MS = 1e6;

/**
 * Another device that sends its clock, and the sound of the metronome. The samples are computed long before they are heard.
 */
class ClockBench
{
public:
	explicit ClockBench(const Rhythm& rhythm=Rhythm()): jitter(0), now(1e12), _nextTick(now), _tickLength(0), _random(1)
	{
		_renderer.setRhythm(rhythm);
	}

	void setTempo(double bpm) {_tickLength = 60e9/bpm/MidiClock::TICKS_PER_QUARTER;}

	/// Sent with the next tick
	void send(int status, int data1=0, int data2=0) {_pending.push_back({status, data1, data2});}

	/// @param tickCount The clock goes on
	void run(int tickCount)
	{
		const double LATENCY = 55*MS;
		const int BLOCK = 480;
		const int end = int(ticks.size())+tickCount;
		std::vector<float> samples(BLOCK);
		while (int(ticks.size())<end)
		{
			while (_nextTick<=now && int(ticks.size())<end)
			{
				for (const std::vector<int>& message : _pending)
				{
					clock.process(message[0], message[1], message[2], (long long)(_nextTick));
				}
				_pending.clear();
				_random = _random*1103515245+12345;
				const double delay = jitter*MS*double((_random>>16)%1000)/1000;
				clock.process(MidiClock::TICK, 0, 0, (long long)(std::floor((_nextTick+delay)/MS)*MS)); // Dated in ms by PortMidi
				ticks.push_back(_nextTick);
				_nextTick += _tickLength;
			}
			const long long time = (long long)(now+LATENCY);
			_renderer.render(samples.data(), BLOCK, RATE, [&](int offset, int type)
			{
				clicks.push_back(time+offset*1e9/RATE);
				types.push_back(type);
			}, clock, time);
			now += BLOCK*1e9/RATE;
		}
	}

	/// @return Distance between a click and the closest real tick that has a click, in ms
	double getError(size_t click, int firstTick, int length) const
	{
		double error = 1e9;
		for (size_t i=firstTick; i<ticks.size(); i+=length)
		{
			error = std::abs(clicks[click]-ticks[i])<std::abs(error)*MS ? (clicks[click]-ticks[i])/MS : error;
		}
		return error;
	}

	MidiClock			clock;
	double				jitter;	///< In ms
	double				now;
	std::vector<double>	ticks;	///< Real times
	std::vector<double>	clicks;
	Types				types;

private:
	MetronomeRenderer	_renderer;
	double				_nextTick;
	double				_tickLength;
	unsigned int		_random;
	std::vector<std::vector<int>> _pending;
};

static Rhythm createRhythm(int beatCount, int beatUnit, int subdivision=1)
{
	Rhythm rhythm;
	rhythm.beatCount = beatCount;
	rhythm.beatUnit = beatUnit;
	ClickPattern pattern = rhythm.getDefaultPattern();
	pattern.setDivision(subdivision);
	rhythm.pattern = pattern.toString();
	return rhythm;
}

TEST(clock, "the clicks follow the clock of another device")
{
	for (double bpm : {40., 97.3, 120., 240.})
	{
		ClockBench bench;
		bench.jitter = 2;
		bench.setTempo(bpm);
		bench.run(48); // Many devices always send their clock
		CHECK(bench.clicks.empty());
		bench.send(MidiClock::START);
		bench.run(24*32+12);
		CHECK(std::abs(bench.clock.getTempo()-bpm)<0.005*bpm);

		// The first beat is already in the past when its message arrives
		CHECK_EQUAL(int(bench.types.size()), 32);
		CHECK_EQUAL(Types(bench.types.begin(), bench.types.begin()+5), (Types{1, 1, 1, 0, 1}));
		double minimum = 1e9;
		double maximum = -1e9;
		for (size_t i=0; i<bench.clicks.size() && i<31; ++i)
		{
			const double error = bench.getError(i, 48, 24);
			minimum = std::min(minimum, error);
			maximum = std::max(maximum, error);
		}
		CHECK(minimum>-1.5);
		CHECK(maximum<3); // With the delay of the messages, 1 ms on average
		for (size_t i=8; i<30; ++i)
		{
			CHECK(std::abs(bench.clicks[i+1]-bench.clicks[i]-60e9/bpm)<1.5*MS);
		}
	}
}

TEST(clock, "the device changes its tempo")
{
	ClockBench bench;
	bench.jitter = 1;
	bench.setTempo(120);
	bench.send(MidiClock::START); // Without any clock before
	bench.run(24*8);
	bench.setTempo(150);
	bench.run(24*8+12);
	CHECK(std::abs(bench.clock.getTempo()-150)<1);
	for (size_t i=1; i<15; ++i)
	{
		CHECK(std::abs(bench.getError(i, 0, 24))<(i==7 || i==8 ? 12 : 3)); // The first beats after the change
	}
	CHECK_EQUAL(int(bench.clicks.size()), 16);

	// Slowly
	ClockBench slow;
	slow.setTempo(100);
	slow.send(MidiClock::START);
	slow.run(48);
	for (int i=0; i<24*8; ++i)
	{
		slow.setTempo(100+i*20./(24*8));
		slow.run(1);
	}
	slow.run(12);
	for (size_t i=1; i<8; ++i)
	{
		CHECK(std::abs(slow.getError(i, 0, 24))<6);
	}
}

TEST(clock, "time signatures and clicks between the beats")
{
	const struct {Rhythm rhythm; Types types; int length;} cases[] = {
		{createRhythm(3, 4, 2), {0, 2, 1, 2, 1, 2}, 12},
		{createRhythm(4, 4, 3), {0, 2, 2, 1, 2, 2, 1, 2, 2, 1, 2, 2}, 8},
		{createRhythm(6, 8, 1), {0, 2, 2, 1, 2, 2}, 12},
		{createRhythm(7, 8, 4), {0, 2, 2, 2, 2, 2, 2, 2, 1, 2, 2, 2, 2, 2, 2, 2, 1, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2}, 3}};
	for (const auto& item : cases)
	{
		ClockBench bench(item.rhythm);
		bench.setTempo(120);
		bench.run(24);
		bench.send(MidiClock::START);
		bench.run(24*20);
		const size_t measure = item.types.size();
		int errorCount = 0;
		size_t first = 0; // Clicks missing at the beginning
		while (first<measure && bench.getError(0, int(24+first*item.length), 100000)>5)
		{
			++first;
		}
		for (size_t i=0; i<bench.types.size() && bench.clicks[i]<=bench.ticks.back()+MS; ++i) // The last ones are in the future
		{
			errorCount += bench.types[i]!=item.types[(i+first)%measure] || std::abs(bench.getError(i, 24, item.length))>(i==0 ? 15 : 1.5); // The first one can be a bit late
		}
		CHECK_EQUAL(errorCount, 0);
		CHECK(first>=1 && (first-1)*item.length<=4); // 55 ms are 2.6 ticks
	}
}

TEST(clock, "clicks between two ticks")
{
	Rhythm rhythm = createRhythm(3, 16, 4); // 1.5 tick
	ClockBench bench(rhythm);
	bench.setTempo(120);
	bench.run(24);
	bench.send(MidiClock::START);
	bench.run(24*8);
	CHECK(bench.clicks.size()>100);
	for (size_t i=2; i<bench.clicks.size(); ++i)
	{
		CHECK(std::abs(bench.clicks[i]-bench.clicks[i-1]-31.25*MS)<0.5*MS);
	}

	// Mixed beats: 24, 8, 8, 8, 12 and 12 ticks
	rhythm = createRhythm(3, 4);
	rhythm.pattern = "A(BCC)(BC)";
	ClockBench mixed(rhythm);
	mixed.setTempo(120);
	mixed.run(24);
	mixed.send(MidiClock::START);
	mixed.run(24*7);
	std::vector<int> durations;
	for (size_t i=1; i<9; ++i)
	{
		durations.push_back(int((mixed.clicks[i]-mixed.clicks[i-1])/(500*MS/24)+0.5));
	}
	CHECK_EQUAL(durations, (std::vector<int>{8, 8, 8, 12, 12, 24, 8, 8}));
}

TEST(clock, "silent measures")
{
	Rhythm rhythm = createRhythm(2, 4);
	rhythm.muting.mode = MeasureMuting::REGULAR;
	rhythm.muting.playedCount = 1;
	rhythm.muting.mutedCount = 2;
	const int SILENT = MidiSession::BEAT_SILENT;
	ClockBench bench(rhythm);
	bench.setTempo(120);
	bench.run(24);
	bench.send(MidiClock::START);
	bench.run(24*7+12);
	CHECK_EQUAL(bench.types, (Types{1, SILENT, SILENT+1, SILENT, SILENT+1, 0, 1})); // The first beat can't be played

	// The first measure is always played, also in the middle of the song
	bench.send(MidiClock::STOP);
	bench.run(10);
	bench.send(MidiClock::SONG_POSITION, 8*4, 0); // Measure 5
	bench.send(MidiClock::CONTINUE);
	bench.types.clear();
	bench.run(24*3+12);
	CHECK_EQUAL(bench.types, (Types{1, SILENT, SILENT+1}));
}

TEST(clock, "stop, continue and position in the song")
{
	ClockBench bench;
	bench.setTempo(120);
	bench.send(MidiClock::START);
	bench.run(24*2+12); // Clicks 1 and 2
	bench.send(MidiClock::STOP);
	bench.run(50);
	CHECK_EQUAL(bench.types, (Types{1, 1}));
	bench.send(MidiClock::CONTINUE);
	bench.run(24*2); // From 2.5 beats to 4.5
	CHECK_EQUAL(bench.types, (Types{1, 1, 1, 0}));

	// The device goes to the third beat of the measure 10: 38 quarter notes, 152 sixteenth notes
	bench.send(MidiClock::STOP);
	bench.run(10);
	bench.send(MidiClock::SONG_POSITION, 152 & 0x7F, 152>>7);
	bench.send(MidiClock::CONTINUE);
	bench.types.clear();
	bench.run(24*3+12);
	CHECK_EQUAL(bench.types, (Types{1, 0, 1}));

	// Loop without a stop
	bench.send(MidiClock::SONG_POSITION, 12, 0);
	bench.types.clear();
	bench.run(24*2+12);
	CHECK_EQUAL(bench.types, (Types{0, 1}));
}

TEST(clock, "the metronome with a midi clock")
{
	FakeAudioOutput::Installer installer;
	Metronome metronome;
	std::vector<bool> states;
	std::vector<double> tempos;
	std::vector<qint64> beats;
	QObject::connect(&metronome, &Metronome::signalRunning, [&](bool state) {states.push_back(state);});
	QObject::connect(&metronome, &Metronome::signalTempo, [&](double tempo) {tempos.push_back(tempo);});
	QObject::connect(&metronome, &Metronome::signalBeat, [&](qint64 time, int) {beats.push_back(time);});
	metronome.setClockMode(true);
	CHECK(FakeAudioOutput::pInstance.load()!=nullptr); // Ready
	CHECK(!metronome.isRunning());
	metronome.setRunning(true); // Nothing is received
	CHECK(!metronome.isRunning());
	states.clear();

	const long long LENGTH = 20833333; // 120 bpm
	long long time = PortMidiLibrary::now()-26*LENGTH;
	const auto sendTicks = [&](int count)
	{
		for (int i=0; i<count; ++i, time+=LENGTH)
		{
			metronome.onClock(MidiClock::TICK, 0, 0, time);
		}
	};
	sendTicks(26);
	CHECK(!metronome.isRunning());
	CHECK(!tempos.empty() && std::abs(tempos.back()-120)<0.1);
	metronome.onClock(MidiClock::START, 0, 0, time);
	sendTicks(1);
	CHECK(metronome.isRunning());
	sendTicks(24);
	CHECK_EQUAL(states, (std::vector<bool>{true}));

	FakeAudioOutput::pInstance.load()->play(RATE, time); // The last tick was on the beat 1
	QApplication::processEvents();
	CHECK_EQUAL(int(beats.size()), 2);
	CHECK(std::abs(beats[1]-beats[0]-500000000)<100000);
	CHECK(std::abs(beats[0]-(time-LENGTH+24*LENGTH))<100000);

	// Started again by the device while it is playing
	metronome.onClock(MidiClock::START, 0, 0, time);
	CHECK(metronome.isRunning());

	// The cable is unplugged
	QElapsedTimer timer;
	timer.start();
	while (metronome.isRunning() && timer.elapsed()<3000)
	{
		QApplication::processEvents(QEventLoop::AllEvents, 10);
	}
	CHECK(timer.elapsed()>200 && timer.elapsed()<1500);
	CHECK_EQUAL(tempos.back(), 0.);
	CHECK_EQUAL(states, (std::vector<bool>{true, false}));

	// Started by hand: the device only sends its tempo
	time = PortMidiLibrary::now()-10*LENGTH;
	sendTicks(10);
	CHECK(!metronome.isRunning());
	metronome.setRunning(true);
	CHECK(metronome.isRunning());
	metronome.setRunning(false);
	CHECK(!metronome.isRunning());
	sendTicks(1);
	CHECK(!metronome.isRunning());

	metronome.setClockMode(false);
	metronome.setRunning(true);
	CHECK(metronome.isRunning());
	metronome.onClock(MidiClock::STOP, 0, 0, time); // Not used anymore
	CHECK(metronome.isRunning());
}
