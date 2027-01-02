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

#include "YargCareer.h"
#include "YargCareerChooser.h"

#include <QtWidgets/QWidget>

#include <vector>

class QCheckBox;
class QComboBox;
class QLabel;
class QLineEdit;
class QMenu;
class QPushButton;
class QSpinBox;
class SongCards;
class Songs;
class WrapLayout;
namespace YargCareerParts
{
	class CountsView;
	class ElidedLabel;
	class RangeControl;
	class WishControl;
}

/**
 * What the user wants to work on and what they do not want to play, with the number of songs which are possible.
 */
class YargCareerCriteriaWidget : public QWidget
{
	Q_OBJECT

signals:
	void signalAccepted();
	void signalCancelled();

public:
	YargCareerCriteriaWidget(Songs* pSongs, QWidget* pParent);

	/// Before it is displayed
	void setCareer(const YargCareer& career);
	const YargCareer::Criteria& getCriteria() const {return _criteria;}

protected:
	bool eventFilter(QObject* pObject, QEvent* pEvent) override;

private:
	QWidget* createTechniques(QWidget* pParent);
	QWidget* createSongs(QWidget* pParent);
	QWidget* createWishes(QWidget* pParent);
	void display();			///< The criteria
	void updateTexts();		///< Beside the controls
	void updateStyles();
	void updateRefusals();
	void updateCount();		///< Songs which are possible
	void updateSearch();
	void fillStyleMenu(QMenu* pMenu);
	void onChanged();

private:
	Songs*				_pSongs;
	YargCareer::Criteria	_criteria;
	bool				_bForMe;		///< See YargCareer
	int					_neededCount;
	bool				_bUpdating;

	YargCareerParts::ElidedLabel*	_pLabelTitle;
	std::vector<YargCareerParts::WishControl*>	_wishes;	///< One for each technique
	QLabel*				_pLabelWeak;
	QSpinBox*			_pSpinWork;
	YargCareerParts::RangeControl*	_pTempo;
	YargCareerParts::RangeControl*	_pLength;
	YargCareerParts::RangeControl*	_pYears;
	QLabel*				_pLabelTempo;
	QLabel*				_pLabelLength;
	QLabel*				_pLabelYears;
	QComboBox*			_pComboPlayed;
	QCheckBox*			_pCheckTempoUp;
	QCheckBox*			_pCheckArtistOnce;
	QCheckBox*			_pCheckElite;
	QWidget*			_pStyles;
	QWidget*			_pRefusals;
	QLineEdit*			_pEditSearch;
	SongCards*			_pResults;
	QLabel*				_pLabelCount;
	YargCareerParts::CountsView*	_pCounts;
	QPushButton*		_pButtonChoose;
};
