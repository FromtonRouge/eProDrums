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

	/// The errors are shown to the user
	void open(const QString& path);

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

	/// @param error Empty if the score is shown
	typedef std::function<void(const QString& error)> Callback;

	void updateList();
	void select(int index);
	void add(const Item& item);
	bool findLilypond();
	void draw(const QString& source, const QString& title, const QString& instructions, const QString& includeDir, int tempo, int repeatCount, const Callback& callback);
	void openDialog();
	void print();
	void save();
	void play(int tempo, int repeatCount);
	void onStateChanged();
	void findHiHat();
	void propose(const SettingsProposal& proposal, const QString& title);
	void answerProposal(bool bAccepted);
	void startServer(bool bEnabled, bool bShowError);

	void addTools();
	QJsonObject getState() const;
	QJsonObject getScoreSummary() const;
	QJsonObject getResult(const ExerciseTake& take, const Slot& slot, int buffer, bool bDetails) const;
	void showExercise(const QJsonObject& arguments, const McpServer::Reply& reply);
	void trySettings(const QJsonObject& arguments, bool bPropose, const McpServer::Reply& reply);

private:
	Environment			_environment;
	Lilypond			_lilypond;
	ExercisePlayer		_player;
	McpServer			_server;
	ExercisesWidget*	_pWidget;
	ScoreView*			_pView;
	QWidget*			_pParent;
	std::vector<Item>	_items;
	int					_providedCount;
	int					_current;
	SettingsProposal	_proposal;
	QString				_proposalState;	///< For the assistant, empty if nothing was proposed
	bool				_bDialog;
};
