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
#include "AudioOutput.h"
#include "FakeAudioOutput.h"
#include "Metronome.h"
#include "TapTempo.h"
#include "MidiSession.h"

#include <QtCore/QElapsedTimer>
#include <QtCore/QDataStream>
#include <QtCore/QFile>
#include <QtCore/QTemporaryDir>
#include <QtWidgets/QApplication>

#include <algorithm>
#include <cmath>
#include <vector>

typedef std::vector<int> Types;

static const int RATE = 48000;

struct RenderedClick
{
	long long sample;
	int type;
};

/**
 * Renders the sound in blocks and keeps all the clicks.
 */
class Recorder
{
public:
	Recorder(): time(0) {}

	void render(double duration, int blockSize=480)
	{
		const long long end = time+(long long)(duration*RATE+0.5);
		std::vector<float> block(blockSize);
		while (time<end)
		{
			const int count = int(std::min<long long>(blockSize, end-time));
			renderer.render(block.data(), count, RATE, [this](int offset, int type) {clicks.push_back(RenderedClick{time+offset, type});});
			samples.insert(samples.end(), block.begin(), block.begin()+count);
			time += count;
		}
	}

	Types getTypes() const
	{
		Types types;
		for (const RenderedClick& click : clicks)
		{
			types.push_back(click.type);
		}
		return types;
	}

	float getPeak(size_t click) const
	{
		float peak = 0;
		for (size_t i=0; i<size_t(RATE/50); ++i)
		{
			peak = std::max(peak, std::abs(samples[size_t(clicks[click].sample)+i]));
		}
		return peak;
	}

	MetronomeRenderer			renderer;
	long long					time;
	std::vector<RenderedClick>	clicks;
	std::vector<float>			samples;
};

static Rhythm createRhythm(double bpm, int beatCount=4, int beatUnit=4, int subdivision=1)
{
	Rhythm rhythm;
	rhythm.bpm = bpm;
	rhythm.beatCount = beatCount;
	rhythm.beatUnit = beatUnit;
	ClickPattern pattern = rhythm.getDefaultPattern();
	pattern.setDivision(subdivision);
	rhythm.pattern = pattern.toString();
	return rhythm;
}

TEST(metronome, "the tempo does not drift")
{
	for (int bpm : {30, 133, 300})
	{
		Recorder recorder;
		recorder.renderer.setRhythm(createRhythm(bpm, 4, 4, 3));
		recorder.render(300, 441); // 5 minutes
		const double length = 60.*RATE/bpm/3;
		CHECK_EQUAL(int(recorder.clicks.size()), int(std::ceil((300-0.1)*bpm*3/60)));
		double error = 0;
		for (size_t i=0; i<recorder.clicks.size(); ++i)
		{
			error = std::max(error, std::abs(recorder.clicks[i].sample-(0.1*RATE+i*length)));
		}
		CHECK(error<=1.01); // One sample is 0.02 ms
	}
}

TEST(metronome, "the size of the blocks does not change the sound")
{
	Recorder reference;
	reference.renderer.setRhythm(createRhythm(300, 4, 4, 4));
	reference.render(3.04, 4*RATE);
	for (int blockSize : {64, 441, 1056})
	{
		Recorder recorder;
		recorder.renderer.setRhythm(createRhythm(300, 4, 4, 4));
		recorder.render(3.04, blockSize);
		CHECK_EQUAL(recorder.samples.size(), reference.samples.size());
		CHECK_EQUAL(recorder.clicks.size(), reference.clicks.size());
		int differentCount = 0;
		for (size_t i=0; i<recorder.clicks.size(); ++i)
		{
			differentCount += std::abs(recorder.clicks[i].sample-reference.clicks[i].sample)>1 || std::abs(recorder.getPeak(i)-reference.getPeak(i))>0.02;
		}
		CHECK_EQUAL(differentCount, 0);
	}
}

TEST(metronome, "accents of the time signatures")
{
	const struct {Rhythm rhythm; Types types;} cases[] = {
		{createRhythm(120, 4, 4), {0, 1, 1, 1}},
		{createRhythm(120, 3, 4, 2), {0, 2, 1, 2, 1, 2}},
		{createRhythm(120, 2, 4, 3), {0, 2, 2, 1, 2, 2}},
		{createRhythm(120, 1, 4), {0}},
		{createRhythm(120, 6, 8), {0, 2, 2, 1, 2, 2}},
		{createRhythm(120, 5, 8), {0, 2, 1, 2, 2}},
		{createRhythm(120, 7, 8), {0, 2, 1, 2, 1, 2, 2}},
		{createRhythm(120, 3, 8), {0, 2, 2}},
		{createRhythm(120, 12, 8), {0, 2, 2, 1, 2, 2, 1, 2, 2, 1, 2, 2}}};
	for (const auto& item : cases)
	{
		Recorder recorder;
		recorder.renderer.setRhythm(item.rhythm);
		recorder.render(0.1+item.rhythm.getBeatLength()*(2*item.rhythm.beatCount-0.1));
		Types expected = item.types;
		expected.insert(expected.end(), item.types.begin(), item.types.end());
		CHECK_EQUAL(recorder.getTypes(), expected);
	}
	CHECK_EQUAL(createRhythm(120, 6, 8).getBeatLength(), 0.25);
}

TEST(metronome, "volume")
{
	Rhythm rhythm = createRhythm(120, 2, 4, 2);
	rhythm.volume = 0;
	Recorder recorder;
	recorder.renderer.setRhythm(rhythm);
	recorder.render(1);
	CHECK(recorder.getPeak(0)<0.99); // Not saturated
	CHECK(recorder.getPeak(0)>0.4);
	CHECK(recorder.getPeak(0)>1.2f*recorder.getPeak(2)); // Measure, beat, between the beats
	CHECK(recorder.getPeak(2)>1.5f*recorder.getPeak(1));

	Recorder muted;
	rhythm.volume = Rhythm::MIN_VOLUME;
	muted.renderer.setRhythm(rhythm);
	muted.render(1);
	CHECK_EQUAL(int(muted.clicks.size()), 4);
	CHECK_EQUAL(*std::max_element(muted.samples.begin(), muted.samples.end()), 0.f);

	// Without sound: the same clicks for the graph, and the sound can come back at any time
	Recorder silent;
	rhythm.volume = 0;
	rhythm.bSound = false;
	silent.renderer.setRhythm(rhythm);
	silent.render(1);
	CHECK_EQUAL(int(silent.clicks.size()), 4);
	CHECK_EQUAL(*std::max_element(silent.samples.begin(), silent.samples.end()), 0.f);
	rhythm.bSound = true;
	silent.renderer.setRhythm(rhythm);
	silent.render(0.5);
	CHECK_EQUAL(silent.getTypes(), (Types{0, 2, 1, 2, 0, 2}));
	CHECK_EQUAL(silent.getPeak(4), recorder.getPeak(0));
}

/// Sound file with only one value
static void writeWav(const QString& path, int rate, double duration, float value)
{
	const int count = int(rate*duration);
	QFile file(path);
	file.open(QIODevice::WriteOnly);
	QDataStream stream(&file);
	stream.setByteOrder(QDataStream::LittleEndian);
	stream.writeRawData("RIFF", 4);
	stream << quint32(36+count*2);
	stream.writeRawData("WAVEfmt ", 8);
	stream << quint32(16) << quint16(1) << quint16(1) << quint32(rate) << quint32(rate*2) << quint16(2) << quint16(16);
	stream.writeRawData("data", 4);
	stream << quint32(count*2);
	for (int i=0; i<count; ++i)
	{
		stream << qint16(value*32767);
	}
}

TEST(metronome, "pattern")
{
	const struct {int beatCount; int beatUnit; std::string pattern; double basis;} defaults[] = {
		{4, 4, "ABBB", 1}, {1, 1, "A", 1}, {3, 8, "ACC", 1}, {6, 8, "ACCBCC", 1.5}, {4, 8, "ACBC", 1}, {7, 8, "ACBCBCC", 1},
		{12, 16, "ACCBCCBCCBCC", 0.75}, {31, 4, "A"+std::string(30, 'B'), 1}};
	for (const auto& item : defaults)
	{
		const Rhythm rhythm = createRhythm(120, item.beatCount, item.beatUnit);
		CHECK_EQUAL(rhythm.getDefaultPattern().toString(), item.pattern);
		CHECK_EQUAL(rhythm.getDefaultBasis(), item.basis);
	}

	// Text
	ClickPattern pattern;
	CHECK(ClickPattern::parse("a (bcC). D", pattern));
	CHECK_EQUAL(pattern.toString(), std::string("A(BCC).D"));
	CHECK_EQUAL(pattern.getDivision(), 0);
	for (const std::string& text : {std::string(), std::string("ABE"), std::string("A(BC"), std::string("AB)"), std::string("A()"), std::string("A((BC))"), std::string("(ABCDA)"), std::string(65, 'A')})
	{
		CHECK(!ClickPattern::parse(text, pattern));
		CHECK_EQUAL(pattern.toString(), std::string("A(BCC).D"));
	}
	CHECK(ClickPattern::parse("(A)B", pattern));
	pattern.setDivision(3);
	CHECK_EQUAL(pattern.toString(), std::string("(ACC)(BCC)"));
	CHECK_EQUAL(pattern.getDivision(), 3);
	pattern.setDivision(1);
	pattern.setBeatCount(4);
	CHECK_EQUAL(pattern.toString(), std::string("ABBB"));

	Rhythm rhythm = createRhythm(120);
	rhythm.volume = 0;
	rhythm.pattern = "B.DA";
	Recorder recorder;
	recorder.renderer.setRhythm(rhythm);
	recorder.render(2);
	CHECK_EQUAL(recorder.getTypes(), (Types{0, 1, 1, 1})); // The graph always displays the time signature
	CHECK_EQUAL(recorder.getPeak(1), 0.f);
	CHECK(recorder.getPeak(3)>1.2f*recorder.getPeak(0)); // A, B, D
	CHECK(recorder.getPeak(0)>1.5f*recorder.getPeak(2));

	// Wrong text: default pattern
	Recorder reference;
	Recorder wrong;
	rhythm.pattern = "";
	reference.renderer.setRhythm(rhythm);
	reference.render(2);
	rhythm.pattern = "A(A";
	wrong.renderer.setRhythm(rhythm);
	wrong.render(2);
	CHECK(wrong.samples==reference.samples);

	// Changed while it is playing: the beat goes on
	rhythm.pattern = "....";
	Recorder changed;
	changed.renderer.setRhythm(rhythm);
	changed.render(0.7);
	rhythm.pattern = "..A.";
	changed.renderer.setRhythm(rhythm);
	changed.render(1);
	CHECK_EQUAL(int(changed.clicks[2].sample), 52800);
	CHECK_EQUAL(changed.getPeak(1), 0.f);
	CHECK(changed.getPeak(2)>0.4);
}

TEST(metronome, "basis of the tempo and divided beats")
{
	const auto getDurations = [](const Rhythm& rhythm)
	{
		Recorder recorder;
		recorder.renderer.setRhythm(rhythm);
		recorder.render(4);
		std::vector<int> durations; // In samples
		for (size_t i=1; i<recorder.clicks.size() && durations.size()<6; ++i)
		{
			durations.push_back(int(recorder.clicks[i].sample-recorder.clicks[i-1].sample));
		}
		return durations;
	};
	typedef std::vector<int> Durations;

	// 60 dotted quarters: 3 eighth notes per second
	Rhythm rhythm = createRhythm(60, 6, 8);
	rhythm.basis = 1.5;
	CHECK_EQUAL(getDurations(rhythm), (Durations{16000, 16000, 16000, 16000, 16000, 16000}));
	rhythm = createRhythm(100.5);
	rhythm.basis = 2;
	CHECK(std::abs(getDurations(rhythm)[0]-RATE*30/100.5)<=1);

	// Only one beat is divided
	rhythm = createRhythm(60, 3, 4);
	rhythm.pattern = "A(BCC)(BC)";
	CHECK_EQUAL(getDurations(rhythm), (Durations{48000, 16000, 16000, 16000, 24000, 24000}));

	// Division added and removed while it is playing: the beats stay at the same time
	Recorder recorder;
	rhythm.bpm = 120;
	recorder.renderer.setRhythm(rhythm);
	recorder.render(0.85); // 0.1, 0.6 and 0.767, the next one is at 0.933
	rhythm.pattern = "AB(BCC)";
	recorder.renderer.setRhythm(rhythm);
	recorder.render(0.5); // 1.1 and 1.267
	rhythm.pattern = "ABB";
	recorder.renderer.setRhythm(rhythm);
	recorder.render(0.6); // 1.6, the next measure
	CHECK_EQUAL(recorder.getTypes(), (Types{0, 1, 2, 1, 2, 0}));
	CHECK(std::abs(recorder.clicks[3].sample-52800)<=1);
	CHECK(std::abs(recorder.clicks[5].sample-76800)<=1);
}

TEST(metronome, "sounds")
{
	Rhythm rhythm = createRhythm(120);
	rhythm.volume = 0;
	const auto render = [&](const MetronomeSounds& sounds)
	{
		Recorder recorder;
		recorder.renderer.setRhythm(rhythm);
		recorder.renderer.setSounds(sounds);
		recorder.render(2);
		return recorder;
	};

	// Volume: 6 dB is half
	MetronomeSounds sounds;
	const Recorder reference = render(sounds);
	sounds.clicks[0].gain = -6;
	CHECK(std::abs(render(sounds).getPeak(0)/reference.getPeak(0)-0.501)<0.001);
	CHECK_EQUAL(render(sounds).getPeak(1), reference.getPeak(1));
	rhythm.volume = -6;
	CHECK(std::abs(render(sounds).getPeak(1)/reference.getPeak(1)-0.501)<0.001);
	rhythm.volume = 0;

	// Frequency, for all the shapes: the sign changes twice per period
	for (int shape=0; shape<MetronomeSounds::SHAPE_COUNT; ++shape)
	{
		sounds = MetronomeSounds();
		sounds.shape = shape;
		sounds.length = 100;
		sounds.clicks[0].frequency = 500;
		const Recorder recorder = render(sounds);
		int count = 0;
		const size_t start = size_t(recorder.clicks[0].sample)+1;
		for (size_t i=start; i<start+RATE/20; ++i) // 50 ms
		{
			count += (recorder.samples[i]>=0)!=(recorder.samples[i+1]>=0);
		}
		CHECK(std::abs(count-50)<=1);
		CHECK(recorder.getPeak(0)>0.3 && recorder.getPeak(0)<0.99);
		CHECK_EQUAL(recorder.samples[start+RATE/10+10], 0.f); // End of the sound
	}

	// File, with another rate and an accent in its name
	const QTemporaryDir dir;
	const QString path = dir.filePath(QString::fromUtf8("cloch\xc3\xa9.wav"));
	writeWav(path, 24000, 0.1, 0.5f);
	sounds = MetronomeSounds();
	CHECK(sounds.clicks[1].setFile(path).isEmpty());
	CHECK(std::abs(int(sounds.clicks[1].samples->size())-4800)<50);
	sounds.clicks[1].gain = 0;
	const Recorder file = render(sounds);
	const size_t beat = size_t(file.clicks[1].sample);
	CHECK(std::abs(file.samples[beat+2000]-0.35)<0.01);
	CHECK(std::abs(file.samples[beat+4600]-0.35)<0.01);
	CHECK_EQUAL(file.samples[beat+4900], 0.f);
	CHECK_EQUAL(file.getPeak(0), reference.getPeak(0));

	// Too long: only the beginning. The clicks are mixed, never saturated
	writeWav(path, 48000, 5, 0.9f);
	CHECK(sounds.clicks[1].setFile(path).isEmpty());
	CHECK_EQUAL(int(sounds.clicks[1].samples->size()), 2*MetronomeSounds::RATE);
	const Recorder mixed = render(sounds);
	CHECK_EQUAL(*std::max_element(mixed.samples.begin(), mixed.samples.end()), 1.f);

	// Errors: the frequency is used
	QFile text(dir.filePath("text.wav"));
	text.open(QIODevice::WriteOnly);
	text.write("This is not a sound");
	text.close();
	for (const QString& wrongPath : {text.fileName(), dir.filePath("missing.wav")})
	{
		CHECK(!sounds.clicks[1].setFile(wrongPath).isEmpty());
		CHECK(!sounds.clicks[1].samples);
		CHECK_EQUAL(sounds.clicks[1].path.toStdString(), wrongPath.toStdString());
	}
	sounds.clicks[1].gain = MetronomeSounds().clicks[1].gain;
	CHECK_EQUAL(render(sounds).getPeak(1), reference.getPeak(1));
	CHECK(sounds.clicks[1].setFile("").isEmpty());
}

TEST(metronome, "changes while it is playing")
{
	// Tempo: the measure goes on
	Recorder recorder;
	recorder.renderer.setRhythm(createRhythm(120));
	recorder.render(0.7); // Clicks at 0.1 and 0.6
	recorder.renderer.setRhythm(createRhythm(240));
	recorder.render(0.95); // 1.1, 1.35 and 1.6
	CHECK_EQUAL(recorder.getTypes(), (Types{0, 1, 1, 1, 0}));
	CHECK_EQUAL(int(recorder.clicks[2].sample), 52800);
	CHECK_EQUAL(int(recorder.clicks[3].sample), 64800);

	// Subdivision: the next beat stays at the same time
	Recorder divided;
	divided.renderer.setRhythm(createRhythm(120, 4, 4, 4));
	divided.render(0.3); // 0.1 and 0.225
	divided.renderer.setRhythm(createRhythm(120, 4, 4, 2));
	divided.render(0.7);
	CHECK_EQUAL(divided.getTypes(), (Types{0, 2, 2, 1, 2})); // The third one is in both rhythms
	CHECK_EQUAL(int(divided.clicks[2].sample), 16800);
	CHECK_EQUAL(int(divided.clicks[3].sample), 28800);

	// Time signature: new measure
	Recorder signature;
	signature.renderer.setRhythm(createRhythm(120));
	signature.render(0.7);
	signature.renderer.setRhythm(createRhythm(120, 3, 4));
	signature.render(2);
	CHECK_EQUAL(signature.getTypes(), (Types{0, 1, 0, 1, 1, 0}));
}

/// One character per measure: P is played, S is silent. All the clicks of a measure must be the same
static std::string getMeasures(const Recorder& recorder, size_t clickCount, size_t firstClick=0)
{
	std::string measures;
	for (size_t i=firstClick; i+clickCount<=recorder.clicks.size(); i+=clickCount)
	{
		const bool bSilent = recorder.clicks[i].type&MidiSession::BEAT_SILENT;
		measures += bSilent ? 'S' : 'P';
		for (size_t j=i; j<i+clickCount; ++j)
		{
			CHECK_EQUAL((recorder.clicks[j].type&MidiSession::BEAT_SILENT)!=0, bSilent);
			CHECK_EQUAL(recorder.clicks[j].type&~MidiSession::BEAT_SILENT, j==i ? int(MidiSession::BEAT_MEASURE) : int(MidiSession::BEAT_STRONG));
			CHECK_EQUAL(recorder.getPeak(j)==0, bSilent);
		}
	}
	return measures;
}

TEST(metronome, "another rhythm in each measure of a score")
{
	const auto getProgram = [](double bpm)
	{
		RhythmProgram program;
		program.measures = {createRhythm(bpm), createRhythm(bpm, 3), createRhythm(bpm/2, 2)};
		program.loopStart = 1;
		return program;
	};
	Recorder recorder;
	recorder.renderer.setProgram(getProgram(600));
	recorder.render(0.1+0.1*(4+3+4+3+4)-0.05);
	const std::vector<double> beats = {0, 1, 2, 3, 4, 5, 6, 7, 9, 11, 12, 13, 14, 16};
	CHECK_EQUAL(recorder.clicks.size(), beats.size());
	double error = 0;
	for (size_t i=0; i<std::min(beats.size(), recorder.clicks.size()); ++i) {error = std::max(error, std::abs(recorder.clicks[i].sample-(0.1+0.1*beats[i])*RATE));}
	CHECK(error<=1.01);
	CHECK(recorder.getTypes()==Types({0, 1, 1, 1, 0, 1, 1, 0, 1, 0, 1, 1, 0, 1}));

	// The user changes the sound: the place in the score is kept
	Recorder changed;
	changed.renderer.setProgram(getProgram(600));
	changed.render(0.65);
	changed.renderer.setProgram(getProgram(600));
	changed.render(0.1*(4+3+4+3+4)-0.6);
	CHECK(changed.getTypes()==recorder.getTypes());
}

TEST(metronome, "lent to an exercise, with the settings of the user")
{
	Metronome metronome;
	metronome.setRhythm(createRhythm(100));
	std::string pattern = "(AC)(BC)(BC)(BC)";
	metronome.lend([&pattern](const Rhythm& userRhythm)
	{
		Rhythm rhythm = createRhythm(80);
		rhythm.pattern = pattern;
		rhythm.volume = userRhythm.volume;
		return RhythmProgram(rhythm);
	});
	CHECK_EQUAL(metronome.getRhythm().bpm, 80.);
	CHECK_EQUAL(metronome.getUserRhythm().bpm, 100.);
	Rhythm rhythm = createRhythm(110);
	rhythm.volume = -20;
	pattern = "ABBB";
	metronome.setRhythm(rhythm);
	CHECK_EQUAL(metronome.getRhythm().bpm, 80.);
	CHECK_EQUAL(metronome.getRhythm().volume, -20);
	CHECK_EQUAL(metronome.getRhythm().pattern, "ABBB");
	metronome.takeBack();
	CHECK_EQUAL(metronome.getRhythm().bpm, 110.);
}

TEST(metronome, "silent measures")
{
	Rhythm rhythm = createRhythm(300, 3, 4); // 0.6 s per measure
	Recorder reference;
	reference.renderer.setRhythm(rhythm);
	reference.render(6);
	CHECK_EQUAL(getMeasures(reference, 3), std::string("PPPPPPPPPP").substr(0, reference.clicks.size()/3));

	rhythm.muting.mode = MeasureMuting::REGULAR;
	rhythm.muting.playedCount = 3;
	rhythm.muting.mutedCount = 2;
	Recorder regular;
	regular.renderer.setRhythm(rhythm);
	regular.render(6.6);
	CHECK_EQUAL(getMeasures(regular, 3), std::string("PPPSSPPPSSP").substr(0, regular.clicks.size()/3));
	for (size_t i=0; i<reference.clicks.size(); ++i) // The time does not change
	{
		CHECK_EQUAL(regular.clicks[i].sample, reference.clicks[i].sample);
	}

	// Volume and tempo changed while it is playing: the count goes on. Other count: it begins again
	Recorder changed;
	rhythm.muting.playedCount = 1;
	changed.renderer.setRhythm(rhythm);
	changed.render(0.8); // In the second measure, silent
	rhythm.volume = -20;
	changed.renderer.setRhythm(rhythm);
	changed.render(0.6); // In the third measure, silent
	CHECK_EQUAL(getMeasures(changed, 3), std::string("PS"));
	const size_t count = changed.clicks.size();
	rhythm.muting.mutedCount = 1;
	changed.renderer.setRhythm(rhythm);
	changed.render(2.4);
	CHECK(changed.clicks[count-1].type&MidiSession::BEAT_SILENT);
	CHECK(!(changed.clicks[count].type&MidiSession::BEAT_SILENT));
	CHECK_EQUAL(getMeasures(changed, 3, 9).substr(0, 3), std::string("SPS"));

	// Random
	int mutedCount = 0;
	const int COUNT = 20000;
	std::string measures;
	MeasureMuter muter;
	MeasureMuting muting;
	muting.mode = MeasureMuting::RANDOM;
	muting.percent = 30;
	muter.setMuting(muting);
	for (int i=0; i<COUNT; ++i)
	{
		const bool bMuted = muter.isMuted(i);
		CHECK_EQUAL(muter.isMuted(i), bMuted); // The same one during the measure
		mutedCount += bMuted;
		measures += bMuted ? 'S' : 'P';
	}
	CHECK(std::abs(100.*mutedCount/COUNT-30)<2);
	CHECK_EQUAL(measures[0], 'P');
	CHECK(measures.find("SSSS")!=std::string::npos);
	CHECK(measures.find("SSSSS")==std::string::npos);
	MeasureMuter other;
	other.setMuting(muting);
	std::string otherMeasures;
	for (int i=0; i<200; ++i)
	{
		otherMeasures += other.isMuted(i) ? 'S' : 'P';
	}
	CHECK(otherMeasures!=measures.substr(0, 200)); // Not always the same exercise
}

TEST(metronome, "tempo of the taps")
{
	TapTempo taps;
	CHECK_EQUAL(taps.getCount(), 0);
	CHECK_EQUAL(taps.getAverage(), 0.);
	taps.tap(10);
	CHECK_EQUAL(taps.getCount(), 1);
	CHECK_EQUAL(taps.getAverage(), 0.);
	taps.tap(10.5);
	CHECK_EQUAL(taps.getAverage(), 120.);

	// All the taps are used: a late one matters less and less
	taps.tap(11.05);
	CHECK(std::abs(taps.getAverage()-114.29)<0.01);
	for (int i=3; i<=40; ++i)
	{
		taps.tap(10+i*0.5);
	}
	CHECK_EQUAL(taps.getCount(), 41);
	CHECK(std::abs(taps.getAverage()-120)<1e-6);

	// Just before and just after the pause
	taps.tap(32);
	CHECK_EQUAL(taps.getCount(), 42);
	taps.tap(34.01);
	CHECK_EQUAL(taps.getCount(), 1);
	taps.setPause(5);
	taps.tap(38);
	CHECK(std::abs(taps.getAverage()-15.04)<0.01);
	taps.reset();
	CHECK_EQUAL(taps.getAverage(), 0.);
	taps.tap(38.1);
	CHECK_EQUAL(taps.getCount(), 1);
	taps.tap(38.1); // Never a division by 0
	CHECK_EQUAL(taps.getAverage(), 0.);
}

TEST(metronome, "start, stop and errors")
{
	FakeAudioOutput::Installer installer;
	Metronome metronome;
	std::vector<qint64> times;
	std::vector<bool> states;
	QString error;
	QObject::connect(&metronome, &Metronome::signalBeat, [&](qint64 time, int) {times.push_back(time);});
	QObject::connect(&metronome, &Metronome::signalRunning, [&](bool state) {states.push_back(state);});
	QObject::connect(&metronome, &Metronome::signalError, [&](const QString& text) {error = text;});

	metronome.setRunning(true);
	CHECK(metronome.isRunning());
	FakeAudioOutput::pInstance.load()->play(RATE, 7000000000LL); // 1 s
	CHECK(times.empty()); // Sent by the thread of the window
	QApplication::processEvents();
	CHECK_EQUAL(times, (std::vector<qint64>{7100000000LL, 7600000000LL}));

	// The clicks of the previous run do not arrive after the stop
	FakeAudioOutput::pInstance.load()->play(RATE, 8000000000LL);
	FakeAudioOutput* pPrevious = FakeAudioOutput::pInstance;
	pPrevious->closingDelay = 300;
	QElapsedTimer timer;
	timer.start();
	metronome.setRunning(false);
	metronome.setRunning(true);
	CHECK(timer.elapsed()<100); // A hit does not wait for the end of the device
	pPrevious->play(RATE, 9000000000LL);
	QApplication::processEvents();
	CHECK_EQUAL(int(times.size()), 2);
	CHECK_EQUAL(states, (std::vector<bool>{true, false, true}));

	FakeAudioOutput::pInstance.load()->fail("no sound device");
	QApplication::processEvents();
	CHECK(!metronome.isRunning());
	CHECK(error.contains("no sound device"));
}

TEST(metronome, "the clicks in a session")
{
	const Slot::Ptr pSlot = createSlot();
	Player player(pSlot);
	MidiSession session;
	QObject::connect(&player.engine, &MidiEngine::signalMidiIn, &session, &MidiSession::onMidiIn);
	player.hit(1000, Pad::SNARE, 100);
	session.onBeat(1520, MidiSession::BEAT_STRONG, MidiSession::SOURCE_METRONOME); // Known before it is heard
	player.hit(1500, Pad::SNARE, 100);
	session.onBeat(1510, MidiSession::BEAT_MEASURE); // YARG at the same time
	player.engine.stop();

	const QTemporaryDir dir;
	CHECK(session.save(dir.filePath("session.csv")).isEmpty());
	MidiSession loaded;
	CHECK(loaded.load(dir.filePath("session.csv")).isEmpty());
	std::vector<int> times;
	for (const MidiSession::Message& message : loaded.getMessages())
	{
		times.push_back(message.time);
	}
	CHECK_EQUAL(times, (std::vector<int>{1000, 1500, 1510, 1520}));

	MidiEngine engine;
	engine.onDrumKitLoaded(&player.kit, "");
	engine.onSlotChanged(pSlot);
	std::vector<int> beats;
	std::vector<int> hits;
	QObject::connect(&engine, &MidiEngine::signalMidiOut, [&hits](const MidiMessage& message) {hits.push_back(int(message.getTimestamp()));});
	QObject::connect(&engine, &MidiEngine::signalBeat, [&](int time, int type, int source) {beats.insert(beats.end(), {time, type, source});});
	engine.replay(loaded.getMessages());
	CHECK_EQUAL(beats, (std::vector<int>{1510, 0, MidiSession::SOURCE_YARG, 1520, 1, MidiSession::SOURCE_METRONOME}));
	CHECK_EQUAL(hits, (std::vector<int>{1000, 1500}));
}
