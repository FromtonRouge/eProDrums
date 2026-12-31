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

#include "DrumKitMidiMap.h"

#include "ui_SettingsDlg.h"

#include <boost/filesystem.hpp>
#include <boost/scoped_ptr.hpp>

#include "HitHistory.h"
#include "TriggerConfig.h"

#include <vector>

// Forward declarations
class DrumKitItemModel;
class DrumKitItemDelegate;
class HitHistoryItemModel;
class Metronome;
class TriggerItemDelegate;
class TriggerItemModel;
class QCheckBox;
class QLabel;
class QTimer;
class Settings;
class MidiMessage;

/**
 * Settings dialog.
 */
class SettingsDlg : public QDialog, private Ui::SettingsDlg
{
	Q_OBJECT

public:
	enum SettingIndex
	{
		SETTING_TRIGGERS,
		SETTING_DRUM_KIT,
		SETTING_CURVE,
		SETTING_SLOTS,
		SETTING_YARG,
		SETTING_PLAYERS,
		SETTING_ASSISTANT
	};

signals:
	void onMidiIn(const MidiMessage&);

	/// See MidiEngine::signalBeat
	void onBeat(int time, int type, int source);

	/// The answer is setBeatOffset() or showBeatOffsetMessage()
	void signalBeatOffsetRequested();

	/// The user has changed the page of the assistant: it is applied at once, see setAssistant()
	void signalAssistant(bool bEnabled, bool bDirect);

public:
	SettingsDlg(Settings* pSettings, HitHistory* pHitHistory, QWidget* pParent=NULL);
	virtual ~SettingsDlg();

	/**
	 * Select the trigger of a hit and show this hit. The dialog must be visible.
	 */
	void showHit(const HitHistory::Hit& hit);

	void showPage(SettingIndex page);

	/// The page needs the songs and the exercises: it is empty without it
	void setPlayersPage(QWidget* pPage);

	/// @param address Empty if the server is stopped
	/// @param bDirect The assistant can change the settings without asking
	void setAssistant(const QString& address, bool bDirect, const QString& error=QString());

	/// Used to learn the double hits
	void setMetronome(Metronome* pMetronome) {_pMetronome = pMetronome;}

	/// Computed from the hits of the user
	void setBeatOffset(int offset);

	/// Under the button which computes the offset
	void showBeatOffsetMessage(const QString& text);

	/// false: the drum kit is not started, its hits are not received
	void setHitsReceived(bool state) {_bHitsReceived = state;}

	virtual void accept();
	virtual void reject();

	/// The wheel never changes the offset of the beats

public slots:
	void forwardMidiIn(const MidiMessage& msg);

private Q_SLOTS:

	void on_treeWidget_itemSelectionChanged();
	void on_stackedWidget_currentChanged(int);
	void on_pushButtonOpenTriggers_clicked(bool checked=false);
	void on_pushButtonSaveTriggers_clicked(bool checked=false);
	void on_pushButtonSaveTriggersAs_clicked(bool checked=false);
	void on_pushButtonSetupNotes_clicked(bool checked=false);
	void on_pushButtonClearNotes_clicked(bool checked=false);
	void on_checkBoxSelectedTrigger_toggled(bool checked);
	void on_pushButtonLearn_clicked(bool checked=false);
	void on_pushButtonLearnMinimum_clicked(bool checked=false);
	void on_pushButtonLoadHits_clicked(bool checked=false);
	void on_pushButtonSaveHits_clicked(bool checked=false);
	void on_pushButtonClearHits_clicked(bool checked=false);
	void onTriggersChanged();
	void onHitClicked(int row);
	void updateHits();
	void on_pushButtonOpen_clicked(bool checked=false);
	void on_pushButtonSave_clicked(bool checked=false);
	void on_pushButtonSaveAs_clicked(bool checked=false);
	void updateSaveButtons();
	void on_spinBoxRefreshPeriod_valueChanged(int value);
	void on_spinBoxCurveWindowLength_valueChanged(int value);
	void on_comboBoxScrolling_activated(int index);
	void on_keySequenceEditNextSlot_keySequenceChanged(const QKeySequence& shortcut);
	void on_keySequenceEditPreviousSlot_keySequenceChanged(const QKeySequence& shortcut);
	void on_lineEditYargDir_textChanged(const QString& text);
	void on_pushButtonBrowseYargDir_clicked(bool checked=false);
	void on_spinBoxBeatOffset_valueChanged(int value);
	void on_pushButtonBeatOffset_clicked(bool checked=false);
	void on_checkBoxSongRhythms_clicked(bool state);
	void on_checkBoxSongSections_clicked(bool state);
	void on_checkBoxSongTab_clicked(bool state);
	void checkYargDir();
	void on_radioButtonRightHanded_toggled(bool checked);
	void on_radioButtonLeftHanded_toggled(bool checked);
	void on_radioButtonCustom_toggled(bool checked);

private:
	void createAssistantPage();
	QCheckBox*	_pCheckBoxAssistant;
	QCheckBox*	_pCheckBoxDirect;
	QWidget*	_pAddress;
	QLabel*		_pLabelAddress;
	QLabel*		_pLabelAssistantError;

private:

	void selectDescription(size_t id);
	void openDrumKit(const QString& filePath);
	TriggerConfig getTriggerConfig() const;
	unsigned short getControlCC() const; ///< DrumKitMidiMap::NO_HIHAT_CONTROL if the pedal has no controller
	void setTriggerConfig(const TriggerConfig& triggerConfig);
	void setTriggersFile(const QString& filePath);
	bool isTriggerConfigModified() const;
	bool confirmTriggersSaved();
	bool openTriggers(const QString& filePath);
	bool saveTriggers(const QString& filePath);
	QByteArray getDrumKitXml() const;
	void saveDrumKit(const QString& filePath);
	void onKitDefined(DrumKitMidiMap* pDrumKit, const boost::filesystem::path& pathConfig);
	void onDrumKitLoaded(DrumKitMidiMap* pDrumKit, const boost::filesystem::path& pathConfig = boost::filesystem::path());

private:
	Settings*								_pSettings;
	boost::scoped_ptr<DrumKitItemModel>		_pDrumKitItemModel;
	boost::scoped_ptr<DrumKitItemDelegate>	_pDrumKitItemDelegate;
	HitHistory*								_pHitHistory;
	Metronome*								_pMetronome;	///< Can be NULL
	bool									_bHitsReceived;
	boost::scoped_ptr<TriggerItemModel>		_pTriggerItemModel;
	boost::scoped_ptr<TriggerItemDelegate>	_pTriggerItemDelegate;
	boost::scoped_ptr<HitHistoryItemModel>	_pHitHistoryItemModel;
	QTimer*									_pTimerHits;
	QTimer*									_pTimerYargDir;
	int										_yargDirCheck;	///< Number of the last check, the older ones are ignored
	QString									_triggersFile;		///< Used by the engine only after accept()
	QByteArray								_savedTriggers;		///< To know if the triggers are modified
	QByteArray								_savedDrumKit;		///< Same thing for the drum kit mapping
	bool									_bNewHits;			///< The hits have changed since the last updateHits()
	bool									_bListAtEnd;		///< The last hit of the list is visible
	bool									_bKitApplied;		///< Some changes are already used by the engine
	boost::signals2::connection				_connectionToSettings;
};
