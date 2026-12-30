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

#include "DockIcons.h"

#include <QtCore/QEvent>
#include <QtGui/QPainter>
#include <QtWidgets/QApplication>
#include <QtWidgets/QDockWidget>
#include <QtWidgets/QMainWindow>
#include <QtWidgets/QProxyStyle>
#include <QtWidgets/QStyleFactory>
#include <QtWidgets/QStyleOptionDockWidget>
#include <QtWidgets/QTabBar>

namespace
{
	const int GAP = 5;		// Between the icon and the text of a title
	const int TAB_GAP = 4;	// The same in a tab, added by QTabBar

	/// The title of a panel with its icon before the text
	class TitleStyle : public QProxyStyle
	{
	public:
		TitleStyle(QStyle* pBase, const DockIcons* pIcons): QProxyStyle(pBase), _pIcons(pIcons) {}

		void drawControl(ControlElement element, const QStyleOption* pOption, QPainter* pPainter, const QWidget* pWidget) const override
		{
			const QStyleOptionDockWidget* pDock = element==CE_DockWidgetTitle ? qstyleoption_cast<const QStyleOptionDockWidget*>(pOption) : nullptr;
			const QIcon icon = pDock && !pDock->verticalTitleBar ? _pIcons->getIcon(pWidget) : QIcon();
			if (icon.isNull())
			{
				QProxyStyle::drawControl(element, pOption, pPainter, pWidget);
				return;
			}

			// The background of the style, then the icon and the text as the styles draw it
			QStyleOptionDockWidget background(*pDock);
			background.title.clear();
			QProxyStyle::drawControl(element, &background, pPainter, pWidget);
			QRect rect = subElementRect(SE_DockWidgetTitleBarText, pOption, pWidget);
			const int size = qMin(pixelMetric(PM_SmallIconSize, pOption, pWidget), rect.height());
			const bool bEnabled = pDock->state & State_Enabled;
			const QRect iconRect = visualRect(pDock->direction, rect, QRect(rect.left(), rect.top()+(rect.height()-size)/2, size, size));
			icon.paint(pPainter, iconRect, Qt::AlignCenter, bEnabled ? QIcon::Normal : QIcon::Disabled);
			const QRect textRect = visualRect(pDock->direction, rect, rect.adjusted(size+GAP, 0, 0, 0));
			const QString text = pPainter->fontMetrics().elidedText(pDock->title, Qt::ElideRight, textRect.width());
			drawItemText(pPainter, textRect, int(visualAlignment(pDock->direction, Qt::AlignLeft|Qt::AlignVCenter))|Qt::TextShowMnemonic, pDock->palette, bEnabled, text, QPalette::WindowText);
		}

	private:
		const DockIcons* _pIcons;
	};
}

DockIcons::DockIcons(QMainWindow* pWindow, const Docks& docks):
	QObject(pWindow),
	_pWindow(pWindow),
	_pStyle(nullptr),
	_bNewColors(false)
{
	for (const auto& dock : docks)
	{
		_icons[dock.first] = Icons::get(dock.second);
		_docks.push_back(dock.first); // No window icon: a style would draw it in the title of a floating panel, before this one
		connect(dock.first, &QDockWidget::visibilityChanged, &_timer, qOverload<>(&QTimer::start));
		connect(dock.first, &QDockWidget::topLevelChanged, &_timer, qOverload<>(&QTimer::start));
		connect(dock.first, &QDockWidget::dockLocationChanged, &_timer, qOverload<>(&QTimer::start));
	}
	_timer.setSingleShot(true);
	_timer.setInterval(0);
	connect(&_timer, &QTimer::timeout, this, &DockIcons::updateTabs);
	connect(pWindow, &QMainWindow::tabifiedDockWidgetActivated, &_timer, qOverload<>(&QTimer::start));
	pWindow->installEventFilter(this);
	updateStyle();
	updateTabs();
}

DockIcons::~DockIcons()
{
	for (const QPointer<QDockWidget>& pDock : _docks)
	{
		if (pDock)
		{
			pDock->setStyle(nullptr);
		}
	}
	delete _pStyle;
}

bool DockIcons::eventFilter(QObject* pObject, QEvent* pEvent)
{
	if (pObject==_pWindow && pEvent->type()==QEvent::StyleChange)
	{
		updateStyle();
	}
	else if (pObject==_pWindow && (pEvent->type()==QEvent::PaletteChange || pEvent->type()==QEvent::ApplicationPaletteChange || pEvent->type()==QEvent::ThemeChange))
	{
		_bNewColors = true;
		_timer.start();
	}
	else if (!_timer.isActive() && pEvent->type()==(pObject==_pWindow ? QEvent::LayoutRequest : QEvent::Resize))
	{
		_timer.start(); // A tab bar is created or filled when the layout is applied, and it has more or less room
	}
	return QObject::eventFilter(pObject, pEvent);
}

QIcon DockIcons::getIcon(const void* pDock) const
{
	const std::map<const void*, QIcon>::const_iterator it = _icons.find(pDock);
	return it!=_icons.end() ? it->second : QIcon();
}

void DockIcons::updateTabs()
{
	if (_bNewColors)
	{
		// A style keeps the buttons of a title with the colors of the day they were made
		_bNewColors = false;
		updateStyle(true);
	}
	for (QTabBar* pTabBar : _pWindow->findChildren<QTabBar*>(QString(), Qt::FindDirectChildrenOnly))
	{
		// Qt keeps the panel of a tab in its data
		const auto getTabIcon = [this, pTabBar](int tab) {return getIcon(reinterpret_cast<const void*>(pTabBar->tabData(tab).value<quintptr>()));};

		// The names come first: the icons are only shown if no name is cut
		int width = pTabBar->sizeHint().width();
		for (int i=0; i<pTabBar->count(); ++i)
		{
			width += pTabBar->tabIcon(i).isNull() && !getTabIcon(i).isNull() ? pTabBar->iconSize().width()+TAB_GAP : 0;
		}
		const bool bRoom = width<=pTabBar->width();
		for (int i=0; i<pTabBar->count(); ++i)
		{
			const QIcon icon = getTabIcon(i);
			if (!icon.isNull() && pTabBar->tabIcon(i).isNull()==bRoom)
			{
				pTabBar->setTabIcon(i, bRoom ? icon : QIcon());
			}
		}
		pTabBar->installEventFilter(this); // Once: Qt removes the previous one
	}
}

void DockIcons::updateStyle(bool bNewColors)
{
	const QString name = QApplication::style()->name();
	if (_pStyle && name==_styleName && !bNewColors)
	{
		return;
	}
	QStyle* pPrevious = _pStyle;
	_styleName = name;
	_pStyle = new TitleStyle(QStyleFactory::create(name), this); // Without a style, the proxy takes the one of the system
	for (const QPointer<QDockWidget>& pDock : _docks)
	{
		if (pDock)
		{
			pDock->setStyle(_pStyle);
		}
	}
	delete pPrevious;
}
