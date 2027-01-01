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
#include "PluginWindow.h"

#include <pluginterfaces/gui/iplugviewcontentscalesupport.h>

#include <QtCore/QEvent>
#include <QtCore/QTimer>
#include <QtGui/QCloseEvent>

#include <cmath>

using namespace Steinberg;

PluginWindow::PluginWindow(const IPtr<IPlugView>& pView, const QString& name):QWidget(nullptr, Qt::Window),
	_pView(pView),
	_bAttached(false),
	_bFitting(false)
{
	setWindowTitle(name);
	setAttribute(Qt::WA_NativeWindow);
	setAttribute(Qt::WA_DontCreateNativeAncestors);
}

PluginWindow::~PluginWindow()
{
	detach();
}

bool PluginWindow::attach()
{
	_pView->setFrame(this);
	setScale();
	ViewRect size;
	if (_pView->getSize(&size)==kResultOk)
	{
		fit(size);
	}
	_bAttached = _pView->attached(reinterpret_cast<void*>(winId()), kPlatformTypeHWND)==kResultOk;
	if (_bAttached && _pView->getSize(&size)==kResultOk)
	{
		fit(size);
	}
	return _bAttached;
}

void PluginWindow::detach()
{
	if (_bAttached)
	{
		_bAttached = false;
		_pView->setFrame(nullptr);
		_pView->removed();
	}
	_pView = nullptr;
}

void PluginWindow::showInFront()
{
	if (qEnvironmentVariableIsSet("EPRODRUMS_SILENT_SOUND")) // The tests: nothing on the screen of the user
	{
		setAttribute(Qt::WA_ShowWithoutActivating);
		move(-20000, -20000);
		show();
		return;
	}
	show();
	setWindowState(windowState()&~Qt::WindowMinimized);
	raise();
	activateWindow();
}

void PluginWindow::setScale()
{
	FUnknownPtr<IPlugViewContentScaleSupport> pScale(_pView);
	if (pScale)
	{
		pScale->setContentScaleFactor(float(devicePixelRatioF()));
	}
}

/// The plugins count in pixels of the screen
void PluginWindow::fit(const ViewRect& size)
{
	const double ratio = devicePixelRatioF();
	const QSize newSize(int(std::ceil(size.getWidth()/ratio)), int(std::ceil(size.getHeight()/ratio)));
	_bFitting = true;
	if (_pView->canResize()==kResultTrue)
	{
		setMinimumSize(100, 50);
		setMaximumSize(QWIDGETSIZE_MAX, QWIDGETSIZE_MAX);
		resize(newSize);
	}
	else
	{
		setFixedSize(newSize);
	}
	_bFitting = false;
}

void PluginWindow::closeEvent(QCloseEvent* pEvent)
{
	pEvent->ignore(); // Destroyed by the plugin
	hide();
	QTimer::singleShot(0, this, &PluginWindow::signalClosed);
}

void PluginWindow::resizeEvent(QResizeEvent* pEvent)
{
	QWidget::resizeEvent(pEvent);
	if (_bAttached && !_bFitting && _pView->canResize()==kResultTrue)
	{
		const double ratio = devicePixelRatioF();
		ViewRect size(0, 0, int32(std::lround(width()*ratio)), int32(std::lround(height()*ratio)));
		_pView->checkSizeConstraint(&size);
		_pView->onSize(&size);
	}
}

bool PluginWindow::event(QEvent* pEvent)
{
	if (pEvent->type()==QEvent::DevicePixelRatioChange && _bAttached)
	{
		setScale();
	}
	return QWidget::event(pEvent);
}

tresult PLUGIN_API PluginWindow::resizeView(IPlugView* pView, ViewRect* pSize)
{
	if (!pSize || !_pView || pView!=_pView.get())
	{
		return kInvalidArgument;
	}
	fit(*pSize);
	pView->onSize(pSize);
	return kResultTrue;
}

tresult PLUGIN_API PluginWindow::queryInterface(const TUID iid, void** ppObject)
{
	QUERY_INTERFACE(iid, ppObject, FUnknown::iid, IPlugFrame)
	QUERY_INTERFACE(iid, ppObject, IPlugFrame::iid, IPlugFrame)
	*ppObject = nullptr;
	return kNoInterface;
}
