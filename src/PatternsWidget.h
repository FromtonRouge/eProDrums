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

#include "Songs.h"

#include <QtWidgets/QWidget>

class ColumnFlow;
class QComboBox;
class QGridLayout;
class QLabel;
class QLayout;
class QPushButton;
class QVBoxLayout;
class SongPreview;
class SongTagsView;

/**
 * The patterns to work on, found in several songs: what is missed, why, and the exercises.
 */
class PatternsWidget : public QWidget
{
	Q_OBJECT

public:
	PatternsWidget(Songs* pSongs, QWidget* pParent);

	void setScope(Songs::Scope scope);
	Songs::Scope getScope() const {return _scope;}

	static const int MAX_PATTERNS = 6;

	/// Show Score and Practice. @param name End of the names of the buttons. @param pParent Also for the error messages
	static QLayout* createButtons(Songs* pSongs, const QString& family, const QString& name, QWidget* pParent);

public slots:
	/// Only when it is visible
	void updatePatterns();

protected:
	void showEvent(QShowEvent* pEvent) override;
	bool eventFilter(QObject* pObject, QEvent* pEvent) override;

private:
	QLabel* addTitle(const QString& text);
	QLabel* addText(const QString& name, const QString& text, bool bRich=false);
	void connectSongs(QLabel* pLabel);
	void addTask(const Songs::Task& task);
	void addPattern(const SongAnalysis::WeakPattern& pattern);
	void addPractice(const SongHistory::Practice& practice);
	void addYargExercise();
	QString getSongLinks(const QStringList& songIds) const;

private:
	Songs*			_pSongs;
	Songs::Scope	_scope;
	bool			_bUpdating;
	QComboBox*		_pComboDays;
	QComboBox*		_pComboKit;
	QWidget*		_pFilter;
	QLabel*			_pLabelCount;
	QLabel*			_pLabelMessage;
	QWidget*		_pContent;		///< Replaced each time
	ColumnFlow*		_pFlow;
	QVBoxLayout*	_pLayoutContent;
};

/**
 * Tab Song: the report of one song, what to expect if it was never played, or the patterns of several ones.
 */
class SongTab : public QWidget
{
	Q_OBJECT

public:
	enum Page
	{
		PAGE_SONG,
		PAGE_ALL,
		PAGE_SELECTED
	};

	SongTab(Songs* pSongs, SongWidget* pSongWidget, QWidget* pParent);

	void showPage(Page page);
	Page getPage() const;

	/// The last report is displayed again: a song was just played
	void showReport();

	/// One song: its report. Several ones: their patterns
	void onSelectionChanged();

private:
	void updateContains();
	void updatePlayers();

private:
	Songs*			_pSongs;
	SongWidget*		_pSongWidget;
	QWidget*		_pBanner;		///< The song was played by somebody else than the current player
	QLabel*			_pLabelBannerPicture;
	QLabel*			_pLabelBanner;
	QPushButton*	_pButtonBanner;
	QWidget*		_pRanking;		///< Best result of each player for this song
	QGridLayout*	_pLayoutRanking;
	SongPreview*	_pPreview;		///< Its song is empty if the report is displayed
	PatternsWidget*	_pPatterns;
	SongTagsView*	_pTags;			///< Fills, rolls... of the song which is displayed
	QPushButton*	_pButtonSong;
	QPushButton*	_pButtonAll;
	QPushButton*	_pButtonSelected;
};
