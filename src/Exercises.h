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

#include "ExercisePlayer.h"
#include "Lilypond.h"
#include "McpServer.h"
#include "SettingsProposal.h"

#include <QtCore/QObject>

#include <functional>
#include <utility>
#include <vector>

class ExercisesWidget;
class ScoreView;
class QSettings;

/**
 * The exercises: provided ones, scores of the user and the ones of an assistant (see McpServer).
 */
class Exercises : public QObject
{
	Q_OBJECT

signals:
	/// The score must be visible
	void signalShown();

	/// The user must answer in the tab
	void signalProposed();

public:
	/// What the exercises need from the application
	struct Environment
	{
		QSettings*												pSettings;
		std::function<Slot::Ptr()>								getSlot;
		std::function<DrumKitMidiMap&()>						getKit;
		std::function<int()>									getBuffer;
		std::function<int()>									getMetronomeDelay;
		std::function<void(const Slot::Ptr&, const std::vector<std::pair<AnyProperty::Ptr, AnyProperty::Value>>&)> applySettings; ///< With an undo
	};

	Exercises(const Environment& environment, Metronome* pMetronome, MidiEngine* pEngine, QWidget* pParent);
	virtual ~Exercises();

	ExercisePlayer& getPlayer() {return _player;}
	ExercisesWidget* getWidget() const {return _pWidget;}
	ScoreView* getView() const {return _pView;}
	McpServer& getServer() {return _server;}

	/// Provided by eProDrums: ":/lilypond/exercises"
	static QStringList getProvidedFiles();

	/// @return true if the file is a score or a saved result
	static bool isExerciseFile(const QString& path);

	/// Starts the server for an assistant if the user has checked the box. All the tools must be added before
	void startSavedServer();

	/// Starts the server for an assistant on this port, only for this time: it is not written in the settings
	void startServer(int port);

	/// The errors are shown to the user
	void open(const QString& path);

	QStringList getNames() const;
	int getCurrent() const {return _current;}
	void select(int index);
	void play(int tempo, int repeatCount);

	/// @return Error message, empty if the last result is saved
	QString save(const QString& path);

	/// @return Title and content of the last result of each exercise, same content as the files of save()
	std::vector<std::pair<QString, QByteArray>> getResults() const;

	/// Folder of the last opened exercise or of the last saved result, empty if there is none
	QString getDirectory() const;

	/// For the assistant
	QJsonObject getState() const;

	/// Notes, instructions and duration of the current exercise
	QJsonObject getScoreSummary() const;

	static QJsonObject createSchema(const QJsonObject& properties, const QStringList& required=QStringList());

	/// The assistant can change the settings without asking
	bool isDirect() const;

	/// @return Error message, empty if the changes are done
	typedef std::function<QString()> Apply;

	/**
	 * The user must accept a change of the assistant. The changes wait one after the other.
	 * @param text Rich text
	 * @param bAlways Asks even if the user has accepted all the changes of the settings: a file is replaced...
	 * @return Number and state of the change for the assistant, see getState()
	 */
	QJsonObject ask(const QString& title, const QString& text, bool bAlways, const Apply& apply);

	/// @return false if this change does not wait for the user anymore
	bool cancelChange(int id);

	/// Changes of a proposal, with an undo
	void apply(const SettingsProposal& proposal);

	/// @return Changes for the slot, empty if nothing is better with the hits of the last result
	SettingsProposal findHiHatSettings();

	/// The settings of the slot have changed: the hits of the last result are converted again
	void refresh();

	/// Reads the title and the instructions in the comments or in the header of a score
	static void readTexts(Score& rScore);

private:
	struct Item
	{
		QString							path;	///< Empty if it is loaded
		QString							name;
		Score							score;
		ExerciseTake					take;	///< Last result
		int								repeatCount;
	};

	/// Asked to the user, who has accepted it or not
	struct Change
	{
		int		id;			///< For the assistant, 0 for "Find Hi-hat Settings"
		QString	title;
		QString	text;		///< Rich text
		Apply	apply;
		QString	state;		///< For the assistant
	};

	/// @param error Empty if the score is shown
	typedef std::function<void(const QString& error)> Callback;

	void updateList();
	void add(const Item& item);
	bool findLilypond();
	void draw(const QString& source, const QString& title, const QString& instructions, const QString& includeDir, int tempo, int repeatCount, const Callback& callback);
	void openDialog();
	void print();
	void saveDialog();
	void onStateChanged();
	void emitAnswer(const Change& change);
	void findHiHat();
	void updateProposal(bool bAnswered=false);
	void removeHiHatProposal();
	void answerProposal(bool bAccepted);
	void enableServer(bool bEnabled, bool bShowError);

	void addTools();
	QJsonObject getResult(const ExerciseTake& take, const Slot& slot, int buffer, bool bDetails) const;
	void showExercise(const QJsonObject& arguments, const McpServer::Reply& reply);
	void trySettings(const QJsonObject& arguments, const McpServer::Reply& reply);

private:
	Environment			_environment;
	Lilypond			_lilypond;
	ExercisePlayer		_player;
	McpServer			_server;
	int					_port;
	ExercisesWidget*	_pWidget;
	ScoreView*			_pView;
	QWidget*			_pParent;
	std::vector<Item>	_items;
	int					_providedCount;
	int					_current;
	std::vector<Change>	_changes;		///< The first one which waits is displayed
	int					_lastChangeId;
	bool				_bDialog;
	bool				_bPlaying;
};
