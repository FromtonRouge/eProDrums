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

#include <pluginterfaces/gui/iplugview.h>
#include <pluginterfaces/vst/ivstaudioprocessor.h>
#include <pluginterfaces/vst/ivstcomponent.h>
#include <pluginterfaces/vst/ivsteditcontroller.h>
#include <pluginterfaces/vst/ivstmidicontrollers.h>
#include <pluginterfaces/vst/ivstprocesscontext.h>
#include <public.sdk/source/vst/hosting/eventlist.h>
#include <public.sdk/source/vst/hosting/parameterchanges.h>
#include <public.sdk/source/vst/hosting/processdata.h>

#include <QtCore/QByteArray>
#include <QtCore/QList>
#include <QtCore/QObject>
#include <QtCore/QString>
#include <QtCore/QStringList>

#include <array>
#include <atomic>
#include <mutex>
#include <vector>

class PluginWindow;

/**
 * A drum kit in a VST3 plugin. Only one in the program, never unloaded: eProDrums starts another program for another plugin.
 */
class Vst3Plugin : public QObject, private Steinberg::Vst::IComponentHandler
{
	Q_OBJECT

signals:
	/// The user has changed something in the plugin: its state must be saved
	void signalChanged();

	/// The plugin asks to be stopped and started again, 0 if only its parameters have changed
	void signalRestart(int flags);

public:
	struct Info
	{
		QString	id;
		QString	name;
		QString	vendor;
		bool	bInstrument = false;
	};

	static constexpr int MAX_BLOCK = 1024; ///< Frames of one process()

	explicit Vst3Plugin(QObject* pParent=nullptr);
	~Vst3Plugin() override;

	/// Loads the file and reads what it has. @return false if it is not a plugin
	bool open(const QString& path, QString& rError);
	const QList<Info>& getInfos() const {return _infos;}

	/// @param id One of getInfos(), the first instrument if it is empty
	bool create(const QString& id, QString& rError);
	const QString& getName() const {return _name;}

	/**
	 * Ready for process().
	 * @param bOffline Faster or slower than real time, to write a sound file
	 */
	bool start(int rate, bool bOffline, QString& rError);
	void stop();

	QByteArray getState() const;
	bool setState(const QByteArray& state);

	/// Shows the window of the plugin. @return false if it has none
	bool showWindow();
	void closeWindow();
	bool isWindowOpen() const {return _pWindow;}

	/// The plugin is not used any more, its files stay loaded
	void destroy();

	/// @return Frames between a hit and its sound in the plugin
	int getLatency() const;

	// From the thread of the sound

	/// For the next process(). @param offset Frame in it, never smaller than the one of the previous message
	void send(int offset, int status, int data1, int data2);

	/// @param count At most MAX_BLOCK. @return Left and right samples, null if nothing is played
	const float* const* process(int count);

private slots:
	void onTimer();

private:
	// IComponentHandler
	Steinberg::tresult PLUGIN_API beginEdit(Steinberg::Vst::ParamID) override {return Steinberg::kResultOk;}
	Steinberg::tresult PLUGIN_API performEdit(Steinberg::Vst::ParamID id, Steinberg::Vst::ParamValue value) override;
	Steinberg::tresult PLUGIN_API endEdit(Steinberg::Vst::ParamID) override {return Steinberg::kResultOk;}
	Steinberg::tresult PLUGIN_API restartComponent(Steinberg::int32 flags) override;
	Steinberg::tresult PLUGIN_API queryInterface(const Steinberg::TUID iid, void** ppObject) override;
	Steinberg::uint32 PLUGIN_API addRef() override {return 1000;}
	Steinberg::uint32 PLUGIN_API release() override {return 1000;}

	struct Edit
	{
		Steinberg::Vst::ParamID		id;
		Steinberg::Vst::ParamValue	value;
	};

	static constexpr int CONTROLLER_COUNT = Steinberg::Vst::kCountCtrlNumber;

	void readMapping();
	static void clear(Steinberg::Vst::AudioBusBuffers& rBus, int count);

private:
	std::vector<Steinberg::PClassInfo2>					_classes;
	QList<Info>											_infos;
	Steinberg::IPtr<Steinberg::IPluginFactory>			_pFactory;
	Steinberg::IPtr<Steinberg::Vst::IComponent>			_pComponent;
	Steinberg::IPtr<Steinberg::Vst::IAudioProcessor>	_pProcessor;
	Steinberg::IPtr<Steinberg::Vst::IEditController>	_pController;
	bool												_bSeparateController;
	QString												_name;
	PluginWindow*										_pWindow;

	// Used by process()
	Steinberg::Vst::HostProcessData						_data;
	Steinberg::Vst::ProcessContext						_context;
	Steinberg::Vst::EventList							_events;
	Steinberg::Vst::ParameterChanges					_inputChanges;
	Steinberg::Vst::ParameterChanges					_outputChanges;
	std::array<std::array<Steinberg::Vst::ParamID, CONTROLLER_COUNT>, 16>	_mapping;
	int													_channelCount;	///< Midi channels of the plugin
	bool												_bStarted;
	bool												_bOffline;

	std::mutex											_mutex;			///< Protects the edits: never kept for a long time
	std::vector<Edit>									_edits;			///< From the window of the plugin to process()
	std::vector<Edit>									_outputs;		///< From process() to the window
	std::atomic<int>									_restartFlags;
	const float*										_pChannels[2];	///< Result of process()
};
