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
#include "DrumSamples.h"
#include "FakeAudioOutput.h"
#include "ExercisePlayer.h"
#include "Metronome.h"
#include "MidiEngine.h"
#include "OpusFile.h"
#include "Pad.h"
#include "PortMidiLibrary.h"
#include "Score.h"
#include "ScoreDrums.h"
#include "SngWriter.h"
#include "SongAudio.h"
#include "SongChart.h"
#include "SongMusic.h"

#include <QtCore/QCoreApplication>
#include <QtCore/QDir>
#include <QtCore/QElapsedTimer>
#include <QtCore/QFile>
#include <QtCore/QTemporaryDir>
#include <QtCore/QtEndian>

#include <vorbis/vorbisenc.h>

#include <algorithm>
#include <cmath>
#include <iostream>
#include <thread>

// The sounds of these tests are made here: short notes at known times. No file of a real song is used

namespace
{
	const int RATE = 48000;
	const double PI = 3.14159265358979323846;

	/// A short note at each of these times, in s. Stereo
	std::vector<float> createNotes(double duration, const std::vector<std::pair<double, float>>& notes, int rate=RATE)
	{
		const double DECAY = 0.01;
		std::vector<float> samples(size_t(std::llround(duration*rate))*2);
		for (const std::pair<double, float>& note : notes)
		{
			const long long first = std::llround(note.first*rate);
			for (long long i=0; i<rate/10 && size_t(first+i)<samples.size()/2; ++i)
			{
				const double time = double(i)/rate;
				const float value = float(note.second*std::exp(-time/DECAY)*std::cos(2*PI*880*time));
				samples[size_t(first+i)*2] += value;
				samples[size_t(first+i)*2+1] += value;
			}
		}
		return samples;
	}

	/// A note every half second, each one a bit louder than the one before
	std::vector<std::pair<double, float>> createBeats(int count, double offset, float first=0.1f, float step=0.02f)
	{
		std::vector<std::pair<double, float>> notes;
		for (int i=0; i<count; ++i)
		{
			notes.push_back({offset+0.5*i, first+step*i});
		}
		return notes;
	}

	bool writeFile(const QString& path, const QByteArray& data)
	{
		QFile file(path);
		return file.open(QIODevice::WriteOnly) && file.write(data)==data.size();
	}

	QByteArray toWav(const std::vector<float>& samples, int rate=RATE)
	{
		QByteArray data;
		const auto add = [&data](quint32 value, int size)
		{
			const quint32 little = qToLittleEndian(value);
			data.append(reinterpret_cast<const char*>(&little), size);
		};
		const quint32 size = quint32(samples.size()*sizeof(float));
		data.append("RIFF");
		add(36+size, 4);
		data.append("WAVEfmt ");
		add(16, 4);
		add(3, 2); // Float
		add(2, 2);
		add(quint32(rate), 4);
		add(quint32(rate)*8, 4);
		add(8, 2);
		add(32, 2);
		data.append("data");
		add(size, 4);
		data.append(reinterpret_cast<const char*>(samples.data()), size);
		return data;
	}

	QByteArray toVorbis(const std::vector<float>& samples, int rate)
	{
		QByteArray data;
		vorbis_info info;
		vorbis_info_init(&info);
		if (vorbis_encode_init_vbr(&info, 2, rate, 0.8f)!=0)
		{
			vorbis_info_clear(&info);
			return data;
		}
		vorbis_comment comment;
		vorbis_comment_init(&comment);
		vorbis_dsp_state state;
		vorbis_analysis_init(&state, &info);
		vorbis_block block;
		vorbis_block_init(&state, &block);
		ogg_stream_state stream;
		ogg_stream_init(&stream, 1);
		ogg_packet headers[3];
		vorbis_analysis_headerout(&state, &comment, &headers[0], &headers[1], &headers[2]);
		for (ogg_packet& rHeader : headers)
		{
			ogg_stream_packetin(&stream, &rHeader);
		}
		ogg_page page;
		const auto addPage = [&]()
		{
			data.append(reinterpret_cast<const char*>(page.header), page.header_len);
			data.append(reinterpret_cast<const char*>(page.body), page.body_len);
		};
		while (ogg_stream_flush(&stream, &page)!=0) {addPage();}
		const int frameCount = int(samples.size()/2);
		int position = 0;
		bool bEnd = false;
		while (!bEnd)
		{
			const int count = std::min(1024, frameCount-position);
			if (count>0)
			{
				float** pChannels = vorbis_analysis_buffer(&state, count);
				for (int i=0; i<count; ++i)
				{
					pChannels[0][i] = samples[size_t(position+i)*2];
					pChannels[1][i] = samples[size_t(position+i)*2+1];
				}
			}
			vorbis_analysis_wrote(&state, count);
			position += count;
			while (vorbis_analysis_blockout(&state, &block)==1)
			{
				vorbis_analysis(&block, nullptr);
				vorbis_bitrate_addblock(&block);
				ogg_packet packet;
				while (vorbis_bitrate_flushpacket(&state, &packet)!=0)
				{
					ogg_stream_packetin(&stream, &packet);
					while (!bEnd && ogg_stream_pageout(&stream, &page)!=0)
					{
						addPage();
						bEnd = ogg_page_eos(&page)!=0;
					}
				}
			}
			bEnd = bEnd || count==0;
		}
		while (ogg_stream_flush(&stream, &page)!=0) {addPage();}
		ogg_stream_clear(&stream);
		vorbis_block_clear(&block);
		vorbis_dsp_clear(&state);
		vorbis_comment_clear(&comment);
		vorbis_info_clear(&info);
		return data;
	}

	/// Loudest sample of the left channel in a part, in s
	float getPeak(const std::vector<float>& samples, double begin, double end)
	{
		float peak = 0;
		for (long long i=std::max(0LL, std::llround(begin*RATE)); i<std::llround(end*RATE) && size_t(i)<samples.size()/2; ++i)
		{
			peak = std::max(peak, std::abs(samples[size_t(i)*2]));
		}
		return peak;
	}

	/// Beginning of each note, in s: the first sample which is loud after a silence
	std::vector<double> findNotes(const std::vector<float>& samples, float level)
	{
		std::vector<double> times;
		long long last = -RATE;
		for (size_t i=0; i<samples.size()/2; ++i)
		{
			if (std::abs(samples[i*2])>level)
			{
				if ((long long)(i)-last>RATE/20)
				{
					times.push_back(double(i)/RATE);
				}
				last = (long long)(i);
			}
		}
		return times;
	}

	/// The music of a generator, the drums are added to it
	std::vector<float> generate(const SongMusic::Plan& plan, double duration, float drumsVolume=0)
	{
		SongMusic::Generator generator(plan);
		const int count = int(std::llround(duration*RATE));
		std::vector<float> music(size_t(count)*2);
		std::vector<float> drums(size_t(count)*2);
		for (int done=0; done<count; done+=1000) // Not all at once, as the player
		{
			generator.read(music.data()+size_t(done)*2, drums.data()+size_t(done)*2, std::min(1000, count-done));
		}
		for (size_t i=0; i<music.size(); ++i)
		{
			music[i] += drumsVolume*drums[i];
		}
		return music;
	}

	bool isNear(double value, double expected, double tolerance) {return std::abs(value-expected)<=tolerance;}

	/// A song with a note every half second from the first note of its chart, and drums between them
	struct TestSong
	{
		static constexpr double DELAY = 0.25;

		TestSong()
		{
			QDir(dir.path()).mkdir("song");
			path = dir.filePath("song");
			writeFile(path+"/song.wav", toWav(createNotes(12, createBeats(22, DELAY))));
			writeFile(path+"/drums.wav", toWav(createNotes(12, createBeats(22, DELAY+0.125, 0.3f, 0))));
			writeFile(path+"/crowd.wav", toWav(createNotes(12, createBeats(22, DELAY+0.2, 0.9f, 0))));
			writeFile(path+"/song.ini", "[song]\nname = Test\ndelay = 250\n");
		}

		/// Loudness of the note of the music at this time of the chart
		static float getLevel(double time) {return float(0.1+0.02*std::round(time/0.5));}

		QTemporaryDir	dir;
		QString			path;
	};
}

TEST(music, "the sound files of a song are found, and its drums are apart")
{
	QTemporaryDir dir;
	const QByteArray sound = toWav(createNotes(1, {{0.5, 0.5f}}));
	for (const char* pName : {"song.wav", "guitar.wav", "rhythm.wav", "vocals_1.wav", "drums.wav", "drums_2.wav", "crowd.wav", "preview.wav", "other.wav"})
	{
		CHECK(writeFile(dir.filePath(pName), sound));
	}
	SongAudio::Files files = SongAudio::find(dir.path());
	QStringList names;
	for (const QString& path : files.paths+files.drumPaths) {names << QFileInfo(path).fileName();}
	CHECK_EQUAL(names.join(' ').toStdString(), std::string("song.wav guitar.wav rhythm.wav vocals_1.wav drums.wav drums_2.wav"));
	CHECK_EQUAL(int(files.drumPaths.size()), 2);
	CHECK_EQUAL(files.delay, 0.);

	// The delay of the notes
	CHECK(writeFile(dir.filePath("song.ini"), "[Song]\nname = Test\ndelay = -120\n"));
	CHECK(isNear(SongAudio::find(dir.path()).delay, -0.12, 1e-9));
	CHECK(writeFile(dir.filePath("song.ini"), "[Song]\ndelay = 0\ndelay_seconds = 0.5\n"));
	CHECK(isNear(SongAudio::find(dir.path()).delay, 0.5, 1e-9));

	// As in YARG, the offset of a chart file is the delay when song.ini gives none, and when the notes are read in this file
	const QByteArray chart = "[Song]\n{\n  Name = \"Test\"\n  Offset = 0.35\n  Resolution = 192\n}\n[SyncTrack]\n{\n  0 = B 120000\n}\n[Events]\n{\n  0 = E \"Offset = 9\"\n}\n";
	CHECK(writeFile(dir.filePath("notes.chart"), chart));
	CHECK(isNear(SongAudio::find(dir.path()).delay, 0.5, 1e-9));
	CHECK(writeFile(dir.filePath("song.ini"), "[Song]\nname = Test\n"));
	CHECK(isNear(SongAudio::find(dir.path()).delay, 0.35, 1e-9));
	CHECK(writeFile(dir.filePath("notes.mid"), "MThd"));
	CHECK_EQUAL(SongAudio::find(dir.path()).delay, 0.);
	CHECK(QFile::remove(dir.filePath("notes.mid")));
	CHECK(writeFile(dir.filePath("notes.chart"), QByteArray(chart).replace("  Offset = 0.35\n", "")));
	CHECK_EQUAL(SongAudio::find(dir.path()).delay, 0.);

	// The same files in one file, with the delay in its header
	const std::vector<std::pair<QString, QByteArray>> parts = {{"Song.wav", sound}, {"guitar.wav", sound}, {"guitar.flac", sound}, {"vocals_1.wav", sound}, {"drums.wav", sound}, {"DRUMS_2.WAV", sound},
		{"crowd.wav", sound}, {"preview.wav", sound}, {"notes.mid", "MThd"}};
	const QString one = dir.filePath("Test.sng");
	CHECK(SngWriter::save(one, {{"name", "Test"}, {"delay", "-120"}}, parts));
	files = SongAudio::find(one);
	CHECK_EQUAL((files.paths+files.drumPaths).join(' ').toStdString(), QString("%1/song.wav %1/guitar.wav %1/vocals_1.wav %1/drums.wav %1/drums_2.wav").arg(one).toStdString());
	CHECK_EQUAL(int(files.drumPaths.size()), 2);
	CHECK(isNear(files.delay, -0.12, 1e-9));
	CHECK(SngWriter::save(one, {{"name", "Test"}}, {{"song.wav", sound}, {"notes.chart", chart}}));
	CHECK(isNear(SongAudio::find(one).delay, 0.35, 1e-9));
	CHECK(SngWriter::save(one, {{"delay_seconds", "0.5"}}, {{"song.wav", sound}, {"notes.chart", chart}}));
	CHECK(isNear(SongAudio::find(one).delay, 0.5, 1e-9));
	CHECK(SngWriter::save(one, {{"name", "Test"}}, {{"drums.wav", sound}, {"notes.mid", "MThd"}}));
	CHECK(SongAudio::find(one).isEmpty());
	CHECK(writeFile(one, "Not a song"));
	CHECK(SongAudio::find(one).isEmpty());

	// Not a song with sound
	QTemporaryDir empty;
	CHECK(SongAudio::find(empty.path()).isEmpty());
	CHECK(SongAudio::find(dir.filePath("song.wav")).isEmpty());
	CHECK(SongAudio::find(QString()).isEmpty());
	CHECK(writeFile(empty.filePath("drums.wav"), sound));
	CHECK(SongAudio::find(empty.path()).isEmpty());
	CHECK(SongAudio::find(empty.path()).drumPaths.isEmpty());
}

TEST(music, "a sound file is read from any place, in each format")
{
	QTemporaryDir dir;
	const std::vector<std::pair<double, float>> notes = {{1., 0.5f}, {2.5, 0.25f}};
	CHECK(writeFile(dir.filePath("plain.wav"), toWav(createNotes(3, notes))));
	CHECK(writeFile(dir.filePath("slow.wav"), toWav(createNotes(3, notes, 44100), 44100)));
	CHECK(writeFile(dir.filePath("vorbis.ogg"), toVorbis(createNotes(3, notes, 44100), 44100)));
	CHECK(writeFile(dir.filePath("opus.opus"), OpusFile::write(createNotes(3, notes), 128000, "Test")));
	CHECK(writeFile(dir.filePath("opus.ogg"), OpusFile::write(createNotes(3, notes), 128000, "Test"))); // The name does not tell the format
	CHECK(writeFile(dir.filePath("text.ogg"), "Not a sound"));
	CHECK(!SongAudio::openFile(dir.filePath("text.ogg")));
	CHECK(!SongAudio::openFile(dir.filePath("missing.ogg")));
	CHECK(!SongAudio().open({dir.filePath("text.ogg")}));

	// The same files in a song in one file, after a file which shifts them
	const auto load = [&](const char* pName)
	{
		QFile file(dir.filePath(pName));
		CHECK(file.open(QIODevice::ReadOnly));
		return std::make_pair(QString(pName), file.readAll());
	};
	const QString one = dir.filePath("Test.sng");
	CHECK(SngWriter::save(one, {{"name", "Test"}}, {{"notes.mid", QByteArray(1237, 'n')}, load("plain.wav"), load("slow.wav"), load("vorbis.ogg"), load("opus.opus"), load("opus.ogg"), load("text.ogg")}));
	CHECK(!SongAudio::openFile(one+"/text.ogg") && !SongAudio::openFile(one+"/missing.ogg") && !SongAudio::openFile(one+"/notes.mid"));

	for (const QString& name : {"plain.wav", "slow.wav", "vorbis.ogg", "opus.opus", "opus.ogg", "Test.sng/plain.wav", "Test.sng/slow.wav", "Test.sng/vorbis.ogg", "Test.sng/opus.opus", "Test.sng/opus.ogg"})
	{
		const QByteArray text = name.toUtf8();
		const char* pName = text.constData();
		const bool bExact = name.endsWith("plain.wav");
		const double tolerance = bExact ? 0.5/RATE : 0.002;
		SongAudio audio;
		CHECK(audio.open({dir.filePath(pName)}));

		// From the beginning
		std::vector<float> samples(size_t(3*RATE)*2);
		audio.read(samples.data(), 3*RATE);
		std::vector<double> times = findNotes(samples, 0.1f);
		CHECK_EQUAL(int(times.size()), 2);
		if (times.size()!=2)
		{
			std::cerr << "  " << pName << std::endl;
			continue;
		}
		CHECK(isNear(times[0], 1, tolerance));
		CHECK(isNear(times[1], 2.5, tolerance));
		CHECK(isNear(getPeak(samples, 0.99, 1.01), 0.5, bExact ? 1e-6 : 0.1));

		// From the middle, then before the beginning: silence comes first
		samples.assign(size_t(RATE)*2, 0.f);
		audio.seek(2.4);
		audio.read(samples.data(), RATE);
		times = findNotes(samples, 0.1f);
		CHECK_EQUAL(int(times.size()), 1);
		CHECK(!times.empty() && isNear(times[0], 0.1, tolerance));
		CHECK_EQUAL(getPeak(samples, 0.7, 1), 0.f); // After the end
		samples.assign(size_t(2*RATE)*2, 0.f);
		audio.seek(-0.5);
		audio.read(samples.data(), 2*RATE);
		times = findNotes(samples, 0.1f);
		CHECK_EQUAL(int(times.size()), 1);
		CHECK(!times.empty() && isNear(times[0], 1.5, tolerance));
		CHECK_EQUAL(getPeak(samples, 0, 0.5), 0.f);
	}

	// Several files are heard together
	SongAudio audio;
	CHECK(audio.open({dir.filePath("plain.wav"), one+"/slow.wav", dir.filePath("text.ogg")}));
	std::vector<float> samples(size_t(2*RATE)*2);
	audio.read(samples.data(), 2*RATE);
	CHECK(getPeak(samples, 0.99, 1.01)>0.8);
}

TEST(music, "the bars are played after the music of the count, then again, at the tempo of the song")
{
	const TestSong song;
	SongMusic::Plan plan;
	plan.paths = {song.path+"/song.wav"};
	plan.drumPaths = {song.path+"/drums.wav"};
	plan.delay = TestSong::DELAY;
	plan.begin = 5;
	plan.end = 7;
	plan.count = 1;
	plan.passCount = 2;
	const std::vector<float> music = generate(plan, 6);

	// The count is the second 4 of the song, then the bars from 5 to 7, twice. Each note has its own loudness
	const double chart[] = {4, 4.5, 5, 5.5, 6, 6.5, 5, 5.5, 6, 6.5};
	const std::vector<double> times = findNotes(music, 0.05f);
	CHECK_EQUAL(int(times.size()), 10);
	for (size_t i=1; i<times.size() && i<10; ++i) // The very first note fades in
	{
		CHECK(isNear(times[i], 0.5*i, 0.5/RATE));
		CHECK(isNear(getPeak(music, 0.5*i, 0.5*i+0.001), TestSong::getLevel(chart[i]), 1e-4));
	}
	CHECK_EQUAL(getPeak(music, 5, 6), 0.f); // Nothing after the last pass

	// The drums of the song, when they are asked
	const std::vector<float> withDrums = generate(plan, 6, 1);
	CHECK(getPeak(music, 0.625, 0.626)<1e-4);
	CHECK(isNear(getPeak(withDrums, 0.625, 0.626), 0.3, 1e-4));
	CHECK(isNear(getPeak(withDrums, 3.125, 3.126), 0.3, 1e-4));

	// Until the end
	plan.passCount = 0;
	CHECK_EQUAL(int(findNotes(generate(plan, 10), 0.05f).size()), 20);

	// A song without the files of its drums, and one which is not found
	plan.drumPaths.clear();
	CHECK(getPeak(generate(plan, 2, 1), 0.625, 0.626)<1e-4);
	plan.paths = {song.path+"/missing.wav"};
	CHECK(!SongMusic::Generator(plan).isOpen());
	CHECK_EQUAL(getPeak(generate(plan, 2), 0, 2), 0.f);
}

TEST(music, "each instrument has its volume and its output")
{
	QTemporaryDir dir;
	CHECK(writeFile(dir.filePath("guitar.wav"), toWav(createNotes(4, {{0.5, 0.4f}}))));
	CHECK(writeFile(dir.filePath("bass.wav"), toWav(createNotes(4, {{1, 0.4f}}))));
	CHECK(writeFile(dir.filePath("drums.wav"), toWav(createNotes(4, {{1.5, 0.4f}}))));
	SongMusic::Plan plan;
	plan.paths = {dir.filePath("guitar.wav"), dir.filePath("bass.wav")};
	plan.drumPaths = {dir.filePath("drums.wav")};
	plan.end = 4;
	plan.passCount = 1;
	const std::shared_ptr<SoundMixer::Levels> pLevels = std::make_shared<SoundMixer::Levels>();
	pLevels->gains[SoundMixer::GUITAR] = 0.5f;
	pLevels->pairs[SoundMixer::BASS] = 1;
	pLevels->pairs[SoundMixer::OTHER_DRUMS] = 5; // An output which is not there any more: the first one
	SongMusic song(plan, pLevels);
	song.setVolume(1);
	song.setDrumsVolume(1);
	std::vector<float> outputs[2];
	const int BLOCK = 480;
	for (long long position=0; position<2*RATE; position+=BLOCK)
	{
		CHECK(song.waitFor(position+BLOCK, 5000));
		std::vector<float> blocks[2] = {std::vector<float>(2*BLOCK), std::vector<float>(2*BLOCK)};
		AudioOutput::Pairs pairs;
		pairs.count = 2;
		pairs.pSamples[0] = blocks[0].data();
		pairs.pSamples[1] = blocks[1].data();
		song.render(pairs, BLOCK, position);
		for (int i=0; i<2; ++i) {outputs[i].insert(outputs[i].end(), blocks[i].begin(), blocks[i].end());}
	}
	CHECK(isNear(getPeak(outputs[0], 0.45, 0.55), 0.2, 1e-3));
	CHECK(getPeak(outputs[1], 0.45, 0.55)<1e-4);
	CHECK(getPeak(outputs[0], 0.95, 1.05)<1e-4);
	CHECK(isNear(getPeak(outputs[1], 0.95, 1.05), 0.4, 1e-3));
	CHECK(isNear(getPeak(outputs[0], 1.45, 1.55), 0.4, 1e-3));

	// The level of each one, and of the groups
	const auto isPeak = [&pLevels](int channel, double peak) {return isNear(pLevels->peaks[size_t(channel)].load(), peak, 1e-3);};
	CHECK(isPeak(SoundMixer::GUITAR, 0.2) && isPeak(SoundMixer::BASS, 0.4) && isPeak(SoundMixer::OTHER_DRUMS, 0.4) && isPeak(SoundMixer::KICK, 0));
	CHECK(isPeak(SoundMixer::BAND, 0.4) && isPeak(SoundMixer::DRUMS, 0.4) && isPeak(SoundMixer::MUSIC, 0.4));
}

TEST(music, "the level of a group is the one of the sum of its instruments")
{
	QTemporaryDir dir;
	SongMusic::Plan plan;
	for (const char* pName : {"guitar.wav", "bass.wav", "drums.wav"})
	{
		CHECK(writeFile(dir.filePath(pName), toWav(createNotes(2, {{0.5, 0.6f}}))));
		(QString(pName)=="drums.wav" ? plan.drumPaths : plan.paths) << dir.filePath(pName);
	}
	plan.end = 2;
	plan.passCount = 1;
	const std::shared_ptr<SoundMixer::Levels> pLevels = std::make_shared<SoundMixer::Levels>();
	SongMusic song(plan, pLevels);
	song.setVolume(1);
	song.setDrumsVolume(0.5);
	CHECK(song.waitFor(RATE, 5000));
	std::vector<float> samples(size_t(RATE)*2);
	song.render(AudioOutput::Pairs(samples.data()), RATE, 0);
	const auto isPeak = [&pLevels](int channel, double peak) {return isNear(pLevels->peaks[size_t(channel)].load(), peak, 2e-3);};
	CHECK(isPeak(SoundMixer::GUITAR, 0.6) && isPeak(SoundMixer::BASS, 0.6) && isPeak(SoundMixer::DRUMS, 0.3));
	CHECK(isPeak(SoundMixer::BAND, 1.2) && isPeak(SoundMixer::MUSIC, 1.5));
	CHECK(isNear(getPeak(samples, 0.4, 0.6), 1.5, 2e-3));
}

TEST(music, "slower or faster, each note stays at its place")
{
	// Notes which are not regular: a wrong place would be seen
	QTemporaryDir dir;
	const std::vector<double> chart = {4.1, 4.6, 5, 5.3, 6.1, 6.4, 6.9, 7.7, 8.2, 9.4}; // The last one is after the bars
	std::vector<std::pair<double, float>> notes;
	for (double time : chart) {notes.push_back({time, 0.5f});}
	CHECK(writeFile(dir.filePath("song.wav"), toWav(createNotes(70, notes))));
	for (const double speed : {0.5, 0.8, 1.25})
	{
		SongMusic::Plan plan;
		plan.paths = {dir.filePath("song.wav")};
		plan.begin = 5;
		plan.end = 9;
		plan.speed = speed;
		plan.count = 1/speed;
		plan.passCount = 2;
		const double pass = plan.getPassDuration();
		const std::vector<float> music = generate(plan, plan.count+2*pass+1);
		std::vector<double> expected;
		for (int i=0; i<2; ++i)
		{
			for (double time : chart)
			{
				if ((i==0 || time>=5) && time<9-0.02)
				{
					expected.push_back(plan.count+i*pass+(time-5)/speed);
				}
			}
		}
		const std::vector<double> times = findNotes(music, 0.1f);
		CHECK_EQUAL(int(times.size()), int(expected.size()));
		double worst = 0;
		for (size_t i=0; i<times.size() && i<expected.size(); ++i)
		{
			worst = std::max(worst, std::abs(times[i]-expected[i]));
		}
		CHECK(worst<0.015);
		CHECK_EQUAL(getPeak(music, plan.count+2*pass+0.01, plan.count+2*pass+1), 0.f);
	}

	// A whole minute: the last note is not late, and the computer has time to do it
	std::vector<std::pair<double, float>> beats;
	for (int i=0; i<60; ++i) {beats.push_back({double(i), 0.5f});}
	CHECK(writeFile(dir.filePath("song.wav"), toWav(createNotes(61, beats))));
	SongMusic::Plan plan;
	plan.paths = {dir.filePath("song.wav")};
	plan.drumPaths = plan.paths;
	plan.end = 60;
	plan.speed = 0.8;
	QElapsedTimer timer;
	timer.start();
	const std::vector<float> music = generate(plan, 75);
	const double seconds = timer.elapsed()/1000.;
	const std::vector<double> times = findNotes(music, 0.1f);
	CHECK_EQUAL(int(times.size()), 60);
	CHECK(!times.empty() && isNear(times.back(), 59/0.8, 0.015));
	CHECK(seconds<75/4.);
}

namespace
{
	/// Four bars of 2/4 at 120 bpm, a snare at the beginning of each one
	Score createScore(const QString& song)
	{
		QString notes = "music\n";
		for (int i=0; i<4; ++i) {notes += QString("written %1 %2 0.0 0 snare\n").arg(0.5*i).arg(i+1);}
		notes += "length 2.0\nscore\nsignature 0.0 2 4\ntempo 0.0 120.0\n";
		for (int i=0; i<4; ++i) {notes += QString("note %1 %2\n").arg(i+1).arg(0.5*i);}
		Score score;
		CHECK_EQUAL(score.load("<svg/>", notes.toUtf8()).toStdString(), "");
		score.source = song+"\\version \"2.26.0\"\n";
		return score;
	}

	/// What the exercise sends to the device, in real time for the thread which reads the files. @return The music, from the first click
	std::vector<float> play(double duration)
	{
		FakeAudioOutput* pOutput = FakeAudioOutput::pInstance.load();
		std::this_thread::sleep_for(std::chrono::milliseconds(300)); // The files are opened
		const int START = RATE/10;
		pOutput->play(START, 0);
		for (int done=0; done<std::llround(duration*RATE); done+=RATE/4)
		{
			pOutput->play(RATE/4, 0);
			std::this_thread::sleep_for(std::chrono::milliseconds(30));
		}
		return std::vector<float>(pOutput->music.begin()+START*2, pOutput->music.end());
	}
}

TEST(music, "the music in another key: each note is at its place, and the drums do not change")
{
	QTemporaryDir dir;
	const int SECONDS = 6;
	std::vector<float> tone(size_t(RATE)*SECONDS*2);
	for (size_t i=0; i<tone.size(); ++i) {tone[i] = float(0.3*std::sin(2*PI*440*double(i/2)/RATE));}
	CHECK(writeFile(dir.filePath("song.wav"), toWav(tone)));
	CHECK(writeFile(dir.filePath("vocals.wav"), toWav(tone)));
	CHECK(writeFile(dir.filePath("drums.wav"), toWav(tone)));
	CHECK(writeFile(dir.filePath("guitar.wav"), toWav(createNotes(SECONDS, createBeats(11, 0.25, 0.5f, 0)))));
	const auto getFrequency = [](const std::vector<float>& samples) // From the crossings of zero
	{
		int count = 0;
		size_t first = 0;
		size_t last = 0;
		for (size_t i=size_t(RATE)+1; i<size_t(RATE)*3; ++i)
		{
			if (samples[(i-1)*2]<0 && samples[i*2]>=0)
			{
				first = count==0 ? i : first;
				last = i;
				++count;
			}
		}
		return count<2 ? 0 : double(count-1)*RATE/double(last-first);
	};
	SongMusic::Plan plan;
	plan.end = SECONDS;
	for (int key : {-12, -3, -1, 0, 2, 12})
	{
		plan.key = key;
		for (const char* pName : {"song.wav", "vocals.wav"})
		{
			plan.paths = QStringList{dir.filePath(pName)};
			plan.drumPaths.clear();
			CHECK(isNear(getFrequency(generate(plan, 3)), 440*std::pow(2., key/12.), 1));
		}
		plan.paths = QStringList{dir.filePath("guitar.wav")};
		plan.drumPaths = QStringList{dir.filePath("drums.wav")};
		const std::vector<double> times = findNotes(generate(plan, SECONDS), 0.1f);
		CHECK_EQUAL(int(times.size()), 11);
		for (size_t i=0; i<times.size(); ++i) {CHECK(isNear(times[i], 0.25+0.5*double(i), 0.012));}
		CHECK(key!=12 && key!=-12 ? true : isNear(getFrequency([&]()
		{
			SongMusic::Generator generator(plan);
			std::vector<float> music(size_t(RATE)*3*2);
			std::vector<float> drums(music.size());
			generator.read(music.data(), drums.data(), RATE*3);
			return drums;
		}()), 440, 1));
	}
}

TEST(music, "silence of the music between two repetitions, for the clicks")
{
	const TestSong song;
	SongMusic::Plan plan;
	plan.paths = {song.path+"/song.wav"};
	plan.delay = TestSong::DELAY;
	plan.begin = 5;
	plan.end = 7;
	plan.count = 1;
	plan.passCount = 2;
	plan.gap = 1.5;
	const std::vector<float> music = generate(plan, 8);
	const double chart[] = {4, 4.5, 5, 5.5, 6, 6.5, 5, 5.5, 6, 6.5};
	const double expected[] = {0, 0.5, 1, 1.5, 2, 2.5, 4.5, 5, 5.5, 6};
	const std::vector<double> times = findNotes(music, 0.05f);
	CHECK_EQUAL(int(times.size()), 10);
	for (size_t i=1; i<times.size() && i<10; ++i)
	{
		CHECK(isNear(times[i], expected[i], 0.5/RATE));
		CHECK(isNear(getPeak(music, expected[i], expected[i]+0.001), TestSong::getLevel(chart[i]), 1e-4));
	}
	CHECK_EQUAL(getPeak(music, 3, 4.48), 0.f);
	CHECK_EQUAL(getPeak(music, 6.5, 8), 0.f);

	// From any place: the same sound as from the beginning, after the short time in which it comes
	for (double begin : {0.6, 1.2, 2.995, 3.2, 4.49, 4.7, 6.1, 6.495, 7.})
	{
		SongMusic::Generator generator(plan);
		const long long frame = generator.seek(std::llround(begin*RATE));
		CHECK(frame>=std::llround(begin*RATE) && frame<=std::llround(begin*RATE)+RATE/50);
		std::vector<float> samples(size_t(RATE)*2);
		std::vector<float> drums(samples.size());
		generator.read(samples.data(), drums.data(), RATE);
		double worst = 0;
		for (size_t i=size_t(RATE)/50; i<size_t(RATE); ++i)
		{
			const size_t index = size_t(frame)+i;
			worst = std::max(worst, double(std::abs(samples[i*2]-(index<music.size()/2 ? music[index*2] : 0.f))));
		}
		CHECK(worst<1e-6);
	}
}

TEST(music, "a score knows the bars of its song")
{
	const QString link = "% title: Test\n%% song: abc123\n%% song-tempo: 120\n%% song-times: 4.0000 5.0000 6.0500 7.0000 8.0000\n";
	const Score score = createScore(link);
	CHECK_EQUAL(score.getMeasureCount(), 4);
	const Score::Song& song = score.getSong();
	CHECK_EQUAL(song.id.toStdString(), std::string("abc123"));
	CHECK_EQUAL(song.tempo, 120.);
	CHECK_EQUAL(int(song.times.size()), 5);
	CHECK(song.write().contains("%% song-times: 4.0000 5.0000 6.0500 7.0000 8.0000\n"));
	CHECK(Score::Song(createScore(song.write()).getSong()).times==song.times);

	// Each bar lasts as long as in the song, also at another tempo
	CHECK(isNear(score.getDuration(1, 120), 1.05, 1e-9));
	CHECK(isNear(score.getDuration(2, 120), 0.95, 1e-9));
	CHECK(isNear(score.getDuration(1, 60), 2.1, 1e-9));
	CHECK(isNear(score.getDuration(120), 4, 1e-9));

	// Without a song, or with other bars: the written tempo
	CHECK(createScore(QString()).getSong().isEmpty());
	CHECK(isNear(createScore(QString()).getDuration(1, 120), 1, 1e-9));
	CHECK(createScore("%% song: abc\n%% song-tempo: 120\n%% song-times: 4 5 6 7\n").getSong().isEmpty());
	CHECK(createScore("%% song: abc\n%% song-tempo: 120\n%% song-times: 4 5 6 5 8\n").getSong().isEmpty());
	CHECK(createScore("%% song: abc\n%% song-tempo: 0\n%% song-times: 4 5 6 7 8\n").getSong().isEmpty());
	CHECK(createScore("%% song-tempo: 120\n%% song-times: 4 5 6 7 8\n").getSong().isEmpty());

	// The same notes without these comments, or with the ones of another text: an exercise made before can learn its song
	const QString plain = "%% title: Test\n%% instructions: A song.\n\\version \"2.26.0\"\n\\score { }\n";
	const QString linked = "%% title: Test\n%% instructions: A song.\n"+song.write()+"\\version \"2.26.0\"\n\\score { }\n";
	CHECK_EQUAL(Score::Song::remove(linked).toStdString(), plain.toStdString());
	CHECK_EQUAL(Score::Song::remove(plain).toStdString(), plain.toStdString());
	CHECK_EQUAL(Score::Song::copy(linked, plain).toStdString(), linked.toStdString());
	CHECK_EQUAL(Score::Song::copy(linked, linked).toStdString(), linked.toStdString());
	CHECK_EQUAL(Score::Song::copy(plain, linked).toStdString(), plain.toStdString());
	CHECK_EQUAL(Score::Song::copy(linked, "sn4").toStdString(), (song.write()+"sn4").toStdString());

	// The source is changed: read again
	Score changed = score;
	changed.source = "\\version \"2.26.0\"\n";
	CHECK(changed.getSong().isEmpty());
	CHECK(!score.getSong().isEmpty());
}

TEST(music, "the music of the song is played with its exercise, on the clicks")
{
	FakeAudioOutput::Installer installer;
	const TestSong song;
	const Score score = createScore("%% song: abc123\n%% song-tempo: 120\n%% song-times: 4.0000 5.0000 6.0000 7.0000 8.0000\n");
	Metronome metronome;
	MidiEngine engine;
	ExercisePlayer player(&metronome, &engine);
	QStringList asked;
	player.setMusicFunction([&](const QString& songId) {asked << songId; return SongAudio::find(song.path);});
	player.setScore(score);

	// Not asked
	player.start(120, 1);
	CHECK(player.isPlaying());
	CHECK(!player.isMusicPlaying());
	CHECK_EQUAL(getPeak(play(1), 0, 1), 0.f);
	player.stop();
	CHECK(asked.isEmpty());

	// The bars 2 and 3, twice, after a bar of count: the notes of the song are on the clicks, at the same places as in the song
	player.setMusic(true);
	player.start(120, 2, 1, 2);
	CHECK(player.isMusicPlaying());
	CHECK_EQUAL(asked.join(' ').toStdString(), std::string("abc123"));
	std::vector<float> music = play(6);
	const double chart[] = {4, 4.5, 5, 5.5, 6, 6.5, 5, 5.5, 6, 6.5};
	std::vector<double> times = findNotes(music, 0.05f);
	CHECK_EQUAL(int(times.size()), 10);
	for (size_t i=1; i<times.size() && i<10; ++i)
	{
		CHECK(isNear(times[i], 0.5*i, 0.5/RATE));
		CHECK(isNear(getPeak(music, 0.5*i, 0.5*i+0.001), TestSong::getLevel(chart[i]), 1e-4));
	}
	CHECK_EQUAL(getPeak(music, 5, 6), 0.f);
	CHECK(getPeak(music, 0.625, 0.626)<1e-4); // No drums, and never the crowd
	CHECK(getPeak(music, 0.7, 0.701)<1e-4);
	player.stop();
	CHECK(!player.isMusicPlaying());

	// The volumes, also while playing
	player.setMusicVolume(0.5);
	player.setSongDrumsVolume(1);
	player.start(120, 0);
	music = play(1);
	CHECK(isNear(getPeak(music, 0.5, 0.501), 0.5*TestSong::getLevel(3.5), 1e-4)); // The count is the bar before the first one
	CHECK(isNear(getPeak(music, 0.625, 0.626), 0.5*0.3, 1e-4)); // The volume of the music is the one of the whole song
	player.setSongDrumsVolume(0);
	player.setMusicVolume(1);
	music = play(1);
	const size_t last = music.size()/2-size_t(RATE);
	const std::vector<float> end(music.begin()+last*2, music.end());
	CHECK(getPeak(end, 0, 1)>0.1f);
	CHECK(getPeak(end, 0.025, 0.026)<1e-4 && getPeak(end, 0.525, 0.526)<1e-4); // The second part begins 0.1 s later
	player.stop();

	// Started without the music, then asked while playing, by a solo: it is at its place. The sounds of each call of play() are after the previous ones
	player.setMusic(false);
	player.start(120, 0);
	play(2);
	player.setMusic(true);
	CHECK(player.isMusicPlaying());
	play(1); // Until 3.1 s
	music = play(1);
	CHECK_EQUAL(getPeak(music, 0, 2), 0.f);
	CHECK(isNear(getPeak(music, 3.5, 3.501), TestSong::getLevel(6.5), 1e-4));
	CHECK(getPeak(music, 3.3, 3.45)<1e-4);
	player.setMusic(false);
	CHECK_EQUAL(getPeak(play(1), 4.25, 5.2), 0.f);
	player.setMusic(true);

	// The sounds go to another output: the count again, with the music, and nothing of what was played before
	metronome.changeOutput();
	CHECK(player.isPlaying() && player.isMusicPlaying());
	CHECK_EQUAL(int(player.getState()), int(ExercisePlayer::COUNTING));
	music = play(2);
	CHECK(isNear(getPeak(music, 0.5, 0.501), TestSong::getLevel(3.5), 1e-4));
	CHECK(isNear(getPeak(music, 1.5, 1.501), TestSong::getLevel(4.5), 1e-4));
	player.stop();

	// Twice slower: the same notes, twice later, at the same pitch
	player.start(60, 1, 1, 2);
	music = play(7);
	times = findNotes(music, 0.03f);
	times.erase(std::remove_if(times.begin(), times.end(), [](double time) {return time>5.5;}), times.end()); // The note after the last bar begins to be heard: a slower attack is longer
	CHECK_EQUAL(int(times.size()), 6);
	for (size_t i=1; i<times.size() && i<6; ++i)
	{
		CHECK(isNear(times[i], double(i), 0.015));
	}
	player.stop();

	// A song which is not found, and a score without a song
	player.setMusicFunction([](const QString&) {return SongAudio::Files();});
	player.start(120, 1);
	CHECK(player.isPlaying() && !player.isMusicPlaying());
	player.stop();
	player.setMusicFunction([&](const QString&) {return SongAudio::find(song.path);});
	player.setScore(createScore(QString()));
	player.start(120, 1);
	CHECK(player.isPlaying() && !player.isMusicPlaying());
	CHECK_EQUAL(getPeak(play(1), 0, 1), 0.f);
	player.stop();
}

namespace
{
	/// Short sounds for each pad with their own loudness, and an open hi-hat which rings
	std::shared_ptr<const DrumSamples> createDrumSamples()
	{
		const QTemporaryDir dir;
		writeFile(dir.filePath("kick.wav"), toWav(createNotes(0.05, {{0, 0.5f}})));
		writeFile(dir.filePath("snare.wav"), toWav(createNotes(0.05, {{0, 0.25f}})));
		writeFile(dir.filePath("snare soft.wav"), toWav(createNotes(0.05, {{0, 0.05f}})));
		writeFile(dir.filePath("snare accent.wav"), toWav(createNotes(0.05, {{0, 1.f}})));
		writeFile(dir.filePath("hihat.wav"), toWav(createNotes(0.05, {{0, 0.1f}})));
		std::vector<float> ring(size_t(RATE*3)*2);
		for (size_t i=0; i<ring.size(); ++i) {ring[i] = i/2%2==0 ? 0.125f : -0.125f;}
		writeFile(dir.filePath("Hihat Open.wav"), toWav(ring));
		const std::shared_ptr<DrumSamples> pSamples = std::make_shared<DrumSamples>();
		CHECK_EQUAL(pSamples->load(dir.path()).toStdString(), std::string());
		return pSamples;
	}

	/// Two bars of one second at 120 bpm
	Score createGroove()
	{
		Score score;
		CHECK_EQUAL(score.load("<svg/>", "music\nwritten 0.0 1 0.0 0 bassdrum\nwritten 0.125 2 0.0 0 snare accent\nwritten 0.25 3 0.0 0 openhihat\nwritten 0.375 4 0.0 0 closedhihat\n"
			"written 0.5 5 0.0 0 snare ghost\nwritten 0.75 6 0.0 0 openhihat\nwritten 0.875 7 0.0 0 cowbell\nlength 1.0\n"
			"score\nsignature 0.0 2 4\ntempo 0.0 120.0\nnote 1 0.0\nnote 2 0.125\nnote 3 0.25\nnote 4 0.375\nnote 5 0.5\nnote 6 0.75\nnote 7 0.875\n").toStdString(), "");
		return score;
	}

	std::vector<float> renderDrums(const ScoreDrums& drums, double begin, double duration, int block)
	{
		const int count = int(std::llround(duration*RATE));
		std::vector<float> samples(size_t(count)*2);
		for (int done=0; done<count; done+=block)
		{
			drums.render(samples.data()+size_t(done)*2, std::min(block, count-done), std::llround(begin*RATE)+done);
		}
		return samples;
	}
}

TEST(music, "an open hi-hat has its sound, made from the other cymbals if the user has none")
{
	const auto getLength = [](const DrumSamples::Sound& sound) // Until it is 20 times softer than its peak
	{
		const float peak = getPeak(sound, 0, 10);
		size_t last = 0;
		for (size_t i=0; i<sound.size()/2; ++i) {last = std::abs(sound[i*2])>peak/20 ? i : last;}
		return double(last)/RATE;
	};
	const DrumSamples simple;
	for (int strength=0; strength<DrumSamples::STRENGTH_COUNT; ++strength)
	{
		const DrumSamples::Strength level = DrumSamples::Strength(strength);
		const DrumSamples::Sound& closed = simple.get(SongChart::YELLOW_CYMBAL, level, 0);
		const DrumSamples::Sound& open = simple.getOpenHiHat(level, 5);
		CHECK(getLength(open)>3*getLength(closed));
		CHECK(getPeak(open, 0, 10)<2*getPeak(closed, 0, 10));
		CHECK(std::abs(open.back())<1e-3f); // No click at the end
	}

	// A folder which has it, then a folder which does not have it: made from the new sounds
	const std::shared_ptr<const DrumSamples> pSamples = createDrumSamples();
	CHECK_EQUAL(pSamples->getOpenHiHat(DrumSamples::NORMAL, 0).size(), size_t(RATE*3)*2);
	CHECK_EQUAL(pSamples->get(SongChart::YELLOW_CYMBAL, DrumSamples::NORMAL, 0).size(), size_t(RATE/20)*2); // Not one of the closed ones
	CHECK_EQUAL(pSamples->get(SongChart::YELLOW_CYMBAL, DrumSamples::NORMAL, 1).size(), size_t(RATE/20)*2);
	CHECK(!pSamples->getMissing().contains("hihat"));
	const QTemporaryDir dir;
	writeFile(dir.filePath("hihat.wav"), toWav(createNotes(0.05, {{0, 0.02f}})));
	DrumSamples other;
	CHECK_EQUAL(other.load(dir.path()).toStdString(), std::string());
	CHECK(getPeak(other.getOpenHiHat(DrumSamples::NORMAL, 0), 0, 10)<0.04f);

	// The only hi-hat of a folder is an open one: it is used everywhere
	CHECK(QFile::rename(dir.filePath("hihat.wav"), dir.filePath("hihat open.wav")));
	DrumSamples open;
	CHECK_EQUAL(open.load(dir.path()).toStdString(), std::string());
	CHECK(!open.getMissing().contains("hihat"));
	CHECK_EQUAL(open.get(SongChart::YELLOW_CYMBAL, DrumSamples::NORMAL, 0).size(), open.getOpenHiHat(DrumSamples::NORMAL, 0).size());

	// But not if the closed one was read before, in the folder of YARG
	const QTemporaryDir yarg;
	writeFile(yarg.filePath("vel1pad4smp0.wav"), toWav(createNotes(0.1, {{0, 0.02f}})));
	DrumSamples filled;
	CHECK_EQUAL(filled.load(yarg.path()).toStdString(), std::string());
	const size_t closed = filled.get(SongChart::YELLOW_CYMBAL, DrumSamples::NORMAL, 0).size();
	CHECK_EQUAL(filled.load(dir.path()).toStdString(), std::string());
	CHECK_EQUAL(filled.get(SongChart::YELLOW_CYMBAL, DrumSamples::NORMAL, 0).size(), closed);
	CHECK_EQUAL(filled.getOpenHiHat(DrumSamples::NORMAL, 0).size(), open.getOpenHiHat(DrumSamples::NORMAL, 0).size());
}

TEST(music, "the notes of a score are heard with their sounds, on the clicks")
{
	const Score score = createGroove();
	const ScoreDrums::Plan plan = ScoreDrums::createPlan(score, 120, 2, 0, 2);
	CHECK(isNear(plan.count, 1, 1e-9) && isNear(plan.passDuration, 2, 1e-9));
	CHECK_EQUAL(int(plan.hits.size()), 6); // Without the cowbell
	CHECK(isNear(plan.hits[3].time, 0.75, 1e-9) && !plan.hits[3].bOpen && plan.hits[2].bOpen);

	ScoreDrums drums(plan, createDrumSamples());
	CHECK_EQUAL(getPeak(renderDrums(drums, 0, 6, 4800), 0, 6), 0.f); // No volume
	drums.setVolume(1);
	const std::vector<float> sound = renderDrums(drums, 0, 6, 480);
	CHECK_EQUAL(getPeak(sound, 0, 1), 0.f); // The count
	const std::vector<double> times = findNotes(sound, 0.01f);
	CHECK_EQUAL(int(times.size()), 7); // The notes under an open hi-hat which rings are not apart: the closed one, and the first ones of the second pass
	CHECK(isNear(times[0], 1, 1./RATE) && isNear(times[1], 1.25, 1./RATE) && isNear(times[2], 1.5, 1./RATE));
	const float accent = getPeak(sound, 1.25, 1.26);
	const float ghost = getPeak(sound, 2, 2.01);
	CHECK(accent>10*ghost && ghost>0);

	// An open hi-hat rings until the next hit on the hi-hat
	const float ring = getPeak(sound, 1.70, 1.74);
	CHECK(ring>0.03f);
	CHECK_EQUAL(getPeak(sound, 1.82, 1.99), 0.f);
	// In the next pass too. The last one only stops with the exercise
	CHECK(getPeak(sound, 3.3, 3.49)>0.03f && getPeak(sound, 3.51, 3.74)>0.03f);
	CHECK(getPeak(sound, 4.7, 4.88)>0.03f);
	CHECK_EQUAL(getPeak(sound, 4.94, 6), 0.f);

	// The same samples whatever the size of the blocks is, and from any position
	CHECK(sound==renderDrums(drums, 0, 6, 48000*6));
	CHECK(sound==renderDrums(drums, 0, 6, 777));
	const std::vector<float> part = renderDrums(drums, 3.6, 0.4, 480);
	CHECK(std::equal(part.begin(), part.end(), sound.begin()+std::llround(3.6*RATE)*2));

	// All the kits are as loud, also the one of a plugin, whose normal hits are much softer than its loudest accent. Never over the limit
	ScoreDrums simple(plan, std::make_shared<DrumSamples>());
	simple.setVolume(1);
	const QTemporaryDir softDir;
	for (const auto& file : std::vector<std::pair<QString, float>>{{"kick", 0.15f}, {"snare", 0.12f}, {"snare soft", 0.02f}, {"snare accent", 0.4f}, {"crash accent", 0.9f}})
	{
		writeFile(softDir.filePath(file.first+".wav"), toWav(createNotes(0.05, {{0, file.second}})));
	}
	const std::shared_ptr<DrumSamples> pSoft = std::make_shared<DrumSamples>();
	CHECK_EQUAL(pSoft->load(softDir.path()).toStdString(), std::string());
	ScoreDrums soft(plan, pSoft);
	soft.setVolume(1);
	for (const ScoreDrums* pKit : {&drums, &simple, &soft})
	{
		const std::vector<float> kitSound = renderDrums(*pKit, 0, 6, 480);
		CHECK(getPeak(kitSound, 0, 6)<1.f && getPeak(kitSound, 1.25, 1.26)>0.8f);
		CHECK(getPeak(kitSound, 1, 1.02)>0.3f); // The kick
	}
	CHECK(isNear(getPeak(renderDrums(soft, 0, 6, 480), 1, 1.02), 0.72, 0.01));
	std::vector<float> added(960, 0.5f);
	CHECK(isNear(soft.render(added.data(), 480, RATE), 0.72, 0.01)); // Alone: for its level in the mixer
	soft.setVolume(0.1);
	CHECK(isNear(getPeak(renderDrums(soft, 0, 6, 480), 1, 1.02), 0.072, 0.001));

	// The stick and the pedal at the same time: none of them stops the other one
	{
		Score together;
		CHECK_EQUAL(together.load("<svg/>", "music\nwritten 0.0 1 0.0 0 openhihat\nwritten 0.0 2 0.0 0 pedalhihat\nwritten 0.25 3 0.0 0 closedhihat\nlength 0.5\n"
			"score\nsignature 0.0 2 4\ntempo 0.0 120.0\nnote 1 0.0\nnote 2 0.0\nnote 3 0.25\n").toStdString(), "");
		const ScoreDrums::Plan togetherPlan = ScoreDrums::createPlan(together, 120, 1, 0, 1);
		CHECK_EQUAL(int(togetherPlan.hits.size()), 3);
		ScoreDrums both(togetherPlan, createDrumSamples());
		both.setVolume(1);
		const std::vector<float> bothSound = renderDrums(both, 0, 2, 480);
		CHECK(getPeak(bothSound, 1.3, 1.49)>0.03f); // The open one rings until the next one
		CHECK_EQUAL(getPeak(bothSound, 1.6, 2), 0.f);
	}

	// Until Stop, and some bars at another tempo
	ScoreDrums endless(ScoreDrums::createPlan(score, 120, 0, 0, 2), createDrumSamples());
	endless.setVolume(1);
	CHECK(getPeak(renderDrums(endless, 2001, 0.01, 480), 0, 0.01)>0.1f);
	const ScoreDrums::Plan bar = ScoreDrums::createPlan(score, 60, 1, 1, 1);
	CHECK(isNear(bar.passDuration, 2, 1e-9) && isNear(bar.count, 2, 1e-9));
	CHECK_EQUAL(int(bar.hits.size()), 2);
	CHECK(isNear(bar.hits[0].time, 0, 1e-9) && isNear(bar.hits[1].time, 1, 1e-9));

	// The two hits of a flam, and a free roll until the next note
	Score rolls;
	CHECK_EQUAL(rolls.load("<svg/>", "music\nwritten 0.0 1 0.0 1 snare\nwritten 0.0 2 0.0 0 snare\nwritten 0.25 3 0.0 0 snare roll=0.25 TremoloEvent\nlength 0.5\n"
		"score\nsignature 0.0 2 4\ntempo 0.0 120.0\nnote 1 0.0\nnote 2 0.0\nnote 3 0.25\n").toStdString(), "");
	const std::vector<ScoreDrums::Hit> hits = ScoreDrums::createPlan(rolls, 120, 1, 0, 1).hits;
	CHECK_EQUAL(int(hits.size()), 2+8);
	CHECK(isNear(hits[0].time, -0.035, 1e-9) && hits[0].gain<hits[1].gain && hits[1].time==0);
	CHECK(isNear(hits[2].time, 0.5, 1e-9) && hits[9].time<1 && hits[9].time>0.9);

	// Sixteenth notes on the snare then on a tom: the beats are louder, the other hits are never twice the same. The accent of the author stays
	{
		QString written;
		QString drawn;
		for (int i=0; i<16; ++i)
		{
			written += QString("written %1 %2 0.0 0 %3%4\n").arg(i/16.).arg(i+1).arg(i<8 ? "snare" : "lowtom", i==6 ? " accent" : "");
			drawn += QString("note %1 %2\n").arg(i+1).arg(i/16.);
		}
		Score fill;
		CHECK_EQUAL(fill.load("<svg/>", ("music\n"+written+"length 1.0\nscore\nsignature 0.0 4 4\ntempo 0.0 120.0\n"+drawn).toUtf8()).toStdString(), "");
		const std::vector<ScoreDrums::Hit> strokes = ScoreDrums::createPlan(fill, 120, 1, 0, 1).hits;
		CHECK_EQUAL(int(strokes.size()), 16);
		for (int i=0; i<int(strokes.size()); ++i)
		{
			const ScoreDrums::Hit& hit = strokes[size_t(i)];
			CHECK(isNear(hit.time, i*0.125, i%4==0 ? 1e-9 : 0.0031));
			CHECK_EQUAL(hit.bLight, i%4!=0 && i!=6);
			CHECK_EQUAL(int(hit.strength), int(i==6 ? DrumSamples::ACCENT : DrumSamples::NORMAL));
			CHECK(i==0 || hit.gain!=strokes[size_t(i-1)].gain);
		}
		const std::vector<ScoreDrums::Hit> slow = ScoreDrums::createPlan(fill, 50, 1, 0, 1).hits; // 0.3 s between them
		CHECK(std::none_of(slow.begin(), slow.end(), [](const ScoreDrums::Hit& hit) {return hit.bLight;}) && slow[1].gain==slow[0].gain);
		const DrumSamples kit;
		CHECK(getPeak(kit.getLight(SongChart::RED, 0), 0, 10)<getPeak(kit.get(SongChart::RED, DrumSamples::NORMAL, 0), 0, 10));
		CHECK(kit.getLight(SongChart::RED, 0)!=kit.getLight(SongChart::RED, 1));
	}

	// The accent of a crash alone is heard, the force of the player is not checked
	Score crashes;
	CHECK_EQUAL(crashes.load("<svg/>", "music\nwritten 0.0 1 0.0 0 crashcymbal strong\nwritten 0.25 2 0.0 0 crashcymbal\nlength 0.5\n"
		"score\nsignature 0.0 2 4\ntempo 0.0 120.0\nnote 1 0.0\nnote 2 0.25\n").toStdString(), "");
	const std::vector<ScoreDrums::Hit> loud = ScoreDrums::createPlan(crashes, 120, 1, 0, 1).hits;
	CHECK_EQUAL(int(loud.size()), 2);
	CHECK(loud[0].strength==DrumSamples::ACCENT && loud[1].strength==DrumSamples::NORMAL && loud[0].gain>loud[1].gain);
	CHECK(crashes.getNotes()[0].force==Score::FORCE_ANY);
}

TEST(music, "bars of clicks between two repetitions, and another key while the music is heard")
{
	FakeAudioOutput::Installer installer;
	const TestSong song;
	Metronome metronome;
	MidiEngine engine;
	ExercisePlayer player(&metronome, &engine);
	player.setMusicFunction([&](const QString&) {return SongAudio::find(song.path);});
	player.setScore(createScore("%% song: abc123\n%% song-tempo: 120\n%% song-times: 4.0000 5.0000 6.0000 7.0000 8.0000\n"));
	player.setDrumSamples(createDrumSamples());
	player.setDrumsVolume(0);
	player.setMusic(true);

	// The bars 2 and 3, each one of 1 s, twice, with a bar between them: 1+2+1+2 s
	player.setGap(1);
	player.start(120, 2, 1, 2);
	std::vector<float> music = play(7);
	const double expected[] = {0, 0.5, 1, 1.5, 2, 2.5, 4, 4.5, 5, 5.5};
	std::vector<double> times = findNotes(music, 0.05f);
	CHECK_EQUAL(int(times.size()), 10);
	for (size_t i=1; i<times.size() && i<10; ++i) {CHECK(isNear(times[i], expected[i], 0.5/RATE));}
	CHECK_EQUAL(getPeak(music, 3, 3.98), 0.f);
	player.stop();

	// Another key: silent for a short time, then at its place
	player.setGap(0);
	player.start(120, 0);
	play(1);
	player.setKey(-12);
	CHECK_EQUAL(player.getKey(), -12);
	CHECK(player.isPlaying() && player.isMusicPlaying());
	std::this_thread::sleep_for(std::chrono::milliseconds(300)); // The sound of the real output goes on slowly: the thread has the time to begin again
	play(1);
	std::this_thread::sleep_for(std::chrono::milliseconds(300));
	music = play(1);
	CHECK(getPeak(music, 2.4, 2.9)>0.05f || getPeak(music, 2.9, 3.4)>0.05f);
	player.setKey(99);
	CHECK_EQUAL(player.getKey(), int(SongMusic::MAX_KEY));
	player.stop();

	// The place in the score, and the hits between the repetitions
	player.setKey(0);
	player.setGap(2);
	player.start(120, 2, 1, 2);
	ExerciseTake take = player.getTake();
	CHECK_EQUAL(take.gapCount, 2);
	{
		const int last = take.isPractice() ? take.lastMeasure : take.score.getMeasureCount()-1;
		const int count = last-take.firstMeasure+1;
		double duration = 0;
		for (int i=take.firstMeasure; i<=last; ++i) {duration += 1000*take.score.getDuration(i, take.tempo);}
		const double bar = 1000*take.score.getDuration(take.firstMeasure, take.tempo);
		CHECK(std::abs(take.getMeasurePosition(take.begin+int(bar/2))-(take.firstMeasure+1.5))<0.02);
		CHECK(std::abs(take.getMeasurePosition(take.begin+int(duration+20))-(take.firstMeasure+1+count))<0.02); // Late
		CHECK(std::abs(take.getMeasurePosition(take.begin+int(duration+2*bar+bar/2))-(take.firstMeasure+count+1.5))<0.02); // Second repetition
	}
	take.begin = 1000;
	int pass = -1;
	CHECK(isNear(take.getMoment(500, &pass), 0.75, 1e-6) && pass==0);
	CHECK(isNear(take.getMoment(4500, &pass), 0.75, 1e-6) && pass==1);
	CHECK(!take.isInGap(1500) && !take.isInGap(3050) && take.isInGap(3500) && take.isInGap(4800) && !take.isInGap(4950) && !take.isInGap(5500));
	ExerciseTake read;
	read.fromJson(take.toJson()); // Without any note: nothing was played
	CHECK_EQUAL(read.gapCount, 2);
	player.stop();
	player.start(120, 1, 1, 2);
	CHECK_EQUAL(player.getTake().gapCount, 0); // Nothing is repeated
	player.stop();
}

TEST(music, "a score which is only followed has its cursor and its drums, but no result")
{
	FakeAudioOutput::Installer installer;
	Metronome metronome;
	MidiEngine engine;
	DrumKitMidiMap kit = createKit();
	engine.onDrumKitLoaded(&kit, "");
	engine.onSlotChanged(createSlot());
	engine.start("in", "out", 0, 1);
	CHECK(engine.isRunning());
	ExercisePlayer player(&metronome, &engine);
	player.setScore(createGroove());

	// The drums, also when their sounds are read after the beginning. Their volume changes at once
	player.start(120, 0);
	CHECK(player.isCompared() && !player.isFollowed());
	CHECK_EQUAL(getPeak(play(2), 0, 2), 0.f);
	player.stop();
	player.start(120, 0);
	player.setDrumsVolume(1);
	player.setDrumSamples(createDrumSamples());
	const std::vector<float> sound = play(2);
	CHECK(getPeak(sound, 0, 0.99)==0 && getPeak(sound, 1, 1.01)>0.1f);
	player.setDrumsVolume(0);
	const std::vector<float> silence = play(1);
	CHECK_EQUAL(getPeak(std::vector<float>(silence.end()-RATE, silence.end()), 0, 0.5), 0.f);
	player.stop();

	// Accents on the clicks, with the first volume of the drums or the highest one: the sum does not crackle
	Score beats;
	CHECK_EQUAL(beats.load("<svg/>", "music\nwritten 0.0 1 0.0 0 bassdrum\nwritten 0.0 2 0.0 0 crashcymbal accent\nwritten 0.25 3 0.0 0 snare accent\nwritten 0.25 4 0.0 0 closedhihat\nlength 0.5\n"
		"score\nsignature 0.0 2 4\ntempo 0.0 120.0\nnote 1 0.0\nnote 2 0.0\nnote 3 0.25\nnote 4 0.25\n").toStdString(), "");
	player.setScore(beats);
	for (const std::shared_ptr<const DrumSamples>& pKit : {createDrumSamples(), std::shared_ptr<const DrumSamples>(std::make_shared<DrumSamples>())})
	{
		player.setDrumSamples(pKit);
		for (double volume : {0.64, 1.})
		{
			player.start(120, 0);
			player.setDrumsVolume(volume);
			play(3);
			const float peak = getPeak(FakeAudioOutput::pInstance.load()->mixed, 0, 3);
			CHECK(peak>0.7f && peak<=1);
			player.stop();
		}
	}
	player.setDrumsVolume(0);
	player.setScore(createGroove());

	// The drum kit is started, but nothing is compared
	player.setFollowing(true);
	player.start(120, 1);
	CHECK(player.isPlaying() && player.isFollowed() && !player.isCompared());
	FakeAudioOutput::pInstance.load()->play(RATE*8/5, PortMidiLibrary::now()-1500000000LL); // The count is 1 s
	QCoreApplication::processEvents();
	const ExercisePlayer::Position position = player.getPosition();
	CHECK_EQUAL(position.count, 0);
	CHECK(isNear(position.moment, 0.25, 0.05));
	engine.stop(); // It has its own clock
	CHECK(player.isPlaying());
	QElapsedTimer timer;
	timer.start();
	while (player.isPlaying() && timer.elapsed()<5000) {QCoreApplication::processEvents(QEventLoop::AllEvents, 10);}
	CHECK(player.getState()==ExercisePlayer::READY && !player.isStopped() && !metronome.isRunning());
	CHECK(player.getTake().isEmpty() && player.getReport().all.count==0 && player.getLastResults().empty());

	// The next one is played as usual
	engine.start("in", "out", 0, 1);
	player.setFollowing(false);
	player.start(120, 1);
	CHECK(player.isCompared() && !player.isFollowed());
	engine.stop();
	CHECK(!player.isPlaying());
}
