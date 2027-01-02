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

#include "Metronome.h"
#include "DrumKitMidiMap.h"

#include <QtCore/QSettings>
#include <QtCore/QString>
#include <QtGui/QKeySequence>

#include <boost/filesystem.hpp>
#include <boost/signals2.hpp>

#include <string>

/**
 * Contains and manage all settings.
 */
class Settings
{
public:
	/**
	 * Shortcuts working inside the game.
	 */
	enum SlotShortcut
	{
		SHORTCUT_NEXT_SLOT,
		SHORTCUT_PREVIOUS_SLOT,
		SHORTCUT_COUNT
	};

public:
	typedef boost::signals2::signal<void (DrumKitMidiMap*, const boost::filesystem::path&)> SignalKitDefined;
	typedef boost::signals2::signal<void (int)> SignalRedrawPeriodChanged;
	typedef boost::signals2::signal<void (int)> SignalCurveWindowLengthChanged;
	typedef boost::signals2::signal<void (bool)> SignalContinuousScrollingChanged;
	typedef boost::signals2::signal<void (int)> SignalBeatOffsetChanged;
	typedef boost::signals2::signal<void (int)> SignalMetronomeDelayChanged;
	typedef boost::signals2::signal<void (bool)> SignalSongDisplayChanged;
	typedef boost::signals2::signal<QString (SlotShortcut)> SignalSlotShortcutChanged; ///< Returns an error message

public:	// public signals for convenience
	SignalKitDefined				signalKitDefined;
	SignalRedrawPeriodChanged		signalRedrawPeriodChanged;
	SignalCurveWindowLengthChanged	signalCurveWindowLengthChanged;
	SignalContinuousScrollingChanged	signalContinuousScrollingChanged;
	SignalBeatOffsetChanged			signalBeatOffsetChanged;
	SignalMetronomeDelayChanged		signalMetronomeDelayChanged;
	SignalSongDisplayChanged		signalSongRhythmsChanged;
	SignalSongDisplayChanged		signalSongSectionsChanged;
	SignalSlotShortcutChanged		signalSlotShortcutChanged;

public:
	Settings();
	virtual ~Settings();

	QSettings* getQSettings() {return &_qSettings;}

public:
	boost::filesystem::path getUserSettingsFile() const;
	void setUserSettingsFile(const std::string& szPadConfigFile);

	boost::filesystem::path getDrumKitConfigPath() const;
	void setDrumKitConfigFile(const std::string& szDrumKitConfigFile);

	/**
	 * Triggers of the current physical drum kit.
	 * @return empty string if the triggers have never been saved
	 */
	QString getTriggersConfigFile() const;
	void setTriggersConfigFile(const QString& filePath);
	QString getSessionDir() const;
	void setSessionDir(const QString& dir);

	/**
	 * Folder of the sessions recorded automatically.
	 */
	QString getRecordingDir() const;
	void setRecordingDir(const QString& dir);

	/**
	 * Folder of the last opened session, by default the one of the automatic recordings.
	 */
	QString getOpenedSessionDir() const;
	void setOpenedSessionDir(const QString& dir);

	/**
	 * Folder of the saved data of YARG, empty to use the default one.
	 */
	QString getYargDir() const;
	void setYargDir(const QString& dir);

	/**
	 * Added to the time of the beats of YARG in the graph, in ms.
	 */
	/// Graph with one lane for each pad
	bool isGraphLanes() const;
	void setGraphLanes(bool state);

	/// Keys of the lanes from the top, empty for the default order
	QStringList getGraphLaneOrder() const;
	void setGraphLaneOrder(const QStringList& keys);

	/// Curves and grid displayed when eProDrums was closed, one character for each bit of UserSettings::CurveVisibility.
	/// Empty if they were never changed
	QString getGraphCurves() const;
	void setGraphCurves(const QString& bits);

	/// Pads over the graph
	bool isGraphPads() const;
	void setGraphPads(bool state);

	int getBeatOffset() const;
	void setBeatOffset(int offset);

	/// Tempo and time signature of the song, displayed in the graph
	bool isSongRhythms() const;
	void setSongRhythms(bool state);

	/// Verses and choruses of the song, displayed in the graph
	bool isSongSections() const;
	void setSongSections(bool state);

	/// At the end of a song of YARG, the tab Song comes in front of the other ones
	bool isSongTabShown() const;
	void setSongTabShown(bool state);

	Rhythm getMetronomeRhythm() const;
	void setMetronomeRhythm(const Rhythm& rhythm);

	MetronomeSounds getMetronomeSounds() const;
	void setMetronomeSounds(const MetronomeSounds& sounds);

	/// Patterns changed by the user, see MetronomeWidget::getPatternKey()
	QVariantMap getMetronomePatterns() const;
	void setMetronomePatterns(const QVariantMap& patterns);

	/// Time in ms added to the clicks in the graph and in the timing: the sound card plays them later
	int getMetronomeDelay() const;
	void setMetronomeDelay(int delay);

	/// The metronome stops when the midi engine stops
	bool isMetronomeStopped() const;
	void setMetronomeStopped(bool state);

	/// See MetronomeWidget::setTapOptions()
	bool isMetronomeTapExact() const;
	int getMetronomeTapPause() const;
	void setMetronomeTapOptions(bool bExact, int pause);

	/// Midi device that gives the tempo, empty if the metronome uses its own one
	QString getMetronomeClock() const;
	void setMetronomeClock(const QString& deviceName);

public:
	std::string getMidiIn() const;
	void setMidiIn(const std::string& szMidiIn);

	std::string getMidiOut() const;
	void setMidiOut(const std::string& szMidiOut);

	int getLastSelectedSlotIndex() const;
	void setLastSelectedSlotIndex(int index);

	QKeySequence getSlotShortcut(SlotShortcut id) const;

	/**
	 * @return error message if the shortcut can't be used, it is saved anyway
	 */
	QString setSlotShortcut(SlotShortcut id, const QKeySequence& shortcut);

	DrumKitMidiMap* getDrumKitMidiMap() {return &_drumKitMidiMap;}
	void setDrumKitMidiMap(const DrumKitMidiMap& drumKitMidiMap);

	/// Hand of the current player, kept when the same file is read again: it can have the one of another player
	void setHand(int hand);

	/// Same thing, and signalKitDefined is emitted if the hand is another one
	void changeHand(int hand);

	/// During signalKitDefined: only the hand has changed, the window of the settings keeps its changes of the drum kit
	bool isHandChange() const {return _bHandChange;}

	int getRedrawPeriod() const;
	void setRedrawPeriod(int periodInMs);

	int getCurveWindowLength() const;
	void setCurveWindowLength(int value);

	/// The latest hit stays on the right of the graph, otherwise the graph is filled page by page
	bool isContinuousScrolling() const;
	void setContinuousScrolling(bool state);

	/// The errors are shown to the user
	void saveDrumKitMidiMap(const boost::filesystem::path& pathConfig);
	/// @return Error message, empty if the file is written
	QString writeDrumKitMidiMap(const boost::filesystem::path& pathConfig);
	void loadDrumKitMidiMap(const boost::filesystem::path& pathConfig);
	void reloadDrumKitMidiMap();

private:
	void onDrumKitLoaded(const boost::filesystem::path& pathConfig);

private:
	QSettings					_qSettings;				///< Core settings.
	DrumKitMidiMap				_drumKitMidiMap;		///< DrumKitMidiMap midi settings.
	int							_hand;					///< See setHand(), -1 for the one of the file
	bool						_bHandChange;
};
