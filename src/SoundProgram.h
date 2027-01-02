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

#include "AudioOutput.h"
#include "KitNotes.h"
#include "SoundLink.h"

#include <QtCore/QJsonObject>
#include <QtCore/QList>
#include <QtCore/QObject>
#include <QtCore/QProcess>
#include <QtCore/QString>
#include <QtCore/QStringList>
#include <QtCore/QTimer>

#include <array>
#include <functional>
#include <memory>

class LinkWriter;
class QLocalServer;
class QLocalSocket;
class QSettings;
class SoundMixer;

/**
 * Plays the hits with a plugin, and everything else on the sound card of the user. It is another program (see the folder
 * "sound"): a plugin or a driver can't block the hits nor stop eProDrums. It only runs if the user has chosen a
 * plugin or a sound card. Otherwise nothing changes: eProDrums plays its sounds on the default sound card.
 */
class SoundProgram : public QObject
{
	Q_OBJECT

signals:
	/// See getState()
	void signalChanged();

	/// The sounds of eProDrums must be played by something else: AudioOutput::create() gives the new one
	void signalRouteChanged();
	void signalPluginsChanged();
	void signalDevicesChanged();

	/// See savePlugin()
	void signalPluginSaved();

public:
	struct Plugin
	{
		QString	path;
		QString	id;
		QString	name;
		QString	vendor;

		bool isEmpty() const {return path.isEmpty();}
		bool operator==(const Plugin& other) const {return path==other.path && id==other.id;}
	};

	struct Card
	{
		bool	bAsio = false;
		QString	device;		///< Empty for the default one

		bool isDefault() const {return !bAsio && device.isEmpty();}
		bool operator==(const Card& other) const {return bAsio==other.bAsio && device==other.device;}
	};

	/// For the display
	struct State
	{
		bool	bRunning = false;	///< The sound card is open
		bool	bPluginReady = false;
		int		rate = 0;
		int		channelCount = 0;
		int		blockSize = 0;
		double	latency = 0;		///< In ms, from a hit received by eProDrums to its sound
		QString	error;				///< Empty if everything is right
	};

	/// What the user does, to choose when the plugin is heard
	enum Situation
	{
		IN_YARG,
		IN_EXERCISES,
		ELSEWHERE,
		SITUATION_COUNT
	};

	/// @param pMixer Must live longer
	SoundProgram(QSettings* pSettings, SoundMixer* pMixer, QObject* pParent=nullptr);
	~SoundProgram() override;

	/// Starts the program if the user needs it. Nothing is done before
	void start();

	/// @return false on the systems without this program
	static bool isSupported() {return !programPath().isEmpty();}

	const Plugin& getPlugin() const {return _plugin;}
	void setPlugin(const Plugin& plugin);
	const Card& getCard() const {return _card;}
	void setCard(const Card& card);
	const State& getState() const {return _state;}

	/// Stereo outputs of the sound card, the last time that it was open
	int getPairCount() const {return _pairCount;}

	/// Given by the user, can be empty
	QString getOutputName(int pair) const;
	void setOutputName(int pair, const QString& name);

	/// "3-4 Speakers"
	QString getOutputText(int pair) const;

	/// Runs even if nothing is chosen: a window shows the sound card
	void setNeeded(bool state);

	KitNotes::Mode getNoteMode() const {return _noteMode;}
	const QMap<int, int>& getCustomNotes() const {return _customNotes;}
	void setNotes(KitNotes::Mode mode, const QMap<int, int>& custom);
	void setTriggers(const Trigger::List& triggers);
	const Trigger::List& getTriggers() const {return _triggers;}

	bool isHeard(Situation situation) const {return _heard[situation];}
	void setHeard(Situation situation, bool state);
	void setSituation(Situation situation);
	Situation getSituation() const {return _situation;}

	/// See MidiEngine::signalKitMessage()
	void send(int status, int data1, int data2, qint64 time);

	/// Loudest samples since the last call, of each channel of the sound card. More than 1 is too loud. The one of the plugin goes to the mixer
	typedef std::array<float, SoundLink::CHANNELS> Peaks;
	Peaks takePeaks();

	/// Loudest sample of a stereo output since resetLoudest(), up to the last call of takePeaks(). The mixer is also reset
	float getLoudest(int pair) const {return _loudest[size_t(pair)];}
	void resetLoudest();

	/// Loudest sound of the plugin since the last call, 0 if it is silent
	float takePeak();

	void showPluginWindow();

	/// The user comes back from the window of the plugin, which can stay open: the drum kit chosen there is the one of the exercises
	void savePlugin();
	void showCardPanel();
	void playTest(int pair);

	/// Plugins of this computer: only the instruments. They are read little by little, see signalPluginsChanged()
	const QList<Plugin>& getPlugins() const {return _plugins;}
	/// @param bRetry Also the files which were not read the last time: crash, missing library...
	void findPlugins(bool bRetry=false);
	bool isSearching() const {return _pInspection!=nullptr || !_filesToInspect.isEmpty();}

	/// See signalDevicesChanged()
	const QStringList& getDevices(bool bAsio) const {return bAsio ? _asioDevices : _windowsDevices;}
	void findDevices();

	/// File with what the user has changed in this plugin
	static QString getStatePath(const Plugin& plugin);

	/// Where the sound program is, and where the plugins are searched: only changed by the tests
	static std::function<QString()> programPath;
	static std::function<QStringList()> pluginDirectories;
	static std::function<QString()> stateDirectory;

private slots:
	void onConnection();
	void onReadyRead();
	void onDisconnected();

private:
	bool isWanted() const;
	QString getNamesKey() const;
	void update();				///< Starts, stops or changes the program
	void startProgram();
	void stopProgram();
	void order(const QString& name, QJsonObject values=QJsonObject());
	void openCard();
	void updateKit();
	void updateNotes();
	void setRoute(bool state);
	void setError(const QString& error);
	void inspectNext();
	void addPlugins(const QString& path, const QJsonObject& description);

private:
	QSettings*						_pSettings;
	SoundMixer*						_pMixer;
	Plugin							_plugin;
	Card							_card;
	State							_state;
	bool							_bPluginShown = false;	///< Its window was opened since the last savePlugin(), or it is still open
	QString							_pluginError;	///< Shown until the plugin is ready, even if the sound card is opened again
	KitNotes						_notes;
	KitNotes::Mode					_noteMode;
	QMap<int, int>					_customNotes;
	QMap<int, int>					_controllers;	///< Last positions of the pedal...: a plugin which has just started does not know them
	Trigger::List					_triggers;
	bool							_heard[SITUATION_COUNT];
	Situation						_situation;

	std::shared_ptr<SoundLink>		_pLink;
	std::shared_ptr<LinkWriter>		_pWriter;
	QString							_memoryKey;
	QLocalServer*					_pServer;
	QLocalSocket*					_pSocket;
	QProcess*						_pProcess;
	Plugin							_sentPlugin;	///< In the current program, which never changes its plugin
	bool							_bStopping;
	bool							_bStarted;
	bool							_bDevicesWanted;
	bool							_bNeeded;
	int								_pairCount;
	std::array<float, SoundLink::PAIRS> _loudest = {};
	float							_kitPeak = 0;	///< See takePeak()
	int								_crashCount;	///< Since the choice of the user
	QTimer							_restartTimer;
	QTimer							_killTimer;
	QTimer							_stableTimer;	///< A crash after this time is not one of the start

	QList<Plugin>					_plugins;
	QStringList						_filesToInspect;
	QProcess*						_pInspection;
	QString							_inspectionResult;
	QStringList						_windowsDevices;
	QStringList						_asioDevices;
};
