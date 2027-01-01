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

#include "SoundLink.h"
#include "SoundMixer.h"

#include <QtWidgets/QWidget>

#include <array>

class OutputMeter;
class QComboBox;
class QLabel;
class QPushButton;
class QSlider;
class QTimer;
class QToolButton;
class SoundProgram;
class VolumeField;

/**
 * Tab Mixer: one line for each sound, the plugin played by the hits, the sound card.
 */
class MixerWidget : public QWidget
{
	Q_OBJECT

public:
	MixerWidget(SoundMixer* pMixer, SoundProgram* pProgram, QWidget* pParent=nullptr);

	/// The names of the outputs of the sound card. @param group The first choice is the output of this group, if it is not empty
	static void fillOutputs(QComboBox* pComboBox, const SoundProgram& program, const QString& group, int pair);

public slots:
	void openPluginSettings();
	void openSoundCard();

protected:
	void paintEvent(QPaintEvent* pEvent) override;
	bool eventFilter(QObject* pObject, QEvent* pEvent) override;

private:
	struct Line
	{
		QWidget*		pName = nullptr;
		QToolButton*	pMute = nullptr;
		QToolButton*	pSolo = nullptr;
		QWidget*		pLevel = nullptr;	///< The slider and the meter
		QSlider*		pSlider = nullptr;
		OutputMeter*	pMeter = nullptr;
		VolumeField*	pVolume = nullptr;
		QComboBox*		pOutput = nullptr;
	};

	void addLine(class QGridLayout* pLayout, int channel, int indent=0);
	void setVolume(int channel, int volume);
	void updateLine(int channel);
	void updateSolos();
	QToolButton* addGroup(class QGridLayout* pLayout, int group, const QString& toolTip);
	void openGroup(QToolButton* pButton, bool bOpen);
	void updateGroups();
	bool isShown(int channel) const;
	void updateOutputs();
	void updatePlugins();
	void updateState();
	void updateMeters();

private:
	SoundMixer*			_pMixer;
	SoundProgram*		_pProgram;
	std::array<Line, SoundMixer::CHANNEL_COUNT> _lines;
	QToolButton*		_pButtonDrums;		///< Shows the files of the drums
	QToolButton*		_pButtonBand;		///< Shows the other instruments
	QComboBox*			_pComboBoxPlugin;
	QPushButton*		_pButtonOpen;
	QPushButton*		_pButtonSettings;
	QLabel*				_pLabelError;
	QLabel*				_pLabelCard;
	std::array<QLabel*, SoundLink::PAIRS> _meterNames = {};
	std::array<OutputMeter*, SoundLink::PAIRS> _meters = {};
	QTimer*				_pMeterTimer;		///< Only active while the meters are seen
	int					_meterTicks;		///< Since the meters were painted
	bool				_bPluginsFound;
};
