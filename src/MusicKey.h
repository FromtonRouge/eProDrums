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

#include <QtCore/QString>
#include <QtWidgets/QWidget>

class QComboBox;
class QLabel;
class QToolButton;

/**
 * Names of the keys, and the key of a song which is played higher or lower.
 */
class MusicKey
{
public:
	static constexpr int UNKNOWN = -1;
	static constexpr int COUNT = 24;	///< 12 major keys from C, then 12 minor ones

	/// @return "-3 semitones", "Original"
	static QString getShiftText(int semitones);

	/// @return "1½ tones lower", empty for 0
	static QString getToneText(int semitones);

	/// Key of a song after the change
	static int transpose(int key, int semitones);

	/// For the user: "C♯ minor", or "Do♯ mineur" when the notes have these names in the language of the computer
	static QString getName(int key);

	/// "C#m", for the files and for the agents
	static QString toId(int key);

	/// @param text "C#m", "Db", "F# minor", "Do# mineur"... @return UNKNOWN if it is not a key
	static int find(const QString& text);

	/// @return "E → C♯ (-3)" if the key of the song is known, or the same thing as getShiftText()
	static QString getText(int key, int semitones);

	/// Do, Ré, Mi instead of C, D, E
	static void setSolfege(bool state);
	static bool isSolfegeLanguage();
};

/**
 * "-", the key and "+": the key of the music, by semitones.
 */
class KeyControl : public QWidget
{
	Q_OBJECT

signals:
	void signalChanged(int semitones);	///< By the user

public:
	/// @param pName The buttons have this name after "buttonKeyDown", "buttonKeyUp"..., for the guides
	KeyControl(const QString& name, QWidget* pParent=nullptr);

	void setValue(int semitones);
	int getValue() const {return _value;}

	/// @param key Key of the song, MusicKey::UNKNOWN if the user has not told it
	void setSongKey(int key);

	/// Only the number of semitones: the keys are written beside
	void setShort(bool state);

	/// Key of a song, chosen by the user. Its data is MusicKey::UNKNOWN for the first choice
	static QComboBox* createSongKeys(QWidget* pParent);

private:
	QString getText(int semitones) const;
	void change(int semitones);
	void update();

private:
	int				_value;
	int				_songKey;
	bool			_bShort;
	QToolButton*	_pButtonDown;
	QLabel*			_pLabel;
	QToolButton*	_pButtonUp;
	QToolButton*	_pButtonOriginal;
};
