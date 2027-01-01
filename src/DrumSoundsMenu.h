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
#pragma once

#include "Songs.h"

#include <QtWidgets/QMenu>

#include <functional>
#include <memory>

class DrumSamples;

/**
 * Sounds of the drums that eProDrums plays with a score. They are the same ones as in the exercises for YARG.
 */
class DrumSoundsMenu : public QMenu
{
	Q_OBJECT

signals:
	void signalLoaded(); ///< See getSounds()

public:
	/// @param getSongs Can return null: there are only the simple sounds
	DrumSoundsMenu(const std::function<Songs*()>& getSongs, QWidget* pParent);
	virtual ~DrumSoundsMenu();

	/**
	 * Reads the sounds in another thread if they have changed, then signalLoaded() is sent.
	 * @param bRetry The user asks for them: also a plugin which has failed, it can need a long time
	 */
	void load(bool bRetry=false);

	const Songs::ExerciseSounds& getSounds() const {return _sounds;}

	/// The sounds chosen by the user are not found: this sentence tells which ones are heard. Empty if there is nothing to tell
	QString getWarning() const;

	/// @param sounds See Songs::setExerciseSounds()
	void setSounds(const QString& sounds);

private:
	void update();
	void choose(bool bFolder);
	QString getKey() const;

private:
	std::function<Songs*()>	_getSongs;
	Songs::ExerciseSounds	_sounds;	///< pSamples is null until the first ones are read
	QString					_key;		///< What was read
	int						_run;
	bool					_bLoading = false;
	QAction*				_pActionState;
	QAction*				_pActionYarg;
	QAction*				_pActionSimple;
	QAction*				_pActionFolder;
	QAction*				_pActionFile;
	QAction*				_pActionPlugin;
	QAction*				_pActionFill;
	QAction*				_pActionShowYarg;
};
