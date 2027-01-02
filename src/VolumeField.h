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

#include <QtWidgets/QLabel>

#include <optional>

class QLineEdit;

/**
 * Volume of a line of the mixer, "-6 dB". A click on it, and the user types another one.
 */
class VolumeField : public QLabel
{
	Q_OBJECT

signals:
	void signalVolume(int volume);
	void signalFinished();	///< With Enter or Esc, after signalVolume(): the focus can go back to the slider

public:
	explicit VolumeField(QWidget* pParent=nullptr);

	/// @param text First characters, already typed on the slider. Empty: the current volume is selected
	void edit(const QString& text=QString());

	void setRange(int minimum, int maximum);

	/// Gray: another sound is solo. It can still be changed
	void setSilenced(bool state);
	bool isSilenced() const;

	/**
	 * Reads "-6", "+3 dB", "-4,5"...
	 * @return Nothing if it is not a number. Without a sign, a number which is too high is a negative one: nobody wants the maximum when the minus is forgotten
	 */
	static std::optional<int> parse(const QString& text, int minimum, int maximum);

protected:
	void mousePressEvent(QMouseEvent* pEvent) override;
	void paintEvent(QPaintEvent* pEvent) override;
	void moveEvent(QMoveEvent* pEvent) override;
	void resizeEvent(QResizeEvent* pEvent) override;
	void hideEvent(QHideEvent* pEvent) override;
	bool eventFilter(QObject* pObject, QEvent* pEvent) override;

private:
	enum End
	{
		ACCEPTED,
		CANCELLED,
		LEFT		///< The user does something else: what was typed is used, but nothing changes if nothing was typed
	};
	void finish(End end);
	void placeEditor();

private:
	QLineEdit*	_pEditor;	///< Only while the user types
	QString		_first;		///< What was in the editor before the user types
	int			_minimum;
	int			_maximum;
};
