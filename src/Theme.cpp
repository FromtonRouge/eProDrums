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

#include "Theme.h"

#include <QtCore/QObject>
#include <QtCore/QSettings>
#include <QtGui/QStyleHints>
#include <QtWidgets/QApplication>
#include <QtWidgets/QStyle>

namespace
{
	const char* const SETTING("Theme");
	const char* const KEYS[Theme::TYPE_COUNT] = {"system", "light", "dark"};
}

Theme::Type Theme::getSelected()
{
	const QString& key = QSettings().value(SETTING).toString();
	for (int i=0; i<TYPE_COUNT; ++i)
	{
		if (key==KEYS[i])
		{
			return Type(i);
		}
	}
	return SYSTEM;
}

void Theme::select(Type type)
{
	QSettings().setValue(SETTING, KEYS[type]);
	apply(type);
}

void Theme::apply(Type type)
{
	static const QString defaultStyle = QApplication::style()->name();

	Qt::ColorScheme scheme = Qt::ColorScheme::Unknown; // Same as the system
	if (type==LIGHT)
	{
		scheme = Qt::ColorScheme::Light;
	}
	else if (type==DARK)
	{
		scheme = Qt::ColorScheme::Dark;
	}
	QApplication::styleHints()->setColorScheme(scheme);

	// The style of Windows 10 is always light
	const bool bFusion = type==DARK && defaultStyle.compare("windowsvista", Qt::CaseInsensitive)==0;
	const QString style = bFusion ? QString("fusion") : defaultStyle;
	if (QApplication::style()->name().compare(style, Qt::CaseInsensitive)!=0)
	{
		QApplication::setStyle(style);
	}
}

QString Theme::getName(Type type)
{
	switch (type)
	{
	case LIGHT: return QObject::tr("Light");
	case DARK: return QObject::tr("Dark");
	default: return QObject::tr("Same as the System");
	}
}
