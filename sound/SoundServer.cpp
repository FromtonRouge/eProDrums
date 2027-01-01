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
#include "SoundServer.h"

#include "Vst3Plugin.h"

#include <QtCore/QCoreApplication>
#include <QtCore/QFile>
#include <QtCore/QJsonArray>
#include <QtCore/QJsonDocument>
#include <QtCore/QSaveFile>

#include <chrono>

void PluginInstrument::send(int offset, int status, int data1, int data2)
{
	_rPlugin.send(offset, status, data1, data2);
}

const float* const* PluginInstrument::process(int count)
{
	return _rPlugin.process(count);
}

int PluginInstrument::getMaxBlock() const
{
	return Vst3Plugin::MAX_BLOCK;
}

SoundServer::SoundServer(QObject* pParent):QObject(pParent),
	_bAsio(false),
	_bDeviceOpen(false),
	_bErrorSent(false),
	_busyCount(0),
	_pPlugin(nullptr),
	_bPluginReady(false)
{
	_openTimer.setSingleShot(true);
	connect(&_openTimer, &QTimer::timeout, this, &SoundServer::openDevice);
	_saveTimer.setSingleShot(true);
	_saveTimer.setInterval(3000); // Some plugins change all the time while the mouse moves
	connect(&_saveTimer, &QTimer::timeout, this, &SoundServer::saveState);
	connect(&_socket, &QLocalSocket::readyRead, this, &SoundServer::onReadyRead);
	connect(&_socket, &QLocalSocket::disconnected, qApp, &QCoreApplication::quit);
}

SoundServer::~SoundServer()
{
	close();
}

void SoundServer::close()
{
	_openTimer.stop();
	if (_pDevice)
	{
		_pDevice->lost = nullptr;
		_pDevice->close();
		_pDevice.reset();
	}
	if (_pEngine)
	{
		_pEngine->setInstrument(nullptr);
	}
	if (_pPlugin)
	{
		saveState();
		_pPlugin->destroy();
		delete _pPlugin;
		_pPlugin = nullptr;
	}
}

bool SoundServer::connectTo(const QString& serverName, const QString& memoryKey)
{
	_memory.setNativeKey(memoryKey);
	if (!_memory.attach() || size_t(_memory.size())<sizeof(SoundLink))
	{
		return false;
	}
	SoundLink* pLink = static_cast<SoundLink*>(_memory.data());
	if (pLink->version!=SoundLink::VERSION)
	{
		return false;
	}
	_pEngine.reset(new SoundEngine(*pLink));
	_socket.connectToServer(serverName);
	return _socket.waitForConnected(5000);
}

void SoundServer::send(const QString& event, QJsonObject values)
{
	values["event"] = event;
	_socket.write(QJsonDocument(values).toJson(QJsonDocument::Compact)+'\n');
	_socket.flush();
}

void SoundServer::onReadyRead()
{
	while (_socket.canReadLine())
	{
		execute(QJsonDocument::fromJson(_socket.readLine()).object());
	}
}

void SoundServer::execute(const QJsonObject& order)
{
	const QString name = order["do"].toString();
	if (name=="open")
	{
		_bAsio = order["driver"].toString()=="asio";
		_deviceName = order["device"].toString();
		_bErrorSent = false;
		openDevice();
	}
	else if (name=="plugin")
	{
		loadPlugin(order);
	}
	else if (name=="window")
	{
		if (!_pPlugin || !_bPluginReady || !_pPlugin->showWindow())
		{
			send("windowFailed");
		}
	}
	else if (name=="panel")
	{
		const Busy busy(_busyCount);
		if (!_pDevice || !_pDevice->showPanel())
		{
			send("panelFailed");
		}
	}
	else if (name=="test")
	{
		_pEngine->playTest(order["output"].toInt());
	}
	else if (name=="devices")
	{
		send("devices", findDevices());
	}
	else if (name=="save")
	{
		saveState();
		send("saved", QJsonObject{{"window", _pPlugin && _pPlugin->isWindowOpen()}});
	}
	else if (name=="quit")
	{
		qApp->quit();
	}
}

QJsonObject SoundServer::findDevices()
{
	if (qEnvironmentVariableIsSet("EPRODRUMS_SILENT_SOUND")) // The tests and the images of the help do not depend on the computer
	{
		return QJsonObject{{"windows", QJsonArray{"Speakers"}}, {"asio", QJsonArray{"My Interface"}}};
	}
	const auto toArray = [](const QList<SoundDevice::Info>& infos)
	{
		QJsonArray array;
		for (const SoundDevice::Info& info : infos)
		{
			array.append(info.name);
		}
		return array;
	};
	return QJsonObject{{"windows", toArray(SoundDevice::findWindows())}, {"asio", toArray(SoundDevice::findAsio())}};
}

void SoundServer::openDevice()
{
	_openTimer.stop();
	if (_busyCount>0) // The device is not destroyed while it shows a window
	{
		_openTimer.start(300);
		return;
	}
	const Busy busy(_busyCount);
	_pDevice.reset();
	_bDeviceOpen = false;
	_pDevice = qEnvironmentVariableIsSet("EPRODRUMS_SILENT_SOUND") ? SoundDevice::createSilent() : _bAsio ? SoundDevice::createAsio() : SoundDevice::createWindows();
	_pDevice->lost = [this]() // From any thread
	{
		QMetaObject::invokeMethod(this, [this]()
		{
			_bErrorSent = false;
			_openTimer.start(300);
		}, Qt::QueuedConnection);
	};

	QString error;
	_bDeviceOpen = _pDevice->open(_deviceName, [this](const SoundDevice::Format& format)
	{
		_pEngine->setRate(format.rate);
		startPlugin();
		return true;
	}, [this](float* pSamples, int count, int channelCount, long long time)
	{
		const long long now = std::chrono::duration_cast<std::chrono::nanoseconds>(std::chrono::steady_clock::now().time_since_epoch()).count();
		_pEngine->render(pSamples, count, channelCount, time, now);
	}, error);

	if (_bDeviceOpen)
	{
		_bErrorSent = false;
		const SoundDevice::Format& format = _pDevice->getFormat();
		send("opened", QJsonObject{{"driver", _bAsio ? "asio" : "windows"}, {"device", _deviceName}, {"rate", format.rate}, {"block", format.blockSize}, {"channels", format.channelCount}, {"latency_ms", format.latency}});
	}
	else
	{
		if (!_bErrorSent)
		{
			_bErrorSent = true;
			send("failed", QJsonObject{{"error", error}});
		}
		_openTimer.start(3000); // It can be plugged later, or another program can stop using it
	}
}

void SoundServer::loadPlugin(const QJsonObject& order)
{
	if (_pPlugin)
	{
		return; // eProDrums starts another program for another plugin
	}
	_statePath = order["state"].toString();
	_pPlugin = new Vst3Plugin(this);
	QString error;
	if (!_pPlugin->open(order["path"].toString(), error) || !_pPlugin->create(order["id"].toString(), error))
	{
		send("pluginFailed", QJsonObject{{"error", error}});
		return;
	}
	QFile file(_statePath);
	if (!_statePath.isEmpty() && file.open(QIODevice::ReadOnly))
	{
		_savedState = file.readAll();
		_pPlugin->setState(_savedState);
	}
	_bPluginReady = true;
	_pInstrument.reset(new PluginInstrument(*_pPlugin));
	connect(_pPlugin, &Vst3Plugin::signalChanged, &_saveTimer, QOverload<>::of(&QTimer::start));
	connect(_pPlugin, &Vst3Plugin::signalRestart, this, &SoundServer::onRestartPlugin);
	if (_bDeviceOpen)
	{
		startPlugin();
	}
	else
	{
		send("plugin");
	}
}

/// At the rate of the sound card. eProDrums knows each time if it is ready: another card can have another answer
bool SoundServer::startPlugin()
{
	if (!_bPluginReady)
	{
		return false;
	}
	const Busy busy(_busyCount);
	_pEngine->setInstrument(nullptr);
	QString error;
	if (!_pPlugin->start(_pDevice->getFormat().rate, false, error))
	{
		send("pluginFailed", QJsonObject{{"error", error}});
		return false;
	}
	_pEngine->setInstrument(_pInstrument.get());
	send("plugin");
	return true;
}

void SoundServer::onRestartPlugin(int flags)
{
	_saveTimer.start();
	if (flags!=0 && _busyCount>0) // It is perhaps starting
	{
		QTimer::singleShot(300, this, [this, flags]() {onRestartPlugin(flags);});
	}
	else if (flags!=0 && _bDeviceOpen)
	{
		startPlugin();
	}
}

void SoundServer::saveState()
{
	_saveTimer.stop();
	if (!_bPluginReady || _statePath.isEmpty())
	{
		return;
	}
	const QByteArray state = _pPlugin->getState();
	if (state.isEmpty() || state==_savedState)
	{
		return;
	}
	QSaveFile file(_statePath); // The previous one is kept if it fails
	if (file.open(QIODevice::WriteOnly) && file.write(state)==state.size() && file.commit())
	{
		_savedState = state;
	}
}
