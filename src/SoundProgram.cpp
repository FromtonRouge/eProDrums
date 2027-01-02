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
#include "SoundProgram.h"

#include "LinkOutput.h"
#include "SoundMixer.h"

#include <QtCore/QCoreApplication>
#include <QtCore/QDateTime>
#include <QtCore/QDir>
#include <QtCore/QDirIterator>
#include <QtCore/QFile>
#include <QtCore/QFileInfo>
#include <QtCore/QJsonArray>
#include <QtCore/QJsonDocument>
#include <QtCore/QSettings>
#include <QtCore/QSharedMemory>
#include <QtCore/QStandardPaths>
#include <QtCore/QUuid>
#include <QtNetwork/QLocalServer>
#include <QtNetwork/QLocalSocket>

#include <algorithm>
#include <new>
#include <utility>

#ifdef Q_OS_WIN
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

namespace
{
	const char* const KEY_PLUGIN = "Mixer/Plugin";
	const char* const KEY_ASIO = "Mixer/Asio";
	const char* const KEY_DEVICE = "Mixer/Device";
	const char* const KEY_NOTE_MODE = "Mixer/NoteMode";
	const char* const KEY_NOTES = "Mixer/Notes";
	const char* const KEY_HEARD[SoundProgram::SITUATION_COUNT] = {"Mixer/HeardInYarg", "Mixer/HeardInExercises", "Mixer/HeardElsewhere"};
	const char* const KEY_KNOWN_PLUGINS = "Mixer/KnownPlugins";
	const char* const KEY_PAIR_COUNT = "Mixer/OutputCount";

	const int MAX_CRASHES = 3;
	const int STABLE_TIME = 60000;			// In ms
	const int STOP_TIME = 10000;			// A plugin can need some time to save its state
	const int INSPECTION_TIME = 60000;		// The first time, some plugins are slow

	QJsonObject toJson(const SoundProgram::Plugin& plugin)
	{
		return QJsonObject{{"path", plugin.path}, {"id", plugin.id}, {"name", plugin.name}, {"vendor", plugin.vendor}};
	}

	SoundProgram::Plugin toPlugin(const QJsonObject& object)
	{
		return SoundProgram::Plugin{object["path"].toString(), object["id"].toString(), object["name"].toString(), object["vendor"].toString()};
	}
}

std::function<QString()> SoundProgram::programPath = []()
{
#ifdef Q_OS_WIN
	const QString path = QCoreApplication::applicationDirPath()+"/eProDrumsSound.exe";
	return QFileInfo::exists(path) ? path : QString();
#else
	return QString();
#endif
};

std::function<QStringList()> SoundProgram::pluginDirectories = []()
{
	return QStringList{qEnvironmentVariable("CommonProgramFiles")+"/VST3", qEnvironmentVariable("LOCALAPPDATA")+"/Programs/Common/VST3"};
};

std::function<QString()> SoundProgram::stateDirectory = []()
{
	return QStandardPaths::writableLocation(QStandardPaths::AppLocalDataLocation)+"/Plugins";
};

SoundProgram::SoundProgram(QSettings* pSettings, SoundMixer* pMixer, QObject* pParent):QObject(pParent),
	_pSettings(pSettings),
	_pMixer(pMixer),
	_situation(ELSEWHERE),
	_pServer(nullptr),
	_pSocket(nullptr),
	_pProcess(nullptr),
	_bStopping(false),
	_bStarted(false),
	_bDevicesWanted(false),
	_bNeeded(false),
	_pairCount(1),
	_crashCount(0),
	_pInspection(nullptr)
{
	_plugin = toPlugin(QJsonDocument::fromJson(_pSettings->value(KEY_PLUGIN).toByteArray()).object());
	_card.bAsio = _pSettings->value(KEY_ASIO, false).toBool();
	_card.device = _pSettings->value(KEY_DEVICE).toString();
	_noteMode = KitNotes::Mode(std::clamp(_pSettings->value(KEY_NOTE_MODE, KitNotes::SAME).toInt(), 0, KitNotes::MODE_COUNT-1));
	const QJsonObject notes = QJsonDocument::fromJson(_pSettings->value(KEY_NOTES).toByteArray()).object();
	for (auto it=notes.begin(); it!=notes.end(); ++it)
	{
		_customNotes[it.key().toInt()] = it.value().toInt();
	}
	for (int i=0; i<SITUATION_COUNT; ++i)
	{
		_heard[i] = _pSettings->value(KEY_HEARD[i], true).toBool();
	}
	_pairCount = std::clamp(_pSettings->value(KEY_PAIR_COUNT, 1).toInt(), 1, SoundLink::PAIRS);
	updateNotes();

	_restartTimer.setSingleShot(true);
	connect(&_restartTimer, &QTimer::timeout, this, &SoundProgram::update);
	_killTimer.setSingleShot(true);
	connect(&_killTimer, &QTimer::timeout, this, [this]()
	{
		if (_pProcess)
		{
			_pProcess->kill();
		}
	});
	_stableTimer.setSingleShot(true);
	connect(&_stableTimer, &QTimer::timeout, this, [this]() {_crashCount = 0;});
	connect(_pMixer, &SoundMixer::signalChanged, this, [this]()
	{
		updateKit(); // The solo of any sound changes it
		update(); // Another output needs the sound program
	});
}

/// The default sound of eProDrums only has one stereo output
bool SoundProgram::isWanted() const
{
	if (!isSupported())
	{
		return false;
	}
	bool bWanted = _bNeeded || !_plugin.isEmpty() || !_card.isDefault();
	for (int i=0; i<SoundMixer::CHANNEL_COUNT && !bWanted; ++i)
	{
		bWanted = _pMixer->getLine(i).pair>0;
	}
	return bWanted;
}

void SoundProgram::setNeeded(bool state)
{
	_bNeeded = state;
	if (state)
	{
		_crashCount = 0; // The user tries again
	}
	update();
}

QString SoundProgram::getNamesKey() const
{
	return QString("Mixer/Outputs%1").arg(QString::fromLatin1((QString(_card.bAsio ? "asio " : "windows ")+_card.device).toUtf8().toHex()));
}

QString SoundProgram::getOutputName(int pair) const
{
	return _pSettings->value(getNamesKey()).toStringList().value(pair);
}

void SoundProgram::setOutputName(int pair, const QString& name)
{
	QStringList names = _pSettings->value(getNamesKey()).toStringList();
	while (names.size()<=pair)
	{
		names << QString();
	}
	if (names[pair]!=name.trimmed())
	{
		names[pair] = name.trimmed();
		_pSettings->setValue(getNamesKey(), names);
		emit signalChanged();
	}
}

QString SoundProgram::getOutputText(int pair) const
{
	return QString("%1-%2 %3").arg(2*pair+1).arg(2*pair+2).arg(getOutputName(pair)).trimmed();
}

SoundProgram::~SoundProgram()
{
	setRoute(false);
	if (_pInspection)
	{
		_pInspection->disconnect(this);
		_pInspection->kill();
		_pInspection->waitForFinished(1000);
		QFile::remove(_inspectionResult);
	}
	if (_pProcess)
	{
		_pProcess->disconnect(this);
		if (_pSocket)
		{
			_pSocket->disconnect(this);
			order("quit");
			_pSocket->waitForBytesWritten(200);
		}
		if (!_pProcess->waitForFinished(3000))
		{
			_pProcess->setParent(nullptr); // It saves the plugin, then stops alone: it is not killed
		}
	}
}

void SoundProgram::start()
{
	_bStarted = true;
	update();
}

void SoundProgram::setPlugin(const Plugin& plugin)
{
	if (_plugin==plugin)
	{
		return;
	}
	_plugin = plugin;
	_bStarted = true; // Also in an export of another computer, where it does not start alone
	_pSettings->setValue(KEY_PLUGIN, QJsonDocument(toJson(plugin)).toJson(QJsonDocument::Compact));
	_crashCount = 0;
	_pluginError.clear();
	setError(QString());
	update();
	emit signalChanged();
}

void SoundProgram::setCard(const Card& card)
{
	if (_card==card)
	{
		return;
	}
	_card = card;
	_bStarted = true; // Also in an export of another computer, where it does not start alone
	_pSettings->setValue(KEY_ASIO, card.bAsio);
	_pSettings->setValue(KEY_DEVICE, card.device);
	_crashCount = 0;
	setError(QString());
	if (_pSocket && isWanted())
	{
		openCard();
	}
	update();
	emit signalChanged();
}

void SoundProgram::setNotes(KitNotes::Mode mode, const QMap<int, int>& custom)
{
	_noteMode = mode;
	_customNotes = custom;
	QJsonObject notes;
	for (auto it=custom.begin(); it!=custom.end(); ++it)
	{
		notes[QString::number(it.key())] = it.value();
	}
	_pSettings->setValue(KEY_NOTE_MODE, int(mode));
	_pSettings->setValue(KEY_NOTES, QJsonDocument(notes).toJson(QJsonDocument::Compact));
	updateNotes();
	emit signalChanged();
}

void SoundProgram::setTriggers(const Trigger::List& triggers)
{
	_triggers = triggers;
	updateNotes();
}

void SoundProgram::updateNotes()
{
	_notes.set(_noteMode, _triggers, _customNotes);
}

void SoundProgram::setHeard(Situation situation, bool state)
{
	if (_heard[situation]!=state)
	{
		_heard[situation] = state;
		_pSettings->setValue(KEY_HEARD[situation], state);
		emit signalChanged();
	}
}

void SoundProgram::setSituation(Situation situation)
{
	_situation = situation;
}

void SoundProgram::send(int status, int data1, int data2, qint64 time)
{
	const int FIRST_MODE = 120; // The next controllers are orders: all the sounds off...
	if ((status&0xF0)==0xB0 && data1<FIRST_MODE)
	{
		_controllers[status<<8|data1] = data2;
	}
	if (!_pLink || _plugin.isEmpty() || status<0x80 || status>=0xF0)
	{
		return;
	}
	const int note = _notes.convert(status, data1, data2); // Also when it is not heard: the position of the pedal must be right
	if (_heard[_situation] || (status&0xF0)!=0x90 || data2==0)
	{
		_pLink->send(status, note, data2, time);
	}
}

float SoundProgram::takePeak()
{
	takePeaks();
	return std::exchange(_kitPeak, 0.f);
}

SoundProgram::Peaks SoundProgram::takePeaks()
{
	Peaks peaks = {};
	for (size_t i=0; i<peaks.size(); ++i)
	{
		peaks[i] = std::max(_pLink ? _pLink->peaks[i].exchange(0) : 0.f, i<2 ? AudioOutput::peaks[i].exchange(0) : 0.f); // With or without the sound program
		_loudest[i/2] = std::max(_loudest[i/2], peaks[i]);
	}
	const float kitPeak = _pLink ? _pLink->kitPeak.exchange(0) : 0.f;
	_kitPeak = std::max(_kitPeak, kitPeak);
	_pMixer->getLevels()->addPeak(SoundMixer::KIT, kitPeak);
	return peaks;
}

void SoundProgram::resetLoudest()
{
	takePeaks();
	_loudest.fill(0);
	_pMixer->resetLoudest();
}

void SoundProgram::updateKit()
{
	if (_pLink)
	{
		_pLink->kitVolume = _pMixer->getLevels()->gains[SoundMixer::KIT].load();
		_pLink->kitPair = _pMixer->getLevels()->pairs[SoundMixer::KIT].load();
	}
}

/// What the user wants can change at any time: the previous program is stopped first
void SoundProgram::update()
{
	_restartTimer.stop();
	if (!_bStarted || _bStopping)
	{
		return; // Called again at the end of the program
	}
	if (_pProcess && (!isWanted() || (!_sentPlugin.isEmpty() && !(_sentPlugin==_plugin))))
	{
		stopProgram();
	}
	else if (!_pProcess && isWanted())
	{
		if (_crashCount>=MAX_CRASHES)
		{
			return; // Until the next choice of the user
		}
		startProgram();
	}
	else if (_pSocket && _sentPlugin.isEmpty() && !_plugin.isEmpty())
	{
		_sentPlugin = _plugin;
		QDir().mkpath(stateDirectory());
		order("plugin", QJsonObject{{"path", _plugin.path}, {"id", _plugin.id}, {"state", getStatePath(_plugin)}});
	}
}

void SoundProgram::startProgram()
{
	if (!_pLink)
	{
		_memoryKey = QSharedMemory::platformSafeKey("eProDrums"+QUuid::createUuid().toString(QUuid::WithoutBraces)).nativeKey();
		std::shared_ptr<QSharedMemory> pMemory(new QSharedMemory());
		pMemory->setNativeKey(_memoryKey);
		if (!pMemory->create(int(sizeof(SoundLink))))
		{
			setError(tr("The sound program can't be started: %1").arg(pMemory->errorString()));
			return;
		}
		SoundLink* pLink = new (pMemory->data()) SoundLink(); // Everything is 0
		_pLink = std::shared_ptr<SoundLink>(pLink, [pMemory](SoundLink*) {});
		_pLink->version = SoundLink::VERSION;
		updateKit();
		_pWriter.reset(new LinkWriter(_pLink));
	}
	delete _pServer;
	_pServer = new QLocalServer(this);
	_pServer->setSocketOptions(QLocalServer::UserAccessOption);
	connect(_pServer, &QLocalServer::newConnection, this, &SoundProgram::onConnection);
	const QString name = "eProDrums"+QUuid::createUuid().toString(QUuid::WithoutBraces);
	if (!_pServer->listen(name))
	{
		setError(tr("The sound program can't be started: %1").arg(_pServer->errorString()));
		return;
	}

	_sentPlugin = Plugin();
	_pProcess = new QProcess(this);
	_pProcess->setStandardOutputFile(QProcess::nullDevice()); // A plugin can write a lot of text
	_pProcess->setStandardErrorFile(QProcess::nullDevice());
	connect(_pProcess, &QProcess::finished, this, &SoundProgram::onDisconnected);
	connect(_pProcess, &QProcess::errorOccurred, this, [this](QProcess::ProcessError error)
	{
		if (error==QProcess::FailedToStart)
		{
			onDisconnected();
		}
	});
	_pProcess->start(programPath(), QStringList{"--connect", name, _memoryKey});
}

void SoundProgram::stopProgram()
{
	_bStopping = true;
	_state = State{false, false, 0, 0, 0, 0, _state.error};
	if (_pSocket)
	{
		order("quit");
	}
	_killTimer.start(STOP_TIME);
}

/// The program is finished: wanted, or it has crashed
void SoundProgram::onDisconnected()
{
	_killTimer.stop();
	_stableTimer.stop();
	if (_pSocket)
	{
		_pSocket->disconnect(this);
		_pSocket->deleteLater();
		_pSocket = nullptr;
	}
	if (_pProcess)
	{
		_pProcess->disconnect(this);
		_pProcess->deleteLater();
		_pProcess = nullptr;
	}
	const bool bWanted = _bStopping;
	const bool bLoading = !_sentPlugin.isEmpty() && !_state.bPluginReady;
	_bStopping = false;
	_pluginError.clear();
	_state = State{false, false, 0, 0, 0, 0, _state.error};
	if (bWanted)
	{
		if (!isWanted())
		{
			setRoute(false);
		}
		update();
	}
	else if (++_crashCount<MAX_CRASHES)
	{
		setError(tr("The sound program has stopped, it is started again."));
		_restartTimer.start(500);
	}
	else
	{
		setError(_sentPlugin.isEmpty() ? tr("The sound program stops each time it is started. Choose another sound card.")
			: bLoading ? tr("The plugin \"%1\" crashes when it is started.").arg(_sentPlugin.name) : tr("The plugin \"%1\" has crashed several times.").arg(_sentPlugin.name));
		setRoute(false); // The other sounds come back on the default sound card
	}
	emit signalChanged();
}

void SoundProgram::onConnection()
{
	QLocalSocket* pSocket = _pServer->nextPendingConnection();
	if (_pSocket || !pSocket)
	{
		delete pSocket;
		return;
	}
	_pSocket = pSocket;
	_pServer->close(); // Only one program
	connect(_pSocket, &QLocalSocket::readyRead, this, &SoundProgram::onReadyRead);
	if (_bStopping)
	{
		order("quit");
		return;
	}
	_stableTimer.start(STABLE_TIME);
	openCard();
	if (_bDevicesWanted)
	{
		order("devices");
	}
	update();
}

void SoundProgram::openCard()
{
	_state.bRunning = false;
	order("open", QJsonObject{{"driver", _card.bAsio ? "asio" : "windows"}, {"device", _card.device}});
}

void SoundProgram::order(const QString& name, QJsonObject values)
{
	if (_pSocket)
	{
		values["do"] = name;
		_pSocket->write(QJsonDocument(values).toJson(QJsonDocument::Compact)+'\n');
		_pSocket->flush();
	}
}

void SoundProgram::onReadyRead()
{
	while (_pSocket && _pSocket->canReadLine())
	{
		const QJsonObject message = QJsonDocument::fromJson(_pSocket->readLine()).object();
		const QString event = message["event"].toString();
		if (event=="opened")
		{
			if (message["driver"].toString()!=(_card.bAsio ? "asio" : "windows") || message["device"].toString()!=_card.device)
			{
				continue; // The user has already chosen another one
			}
			_state.bRunning = true;
			_state.rate = message["rate"].toInt();
			_state.channelCount = message["channels"].toInt();
			_state.blockSize = message["block"].toInt();
			_pairCount = std::clamp((_state.channelCount+1)/2, 1, SoundLink::PAIRS);
			_pSettings->setValue(KEY_PAIR_COUNT, _pairCount);
			// A hit waits for the next block of samples
			_state.latency = message["latency_ms"].toDouble()+1000.*_state.blockSize/std::max(1, _state.rate);
			_state.error = _pluginError;
			setRoute(true);
		}
		else if (event=="failed")
		{
			_state.bRunning = false;
			_state.error = message["error"].toString();
			setRoute(false);
		}
		else if (event=="plugin")
		{
			_state.bPluginReady = true;
			if (_state.error==_pluginError)
			{
				_state.error.clear();
			}
			_pluginError.clear();
			const QMap<int, int> controllers = _controllers;
			for (auto it=controllers.begin(); it!=controllers.end(); ++it)
			{
				send(it.key()>>8, it.key()&0xFF, it.value(), 0); // At once
			}
		}
		else if (event=="pluginFailed")
		{
			_state.bPluginReady = false;
			_pluginError = tr("%1: %2").arg(_sentPlugin.name, message["error"].toString());
			_state.error = _pluginError;
		}
		else if (event=="windowFailed")
		{
			_state.error = tr("This plugin has no window, or it is not ready.");
		}
		else if (event=="panelFailed")
		{
			_state.error = tr("This sound card has no settings here: see the program of its maker.");
		}
		else if (event=="devices")
		{
			_windowsDevices = QVariant(message["windows"].toArray().toVariantList()).toStringList();
			_asioDevices = QVariant(message["asio"].toArray().toVariantList()).toStringList();
			_bDevicesWanted = false;
			emit signalDevicesChanged();
			continue;
		}
		else if (event=="saved")
		{
			_bPluginShown = message["window"].toBool();
			emit signalPluginSaved();
			continue;
		}
		emit signalChanged();
	}
}

void SoundProgram::setRoute(bool state)
{
	if (state==bool(AudioOutput::route))
	{
		return;
	}
	if (state)
	{
		const std::shared_ptr<LinkWriter> pWriter = _pWriter;
		const std::shared_ptr<const SoundMixer::Levels> pLevels = _pMixer->getLevels();
		AudioOutput::route = [pWriter, pLevels]()
		{
			return LinkWriter::createOutput(pWriter, [pLevels]() {return pLevels->pairs[SoundMixer::MUSIC].load();});
		};
	}
	else
	{
		AudioOutput::route = AudioOutput::Factory();
	}
	emit signalRouteChanged();
}

void SoundProgram::setError(const QString& error)
{
	_state.error = error;
}

void SoundProgram::showPluginWindow()
{
#ifdef Q_OS_WIN
	if (_pProcess)
	{
		AllowSetForegroundWindow(DWORD(_pProcess->processId())); // Otherwise its window stays behind this one
	}
#endif
	_bPluginShown = true;
	order("window");
}

void SoundProgram::savePlugin()
{
	if (_bPluginShown && _state.bPluginReady)
	{
		order("save");
	}
}

void SoundProgram::showCardPanel()
{
	order("panel");
}

void SoundProgram::playTest(int pair)
{
	order("test", QJsonObject{{"output", pair}});
}

/// The names come from the sound program, which is started for them if the user has not chosen anything yet
void SoundProgram::findDevices()
{
	if (!isSupported())
	{
		return;
	}
	if (_pSocket && !_bStopping)
	{
		order("devices");
		return;
	}
	_bDevicesWanted = true;
	if (!_pProcess)
	{
		const QString path = QDir::temp().filePath("eProDrums-devices-"+QUuid::createUuid().toString(QUuid::WithoutBraces)+".json");
		QProcess* pProcess = new QProcess(this);
		connect(pProcess, &QProcess::finished, this, [this, pProcess, path]()
		{
			pProcess->deleteLater();
			QFile file(path);
			if (file.open(QIODevice::ReadOnly))
			{
				const QJsonObject devices = QJsonDocument::fromJson(file.readAll()).object();
				file.close();
				file.remove();
				_windowsDevices = QVariant(devices["windows"].toArray().toVariantList()).toStringList();
				_asioDevices = QVariant(devices["asio"].toArray().toVariantList()).toStringList();
				_bDevicesWanted = false;
				emit signalDevicesChanged();
			}
		});
		pProcess->start(programPath(), QStringList{"--devices", path});
	}
}

QString SoundProgram::getStatePath(const Plugin& plugin)
{
	return stateDirectory()+"/"+(plugin.id.isEmpty() ? QFileInfo(plugin.path).completeBaseName() : plugin.id)+".state";
}

/// The plugins already read are known by their date: reading a plugin is slow
void SoundProgram::findPlugins(bool bRetry)
{
	if (isSearching() || !isSupported())
	{
		return;
	}
	_plugins.clear();
	const QJsonObject known = QJsonDocument::fromJson(_pSettings->value(KEY_KNOWN_PLUGINS).toByteArray()).object();
	QJsonObject kept;
	QStringList directories = pluginDirectories();
	while (!directories.isEmpty())
	{
		const QFileInfoList files = QDir(directories.takeFirst()).entryInfoList(QDir::Files|QDir::Dirs|QDir::NoDotAndDotDot, QDir::Name);
		for (const QFileInfo& file : files)
		{
			if (file.suffix().compare("vst3", Qt::CaseInsensitive)!=0)
			{
				if (file.isDir() && !file.isSymLink())
				{
					directories << file.absoluteFilePath();
				}
				continue;
			}
			const QString path = file.absoluteFilePath();
			const QJsonObject description = known[path].toObject();
			const bool bRead = !description["plugins"].toArray().isEmpty();
			if (description["date"].toString()==file.lastModified().toString(Qt::ISODate) && (bRead || !bRetry))
			{
				kept[path] = description;
				addPlugins(path, description);
			}
			else
			{
				_filesToInspect << path;
			}
		}
	}
	_pSettings->setValue(KEY_KNOWN_PLUGINS, QJsonDocument(kept).toJson(QJsonDocument::Compact));
	inspectNext();
	emit signalPluginsChanged();
}

void SoundProgram::inspectNext()
{
	if (_filesToInspect.isEmpty())
	{
		return;
	}
	const QString path = _filesToInspect.takeFirst();
	_inspectionResult = QDir::temp().filePath("eProDrums-plugin-"+QUuid::createUuid().toString(QUuid::WithoutBraces)+".json");
	_pInspection = new QProcess(this);
	_pInspection->setStandardOutputFile(QProcess::nullDevice());
	_pInspection->setStandardErrorFile(QProcess::nullDevice());
	QProcess* pProcess = _pInspection;
	const auto onFinished = [this, pProcess, path]()
	{
		if (_pInspection!=pProcess)
		{
			return;
		}
		_pInspection = nullptr;
		pProcess->deleteLater();
		QJsonObject description; // Empty if the plugin has crashed: it is not read again before a new version
		QFile file(_inspectionResult);
		if (file.open(QIODevice::ReadOnly))
		{
			description = QJsonDocument::fromJson(file.readAll()).object();
			file.close();
			file.remove();
		}
		description["date"] = QFileInfo(path).lastModified().toString(Qt::ISODate);
		QJsonObject known = QJsonDocument::fromJson(_pSettings->value(KEY_KNOWN_PLUGINS).toByteArray()).object();
		known[path] = description;
		_pSettings->setValue(KEY_KNOWN_PLUGINS, QJsonDocument(known).toJson(QJsonDocument::Compact));
		addPlugins(path, description);
		inspectNext();
		emit signalPluginsChanged();
	};
	connect(pProcess, &QProcess::finished, this, onFinished);
	connect(pProcess, &QProcess::errorOccurred, this, [onFinished](QProcess::ProcessError error)
	{
		if (error==QProcess::FailedToStart)
		{
			onFinished();
		}
	});
	QTimer::singleShot(INSPECTION_TIME, pProcess, &QProcess::kill);
	pProcess->start(programPath(), QStringList{"--inspect", path, _inspectionResult});
}

void SoundProgram::addPlugins(const QString& path, const QJsonObject& description)
{
	for (const QJsonValue& value : description["plugins"].toArray())
	{
		const QJsonObject object = value.toObject();
		if (object["instrument"].toBool())
		{
			_plugins.append(Plugin{path, object["id"].toString(), object["name"].toString(), object["vendor"].toString()});
		}
	}
	std::sort(_plugins.begin(), _plugins.end(), [](const Plugin& a, const Plugin& b) {return a.name.compare(b.name, Qt::CaseInsensitive)<0;});
}
