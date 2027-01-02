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
#include "DrumSoundsMenu.h"
#include "DrumSamples.h"

#include <QtCore/QDateTime>
#include <QtCore/QFileInfo>
#include <QtGui/QActionGroup>
#include <QtWidgets/QFileDialog>

DrumSoundsMenu::DrumSoundsMenu(const std::function<Songs*()>& getSongs, QWidget* pParent): QMenu(pParent),
	_getSongs(getSongs),
	_run(0)
{
	setObjectName("menuDrumSounds");
	_pActionState = addAction(QString());
	_pActionState->setObjectName("actionSoundsState");
	_pActionState->setEnabled(false);
	addSeparator();
	QActionGroup* pGroup = new QActionGroup(this);
	const auto addChoice = [this, pGroup](const QString& text, const char* pName, const std::function<void()>& choose)
	{
		QAction* pAction = addAction(text, this, [this, choose]()
		{
			choose();
			update(); // Nothing is chosen: the checked one is still the right one
		});
		pAction->setObjectName(pName);
		pAction->setCheckable(true);
		pGroup->addAction(pAction);
		return pAction;
	};
	_pActionYarg = addChoice(tr("Drums of YARG"), "actionSoundsYarg", [this]() {setSounds(QString());});
	_pActionSimple = addChoice(tr("Simple Sounds"), "actionSoundsSimple", [this]() {setSounds(Songs::SIMPLE_SOUNDS);});
	_pActionFolder = addChoice(tr("My Sounds: a Folder with a File for Each Pad..."), "actionSoundsFolder", [this]() {choose(true);});
	_pActionFile = addChoice(tr("My Sounds: One File with a Hit Every 4 Seconds..."), "actionSoundsFile", [this]() {choose(false);});
	_pActionPlugin = addChoice(QString(), "actionSoundsPlugin", [this]() {setSounds(Songs::PLUGIN_SOUNDS);});
	addSeparator();
	_pActionFill = addAction(tr("Use the Drums of YARG for the Missing Pads"), this, [this]()
	{
		_getSongs()->setFilledWithYarg(true);
		load();
	});
	_pActionFill->setObjectName("actionSoundsFill");
	_pActionShowYarg = addAction(tr("Show Where YARG Is..."), this, [this]()
	{
		const QString directory = QFileDialog::getExistingDirectory(parentWidget(), tr("Folder of YARG, or of its sounds"), _getSongs()->getYargFolder());
		if (!directory.isEmpty())
		{
			_getSongs()->setYargFolder(directory);
			load();
		}
	});
	_pActionShowYarg->setObjectName("actionSoundsShowYarg");
	connect(this, &QMenu::aboutToShow, this, [this]()
	{
		load();
		update();
	});
	update();
}

DrumSoundsMenu::~DrumSoundsMenu()
{
}

QString DrumSoundsMenu::getKey() const
{
	const Songs* pSongs = _getSongs ? _getSongs() : nullptr;
	if (!pSongs)
	{
		return "simple";
	}
	const QString sounds = pSongs->getExerciseSounds();
	const QString time = sounds==Songs::PLUGIN_SOUNDS ? pSongs->getPluginSounds().key : sounds.isEmpty() || sounds==Songs::SIMPLE_SOUNDS ? QString() : QString::number(QFileInfo(sounds).lastModified().toMSecsSinceEpoch()); // A file was added
	return QStringList{sounds, time, pSongs->getYargFolder(), QString::number(pSongs->isFilledWithYarg())}.join('\n');
}

void DrumSoundsMenu::load(bool bRetry)
{
	const QString key = getKey();
	const bool bFailedPlugin = !_sounds.bFound && _sounds.source==Songs::ExerciseSounds::PLUGIN;
	if (key==_key && (_bLoading || _sounds.bFound || (bFailedPlugin && !bRetry))) // They are being read, or they are there. YARG can be installed since the last time
	{
		return;
	}
	_key = key;
	_bLoading = true;
	const int run = ++_run;
	const auto onLoaded = [this, run](const Songs::ExerciseSounds& sounds)
	{
		if (run==_run)
		{
			_bLoading = false;
			_sounds = sounds;
			update();
			emit signalLoaded();
		}
	};
	Songs* pSongs = _getSongs ? _getSongs() : nullptr;
	if (pSongs)
	{
		pSongs->loadSounds(this, onLoaded);
	}
	else
	{
		onLoaded(Songs::readSounds(Songs::SoundsSource{Songs::SIMPLE_SOUNDS, QString(), false, PluginSounds()}));
	}
}

void DrumSoundsMenu::setSounds(const QString& sounds)
{
	if (Songs* pSongs = _getSongs ? _getSongs() : nullptr)
	{
		pSongs->setExerciseSounds(sounds);
		pSongs->setFilledWithYarg(false);
		_key.clear(); // The user has chosen the same ones again: their files have changed
		load();
	}
}

void DrumSoundsMenu::choose(bool bFolder)
{
	const QString sounds = _getSongs()->getExerciseSounds();
	const QString previous = sounds==Songs::SIMPLE_SOUNDS || sounds==Songs::PLUGIN_SOUNDS ? QString() : sounds;
	const QString path = bFolder ? QFileDialog::getExistingDirectory(parentWidget(), tr("Drum sounds"), previous)
		: QFileDialog::getOpenFileName(parentWidget(), tr("Drum sounds"), previous, tr("Sounds (*.wav *.flac *.mp3 *.opus)"));
	if (!path.isEmpty())
	{
		setSounds(path);
	}
}

QString DrumSoundsMenu::getWarning() const
{
	return _sounds.pSamples && !_sounds.bFound ? tr("%1 You hear the simple sounds.").arg(_sounds.getText()) : QString();
}

void DrumSoundsMenu::update()
{
	const Songs* pSongs = _getSongs ? _getSongs() : nullptr;
	const QString sounds = pSongs ? pSongs->getExerciseSounds() : QString(Songs::SIMPLE_SOUNDS);
	const bool bPlugin = sounds==Songs::PLUGIN_SOUNDS;
	const bool bUser = !sounds.isEmpty() && sounds!=Songs::SIMPLE_SOUNDS && !bPlugin;
	const bool bFolder = QFileInfo(sounds).isDir();
	_pActionYarg->setChecked(sounds.isEmpty());
	_pActionSimple->setChecked(sounds==Songs::SIMPLE_SOUNDS);
	_pActionPlugin->setChecked(bPlugin);
	const QString plugin = pSongs ? pSongs->getPluginSounds().name : QString();
	_pActionPlugin->setText(plugin.isEmpty() ? tr("Drum Plugin of the Mixer Tab") : tr("Drum Kit of %1").arg(QString(plugin).replace("&", "&&")));
	_pActionPlugin->setEnabled(!plugin.isEmpty());
	_pActionPlugin->setVisible(!plugin.isEmpty() || bPlugin);
	_pActionFolder->setChecked(bUser && bFolder);
	_pActionFile->setChecked(bUser && !bFolder);
	for (QAction* pAction : {_pActionYarg, _pActionFolder, _pActionFile}) {pAction->setEnabled(pSongs);}
	const QString text = !_sounds.pSamples || getKey()!=_key ? (bPlugin ? tr("%1 plays each pad once: some seconds the first time...").arg(plugin) : tr("The sounds are being read...")) : !_sounds.bFound ? getWarning() : _sounds.getText();
	_pActionState->setText(QString(text).replace("&", "&&"));
	_pActionFill->setVisible(pSongs && _sounds.pSamples && _sounds.bFound && _sounds.canBeFilled() && !_sounds.missing.isEmpty() && !pSongs->isFilledWithYarg());
	_pActionShowYarg->setVisible(pSongs && _sounds.pSamples && !_sounds.bFound && _sounds.source==Songs::ExerciseSounds::YARG);
}
