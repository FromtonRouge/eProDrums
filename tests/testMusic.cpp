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
#include "FakeAudioOutput.h"
#include "ExercisePlayer.h"
#include "Metronome.h"
#include "MidiEngine.h"
#include "OpusFile.h"
#include "Score.h"
#include "SngWriter.h"
#include "SongAudio.h"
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
	CHECK(isNear(getPeak(music, 0.625, 0.626), 0.3, 1e-4));
	player.setSongDrumsVolume(0);
	player.setMusicVolume(1);
	music = play(1);
	const size_t last = music.size()/2-size_t(RATE);
	const std::vector<float> end(music.begin()+last*2, music.end());
	CHECK(getPeak(end, 0, 1)>0.1f);
	CHECK(getPeak(end, 0.025, 0.026)<1e-4 && getPeak(end, 0.525, 0.526)<1e-4); // The second part begins 0.1 s later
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
