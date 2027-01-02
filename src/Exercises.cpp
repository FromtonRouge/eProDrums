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
#include "Exercises.h"
#include "PlayerChoice.h"
#include "Players.h"
#include "CommandPadsDlg.h"
#include "ForceLearnDlg.h"
#include "ExerciseReportView.h"
#include "ExerciseStatsWidget.h"
#include "DrumKitMidiMap.h"
#include "DrumSoundsMenu.h"
#include "ExercisesWidget.h"
#include "ExportVisit.h"
#include "TechniqueSpeed.h"
#include "LilypondDlg.h"
#include "MidiEngine.h"
#include "MusicKey.h"
#include "Pad.h"
#include "ProposalBanner.h"
#include "ScoreCache.h"
#include "ScoreView.h"
#include "SoundMixer.h"
#include "SongMusic.h"
#include "SongScore.h"

#include <QtCore/QDir>
#include <QtCore/QFileInfo>
#include <QtCore/QJsonArray>
#include <QtCore/QJsonDocument>
#include <QtCore/QRegularExpression>
#include <QtCore/QSaveFile>
#include <QtCore/QScopedValueRollback>
#include <QtCore/QSettings>
#include <QtCore/QStandardPaths>
#include <QtCore/QStringDecoder>
#include <QtCore/QTimer>
#include <QtPrintSupport/QPrintDialog>
#include <QtPrintSupport/QPrinter>
#include <QtGui/QShortcut>
#include <QtGui/QTextDocumentFragment>
#include <QtWidgets/QApplication>
#include <QtWidgets/QCheckBox>
#include <QtWidgets/QDialog>
#include <QtWidgets/QFileDialog>
#include <QtWidgets/QMenu>
#include <QtWidgets/QMessageBox>
#include <QtWidgets/QPushButton>
#include <QtWidgets/QScrollArea>
#include <QtWidgets/QToolButton>
#include <QtWidgets/QVBoxLayout>

#include <algorithm>
#include <cmath>
#include <iostream>

namespace
{
	const char* const EXTENSION("exercise");
	const char* const STATE_WAITING("waiting for the user");
	const size_t MAX_CHANGES(20);
	const int MAX_CHANGE_TEXT(300);
	const char* const KEY_PROGRAM("LilypondProgram");
	const char* const KEY_COLORS("ExerciseColors");
	const char* const KEY_ASSISTANT("ExerciseAssistant");
	const char* const KEY_DIRECT("ExerciseAssistantDirect");
	const char* const KEY_TRUST("ExerciseTrustScores");
	const char* const KEY_DIR("ExerciseDir");
	const char* const KEY_EXPORT_DIR("ExerciseExportDir");
	const char* const KEY_LIST_FILE("ExerciseList/File");
	const char* const KEY_LIST_MODIFIED("ExerciseList/Modified");
	const char* const KEY_LIST_COPY("ExerciseList/Copy");		// Only for the tests
	const char* const KEY_CACHE("ExerciseList/Cache");			// Only for the tests
	const char* const KEY_STATISTICS("StatisticsFile");			// Only for the tests
	const char* const KEY_FORCE("ExerciseCheckForce");
	const char* const KEY_GHOSTS("ExerciseGhostLimit");
	const char* const KEY_ACCENTS("ExerciseAccentPercent");
	const char* const KEY_PRECISE("ExercisePreciseTime");
	const char* const KEY_MUSIC("ExerciseMusic");
	const char* const KEY_MUSIC_VOLUME("ExerciseMusicVolume");
	const char* const KEY_SONG_DRUMS_VOLUME("ExerciseSongDrumsVolume");
	const char* const KEY_SONG_DRUMS_RELATIVE("ExerciseSongDrumsRelative");
	const char* const KEY_SONG_DRUMS_HEARD("ExerciseSongDrumsHeard"); // Volume before they were muted
	const int MUSIC_VOLUME = 70; // In percent, the first time

	/// The middle of a slider is far less loud than its end
	double toGain(int percent) {return std::pow(std::clamp(percent, 0, 100)/100., 2);}
	const char* const KEY_MUSIC_KEYS("ExerciseMusicKeys");	///< Semitones of each song
	const char* const KEY_SONG_KEYS("ExerciseSongKeys");		///< Key of each song, as MusicKey::toId()
	const char* const KEY_GAP("ExerciseGap");
	const char* const KEY_LADDER("ExerciseTempoLadder");
	const char* const KEY_FOLLOWING("ExerciseFollowing");
	const char* const KEY_DRUMS("ExerciseDrums");
	const char* const KEY_DRUMS_VOLUME("ExerciseDrumsVolume");
	const int DRUMS_VOLUME(80);			// In percent
	const char* const KEY_STATS_GEOMETRY("ExerciseStatisticsGeometry");
	const int LADDER_STEP(5);			// bpm, slower after two attempts at the same tempo which are not right
	const int LADDER_MAX_STUCK(2);
	const char* const KEY_COMMANDS("ExerciseDrumCommands");
	const char* const KEY_FOLDED("ExerciseDescriptionFolded");
	const char* const KEY_DETAILS("ExerciseResultDetails");
	const char* const KEY_COMMAND_PADS("ExerciseCommandPads");
	const int COMMANDS_PERIOD(100);		// ms
	const int NEXT_WAIT(600);			// ms, before the commands of an exercise chosen from the drum kit: the user does not play
	const int MAX_WAIT(5000);			// ms, even if the user goes on playing
	const int MIN_COMMAND_DELAY(100);	// ms, between two commands on the same pad
	const int CHOICE_WAIT(700);			// ms, before a pad answers to "Who plays?"
	const int MIN_OTHER_DELAY(300);		// ms, after another pad: somebody who plays does not give commands
	const int VIBRATION_RATIO(3);		// A hit so much softer than another one is a vibration or a rebound, if it is close. The other soft hits are commands
	const int MAX_VELOCITY(127);
	const int SOFT_COMMAND_DELAY(40);	// ms, the vibration of another pad can be received before its hit
	const int MAX_HIT_DELAY(500);		// ms, an older hit is a session which is played again
	const char* const KEY_LIST_DIR("ExerciseList/Dir");
	const char* const KEY_LIST_RECENT("ExerciseList/Recent");
	const qint64 MAX_FILE_SIZE(100*1024*1024);
	const size_t MAX_OLD_RESULTS(60);
	const int MAX_RECENT(8);
	const int COPY_DELAY(2000);			// ms
	const char* const SONG_FOLDER = QT_TRANSLATE_NOOP("Exercises", "My Songs");
	const char* const PATTERN_FOLDER = QT_TRANSLATE_NOOP("Exercises", "My Patterns");
	const int ASSISTANT_FOLDER(-1);		// Folder of the scores of the assistant, in "My Scores"
	const char* const ASSISTANT_NAME = QT_TRANSLATE_NOOP("Exercises", "Assistant");
	const int NO_FOLDER(-2);			// The score is not added to the list
	const int SONG_BARS(-4);			// Folders of a score which was only shown, see showSong()
	const int MAX_UNDO(100);
	const int MAX_ERRORS(150);			// Sent to the assistant
	const int MAX_TEXT(2000);
	const int MAX_SCAN(50);
	const int MAX_REPEATS(99);
	const int DEFAULT_TEMPO(90);
	const int MAX_NAMES(5);				// Of the scores which are not drawn
	const int UPDATE_DELAY(500);		// Milliseconds, see updateNext()
	const int MAX_FILE_NAME(120);
	const size_t MAX_PLAYED_TAKES(40);	// For the analysis of the session

	/// @return Name which can be the one of a file or of a folder, on any computer
	QString toFileName(const QString& name)
	{
		static const QRegularExpression RESERVED("^(con|prn|aux|nul|com[0-9]|lpt[0-9])$", QRegularExpression::CaseInsensitiveOption);
		QString text = name;
		text.replace(QRegularExpression("[\\\\/:*?\"<>|\\x00-\\x1f]"), "-");
		text = text.simplified().left(MAX_FILE_NAME);
		while (text.endsWith('.') || text.endsWith(' ')) {text.chop(1);}
		return text.isEmpty() || RESERVED.match(text).hasMatch() ? "_"+text : text;
	}

	/// @return The notes of a score: without its title, its instructions, the marks of the missed notes and the place of its bars in the song
	QString getMusic(const QString& source)
	{
		static const QRegularExpression TEXTS("^%+\\s*(?:title|instructions):.*$", QRegularExpression::MultilineOption);
		return SongPassage::removeMarks(Score::Song::remove(source)).remove(TEXTS);
	}

	/// @return true if there is the same thing to play: one of them can have more bars of rest at its end
	bool hasSameNotes(const QString& a, const QString& b) {return SongPassage::removeLastRests(getMusic(a))==SongPassage::removeLastRests(getMusic(b));}

	/// @return true if it is in these folders of "My Scores", from the first level
	bool isIn(const ExerciseList::Node& node, const QStringList& folders)
	{
		const ExerciseList::Node* pFolder = node.pParent;
		for (int i=int(folders.size())-1; i>=0; --i)
		{
			if (!pFolder || !pFolder->pParent || pFolder->name!=ExerciseList::toName(folders[i]))
			{
				return false;
			}
			pFolder = pFolder->pParent;
		}
		return pFolder && !pFolder->pParent && ExerciseList::isScore(node);
	}

	/// A file which can't be read gets another name: the next copy does not replace it
	/// @return Its new path, empty if it still has its name
	QString putAside(const QString& path)
	{
		const QFileInfo info(path);
		for (int number=1; number<100; ++number)
		{
			const QString other = info.dir().filePath(QString("%1.unreadable%2.%3").arg(info.completeBaseName(), number>1 ? QString("-%1").arg(number) : QString(), info.suffix()));
			if (!QFileInfo::exists(other))
			{
				return QFile::rename(path, other) ? other : QString();
			}
		}
		return QString();
	}

	/// See Exercises::getExportName()
	QString getFileName(const ExerciseList::Node& node)
	{
		QStringList names;
		const ExerciseList::Node* pTop = &node; // Folder of the first level
		for (; pTop->pParent && pTop->pParent->pParent; pTop = pTop->pParent)
		{
			names.prepend(pTop->name);
		}
		const bool bSong = !node.bFolder && names.size()>1 && ExerciseList::isScore(node) && pTop->name==Exercises::tr(SONG_FOLDER);
		return toFileName(bSong ? names.join(" - ") : node.name);
	}

	/// @param[in,out] rUsed Paths which are already taken, in lower case: two exercises can have the same name
	void addExported(const ExerciseList::Node& node, const QString& directory, const QString& suffix, std::set<QString>& rUsed, std::vector<Exercises::ExportedScore>& rFiles)
	{
		QString path = directory;
		if (node.pParent) // The first level of a list is not a sub-folder
		{
			int number = 1;
			do
			{
				path = QDir(directory).filePath(getFileName(node)+(number>1 ? QString(" (%1)").arg(number) : QString())+(node.bFolder ? QString() : "."+suffix));
				++number;
			}
			while (rUsed.count(path.toLower())>0);
			rUsed.insert(path.toLower());
		}
		if (!node.bFolder)
		{
			rFiles.push_back(Exercises::ExportedScore{node.id, path});
			return;
		}
		for (const ExerciseList::Node::Ptr& pChild : node.children)
		{
			addExported(*pChild, path, suffix, rUsed, rFiles);
		}
	}

	/// Text of a score that LilyPond can read alone, with its title and its instructions, which are not always in it
	QString writeLilypond(const ExerciseList::Node& node, const QString& path)
	{
		const Score texts = node.getTexts();
		if (texts.source.isEmpty())
		{
			return QObject::tr("it is not in this version of eProDrums");
		}
		Score written;
		written.source = texts.source;
		written.readTexts();
		QString header;
		if (!texts.title.isEmpty() && written.title!=texts.title)
		{
			header += "%% title: "+texts.title.simplified()+"\n";
		}
		if (!texts.instructions.isEmpty() && written.instructions!=texts.instructions.simplified())
		{
			header += "%% instructions: "+texts.instructions.simplified()+"\n";
		}
		const QByteArray data = (header+Lilypond::getDocument(texts.source, texts.title, texts.instructions)).toUtf8();
		QDir().mkpath(QFileInfo(path).path());
		QSaveFile file(path);
		return file.open(QIODevice::WriteOnly) && file.write(data)==data.size() && file.commit() ? QString() : file.errorString();
	}
	const int MAX_DURATION(30);			// Minutes
	const int PEDAL_TIMES[] = {-100, -50, -25, 0, 25, 50, 100}; // ms around a hit

	double round1(double value) {return std::round(value*10)/10;}

	/// @return From 1
	double getBeat(const Score::Measure& measure, double moment) {return (moment-measure.begin)*measure.beatUnit+1;}

	/// Unit of the beats of a score, read in its LilyPond source: the 8 of 6/8.
	/// @return 4 without any time signature, 0 if the score has several units
	int getBeatUnit(const QString& source)
	{
		static const QRegularExpression TIME("\\\\time\\s+\\d+/(\\d+)");
		int unit = 0;
		QRegularExpressionMatchIterator it = TIME.globalMatch(source);
		while (it.hasNext())
		{
			const int found = it.next().captured(1).toInt();
			if (unit!=0 && found!=unit)
			{
				return 0;
			}
			unit = found;
		}
		return unit>0 ? unit : 4;
	}

	QByteArray toData(const ExerciseTake& take) {return QJsonDocument(take.toJson()).toJson(QJsonDocument::Compact);}

	QJsonObject getSpread(std::vector<double> values)
	{
		std::sort(values.begin(), values.end());
		return QJsonObject{{"count", int(values.size())}, {"min", round1(values.front())}, {"median", round1(values[values.size()/2])}, {"max", round1(values.back())}};
	}

	/// @return -1 before the first position
	int getPedalPosition(const std::vector<QPoint>& pedal, int time)
	{
		const auto it = std::upper_bound(pedal.begin(), pedal.end(), time, [](int t, const QPoint& p) {return t<p.x();});
		return it==pedal.begin() ? -1 : std::prev(it)->y();
	}

	/// Folder: name, or path, of the first ones
	void readExpanded(const ExerciseList::Node& folder, const QString& path, std::map<QString, bool>& rExpanded)
	{
		for (const ExerciseList::Node::Ptr& pNode : folder.children)
		{
			if (pNode->bFolder)
			{
				rExpanded[path+pNode->name] = pNode->bExpanded;
				readExpanded(*pNode, path+pNode->name+"/", rExpanded);
			}
		}
	}

	void setExpanded(const ExerciseList::Node& folder, const QString& path, const std::map<QString, bool>& expanded)
	{
		for (const ExerciseList::Node::Ptr& pNode : folder.children)
		{
			const auto it = expanded.find(path+pNode->name);
			pNode->bExpanded = pNode->bFolder && it!=expanded.end() ? it->second : pNode->bExpanded;
			setExpanded(*pNode, path+pNode->name+"/", expanded);
		}
	}
}

/**
 * Change of the list, already done when the command is created.
 */
class Exercises::ListCommand : public QUndoCommand
{
public:
	/// @param descriptionSession The changes of the same session are only one command, 0 for the other changes
	ListCommand(Exercises* pExercises, const QString& text, const ListState& before, const ListState& after, int descriptionSession): QUndoCommand(text),
		_pExercises(pExercises),
		_before(before),
		_after(after),
		_descriptionSession(descriptionSession),
		_bFirst(true)
	{
	}

	ListCommand* copy() const {return new ListCommand(_pExercises, text(), _before, _after, _descriptionSession);}

	virtual int id() const {return _descriptionSession>0 ? 1 : -1;}
	virtual bool mergeWith(const QUndoCommand* pCommand)
	{
		const ListCommand& next = static_cast<const ListCommand&>(*pCommand);
		if (next._descriptionSession!=_descriptionSession)
		{
			return false;
		}
		_after = next._after;
		return true;
	}

	virtual void undo() {_pExercises->applyListState(_before);}
	virtual void redo()
	{
		if (!_bFirst)
		{
			_pExercises->applyListState(_after);
		}
		_bFirst = false;
	}

private:
	Exercises*	_pExercises;
	ListState	_before;
	ListState	_after;
	int			_descriptionSession;
	bool		_bFirst;
};

/**
 * "Mark as Done" and "Reset the Result", already done when the command is created.
 */
class Exercises::MarkCommand : public QUndoCommand
{
public:
	MarkCommand(Exercises* pExercises, const QString& text, const Statistics::Marks& before, const Statistics::Marks& after, const std::vector<int>& resetIds): QUndoCommand(text),
		_pExercises(pExercises),
		_before(before),
		_after(after),
		_resetIds(resetIds),
		_bFirst(true)
	{
	}

	virtual void undo() {_pExercises->showError(tr("Undo"), _pExercises->applyMarks(_before, _resetIds, false));}
	virtual void redo()
	{
		if (!_bFirst)
		{
			_pExercises->showError(tr("Redo"), _pExercises->applyMarks(_after, _resetIds, true));
		}
		_bFirst = false;
	}

private:
	Exercises*			_pExercises;
	Statistics::Marks	_before;
	Statistics::Marks	_after;
	std::vector<int>	_resetIds;
	bool				_bFirst;
};

QJsonObject Exercises::createSchema(const QJsonObject& properties, const QStringList& required)
{
	QJsonObject schema{{"type", "object"}, {"properties", properties}};
	if (!required.isEmpty())
	{
		schema["required"] = QJsonArray::fromStringList(required);
	}
	return schema;
}

Exercises::Exercises(const Environment& environment, Metronome* pMetronome, MidiEngine* pEngine, QWidget* pParent): QObject(pParent),
	_environment(environment),
	_player(pMetronome, pEngine),
	_drawingIndex(0),
	_section(-1),
	_bSelectingSection(false),
	_bSkipped(false),
	_bUpdateRight(true),
	_port(McpServer::DEFAULT_PORT),
	_pWidget(new ExercisesWidget(&_player, pParent)),
	_pView(new ScoreView(&_player, pParent)),
	_pBanner(new ProposalBanner(pParent)),
	_pParent(pParent),
	_bListModified(false),
	_bCopyNeeded(false),
	_bScoresFileKept(false),
	_descriptionSession(1),
	_revision(0),
	_lastRevision(0),
	_savedRevision(0),
	_current(ExerciseList::ROOT),
	_drawnId(ExerciseList::ROOT),
	_bOpening(false),
	_lastChangeId(0),
	_bDialog(false),
	_bPlaying(false),
	_pEngine(pEngine),
	_pMetronome(pMetronome),
	_pPlayers(nullptr),
	_takesPlayer(Statistics::FIRST_PLAYER),
	_recordedId(0),
	_bKeepDisplay(false),
	_pPlayerChoice(nullptr),
	_bReportClosed(false),
	_bRecordBetter(true),
	_bTabVisible(false),
	_bReady(false),
	_bLadder(false),
	_bLadderRunning(false),
	_ladderStuck(0),
	_ladderStep{ExerciseList::ROOT, 0, 0, 0, -1},
	_bCommands(false),
	_bCommandsSuspended(false),
	_commandsWait(0),
	_lastPad(Pad::UNKNOWN),
	_lastVelocity(0),
	_softCommand(COMMAND_COUNT)
{
	_player.setPatternFunction(_environment.getPattern);
	openStatistics();
	_pPlayers = new Players(_environment.pSettings, _statistics, this);
	_takesPlayer = _pPlayers->getCurrent();
	_pPlayers->setRefusalFunction([this]() {return _player.isPlaying() ? tr("An exercise is being played.") : QString();});
	connect(_pPlayers, &Players::signalPlayer, this, &Exercises::onPlayerChanged);
	connect(_pPlayers, &Players::signalChanged, this, &Exercises::updatePlayer);
	connect(_pPlayers, &Players::signalRemoved, this, &Exercises::moveResults);
	for (Lilypond* pLilypond : {&_lilypond, &_folderLilypond, &_requestLilypond})
	{
		pLilypond->setProgram(_environment.pSettings->value(KEY_PROGRAM).toString());
	}
	if (_environment.pSettings->contains(KEY_CACHE))
	{
		ScoreCache::setDirectory(_environment.pSettings->value(KEY_CACHE).toString());
	}
	_undoStack.setUndoLimit(MAX_UNDO);
	connect(&_undoStack, &QUndoStack::indexChanged, this, &Exercises::updateUndo);
	restoreList();
	computeSpeeds(); // After the list: the time signature of a score is read there
	updateList();
	setListModified(_bListModified);
	updateUndo();
	_timerCopy.setSingleShot(true);
	_timerCopy.setInterval(COPY_DELAY);
	connect(&_timerCopy, &QTimer::timeout, this, &Exercises::saveCopy);

	const QString TITLE = tr("Exercises");
	connect(_pWidget, &ExercisesWidget::signalTempoChanged, this, [this](int tempo)
	{
		_pView->getReportView()->setTab(isTabVisible(), tempo);
		updateCommands();
	});
	connect(_pWidget, &ExercisesWidget::signalExerciseChosen, this, [this, TITLE](int id)
	{
		const QString& error = select(id);
		if (!error.isEmpty())
		{
			_pWidget->setCurrentExercise(_current);
			showError(TITLE, error);
		}
	});
	connect(_pWidget, &ExercisesWidget::signalOpen, this, [this]() {openDialog(_pWidget->getSelectedFolder());});
	connect(_pWidget, &ExercisesWidget::signalAddFiles, this, &Exercises::openDialog);
	connect(_pWidget, &ExercisesWidget::signalFilesDropped, this, &Exercises::open);
	connect(_pWidget, &ExercisesWidget::signalDropped, this, [this](const QStringList& paths) {open(paths);});
	connect(_pWidget, &ExercisesWidget::signalAddFolder, this, [this, TITLE](int folder)
	{
		_pWidget->clearFilter(); // The new folder must be visible
		int id = ExerciseList::ROOT;
		showError(TITLE, addFolder(tr("New folder"), folder, ExerciseList::END, &id));
		_pWidget->editName(id);
	});
	connect(_pWidget, &ExercisesWidget::signalRenamed, this, [this, TITLE](int id, const QString& name) {showError(TITLE, rename(id, name));});
	connect(_pWidget, &ExercisesWidget::signalMoved, this, [this, TITLE](const std::vector<int>& ids, int folder, int position) {showError(TITLE, move(ids, folder, position));});
	connect(_pWidget, &ExercisesWidget::signalRemove, this, &Exercises::removeDialog);
	connect(_pWidget, &ExercisesWidget::signalExpanded, this, [this](int id, bool bExpanded)
	{
		if (ExerciseList::Node* pNode = _list.find(id))
		{
			pNode->bExpanded = bExpanded; // Kept, but it is not a change for the user
			_bCopyNeeded = true;
			_timerCopy.start();
		}
	});
	connect(_pWidget, &ExercisesWidget::signalMarkDone, this, [this, TITLE](const std::vector<int>& ids, bool bDone) {showError(TITLE, setDone(ids, bDone));});
	connect(_pWidget, &ExercisesWidget::signalReset, this, &Exercises::resetDialog);
	connect(_pWidget, &ExercisesWidget::signalObjective, this, [this](const std::vector<int>& ids)
	{
		Objective::Item item;
		const QString& error = createObjective(ids, item);
		showError(tr("Objective"), error.isEmpty() ? addObjective(item) : error);
	});
	connect(_pWidget, &ExercisesWidget::signalUndo, this, [this, TITLE]() {showError(TITLE, _undoStack.canUndo() ? undo() : QString());});
	connect(_pWidget, &ExercisesWidget::signalRedo, this, [this, TITLE]() {showError(TITLE, _undoStack.canRedo() ? redo() : QString());});
	connect(_pWidget, &ExercisesWidget::signalNext, this, [this]() {goTo(getNext());});
	connect(_pWidget, &ExercisesWidget::signalPrevious, this, [this]() {goTo(getPrevious());});
	connect(_pWidget, &ExercisesWidget::signalFilterChanged, this, &Exercises::updateNeighbors);
	connect(_pWidget, &ExercisesWidget::signalDescriptionChanged, this, [this](const QString& text) {setDescription(text, true);});
	connect(_pWidget, &ExercisesWidget::signalDescriptionFinished, this, [this]() {++_descriptionSession;});
	connect(_pWidget, &ExercisesWidget::signalDescriptionFolded, this, [this](bool bFolded) {_environment.pSettings->setValue(KEY_FOLDED, bFolded);});
	_pWidget->setDescriptionFolded(_environment.pSettings->value(KEY_FOLDED, false).toBool());
	connect(_pWidget, &ExercisesWidget::signalDetailsVisible, this, [this](bool state) {_environment.pSettings->setValue(KEY_DETAILS, state);});
	_pWidget->setDetailsVisible(_environment.pSettings->value(KEY_DETAILS, false).toBool());
	connect(_pWidget, &ExercisesWidget::signalDrawAgain, this, [this, TITLE](int id) {showError(TITLE, drawAgain(id));});
	connect(_pWidget, &ExercisesWidget::signalDrawFolder, this, [this, TITLE](int folder)
	{
		if (findLilypond())
		{
			showError(TITLE, drawFolder(folder));
		}
	});
	connect(_pWidget, &ExercisesWidget::signalCancelDrawing, this, &Exercises::cancelDrawing);
	connect(_pWidget, &ExercisesWidget::signalExport, this, [this](const std::vector<int>& ids, bool bPdf) {exportDialog(ids, bPdf ? PDF_FORMAT : LILYPOND_FORMAT);});
	connect(_pWidget, &ExercisesWidget::signalPlayInYarg, this, &Exercises::signalPlayInYarg);
	_pWidget->isFullScore = [this](int id) {return isFullScore(id);};
	connect(_pWidget, &ExercisesWidget::signalUpdateScore, this, &Exercises::signalUpdateScore);
	_pWidget->hasFullScores = [this](int folder) {return hasFullScores(folder);};
	connect(_pWidget, &ExercisesWidget::signalUpdateScores, this, &Exercises::signalUpdateScores);
	_pWidget->canPlayInYarg = [this](const std::vector<int>& ids) {return !getListedExercises(ids).empty();};
	connect(_pWidget, &ExercisesWidget::signalNewList, this, [this, TITLE]()
	{
		if (isReplacementAccepted())
		{
			showError(TITLE, newList());
		}
	});
	connect(_pWidget, &ExercisesWidget::signalOpenList, this, &Exercises::openListDialog);
	connect(_pWidget, &ExercisesWidget::signalOpenRecentList, this, [this](const QString& path) {open({path});});
	connect(_pWidget, &ExercisesWidget::signalSaveList, this, [this]() {saveListDialog(false);});
	connect(_pWidget, &ExercisesWidget::signalSaveListAs, this, [this]() {saveListDialog(true);});
	connect(_pWidget, &ExercisesWidget::signalAddProvided, this, [this, TITLE](const QString& title) {showError(TITLE, addProvided(title));});
	connect(_pWidget, &ExercisesWidget::signalOpenProvidedList, this, [this, TITLE](const QString& title)
	{
		if (isReplacementAccepted())
		{
			showError(TITLE, openProvidedList(title));
		}
	});
	connect(_pWidget, &ExercisesWidget::signalPrint, this, &Exercises::print);
	connect(_pWidget, &ExercisesWidget::signalStatistics, this, [this]() {showStatistics(true);});
	connect(_pWidget, &ExercisesWidget::signalExerciseStatistics, this, [this, TITLE](int id)
	{
		const QString& error = id==_current ? QString() : select(id); // The window follows the exercise which is displayed
		error.isEmpty() ? showStatistics(true) : showError(TITLE, error);
	});
	connect(_pWidget, &ExercisesWidget::signalPrintExercise, this, [this, TITLE](int id)
	{
		if (id==_current && !_player.getScore().isEmpty())
		{
			print();
			return;
		}
		showError(TITLE, select(id, [this](const QString& error) // When it is drawn. The view already shows the error
		{
			if (error.isEmpty())
			{
				QMetaObject::invokeMethod(this, &Exercises::print, Qt::QueuedConnection);
			}
		}));
	});
	connect(_pWidget, &ExercisesWidget::signalSave, this, &Exercises::saveDialog);
	connect(_pWidget, &ExercisesWidget::signalPlay, this, [this](int tempo, int repeatCount)
	{
		if (!playInstead || !playInstead(false))
		{
			play(tempo, repeatCount, _pWidget->isFollowing());
		}
	});
	connect(_pWidget, &ExercisesWidget::signalPlayLoop, this, [this](int tempo)
	{
		if (!playInstead || !playInstead(true))
		{
			play(tempo, 0, _pWidget->isFollowing());
			if (ExerciseList::Node* pNode = getNode())
			{
				pNode->repeatCount = _pWidget->getRepeatCount(); // Only this time
			}
		}
	});
	connect(_pWidget, &ExercisesWidget::signalStop, this, &Exercises::stop);
	_timerLadder.setSingleShot(true);
	connect(&_timerLadder, &QTimer::timeout, this, &Exercises::playLadderStep);
	_bLadder = _environment.pSettings->value(KEY_LADDER, false).toBool();
	_pWidget->setTempoLadder(_bLadder);
	connect(_pWidget, &ExercisesWidget::signalTempoLadder, this, &Exercises::setTempoLadder);
	connect(_pWidget, &ExercisesWidget::signalFindSettings, this, &Exercises::findHiHat);
	connect(_pBanner, &ProposalBanner::signalAnswered, this, &Exercises::answerProposal);
	connect(_pView, &ScoreView::signalAdd, this, [this, TITLE]() {showError(TITLE, addTemporary());});
	connect(_pWidget, &ExercisesWidget::signalLiveColors, this, [this](bool state)
	{
		_environment.pSettings->setValue(KEY_COLORS, state);
		_pView->setLiveColors(state);
	});
	connect(_pView, &ScoreView::signalButton, this, [this]()
	{
		const std::function<void()> action = _messageAction;
		if (action)
		{
			action();
		}
	});	connect(_pView, &ScoreView::signalOtherButton, this, [this]()
	{
		const std::function<void()> action = _otherAction;
		if (action)
		{
			action();
		}
	});
	connect(_pView, &ScoreView::signalCancel, this, &Exercises::cancelScore);
	connect(_pView, &ScoreView::signalSelectionChanged, this, &Exercises::updateSelection);
	connect(_pView, &ScoreView::signalFullScreenChanged, this, [this]()
	{
		updateReport(false);
		setDrumCommands(_bCommands || (_pView->isFullScreen() && _player.getState()==ExercisePlayer::READY), NEXT_WAIT);
	});
	const bool bColors = _environment.pSettings->value(KEY_COLORS, true).toBool();
	_pWidget->setLiveColors(bColors);
	_pView->setLiveColors(bColors);
	connect(&_player, &ExercisePlayer::signalStateChanged, this, &Exercises::onStateChanged);

	// In the main window and on the full screen: the shortcut follows the score
	QShortcut* pPlay = new QShortcut(QKeySequence(Qt::Key_Space), _pView);
	pPlay->setAutoRepeat(false);
	connect(pPlay, &QShortcut::activated, _pWidget, &ExercisesWidget::togglePlay);

	// Report, and pads used as buttons
	ExerciseReportView* pReport = _pView->getReportView();
	connect(pReport, &ExerciseReportView::signalWork, this, &Exercises::work);
	connect(pReport, &ExerciseReportView::signalAgain, this, &Exercises::playAgain);
	connect(pReport, &ExerciseReportView::signalFaster, this, &Exercises::playFaster);
	connect(pReport, &ExerciseReportView::signalNext, this, [this]() {goTo(getNext());});
	connect(pReport, &ExerciseReportView::signalPrevious, this, [this]() {goTo(getPrevious());});
	connect(pReport, &ExerciseReportView::signalClosed, this, [this]() {closeReport(true);});
	QMenu* pMenuPlayer = new QMenu(pReport);
	pMenuPlayer->setObjectName("menuReportPlayer");
	pReport->getPlayerButton()->setMenu(pMenuPlayer);
	connect(pMenuPlayer, &QMenu::aboutToShow, this, [this, pMenuPlayer]()
	{
		pMenuPlayer->clear();
		PlayerChoice::fillMenu(pMenuPlayer, *_pPlayers, _pPlayers->getCurrent(), [this](qint64 player) {showError(tr("Players"), setPlayedBy(player));});
	});
	const QStringList& names = _environment.pSettings->value(KEY_COMMAND_PADS).toStringList();
	for (int i=0; i<COMMAND_COUNT; ++i)
	{
		_commandPads[i] = getDefaultPad(DrumCommand(i));
	}
	for (int i=0; i<std::min(int(names.size()), int(COMMAND_COUNT)); ++i)
	{
		for (const int padType : getCommandPads())
		{
			if (getCommandPadName(padType)==names[i])
			{
				setPad(DrumCommand(i), padType);
			}
		}
	}
	_timerCommands.setInterval(COMMANDS_PERIOD);
	connect(&_timerCommands, &QTimer::timeout, this, &Exercises::updateCommands);
	_timerSoftCommand.setSingleShot(true);
	_timerSoftCommand.setInterval(SOFT_COMMAND_DELAY);
	connect(&_timerSoftCommand, &QTimer::timeout, this, [this]() {useCommand(_softCommand);});
	connect(pEngine, &MidiEngine::signalMidiOut, this, &Exercises::onDrumHit);
	const ScoreMatcher::ForceCheck defaultCheck;
	ScoreMatcher::ForceCheck check;
	check.bChecked = _environment.pSettings->value(KEY_FORCE, defaultCheck.bChecked).toBool();
	check.ghostLimit = _environment.pSettings->value(KEY_GHOSTS, defaultCheck.ghostLimit).toInt();
	check.accentPercent = _environment.pSettings->value(KEY_ACCENTS, defaultCheck.accentPercent).toInt();
	_pWidget->setForceCheck(check);
	_player.setForceCheck(_pWidget->getForceCheck());
	connect(_pWidget, &ExercisesWidget::signalForceCheck, this, &Exercises::onForceCheck);
	connect(_pWidget, &ExercisesWidget::signalLearnForce, this, &Exercises::learnForce);
	_pWidget->setPreciseTime(_environment.pSettings->value(KEY_PRECISE, false).toBool());
	_player.setPreciseTime(_pWidget->isPreciseTime());
	connect(_pWidget, &ExercisesWidget::signalPreciseTime, this, [this](bool state)
	{
		_environment.pSettings->setValue(KEY_PRECISE, state);
		_bRecordBetter = false; // As in onForceCheck()
		_player.setPreciseTime(state);
		_bRecordBetter = true;
	});
	updateKit();

	// Music of the song with the exercises which come from a song
	_pWidget->setMusic(_environment.pSettings->value(KEY_MUSIC, true).toBool());
	_pWidget->setMusicVolume(_environment.pSettings->value(KEY_MUSIC_VOLUME, MUSIC_VOLUME).toInt());
	int drumsVolume = _environment.pSettings->value(KEY_SONG_DRUMS_VOLUME, 0).toInt();
	if (!_environment.pSettings->value(KEY_SONG_DRUMS_RELATIVE, false).toBool())
	{
		// The volume of the music did not change the one of its drums before: they must be as loud as the last time
		drumsVolume = std::min(100, 100*drumsVolume/std::max(1, _pWidget->getMusicVolume()));
		_environment.pSettings->setValue(KEY_SONG_DRUMS_VOLUME, drumsVolume);
		_environment.pSettings->setValue(KEY_SONG_DRUMS_RELATIVE, true);
	}
	_pWidget->setSongDrumsVolume(drumsVolume);
	_player.setMusic(_pWidget->isMusic());
	_player.setMusicVolume(toGain(_pWidget->getMusicVolume()));
	_player.setSongDrumsVolume(toGain(_pWidget->getSongDrumsVolume()));
	_player.setMusicFunction([this](const QString& songId) {return findMusic(songId);});
	connect(_pWidget, &ExercisesWidget::signalMusic, this, [this](bool state)
	{
		_environment.pSettings->setValue(KEY_MUSIC, state);
		_player.setMusic(state || (_pMixer && _pMixer->isForced(SoundMixer::MUSIC)));
	});
	connect(_pWidget, &ExercisesWidget::signalMusicVolume, this, [this](int percent)
	{
		_environment.pSettings->setValue(KEY_MUSIC_VOLUME, percent);
		_player.setMusicVolume(toGain(percent));
	});
	connect(_pWidget, &ExercisesWidget::signalSongDrumsVolume, this, [this](int percent)
	{
		_environment.pSettings->setValue(KEY_SONG_DRUMS_VOLUME, percent);
		_player.setSongDrumsVolume(toGain(percent));
	});
	createMusicKeys();
	createDrums();
	connect(&_player, &ExercisePlayer::signalScoreChanged, this, &Exercises::updateMusic);
	connect(&_player, &ExercisePlayer::signalScoreChanged, this, &Exercises::updateKitLimits);
	_pWidget->setDrumCommands(_environment.pSettings->value(KEY_COMMANDS, true).toBool());
	connect(_pWidget, &ExercisesWidget::signalCommandPads, this, [this]() {CommandPadsDlg(*this, _pWidget).exec();});
	connect(_pWidget, &ExercisesWidget::signalDrumCommands, this, [this](bool state)
	{
		_environment.pSettings->setValue(KEY_COMMANDS, state);
		setDrumCommands(state && !_player.isPlaying() && (_pView->isReportVisible() || _pView->isFullScreen()));
	});

	addTools();
}

void Exercises::setMixer(SoundMixer* pMixer)
{
	// From the percents of toGain() to dB
	const auto toDecibels = [](int percent) {return percent<=0 ? int(SoundMixer::MIN_VOLUME) : std::max(int(SoundMixer::MIN_VOLUME), int(std::lround(40*std::log10(percent/100.))));};
	const auto toPercent = [](int volume) {return volume<=SoundMixer::MIN_VOLUME ? 0 : std::clamp(int(std::lround(100*std::pow(10., volume/40.))), 1, 100);};

	// There are less percents than dB at the lowest volumes: the last dB are shown as long as their percent does not change, otherwise the arrows would stay on the same one
	struct Typed
	{
		int	percent = -1;
		int	volume = 0;
	};
	const auto toShown = [toDecibels](const Typed& typed, int percent) {return percent==typed.percent ? typed.volume : toDecibels(percent);};
	const std::shared_ptr<Typed> pMusicVolume(new Typed);
	const std::shared_ptr<Typed> pDrumsVolume(new Typed);
	const std::shared_ptr<Typed> pScoreVolume(new Typed);
	_pMixer = pMixer;
	_player.setLevels(pMixer->getLevels());
	pMixer->share(SoundMixer::MUSIC, SoundMixer::Shared{
		[this, toShown, pMusicVolume]() {return toShown(*pMusicVolume, _pWidget->getMusicVolume());},
		[this, toPercent, pMusicVolume](int volume) {*pMusicVolume = Typed{toPercent(volume), volume}; _pWidget->setMusicVolume(pMusicVolume->percent);},
		[this]() {return !_pWidget->isMusic();}, [this](bool state) {_pWidget->setMusic(!state);}});
	pMixer->share(SoundMixer::DRUMS, SoundMixer::Shared{
		[this, toShown, pDrumsVolume]() {return toShown(*pDrumsVolume, _pWidget->getSongDrumsVolume()>0 ? _pWidget->getSongDrumsVolume() : _heardDrumsVolume);},
		[this, toPercent, pDrumsVolume](int volume) {*pDrumsVolume = Typed{toPercent(volume), volume}; _pWidget->setSongDrumsVolume(pDrumsVolume->percent);},
		[this]() {return _pWidget->getSongDrumsVolume()==0;},
		[this](bool state)
		{
			// Without the drums in the Exercises tab too: their volume is found again later
			_pWidget->setSongDrumsVolume(state ? 0 : _heardDrumsVolume);
		}});
	pMixer->share(SoundMixer::SCORE, SoundMixer::Shared{
		[this, toShown, pScoreVolume]() {return toShown(*pScoreVolume, _pWidget->getDrumsVolume());},
		[this, toPercent, pScoreVolume](int volume) {*pScoreVolume = Typed{toPercent(volume), volume}; _pWidget->setDrumsVolume(pScoreVolume->percent);},
		[this]() {return !_pWidget->isDrums();}, [this](bool state) {_pWidget->setDrums(!state);}});
	_heardDrumsVolume = _pWidget->getSongDrumsVolume()>0 ? _pWidget->getSongDrumsVolume() : std::clamp(_environment.pSettings->value(KEY_SONG_DRUMS_HEARD, 100).toInt(), 1, 100);
	connect(_pWidget, &ExercisesWidget::signalMusic, pMixer, [pMixer]() {pMixer->notify(SoundMixer::MUSIC);});
	connect(_pWidget, &ExercisesWidget::signalMusicVolume, pMixer, [pMixer]() {pMixer->notify(SoundMixer::MUSIC);});
	connect(_pWidget, &ExercisesWidget::signalSongDrumsVolume, pMixer, [this, pMixer, toDecibels](int percent)
	{
		if (toDecibels(percent)>SoundMixer::MIN_VOLUME && percent!=_heardDrumsVolume)
		{
			_heardDrumsVolume = percent;
			_environment.pSettings->setValue(KEY_SONG_DRUMS_HEARD, percent);
		}
		pMixer->notify(SoundMixer::DRUMS);
	});
	connect(_pWidget, &ExercisesWidget::signalDrums, pMixer, [pMixer]() {pMixer->notify(SoundMixer::SCORE);});
	connect(_pWidget, &ExercisesWidget::signalDrumsVolume, pMixer, [pMixer]() {pMixer->notify(SoundMixer::SCORE);});
	connect(pMixer, &SoundMixer::signalChanged, this, [this]() // A solo
	{
		_player.setMusic(_pWidget->isMusic() || _pMixer->isForced(SoundMixer::MUSIC));
		if (_player.isPlaying() && isDrumsHeard() && !_player.hasDrumSamples()) // Never read again for a volume: the sounds of a plugin can be recorded
		{
			_pMenuSounds->load();
		}
		updateDrums();
	});
}

/// The notes of the score heard with their sounds, and the button which only follows the score
void Exercises::createDrums()
{
	_pMenuSounds = new DrumSoundsMenu(_environment.getSongs, _pWidget);
	_pWidget->setSoundsMenu(_pMenuSounds);
	_pWidget->setDrums(_environment.pSettings->value(KEY_DRUMS, false).toBool());
	_pWidget->setDrumsVolume(_environment.pSettings->value(KEY_DRUMS_VOLUME, DRUMS_VOLUME).toInt());
	updateDrums();
	connect(_pMenuSounds, &DrumSoundsMenu::signalLoaded, this, [this]()
	{
		_player.setDrumSamples(_pMenuSounds->getSounds().pSamples);
		_pWidget->setDrumsWarning(_pMenuSounds->getWarning());
	});
	connect(_pWidget, &ExercisesWidget::signalDrums, this, [this](bool state)
	{
		_environment.pSettings->setValue(KEY_DRUMS, state);
		updateDrums();
		if (state)
		{
			_pMenuSounds->load(true); // The user knows at once if the sounds are found
		}
	});
	connect(_pWidget, &ExercisesWidget::signalDrumsVolume, this, [this](int percent)
	{
		_environment.pSettings->setValue(KEY_DRUMS_VOLUME, percent);
		updateDrums();
	});

	_pWidget->setFollowing(_environment.pSettings->value(KEY_FOLLOWING, false).toBool());
	connect(_pWidget, &ExercisesWidget::signalFollowing, this, [this](bool state)
	{
		_environment.pSettings->setValue(KEY_FOLLOWING, state);
		if (!state)
		{
			showLadderTempo();
		}
		updateReport(false);
	});
}

/// Also with a solo of the mixer
void Exercises::onPluginSaved()
{
	if (isDrumsHeard())
	{
		_pMenuSounds->load(); // Nothing is read if the plugin is the same
	}
}

bool Exercises::isDrumsHeard() const
{
	return _pWidget->isDrums() || (_pMixer && _pMixer->isForced(SoundMixer::SCORE));
}

void Exercises::updateDrums()
{
	_player.setDrumsVolume(isDrumsHeard() ? toGain(_pWidget->getDrumsVolume()) : 0);
}

void Exercises::onForceCheck()
{
	const ScoreMatcher::ForceCheck check = _pWidget->getForceCheck();
	_environment.pSettings->setValue(KEY_FORCE, check.bChecked);
	_environment.pSettings->setValue(KEY_GHOSTS, check.ghostLimit);
	_environment.pSettings->setValue(KEY_ACCENTS, check.accentPercent);
	_bRecordBetter = false; // An exercise does not become done with a change of these settings
	_player.setForceCheck(check);
	_bRecordBetter = true;
}

/**
 * Finds the settings of the accents and of the ghost notes from what the user plays.
 */
void Exercises::learnForce()
{
	if (!_player.isEngineRunning())
	{
		QMessageBox::information(_pWidget, tr("Learn the accents and the ghost notes"), tr("eProDrums does not receive your drum kit: click on Start first."));
		return;
	}
	const bool bCommands = _bCommands;
	setDrumCommands(false); // The hits of the user are for the assistant
	ScoreMatcher::ForceCheck check = _pWidget->getForceCheck();
	bool bAccepted = false;
	{
		ForceLearnDlg dialog(_pMetronome, check, _pWidget);
		connect(_pEngine, &MidiEngine::signalMidiOut, &dialog, &ForceLearnDlg::onHit);
		connect(_pEngine, &MidiEngine::signalHitIgnored, &dialog, &ForceLearnDlg::onHit);
		connect(_pEngine, &MidiEngine::signalBeat, &dialog, &ForceLearnDlg::onBeat);
		bAccepted = dialog.exec()==QDialog::Accepted;
		check = dialog.getResult().check;
	}
	if (bAccepted)
	{
		_pWidget->setForceCheck(check);
	}
	if (bCommands)
	{
		setDrumCommands(true);
	}
}

/// The files which are not found are searched again the next time: the library of the songs is perhaps not read yet
SongAudio::Files Exercises::findMusic(const QString& songId) const
{
	if (songId!=_musicId || _musicFiles.isEmpty())
	{
		_musicId = songId;
		_musicFiles = _environment.findSongPath ? SongAudio::find(_environment.findSongPath(songId)) : SongAudio::Files();
	}
	return _musicFiles;
}

void Exercises::updateMusic()
{
	const Score::Song& song = _player.getScore().getSong();
	const SongAudio::Files files = song.isEmpty() ? SongAudio::Files() : findMusic(song.id);
	_pWidget->setMusicState(!song.isEmpty(), !files.isEmpty(), !files.drumPaths.isEmpty());
	updateKey();
}

void Exercises::createMusicKeys()
{
	_pWidget->setGap(_environment.pSettings->value(KEY_GAP, 0).toInt());
	_player.setGap(_pWidget->getGap());
	connect(_pWidget, &ExercisesWidget::signalGap, this, [this](int barCount)
	{
		_environment.pSettings->setValue(KEY_GAP, barCount);
		_player.setGap(barCount); // For the next time
	});
	_pWidget->fillSections = [this](QMenu* pMenu) {fillSections(pMenu);};
	connect(_pWidget, &ExercisesWidget::signalMusicKey, this, &Exercises::setMusicKey);
	connect(_pWidget, &ExercisesWidget::signalSongKey, this, [this](int key) {setSongKey(_player.getScore().getSong().id, key);});
}

int Exercises::getMusicKey(const QString& songId) const
{
	return _rehearsal.songId==songId && !songId.isEmpty() ? _rehearsal.key : _environment.pSettings->value(KEY_MUSIC_KEYS).toMap().value(songId).toInt();
}

int Exercises::getSongKey(const QString& songId) const
{
	return MusicKey::find(_environment.pSettings->value(KEY_SONG_KEYS).toMap().value(songId).toString());
}

void Exercises::setSongKey(const QString& songId, int key)
{
	if (!songId.isEmpty() && key!=getSongKey(songId))
	{
		QVariantMap keys = _environment.pSettings->value(KEY_SONG_KEYS).toMap();
		keys[songId] = MusicKey::toId(key);
		if (key==MusicKey::UNKNOWN)
		{
			keys.remove(songId);
		}
		_environment.pSettings->setValue(KEY_SONG_KEYS, keys);
		updateKey();
		emit signalKeyChanged(songId);
	}
}

/// Of the song which is displayed
void Exercises::setMusicKey(int semitones)
{
	const QString songId = _player.getScore().getSong().id;
	semitones = std::clamp(semitones, -SongMusic::MAX_KEY, int(SongMusic::MAX_KEY));
	if (songId.isEmpty() || semitones==getMusicKey(songId))
	{
		return;
	}
	if (_rehearsal.songId==songId)
	{
		_rehearsal.key = semitones; // Of the setlist: the one of the exercises does not change
	}
	else
	{
		QVariantMap keys = _environment.pSettings->value(KEY_MUSIC_KEYS).toMap();
		keys[songId] = semitones;
		if (semitones==0)
		{
			keys.remove(songId);
		}
		_environment.pSettings->setValue(KEY_MUSIC_KEYS, keys);
	}
	updateKey();
	emit signalKeyChanged(songId);
}

void Exercises::setRehearsal(const RehearsedSong& song)
{
	_rehearsal = song;
	_screen.setActive(_bPlaying || !_rehearsal.songId.isEmpty()); // The musicians talk between two songs
	_pView->setAddVisible(isTemporary() && song.songId.isEmpty());
	_pView->setRehearsed(!song.songId.isEmpty());
	updateKey();
}

void Exercises::updateKey()
{
	const QString& songId = _player.getScore().getSong().id;
	_pWidget->setSongKey(getSongKey(songId));
	_pWidget->setMusicKey(getMusicKey(songId));
	_player.setKey(getMusicKey(songId));
}

void Exercises::updateSongs()
{
	updateMusic();
	updateSounds();
}

/// The exercises whose song can be heard have another icon in the list
void Exercises::updateSounds()
{
	// The files which were not found are searched again, as in findMusic(): their drive can be connected now
	for (auto it=_sounds.begin(); it!=_sounds.end();)
	{
		it = it->second.second ? std::next(it) : _sounds.erase(it);
	}
	std::set<int> ids;
	for (const ExerciseList::Node* pNode : _list.getExercises())
	{
		if (hasSound(*pNode))
		{
			ids.insert(pNode->id);
		}
	}
	_pWidget->setSounds(ids);
}

/// The files of a song are looked for once, as long as the song stays at the same place. See also updateSounds()
bool Exercises::hasSound(const ExerciseList::Node& node) const
{
	const QString id = Score::Song::readId(node.score.source);
	const QString path = id.isEmpty() || !_environment.findSongPath ? QString() : _environment.findSongPath(id);
	if (path.isEmpty())
	{
		return false;
	}
	std::pair<QString, bool>& rSound = _sounds[id];
	if (rSound.first!=path)
	{
		rSound = std::make_pair(path, !SongAudio::find(path).isEmpty());
	}
	return rSound.second;
}

void Exercises::updateKit()
{
	const DrumKitMidiMap& kit = _environment.getKit();
	_bRecordBetter = false; // As in onForceCheck()
	const bool bNoPedal = _player.isNoHiHatPedal();
	const bool bNoControl = _player.isNoHiHatControl();
	_player.setKit(kit.getDescription().isWithoutHiHatPedal(), !kit.hasHiHatControl(), DrumSound::getMissing(kit.getTriggers()), DrumSound::isOneCrash(kit.getTriggers()));
	_bRecordBetter = true;
	if (bNoPedal!=_player.isNoHiHatPedal() || bNoControl!=_player.isNoHiHatControl())
	{
		updateResults(); // Other exercises are out of reach
	}
	updateNeighbors();
}

bool Exercises::isOutOfReach(const ExerciseList::Node& node) const
{
	return ExerciseList::isOutOfReach(node, _player.isNoHiHatPedal(), _player.isNoHiHatControl());
}

Exercises::~Exercises()
{
	saveCopy();
	if (_pStatsWindow && _pStatsWindow->isVisible())
	{
		_environment.pSettings->setValue(KEY_STATS_GEOMETRY, _pStatsWindow->saveGeometry());
	}
	_pEngine->disconnect(this);
	_player.disconnect(this);
	_player.disconnect(_pWidget);
	_player.disconnect(_pView);
}

QStringList Exercises::getProvidedFiles()
{
	return ExerciseList::getProvidedFiles();
}

bool Exercises::isExerciseFile(const QString& path)
{
	const QString suffix = QFileInfo(path).suffix().toLower();
	return suffix=="ly" || suffix==EXTENSION || ExerciseList::isListFile(path);
}

void Exercises::showError(const QString& title, const QString& error)
{
	if (!error.isEmpty())
	{
		QMessageBox::critical(_pParent, title, error);
	}
}

void Exercises::updateList()
{
	updateSounds();
	_pWidget->setList(_list);
	updateResults();
	_pWidget->setCurrentExercise(_current);
	_pWidget->setListFile(_listPath, _list.title, _bListModified);

	QStringList recentLists;
	for (const QString& path : _environment.pSettings->value(KEY_LIST_RECENT).toStringList())
	{
		if (path!=_listPath && ExerciseList::isLocalPath(path) && QFileInfo(path).isFile())
		{
			recentLists << path;
		}
	}
	_pWidget->setRecentLists(recentLists);
	updateNeighbors();
}

/// Name of the list, and copy in the folder of eProDrums
void Exercises::showModified()
{
	_bListModified = _revision!=_savedRevision;
	_pWidget->setListFile(_listPath, _list.title, _bListModified);
	_bCopyNeeded = true;
	_timerCopy.start();
}

/// @param state true for a change without an undo
void Exercises::setListModified(bool state)
{
	_revision = state ? ++_lastRevision : _revision;
	_savedRevision = state ? -1 : _revision;
	showModified();
}

Exercises::ListState Exercises::getListState() const
{
	return ListState{_list.getShape(), _list.getScoresShape(), _list.description, _pTemporary ? int(ExerciseList::ROOT) : _current, _revision};
}

/**
 * @param text What the user has done
 * @param before State of the list before the change, which is already done
 */
void Exercises::push(const QString& text, const ListState& before, int descriptionSession)
{
	// A change of "My Scores" is not to save in the file of the pack
	const bool bPack = !(before.shape==_list.getShape()) || before.description!=_list.description;
	_revision = bPack ? ++_lastRevision : _revision;
	_undoStack.push(new ListCommand(this, text, before, getListState(), descriptionSession));
	showModified();
}

void Exercises::applyListState(const ListState& state)
{
	if (_bUndoBlocked)
	{
		return;
	}
	const bool bScores = !(state.scores==_list.getScoresShape());
	_list.setShape(state.shape, state.scores, _removed);
	_list.description = state.description;
	_revision = state.revision;
	if (!getNode())
	{
		removeCurrent(tr("This exercise was removed."));
	}
	showModified();
	updateList();
	_pWidget->showScores(bScores); // The user sees what has changed
	if (_current==ExerciseList::ROOT && state.current!=ExerciseList::ROOT && _list.find(state.current))
	{
		select(state.current);
	}
}

QString Exercises::undo()
{
	if (_player.isPlaying())
	{
		return tr("Another exercise is being played.");
	}
	if (!_undoStack.canUndo())
	{
		return tr("There is nothing to undo.");
	}
	++_descriptionSession;
	_undoStack.undo();
	return QString();
}

QString Exercises::redo()
{
	if (_player.isPlaying())
	{
		return tr("Another exercise is being played.");
	}
	if (!_undoStack.canRedo())
	{
		return tr("There is nothing to redo.");
	}
	_undoStack.redo();
	return QString();
}

void Exercises::updateUndo()
{
	_pWidget->setUndo(_undoStack.canUndo() ? _undoStack.undoText() : QString(), _undoStack.canRedo() ? _undoStack.redoText() : QString());
}

/// Another list is open
void Exercises::clearUndo()
{
	_undoStack.clear();
	for (const auto& node : _removed) {keepResults(*node.second);}
	_removed.clear();
	updateUndo();
}

/// Another player: "Mark as Done" and "Reset the Result" are forgotten, the changes of the list can still be undone
void Exercises::clearMarkUndo()
{
	std::vector<std::pair<ListCommand*, bool>> commands; // With true if it is done, false if it was undone
	for (int i=0; i<_undoStack.count(); ++i)
	{
		if (const ListCommand* pCommand = dynamic_cast<const ListCommand*>(_undoStack.command(i)))
		{
			commands.emplace_back(pCommand->copy(), i<_undoStack.index());
		}
	}
	const QScopedValueRollback<bool> blocked(_bUndoBlocked, true);
	_undoStack.clear();
	int index = 0;
	for (const auto& command : commands)
	{
		_undoStack.push(command.first);
		index = command.second ? _undoStack.index() : index;
	}
	_undoStack.setIndex(index);
	updateUndo();
}

/// All the exercises which can have a last result, also the removed ones: they can come back with Undo
std::vector<ExerciseList::Node*> Exercises::getResultNodes() const
{
	std::vector<ExerciseList::Node*> nodes = _list.getExercises();
	for (const auto& node : _removed)
	{
		if (!node.second->bFolder)
		{
			nodes.push_back(node.second.get());
		}
	}
	return nodes;
}

ExerciseList::Node* Exercises::findNode(int id) const
{
	return id==ExerciseList::ROOT ? nullptr : _pTemporary && _pTemporary->id==id ? _pTemporary.get() : _list.find(id);
}

const ExerciseList::Node* Exercises::getCurrentNode() const
{
	return getNode();
}

QString Exercises::getCopyPath() const
{
	const QString path = _environment.pSettings->value(KEY_LIST_COPY).toString();
	return path.isEmpty() ? QDir(QStandardPaths::writableLocation(QStandardPaths::AppLocalDataLocation)).filePath(QString("last.")+ExerciseList::SUFFIX) : path; // See restoreList()
}

/// File of "My Scores", beside the copy of the pack
QString Exercises::getScoresPath() const
{
	return QFileInfo(getCopyPath()).dir().filePath(QString("my-scores.")+ExerciseList::SUFFIX);
}

/// The content of an exercise has changed, without an undo
void Exercises::setModified(const ExerciseList::Node& node)
{
	if (ExerciseList::isScore(node))
	{
		_bCopyNeeded = true;
		_timerCopy.start();
	}
	else
	{
		setListModified();
	}
}

/**
 * The pack is written in the folder of eProDrums: nothing is lost if the user forgets to save it. "My Scores" is beside it, it has no other file.
 */
void Exercises::saveCopy()
{
	_timerCopy.stop();
	if (!_bCopyNeeded)
	{
		return;
	}
	const QString path = getCopyPath();
	QDir().mkpath(QFileInfo(path).path());
	const QString& error = _list.write(path);
	if (!error.isEmpty())
	{
		std::cout << "The exercise pack can't be written in " << path.toStdString() << ": " << error.toStdString() << std::endl;
		return;
	}
	const QString& scoresError = _bScoresFileKept ? QString() : _list.writeScores(getScoresPath());
	if (!scoresError.isEmpty())
	{
		std::cout << "\"My Scores\" can't be written in " << getScoresPath().toStdString() << ": " << scoresError.toStdString() << std::endl;
		return;
	}
	_bCopyNeeded = false;
	_environment.pSettings->setValue(KEY_LIST_FILE, _listPath);
	_environment.pSettings->setValue(KEY_LIST_MODIFIED, _bListModified);
}

/**
 * Pack and "My Scores" of the last time.
 */
void Exercises::restoreList()
{
	restorePack();
	const QString path = getScoresPath();
	if (QFileInfo(path).exists())
	{
		const QString& error = _list.readScores(path);
		if (!error.isEmpty())
		{
			// Damaged, or written by a newer version: the empty list of this time must not replace it
			const QString& kept = putAside(path);
			_bScoresFileKept = kept.isEmpty();
			std::cout << "\"My Scores\" can't be read in " << path.toStdString() << ": " << error.toStdString() << ". This file is kept"
				<< (kept.isEmpty() ? std::string(", the scores of this time are not written") : " as "+kept.toStdString()) << std::endl;
		}
		return;
	}

	// First time with "My Scores": what eProDrums has added to the pack goes there, and the pack is as it was before
	if (_list.moveToScores({tr(SONG_FOLDER), tr(PATTERN_FOLDER), tr(ASSISTANT_NAME)}))
	{
		ExerciseList provided;
		_bListModified = !_listPath.isEmpty() || !provided.readProvidedList(_list.title).isEmpty() || !_list.isSamePack(provided);
	}
}

/**
 * The file is read if it has all the changes: it can come from another computer meanwhile.
 */
void Exercises::restorePack()
{
	if (_environment.pSettings->contains(KEY_LIST_MODIFIED))
	{
		_listPath = _environment.pSettings->value(KEY_LIST_FILE).toString();
		_bListModified = _environment.pSettings->value(KEY_LIST_MODIFIED).toBool();
		if (!_bListModified && !_listPath.isEmpty() && _list.read(_listPath).isEmpty())
		{
			return;
		}
		QString copyPath = getCopyPath();
		if (!QFileInfo(copyPath).exists()) // Name of the previous versions
		{
			copyPath = QFileInfo(copyPath).dir().filePath(QFileInfo(copyPath).completeBaseName()+"."+ExerciseList::OLD_SUFFIX);
		}
		if (_list.read(copyPath).isEmpty())
		{
			const bool bProvided = _listPath.isEmpty() && !_bListModified;
			ExerciseList provided;
			if (bProvided && provided.readProvidedList(_list.title).isEmpty())
			{
				// The one of this version: its lessons and its folders can be other ones
				std::map<QString, bool> expanded;
				readExpanded(_list.getRoot(), QString(), expanded);
				setExpanded(provided.getRoot(), QString(), expanded);
				for (const ExerciseList::Node* pOld : _list.getExercises())
				{
					for (ExerciseList::Node* pNode : provided.getExercises())
					{
						pNode->repeatCount = pNode->provided==pOld->provided ? pOld->repeatCount : pNode->repeatCount;
					}
				}
				_list = std::move(provided);
			}
			if (!bProvided || !_list.title.isEmpty() || _list.getRoot().children.empty())
			{
				return;
			}
			// It has the exercises of the first version of the lists, without any change
		}
		_listPath.clear();
		_bListModified = false;
	}
	_list.readProvidedList(ExerciseList::getProvidedLists().value(0));
}

void Exercises::addRecentList(const QString& path)
{
	QStringList paths = _environment.pSettings->value(KEY_LIST_RECENT).toStringList();
	paths.removeAll(path);
	paths.prepend(path);
	_environment.pSettings->setValue(KEY_LIST_RECENT, paths.mid(0, MAX_RECENT));
	_environment.pSettings->setValue(KEY_LIST_DIR, QFileInfo(path).absolutePath());
}

/// Export Everything needs all the results, even if the exercise is not in the list anymore
void Exercises::keepResults(const ExerciseList::Node& node)
{
	keepResult(node.oldTake, _takesPlayer, node.oldAttemptId);
	keepResult(node.take, _takesPlayer, node.attemptId);
	for (const ExerciseList::Node::Ptr& pChild : node.children)
	{
		keepResults(*pChild);
	}
}

void Exercises::keepResult(const ExerciseTake& take, qint64 player, qint64 attemptId)
{
	if (!take.isEmpty())
	{
		_oldResults.push_back(OldResult{player, take, attemptId});
	}
	if (_oldResults.size()>MAX_OLD_RESULTS)
	{
		_oldResults.erase(_oldResults.begin(), _oldResults.end()-MAX_OLD_RESULTS);
	}
}

QString Exercises::select(int id, const Callback& callback)
{
	ExerciseList::Node* pNode = findNode(id);
	if (!pNode || pNode->bFolder)
	{
		return tr("This exercise does not exist.");
	}
	if (_player.isPlaying())
	{
		return tr("Another exercise is being played.");
	}
	const QString& error = pNode->load();
	if (!error.isEmpty())
	{
		return error;
	}
	if (_drawnId==id) // It goes on
	{
		finishSelection(tr("This exercise was selected again."));
		_selectionCallback = callback;
		emit signalShown();
		return QString();
	}
	cancelSelection(tr("Another exercise was selected."), true);

	stopLadder();
	_bReportClosed = false;
	_bReady = false;
	setDrumCommands(false);
	_current = id;
	if (_pTemporary && _pTemporary->id!=id)
	{
		keepResults(*_pTemporary);
		_pTemporary.reset();
	}
	_pView->setAddVisible(isTemporary() && _rehearsal.songId.isEmpty());
	_pWidget->setCurrentExercise(id);
	_pWidget->setRepeatCount(pNode->repeatCount);
	updateNeighbors();
	removeHiHatProposal();
	display(*pNode);
	_pWidget->showSourceChanged(pNode->isSourceChanged() ? QFileInfo(pNode->path).fileName() : QString());
	_selectionCallback = callback;
	emit signalShown();
	if (_player.getScore().isEmpty())
	{
		drawCurrent();
	}
	else
	{
		finishSelection(QString());
	}
	return QString();
}

/// Its score, with its last result
void Exercises::display(const ExerciseList::Node& node)
{
	closePlayerChoice();
	_recordedId = node.take.isEmpty() ? 0 : node.attemptId;
	if (node.take.isEmpty())
	{
		_player.setScore(node.score);
		return;
	}
	const Slot::Ptr pSlot = _environment.getSlot();
	_player.setTake(node.take, pSlot ? node.take.play(_environment.getKit(), *pSlot, _environment.getBuffer()) : std::vector<ScoreMatcher::Hit>());
	if (node.score.source!=node.take.score.source && Score::Song::remove(node.score.source)==Score::Song::remove(node.take.score.source))
	{
		_player.setSource(node.score.source); // The song was found after this result, see addWritten()
	}
}

/// The score is still displayed, until the user chooses another one
void Exercises::removeCurrent(const QString& reason)
{
	_current = ExerciseList::ROOT;
	_pView->setAddVisible(false);
	_pWidget->showSourceChanged(QString());
	cancelSelection(reason);
	updateStatistics();
}

/// In the place of the score
void Exercises::setMessage(const QString& text, const QString& button, const std::function<void()>& action, const QString& otherButton, const std::function<void()>& otherAction)
{
	_message = text;
	_messageAction = action;
	_otherAction = otherAction;
	_pView->showProgress(QString());
	_pView->setMessage(text, button, otherButton);
}

void Exercises::showProgress(const QString& name)
{
	setMessage(tr("Drawing \"%1\"...").arg(name));
	_pView->showProgress(_message);
}

/// @param error Empty if the score is shown
void Exercises::finishSelection(const QString& error)
{
	if (error.isEmpty())
	{
		setMessage(QString());
		showLadderTempo();
	}
	updateStatistics();
	Callback callback;
	callback.swap(_selectionCallback);
	if (callback)
	{
		callback(error);
	}
}

/// @param bContinue The user looks at something else: the score of a file is still drawn, but the ones of the pack can wait
void Exercises::cancelSelection(const QString& reason, bool bContinue)
{
	if (_drawnId!=ExerciseList::ROOT)
	{
		const ExerciseList::Node* pNode = findNode(_drawnId);
		_drawnId = ExerciseList::ROOT;
		_lilypond.cancel();
		if (bContinue && pNode && !pNode->path.isEmpty())
		{
			drawLater(*pNode);
		}
		updateDrawn();
	}
	setMessage(QString());
	Callback callback;
	callback.swap(_selectionCallback);
	if (callback)
	{
		callback(reason);
	}
}

bool Exercises::isTrusted(const ExerciseList::Node& node) const
{
	return !node.provided.isEmpty() || _trustedIds.count(node.id)>0 || _environment.pSettings->value(KEY_TRUST, false).toBool();
}

/**
 * The exercises only contain the text of the score: LilyPond draws it the first time. Nothing is asked in a dialog, the user can look
 * at several exercises one after the other.
 */
void Exercises::drawCurrent()
{
	const ExerciseList::Node* pNode = getNode();
	if (!pNode || !pNode->take.isEmpty() || !pNode->score.isEmpty() || _drawnId!=ExerciseList::ROOT)
	{
		return;
	}
	if (isDrawing())
	{
		setMessage(tr("LilyPond draws another score...")); // See draw()
		return;
	}
	const Score texts = pNode->score;
	const QString& program = isTrusted(*pNode) ? QString() : Score::findProgram(texts.source);
	if (!program.isEmpty())
	{
		setMessage(tr("The score of \"%1\" contains a program, or reads another file:\n\n%2\n\nIt is usual in a LilyPond score, but this program can do anything on your computer. "
				"Only draw the scores that you have written or that come from someone you trust.").arg(pNode->name, program), tr("Draw This Score"), [this]()
		{
			_trustedIds.insert(_current);
			drawCurrent();
		});
		finishSelection(_message);
		return;
	}
	if (_lilypond.getProgram().isEmpty())
	{
		setMessage(tr("LilyPond draws the scores of the exercises. It is a free program, which is not on this computer yet."), tr("Install LilyPond..."), [this]()
		{
			if (findLilypond())
			{
				drawCurrent();
			}
		});
		finishSelection(_message);
		return;
	}

	const int id = _current;
	showProgress(pNode->name);
	if (isDrawnInBackground(id))
	{
		return; // See drawNext()
	}
	_drawnId = id;
	updateDrawn();
	_lilypond.draw(texts.source, texts.title, texts.instructions, getIncludeDir(*pNode), [this, id](const Score& score, const QString& error)
	{
		if (_drawnId!=id)
		{
			return; // Cancelled
		}
		_drawnId = ExerciseList::ROOT;
		if (error.isEmpty())
		{
			ScoreCache::write(score);
		}
		onDrawn(score, error);
		updateDrawn();
	});
}

/// The score of the current exercise
void Exercises::onDrawn(const Score& score, const QString& error)
{
	if (!error.isEmpty())
	{
		const auto tryAgain = [this]()
		{
			if (isSourceChanged()) // The user has corrected the file
			{
				showError(tr("Exercises"), drawAgain(_current));
			}
			else
			{
				drawCurrent();
			}
		};
		const QString& program = _lilypond.getProgram();
		const bool bOld = !program.isEmpty() && LilypondDlg::isOld(program);
		const QString name = "LilyPond "+(bOld ? Lilypond::getVersion(program) : QString());
		setMessage(tr("%1 can't draw this score:\n\n%2").arg(name.trimmed(), error), tr("Try Again"), tryAgain, bOld ? tr("Use Another LilyPond...") : QString(), [this, tryAgain]()
		{
			if (changeLilypond())
			{
				tryAgain();
			}
		});
		finishSelection(_message);
		return;
	}
	getNode()->score = score;
	_player.setScore(score);
	finishSelection(QString());
}

bool Exercises::isDrawnInBackground(int id) const
{
	const ExerciseList::Node* pNode = findNode(id);
	return pNode && _folderLilypond.isRunning() && !_bSkipped && _drawingIndex<_drawings.size() && _drawings[_drawingIndex].id==id && _drawings[_drawingIndex].pdfPath.isEmpty()
			&& _drawings[_drawingIndex].texts.source==pNode->getTexts().source; // The score can have been written again since
}

bool Exercises::isCurrentDrawn() const
{
	const ExerciseList::Node* pNode = getNode();
	return pNode && pNode->take.isEmpty() && pNode->score.isEmpty() && (_drawnId==_current || isDrawnInBackground(_current));
}

/// Button Cancel in the place of the score
void Exercises::cancelScore()
{
	if (!isCurrentDrawn())
	{
		_lilypond.cancel(); // See draw()
		return;
	}
	if (_drawnId!=ExerciseList::ROOT)
	{
		_drawnId = ExerciseList::ROOT;
		_lilypond.cancel();
	}
	else
	{
		_bSkipped = true;
		_folderLilypond.cancel();
	}
	setMessage(tr("This score is not drawn."), tr("Draw This Score"), [this]() {drawCurrent();});
	finishSelection(tr("The user has cancelled the drawing."));
	updateDrawn();
}

/// In the background, after the other ones
void Exercises::drawLater(const ExerciseList::Node& node)
{
	if (_drawings.empty())
	{
		_drawingIndex = 0;
		_notDrawn.clear();
	}
	_drawings.push_back(Drawing{node.name, node.getTexts(), getIncludeDir(node), isTrusted(node), node.id, true});
	updateDrawn();
	QMetaObject::invokeMethod(this, &Exercises::drawNext, Qt::QueuedConnection);
}

/// Icons of the list
void Exercises::updateDrawn()
{
	std::set<int> ids;
	if (_drawnId!=ExerciseList::ROOT)
	{
		ids.insert(_drawnId);
	}
	for (size_t i=_drawingIndex; i<_drawings.size(); ++i)
	{
		if (_drawings[i].bOpened)
		{
			ids.insert(_drawings[i].id);
		}
	}
	_pWidget->setDrawnExercises(ids);
}

bool Exercises::isSourceChanged() const
{
	const ExerciseList::Node* pNode = getNode();
	return pNode && pNode->isSourceChanged();
}

QString Exercises::add(ExerciseList::Node::Ptr pNode, int folder, int position)
{
	const int id = pNode->id;
	const QString text = tr("Add \"%1\"").arg(pNode->name);
	const ListState before = getListState();
	int target = folder==ASSISTANT_FOLDER ? getAssistantFolder() : folder==DROPPED ? getFolder(tr("Dropped scores"), ExerciseList::SCORES) : folder;
	if (folder==SONG_BARS)
	{
		target = ExerciseList::SCORES;
		for (const QString& name : _temporaryFolders)
		{
			target = getFolder(name, target);
			_list.find(target)->bExpanded = true; // The user must see it
		}
	}
	if (!isFolder(target))
	{
		target = ExerciseList::SCORES; // Removed while LilyPond was drawing: the pack does not receive it
		position = ExerciseList::END;
	}
	const QString& error = _list.add(std::move(pNode), target, position);
	if (!error.isEmpty())
	{
		return error;
	}
	push(text, before);
	updateList();
	return select(id);
}

QString Exercises::addTemporary()
{
	if (!isTemporary() || _player.isPlaying())
	{
		return _player.isPlaying() ? tr("Another exercise is being played.") : tr("This exercise is already in your scores.");
	}
	ExerciseList::Node::Ptr pNode = std::move(_pTemporary);
	_current = ExerciseList::ROOT;
	const int id = pNode->id;
	const QString& error = add(std::move(pNode), _temporaryFolders.isEmpty() ? ASSISTANT_FOLDER : SONG_BARS, ExerciseList::END);
	const ExerciseList::Node* pAdded = _list.find(id);
	if (error.isEmpty() && pAdded && !pAdded->take.isEmpty() && _player.getState()==ExercisePlayer::FINISHED)
	{
		const ExerciseReport report = getReport();
		if (report.bHits && report.played.count>0)
		{
			recordAttempt(report, 0); // It was not recorded until now
			updateReport();
		}
	}
	return error;
}

QString Exercises::addFolder(const QString& name, int folder, int position, int* pId)
{
	ExerciseList::Node::Ptr pNode(new ExerciseList::Node);
	pNode->bFolder = true;
	pNode->name = name;
	const int id = pNode->id;
	const ListState before = getListState();
	const QString& error = _list.add(std::move(pNode), folder, position);
	if (error.isEmpty())
	{
		for (ExerciseList::Node* pParent=_list.find(id)->pParent; pParent; pParent=pParent->pParent)
		{
			pParent->bExpanded = true; // The user must see it
		}
		if (pId)
		{
			*pId = id;
		}
		push(tr("New Folder"), before);
		updateList();
	}
	return error;
}

/// They are not mixed with the exercises of the user
int Exercises::getAssistantFolder() {return getFolder(tr(ASSISTANT_NAME), ExerciseList::SCORES);}

/// Without an undo: there is only one with the exercise
int Exercises::getFolder(const QString& name, int parent)
{
	ExerciseList::Node::Ptr pFolder(new ExerciseList::Node);
	pFolder->bFolder = true;
	pFolder->name = name;
	const int newId = pFolder->id;
	const ExerciseList::Node* pParent = _list.find(parent);
	for (const ExerciseList::Node::Ptr& pNode : pParent->children)
	{
		if (pNode->bFolder && pNode->name==ExerciseList::toName(name))
		{
			return pNode->id;
		}
	}
	return _list.add(std::move(pFolder), parent).isEmpty() ? newId : parent;
}

QString Exercises::addSong(const QString& song, const QString& bars, const std::vector<SongPassage::Exercise>& exercises, const Callback& callback, std::vector<int>* pIds)
{
	return addWritten(bars.isEmpty() ? QStringList({tr(SONG_FOLDER), song}) : QStringList({tr(SONG_FOLDER), song, bars}), exercises, callback, pIds);
}

QString Exercises::showSong(const QString& song, const QString& bars, const SongPassage::Exercise& exercise, const Callback& callback)
{
	return showWritten({tr(SONG_FOLDER), song, bars}, exercise, callback);
}

QString Exercises::showPattern(const QString& name, const SongPassage::Exercise& exercise, const Callback& callback)
{
	return showWritten({tr(PATTERN_FOLDER), name}, exercise, callback);
}

ExerciseList::Node::Ptr Exercises::createNode(const SongPassage::Exercise& exercise)
{
	ExerciseList::Node::Ptr pNode(new ExerciseList::Node);
	pNode->name = exercise.name;
	pNode->repeatCount = exercise.repeatCount;
	pNode->score.source = exercise.text;
	pNode->score.readTexts();
	return pNode;
}

bool Exercises::isDone(const SongPassage::Exercise& exercise) const {return getProgress(*createNode(exercise)).grade==ExerciseReport::DONE;}

/// @param folders Where the exercise goes if the user adds it
QString Exercises::showWritten(const QStringList& folders, const SongPassage::Exercise& exercise, const Callback& callback)
{
	if (_player.isPlaying())
	{
		return tr("Another exercise is being played.");
	}
	ExerciseList::Node::Ptr pNode = createNode(exercise);
	const QString key = pNode->getKey();
	if (_pTemporary && _pTemporary->getKey()==key)
	{
		return select(_pTemporary->id, callback);
	}
	const QString music = getMusic(exercise.text);
	for (const ExerciseList::Node* pKnown : _list.getExercises())
	{
		if (pKnown->getKey()==key && (!pKnown->provided.isEmpty() || getMusic(pKnown->score.source)==music)) // Not an old score without its last rests
		{
			return select(pKnown->id, callback);
		}
	}
	if (_pTemporary)
	{
		keepResults(*_pTemporary);
	}
	_pTemporary = std::move(pNode);
	_temporaryFolders = folders;
	return select(_pTemporary->id, callback);
}

QString Exercises::addPattern(const QString& name, const std::vector<SongPassage::Exercise>& exercises, const Callback& callback, std::vector<int>* pIds, bool bSelect)
{
	return addWritten({tr(PATTERN_FOLDER), name}, exercises, callback, pIds, bSelect);
}

const ExerciseList::Node* Exercises::find(const QString& key) const
{
	const std::vector<ExerciseList::Node*>& nodes = _list.getExercises();
	const auto it = std::find_if(nodes.begin(), nodes.end(), [&key](const ExerciseList::Node* pNode) {return pNode->getKey()==key;});
	return it!=nodes.end() ? *it : nullptr;
}

QString Exercises::findKey(const QString& name) const
{
	std::set<QString> keys; // Once: a key is computed from the whole text of the score
	for (const ExerciseList::Node* pNode : _list.getExercises())
	{
		keys.insert(pNode->getKey());
	}
	const auto itPlayed = _playedKeys.find(name);
	if (itPlayed!=_playedKeys.end() && keys.count(itPlayed->second)>0)
	{
		return itPlayed->second;
	}
	const std::vector<Statistics::Attempt>& attempts = _statistics.getAttempts();
	for (auto it=attempts.rbegin(); it!=attempts.rend(); ++it)
	{
		if (it->name==name && keys.count(it->exercise)>0)
		{
			return it->exercise;
		}
	}
	const ExerciseList::Node* pCurrent = getCurrentNode(); // It is not always in the list
	if (pCurrent && (pCurrent->name==name || pCurrent->score.title==name))
	{
		return pCurrent->getKey();
	}
	for (const ExerciseList::Node* pNode : _list.getExercises())
	{
		if (pNode->name==name || pNode->score.title==name)
		{
			return pNode->getKey();
		}
	}
	return QString();
}

int Exercises::findNext(const QStringList& keys) const
{
	std::map<QString, const ExerciseList::Node*> nodes; // The keys and the attempts are only read once: there can be hundreds of exercises
	if (const ExerciseList::Node* pCurrent = getCurrentNode())
	{
		nodes.insert({pCurrent->getKey(), pCurrent});
	}
	for (const ExerciseList::Node* pNode : _list.getExercises())
	{
		nodes.insert({pNode->getKey(), pNode});
	}
	const Attempts attempts = getAttempts();
	int first = ExerciseList::ROOT;
	int firstPlayable = ExerciseList::ROOT;
	for (const QString& key : keys)
	{
		const auto it = nodes.find(key);
		if (it==nodes.end())
		{
			continue;
		}
		const ExerciseList::Node& node = *it->second;
		first = first==ExerciseList::ROOT ? node.id : first;
		if (!isOutOfReach(node))
		{
			if (getProgress(node, attempts).grade!=ExerciseReport::DONE)
			{
				return node.id;
			}
			firstPlayable = firstPlayable==ExerciseList::ROOT ? node.id : firstPlayable;
		}
	}
	return firstPlayable!=ExerciseList::ROOT ? firstPlayable : first;
}

QString Exercises::addWritten(const QStringList& folders, const std::vector<SongPassage::Exercise>& exercises, const Callback& callback, std::vector<int>* pIds, bool bSelect)
{
	if (_player.isPlaying())
	{
		return tr("Another exercise is being played.");
	}
	const ListState before = getListState();
	std::vector<int> ids;
	bool bAdded = false;
	QString error;
	for (const SongPassage::Exercise& exercise : exercises)
	{
		ExerciseList::Node::Ptr pNode = createNode(exercise);
		const QString key = pNode->getKey();
		const std::vector<ExerciseList::Node*>& nodes = _list.getExercises();
		const QString name = ExerciseList::toName(exercise.name);
		const QString music = getMusic(exercise.text);
		const auto isKnown = [&](const ExerciseList::Node& node) {return node.getKey()==key;};
		const auto isSamePlace = [&](const ExerciseList::Node& node) {return node.name==name && isIn(node, folders);}; // With other words under the title: it is not added twice
		const auto isSame = [&](const ExerciseList::Node& node) {return !node.provided.isEmpty() || getMusic(node.score.source)==music;};
		const auto isShorter = [&](const ExerciseList::Node& node) {return node.take.isEmpty() && hasSameNotes(node.score.source, exercise.text);}; // Without the last rests: they are added to it
		const auto find = [&](const auto& isPlace, const auto& isMusic) {return std::find_if(nodes.begin(), nodes.end(), [&](const ExerciseList::Node* pOther) {return isPlace(*pOther) && isMusic(*pOther);});};
		auto it = find(isKnown, isSame);
		it = it!=nodes.end() ? it : find(isSamePlace, isSame);
		it = it!=nodes.end() ? it : find(isKnown, isShorter);
		it = it!=nodes.end() ? it : find(isSamePlace, isShorter);
		if (it!=nodes.end())
		{
			ids.push_back((*it)->id);
			if ((*it)->take.isEmpty() && (*it)->score.source!=exercise.text)
			{
				(*it)->score = pNode->score; // Not the same missed notes as the last time
				setModified(**it);
			}
			else if (!(*it)->take.isEmpty())
			{
				// Already played: its notes and its result stay. It only learns where its bars are in the song, for the music
				const QString source = Score::Song::copy(exercise.text, (*it)->score.source);
				if (source!=(*it)->score.source)
				{
					(*it)->score.source = source;
					setModified(**it);
					if ((*it)->id==_current)
					{
						_player.setSource(source);
					}
				}
			}
			continue;
		}
		ids.push_back(pNode->id);
		int folder = ExerciseList::SCORES;
		for (const QString& name : folders)
		{
			folder = getFolder(name, folder);
		}
		error = _list.add(std::move(pNode), folder);
		if (!error.isEmpty())
		{
			break;
		}
		bAdded = true;
	}
	const ExerciseList::Node* pFirst = ids.empty() ? nullptr : _list.find(ids[0]);
	for (ExerciseList::Node* pParent=pFirst ? pFirst->pParent : nullptr; pParent; pParent=pParent->pParent)
	{
		pParent->bExpanded = true; // The user must see them
	}
	if (bAdded)
	{
		push(tr("Practice \"%1\"").arg(folders.value(1)), before);
	}
	updateList();
	if (pIds)
	{
		*pIds = ids;
	}
	return !error.isEmpty() ? error : !pFirst ? tr("There is no exercise.") : bSelect ? select(ids[0], callback) : QString();
}

/// The exercises of the songs have the same names
QString Exercises::getStatisticsName(const ExerciseList::Node& node) const
{
	QStringList names(node.name);
	const ExerciseList::Node* pTop = &node;
	while (pTop->pParent && pTop->pParent->pParent) // Until the first level
	{
		pTop = pTop->pParent;
		names.prepend(pTop->name);
	}
	return pTop!=&node && (pTop->name==tr(SONG_FOLDER) || pTop->name==tr(PATTERN_FOLDER)) ? names.mid(1).join(", ") : node.name;
}

QString Exercises::rename(int id, const QString& name)
{
	ExerciseList::Node* pNode = _list.find(id);
	if (!pNode || !pNode->pParent)
	{
		return tr("This exercise or folder does not exist.");
	}
	const QString newName = name.simplified().left(200);
	if (!newName.isEmpty() && newName!=pNode->name)
	{
		const ListState before = getListState();
		pNode->name = newName;
		push(tr("Rename"), before);
	}
	updateList();
	return QString();
}

bool Exercises::isFolder(int id) const
{
	const ExerciseList::Node* pNode = _list.find(id);
	return pNode && pNode->bFolder;
}

QString Exercises::move(const std::vector<int>& ids, int folder, int position)
{
	const ListState before = getListState();
	const QString& error = _list.move(ids, folder, position);
	if (error.isEmpty())
	{
		_list.find(folder)->bExpanded = true;
		push(tr("Move"), before);
		updateList();
	}
	return error;
}

QString Exercises::remove(const std::vector<int>& ids)
{
	if (_player.isPlaying())
	{
		return tr("Another exercise is being played.");
	}
	for (int id : ids)
	{
		const ExerciseList::Node* pNode = _list.find(id);
		if (!pNode || !pNode->pParent)
		{
			return tr("This exercise or folder does not exist.");
		}
	}
	const ListState before = getListState();
	const QString text = ids.size()==1 ? tr("Remove \"%1\"").arg(_list.find(ids.front())->name) : tr("Remove %1 Items").arg(ids.size());
	for (int id : ids) {_list.remove(id, _removed);}
	if (!getNode())
	{
		removeCurrent(tr("This exercise was removed."));
	}
	push(text, before);
	updateList();
	return QString();
}

/**
 * Nothing is lost: Undo restores everything until another list is open.
 */
void Exercises::removeDialog(const std::vector<int>& ids)
{
	const std::vector<ExerciseList::Node*> nodes = getExercises(ids);
	const bool bScores = !nodes.empty() && ExerciseList::isScore(*nodes.front());
	const QString TITLE = bScores ? tr("Remove from My Scores") : tr("Remove from the Pack");
	if (nodes.size()>1)
	{
		QMessageBox box(QMessageBox::Question, TITLE, (bScores ? tr("Remove %1 scores from My Scores?") : tr("Remove %1 exercises from the pack?")).arg(nodes.size())+"\n\n"+tr("Ctrl+Z restores them. The files of the scores are not deleted."),
				QMessageBox::Cancel, _pParent);
		box.setTextFormat(Qt::PlainText);
		QPushButton* pButtonRemove = box.addButton(tr("Remove"), QMessageBox::AcceptRole);
		box.setDefaultButton(QMessageBox::Cancel);
		box.exec();
		if (box.clickedButton()!=pButtonRemove)
		{
			return;
		}
	}
	showError(TITLE, remove(ids));
}

/// @param ids Exercises, and folders with everything in them
std::vector<ExerciseList::Node*> Exercises::getExercises(const std::vector<int>& ids) const
{
	std::vector<const ExerciseList::Node*> chosen;
	for (int id : ids)
	{
		if (const ExerciseList::Node* pNode = _list.find(id))
		{
			chosen.push_back(pNode);
		}
	}
	std::vector<ExerciseList::Node*> nodes;
	for (ExerciseList::Node* pNode : _list.getExercises())
	{
		if (std::any_of(chosen.begin(), chosen.end(), [pNode](const ExerciseList::Node* pChosen) {return pChosen->contains(pNode);}))
		{
			nodes.push_back(pNode);
		}
	}
	return nodes;
}

/**
 * @param resetIds Exercises which lose their last result, or have it again
 */
QString Exercises::applyMarks(const Statistics::Marks& marks, const std::vector<int>& resetIds, bool bReset)
{
	const QString& error = _statistics.setMarks(marks);
	if (!error.isEmpty())
	{
		return tr("The statistics can't be written: %1").arg(error);
	}
	bool bCurrent = false;
	for (int id : resetIds)
	{
		const auto it = _removed.find(id);
		ExerciseList::Node* pNode = it==_removed.end() ? _list.find(id) : it->second.get();
		if (!pNode)
		{
			continue;
		}
		if (bReset)
		{
			keepResult(pNode->oldTake, _takesPlayer, pNode->oldAttemptId);
			pNode->oldTake = pNode->take;
			pNode->oldAttemptId = pNode->attemptId;
			pNode->take = ExerciseTake();
			pNode->attemptId = 0;
		}
		else if (pNode->take.isEmpty()) // Otherwise it was played again meanwhile
		{
			pNode->take = pNode->oldTake;
			pNode->attemptId = pNode->oldAttemptId;
			pNode->oldTake = ExerciseTake();
		}
		bCurrent = bCurrent || id==_current;
	}
	updateResults();
	if (bCurrent)
	{
		const int tempo = _pWidget->getTempo();
		display(*getNode());
		_pWidget->setTempo(tempo);
	}
	updateReport();
	return QString();
}

QString Exercises::pushMarks(const QString& text, const Statistics::Marks& marks, const std::vector<int>& resetIds)
{
	if (_player.isPlaying())
	{
		return tr("Another exercise is being played.");
	}
	Statistics::Marks before;
	for (const auto& mark : marks) {before[mark.first] = _statistics.getMark(mark.first);}
	const QString& error = applyMarks(marks, resetIds, true);
	if (error.isEmpty() && !marks.empty())
	{
		_undoStack.push(new MarkCommand(this, text, before, marks, resetIds)); // The list is not modified: the results are not in the file
	}
	return error;
}

QString Exercises::setDone(const std::vector<int>& ids, bool bDone)
{
	Statistics::Marks marks;
	for (const ExerciseList::Node* pNode : getExercises(ids))
	{
		Statistics::Mark mark = _statistics.getMark(pNode->getKey());
		if (mark.bDone!=bDone)
		{
			mark.bDone = bDone;
			marks[pNode->getKey()] = mark;
		}
	}
	return pushMarks(bDone ? tr("Mark as Done") : tr("Remove the Mark"), marks, std::vector<int>());
}

QString Exercises::resetResults(const std::vector<int>& ids)
{
	const Attempts attempts = getRecordedAttempts(); // Also the bars played alone: the statistics begin again
	Statistics::Marks marks;
	for (const ExerciseList::Node* pNode : getExercises(ids))
	{
		const QString& key = pNode->getKey();
		if (_statistics.getMark(key).bDone || attempts.count(key)>0 || !pNode->take.isEmpty())
		{
			marks[key].lastIgnored = _statistics.getLastId();
		}
	}
	std::vector<int> resetIds; // The same score can be several times in the list
	for (const ExerciseList::Node* pNode : _list.getExercises())
	{
		if (marks.count(pNode->getKey())>0)
		{
			resetIds.push_back(pNode->id);
		}
	}
	return pushMarks(tr("Reset the Result"), marks, resetIds);
}

void Exercises::resetDialog(const std::vector<int>& ids)
{
	const Attempts attempts = getAttempts();
	const std::vector<ExerciseList::Node*> nodes = getExercises(ids);
	const auto count = std::count_if(nodes.begin(), nodes.end(), [&](const ExerciseList::Node* pNode) {return getProgress(*pNode, attempts).grade!=ExerciseReport::NOT_PLAYED;});
	if (count>1 && QMessageBox::question(_pParent, tr("Reset the Results"), tr("Reset the results of %1 exercises? They will be shown as not played.").arg(count)+"\n\n"+tr("Ctrl+Z restores them."),
			QMessageBox::Reset | QMessageBox::Cancel, QMessageBox::Cancel)!=QMessageBox::Reset)
	{
		return;
	}
	showError(tr("Reset the Results"), resetResults(ids));
}

QString Exercises::addProvided(const QString& title)
{
	const ListState before = getListState();
	if (_list.addProvided(title))
	{
		push(tr("Add \"%1\"").arg(title), before);
		updateList();
	}
	return QString();
}

void Exercises::setDescription(const QString& text, bool bTyping)
{
	if (text!=_list.description)
	{
		const ListState before = getListState();
		_list.description = text;
		_pWidget->setDescription(text);
		_descriptionSession += bTyping ? 0 : 1;
		push(tr("Edit the Description"), before, _descriptionSession);
	}
}

QString Exercises::newList()
{
	if (_player.isPlaying())
	{
		return tr("Another exercise is being played."); // Its result would be lost
	}
	cancelDrawing();
	if (_pTemporary)
	{
		keepResults(*_pTemporary);
		_pTemporary.reset();
	}
	keepResults(_list.getRoot());
	ExerciseList empty;
	_list.takePack(empty);
	_listPath.clear();
	const ExerciseList::Node* pCurrent = _list.find(_current);
	if (!pCurrent || pCurrent->bFolder) // An exercise of "My Scores" stays
	{
		removeCurrent(tr("Another exercise pack is open."));
	}
	clearUndo();
	_pWidget->clearFilter();
	setListModified(false);
	updateList();
	return QString();
}

QString Exercises::openProvidedList(const QString& title)
{
	ExerciseList list;
	QString error = list.readProvidedList(title);
	error = error.isEmpty() ? newList() : error;
	if (error.isEmpty())
	{
		_list.takePack(list);
		setListModified(false);
		updateList();
	}
	return error;
}

QString Exercises::openList(const QString& path)
{
	if (_player.isPlaying())
	{
		return tr("Another exercise is being played.");
	}
	ExerciseList list;
	const QString& error = list.read(path);
	if (error.isEmpty())
	{
		newList();
		_list.takePack(list);
		_listPath = QFileInfo(path).absoluteFilePath();
		addRecentList(_listPath);
		setListModified(false);
		updateList();
	}
	return error;
}

QString Exercises::saveList(const QString& path)
{
	const QString& error = _list.write(path);
	if (error.isEmpty())
	{
		_listPath = QFileInfo(path).absoluteFilePath();
		addRecentList(_listPath);
		setListModified(false);
		updateList();
	}
	return error;
}

bool Exercises::saveListDialog(bool bNewFile)
{
	const QString TITLE = tr("Save the exercise pack");
	QString path = _listPath;
	if (bNewFile || path.isEmpty())
	{
		const QDir dir(_environment.pSettings->value(KEY_LIST_DIR, QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation)).toString());
		path = QFileDialog::getSaveFileName(_pParent, TITLE, path.isEmpty() ? dir.filePath((_list.title.isEmpty() ? tr("My exercises") : _list.title)+"."+ExerciseList::SUFFIX) : path, tr("Exercise packs (*.%1)").arg(ExerciseList::SUFFIX));
		if (path.isEmpty())
		{
			return false;
		}
	}
	const QString& error = saveList(path);
	showError(TITLE, error);
	return error.isEmpty();
}

/// @return false if the user wants to keep the current list
bool Exercises::isReplacementAccepted()
{
	if (!_bListModified)
	{
		return true;
	}
	const QMessageBox::StandardButton answer = QMessageBox::question(_pParent, tr("Exercises"), tr("The current exercise pack has changes which are not in its file. Save them?"),
			QMessageBox::Save | QMessageBox::Discard | QMessageBox::Cancel, QMessageBox::Save);
	return answer==QMessageBox::Discard || (answer==QMessageBox::Save && saveListDialog(false));
}

void Exercises::openListDialog()
{
	const QString directory = _environment.pSettings->value(KEY_LIST_DIR, QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation)).toString();
	const QString& path = QFileDialog::getOpenFileName(_pParent, tr("Open an exercise pack"), directory, tr("Exercise packs (*.%1 *.%2)").arg(ExerciseList::SUFFIX, ExerciseList::OLD_SUFFIX));
	if (!path.isEmpty())
	{
		open({path});
	}
}

void Exercises::refresh(bool bRecordBetter)
{
	const QScopedValueRollback<bool> record(_bRecordBetter, _bRecordBetter && bRecordBetter);
	const Slot::Ptr pSlot = _environment.getSlot();
	if (_player.getState()==ExercisePlayer::FINISHED && pSlot)
	{
		const ExerciseTake take = _player.getTake();
		_player.setTake(take, take.play(_environment.getKit(), *pSlot, _environment.getBuffer()));
	}
}

QString Exercises::getIncludeDir(const ExerciseList::Node& node)
{
	const QFileInfo info(node.path);
	return !node.path.isEmpty() && ExerciseList::isLocalPath(node.path) && info.dir().exists() ? info.absolutePath() : QString();
}

QString Exercises::drawFolder(int id)
{
	const ExerciseList::Node* pFolder = _list.find(id);
	if (!pFolder || !pFolder->bFolder)
	{
		return tr("This folder does not exist.");
	}
	if (!hasLilypond())
	{
		return tr("LilyPond is not on this computer.");
	}
	const size_t count = _drawings.size();
	for (const ExerciseList::Node* pNode : _list.getExercises())
	{
		if (pFolder->contains(pNode))
		{
			_drawings.push_back(Drawing{pNode->name, pNode->getTexts(), getIncludeDir(*pNode), isTrusted(*pNode), pNode->id, false});
		}
	}
	if (_drawings.size()==count)
	{
		return tr("There is no exercise in this folder.");
	}
	if (count==0)
	{
		_drawingIndex = 0;
		_notDrawn.clear();
	}
	drawCurrent(); // LilyPond can have been installed just before
	drawNext();
	return QString();
}

void Exercises::cancelDrawing()
{
	const bool bCurrent = _drawnId==ExerciseList::ROOT && isCurrentDrawn();
	const QString updateText = _bUpdateRight ? QString() : _updateText;
	const std::unique_ptr<Update> pUpdate = std::move(_pUpdate);
	_updateText.clear();
	_drawings.clear();
	_folderLilypond.cancel();
	if (updateText.isEmpty())
	{
		_pWidget->hideDrawing();
	}
	else
	{
		_pWidget->showDrawingResult(updateText, false); // The full scores which were not written again
	}
	if (pUpdate && !pUpdate->changed.empty())
	{
		updateList();
	}
	updateDrawn();
	if (_pExport)
	{
		finishExport(true);
	}
	if (bCurrent) // The user looks at this one
	{
		drawCurrent();
	}
}

/**
 * One score after the other, to keep the computer available. Nothing starts while the user plays.
 */
void Exercises::drawNext()
{
	if (_drawings.empty() || _folderLilypond.isRunning() || _pUpdate)
	{
		return;
	}
	const QString done = _updateText.isEmpty() ? QString() : _updateText+" ";
	for (; _drawingIndex<_drawings.size(); ++_drawingIndex)
	{
		const Drawing drawing = _drawings[_drawingIndex];
		const bool bDocument = !drawing.pdfPath.isEmpty();
		if (!bDocument && (ScoreCache::contains(drawing.texts) || (drawing.bOpened && (drawing.id==_drawnId || !findNode(drawing.id)))))
		{
			continue;
		}
		if (drawing.texts.source.isEmpty() || (!drawing.bTrusted && !Score::findProgram(drawing.texts.source).isEmpty()))
		{
			_notDrawn << drawing.name; // The question is asked when it is opened
			continue;
		}
		const int count = int(_drawings.size());
		if (_player.isPlaying())
		{
			_pWidget->showDrawing(done+tr("The other scores are drawn when you have finished to play."), int(_drawingIndex), count); // See onStateChanged()
			return;
		}
		if (bDocument)
		{
			_pWidget->showDrawing(tr("LilyPond writes the PDF documents..."), int(_drawingIndex), count);
			_folderLilypond.writePdf(drawing.texts.source, drawing.texts.title, drawing.texts.instructions, drawing.includeDir, drawing.pdfPath, [this, name=drawing.name](const QString& error)
			{
				if (_drawings.empty() || !_pExport)
				{
					return; // Cancelled
				}
				++_drawingIndex;
				_pExport->written += error.isEmpty() ? 1 : 0;
				if (!error.isEmpty())
				{
					_pExport->errors << QString("%1: %2").arg(name, error.section('\n', 0, 0));
				}
				QMetaObject::invokeMethod(this, &Exercises::drawNext, Qt::QueuedConnection);
			});
			return;
		}
		_pWidget->showDrawing(done+tr("LilyPond draws the scores..."), int(_drawingIndex), count);
		_folderLilypond.draw(drawing.texts.source, drawing.texts.title, drawing.texts.instructions, drawing.includeDir, [this, name=drawing.name](const Score& score, const QString& error)
		{
			const bool bSkipped = _bSkipped;
			_bSkipped = false;
			if (_drawings.empty())
			{
				return; // Cancelled
			}
			const ExerciseList::Node* pNode = getNode();
			const Drawing& drawn = _drawings[_drawingIndex];
			const bool bCurrent = pNode && pNode->id==drawn.id && pNode->take.isEmpty() && pNode->score.isEmpty() && _drawnId==ExerciseList::ROOT && pNode->getTexts().source==drawn.texts.source;
			++_drawingIndex;
			if (error.isEmpty())
			{
				ScoreCache::write(score);
			}
			else if (!bSkipped && !bCurrent)
			{
				_notDrawn << name;
			}
			if (bCurrent && !bSkipped) // The user waits for this one
			{
				onDrawn(score, error);
			}
			updateDrawn();
			QMetaObject::invokeMethod(this, &Exercises::drawNext, Qt::QueuedConnection);
		});
		return;
	}

	const int right = int(std::count_if(_drawings.begin(), _drawings.end(), [](const Drawing& drawing) {return drawing.pdfPath.isEmpty() && ScoreCache::contains(drawing.texts);}));
	const bool bOnlyDocuments = std::all_of(_drawings.begin(), _drawings.end(), [](const Drawing& drawing) {return !drawing.pdfPath.isEmpty();});
	QStringList texts;
	if (!_updateText.isEmpty())
	{
		texts << _updateText;
	}
	if (!bOnlyDocuments)
	{
		texts << tr("Scores ready: %1.").arg(right);
	}
	if (_pExport)
	{
		texts << tr("PDF documents written: %1.").arg(_pExport->written);
	}
	if (!_notDrawn.isEmpty())
	{
		texts << tr("Not drawn, open them to see why: %1").arg(_notDrawn.mid(0, MAX_NAMES).join(", ")+(_notDrawn.size()>MAX_NAMES ? "..." : ""));
	}
	const bool bRight = _notDrawn.isEmpty() && (!_pExport || _pExport->errors.isEmpty()) && (_updateText.isEmpty() || _bUpdateRight);
	_updateText.clear();
	_drawings.clear();
	updateDrawn();
	_pWidget->showDrawingResult(texts.join(" "), bRight);
	if (_pExport)
	{
		for (const QString& name : _notDrawn)
		{
			_pExport->errors << tr("%1: LilyPond has not drawn it, open it to see why").arg(name);
		}
		finishExport(false);
	}
}

/// End of the PDF documents of exportScores()
void Exercises::finishExport(bool bCancelled)
{
	const std::unique_ptr<Export> pExport = std::move(_pExport);
	const QString& error = bCancelled ? Lilypond::getCancelText() : pExport->errors.join("\n");
	_lastExport = QJsonObject{{"written", pExport->written}};
	if (!error.isEmpty())
	{
		_lastExport["not_written"] = error;
	}
	pExport->callback(error, pExport->written);
}

bool Exercises::findLilypond()
{
	return !_lilypond.getProgram().isEmpty() || changeLilypond();
}

bool Exercises::changeLilypond()
{
	if (_bDialog)
	{
		return false;
	}
	_bDialog = true;
	LilypondDlg dialog(_pParent, _lilypond.getProgram());
	const bool bChanged = dialog.exec()==QDialog::Accepted;
	if (bChanged)
	{
		_environment.pSettings->setValue(KEY_PROGRAM, dialog.getProgram());
		_lilypond.setProgram(dialog.getProgram());
		_folderLilypond.setProgram(dialog.getProgram());
		_requestLilypond.setProgram(dialog.getProgram());
	}
	_bDialog = false;
	return bChanged && !_lilypond.getProgram().isEmpty();
}

void Exercises::draw(const QString& source, const QString& title, const QString& instructions, const QString& includeDir, int tempo, int repeatCount, const Target& target, const Callback& callback)
{
	Score texts;
	texts.source = source;
	texts.readTexts();
	if (!instructions.isEmpty())
	{
		texts.instructions = instructions;
	}
	if (texts.title.isEmpty() || !instructions.isEmpty())
	{
		texts.title = title;
	}
	cancelSelection(tr("Another score is opened."), true); // It is drawn after this one
	const QString progress = tr("Drawing \"%1\"...").arg(texts.title);
	_pWidget->setProgress(progress);
	_pView->showProgress(progress);
	_lilypond.draw(source, texts.title, texts.instructions, includeDir, [this, tempo, repeatCount, target, callback](const Score& score, const QString& error)
	{
		_pWidget->setProgress(QString());
		_pView->showProgress(QString());
		if (!error.isEmpty())
		{
			callback(error);
			drawCurrent();
			return;
		}
		const bool bReplaced = target.replacedId!=ExerciseList::ROOT;
		if (_player.isPlaying() && (!bReplaced || target.replacedId==_current))
		{
			callback(tr("Another exercise is being played."));
			return;
		}
		QString addError;
		if (bReplaced)
		{
			ExerciseList::Node* pReplaced = _list.find(target.replacedId);
			if (!pReplaced) // Removed by the user meanwhile
			{
				callback(QString());
				drawCurrent();
				return;
			}
			keepResults(*pReplaced);
			pReplaced->take = ExerciseTake();
			pReplaced->setScore(score);
			pReplaced->digest = target.digest;
			setModified(*pReplaced);
			if (target.replacedId!=_current) // The user has chosen another one meanwhile
			{
				updateResults();
				callback(QString());
				drawCurrent();
				return;
			}
			addError = select(target.replacedId);
		}
		else
		{
			ExerciseList::Node::Ptr pNode(new ExerciseList::Node);
			pNode->name = score.title;
			pNode->setScore(score);
			pNode->path = target.path;
			pNode->digest = target.digest;
			pNode->repeatCount = repeatCount;
			if (target.folder==NO_FOLDER)
			{
				if (_pTemporary)
				{
					keepResults(*_pTemporary);
				}
				_pTemporary = std::move(pNode);
				_temporaryFolders.clear();
				addError = select(_pTemporary->id);
			}
			else
			{
				addError = add(std::move(pNode), target.folder, target.position);
			}
		}
		if (!addError.isEmpty())
		{
			callback(addError);
			return;
		}
		if (tempo>0)
		{
			_pWidget->setTempo(tempo);
		}
		callback(QString());
	});
}

void Exercises::openDialog(int folder)
{
	const QStringList& paths = QFileDialog::getOpenFileNames(_pParent, tr("Add scores"), _environment.pSettings->value(KEY_DIR).toString(),
			tr("Exercises (*.ly *.%1);;LilyPond scores (*.ly);;Saved results (*.%1)").arg(EXTENSION));
	open(paths, folder);
}

void Exercises::open(const QStringList& paths, int folder, int position)
{
	if (paths.isEmpty())
	{
		return;
	}
	if (_player.isPlaying())
	{
		_player.stop();
	}
	for (const QString& path : paths)
	{
		if (ExerciseList::isListFile(path))
		{
			// Only one list, and not while a score is added to the current one
			if (isDrawing())
			{
				showError(tr("Open an exercise pack"), tr("LilyPond draws a score: try again in a few seconds."));
			}
			else if (isReplacementAccepted())
			{
				showError(tr("Open an exercise pack"), openList(path));
			}
			return;
		}
	}
	for (const QString& path : paths)
	{
		_files.push_back(File{path, Target{folder, position, ExerciseList::ROOT, QString(), QString()}});
		position += position<0 ? 0 : 1;
	}
	openNext();
}

/**
 * One file after the other: LilyPond needs some seconds for each score.
 */
void Exercises::openNext()
{
	if (_bOpening)
	{
		return;
	}
	if (_files.empty())
	{
		drawCurrent();
		drawNext();
		const QString errors = _fileErrors.join("\n\n");
		_fileErrors.clear();
		showError(tr("Add scores"), errors);
		return;
	}
	const File file = _files.front();
	_files.erase(_files.begin());
	_bOpening = true;
	openFile(file, [this, file](const QString& error)
	{
		if (!error.isEmpty())
		{
			_fileErrors << QFileInfo(file.path).fileName()+": "+error;
		}
		_bOpening = false;
		openNext();
	});
}

QString Exercises::updateScore(int id, const SongPassage::Exercise& exercise, const Callback& callback)
{
	if (!isFullScore(id))
	{
		return tr("This is not the full score of a song.");
	}
	if (_player.isPlaying() || isDrawing())
	{
		return tr("Another exercise is being played or drawn.");
	}
	const QString& error = rewriteScore(id, exercise);
	if (!error.isEmpty())
	{
		return error;
	}
	updateList();
	return select(id, callback);
}

QString Exercises::rewriteScore(int id, const SongPassage::Exercise& exercise, bool* pChanged)
{
	ExerciseList::Node* pNode = _list.find(id);
	const QString& error = pNode->load();
	if (!error.isEmpty())
	{
		return error;
	}
	Score score = createNode(exercise)->score;
	if (hasSameNotes(score.source, pNode->score.source))
	{
		// The statistics know a score by its text: the same notes keep the same title and the same instructions
		for (const char* pName : {"title", "instructions"})
		{
			const QRegularExpression line(QString("^%+\\s*%1:.*$").arg(pName), QRegularExpression::MultilineOption);
			const QRegularExpressionMatch oldLine = line.match(pNode->score.source);
			const QRegularExpressionMatch newLine = line.match(score.source);
			if (oldLine.hasMatch() && newLine.hasMatch())
			{
				score.source.replace(newLine.capturedStart(), newLine.capturedLength(), oldLine.captured());
			}
		}
		score.readTexts();
	}
	if (pChanged)
	{
		const Score& texts = pNode->getTexts();
		*pChanged = score.source!=texts.source || score.title!=texts.title || score.instructions!=texts.instructions;
		if (!*pChanged)
		{
			return QString();
		}
	}
	if (!pNode->take.isEmpty())
	{
		return tr("The last result of this score is shown on its notes: use \"Reset the Result\" before.");
	}
	if (_drawnId==id && score.source!=pNode->getTexts().source) // LilyPond draws the old one
	{
		_drawnId = ExerciseList::ROOT;
		_lilypond.cancel();
	}
	keepResult(pNode->oldTake, _takesPlayer, pNode->oldAttemptId); // Ctrl+Z would show it, on the old score
	pNode->oldTake = ExerciseTake();
	pNode->score = score;
	if (pNode->name.startsWith(SongScore::tr("Full score")+" (")) // The song can have a track for the Elite Drums now
	{
		pNode->name = ExerciseList::toName(exercise.name);
	}
	setModified(*pNode);
	return QString();
}

bool Exercises::hasFullScores(int folder) const
{
	const ExerciseList::Node* pFolder = _list.find(folder);
	const std::vector<ExerciseList::Node*>& nodes = _list.getExercises();
	return pFolder && pFolder->bFolder && std::any_of(nodes.begin(), nodes.end(), [&](const ExerciseList::Node* pNode) {return pFolder->contains(pNode) && isFullScore(pNode->id);});
}

QString Exercises::updateScores(int folder)
{
	if (!hasFullScores(folder))
	{
		return tr("There is no full score of a song in this folder.");
	}
	if (_pUpdate)
	{
		return tr("The full scores are already being written again.");
	}
	_pUpdate = std::make_unique<Update>();
	_pUpdate->index = 0;
	_pUpdate->sameCount = 0;
	_updateText.clear();
	_lastUpdate = QJsonObject();
	const ExerciseList::Node* pFolder = _list.find(folder);
	for (const ExerciseList::Node* pNode : _list.getExercises())
	{
		if (pFolder->contains(pNode) && isFullScore(pNode->id))
		{
			_pUpdate->ids.push_back(pNode->id);
		}
	}
	updateNext();
	return QString();
}

/**
 * One song each time: the hits of the drum kit are read between two of them.
 */
void Exercises::updateNext()
{
	if (!_pUpdate)
	{
		return; // Finished or cancelled
	}
	const int count = int(_pUpdate->ids.size());
	if (int(_pUpdate->index)==count)
	{
		finishUpdate();
		return;
	}
	if (_player.isPlaying())
	{
		_pWidget->showDrawing(tr("The other full scores are written again when you have finished to play."), int(_pUpdate->index), count); // See onStateChanged()
		return;
	}
	_pWidget->showDrawing(tr("The full scores are written again..."), int(_pUpdate->index), count);
	const int id = _pUpdate->ids[_pUpdate->index];
	if (id==_current && isDrawing())
	{
		QTimer::singleShot(UPDATE_DELAY, this, &Exercises::updateNext); // LilyPond draws this one
		return;
	}
	++_pUpdate->index;
	if (isFullScore(id)) // It can have been removed meanwhile
	{
		const ExerciseList::Node* pNode = _list.find(id);
		const QString song = pNode->pParent->name;
		SongPassage::Exercise exercise;
		bool bChanged = false;
		QString error = writeFullScore ? writeFullScore(id, exercise) : tr("There is no exercise.");
		const bool bWritten = error.isEmpty();
		error = bWritten ? rewriteScore(id, exercise, &bChanged) : error;
		if (error.isEmpty() && bChanged)
		{
			_pUpdate->changed.push_back(id);
			if (id==_current) // The user looks at it
			{
				updateList();
				select(id, Callback());
			}
		}
		else if (error.isEmpty())
		{
			++_pUpdate->sameCount;
		}
		else if (bWritten && !pNode->take.isEmpty())
		{
			_pUpdate->played << song;
		}
		else
		{
			_pUpdate->errors[song] = error;
		}
	}
	QTimer::singleShot(0, this, &Exercises::updateNext);
}

void Exercises::finishUpdate()
{
	const std::unique_ptr<Update> pUpdate = std::move(_pUpdate);
	const auto join = [](const QStringList& names) {return names.mid(0, MAX_NAMES).join(", ")+(names.size()>MAX_NAMES ? "..." : "");};
	QStringList texts(tr("Full scores written again: %1.").arg(pUpdate->changed.size()));
	if (pUpdate->sameCount>0)
	{
		texts << tr("Already up to date: %1.").arg(pUpdate->sameCount);
	}
	if (!pUpdate->played.isEmpty())
	{
		texts << tr("Not changed, because their last result is shown on their notes (see \"Reset the Result\"): %1.").arg(join(pUpdate->played));
	}
	if (!pUpdate->errors.isEmpty())
	{
		texts << tr("Not written, try one of them alone to see why: %1.").arg(join(pUpdate->errors.keys()));
	}
	_updateText = texts.join(" ");
	_bUpdateRight = pUpdate->played.isEmpty() && pUpdate->errors.isEmpty();
	_lastUpdate = QJsonObject{{"written_again", int(pUpdate->changed.size())}, {"already_up_to_date", pUpdate->sameCount},
			{"not_changed_result_shown", QJsonArray::fromStringList(pUpdate->played)}, {"not_written", pUpdate->errors}};
	if (!pUpdate->changed.empty())
	{
		updateList();
	}
	if (_drawings.empty())
	{
		_drawingIndex = 0;
		_notDrawn.clear();
	}
	for (int id : pUpdate->changed)
	{
		const ExerciseList::Node* pNode = _list.find(id);
		if (pNode && id!=_drawnId && hasLilypond())
		{
			_drawings.push_back(Drawing{pNode->name, pNode->getTexts(), getIncludeDir(*pNode), isTrusted(*pNode), id, false});
		}
	}
	if (_drawings.empty())
	{
		_pWidget->showDrawingResult(_updateText, _bUpdateRight);
		_updateText.clear();
		return;
	}
	drawNext();
}

bool Exercises::isSameMusic(int id, const SongPassage::Exercise& exercise) const
{
	const ExerciseList::Node* pNode = _list.find(id);
	return pNode && hasSameNotes(pNode->score.source, exercise.text);
}

QString Exercises::drawAgain(int id)
{
	const ExerciseList::Node* pNode = _list.find(id);
	if (!pNode || pNode->path.isEmpty() || !ExerciseList::isLocalPath(pNode->path) || !QFileInfo(pNode->path).isFile())
	{
		return tr("The LilyPond file of this exercise is not on this computer.");
	}
	if (_player.isPlaying() || isDrawing())
	{
		return tr("Another exercise is being played or drawn.");
	}
	_files.push_back(File{pNode->path, Target{ExerciseList::ROOT, ExerciseList::END, id, QString(), QString()}});
	openNext();
	return QString();
}

void Exercises::openFile(const File& openedFile, const Callback& callback)
{
	QFile file(openedFile.path);
	if (!file.open(QIODevice::ReadOnly) || file.size()>MAX_FILE_SIZE)
	{
		callback(file.isOpen() ? tr("This file is too big.") : file.errorString());
		return;
	}
	const QFileInfo info(openedFile.path);
	const QByteArray data = file.readAll();
	_environment.pSettings->setValue(KEY_DIR, info.absolutePath());

	if (info.suffix().toLower()==EXTENSION)
	{
		ExerciseList::Node::Ptr pNode(new ExerciseList::Node);
		pNode->name = info.completeBaseName();
		QString error = pNode->take.fromJson(QJsonDocument::fromJson(data).object());
		error = error.isEmpty() && pNode->take.score.source.isEmpty() ? tr("The LilyPond text of the score is missing.") : error;
		if (error.isEmpty())
		{
			pNode->setScore(pNode->take.score);
		}
		callback(error.isEmpty() ? add(std::move(pNode), openedFile.target.folder, openedFile.target.position) : error);
		return;
	}

	QStringDecoder decoder(QStringDecoder::Utf8);
	QString source = decoder(data);
	if (decoder.hasError())
	{
		source = QString::fromLatin1(data);
	}
	source = Lilypond::removeSettings(source); // A score exported by eProDrums
	const QString& program = Score::findProgram(source);
	bool bAccepted = false;
	if (!program.isEmpty() && !_environment.pSettings->value(KEY_TRUST, false).toBool())
	{
		QMessageBox box(QMessageBox::Warning, tr("Open an exercise"), tr("The score %1 contains a program, or reads another file:\n\n%2\n\n"
				"It is usual in a LilyPond score, but this program can do anything on your computer. Only open the scores that you have written or that come from someone you trust.")
				.arg(info.fileName(), program), QMessageBox::NoButton, _pParent);
		QPushButton* pButtonOpen = box.addButton(tr("Open"), QMessageBox::AcceptRole);
		box.setDefaultButton(box.addButton(QMessageBox::Cancel));
		QCheckBox* pCheckBox = new QCheckBox(tr("Do not ask again for the files that I open"));
		box.setCheckBox(pCheckBox);
		box.exec();
		if (box.clickedButton()!=pButtonOpen)
		{
			callback(QString());
			return;
		}
		bAccepted = true;
		if (pCheckBox->isChecked())
		{
			_environment.pSettings->setValue(KEY_TRUST, true);
		}
	}
	if (!findLilypond())
	{
		_files.clear(); // The user does not want LilyPond: not the same question for each file
		callback(QString());
		return;
	}
	Target target = openedFile.target;
	target.path = info.absoluteFilePath();
	target.digest = ExerciseList::getDigest(data);
	source = Score::complete(source, _pWidget->getTempo(), 4, 4);
	ExerciseList::Node* pReplaced = target.replacedId==ExerciseList::ROOT ? nullptr : _list.find(target.replacedId);
	if (pReplaced)
	{
		pReplaced->load();
		if (!pReplaced->score.isEmpty()) // It stays visible if LilyPond can't draw the new one
		{
			draw(source, info.completeBaseName(), QString(), info.absolutePath(), 0, 1, target, [callback](const QString& error) {callback(error==Lilypond::getCancelText() ? QString() : error);});
			return;
		}
	}

	// The exercise is in the list at once. LilyPond draws it when all the files are read, see openNext()
	Score texts;
	texts.source = source;
	texts.readTexts();
	texts.title = texts.title.isEmpty() ? info.completeBaseName() : texts.title;
	ExerciseList::Node::Ptr pNew(new ExerciseList::Node);
	ExerciseList::Node& rNode = pReplaced ? *pReplaced : *pNew;
	const int id = rNode.id;
	rNode.score = texts;
	rNode.digest = target.digest;
	if (bAccepted)
	{
		_trustedIds.insert(id);
	}
	if (pReplaced)
	{
		setModified(*pReplaced);
		callback(select(id));
		return;
	}
	pNew->name = texts.title;
	pNew->path = target.path;
	const QString& error = add(std::move(pNew), target.folder, target.position);
	if (error.isEmpty() && !_files.empty() && rNode.score.isEmpty())
	{
		drawLater(rNode); // The last one is displayed
	}
	callback(error);
}

void Exercises::print()
{
	QPrinter printer(QPrinter::HighResolution);
	printer.setPageMargins(QMarginsF(12, 12, 12, 12), QPageLayout::Millimeter);
	printer.setDocName(_player.getScore().title);
	QPrintDialog dialog(&printer, _pParent);
	if (dialog.exec()==QDialog::Accepted)
	{
		_pView->print(printer);
	}
}

const char* Exercises::getSuffix(ScoreFormat format)
{
	return format==PDF_FORMAT ? "pdf" : "ly";
}

QString Exercises::getExportName(int id) const
{
	const ExerciseList::Node* pNode = _list.find(id);
	return pNode && pNode->pParent && !pNode->bFolder ? getFileName(*pNode) : QString();
}

bool Exercises::isFullScore(int id) const
{
	const ExerciseList::Node* pNode = _list.find(id);
	if (!pNode || pNode->bFolder || !pNode->pParent || !ExerciseList::isScore(*pNode))
	{
		return false;
	}
	const ExerciseList::Node* pTop = pNode;
	while (pTop->pParent && pTop->pParent->pParent)
	{
		pTop = pTop->pParent;
	}
	return pTop!=pNode && pTop->name==tr(SONG_FOLDER) && pNode->name.startsWith(SongScore::tr("Full score"));
}

std::vector<Exercises::ListedExercise> Exercises::getListedExercises(const std::vector<int>& ids, int* pFullScores) const
{
	std::vector<ListedExercise> exercises;
	int fullScores = 0;
	const std::function<void(const ExerciseList::Node&)> add = [&](const ExerciseList::Node& node)
	{
		if (node.bFolder)
		{
			for (const ExerciseList::Node::Ptr& pChild : node.children)
			{
				add(*pChild);
			}
		}
		else if (isFullScore(node.id))
		{
			++fullScores;
		}
		else if (std::none_of(exercises.begin(), exercises.end(), [&node](const ListedExercise& exercise) {return exercise.id==node.id;}))
		{
			QStringList folders;
			for (const ExerciseList::Node* pFolder = node.pParent; pFolder && pFolder->pParent; pFolder = pFolder->pParent)
			{
				folders.prepend(pFolder->name);
			}
			const ExerciseStats* pStats = findListStats(node.id);
			exercises.push_back({node.id, node.name, folders.join(" > "), pStats && pStats->getBest() ? pStats->getBest()->tempo : 0});
		}
	};
	for (int id : ids)
	{
		const ExerciseList::Node* pNode = _list.find(id);
		if (pNode)
		{
			add(*pNode);
		}
	}
	if (pFullScores)
	{
		*pFullScores = fullScores;
	}
	return exercises;
}

void Exercises::requestScore(int id, QObject* pContext, const Lilypond::Callback& callback)
{
	const ExerciseList::Node* pNode = _list.find(id);
	Request request{Score(), QString(), QString(), pContext, callback};
	if (!pNode || pNode->bFolder)
	{
		request.error = tr("This exercise is not in the list anymore.");
	}
	else
	{
		request.texts = pNode->getTexts();
		request.includeDir = getIncludeDir(*pNode);
		if (request.texts.source.isEmpty())
		{
			request.error = tr("The exercise \"%1\" is not in this version of eProDrums.").arg(pNode->name);
		}
		else if (!isTrusted(*pNode) && !Score::findProgram(request.texts.source).isEmpty())
		{
			request.error = tr("The score of \"%1\" contains a program: open this exercise once, to say that you trust it.").arg(pNode->name);
		}
	}
	_requests.push_back(request);
	if (_requests.size()==1)
	{
		drawRequest();
	}
}

void Exercises::requestScore(const Score& texts, QObject* pContext, const Lilypond::Callback& callback)
{
	_requests.push_back(Request{texts, QString(), QString(), pContext, callback});
	if (_requests.size()==1)
	{
		drawRequest();
	}
}

/**
 * The first request is answered, then the next one: never in the function which has asked for it.
 */
void Exercises::drawRequest()
{
	if (_requests.empty())
	{
		return;
	}
	const auto finish = [this](const Score& score, const QString& error, bool bDrawn)
	{
		if (_requests.empty())
		{
			return;
		}
		const Request request = _requests.front();
		_requests.erase(_requests.begin());
		if (error.isEmpty() && bDrawn)
		{
			ScoreCache::write(score);
		}
		if (request.pContext)
		{
			request.callback(score, error);
		}
		drawRequest();
	};
	const Request& request = _requests.front();
	Score score = request.texts;
	if (!request.pContext || !request.error.isEmpty() || ScoreCache::read(score))
	{
		const QString error = request.error;
		QTimer::singleShot(0, this, [finish, score, error]() {finish(score, error, false);});
		return;
	}
	if (_requestLilypond.getProgram().isEmpty())
	{
		QTimer::singleShot(0, this, [finish, score]() {finish(score, tr("LilyPond is needed to draw this score: choose it in the tab Exercises."), false);});
		return;
	}
	_requestLilypond.draw(request.texts.source, request.texts.title, request.texts.instructions, request.includeDir, [finish](const Score& score, const QString& error) {finish(score, error, true);});
}

std::vector<Exercises::ExportedScore> Exercises::getExportedScores(const std::vector<int>& ids, const QString& directory, ScoreFormat format) const
{
	std::vector<const ExerciseList::Node*> chosen;
	for (int id : ids)
	{
		const ExerciseList::Node* pNode = _list.find(id);
		if (pNode && std::find(chosen.begin(), chosen.end(), pNode)==chosen.end())
		{
			chosen.push_back(pNode);
		}
	}
	std::vector<ExportedScore> files;
	std::set<QString> used;
	for (const ExerciseList::Node* pNode : chosen)
	{
		// Not twice if its folder is also chosen
		if (std::none_of(chosen.begin(), chosen.end(), [pNode](const ExerciseList::Node* pOther) {return pOther!=pNode && pOther->contains(pNode);}))
		{
			addExported(*pNode, QDir::cleanPath(directory), getSuffix(format), used, files);
		}
	}
	return files;
}

QString Exercises::exportScores(const std::vector<ExportedScore>& files, ScoreFormat format, const ExportCallback& callback)
{
	if (files.empty())
	{
		return tr("There is no exercise.");
	}
	if (_pExport)
	{
		return tr("Other scores are being exported.");
	}
	if (format==LILYPOND_FORMAT)
	{
		QStringList errors;
		int count = 0;
		for (const ExportedScore& file : files)
		{
			const ExerciseList::Node* pNode = findNode(file.id);
			const QString& error = pNode && !pNode->bFolder ? writeLilypond(*pNode, file.path) : tr("it does not exist");
			count += error.isEmpty() ? 1 : 0;
			if (!error.isEmpty())
			{
				errors << QString("%1: %2").arg(pNode ? pNode->name : QString::number(file.id), error);
			}
		}
		callback(errors.join("\n"), count);
		return QString();
	}

	// LilyPond writes them, one after the other: see drawNext()
	if (!hasLilypond())
	{
		return tr("LilyPond is not on this computer.");
	}
	if (_drawings.empty())
	{
		_drawingIndex = 0;
		_notDrawn.clear();
	}
	_pExport.reset(new Export{callback, 0, QStringList()});
	_lastExport = QJsonObject();
	bool bAdded = false;
	for (const ExportedScore& file : files)
	{
		const ExerciseList::Node* pNode = findNode(file.id);
		const bool bExercise = pNode && !pNode->bFolder;
		const Score texts = bExercise ? pNode->getTexts() : Score();
		const QString& reason = !bExercise ? tr("it does not exist") : texts.source.isEmpty() ? tr("it is not in this version of eProDrums")
				: !isTrusted(*pNode) && !Score::findProgram(texts.source).isEmpty() ? tr("its score contains a program, and only the user can accept it: they export it with a right click on it") : QString(); // See acceptPrograms()
		if (reason.isEmpty())
		{
			_drawings.push_back(Drawing{pNode->name, texts, getIncludeDir(*pNode), true, pNode->id, false, file.path});
			bAdded = true;
		}
		else
		{
			_pExport->errors << QString("%1: %2").arg(pNode ? pNode->name : QString::number(file.id), reason);
		}
	}
	if (!bAdded)
	{
		finishExport(false); // Nothing to wait for
		return QString();
	}
	drawNext();
	return QString();
}

bool Exercises::acceptPrograms(const std::vector<ExportedScore>& files)
{
	QStringList names;
	std::vector<int> ids;
	for (const ExportedScore& file : files)
	{
		const ExerciseList::Node* pNode = findNode(file.id);
		if (pNode && !pNode->bFolder && !isTrusted(*pNode) && !Score::findProgram(pNode->getTexts().source).isEmpty())
		{
			names << pNode->name;
			ids.push_back(pNode->id);
		}
	}
	if (names.isEmpty())
	{
		return true;
	}
	QMessageBox box(QMessageBox::Warning, tr("Export the scores"), tr("LilyPond reads the scores to write the documents, and these ones contain a program, or read another file:\n\n%1\n\n"
			"It is usual in a LilyPond score, but this program can do anything on your computer. Only export the scores that you have written or that come from someone you trust.")
			.arg(names.mid(0, MAX_NAMES).join("\n")+(names.size()>MAX_NAMES ? "\n..." : "")), QMessageBox::NoButton, _pParent);
	box.setTextFormat(Qt::PlainText);
	QPushButton* pButtonExport = box.addButton(tr("Export"), QMessageBox::AcceptRole);
	box.setDefaultButton(box.addButton(QMessageBox::Cancel));
	box.exec();
	if (box.clickedButton()!=pButtonExport)
	{
		return false;
	}
	_trustedIds.insert(ids.begin(), ids.end());
	return true;
}

/**
 * One exercise: the user chooses the file. Several ones, or a folder: they choose the folder where the files are written.
 */
void Exercises::exportDialog(const std::vector<int>& ids, ScoreFormat format)
{
	const QString TITLE = tr("Export the scores");
	const std::vector<ExerciseList::Node*> nodes = getExercises(ids);
	if (nodes.empty())
	{
		showError(TITLE, tr("There is no exercise."));
		return;
	}
	const QString last = _environment.pSettings->value(KEY_EXPORT_DIR, _environment.pSettings->value(KEY_DIR)).toString();
	std::vector<ExportedScore> files;
	QString directory;
	if (ids.size()==1 && nodes.front()->id==ids.front())
	{
		const QString& path = QFileDialog::getSaveFileName(_pParent, TITLE, QDir(last).filePath(getFileName(*nodes.front())+"."+getSuffix(format)),
				format==PDF_FORMAT ? tr("PDF documents (*.pdf)") : tr("LilyPond scores (*.ly)"));
		if (path.isEmpty())
		{
			return;
		}
		files.push_back(ExportedScore{ids.front(), path});
		directory = QFileInfo(path).absolutePath();
	}
	else
	{
		directory = QFileDialog::getExistingDirectory(_pParent, tr("Folder where the %1 scores are written").arg(nodes.size()), last);
		if (directory.isEmpty())
		{
			return;
		}
		files = getExportedScores(ids, directory, format);
		const int existing = int(std::count_if(files.begin(), files.end(), [](const ExportedScore& file) {return QFileInfo::exists(file.path);}));
		if (existing>0)
		{
			QMessageBox box(QMessageBox::Question, TITLE, tr("%1 of these %2 files already exist in this folder. Replace them?").arg(existing).arg(files.size()), QMessageBox::Cancel, _pParent);
			box.setTextFormat(Qt::PlainText);
			QPushButton* pButtonReplace = box.addButton(tr("Replace"), QMessageBox::AcceptRole);
			box.setDefaultButton(QMessageBox::Cancel);
			box.exec();
			if (box.clickedButton()!=pButtonReplace)
			{
				return;
			}
		}
	}
	_environment.pSettings->setValue(KEY_EXPORT_DIR, directory);
	if (format==PDF_FORMAT && (!findLilypond() || !acceptPrograms(files)))
	{
		return;
	}
	showError(TITLE, exportScores(files, format, [this, TITLE, directory](const QString& error, int count)
	{
		if (count>0)
		{
			const QString place = QDir::toNativeSeparators(directory);
			_pWidget->showDrawingResult(count==1 ? tr("1 score written in %1").arg(place) : tr("%1 scores written in %2").arg(count).arg(place), error.isEmpty());
		}
		showError(TITLE, error.isEmpty() || error==Lilypond::getCancelText() ? QString() : tr("Not written:")+"\n"+error);
	}));
}

void Exercises::saveDialog()
{
	if (_player.getTake().isEmpty())
	{
		return;
	}
	QString name = _player.getScore().title;
	name.replace(QRegularExpression("[\\\\/:*?\"<>|\\x00-\\x1f]"), "-");
	const QDir dir(_environment.pSettings->value(KEY_DIR).toString());
	const QString& path = QFileDialog::getSaveFileName(_pParent, tr("Save the result"), dir.filePath((name.isEmpty() ? tr("Exercise") : name)+"."+EXTENSION), tr("Saved results (*.%1)").arg(EXTENSION));
	if (path.isEmpty())
	{
		return;
	}
	const QString& error = save(path);
	if (!error.isEmpty())
	{
		QMessageBox::critical(_pParent, tr("Save the result"), error);
	}
}

QString Exercises::save(const QString& path)
{
	QSaveFile file(path);
	const QByteArray& data = toData(_player.getTake());
	if (!file.open(QIODevice::WriteOnly) || file.write(data)!=data.size() || !file.commit())
	{
		return file.errorString();
	}
	_environment.pSettings->setValue(KEY_DIR, QFileInfo(path).absolutePath());
	return QString();
}

std::vector<::Export::Result> Exercises::getResults() const
{
	std::vector<::Export::Result> results;
	const auto add = [&results](const ExerciseTake& take, qint64 player)
	{
		if (!take.isEmpty())
		{
			results.push_back(::Export::Result{take.score.title, toData(take), player});
		}
	};
	const auto addNode = [this, &add](const ExerciseList::Node& node)
	{
		add(node.oldTake, _takesPlayer);
		add(node.take, _takesPlayer);
	};
	for (const OldResult& result : _oldResults) {add(result.take, result.player);}
	for (const auto& node : _removed) {addNode(*node.second);}
	for (const ExerciseList::Node* pNode : _list.getExercises()) {addNode(*pNode);}
	if (_pTemporary)
	{
		addNode(*_pTemporary);
	}
	for (const auto& takes : _otherTakes)
	{
		for (const auto& item : takes.second) {add(item.take, takes.first);}
	}
	return results;
}

QString Exercises::getDirectory() const
{
	return _environment.pSettings->value(KEY_DIR).toString();
}

QStringList Exercises::getNames() const
{
	QStringList names;
	for (const ExerciseList::Node* pNode : _list.getExercises())
	{
		names << pNode->name;
	}
	return names;
}

void Exercises::play(int tempo, int repeatCount, bool bFollow)
{
	if (ExerciseList::Node* pNode = getNode())
	{
		pNode->repeatCount = repeatCount;
	}
	const std::pair<int, int> measures = getSelectedMeasures();
	if (measures.first>=0)
	{
		practice(measures.first, measures.second, tempo, repeatCount, bFollow);
		return;
	}
	_bLadderRunning = _bLadder && repeatCount>0 && !bFollow;
	_ladderStuck = 0;
	start(tempo, repeatCount, 0, -1, bFollow);
}

/// @param lastMeasure -1 for the whole exercise
void Exercises::start(int tempo, int repeatCount, int firstMeasure, int lastMeasure, bool bFollow)
{
	if (!bFollow && isPlayerQuestionNeeded()) // Nothing is kept when a score is only followed
	{
		const qint64 previous = _pPlayers->getCurrent();
		const bool bLadder = _bLadder;
		askPlayer([this, tempo, repeatCount, firstMeasure, lastMeasure, previous, bLadder]()
		{
			// The option and the tempo of the one who was chosen
			_bLadderRunning = _bLadder && repeatCount>0;
			const bool bOwnTempo = _pPlayers->getCurrent()!=previous && (bLadder || _bLadder); // See showLadderTempo()
			start(bOwnTempo ? _pWidget->getTempo() : tempo, repeatCount, firstMeasure, lastMeasure);
		});
		return;
	}
	closePlayerChoice();
	_lastPlayed = bFollow ? _lastPlayed : getNow();
	_recordedId = 0;
	_timerLadder.stop();
	_pWidget->setChaining(false);
	_ladderText.clear();
	removeHiHatProposal();
	_player.setMetronomeDelay(_environment.getMetronomeDelay());
	updateKit();
	if (isDrumsHeard())
	{
		_pMenuSounds->load(); // They are heard as soon as they are read
	}
	_player.setFollowing(bFollow);
	_player.start(tempo, repeatCount, firstMeasure, lastMeasure);
	if (!_player.isPlaying())
	{
		stopLadder(); // The metronome has no sound
	}
	emit signalShown();
}

int Exercises::ladderPause = 1500;

std::function<QDateTime()> Exercises::getNow = []() {return QDateTime::currentDateTime();};

bool Exercises::isPlayerQuestionNeeded() const
{
	return _pPlayers->isSeveral() && _pPlayers->isAsk() && !ExportVisit::isActive() && (!_lastPlayed.isValid() || _lastPlayed.secsTo(getNow())>=60*_pPlayers->getAskPause());
}

void Exercises::skipPlayerQuestion()
{
	closePlayerChoice();
	_lastPlayed = getNow();
}

/// The pads of the drum kit in the order of the players: they always have the same one
void Exercises::askPlayer(const std::function<void()>& start)
{
	closePlayerChoice();
	const std::vector<Pad::MidiDescription>& kitPads = _environment.getKit().getDescription().pads;
	std::vector<PlayerChoice::Command> commands;
	for (const int type : getCommandPads())
	{
		const bool bFound = std::any_of(kitPads.begin(), kitPads.end(), [type](const Pad::MidiDescription& pad) {return ScoreMatcher::getInstrument(pad.type)==type && pad.inputNotes.size()>0;});
		if (type!=Pad::BASS_DRUM && bFound && _player.isEngineRunning())
		{
			commands.push_back(PlayerChoice::Command{type, getCommandPadName(type), QColor(Pad::getDefaultColor(Pad::Type(type)))});
		}
	}
	_pPlayerChoice = new PlayerChoice(*_pPlayers, commands, _pView);
	connect(_pPlayerChoice, &PlayerChoice::signalChosen, this, [this, start](qint64 player)
	{
		const std::function<void()> function = start; // The object of this function is deleted by the next line
		closePlayerChoice();
		const QString& error = _pPlayers->select(player);
		if (!error.isEmpty())
		{
			showError(tr("Players"), error);
			return;
		}
		_lastPlayed = getNow();
		function();
	});
	_choiceTime.start();
	_lastHit.start();
	_pPlayerChoice->show();
	_pPlayerChoice->raise();
	_pPlayerChoice->setFocus();
	updateReport(false);
	emit signalShown();
}

void Exercises::closePlayerChoice()
{
	if (_pPlayerChoice)
	{
		PlayerChoice* pChoice = _pPlayerChoice;
		_pPlayerChoice = nullptr;
		pChoice->hide();
		pChoice->deleteLater();
	}
}

/// The last results stay with the one who has played them
void Exercises::swapTakes()
{
	const qint64 player = _pPlayers->getCurrent();
	if (player==_takesPlayer)
	{
		return;
	}
	std::vector<OtherTake> news = _otherTakes[player];
	std::vector<OtherTake>& rOld = _otherTakes[_takesPlayer];
	rOld.clear();
	for (ExerciseList::Node* pNode : getResultNodes())
	{
		keepResult(pNode->oldTake, _takesPlayer, pNode->oldAttemptId);
		pNode->oldTake = ExerciseTake();
		pNode->oldAttemptId = 0;
		if (!pNode->take.isEmpty())
		{
			rOld.push_back(OtherTake{pNode->getKey(), pNode->id, pNode->take, pNode->attemptId});
		}
		pNode->take = ExerciseTake();
		pNode->attemptId = 0;
	}

	// To the exercise which was played. If it is not there anymore: to another one with the same score
	const std::vector<ExerciseList::Node*> nodes = getResultNodes();
	for (const bool bSame : {true, false})
	{
		for (auto it=news.begin(); it!=news.end();)
		{
			const auto itNode = std::find_if(nodes.begin(), nodes.end(), [&it, bSame](const ExerciseList::Node* pNode) {return (!bSame || pNode->id==it->exercise) && pNode->take.isEmpty() && pNode->getKey()==it->key;});
			if (itNode!=nodes.end())
			{
				(*itNode)->take = it->take;
				(*itNode)->attemptId = it->attemptId;
			}
			it = itNode==nodes.end() ? std::next(it) : news.erase(it);
		}
	}
	for (const OtherTake& take : news) {keepResult(take.take, player, take.attemptId);} // Still exported
	if (_takesPlayer==Players::GUEST)
	{
		_otherTakes.erase(_takesPlayer);
	}
	_otherTakes.erase(player);
	_takesPlayer = player;
}

/// The last results of a removed player are exported with the one who has received everything
void Exercises::moveResults(qint64 removed, qint64 giveTo)
{
	const auto it = _otherTakes.find(removed);
	if (it!=_otherTakes.end())
	{
		const std::vector<OtherTake> takes = it->second;
		_otherTakes.erase(it);
		for (const OtherTake& take : takes) {keepResult(take.take, removed, take.attemptId);}
	}
	for (OldResult& rResult : _oldResults) {rResult.player = rResult.player==removed ? giveTo : rResult.player;}
	if (giveTo==Players::GUEST)
	{
		_oldResults.erase(std::remove_if(_oldResults.begin(), _oldResults.end(), [](const OldResult& result) {return result.player==Players::GUEST;}), _oldResults.end());
	}
}

/// The attempts which were given to another player, see Players::giveAttempts()
void Exercises::forgetGivenTakes()
{
	const auto isGiven = [this](qint64 id, qint64 player)
	{
		const Statistics::Attempt* pAttempt = id>0 ? _statistics.find(id) : nullptr;
		return id>0 && (!pAttempt || pAttempt->player!=player);
	};

	// Still exported, with their new player: see below
	for (ExerciseList::Node* pNode : getResultNodes())
	{
		if (isGiven(pNode->attemptId, _takesPlayer))
		{
			keepResult(pNode->take, _takesPlayer, pNode->attemptId);
			pNode->take = ExerciseTake();
			pNode->attemptId = 0;
		}
		if (isGiven(pNode->oldAttemptId, _takesPlayer))
		{
			keepResult(pNode->oldTake, _takesPlayer, pNode->oldAttemptId);
			pNode->oldTake = ExerciseTake();
			pNode->oldAttemptId = 0;
		}
	}
	for (auto& rTakes : _otherTakes)
	{
		for (auto it=rTakes.second.begin(); it!=rTakes.second.end();)
		{
			const bool bGiven = isGiven(it->attemptId, rTakes.first);
			if (bGiven)
			{
				keepResult(it->take, rTakes.first, it->attemptId);
			}
			it = bGiven ? rTakes.second.erase(it) : std::next(it);
		}
	}
	for (auto it=_oldResults.begin(); it!=_oldResults.end();)
	{
		const Statistics::Attempt* pAttempt = it->attemptId>0 ? _statistics.find(it->attemptId) : nullptr;
		it->player = pAttempt ? pAttempt->player : it->player;
		it = it->attemptId>0 && !pAttempt ? _oldResults.erase(it) : std::next(it); // Deleted
	}
}

void Exercises::onPlayerChanged()
{
	closePlayerChoice();
	stopLadder();
	_lastPlayed = getNow();
	clearMarkUndo();
	const qint64 previous = _takesPlayer;
	swapTakes();
	forgetGivenTakes();
	ExerciseList::Node* pNode = getNode();
	if (pNode && !_bKeepDisplay)
	{
		if (isTemporary())
		{
			keepResult(pNode->take, previous, pNode->attemptId);
			pNode->take = ExerciseTake();
			pNode->attemptId = 0;
		}
		if (_player.getState()!=ExercisePlayer::EMPTY)
		{
			_bReportClosed = false;
			_bReady = false;
			setDrumCommands(false);
			const int tempo = _pWidget->getTempo();
			_bRecordBetter = false; // The slot and the options are still the ones of the other player
			display(*pNode);
			_bRecordBetter = true;
			_pWidget->setTempo(tempo);
		}
	}
	updateResults();
	updateReport();
	showLadderTempo();
	emit signalAttemptRecorded();
}

QString Exercises::setPlayedBy(qint64 player)
{
	if (player==_pPlayers->getCurrent())
	{
		return QString();
	}
	ExerciseList::Node* pNode = getNode();
	if (_player.getState()!=ExercisePlayer::FINISHED || !pNode)
	{
		return _player.isPlaying() ? tr("An exercise is being played.") : tr("No result is displayed.");
	}
	if (player==Players::GUEST ? !_pPlayers->isSeveral() : !_pPlayers->find(player)) // Before anything is deleted
	{
		return tr("This player does not exist.");
	}
	const bool bGuest = _pPlayers->isGuest();
	if (_recordedId<=0 && !bGuest)
	{
		return tr("This result is too old to be given here. Use Give Attempts to Another Player, in the settings, page Players.");
	}
	const ExerciseReport report = getReport();
	if (_recordedId>0)
	{
		const QString& error = _statistics.giveAttempts({_recordedId}, player);
		if (!error.isEmpty())
		{
			return error;
		}
	}
	const qint64 id = player==Players::GUEST ? 0 : _recordedId;
	const ExerciseTake take = pNode->take;
	if (!report.bPractice)
	{
		pNode->take = ExerciseTake();
		pNode->attemptId = 0;
	}
	_bKeepDisplay = true;
	const QString& error = _pPlayers->select(player);
	_bKeepDisplay = false;
	pNode = getNode();
	if (!report.bPractice)
	{
		keepResult(pNode->take, player, pNode->attemptId); // Their own last one
		pNode->take = take;
		pNode->attemptId = id;
	}
	_recordedId = id;
	if (bGuest && id<=0 && player!=Players::GUEST && report.bHits && report.played.count>0 && !isTemporary())
	{
		recordAttempt(getReport(), 0); // The guest had played it. With the options of this player, as its notes
	}
	updateResults();
	updateReport(false);
	emit signalAttemptRecorded();
	return error;
}

/// Who has played, in the report
void Exercises::updatePlayer()
{
	QToolButton* pButton = _pView->getReportView()->getPlayerButton();
	const bool bVisible = _pPlayers->isSeveral() && _player.getState()==ExercisePlayer::FINISHED && !isTemporary() && (_recordedId>0 || _pPlayers->isGuest()); // See setPlayedBy()
	if (bVisible)
	{
		const qint64 player = _pPlayers->getCurrent();
		pButton->setIcon(PlayerChoice::getIcon(*_pPlayers, player, pButton->iconSize().width()));
		pButton->setText(player==Players::GUEST ? tr("Guest, not counted") : tr("Played by %1").arg(_pPlayers->getName(player).replace("&", "&&")));
	}
	pButton->setVisible(bVisible);
	if (_pPlayerChoice)
	{
		if (_pPlayers->isSeveral())
		{
			_pPlayerChoice->update();
		}
		else
		{
			closePlayerChoice();
		}
	}
}

QJsonObject Exercises::getPlayerSettings() const
{
	const ScoreMatcher::ForceCheck& check = _pWidget->getForceCheck();
	return QJsonObject{{"check_force", check.bChecked}, {"ghost_limit", check.ghostLimit}, {"accent_percent", check.accentPercent}, {"precise", _pWidget->isPreciseTime()}, {"tempo_ladder", _bLadder}};
}

void Exercises::applyPlayerSettings(const QJsonObject& settings)
{
	ScoreMatcher::ForceCheck check = _pWidget->getForceCheck();
	check.bChecked = settings["check_force"].toBool(check.bChecked);
	check.ghostLimit = settings["ghost_limit"].toInt(check.ghostLimit);
	check.accentPercent = settings["accent_percent"].toInt(check.accentPercent);
	_pWidget->setForceCheck(check);
	onForceCheck();
	_pWidget->setPreciseTime(settings["precise"].toBool(_pWidget->isPreciseTime()));
	setTempoLadder(settings["tempo_ladder"].toBool(_bLadder));
}

void Exercises::stop()
{
	const bool bWaiting = isLadderWaiting();
	stopLadder();
	_player.stop();
	if (bWaiting)
	{
		updateReport(); // The one of the last attempt
		setDrumCommands(true);
	}
}

void Exercises::setTempoLadder(bool state)
{
	if (state==_bLadder)
	{
		return;
	}
	_bLadder = state;
	_environment.pSettings->setValue(KEY_LADDER, state);
	_pWidget->setTempoLadder(state);
	if (!state && _bLadderRunning)
	{
		const bool bWaiting = isLadderWaiting();
		stopLadder(); // The attempt which is played goes on, but it is the last one
		if (bWaiting)
		{
			updateReport();
			setDrumCommands(true);
		}
	}
	else if (state && !_player.isPlaying())
	{
		showLadderTempo();
	}
}

int Exercises::getLadderTempo(const ExerciseList::Node& node) const
{
	const ExerciseGoal goal = getGoal(node);
	const Attempts& attempts = getAttempts();
	const auto it = attempts.find(node.getKey());
	if (it==attempts.end() || it->second.empty())
	{
		return ExerciseReport::getLadderStart(goal);
	}
	const Statistics::Attempt& last = *it->second.back();
	return ExerciseReport::getNextTempo(goal.bWritten || goal.tempo>0 ? goal : last.goal, last.played);
}

int Exercises::getPlayTempo() const
{
	const ExerciseList::Node* pNode = getNode();
	const int tempo = _bLadder && _pWidget->isFollowing() && pNode ? getLadderTempo(*pNode) : 0;
	return tempo>0 ? tempo : _pWidget->getTempo();
}

void Exercises::showLadderTempo()
{
	const ExerciseList::Node* pNode = getNode();
	const int tempo = _bLadder && !_pWidget->isFollowing() && pNode && !_player.isPlaying() && _player.getState()!=ExercisePlayer::EMPTY ? getLadderTempo(*pNode) : 0;
	if (tempo>0)
	{
		_pWidget->setTempo(tempo);
	}
}

void Exercises::stopLadder()
{
	_timerLadder.stop();
	_pWidget->setChaining(false);
	if (_bLadderRunning || !_ladderText.isEmpty())
	{
		_bLadderRunning = false;
		_ladderText.clear();
		_pView->setHint(QString());
	}
	updatePracticeButton(); // The pause can end without any change of the player
}

/**
 * After an attempt of the tempo ladder: faster if it is right, slower if it is far from it, the same tempo otherwise, and slower
 * the second time. The goal ends the ladder.
 */
bool Exercises::continueLadder(const ExerciseReport& report)
{
	const ExerciseReport::Played& played = report.played;
	const ExerciseTake& take = _player.getTake();
	if (!_bLadderRunning || _player.isStopped() || !report.bHits || played.passCount==0 || played.count==0)
	{
		stopLadder();
		return false;
	}
	const bool bRight = played.getPercent()>=report.goal.right;
	const bool bGoalTempo = played.tempo>=report.goal.tempo-0.5;
	// Right at the tempo of the goal without being done: too many extra hits. The report says it, the same attempt would come again for ever
	const bool bEnd = bRight && bGoalTempo && played.passCount>=report.goal.passCount;
	if (report.bPractice ? bRight && bGoalTempo : report.grade==ExerciseReport::DONE || bEnd)
	{
		stopLadder();
		return false;
	}

	const int tempo = qRound(played.tempo);
	int next = ExerciseReport::getNextTempo(report.goal, played);
	int repeatCount = _player.getPassCount();
	if (!report.bPractice && report.againPassCount>0)
	{
		repeatCount = report.againPassCount;
	}
	if (next!=tempo || bRight)
	{
		_ladderStuck = 0;
	}
	else if (++_ladderStuck>=LADDER_MAX_STUCK)
	{
		next = std::max(int(ExercisePlayer::MIN_TEMPO), tempo-LADDER_STEP);
		_ladderStuck = 0;
	}
	_ladderStep = LadderStep{_current, next, repeatCount, take.firstMeasure, take.lastMeasure};
	const QString result = tr("%1 % at %2 bpm").arg(played.getPercent()).arg(tempo);
	_ladderText = next==tempo ? tr("%1: once more").arg(result) : next>tempo ? tr("%1: now faster, %2 bpm").arg(result).arg(next) : tr("%1: now slower, %2 bpm").arg(result).arg(next);
	_timerLadder.start(ladderPause);
	_pWidget->setChaining(true);
	updatePracticeButton();
	return true;
}

void Exercises::playLadderStep()
{
	const LadderStep step = _ladderStep;
	if (!_bLadderRunning || _player.isPlaying() || _player.getState()!=ExercisePlayer::FINISHED || _current!=step.exercise || QApplication::activeModalWidget())
	{
		stopLadder();
		updateReport();
		setDrumCommands(true);
		return;
	}
	if (step.lastMeasure<0)
	{
		_pWidget->setTempo(step.tempo);
		_pWidget->setRepeatCount(step.repeatCount);
		if (ExerciseList::Node* pNode = getNode())
		{
			pNode->repeatCount = step.repeatCount;
		}
	}
	start(step.tempo, step.repeatCount, step.firstMeasure, step.lastMeasure);
}

const std::vector<SongSections::Section>& Exercises::getSections() const
{
	const Score& score = _player.getScore();
	const QString songId = score.getSong().id;
	if (songId.isEmpty())
	{
		_sectionsSource.clear();
		_sections.clear();
	}
	else if (_sectionsSource!=score.source)
	{
		_sections.clear();
		_sectionsSource.clear(); // Searched again the next time if the song is not found
		SongChart chart;
		const QString path = _environment.findSongPath ? _environment.findSongPath(songId) : QString();
		if (!path.isEmpty() && SongChart::read(path, chart))
		{
			_sections = SongSections::read(chart, score);
			_sectionsSource = score.source;
		}
	}
	return _sections;
}

void Exercises::selectSection(int index)
{
	const std::vector<SongSections::Section> sections = getSections();
	if (_player.isPlaying() || index>=int(sections.size()))
	{
		return;
	}
	_bSelectingSection = true;
	_section = index<0 ? -1 : index;
	if (index<0)
	{
		_pView->setSelection(-1, -1);
	}
	else
	{
		// With the repeats, the last bar of a part can be before its first one
		const Score& score = _player.getScore();
		const int first = ExerciseReport::getDrawnBar(score, sections[size_t(index)].measure);
		const int last = ExerciseReport::getDrawnBar(score, sections[size_t(index)].end-1);
		_pView->setSelection(first, std::max(first, last));
		_pView->showBar(first);
	}
	updateSelection(); // The bars can be the same ones
	_bSelectingSection = false;
}

void Exercises::fillSections(QMenu* pMenu)
{
	const std::vector<SongSections::Section>& sections = getSections();
	for (int i=-1; i<int(sections.size()); ++i)
	{
		QAction* pAction = pMenu->addAction(i<0 ? tr("Whole Song") : QString(sections[size_t(i)].name).replace("&", "&&"), this, [this, i]() {selectSection(i);});
		pAction->setObjectName(QString("actionSection%1").arg(i+1));
		pAction->setCheckable(true);
		pAction->setChecked(i==_section && (i>=0 || _pView->getFirstBar()<0));
	}
	if (sections.empty())
	{
		pMenu->clear();
		pMenu->addAction(tr("The files of this song do not name its parts"))->setEnabled(false);
	}
}

void Exercises::prepareScores(const std::vector<SongPassage::Exercise>& exercises)
{
	if (!hasLilypond())
	{
		return;
	}
	const size_t count = _drawings.size();
	for (const SongPassage::Exercise& exercise : exercises)
	{
		const ExerciseList::Node::Ptr pNode = createNode(exercise);
		if (!ScoreCache::contains(pNode->getTexts()))
		{
			_drawings.push_back(Drawing{pNode->name, pNode->getTexts(), QString(), true, ExerciseList::ROOT, false, QString()});
		}
	}
	if (count==0)
	{
		_drawingIndex = 0;
		_notDrawn.clear();
	}
	drawNext();
}

std::pair<int, int> Exercises::getSelectedMeasures() const
{
	const Score& score = _player.getScore();
	if (_section>=0 && _section<int(getSections().size()))
	{
		const SongSections::Section& section = _sections[size_t(_section)];
		return std::make_pair(section.measure, section.end-1);
	}
	const std::pair<int, int> measures = _pView->getFirstBar()<0 ? std::make_pair(-1, -1) : ExerciseReport::findPassage(score, _pView->getFirstBar(), _pView->getLastBar());
	return measures.first==0 && measures.second==score.getMeasureCount()-1 ? std::make_pair(-1, -1) : measures;
}

void Exercises::updateSelection()
{
	if (!_bSelectingSection && _section>=0) // The user has chosen other bars, or there is another score
	{
		_section = -1;
	}
	const int first = _pView->getFirstBar();
	const int last = _pView->getLastBar();
	QString text;
	QString followText;
	QString loopText;
	if (_section>=0 && _section<int(getSections().size()))
	{
		const QString name = QString(_sections[size_t(_section)].name).replace("&", "&&");
		text = tr("Play %1").arg(name);
		followText = tr("Follow %1").arg(name);
		loopText = tr("Loop %1").arg(name);
	}
	else if (first>=0)
	{
		const Score& score = _player.getScore();
		const int number = ExerciseReport::getBarNumber(score, first);
		followText = last<0 ? tr("Follow from Bar %1").arg(number) : last==first ? tr("Follow Bar %1").arg(number) : tr("Follow Bars %1-%2").arg(number).arg(ExerciseReport::getBarNumber(score, last));
		loopText = last<0 ? tr("Loop from Bar %1").arg(number) : last==first ? tr("Loop Bar %1").arg(number) : tr("Loop Bars %1-%2").arg(number).arg(ExerciseReport::getBarNumber(score, last));
		text = last<0 ? tr("Play from Bar %1").arg(number) : last==first ? tr("Play Bar %1").arg(number) : tr("Play Bars %1-%2").arg(number).arg(ExerciseReport::getBarNumber(score, last));
	}
	_pView->getReportView()->setPlayText(text);
	_pWidget->setPlayText(text, followText, loopText);
	updateCommands();
}

void Exercises::practice(int firstMeasure, int lastMeasure, int tempo, int repeatCount, bool bFollow)
{
	_bLadderRunning = _bLadder && repeatCount>0 && !bFollow;
	_ladderStuck = 0;
	start(tempo, repeatCount, firstMeasure, lastMeasure, bFollow);
}

void Exercises::openStatistics()
{
	const QString path = _environment.pSettings->value(KEY_STATISTICS).toString();
	const QString& error = _statistics.open(path.isEmpty() ? Statistics::getDefaultPath() : path);
	if (!error.isEmpty())
	{
		std::cout << error.toStdString() << std::endl; // The exercises can still be played
	}
	if (_statistics.isOpen() && !ExportVisit::isActive())
	{
		// Once a day: this file has everything that was played, and nothing else can write it again
		const QString& backupError = _statistics.backup(false);
		if (!backupError.isEmpty())
		{
			std::cout << backupError.toStdString() << std::endl;
		}
	}
}

void Exercises::computeSpeeds()
{
	const std::vector<qint64>& ids = _statistics.getAttemptsWithoutSpeeds();
	if (ids.empty())
	{
		return;
	}

	// The beats of these attempts are counted in the unit of the time signature, which was not kept: it is read in the score
	std::map<QString, int> units;
	for (const ExerciseList::Node* pNode : _list.getExercises())
	{
		units.emplace(pNode->getKey(), getBeatUnit(pNode->getTexts().source));
	}
	std::map<qint64, std::vector<Statistics::Speed>> speeds;
	for (qint64 id : ids)
	{
		const Statistics::Attempt* pAttempt = _statistics.find(id);
		const auto itUnit = pAttempt ? units.find(pAttempt->exercise) : units.end();
		const int unit = itUnit==units.end() ? 4 : itUnit->second; // Not in the list anymore: the most usual one
		speeds[id] = pAttempt ? TechniqueSpeed::fromNotes(_statistics.getNotes(id), pAttempt->played.tempo, unit) : std::vector<Statistics::Speed>();
	}
	_statistics.setSpeeds(speeds); // Not said if it fails: they are computed again the next time
}

QString Exercises::backupStatistics(QString* pPath)
{
	return _statistics.backup(true, QDateTime::currentDateTime(), pPath);
}

QString Exercises::restoreStatistics(const QString& backupPath)
{
	if (_player.isPlaying())
	{
		return tr("An exercise is being played.");
	}
	const QString& error = _statistics.restore(backupPath);
	onStatisticsReplaced();
	return error;
}

QString Exercises::importStatistics(const QString& path, Statistics::Import& rImport, bool bWrite, const Statistics::PlayerMap& players)
{
	if (bWrite && _player.isPlaying())
	{
		return tr("An exercise is being played.");
	}
	const QString& error = _statistics.import(path, rImport, bWrite, players);
	if (bWrite && error.isEmpty())
	{
		onStatisticsReplaced();
		_pPlayers->addProfiles(rImport.players, players);
	}
	return error;
}

void Exercises::onStatisticsReplaced()
{
	// The attempts do not have the same numbers anymore: a result which is played again is a new attempt
	for (ExerciseList::Node* pNode : getResultNodes())
	{
		pNode->attemptId = 0;
		pNode->oldAttemptId = 0;
	}
	for (auto& rTakes : _otherTakes)
	{
		for (auto& rTake : rTakes.second) {rTake.attemptId = 0;}
	}
	for (OldResult& rResult : _oldResults) {rResult.attemptId = 0;}
	_recordedId = 0;
	_pPlayers->reload(_takesPlayer); // The current player may not be in this file, see onPlayerChanged()
	updatePlayer();
	computeSpeeds();
	updateResults();
	emit signalAttemptRecorded();
	emit signalObjectivesChanged();
}

std::vector<Objective::Item> Exercises::getObjectives() const
{
	std::vector<Objective::Item> items;
	for (const Statistics::ObjectiveRow& row : _statistics.getObjectives())
	{
		items.push_back(Objective::fromRow(row));
	}
	return items;
}

QString Exercises::addObjective(Objective::Item& rItem)
{
	const QString& error = Objective::check(rItem);
	if (!error.isEmpty())
	{
		return error;
	}
	const std::vector<Objective::Item>& items = getObjectives();
	if (std::any_of(items.begin(), items.end(), [&rItem](const Objective::Item& item) {return item.isSame(rItem);}))
	{
		return tr("It is already one of your objectives.");
	}
	if (items.size()>=size_t(Objective::MAX_COUNT))
	{
		return tr("You already have %1 objectives: remove one in the tab Progress first.").arg(int(Objective::MAX_COUNT));
	}
	rItem.id = 0;
	rItem.created = QDate::currentDate();
	rItem.reached = QDate();
	Statistics::ObjectiveRow row = Objective::toRow(rItem);
	const QString& writeError = _statistics.writeObjective(row);
	if (writeError.isEmpty())
	{
		rItem.id = row.id;
		emit signalObjectivesChanged();
	}
	return writeError;
}

QString Exercises::removeObjective(qint64 id)
{
	const std::vector<Statistics::ObjectiveRow>& rows = _statistics.getObjectives();
	if (std::none_of(rows.begin(), rows.end(), [id](const Statistics::ObjectiveRow& row) {return row.id==id;}))
	{
		return tr("This objective does not exist.");
	}
	const QString& error = _statistics.removeObjective(id);
	if (error.isEmpty())
	{
		emit signalObjectivesChanged();
	}
	return error;
}

void Exercises::setObjectiveReached(qint64 id, const QDate& day)
{
	for (Statistics::ObjectiveRow row : _statistics.getObjectives())
	{
		if (row.id==id && !row.reached.isValid())
		{
			row.reached = day;
			_statistics.writeObjective(row); // Not said if it fails: it is computed again the next time
			return;
		}
	}
}

QString Exercises::createObjective(const std::vector<int>& ids, Objective::Item& rItem) const
{
	rItem = Objective::Item();
	rItem.kind = Objective::EXERCISES;
	QString first;
	for (const ExerciseList::Node* pNode : getExercises(ids))
	{
		const QString& key = pNode->getKey();
		if (!isOutOfReach(*pNode) && !rItem.exercises.contains(key))
		{
			rItem.exercises << key;
			first = first.isEmpty() ? pNode->name : first;
		}
	}
	const ExerciseList::Node* pOnly = ids.size()==1 ? _list.find(ids[0]) : nullptr;
	rItem.name = pOnly && pOnly->bFolder ? pOnly->name : rItem.exercises.size()==1 ? first : tr("%1 and %2 other exercises").arg(first).arg(rItem.exercises.size()-1);
	return Objective::check(rItem);
}

int Exercises::countDone(const QStringList& keys) const
{
	const Attempts attempts = getAttempts();
	std::map<QString, const ExerciseList::Node*> nodes;
	for (const ExerciseList::Node* pNode : _list.getExercises())
	{
		nodes.emplace(pNode->getKey(), pNode);
	}
	int count = 0;
	for (const QString& key : keys)
	{
		const auto itNode = nodes.find(key);
		if (itNode!=nodes.end())
		{
			count += getProgress(*itNode->second, attempts).grade==ExerciseReport::DONE ? 1 : 0;
			continue;
		}

		// Not in the pack anymore: with the goal of each attempt
		const auto it = attempts.find(key);
		const bool bDone = _statistics.getMark(key).bDone || (it!=attempts.end() && std::any_of(it->second.begin(), it->second.end(), [](const Statistics::Attempt* pAttempt)
		{
			return ExerciseReport::getGrade(pAttempt->goal, pAttempt->played)==ExerciseReport::DONE;
		}));
		count += bDone ? 1 : 0;
	}
	return count;
}

Exercises::Attempts Exercises::getRecordedAttempts() const
{
	Attempts attempts;
	for (const Statistics::Attempt& attempt : _statistics.getAttempts())
	{
		if (_statistics.isCounted(attempt))
		{
			attempts[attempt.exercise].push_back(&attempt);
		}
	}
	return attempts;
}

ExerciseStats Exercises::getStats(const ExerciseList::Node& node, const Attempts& recorded) const
{
	const QString& key = node.getKey();
	const auto it = recorded.find(key);
	return ExerciseStats::create(it==recorded.end() ? std::vector<const Statistics::Attempt*>() : it->second, getGoal(node), _statistics.getMark(key).bDone, QDate::currentDate());
}

ExerciseStats Exercises::getStats(const ExerciseList::Node& node, bool bDetails) const
{
	ExerciseStats stats = getStats(node, getRecordedAttempts());
	if (bDetails)
	{
		stats.readDetails(_statistics);
	}
	return stats;
}

const ExerciseStats* Exercises::findListStats(int id) const
{
	const auto it = _listStats.find(id);
	return it==_listStats.end() ? nullptr : &it->second;
}

void Exercises::showStatistics(bool state)
{
	if (!state)
	{
		if (_pStatsWindow)
		{
			_pStatsWindow->close(); // Its place is kept
		}
		return;
	}
	if (!_pStatsWindow)
	{
		// Not modal: the user chooses other exercises while it is open
		_pStatsWindow = new QDialog(_pParent);
		_pStatsWindow->setObjectName("windowExerciseStatistics");
		_pStatsWindow->setWindowTitle(tr("Statistics of the Exercise"));
		QVBoxLayout* pLayout = new QVBoxLayout(_pStatsWindow);
		pLayout->setContentsMargins(0, 0, 0, 0);
		QScrollArea* pScroll = new QScrollArea(_pStatsWindow);
		pScroll->setFrameShape(QFrame::NoFrame);
		pScroll->setWidgetResizable(true);
		pScroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
		_pStatsWidget = new ExerciseStatsWidget(pScroll);
		pScroll->setWidget(_pStatsWidget);
		pLayout->addWidget(pScroll);
		_pStatsWindow->resize(480, 680);
		_pStatsWindow->restoreGeometry(_environment.pSettings->value(KEY_STATS_GEOMETRY).toByteArray());
		connect(_pStatsWidget, &ExerciseStatsWidget::signalPractice, this, [this](int firstBar, int lastBar) {showError(tr("Statistics of the Exercise"), practiceBars(firstBar, lastBar));});
		connect(_pStatsWindow, &QDialog::finished, this, [this]() {_environment.pSettings->setValue(KEY_STATS_GEOMETRY, _pStatsWindow->saveGeometry());});
	}
	_pStatsWindow->show();
	_pStatsWindow->raise();
	updateStatistics();
}

bool Exercises::isStatisticsVisible() const
{
	return _pStatsWindow && _pStatsWindow->isVisible();
}

QWidget* Exercises::getStatisticsWindow() const
{
	return _pStatsWindow;
}

void Exercises::updateStatistics()
{
	if (!isStatisticsVisible())
	{
		return;
	}
	const ExerciseList::Node* pNode = getNode();
	_pStatsWidget->setStats(pNode ? pNode->name : QString(), pNode ? getStats(*pNode, true) : ExerciseStats());
	updatePracticeButton();
}

void Exercises::updatePracticeButton()
{
	if (isStatisticsVisible())
	{
		_pStatsWidget->setPracticeEnabled(!_player.isPlaying() && !isLadderWaiting() && _player.getState()!=ExercisePlayer::EMPTY);
	}
}

QString Exercises::practiceBars(int firstBar, int lastBar)
{
	if (_player.isPlaying() || isLadderWaiting())
	{
		return tr("An exercise is being played.");
	}
	if (_player.getState()==ExercisePlayer::EMPTY)
	{
		return tr("The score is not drawn yet.");
	}
	const Score& score = _player.getScore();
	const int offset = ExerciseReport::getBarNumber(score, 0);
	const std::pair<int, int> measures = firstBar>=offset && lastBar>=firstBar ? ExerciseReport::findMeasures(score, firstBar-offset, lastBar-offset) : std::make_pair(-1, -1);
	if (measures.first<0 || measures.second-measures.first!=lastBar-firstBar)
	{
		return tr("These bars can't be played alone: they are not in the score, or a repeat is between them.");
	}
	practice(measures.first, measures.second, _pWidget->getTempo());
	return QString();
}

Exercises::Attempts Exercises::getAttempts() const
{
	Attempts attempts;
	for (const Statistics::Attempt& attempt : _statistics.getAttempts())
	{
		if (!attempt.isPractice() && attempt.played.passCount>0 && _statistics.isCounted(attempt))
		{
			attempts[attempt.exercise].push_back(&attempt);
		}
	}
	return attempts;
}

ExerciseGoal Exercises::getGoal(const ExerciseList::Node& node) const
{
	if (node.provided.isEmpty())
	{
		return ExerciseGoal::read(node.score.instructions, node.score.getTempo());
	}
	const auto it = _providedGoals.find(node.provided);
	if (it!=_providedGoals.end())
	{
		return it->second;
	}
	const ExerciseGoal goal = ExerciseGoal::read(node.getTexts().instructions, node.score.getTempo());
	if (goal.bWritten || goal.tempo>0) // Without a goal, the tempo is only known when the score is drawn
	{
		_providedGoals[node.provided] = goal;
	}
	return goal;
}

Exercises::Progress Exercises::getProgress(const ExerciseList::Node& node, const Attempts& attempts) const
{
	const QString& key = node.getKey();
	const bool bMarked = _statistics.getMark(key).bDone;
	Progress progress = {ExerciseReport::NOT_PLAYED, nullptr, 0, bMarked};
	const auto it = attempts.find(key);
	if (it==attempts.end())
	{
		progress.grade = bMarked ? ExerciseReport::DONE : progress.grade;
		return progress;
	}
	const ExerciseGoal goal = getGoal(node);
	progress.attemptCount = int(it->second.size());
	for (const Statistics::Attempt* pAttempt : it->second)
	{
		const ExerciseReport::Played& played = pAttempt->played;
		const ExerciseReport::Grade grade = ExerciseReport::getGrade(goal.bWritten || goal.tempo>0 ? goal : pAttempt->goal, played);
		const auto toTuple = [](ExerciseReport::Grade g, const ExerciseReport::Played& p) {return std::make_tuple(int(g), p.getPercent(), p.tempo);};
		if (!progress.pBest || toTuple(grade, played)>toTuple(progress.grade, progress.pBest->played))
		{
			progress.grade = grade;
			progress.pBest = pAttempt;
		}
	}
	progress.grade = bMarked ? ExerciseReport::DONE : progress.grade;
	return progress;
}

Exercises::Progress Exercises::getProgress(const ExerciseList::Node& node) const
{
	return getProgress(node, getAttempts());
}

void Exercises::updateResults()
{
	const Attempts attempts = getAttempts();
	const Attempts recorded = getRecordedAttempts();
	std::map<int, ExerciseTree::Result> results;
	std::map<int, ExerciseTree::Stats> stats;
	_listStats.clear();
	std::set<int> skipped;
	for (const ExerciseList::Node* pNode : _list.getExercises())
	{
		if (isOutOfReach(*pNode))
		{
			skipped.insert(pNode->id);
		}
		const ExerciseStats one = getStats(*pNode, recorded);
		if (one.isPlayed())
		{
			stats[pNode->id] = ExerciseTree::Stats{one.attemptCount, one.seconds, one.days, one.getSummary(), one.bStuck, one.bPlayAgain};
			_listStats[pNode->id] = one;
		}
		const Progress progress = getProgress(*pNode, attempts);
		if (progress.pBest || progress.bMarked)
		{
			const QString text = progress.pBest ? tr("%1 % at %2").arg(progress.pBest->played.getPercent()).arg(qRound(progress.pBest->played.tempo)) : tr("marked");
			results[pNode->id] = ExerciseTree::Result{progress.grade, text, progress.bMarked};
		}
	}
	_pWidget->setSkipped(skipped);
	_pWidget->setStats(stats);
	_pWidget->setResults(results);
	updateStatistics();
}

ExerciseReport Exercises::getReport() const
{
	const ExerciseList::Node* pNode = getNode();
	return _player.getState()==ExercisePlayer::FINISHED && pNode ? ExerciseReport(_player.getTake(), _player.getHits(), _player.getReport(), getGoal(*pNode)) : ExerciseReport();
}

QJsonObject Exercises::toJson(const ExerciseReport& report)
{
	QJsonArray bars;
	for (const ExerciseReport::Bar& bar : report.bars)
	{
		bars.append(QJsonObject{{"bar", bar.number}, {"notes", bar.count}, {"right", bar.right}});
	}
	QJsonObject object{{"state", ExerciseReport::getGradeKey(report.grade)}, {"percent", report.played.getPercent()}, {"complete_times", report.played.passCount}, {"only_some_bars", report.bPractice},
		{"goal", QJsonObject{{"percent", report.goal.right}, {"tempo", report.goal.tempo}, {"times", report.goal.passCount}, {"written_in_instructions", report.goal.bWritten}}},
		{"verdict", report.verdict}, {"advice", QJsonArray::fromStringList(report.advice)}, {"bars", bars}};
	if (report.fasterTempo>0)
	{
		object["easy_faster_tempo"] = report.fasterTempo;
	}
	if (report.firstWorkBar>=0 && !report.isShortPractice())
	{
		const int offset = report.bars.front().number-report.bars.front().index;
		object["work_on"] = QJsonObject{{"first_bar", report.firstWorkBar+offset}, {"last_bar", report.lastWorkBar+offset}, {"tempo", report.workTempo}, {"times", int(PRACTICE_COUNT)}};
	}
	return object;
}

int Exercises::getNeighbor(int step) const
{
	// The pack and "My Scores" are two lists: the next one is not in the other list
	const ExerciseList::Node* pCurrent = _list.find(_current);
	std::vector<ExerciseList::Node*> exercises;
	for (ExerciseList::Node* pNode : _list.getExercises())
	{
		if (pCurrent && ExerciseList::isScore(*pNode)==ExerciseList::isScore(*pCurrent))
		{
			exercises.push_back(pNode);
		}
	}
	const auto it = std::find(exercises.begin(), exercises.end(), pCurrent);
	if (it==exercises.end())
	{
		return ExerciseList::ROOT;
	}
	int index = int(it-exercises.begin())+step;
	while (index>=0 && index<int(exercises.size()) && (!_pWidget->isListed(exercises[index]->id) || isOutOfReach(*exercises[index]))) {index += step;}
	return index>=0 && index<int(exercises.size()) ? exercises[index]->id : int(ExerciseList::ROOT);
}

void Exercises::updateNeighbors()
{
	const ExerciseList::Node* pPrevious = findNode(getPrevious());
	const ExerciseList::Node* pNext = findNode(getNext());
	_pWidget->setNeighbors(pPrevious ? pPrevious->name : QString(), pNext ? pNext->name : QString());

	_pView->setNumber(getNumber(_list.find(_current)));
	updateKitLimits();
}

/// What the drum kit can't play in this exercise
void Exercises::updateKitLimits()
{
	const ExerciseList::Node* pNode = getNode();
	QStringList limits;
	const std::vector<Score::Note>& notes = _player.getScore().getNotes();
	for (int sound=DrumSound::RIMSHOT; sound<DrumSound::WRITTEN_COUNT; ++sound)
	{
		if ((_player.getMissingSounds() & 1<<sound)!=0 && std::any_of(notes.begin(), notes.end(), [sound](const Score::Note& note) {return note.sound==sound;}))
		{
			limits << DrumSound::getMissingText(DrumSound::Type(sound));
		}
	}
	std::map<double, int> crashes; // By moment, without the grace notes
	for (const Score::Note& note : notes) {crashes[note.moment] += Pad::isCrash(note.padType) && !note.bGrace ? 1 : 0;}
	if (_player.isOneCrash() && std::any_of(crashes.begin(), crashes.end(), [](const std::pair<const double, int>& c) {return c.second>1;}))
	{
		limits << DrumSound::getOneCrashText();
	}
	_pWidget->setKitLimits(_player.isNoHiHatPedal(), _player.isNoHiHatControl(), pNode && isOutOfReach(*pNode), limits);
}

/// @return Place in the folder, without the other folders
QString Exercises::getNumber(const ExerciseList::Node* pNode) const
{
	int number = 0;
	int count = 0;
	if (pNode && pNode->pParent)
	{
		for (const ExerciseList::Node::Ptr& pChild : pNode->pParent->children)
		{
			count += pChild->bFolder ? 0 : 1;
			number = pChild.get()==pNode ? count : number;
		}
	}
	return count>1 && number>0 ? QString("%1 / %2").arg(number).arg(count) : QString();
}

ExerciseReportView::Neighbor Exercises::describeNeighbor(int id) const
{
	const ExerciseList::Node* pNode = findNode(id);
	if (!pNode)
	{
		return ExerciseReportView::Neighbor();
	}
	ExerciseReportView::Neighbor neighbor = {pNode->name, getNumber(pNode), QString()};
	const Progress& progress = getProgress(*pNode);
	const ExerciseGoal& goal = getGoal(*pNode);
	if (progress.grade==ExerciseReport::DONE)
	{
		neighbor.state = tr("the goal is reached");
	}
	else if (!progress.pBest)
	{
		neighbor.state = tr("not played yet");
	}
	else if (goal.tempo>0)
	{
		const std::vector<int>& tempos = ExerciseReport::getTempos(ExerciseReport::getNextTempo(goal, progress.pBest->played), goal.tempo);
		neighbor.state = tempos.size()==1 ? tr("one tempo left: %1 bpm").arg(tempos[0]) : tr("%1 tempos left: %2 to %3 bpm").arg(tempos.size()).arg(tempos.front()).arg(tempos.back());
	}
	return neighbor;
}

/**
 * @param id Attempt which is replaced, 0 for a new one
 */
void Exercises::recordAttempt(const ExerciseReport& report, qint64 id)
{
	ExerciseList::Node* pNode = getNode();
	const ExerciseTake& take = _player.getTake();
	const Slot::Ptr pSlot = _environment.getSlot();
	Statistics::Attempt attempt;
	if (const Statistics::Attempt* pPrevious = _statistics.find(id))
	{
		attempt = *pPrevious;
	}
	attempt.exercise = pNode->getKey();
	attempt.name = getStatisticsName(*pNode);
	attempt.date = attempt.date.isValid() ? attempt.date : QDateTime::currentDateTime();
	attempt.firstMeasure = take.firstMeasure;
	attempt.lastMeasure = take.lastMeasure;
	attempt.duration = qRound((take.end-take.begin)/1000.);
	attempt.kit = _environment.getKitName();
	attempt.slot = pSlot ? pSlot->getName() : QString();
	attempt.goal = report.goal;
	attempt.played = report.played;

	std::vector<Statistics::Note> notes;
	std::vector<Statistics::Speed> speeds;
	std::vector<TechniqueSpeed::Hit> speedHits; // Of one repetition
	const std::vector<Score::Note>& scoreNotes = take.score.getNotes();
	const std::vector<ScoreMatcher::Hit>& hits = _player.getHits();
	const std::vector<ScoreMatcher::Result>& results = _player.getReport().notes;
	for (size_t i=0; i<results.size(); ++i)
	{
		if (i%scoreNotes.size()==0)
		{
			TechniqueSpeed::add(speedHits, take.tempo, speeds);
			speedHits.clear();
		}
		const ScoreMatcher::Result& result = results[i];
		if (result.status==ScoreMatcher::PENDING)
		{
			continue;
		}
		const Score::Note& scoreNote = scoreNotes[i%scoreNotes.size()];
		const bool bMissed = result.status==ScoreMatcher::MISSING || result.status==ScoreMatcher::WRONG_PAD || result.status==ScoreMatcher::REMOVED;
		speedHits.push_back(TechniqueSpeed::Hit{scoreNote.moment*4, TechniqueSpeed::getGroup(Pad::Type(ScoreMatcher::getInstrument(scoreNote.padType))), bMissed});
		const int bar = ExerciseReport::getBar(take.score, scoreNote.drawnMoment);
		Statistics::Note note = {int(i/scoreNotes.size())+1, ExerciseReport::getBarNumber(take.score, bar), getBeat(take.score.getDrawnMeasures()[bar], scoreNote.drawnMoment), Pad::DICT_NAMES[ScoreMatcher::getInstrument(scoreNote.padType)],
				scoreNote.hiHat==Score::HIHAT_ANY ? QString() : ScoreMatcher::getHiHatName(scoreNote.hiHat), ScoreMatcher::getStatusKey(result.status), result.hit>=0, result.difference, 0, QString(), QString()};
		if (result.hit>=0)
		{
			const ScoreMatcher::Hit& hit = hits[result.hit];
			note.velocity = hit.velocity;
			note.playedPad = Pad::DICT_NAMES[hit.padType];
			note.playedHiHat = hit.hiHat==Score::HIHAT_ANY ? QString() : ScoreMatcher::getHiHatName(hit.hiHat);
		}
		notes.push_back(note);
	}

	for (int i : _player.getReport().restHits)
	{
		const ScoreMatcher::Hit& hit = hits[i];
		int pass = 0;
		const double moment = take.score.getDrawnMoment(take.getMoment(hit.time-take.begin, &pass));
		const int bar = ExerciseReport::getBar(take.score, moment);
		const QString& pad = Pad::DICT_NAMES[hit.padType];
		notes.push_back(Statistics::Note{pass+1, ExerciseReport::getBarNumber(take.score, bar), getBeat(take.score.getDrawnMeasures()[bar], moment), pad, QString(), ScoreMatcher::getRestKey(), true, 0, hit.velocity,
				pad, hit.hiHat==Score::HIHAT_ANY ? QString() : ScoreMatcher::getHiHatName(hit.hiHat)});
	}

	TechniqueSpeed::add(speedHits, take.tempo, speeds);
	const QString& error = _statistics.write(attempt, notes, speeds);
	if (!error.isEmpty())
	{
		std::cout << "The result can't be written in the statistics: " << error.toStdString() << std::endl;
		return;
	}
	if (!report.bPractice)
	{
		pNode->attemptId = attempt.id;
	}
	_recordedId = attempt.id;
	updateResults();
	emit signalAttemptRecorded();
}

bool Exercises::isTabVisible() const
{
	return !_pView->isFullScreen() && _bTabVisible;
}

void Exercises::setTabVisible(bool state)
{
	if (state!=_bTabVisible)
	{
		_bTabVisible = state;
		updateReport(false);
	}
}

/// @param bScroll See ScoreView::setReportVisible()
void Exercises::updateReport(bool bScroll)
{
	ExerciseReportView* pReport = _pView->getReportView();
	const ExerciseList::Node* pNode = getNode();
	const bool bLadder = isLadderWaiting(); // The next attempt starts by itself: the report would only flash
	const bool bFinished = _player.getState()==ExercisePlayer::FINISHED && pNode && !bLadder;
	const bool bReady = (_bReady || _pView->isFullScreen()) && _player.getState()==ExercisePlayer::READY && pNode && !_pWidget->isFollowing(); // It would hide a part of the score
	const bool bTab = isTabVisible();
	_pWidget->setGoal(pNode && !_player.isPlaying() && _player.getState()!=ExercisePlayer::EMPTY ? tr("Goal: %1").arg(getGoal(*pNode).toText()) : QString());
	pReport->setTab(bTab, _pWidget->getTempo());
	if (bFinished && !_bReportClosed)
	{
		std::vector<Statistics::Attempt> attempts;
		const Attempts& allAttempts = getAttempts();
		const auto it = allAttempts.find(pNode->getKey());
		if (it!=allAttempts.end())
		{
			for (const Statistics::Attempt* pAttempt : it->second) {attempts.push_back(*pAttempt);}
		}
		pReport->showReport(getReport(), attempts, describeNeighbor(getPrevious()), describeNeighbor(getNext()));
		updatePlayer();
	}
	else if (bReady)
	{
		pReport->showReady(pNode->name, getGoal(*pNode), describeNeighbor(getPrevious()), describeNeighbor(getNext())); // Even if it is hidden: the pads use its buttons
	}
	pReport->setCommands(getDrumCommands()); // The height of the report depends on them
	_pView->setReportVisible(!_bReportClosed && (bFinished || (bReady && (!bTab || isDrumCommandsUsable()))), bScroll);
	updateCommands();
}

void Exercises::work()
{
	const ExerciseReport report = _pView->getReportView()->getReport();
	if (_player.isPlaying() || report.firstWorkBar<0)
	{
		return;
	}
	const std::pair<int, int> measures = ExerciseReport::findMeasures(_player.getScore(), report.firstWorkBar, report.lastWorkBar);
	if (measures.first>=0)
	{
		practice(measures.first, measures.second, report.workTempo);
	}
}

void Exercises::playAgain()
{
	const ExerciseReport report = _pView->getReportView()->getReport();
	if (_player.isPlaying() || _player.getState()==ExercisePlayer::EMPTY)
	{
		return;
	}
	const bool bSelection = _pView->getFirstBar()>=0; // The advice is for the whole exercise
	if (report.againTempo>0 && !bSelection)
	{
		_pWidget->setTempo(report.againTempo);
	}
	if (report.againPassCount>0 && !bSelection)
	{
		_pWidget->setRepeatCount(report.againPassCount);
	}
	play(_pWidget->getTempo(), _pWidget->getRepeatCount());
}

void Exercises::playFaster()
{
	const int tempo = _pView->getReportView()->getReport().fasterTempo;
	if (!_player.isPlaying() && _player.getState()!=ExercisePlayer::EMPTY && tempo>0)
	{
		_pView->setSelection(-1, -1); // The whole exercise
		_pWidget->setTempo(tempo);
		play(tempo, _pWidget->getRepeatCount());
	}
}

/// The exercise can then be started from the drum kit
void Exercises::goTo(int id)
{
	if (_player.isPlaying() || id==ExerciseList::ROOT)
	{
		return;
	}
	const QString& error = select(id, [this](const QString& selectionError)
	{
		if (selectionError.isEmpty())
		{
			_bReady = true;
			updateReport();
			setDrumCommands(true, NEXT_WAIT);
		}
	});
	showError(tr("Exercises"), error);
}

/// It can be opened again from the drum kit
void Exercises::closeReport(bool state)
{
	_bReportClosed = state;
	updateReport(false);
	_pView->getReportView()->getActions()->selectBest();
}

const std::vector<int>& Exercises::getCommandPads()
{
	static const std::vector<int> PADS = {Pad::SNARE, Pad::TOM1, Pad::TOM2, Pad::TOM3, Pad::HIHAT, Pad::RIDE, ScoreMatcher::getInstrument(Pad::RIGHT_CRASH), Pad::BASS_DRUM};
	return PADS;
}

QString Exercises::getCommandPadName(int padType)
{
	return Pad::isCrash(padType) ? QString("Crash") : Pad::DICT_NAMES[padType];
}

int Exercises::getDefaultPad(DrumCommand command)
{
	static const int PADS[COMMAND_COUNT] = {Pad::TOM1, Pad::TOM2, Pad::TOM3, Pad::SNARE};
	return PADS[command];
}

void Exercises::setPad(DrumCommand command, int padType)
{
	const int previous = _commandPads[command];
	if (padType==previous)
	{
		return;
	}
	std::replace(std::begin(_commandPads), std::end(_commandPads), padType, previous);
	_commandPads[command] = padType;
	QStringList names;
	for (const int pad : _commandPads) {names << getCommandPadName(pad);}
	_environment.pSettings->setValue(KEY_COMMAND_PADS, names);
	updateCommands();
}

/**
 * The report shows the pads as long as they can be used.
 */
void Exercises::setDrumCommands(bool state, int wait)
{
	_bCommands = state && _pWidget->isDrumCommands();
	_timerSoftCommand.stop();
	if (_bCommands)
	{
		_commandsTime.start();
		_commandsWait = wait;
		_lastHit.start();
		_lastPad = Pad::UNKNOWN;
		_lastVelocity = 0;
		_timerCommands.start();
	}
	else
	{
		_timerCommands.stop();
	}
	_pView->getReportView()->getActions()->selectBest();
	updateReport(false);
}

bool Exercises::isDrumCommandsUsable() const
{
	return _bCommands && !_bCommandsSuspended && !_pPlayerChoice && _player.isEngineRunning() && 
		(_player.getState()==ExercisePlayer::FINISHED || (_player.getState()==ExercisePlayer::READY && !_pWidget->isFollowing()));
}

ReportActions::Commands Exercises::getDrumCommands() const
{
	ReportActions::Commands commands;
	if (!isDrumCommandsUsable())
	{
		return commands;
	}
	const DrumKitMidiMap::Description& kit = _environment.getKit().getDescription();
	const auto getPadOf = [this, &kit](DrumCommand command)
	{
		const int type = _commandPads[command];
		const bool bFound = std::any_of(kit.pads.begin(), kit.pads.end(), [type](const Pad::MidiDescription& pad) {return ScoreMatcher::getInstrument(pad.type)==type && pad.inputNotes.size()>0;});
		return bFound ? ReportActions::Commands::Pad{getCommandPadName(type), QColor(Pad::getDefaultColor(Pad::Type(type)))} : ReportActions::Commands::Pad();
	};
	commands.up = getPadOf(COMMAND_UP);
	commands.down = getPadOf(COMMAND_DOWN);
	commands.choose = getPadOf(COMMAND_CHOOSE);
	commands.cancel = getPadOf(COMMAND_CANCEL);
	const int left = _commandsWait-int(_commandsTime.elapsed());
	commands.state = !_environment.isActive() ? ReportActions::Commands::INACTIVE : left>0 ? ReportActions::Commands::WAITING : ReportActions::Commands::READY;
	commands.seconds = commands.state==ReportActions::Commands::WAITING ? (left+999)/1000 : 0;
	return commands;
}

/// The buttons of the tab replace the ones of the report if the pads are not used
void Exercises::updateCommands()
{
	ExerciseReportView* pReport = _pView->getReportView();
	const ReportActions::Commands& commands = getDrumCommands();
	const bool bUsable = commands.state!=ReportActions::Commands::OFF;
	if (bUsable!=(pReport->getCommands().state!=ReportActions::Commands::OFF)) // The drum kit is started or stopped
	{
		updateReport(false);
		return;
	}
	pReport->setCommands(commands);
	_pView->setHint(!_ladderText.isEmpty() ? _ladderText
		: bUsable && _bReportClosed && commands.state==ReportActions::Commands::READY && !commands.choose.name.isEmpty() ? tr("%1: open the report").arg(commands.choose.name) : QString());

	const bool bResult = _pView->isReportVisible() && isTabVisible() && _player.getState()==ExercisePlayer::FINISHED;
	const ExerciseReport::Next next = pReport->getReport().next;
	_pWidget->setBest(bResult && !pReport->isAgainVisible() && next==ExerciseReport::NEXT_AGAIN && !_pWidget->isFollowing(), bResult && !bUsable && next==ExerciseReport::NEXT_EXERCISE);
}

void Exercises::onDrumHit(const MidiMessage& message)
{
	ScoreMatcher::Hit hit;
	if (_pPlayerChoice)
	{
		// The hit which has opened the question, and somebody who plays, are not an answer
		if (!_bCommandsSuspended && _environment.isActive() && ScoreMatcher::read(message, hit) && hit.padType!=Pad::HIHAT_PEDAL && hit.ignoreReason==MidiMessage::NOT_IGNORED
				&& std::abs(_pEngine->getTime()-hit.time)<=MAX_HIT_DELAY)
		{
			const bool bAnswer = _choiceTime.elapsed()>=CHOICE_WAIT && _lastHit.elapsed()>=MIN_OTHER_DELAY;
			_lastHit.start();
			const int pad = ScoreMatcher::getInstrument(hit.inputPadType);
			if (bAnswer)
			{
				QMetaObject::invokeMethod(this, [this, pad]()
				{
					if (_pPlayerChoice)
					{
						_pPlayerChoice->onPad(pad);
					}
				}, Qt::QueuedConnection);
			}
		}
		return;
	}
	if (!isDrumCommandsUsable() || !ScoreMatcher::read(message, hit) || hit.padType==Pad::HIHAT_PEDAL || hit.ignoreReason!=MidiMessage::NOT_IGNORED
			|| std::abs(_pEngine->getTime()-hit.time)>MAX_HIT_DELAY)
	{
		return;
	}
	hit.padType = ScoreMatcher::getInstrument(hit.inputPadType); // The commands are pads of the drum kit, see getDrumCommands()
	const int delay = int(_lastHit.elapsed());
	if (delay<MIN_OTHER_DELAY && hit.velocity*VIBRATION_RATIO<=_lastVelocity)
	{
		return; // It does not change what the user can hit next
	}
	const bool bSamePad = hit.padType==_lastPad;
	const bool bVibrationBefore = !bSamePad && _timerSoftCommand.isActive() && _lastVelocity*VIBRATION_RATIO<=hit.velocity;
	if (bVibrationBefore)
	{
		_timerSoftCommand.stop();
	}
	_lastHit.start();
	_lastPad = hit.padType;
	_lastVelocity = hit.velocity;
	const int now = int(_commandsTime.elapsed());
	if (!_environment.isActive())
	{
		return;
	}
	if (now<_commandsWait) // The last hits of the user are not commands. This does not last: the user must not wait for nothing
	{
		_commandsWait = std::max(_commandsWait, std::min(now+DEFAULT_WAIT, MAX_WAIT));
		updateCommands();
		return;
	}
	const int* pPad = std::find(std::begin(_commandPads), std::end(_commandPads), hit.padType);
	if (pPad==std::end(_commandPads) || (!bVibrationBefore && delay<(bSamePad ? MIN_COMMAND_DELAY : MIN_OTHER_DELAY)))
	{
		return;
	}
	const DrumCommand command = DrumCommand(pPad-std::begin(_commandPads));
	if (hit.velocity*VIBRATION_RATIO<=MAX_VELOCITY)
	{
		_softCommand = command;
		_timerSoftCommand.start();
		return;
	}
	QMetaObject::invokeMethod(this, [this, command]() {useCommand(command);}, Qt::QueuedConnection);
}

void Exercises::useCommand(DrumCommand command)
{
	if (!isDrumCommandsUsable())
	{
		return;
	}
	if (_bReportClosed)
	{
		if (command==COMMAND_CHOOSE)
		{
			closeReport(false);
		}
		return;
	}
	ReportActions* pActions = _pView->getReportView()->getActions();
	switch (command)
	{
	case COMMAND_UP:
		pActions->move(-1);
		break;
	case COMMAND_DOWN:
		pActions->move(1);
		break;
	case COMMAND_CHOOSE:
		pActions->choose();
		break;
	default:
		closeReport(true);
		break;
	}
}

/// @param key The exercise, if it is known
void Exercises::addPlayedTake(const QString& name, const ExerciseTake& take, const QString& key)
{
	_playedKeys[name] = key;
	_playedTakes.push_back(std::make_pair(name, take));
	if (_playedTakes.size()>MAX_PLAYED_TAKES)
	{
		_playedTakes.erase(_playedTakes.begin());
	}
}

void Exercises::onStateChanged()
{
	updateProposal();
	const bool bFinished = _bPlaying && !_player.isPlaying();
	_bPlaying = _player.isPlaying();
	_screen.setActive(_bPlaying || !_rehearsal.songId.isEmpty());
	if (_bPlaying)
	{
		setDrumCommands(false);
	}
	ExerciseList::Node* pNode = getNode();
	if (_player.getState()==ExercisePlayer::FINISHED && pNode)
	{
		const ExerciseReport report = getReport();
		const Statistics::Attempt* pPrevious = bFinished || report.bPractice ? nullptr : _statistics.find(pNode->attemptId);
		if (!report.bPractice && !_bKeepDisplay) // Otherwise the exercise already has the result of the one who receives this one
		{
			pNode->take = _player.getTake();
			pNode->attemptId = bFinished ? 0 : pNode->attemptId;
		}
		if (bFinished && report.bHits && report.played.count>0)
		{
			addPlayedTake(_player.getScore().title, _player.getTake(), pNode->getKey());
		}
		if (bFinished)
		{
			_bReportClosed = false;
			_lastPlayed = getNow();
			if (report.bHits && report.played.count>0 && !isTemporary() && !_pPlayers->isGuest())
			{
				recordAttempt(report, 0);
			}
			continueLadder(report);
		}
		else if (pPrevious && _bRecordBetter && !_bKeepDisplay && qint64(report.played.right)*pPrevious->played.count>qint64(pPrevious->played.right)*report.played.count)
		{
			recordAttempt(report, pPrevious->id); // Other settings are better for the same hits
		}
	}
	if (bFinished && !isLadderWaiting())
	{
		stopLadder(); // Stopped in the count, or without the drum kit
	}
	updatePracticeButton();
	const bool bStoppedInCount = bFinished && _player.getState()==ExercisePlayer::READY && _player.isEngineRunning() && !_player.isFollowed();
	_bReady = (_bReady || bStoppedInCount) && !_bPlaying; // It can still be started from the drum kit
	updateReport();
	if ((bStoppedInCount || (bFinished && _player.getState()==ExercisePlayer::FINISHED)) && !isLadderWaiting())
	{
		setDrumCommands(true); // Not between two attempts of the tempo ladder: the user still plays
	}
	if (bFinished)
	{
		QMetaObject::invokeMethod(this, &Exercises::updateNext, Qt::QueuedConnection);
		QMetaObject::invokeMethod(this, &Exercises::drawNext, Qt::QueuedConnection);
		const bool bHits = _player.getState()==ExercisePlayer::FINISHED;
		QJsonObject data{{"exercise", _player.getScore().title}, {"hits_compared", bHits}, {"followed", _player.isFollowed()}};
		if (bHits)
		{
			const ScoreMatcher::Report& report = _player.getReport();
			data["right"] = report.all.right;
			data["notes"] = report.all.count;
			data["state"] = ExerciseReport::getGradeKey(getReport().grade);
		}
		if (isLadderWaiting())
		{
			data["tempo_ladder"] = QJsonObject{{"next_tempo", _ladderStep.tempo}, {"help", "The same thing starts again by itself at this tempo: wait for the next exercise_finished. stop_exercise ends it."}};
		}
		_server.emitEvent("exercise_finished", data);
	}
}

void Exercises::emitAnswer(const Change& change)
{
	if (change.id>0)
	{
		_server.emitEvent("change_answered", QJsonObject{{"change_id", change.id}, {"state", change.state}});
	}
}

SettingsProposal Exercises::findHiHatSettings()
{
	QApplication::setOverrideCursor(Qt::WaitCursor);
	const SettingsProposal proposal = SettingsProposal::findHiHat(_player.getTake(), _environment.getKit(), _environment.getSlot(), _environment.getBuffer());
	QApplication::restoreOverrideCursor();
	return proposal;
}

void Exercises::findHiHat()
{
	if (!_environment.getSlot() || _player.getState()!=ExercisePlayer::FINISHED)
	{
		return;
	}
	const SettingsProposal proposal = findHiHatSettings();
	removeHiHatProposal();
	if (proposal.changes.empty())
	{
		QMessageBox::information(_pParent, tr("Find Hi-hat Settings"), proposal.rightBefore==proposal.count
				? tr("All the notes are right: there is nothing to change.")
				: tr("No other setting gives more right notes with these hits: the errors that are left come from the playing."));
		return;
	}
	// The user has just asked it: before the changes of the assistant
	_changes.insert(_changes.begin(), Change{0, tr("Better hi-hat settings"), proposal.getText(), [this, proposal]() {apply(proposal); return QString();}, STATE_WAITING});
	updateProposal();
	emit signalProposed();
}

bool Exercises::isDirect() const
{
	return _environment.pSettings->value(KEY_DIRECT, false).toBool();
}

QJsonObject Exercises::ask(const QString& title, const QString& text, bool bAlways, const Apply& apply)
{
	const auto toObject = [this](const Change& change)
	{
		QJsonObject object{{"change_id", change.id}, {"state", change.state}};
		if (change.state==STATE_WAITING)
		{
			object["last_event"] = _server.getLastEvent();
		}
		return object;
	};
	Change change{0, title, text, apply, STATE_WAITING};
	if (!bAlways && isDirect())
	{
		const QString& error = apply();
		change.state = error.isEmpty() ? QString("done at once") : "not done: "+error;
	}
	else
	{
		int count = 0;
		for (const Change& waiting : _changes)
		{
			if (waiting.id>0 && waiting.state==STATE_WAITING)
			{
				++count;
				if (waiting.title==title && waiting.text==text)
				{
					return toObject(waiting);
				}
			}
		}
		if (count>=int(MAX_CHANGES))
		{
			change.state = "not done: too many changes already wait for the user";
			return toObject(change);
		}
	}
	change.id = ++_lastChangeId;
	_changes.push_back(change);

	// The old answers are forgotten
	while (_changes.size()>MAX_CHANGES)
	{
		const auto it = std::find_if(_changes.begin(), _changes.end(), [](const Change& old) {return old.state!=STATE_WAITING;});
		if (it==_changes.end())
		{
			break;
		}
		_changes.erase(it);
	}
	updateProposal();
	if (change.state==STATE_WAITING)
	{
		emit signalProposed();
	}
	return toObject(change);
}

/**
 * Shows the first change which waits for the user, but not while they are playing.
 * @param bAnswered The user has just answered to the previous one
 */
void Exercises::updateProposal(bool bAnswered)
{
	const Change* pFirst = nullptr;
	int count = 0;
	for (const Change& change : _changes)
	{
		if (change.state==STATE_WAITING)
		{
			pFirst = pFirst ? pFirst : &change;
			++count;
		}
	}
	if (!pFirst || _player.isPlaying())
	{
		_pBanner->hide();
		return;
	}
	_pBanner->show(count>1 ? tr("%1 (1 of %2)").arg(pFirst->title).arg(count) : pFirst->title, pFirst->text, bAnswered);
}

/**
 * It was computed with the hits of the previous result.
 */
void Exercises::removeHiHatProposal()
{
	_changes.erase(std::remove_if(_changes.begin(), _changes.end(), [](const Change& change) {return change.id==0;}), _changes.end());
	updateProposal();
}

void Exercises::answerProposal(bool bAccepted)
{
	const auto it = std::find_if(_changes.begin(), _changes.end(), [](const Change& change) {return change.state==STATE_WAITING;});
	if (it==_changes.end())
	{
		return;
	}
	Change change = *it;
	it->state = bAccepted ? "accepted" : "rejected";
	it->apply = Apply();
	if (change.id==0)
	{
		_changes.erase(it);
	}
	const QString& error = bAccepted ? change.apply() : QString();
	if (!error.isEmpty())
	{
		for (Change& rChange : _changes)
		{
			if (rChange.id==change.id)
			{
				rChange.state = "accepted, but not done: "+error;
			}
		}
	}
	updateProposal(true);
	change.state = bAccepted ? (error.isEmpty() ? QString("accepted") : "accepted, but not done: "+error) : QString("rejected");
	emitAnswer(change);
	if (!error.isEmpty())
	{
		QMessageBox::critical(_pParent, tr("Assistant"), error);
	}
}

bool Exercises::cancelChange(int id)
{
	for (Change& rChange : _changes)
	{
		if (id>0 && rChange.id==id && rChange.state==STATE_WAITING)
		{
			rChange.state = "cancelled";
			rChange.apply = Apply();
			updateProposal(true);
			return true;
		}
	}
	return false;
}

void Exercises::apply(const SettingsProposal& proposal)
{
	std::vector<std::pair<AnyProperty::Ptr, AnyProperty::Value>> changes;
	const SlotParameter::List& parameters = SlotParameter::getAll(*proposal.pSlot);
	for (const SettingsProposal::Change& change : proposal.changes)
	{
		const SlotParameter* pParameter = SlotParameter::find(parameters, change.key);
		AnyProperty::Value value;
		if (pParameter && pParameter->convert(change.after, value).isEmpty())
		{
			changes.push_back(std::make_pair(pParameter->pProperty, value));
		}
	}
	_environment.applySettings(proposal.pSlot, changes);
}

void Exercises::startSavedServer()
{
	enableServer(_environment.pSettings->value(KEY_ASSISTANT, false).toBool(), false);
}

void Exercises::startServer(int port)
{
	_port = port;
	enableServer(true, true);
}

QString Exercises::setAssistant(bool bEnabled, bool bDirect)
{
	_environment.pSettings->setValue(KEY_DIRECT, bDirect);
	QString error;
	if (bEnabled!=_server.isRunning())
	{
		error = enableServer(bEnabled, false);
		_environment.pSettings->setValue(KEY_ASSISTANT, _server.isRunning());
	}
	return error;
}

/// @return Error message, empty if the server is started or stopped
QString Exercises::enableServer(bool bEnabled, bool bShowError)
{
	QString error;
	if (bEnabled)
	{
		error = _server.start(_port);
	}
	else
	{
		_server.stop();
	}
	emit signalAssistantChanged();
	error = error.isEmpty() ? error : tr("The port %1 can't be used, maybe by another eProDrums: %2").arg(_port).arg(error);
	if (bShowError)
	{
		showError(tr("Assistant"), error);
	}
	return error;
}

QJsonObject Exercises::getState() const
{
	static const char* const STATES[] = {"no exercise", "ready, not played", "playing", "playing", "finished"};
	QJsonObject object;
	object["exercise_state"] = STATES[_player.getState()];
	if (_player.isPlaying() && _player.isFollowed())
	{
		object["exercise_state"] = "followed, nothing is checked";
	}
	if (_player.getState()==ExercisePlayer::EMPTY && _current!=ExerciseList::ROOT)
	{
		object["exercise_state"] = isCurrentDrawn() ? "being drawn" : "not drawn";
		object["message_to_user"] = _message;
	}
	if (_player.getState()!=ExercisePlayer::EMPTY)
	{
		object["exercise"] = _player.getScore().title;
		const Score::Song& song = _player.getScore().getSong();
		if (!song.isEmpty())
		{
			// The exercise comes from a song: its music can be played with it, see the settings exercises.music
			const SongAudio::Files files = findMusic(song.id);
			object["song_music"] = QJsonObject{{"sound_files_found", !files.isEmpty()}, {"drums_in_their_own_files", !files.drumPaths.isEmpty()}, {"tempo_of_the_song", song.tempo},
					{"playing", _player.isMusicPlaying()}};
		}
		object["tempo"] = _pWidget->getTempo();
		object["times"] = _pWidget->getRepeatCount();
		QJsonObject ladder{{"enabled", _bLadder}};
		if (_bLadderRunning)
		{
			ladder["running"] = true;
		}
		if (isLadderWaiting())
		{
			ladder["next_tempo"] = _ladderStep.tempo; // The next attempt starts by itself
		}
		object["tempo_ladder"] = ladder;
		if (_pView->getFirstBar()>=0)
		{
			const Score& score = _player.getScore();
			QJsonObject bars{{"from_bar", ExerciseReport::getBarNumber(score, _pView->getFirstBar())}};
			if (_pView->getLastBar()>=0)
			{
				bars["to_bar"] = ExerciseReport::getBarNumber(score, _pView->getLastBar());
			}
			object["marked_bars"] = bars;
		}
	}
	if (_pUpdate)
	{
		object["full_scores_being_written_again"] = QJsonObject{{"done", int(_pUpdate->index)}, {"count", int(_pUpdate->ids.size())}};
	}
	else if (!_lastUpdate.isEmpty())
	{
		object["full_scores_written_again"] = _lastUpdate;
	}
	if (!_drawings.empty())
	{
		object["scores_being_drawn"] = QJsonObject{{"done", int(_drawingIndex)}, {"count", int(_drawings.size())}};
		if (_pExport)
		{
			object["export_in_progress"] = true; // See exportScores()
		}
	}
	if (!_lastExport.isEmpty())
	{
		object["last_export"] = _lastExport;
	}
	QJsonArray changes;
	for (const Change& change : _changes)
	{
		if (change.id>0)
		{
			changes.append(QJsonObject{{"change_id", change.id}, {"what", QTextDocumentFragment::fromHtml(change.text).toPlainText().left(MAX_CHANGE_TEXT)}, {"state", change.state}});
		}
	}
	object["changes"] = changes;
	if (isTemporary())
	{
		object["not_in_pack"] = true;
	}
	const ExerciseList::Node* pCurrent = _list.find(_current);
	if (pCurrent && !pCurrent->bFolder && ExerciseList::isScore(*pCurrent))
	{
		object["in_my_scores"] = true;
	}
	object["exercise_pack"] = QJsonObject{{"file", _listPath}, {"not_saved_in_file", _bListModified}};
	return object;
}

QJsonObject Exercises::getScoreSummary() const
{
	const Score& score = _player.getScore();
	std::map<QString, int> counts;
	for (const Score::Note& note : score.getNotes())
	{
		QString name = note.padType==Pad::UNKNOWN ? QString("not on the drum kit (ignored)") : Pad::DICT_NAMES[note.padType];
		if (note.hiHat!=Score::HIHAT_ANY)
		{
			name += " "+ScoreMatcher::getHiHatName(note.hiHat).toLower();
		}
		if (note.sound!=DrumSound::NORMAL)
		{
			name += " "+DrumSound::getKey(note.sound, note.padType);
		}
		++counts[name];
	}
	QJsonObject notes;
	for (const auto& count : counts)
	{
		notes[count.first] = count.second;
	}
	const double seconds = score.getDuration(_pWidget->getTempo());
	return QJsonObject{{"title", score.title}, {"instructions", score.instructions}, {"tempo", _pWidget->getTempo()}, {"times", _pWidget->getRepeatCount()}, {"measures", score.getMeasureCount()},
			{"seconds_each_time", round1(seconds)}, {"notes_each_time", notes}};
}

QJsonObject Exercises::getResult(const ExerciseTake& take, const Slot& slot, int buffer, bool bDetails) const
{
	std::vector<QPoint> pedal;
	const std::vector<ScoreMatcher::Hit>& hits = take.play(_environment.getKit(), slot, buffer, &pedal);
	const ScoreMatcher::Report& report = take.compare(hits);
	QJsonObject object{{"exercise", take.score.title}, {"tempo", take.tempo}, {"notes", report.all.count}, {"right", report.all.right}, {"percent", qRound(report.getPercent())},
		{"extra_hits", int(report.extraHits.size())}, {"on_a_rest", int(report.restHits.size())}, {"force_checked", take.force.bChecked},
		{"ghost_limit", take.force.ghostLimit}, {"accent_percent", take.force.accentPercent}, {"precise_timing", take.bPrecise}, {"hihat_pedal_notes_counted", !take.bNoPedal}, {"hihat_state_checked", !take.bNoControl}, {"two_crashes_together_on_hihat_and_crash", report.bOneCrash}};
	if (report.saturatedCount>0)
	{
		object["accents_not_checked"] = report.saturatedCount; // See the help of get_result
	}
	for (int status=ScoreMatcher::WRONG_HIHAT; status<ScoreMatcher::STATUS_COUNT; ++status)
	{
		object[ScoreMatcher::getStatusKey(ScoreMatcher::Status(status)).replace(' ', '_')] = report.counts[status];
	}

	if (!report.missingSounds.empty())
	{
		QJsonArray missing;
		for (const DrumSound::Type sound : report.missingSounds) {missing.append(DrumSound::getKey(sound, Pad::UNKNOWN));}
		object["sounds_not_in_the_triggers"] = missing;
	}

	if (hits.empty())
	{
		object["note"] = "The drum kit has sent nothing during the exercise: nobody has played, or the midi device is not the right one (see get_state).";
		return object;
	}

	QJsonObject pads;
	for (const auto& pad : report.pads)
	{
		pads[Pad::DICT_NAMES[pad.first]] = QJsonObject{{"notes", pad.second.count}, {"right", pad.second.right}, {"average_ms", round1(pad.second.average)}, {"deviation_ms", round1(pad.second.deviation)}};
	}
	object["pads"] = pads;

	// Positions of the pedal for each expected state, times and strengths of the flams
	std::map<QString, std::vector<double>> positions;
	std::vector<double> flamTimes, flamRatios;
	QJsonArray errors;
	const std::vector<Score::Note>& notes = take.score.getNotes();
	for (size_t i=0; i<report.notes.size(); ++i)
	{
		const ScoreMatcher::Result& result = report.notes[i];
		const ScoreMatcher::Expected& expected = take.expected[i];
		const ScoreMatcher::Hit* pHit = result.hit>=0 ? &hits[result.hit] : nullptr;
		const bool bHiHat = expected.padType==Pad::HIHAT && expected.hiHat!=Score::HIHAT_ANY;
		if (bHiHat && pHit && getPedalPosition(pedal, pHit->time)>=0)
		{
			positions[ScoreMatcher::getHiHatName(expected.hiHat).toLower()].push_back(getPedalPosition(pedal, pHit->time));
		}
		if (expected.bGrace && pHit && i+1<report.notes.size() && report.notes[i+1].hit>=0 && take.expected[i+1].padType==expected.padType)
		{
			const ScoreMatcher::Hit& second = hits[report.notes[i+1].hit];
			flamTimes.push_back(second.time-pHit->time);
			flamRatios.push_back(double(second.velocity)/std::max(1, pHit->velocity)*10); // One more digit
		}
		if (!bDetails || result.status==ScoreMatcher::PENDING || result.status==ScoreMatcher::RIGHT || errors.size()>=MAX_ERRORS)
		{
			continue;
		}

		const Score::Note& note = notes[i%notes.size()];
		const int measure = take.score.findMeasure(note.moment);
		QJsonObject error{{"time_number", int(i/notes.size())+1}, {"measure", measure+1}, {"beat", round1(getBeat(take.score.getMeasures()[measure], note.moment))},
				{"expected", Pad::DICT_NAMES[expected.padType]}, {"problem", ScoreMatcher::getStatusKey(result.status)}, {"note", int(i%notes.size())}};
		if (expected.hiHat!=Score::HIHAT_ANY)
		{
			error["expected_state"] = ScoreMatcher::getHiHatName(expected.hiHat).toLower();
		}
		if (pHit && (expected.sound!=DrumSound::NORMAL || result.status==ScoreMatcher::WRONG_SOUND) && pHit->padType==ScoreMatcher::getInstrument(expected.padType))
		{
			error["expected_sound"] = DrumSound::getKey(expected.sound, expected.padType);
			error["played_sound"] = DrumSound::getKey(pHit->sound, pHit->padType);
		}
		if (pHit)
		{
			error["late_ms"] = round1(result.difference);
			error["velocity"] = pHit->velocity;
			if (pHit->padType!=expected.padType)
			{
				error["played"] = Pad::DICT_NAMES[pHit->padType];
			}
			if (pHit->hiHat!=Score::HIHAT_ANY)
			{
				error["played_state"] = ScoreMatcher::getHiHatName(pHit->hiHat).toLower();
			}
		}
		if (bHiHat)
		{
			QJsonArray positionsAround;
			for (int offset : PEDAL_TIMES)
			{
				const int pedalPosition = getPedalPosition(pedal, (pHit ? pHit->time : int(expected.time))+offset);
				if (pedalPosition>=0) // Known only after the first movement
				{
					positionsAround.append(QJsonObject{{"ms", offset}, {"position", pedalPosition}});
				}
			}
			if (!positionsAround.isEmpty())
			{
				error["pedal_around_hit"] = positionsAround;
			}
		}
		errors.append(error);
	}
	QJsonObject pedalObject;
	for (const auto& position : positions)
	{
		pedalObject[position.first] = getSpread(position.second);
	}
	if (!pedalObject.isEmpty())
	{
		object["pedal_at_hits"] = pedalObject;
	}
	if (!flamTimes.empty())
	{
		QJsonObject ratios = getSpread(flamRatios);
		for (const char* pKey : {"min", "median", "max"})
		{
			ratios[pKey] = std::round(ratios[pKey].toDouble()*10)/100;
		}
		object["flams"] = QJsonObject{{"ms_between_hits", getSpread(flamTimes)}, {"second_velocity_ratio", ratios}};
	}
	if (bDetails)
	{
		object["errors"] = errors;
		QJsonArray extraHits;
		for (int hit : report.extraHits)
		{
			if (extraHits.size()<MAX_ERRORS)
			{
				extraHits.append(QJsonObject{{"pad", Pad::DICT_NAMES[hits[hit].padType]}, {"velocity", hits[hit].velocity}, {"measure_position", take.getMeasurePosition(hits[hit].time)},
						{"removed", hits[hit].ignoreReason!=0}, {"on_a_rest", std::find(report.restHits.begin(), report.restHits.end(), hit)!=report.restHits.end()}});
			}
		}
		object["extra_hit_list"] = extraHits;
	}
	return object;
}

void Exercises::addTools()
{
	const QString CHANGES = "Values by key, see list_settings. For example {\"hihat.position.threshold\": 40}";

	_server.addTool("show_score", "Shows a drum score to the user, only to look at it or to try it: it is not added to a list, its results are not recorded, and it disappears when another exercise is opened. "
		"Only the notes are required, written as for show_exercise. The user can add it to My Scores with a button, and so can you: add_shown in edit_exercise_pack. "
		"Use show_exercise for something to work on.",
		createSchema(QJsonObject
		{
			{"lilypond", QJsonObject{{"type", "string"}, {"description", "Notes in drummode, or a complete LilyPond file"}}},
			{"title", QJsonObject{{"type", "string"}}},
			{"text", QJsonObject{{"type", "string"}, {"description", "Under the title, in the language of the user"}}},
			{"tempo", QJsonObject{{"type", "integer"}, {"minimum", int(ExercisePlayer::MIN_TEMPO)}, {"maximum", int(ExercisePlayer::MAX_TEMPO)}, {"description", "Quarter notes per minute, 90 by default"}}},
			{"time_signature", QJsonObject{{"type", "string"}, {"description", "4/4 by default"}}}
		}, {"lilypond"}), false,
		[this](const QJsonObject& arguments, const McpServer::Reply& reply)
		{
			QJsonObject texts = arguments;
			texts["tempo"] = arguments["tempo"].toInt(DEFAULT_TEMPO);
			texts["instructions"] = arguments["text"];
			texts.remove("times");
			texts.remove("folder");
			drawForAssistant(texts, true, reply);
		});

	_server.addTool("show_exercise", "Draws a drum score in eProDrums, and adds it to My Scores (my_scores in list_exercises; the exercise pack does not change): something to work on. See show_score only to show some notes. The user plays it with a metronome, after one measure of count which is added: do not write it. "
		"Give only the notes in the LilyPond drummode language, for example \"hhc8 hhc hhc hho | << { hhc4 hhc } \\\\ { bd4 sn } >>\". "
		"Drums: bd (right foot), bda (left foot, only with a double pedal), sn, hhc (closed), hhho (half-open), hho (open), hhp (pedal), tomh, tomml, tomfl (toms 1, 2 and 3), cymc (crash, or right crash), cymca (left crash, only if the two crashes are used), cymr (ride). "
		"Other sounds, checked if the triggers of the user have them (see get_kit): \\rimshot sn, ss (cross-stick), rb (bell of the ride), cyms (splash), cymch (China). "
		"Flam: \\acciaccatura sn8 sn4. Double stroke, one slash on the stem: sn16:32 (or sn8:16, sn4:8), two hits are expected; with more slashes it is a free roll, one hit. Ghost note, on any drum: \\ghost sn (the velocity of the hit must be under exercises.ghost_limit, 64 by default). Accent: sn-> (louder than the notes without accent around it on the same drum, at least by exercises.accent_percent, 20 % by default). The user can disable these two checks: exercises.check_force. A hit where nothing is written is an error. Repeat: \\repeat volta 2 { ... } draws repeat bars, with \\alternative for the endings; \\repeat unfold 4 { ... } writes everything. The time signature and the tempo can change (\\time 7/4, \\tempo 4 = 90). One page, no Scheme code (#), no \\include. "
		"The answer contains the notes that were understood: check them. An exercise of 20 to 60 seconds is enough.",
		createSchema(QJsonObject
		{
			{"title", QJsonObject{{"type", "string"}}},
			{"instructions", QJsonObject{{"type", "string"}, {"description", "What the user must do and why, in the language of the user, in one or two sentences"}}},
			{"lilypond", QJsonObject{{"type", "string"}, {"description", "Notes in drummode, or a complete LilyPond file"}}},
			{"tempo", QJsonObject{{"type", "integer"}, {"minimum", int(ExercisePlayer::MIN_TEMPO)}, {"maximum", int(ExercisePlayer::MAX_TEMPO)}, {"description", "Quarter notes per minute"}}},
			{"time_signature", QJsonObject{{"type", "string"}, {"description", "4/4 by default"}}},
			{"times", QJsonObject{{"type", "integer"}, {"minimum", 1}, {"maximum", MAX_REPEATS}, {"description", "How many times the score is played, 1 by default"}}},
			{"folder", QJsonObject{{"type", "integer"}, {"description", "Id of a folder in list_exercises: 0 for the first level of the pack, 1 for the one of My Scores. The folder \"Assistant\" of My Scores by default"}}}
		}, {"title", "instructions", "lilypond", "tempo"}), false,
		[this](const QJsonObject& arguments, const McpServer::Reply& reply) {drawForAssistant(arguments, false, reply);});

	_server.addTool("get_result", "Result of the last exercise with the current settings: right notes, timing (positive: late), and errors with the positions of the pedal around the hit. "
		"\"report\" is what the user sees under the score: goal, bars with the errors, advice. See play_exercise to work on some bars only, and get_statistics for the other attempts.",
		createSchema(QJsonObject{{"details", QJsonObject{{"type", "boolean"}, {"description", "List of the errors, true by default"}}}}), true,
		[this](const QJsonObject& arguments, const McpServer::Reply& reply)
		{
			const Slot::Ptr pSlot = _environment.getSlot();
			if (_player.isPlaying())
			{
				reply(QJsonObject(), "The user is playing: wait until the exercise is finished.");
			}
			else if (_player.getTake().isEmpty() || !pSlot)
			{
				reply(QJsonObject(), _player.isEngineRunning() ? "The exercise is not played yet: use play_exercise when the user is ready, or ask them to click on \"Play the Exercise\" in the Exercises tab."
						: "The exercise is not played yet, and the drum kit is not started: use start_drum_kit, then play_exercise when the user is ready.");
			}
			else
			{
				QJsonObject result = getResult(_player.getTake(), *pSlot, _environment.getBuffer(), arguments["details"].toBool(true));
				if (_player.getState()==ExercisePlayer::FINISHED)
				{
					result["report"] = toJson(getReport());
				}
				reply(result, QString());
			}
		});

	_server.addTool("try_settings", "Plays the hits of the last exercise again with other settings. Nothing is changed in eProDrums. Gives the result before and after. "
		"With scan_key and scan_values, also gives the right notes for each value of this setting: use it to find the middle of the values that work.",
		createSchema(QJsonObject{{"changes", QJsonObject{{"type", "object"}, {"description", CHANGES}}},
			{"scan_key", QJsonObject{{"type", "string"}, {"description", "Setting to try with several values, in addition to the changes"}}},
			{"scan_values", QJsonObject{{"type", "array"}, {"items", QJsonObject{{"type", "integer"}}}, {"description", "50 values at most"}}},
			{"details", QJsonObject{{"type", "boolean"}, {"description", "List of the errors that are left, false by default"}}}}), true,
		[this](const QJsonObject& arguments, const McpServer::Reply& reply) {trySettings(arguments, reply);});
}

/// @param bTemporary See isTemporary()
void Exercises::drawForAssistant(const QJsonObject& arguments, bool bTemporary, const McpServer::Reply& reply)
{
	const auto refuse = [&reply](const QString& error) {reply(QJsonObject(), error);};
	const QString source = Lilypond::removeSettings(arguments["lilypond"].toString()).trimmed();
	const QString program = Score::findProgram(source);
	const int tempo = arguments["tempo"].toInt();
	const int repeatCount = arguments["times"].toInt(1);
	const QRegularExpressionMatch signature = QRegularExpression("^(\\d{1,2})/(2|4|8|16)$").match(arguments["time_signature"].toString("4/4"));
	if (source.isEmpty())
	{
		refuse("The argument \"lilypond\" is empty.");
	}
	else if (!program.isEmpty())
	{
		refuse("Only music is accepted, without Scheme code and without other files. Remove: "+program);
	}
	else if (tempo<ExercisePlayer::MIN_TEMPO || tempo>ExercisePlayer::MAX_TEMPO)
	{
		refuse(QString("The tempo must be from %1 to %2.").arg(int(ExercisePlayer::MIN_TEMPO)).arg(int(ExercisePlayer::MAX_TEMPO)));
	}
	else if (repeatCount<1 || repeatCount>MAX_REPEATS)
	{
		refuse(QString("\"times\" must be from 1 to %1.").arg(MAX_REPEATS));
	}
	else if (!signature.hasMatch() || signature.captured(1).toInt()==0)
	{
		refuse("The time signature must be written like 4/4 or 6/8.");
	}
	else if (arguments.contains("folder") && !isFolder(arguments["folder"].toInt(-1)))
	{
		refuse("This folder does not exist: see list_exercises.");
	}
	else if (_player.isPlaying())
	{
		refuse("The user is playing an exercise: wait until it is finished.");
	}
	else if (isDrawing())
	{
		refuse("Another score is being drawn: try again in a few seconds.");
	}
	else if (_lilypond.getProgram().isEmpty())
	{
		refuse("LilyPond is not on this computer. eProDrums has just offered to download it: ask the user to accept, then call this tool again.");
		QTimer::singleShot(0, this, [this]() {findLilypond();});
	}
	else
	{
		draw(Score::complete(source, tempo, signature.captured(1).toInt(), signature.captured(2).toInt()), arguments["title"].toString().left(MAX_TEXT), arguments["instructions"].toString().left(MAX_TEXT),
			QString(), tempo, repeatCount, Target{bTemporary ? NO_FOLDER : arguments["folder"].toInt(ASSISTANT_FOLDER), ExerciseList::END, ExerciseList::ROOT, QString(), QString()}, [this, reply, bTemporary](const QString& error)
		{
			if (!error.isEmpty())
			{
				reply(QJsonObject(), "The score can't be shown:\n"+error);
				return;
			}
			QJsonObject result = getScoreSummary();
			result["last_event"] = _server.getLastEvent();
			result["next"] = _player.isEngineRunning() ? "Tell the user what to play. When they are ready, use play_exercise, or they click on \"Play the Exercise\". Then use wait_for with exercise_finished and this last_event."
					: "The drum kit is not started: use start_drum_kit first. Tell the user what to play, then use play_exercise when they are ready.";
			const double minutes = result["seconds_each_time"].toDouble()*result["times"].toInt()/60;
			if (minutes>MAX_DURATION)
			{
				result["warning"] = QString("This exercise is very long: %1 minutes.").arg(qRound(minutes));
			}
			if (bTemporary)
			{
				result["not_in_pack"] = true;
			}
			reply(result, QString());
		});
	}
}

void Exercises::trySettings(const QJsonObject& arguments, const McpServer::Reply& reply)
{
	const Slot::Ptr pSlot = _environment.getSlot();
	if (!pSlot || _player.isPlaying())
	{
		reply(QJsonObject(), pSlot ? "The user is playing: wait until the exercise is finished." : "No slot is selected.");
		return;
	}
	const ExerciseTake& take = _player.getTake();
	if (take.isEmpty())
	{
		reply(QJsonObject(), "No exercise is played yet: see show_exercise.");
		return;
	}

	QString error;
	const QJsonObject changes = arguments["changes"].toObject();
	SettingsProposal proposal = SettingsProposal::create(pSlot, changes, error);

	// One setting with several values
	QJsonArray scan;
	const QString scanKey = arguments["scan_key"].toString();
	const QJsonArray scanValues = arguments["scan_values"].toArray();
	if (error.isEmpty() && scanValues.size()>MAX_SCAN)
	{
		error = QString("scan_values: %1 values at most.").arg(MAX_SCAN);
	}
	for (const QJsonValue& value : scanValues)
	{
		if (error.isEmpty())
		{
			QJsonObject values = changes;
			values[scanKey] = value;
			const SettingsProposal scanProposal = SettingsProposal::create(pSlot, values, error);
			const ScoreMatcher::Report& report = take.compare(take.play(_environment.getKit(), *scanProposal.createSlot(), _environment.getBuffer()));
			scan.append(QJsonObject{{"value", value}, {"right", report.all.right}, {"extra_hits", int(report.extraHits.size())}});
		}
	}
	if (error.isEmpty() && proposal.changes.empty() && scan.isEmpty())
	{
		error = "The settings already have these values.";
	}
	if (!error.isEmpty())
	{
		reply(QJsonObject(), error);
		return;
	}
	proposal.compare(take, _environment.getKit(), _environment.getBuffer());
	QJsonObject result;
	if (proposal.count>0)
	{
		result = QJsonObject{{"notes", proposal.count}, {"right_before", proposal.rightBefore}, {"right_after", proposal.rightAfter}};
	}
	if (!scan.isEmpty())
	{
		result["scan"] = scan;
	}
	if (arguments["details"].toBool(false))
	{
		result["result"] = getResult(take, *proposal.createSlot(), _environment.getBuffer(), true);
	}
	reply(result, QString());
}
