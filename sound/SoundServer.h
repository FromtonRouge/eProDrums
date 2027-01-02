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

#include "SoundDevice.h"
#include "SoundEngine.h"

#include <QtCore/QJsonObject>
#include <QtCore/QObject>
#include <QtCore/QSharedMemory>
#include <QtCore/QTimer>
#include <QtNetwork/QLocalSocket>

#include <memory>

class Vst3Plugin;

/// The engine does not know VST3
class PluginInstrument : public SoundEngine::Instrument
{
public:
	explicit PluginInstrument(Vst3Plugin& rPlugin): _rPlugin(rPlugin) {}
	void send(int offset, int status, int data1, int data2) override;
	const float* const* process(int count) override;
	int getMaxBlock() const override;

private:
	Vst3Plugin& _rPlugin;
};

/**
 * The sound program does what eProDrums asks, one line of JSON for each order. It stops with eProDrums.
 */
class SoundServer : public QObject
{
	Q_OBJECT

public:
	explicit SoundServer(QObject* pParent=nullptr);
	~SoundServer() override;

	/// @return false if eProDrums is not there
	bool connectTo(const QString& serverName, const QString& memoryKey);

	/// Names of the sound cards
	static QJsonObject findDevices();

	/// Saves and closes everything
	void close();

private slots:
	void onReadyRead();
	void openDevice();
	void onRestartPlugin(int flags);
	void saveState();

private:
	void execute(const QJsonObject& order);
	void loadPlugin(const QJsonObject& order);
	bool startPlugin();

	/// The windows of a driver or of a plugin receive the orders and the timers too, while their function has not returned
	struct Busy
	{
		explicit Busy(int& rCount): rCount(rCount) {++rCount;}
		~Busy() {--rCount;}
		int& rCount;
	};

	void send(const QString& event, QJsonObject values=QJsonObject());

private:
	QSharedMemory					_memory;
	QLocalSocket					_socket;
	std::unique_ptr<SoundEngine>	_pEngine;
	std::unique_ptr<SoundDevice>	_pDevice;
	bool							_bAsio;
	QString							_deviceName;
	bool							_bDeviceOpen;
	bool							_bErrorSent;
	int								_busyCount;
	QTimer							_openTimer;
	QTimer							_saveTimer;
	Vst3Plugin*						_pPlugin;
	std::unique_ptr<PluginInstrument> _pInstrument;
	bool							_bPluginReady;
	QString							_statePath;
	QByteArray						_savedState;
};
