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

#include <QtCore/QElapsedTimer>
#include <QtCore/QPointer>
#include <QtCore/QStringList>
#include <QtCore/QTimer>
#include <QtCore/QVariantMap>
#include <QtWidgets/QWidget>

#include "SongTempo.h"
#include "TapTempo.h"

struct ClickPattern;
class ClickPatternWidget;
class Metronome;
class MetronomeSoundsDlg;
struct MetronomeSounds;
class QCheckBox;
class QComboBox;
class QLabel;
class QPushButton;
class QDoubleSpinBox;
class QLineEdit;
class QScrollArea;
class QSlider;
class QSpinBox;
struct Rhythm;

/**
 * Controls of the metronome.
 */
class MetronomeWidget : public QWidget
{
	Q_OBJECT

signals:
	void signalRhythmChanged(const Rhythm&);
	void signalSoundsChanged(const MetronomeSounds&);
	void signalPatternsChanged(const QVariantMap&);
	void signalTapOptionsChanged(bool bExact, int pause);
	void signalOptionsChanged(int delay, bool bStopWithDrums);
	void signalAverageRequested(); ///< To compute the sound delay, see addDelay()
	void signalLearnRequested(); ///< The assistant which finds the sound delay
	void signalSongClicked(const QString& name); ///< The last song played in YARG
	void signalClockChanged(const QString& deviceName); ///< Empty if the midi clock is not used

public:
	MetronomeWidget(Metronome* pMetronome, QWidget* pParent);
	virtual ~MetronomeWidget();

	/// Patterns changed by the user, for each time signature. No signal is emitted
	void setPatterns(const QVariantMap& patterns);

	/// @return Pattern chosen by the user for this time signature, empty for the default one
	QString getPattern(int beatCount, int beatUnit) const;

	/// Same thing as the user in all the controls. An empty pattern keeps the one of this time signature
	void setRhythm(const Rhythm& rhythm);
	void setSounds(const MetronomeSounds& sounds);

	/**
	 * An exercise uses the metronome: its tempo and its time signature are displayed, and the user can't change them. The clicks, the volume
	 * and the sounds are still the ones of the user. No signal is emitted.
	 * @param pRhythm Null when the exercise is finished: the tempo of the user comes back
	 */
	void showExercise(const Rhythm* pRhythm);
	bool isExercise() const {return _bExercise;}

	/// @return What is displayed, not the choice of the user during an exercise
	Rhythm readRhythm() const;
	void useSong() {onUseSong();}	///< Its rhythm must be valid
	void showSounds() {onSounds();}

	/// No signal is emitted
	void setClockDevices(const QStringList& deviceNames, const QString& current);

	/// Why the clock can't be received, empty if there is no error
	void setClockError(const QString& error);

	/// Name of the song which starts in the game, can be empty
	void setSongName(const QString& name);

	/// Its tempo, only used by the metronome when the user asks it. Not valid when a song starts
	void setSongRhythm(const SongRhythm& rhythm);
	const QString& getSongName() const {return _songName;}
	const SongRhythm& getSongRhythm() const {return _songRhythm;}

	/// @param state false if the hits on the drum kit are not received
	void setPadsAvailable(bool state);

	/**
	 * The pads are only used after a click on Tap, until the end of the taps: playing does not change the tempo.
	 * @param time In ms, not the same clock as the other taps
	 */
	void onPadHit(int time);

	/// The wheel never changes a value
	virtual bool eventFilter(QObject* pObject, QEvent* pEvent);

	/// @param bExact true to use the average, false to use the nearest whole number. No signal is emitted
	void setTapOptions(bool bExact, int pause);

	/**
	 * No signal is emitted.
	 * @param delay In ms, see Settings::getMetronomeDelay()
	 * @param bStopWithDrums See Settings::isMetronomeStopped()
	 */
	void setOptions(int delay, bool bStopWithDrums);

	/// Add the average of the user to the sound delay
	void addDelay(int average);

	/// Displayed near the button of the sound delay
	void showDelayMessage(const QString& text);

private slots:
	void onChanged();
	void onTap();
	void onTapReset();
	void onTapOptions();
	void onRunning(bool state);
	void onTempo(double tempo);
	void updateClockState();
	void onSignatureChanged();
	void onPatternChanged();
	void onPatternText();
	void onDivision();
	void onDefaultPattern();
	void onSounds();
	void onUseSong();

private:
	Rhythm readUserRhythm() const;
	void showRhythm(const Rhythm& rhythm);
	void showPattern();
	void showTempo();
	void showSong();
	void showMuting();
	void updatePatternHeight();
	void addTap(double time, bool bPad);
	void showTaps();
	void useTaps();
	void setPattern(const ClickPattern& pattern);

private:
	Metronome*			_pMetronome;
	QPushButton*		_pButtonPlay;
	QDoubleSpinBox*		_pSpinBoxBpm;
	QSlider*			_pSliderBpm;	///< Only the usual tempos
	QPushButton*		_pButtonSlower;
	QPushButton*		_pButtonFaster;
	QComboBox*			_pComboBoxBasis;
	QSpinBox*			_pSpinBoxBeatCount;
	QComboBox*			_pComboBoxBeatUnit;
	QComboBox*			_pComboBoxDivision;	///< Of all the beats
	QLineEdit*			_pLineEditPattern;
	QScrollArea*		_pPatternArea;
	ClickPatternWidget*	_pPattern;
	QVariantMap			_patterns;
	bool				_bCompound;		///< Last time signature
	bool				_bExercise;
	std::unique_ptr<Rhythm> _pUserRhythm;	///< Tempo and time signature of the user during an exercise
	QCheckBox*			_pCheckBoxSound;
	QLabel*				_pLabelVolume;
	QComboBox*			_pComboBoxMuting;
	QSpinBox*			_pSpinBoxPlayed;
	QSpinBox*			_pSpinBoxMuted;
	QSpinBox*			_pSpinBoxPercent;
	QSpinBox*			_pSpinBoxDelay;
	QPushButton*		_pButtonDelay;
	QPushButton*		_pButtonLearnDelay;
	QCheckBox*			_pCheckBoxStop;
	QPointer<MetronomeSoundsDlg> _pSoundsDlg;
	QSlider*			_pSliderVolume;
	QPushButton*		_pButtonTap;
	QComboBox*			_pComboBoxClock;
	QLabel*				_pLabelClock;
	QString				_clockError;
	QLabel*				_pLabelSongTitle;
	QLabel*				_pLabelSong;
	QPushButton*		_pButtonSong;
	QString				_songName;
	QString				_nextSongName;	///< Its tempo is not known yet
	SongRhythm			_songRhythm;
	double				_tempo;			///< Of the midi clock, 0 if nothing is received
	QElapsedTimer		_tapTimer;
	TapTempo			_tapTempo;
	bool				_bPadsAvailable;
	bool				_bPadTaps;		///< The current taps are hits on the drum kit
	QTimer				_padTimer;		///< End of the taps
	bool				_bListeningPads;
	bool				_bCurrentSong;	///< The tempo displayed is the one of the current song
	QLabel*				_pLabelTapHint;	///< Before the second tap
	QWidget*			_pTapPanel;		///< Only visible after a tap
	QLabel*				_pLabelTaps;
	QPushButton*		_pButtonAverage;
	QPushButton*		_pButtonWhole;
	QComboBox*			_pComboBoxPause;
};
