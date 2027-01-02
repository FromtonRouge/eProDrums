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
#include "ActivityBar.h"

#include "Icons.h"

#include <QtCore/QCoreApplication>
#include <QtGui/QAction>
#include <QtGui/QResizeEvent>
#include <QtWidgets/QButtonGroup>
#include <QtWidgets/QHBoxLayout>
#include <QtWidgets/QMenuBar>
#include <QtWidgets/QPushButton>
#include <QtWidgets/QStyle>
#include <QtWidgets/QStyleOptionMenuItem>

ActivityBar::ActivityBar(QMenuBar* pMenuBar, QWidget* pParent)
	: QWidget(pParent)
	, _pMenuBar(pMenuBar)
{
	setObjectName("activityBar");
	struct Button
	{
		Icons::Type icon;
		QString name;
		QString toolTip;
	};
	const Button BUTTONS[TYPE_COUNT] =
	{
		{Icons::KICK_DRUM, tr("Drum Kit"), tr("Set up the drum kit: the graph, the slots and their settings")},
		{Icons::DRUM, tr("Practice"), tr("Play exercises: the score, the exercises and the metronome")},
		{Icons::GAME, tr("YARG"), tr("Play in YARG: the songs and their results")},
		{Icons::BAND, tr("Rehearsal"), tr("Prepare a rehearsal with the band: the setlists and the mixer")},
		{Icons::LAYOUT, tr("Everything"), tr("All the panels")}
	};
	QHBoxLayout* pLayout = new QHBoxLayout(this);
	pLayout->setContentsMargins(0, 3, 6, 0);
	pLayout->setSpacing(4);
	QButtonGroup* pGroup = new QButtonGroup(this);
	for (int i=0; i<TYPE_COUNT; ++i)
	{
		QPushButton* pButton = new QPushButton(Icons::getCheckable(BUTTONS[i].icon), BUTTONS[i].name, this);
		pButton->setObjectName("buttonActivity_"+getKey(Type(i)));
		pButton->setAccessibleName(BUTTONS[i].name);
		pButton->setToolTip("<b>"+BUTTONS[i].name+"</b><br>"+BUTTONS[i].toolTip);
		pButton->setCheckable(true);
		pButton->setFocusPolicy(Qt::TabFocus); // A field which is edited keeps the keyboard
		pGroup->addButton(pButton);
		pLayout->addWidget(pButton);
		_buttons.push_back(pButton);
		connect(pButton, &QPushButton::clicked, this, [this, i]() {emit signalActivity(i);});
	}
	if (_pMenuBar)
	{
		_pMenuBar->installEventFilter(this);
	}
}

QString ActivityBar::getKey(Type type)
{
	const char* KEYS[TYPE_COUNT] = {"drum_kit", "practice", "yarg", "rehearsal", "everything"};
	return KEYS[type];
}

ActivityBar::Type ActivityBar::findKey(const QString& key)
{
	int type = 0;
	while (type<TYPE_COUNT && getKey(Type(type))!=key)
	{
		++type;
	}
	return Type(type);
}

void ActivityBar::setActivity(Type type)
{
	_buttons[type]->setChecked(true);
	if (_pMenuBar)
	{
		// The names can change: a menu bar only places its widgets again when its size changes
		QResizeEvent event(_pMenuBar->size(), _pMenuBar->size());
		QCoreApplication::sendEvent(_pMenuBar, &event);
	}
}

bool ActivityBar::eventFilter(QObject* pObject, QEvent* pEvent)
{
	// Before the menu bar places this widget
	if (pObject==_pMenuBar && (pEvent->type()==QEvent::Resize || pEvent->type()==QEvent::Show || pEvent->type()==QEvent::FontChange || pEvent->type()==QEvent::StyleChange))
	{
		updateNames();
	}
	return QWidget::eventFilter(pObject, pEvent);
}

void ActivityBar::updateNames()
{
	// Same size as in QMenuBar, which does not tell the one of a menu without room
	const QStyle* pStyle = _pMenuBar->style();
	QStyleOptionMenuItem option;
	option.initFrom(_pMenuBar);
	int menus = 2*(pStyle->pixelMetric(QStyle::PM_MenuBarPanelWidth, &option, _pMenuBar)+pStyle->pixelMetric(QStyle::PM_MenuBarHMargin, &option, _pMenuBar));
	for (const QAction* pAction : _pMenuBar->actions())
	{
		if (pAction->isVisible())
		{
			option.text = pAction->text();
			const QSize size = _pMenuBar->fontMetrics().size(Qt::TextShowMnemonic, option.text);
			menus += pStyle->sizeFromContents(QStyle::CT_MenuBarItem, &option, size, _pMenuBar).width()+pStyle->pixelMetric(QStyle::PM_MenuBarItemSpacing, &option, _pMenuBar);
		}
	}
	for (QPushButton* pButton : _buttons)
	{
		pButton->setText(pButton->accessibleName());
	}
	if (menus+sizeHint().width()>_pMenuBar->width())
	{
		for (QPushButton* pButton : _buttons)
		{
			pButton->setText(pButton->isChecked() ? pButton->accessibleName() : QString());
		}
	}
}
