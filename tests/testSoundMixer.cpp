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
#include "FakeAudioOutput.h"
#include "KitNotes.h"
#include "LinkOutput.h"
#include "DrumSamples.h"
#include "Metronome.h"
#include "PluginSounds.h"
#include "RealSoundProgram.h"
#include "SongChart.h"
#include "SongMusic.h"
#include "SoundMixer.h"
#include "SoundProgram.h"
#include "Test.h"

#ifdef SOUND_PROGRAM
#include "AsioDevice.h"
#include "SoundEngine.h"
#endif

#include <QtCore/QCoreApplication>
#include <QtCore/QDir>
#include <QtCore/QElapsedTimer>
#include <QtCore/QFile>
#include <QtCore/QSettings>
#include <QtCore/QTemporaryDir>
#include <QtCore/QThread>

#include <cmath>
#include <cstring>

namespace
{
	bool waitUntil(const std::function<bool()>& condition, int timeout=10000)
	{
		QElapsedTimer timer;
		timer.start();
		while (!condition())
		{
			if (timer.elapsed()>timeout)
			{
				return false;
			}
			QCoreApplication::processEvents();
			QThread::msleep(2);
		}
		return true;
	}

	std::unique_ptr<QSettings> createSettings(const QTemporaryDir& dir)
	{
		return std::unique_ptr<QSettings>(new QSettings(dir.filePath("mixer.ini"), QSettings::IniFormat));
	}

	long long now()
	{
		return std::chrono::duration_cast<std::chrono::nanoseconds>(std::chrono::steady_clock::now().time_since_epoch()).count();
	}

	std::shared_ptr<SoundLink> createLink()
	{
		std::shared_ptr<SoundLink> pLink(new SoundLink());
		pLink->kitVolume = 1;
		return pLink;
	}
}

TEST(mixer, "the volumes and the outputs are kept, an instrument follows the song until it has its own output")
{
	QTemporaryDir dir;
	{
		const std::unique_ptr<QSettings> pSettings = createSettings(dir);
		SoundMixer mixer(pSettings.get());
		const SoundMixer::Levels& levels = *mixer.getLevels();
		for (int i=0; i<SoundMixer::CHANNEL_COUNT; ++i)
		{
			CHECK_EQUAL(levels.gains[size_t(i)].load(), 1.f);
			CHECK_EQUAL(levels.pairs[size_t(i)].load(), 0);
		}

		mixer.setLine(SoundMixer::MUSIC, SoundMixer::Line{0, false, 1});
		CHECK_EQUAL(levels.pairs[SoundMixer::GUITAR].load(), 1);
		CHECK_EQUAL(levels.pairs[SoundMixer::SNARE].load(), 1);
		CHECK_EQUAL(levels.pairs[SoundMixer::CLICK].load(), 0);
		mixer.setLine(SoundMixer::DRUMS, SoundMixer::Line{0, false, 2});
		CHECK_EQUAL(levels.pairs[SoundMixer::GUITAR].load(), 1);
		CHECK_EQUAL(levels.pairs[SoundMixer::SNARE].load(), 2);
		mixer.setLine(SoundMixer::SNARE, SoundMixer::Line{-6, false, 3});
		CHECK_EQUAL(levels.pairs[SoundMixer::SNARE].load(), 3);
		CHECK_EQUAL(levels.pairs[SoundMixer::KICK].load(), 2);
		CHECK(std::abs(levels.gains[SoundMixer::SNARE]-0.501f)<0.001f);
		mixer.setLine(SoundMixer::BASS, SoundMixer::Line{0, true, SoundMixer::SAME});
		CHECK_EQUAL(levels.gains[SoundMixer::BASS].load(), 0.f);
		mixer.setLine(SoundMixer::KEYS, SoundMixer::Line{-100, false, 100});
		CHECK_EQUAL(mixer.getLine(SoundMixer::KEYS).volume, int(SoundMixer::MIN_VOLUME));
		CHECK_EQUAL(levels.gains[SoundMixer::KEYS].load(), 0.f);
		CHECK_EQUAL(levels.pairs[SoundMixer::KEYS].load(), SoundLink::PAIRS-1);
		mixer.setLine(SoundMixer::KIT, SoundMixer::Line{0, false, SoundMixer::SAME}); // Nothing to follow
		CHECK_EQUAL(mixer.getLine(SoundMixer::KIT).pair, 0);

		// A volume shared with another tab
		SoundMixer::Line other{-10, false, 0};
		mixer.share(SoundMixer::CLICK, SoundMixer::Shared{[&]() {return other.volume;}, [&](int volume) {other.volume = volume;}, [&]() {return other.bMuted;}, [&](bool state) {other.bMuted = state;}});
		CHECK_EQUAL(mixer.getLine(SoundMixer::CLICK).volume, -10);
		mixer.setLine(SoundMixer::CLICK, SoundMixer::Line{5, true, 1});
		CHECK_EQUAL(other.volume, 0); // Its maximum
		CHECK(other.bMuted);
		CHECK_EQUAL(levels.gains[SoundMixer::CLICK].load(), 1.f); // Already in the samples
		CHECK_EQUAL(levels.pairs[SoundMixer::CLICK].load(), 1);
	}
	const std::unique_ptr<QSettings> pSettings = createSettings(dir);
	SoundMixer mixer(pSettings.get());
	CHECK_EQUAL(mixer.getLine(SoundMixer::SNARE).volume, -6);
	CHECK_EQUAL(mixer.getLine(SoundMixer::SNARE).pair, 3);
	CHECK(mixer.getLine(SoundMixer::BASS).bMuted);
	CHECK_EQUAL(mixer.getLevels()->pairs[SoundMixer::KICK].load(), 2);
}

TEST(mixer, "only the solo sounds are heard, even if they are muted")
{
	QTemporaryDir dir;
	const std::unique_ptr<QSettings> pSettings = createSettings(dir);
	SoundMixer mixer(pSettings.get());
	const auto getHeard = [&mixer]()
	{
		QStringList heard;
		for (int i : {SoundMixer::KIT, SoundMixer::CLICK, SoundMixer::DRUMS, SoundMixer::KICK, SoundMixer::SNARE, SoundMixer::GUITAR, SoundMixer::BASS})
		{
			if (mixer.getLevels()->gains[size_t(i)]>0) {heard << SoundMixer::getKey(i);}
		}
		return heard.join(" ").toStdString();
	};
	const std::string all = "kit click drums kick snare guitar bass";
	CHECK_EQUAL(getHeard(), all);
	mixer.setSolo(SoundMixer::GUITAR, true);
	CHECK_EQUAL(getHeard(), std::string("guitar"));
	CHECK(mixer.isSilenced(SoundMixer::KIT) && mixer.isSilenced(SoundMixer::BASS) && mixer.isSilenced(SoundMixer::DRUMS));
	CHECK(!mixer.isSilenced(SoundMixer::GUITAR) && !mixer.isSilenced(SoundMixer::MUSIC)); // The guitar is in the music
	mixer.setSolo(SoundMixer::KIT, true);
	CHECK_EQUAL(getHeard(), std::string("kit guitar"));
	mixer.setSolo(SoundMixer::GUITAR, false);
	mixer.setSolo(SoundMixer::KIT, false);
	CHECK_EQUAL(getHeard(), all);

	// A muted sound is heard if it is solo, not if the whole song is solo
	mixer.setLine(SoundMixer::BASS, SoundMixer::Line{-6, true, SoundMixer::SAME});
	mixer.setSolo(SoundMixer::MUSIC, true);
	CHECK_EQUAL(getHeard(), std::string("drums kick snare guitar"));
	mixer.setSolo(SoundMixer::MUSIC, false);
	mixer.setSolo(SoundMixer::BASS, true);
	CHECK_EQUAL(getHeard(), std::string("bass"));
	CHECK(std::abs(mixer.getLevels()->gains[SoundMixer::BASS]-0.501f)<0.001f);
	CHECK(mixer.isForced(SoundMixer::BASS) && mixer.getLine(SoundMixer::BASS).bMuted);
	mixer.setSolo(SoundMixer::BASS, false);
	CHECK_EQUAL(mixer.getLevels()->gains[SoundMixer::BASS].load(), 0.f);

	// The drums of the song are muted in another tab, and so is the whole song
	SoundMixer::Line drums{-6, true, 0};
	SoundMixer::Line music{0, true, 0};
	const auto share = [&mixer](int channel, SoundMixer::Line& rLine)
	{
		mixer.share(channel, SoundMixer::Shared{[&rLine]() {return rLine.volume;}, [&rLine](int volume) {rLine.volume = volume;}, [&rLine]() {return rLine.bMuted;}, [&rLine](bool state) {rLine.bMuted = state;}});
	};
	share(SoundMixer::DRUMS, drums);
	share(SoundMixer::MUSIC, music);
	const std::atomic<float>& drumsVolume = mixer.getLevels()->drumsVolume;
	CHECK_EQUAL(drumsVolume.load(), SoundMixer::NO_VOLUME);
	mixer.setSolo(SoundMixer::SNARE, true);
	CHECK_EQUAL(getHeard(), std::string("snare"));
	CHECK(std::abs(drumsVolume-0.501f)<0.001f);
	CHECK(mixer.isForced(SoundMixer::MUSIC) && mixer.isForced(SoundMixer::DRUMS));
	CHECK(mixer.isSilenced(SoundMixer::SCORE)); // Another line: the notes of a score are not the drums of the song
	mixer.setSolo(SoundMixer::SNARE, false);
	mixer.setSolo(SoundMixer::MUSIC, true); // Its drums stay muted
	CHECK(mixer.isForced(SoundMixer::MUSIC) && !mixer.isForced(SoundMixer::DRUMS));
	CHECK_EQUAL(drumsVolume.load(), SoundMixer::NO_VOLUME);

	// Never saved
	pSettings->sync();
	SoundMixer other(pSettings.get());
	CHECK(!other.isSolo(SoundMixer::MUSIC) && !other.isSilenced(SoundMixer::KIT));
}

TEST(mixer, "the band is changed at once, each instrument keeps its setting")
{
	QTemporaryDir dir;
	const std::unique_ptr<QSettings> pSettings = createSettings(dir);
	SoundMixer mixer(pSettings.get());
	const SoundMixer::Levels& levels = *mixer.getLevels();
	const auto isGain = [&levels](int channel, double gain) {return std::abs(levels.gains[size_t(channel)]-gain)<0.001;};
	mixer.setLine(SoundMixer::GUITAR, SoundMixer::Line{-6, false, SoundMixer::SAME});
	mixer.setLine(SoundMixer::VOCALS, SoundMixer::Line{0, false, 3});
	mixer.setLine(SoundMixer::BAND, SoundMixer::Line{-6, false, 2});
	CHECK(isGain(SoundMixer::GUITAR, 0.251) && isGain(SoundMixer::BASS, 0.501) && isGain(SoundMixer::KICK, 1) && isGain(SoundMixer::DRUMS, 1) && isGain(SoundMixer::KIT, 1));
	CHECK_EQUAL(mixer.getLine(SoundMixer::GUITAR).volume, -6);
	CHECK_EQUAL(levels.pairs[SoundMixer::GUITAR].load(), 2);
	CHECK_EQUAL(levels.pairs[SoundMixer::VOCALS].load(), 3);
	CHECK_EQUAL(levels.pairs[SoundMixer::KICK].load(), 0);

	mixer.setLine(SoundMixer::BAND, SoundMixer::Line{-6, true, SoundMixer::SAME});
	CHECK(isGain(SoundMixer::GUITAR, 0) && isGain(SoundMixer::OTHERS, 0) && isGain(SoundMixer::SNARE, 1));
	CHECK_EQUAL(levels.pairs[SoundMixer::GUITAR].load(), 0);
	mixer.setSolo(SoundMixer::GUITAR, true); // Heard alone, with the volume of the band
	CHECK(isGain(SoundMixer::GUITAR, 0.251) && isGain(SoundMixer::BASS, 0) && isGain(SoundMixer::SNARE, 0));
	CHECK(mixer.isForced(SoundMixer::BAND) && !mixer.isSilenced(SoundMixer::BAND) && !mixer.isSilenced(SoundMixer::MUSIC));
	mixer.setSolo(SoundMixer::GUITAR, false);
	mixer.setSolo(SoundMixer::BAND, true);
	CHECK(isGain(SoundMixer::GUITAR, 0.251) && isGain(SoundMixer::BASS, 0.501) && isGain(SoundMixer::SNARE, 0) && isGain(SoundMixer::KIT, 0));
}

TEST(mixer, "the files of a song are known by their names")
{
	const auto describe = [](const QStringList& paths, const QStringList& drumPaths)
	{
		SongMusic::Plan plan;
		plan.paths = paths;
		plan.drumPaths = drumPaths;
		QStringList result;
		for (const SongMusic::Plan::Part& part : plan.getParts())
		{
			result << SoundMixer::getKey(part.channel)+"="+part.paths.join("+");
		}
		return result.join(" ").toStdString();
	};
	CHECK_EQUAL(describe({"song.ogg"}, {}), std::string("others=song.ogg"));
	CHECK_EQUAL(describe({"song.ogg", "guitar.ogg", "rhythm.ogg", "vocals_1.ogg", "vocals_2.ogg", "crowd.ogg"}, {"drums.ogg"}),
		std::string("others=song.ogg+crowd.ogg guitar=guitar.ogg bass=rhythm.ogg vocals=vocals_1.ogg+vocals_2.ogg other_drums=drums.ogg"));
	CHECK_EQUAL(describe({"bass.ogg", "rhythm.ogg", "keys.ogg"}, {"drums_1.ogg", "drums_2.ogg", "drums_3.ogg", "drums_4.ogg"}),
		std::string("bass=bass.ogg guitar=rhythm.ogg keys=keys.ogg kick=drums_1.ogg snare=drums_2.ogg other_drums=drums_3.ogg+drums_4.ogg"));
	CHECK_EQUAL(describe({"song.ogg"}, {"drums_1.ogg", "drums_2.ogg"}), std::string("others=song.ogg kick=drums_1.ogg other_drums=drums_2.ogg"));
}

TEST(mixer, "a plugin receives the notes that it knows, and the end of each note")
{
	Trigger snare("Snare", Pad::SNARE);
	snare.inputNotes.insert(DrumNote(20, DrumNote::HEAD));
	snare.inputNotes.insert(DrumNote(21, DrumNote::CROSS_STICK));
	Trigger hihat("Hi-Hat", Pad::HIHAT);
	hihat.inputNotes.insert(DrumNote(30, DrumNote::BOW));
	Trigger ride("Ride", Pad::RIDE);
	ride.inputNotes.insert(DrumNote(40, DrumNote::BELL));
	const Trigger::List triggers{snare, hihat, ride};

	KitNotes notes;
	CHECK_EQUAL(notes.convert(0x99, 20, 100), 20);
	notes.set(KitNotes::GENERAL_MIDI, triggers, {});
	CHECK_EQUAL(notes.convert(0x99, 20, 100), 38);
	CHECK_EQUAL(notes.convert(0x99, 21, 100), 37);
	CHECK_EQUAL(notes.convert(0x99, 40, 100), 53);
	CHECK_EQUAL(notes.convert(0x99, 77, 100), 77); // Not one of the drum kit
	CHECK_EQUAL(notes.convert(0x99, 30, 100), 42);
	CHECK_EQUAL(notes.convert(0xB9, 4, 10), 4);	// The pedal is not a note
	CHECK_EQUAL(notes.convert(0x89, 30, 0), 42);	// The end of the closed one
	CHECK_EQUAL(notes.convert(0x99, 30, 100), 46);
	CHECK_EQUAL(notes.convert(0xB9, 4, 127), 4);
	CHECK_EQUAL(notes.convert(0xA9, 30, 127), 46);
	CHECK_EQUAL(notes.convert(0x99, 30, 0), 46);
	notes.set(KitNotes::CUSTOM, triggers, {{20, 60}});
	CHECK_EQUAL(notes.convert(0x99, 20, 100), 60);
	CHECK_EQUAL(notes.convert(0x99, 21, 100), 21);
}

TEST(mixer, "the sounds of eProDrums reach their outputs, and go on without the sound program")
{
	const std::shared_ptr<SoundLink> pLink = createLink();
	const std::shared_ptr<LinkWriter> pWriter(new LinkWriter(pLink));
	std::atomic<int> count{0};
	std::atomic<long long> firstTime{0};
	std::atomic<long long> lastTime{0};
	std::unique_ptr<AudioOutput> pOutput = LinkWriter::createOutput(pWriter, []() {return 1;});
	pOutput->setStereoRender([](const AudioOutput::Pairs& pairs, int count, int)
	{
		for (int i=0; i<count; ++i)
		{
			pairs.get(0)[2*i+1] += 0.25f;
		}
	});
	const long long start = now();
	pOutput->start([&](float* pSamples, int size, int, long long time)
	{
		std::fill(pSamples, pSamples+size, 0.5f);
		firstTime = firstTime==0 ? time : firstTime.load();
		lastTime = time;
		count += size;
	}, AudioOutput::ErrorHandler());

	// Nobody takes the samples: the time goes on
	CHECK(waitUntil([&]() {return lastTime-firstTime>200000000;}));
	CHECK(std::abs(double(lastTime-now()))<150e6);
	CHECK(firstTime-start<200000000);
	CHECK_EQUAL((long long)pLink->written, 0LL);

	// Now there is somebody: the samples are written in advance, never too many
	const long long time = now();
	for (int i=0; i<40; ++i)
	{
		pLink->setClock(pLink->consumed, now()+10000000);
		const long long available = pLink->written-pLink->consumed;
		CHECK(available<=2400);
		pLink->consumed = pLink->consumed+std::min(480LL, available);
		QThread::msleep(10);
	}
	CHECK(pLink->written>9600);
	const float* pFrame = pLink->samples+1000*SoundLink::CHANNELS;
	CHECK_EQUAL(pFrame[0], 0.f);
	CHECK_EQUAL(pFrame[1], 0.25f);
	CHECK_EQUAL(pFrame[2], 0.5f);
	CHECK_EQUAL(pFrame[3], 0.5f);
	CHECK_EQUAL(pFrame[4], 0.f);

	// The blocks of this card are longer: each one is complete
	pLink->blockFrames = 4096;
	QThread::msleep(30);
	for (int i=0; i<8; ++i)
	{
		pLink->setClock(pLink->consumed, now());
		CHECK(pLink->written-pLink->consumed>=4096);
		pLink->consumed = pLink->consumed+4096;
		QThread::msleep(85);
	}

	// It has crashed: same thing as at the beginning
	const long long stopped = now();
	CHECK(waitUntil([&]() {return lastTime>stopped+500000000;}));
	CHECK(time<stopped);
	pOutput.reset();
	const int last = count;
	QThread::msleep(50);
	CHECK_EQUAL(count.load(), last);
}

#ifdef SOUND_PROGRAM
namespace
{
	/// Writes each message as one sample
	struct FakeInstrument : SoundEngine::Instrument
	{
		std::vector<float>	samples;
		const float*		channels[2];
		std::vector<std::vector<int>> messages;

		void send(int offset, int status, int data1, int data2) override
		{
			messages.push_back({offset, status, data1, data2});
			if (samples.size()<size_t(getMaxBlock())) {samples.resize(size_t(getMaxBlock()));}
			samples[size_t(offset)] += float(data2)/127;
		}
		const float* const* process(int) override
		{
			samples.resize(size_t(getMaxBlock()));
			_played = samples;
			std::fill(samples.begin(), samples.end(), 0.f);
			channels[0] = channels[1] = _played.data();
			return channels;
		}
		int getMaxBlock() const override {return 64;}

	private:
		std::vector<float> _played;
	};
}

TEST(mixer, "the hits are played in the next block, with the time between them")
{
	const std::shared_ptr<SoundLink> pLink = createLink();
	SoundEngine engine(*pLink);
	FakeInstrument instrument;
	pLink->send(0x99, 10, 127, 1); // Before the plugin: never played
	engine.setInstrument(&instrument);
	engine.setRate(48000);
	const int COUNT = 480;
	std::vector<float> samples(size_t(COUNT)*4);
	long long time = 1000000000;
	engine.render(samples.data(), COUNT, 4, time+20000000, time);
	CHECK(instrument.messages.empty());

	pLink->kitPair = 1;
	pLink->kitVolume = 0.5f;
	pLink->send(0x99, 38, 127, time+2000000);
	pLink->send(0x99, 42, 127, time+7000000);
	time += 10000000;
	engine.render(samples.data(), COUNT, 4, time+20000000, time);
	CHECK_EQUAL(instrument.messages.size(), size_t(2));
	int first = -1;
	int last = -1;
	for (int i=0; i<COUNT; ++i)
	{
		CHECK_EQUAL(samples[size_t(i)*4], 0.f);
		if (samples[size_t(i)*4+2]!=0)
		{
			CHECK_EQUAL(samples[size_t(i)*4+3], 0.5f);
			first = first<0 ? i : first;
			last = i;
		}
	}
	CHECK(std::abs(last-first-240)<=1); // 5 ms
	CHECK(std::abs(first-96)<=1);
	CHECK_EQUAL(pLink->kitPeak.load(), 0.5f);

	// An output which does not exist: the first one
	pLink->kitPair = 5;
	pLink->send(0x99, 38, 127, time+2000000);
	std::fill(samples.begin(), samples.end(), 0.f);
	time += 10000000;
	engine.render(samples.data(), COUNT, 2, time+20000000, time);
	CHECK_EQUAL(samples[size_t(first)*2], 0.5f);

	// The level of each output is known before the limit of the sound card
	CHECK_EQUAL(pLink->peaks[0].load(), 0.5f);
	CHECK_EQUAL(pLink->peaks[2].load(), 0.5f);
	CHECK_EQUAL(pLink->peaks[4].load(), 0.f);
	pLink->peaks[3] = 0;
	pLink->kitPair = 1;
	pLink->kitVolume = 2;
	pLink->send(0x99, 38, 127, time+2000000);
	std::fill(samples.begin(), samples.end(), 0.f);
	time += 10000000;
	engine.render(samples.data(), COUNT, 4, time+20000000, time);
	CHECK_EQUAL(pLink->peaks[3].load(), 2.f);
	CHECK_EQUAL(samples[size_t(first)*4+3], 1.f);
	engine.setInstrument(nullptr);
}

TEST(mixer, "the sounds of eProDrums are played on time, at the rate of the card")
{
	for (int rate : {48000, 44100, 96000})
	{
		const std::shared_ptr<SoundLink> pLink = createLink();
		SoundEngine engine(*pLink);
		engine.setRate(rate);
		const int PERIOD = 480; // 100 Hz
		const int BLOCK = 256;
		std::vector<float> samples(size_t(BLOCK)*4);
		std::vector<float> heard;
		long long time = 1000000000;
		for (int i=0; i<200; ++i)
		{
			while (pLink->written-pLink->consumed<4800)
			{
				const long long written = pLink->written;
				pLink->samples[size_t(written%SoundLink::FRAMES)*SoundLink::CHANNELS+2] = float(0.5*std::sin(2*3.14159265358979*double(written)/PERIOD));
				pLink->written = written+1;
			}
			std::fill(samples.begin(), samples.end(), 0.f);
			engine.render(samples.data(), BLOCK, 4, time, time-5000000);
			for (int j=0; j<BLOCK; ++j)
			{
				heard.push_back(samples[size_t(j)*4+2]);
			}
			time += 1000000000LL*BLOCK/rate;
		}
		// The same frequency, without any cut
		int crossings = 0;
		float step = 0;
		for (size_t i=size_t(rate)/10; i<heard.size(); ++i)
		{
			crossings += heard[i-1]<0 && heard[i]>=0 ? 1 : 0;
			step = std::max(step, std::abs(heard[i]-heard[i-1]));
		}
		const double expected = 100*double(heard.size()-size_t(rate)/10)/rate;
		CHECK(std::abs(crossings-expected)<=1.5);
		CHECK(step<0.5*2*3.15*100/rate*1.5);
	}
}

namespace
{
	/// A driver which is not a real one: the test calls its buffers
	struct FakeAsio : IASIO
	{
		ASIOSampleType				type = ASIOSTInt32LSB;
		ASIOCallbacks*				pCallbacks = nullptr;
		std::vector<std::vector<char>> buffers;
		std::string					calls;
		bool						bBusy = false;
		long						channelCount = 4;

		HRESULT __stdcall QueryInterface(REFIID, void**) override {return E_NOINTERFACE;}
		ULONG __stdcall AddRef() override {return 1;}
		ULONG __stdcall Release() override {calls += "release "; return 0;}
		ASIOBool init(void*) override {return ASIOTrue;}
		void getDriverName(char* pName) override {std::strcpy(pName, "Fake");}
		long getDriverVersion() override {return 1;}
		void getErrorMessage(char* pText) override {*pText = 0;}
		ASIOError start() override {calls += "start "; return bBusy ? ASE_HWMalfunction : ASE_OK;}
		ASIOError stop() override {calls += "stop "; return ASE_OK;}
		ASIOError getChannels(long* pInputs, long* pOutputs) override {*pInputs = 2; *pOutputs = channelCount; return ASE_OK;}
		ASIOError getLatencies(long* pInput, long* pOutput) override {*pInput = 64; *pOutput = 192; return ASE_OK;}
		ASIOError getBufferSize(long* pMin, long* pMax, long* pPreferred, long* pGranularity) override {*pMin = 32; *pMax = 2048; *pPreferred = 64; *pGranularity = 32; return ASE_OK;}
		ASIOError canSampleRate(ASIOSampleRate) override {return ASE_OK;}
		ASIOError getSampleRate(ASIOSampleRate* pRate) override {*pRate = 48000; return ASE_OK;}
		ASIOError setSampleRate(ASIOSampleRate) override {calls += "rate "; return ASE_OK;}
		ASIOError getClockSources(ASIOClockSource*, long*) override {return ASE_NotPresent;}
		ASIOError setClockSource(long) override {return ASE_NotPresent;}
		ASIOError getSamplePosition(ASIOSamples*, ASIOTimeStamp*) override {return ASE_NotPresent;}
		ASIOError getChannelInfo(ASIOChannelInfo* pInfo) override {pInfo->type = type; return ASE_OK;}
		ASIOError createBuffers(ASIOBufferInfo* pInfos, long count, long size, ASIOCallbacks* pFunctions) override
		{
			calls += "create ";
			pCallbacks = pFunctions;
			buffers.assign(size_t(count)*2, std::vector<char>(size_t(size)*8));
			for (long i=0; i<count; ++i)
			{
				pInfos[i].buffers[0] = buffers[size_t(i)*2].data();
				pInfos[i].buffers[1] = buffers[size_t(i)*2+1].data();
			}
			return ASE_OK;
		}
		ASIOError disposeBuffers() override {calls += "dispose "; return ASE_OK;}
		ASIOError controlPanel() override {calls += "panel "; return ASE_OK;}
		ASIOError future(long, void*) override {return ASE_NotPresent;}
		ASIOError outputReady() override {return ASE_NotPresent;}
	};
}

TEST(mixer, "an ASIO driver is started, filled and closed in the right order")
{
	FakeAsio driver;
	AsioDevice device([&](const QString& name, QString& rError) -> IASIO*
	{
		rError = name=="Fake" ? QString() : QString("Not installed");
		return name=="Fake" ? &driver : nullptr;
	});
	bool bLost = false;
	device.lost = [&]() {bLost = true;};
	QString error;
	const auto prepare = [](const SoundDevice::Format&) {return true;};
	const auto render = [](float* pSamples, int count, int channelCount, long long)
	{
		for (int i=0; i<count; ++i)
		{
			pSamples[i*channelCount+3] = i==0 ? 2.f : -0.5f; // The first one is too loud
		}
	};
	CHECK(!device.open("Other", prepare, render, error));
	CHECK_EQUAL(error.toStdString(), std::string("Not installed"));

	CHECK(device.open("Fake", prepare, render, error));
	CHECK_EQUAL(device.getFormat().rate, 48000);
	CHECK_EQUAL(device.getFormat().channelCount, 4);
	CHECK_EQUAL(device.getFormat().blockSize, 64);
	CHECK(std::abs(device.getFormat().latency-4)<0.01);
	driver.pCallbacks->bufferSwitch(1, ASIOTrue);
	const std::int32_t* pValues = reinterpret_cast<const std::int32_t*>(driver.buffers[7].data());
	CHECK_EQUAL(pValues[0], 2147483647);
	CHECK_EQUAL(pValues[1], -1073741824);
	CHECK_EQUAL(reinterpret_cast<const std::int32_t*>(driver.buffers[6].data())[0], 0);
	CHECK_EQUAL(reinterpret_cast<const std::int32_t*>(driver.buffers[1].data())[0], 0);
	CHECK(device.showPanel());
	CHECK(!bLost);
	driver.pCallbacks->asioMessage(kAsioResetRequest, 0, nullptr, nullptr);
	CHECK(bLost);
	ASIOCallbacks* pCallbacks = driver.pCallbacks;
	device.close();
	CHECK_EQUAL(driver.calls, std::string("create start panel stop dispose release "));
	pCallbacks->bufferSwitch(0, ASIOTrue); // Too late: ignored

	driver.calls.clear();
	driver.bBusy = true;
	CHECK(!device.open("Fake", prepare, render, error));
	CHECK(!error.isEmpty());
	CHECK_EQUAL(driver.calls, std::string("create start dispose release "));

	const float samples[] = {0.5f, 9, -0.5f, 9};
	unsigned char bytes[6] = {0};
	CHECK(AsioDevice::convert(samples, 2, 2, ASIOSTInt24LSB, bytes));
	CHECK_EQUAL(int(bytes[2]), 0x40);
	CHECK_EQUAL(int(bytes[5]), 0xC0);
}

namespace
{
	struct ProgramBench : RealSoundProgram
	{
		std::unique_ptr<QSettings>	pSettings = createSettings(dir);
		SoundMixer					mixer{pSettings.get()};
		std::unique_ptr<SoundProgram> pProgram;
		int							routeCount = 0;

		ProgramBench() {create();}
		~ProgramBench()
		{
			pProgram.reset();
			CHECK(!AudioOutput::route);
		}
		void create()
		{
			pProgram.reset();
			pProgram.reset(new SoundProgram(pSettings.get(), &mixer));
			QObject::connect(pProgram.get(), &SoundProgram::signalRouteChanged, [this]() {++routeCount;});
			pProgram->start();
		}
		bool isReady() const {return pProgram->getState().bRunning && pProgram->getState().bPluginReady;}
		float hit(int note, int velocity)
		{
			pProgram->takePeak();
			pProgram->send(0x99, note, velocity, now());
			QThread::msleep(40);
			return pProgram->takePeak();
		}
	};
}

TEST(soundprogram, "nothing is started until the user has chosen something")
{
	ProgramBench bench;
	QThread::msleep(100);
	QCoreApplication::processEvents();
	CHECK(!bench.pProgram->getState().bRunning);
	CHECK(!AudioOutput::route);
	CHECK_EQUAL(bench.hit(38, 127), 0.f);

	// The plugins of the computer: only the instruments, read once
	QDir(bench.dir.path()).mkpath("VST3/Folder");
	CHECK(QFile::copy(TEST_PLUGIN, bench.dir.filePath("VST3/Folder/Kit.vst3")));
	QFile other(bench.dir.filePath("VST3/Broken.vst3"));
	CHECK(other.open(QIODevice::WriteOnly) && other.write("Nothing")>0);
	other.close();
	bench.pProgram->findPlugins();
	CHECK(bench.pProgram->isSearching());
	CHECK(waitUntil([&]() {return !bench.pProgram->isSearching();}, 20000));
	CHECK_EQUAL(bench.pProgram->getPlugins().size(), 1);
	CHECK_EQUAL(bench.pProgram->getPlugins().first().name.toStdString(), std::string("eProDrums Test Kit"));
	bench.pProgram->findPlugins();
	CHECK(!bench.pProgram->isSearching());
	CHECK_EQUAL(bench.pProgram->getPlugins().size(), 1);

	// The user asks again: the file which was not read has another chance
	bench.pProgram->findPlugins(true);
	CHECK(bench.pProgram->isSearching());
	CHECK(waitUntil([&]() {return !bench.pProgram->isSearching();}, 20000));
	CHECK_EQUAL(bench.pProgram->getPlugins().size(), 1);

	int count = 0;
	QObject::connect(bench.pProgram.get(), &SoundProgram::signalDevicesChanged, [&count]() {++count;});
	bench.pProgram->findDevices();
	CHECK(waitUntil([&]() {return count==1;}));
	CHECK(!bench.pProgram->getState().bRunning);
}

TEST(soundprogram, "the hits play the plugin, with its volume")
{
	ProgramBench bench;
	bench.pProgram->setPlugin(ProgramBench::getPlugin());
	CHECK(waitUntil([&]() {return bench.isReady();}));
	CHECK(bool(AudioOutput::route));
	CHECK_EQUAL(bench.routeCount, 1);
	CHECK(bench.pProgram->getState().error.isEmpty());
	const float strong = bench.hit(38, 127);
	const float weak = bench.hit(38, 40);
	CHECK(strong>0.3f);
	CHECK(weak>0 && weak<strong/2);
	bench.mixer.setLine(SoundMixer::KIT, SoundMixer::Line{-20, false, 0});
	CHECK(std::abs(bench.hit(38, 127)-strong/10)<strong/50);
	bench.mixer.setLine(SoundMixer::KIT, SoundMixer::Line{0, true, 0});
	CHECK_EQUAL(bench.hit(38, 127), 0.f);
	bench.mixer.setLine(SoundMixer::KIT, SoundMixer::Line{0, false, 0});

	// Only heard when the user wants it
	bench.pProgram->setHeard(SoundProgram::IN_YARG, false);
	CHECK(bench.hit(38, 127)>0);
	bench.pProgram->setSituation(SoundProgram::IN_YARG);
	QThread::msleep(500); // The end of the previous sound
	CHECK(bench.hit(38, 127)<strong/10);
	bench.pProgram->setSituation(SoundProgram::IN_EXERCISES);
	CHECK(bench.hit(38, 127)>strong/2);

	// Another card: the plugin is still there
	bench.pProgram->setCard(SoundProgram::Card{false, "8"});
	CHECK(waitUntil([&]() {return bench.pProgram->getState().bRunning;}));
	CHECK_EQUAL(bench.pProgram->getState().channelCount, 8);
	CHECK(bench.pProgram->getState().bPluginReady);
	CHECK(bench.hit(38, 127)>strong/2);
	bench.pProgram->setCard(SoundProgram::Card{false, "missing"});
	CHECK(waitUntil([&]() {return !bench.pProgram->getState().error.isEmpty();}));
	CHECK(!AudioOutput::route); // The other sounds stay on the default card
	bench.pProgram->setCard(SoundProgram::Card());
	CHECK(waitUntil([&]() {return bool(AudioOutput::route);}));
	CHECK(bench.pProgram->getState().error.isEmpty());

	bench.pProgram->setPlugin(SoundProgram::Plugin());
	CHECK(waitUntil([&]() {return !AudioOutput::route;}));
	CHECK(!bench.pProgram->getState().bRunning);
}

TEST(soundprogram, "a plugin is not started again because of its own start, and knows the position of the pedal")
{
	ProgramBench bench;
	bench.pProgram->send(0xB9, 4, 127, now()); // Closed before the choice of the plugin, then it does not move any more
	bench.pProgram->setPlugin(ProgramBench::getPlugin());
	CHECK(waitUntil([&]() {return bench.isReady();}));
	int count = 0;
	QObject::connect(bench.pProgram.get(), &SoundProgram::signalChanged, [&count]() {++count;});
	waitUntil([]() {return false;}, 500);
	CHECK(count<=2);

	const auto getClosed = [&bench]() // The right side of this plugin is the pedal
	{
		bench.pProgram->takePeaks();
		bench.pProgram->send(0x99, 46, 127, now());
		QThread::msleep(40);
		return bench.pProgram->takePeaks()[1];
	};
	CHECK(getClosed()>0.3f);
	bench.pProgram->send(0x99, 127, 127, now()); // The crash of this plugin
	CHECK(waitUntil([&]() {return !bench.pProgram->getState().bRunning;}));
	CHECK(waitUntil([&]() {return bench.isReady();}));
	CHECK(getClosed()>0.3f);
	bench.pProgram->send(0xB9, 4, 0, now());
	QThread::msleep(500); // The end of the previous sound
	CHECK(getClosed()<0.01f);
}

TEST(soundprogram, "a plugin plays nothing alone, and nothing is heard while it loads its sounds")
{
	ProgramBench bench;
	bench.pProgram->setPlugin(ProgramBench::getPlugin());
	CHECK(waitUntil([&]() {return bench.isReady();}));
	QThread::msleep(100);
	bench.pProgram->takePeak();
	QThread::msleep(100);
	CHECK_EQUAL(bench.pProgram->takePeak(), 0.f);
	CHECK(bench.hit(126, 127)>0.3f); // Then it does not write its samples any more
	QThread::msleep(50);
	bench.pProgram->takePeak();
	QThread::msleep(100);
	CHECK_EQUAL(bench.pProgram->takePeak(), 0.f);
	CHECK(bench.hit(38, 127)>0.3f);
}

TEST(soundprogram, "the sound card is opened again after its window, not behind it")
{
	ProgramBench bench;
	bench.pProgram->setPlugin(ProgramBench::getPlugin());
	bench.pProgram->setCard(SoundProgram::Card{true, "modal"});
	CHECK(waitUntil([&]() {return bench.isReady();}));
	int count = 0;
	bool bStopped = false;
	QObject::connect(bench.pProgram.get(), &SoundProgram::signalChanged, [&]()
	{
		++count;
		bStopped = bStopped || !bench.pProgram->getState().bRunning;
	});
	bench.pProgram->showCardPanel();
	waitUntil([]() {return false;}, 500);
	CHECK_EQUAL(count, 0);
	CHECK(waitUntil([&]() {return count>0;}));
	waitUntil([]() {return false;}, 300);
	CHECK(!bStopped && bench.isReady());
	CHECK(bench.hit(38, 127)>0.3f);

	// Another card is chosen meanwhile
	bench.pProgram->showCardPanel();
	waitUntil([]() {return false;}, 100);
	bench.pProgram->setCard(SoundProgram::Card{true, "4"});
	CHECK(waitUntil([&]() {return bench.isReady();}));
	CHECK_EQUAL(bench.pProgram->getState().channelCount, 4);
	CHECK(bench.pProgram->getState().error.isEmpty());
}

TEST(soundprogram, "a plugin which refuses the sound card is told, and comes back with another one")
{
	ProgramBench bench;
	bench.pProgram->setCard(SoundProgram::Card{false, "44100 Hz"});
	bench.pProgram->setPlugin(ProgramBench::getPlugin());
	CHECK(waitUntil([&]() {return bench.pProgram->getState().bRunning && !bench.pProgram->getState().error.isEmpty();}));
	CHECK(bench.pProgram->getState().error.contains("44100"));
	CHECK(!bench.pProgram->getState().bPluginReady);
	bench.pProgram->setCard(SoundProgram::Card());
	CHECK(waitUntil([&]() {return bench.isReady();}));
	CHECK(bench.pProgram->getState().error.isEmpty());
	CHECK(bench.hit(38, 127)>0);

	// It was ready, then it is refused: the card is opened, and the error stays
	bench.pProgram->setCard(SoundProgram::Card{false, "44100 Hz"});
	CHECK(waitUntil([&]() {return bench.pProgram->getState().bRunning && !bench.pProgram->getState().error.isEmpty();}));
	QThread::msleep(100);
	QCoreApplication::processEvents();
	CHECK(bench.pProgram->getState().error.contains("44100"));
	CHECK(!bench.pProgram->getState().bPluginReady);
}

TEST(soundprogram, "what the user changes in the plugin is found again")
{
	ProgramBench bench;
	bench.pProgram->setPlugin(ProgramBench::getPlugin());
	CHECK(waitUntil([&]() {return bench.isReady();}));
	const float before = bench.hit(38, 127);
	bench.pProgram->showPluginWindow(); // This one sets its volume to one half
	CHECK(waitUntil([&]() {return bench.hit(38, 127)<before*0.6f;}));
	QThread::msleep(500);
	const float after = bench.hit(38, 127);
	CHECK(after>0);

	// It is the one of the exercises as soon as the user leaves its window, which is still open
	const QString key = PluginSounds::get(*bench.pProgram).key;
	int savedCount = 0;
	QObject::connect(bench.pProgram.get(), &SoundProgram::signalPluginSaved, [&savedCount]() {++savedCount;});
	bench.pProgram->savePlugin();
	CHECK(waitUntil([&]() {return savedCount==1;}));
	CHECK(PluginSounds::get(*bench.pProgram).key!=key);
	bench.create();
	CHECK(QFile::exists(SoundProgram::getStatePath(ProgramBench::getPlugin())));
	CHECK(waitUntil([&]() {return bench.isReady();}));
	CHECK(std::abs(bench.hit(38, 127)-after)<before/10);
}

TEST(soundprogram, "each pad of the plugin is recorded for the exercises")
{
	ProgramBench bench;
	PluginSounds::loadingTime = 0;
	CHECK(PluginSounds::get(*bench.pProgram).name.isEmpty());
	bench.pProgram->setPlugin(ProgramBench::getPlugin());
	PluginSounds sounds = PluginSounds::get(*bench.pProgram);
	CHECK_EQUAL(sounds.name.toStdString(), std::string("eProDrums Test Kit"));
	const auto getPeak = [](const DrumSamples::Sound& sound, int channel)
	{
		float peak = 0;
		for (size_t i=size_t(channel); i<sound.size(); i+=2) {peak = std::max(peak, std::abs(sound[i]));}
		return peak;
	};
	DrumSamples samples;
	CHECK_EQUAL(sounds.load(samples).toStdString(), std::string());
	CHECK(samples.getMissing().isEmpty());
	CHECK_EQUAL(samples.getFileCount(), 9*3*3+6+3*3); // The open hi-hat too, and the hits of a roll
	{
		const auto getPeak = [](const DrumSamples::Sound& sound) {return *std::max_element(sound.begin(), sound.end());};
		for (int pad : {int(SongChart::RED), int(SongChart::GREEN)})
		{
			const float normal = getPeak(samples.get(pad, DrumSamples::NORMAL, 0));
			CHECK(getPeak(samples.getLight(pad, 0))<normal && getPeak(samples.getLight(pad, 1))<getPeak(samples.getLight(pad, 0)) && getPeak(samples.getLight(pad, 1))>normal/2);
		}
	}
	for (int pad : DrumSamples::getPads())
	{
		const float soft = getPeak(samples.get(pad, DrumSamples::SOFT, 0), 0);
		const float normal = getPeak(samples.get(pad, DrumSamples::NORMAL, 0), 0);
		const float accent = getPeak(samples.get(pad, DrumSamples::ACCENT, 2), 0);
		CHECK(soft>0.1f && soft<normal/2 && normal<accent && accent>0.85f && accent<0.95f); // As loud as possible
		CHECK(samples.get(pad, DrumSamples::ACCENT, 0).size()<size_t(48000)); // Not the silence after it
	}
	// The note of the closed hi-hat stays closed in this plugin, with any position of the pedal: the open one is another note. Its right side is the pedal
	CHECK_EQUAL(getPeak(samples.getOpenHiHat(DrumSamples::NORMAL, 0), 1), 0.f);
	CHECK(samples.getOpenHiHat(DrumSamples::NORMAL, 0).size()>2*samples.get(SongChart::YELLOW_CYMBAL, DrumSamples::NORMAL, 0).size());
	CHECK(getPeak(samples.get(SongChart::YELLOW_CYMBAL, DrumSamples::NORMAL, 0), 1)>0.3f);

	// Only once
	QElapsedTimer timer;
	timer.start();
	DrumSamples again;
	CHECK(PluginSounds::get(*bench.pProgram).load(again).isEmpty());
	CHECK(timer.elapsed()<700);
	CHECK(again.get(SongChart::KICK, DrumSamples::SOFT, 0)==samples.get(SongChart::KICK, DrumSamples::SOFT, 0));

	// Until something is changed in the plugin or in its notes
	QFile state(SoundProgram::getStatePath(ProgramBench::getPlugin()));
	CHECK(QDir().mkpath(bench.dir.filePath("Plugins")));
	CHECK(state.open(QIODevice::WriteOnly));
	const float silent = 0;
	state.write(reinterpret_cast<const char*>(&silent), sizeof(silent));
	state.close();
	CHECK(PluginSounds::get(*bench.pProgram).key!=sounds.key);
	sounds = PluginSounds::get(*bench.pProgram);
	bench.pProgram->setNotes(KitNotes::CUSTOM, {{38, 127}});
	Trigger snare("Snare", Pad::SNARE);
	snare.inputNotes.insert(DrumNote(38));
	bench.pProgram->setTriggers({snare});
	sounds = PluginSounds::get(*bench.pProgram);
	CHECK(sounds.load(again).contains("has stopped")); // The crash of this plugin: eProDrums goes on
	CHECK(!QDir(bench.dir.filePath("Plugins")).entryList(QDir::Dirs|QDir::NoDotAndDotDot).join(' ').contains(".new"));
}

TEST(soundprogram, "a plugin which crashes is started again, but not for ever")
{
	ProgramBench bench;
	bench.pProgram->setPlugin(ProgramBench::getPlugin());
	CHECK(waitUntil([&]() {return bench.isReady();}));
	for (int i=0; i<2; ++i)
	{
		bench.pProgram->send(0x99, 127, 127, now()); // The crash of this plugin
		CHECK(waitUntil([&]() {return !bench.pProgram->getState().bRunning;}));
		CHECK(bool(AudioOutput::route)); // The clicks of the metronome go on
		CHECK(waitUntil([&]() {return bench.isReady();}));
		CHECK(bench.hit(38, 127)>0);
	}
	bench.pProgram->send(0x99, 127, 127, now());
	CHECK(waitUntil([&]() {return !AudioOutput::route;}));
	QThread::msleep(700);
	QCoreApplication::processEvents();
	CHECK(!bench.pProgram->getState().bRunning);
	CHECK(bench.pProgram->getState().error.contains("crashed"));
	bench.mixer.setLine(SoundMixer::CLICK, SoundMixer::Line{-10, false, 0}); // Not a choice of the plugin
	QThread::msleep(700);
	QCoreApplication::processEvents();
	CHECK(!AudioOutput::route && !bench.pProgram->getState().bRunning);
	CHECK(bench.pProgram->getState().error.contains("crashed"));
	bench.pProgram->setNeeded(true); // The window of the sound card
	CHECK(waitUntil([&]() {return bench.isReady();}));
	bench.pProgram->setNeeded(false);

	// The user can try again
	bench.pProgram->setPlugin(SoundProgram::Plugin());
	bench.pProgram->setPlugin(ProgramBench::getPlugin());
	CHECK(waitUntil([&]() {return bench.isReady();}));
}

TEST(soundprogram, "the metronome changes its output without losing its beats")
{
	ProgramBench bench;
	FakeAudioOutput::Installer installer;
	Metronome metronome;
	std::vector<qint64> times;
	QObject::connect(&metronome, &Metronome::signalBeat, [&times](qint64 time, int) {times.push_back(time);});
	QObject::connect(bench.pProgram.get(), &SoundProgram::signalRouteChanged, &metronome, &Metronome::changeOutput);
	metronome.setRunning(true);
	CHECK(FakeAudioOutput::pInstance!=nullptr);
	bench.pProgram->setCard(SoundProgram::Card{false, "4"});
	CHECK(waitUntil([&]() {return times.size()>=3;}));
	CHECK(metronome.isRunning());
	for (size_t i=2; i<times.size(); ++i)
	{
		CHECK(std::abs(double(times[i]-times[i-1])-500e6)<5e6);
	}
	CHECK(std::abs(double(times.back()-now()))<300e6);
	metronome.setRunning(false);
}
#endif
