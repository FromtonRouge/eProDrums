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
#include <QtWidgets/QProxyStyle>
#include <QtWidgets/QStyleFactory>
#include <QtWidgets/QStyleOption>

namespace
{
	const char* const SETTING("Theme");
	const char* const KEYS[Theme::TYPE_COUNT] = {"system", "light", "dark"};

	/// Fusion draws a checked button nearly as the other ones, mostly in the dark theme: it gets the color of a selection, as in Windows 11
	class FusionStyle : public QProxyStyle
	{
	public:
		FusionStyle():QProxyStyle(QStyleFactory::create("fusion")) {}

		void drawPrimitive(PrimitiveElement element, const QStyleOption* pOption, QPainter* pPainter, const QWidget* pWidget) const override
		{
			const bool bButton = element==PE_PanelButtonCommand || element==PE_PanelButtonTool || element==PE_IndicatorButtonDropDown;
			const QStyleOptionButton* pButton = element==PE_PanelButtonCommand ? qstyleoption_cast<const QStyleOptionButton*>(pOption) : nullptr;
			if (!bButton || !(pOption->state & State_On))
			{
				QProxyStyle::drawPrimitive(element, pOption, pPainter, pWidget);
			}
			else if (pButton)
			{
				drawChecked(*pButton, element, pPainter, pWidget);
			}
			else
			{
				drawChecked(*pOption, element, pPainter, pWidget);
			}
		}

		void drawControl(ControlElement element, const QStyleOption* pOption, QPainter* pPainter, const QWidget* pWidget) const override
		{
			const QStyleOptionButton* pButton = element==CE_PushButtonLabel ? qstyleoption_cast<const QStyleOptionButton*>(pOption) : nullptr;
			const QStyleOptionToolButton* pToolButton = element==CE_ToolButtonLabel ? qstyleoption_cast<const QStyleOptionToolButton*>(pOption) : nullptr;
			if (pButton && (pButton->state & State_On))
			{
				QStyleOptionButton option(*pButton);
				option.palette.setColor(QPalette::ButtonText, getColor(*pButton, QPalette::HighlightedText));
				QProxyStyle::drawControl(element, &option, pPainter, pWidget);
			}
			else if (pToolButton && (pToolButton->state & State_On))
			{
				QStyleOptionToolButton option(*pToolButton);
				option.palette.setColor(QPalette::ButtonText, getColor(*pToolButton, QPalette::HighlightedText));
				QProxyStyle::drawControl(element, &option, pPainter, pWidget);
			}
			else
			{
				QProxyStyle::drawControl(element, pOption, pPainter, pWidget);
			}
		}

	private:
		/// The same one when YARG is in front of this window
		static QColor getColor(const QStyleOption& option, QPalette::ColorRole role) {return option.palette.color(option.state & State_Enabled ? QPalette::Active : QPalette::Disabled, role);}

		template<class T> void drawChecked(const T& source, PrimitiveElement element, QPainter* pPainter, const QWidget* pWidget) const
		{
			T option(source);
			option.palette.setColor(QPalette::Button, getColor(source, QPalette::Highlight));
			option.state &= ~State_On; // It would be darker
			option.state |= State_Raised;
			QProxyStyle::drawPrimitive(element, &option, pPainter, pWidget);
		}
	};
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
	static const QString defaultStyle = getStyleName();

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
	if (style.compare("fusion", Qt::CaseInsensitive)==0)
	{
		if (!dynamic_cast<FusionStyle*>(QApplication::style())) {QApplication::setStyle(createFusionStyle());}
	}
	else if (getStyleName().compare(style, Qt::CaseInsensitive)!=0)
	{
		QApplication::setStyle(style);
	}
}

QStyle* Theme::createFusionStyle() {return new FusionStyle();}

QString Theme::getStyleName()
{
	const QStyle* pStyle = QApplication::style();
	const QProxyStyle* pProxy = qobject_cast<const QProxyStyle*>(pStyle);
	return (pProxy ? pProxy->baseStyle() : pStyle)->name();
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
