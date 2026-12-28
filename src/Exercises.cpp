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
#include "DrumKitMidiMap.h"
#include "ExercisesWidget.h"
#include "LilypondDlg.h"
#include "MidiEngine.h"
#include "Pad.h"
#include "ScoreView.h"

#include <QtCore/QDir>
#include <QtCore/QFileInfo>
#include <QtCore/QJsonArray>
#include <QtCore/QJsonDocument>
#include <QtCore/QRegularExpression>
#include <QtCore/QSaveFile>
#include <QtCore/QSettings>
#include <QtCore/QStringDecoder>
#include <QtCore/QTimer>
#include <QtPrintSupport/QPrintDialog>
#include <QtPrintSupport/QPrinter>
#include <QtGui/QTextDocumentFragment>
#include <QtWidgets/QApplication>
#include <QtWidgets/QCheckBox>
#include <QtWidgets/QFileDialog>
#include <QtWidgets/QMessageBox>
#include <QtWidgets/QPushButton>

#include <algorithm>
#include <cmath>

namespace
{
	const char* const PROVIDED_DIR(":/lilypond/exercises");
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
	const qint64 MAX_FILE_SIZE(100*1024*1024);
	const size_t MAX_ITEMS(60);
	const int MAX_ERRORS(150);			// Sent to the assistant
	const int MAX_TEXT(2000);
	const int MAX_SCAN(50);
	const int MAX_REPEATS(99);
	const int MAX_DURATION(30);			// Minutes
	const int PEDAL_TIMES[] = {-100, -50, -25, 0, 25, 50, 100}; // ms around a hit

	double round1(double value) {return std::round(value*10)/10;}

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

}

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
	_port(McpServer::DEFAULT_PORT),
	_pWidget(new ExercisesWidget(&_player, pParent)),
	_pView(new ScoreView(&_player, pParent)),
	_pParent(pParent),
	_providedCount(0),
	_current(-1),
	_lastChangeId(0),
	_bDialog(false),
	_bPlaying(false)
{
	_lilypond.setProgram(_environment.pSettings->value(KEY_PROGRAM).toString());
	for (const QString& path : getProvidedFiles())
	{
		QFile file(path);
		if (file.open(QIODevice::ReadOnly))
		{
			_items.push_back(Item{path, QJsonDocument::fromJson(file.readAll()).object()["title"].toString(), Score(), ExerciseTake(), 1});
		}
	}
	_providedCount = int(_items.size());
	updateList();

	connect(_pWidget, &ExercisesWidget::signalExerciseChosen, this, &Exercises::select);
	connect(_pWidget, &ExercisesWidget::signalOpen, this, &Exercises::openDialog);
	connect(_pWidget, &ExercisesWidget::signalPrint, this, &Exercises::print);
	connect(_pWidget, &ExercisesWidget::signalSave, this, &Exercises::saveDialog);
	connect(_pWidget, &ExercisesWidget::signalPlay, this, &Exercises::play);
	connect(_pWidget, &ExercisesWidget::signalFindSettings, this, &Exercises::findHiHat);
	connect(_pWidget, &ExercisesWidget::signalProposal, this, &Exercises::answerProposal);
	connect(_pWidget, &ExercisesWidget::signalAssistant, this, [this](bool state)
	{
		enableServer(state, true);
		_environment.pSettings->setValue(KEY_ASSISTANT, _server.isRunning());
	});
	connect(_pWidget, &ExercisesWidget::signalAssistantDirect, this, [this](bool state) {_environment.pSettings->setValue(KEY_DIRECT, state);});
	_pWidget->setAssistantDirect(isDirect());
	connect(_pWidget, &ExercisesWidget::signalLiveColors, this, [this](bool state)
	{
		_environment.pSettings->setValue(KEY_COLORS, state);
		_pView->setLiveColors(state);
	});
	const bool bColors = _environment.pSettings->value(KEY_COLORS, true).toBool();
	_pWidget->setLiveColors(bColors);
	_pView->setLiveColors(bColors);
	connect(&_player, &ExercisePlayer::signalStateChanged, this, &Exercises::onStateChanged);

	addTools();
}

Exercises::~Exercises()
{
	_player.disconnect(this);
	_player.disconnect(_pWidget);
	_player.disconnect(_pView);
}

QStringList Exercises::getProvidedFiles()
{
	QStringList files;
	const QDir dir(PROVIDED_DIR);
	for (const QString& name : dir.entryList({QString("*.")+EXTENSION}, QDir::Files, QDir::Name))
	{
		files << dir.filePath(name);
	}
	return files;
}

bool Exercises::isExerciseFile(const QString& path)
{
	const QString suffix = QFileInfo(path).suffix().toLower();
	return suffix=="ly" || suffix==EXTENSION;
}

void Exercises::updateList()
{
	_pWidget->setExercises(getNames(), _providedCount);
	_pWidget->setCurrentExercise(_current);
}

void Exercises::select(int index)
{
	if (index<0 || index>=int(_items.size()) || _player.isPlaying())
	{
		return;
	}
	Item& rItem = _items[index];
	if (!rItem.path.isEmpty())
	{
		QFile file(rItem.path);
		const QString& error = file.open(QIODevice::ReadOnly) ? rItem.score.fromJson(QJsonDocument::fromJson(file.readAll()).object()) : file.errorString();
		if (!error.isEmpty())
		{
			QMessageBox::critical(_pParent, tr("Exercises"), error);
			_pWidget->setCurrentExercise(_current);
			return;
		}
		rItem.path.clear();
	}

	_current = index;
	_pWidget->setCurrentExercise(index);
	_pWidget->setRepeatCount(rItem.repeatCount);
	removeHiHatProposal();
	if (rItem.take.isEmpty())
	{
		_player.setScore(rItem.score);
	}
	else
	{
		const Slot::Ptr pSlot = _environment.getSlot();
		_player.setTake(rItem.take, pSlot ? rItem.take.play(_environment.getKit(), *pSlot, _environment.getBuffer()) : std::vector<ScoreMatcher::Hit>());
	}
	emit signalShown();
}

void Exercises::add(const Item& item)
{
	if (_items.size()>=MAX_ITEMS)
	{
		_items.erase(_items.begin()+_providedCount); // The oldest one
	}
	_items.push_back(item);
	_current = -1;
	updateList();
	select(int(_items.size())-1);
}

void Exercises::refresh()
{
	const Slot::Ptr pSlot = _environment.getSlot();
	if (_player.getState()==ExercisePlayer::FINISHED && pSlot)
	{
		const ExerciseTake take = _player.getTake();
		_player.setTake(take, take.play(_environment.getKit(), *pSlot, _environment.getBuffer()));
	}
}

void Exercises::readTexts(Score& rScore)
{
	const auto find = [&rScore](const char* pattern) {return QRegularExpression(pattern, QRegularExpression::MultilineOption).match(rScore.source).captured(1).trimmed();};
	rScore.title = find("^%+\\s*title:(.*)$");
	rScore.instructions = find("^%+\\s*instructions:(.*)$");
	if (rScore.title.isEmpty())
	{
		rScore.title = find("^[^%\\n]*\\btitle\\s*=\\s*\"([^\"]*)\"");
		const QString composer = find("^[^%\\n]*\\bcomposer\\s*=\\s*\"([^\"]*)\"");
		if (!rScore.title.isEmpty() && !composer.isEmpty())
		{
			rScore.title = composer+" - "+rScore.title;
		}
	}
}

bool Exercises::findLilypond()
{
	if (!_lilypond.getProgram().isEmpty())
	{
		return true;
	}
	if (_bDialog)
	{
		return false;
	}
	_bDialog = true;
	LilypondDlg dialog(_pParent);
	if (dialog.exec()==QDialog::Accepted)
	{
		_environment.pSettings->setValue(KEY_PROGRAM, dialog.getProgram());
		_lilypond.setProgram(dialog.getProgram());
	}
	_bDialog = false;
	return !_lilypond.getProgram().isEmpty();
}

void Exercises::draw(const QString& source, const QString& title, const QString& instructions, const QString& includeDir, int tempo, int repeatCount, const Callback& callback)
{
	Score texts;
	texts.source = source;
	readTexts(texts);
	if (!instructions.isEmpty())
	{
		texts.instructions = instructions;
	}
	if (texts.title.isEmpty() || !instructions.isEmpty())
	{
		texts.title = title;
	}
	_pWidget->setProgress(tr("LilyPond draws the score..."));
	_lilypond.draw(source, texts.title, texts.instructions, includeDir, [this, tempo, repeatCount, callback](const Score& score, const QString& error)
	{
		_pWidget->setProgress(QString());
		if (!error.isEmpty())
		{
			callback(error);
			return;
		}
		if (_player.isPlaying())
		{
			callback(tr("Another exercise is being played."));
			return;
		}
		add(Item{QString(), score.title, score, ExerciseTake(), repeatCount});
		if (tempo>0)
		{
			_pWidget->setTempo(tempo);
		}
		callback(QString());
	});
}

void Exercises::openDialog()
{
	const QString& path = QFileDialog::getOpenFileName(_pParent, tr("Open an exercise"), _environment.pSettings->value(KEY_DIR).toString(),
			tr("Exercises (*.ly *.%1);;LilyPond scores (*.ly);;Saved results (*.%1)").arg(EXTENSION));
	if (!path.isEmpty())
	{
		open(path);
	}
}

void Exercises::open(const QString& path)
{
	const auto showError = [this](const QString& error) {QMessageBox::critical(_pParent, tr("Open an exercise"), error);};
	if (_player.isPlaying())
	{
		_player.stop();
	}
	QFile file(path);
	if (!file.open(QIODevice::ReadOnly) || file.size()>MAX_FILE_SIZE)
	{
		showError(file.isOpen() ? tr("This file is too big.") : file.errorString());
		return;
	}
	const QFileInfo info(path);
	const QByteArray data = file.readAll();
	_environment.pSettings->setValue(KEY_DIR, info.absolutePath());

	if (info.suffix().toLower()==EXTENSION)
	{
		Item item{QString(), info.completeBaseName(), Score(), ExerciseTake(), 1};
		const QString& error = item.take.fromJson(QJsonDocument::fromJson(data).object());
		if (!error.isEmpty())
		{
			showError(error);
			return;
		}
		item.score = item.take.score;
		add(item);
		return;
	}

	QStringDecoder decoder(QStringDecoder::Utf8);
	QString source = decoder(data);
	if (decoder.hasError())
	{
		source = QString::fromLatin1(data);
	}
	const QString& program = Score::findProgram(source);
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
			return;
		}
		if (pCheckBox->isChecked())
		{
			_environment.pSettings->setValue(KEY_TRUST, true);
		}
	}
	if (findLilypond())
	{
		draw(Score::complete(source, _pWidget->getTempo(), 4, 4), info.completeBaseName(), QString(), info.absolutePath(), 0, 1, [showError](const QString& error)
		{
			if (!error.isEmpty())
			{
				showError(error);
			}
		});
	}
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

std::vector<std::pair<QString, QByteArray>> Exercises::getResults() const
{
	std::vector<std::pair<QString, QByteArray>> results;
	for (const Item& item : _items)
	{
		if (!item.take.isEmpty())
		{
			results.push_back(std::make_pair(item.take.score.title, toData(item.take)));
		}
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
	for (const Item& item : _items)
	{
		names << item.name;
	}
	return names;
}

void Exercises::play(int tempo, int repeatCount)
{
	if (_current>=0)
	{
		_items[_current].repeatCount = repeatCount;
	}
	removeHiHatProposal();
	_player.setMetronomeDelay(_environment.getMetronomeDelay());
	_player.start(tempo, repeatCount);
	emit signalShown();
}

void Exercises::onStateChanged()
{
	updateProposal();
	if (_player.getState()==ExercisePlayer::FINISHED && _current>=0)
	{
		_items[_current].take = _player.getTake();
	}

	const bool bFinished = _bPlaying && !_player.isPlaying();
	_bPlaying = _player.isPlaying();
	if (bFinished)
	{
		const bool bHits = _player.getState()==ExercisePlayer::FINISHED;
		QJsonObject data{{"exercise", _player.getScore().title}, {"hits_compared", bHits}};
		if (bHits)
		{
			const ScoreMatcher::Report& report = _player.getReport();
			data["right"] = report.all.right;
			data["notes"] = report.all.count;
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
		_pWidget->hideProposal();
		return;
	}
	_pWidget->showProposal(count>1 ? tr("%1 (1 of %2)").arg(pFirst->title).arg(count) : pFirst->title, pFirst->text, bAnswered);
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
		QMessageBox::critical(_pParent, tr("Connect an assistant"), error);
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

void Exercises::enableServer(bool bEnabled, bool bShowError)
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
	_pWidget->setAssistant(_server.isRunning(), _server.isRunning() ? _server.getAddress() : QString());
	if (bShowError && !error.isEmpty())
	{
		QMessageBox::critical(_pParent, tr("Connect an assistant"), tr("The port %1 can't be used, maybe by another eProDrums: %2").arg(_port).arg(error));
	}
}

QJsonObject Exercises::getState() const
{
	static const char* const STATES[] = {"no exercise", "ready, not played", "playing", "playing", "finished"};
	QJsonObject object;
	object["exercise_state"] = STATES[_player.getState()];
	if (_player.getState()!=ExercisePlayer::EMPTY)
	{
		object["exercise"] = _player.getScore().title;
		object["tempo"] = _pWidget->getTempo();
		object["times"] = _pWidget->getRepeatCount();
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
		++counts[name];
	}
	QJsonObject notes;
	for (const auto& count : counts)
	{
		notes[count.first] = count.second;
	}
	const double seconds = score.getMeasureCount()*score.getMeasureLength()*4*60/_pWidget->getTempo();
	return QJsonObject{{"title", score.title}, {"instructions", score.instructions}, {"tempo", _pWidget->getTempo()}, {"times", _pWidget->getRepeatCount()}, {"measures", score.getMeasureCount()},
			{"seconds_each_time", round1(seconds)}, {"notes_each_time", notes}};
}

QJsonObject Exercises::getResult(const ExerciseTake& take, const Slot& slot, int buffer, bool bDetails) const
{
	std::vector<QPoint> pedal;
	const std::vector<ScoreMatcher::Hit>& hits = take.play(_environment.getKit(), slot, buffer, &pedal);
	const ScoreMatcher::Report& report = take.compare(hits);
	QJsonObject object{{"exercise", take.score.title}, {"tempo", take.tempo}, {"notes", report.all.count}, {"right", report.all.right}, {"extra_hits", int(report.extraHits.size())}};
	for (int status=ScoreMatcher::WRONG_HIHAT; status<ScoreMatcher::STATUS_COUNT; ++status)
	{
		object[ScoreMatcher::getStatusKey(ScoreMatcher::Status(status)).replace(' ', '_')] = report.counts[status];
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
		const double position = (take.score.getOffset()+note.moment)/take.score.getMeasureLength();
		QJsonObject error{{"time_number", int(i/notes.size())+1}, {"measure", int(position+1e-6)+1}, {"beat", round1((position-std::floor(position+1e-6))*take.score.getBeatCount()+1)},
				{"expected", Pad::DICT_NAMES[expected.padType]}, {"problem", ScoreMatcher::getStatusKey(result.status)}};
		if (expected.hiHat!=Score::HIHAT_ANY)
		{
			error["expected_state"] = ScoreMatcher::getHiHatName(expected.hiHat).toLower();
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
				const double measure = (hits[hit].time-take.begin)/(take.score.getMeasureLength()*4*60000/take.tempo);
				extraHits.append(QJsonObject{{"pad", Pad::DICT_NAMES[hits[hit].padType]}, {"velocity", hits[hit].velocity}, {"measure_position", std::round(measure*100)/100+1},
						{"removed", hits[hit].ignoreReason!=0}});
			}
		}
		object["extra_hit_list"] = extraHits;
	}
	return object;
}

void Exercises::addTools()
{
	const QString CHANGES = "Values by key, see list_settings. For example {\"hihat.position.threshold\": 40}";

	_server.addTool("show_exercise", "Draws a drum score in eProDrums. The user plays it with a metronome, after one measure of count which is added: do not write it. "
		"Give only the notes in the LilyPond drummode language, for example \"hhc8 hhc hhc hho | << { hhc4 hhc } \\\\ { bd4 sn } >>\". "
		"Drums: bd, sn, hhc (closed), hhho (half-open), hho (open), hhp (pedal), tomh, tomml, tomfl (toms 1, 2 and 3), cymc (crash, or right crash), cymca (left crash, only if the two crashes are used), cymr (ride). "
		"Flam: \\acciaccatura sn8 sn4. Ghost note, on any drum: \\ghost sn (the force of the hits is not checked). Repeat: \\repeat unfold 4 { ... }. Same time signature and tempo everywhere, one page, no Scheme code (#), no \\include. "
		"The answer contains the notes that were understood: check them. An exercise of 20 to 60 seconds is enough.",
		createSchema(QJsonObject
		{
			{"title", QJsonObject{{"type", "string"}}},
			{"instructions", QJsonObject{{"type", "string"}, {"description", "What the user must do and why, in the language of the user, in one or two sentences"}}},
			{"lilypond", QJsonObject{{"type", "string"}, {"description", "Notes in drummode, or a complete LilyPond file"}}},
			{"tempo", QJsonObject{{"type", "integer"}, {"minimum", int(ExercisePlayer::MIN_TEMPO)}, {"maximum", int(ExercisePlayer::MAX_TEMPO)}, {"description", "Quarter notes per minute"}}},
			{"time_signature", QJsonObject{{"type", "string"}, {"description", "4/4 by default"}}},
			{"times", QJsonObject{{"type", "integer"}, {"minimum", 1}, {"maximum", MAX_REPEATS}, {"description", "How many times the score is played, 1 by default"}}}
		}, {"title", "instructions", "lilypond", "tempo"}), false,
		[this](const QJsonObject& arguments, const McpServer::Reply& reply) {showExercise(arguments, reply);});

	_server.addTool("get_result", "Result of the last exercise with the current settings: right notes, timing (positive: late), and errors with the positions of the pedal around the hit.",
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
				reply(getResult(_player.getTake(), *pSlot, _environment.getBuffer(), arguments["details"].toBool(true)), QString());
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

void Exercises::showExercise(const QJsonObject& arguments, const McpServer::Reply& reply)
{
	const auto refuse = [&reply](const QString& error) {reply(QJsonObject(), error);};
	const QString source = arguments["lilypond"].toString().trimmed();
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
	else if (_player.isPlaying())
	{
		refuse("The user is playing an exercise: wait until it is finished.");
	}
	else if (_lilypond.isRunning())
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
			QString(), tempo, repeatCount, [this, reply](const QString& error)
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
