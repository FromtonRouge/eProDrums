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

#include <QtWidgets/QWidget>

/**
 * Window of a plugin: the plugin draws everything inside.
 */
class PluginWindow : public QWidget, private Steinberg::IPlugFrame
{
	Q_OBJECT

signals:
	void signalClosed();

public:
	PluginWindow(const Steinberg::IPtr<Steinberg::IPlugView>& pView, const QString& name);
	~PluginWindow() override;

	bool attach();
	void detach();
	void showInFront();

protected:
	void closeEvent(QCloseEvent* pEvent) override;
	void resizeEvent(QResizeEvent* pEvent) override;
	bool event(QEvent* pEvent) override;

private:
	// IPlugFrame
	Steinberg::tresult PLUGIN_API resizeView(Steinberg::IPlugView* pView, Steinberg::ViewRect* pSize) override;
	Steinberg::tresult PLUGIN_API queryInterface(const Steinberg::TUID iid, void** ppObject) override;
	Steinberg::uint32 PLUGIN_API addRef() override {return 1000;}
	Steinberg::uint32 PLUGIN_API release() override {return 1000;}

	void setScale();
	void fit(const Steinberg::ViewRect& size);

private:
	Steinberg::IPtr<Steinberg::IPlugView>	_pView;
	bool									_bAttached;
	bool									_bFitting;	///< The plugin gives the size
};
