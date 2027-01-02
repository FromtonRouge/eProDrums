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

#include "Theme.h"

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
	const char* ICONS_ONLY = "iconsOnly";	// Property of a tab bar

	/// To ask a tab bar the size of its tabs, which is protected
	class TabSizes : public QTabBar
	{
	public:
		static QSize get(const QTabBar* pTabBar, int tab) {return (pTabBar->*&TabSizes::tabSizeHint)(tab);}
	};

	/// The title of a panel with its icon before the text, and its tab with the icon alone
	class TitleStyle : public QProxyStyle
	{
	public:
		TitleStyle(QStyle* pBase, const DockIcons* pIcons): QProxyStyle(pBase), _pIcons(pIcons) {}

		QSize sizeFromContents(ContentsType type, const QStyleOption* pOption, const QSize& size, const QWidget* pWidget) const override
		{
			const QStyleOptionTab* pTab = type==CT_TabBarTab ? getIconTab(pOption, pWidget) : nullptr;
			const int textWidth = pTab ? pWidget->fontMetrics().size(Qt::TextShowMnemonic, pTab->text).width()+TAB_GAP : 0;
			return QProxyStyle::sizeFromContents(type, pOption, size-QSize(textWidth, 0), pWidget);
		}

		void drawControl(ControlElement element, const QStyleOption* pOption, QPainter* pPainter, const QWidget* pWidget) const override
		{
			const QStyleOptionTab* pTab = element==CE_TabBarTabLabel ? getIconTab(pOption, pWidget) : nullptr;
			if (pTab)
			{
				const QRect rect = QStyle::alignedRect(pTab->direction, Qt::AlignCenter, pTab->iconSize, pTab->rect);
				pTab->icon.paint(pPainter, rect, Qt::AlignCenter, pTab->state & State_Enabled ? QIcon::Normal : QIcon::Disabled);
				return;
			}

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
		/// @return The tab if only its icon is shown, null otherwise
		static const QStyleOptionTab* getIconTab(const QStyleOption* pOption, const QWidget* pWidget)
		{
			const QStyleOptionTab* pTab = pWidget && DockIcons::hasIconsOnly(pWidget) ? qstyleoption_cast<const QStyleOptionTab*>(pOption) : nullptr;
			return pTab && !pTab->icon.isNull() && !(pTab->state & State_Selected) ? pTab : nullptr;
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
	for (QTabBar* pTabBar : _pWindow->findChildren<QTabBar*>(QString(), Qt::FindDirectChildrenOnly))
	{
		pTabBar->setStyle(nullptr);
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

bool DockIcons::hasIconsOnly(const QWidget* pTabBar)
{
	return pTabBar->property(ICONS_ONLY).toBool();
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

		// Everything if there is enough room, then the names without the icons, then the icons with the name of the selected tab
		if (pTabBar->style()!=_pStyle)
		{
			pTabBar->setStyle(_pStyle);
		}
		const bool bWasIconsOnly = hasIconsOnly(pTabBar);
		pTabBar->setProperty(ICONS_ONLY, false); // To know the size of the names
		int names = 0;
		int icons = 0;
		for (int i=0; i<pTabBar->count(); ++i)
		{
			const int iconWidth = pTabBar->iconSize().width()+TAB_GAP;
			names += pTabBar->isTabVisible(i) ? TabSizes::get(pTabBar, i).width()-(pTabBar->tabIcon(i).isNull() ? 0 : iconWidth) : 0;
			icons += pTabBar->isTabVisible(i) && !getTabIcon(i).isNull() ? iconWidth : 0;
		}
		const bool bIconsOnly = names>pTabBar->width();
		const bool bIcons = bIconsOnly || names+icons<=pTabBar->width();
		pTabBar->setProperty(ICONS_ONLY, bIconsOnly);
		for (int i=0; i<pTabBar->count(); ++i)
		{
			const QIcon icon = getTabIcon(i);
			if (!icon.isNull() && (bIconsOnly!=bWasIconsOnly || pTabBar->tabIcon(i).isNull()==bIcons))
			{
				pTabBar->setTabIcon(i, QIcon()); // The size of a tab is only computed again when it gets or loses its icon
				pTabBar->setTabIcon(i, bIcons ? icon : QIcon());
			}
		}
		pTabBar->installEventFilter(this); // Once: Qt removes the previous one
	}
}

void DockIcons::updateStyle(bool bNewColors)
{
	const QString name = Theme::getStyleName();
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
	for (QTabBar* pTabBar : _pWindow->findChildren<QTabBar*>(QString(), Qt::FindDirectChildrenOnly))
	{
		pTabBar->setStyle(_pStyle);
	}
	delete pPrevious;
}
