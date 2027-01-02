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

#include "GuideBubble.h"
#include "GuideMarker.h"
#include "GuideTarget.h"

#include <QtCore/QElapsedTimer>
#include <QtCore/QJsonObject>
#include <QtCore/QObject>
#include <QtCore/QPointer>
#include <QtCore/QStringList>
#include <QtGui/QImage>

#include <functional>
#include <vector>

class QTimer;

/**
 * Guide: bubbles which show something in the application, one place or a series of steps. An assistant writes it
 * to answer "where is..." or "how do I...", and can ask a question in it; the menu of the help has the guides
 * provided with eProDrums and the last ones which were shown.
 *
 * A step goes on when the user clicks on what it shows, or on Next. A target which is not on the screen leaves
 * the bubble in the corner of the window, and the bubble goes to it when it appears: the window or the menu to open.
 * A guide is a json file: {"title": "...", "steps": [{"title": "...", "text": "...", "target": {...}}]}, see GuideTarget.
 */
class Guide : public QObject
{
	Q_OBJECT

signals:
	/// A step is displayed
	void signalStep(int step);
	/// @param reason "done": the last step was done, "closed" by the user, "stopped" or "replaced" by an assistant
	void signalFinished(const QString& reason, int step);
	/// The user has answered the question of a step
	void signalAnswered(int step, const QString& answer, const QString& text);
	/// The list of the last guides has changed
	void signalRecentChanged();

public:
	/// Button of a question
	struct Answer
	{
		QString	text;
		QString	goTo;	///< Step shown by this answer: see Step::goTo
	};

	struct Step
	{
		QString				id;					///< Optional name, for the answers and the steps which go to this one
		QJsonObject			target;				///< Empty: a bubble which shows nothing
		QString				title;
		QString				text;
		QString				advance;			///< "click" on the target only, "next" only, empty for both when the target is something to click on
		QString				side;				///< Where the bubble is, empty for the best place
		QString				style;				///< info, success, warning or error: color and icon of the bubble, color of the mark
		QString				icon;				///< One of GuideBubble::getIconNames(), instead of the icon of the style
		std::vector<Answer>	answers;
		bool				bAnswerList = false;	///< The answers are one under the other, even if they are short
		bool				bInput = false;		///< The user can type an answer
		QString				goTo;				///< Step shown after this one: its id, its number from 1 or "end". Empty for the following one

		bool isAdvancedByClick() const;
	};

	struct Document
	{
		QString				name;		///< Of its file, empty for a guide written by an assistant and not saved
		QString				title;
		QString				description;
		QString				icon;		///< One of GuideBubble::getIconNames(), for the menus: empty for the icon of the guides
		QStringList			keywords;	///< Other words that the user can look for
		QString				category;	///< Of a guide provided with eProDrums, not written in its file
		std::vector<Step>	steps;

		QJsonObject toJson() const;
		/// For a menu
		QIcon getIcon() const;
		/// @param goTo Of a step or of an answer
		/// @return Index of the step, the number of steps for the end, -1 if it does not exist
		int findStep(const QString& goTo) const;
		/// Some answers or steps go to another step than the following one: the steps have no number
		bool hasBranches() const;
		/// @return Error message, empty if the guide is right
		static QString fromJson(const QJsonObject& json, Document& rDocument);
	};
	typedef std::vector<Document> Documents;
	typedef std::function<GuideTarget::Context()> ContextProvider;

	/// A guide which has the words of a search
	struct Found
	{
		int	index;	///< In the guides which were searched
		int	step;	///< First step with these words, -1 when the title, the keywords and the description have all of them
	};

	static const int MAX_STEPS;
	static const int MAX_RECENT;
	static const int SETTLE_TIME;	///< ms, after which a new step is at its place: a panel or a view which has just been shown is laid out

	Guide(const ContextProvider& provider, QObject* pParent);
	virtual ~Guide();

	/// @param step From 0
	/// @return Error message, empty if the guide is displayed
	QString start(const Document& document, int step=0);
	void stop(const QString& reason="stopped");
	bool isRunning() const {return _step>=0;}
	int getStep() const {return _step;}
	const Document& getDocument() const {return _document;}
	void next();
	void back();

	/// Where the target of the step is, not found if the bubble is in the corner
	const GuideTarget::Place& getPlace() const {return _place;}
	GuideBubble* getBubble() const {return _pBubble;}
	GuideMarker* getMarker() const {return _pMarker;}
	GuideTarget::Context getContext() const {return _provider();}

	/// Looks for the target now, without waiting for the next check
	void refresh();

	/// The window of the guide with its marks and its bubble, for an assistant. Null without a guide
	QImage grab() const;

	/// Guides provided with eProDrums, in the order of their categories
	static const Documents& getProvided();
	/// Guides kept by the user or by an assistant
	static Documents getSaved();
	/// Last guides which were shown, the most recent first
	static Documents getRecent();
	/// The guides which have all these words, or words which begin with them, without accents, plurals nor small words as "the". The nearest ones first
	static std::vector<Found> search(const Documents& documents, const QString& text);
	/// By the name of its file or by its title, in the saved guides, the provided ones then the last ones
	static bool find(const QString& name, Document& rDocument);
	/// In the folder of the user. Its name is made from its title if it has none
	/// @return Error message, empty if it is written
	static QString save(Document& rDocument);

	/// A file "name.guide.json"
	static bool isGuideFile(const QString& path);
	/// @return Error message, empty if the guide of this file is read
	static QString read(const QString& path, Document& rDocument);

	/// Folder of the saved guides and of the last ones. For the tests: another folder
	static QString getDirectory();
	static void setDirectory(const QString& path);

protected:
	virtual bool eventFilter(QObject* pWatched, QEvent* pEvent) override;

private:
	/// @param bBack The user comes back to this step
	void showStep(int step, bool bBack=false);
	/// The step asked by a step or an answer, the end of the guide after the last one
	void goTo(const QString& goTo);
	void update();
	void finish(const QString& reason);
	void addRecent(const Document& document);

private:
	ContextProvider			_provider;
	Document				_document;
	int						_step;			///< -1 without a guide
	int						_runs;			///< Guides started since the beginning
	std::vector<int>		_history;		///< Steps shown before this one, for Back
	GuideTarget::Place		_place;
	int						_reveals;		///< Times left to show the panel, the tab or the part of a view which hides the target of the step
	bool					_bNewStep;		///< The marks have not moved to the step yet
	bool					_bAdvancing;	///< A click on the target is being handled
	GuideBubble::Content	_content;		///< Of the bubble of the current step
	QElapsedTimer			_lostClock;		///< Since the target is not found
	GuideBubble*			_pBubble;
	QPointer<GuideMarker>	_pMarker;
	QTimer*					_pTimer;
};
