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

#include "ProposalBanner.h"
#include "Screens.h"

#include "Bench.h"
#include "DialogFunction.h"
#include "AddMidiNote.h"
#include "AnalysisWidget.h"
#include "BeatCurve.h"
#include "EProPlot.h"
#include "ExerciseList.h"
#include "ExerciseReportView.h"
#include "ExerciseStatsWidget.h"
#include "Exercises.h"
#include "ExercisesWidget.h"
#include "ExerciseTree.h"
#include "FakeAudioOutput.h"
#include "DoubleHitLearnDlg.h"
#include "MinimumVelocityLearnDlg.h"
#include "FlamLearnDlg.h"
#include "Guide.h"
#include "GuideBubble.h"
#include "GuideListDlg.h"
#include "GuideMarker.h"
#include "ForceLearnDlg.h"
#include "SoundDelayLearnDlg.h"
#include "HiHatLearnDrummer.h"
#include "HitGraphWidget.h"
#include "HitHistory.h"
#include "HitSearchWidget.h"
#include "MainWindow.h"
#include "MixerWidget.h"
#include "OutputMeter.h"
#include "PluginDlg.h"
#include "SoundCardDlg.h"
#include "SoundMixer.h"
#include "SoundProgram.h"
#include "Metronome.h"
#include "MetronomeSoundsDlg.h"
#include "MetronomeWidget.h"
#include "MidiSession.h"
#include "ScoreView.h"
#include "Settings.h"
#include "SettingsDlg.h"
#include "SlotItemModel.h"
#include "SlotListView.h"
#include "SlotOverlay.h"
#include "SlotTemplate.h"
#include "TimeBar.h"
#include "SongPlay.h"
#include "SongReport.h"
#include "FakeHistory.h"
#include "LyricsWindow.h"
#include "MusicKey.h"
#include "Rehearsal.h"
#include "RehearsalView.h"
#include "SongScore.h"
#include "PadHistory.h"
#include "PatternsWidget.h"
#include "WeekReport.h"
#include "WeekWidget.h"
#include "HistoryDlg.h"
#include "ObjectiveDlg.h"
#include "Songs.h"
#include "PictureDlg.h"
#include "PlayerChoice.h"
#include "PlayerDialogs.h"
#include "Players.h"
#include "RankingWidget.h"
#include "SongsWidget.h"
#include "SongWidget.h"
#include "DrumSamples.h"
#include "OpusFile.h"
#include "YargCareers.h"
#include "YargCareersWidget.h"
#include "YargScores.h"
#include "YargExerciseDlg.h"
#include "YargExercisesPage.h"
#include "TimingWidget.h"
#include "TreeViewParameters.h"
#include "ParamItemProxyModel.h"
#include "TriggerConfig.h"
#include "TriggerTableView.h"
#include "UserSettings.h"
#include "YargListener.h"

#include <QtCore/QDir>
#include <QtCore/QFileInfo>
#include <QtCore/QProcess>
#include <QtCore/QElapsedTimer>
#include <QtCore/QFile>
#include <QtCore/QJsonArray>
#include <QtCore/QJsonObject>
#include <QtCore/QSettings>
#include <QtCore/QDataStream>
#include <QtCore/QTemporaryDir>
#include <QtCore/QTextStream>
#include <QtCore/QTimer>
#include <QtGui/QAction>
#include <QtGui/QContextMenuEvent>
#include <QtGui/QMouseEvent>
#include <QtGui/QPainter>
#include <QtGui/QPainterPath>
#include <QtGui/QStyleHints>
#include <QtWidgets/QApplication>
#include <QtWidgets/QComboBox>
#include <QtWidgets/QDockWidget>
#include <QtWidgets/QDoubleSpinBox>
#include <QtWidgets/QHeaderView>
#include <QtWidgets/QLabel>
#include <QtWidgets/QCheckBox>
#include <QtWidgets/QLineEdit>
#include <QtWidgets/QMenu>
#include <QtWidgets/QMenuBar>
#include <QtWidgets/QPushButton>
#include <QtWidgets/QScrollArea>
#include <QtWidgets/QScrollBar>
#include <QtWidgets/QToolButton>
#include <QtWidgets/QSpinBox>
#include <QtWidgets/QTabBar>
#include <QtWidgets/QToolBar>
#include <QtWidgets/QTreeWidget>

#include <qwt_scale_map.h>
#include <qwt_plot_curve.h>
#include <qwt_plot_marker.h>
#include <qwt_text.h>

#include <algorithm>
#include <iterator>
#include <fstream>
#include <functional>
#include <iostream>
#include <memory>
#include <random>

namespace
{
	// Notes of the simulated drum kit
	enum Note
	{
		KICK = 36, SNARE = 38, SNARE_RIM = 40, SNARE_SIDE = 37, PEDAL = 44,
		HIHAT_BOW = 42, HIHAT_EDGE = 22, HIHAT_OPEN_BOW = 46, HIHAT_OPEN_EDGE = 26,
		TOM_1 = 48, TOM_2 = 45, FLOOR_TOM = 43,
		SPLASH = 55, LEFT_CRASH = 49, RIGHT_CRASH = 57, CHINA = 52, RIDE = 51, RIDE_BELL = 53
	};

	const char* const INPUT_NAME = "Drum module";
	const char* const OUTPUT_NAME = "loopMIDI Port";

	void wait(int duration)
	{
		QElapsedTimer timer;
		timer.start();
		while (timer.elapsed()<duration)
		{
			QApplication::processEvents(QEventLoop::AllEvents, 5);
		}
		QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete); // Only done by exec(): the old editors would still exist
	}

	/**
	 * What the drum kit sends, sorted by time.
	 */
	class Performance
	{
	public:
		Performance& hit(int time, int note, int velocity)
		{
			_messages.push_back(FakePortMidi::Message{time, 0x99, note, velocity});
			_messages.push_back(FakePortMidi::Message{time+20, 0x89, note, 0});
			return *this;
		}

		/**
		 * @param from Position at the beginning, 0 = closed, 127 = open
		 */
		Performance& movePedal(int time, int duration, int from, int to)
		{
			const int STEP = 8; // ms
			const int count = std::max(1, duration/STEP);
			int previous = -1;
			for (int i=0; i<=count; ++i)
			{
				const double x = double(i)/count;
				const int position = int(from + (to-from)*x*x*(3-2*x)+0.5); // Smooth beginning and end
				if (position!=previous) // A real pedal only sends the changes
				{
					_messages.push_back(FakePortMidi::Message{time+duration*i/count, 0xB9, 4, 127-position});
				}
				previous = position;
			}
			return *this;
		}

		/// Beat of the song sent by YARG
		Performance& beat(int time, int type, MidiSession::BeatSource source=MidiSession::SOURCE_YARG)
		{
			_messages.push_back(FakePortMidi::Message{time, MidiSession::STATUS_BEAT, type, source});
			return *this;
		}

		const std::vector<FakePortMidi::Message>& getMessages()
		{
			std::stable_sort(_messages.begin(), _messages.end(), [](const FakePortMidi::Message& a, const FakePortMidi::Message& b) {return a.time<b.time;});
			return _messages;
		}

	private:
		std::vector<FakePortMidi::Message> _messages;
	};

	/// Two bars with an opened hi-hat, a fill and two crashes
	Performance createSong()
	{
		Performance song;
		const int EIGHTH = 250;
		const int begin = 400;
		song.movePedal(0, 40, 12, 4);
		for (int bar=0; bar<2; ++bar)
		{
			const int start = begin + bar*8*EIGHTH;
			for (int i=0; i<8; ++i)
			{
				const int time = start + i*EIGHTH;
				const bool bFill = bar==1 && i>=6;
				const bool bOpen = bar==0 && i==7;
				if (!bFill)
				{
					song.hit(time, bOpen?HIHAT_OPEN_EDGE:HIHAT_BOW, bOpen?108:(i%2?62:84));
				}
				if (i==0 || i==4 || i==5)
				{
					song.hit(time+3, KICK, i==5?92:110);
				}
				if (i==2 || (i==6 && !bFill))
				{
					song.hit(time+2, SNARE, 112);
				}
			}
			if (bar==0)
			{
				song.movePedal(start+7*EIGHTH-110, 90, 4, 100);
				song.movePedal(start+8*EIGHTH-70, 60, 100, 4);
			}
		}
		const int fill = begin + 14*EIGHTH;
		song.hit(fill, SNARE, 104).hit(fill+125, TOM_1, 108).hit(fill+250, TOM_2, 110).hit(fill+375, FLOOR_TOM, 116);
		song.hit(fill+500, RIGHT_CRASH, 120).hit(fill+508, SPLASH, 114).hit(fill+503, KICK, 118);
		return song;
	}

	/// Two bars with the clicks of the metronome: late at the beginning, on the beat at the end
	/// @param bSilent The second measure is silent, and the hits are more and more early
	Performance createMetronomeExercise(bool bSilent=false)
	{
		Performance exercise;
		const std::vector<int> delays = bSilent ? std::vector<int>{4, -3, 5, 2, -14, -30, -47, -66} : std::vector<int>{62, 48, 40, 31, 22, 12, 6, 2};
		exercise.movePedal(0, 40, 12, 4);
		for (int i=0; i<8; ++i)
		{
			const int time = 400+i*500;
			exercise.beat(time, (i%4 ? int(MidiSession::BEAT_STRONG) : int(MidiSession::BEAT_MEASURE))+(bSilent && i>=4 ? MidiSession::BEAT_SILENT : 0), MidiSession::SOURCE_METRONOME);
			exercise.hit(time+delays[i], SNARE, 104+i%3*4);
		}
		return exercise;
	}

	/// 16 bars with the metronome, 2 of 4 are silent: the snare is late, and everything is early without the sound
	Performance createTimingExercise()
	{
		Performance exercise;
		std::mt19937 random(3); // Always the same hits
		const auto delay = [&random](double average, double deviation)
		{
			double sum = 0; // Same values with all the compilers, unlike std::normal_distribution
			for (int i=0; i<12; ++i)
			{
				sum += random()/4294967296.;
			}
			return int(average+deviation*(sum-6)+0.5);
		};
		exercise.movePedal(0, 40, 12, 4);
		for (int beat=0; beat<64; ++beat)
		{
			const int time = 400+beat*500;
			const bool bSilent = beat/4%4>=2;
			const int early = bSilent ? -14 : 0;
			exercise.beat(time, (beat%4 ? int(MidiSession::BEAT_STRONG) : int(MidiSession::BEAT_MEASURE))+(bSilent ? MidiSession::BEAT_SILENT : 0), MidiSession::SOURCE_METRONOME);
			exercise.hit(time+delay(2+early, 7), HIHAT_BOW, 84).hit(time+250+delay(-3+early, 9), HIHAT_BOW, 62);
			exercise.hit(time+(beat%2 ? delay(17+early, 9) : delay(-5+early, 8)), beat%2 ? SNARE : KICK, 108);
		}
		return exercise;
	}

	/// 16 bars with the metronome: all the hits are late by the same time, and some hits of the bass drum are followed by a false one
	Performance createAnalysisSession()
	{
		Performance session;
		std::mt19937 random(5); // Always the same hits
		session.movePedal(0, 40, 12, 4);
		for (int beat=0; beat<64; ++beat)
		{
			const int time = 400+beat*500;
			const int late = 26+int(random()%7);
			session.beat(time, (beat%4 ? int(MidiSession::BEAT_STRONG) : int(MidiSession::BEAT_MEASURE))+(beat==0 ? MidiSession::BEAT_START : 0), MidiSession::SOURCE_METRONOME);
			session.hit(time+late, HIHAT_BOW, 84).hit(time+250+late, HIHAT_BOW, 62);
			session.hit(time+late+1, beat%2 ? SNARE : KICK, 108);
			if (beat%2==0 && beat%6!=0)
			{
				session.hit(time+late+13+int(random()%5), KICK, 24+int(random()%9));
			}
		}
		return session;
	}

	/// The foot goes up too early in two places: two open hits in a rhythm with a closed hi-hat
	Performance createOpenHitsSession()
	{
		Performance session;
		session.movePedal(0, 40, 90, 2);
		for (int i=0; i<128; ++i)
		{
			const int time = 400+i*250;
			if (i==29 || i==86)
			{
				session.movePedal(time-110, 80, 2, 100).movePedal(time+80, 70, 100, 2);
			}
			session.hit(time, HIHAT_EDGE, i%2 ? 74 : 96);
			if (i%4==0)
			{
				session.hit(time+2, KICK, 104);
			}
			else if (i%4==2)
			{
				session.hit(time+2, SNARE, 110);
			}
		}
		return session;
	}

	/// Two bars with the beats of the song, the hits are played a bit early or late
	Performance createSongWithBeats()
	{
		Performance song;
		const int EIGHTH = 250;
		const int begin = 400;
		const int delays[] = {4, -8, 6, 10, -5, 7, 5, 8, -4, 6, 55, -9, 5, 12, 65, 9};
		song.movePedal(0, 40, 12, 4);
		for (int i=0; i<18; ++i)
		{
			const int time = begin + i*EIGHTH;
			if (i%2==0) // YARG only sends the quarter notes of a 4/4 measure
			{
				song.beat(time, i%8?MidiSession::BEAT_STRONG:MidiSession::BEAT_MEASURE);
			}
			if (i<16)
			{
				const int hitTime = time+delays[i];
				if (i%4==2)
				{
					song.hit(hitTime, SNARE, 112);
				}
				else if (i%4==0)
				{
					song.hit(hitTime, KICK, 108);
				}
				else
				{
					song.hit(hitTime, HIHAT_BOW, 70);
				}
			}
		}
		return song;
	}

	/// Snare with bounces: one after each strong hit, the soft hits are real
	Performance createDoubleHits()
	{
		Performance performance;
		int time = 300;
		for (int i=0; i<5; ++i)
		{
			performance.hit(time, SNARE, 112-3*i).hit(time+34+3*i, SNARE, 17+2*(i%3)).hit(time+72+4*i, SNARE, 8+i);
			performance.hit(time+400, SNARE, 34+4*i).hit(time+650, SNARE, 44+3*i);
			time += 900;
		}
		return performance;
	}

	/// Opened quickly, slowly, then closed
	Performance createHiHat()
	{
		Performance performance;
		performance.movePedal(0, 40, 10, 4);
		performance.movePedal(720, 80, 4, 105).movePedal(1500, 100, 105, 4);
		performance.movePedal(1850, 1300, 4, 95).movePedal(3850, 90, 95, 4);
		for (int time=200; time<=4300; time+=200)
		{
			if (time<1800 || time>3150)
			{
				performance.hit(time, HIHAT_BOW, time%400?66:92);
			}
		}
		return performance;
	}

	void drawBadge(QPainter& painter, const QPoint& center, int number)
	{
		const int RADIUS = 11;
		painter.setRenderHint(QPainter::Antialiasing);
		painter.setPen(QPen(Qt::white, 2));
		painter.setBrush(QColor(215, 40, 40));
		painter.drawEllipse(center, RADIUS, RADIUS);
		QFont font = painter.font();
		font.setPixelSize(13);
		font.setBold(true);
		painter.setFont(font);
		painter.drawText(QRect(center-QPoint(RADIUS, RADIUS), QSize(2*RADIUS, 2*RADIUS)), Qt::AlignCenter, QString::number(number));
	}

	/// Some days of practice, for the colors of the list
	void createAttempts(const QString& path)
	{
		QFile::remove(path);
		Statistics statistics;
		statistics.open(path);
		ExerciseList list;
		list.addProvided(ExerciseList::getProvidedLists().value(0));
		QDateTime date = QDateTime::currentDateTime().addDays(-6);
		const auto add = [&](const ExerciseList::Node& node, int percent, double tempo)
		{
			Statistics::Attempt attempt;
			attempt.exercise = node.getKey();
			attempt.name = node.name;
			attempt.date = date = date.addSecs(300);
			attempt.goal = ExerciseGoal::read(node.getTexts().instructions, 90);
			attempt.played.count = 100;
			attempt.played.right = percent;
			attempt.played.tempo = tempo>0 ? tempo : attempt.goal.tempo;
			attempt.played.passCount = attempt.goal.passCount;
			statistics.write(attempt, {});
		};
		const std::vector<int> RESULTS = {96, 92, 100, 94, 91, 97, 82, 95, 64, 78}; // Of the lessons, in %
		size_t lesson = 0;
		for (const ExerciseList::Node* pNode : list.getExercises())
		{
			if (pNode->provided=="1-hihat-closed-open")
			{
				add(*pNode, 58, 70);
				add(*pNode, 71, 70);
				add(*pNode, 86, 80);
				add(*pNode, 96, 90);
			}
			else if (!pNode->provided.isEmpty() && !pNode->provided[0].isDigit() && lesson<RESULTS.size())
			{
				add(*pNode, RESULTS[lesson++], 0);
			}
		}
	}

	/**
	 * The real window with a temporary configuration.
	 */
	class Bench
	{
	public:
		Bench()
		{
			DrumKitMidiMap kit;
			Trigger::List triggers = kit.getTriggers();
			const std::vector<std::pair<Pad::Type, std::vector<DrumNote>>> notes = {
				{Pad::SNARE, {DrumNote(SNARE, DrumNote::HEAD), DrumNote(SNARE_RIM, DrumNote::RIMSHOT), DrumNote(SNARE_SIDE, DrumNote::CROSS_STICK)}},
				{Pad::HIHAT, {DrumNote(HIHAT_BOW, DrumNote::BOW), DrumNote(HIHAT_OPEN_BOW, DrumNote::BOW), DrumNote(HIHAT_EDGE, DrumNote::EDGE), DrumNote(HIHAT_OPEN_EDGE, DrumNote::EDGE)}},
				{Pad::HIHAT_PEDAL, {DrumNote(PEDAL)}},
				{Pad::TOM1, {DrumNote(TOM_1, DrumNote::HEAD)}},
				{Pad::TOM2, {DrumNote(TOM_2, DrumNote::HEAD)}},
				{Pad::TOM3, {DrumNote(FLOOR_TOM, DrumNote::HEAD)}},
				{Pad::LEFT_CHAMELEON_CRASH, {DrumNote(SPLASH, DrumNote::BOW)}},
				{Pad::LEFT_CRASH, {DrumNote(LEFT_CRASH, DrumNote::BOW)}},
				{Pad::RIGHT_CRASH, {DrumNote(RIGHT_CRASH, DrumNote::BOW)}},
				{Pad::RIGHT_CHAMELEON_CRASH, {DrumNote(CHINA, DrumNote::BOW)}},
				{Pad::RIDE, {DrumNote(RIDE, DrumNote::BOW), DrumNote(RIDE_BELL, DrumNote::BELL)}},
				{Pad::BASS_DRUM, {DrumNote(KICK, DrumNote::HEAD)}}};
			for (Trigger& rTrigger : triggers)
			{
				for (const auto& padNotes : notes)
				{
					for (const DrumNote& note : padNotes.second)
					{
						if (padNotes.first==rTrigger.padType)
						{
							rTrigger.inputNotes.insert(note);
						}
					}
				}
			}
			kit.setTriggers(triggers);
			_triggers = triggers;

			UserSettings _userSettings; // The name is saved in the file
			for (SlotTemplate::Type type : {SlotTemplate::ROCK_BAND, SlotTemplate::YARG_ELITE})
			{
				const Slot::Ptr pSlot = createSlot();
				pSlot->setName(SlotTemplate::getName(type));
				setFlam(pSlot, Pad::SNARE, Pad::TOM1);
				setFlam(pSlot, Pad::TOM1, Pad::TOM2);
				setFlam(pSlot, Pad::TOM2, Pad::TOM3);
				setFlam(pSlot, Pad::TOM3, Pad::TOM2);
				setFlam(pSlot, Pad::HIHAT, Pad::SNARE);
				SlotTemplate::apply(type, *pSlot);
				_userSettings.configSlots.push_back(pSlot);
			}
			_userSettings.setCurveVisibility(UserSettings::CURVE_IGNORED, true);
			const std::string slotsPath = _dir.filePath("MyDrums.epd").toStdString();
			{
				std::ofstream ofs(slotsPath.c_str());
				boost::archive::xml_oarchive oa(ofs);
				oa << BOOST_SERIALIZATION_NVP(_userSettings);
			}

			QSettings().setValue("DrumKitConfigFile", "");
			QSettings().setValue("TriggersConfigFile", "");
			QSettings().setValue("YargDir", "");
			QSettings().setValue("RecordingDir", QFileInfo(QSettings().fileName()).dir().filePath("Sessions"));
			QSettings().setValue("ExerciseList/Copy", QFileInfo(QSettings().fileName()).dir().filePath("last.exercisepack"));
			QSettings().remove("ExerciseList/Modified");
			QFile::remove(QFileInfo(QSettings().fileName()).dir().filePath("my-scores.exercisepack")); // "My Scores" of the last time
			QSettings().setValue("ExerciseList/Cache", QFileInfo(QSettings().fileName()).dir().filePath("scores"));
			QSettings().setValue("StatisticsFile", QFileInfo(QSettings().fileName()).dir().filePath("statistics.db"));
			QSettings().setValue("SongHistoryFile", QFileInfo(QSettings().fileName()).dir().filePath("songs.db"));
			QSettings().setValue("PadHistoryFile", QFileInfo(QSettings().fileName()).dir().filePath("pad-history.json"));
			QSettings().setValue("TrainingSongs/Directory", QFileInfo(QSettings().fileName()).dir().filePath("YARG Songs"));
			QSettings().setValue("TrainingSongs/Sounds", Songs::SIMPLE_SOUNDS);
			createAttempts(QSettings().value("StatisticsFile").toString());
			QSettings().setValue("BeatOffset", 0);
			QSettings().remove("SongRhythms");
			QSettings().remove("SongSections");
			QSettings().remove("Metronome");
			_pSettings.reset(new Settings());
			_pSettings->setDrumKitMidiMap(kit);
			saveTriggers();
			_pSettings->saveDrumKitMidiMap(_dir.filePath("MyKit.kit").toStdString());
			_pSettings->setUserSettingsFile(slotsPath);
			_pSettings->setLastSelectedSlotIndex(0);
			_pSettings->setMidiIn(INPUT_NAME);
			_pSettings->setMidiOut(OUTPUT_NAME);
			_pSettings->getQSettings()->sync();

			FakePortMidi::input.clear();
			pWindow.reset(new MainWindow());
			pWindow->resize(1120, 700);
			pWindow->show();
			for (QComboBox* pComboBox : pWindow->findChild<QToolBar*>("toolBar")->findChildren<QComboBox*>())
			{
				pComboBox->setMinimumWidth(100);
			}
			wait(200);
		}

		void saveTriggers()
		{
			const QString path = _dir.filePath("MyKit.triggers");
			TriggerConfig(4, _triggers).save(path);
			_pSettings->setTriggersConfigFile(path);
			_pSettings->getQSettings()->sync();
		}

		/// Play in real time, like a drum kit
		void play(Performance performance)
		{
			QElapsedTimer timer;
			timer.start();
			for (const FakePortMidi::Message& message : performance.getMessages())
			{
				wait(std::max<int>(0, message.time-int(timer.elapsed())));
				FakePortMidi::input.push_back(message);
				FakePortMidi::input.back().time = 0; // It has just been played: no latency
			}
			wait(120);
		}

		/// Same thing with the exact times, the engine is stopped
		void replay(Performance performance)
		{
			const QString path = _dir.filePath("session.csv");
			{
				QFile file(path);
				if (!file.open(QIODevice::WriteOnly|QIODevice::Text))
				{
					qFatal("Cannot write the session file");
				}
				QTextStream stream(&file);
				stream << "time_ms,status,data1,data2\n";
				for (const FakePortMidi::Message& message : performance.getMessages())
				{
					stream << 500+message.time << ',' << message.status << ',' << message.data1 << ',' << message.data2 << '\n';
				}
			}
			MidiSession* pSession = pWindow->findChild<MidiSession*>();
			const QString error = pSession->load(path);
			if (!error.isEmpty())
			{
				std::cerr << error.toStdString() << std::endl;
			}
			pWindow->findChild<HitHistory*>()->setHits(*pSession);
			pWindow->findChild<QAction*>("actionReplay_Session")->trigger();
			wait(80);
		}

		void selectSlot(int row)
		{
			SlotListView* pSlots = pWindow->findChild<SlotListView*>("listViewSlots");
			pSlots->selectionModel()->select(pSlots->model()->index(row, 0), QItemSelectionModel::ClearAndSelect);
			wait(250);
		}

		void selectPadSettings(int type)
		{
			pWindow->findChild<QTabBar*>("tabBarPadSettings")->setCurrentIndex(type);
			wait(80);
		}

		EProPlot* getPlot() const {return pWindow->findChild<EProPlot*>();}

		void setTimeRange(int begin, int end)
		{
			getPlot()->setAxisScale(QwtPlot::xBottom, begin, end);
			getPlot()->replot();
			wait(50);
		}

		/// Put the mouse on a point of the main graph
		/// @param szCurve The value is in the lane of this curve
		void hover(double time, double value, const char* szCurve)
		{
			EProPlot* pPlot = getPlot();
			QWidget* pCanvas = pPlot->canvas();
			QwtScaleMap yMap = pPlot->canvasMap(QwtPlot::yLeft);
			for (const QwtPlotItem* pItem : pPlot->itemList(QwtPlotItem::Rtti_PlotCurve))
			{
				if (pItem->title().text()==szCurve && pPlot->getLane(pItem)>=0)
				{
					yMap = pPlot->getLaneMap(pPlot->getLane(pItem), pPlot->canvasMap(QwtPlot::yLeft));
				}
			}
			const QPointF position(pPlot->transform(QwtPlot::xBottom, time), yMap.transform(value));
			QEnterEvent enterEvent(position, position, pCanvas->mapToGlobal(position));
			QApplication::sendEvent(pCanvas, &enterEvent);
			QMouseEvent moveEvent(QEvent::MouseMove, position, pCanvas->mapToGlobal(position), Qt::NoButton, Qt::NoButton, Qt::NoModifier);
			QApplication::sendEvent(pCanvas, &moveEvent);
			pPlot->replot();
		}

		QRect getRect(const QWidget* pWidget) const {return QRect(pWidget->mapTo(pWindow.get(), QPoint(0, 0)), pWidget->size());}

		std::unique_ptr<MainWindow>	pWindow;
		Trigger::List				_triggers;

	private:
		/// Like the slots created by the application
		static void setFlam(const Slot::Ptr& pSlot, Pad::Type type, Pad::Type second) {pSlot->getPads()[type]->typeFlam->set(second);}

	private:
		QTemporaryDir				_dir;
		std::unique_ptr<Settings>	_pSettings;
	};

	/**
	 * Open a modal dialog and use it.
	 */
	template<class T> bool useDialog(const std::function<void()>& open, const std::function<void(T&)>& use)
	{
		bool bUsed = false;
		QTimer timer;
		QObject::connect(&timer, &QTimer::timeout, [&]()
		{
			T* pDialog = qobject_cast<T*>(QApplication::activeModalWidget());
			if (pDialog)
			{
				timer.stop();
				wait(150);
				use(*pDialog);
				bUsed = true;
				pDialog->reject();
			}
		});
		timer.start(10);
		open();
		return bUsed;
	}

	/**
	 * Open a menu.
	 * @param pWindow If it is not null the result is the image of the window with the menu and its submenu, otherwise the menu alone
	 */
	QImage grabMenu(QWidget* pWindow, const std::function<void()>& open, const QString& submenu, const QString& current)
	{
		QImage image;
		QTimer timer;
		QObject::connect(&timer, &QTimer::timeout, [&]()
		{
			QMenu* pMenu = qobject_cast<QMenu*>(QApplication::activePopupWidget());
			if (!pMenu)
			{
				return;
			}
			timer.stop();
			std::vector<QMenu*> menus = {pMenu};
			for (QAction* pAction : pMenu->actions())
			{
				if (pAction->menu() && pAction->menu()->title()==submenu)
				{
					pMenu->setActiveAction(pAction);
					menus.push_back(pAction->menu());
				}
				else if (!current.isEmpty() && pAction->text()==current)
				{
					pMenu->setActiveAction(pAction);
				}
			}
			wait(400);

			if (!pWindow)
			{
				image = pMenu->grab().toImage();
				pMenu->close();
				return;
			}

			image = pWindow->grab().toImage();
			QPainter painter(&image);
			for (QMenu* p : menus)
			{
				if (p->isVisible())
				{
					painter.drawPixmap(pWindow->mapFromGlobal(p->mapToGlobal(QPoint(0, 0))), p->grab());
				}
			}
			painter.end();
			for (std::vector<QMenu*>::reverse_iterator it=menus.rbegin(); it!=menus.rend(); ++it)
			{
				(*it)->close();
			}
		});
		timer.start(10);
		open();
		return image;
	}

	/// Two screens beside each other, each one with its name under it
	QImage createTwoScreens(const QImage& first, const QString& firstName, const QImage& second, const QString& secondName)
	{
		QImage image(1400, 500, QImage::Format_RGB32);
		image.fill(QColor(30, 30, 30));
		QPainter painter(&image);
		painter.setRenderHint(QPainter::Antialiasing);
		painter.setRenderHint(QPainter::SmoothPixmapTransform);
		QFont font = painter.font();
		font.setPixelSize(22);
		font.setBold(true);
		painter.setFont(font);
		const auto draw = [&painter](int left, const QImage& screen, const QString& name)
		{
			const QRect frame(left, 24, 660, 376);
			painter.setPen(Qt::NoPen);
			painter.setBrush(QColor(92, 98, 108));
			painter.drawRect(QRect(frame.center().x()-28, frame.bottom(), 56, 28));
			painter.drawRoundedRect(QRect(frame.center().x()-95, frame.bottom()+26, 190, 9), 4, 4);
			painter.drawRoundedRect(frame, 10, 10);
			painter.drawImage(frame.adjusted(10, 10, -10, -10), screen);
			painter.setPen(QColor(235, 235, 235));
			painter.drawText(QRect(frame.left(), frame.bottom()+44, frame.width(), 40), Qt::AlignCenter, name);
		};
		draw(25, first, firstName);
		draw(715, second, secondName);
		return image;
	}

	class Writer
	{
	public:
		explicit Writer(const QString& directory):_dir(directory), _bOk(true) {}

		void save(const QString& name, QImage image, const std::vector<QPoint>& badges=std::vector<QPoint>())
		{
			if (image.isNull())
			{
				std::cerr << "Missing image: " << name.toStdString() << std::endl;
				_bOk = false;
				return;
			}
			image = image.convertToFormat(QImage::Format_RGB32);
			QPainter painter(&image);
			painter.setPen(QColor(150, 150, 150));
			painter.drawRect(image.rect().adjusted(0, 0, -1, -1));
			for (size_t i=0; i<badges.size(); ++i)
			{
				drawBadge(painter, badges[i], int(i)+1);
			}
			painter.end();
			_bOk = image.save(_dir.filePath(name)) && _bOk;
		}

		/// For the README: dark theme, without numbers
		void saveDark(const QString& name, const std::function<QImage()>& grab)
		{
			QApplication::styleHints()->setColorScheme(Qt::ColorScheme::Dark);
			wait(200);
			save(name, grab());
			QApplication::styleHints()->setColorScheme(Qt::ColorScheme::Light);
			wait(200);
		}

		void check(bool bOk, const char* szText)
		{
			if (!bOk)
			{
				std::cerr << "Failed: " << szText << std::endl;
				_bOk = false;
			}
		}

		bool isOk() const {return _bOk;}

	private:
		QDir _dir;
		bool _bOk;
	};

	/// The files are in a temporary directory
	void hideDirectories(SettingsDlg& dialog)
	{
		dialog.findChild<QLineEdit*>("lineEditTriggersPath")->setText("C:/Drums/MyKit.triggers");
		dialog.findChild<QLineEdit*>("lineEditPath")->setText("C:/Drums/MyKit.kit");
	}

	QPoint topLeft(const QWidget& parent, const QWidget* pChild, const QPoint& offset=QPoint())
	{
		return pChild->mapTo(&parent, QPoint(0, 0)) + offset;
	}

	void selectTrigger(SettingsDlg& dialog, int row)
	{
		dialog.findChild<TriggerTableView*>()->selectRow(row);
		wait(120);
	}

	void createMainImages(Bench& bench, Writer& writer)
	{
		MainWindow& window = *bench.pWindow;
		QToolBar* pToolBar = window.findChild<QToolBar*>("toolBar");

		// The engine is running
		bench.play(createSong());
		bench.selectPadSettings(0);
		bench.setTimeRange(0, 5000);
		const QRect plot = bench.getRect(bench.getPlot());
		const QList<QComboBox*> devices = pToolBar->findChildren<QComboBox*>();
		const QLabel* pDevices = pToolBar->findChild<QLabel*>("labelDevices");
		QSpinBox* pBuffer = nullptr;
		for (QSpinBox* p : pToolBar->findChildren<QSpinBox*>())
		{
			pBuffer = p->toolTip().startsWith("Midi input buffer")?p:pBuffer;
		}
		const QImage image = window.grab().toImage();
		writer.saveDark("readme-main.png", [&]()
		{
			bench.play(createSong()); // The pads light up again
			bench.setTimeRange(0, 5000);
			return window.grab().toImage();
		});
		writer.save("screen-main.png", image, {
			QPoint(bench.getRect(pDevices).center().x(), bench.getRect(pToolBar).top()+2),
			QPoint(bench.getRect(window.findChild<SlotListView*>("listViewSlots")).center()),
			QPoint(bench.getRect(window.findChild<TreeViewParameters*>("treeViewPadSettings")).topLeft()+QPoint(230, 14)),
			plot.topLeft()+QPoint(plot.width()/2, 40),
			QPoint(bench.getRect(pBuffer).center().x(), bench.getRect(pToolBar).top()+2),
			bench.getRect(window.findChild<TimeBar*>()).center(),
			QPoint(bench.getRect(window.findChild<QToolButton*>("buttonMetronome")).center().x(), bench.getRect(pToolBar).top()+2)});

		const QPushButton* pStart = pToolBar->findChild<QPushButton*>("pushButtonRun");

		// Stopped: the devices can be selected
		bench.replay(createSong());
		const QRect toolBar = bench.getRect(pToolBar);
		const QImage bar = window.grab().toImage().copy(QRect(toolBar.topLeft(), QSize(bench.getRect(pBuffer).right()+120, toolBar.height())));
		QImage toolBarImage(bar.width(), bar.height()+30, QImage::Format_RGB32);
		toolBarImage.fill(QColor(240, 240, 240));
		{
			QPainter painter(&toolBarImage);
			painter.drawImage(0, 0, bar);
		}
		const int y = bar.height()+14;
		auto x = [&](const QWidget* p) {return bench.getRect(p).center().x()-toolBar.left();};
		writer.save("screen-toolbar.png", toolBarImage, {QPoint(x(devices[0]), y), QPoint(x(devices[1]), y), QPoint(x(pStart), y), QPoint(x(pBuffer), y)});

		QDockWidget* pMetronome = window.findChild<QDockWidget*>("dockWidgetMetronome");
		pMetronome->raise();
		wait(100);
		writer.save("screen-metronome.png", window.findChild<MetronomeWidget*>()->grab().toImage());
		{
			Metronome metronome;
			MetronomeWidget widget(&metronome, nullptr);
			widget.setClockDevices({"loopMIDI Port"}, "loopMIDI Port");
			QMetaObject::invokeMethod(&widget, "onTempo", Q_ARG(double, 132));
			widget.resize(pMetronome->widget()->size());
			widget.show();
			wait(100);
			writer.save("screen-metronome-clock.png", widget.grab().toImage());
		}
		{
			Metronome metronome;
			MetronomeWidget widget(&metronome, nullptr);
			widget.show();
			QPushButton* pTap = widget.findChild<QPushButton*>("pushButtonTap");
			for (int i=0; i<9; ++i)
			{
				pTap->click();
				wait(i<8 ? 468 : 50);
			}
			widget.adjustSize();
			wait(50);
			const QImage image = widget.grab().toImage();
			writer.save("screen-metronome-tap.png", image.copy(0, 0, image.width(), topLeft(widget, widget.findChild<QPushButton*>("pushButtonSlower"), QPoint(0, 36)).y()));
		}
		{
			Metronome metronome;
			MetronomeWidget widget(&metronome, nullptr);
			widget.setSongName("My Song - My Band");
			widget.setSongRhythm(SongRhythm(142, 4, 4));
			widget.resize(pMetronome->widget()->width(), widget.sizeHint().height());
			widget.show();
			wait(100);
			const QImage image = widget.grab().toImage();
			writer.save("screen-metronome-song.png", image.copy(0, 0, image.width(), topLeft(widget, widget.findChild<QComboBox*>("comboBoxBeatUnit"), QPoint(0, 32)).y()));
		}
		{
			MetronomeSoundsDlg dlg(MetronomeSounds(), nullptr);
			dlg.show();
			wait(100);
			writer.save("screen-metronome-sounds.png", dlg.grab().toImage());
		}
		window.findChild<QDockWidget*>("dockWidgetSlots")->raise();
		wait(100);
	}

	/// Same thing as a user: 12 strong hits on a cymbal that vibrates, then a roll
	void createDoubleHitLearnImage(Bench& bench, SettingsDlg& settings, Writer& writer)
	{
		FakeAudioOutput::Installer installer; // No sound
		Trigger trigger("Left Crash Cymbal", Pad::LEFT_CRASH);
		trigger.inputNotes.insert(DrumNote(LEFT_CRASH));
		DoubleHitLearnDlg dialog(Trigger::List(1, trigger), 0, Pad::getDefaultColor(Pad::LEFT_CRASH), bench.pWindow->findChild<Metronome*>(), &settings);
		dialog.resize(560, 520);
		dialog.show();
		std::mt19937 random(6); // Always the same hits
		const auto vary = [&random](int value, int deviation) {return value-deviation+int(random()%(2*deviation+1));};
		int time = 1000;
		const auto hit = [&](int velocity)
		{
			dialog.onMidiIn(MidiMessage(time, 0x99, LEFT_CRASH, velocity));
			if (random()%4) {dialog.onMidiIn(MidiMessage(time+vary(42, 9), 0x99, LEFT_CRASH, velocity*vary(19, 6)/100));}
		};

		dialog.findChild<QPushButton*>("pushButtonStart")->click();
		for (int i=0; i<DoubleHitLearnDlg::BEAT_COUNT; ++i, time+=1000) {dialog.onBeat(time, MidiSession::BEAT_STRONG, MidiSession::SOURCE_METRONOME);}
		wait(600); // End of the count
		for (int i=0; i<DoubleHitLearnDlg::HIT_COUNT; ++i, time+=1000)
		{
			hit(vary(112, 12));
			QMetaObject::invokeMethod(&dialog, "onSilence");
		}
		QMetaObject::invokeMethod(&dialog, "onCountEnd");
		for (int i=0; i<DoubleHitLearnDlg::ROLL_COUNT && dialog.getStep()==DoubleHitLearnDlg::STEP_ROLL; ++i, time+=vary(122, 12))
		{
			hit(vary(88, 14));
		}
		wait(100);
		const DoubleHitLearner::Result& result = dialog.getResult();
		writer.check(dialog.getStep()==DoubleHitLearnDlg::STEP_RESULT && result.removedCount==result.falseCount && result.rollLostCount==0, "learning of the double hits");
		writer.save("screen-double-hits-learn.png", dialog.grab().toImage());
		dialog.reject();
	}

	/// A bass drum with small false hits when the foot moves
	void createMinimumVelocityLearnImage(Bench& bench, SettingsDlg& settings, Writer& writer)
	{
		FakeAudioOutput::Installer installer; // No sound
		const int note = 36;
		Trigger trigger("Bass Drum", Pad::BASS_DRUM);
		trigger.inputNotes.insert(DrumNote(note));
		MinimumVelocityLearnDlg dialog(Trigger::List(1, trigger), 0, Pad::getDefaultColor(Pad::BASS_DRUM), bench.pWindow->findChild<Metronome*>(), &settings);
		dialog.resize(560, 560);
		dialog.show();
		std::mt19937 random(8); // Always the same hits
		const auto vary = [&random](int value, int deviation) {return value-deviation+int(random()%(2*deviation+1));};
		int time = 1000;
		const auto hit = [&](int delay, int velocity) {dialog.onMidiIn(MidiMessage(time+delay, 0x99, note, velocity));};
		const auto step = [&]() {QMetaObject::invokeMethod(&dialog, "onCountEnd");};

		dialog.findChild<QPushButton*>("pushButtonStart")->click();
		step();
		for (int i=0; i<MinimumVelocityLearnDlg::HIT_COUNT; ++i, time+=500)
		{
			dialog.onBeat(time, i%2 ? MidiSession::BEAT_WEAK : MidiSession::BEAT_STRONG, MidiSession::SOURCE_METRONOME);
			if (i%3==1) {hit(-120, vary(10, 5));}
			hit(5, i%2 ? vary(56, 7) : vary(108, 9));
			QMetaObject::invokeMethod(&dialog, "onSilence");
		}
		step();
		for (int i=0; i<6; ++i, time+=1000) {hit(0, vary(12, 6));}
		dialog.findChild<QPushButton*>("pushButtonNext")->click();
		wait(100);
		const MinimumVelocityLearner::Result& result = dialog.getResult();
		writer.check(dialog.getStep()==MinimumVelocityLearnDlg::STEP_RESULT && result.bFound && result.removedCount==result.falseCount, "learning of the minimum velocity");
		writer.save("screen-min-velocity-learn.png", dialog.grab().toImage());
		dialog.reject();
	}

	void createSettingsImages(Bench& bench, Writer& writer)
	{
		QAction* pActionSettings = bench.pWindow->findChild<QAction*>("actionSettings");
		bench.replay(createDoubleHits());

		writer.check(useDialog<SettingsDlg>([&]() {pActionSettings->trigger();}, [&](SettingsDlg& dialog)
		{
			dialog.resize(1320, 790);
			hideDirectories(dialog);
			selectTrigger(dialog, 0);
			TriggerTableView* pTriggers = dialog.findChild<TriggerTableView*>();
			HitGraphWidget* pGraph = dialog.findChild<HitGraphWidget*>("widgetGraph");

			writer.save("screen-double-hits-before.png", pGraph->grab().toImage());

			writer.check(useDialog<AddMidiNote>([&]() {dialog.findChild<QPushButton*>("pushButtonSetupNotes")->click();}, [&](AddMidiNote& notes)
			{
				writer.save("screen-notes.png", notes.grab().toImage());
			}), "notes dialog");
			selectTrigger(dialog, 0);

			writer.save("screen-settings-triggers.png", dialog.grab().toImage(), {
				topLeft(dialog, dialog.findChild<QPushButton*>("pushButtonSaveTriggersAs"), QPoint(dialog.findChild<QPushButton*>("pushButtonSaveTriggersAs")->width()+190, 12)),
				topLeft(dialog, dialog.findChild<QPushButton*>("pushButtonClearNotes"), QPoint(dialog.findChild<QPushButton*>("pushButtonClearNotes")->width()+16, 12)),
				topLeft(dialog, pTriggers, QPoint(pTriggers->columnWidth(0)-20, 90)),
				topLeft(dialog, pTriggers, QPoint(pTriggers->columnViewportPosition(TriggerItemModel::COLUMN_MINIMUM_VELOCITY), 0)),
				topLeft(dialog, pGraph, QPoint(pGraph->width()/2+60, 12))});

			createDoubleHitLearnImage(bench, dialog, writer);
			createMinimumVelocityLearnImage(bench, dialog, writer);

			// The other pages
			QTreeWidget* pTree = dialog.findChild<QTreeWidget*>("treeWidget");
			dialog.resize(910, 620);
			pTree->setCurrentItem(pTree->topLevelItem(SettingsDlg::SETTING_DRUM_KIT));
			wait(150);
			writer.save("screen-drum-kit.png", dialog.grab().toImage());
			pTree->setCurrentItem(pTree->topLevelItem(SettingsDlg::SETTING_SLOTS));
			dialog.resize(910, 330);
			wait(150);
			writer.save("screen-settings-slots.png", dialog.grab().toImage());

			pTree->setCurrentItem(pTree->topLevelItem(SettingsDlg::SETTING_CURVE));
			dialog.findChild<QComboBox*>("comboBoxScrolling")->setCurrentIndex(1); // Not saved
			wait(150);
			writer.save("screen-settings-curve.png", dialog.grab().toImage());

			// A folder that does not exist: the result is replaced by an example
			pTree->setCurrentItem(pTree->topLevelItem(SettingsDlg::SETTING_YARG));
			dialog.resize(910, 370);
			QLineEdit* pYargDir = dialog.findChild<QLineEdit*>("lineEditYargDir");
			pYargDir->setText("Z:\\missing");
			wait(600);
			pYargDir->blockSignals(true);
			QSpinBox* pOffset = dialog.findChild<QSpinBox*>("spinBoxBeatOffset");
			pOffset->blockSignals(true);
			pOffset->setValue(-15);
			pYargDir->setText("\\\\GAME-PC\\YARG");
			dialog.findChild<QLabel*>("labelYargDirResult")->setText("YARG found, current song: My Song - My Band\n\\\\GAME-PC\\YARG");
			wait(100);
			writer.save("screen-settings-yarg.png", dialog.grab().toImage());
		}), "settings dialog");

		// The same hits with the retrig
		Trigger::List& rTriggers = bench._triggers;
		rTriggers[0].retrigWindow = 150;
		rTriggers[0].retrigLevel = 40;
		bench.saveTriggers();
		writer.check(useDialog<SettingsDlg>([&]() {pActionSettings->trigger();}, [&](SettingsDlg& dialog)
		{
			dialog.resize(1320, 790);
			hideDirectories(dialog);
			selectTrigger(dialog, 0);
			const auto grab = [&]() {return dialog.findChild<HitGraphWidget*>("widgetGraph")->grab().toImage();};
			writer.save("screen-double-hits-after.png", grab());
			writer.saveDark("readme-double-hits.png", grab);
		}), "settings dialog with the retrig");
	}

	void createSlotImages(Bench& bench, Writer& writer)
	{
		SlotListView* pSlots = bench.pWindow->findChild<SlotListView*>("listViewSlots");
		const QPoint position(15, 45);
		const QImage image = grabMenu(bench.pWindow.get(), [&]()
		{
			QContextMenuEvent event(QContextMenuEvent::Mouse, position, pSlots->viewport()->mapToGlobal(position));
			QApplication::sendEvent(pSlots->viewport(), &event);
		}, "Add From Template", QString());
		writer.save("screen-slots-menu.png", image.copy(QRect(image.width()-520, bench.getRect(pSlots).top()-60, 520, 300)));

		SlotOverlay overlay;
		overlay.showText("YARG Elite");
		wait(80);
		QImage game(460, 150, QImage::Format_RGB32);
		game.fill(QColor(70, 78, 96));
		{
			QPainter painter(&game);
			const QPixmap& pixmap = overlay.grab();
			painter.drawPixmap((game.width()-pixmap.width())/2, 28, pixmap);
		}
		overlay.hide();
		writer.save("screen-slot-overlay.png", game);
	}

	QImage grabPadSettings(Bench& bench, int type, int height)
	{
		QDockWidget* pDock = bench.pWindow->findChild<QDockWidget*>("dockWidgetPadSettings");
		bench.selectPadSettings(type);
		TreeViewParameters* pTree = bench.pWindow->findChild<TreeViewParameters*>("treeViewPadSettings");
		if (type==ParamItemProxyModel::TYPE_FOOT_CANCEL)
		{
			pTree->expandAll(); // Described in the help, but disabled
		}
		wait(100);
		pTree->scrollToTop();
		wait(50);
		const QImage image = pDock->grab().toImage();
		return image.copy(0, 0, image.width(), std::min(height, image.height()));
	}

	/// Same thing as a user: 12 flams, then a roll
	void createFlamLearnImage(Bench& bench, Writer& writer)
	{
		FakeAudioOutput::Installer installer; // No sound
		FlamLearnDlg dialog(bench.pWindow->findChild<Metronome*>(), Pad::SNARE, Pad::DICT_NAMES[Pad::SNARE], Pad::getDefaultColor(Pad::SNARE), 100, bench.pWindow.get());
		dialog.resize(560, 520);
		dialog.show();
		std::mt19937 random(8); // Always the same hits
		const auto vary = [&random](int value, int deviation) {return value-deviation+int(random()%(2*deviation+1));};
		int time = 0;
		const auto beats = [&](int count)
		{
			for (int i=0; i<count; ++i)
			{
				time += 857;
				dialog.onBeat(time, MidiSession::BEAT_STRONG, MidiSession::SOURCE_METRONOME);
			}
			time += 800;
		};
		const auto hit = [&](int hitTime, int velocity)
		{
			MidiMessage message(hitTime, 0x99, SNARE, velocity);
			message.padType = Pad::SNARE;
			message.inputPadType = Pad::SNARE;
			dialog.onHit(message);
		};

		dialog.findChild<QPushButton*>("pushButtonStart")->click();
		beats(FlamLearnDlg::BEAT_COUNT);
		wait(500); // End of the count
		for (int i=0; i<FlamLearnDlg::FLAM_COUNT; ++i, time+=857)
		{
			hit(time, vary(52, 8));
			hit(time+vary(34, 12), vary(98, 14));
		}
		wait(400); // End of the last flam
		beats(2*FlamLearnDlg::BEAT_COUNT);
		wait(500);
		for (int i=0; i<FlamLearnDlg::ROLL_COUNT; ++i, time+=vary(94, 12))
		{
			hit(time, vary(88, 12));
		}
		wait(100);
		writer.check(dialog.getStep()==FlamLearnDlg::STEP_RESULT && dialog.getResult().recognizedCount>=11, "learning of the flams");
		writer.save("screen-flam-learn.png", dialog.grab().toImage());
		dialog.reject();
	}

	/// Accents, then ghost notes. One image while the user plays, and one with the result
	void createForceLearnImages(Bench& bench, Writer& writer)
	{
		FakeAudioOutput::Installer installer; // No sound
		ForceLearnDlg dialog(bench.pWindow->findChild<Metronome*>(), ScoreMatcher::ForceCheck(), bench.pWindow.get());
		dialog.resize(560, 620);
		dialog.show();
		std::mt19937 random(9); // Always the same hits
		const auto vary = [&random](int value, int deviation) {return value-deviation+int(random()%(2*deviation+1));};
		int time = 0;
		const auto play = [&](int beatCount, int onBeat, int between, int count)
		{
			for (int i=0; i<beatCount; ++i, time+=857) {dialog.onBeat(time, MidiSession::BEAT_STRONG, MidiSession::SOURCE_METRONOME);}
			wait(500); // End of the count
			for (int i=0; i<count; ++i, time+=428)
			{
				dialog.onBeat(time, i%2 ? MidiSession::BEAT_WEAK : MidiSession::BEAT_STRONG, MidiSession::SOURCE_METRONOME);
				MidiMessage message(time+vary(0, 25), 0x99, SNARE, i%2 ? vary(between, 7) : vary(onBeat, 7));
				message.padType = Pad::SNARE;
				message.inputPadType = Pad::SNARE;
				dialog.onHit(message);
			}
		};
		dialog.findChild<QPushButton*>("pushButtonStart")->click();
		play(ForceLearnDlg::BEAT_COUNT, 112, 82, ForceLearnDlg::HIT_COUNT);
		play(2*ForceLearnDlg::BEAT_COUNT, 82, 30, 22);
		wait(100);
		writer.save("screen-force-learn-playing.png", dialog.grab().toImage());
		play(0, 82, 30, ForceLearnDlg::HIT_COUNT-22);
		wait(100);
		writer.check(dialog.getStep()==ForceLearnDlg::STEP_RESULT && dialog.getResult().bAccents && dialog.getResult().bGhosts && dialog.getResult().rightGhosts>=15, "learning of the accents");
		writer.save("screen-force-learn.png", dialog.grab().toImage());
		dialog.reject();
	}

	/// The result: the same delay at the two tempos, and one hit which is a mistake
	void createSoundDelayLearnImage(Bench& bench, Writer& writer)
	{
		FakeAudioOutput::Installer installer; // No sound
		SoundDelayLearnDlg dialog(bench.pWindow->findChild<Metronome*>(), 0, bench.pWindow.get());
		dialog.resize(560, 600);
		dialog.show();
		std::mt19937 random(4); // Always the same hits
		const auto vary = [&random](int value, int deviation) {return value-deviation+int(random()%(2*deviation+1));};
		int time = 0;
		const auto play = [&](int beatCount, int interval, int late)
		{
			for (int i=0; i<beatCount; ++i, time+=interval) {dialog.onBeat(time, MidiSession::BEAT_STRONG, MidiSession::SOURCE_METRONOME);}
			wait(500); // End of the count
			for (int i=0; i<=SoundDelayLearnDlg::HIT_COUNT; ++i, time+=interval)
			{
				dialog.onBeat(time, MidiSession::BEAT_STRONG, MidiSession::SOURCE_METRONOME);
				MidiMessage message(time+(i==9 && interval>600 ? late+110 : vary(late, 14)), 0x99, SNARE, 100);
				message.padType = Pad::SNARE;
				message.inputPadType = Pad::SNARE;
				dialog.onHit(message);
			}
		};
		dialog.findChild<QPushButton*>("pushButtonStart")->click();
		play(SoundDelayLearnDlg::BEAT_COUNT, 750, 38);
		play(2*SoundDelayLearnDlg::BEAT_COUNT, 500, 34);
		wait(100);
		writer.check(dialog.getStep()==SoundDelayLearnDlg::STEP_RESULT && dialog.getResult().bFound && !dialog.getResult().bTempo, "learning of the sound delay");
		writer.save("screen-sound-delay-learn.png", dialog.grab().toImage());
		dialog.reject();
	}

	/// A drummer who does not press the pedal much, the other steps are the ones of the assistant
	void createHiHatLearnImage(Bench& bench, Writer& writer)
	{
		FakeAudioOutput::Installer installer; // No sound
		const Slot::Ptr pSlot = createSlot();
		pSlot->setName(SlotTemplate::getName(SlotTemplate::YARG_ELITE));
		SlotTemplate::apply(SlotTemplate::YARG_ELITE, *pSlot);
		HiHatLearnDlg dialog(pSlot, bench.pWindow->findChild<Metronome*>(), 0, true, bench.pWindow.get());
		dialog.show();
		dialog.findChild<QPushButton*>("pushButtonStart")->click();
		std::mt19937 random(8); // Always the same hits
		playHiHatLearning(dialog, Foot{"", 18, 85, 90, 50, 85, 8, 1, 2, 8}, "xxxoxxxoxxxoxxxoxxxoxxxoxxxoxxxo", random);
		wait(100);
		writer.check(dialog.getStep()==HiHatLearnDlg::STEP_RESULT && dialog.getResult().rightCount>=31, "learning of the hi-hat");
		writer.save("screen-hi-hat-learn.png", dialog.grab().toImage());
		dialog.reject();
	}

	/// Guide: a step of a provided guide on a setting, and a question of an assistant
	void createGuideImages(Bench& bench, Writer& writer)
	{
		MainWindow& window = *bench.pWindow;
		const QTemporaryDir dir;
		Guide::setDirectory(dir.path()); // The last guides are not kept in the folder of the user
		GuideMarker::setAnimated(false);
		GuideBubble::setScreen(QRect(window.mapToGlobal(QPoint(0, 0)), window.size()));
		Guide* pGuide = window.getGuide();
		Guide::Document document;
		writer.check(Guide::find("flams", document), "guide of the flams");
		pGuide->start(document, 2);
		const QRect panel = bench.getRect(window.findChild<QDockWidget*>("dockWidgetPadSettings"));
		const auto grabPanel = [&]()
		{
			wait(400);
			const QImage image = pGuide->grab();
			return image.copy(QRect(panel.left()-170, panel.top()-34, panel.width()+170, 330) & image.rect());
		};
		writer.save("screen-guide.png", grabPanel());
		writer.saveDark("readme-guide.png", grabPanel);

		// A question, with its choices
		Guide::Document question;
		const QJsonObject json{{"title", "Lesson"}, {"steps", QJsonArray({QJsonObject{{"title", "Your fills"}, {"text", "Your toms come **late** at the end of the fills. What do you want to do?"}, {"icon", "assistant"},
			{"answers", QJsonArray({"Play it slower", "Show me the bars", "Another exercise", "Stop for today"})}, {"answers_as_list", true}}})}};
		writer.check(Guide::Document::fromJson(json, question).isEmpty(), "guide with a question");
		pGuide->start(question);
		wait(400);
		writer.save("screen-guide-question.png", pGuide->getBubble()->grab().toImage());
		pGuide->stop();

		// Where the guides are
		QMenu* pHelp = window.findChild<QMenu*>("menuHelp");
		const QPoint corner = window.menuBar()->actionGeometry(pHelp->menuAction()).bottomLeft();
		const QImage menu = grabMenu(&window, [&]() {pHelp->exec(window.menuBar()->mapToGlobal(corner));}, "Guides", QString());
		const QPoint origin = window.menuBar()->mapTo(&window, corner);
		writer.save("screen-guide-menu.png", menu.copy(QRect(origin.x()-30, 0, 620, origin.y()+270) & menu.rect()));

		// The search in all the guides
		writer.check(useDialog<GuideListDlg>([&]() {window.findChild<QAction*>("actionSearchGuide")->trigger();}, [&writer](GuideListDlg& dialog)
		{
			dialog.resize(800, 460);
			dialog.setSearch("hi-hat");
			wait(100);
			writer.save("screen-guides.png", dialog.grab().toImage());
			writer.saveDark("readme-guides.png", [&dialog]()
			{
				dialog.setSearch(QString()); // The list again, with the colors of this theme
				dialog.setSearch("hi-hat");
				wait(100);
				return dialog.grab().toImage();
			});
		}), "window of the guides");
		Guide::setDirectory(QString());
		GuideMarker::setAnimated(true);
		GuideBubble::setScreen(QRect());
	}

	void createHiHatImages(Bench& bench, Writer& writer)
	{
		MainWindow& window = *bench.pWindow;
		bench.selectPadSettings(0);
		EProPlot* pPlot = bench.getPlot();

		bench.selectSlot(1); // YARG Elite
		bench.replay(createHiHat());
		bench.setTimeRange(500, 5000);
		bench.hover(3950, 70, "Hi Hat Position");
		writer.save("screen-hi-hat-elite.png", pPlot->grab().toImage());

		bench.selectSlot(0); // Rock Band
		bench.setTimeRange(500, 5000);
		bench.hover(3950, 70, "Hi Hat Position");
		writer.save("screen-hi-hat-rock-band.png", pPlot->grab().toImage());
		writer.saveDark("readme-hi-hat.png", [&]()
		{
			bench.hover(3950, 70, "Hi Hat Position");
			return pPlot->grab().toImage();
		});

		// The same with all the pads on one scale
		window.findChild<QPushButton*>("buttonClassic")->click();
		bench.hover(3950, 70, "Hi Hat Position");
		wait(50);
		writer.save("screen-graph-classic.png", pPlot->grab().toImage());
		window.findChild<QPushButton*>("buttonLanes")->click();

		// Hits ignored for several reasons
		Performance performance;
		performance.movePedal(0, 40, 10, 4);
		performance.hit(300, SNARE, 112).hit(350, SNARE, 18).hit(700, HIHAT_BOW, 90).hit(1100, SNARE, 108).hit(1145, SNARE, 15);
		performance.hit(1500, HIHAT_BOW, 84).hit(1900, SNARE, 110).hit(1956, SNARE, 20).hit(2300, RIDE, 80);
		bench.replay(performance);
		bench.setTimeRange(600, 3000);
		bench.hover(1645, 15, "Snare");
		writer.save("screen-ignored.png", pPlot->grab().toImage());

		// Beats of the song. Nothing is received from the network
		YargListener::listenAddress = QHostAddress::LocalHost;
		YargListener::listenPort = 0;
		for (QwtPlotItem* pItem : pPlot->itemList(QwtPlotItem::Rtti_PlotCurve))
		{
			if (pItem->title().text().startsWith("Songs and beats"))
			{
				pItem->setVisible(true);
				bench.replay(createSongWithBeats());
				static_cast<BeatCurve*>(pItem)->addSong(2650, "My Song - My Band");
				static_cast<BeatCurve*>(pItem)->addRhythm(2900, SongRhythm(120, 4, 4));
				static_cast<BeatCurve*>(pItem)->addSection(4900, MidiSession::SECTION_CHORUS);
				bench.setTimeRange(2500, 5300);
				QEvent leaveEvent(QEvent::Leave);
				QApplication::sendEvent(pPlot->canvas(), &leaveEvent);
				wait(50);
				writer.save("screen-beats.png", pPlot->grab().toImage());
				pItem->setVisible(false);
			}
		}

		bench.replay(createMetronomeExercise());
		bench.setTimeRange(200, 4300);
		QEvent leaveEvent(QEvent::Leave);
		QApplication::sendEvent(pPlot->canvas(), &leaveEvent);
		wait(50);
		writer.save("screen-metronome-graph.png", pPlot->grab().toImage());
		bench.replay(createMetronomeExercise(true));
		bench.setTimeRange(700, 4700);
		wait(50);
		writer.save("screen-metronome-silent.png", pPlot->grab().toImage());

		// Timing of an exercise
		QDockWidget* pTiming = bench.pWindow->findChild<QDockWidget*>("dockWidgetTiming");
		pTiming->raise();
		bench.replay(createTimingExercise());
		QDockWidget* pPadSettings = bench.pWindow->findChild<QDockWidget*>("dockWidgetPadSettings");
		pPadSettings->hide(); // Enough space for all the pads
		wait(400);
		{
			TimingWidget* pWidget = bench.pWindow->findChild<TimingWidget*>();
			pWidget->updateReport();
			writer.check(bench.pWindow->findChild<QLabel*>("labelTimingAverage")->text().contains("ms"), "timing of the exercise");
			const auto grab = [pWidget]()
			{
				const QImage image = pWidget->grab().toImage();
				const QTreeWidget* pTree = pWidget->findChild<QTreeWidget*>("treeTiming");
				const int bottom = pTree->mapTo(pWidget, QPoint(0, pTree->header()->height()+pTree->visualItemRect(pTree->topLevelItem(pTree->topLevelItemCount()-1)).bottom())).y()+10;
				const int details = pWidget->findChild<QLabel*>("labelTimingDetails")->geometry().top()-6;
				QImage result(image.width(), bottom+image.height()-details, QImage::Format_RGB32); // Without the empty rows
				QPainter painter(&result);
				painter.drawImage(0, 0, image);
				painter.drawImage(0, bottom, image, 0, details);
				painter.end();
				return result;
			};
			writer.save("screen-timing.png", grab());
			writer.saveDark("readme-timing.png", grab);
		}

		// Analysis of a session: the clicks are heard late, and the bass drum sends double hits
		{
			QDockWidget* pAnalysis = bench.pWindow->findChild<QDockWidget*>("dockWidgetAnalysis");
			pAnalysis->raise();
			bench.replay(createAnalysisSession());
			wait(100);
			bench.pWindow->findChild<QPushButton*>("buttonAnalyze")->click();
			wait(200);
			QWidget* pWidget = bench.pWindow->findChild<AnalysisWidget*>();
			const QWidget* pPads = pWidget->findChild<QWidget*>("labelPadHistoryTitle");
			writer.check(pAnalysis->windowTitle()=="Analysis (2)", "two suggestions in the analysis");
			const auto grab = [pWidget, pPads]()
			{
				const QImage image = pWidget->grab().toImage();
				return image.copy(0, 0, image.width(), std::min(image.height(), int(pPads->mapTo(pWidget, QPoint()).y()*image.devicePixelRatio())));
			};
			writer.save("screen-analysis.png", grab());
			writer.saveDark("readme-analysis.png", grab);
			for (QwtPlotItem* pItem : pPlot->itemList(QwtPlotItem::Rtti_PlotMarker))
			{
				// Always the same time in the image
				QwtPlotMarker* pMarker = static_cast<QwtPlotMarker*>(pItem);
				QwtText label = pMarker->label();
				if (label.text().contains("Analysis 1"))
				{
					label.setText(label.text().replace(QRegularExpression("\\d\\d:\\d\\d"), "21:30"));
					pMarker->setLabel(label);
				}
			}
			bench.setTimeRange(28500, 33500);
			writer.save("screen-analysis-graph.png", pPlot->grab().toImage());

			// Search of the double hits
			{
				QPushButton* pFind = bench.pWindow->findChild<QPushButton*>("buttonFindHits");
				HitResults* pFound = bench.pWindow->findChild<HitResults*>();
				pFind->click();
				wait(100);
				writer.check(pFound->getItems().size()>3, "some hits are found");
				pFound->selectNext();
				pFound->selectNext();
				wait(100);
				const auto grabFound = [&]()
				{
					const QImage image = pWidget->grab().toImage();
					return image.copy(0, 0, image.width(), std::min(image.height(), int((pFound->mapTo(pWidget, QPoint()).y()+pFound->height()+6)*image.devicePixelRatio())));
				};
				writer.save("screen-find-hits.png", grabFound());
				writer.saveDark("readme-find-hits.png", grabFound);
				writer.save("screen-find-hits-graph.png", pPlot->grab().toImage());
				pFind->click();
				wait(100);
			}

			// The pads of five sessions: the snare has more and more double hits, the crosstalk of the floor tom is gone
			{
				const QTemporaryDir padDir;
				PadHistory history;
				history.open(padDir.filePath("pad-history.json"));
				const int SNARE_DOUBLES[] = {3, 5, 2, 4, 31};
				const int TOM_WEAK[] = {38, 44, 35, 41, 3};
				for (int i=0; i<5; ++i)
				{
					PadHistory::Session session;
					session.id = QString("auto-%1.csv").arg(i);
					session.date = QDateTime(QDate(2026, 12, 20+2*i), QTime(21, 0));
					session.kit = "My kit";
					session.duration = 2700;
					session.pads.push_back(PadHistory::Pad{"Snare", 1840+35*i, SNARE_DOUBLES[i], 2, 6+i});
					session.pads.push_back(PadHistory::Pad{"Hi-Hat", 2610+50*i, 1, 0, 0});
					session.pads.push_back(PadHistory::Pad{"Bass Drum", 1520+20*i, 4-i%2, 0, 3});
					session.pads.push_back(PadHistory::Pad{"Floor Tom", 430+12*i, 0, TOM_WEAK[i], 1});
					session.pads.push_back(PadHistory::Pad{"Right Crash", 260+8*i, 0, 1, 14+i%3});
					session.pads.push_back(PadHistory::Pad{"Ride", 610+15*i, 0, 0, 0});
					history.record(session);
				}
				AnalysisWidget* pAnalysisWidget = bench.pWindow->findChild<AnalysisWidget*>();
				const PadHistory::State state = history.getState("My kit");
				writer.check(state.isCompared() && state.trends.size()==2 && state.trends[0].points.size()==5, "the pads are compared from one session to the next");
				pAnalysisWidget->setPadHistory(state);
				wait(100);
				const QWidget* pTitle = pAnalysisWidget->findChild<QLabel*>("labelPadHistoryTitle");
				const QWidget* pPads = pAnalysisWidget->findChild<QLabel*>("labelPadHistoryTable");
				const int top = pTitle->mapTo(pAnalysisWidget, QPoint()).y();
				writer.save("screen-pad-history.png", pAnalysisWidget->grab(QRect(0, top, pAnalysisWidget->width(), pPads->mapTo(pAnalysisWidget, QPoint()).y()+pPads->height()+6-top)).toImage());
				pAnalysisWidget->setPadHistory(PadHistory().getState());
			}
			if (QPushButton* pApplyAll = bench.pWindow->findChild<QPushButton*>("buttonApplyAll"))
			{
				pApplyAll->click();
				wait(200);
				writer.check(pAnalysis->windowTitle()=="Analysis", "the suggestions of the analysis are applied");
			}

			// The settings of the other images do not change
			for (int i=0; i<2; ++i)
			{
				// The cards are made again after each click
				const QList<QPushButton*> buttons = pWidget->findChildren<QPushButton*>("buttonRevert");
				const auto it = std::find_if(buttons.begin(), buttons.end(), [](const QPushButton* pButton) {return pButton->isVisible();});
				if (it!=buttons.end())
				{
					(*it)->click();
					wait(100);
				}
			}
			writer.check(pAnalysis->windowTitle()=="Analysis (2)", "the suggestions of the analysis are reverted");

			// Search of the open hits which are alone
			{
				QPushButton* pFind = bench.pWindow->findChild<QPushButton*>("buttonFindHits");
				HitResults* pFound = bench.pWindow->findChild<HitResults*>();
				bench.replay(createOpenHitsSession());
				pFind->click();
				bench.pWindow->findChild<QToolButton*>("buttonFind_open_or_closed")->click();
				wait(100);
				writer.check(pFound->getItems().size()==2, "two open hits are found");
				pFound->selectNext();
				wait(100);
				const QImage image = pWidget->grab().toImage();
				writer.save("screen-find-hits-hihat.png", image.copy(0, 0, image.width(), std::min(image.height(), int((pFound->mapTo(pWidget, QPoint()).y()+pFound->height()+6)*image.devicePixelRatio()))));
				bench.pWindow->findChild<QToolButton*>("buttonFind_close_together")->click();
				pFind->click();
			}
		}
		pPadSettings->show();
		bench.pWindow->findChild<QDockWidget*>("dockWidgetSlots")->raise();
		wait(50);

		bench.replay(performance);
		bench.setTimeRange(600, 3000);
		bench.hover(1645, 15, "Snare");

		// Menu of the graph
		writer.save("screen-graph-menu.png", grabMenu(nullptr, [&]()
		{
			const QPoint position(300, 60);
			QMouseEvent event(QEvent::MouseButtonPress, position, pPlot->mapToGlobal(position), Qt::RightButton, Qt::RightButton, Qt::NoModifier);
			QApplication::sendEvent(pPlot, &event);
		}, QString(), "Ignored hits"));

		// Pad settings
		const QSize size = window.size();
		window.resize(size.width(), 1080);
		window.resizeDocks({window.findChild<QDockWidget*>("dockWidgetPadSettings")}, {800}, Qt::Vertical);
		window.resizeDocks({window.findChild<QDockWidget*>("dockWidgetPadSettings")}, {520}, Qt::Horizontal);
		wait(200);
		writer.save("screen-pad-hi-hat.png", grabPadSettings(bench, ParamItemProxyModel::TYPE_HIHAT, 490));
		writer.save("screen-pad-foot-splash.png", grabPadSettings(bench, ParamItemProxyModel::TYPE_FOOT_CANCEL, 390));
		writer.save("screen-pad-flams.png", grabPadSettings(bench, ParamItemProxyModel::TYPE_FLAMS, 215));

		// Functions of the snare flam
		bench.selectPadSettings(ParamItemProxyModel::TYPE_FLAMS);
		QPushButton* pEdit = nullptr;
		for (QPushButton* p : window.findChild<TreeViewParameters*>("treeViewPadSettings")->findChildren<QPushButton*>())
		{
			if (p->text()=="Edit..." && (!pEdit || bench.getRect(p).top()<bench.getRect(pEdit).top()))
			{
				pEdit = p;
			}
		}
		writer.check(pEdit && useDialog<DialogFunction>([&]() {pEdit->click();}, [&](DialogFunction& dialog)
		{
			dialog.resize(560, 340);
			wait(100);
			writer.save("screen-flam-function.png", dialog.grab().toImage());
		}), "function dialog");

		createFlamLearnImage(bench, writer);
		createForceLearnImages(bench, writer);
		createSoundDelayLearnImage(bench, writer);
		createHiHatLearnImage(bench, writer);

		window.resize(size);
		window.findChild<QAction*>("actionDefaultLayout")->trigger();
		bench.selectPadSettings(0);
		wait(200);
		createGuideImages(bench, writer);
		bench.selectPadSettings(0);
	}

	int getNote(int padType, DrumSound::Type sound=DrumSound::NORMAL)
	{
		switch (sound)
		{
		case DrumSound::RIMSHOT: return SNARE_RIM;
		case DrumSound::CROSS_STICK: return SNARE_SIDE;
		case DrumSound::BELL: return RIDE_BELL;
		case DrumSound::SPLASH: return SPLASH;
		case DrumSound::CHINA: return CHINA;
		default: break;
		}
		switch (padType)
		{
		case Pad::SNARE: return SNARE;
		case Pad::HIHAT: return HIHAT_EDGE;
		case Pad::TOM1: return TOM_1;
		case Pad::TOM2: return TOM_2;
		case Pad::TOM3: return FLOOR_TOM;
		case Pad::LEFT_CRASH: return LEFT_CRASH;
		case Pad::RIGHT_CRASH: return RIGHT_CRASH;
		case Pad::RIDE: return RIDE;
		default: return KICK;
		}
	}

	/// Hits of a player with some errors, or their beginning
	/// @param tempo 0 for the one of the score
	/// @param missed One note is missing each time that this number of notes is played, 0 to miss them with the hi-hat
	ExerciseTake createTake(const Score& score, int passCount, double tempo=0, int missed=0)
	{
		ExerciseTake take;
		take.score = score;
		take.tempo = tempo>0 ? tempo : score.getTempo();
		take.begin = 5000;
		const double whole = 4*60000/take.tempo;
		const double pass = 1000*score.getDuration(take.tempo); // The tempo does not change in this score
		take.end = take.begin+int(passCount*pass);
		unsigned int random = 1;
		int position = 0; // Of the pedal
		take.messages.push_back(MidiSession::Message{0, 0xB9, 4, 127, QString()});
		for (int i=0; i<passCount; ++i)
		{
			int count = 0;
			int index = 0;
			int accentCount = 0;
			int ghostCount = 0;
			int soundCount = 0;
			for (const Score::Note& note : score.getNotes())
			{
				const double time = take.begin+i*pass+(note.moment+score.getOffset())*whole;
				take.expected.push_back(ScoreMatcher::Expected{time, note.padType, note.hiHat, note.bGrace, note.force, 0, note.sound});
				random = random*1103515245+12345;
				const int hitTime = int(time)+int((random>>16)%25)-8;
				if (note.hiHat!=Score::HIHAT_ANY)
				{
					const int target = note.hiHat==Score::HIHAT_CLOSED ? 0 : ++count%9==4 ? 22 : 75;
					for (int step=1; step<=5 && target!=position; ++step)
					{
						take.messages.push_back(MidiSession::Message{hitTime-90+step*12, 0xB9, 4, 127-(position+(target-position)*step/5), QString()});
					}
					position = target;
				}
				if (missed>0 ? ++index%missed!=missed/2 : count%23!=15)
				{
					// Sometimes with the wrong force
					const int spread = int((random>>18)%30);
					const int velocity = note.force==Score::FORCE_ACCENT ? (++accentCount%5==3 ? 85 : 120) : note.force==Score::FORCE_GHOST ? (++ghostCount%9==5 ? 82 : 30+spread/2) : note.force==Score::FORCE_ANY && accentCount+ghostCount>0 ? 80+spread/4 : 80+spread;
					take.messages.push_back(MidiSession::Message{hitTime, 0x99, getNote(note.padType, note.sound!=DrumSound::NORMAL && ++soundCount%5==3 ? DrumSound::NORMAL : note.sound), velocity, QString()});
				}
			}
		}
		std::stable_sort(take.messages.begin(), take.messages.end(), [](const MidiSession::Message& a, const MidiSession::Message& b) {return a.time<b.time;});
		return take;
	}

	/// Opens an exercise, and plays it with a few errors
	/// @param szExercise One of eProDrums, or a file .ly of this directory
	void playExercise(MainWindow& window, Writer& writer, const char* szExercise, double tempo, int missed, int minRight=100)
	{
		Exercises& rExercises = *window.findChild<Exercises*>();
		rExercises.getPlayer().setScore(Score());
		if (QString(szExercise).endsWith(".ly"))
		{
			rExercises.open({QDir(DOC_IMAGES_DIR).filePath(szExercise)});
		}
		for (const ExerciseList::Node* pNode : rExercises.getList().getExercises())
		{
			if (pNode->provided==szExercise)
			{
				writer.check(rExercises.select(pNode->id).isEmpty(), szExercise);
				break;
			}
		}
		for (int i=0; i<200 && rExercises.getPlayer().getScore().isEmpty(); ++i)
		{
			wait(50); // LilyPond draws it
		}
		ExercisePlayer& rPlayer = rExercises.getPlayer();
		writer.check(!rPlayer.getScore().isEmpty(), "LilyPond");
		const ExerciseTake take = createTake(rPlayer.getScore(), 1, tempo, missed);
		const Slot::Ptr pSlot = window.findChild<SlotListView*>("listViewSlots")->model()->index(1, 0).data(SlotItemModel::SLOT_ROLE).value<Slot::Ptr>();
		Settings settings; // Same drum kit
		settings.reloadDrumKitMidiMap();
		rPlayer.setTake(take, take.play(*settings.getDrumKitMidiMap(), *pSlot, 0));
		wait(200);
		writer.check(rPlayer.getReport().all.right>minRight, "hits of the exercise");
	}

	/// The signs of the sounds that the games do not know, with some of them played at the wrong place
	void createSoundsImage(MainWindow& window, Writer& writer)
	{
		playExercise(window, writer, "sounds.ly", 90, 0, 10);
		window.findChild<QAction*>("actionFullScreenScore")->trigger();
		QWidget* pFullScreen = window.findChild<QWidget*>("scoreWindow");
		pFullScreen->showNormal();
		pFullScreen->resize(1280, 760);
		wait(300);
		writer.save("screen-exercises-sounds.png", pFullScreen->grab().toImage());
		pFullScreen->findChild<QPushButton*>("buttonLeaveFullScreen")->click();
		wait(100);
	}

	/// Two rich scores: the lesson with its report, and all the rhythms on the snare in full screen
	void createReadmeExerciseImages(Bench& bench, Writer& writer)
	{
		MainWindow& window = *bench.pWindow;
		Exercises& rExercises = *window.findChild<Exercises*>();
		const QSize size = window.size();
		window.resize(1400, 960);
		window.findChild<QDockWidget*>("dockWidgetPadSettings")->hide();
		window.findChild<QDockWidget*>("dockWidgetExercises")->raise();
		playExercise(window, writer, "level2-12-study", 90, 23);
		window.findChild<ScoreView*>()->verticalScrollBar()->setValue(300); // The notes, not the title
		ExerciseTree* pTree = window.findChild<ExerciseTree*>("treeExercises");
		pTree->scrollToItem(pTree->findItem(rExercises.getCurrent()), QAbstractItemView::PositionAtCenter);
		// Only what is useful for the exercises
		window.findChild<QPushButton*>("buttonActivity_practice")->click();
		const auto grabActivity = [&]()
		{
			wait(200);
			pTree->scrollToItem(pTree->findItem(rExercises.getCurrent()), QAbstractItemView::PositionAtCenter);
			return window.grab().toImage();
		};
		writer.save("screen-activities.png", grabActivity());
		writer.saveDark("readme-exercises.png", grabActivity);
		window.findChild<QPushButton*>("buttonActivity_everything")->click();

		playExercise(window, writer, "very-big-review.ly", 60, 43);
		window.findChild<QAction*>("actionFullScreenScore")->trigger();
		QWidget* pFullScreen = window.findChild<QWidget*>("scoreWindow");
		pFullScreen->showNormal();
		pFullScreen->resize(1400, 900);
		wait(300);
		if (pFullScreen->findChild<ScoreView*>()->isReportVisible())
		{
			pFullScreen->findChild<QToolButton*>("buttonCloseReport")->click();
		}
		pFullScreen->findChild<ScoreView*>()->verticalScrollBar()->setValue(300); // The notes, not the title
		wait(100);
		writer.save("readme-exercises-full-screen.png", pFullScreen->grab().toImage());
		pFullScreen->findChild<QPushButton*>("buttonLeaveFullScreen")->click();
		createSoundsImage(window, writer);
		rExercises.getPlayer().setScore(Score());
		window.findChild<QPushButton*>("buttonLanes")->click();
		window.findChild<QDockWidget*>("dockWidgetPadSettings")->show();
		window.findChild<QDockWidget*>("dockWidgetSlots")->raise();
		window.resize(size);
		wait(100);
	}

	void createExerciseImages(Bench& bench, Writer& writer)
	{
		MainWindow& window = *bench.pWindow;
		bench.selectSlot(1);
		window.findChild<QDockWidget*>("dockWidgetPadSettings")->hide();
		window.findChild<QDockWidget*>("dockWidgetExercises")->raise();
		Exercises& rExercises = *window.findChild<Exercises*>();
		for (const ExerciseList::Node* pNode : rExercises.getList().getExercises())
		{
			if (pNode->provided=="1-hihat-closed-open")
			{
				writer.check(rExercises.select(pNode->id).isEmpty(), "exercise");
			}
		}
		for (int i=0; i<200 && rExercises.getPlayer().getScore().isEmpty(); ++i)
		{
			wait(50); // LilyPond draws it
		}
		writer.check(!rExercises.getPlayer().getScore().isEmpty(), "LilyPond");

		// The result
		ExercisePlayer& rPlayer = window.findChild<Exercises*>()->getPlayer();
		const ExerciseTake take = createTake(rPlayer.getScore(), 1);
		const Slot::Ptr pSlot = window.findChild<SlotListView*>("listViewSlots")->model()->index(1, 0).data(SlotItemModel::SLOT_ROLE).value<Slot::Ptr>();
		Settings settings; // Same drum kit
		settings.reloadDrumKitMidiMap();
		rPlayer.setTake(take, take.play(*settings.getDrumKitMidiMap(), *pSlot, 0));
		wait(200);
		writer.check(rPlayer.getReport().all.right>80, "hits of the exercise");
		writer.save("screen-exercises.png", window.grab().toImage());

		// The menu beside the button to play
		{
			QWidget* pPanel = window.findChild<ExercisesWidget*>();
			QPushButton* pPlay = window.findChild<QPushButton*>("buttonPlayExercise");
			QMenu* pMenu = window.findChild<QMenu*>("menuPlay");
			const QImage& image = grabMenu(pPanel, [&]() {pMenu->exec(pPlay->mapToGlobal(QPoint(0, pPlay->height())));}, QString(), window.findChild<QAction*>("actionFollowScore")->text());
			const QWidget* pFrame = window.findChild<QWidget*>("framePlay");
			const int top = std::max(0, pFrame->mapTo(pPanel, QPoint()).y()-4);
			const int bottom = pPanel->height();
			writer.check(!image.isNull(), "menu to follow the score");
			writer.save("screen-exercise-follow.png", image.copy(0, top, pPanel->width(), std::min(bottom, pPanel->height())-top));
		}

		// Folders of the first list
		for (const ExerciseList::Node::Ptr& pNode : rExercises.getList().getRoot().children)
		{
			window.findChild<ExerciseTree*>("treeExercises")->findItem(pNode->id)->setExpanded(pNode->name.startsWith("Read") || pNode->name.startsWith("Find") || pNode->name=="Fills");
		}
		window.findChild<ExerciseTree*>("treeExercises")->scrollToTop();
		wait(100);
		QWidget* pTab = window.findChild<ExercisesWidget*>();
		writer.save("screen-exercise-list.png", pTab->grab().toImage());

		// The size does not depend on the screen
		window.findChild<QAction*>("actionFullScreenScore")->trigger();
		QWidget* pFullScreen = window.findChild<QWidget*>("scoreWindow");
		pFullScreen->showNormal();
		pFullScreen->resize(1280, 720);
		wait(300);
		ExerciseReportView* pReport = pFullScreen->findChild<ExerciseReportView*>();
		ReportActions::Commands commands;
		commands.state = ReportActions::Commands::READY;
		const auto getPad = [](Exercises::DrumCommand command)
		{
			const int type = Exercises::getDefaultPad(command);
			return ReportActions::Commands::Pad{Exercises::getCommandPadName(type), QColor(Pad::getDefaultColor(Pad::Type(type)))};
		};
		commands.up = getPad(Exercises::COMMAND_UP);
		commands.down = getPad(Exercises::COMMAND_DOWN);
		commands.choose = getPad(Exercises::COMMAND_CHOOSE);
		commands.cancel = getPad(Exercises::COMMAND_CANCEL);
		pReport->setCommands(commands);
		pFullScreen->findChild<ScoreView*>()->setReportVisible(true, false); // Its height
		wait(100);
		writer.save("screen-exercises-report.png", pReport->grab().toImage());
		pFullScreen->findChild<QToolButton*>("buttonCloseReport")->click();
		pFullScreen->findChild<ScoreView*>()->verticalScrollBar()->setValue(0); // With the legend
		wait(100);
		writer.save("screen-exercises-full-screen.png", pFullScreen->grab().toImage());
		pFullScreen->findChild<QPushButton*>("buttonLeaveFullScreen")->click();
		wait(100);

		// Settings proposed from the hits
		QString error;
		SettingsProposal proposal = SettingsProposal::create(pSlot, QJsonObject{{"hihat.secured_position", 12}, {"hihat.position.threshold", 18}}, error);
		const QString reason = "<p>Two open notes were sent as closed ones: your foot was at 22, under the control position.</p>";
		proposal.compare(take, *settings.getDrumKitMidiMap(), 0);
		ProposalBanner* pBanner = rExercises.getBanner();
		pBanner->show("The assistant proposes these settings", reason+proposal.getText());
		wait(200);
		writer.save("screen-exercises-proposal.png", pBanner->grab().toImage());
		writer.saveDark("readme-proposal.png", [pBanner]() {return pBanner->grab().toImage();});
		pBanner->hide();

		rPlayer.setScore(Score());
		window.findChild<QPushButton*>("buttonLanes")->click();
		window.findChild<QDockWidget*>("dockWidgetPadSettings")->show();
		window.findChild<QDockWidget*>("dockWidgetSlots")->raise();
		bench.selectSlot(0);
	}

	/// Invented song of 104 bars: a rock beat, with a fill at the end of each part
	QString createSongText()
	{
		const int RESOLUTION = 192;
		const int BAR = 4*RESOLUTION;
		const std::pair<int, const char*> parts[] = {{0, "Intro"}, {8, "Verse 1"}, {24, "Chorus 1"}, {40, "Verse 2"}, {56, "Chorus 2"}, {72, "Bridge"}, {84, "Chorus 3"}, {104, ""}};
		QString events;
		QString notes;
		const auto add = [&notes](int tick, int lane, bool bCymbal=false)
		{
			notes += QString("  %1 = N %2 0\n").arg(tick).arg(lane);
			notes += bCymbal ? QString("  %1 = N %2 0\n").arg(tick).arg(64+lane) : QString();
		};
		for (int part=0; parts[part].first<104; ++part)
		{
			events += QString("  %1 = E \"section %2\"\n").arg(parts[part].first*BAR).arg(parts[part].second);
			const bool bChorus = QString(parts[part].second).startsWith("Chorus");
			for (int bar=parts[part].first; bar<parts[part+1].first; ++bar)
			{
				const int start = bar*BAR;
				const bool bFill = bar+1==parts[part+1].first;
				for (int i=0; i<8; ++i)
				{
					const int tick = start+i*RESOLUTION/2;
					if (bFill && i>=4)
					{
						const int lanes[] = {1, 2, 3, 4};
						add(tick, lanes[i-4]);
						add(tick+RESOLUTION/4, lanes[i-4]);
						continue;
					}
					if (i==0 || i==4 || (i==5 && bar%2)) {add(tick, 0);}
					if (i==2 || i==6) {add(tick, 1);}
					const bool bCrash = i==0 && bar==parts[part].first;
					add(tick, bCrash ? 4 : bChorus ? 3 : 2, true);
				}
			}
		}
		return QString("[Song]\n{\n  Resolution = %1\n}\n[SyncTrack]\n{\n  0 = TS 4\n  0 = B 128000\n}\n[Events]\n{\n%2}\n[ExpertDrums]\n{\n%3}\n").arg(RESOLUTION).arg(events, notes);
	}

	/// Cover of the invented song: seven broken drum sticks
	QImage createCover()
	{
		QImage image(256, 256, QImage::Format_RGB32);
		QPainter painter(&image);
		painter.setRenderHint(QPainter::Antialiasing);
		QLinearGradient gradient(0, 0, 0, 256);
		gradient.setColorAt(0, QColor(38, 30, 84));
		gradient.setColorAt(1, QColor(214, 92, 66));
		painter.fillRect(image.rect(), gradient);
		painter.setPen(Qt::NoPen);
		painter.setBrush(QColor(255, 214, 120));
		painter.drawEllipse(QPointF(128, 140), 66, 66);
		painter.setPen(QPen(QColor(60, 34, 22), 11, Qt::SolidLine, Qt::RoundCap));
		for (int i=0; i<7; ++i)
		{
			const double x = 32+i*32;
			painter.drawLine(QPointF(x, 232), QPointF(x+(i%2 ? 7 : -5), 150+i%3*14));
			painter.drawLine(QPointF(x+(i%2 ? 12 : -12), 128+i%3*14), QPointF(x+(i%2 ? 30 : -26), 74+i%2*18));
		}
		return image;
	}

	/// Simple covers for the other invented songs, all different
	QImage createCover(int index)
	{
		const std::vector<std::vector<QColor>> COLORS = {{QColor(24, 34, 48), QColor(196, 84, 52)}, {QColor(238, 226, 200), QColor(40, 88, 120)}, {QColor(18, 22, 40), QColor(120, 200, 230)}, {QColor(250, 196, 90), QColor(222, 88, 90)},
			{QColor(70, 32, 92), QColor(240, 120, 180)}, {QColor(92, 60, 40), QColor(226, 160, 90)}, {QColor(20, 70, 66), QColor(230, 220, 150)}, {QColor(170, 30, 40), QColor(248, 240, 230)}, {QColor(90, 90, 96), QColor(236, 236, 230)},
			{QColor(30, 46, 110), QColor(250, 210, 80)}, {QColor(30, 30, 34), QColor(110, 190, 120)}, {QColor(60, 16, 20), QColor(250, 130, 40)}};
		const QColor back = COLORS[size_t(index)%COLORS.size()][0];
		const QColor front = COLORS[size_t(index)%COLORS.size()][1];
		QImage image(256, 256, QImage::Format_RGB32);
		image.fill(back);
		QPainter painter(&image);
		painter.setRenderHint(QPainter::Antialiasing);
		painter.setPen(Qt::NoPen);
		painter.setBrush(front);
		switch (index%6)
		{
			case 0: // Mountains
				painter.drawPolygon(QPolygonF({QPointF(0, 256), QPointF(90, 90), QPointF(180, 256)}));
				painter.setOpacity(0.6);
				painter.drawPolygon(QPolygonF({QPointF(90, 256), QPointF(190, 130), QPointF(300, 256)}));
				break;
			case 1: // Waves
				painter.setBrush(Qt::NoBrush);
				painter.setPen(QPen(front, 14));
				for (int i=0; i<4; ++i)
				{
					QPainterPath path(QPointF(-10, 60+i*46));
					path.cubicTo(80, i*46, 170, 120+i*46, 270, 50+i*46);
					painter.drawPath(path);
				}
				break;
			case 2: // Bars
				for (int i=0; i<7; ++i)
				{
					const int height = 60+(i*67)%130;
					painter.drawRect(24+i*31, 128-height/2, 18, height);
				}
				break;
			case 3: // Sun
				painter.drawEllipse(QPointF(128, 150), 74, 74);
				painter.setBrush(back);
				for (int i=0; i<4; ++i)
				{
					painter.drawRect(40, 150+i*20, 176, 5+i*2);
				}
				break;
			case 4: // Circles
				painter.setBrush(Qt::NoBrush);
				painter.setPen(QPen(front, 13));
				for (int radius : {24, 58, 92})
				{
					painter.drawEllipse(QPointF(128, 128), radius, radius);
				}
				break;
			default: // Tiles
				for (int i=0; i<16; ++i)
				{
					painter.setOpacity(0.35+(i*5%8)*0.09);
					painter.drawRect(26+i%4*54, 26+i/4*54, 42, 42);
				}
				break;
		}
		return image;
	}

	/// Late in the choruses, with some missed notes in the fills
	void createSongImage(Bench& bench, Writer& writer)
	{
		const QTemporaryDir dir;
		QFile file(dir.filePath("notes.chart"));
		file.open(QIODevice::WriteOnly);
		file.write(createSongText().toUtf8());
		file.close();
		for (const char* pName : {"song.wav", "drums.wav"})
		{
			// The music of the song: a silence is enough here
			QFile sound(dir.filePath(pName));
			sound.open(QIODevice::WriteOnly);
			QDataStream stream(&sound);
			stream.setByteOrder(QDataStream::LittleEndian);
			const quint32 SIZE = 2*48000;
			sound.write("RIFF");
			stream << quint32(36+SIZE);
			sound.write("WAVEfmt ");
			stream << quint32(16) << quint16(1) << quint16(1) << quint32(48000) << quint32(96000) << quint16(2) << quint16(16);
			sound.write("data");
			stream << SIZE;
			sound.write(QByteArray(int(SIZE), 0));
		}
		SongChart chart;
		writer.check(SongChart::read(dir.path(), chart), "song of the report");
		const SongChart::Track& track = chart.getTrack(SongChart::PRO, SongChart::EXPERT);

		// @param seed Always the same hits. @param firstHardBar Two bars with many missed notes. @param late In ms. @param missed In percent, in the other bars
		const auto createReport = [&](unsigned seed, int firstHardBar, int secondHardBar, int late, int extraHits, unsigned missed, const QDateTime& date)
		{
			YargReplay::Player player;
			player.instrument = 21;
			player.difficulty = SongChart::EXPERT;
			player.window.max = player.window.min = 0.14;
			std::mt19937 random(seed);
			const auto vary = [&random](int deviation) {return (int(random()%(2*deviation+1))+int(random()%(2*deviation+1)))/2-deviation;};
			const double bar = 4*60./128;
			for (const SongChart::Chord& chord : track.chords)
			{
				const int index = int(chord.time/bar+0.001);
				const bool bFill = index%16==7 && chord.time/bar-index>0.49;
				const double drift = late+11*std::sin(index/104.*9);
				for (const SongChart::Note& note : chord.notes)
				{
					const bool bHard = index==firstHardBar || index==secondHardBar || (bFill && note.pad>=SongChart::BLUE);
					if (random()%100<(bHard ? 38u : missed))
					{
						continue;
					}
					const int padLate = note.pad==SongChart::KICK ? 9 : note.pad==SongChart::GREEN ? 14 : 0;
					player.hits.push_back({chord.time+(drift+padLate+vary(22))/1000, note.pad, 0.8});
					if (random()%unsigned(extraHits)==0)
					{
						player.hits.push_back({chord.time+0.09, SongChart::YELLOW, 0.3});
					}
				}
			}
			std::sort(player.hits.begin(), player.hits.end(), [](const YargReplay::Hit& a, const YargReplay::Hit& b) {return a.time<b.time;});
			const SongPlay& play = SongPlay::compute(chart, track, player);
			player.rightCount = play.rightCount;
			player.noteCount = play.noteCount;
			player.extraHitCount = int(play.extraHits.size());
			player.longestStreak = play.longestStreak;
			player.score = int(seed); // Only to tell the attempts apart
			YargReplay replay;
			replay.players.push_back(player);

			SongResult result;
			result.song = "Seven Broken Sticks - The Garage Cats";
			result.instrument = player.instrument;
			result.difficulty = player.difficulty;
			result.score = int(seed);
			result.rightCount = player.rightCount;
			result.noteCount = player.noteCount;
			result.extraHitCount = player.extraHitCount;
			result.stars = 5;
			result.percent = 100.*player.rightCount/player.noteCount;
			result.date = date;
			return SongReport::create(result, chart, replay);
		};

		// The attempt of the day before has other weak bars, and more extra hits
		const QDateTime date(QDate(2026, 12, 29), QTime(21, 14));
		const SongReport before = createReport(11, 23, 55, 16, 90, 3, date.addDays(-1));
		SongReport report = createReport(6, 55, 71, 7, 260, 1, date);
		writer.check(report.bDetailed && before.bDetailed, "report of the song");
		for (const double percent : {91.8, 94.2, 93.6, before.result.percent, report.result.percent})
		{
			SongResult attempt = report.result;
			attempt.date = date.addDays(int(report.result.attempts.size())-4);
			attempt.score = int(report.result.attempts.size());
			report.result.attempts.push_back({attempt.date, percent, percent==before.result.percent ? before.result.getKey() : percent==report.result.percent ? report.result.getKey() : attempt.getKey()});
		}
		report.result.previousBest = before.result.percent;
		report.songPath = dir.path();
		report.info.year = "1987";
		report.info.album = "Rehearsal Room";
		report.info.charter = "The Drummer";
		report.info.cover = createCover();

		SongWidget* pWidget = bench.pWindow->findChild<SongWidget*>();
		QDockWidget* pDock = bench.pWindow->findChild<QDockWidget*>("dockWidgetSong");
		YargListener::defaultDirectory = dir.filePath("yarg"); // Not the songs of this computer
		pDock->raise();
		wait(200);
		pWidget->onSong();
		for (int i=0; i<4; ++i)
		{
			pWidget->onHitIgnored(MidiMessage(0, 0x99, 36, 10));
		}
		pWidget->setReport(report, -1);
		wait(200);
		SongTab* pTab = bench.pWindow->findChild<SongTab*>();
		const auto grab = [pTab]() {return pTab->grab().toImage();};
		writer.save("screen-song.png", grab());
		writer.saveDark("readme-song.png", grab);

		// Compared with the attempt of the day before: from the attempts to the bars which have changed
		const QString beforeKey = before.result.getKey();
		pWidget->compare(beforeKey);
		pWidget->setComparison(before, beforeKey);
		wait(200);
		const QWidget* pAttempts = pWidget->findChild<SongAttemptsView*>();
		const QWidget* pParts = pWidget->findChild<QWidget*>("treeSongParts");
		writer.check(pWidget->getComparison().isValid() && !pWidget->getComparison().better.empty() && !pWidget->getComparison().worse.empty(), "comparison of two attempts");
		const int top = pAttempts->geometry().top()-pAttempts->fontMetrics().height()-12;
		writer.save("screen-song-compare.png", pWidget->grab(QRect(0, top, pWidget->width(), pParts->geometry().bottom()+6-top)).toImage());
		pWidget->compare(QString());
		wait(100);

		// The bars which have errors in most of the attempts
		{
			const SongReport older = createReport(21, 55, 71, 9, 140, 2, date.addDays(-2));
			const SongReport oldest = createReport(31, 55, 23, 12, 120, 2, date.addDays(-3));
			pWidget->setReport(report, -1);
			pWidget->setHardSpots({before, older, oldest}, report.result.getKey());
			wait(200);
			const QWidget* pHardSpots = pWidget->findChild<QWidget*>("songHardSpots");
			writer.check(pHardSpots && !pWidget->getHardSpots().spots.empty() && !pWidget->getHardSpots().barCounts.empty(), "hard spots of the song");
			if (pHardSpots)
			{
				const int top = pHardSpots->mapTo(pWidget, QPoint()).y()-6;
				writer.save("screen-song-hard-spots.png", pWidget->grab(QRect(0, top, pWidget->width(), pHardSpots->height()+12)).toImage());
			}
			pWidget->setReport(report, -1); // No older replay here: the hard spots go away
			wait(300);
		}

		// The hands and the feet of the hardest bars
		QPushButton* pButton = pWidget->findChild<QPushButton*>("buttonSongPractice");
		writer.check(pButton!=nullptr, "button Practice");
		if (!pButton)
		{
			return;
		}
		Exercises& rExercises = *bench.pWindow->findChild<Exercises*>();
		pButton->click();
		const ExerciseList::Node* pNode = rExercises.getCurrentNode();
		writer.check(pNode && pNode->pParent->children.size()==3, "exercises of the song");
		writer.check(rExercises.select(pNode->pParent->children[1]->id).isEmpty(), "hands and feet");
		for (int i=0; i<200 && rExercises.getPlayer().getScore().isEmpty(); ++i)
		{
			wait(50); // LilyPond draws it
		}
		writer.check(!rExercises.getPlayer().getScore().isEmpty(), "LilyPond");
		wait(300);
		writer.save("screen-song-practice.png", bench.pWindow->grab().toImage());

		// The music of the song can be heard with them
		{
			QToolButton* pMusic = bench.pWindow->findChild<QToolButton*>("buttonMusic");
			QWidget* pPanel = bench.pWindow->findChild<ExercisesWidget*>();
			writer.check(!rExercises.getPlayer().getScore().getSong().isEmpty(), "bars of the song in the exercise");
			writer.check(pMusic->isVisibleTo(pPanel) && pMusic->isEnabled() && pMusic->isChecked(), "music of the song");
			writer.check(!bench.pWindow->findChild<QWidget*>("sliderSongDrumsVolume")->isHidden(), "drums of the song");
			const QWidget* pFrame = bench.pWindow->findChild<QWidget*>("framePlay");
			const int top = std::max(0, pFrame->mapTo(pPanel, QPoint()).y()-4);
			const QImage& panel = pPanel->grab(QRect(0, top, pPanel->width(), pPanel->height()-top)).toImage();
			const QImage& menu = grabMenu(nullptr, [&]() {pMusic->showMenu();}, QString(), QString());
			writer.check(!menu.isNull(), "menu of the music");
			const QPoint position = pMusic->mapTo(pPanel, QPoint(0, pMusic->height()))-QPoint(0, top);
			QImage image(panel.width(), std::max(panel.height(), position.y()+menu.height()+8), QImage::Format_RGB32);
			image.fill(pPanel->palette().color(QPalette::Window));
			{
				QPainter painter(&image);
				painter.drawImage(0, 0, panel);
				painter.drawImage(std::max(0, std::min(position.x(), panel.width()-menu.width()-8)), position.y(), menu);
			}
			writer.save("screen-exercise-music.png", image);
		}

		// The whole song
		rExercises.getPlayer().setScore(Score());
		pWidget->findChild<QPushButton*>("buttonSongScore")->click();
		for (int i=0; i<600 && rExercises.getPlayer().getScore().isEmpty(); ++i)
		{
			wait(50);
		}
		writer.check(!rExercises.getPlayer().getScore().isEmpty(), "score of the song");
		writer.check(!rExercises.getPlayer().getScore().getSong().isEmpty(), "bars of the song in its score, with its repeats");
		wait(300);
		writer.save("screen-song-score.png", bench.pWindow->grab().toImage());

		// They are in the scores of the user, not in the pack
		ExercisesWidget* pExercises = bench.pWindow->findChild<ExercisesWidget*>();
		bench.pWindow->findChild<QDockWidget*>("dockWidgetExercises")->raise();
		wait(200);
		writer.check(pExercises->isScores() && !rExercises.isListModified(), "tab of the scores");
		writer.save("screen-my-scores.png", pExercises->grab().toImage());

		// The buttons of the full screen, with the volumes of the song
		bench.pWindow->findChild<QAction*>("actionFullScreenScore")->trigger();
		QWidget* pFullScreen = bench.pWindow->findChild<QWidget*>("scoreWindow");
		pFullScreen->showNormal();
		pFullScreen->resize(1280, 720);
		pFullScreen->findChild<ScoreView*>()->setReportVisible(false, false);
		wait(300);
		QWidget* pBar = pFullScreen->findChild<QWidget*>("barFullScreen");
		pBar->show();
		wait(100);
		writer.check(pBar->width()==pFullScreen->width() && pBar->minimumSizeHint().width()<=pBar->width(), "buttons of the full screen");
		writer.save("screen-full-screen-bar.png", pBar->grab().toImage());
		pFullScreen->findChild<QPushButton*>("buttonLeaveFullScreen")->click();

		// The menu to play some bars in a loop
		{
			rExercises.getView()->setSelection(24, 31);
			wait(100);
			writer.save("screen-exercise-loop.png", grabMenu(nullptr, [&]() {bench.pWindow->findChild<QMenu*>("menuPlay")->exec(bench.pWindow->mapToGlobal(QPoint(20, 20)));}, QString(), QString()));
			rExercises.getView()->setSelection(-1, -1);
		}

		// A rehearsal of this song: how it is presented, then the words of the singer
		{
			const QString songId = rExercises.getPlayer().getScore().getSong().id;
			const QString path = dir.filePath("words");
			QDir().mkpath(path);
			QString words;
			int tick = 192*4*8;
			for (const char* pLine : {"Pa- per lan- terns on the wa- ter", "Car- ry me un- til the mor- ning", "Count the win- dows one by one"})
			{
				words += QString("  %1 = E \"phrase_start\"\n").arg(tick);
				for (const QString& word : QString(pLine).split(' '))
				{
					words += QString("  %1 = E \"lyric %2\"\n").arg(tick).arg(word);
					tick += 144;
				}
				words += QString("  %1 = E \"phrase_end\"\n").arg(tick);
				tick += 96;
			}
			QFile wordsFile(path+"/notes.chart");
			wordsFile.open(QIODevice::WriteOnly);
			wordsFile.write(createSongText().replace("[Events]\n{\n", "[Events]\n{\n"+words).toUtf8());
			wordsFile.close();
			for (const char* pName : {"song.wav", "drums.wav", "vocals.wav", "guitar.wav"})
			{
				QFile::copy(dir.filePath("song.wav"), path+"/"+pName);
			}

			SongHistory songs;
			writer.check(songs.open(dir.filePath("rehearsal.db")).isEmpty(), "setlists of the rehearsal");
			SongHistory::Setlist setlist;
			setlist.id = "friday";
			setlist.name = "Friday";
			setlist.band = QStringList{"drums", "vocals", "guitar"};
			setlist.items.push_back({songId, "", "Seven Broken Sticks", "The Garage Cats", 195, -1, -3, 100, "Chorus twice at the end"});
			setlist.items.push_back({"2", "", "Paper Moon", "The Lanterns", 210, -1, -5, 90, QString()});
			songs.setSetlist(setlist);
			QSettings mixerSettings(dir.filePath("mixer.ini"), QSettings::IniFormat);
			SoundMixer mixer(&mixerSettings);
			Rehearsal::Environment environment;
			environment.pExercises = &rExercises;
			environment.pHistory = &songs;
			environment.pMixer = &mixer;
			environment.findSongPath = [path](const QString&) {return path;};
			const SongPassage::Exercise whole = SongScore::createExercises(report).front();
			environment.createScore = [whole](const QString&, SongPassage::Exercise& rExercise, QString&)
			{
				rExercise = whole;
				return QString();
			};
			rExercises.setSongKey(songId, MusicKey::find("Em"));
			MusicKey::setSolfege(false);
			QWidget* pScores = bench.pWindow->findChild<QWidget*>("scoreWindow");
			bench.pWindow->findChild<QAction*>("actionFullScreenScore")->trigger();
			pScores->showNormal();
			pScores->resize(1280, 720);
			Rehearsal rehearsal(environment);
			rehearsal.getView()->getCover = [](const QString&, int size) {return QPixmap::fromImage(createCover(0).scaled(size, size, Qt::KeepAspectRatio, Qt::SmoothTransformation));};
			writer.check(rehearsal.start("friday", 0, false).isEmpty(), "rehearsal");
			for (int i=0; i<600 && rehearsal.getState()!=Rehearsal::READY; ++i)
			{
				wait(50);
			}
			writer.check(rehearsal.getState()==Rehearsal::READY && rehearsal.getNotRemoved().isEmpty(), "song of the rehearsal");
			wait(200);
			writer.save("screen-rehearsal.png", pScores->grab().toImage());

			LyricsWindow* pLyrics = rehearsal.getLyricsWindow();
			pLyrics->show();
			pLyrics->resize(900, 420);
			rehearsal.play(1); // Verse 1
			wait(4200);
			writer.check(rehearsal.getState()==Rehearsal::PLAYING, "words of the song");
			writer.save("screen-lyrics.png", pLyrics->grab().toImage());
			writer.saveDark("readme-rehearsal-screens.png", [pScores, pLyrics]()
			{
				pLyrics->resize(1280, 712);
				wait(100);
				return createTwoScreens(pScores->grab().toImage(), "Your screen", pLyrics->grab().toImage(), "Second screen: the lyrics for the singer");
			});
			pLyrics->hide();
			rehearsal.stop();
			bench.pWindow->findChild<QAction*>("actionFullScreenScore")->trigger();
		}

		// The real drawings of LilyPond can be written as PDF documents: all "My Scores", with its folders
		QTemporaryDir exported;
		const QString pdfDir = qEnvironmentVariable("EPRODRUMS_KEEP_PDF", exported.path()); // To look at them
		const std::vector<Exercises::ExportedScore> files = rExercises.getExportedScores({ExerciseList::SCORES}, pdfDir, Exercises::PDF_FORMAT);
		int pdfCount = -1;
		const QString& pdfError = rExercises.exportScores(files, Exercises::PDF_FORMAT, [&pdfCount](const QString&, int count) {pdfCount = count;});
		for (int i=0; i<600 && pdfCount<0; ++i)
		{
			wait(50); // LilyPond draws the other ones
		}
		writer.check(pdfError.isEmpty() && files.size()==6 && pdfCount==6, "PDF of the scores");
		for (const Exercises::ExportedScore& file : files)
		{
			writer.check(QFileInfo(file.path).size()>10000, "PDF document");
		}

		// LilyPond reads their texts alone, without eProDrums: title, legend and notation are in each file
		const QString lyDir = pdfDir+"/ly";
		const std::vector<Exercises::ExportedScore> texts = rExercises.getExportedScores({ExerciseList::SCORES}, lyDir, Exercises::LILYPOND_FORMAT);
		int lyCount = -1;
		rExercises.exportScores(texts, Exercises::LILYPOND_FORMAT, [&lyCount](const QString&, int count) {lyCount = count;});
		writer.check(texts.size()==6 && lyCount==6, "LilyPond texts of the scores");
		for (const Exercises::ExportedScore& file : texts)
		{
			const QFileInfo info(file.path);
			QProcess lilypond;
			lilypond.setWorkingDirectory(info.path());
			lilypond.setProcessChannelMode(QProcess::MergedChannels);
			QProcessEnvironment environment = QProcessEnvironment::systemEnvironment();
			environment.insert("LANG", "C"); // Messages in English
			lilypond.setProcessEnvironment(environment);
			lilypond.start(Lilypond().getProgram(), {"--pdf", info.fileName()});
			const bool bFinished = lilypond.waitForFinished(60000);
			const QString output = QString::fromLocal8Bit(lilypond.readAll());
			writer.check(bFinished && lilypond.exitCode()==0 && output.contains("Success") && !output.contains("error", Qt::CaseInsensitive), "LilyPond text read alone");
			writer.check(QFileInfo(info.path()+'/'+info.completeBaseName()+".pdf").size()>10000 && !QFileInfo::exists(info.path()+"/eprodrums.notes"), "document of a LilyPond text");
			if (!qEnvironmentVariableIsEmpty("EPRODRUMS_KEEP_PDF"))
			{
				QFile log(file.path+".log");
				if (log.open(QIODevice::WriteOnly))
				{
					log.write(output.toUtf8());
				}
			}
		}
		bench.pWindow->findChild<QDockWidget*>("dockWidgetSong")->raise();
		wait(100);
	}

	/// Several months of invented songs, with three patterns which are often missed
	/**
	 * The window which prepares an exercise for YARG, then the exercises which are written. The sounds of YARG and the folders are invented: nothing of this computer is read.
	 */
	void createYargExercises(Writer& rWriter, Songs& rSongs, QWidget* pWindow)
	{
		const QTemporaryDir yargDir;
		const QString native = QDir::toNativeSeparators(yargDir.path());
		const auto hidePath = [&native](QWidget* pWidget)
		{
			// The folder of this program is not the one of a user
			const QString shown = "C:\\Drums";
			if (QLabel* pLabel = qobject_cast<QLabel*>(pWidget))
			{
				pLabel->setText(pLabel->text().replace(native.toHtmlEscaped(), shown).replace(native, shown));
			}
			else if (QLineEdit* pEdit = qobject_cast<QLineEdit*>(pWidget))
			{
				pEdit->setText(pEdit->text().replace(native, shown));
			}
		};

		// The sounds of YARG, where its launcher installs them
		const QString sounds = yargDir.filePath("YARG Installs/stable/installation/YARG_Data/StreamingAssets/drumSfx");
		QDir().mkpath(sounds);
		std::vector<float> samples(size_t(OpusFile::RATE*OpusFile::CHANNELS/10));
		for (size_t i=0; i<samples.size(); ++i)
		{
			samples[i] = float(0.3*std::sin(i*0.05)*(1-double(i)/samples.size()));
		}
		const QByteArray sound = OpusFile::write(samples, 64000, "Drum");
		for (int i=0; i<72; ++i)
		{
			QFile file(QDir(sounds).filePath(QString("vel%1pad%2smp%3.opus").arg(i/24).arg(i/3%8).arg(i%3)));
			rWriter.check(file.open(QIODevice::WriteOnly) && file.write(sound)==sound.size(), "sounds of YARG");
		}
		const QString yargDirectory = DrumSamples::yargDirectory;
		const QString launcherSettings = DrumSamples::launcherSettings;
		const QString exerciseDirectory = rSongs.getExerciseDirectory();
		DrumSamples::yargDirectory = yargDir.filePath("YARG Installs");
		DrumSamples::launcherSettings = yargDir.filePath("settings.json");
		rSongs.setExerciseSounds(QString());
		rSongs.setExerciseDirectory(yargDir.filePath("YARG Songs"));

		// Songs with notes, to have their real bars in the exercise
		const SongHistory::Data data = rSongs.getHistory().getData();
		SongHistory::Data withNotes = data;
		for (auto& rSong : withNotes.songs)
		{
			rSong.second.path = QString(DOC_IMAGES_DIR)+"/../tests/songs/four lanes";
		}
		rSongs.getHistory().setData(withNotes);
		{
			YargExerciseDlg dialog(&rSongs, pWindow);
			dialog.prepare();
			dialog.show();
			const auto waitForDialog = [&dialog]()
			{
				for (int i=0; i<400 && dialog.isBusy(); ++i)
				{
					wait(50);
				}
			};
			waitForDialog();
			rWriter.check(!dialog.isBusy() && dialog.getRecipe().parts.size()>=3, "exercise for YARG");
			dialog.findChild<QSpinBox*>("spinYargRepeat")->setValue(2);
			dialog.findChild<QCheckBox*>("checkYargRandom")->setChecked(true);
			wait(200);
			hidePath(dialog.findChild<QLabel*>("labelYargSounds"));
			hidePath(dialog.findChild<QLineEdit*>("editYargDirectory"));
			rWriter.save("screen-yarg-exercise.png", dialog.grab().toImage());
			rWriter.saveDark("readme-yarg-exercise.png", [&dialog]() {return dialog.grab().toImage();});

			// The end of the window: how it is played, and what YARG gets
			QScrollBar* pScrollBar = dialog.findChild<QScrollArea*>("scrollYargExercise")->verticalScrollBar();
			pScrollBar->setValue(pScrollBar->maximum());
			dialog.findChild<QCheckBox*>("checkYargFaster")->setChecked(true);
			wait(200);
			hidePath(dialog.findChild<QLabel*>("labelYargSounds"));
			hidePath(dialog.findChild<QLineEdit*>("editYargDirectory"));
			rWriter.save("screen-yarg-exercise-options.png", dialog.grab().toImage());
			dialog.findChild<QCheckBox*>("checkYargFaster")->setChecked(false);

			// Three exercises, two of them played in YARG
			const YargExercise::Recipe recipe = dialog.getRecipe();
			struct Written
			{
				const char*	szTitle;
				int			tempo;
				size_t		partCount;
				int			playCount;
				double		lastPercent;
				double		bestPercent;
			};
			const Written WRITTEN[] = {{"Drum Exercise 1", 100, 6, 6, 87, 91}, {"Fills with the Toms", 110, 3, 1, 96, 96}, {"Drum Exercise 2", 120, 4, 0, 0, 0}};
			SongHistory::Data played = withNotes;
			for (const Written& written : WRITTEN)
			{
				YargExercise::Recipe other = recipe;
				other.title = written.szTitle;
				other.tempo = written.tempo;
				other.parts.resize(std::min(other.parts.size(), written.partCount));
				if (written.partCount==3)
				{
					other.parts.clear();
					std::copy_if(recipe.parts.begin(), recipe.parts.end(), std::back_inserter(other.parts), [](const YargExercise::Part& part) {return part.kind==YargExercise::Part::FILL;});
				}
				bool bDone = false;
				QString writeError;
				YargExercise::Result result;
				rSongs.writeExercise(other, QString(), &dialog, [&](const QString& error, const QString&, const YargExercise::Result& writeResult)
				{
					writeError = error;
					result = writeResult;
					bDone = true;
				});
				for (int i=0; i<400 && !bDone; ++i)
				{
					wait(50);
				}
				rWriter.check(bDone && writeError.isEmpty(), "exercise written");
				YargExercise::Info info;
				rWriter.check(YargExercise::read(result.directory, info), "exercise read");
				SongHistory::Song song;
				song.id = written.szTitle;
				song.title = written.szTitle;
				song.artist = SongHistory::CHARTER;
				played.songs[song.id] = song;
				for (int i=0; i<written.playCount; ++i)
				{
					const bool bLast = i==written.playCount-1;
					SongHistory::Play play;
					play.songId = song.id;
					play.result.title = song.title;
					play.result.song = song.title;
					play.result.checksum = info.checksum;
					play.result.date = QDateTime(QDate::currentDate().addDays(i-written.playCount), QTime(20, 30));
					play.result.noteCount = info.noteCount;
					play.result.percent = bLast ? written.lastPercent : i==1 ? written.bestPercent : written.lastPercent-6+i;
					play.result.rightCount = qRound(info.noteCount*play.result.percent/100);
					play.result.instrument = 21;
					play.result.difficulty = SongChart::EXPERT;
					play.bRead = true;
					played.plays.push_back(play);
				}
			}
			std::stable_sort(played.plays.begin(), played.plays.end(), [](const SongHistory::Play& a, const SongHistory::Play& b) {return a.result.date<b.result.date;});
			rSongs.getHistory().setData(played);
			YargExercisesPage* pManager = dialog.findChild<YargExercisesPage*>();
			pManager->refresh();
			dialog.showManager();
			wait(1000); // The replays are searched, there is none
			const std::vector<Songs::WrittenExercise>& exercises = rSongs.getWrittenExercises();
			for (size_t i=0; i<exercises.size(); ++i)
			{
				const std::vector<YargExercise::Part>& parts = exercises[i].info.recipe.parts;
				if (exercises[i].playCount>0)
				{
					// As if the replay of the last play was read
					const int MISSED[] = {2, 9, 0, 14, 1, 11};
					std::vector<YargExercise::PartResult> results;
					for (size_t part=0; part<parts.size(); ++part)
					{
						const int noteCount = std::max(1, parts[part].getNoteCount()*parts[part].repeatCount*2);
						results.push_back({noteCount, exercises[i].playCount>1 ? std::min(noteCount, MISSED[part%6]*noteCount/60) : noteCount/40});
					}
					pManager->setResults(i, results);
				}
			}
			wait(300);
			hidePath(pManager->findChild<QLabel*>("labelYargExercises"));
			rWriter.save("screen-yarg-exercises.png", dialog.grab().toImage());
			dialog.close();
		}
		rSongs.getHistory().setData(data);
		rSongs.setExerciseSounds(Songs::SIMPLE_SOUNDS);
		rSongs.setExerciseDirectory(exerciseDirectory);
		DrumSamples::yargDirectory = yargDirectory;
		DrumSamples::launcherSettings = launcherSettings;
	}

	SongHistory::Data createHistory()
	{
		FakeHistory history(4);
		history.today = QDate::currentDate();
		struct Song
		{
			const char*	szTitle;
			const char*	szArtist;
			const char*	szStyle;
			int			drums;
			double		tempo;
			double		percent;
			int			playCount;
			int			days;		///< Since the last play
			int			weak;		///< Pattern which is missed
		};
		const std::vector<Song> songs = {
			{"Iron Harbor", "The Tidewalkers", "Metal", 5, 168, 81.4, 6, 1, 0}, {"Paper Engines", "Low Orbit", "Punk Rock", 4, 132, 86.9, 4, 3, 1}, {"Northern Static", "Hollow Pines", "Metal", 5, 176, 88.2, 3, 2, 0},
			{"Second Summer", "Marble Youth", "Pop-Rock", 3, 118, 94.6, 2, 12, -1}, {"Glass Parade", "Low Orbit", "Punk Rock", 4, 126, 97.3, 7, 5, 2}, {"Dust and Copper", "The Tidewalkers", "Rock", 4, 104, 98.8, 5, 20, -1},
			{"Slow Lantern", "Hollow Pines", "Alternative", 2, 84, 99.7, 3, 80, -1}, {"Seven Broken Sticks", "The Garage Cats", "Rock", 4, 128, 96.4, 5, 0, 1}, {"Red Kite", "Marble Youth", "Alternative", 3, 112, 97.9, 4, 34, -1},
			{"Concrete Choir", "The Garage Cats", "Rock", 3, 122, 93.1, 3, 9, 1}, {"Falling Upstairs", "Low Orbit", "Metal", 5, 160, 90.5, 4, 6, 0}, {"Quiet Machines", "Night Ferry", "Alternative", 2, 96, 98.2, 2, 95, -1},
			{"Ember Road", "Night Ferry", "Rock", 4, 138, 92.7, 4, 15, 0}};
		const char* const PATTERNS[] = {"0.0 0.5 24.5 36.0", "0.1 12.1 24.2 36.2", "0.5 24.0 24.5 36.0"};
		const std::vector<double> RATES[] = {{0.1, 0.03, 0.04, 0.72}, {0.08, 0.12, 0.38, 0.45}, {0.03, 0.22, 0.04, 0.5}};
		for (const Song& song : songs)
		{
			history.addSong(song.szTitle, song.szStyle, song.drums, song.tempo, 180+song.tempo/2);
			history.data.songs[song.szTitle].artist = song.szArtist;
		}
		const int DAYS = 75;
		for (int day=DAYS; day>=0; --day)
		{
			for (const Song& song : songs)
			{
				const int step = std::max(1, (DAYS-song.days)/song.playCount);
				const int age = day-song.days;
				if (age<0 || age%step || age/step>=song.playCount)
				{
					if (!(song.days>DAYS && day==DAYS))
					{
						continue;
					}
				}
				const bool bOld = song.days>DAYS;
				SongHistory::Play& rPlay = history.addPlay(song.szTitle, bOld ? song.days : day, song.percent-(bOld ? 0 : age*0.04), 1100);
				rPlay.kit = "My kit";
				history.addRow(rPlay, "0.0 0.5 24.5", SongBeats::MEDIUM, 90, {0.03, 0.02, 0.02});
				history.addRow(rPlay, "0.1 0.5 24.5", SongBeats::MEDIUM, 90, {0.03, 0.02, 0.02});
				history.addRow(rPlay, "0.5 12.5 24.5 36.5", SongBeats::FAST, 30, {0.07, 0.09, 0.07, 0.09});
				history.addRow(rPlay, "0.1 6.1 12.1 18.1", SongBeats::VERY_FAST, 10, {0.1, 0.12, 0.1, 0.12});
				if (song.weak>=0)
				{
					std::vector<double> rates = RATES[song.weak];
					for (double& rRate : rates)
					{
						rRate *= song.weak==0 ? 0.75+age*0.012 : 1;
					}
					history.addRow(rPlay, PATTERNS[song.weak], song.weak==1 ? SongBeats::FAST : SongBeats::MEDIUM, 9, rates);
					rPlay.beats.rows.back().tempo = song.tempo;
					if (song.weak==1)
					{
						rPlay.beats.rows.back().wrongPadCount = rPlay.beats.rows.back().missedCount/2;
						rPlay.beats.confusions.push_back({SongChart::YELLOW, SongChart::BLUE, 2});
					}
				}
			}
		}
		std::stable_sort(history.data.plays.begin(), history.data.plays.end(), [](const SongHistory::Play& a, const SongHistory::Play& b) {return a.result.date<b.result.date;});

		// Songs which were never played: how many times they have each pattern
		struct NewSong
		{
			const char*			szTitle;
			const char*			szArtist;
			const char*			szStyle;
			int					drums;
			double				tempo;
			std::vector<int>	counts;	///< Usual beats, fast ones, then the three patterns
		};
		const std::vector<NewSong> newSongs = {
			{"Salt and Gravel", "Nine Lanterns", "Metal", 4, 150, {120, 60, 42, 0, 0}}, {"Winter Radio", "The Paper Boats", "Rock", 4, 144, {160, 40, 27, 0, 0}}, {"Copper Moon", "Hollow Pines", "Alternative", 2, 96, {200, 0, 0, 0, 0}},
			{"Moonlight Garage", "The Garage Cats", "Rock", 3, 124, {180, 20, 0, 12, 0}}, {"Every Second Door", "Nine Lanterns", "Metal", 5, 172, {80, 140, 30, 24, 0}}, {"Harbor Lights Out", "Violet Engine", "Punk Rock", 4, 156, {140, 50, 0, 36, 0}},
			{"Borrowed Coats", "The Paper Boats", "Alternative", 3, 110, {170, 20, 18, 0, 0}}, {"Tin Can Orchestra", "Violet Engine", "Punk Rock", 3, 138, {150, 40, 0, 20, 0}}};
		const char* const USUAL[] = {"0.0 0.5 24.5", "0.5 12.5 24.5 36.5"};
		const auto addBeats = [](SongHistory::Song& rSong, const char* szPattern, int speed, int count)
		{
			if (count>0)
			{
				SongBeats::Row row;
				row.pattern = szPattern;
				row.speed = speed;
				row.count = count;
				row.noteCount = count*int(row.pattern.split(' ').size());
				row.tempo = rSong.tempo;
				rSong.beats.rows.push_back(row);
			}
		};
		for (const NewSong& song : newSongs)
		{
			history.addSong(song.szTitle, song.szStyle, song.drums, song.tempo, 170+song.tempo/2);
			SongHistory::Song& rSong = history.data.songs[song.szTitle];
			rSong.artist = song.szArtist;
			rSong.year = "1994";
			addBeats(rSong, USUAL[0], SongBeats::MEDIUM, song.counts[0]);
			addBeats(rSong, USUAL[1], SongBeats::FAST, song.counts[1]);
			for (int i=0; i<3; ++i)
			{
				addBeats(rSong, PATTERNS[i], i==1 ? SongBeats::FAST : SongBeats::MEDIUM, song.counts[size_t(i+2)]);
			}
		}
		for (const Song& song : songs)
		{
			SongHistory::Song& rSong = history.data.songs[song.szTitle];
			addBeats(rSong, USUAL[0], SongBeats::MEDIUM, 250-30*song.drums);
			addBeats(rSong, USUAL[1], SongBeats::FAST, 20*song.drums);
			if (song.weak>=0)
			{
				addBeats(rSong, PATTERNS[song.weak], song.weak==1 ? SongBeats::FAST : SongBeats::MEDIUM, 30);
			}
		}
		// Invented techniques: more of them in the difficult songs
		int index = 0;
		for (auto& rItem : history.data.songs)
		{
			SongHistory::Song& rSong = rItem.second;
			const auto set = [&rSong](int technique, int count) {rSong.techniques.set(technique, std::max(0, count));};
			for (int i=0; i<SongTechniques::COUNT; ++i)
			{
				set(i, 0);
			}
			const int drums = std::max(0, rSong.drums);
			set(SongTechniques::FILLS, 6+drums*5+index*7%9);
			set(SongTechniques::FAST_SNARE, drums*4-index%5);
			set(SongTechniques::FLAMS, index%3 ? index*5%14 : 0);
			set(SongTechniques::SNARE_ROLLS, index%4==1 ? 3+index%6 : 0);
			set(SongTechniques::HI_HAT_OPENINGS, index%5 ? index*3%22 : int(SongTechniques::UNKNOWN));
			set(SongTechniques::DOUBLE_PEDAL, drums>=5 ? 120+index*13 : 0);
			set(SongTechniques::FAST_KICK, drums>=4 ? 20+index*3 : 0);
			set(SongTechniques::TRIPLETS, index%6==2 ? 90+index*5 : 0);
			set(SongTechniques::READING, 40+drums*18+index*11%30);
			++index;
		}
		// Some songs also have a track for the Elite Drums
		for (const char* szTitle : {"Paper Engines", "Falling Upstairs", "Winter Radio"})
		{
			history.data.songs[szTitle].eliteNotes = 1200;
		}
		return history.data;
	}

	/// The careers for YARG, with more invented songs
	void createCareersImages(Bench& bench, Writer& writer)
	{
		YargListener::defaultDirectory = QDir::tempPath()+"/eProDrumsNoSong";
		Songs& rSongs = *bench.pWindow->findChild<Songs*>();
		const QSize oldSize = bench.pWindow->size();
		bench.pWindow->resize(1360, 900);
		bench.pWindow->findChild<QPushButton*>("buttonSongs")->click();
		for (int i=0; i<100 && rSongs.getHistory().isReading(); ++i)
		{
			wait(20);
		}
		const QTemporaryDir dir;
		const QString edition = dir.filePath("release");
		QDir().mkpath(edition);
		SongHistory::Data data = createHistory();
		const QStringList firstWords = {"Northern", "Velvet", "Hidden", "Broken", "Golden", "Silent", "Electric", "Distant", "Crooked", "Burning"};
		const QStringList lastWords = {"Static", "Avenue", "Signal", "Carousel", "Mirror", "Weather", "Satellite", "Kingdom"};
		const QStringList bands = {"The Night Porters", "Amber Falls", "Wolf Parallel", "Saint Harbor", "Glass Lanterns", "Kite Season", "Little Giants", "Polar Station", "Rust and Honey", "The Late Trains"};
		const QStringList groups = {"", " II", " Trio", " Quartet", " Project", " Revival", " Union", " Sisters"};
		const QStringList styles = {"Rock", "Metal", "Alternative", "Punk Rock", "Pop-Rock", "Blues", "Funk"};
		int index = 0;
		for (const QString& first : firstWords)
		{
			for (const QString& last : lastWords)
			{
				SongHistory::Song song;
				song.id = song.title = first+" "+last;
				song.artist = bands[(index*7)%bands.size()]+groups[index/10];
				song.style = styles[(index*3+index/7)%styles.size()];
				song.drums = index%7;
				song.tempo = 78+(index*29)%95+song.drums*8;
				song.length = 150+(index*41)%170;
				song.year = QString::number(1975+(index*11)%48);
				for (int technique=0; technique<SongTechniques::COUNT; ++technique) {song.techniques.set(technique, 0);}
				song.techniques.set(SongTechniques::FILLS, 4+song.drums*5+index*7%11);
				song.techniques.set(SongTechniques::TRIPLETS, index%4==0 ? 60+index : 0);
				song.techniques.set(SongTechniques::FLAMS, index%3==0 ? 10+index%9 : 0);
				song.techniques.set(SongTechniques::BLAST_BEATS, song.drums==6 ? 80 : 0);
				song.techniques.set(SongTechniques::DOUBLE_PEDAL, song.drums>=5 ? 100+index : 0);
				data.songs[song.id] = song;
				++index;
			}
		}
		index = 0;
		for (auto& rSong : data.songs)
		{
			const QDir songDir(dir.filePath("songs/"+QString::number(index)));
			QDir().mkpath(songDir.path());
			writer.check(createCover(index).save(songDir.filePath("album.png")), "cover");
			rSong.second.path = songDir.path();
			rSong.second.checksum = QByteArray::number(index);
			if (rSong.second.beats.rows.empty())
			{
				// The usual beats, and for some songs the patterns that the user misses
				const int drums = rSong.second.drums;
				const std::vector<std::pair<const char*, int>> patterns = {{"0.0 0.5 24.5", 260-15*drums}, {"0.5 12.5 24.5 36.5", 25*drums}, {"0.0 0.5 24.5 36.0", index%3==0 ? 20+index%40 : 0}, {"0.1 12.1 24.2 36.2", index%5==1 ? 10+index%30 : 0}};
				for (const auto& pattern : patterns)
				{
					SongBeats::Row row;
					row.pattern = pattern.first;
					row.speed = row.pattern.startsWith("0.0") ? SongBeats::MEDIUM : SongBeats::FAST;
					row.count = pattern.second;
					row.noteCount = row.count*int(row.pattern.split(' ').size());
					row.tempo = rSong.second.tempo;
					if (row.count>0) {rSong.second.beats.rows.push_back(row);}
				}
			}
			for (SongBeats::Row& rRow : rSong.second.beats.rows) {rRow.bar = 8+index%60;}
			++index;
		}
		for (SongHistory::Play& rPlay : data.plays) {rPlay.result.editionDirectory = edition;}
		rSongs.getHistory().setData(data);

		YargCareers& rCareers = rSongs.getYargCareers();
		SongsWidget* pSongsWidget = bench.pWindow->findChild<SongsWidget*>();
		YargCareersWidget* pCareers = bench.pWindow->findChild<YargCareersWidget*>();
		YargCareer model;
		model.name = "From easy to hard";
		model.bForMe = true;
		const QString first = rCareers.create(model);
		model.name = "Metal road";
		model.criteria.moreStyles = QStringList{"Metal"};
		model.tierCount = 4;
		model.firstDrums = 2;
		model.lastDrums = 6;
		rCareers.create(model);
		model = YargCareer();
		model.name = "Short evening";
		model.tierCount = 3;
		model.songCount = 3;
		model.lastDrums = 3;
		model.criteria.maxLength = 4;
		rCareers.create(model);

		YargCareer career = *rCareers.find(first);
		career.criteria.techniques[SongTechniques::FILLS] = YargCareer::WORK_ON;
		career.criteria.techniques[SongTechniques::TRIPLETS] = YargCareer::WORK_ON;
		career.criteria.techniques[SongTechniques::BLAST_BEATS] = YargCareer::AVOID;
		career.criteria.moreStyles = QStringList{"Metal"};
		career.criteria.refusedStyles = QStringList{"Funk"};
		career.criteria.minTempo = 80;
		career.criteria.maxTempo = 180;
		const auto isSurprise = [&](const YargCareer::Song& song)
		{
			const YargCareerLevels::Level* pLevel = rCareers.getLevels().find(song.songId);
			return pLevel && pLevel->getSurprise()>0;
		};
		for (int i=0; i<200; ++i) // To show it
		{
			rCareers.choose(career);
			const std::vector<YargCareer::Song>& songs = rCareers.find(first)->tiers[1].songs;
			if (std::any_of(songs.begin(), songs.end(), isSurprise)) {break;}
		}
		rCareers.addRefusal({QString(), QString(), "Iron Harbor"});
		pSongsWidget->showYargCareer(first);
		const auto grab = [&bench]() {return bench.pWindow->centralWidget()->grab().toImage();};
		const auto click = [&](const char* szName)
		{
			for (QPushButton* pButton : pCareers->findChildren<QPushButton*>(szName))
			{
				if (pButton->isVisible())
				{
					pButton->click();
					wait(200);
					return;
				}
			}
			writer.check(false, szName);
		};
		wait(400);
		const QList<QAbstractButton*> tiers = pCareers->findChildren<QAbstractButton*>("buttonTier");
		writer.check(tiers.size()>1, "tiers");
		if (tiers.size()>1) {tiers[1]->click();}
		wait(200);
		writer.save("screen-career.png", grab());
		writer.saveDark("readme-career.png", grab);
		click("buttonCareerGame");
		writer.save("screen-career-game.png", grab());
		writer.saveDark("readme-career-game.png", grab);
		click("buttonCareerChange");
		pCareers->findChild<QPushButton*>("buttonCareerCriteria")->click();
		wait(200);
		writer.save("screen-career-criteria.png", grab());
		pCareers->findChild<QPushButton*>("buttonCriteriaCancel")->click();

		// Some songs played in the game
		writer.check(rCareers.setInYarg(first, true).isEmpty(), "career in YARG");
		career = *rCareers.find(first);
		Scores scores(edition, true);
		scores.addCareerTables();
		const QDateTime now = QDateTime::currentDateTime();
		{
			scores.addCareerSave(1, first, {"me"}, now.addDays(-9), now, false);
			int played = 0;
			for (size_t tier=0; tier<3; ++tier)
			{
				for (size_t i=0; i<(tier==2 ? 2 : career.tiers[tier].songs.size()); ++i)
				{
					const YargCareer::Song& song = career.tiers[tier].songs[i];
					for (int time=0; time<1+played%2; ++time)
					{
						const int percent = 985-int(tier)*25-played*3;
						scores.add(now.addDays(int(tier)*3-9), "Song", {QString("21, 3, 1, 4, %1, %2, 0, 0, 0.%1").arg(percent).arg(1000-percent)});
						scores.setProfile("me", "Me");
						scores.addCompletion(1, first, song.getYargId(), played%3==0 ? 5 : 4, now);
					}
					++played;
				}
			}
		}
		pSongsWidget->showYargCareer(first);
		wait(300);
		writer.save("screen-career-progress.png", grab());
		writer.saveDark("readme-career-progress.png", grab);
		click("buttonCareerBack");
		writer.save("screen-careers.png", grab());
		SongHistory::Setlist setlist;
		setlist.id = SongHistory::createSetlistId();
		setlist.name = "Tonight";
		for (size_t i=0; i<career.tiers[1].songs.size(); ++i)
		{
			SongHistory::Setlist::Item item;
			item.songId = item.title = career.tiers[1].songs[i].songId;
			setlist.items.push_back(item);
		}
		rSongs.getHistory().setSetlist(setlist);
		click("buttonNewCareer");
		pCareers->findChild<QRadioButton*>("radioTheme1")->setChecked(true);
		wait(50);
		writer.save("screen-career-new.png", grab());
		writer.saveDark("readme-career-new.png", grab);
		click("buttonCancelCareer");
		rSongs.getHistory().removeSetlist(setlist.id);

		// An easy tier: the next ones can be harder
		model = YargCareer();
		model.name = "Road to the stage";
		model.bForMe = true;
		model.songCount = 4;
		const QString easy = rCareers.create(model);
		writer.check(rCareers.setInYarg(easy, true).isEmpty(), "second career in YARG");
		scores.addCareerSave(2, easy, {"me"}, now.addDays(-2), now, false);
		for (const YargCareer::Song& song : rCareers.find(easy)->tiers[0].songs)
		{
			scores.add(now, "Song", {"21, 3, 1, 5, 992, 8, 0, 0, 0.992"});
			scores.setProfile("me", "Me");
			scores.addCompletion(2, easy, song.getYargId(), 5, now);
		}
		pSongsWidget->showYargCareer(easy);
		wait(300);
		writer.save("screen-career-adapt.png", grab());
		writer.saveDark("readme-career-adapt.png", grab);
		rCareers.getPictures().wait();
		while (!rCareers.getCareers().empty()) {rCareers.remove(rCareers.getCareers()[0].id);}
		rCareers.removeRefusal({QString(), QString(), "Iron Harbor"});
		pSongsWidget->showSetlist(QString());
		rSongs.getHistory().setData(SongHistory::Data());
		bench.pWindow->resize(oldSize);
	}

	/// List of the songs, patterns and setlists
	void createSongsImages(Bench& bench, Writer& writer)
	{
		YargListener::defaultDirectory = QDir::tempPath()+"/eProDrumsNoSong"; // Not the songs of this computer
		Songs& rSongs = *bench.pWindow->findChild<Songs*>();
		SongTab* pTab = bench.pWindow->findChild<SongTab*>();
		const QSize oldSize = bench.pWindow->size();
		bench.pWindow->resize(1360, 760);
		bench.pWindow->findChild<QPushButton*>("buttonSongs")->click();
		for (int i=0; i<100 && rSongs.getHistory().isReading(); ++i)
		{
			wait(20);
		}
		const QTemporaryDir coverDir;
		SongHistory::Data data = createHistory();
		int index = 0;
		for (auto& rSong : data.songs)
		{
			const QDir dir(coverDir.filePath(QString::number(index)));
			QDir().mkpath(dir.path());
			writer.check((rSong.first=="Seven Broken Sticks" ? createCover() : createCover(index)).save(dir.filePath("album.png")), "cover");
			QFile ini(dir.filePath("song.ini"));
			writer.check(ini.open(QIODevice::WriteOnly) && ini.write("[song]\nalbum = Rehearsal Room\n")>0, "album");
			rSong.second.path = dir.path();
			++index;
		}
		rSongs.getHistory().setData(data);
		QTreeWidget* pTree = bench.pWindow->findChild<QTreeWidget*>("treeSongs");
		bench.pWindow->findChild<SongsWidget*>()->sort(SongsWidget::COLUMN_BEST, true);
		wait(200);
		const auto grab = [&bench]() {return bench.pWindow->centralWidget()->grab().toImage();};
		writer.save("screen-songs.png", grab());
		pTree->findItems("Salt and Gravel", Qt::MatchExactly, SongsWidget::COLUMN_SONG)[0]->setSelected(true);
		wait(200);
		writer.save("screen-song-preview.png", pTab->grab().toImage());
		pTree->clearSelection();
		bench.pWindow->findChild<QPushButton*>("buttonSongsPlayed")->click();
		pTree->sortByColumn(SongsWidget::COLUMN_LEVEL, Qt::AscendingOrder);
		wait(200);
		writer.save("screen-songs-played.png", grab());

		// The techniques of the songs
		QPushButton* pButtonContains = bench.pWindow->findChild<QPushButton*>("buttonSongContains");
		const auto clickContains = [pButtonContains](int technique, int contains)
		{
			pButtonContains->menu()->findChild<QPushButton*>(QString("contains_%1_%2").arg(SongTechniques::getKey(technique)).arg(contains))->click();
		};
		bench.pWindow->findChild<QPushButton*>("buttonSongsAll")->click();
		clickContains(SongTechniques::FILLS, SongAnalysis::A_LOT);
		clickContains(SongTechniques::SNARE_ROLLS, SongAnalysis::WITH);
		wait(200);
		writer.save("screen-songs-contains.png", pButtonContains->menu()->grab().toImage());
		clickContains(SongTechniques::FILLS, SongAnalysis::WITH);
		clickContains(SongTechniques::SNARE_ROLLS, SongAnalysis::ANY);
		clickContains(SongTechniques::FLAMS, SongAnalysis::WITH);
		pTree->sortByColumn(SongsWidget::COLUMN_CONTAINS, Qt::DescendingOrder);
		wait(200);
		writer.save("screen-songs-techniques.png", grab());
		pButtonContains->menu()->findChild<QPushButton*>("buttonClearContains")->click();
		bench.pWindow->findChild<QPushButton*>("buttonSongsPlayed")->click();
		pTree->sortByColumn(SongsWidget::COLUMN_LEVEL, Qt::AscendingOrder);
		wait(200);
		for (int row : {0, 1, 2})
		{
			pTree->topLevelItem(row)->setSelected(true);
		}
		wait(200);
		writer.saveDark("readme-songs.png", [&bench]() {return bench.pWindow->grab().toImage();});
		pTree->clearSelection();
		pTab->showPage(SongTab::PAGE_ALL);
		QDockWidget* pDock = bench.pWindow->findChild<QDockWidget*>("dockWidgetSong");
		const int dockWidth = pDock->width();
		bench.pWindow->resizeDocks({pDock}, {430}, Qt::Horizontal); // Short lines are hard to read
		wait(300);
		writer.save("screen-song-patterns.png", pTab->grab().toImage());
		writer.saveDark("readme-patterns.png", [pTab]() {return pTab->grab().toImage();});
		bench.pWindow->resizeDocks({pDock}, {dockWidth}, Qt::Horizontal);
		wait(200);

		// The last seven days: these songs, and some exercises
		{
			std::vector<Statistics::Attempt> attempts;
			const auto addAttempt = [&attempts](const QString& name, int daysAgo, int right, int duration)
			{
				Statistics::Attempt attempt;
				attempt.exercise = name;
				attempt.name = name;
				attempt.date = QDateTime(QDate::currentDate().addDays(-daysAgo), QTime(19, 0)).addSecs(int(attempts.size())*400);
				attempt.duration = duration;
				attempt.goal = ExerciseGoal::read(QString(), 90);
				attempt.played.count = 100;
				attempt.played.right = right;
				attempt.played.tempo = attempt.goal.tempo;
				attempt.played.passCount = attempt.goal.passCount;
				attempts.push_back(attempt);
			};
			for (int i=0; i<9; ++i)
			{
				addAttempt(i%2 ? "Paradiddles" : "Rolls", 13-i/3, 80+i, 170);
			}
			for (int i=0; i<16; ++i)
			{
				addAttempt(i%3==0 ? "Paradiddles" : i%3==1 ? "Rolls" : "Ghost notes on the snare", 6-i/3, i>=13 ? 100 : 84+i, 200);
			}
			WeekReport report = WeekReport::create(data, attempts, QDate::currentDate());
			report.first = QDate(2026, 12, 24); // Always the same dates in the image
			report.last = QDate(2026, 12, 30);
			for (size_t i=0; i<report.buckets.size(); ++i)
			{
				const QDate day = QDate(2026, 12, 17).addDays(int(i));
				report.buckets[i].first = day;
				report.buckets[i].last = day;
				report.buckets[i].label = QLocale().dayName(day.dayOfWeek(), QLocale::ShortFormat)+"\n"+QString::number(day.day());
			}
			writer.check(!report.records.empty() && !report.goals.isEmpty() && report.week.playCount>0 && report.buckets.size()==14, "report of the week");
			WeekWidget* pWeek = bench.pWindow->findChild<WeekWidget*>();
			pWeek->setReport(report, {"My kit"}, true);

			// Three objectives: one song near its objective, a full combo which is reached, and a folder of exercises
			const auto addObjective = [](std::vector<Objective::State>& rStates, const QString& name, Objective::Kind kind, int percent, int target, const QString& value, const QString& detail, bool bReached)
			{
				Objective::State state;
				state.item.id = qint64(rStates.size())+1;
				state.item.kind = kind;
				state.item.name = name;
				state.percent = percent;
				state.target = target;
				state.value = value;
				state.detail = detail;
				state.bReached = bReached;
				rStates.push_back(state);
			};
			std::vector<Objective::State> objectives;
			addObjective(objectives, "Ember Road - The Lanterns", Objective::SONG, 96, 98, QLocale().toString(96.4, 'f', 1)+" %", "objective: 98 %", false);
			addObjective(objectives, "Salt and Gravel - Northern Kites", Objective::SONG, 100, 100, "Full combo", "reached on "+QLocale().toString(QDate(2026, 12, 28), QLocale::ShortFormat), true);
			addObjective(objectives, "Sixteenth notes on the snare", Objective::EXERCISES, 66, -1, "8 / 12", "exercises done", false);
			pWeek->setObjectives(objectives);
			pWeek->setSpeeds(TechniqueSpeed::Report()); // In its own image
			wait(200);
			const QWidget* pLists = pWeek->findChild<QLabel*>("labelWeekLists");
			writer.save("screen-progress.png", pWeek->grab(QRect(0, 0, pWeek->width(), pLists->mapTo(pWeek, QPoint()).y()+pLists->height()+8)).toImage());

			// A whole year, invented: more time, harder songs, and the weak patterns which get better
			WeekReport year = WeekReport::create(data, attempts, QDate::currentDate(), WeekReport::YEAR);
			year.first = QDate(2026, 1, 1);
			year.last = QDate(2026, 12, 30);
			year.dayCount = 364;
			year.week.playCount = 412;
			year.week.songCount = 96;
			year.week.exerciseSeconds = 61*3600+20*60;
			year.week.attemptCount = 540;
			year.week.dayCount = 187;
			year.previous.playCount = 305;
			year.previous.exerciseSeconds = 38*3600;
			year.previous.dayCount = 142;
			year.records = report.records;
			year.fullCombos.clear();
			year.fullCombos.resize(9);
			year.buckets.clear();
			const double songHours[] = {5.5, 7, 6, 8.5, 9, 4, 3, 9.5, 11, 12.5, 11.5, 14};
			const double exerciseHours[] = {2, 3, 3.5, 4, 5, 2.5, 1.5, 5.5, 7, 8, 8.5, 10.5};
			const double percents[] = {84.2, 85.1, 84.6, 86.3, 87, 86.1, 85.4, 87.6, 88.4, 88.1, 89.5, 90.3};
			const double difficulties[] = {2.4, 2.5, 2.7, 2.7, 2.9, 2.8, 2.8, 3.1, 3.2, 3.4, 3.5, 3.6};
			for (int month=1; month<=12; ++month)
			{
				WeekReport::Bucket bucket;
				bucket.first = QDate(2026, month, 1);
				bucket.last = bucket.first.addMonths(1).addDays(-1);
				bucket.label = QLocale().monthName(month, QLocale::ShortFormat)+(month==1 ? "\n2026" : "");
				bucket.songSeconds = int(songHours[month-1]*3600);
				bucket.exerciseSeconds = int(exerciseHours[month-1]*3600);
				bucket.playCount = int(songHours[month-1]*14);
				bucket.percent = percents[month-1];
				bucket.difficulty = difficulties[month-1];
				year.buckets.push_back(bucket);
			}
			year.curveBuckets = year.buckets;
			year.curves.clear();
			const auto addCurve = [&year](const QString& name, const std::vector<double>& rates)
			{
				WeekReport::Curve curve;
				curve.name = name;
				curve.rates = rates;
				year.curves.push_back(curve);
			};
			addCurve("Kick on the last sixteenth", {0.31, 0.3, 0.28, 0.29, 0.25, 0.26, 0.27, 0.22, 0.19, 0.17, 0.15, 0.12});
			addCurve("Snare on the second sixteenth", {0.22, 0.21, 0.22, 0.2, 0.19, -1, -1, 0.18, 0.17, 0.17, 0.15, 0.14});
			addCurve("Two kicks in a row", {0.16, 0.17, 0.15, 0.16, 0.15, 0.16, 0.17, 0.16, 0.15, 0.16, 0.17, 0.18});
			pWeek->setReport(year, {"My kit"}, true);
			wait(200);
			const QWidget* pPatterns = pWeek->findChild<QWidget*>("chartWeekPatterns");
			const auto grabYear = [&]() {return pWeek->grab(QRect(0, 0, pWeek->width(), pPatterns->mapTo(pWeek, QPoint()).y()+pPatterns->height()+8)).toImage();};
			writer.save("screen-progress-year.png", grabYear());
			writer.saveDark("readme-progress.png", grabYear);

			// The fastest tempo of each technique in this year, invented too
			TechniqueSpeed::Report speeds;
			speeds.first = QDate(2026, 1, 1);
			speeds.last = QDate(2026, 12, 30);
			const auto addLevel = [&speeds](int technique, int comfort, int comfortPercent, int limit, int limitPercent, int before, const std::vector<double>& months)
			{
				TechniqueSpeed::Level level;
				level.technique = technique;
				level.noteCount = 4000;
				level.comfort = comfort;
				level.comfortPercent = comfortPercent;
				level.limit = limit;
				level.limitPercent = limitPercent;
				level.fastest = limit;
				level.before = before;
				speeds.levels.push_back(level);
				speeds.curves.push_back(TechniqueSpeed::Curve{technique, months});
			};
			addLevel(TechniqueSpeed::CYMBALS, 170, 94, 190, 81, 150, {150, 150, 150, 160, 160, 160, 160, 170, 160, 170, 170, 170});
			addLevel(TechniqueSpeed::SNARE, 150, 92, 170, 74, 130, {130, 130, 130, 130, 140, 140, 140, 140, 150, 150, 150, 150});
			addLevel(TechniqueSpeed::TOMS, 120, 91, 140, 68, 120, {-1, -1, 110, 110, 120, 120, 110, 120, 120, 120, 120, 120});
			addLevel(TechniqueSpeed::KICK, 130, 95, 150, 83, 120, {120, 120, 120, 120, 120, 130, 130, 130, 130, 130, 130, 130});
			speeds.levels[TechniqueSpeed::SNARE].songs = {TechniqueSpeed::SongLine{"1", "Iron Harbor - Northern Kites", 160, true}, TechniqueSpeed::SongLine{"2", "Paper Moon - The Lanterns", 170, false}};
			speeds.levels[TechniqueSpeed::KICK].songs = {TechniqueSpeed::SongLine{"3", "Salt and Gravel - Northern Kites", 140, true}};
			pWeek->setSpeeds(speeds);
			wait(200);
			const QWidget* pSpeedTitle = pWeek->findChild<QWidget*>("labelWeekSpeeds");
			const QWidget* pSpeedSongs = pWeek->findChild<QWidget*>("labelWeekSpeedSongs");
			writer.check(pSpeedTitle->isVisible() && pSpeedSongs->isVisible() && pWeek->findChild<QWidget*>("chartWeekSpeeds")->isVisible(), "speeds of the techniques");
			const auto grabSpeeds = [&]()
			{
				const int speedsTop = pSpeedTitle->mapTo(pWeek, QPoint()).y()-8;
				return pWeek->grab(QRect(0, speedsTop, pWeek->width(), pSpeedSongs->mapTo(pWeek, QPoint()).y()+pSpeedSongs->height()+8-speedsTop)).toImage();
			};
			writer.save("screen-progress-speeds.png", grabSpeeds());
			writer.saveDark("readme-progress-speeds.png", grabSpeeds);
			pWeek->setSpeeds(TechniqueSpeed::Report());
			pWeek->setObjectives(std::vector<Objective::State>());
		}

		// The user adds songs to a setlist
		SongsWidget* pSongsWidget = bench.pWindow->findChild<SongsWidget*>();
		const QString ownId = rSongs.createSetlist("Saturday", {});
		rSongs.addToSetlist(ownId, {"Ember Road", "Salt and Gravel", "Iron Harbor"});
		pSongsWidget->showSetlist(ownId);
		QLineEdit* pEditSearch = pSongsWidget->findChild<QLineEdit*>("editSetlistSearch");
		pEditSearch->setText("moon");
		wait(200);
		writer.save("screen-setlist-search.png", grab());
		pEditSearch->clear();
		rSongs.getHistory().removeSetlist(ownId);

		const QString flamsId = rSongs.createSetlist("Snare flams", SongAnalysis::propose(rSongs.getHistory().getData(), SongAnalysis::Filter(), SongAnalysis::TECHNIQUE, 28, QString(), nullptr, SongTechniques::FLAMS), SongTechniques::FLAMS);
		pSongsWidget->showSetlist(flamsId);
		wait(200);
		writer.save("screen-setlist-technique.png", grab());
		rSongs.getHistory().removeSetlist(flamsId);

		// A setlist for a band
		const QString bandId = rSongs.createSetlist("Friday with the band", {});
		rSongs.addToSetlist(bandId, {"Ember Road", "Salt and Gravel", "Iron Harbor"});
		{
			SongHistory::Setlist setlist = *rSongs.getHistory().findSetlist(bandId);
			writer.check(setlist.items.size()==3, "setlist of the band");
			setlist.band = QStringList{"drums", "vocals", "guitar"};
			setlist.items[0].key = -3;
			setlist.items[0].note = "Chorus twice at the end";
			setlist.items[1].key = 2;
			setlist.items[1].speed = 90;
			setlist.items[1].note = "Guitar alone for the intro";
			rSongs.getHistory().setSetlist(setlist);
			MusicKey::setSolfege(false);
			rSongs.getExercises().setSongKey(setlist.items[0].songId, MusicKey::find("Em"));
			pSongsWidget->showSetlist(bandId);
			pSongsWidget->findChild<QTreeWidget*>("treeSetlist")->topLevelItem(0)->setSelected(true);
		}
		wait(200);
		writer.save("screen-rehearsal-setlist.png", grab());
		writer.saveDark("readme-rehearsal-setlist.png", [&]()
		{
			rSongs.getHistory().setSetlist(SongHistory::Setlist(*rSongs.getHistory().findSetlist(bandId))); // The list again, with the colors of this theme
			pSongsWidget->showSetlist(bandId);
			pSongsWidget->findChild<QTreeWidget*>("treeSetlist")->topLevelItem(0)->setSelected(true);
			wait(200);
			return grab();
		});
		rSongs.getHistory().removeSetlist(bandId);

		// A setlist, with its first songs played
		const QString id = rSongs.createSetlist("Tonight", SongAnalysis::propose(rSongs.getHistory().getData(), SongAnalysis::Filter(), SongAnalysis::SESSION, 28));
		rSongs.startSetlist(id);
		for (int i=0; i<2; ++i)
		{
			const SongHistory::Setlist* pSetlist = rSongs.getHistory().findSetlist(id);
			SongResult result;
			result.song = pSetlist->items[size_t(pSetlist->getNext())].songId;
			result.percent = 98.4-i*1.7;
			rSongs.getHistory().onResult(result);
		}
		bench.pWindow->findChild<SongsWidget*>()->showSetlist(id);
		wait(200);
		writer.save("screen-setlist.png", grab());
		writer.saveDark("readme-setlist.png", grab);

		// The exercises of a pattern
		bench.pWindow->findChild<SongsWidget*>()->showSetlist(QString());
		const std::vector<SongAnalysis::WeakPattern>& patterns = rSongs.findPatterns(Songs::SCOPE_ALL);
		writer.check(patterns.size()==2, "patterns");
		if (!patterns.empty())
		{
			ExercisePlayer& rPlayer = rSongs.getExercises().getPlayer();
			rPlayer.setScore(Score());
			writer.check(rSongs.practice(patterns[0].family).isEmpty(), "exercises of the pattern");
			for (int i=0; i<200 && rPlayer.getScore().isEmpty(); ++i)
			{
				wait(50); // LilyPond draws it
			}
			writer.check(!rPlayer.getScore().isEmpty(), "LilyPond");
			wait(300);
			writer.save("screen-pattern-practice.png", bench.pWindow->grab().toImage());
		}
		createYargExercises(writer, rSongs, bench.pWindow.get());

		// What to reach in a song
		{
			ObjectiveDlg objective("Ember Road - The Lanterns", QLocale().toString(96.4, 'f', 1)+" %", 98, bench.pWindow.get());
			objective.show();
			wait(200);
			writer.save("screen-objective.png", objective.grab().toImage());
			objective.close();
		}

		// The copies of the statistics, always at the same dates
		{
			HistoryDlg::Actions actions;
			actions.getBackups = []()
			{
				std::vector<Statistics::Backup> copies;
				const int days[] = {30, 29, 28, 27, 26, 23, 22, 21, 20, 19};
				for (size_t i=0; i<sizeof(days)/sizeof(days[0]); ++i)
				{
					copies.push_back(Statistics::Backup{QString("C:/Users/Me/AppData/Local/FromtonRouge/eProDrums/backups/statistics-202612%1-1900%2.db").arg(days[i]).arg(10+i), QDateTime(QDate(2026, 12, days[i]), QTime(19, 0, 10+int(i))), qint64(1480000-i*36000)});
				}
				copies.push_back(Statistics::Backup{"statistics-20261101-183000.db", QDateTime(QDate(2026, 11, 1), QTime(18, 30)), 1040000});
				copies.push_back(Statistics::Backup{"statistics-20261003-201500.db", QDateTime(QDate(2026, 10, 3), QTime(20, 15)), 760000});
				return copies;
			};
			HistoryDlg history(actions, bench.pWindow.get());
			history.show();
			wait(200);
			writer.save("screen-backups.png", history.grab().toImage());
			history.close();
		}
		bench.pWindow->resize(oldSize);
	}

	/// An exercise which does not get better anymore: invented attempts, always at the same dates
	void createExerciseStatisticsImage(Writer& writer)
	{
		const QTemporaryDir dir;
		Statistics statistics;
		writer.check(statistics.open(dir.filePath("statistics.db")).isEmpty(), "file of the statistics");
		ExerciseGoal goal;
		goal.right = 90;
		goal.tempo = 100;
		goal.passCount = 1;
		const std::vector<int> TEMPOS = {70, 70, 80, 80, 90, 90, 90, 100, 100, 100, 100, 100, 100, 100};
		const std::vector<int> RIGHT = {82, 93, 85, 94, 80, 88, 95, 72, 78, 84, 86, 85, 83, 86};
		const std::vector<int> BAR_ERRORS = {1, 0, 4, 2, 0, 9, 8, 2}; // Attempts with an error in each bar, of the last ten ones
		std::vector<Statistics::Attempt> attempts;
		const auto add = [&](int day, int tempo, int right, int lastMeasure, int passCount, int duration, const std::vector<Statistics::Note>& notes)
		{
			Statistics::Attempt attempt;
			attempt.exercise = "statistics";
			attempt.name = "Sixteenth notes on the hi-hat";
			attempt.date = QDateTime(QDate(2026, 12, 20).addDays(day), QTime(19, 0)).addSecs(int(attempts.size())*200);
			attempt.lastMeasure = lastMeasure;
			attempt.duration = duration;
			attempt.goal = goal;
			attempt.played.count = 100;
			attempt.played.right = right;
			attempt.played.tempo = tempo;
			attempt.played.passCount = passCount;
			writer.check(statistics.write(attempt, notes).isEmpty(), "attempt of the statistics");
			attempts.push_back(attempt);
		};
		for (size_t i=0; i<TEMPOS.size(); ++i)
		{
			std::vector<Statistics::Note> notes;
			const int last = int(i)-(int(TEMPOS.size())-ExerciseStats::DETAIL_ATTEMPTS); // Index in the last ten attempts
			for (int bar=1; bar<=int(BAR_ERRORS.size()); ++bar)
			{
				const bool bError = last>=0 && last<BAR_ERRORS[size_t(bar-1)];
				for (int step=0; step<16; ++step)
				{
					const double beat = 1+step/4.;
					notes.push_back({1, bar, beat, "Hi-hat", "Closed", bError && step==13 ? "missing" : "right", !(bError && step==13), 4, 90, "Hi-hat", "Closed"});
					if (step%8==0)
					{
						notes.push_back({1, bar, beat, "Kick", "", "right", true, -12, 100, "Kick", ""});
					}
					if (step%8==4)
					{
						const bool bWrong = bError && (step==12 || bar%2==0);
						notes.push_back({1, bar, beat, "Snare", "", bWrong ? "missing" : "right", !bWrong, 14, 100, "Snare", ""});
					}
				}
			}
			const int day = int(i)/2+(i>=7 ? 1 : 0);
			add(day, TEMPOS[i], RIGHT[i], -1, 1, 150, notes);
			if (i%3==2)
			{
				add(day, TEMPOS[i], 80, 6, 4, 60, {}); // Some bars alone
			}
		}
		add(8, 100, 30, -1, 0, 40, {}); // Stopped

		std::vector<const Statistics::Attempt*> pointers;
		for (const Statistics::Attempt& attempt : attempts)
		{
			pointers.push_back(&attempt);
		}
		ExerciseStats stats = ExerciseStats::create(pointers, goal, false, QDate(2026, 12, 30));
		stats.readDetails(statistics);
		writer.check(stats.bStuck && stats.hasWorkBars() && stats.points.size()==TEMPOS.size() && stats.pads.size()==3, "statistics of an exercise");

		ExerciseStatsWidget widget;
		widget.setAttribute(Qt::WA_DontShowOnScreen);
		widget.setStats("Sixteenth notes on the hi-hat", stats);
		widget.resize(480, 900);
		widget.show();
		wait(200);
		const QWidget* pLast = widget.findChild<PadBarsView*>("barsStatsPads");
		const auto grab = [&]() {return widget.grab(QRect(0, 0, widget.width(), pLast->geometry().bottom()+10)).toImage();};
		writer.save("screen-exercise-statistics.png", grab());
		writer.saveDark("readme-statistics.png", grab);
	}

	void createSessionImage(Bench& bench, Writer& writer)
	{
		MainWindow& window = *bench.pWindow;
		bench.replay(createSong());
		bench.setTimeRange(400, 5400);
		const QImage image = window.grab().toImage();
		writer.save("screen-session.png", image.copy(image.width()-460, image.height()-30, 460, 30));
	}

	/// A photo for the window which crops a picture: a drum kit, not a person
	QImage createPhoto()
	{
		QImage image(900, 600, QImage::Format_RGB32);
		QPainter painter(&image);
		painter.setRenderHint(QPainter::Antialiasing);
		QLinearGradient background(0, 0, 0, 600);
		background.setColorAt(0, QColor(58, 72, 110));
		background.setColorAt(1, QColor(24, 27, 42));
		painter.fillRect(image.rect(), background);
		painter.setPen(QPen(QColor(150, 156, 170), 7));
		painter.drawLine(230, 560, 250, 170);
		painter.drawLine(690, 560, 660, 150);
		painter.setPen(QPen(QColor(150, 110, 30), 3));
		painter.setBrush(QColor(236, 190, 74));
		painter.drawEllipse(QPointF(250, 165), 135, 24);
		painter.drawEllipse(QPointF(660, 145), 150, 26);
		const auto drawDrum = [&painter](const QPointF& center, double width, double height)
		{
			painter.setPen(QPen(QColor(90, 20, 26), 4));
			painter.setBrush(QColor(196, 48, 54));
			painter.drawRoundedRect(QRectF(center.x()-width/2, center.y(), width, height), 12, 12);
			painter.setBrush(QColor(240, 238, 230));
			painter.drawEllipse(center, width/2, width/7);
		};
		drawDrum(QPointF(370, 235), 150, 90);
		drawDrum(QPointF(545, 235), 160, 95);
		painter.setPen(QPen(QColor(90, 20, 26), 14));
		painter.setBrush(QColor(240, 238, 230));
		painter.drawEllipse(QPointF(455, 440), 125, 125);
		drawDrum(QPointF(230, 380), 170, 70);
		drawDrum(QPointF(690, 390), 180, 130);
		return image;
	}

	/// Several players on the same drum kit, with invented names
	void createPlayersImages(Bench& bench, Writer& writer)
	{
		MainWindow& window = *bench.pWindow;
		Exercises& rExercises = *window.findChild<Exercises*>();
		Songs& rSongs = *window.findChild<Songs*>();
		Players& rPlayers = rExercises.getPlayers();
		const QTemporaryDir dir;
		const QDate today = QDate::currentDate();

		// The songs of four profiles of YARG
		const SongHistory::Data songs = createHistory();
		FakeHistory history;
		history.today = today;
		history.data.songs = songs.songs;
		const QStringList titles = {"Salt and Gravel", "Paper Engines", "Winter Radio", "Falling Upstairs"};
		const auto addSong = [&](const char* szProfile, int title, int daysAgo, double percent, int instrument=21)
		{
			SongHistory::Play& rPlay = history.addPlay(titles[title], daysAgo, percent);
			const SongHistory::Song& song = songs.songs.at(titles[title]);
			rPlay.result.artist = song.artist;
			rPlay.result.song = song.title+" - "+song.artist;
			rPlay.songId = rPlay.result.song;
			rPlay.result.instrument = instrument;
			rPlay.result.profile = rPlay.result.profileName = szProfile;
		};
		for (int day=40; day>0; day -= 3)
		{
			addSong("Alex", day%4, day, 90-day/4.);
			addSong("Alex Elite", day%2, day, 84-day/5., 23);
		}
		for (int day=33; day>0; day -= 4)
		{
			addSong("Sam", day%4, day, 94-day/3.);
		}
		addSong("Charlie", 1, 9, 71);
		addSong("Charlie", 0, 2, 78);
		addSong("Friends", 2, 12, 55);
		addSong("Sam", 0, 0, 95.4);
		rPlayers.rename(1, "Alex");
		rSongs.use();
		for (int i=0; i<100 && rSongs.getHistory().isReading(); ++i)
		{
			wait(20);
		}
		rSongs.getHistory().setData(history.data);
		wait(100);

		ProfilesDlg* pProfiles = window.findChild<ProfilesDlg*>();
		writer.check(pProfiles, "question about the profiles");
		if (pProfiles)
		{
			pProfiles->findChild<QComboBox*>("comboBoxProfile1")->setCurrentIndex(0); // Alex too
			QComboBox* pLast = pProfiles->findChild<QComboBox*>("comboBoxProfile4");
			pLast->setCurrentIndex(pLast->count()-1);
			wait(50);
			writer.save("screen-players-profiles.png", pProfiles->grab().toImage());
			pProfiles->findChild<QPushButton*>("buttonProfilesOk")->click();
		}
		const auto setPicture = [&rPlayers](const char* szName, const char* szKey) {rPlayers.setPicture(rPlayers.find(szName)->id, Players::Picture{szKey, QString(), QRectF()});};
		writer.check(rPlayers.getPlayers().size()==3, "players");
		setPicture("Alex", "fox");
		setPicture("Sam", "robot");
		setPicture("Charlie", "cat");

		// Some exercises
		const auto play = [&](const char* szName, const char* szExercise, int daysAgo, int hour, int right, double tempo)
		{
			rPlayers.select(rPlayers.find(szName)->id);
			Statistics::Attempt attempt;
			attempt.exercise = attempt.name = szExercise;
			attempt.date = QDateTime(today.addDays(-daysAgo), QTime(hour, 5*int(tempo)%60));
			attempt.duration = 120;
			attempt.goal = ExerciseGoal::read(QString(), 80);
			attempt.played.count = 100;
			attempt.played.right = right;
			attempt.played.tempo = tempo;
			attempt.played.passCount = 1;
			writer.check(const_cast<Statistics&>(rExercises.getStatistics()).write(attempt, {}).isEmpty(), "attempt");
		};
		for (int day : {1, 3, 6})
		{
			play("Alex", "Sixteenth notes on the snare", day, 18, 97, 118-4*day);
			play("Alex", "Paradiddles", day, 18, 96, 100);
		}
		play("Alex", "First rock beat", 2, 17, 93, 80);
		play("Alex", "First rock beat", 2, 17, 95, 92);
		play("Sam", "Sixteenth notes on the snare", 4, 20, 94, 100);
		play("Sam", "Paradiddles", 2, 20, 97, 112);
		play("Charlie", "First rock beat", 2, 16, 92, 84);
		rPlayers.select(1);
		wait(100);

		// The button of the toolbar with its menu
		QToolButton* pButton = window.findChild<QToolButton*>("buttonPlayer");
		window.resize(1360, 760);
		wait(100);
		const QPoint corner = pButton->mapTo(&window, QPoint(0, pButton->height()));
		const QImage menu = grabMenu(&window, [&]() {emit pButton->menu()->aboutToShow(); pButton->menu()->exec(pButton->mapToGlobal(QPoint(0, pButton->height())));}, "Sam", QString());
		writer.save("screen-players-menu.png", menu.copy(QRect(corner.x()-130, corner.y()-pButton->height()-4, 470, 230) & menu.rect()));

		// The page of the settings and its windows
		{
			QTimer::singleShot(400, &window, [&]()
			{
				SettingsDlg* pDialog = qobject_cast<SettingsDlg*>(QApplication::activeModalWidget());
				writer.check(pDialog, "settings");
				if (pDialog)
				{
					pDialog->resize(910, 520);
					wait(100);
					writer.save("screen-settings-players.png", pDialog->grab().toImage());
					pDialog->reject();
				}
			});
			window.findChild<QToolButton*>("buttonPlayer")->menu()->findChild<QAction*>("actionPlayers")->trigger();
		}
		{
			PictureDlg dialog(rPlayers, 1, &window);
			dialog.show();
			wait(100);
			writer.save("screen-player-picture.png", dialog.grab().toImage());
		}
		{
			const QString photo = dir.filePath("photo.png");
			createPhoto().save(photo);
			PictureCropDlg dialog(rPlayers, "Alex", Players::Picture(), &window);
			writer.check(dialog.open(photo).isEmpty(), "photo");
			dialog.show();
			wait(100);
			writer.save("screen-player-crop.png", dialog.grab().toImage());
		}
		rPlayers.removeUnusedPictures();
		{
			GiveAttemptsDlg dialog(rPlayers, 1, rExercises.getStatistics(), &window);
			dialog.resize(640, 330);
			dialog.findChild<QTreeWidget*>("treeSessions")->topLevelItem(1)->setCheckState(0, Qt::Checked);
			dialog.show();
			wait(100);
			writer.save("screen-players-give.png", dialog.grab().toImage());
		}

		// The ranking
		QDockWidget* pDockWeek = window.findChild<QDockWidget*>("dockWidgetWeek");
		pDockWeek->raise();
		WeekWidget* pWeek = window.findChild<WeekWidget*>();
		pWeek->showRanking(true);
		wait(300);
		int rankingBottom = 0;
		for (const QLabel* pLabel : pWeek->getRankingWidget()->findChildren<QLabel*>())
		{
			rankingBottom = std::max(rankingBottom, pLabel->isVisible() ? pLabel->mapTo(pWeek, QPoint(0, pLabel->height())).y() : 0);
		}
		const auto grabRanking = [&]() {return pWeek->grab(QRect(0, 0, pWeek->width(), rankingBottom+16)).toImage();};
		writer.save("screen-ranking.png", grabRanking());
		writer.saveDark("readme-ranking.png", grabRanking);
		pWeek->showRanking(false);

		// A song played by somebody else
		SongWidget* pSong = window.findChild<SongWidget*>();
		window.findChild<QDockWidget*>("dockWidgetSong")->raise();
		window.findChild<SongTab*>()->findChild<QPushButton*>("buttonThisSong")->click();
		SongReport report;
		report.result = history.data.plays.back().result;
		report.result.score = 182400;
		report.result.stars = 5;
		report.info.cover = createCover();
		pSong->setReport(report, -1);
		wait(300);
		writer.save("screen-song-players.png", window.findChild<SongTab*>()->grab().toImage());

		// Before an exercise, and its report
		bench.selectSlot(1);
		window.findChild<QDockWidget*>("dockWidgetExercises")->raise();
		rPlayers.select(Players::GUEST);
		playExercise(window, writer, "1-hihat-closed-open", 80, 23, 80);
		writer.check(rExercises.setPlayedBy(1).isEmpty(), "Played by"); // The attempt is written now
		wait(200);
		ExerciseReportView* pReport = window.findChild<ScoreView*>()->getReportView();
		writer.save("screen-players-report.png", pReport->grab(QRect(0, 0, pReport->width(), 60)).toImage());
		const auto getNow = Exercises::getNow;
		Exercises::getNow = []() {return QDateTime::currentDateTime().addDays(1);};
		if (!rExercises.getPlayer().isEngineRunning()) // The pads can choose only with the drum kit
		{
			window.findChild<QPushButton*>("pushButtonRun")->click();
			wait(200);
		}
		writer.check(rExercises.getPlayer().isEngineRunning(), "drum kit for the players");
		rExercises.play(80, 1);
		wait(200);
		writer.check(rExercises.isPlayerAsked(), "Who plays?");
		if (rExercises.getPlayerChoice())
		{
			writer.save("screen-who-plays.png", rExercises.getPlayerChoice()->grab().toImage());
			writer.saveDark("readme-who-plays.png", [&rExercises]() {return rExercises.getPlayerChoice()->grab().toImage();});
		}
		Exercises::getNow = getNow;
	}

	/// The real sound program, without any sound: the plugin is the one of the tests, with another name
	void createMixerImages(Bench& bench, Writer& writer)
	{
#ifdef SOUND_PROGRAM
		MainWindow& window = *bench.pWindow;
		const QTemporaryDir dir;
		const auto programPath = SoundProgram::programPath;
		const auto pluginDirectories = SoundProgram::pluginDirectories;
		const auto stateDirectory = SoundProgram::stateDirectory;
		SoundProgram::programPath = []() {return QString(SOUND_PROGRAM);};
		SoundProgram::pluginDirectories = []() {return QStringList();};
		SoundProgram::stateDirectory = [&dir]() {return dir.path();};
		qputenv("EPRODRUMS_SILENT_SOUND", "6");
		qputenv("QT_PLUGIN_PATH", QT_PLUGINS_DIR);

		SoundMixer* pMixer = window.findChild<SoundMixer*>();
		SoundProgram* pProgram = window.findChild<SoundProgram*>();
		QDockWidget* pDock = window.findChild<QDockWidget*>("dockWidgetMixer");
		pDock->findChild<QWidget*>("frameMixerKit")->show(); // It was created without the sound program
		pDock->findChild<QWidget*>("buttonSoundCard")->show();
		pDock->raise();
		pProgram->setPlugin(SoundProgram::Plugin{TEST_PLUGIN, QString(), "My Drum Plugin", "My Brand"});
		pProgram->setCard(SoundProgram::Card{true, "My Interface"});
		pProgram->findDevices();
		const auto isReady = [&]() {return pProgram->getState().bPluginReady && pProgram->getState().bRunning && pProgram->getPairCount()==3;};
		for (int i=0; i<100 && !isReady(); ++i)
		{
			wait(100);
		}
		writer.check(isReady(), "The plugin of the mixer");
		const QStringList names = {"Speakers", "Headphones"};
		for (int i=0; i<names.size(); ++i)
		{
			pProgram->setOutputName(i, names[i]);
		}
		pMixer->setLine(SoundMixer::KIT, SoundMixer::Line{-2, false, 0});
		pMixer->setLine(SoundMixer::CLICK, SoundMixer::Line{-10, false, 1});
		pMixer->setLine(SoundMixer::MUSIC, SoundMixer::Line{-4, false, 0});
		pMixer->setLine(SoundMixer::DRUMS, SoundMixer::Line{-40, true, SoundMixer::SAME});
		pMixer->setLine(SoundMixer::GUITAR, SoundMixer::Line{-6, false, SoundMixer::SAME});
		pMixer->setLine(SoundMixer::BASS, SoundMixer::Line{3, false, 1});
		wait(300);
		MixerWidget* pWidget = pDock->findChild<MixerWidget*>();
		const QMap<QString, float> levels = {{"Kit", 0.8f}, {"Click", 0.1f}, {"Music", 0.5f}, {"Band", 0.45f}, {"Guitar", 0.2f}, {"Bass", 0.3f}, {"Keys", 0.05f}, {"Vocals", 0.35f}, {"Others", 0.1f}};
		const auto play = [&]()
		{
			for (auto it=levels.begin(); it!=levels.end(); ++it)
			{
				pWidget->findChild<OutputMeter*>("meter"+it.key())->setPeaks(it.value(), it.value(), it.key()=="Kit" ? 1.3f : it.value());
			}
			pWidget->findChild<OutputMeter*>("meterOutput1")->setPeaks(0.9f, 0.8f, 1.3f);
			pWidget->findChild<OutputMeter*>("meterOutput2")->setPeaks(0.35f, 0.3f, 0.35f);
		};
		play();
		writer.save("screen-mixer.png", pWidget->grab(QRect(0, 0, pWidget->width(), std::min(pWidget->height(), pWidget->minimumSizeHint().height()+8))).toImage());
		pDock->setFloating(true);
		pDock->resize(1180, 330);
		wait(300);
		writer.check(pWidget->isVertical(), "The wide mixer");
		play();
		writer.save("screen-mixer-wide.png", pWidget->grab().toImage());
		writer.saveDark("readme-mixer.png", [&]()
		{
			play(); // The levels went down
			return pWidget->grab().toImage();
		});
		pDock->setFloating(false);

		// Another tab at the bottom of the window
		QDockWidget* pPadSettings = bench.pWindow->findChild<QDockWidget*>("dockWidgetPadSettings");
		pPadSettings->findChild<QTabBar*>("tabBarPadSettings")->setCurrentIndex(ParamItemProxyModel::TYPE_HIHAT);
		pPadSettings->setFloating(true);
		pPadSettings->resize(1180, 290);
		wait(300);
		writer.check(pPadSettings->findChild<QWidget*>("treeViewPadSettings3")->isVisible(), "The wide pad settings");
		writer.save("screen-pad-settings-wide.png", pPadSettings->widget()->grab().toImage());
		pPadSettings->setFloating(false);
		pDock->raise();
		wait(300);
		pMixer->setSolo(SoundMixer::GUITAR, true);
		pMixer->setSolo(SoundMixer::BASS, true);
		wait(1800); // The previous levels go down
		for (const char* szName : {"meterMusic", "meterBand", "meterGuitar", "meterBass"})
		{
			pWidget->findChild<OutputMeter*>(szName)->setPeaks(0.3f, 0.3f, 0.3f);
		}
		writer.save("screen-mixer-solo.png", pDock->findChild<QWidget*>("frameMixerSong")->grab().toImage());
		pMixer->setSolo(SoundMixer::GUITAR, false);
		pMixer->setSolo(SoundMixer::BASS, false);
		writer.check(useDialog<PluginDlg>([&]() {pDock->findChild<QPushButton*>("buttonPluginSettings")->click();}, [&writer](PluginDlg& dialog)
		{
			dialog.findChild<QRadioButton*>("radioNotesGeneral")->click();
			wait(50);
			writer.save("screen-mixer-plugin.png", dialog.grab().toImage());
			dialog.findChild<QRadioButton*>("radioNotesSame")->click();
		}), "Settings of the plugin");
		writer.check(useDialog<SoundCardDlg>([&]() {pDock->findChild<QPushButton*>("buttonSoundCard")->click();}, [&writer](SoundCardDlg& dialog)
		{
			wait(300);
			writer.save("screen-mixer-card.png", dialog.grab().toImage());
		}), "Sound card");
		pProgram->setPlugin(SoundProgram::Plugin());
		pProgram->setCard(SoundProgram::Card());
		wait(300);
		SoundProgram::programPath = programPath;
		SoundProgram::pluginDirectories = pluginDirectories;
		SoundProgram::stateDirectory = stateDirectory;
#else
		Q_UNUSED(bench);
		Q_UNUSED(writer);
#endif
	}
}

bool Screens::create(const QString& directory)
{
	FakePortMidi::setDeviceNames(INPUT_NAME, OUTPUT_NAME);

	Writer writer(directory);
	Bench bench;
	createMainImages(bench, writer);
	createSettingsImages(bench, writer);
	createSlotImages(bench, writer);
	createExerciseImages(bench, writer);
	createExerciseStatisticsImage(writer);
	createReadmeExerciseImages(bench, writer);
	createHiHatImages(bench, writer);
	createSessionImage(bench, writer);
	createSongImage(bench, writer);
	createCareersImages(bench, writer);
	createSongsImages(bench, writer);
	createPlayersImages(bench, writer);
	createMixerImages(bench, writer);
	return writer.isOk();
}
