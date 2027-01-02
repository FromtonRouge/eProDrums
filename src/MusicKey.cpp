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

#include "MusicKey.h"
#include "Icons.h"
#include "SongMusic.h"

#include <QtCore/QCoreApplication>
#include <QtCore/QLocale>
#include <QtCore/QRegularExpression>
#include <QtWidgets/QComboBox>
#include <QtWidgets/QHBoxLayout>
#include <QtWidgets/QLabel>
#include <QtWidgets/QToolButton>

#include <algorithm>

namespace
{
	bool bSolfege = false;

	/// As the guitarists write them
	const char* const MAJOR[] = {"C", "C#", "D", "Eb", "E", "F", "F#", "G", "Ab", "A", "Bb", "B"};
	const char* const MINOR[] = {"C", "C#", "D", "Eb", "E", "F", "F#", "G", "G#", "A", "Bb", "B"};

	QString toSigns(QString note)
	{
		if (bSolfege)
		{
			static const QString NAMES[] = {"La", "Si", "Do", QString::fromUtf8("Ré"), "Mi", "Fa", "Sol"};
			note = NAMES[note[0].unicode()-'A']+note.mid(1);
		}
		return note.replace('#', QChar(0x266F)).replace('b', QChar(0x266D));
	}
}

void MusicKey::setSolfege(bool state)
{
	bSolfege = state;
}

bool MusicKey::isSolfegeLanguage()
{
	const QStringList languages = QLocale::system().uiLanguages();
	switch ((languages.isEmpty() ? QLocale::system() : QLocale(languages.first())).language())
	{
	case QLocale::French:
	case QLocale::Italian:
	case QLocale::Spanish:
	case QLocale::Portuguese:
	case QLocale::Romanian:
	case QLocale::Catalan: return true;
	default: return false;
	}
}

QString MusicKey::getShiftText(int semitones)
{
	return semitones==0 ? QCoreApplication::translate("MusicKey", "Original")
		: std::abs(semitones)==1 ? QCoreApplication::translate("MusicKey", "%1 semitone").arg(semitones>0 ? "+1" : "-1")
		: QCoreApplication::translate("MusicKey", "%1 semitones").arg((semitones>0 ? "+" : "-")+QString::number(std::abs(semitones)));
}

QString MusicKey::getToneText(int semitones)
{
	if (semitones==0)
	{
		return QString();
	}
	const int count = std::abs(semitones);
	const QString number = (count>1 ? QString::number(count/2) : QString())+(count%2==1 ? QString(QChar(0xBD)) : QString());
	const QString tones = count<=2 ? QCoreApplication::translate("MusicKey", "%1 tone").arg(number) : QCoreApplication::translate("MusicKey", "%1 tones").arg(number);
	return semitones>0 ? QCoreApplication::translate("MusicKey", "%1 higher").arg(tones) : QCoreApplication::translate("MusicKey", "%1 lower").arg(tones);
}

int MusicKey::transpose(int key, int semitones)
{
	return key<0 || key>=COUNT ? int(UNKNOWN) : key/12*12+((key%12+semitones)%12+12)%12;
}

QString MusicKey::toId(int key)
{
	return key<0 || key>=COUNT ? QString() : key<12 ? QString(MAJOR[key]) : MINOR[key-12]+QString("m");
}

QString MusicKey::getName(int key)
{
	if (key<0 || key>=COUNT)
	{
		return QString();
	}
	const QString note = toSigns(key<12 ? MAJOR[key] : MINOR[key-12]);
	return key<12 ? note : QCoreApplication::translate("MusicKey", "%1 minor").arg(note);
}

int MusicKey::find(const QString& text)
{
	static const QRegularExpression pattern("^\\s*(do|r[\\x{E9}e]|mi|fa|sol|la|si|[a-g])\\s*([#\\x{266F}b\\x{266D}]?)\\s*(m|min|minor|mineur|maj|major|majeur)?\\s*$", QRegularExpression::CaseInsensitiveOption);
	const QRegularExpressionMatch match = pattern.match(text);
	if (!match.hasMatch())
	{
		return UNKNOWN;
	}
	static const QStringList NOTES = {"do", "re", "mi", "fa", "sol", "la", "si"};
	static const int SEMITONES[] = {0, 2, 4, 5, 7, 9, 11};
	const QString note = match.captured(1).toLower().replace(QChar(0xE9), 'e');
	const int index = note.size()==1 ? (note[0].unicode()-'a'+5)%7 : int(NOTES.indexOf(note));
	const QString sign = match.captured(2);
	const int shift = sign.isEmpty() ? 0 : sign=="#" || sign==QString(QChar(0x266F)) ? 1 : -1;
	const QString mode = match.captured(3);
	const bool bMinor = mode=="m" || mode.startsWith("min", Qt::CaseInsensitive);
	return transpose(SEMITONES[index]+(bMinor ? 12 : 0), shift);
}

QString MusicKey::getText(int key, int semitones)
{
	if (key<0 || key>=COUNT)
	{
		return getShiftText(semitones);
	}
	return semitones==0 ? getName(key) : QString("%1 %2 %3 (%4%5)").arg(getName(key), QString(QChar(0x2192)), getName(transpose(key, semitones)), semitones>0 ? "+" : "-").arg(std::abs(semitones));
}

KeyControl::KeyControl(const QString& name, QWidget* pParent): QWidget(pParent),
	_value(0),
	_songKey(MusicKey::UNKNOWN),
	_bShort(false)
{
	setObjectName("widgetKey"+name);
	QHBoxLayout* pLayout = new QHBoxLayout(this);
	pLayout->setContentsMargins(0, 0, 0, 0);
	pLayout->setSpacing(4);
	const auto createButton = [this, &name](const char* szName, const QString& text, const QString& tip)
	{
		QToolButton* pButton = new QToolButton(this);
		pButton->setObjectName(szName+name);
		pButton->setText(text);
		pButton->setToolTip(tip);
		pButton->setAccessibleName(tip);
		pButton->setFocusPolicy(Qt::NoFocus);
		return pButton;
	};
	_pButtonDown = createButton("buttonKeyDown", "-", tr("One semitone lower"));
	_pButtonUp = createButton("buttonKeyUp", "+", tr("One semitone higher"));
	_pButtonOriginal = createButton("buttonKeyOriginal", tr("Original"), tr("Back to the key of the song"));
	_pButtonOriginal->setAutoRaise(true);
	_pLabel = new QLabel(this);
	_pLabel->setObjectName("labelKey"+name);
	_pLabel->setAlignment(Qt::AlignCenter);
	connect(_pButtonDown, &QToolButton::clicked, this, [this]() {change(_value-1);});
	connect(_pButtonUp, &QToolButton::clicked, this, [this]() {change(_value+1);});
	connect(_pButtonOriginal, &QToolButton::clicked, this, [this]() {change(0);});
	pLayout->addWidget(_pButtonDown);
	pLayout->addWidget(_pLabel, 1);
	pLayout->addWidget(_pButtonUp);
	pLayout->addWidget(_pButtonOriginal);
	update();
}

void KeyControl::setValue(int semitones)
{
	_value = std::clamp(semitones, -SongMusic::MAX_KEY, int(SongMusic::MAX_KEY));
	update();
}

void KeyControl::setSongKey(int key)
{
	_songKey = key;
	update();
}

void KeyControl::setShort(bool state)
{
	_bShort = state;
	update();
}

QString KeyControl::getText(int semitones) const
{
	return _bShort ? QString("%1%2").arg(semitones>0 ? "+" : semitones<0 ? QString(QChar(0x2212)) : QString()).arg(std::abs(semitones)) : MusicKey::getText(_songKey, semitones);
}

void KeyControl::change(int semitones)
{
	const int previous = _value;
	setValue(semitones);
	if (_value!=previous)
	{
		emit signalChanged(_value);
	}
}

void KeyControl::update()
{
	// The same width for all the keys: the button must stay under the mouse
	int width = 0;
	for (int i=-SongMusic::MAX_KEY; i<=SongMusic::MAX_KEY; ++i)
	{
		width = std::max(width, _pLabel->fontMetrics().horizontalAdvance(getText(i)));
	}
	_pLabel->setMinimumWidth(width+8);
	_pLabel->setText(getText(_value));
	_pLabel->setToolTip(_value==0 ? tr("The key of the song") : MusicKey::getToneText(_value));
	for (QToolButton* pButton : {_pButtonDown, _pButtonUp}) // The font can change
	{
		pButton->setFixedWidth(pButton->fontMetrics().horizontalAdvance("+")+18);
	}
	_pButtonDown->setEnabled(_value>-SongMusic::MAX_KEY);
	_pButtonUp->setEnabled(_value<SongMusic::MAX_KEY);
	_pButtonOriginal->setEnabled(_value!=0);
}

QComboBox* KeyControl::createSongKeys(QWidget* pParent)
{
	QComboBox* pComboBox = new QComboBox(pParent);
	pComboBox->addItem(tr("Not known"), int(MusicKey::UNKNOWN));
	for (int i=0; i<MusicKey::COUNT; ++i)
	{
		pComboBox->addItem(MusicKey::getName(i), i);
	}
	pComboBox->setMaxVisibleItems(MusicKey::COUNT+1);
	pComboBox->setToolTip(tr("Only for the names: the one of the song, that a guitarist can tell you. eProDrums then shows the key that they must play"));
	return pComboBox;
}
