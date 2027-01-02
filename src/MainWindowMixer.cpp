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
#include "MainWindow.h"

#include "DrumKitMidiMap.h"
#include "Exercises.h"
#include "ExportVisit.h"
#include "Metronome.h"
#include "MetronomeWidget.h"
#include "MixerWidget.h"
#include "PluginSounds.h"
#include "Settings.h"
#include "Songs.h"
#include "SoundMixer.h"
#include "SoundProgram.h"
#include "YargListener.h"

#include <QtCore/QTimer>
#include <QtGui/QGuiApplication>
#include <QtWidgets/QScrollArea>

#include <algorithm>
#include <cmath>

/**
 * Tab Mixer: volume and output of all the sounds, plugin played by the hits.
 */
void MainWindow::createMixerTab()
{
	QSettings* pSettings = _pSettings->getQSettings();
	_pSoundMixer = new SoundMixer(pSettings, this);
	_pSoundProgram = new SoundProgram(pSettings, _pSoundMixer, this);

	// The same volumes as in the other tabs
	const auto changeRhythm = [this](const std::function<void(Rhythm&)>& change)
	{
		Rhythm rhythm = _pMetronome->getUserRhythm();
		change(rhythm);
		_pMetronomeWidget->setRhythm(rhythm);
	};
	_pSoundMixer->share(SoundMixer::CLICK, SoundMixer::Shared{
		[this]() {return _pMetronome->getUserRhythm().volume;}, [changeRhythm](int volume) {changeRhythm([volume](Rhythm& rRhythm) {rRhythm.volume = volume<=SoundMixer::MIN_VOLUME ? int(Rhythm::MIN_VOLUME) : volume;});},
		[this]() {return !_pMetronome->getUserRhythm().bSound;}, [changeRhythm](bool state) {changeRhythm([state](Rhythm& rRhythm) {rRhythm.bSound = !state;});}});
	connect(_pMetronome, &Metronome::signalRhythmChanged, _pSoundMixer, [this]() {_pSoundMixer->notify(SoundMixer::CLICK);});
	_pExercises->setMixer(_pSoundMixer);
	_pSongs->setPluginSounds([this]() {return PluginSounds::get(*_pSoundProgram);}); // The exercises can have the same drum kit
	const std::shared_ptr<const SoundMixer::Levels> pLevels = _pSoundMixer->getLevels();
	_pMetronome->setPair([pLevels]() {return pLevels->pairs[SoundMixer::CLICK].load();});
	_pMetronome->setFilter([pLevels](float* pSamples, int count)
	{
		const float gain = pLevels->gains[SoundMixer::CLICK];
		float peak = 0;
		for (int i=0; i<count; ++i)
		{
			pSamples[i] *= gain;
			peak = std::max(peak, std::abs(pSamples[i]));
		}
		pLevels->addPeak(SoundMixer::CLICK, peak);
	});
	connect(_pSoundMixer, &SoundMixer::signalChanged, _pMetronome, [this]() {_pMetronome->setSoundForced(_pSoundMixer->isForced(SoundMixer::CLICK));});

	_pMixerWidget = new MixerWidget(_pSoundMixer, _pSoundProgram, this);
	delete dockWidgetMixer->widget();
	QScrollArea* pScroll = new QScrollArea(dockWidgetMixer);
	pScroll->setFrameShape(QFrame::NoFrame);
	pScroll->setWidgetResizable(true);
	pScroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
	pScroll->setWidget(_pMixerWidget);
	pScroll->setMinimumWidth(_pMixerWidget->minimumSizeHint().width()+style()->pixelMetric(QStyle::PM_ScrollBarExtent));
	_pMixerWidget->setArea(pScroll);
	dockWidgetMixer->setWidget(pScroll);

	// The hits, and when they are heard
	connect(&_midiEngine, &MidiEngine::signalKitMessage, _pSoundProgram, &SoundProgram::send);
	connect(_pSoundProgram, &SoundProgram::signalRouteChanged, _pMetronome, &Metronome::changeOutput);
	_pSettings->signalKitDefined.connect([this](DrumKitMidiMap* pKit, const boost::filesystem::path&) {_pSoundProgram->setTriggers(pKit->getTriggers());});
	const auto updateSituation = [this]()
	{
		_pSoundProgram->setSituation(_pExercises->getPlayer().isPlaying() ? SoundProgram::IN_EXERCISES : _pYargListener->isSongPlayed() ? SoundProgram::IN_YARG : SoundProgram::ELSEWHERE);
	};
	QTimer* pSongTimer = new QTimer(_pSoundProgram); // YARG can be closed during a song: no signal tells it
	pSongTimer->setInterval(1000);
	connect(pSongTimer, &QTimer::timeout, _pSoundProgram, updateSituation);
	connect(_pYargListener, &YargListener::signalSong, _pSoundProgram, [pSongTimer, updateSituation]() {updateSituation(); pSongTimer->start();});
	connect(_pYargListener, &YargListener::signalSongFinished, _pSoundProgram, updateSituation);
	connect(&_pExercises->getPlayer(), &ExercisePlayer::signalStateChanged, _pSoundProgram, updateSituation);

	// A drum kit chosen in the window of the plugin
	connect(qApp, &QGuiApplication::applicationStateChanged, _pSoundProgram, [this](Qt::ApplicationState state)
	{
		if (state==Qt::ApplicationActive)
		{
			_pSoundProgram->savePlugin();
		}
	});
	connect(_pSoundProgram, &SoundProgram::signalPluginSaved, _pExercises, &Exercises::onPluginSaved);

	if (!ExportVisit::isActive())
	{
		QTimer::singleShot(0, _pSoundProgram, &SoundProgram::start); // The window is shown first
	}
}
