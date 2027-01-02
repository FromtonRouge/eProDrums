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
#pragma once

#include "PadHistory.h"
#include "SessionAdvisor.h"

#include <QtCore/QTime>
#include <QtWidgets/QWidget>

#include <boost/shared_ptr.hpp>

#include <map>
#include <vector>

class ColumnFlow;
class HitResults;
class HitSearchForm;
class QComboBox;
class QFrame;
class QLabel;
class QPushButton;
class QVBoxLayout;

/**
 * One analysis of a part of the session, and what the user has done with its suggestions.
 */
struct SessionAnalysis
{
	SessionAnalysis(): number(0), serial(0), previous(0), bStale(false) {}

	/// "Analysis 2", or "Whole session"
	QString getName() const;

	/// @return true if the changes of this suggestion are applied
	bool isApplied(const QString& id) const {return applied.count(id)>0;}

	/// @return The suggestions that Apply All applies now
	std::vector<const SessionAdvisor::Suggestion*> getWaiting() const;

	int										number;		///< From 1, 0 for the whole session
	int										serial;		///< Never the same for two analyses, unlike the number
	QTime									time;		///< Of the click
	SessionAdvisor::Result					result;
	std::map<QString, SessionAdvisor::Changes>	applied;	///< For each applied suggestion, the changes which put the previous values back
	QStringList								comparisons;	///< What has changed since the previous analysis, in rich text
	int										previous;	///< Number of the analysis which is before this part, 0: the beginning of the session
	bool									bStale;		///< A suggestion was ignored or restored in another analysis: the result is computed again when it is displayed

	// The settings of the moment of the analysis: the same hits can be played again later
	boost::shared_ptr<DrumKitMidiMap>		pKit;
	Slot::Ptr								pSlot;		///< Slot of the user, where the changes are applied
	Slot::Ptr								pSlotCopy;
	SessionReplay::Settings					settings;
};

/**
 * Tab Analysis: the suggestions of settings for a part of the session, to apply or to ignore.
 */
class AnalysisWidget : public QWidget
{
	Q_OBJECT

signals:
	/// @param bWhole The whole session, otherwise what was played since the last analysis
	void signalAnalyzeRequested(bool bWhole);
	void signalSelected(int index);
	/// A hit of this suggestion in the graph, the next one at each click
	void signalShowRequested(const QString& id);

	/// @param name See SongResult
	void signalSongClicked(const QString& name);
	void signalExerciseClicked(const QString& name);
	/// @param id Empty: all the suggestions which are not ignored
	void signalApplyRequested(const QString& id);
	void signalRevertRequested(const QString& id);
	void signalIgnoreRequested(const QString& id, bool bIgnored);

	/// The form of the search is displayed or hidden
	void signalFindVisible(bool bVisible);

public:
	explicit AnalysisWidget(QWidget* pParent=nullptr);

	/// @param current Index of the one to display, -1 if there is none
	void setAnalyses(const std::vector<SessionAnalysis>& analyses, int current);

	/// Instead of the suggestions, for example when nothing was played
	void setMessage(const QString& text);

	HitSearchForm* getSearchForm() const {return _pSearchForm;}
	HitResults* getHitResults() const {return _pHitResults;}

	bool isFindVisible() const;
	void setFindVisible(bool bVisible);

	/// The results are under the card of a suggestion, or under the form of the search without an id. They are hidden when this place does not exist
	void showHitResults(const QString& id=QString());
	void hideHitResults();

	/// @return Suggestion whose hits are displayed, empty if it is a search or if there is none
	const QString& getShownSuggestion() const {return _shownSuggestion;}
	bool isHitResultsVisible() const {return _bResults;}

	/// Under the analysis: the pads of the last recorded session compared with the sessions before, see PadHistory
	void setPadHistory(const PadHistory::State& state);

private:
	QFrame* createCard(const SessionAnalysis& analysis, const SessionAdvisor::Suggestion& suggestion);
	void addTitle(const QString& text, QWidget* pButton=nullptr);
	void clearCards();
	void connectNames(QLabel* pLabel);
	void placeCards();

private:
	QPushButton*	_pButtonAnalyze;
	QPushButton*	_pButtonWhole;
	QPushButton*	_pButtonFind;
	QComboBox*		_pCombo;
	HitSearchForm*	_pSearchForm;
	HitResults*		_pHitResults;
	bool			_bResults = false;
	QString			_shownSuggestion;
	QLabel*			_pLabelRange;
	QFrame*			_pFrameResults;	///< Around the results
	QLabel*			_pLabelResults;
	QLabel*			_pLabelMessage;
	QWidget*		_pCards;
	ColumnFlow*		_pFlow;		///< Of the cards, and of the pads
	std::vector<std::pair<QWidget*, bool>> _cards;	///< True for a title
	QWidget*		_pPads;
	QLabel*			_pTitlePads;
	QLabel*			_pLabelPads;
	QWidget*		_pPadCharts;		///< One curve for each pad which has changed
	QLabel*			_pLabelPadTable;	///< The last session
};
