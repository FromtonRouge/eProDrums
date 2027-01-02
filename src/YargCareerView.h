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
#include "YargCareerFile.h"

#include <QtWidgets/QWidget>

class QComboBox;
class QLabel;
class QPushButton;
class QRadioButton;
class QScrollArea;
class QSpinBox;
class QVBoxLayout;
class Songs;
class ToggleSwitch;
class YargCareerGameWidget;
class YargCareers;
namespace YargCareerParts
{
	class ChoiceControl;
	class Dots;
	class ElidedLabel;
}

/**
 * One career: its settings and its songs while the user prepares it, then the progress in YARG when a song of it was played. Another page is
 * for what YARG shows.
 */
class YargCareerView : public QWidget
{
	Q_OBJECT

signals:
	void signalClosed();

	/// The user wants to change the criteria
	void signalCriteria();

public:
	YargCareerView(Songs* pSongs, QWidget* pParent);

	/// @param id See YargCareer
	void setCareer(const QString& id);
	const QString& getCareer() const {return _id;}

	/// @return Null if the career was removed
	const YargCareer* find() const;

	/// After a change of the careers, or of the scores of YARG
	void updateCareer();

protected:
	bool eventFilter(QObject* pObject, QEvent* pEvent) override;
	void changeEvent(QEvent* pEvent) override;

private:
	QWidget* createSettings();
	void updateSettings(const YargCareer& career);
	void updateSummary(const YargCareer& career, const YargCareerProgress& progress);	///< On the left, when it is played or for the game
	void addAdaptation(QVBoxLayout* pLayout, const YargCareer& career, const YargCareerProgress& progress);	///< Only if the last tier was too easy or too hard
	void addTraining(QVBoxLayout* pLayout, const YargCareer& career, const YargCareerProgress& progress);	///< Before the next tier
	void showGame(bool state);
	QString getMissedText(const QString& songId) const;	///< "about 31 missed", empty if it is not known
	void addNotice(QVBoxLayout* pLayout, const YargCareer& career, const YargCareerProgress& progress);
	void addTiles(QVBoxLayout* pLayout, const YargCareer& career, const YargCareerProgress& progress);
	void addTier(QVBoxLayout* pLayout, const YargCareer& career, const YargCareerProgress& progress, size_t tier);
	void addSongs(QVBoxLayout* pLayout, const YargCareer& career, const YargCareerProgress& progress, size_t tier);
	void addSearch(QVBoxLayout* pLayout, const YargCareer& career, size_t tier);
	void change(const std::function<void(YargCareer&)>& edit, bool bChoose);
	void practice(const QString& songId);

	/// The songs are chosen, or the progress is displayed
	bool isEdited(const YargCareerProgress& progress) const {return _bEdited || !progress.isStarted();}

private:
	Songs*			_pSongs;
	YargCareers&	_rCareers;
	QString			_id;
	bool			_bEdited;		///< The user changes a career which is already played
	bool			_bGame;			///< What YARG shows
	bool			_bUpdating;
	bool			_bImpossible;	///< The last change was refused: no song is possible
	QString			_openTier;		///< Id, empty if they are all closed
	bool			_bAdding;		///< A song is added to this tier
	QString			_search;
	QSet<QString>	_kept;			///< Songs that the user does not want to replace, see YargCareers::getAdaptation()

	YargCareerParts::ElidedLabel*	_pLabelName;
	QLabel*			_pLabelYarg;
	ToggleSwitch*	_pSwitch;
	QWidget*		_pSettings;
	QScrollArea*	_pScrollLeft;
	QWidget*		_pSummary;		///< Replaced each time
	QScrollArea*	_pScroll;
	QScrollArea*	_pScrollGame;
	YargCareerGameWidget*	_pGame;

	QSpinBox*		_pSpinTiers;
	QSpinBox*		_pSpinSongs;
	YargCareerParts::ChoiceControl*	_pChoiceDifficulty;
	QLabel*			_pLabelDifficulty;
	QLabel*			_pLabelFirst;
	QLabel*			_pLabelLast;
	QComboBox*		_pComboBonus;
	QPushButton*	_pButtonCriteria;
	QPushButton*	_pButtonChoose;
	YargCareerParts::Dots*	_pDotsFirst;
	YargCareerParts::Dots*	_pDotsLast;
	QLabel*			_pLabelCriteria;
	QRadioButton*	_pRadioStars;
	QRadioButton*	_pRadioSongs;
	QLabel*			_pLabelUnlock;
	QSpinBox*		_pSpinUnlock;
	QPushButton*	_pButtonProgress;
};
