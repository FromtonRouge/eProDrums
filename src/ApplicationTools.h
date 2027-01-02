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

#include "McpServer.h"
#include "SessionReplay.h"
#include "Slot.h"
#include "SongHistory.h"
#include "SongReport.h"
#include "Songs.h"

#include <QtCore/QJsonObject>
#include <QtCore/QObject>
#include <QtCore/QPointer>
#include <QtCore/QStringList>
#include <QtCore/QTimer>

#include <functional>
#include <map>
#include <vector>

class DrumKitMidiMap;
class Exercises;
class MainWindow;

/**
 * Tools of the assistant (see McpServer) for all the application: it does what the user can do with the main window.
 * What only shows or plays something is done at once, a change of the settings or of a file must be accepted: see Exercises::ask().
 */
class ApplicationTools : public QObject
{
	friend class MainWindow; ///< The analysis of the session changes the triggers in the same way

	Q_OBJECT

public:
	explicit ApplicationTools(MainWindow* pWindow);
	virtual ~ApplicationTools();

	/// State and settings which are not in the other exported files, without the folders of the user
	QJsonObject getReport() const;

private:
	/// A setting which is not in a slot
	struct Parameter
	{
		typedef std::vector<Parameter> List;

		enum Type
		{
			SWITCH,
			NUMBER,		///< Whole number
			DECIMAL,
			CHOICE,
			TEXT
		};

		QString										key;
		QString										help;
		Type										type;
		double										minimum;
		double										maximum;
		QStringList									choices;
		bool										bDirect;	///< Display or metronome: the agreement of the user is not needed
		std::function<QJsonValue()>					get;
		std::function<QString(const QJsonValue&)>	set;		///< Returns an error message, empty if it is done

		/// @return Error message, empty if the value has the right type and the right limits
		QString check(const QJsonValue& value) const;
	};

	typedef McpServer::Reply Reply;

	Parameter::List getParameters() const;
	/// @param bDestructive Can lose something without an undo
	void add(const QString& name, const QString& description, const QJsonObject& schema, bool bReadOnly, const std::function<void(const QJsonObject&, const Reply&)>& handler, bool bDestructive=false);
	void addSettingTools();
	void addDrumKitTools();
	void addSessionTools();
	void addSongTools();	///< In ApplicationSongTools.cpp
	void addPlayTools();
	void addViewTools();
	void addGuideTools();	///< In ApplicationGuideTools.cpp
	void addPlayerTools();	///< In ApplicationPlayerTools.cpp
	void addMixerTools();	///< In ApplicationMixerTools.cpp
	void addEvents();
	void addPrompts();

	QJsonObject getState() const;
	QJsonObject getPlayers() const;
	QJsonObject getMixer() const;
	QString setMixer(const QJsonObject& arguments);
	void editPlayers(const QJsonObject& arguments, const Reply& reply);
	/// @return The guide which is displayed and its step, empty without it
	QJsonObject getGuideState() const;
	QString getRefusal(const QString& name, bool bReadOnly) const;

	/// After a while: a window with an error can be open meanwhile, the user must answer in it
	void later(int delay, const std::function<void()>& function);

	/// @param slot Name or number from 1, the selected slot if it is not defined
	/// @return Row, -1 if it does not exist
	int findSlot(const QJsonValue& slot, QString& rError) const;
	Slot::Ptr getSlot(int row) const;

	void waitFor(const QJsonObject& arguments, const Reply& reply);
	void onEvent(int number);

	/// @return Content of a resource without what changes at each hit, to know if it must be read again
	QByteArray getSnapshot(const QString& uri);
	void updateResources();

	void listSettings(const QJsonObject& arguments, const Reply& reply);
	void changeSettings(const QJsonObject& arguments, const Reply& reply);
	void editSlots(const QJsonObject& arguments, const Reply& reply);
	void changeConfiguration(const QJsonObject& arguments, const Reply& reply);

	QJsonObject getKit() const;

	/**
	 * @param[out] rLines Changes for the user, in rich text
	 * @return Error message, rKit must not be used if it is not empty
	 */
	static QString changeKit(const QJsonObject& arguments, DrumKitMidiMap& rKit, QStringList& rLines);
	void changeKit(const QJsonObject& arguments, const Reply& reply);
	QString applyKit(const QJsonObject& arguments);

	/// @return Error message, empty if the messages are read
	QString readMessages(const QJsonObject& arguments, MidiSession::List& rMessages, QString& rName) const;
	QString findSession(const QString& file, QString& rPath) const;
	SessionReplay::Settings getReplaySettings() const;
	void listSessions(const QJsonObject& arguments, const Reply& reply);
	void readSession(const QJsonObject& arguments, const Reply& reply);
	void tryOnSession(const QJsonObject& arguments, const Reply& reply);
	void openSession(const QJsonObject& arguments, const Reply& reply);
	void exportEverything(const QJsonObject& arguments, const Reply& reply);

	void getStatistics(const QJsonObject& arguments, const Reply& reply);
	void requestReport(const QJsonObject& arguments, const std::function<void(const SongReport&)>& answer);
	void practiceSong(const QJsonObject& arguments, const Reply& reply);
	void showSong(const SongReport& report, bool bFull, int firstBar, int lastBar, const Reply& reply);

	/// By id or by title. @return Ids, empty if there is an error
	static QStringList findSongs(const SongHistory::Data& data, const QStringList& names, QString& rError);

	/// @param function Called when the history of the songs is known
	void useSongs(const std::function<void()>& function);
	void listSongs(const QJsonObject& arguments, const Reply& reply);
	QJsonArray getObjectives();	///< With where the user is, see MainWindow::getObjectiveStates()
	void suggestSongs(const QJsonObject& arguments, const Reply& reply);
	void findPatterns(const QJsonObject& arguments, const Reply& reply);
	void practicePattern(const QJsonObject& arguments, const Reply& reply);
	void editSetlist(const QJsonObject& arguments, const Reply& reply);
	void rehearse(const QJsonObject& arguments, const Reply& reply);
	void addYargCareerTools();	///< In ApplicationYargCareerTools.cpp
	void editYargCareer(const QJsonObject& arguments, const Reply& reply);
	void addYargExerciseTools();
	void prepareYargExercise(const QJsonObject& arguments, const Reply& reply);
	/// @param bPrepared The proposal of eProDrums was already asked for this call
	void writeYargExercise(const QJsonObject& arguments, const Reply& reply, bool bPrepared);
	void listYargExercises(const QJsonObject& arguments, const Reply& reply);
	void removeYargExercises(const QJsonObject& arguments, const Reply& reply);

	void openExercise(const QJsonObject& arguments, const Reply& reply);
	void exportScores(const QJsonObject& arguments, const Reply& reply);
	void editExerciseList(const QJsonObject& arguments, const Reply& reply);
	void useExerciseListFile(const QJsonObject& arguments, const Reply& reply);
	void showView(const QJsonObject& arguments, const Reply& reply);
	void takeScreenshot(const QJsonObject& arguments, const Reply& reply);
	void openWindow(const QJsonObject& arguments, const Reply& reply);
	void readHelp(const QJsonObject& arguments, const Reply& reply);

private:
	/// Call of wait_for without answer yet
	struct Waiter
	{
		int					id;
		QPointer<QObject>	pCaller;	///< Null if the assistant does not wait anymore
		QStringList			events;
		Reply				reply;
	};

	MainWindow*					_pWindow;
	Exercises*					_pExercises;
	std::vector<Waiter>			_waiters;
	int							_lastWaiterId;
	QJsonObject					_yargExercise;	///< Last exercises written for YARG, for the assistant
	bool						_bYargWriting;	///< An exercise for YARG is being written
	Songs::ExerciseProposal		_yargProposal;	///< Of the last prepare_yarg_exercise: the keys of its parts are used to write
	std::vector<std::pair<YargExercise::Part, bool>> _yargFills;	///< Its invented fills, and if they are in the exercise: the same ones the next time
	int							_undoRevision;	///< Changes with each command, undo or redo
	QTimer						_updateTimer;
	std::map<QString, QByteArray>	_snapshots;	///< By uri, for the assistants which follow it
};
