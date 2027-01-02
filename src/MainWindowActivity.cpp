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
#include "MainWindow.h"

#include "ActivityBar.h"
#include "Exercises.h"
#include "Settings.h"
#include "Songs.h"
#include "SongsWidget.h"

#include <QtCore/QSettings>
#include <QtWidgets/QMenuBar>
#include <QtWidgets/QTabBar>

namespace
{
	const QString KEY_ACTIVITY("activity");

	/// The first display of an activity
	struct ActivityDisplay
	{
		QStringList panels; ///< The first one is in front
		QString center;
		int page; ///< Of the list of the songs
	};

	const ActivityDisplay& getDisplay(int activity)
	{
		static const ActivityDisplay DISPLAYS[ActivityBar::TYPE_COUNT] =
		{
			{{"dockWidgetSlots", "dockWidgetTiming", "dockWidgetAnalysis", "dockWidgetPadSettings"}, "graph", 0},
			{{"dockWidgetExercises", "dockWidgetMetronome", "dockWidgetMixer", "dockWidgetWeek"}, "score", 0},
			{{"dockWidgetSong", "dockWidgetWeek", "dockWidgetMixer", "dockWidgetSlots"}, "songs", 0},
			{{"dockWidgetMixer", "dockWidgetMetronome"}, "songs", 1},
			{{"dockWidgetSlots", "dockWidgetMetronome", "dockWidgetMixer", "dockWidgetTiming", "dockWidgetSong", "dockWidgetExercises", "dockWidgetAnalysis", "dockWidgetWeek", "dockWidgetPadSettings"}, "graph", 0}
		};
		return DISPLAYS[activity];
	}

	/// The display with everything keeps the names of the time when it was the only one
	QString getLayoutKey(int activity, const QString& name)
	{
		return activity==ActivityBar::EVERYTHING ? name : "activities/"+ActivityBar::getKey(ActivityBar::Type(activity))+"/"+name;
	}
}

void MainWindow::createActivityBar()
{
	// The menus of a Mac are not in the window: no place there
	const bool bMenuBar = !menuBar()->isNativeMenuBar();
	_pActivityBar = new ActivityBar(bMenuBar ? menuBar() : nullptr, this);
	if (bMenuBar)
	{
		menuBar()->setCornerWidget(_pActivityBar);
	}
	else
	{
		toolBar->addSeparator();
		toolBar->addWidget(_pActivityBar);
	}
	connect(_pActivityBar, &ActivityBar::signalActivity, this, &MainWindow::selectActivity);

	for (QDockWidget* pDock : findChildren<QDockWidget*>(QString(), Qt::FindDirectChildrenOnly))
	{
		connect(pDock->toggleViewAction(), &QAction::triggered, this, [this, pDock](bool bShown)
		{
			if (bShown)
			{
				_chosenPanels.insert(pDock);
			}
		});
		connect(pDock, &QDockWidget::visibilityChanged, this, [this, pDock]()
		{
			if (pDock->isHidden()) // Not only behind another tab
			{
				_chosenPanels.erase(pDock);
			}
		});
	}

	connect(this, &QMainWindow::tabifiedDockWidgetActivated, this, [this](QDockWidget* pDock)
	{
		_pFrontPanel = _chosenPanels.count(pDock)!=0 ? pDock : _pFrontPanel;
	});

	const int activity = ActivityBar::findKey(_pSettings->getQSettings()->value(KEY_ACTIVITY).toString());
	_activity = activity==ActivityBar::TYPE_COUNT ? int(ActivityBar::EVERYTHING) : activity;
	_pActivityBar->setActivity(ActivityBar::Type(_activity));
	resetLayout();
	restoreLayout();
	updateChosenPanels();
	showActivityCenter();
}

/**
 * The panels come back as the user left them in this activity.
 */
void MainWindow::selectActivity(int activity)
{
	if (activity!=_activity)
	{
		showFullScreenScore(false);
		setUpdatesEnabled(false); // Only one change on the screen
		_activityCenters[_activity] = std::make_pair(getCenterName(), _pSongs->getWidget()->getPage());
		saveLayout();
		_activity = activity;
		_pSettings->getQSettings()->setValue(KEY_ACTIVITY, ActivityBar::getKey(ActivityBar::Type(activity)));
		if (getLayoutSetting("windowState").toByteArray().isEmpty())
		{
			resetLayout();
		}
		restoreLayout();
		updateChosenPanels();
		showActivityCenter();
		setUpdatesEnabled(true);
	}
	_pActivityBar->setActivity(ActivityBar::Type(activity));
}

QString MainWindow::getActivity() const {return ActivityBar::getKey(ActivityBar::Type(_activity));}

QString MainWindow::getCenterName() const
{
	return isSongsVisible() ? "songs" : _pGrapSubWindow->isHidden() ? "score" : "graph";
}

/// What was in the center the last time, since the start of the application
void MainWindow::showActivityCenter()
{
	const ActivityDisplay& display = getDisplay(_activity);
	const auto it = _activityCenters.find(_activity);
	const QString center = it==_activityCenters.end() ? display.center : it->second.first;
	_pSongs->getWidget()->showPage(it==_activityCenters.end() ? display.page : it->second.second); // Also for the button Songs
	if (center=="songs")
	{
		showSongList();
	}
	else
	{
		showScore(center=="score");
	}
}

/// Asked by the user: it is still there when this activity comes back
void MainWindow::showPanel(QDockWidget* pDock)
{
	_chosenPanels.insert(pDock);
	pDock->show();
	raisePanel(pDock);
}

QStringList MainWindow::getDefaultPanels() const {return getDisplay(_activity).panels;}

QVariant MainWindow::getLayoutSetting(const QString& name) const
{
	return _pSettings->getQSettings()->value(getLayoutKey(_activity, name));
}

void MainWindow::saveLayout()
{
	QStringList names;
	QDockWidget* pFront = _pFrontPanel ? _pFrontPanel : findChild<QDockWidget*>(getDefaultPanels().front()); // Before the changes
	bool bClosed = false;
	for (QDockWidget* pDock : findChildren<QDockWidget*>())
	{
		names << pDock->objectName();
		if (_activity!=ActivityBar::EVERYTHING && !pDock->isHidden() && _chosenPanels.count(pDock)==0)
		{
			pDock->hide(); // Opened by a command, for example Practice from a song: an activity keeps only the panels chosen by the user
			bClosed = true;
		}
	}
	if (bClosed && !pFront->isHidden())
	{
		raisePanel(pFront); // Otherwise Qt has chosen another one
	}
	QSettings* pSettings = _pSettings->getQSettings();
	pSettings->setValue(getLayoutKey(_activity, "windowState"), saveState(LAYOUT_VERSION));
	pSettings->setValue(getLayoutKey(_activity, "windowDocks"), names);
}

/// The panels which are displayed are the ones of this activity
void MainWindow::updateChosenPanels()
{
	_chosenPanels.clear();
	for (QDockWidget* pDock : findChildren<QDockWidget*>(QString(), Qt::FindDirectChildrenOnly))
	{
		if (!pDock->isHidden())
		{
			_chosenPanels.insert(pDock);
		}
	}

	// The last tab bars are the right ones: the previous ones are not deleted yet
	_pFrontPanel = nullptr;
	for (const QTabBar* pTabBar : findChildren<QTabBar*>(QString(), Qt::FindDirectChildrenOnly))
	{
		for (QDockWidget* pDock : findChildren<QDockWidget*>(QString(), Qt::FindDirectChildrenOnly))
		{
			if (!pDock->isHidden() && pDock->windowTitle()==pTabBar->tabText(pTabBar->currentIndex()))
			{
				_pFrontPanel = pDock;
			}
		}
	}
}

/// In front of the other tabs, as a click on its tab: raise() does nothing if this dock is already the last child of the window
void MainWindow::raisePanel(QDockWidget* pDock)
{
	pDock->raise();
	for (QTabBar* pTabBar : findChildren<QTabBar*>(QString(), Qt::FindDirectChildrenOnly))
	{
		for (int i=0; i<pTabBar->count(); ++i)
		{
			if (pTabBar->tabText(i)==pDock->windowTitle())
			{
				pTabBar->setCurrentIndex(i);
			}
		}
	}
}
