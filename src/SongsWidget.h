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

#include "SongAnalysis.h"

#include <QtWidgets/QWidget>

#include <functional>

class QComboBox;
class QLabel;
class QButtonGroup;
class QLineEdit;
class QMenu;
class QPushButton;
class QTabWidget;
class QTreeWidget;
class QTreeWidgetItem;
class QSpinBox;
class KeyControl;
class SongCards;
class YargCareersWidget;
class Songs;

/**
 * Average of the songs of each style, or of each tempo.
 */
class SongGroupsView : public QWidget
{
	Q_OBJECT

public:
	SongGroupsView(const QString& title, QWidget* pParent);

	void setGroups(const std::vector<SongAnalysis::Group>& groups);
	const std::vector<SongAnalysis::Group>& getGroups() const {return _groups;}

	QSize sizeHint() const override;
	QSize minimumSizeHint() const override;

	static const int MAX_COUNT = 5;

protected:
	void paintEvent(QPaintEvent*) override;

private:
	QString								_title;
	std::vector<SongAnalysis::Group>	_groups;
};

/**
 * List of the songs of YARG, played or not, and the setlists.
 */
class SongsWidget : public QWidget
{
	Q_OBJECT

signals:
	/// @param index First song
	void signalRehearse(const QString& setlistId, int index);
	void signalPrintRehearsal(const QString& setlistId);

	/// See MusicKey
	void signalSongKey(const QString& songId, int key);

public:
	SongsWidget(Songs* pSongs, QWidget* pParent);

	enum Column
	{
		COLUMN_SONG,
		COLUMN_BEST,
		COLUMN_LEVEL,
		COLUMN_DRUMS,
		COLUMN_TEMPO,
		COLUMN_STYLE,
		COLUMN_PLAYS,
		COLUMN_LAST,
		COLUMN_WEAK,
		COLUMN_CONTAINS,	///< Instead of the weak point, when the techniques are filtered
		COLUMN_COUNT
	};

	/// Key of a song, see MusicKey
	std::function<int(const QString& songId)> getSongKey;

	/// @return Its tab: the songs, the setlists or the careers
	int getPage() const;
	void showPage(int page);

	/// @param id Empty for the list of the songs
	void showSetlist(const QString& id);
	void updateSetlists();

	/// @param id See YargCareer
	void showYargCareer(const QString& id);

	/// The list of the songs, with this one selected
	void showInList(const QString& songId);

	/// What can be done with one song: its score, a setlist, an objective
	void fillSongMenu(QMenu* pMenu, const QString& songId);

	/// @return Id of the setlist displayed, empty if there is none
	QString getSetlist() const;

	/// Same thing as the choices of the user
	void setFilter(const SongAnalysis::Filter& filter);

	/// @param column See Column
	void sort(int column, bool bAscending);

protected:
	void showEvent(QShowEvent* pEvent) override;
	bool eventFilter(QObject* pObject, QEvent* pEvent) override;
	void changeEvent(QEvent* pEvent) override;

private:
	void updateColors();
	QWidget* createSongsPage();
	QWidget* createSetlistsPage();
	void updateSongs();	///< Only when it is visible
	void updateCombos();
	QWidget* createBand(QWidget* pParent);
	void updateBand();
	QWidget* createRehearsalSong(QWidget* pParent);
	void updateRehearsalSong();
	void changeSelectedItem(const std::function<void(SongHistory::Setlist::Item&)>& change);
	void saveNote();
	void updateNextCover();
	void updateSuggestions();
	void updateSearch();		///< Songs to add to the setlist
	void addToSetlist(const QString& songId);	///< In the setlist which is displayed
	void showSong(const QString& songId);
	void onFilterChanged();
	void onTechniqueClicked(int technique);
	bool handleTags(QTreeWidget* pTree, int songColumn, QEvent* pEvent);	///< Mouse over the icons of a list
	void onSelectionChanged();
	QWidget* createContains(QWidget* pParent);
	void fillSetlistMenu(QMenu* pMenu, const QStringList& songIds);
	void propose(int proposal, int minutes, int technique=-1);
	void removeItems();
	void onItemsMoved();
	QStringList getSelectedIds() const;

private:
	Songs*			_pSongs;
	bool			_bUpdating;
	int				_listRevision;		///< Plays of the list, see SongHistory::getRevision()
	bool			_bSetlistDirty;		///< What is long to compute is only done when the page of the setlists is displayed
	bool			_bTagPressed;	///< The mouse button was pressed on an icon of a list, and is not released yet

	QTabWidget*		_pTabs;
	YargCareersWidget*	_pCareers;
	QButtonGroup*	_pButtonsKind;		///< See SongAnalysis::Kind
	QLineEdit*		_pEditSearch;
	QComboBox*		_pComboStyle;
	QComboBox*		_pComboDrums;
	QComboBox*		_pComboTempo;
	QComboBox*		_pComboLength;
	QPushButton*	_pButtonContains;
	std::vector<QButtonGroup*>	_contains;	///< One for each technique, see SongAnalysis::Contains
	QButtonGroup*				_pElite;	///< Songs with a track for the Elite Drums or without it
	QComboBox*		_pComboDays;
	QComboBox*		_pComboKit;
	QLabel*			_pLabelCount;
	QTreeWidget*	_pTree = nullptr;
	QLabel*			_pLabelMessage;		///< Instead of the list
	QPushButton*	_pButtonAdd;
	QPushButton*	_pButtonSimilar;	///< The suggestions are close to the selected song
	SongCards*		_pSuggestions;
	SongGroupsView*	_pStyles;
	SongGroupsView*	_pTempos;

	QComboBox*		_pComboSetlist;
	QPushButton*	_pButtonRehearse = nullptr;
	QPushButton*	_pButtonSheet;
	QWidget*		_pBand;
	QWidget*		_pRehearsalSong = nullptr;	///< Settings of the selected song
	KeyControl*		_pRehearsalKey;
	QComboBox*		_pRehearsalSongKey;
	QSpinBox*		_pRehearsalSpeed;
	QLineEdit*		_pRehearsalNote;
	QString			_rehearsalSetlistId;
	QString			_rehearsalSongId;
	QPushButton*	_pButtonStart;
	QPushButton*	_pButtonSend;
	QPushButton*	_pButtonRename;
	QPushButton*	_pButtonDelete;
	QPushButton*	_pButtonRemove;
	QLineEdit*		_pEditSetlistSearch;
	SongCards*		_pSearchResults;
	SongCards*		_pSetlistSuggestions;
	QWidget*		_pNext;
	QLabel*			_pLabelNextCover;
	QLabel*			_pLabelNext;
	QLabel*			_pLabelNextInfo;
	QTreeWidget*	_pTreeSetlist = nullptr;
	QLabel*			_pLabelSetlist;
};
