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
#include "FakeLilypond.h"
#include "LyricsWindow.h"
#include "MusicKey.h"
#include "Rehearsal.h"
#include "RehearsalSheet.h"
#include "SongHistory.h"
#include "SongLyrics.h"
#include "SongSections.h"
#include "SoundMixer.h"
#include "Test.h"

#include <QtCore/QDir>
#include <QtCore/QFile>
#include <QtCore/QSettings>
#include <QtCore/QTemporaryDir>

namespace
{
	/// 120 bpm, 4/4: a bar is 2 s
	SongChart createChart(const QString& events, bool bLyrics=true)
	{
		const QTemporaryDir dir;
		QFile file(dir.filePath("notes.chart"));
		CHECK(file.open(QIODevice::WriteOnly));
		QString notes;
		for (int i=0; i<40; ++i) {notes += QString("  %1 = N 1 0\n").arg(i*192);}
		file.write(QString("[Song]\n{\n  Resolution = 192\n}\n[SyncTrack]\n{\n  0 = TS 4\n  0 = B 120000\n}\n[Events]\n{\n%1}\n[ExpertDrums]\n{\n%2}\n").arg(events, notes).toUtf8());
		file.close();
		SongChart chart;
		QString error;
		CHECK(SongChart::read(dir.path(), chart, &error, bLyrics));
		CHECK_EQUAL(error.toStdString(), std::string());
		return chart;
	}

	std::string getLine(const SongLyrics& lyrics, int index) {return lyrics.getLines()[size_t(index)].getText().trimmed().toStdString();}
}

TEST(rehearsal, "the words of a song are read by lines, without the signs of the game")
{
	bool bJoined = false;
	const auto clean = [&bJoined](const char* pText) {return SongLyrics::clean(pText, bJoined).toStdString();};
	CHECK_EQUAL(clean("Lan-"), std::string("Lan"));
	CHECK(bJoined);
	CHECK_EQUAL(clean("tern#"), std::string("tern"));
	CHECK(!bJoined);
	CHECK_EQUAL(clean("half="), std::string("half-"));
	CHECK(bJoined);
	CHECK(clean("+").empty() && clean("[idle]").empty() && clean("  ").empty());

	const SongChart chart = createChart("  192 = E \"phrase_start\"\n  192 = E \"lyric Pa-\"\n  288 = E \"lyric per\"\n  384 = E \"lyric boats\"\n  480 = E \"lyric +\"\n  576 = E \"phrase_end\"\n"
		"  1920 = E \"phrase_start\"\n  1920 = E \"lyric Turn\"\n  2112 = E \"lyric a-\"\n  2208 = E \"lyric round#\"\n  2304 = E \"phrase_end\"\n");
	const SongLyrics lyrics(chart);
	CHECK_EQUAL(int(lyrics.getLines().size()), 2);
	CHECK_EQUAL(getLine(lyrics, 0), std::string("Paper boats"));
	CHECK_EQUAL(getLine(lyrics, 1), std::string("Turn around"));
	CHECK(std::abs(lyrics.getLines()[1].begin-5)<0.01);
	CHECK_EQUAL(lyrics.findLine(0), 0);
	CHECK_EQUAL(lyrics.findLine(1), 0);
	CHECK_EQUAL(lyrics.findLine(3), 1);
	CHECK_EQUAL(lyrics.findLine(100), 2);
	CHECK(SongLyrics(createChart("  192 = E \"lyric Pa-\"\n", false)).isEmpty()); // Not asked

	// What the singer reads
	LyricsWindow::Content content = LyricsWindow::getContent(lyrics, 0.8);
	CHECK_EQUAL(content.sung.trimmed().toStdString(), std::string("Paper"));
	CHECK_EQUAL(content.current.trimmed().toStdString(), std::string("boats"));
	CHECK_EQUAL(content.next.trimmed().toStdString(), std::string("Turn around"));
	CHECK(content.after.isEmpty() && !content.bEmpty);
	const LyricsWindow::Content following = LyricsWindow::getContent(lyrics, 4);
	CHECK(content.line==0 && following.line==1);
	CHECK(LyricsWindow::isNextLine(content, following) && !LyricsWindow::isNextLine(following, content) && !LyricsWindow::isNextLine(content, content)); // The lines only go up
	CHECK(LyricsWindow::isNextLine(following, LyricsWindow::getContent(lyrics, 1000))); // The last one goes away too
	// The color goes through a syllable while it is sung, and the sign + makes it longer
	CHECK_EQUAL(content.syllable, 4);
	CHECK(std::abs(content.progress-0.2)<0.01 && std::abs(content.getSungLength()-2.6)<0.01);
	CHECK(std::abs(LyricsWindow::getContent(lyrics, 1.125).progress-0.5)<0.01);
	CHECK(LyricsWindow::getContent(lyrics, 1.4).progress==1 && LyricsWindow::getContent(lyrics, 1.4).getSungLength()==12);
	CHECK(LyricsWindow::getContent(lyrics, 0.2).getSungLength()==0);
	content = LyricsWindow::getContent(SongLyrics(createChart(QString())), 1);
	CHECK(content.bEmpty);
	content = LyricsWindow::getContent(lyrics, 1000);
	CHECK(content.current.isEmpty() && !content.bEmpty);
}

TEST(rehearsal, "a long silence of the singer is counted")
{
	const SongLyrics lyrics(createChart("  192 = E \"phrase_start\"\n  192 = E \"lyric One\"\n  384 = E \"phrase_end\"\n  3840 = E \"phrase_start\"\n  3840 = E \"lyric Two\"\n  4032 = E \"phrase_end\"\n"));
	CHECK_EQUAL(LyricsWindow::getContent(lyrics, 0.3).wait, 0); // The beginning of the song is short
	CHECK_EQUAL(LyricsWindow::getContent(lyrics, 5).wait, 5);
	CHECK_EQUAL(LyricsWindow::getContent(lyrics, 9.8).wait, 0);
}

TEST(rehearsal, "a syllable lasts as long as its note in a midi file")
{
	const auto getNumber = [](quint32 value)
	{
		QByteArray bytes(1, char(value&0x7F));
		for (value>>=7; value>0; value>>=7) {bytes.prepend(char((value&0x7F)|0x80));}
		return bytes;
	};
	const auto createTrack = [&](const QByteArray& name, const std::vector<std::pair<quint32, QByteArray>>& events)
	{
		const auto getText = [&](int type, const QByteArray& text) {return QByteArray("\xFF")+char(type)+getNumber(quint32(text.size()))+text;};
		QByteArray data = getNumber(0)+getText(3, name);
		quint32 tick = 0;
		for (const auto& event : events)
		{
			data += getNumber(event.first-tick)+(event.second.startsWith("\x90") ? event.second : getText(5, event.second));
			tick = event.first;
		}
		data += QByteArray("\x00\xFF\x2F\x00", 4);
		const int size = int(data.size());
		return QByteArray("MTrk")+char(0)+char(0)+char(size>>8)+char(size&0xFF)+data;
	};
	const auto note = [](int pitch, bool bOn) {return QByteArray("\x90")+char(pitch)+char(bOn ? 100 : 0);};

	// 120 bpm, 480 ticks for a beat of 0.5 s
	const QTemporaryDir dir;
	QFile file(dir.filePath("notes.mid"));
	CHECK(file.open(QIODevice::WriteOnly));
	file.write(QByteArray("MThd\x00\x00\x00\x06\x00\x01\x00\x03\x01\xE0", 14)+createTrack("song", {})
		+createTrack("PART DRUMS", {{0, note(97, true)}, {120, note(97, false)}, {3840, note(97, true)}, {3960, note(97, false)}})
		+createTrack("PART VOCALS", {{480, note(105, true)}, {480, "Low"}, {480, note(60, true)}, {600, note(60, false)}, {960, "tide"}, {960, note(62, true)}, {1440, note(62, false)},
			{1440, "+"}, {1440, note(64, true)}, {2400, note(64, false)}, {2880, note(105, false)}}));
	file.close();
	SongChart chart;
	QString error;
	CHECK(SongChart::read(dir.path(), chart, &error, true));
	const SongLyrics lyrics(chart);
	CHECK_EQUAL(int(lyrics.getLines().size()), 1);
	const std::vector<SongLyrics::Syllable>& syllables = lyrics.getLines()[0].syllables;
	CHECK_EQUAL(int(syllables.size()), 2);
	CHECK(std::abs(syllables[0].time-0.5)<0.001 && std::abs(syllables[0].end-0.625)<0.001); // Short, then a silence
	CHECK(std::abs(syllables[1].time-1)<0.001 && std::abs(syllables[1].end-2.5)<0.001);
}

TEST(rehearsal, "the lines are found without their limits")
{
	const SongLyrics lyrics(createChart("  192 = E \"lyric One\"\n  288 = E \"lyric two\"\n  3840 = E \"lyric Three\"\n"));
	CHECK_EQUAL(int(lyrics.getLines().size()), 2);
	CHECK_EQUAL(getLine(lyrics, 0), std::string("One two"));
}

TEST(rehearsal, "the parts of a song in the bars of its score")
{
	Score score;
	for (const QString& path : FakeLilypond::getFiles())
	{
		score = score.isEmpty() || score.getMeasureCount()<4 ? FakeLilypond::read(path) : score;
	}
	const int count = score.getMeasureCount();
	CHECK(count>=4);
	QString times = "%% song-times:";
	for (int i=0; i<=count; ++i) {times += QString(" %1").arg(2*i+2);} // The score begins with the second bar of the song
	score.source = "%% song: a\n%% song-tempo: 120\n"+times+"\n"+score.source;
	CHECK(!score.getSong().isEmpty());
	const SongChart chart = createChart("  0 = E \"section Before\"\n  768 = E \"section Intro\"\n  1530 = E \"section Verse\"\n  1920 = E \"section Short\"\n  2304 = E \"section Chorus\"\n  99999 = E \"section After\"\n");
	CHECK_EQUAL(int(chart.getSections().size()), 6);
	const std::vector<SongSections::Section>& sections = SongSections::read(chart, score);
	std::string text;
	for (const SongSections::Section& section : sections) {text += section.name.toStdString()+" "+std::to_string(section.measure)+"-"+std::to_string(section.end)+" ";}
	CHECK_EQUAL(text, "Intro 0-1 Short 1-2 Chorus 2-"+std::to_string(count)+" ");
	CHECK(SongSections::read(chart, Score()).empty()); // Not a song
}

TEST(rehearsal, "the keys of a song and of its new version")
{
	MusicKey::setSolfege(false);
	const int e = MusicKey::find("E");
	CHECK(e!=MusicKey::UNKNOWN);
	CHECK_EQUAL(MusicKey::find("mi"), e);
	CHECK_EQUAL(MusicKey::find(MusicKey::toId(MusicKey::transpose(e, -3))), MusicKey::find("C#"));
	CHECK_EQUAL(MusicKey::transpose(MusicKey::transpose(e, -12), 0), e);
	const int am = MusicKey::find("Am");
	CHECK_EQUAL(MusicKey::transpose(am, 3), MusicKey::find("Cm"));
	CHECK_EQUAL(MusicKey::find("H"), int(MusicKey::UNKNOWN));
	CHECK_EQUAL(MusicKey::transpose(MusicKey::UNKNOWN, 2), int(MusicKey::UNKNOWN));
	for (int key=0; key<MusicKey::COUNT; ++key) {CHECK_EQUAL(MusicKey::find(MusicKey::toId(key)), key);}
	CHECK(MusicKey::getText(MusicKey::UNKNOWN, -3).contains("3 semitones"));
}

TEST(rehearsal, "the settings of a rehearsal are kept with the setlist, and an old setlist still opens")
{
	const QTemporaryDir dir;
	QString id;
	{
		SongHistory history;
		CHECK(history.open(dir.filePath("songs.db")).isEmpty());
		SongHistory::Setlist setlist;
		setlist.id = id = SongHistory::createSetlistId();
		setlist.name = "Friday";
		CHECK_EQUAL(setlist.band.join(',').toStdString(), std::string("drums,vocals"));
		setlist.items.push_back({"a", "", "First", "Band", 200, -1});
		setlist.items.push_back({"b", "", "Second <b>", "Band", 100, -1});
		CHECK(setlist.items[0].key==0 && setlist.items[0].speed==100 && setlist.items[0].note.isEmpty());
		setlist.items[1].key = -3;
		setlist.items[1].speed = 90;
		setlist.items[1].note = "Chorus twice";
		setlist.band = QStringList{"drums", "bass"};
		setlist.bClicks = true;
		history.setSetlist(setlist);
		setlist.id = SongHistory::createSetlistId();
		setlist.band.clear(); // Nobody: it is not the same thing as a setlist without this setting
		history.setSetlist(setlist);
	}
	SongHistory history;
	CHECK(history.open(dir.filePath("songs.db")).isEmpty());
	const SongHistory::Setlist* pSetlist = history.findSetlist(id);
	CHECK(pSetlist && pSetlist->items.size()==2);
	CHECK_EQUAL(pSetlist->items[1].key, -3);
	CHECK_EQUAL(pSetlist->items[1].speed, 90);
	CHECK_EQUAL(pSetlist->items[1].note.toStdString(), std::string("Chorus twice"));
	CHECK(pSetlist->items[0].key==0 && pSetlist->items[0].speed==100);
	CHECK_EQUAL(pSetlist->band.join(',').toStdString(), std::string("drums,bass"));
	CHECK(pSetlist->bClicks);
	CHECK(history.getSetlists()[1].band.isEmpty());
	CHECK_EQUAL(Rehearsal::getBandText(pSetlist->band).toStdString(), std::string("drums, bass"));

	// The page for the musicians
	MusicKey::setSolfege(false);
	const QString html = RehearsalSheet::createHtml(*pSetlist, [](const QString& songId) {return songId=="b" ? MusicKey::find("E") : int(MusicKey::UNKNOWN);});
	CHECK(html.contains("Friday") && html.contains("First") && html.contains("Second &lt;b&gt;") && html.contains("Chorus twice") && html.contains("90 %"));
	CHECK(html.contains(MusicKey::getText(MusicKey::find("E"), -3).toHtmlEscaped()));
	CHECK(html.contains("1:51")); // 100 s at 90 %
	CHECK(RehearsalSheet::writePdf(html, "Friday", dir.filePath("sheet.pdf")).isEmpty());
	QFile pdf(dir.filePath("sheet.pdf"));
	CHECK(pdf.open(QIODevice::ReadOnly) && pdf.read(4)=="%PDF");
	CHECK(!RehearsalSheet::writePdf(html, "Friday", dir.filePath("nothing/sheet.pdf")).isEmpty());
}

TEST(rehearsal, "the musicians who play are not in the music, and the mixer of the user does not change")
{
	const QTemporaryDir dir;
	QSettings settings(dir.filePath("mixer.ini"), QSettings::IniFormat);
	SoundMixer mixer(&settings);
	const SoundMixer::Levels& levels = *mixer.getLevels();
	bool bDrumsMuted = true; // The user plays with their own drum kit: as the volume of the exercises
	int drumsVolume = -6;
	mixer.share(SoundMixer::DRUMS, SoundMixer::Shared{[&]() {return drumsVolume;}, [&](int value) {drumsVolume = value;}, [&]() {return bDrumsMuted;}, [&](bool state) {bDrumsMuted = state;}});
	mixer.setLine(SoundMixer::BASS, SoundMixer::Line{0, true, SoundMixer::SAME});
	CHECK_EQUAL(levels.drumsVolume.load(), float(SoundMixer::NO_VOLUME));
	const float guitar = levels.gains[SoundMixer::GUITAR];
	SoundMixer::Band band;
	band.bActive = true;
	band.played = {SoundMixer::VOCALS, SoundMixer::GUITAR};
	mixer.setBand(band);
	CHECK(levels.gains[SoundMixer::VOCALS]==0 && levels.gains[SoundMixer::GUITAR]==0);
	CHECK(levels.gains[SoundMixer::KEYS]>0);
	CHECK(levels.gains[SoundMixer::SNARE]>0 && std::abs(levels.drumsVolume-0.501f)<0.001f); // Nobody plays the drums tonight
	CHECK(bDrumsMuted && !mixer.getLine(SoundMixer::GUITAR).bMuted);
	band.played = {SoundMixer::DRUMS};
	mixer.setBand(band);
	CHECK(levels.gains[SoundMixer::SNARE]==0 && levels.gains[SoundMixer::DRUMS]==0);
	CHECK(levels.gains[SoundMixer::SCORE]==0); // The notes of the score are the ones of the drummer
	CHECK(levels.gains[SoundMixer::GUITAR]==guitar);
	mixer.setBand(SoundMixer::Band());
	CHECK(levels.gains[SoundMixer::GUITAR]==guitar && levels.gains[SoundMixer::VOCALS]>0 && levels.gains[SoundMixer::BASS]==0);
	CHECK(bDrumsMuted && levels.drumsVolume==float(SoundMixer::NO_VOLUME) && levels.gains[SoundMixer::SNARE]>0);
}
