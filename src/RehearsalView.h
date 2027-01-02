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

#include <QtGui/QPixmap>
#include <QtWidgets/QWidget>

#include <functional>
#include <vector>

class KeyControl;
class QCheckBox;
class QLabel;
class QMenu;
class QPushButton;
class Rehearsal;

/**
 * The next song of a rehearsal, over the score: readable from the drum kit. Space starts it.
 */
class RehearsalView : public QWidget
{
	Q_OBJECT

public:
	/// @param pParent The view of the score
	RehearsalView(Rehearsal* pRehearsal, QWidget* pParent);

	/// @param size In pixels of the screen. Null if the song has no cover, or if it is not read yet
	std::function<QPixmap(const QString& songId, int size)> getCover;

	/// A small button over the score, to come back to the presentation of the song
	void showBack(bool state);

	void updateContent();

protected:
	bool eventFilter(QObject* pObject, QEvent* pEvent) override;
	bool event(QEvent* pEvent) override;
	void keyPressEvent(QKeyEvent* pEvent) override;
	void paintEvent(QPaintEvent*) override;
	void resizeEvent(QResizeEvent*) override;
	void changeEvent(QEvent* pEvent) override;
	void wheelEvent(QWheelEvent* pEvent) override;
	void mousePressEvent(QMouseEvent* pEvent) override;

private:
	QPushButton* createButton(const char* pName, const QString& text, const QString& toolTip, const std::function<void()>& function);
	void updateSizes();
	void fillSections();
	void fillSpeeds();

private:
	Rehearsal*		_pRehearsal;
	QLabel*			_pCover;
	QLabel*			_pNumber;
	QLabel*			_pTitle;
	QLabel*			_pArtist;
	QLayout*				_pSettingsLayout;
	KeyControl*		_pKey;
	QLabel*			_pKeyText;
	QPushButton*	_pTempo;
	QMenu*			_pMenuSpeeds;
	QLabel*			_pBand;
	QLabel*			_pNote;
	QLabel*			_pMessage;
	QLabel*			_pFrom;
	QPushButton*	_pSection;
	QMenu*			_pMenuSections;
	QCheckBox*		_pLoop;
	QPushButton*	_pStart;
	QPushButton*	_pPrevious;
	QPushButton*	_pSkip;
	QPushButton*	_pScore;
	QPushButton*	_pLyrics;
	QPushButton*	_pEnd;
	QLabel*			_pNext;
	QPushButton*	_pBack;
	std::vector<QWidget*>	_texts;	///< As large as the view allows it
};
