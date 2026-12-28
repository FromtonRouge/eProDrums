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
	const char* const KEY_PROGRAM("LilypondProgram");
	const char* const KEY_COLORS("ExerciseColors");
	const char* const KEY_ASSISTANT("ExerciseAssistant");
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

	QJsonObject createSchema(const QJsonObject& properties, const QStringList& required=QStringList())
	{
		QJsonObject schema{{"type", "object"}, {"properties", properties}};
		if (!required.isEmpty())
		{
			schema["required"] = QJsonArray::fromStringList(required);
		}
		return schema;
	}

	const char* const INSTRUCTIONS =
		"eProDrums converts the hits of an electronic drum kit for Rock Band and YARG. These tools help its user to check and to set the hi-hat, the flams, the crashes...: "
		"1. get_state and list_settings: what is set now. 2. show_exercise: a short drum score, written with LilyPond, which plays what must be checked. "
		"3. Ask the user to click on \"Play the Exercise\" and to tell you when it is finished: the tools can't start it. 4. get_result: each note of the score compared with the hit of the user. "
		"5. try_settings: the same hits converted with other settings, nothing is changed. Try several values, and prefer a value in the middle of the ones that work. "
		"6. propose_settings: the user sees the changes and accepts them or not; get_state gives the answer. "
		"Hi-hat: always closed under hihat.secured_position; always open above hihat.position.threshold if hihat.position.enabled; between them the speed, then the acceleration of the pedal "
		"open or close it if they are enabled, and without a clear movement the state does not change: a quick closing movement can close it while the pedal is still high. "
		"In the results, \"missing\" means that the drum kit sent nothing, and \"removed by eProDrums\" that a setting removed the hit. "
		"A note which is not right can come from the settings or from the user: do not change a setting for one isolated error, or if the pedal really was in the wrong position.";
}

Exercises::Exercises(const Environment& environment, Metronome* pMetronome, MidiEngine* pEngine, QWidget* pParent): QObject(pParent),
	_environment(environment),
	_player(pMetronome, pEngine),
	_pWidget(new ExercisesWidget(&_player, pParent)),
	_pView(new ScoreView(&_player, pParent)),
	_pParent(pParent),
	_providedCount(0),
	_current(-1),
	_bDialog(false)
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
	connect(_pWidget, &ExercisesWidget::signalSave, this, &Exercises::save);
	connect(_pWidget, &ExercisesWidget::signalPlay, this, &Exercises::play);
	connect(_pWidget, &ExercisesWidget::signalFindSettings, this, &Exercises::findHiHat);
	connect(_pWidget, &ExercisesWidget::signalProposal, this, &Exercises::answerProposal);
	connect(_pWidget, &ExercisesWidget::signalAssistant, this, [this](bool state) {startServer(state, true);});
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
	startServer(_environment.pSettings->value(KEY_ASSISTANT, false).toBool(), false);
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
	QStringList names;
	for (const Item& item : _items)
	{
		names << item.name;
	}
	_pWidget->setExercises(names, _providedCount);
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
	_pWidget->hideProposal();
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
	_pWidget->setProgress(tr("LilyPond draws the score..."));
	_lilypond.draw(source, includeDir, [this, title, instructions, tempo, repeatCount, callback](const Score& drawnScore, const QString& error)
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
		Score score = drawnScore;
		readTexts(score);
		if (!instructions.isEmpty())
		{
			score.instructions = instructions;
		}
		if (score.title.isEmpty() || !instructions.isEmpty())
		{
			score.title = title;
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

void Exercises::save()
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
	QSaveFile file(path);
	const QByteArray& data = QJsonDocument(_player.getTake().toJson()).toJson(QJsonDocument::Compact);
	if (!file.open(QIODevice::WriteOnly) || file.write(data)!=data.size() || !file.commit())
	{
		QMessageBox::critical(_pParent, tr("Save the result"), file.errorString());
		return;
	}
	_environment.pSettings->setValue(KEY_DIR, QFileInfo(path).absolutePath());
}

void Exercises::play(int tempo, int repeatCount)
{
	if (_current>=0)
	{
		_items[_current].repeatCount = repeatCount;
	}
	_pWidget->hideProposal();
	if (_proposalState=="waiting for the user")
	{
		_proposalState = "not answered";
	}
	_player.setMetronomeDelay(_environment.getMetronomeDelay());
	_player.start(tempo, repeatCount);
	emit signalShown();
}

void Exercises::onStateChanged()
{
	if (_player.getState()==ExercisePlayer::FINISHED && _current>=0)
	{
		_items[_current].take = _player.getTake();
	}
}

void Exercises::findHiHat()
{
	const Slot::Ptr pSlot = _environment.getSlot();
	if (!pSlot || _player.getState()!=ExercisePlayer::FINISHED)
	{
		return;
	}
	QApplication::setOverrideCursor(Qt::WaitCursor);
	SettingsProposal proposal = SettingsProposal::findHiHat(_player.getTake(), _environment.getKit(), pSlot, _environment.getBuffer());
	QApplication::restoreOverrideCursor();
	if (proposal.changes.empty())
	{
		_pWidget->hideProposal();
		QMessageBox::information(_pParent, tr("Find Hi-hat Settings"), proposal.rightBefore==proposal.count
				? tr("All the notes are right: there is nothing to change.")
				: tr("No other setting gives more right notes with these hits: the errors that are left come from the playing."));
		return;
	}
	propose(proposal, tr("Better hi-hat settings"));
}

void Exercises::propose(const SettingsProposal& proposal, const QString& title)
{
	_proposal = proposal;
	_pWidget->showProposal(proposal, title);
	emit signalProposed();
}

void Exercises::answerProposal(bool bAccepted)
{
	_pWidget->hideProposal();
	_proposalState = bAccepted ? "accepted" : "rejected";
	if (!bAccepted || !_proposal.pSlot)
	{
		return;
	}
	std::vector<std::pair<AnyProperty::Ptr, AnyProperty::Value>> changes;
	const SlotParameter::List& parameters = SlotParameter::getAll(*_proposal.pSlot);
	for (const SettingsProposal::Change& change : _proposal.changes)
	{
		const SlotParameter* pParameter = SlotParameter::find(parameters, change.key);
		AnyProperty::Value value;
		if (pParameter && pParameter->convert(change.after, value).isEmpty())
		{
			changes.push_back(std::make_pair(pParameter->pProperty, value));
		}
	}
	_environment.applySettings(_proposal.pSlot, changes);
}

void Exercises::startServer(bool bEnabled, bool bShowError)
{
	QString error;
	if (bEnabled)
	{
		error = _server.start();
	}
	else
	{
		_server.stop();
	}
	if (bShowError)
	{
		_environment.pSettings->setValue(KEY_ASSISTANT, bEnabled && error.isEmpty());
		if (!error.isEmpty())
		{
			QMessageBox::critical(_pParent, tr("Connect an assistant"), tr("The port %1 can't be used, maybe by another eProDrums: %2").arg(int(McpServer::DEFAULT_PORT)).arg(error));
		}
	}
	_pWidget->setAssistant(_server.isRunning(), _server.isRunning() ? _server.getAddress() : QString());
}

QJsonObject Exercises::getState() const
{
	static const char* const STATES[] = {"no exercise", "ready, not played", "playing", "playing", "finished"};
	QJsonObject object;
	object["drum_kit_started"] = _player.isEngineRunning();
	const Slot::Ptr pSlot = _environment.getSlot();
	object["slot"] = pSlot ? pSlot->getName() : QString();
	object["buffer_ms"] = _environment.getBuffer();
	object["exercise_state"] = STATES[_player.getState()];
	if (_player.getState()!=ExercisePlayer::EMPTY)
	{
		object["exercise"] = _player.getScore().title;
		object["tempo"] = _pWidget->getTempo();
		object["times"] = _pWidget->getRepeatCount();
	}
	if (!_proposalState.isEmpty())
	{
		object["last_proposal"] = _proposalState;
	}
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
	return QJsonObject{{"title", score.title}, {"tempo", _pWidget->getTempo()}, {"times", _pWidget->getRepeatCount()}, {"measures", score.getMeasureCount()},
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
				positionsAround.append(QJsonObject{{"ms", offset}, {"position", getPedalPosition(pedal, (pHit ? pHit->time : int(expected.time))+offset)}});
			}
			error["pedal_around_hit"] = positionsAround;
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
	_server.setInstructions(INSTRUCTIONS);
	const QString CHANGES = "Values by key, see list_settings. For example {\"hihat.position.threshold\": 40}";

	_server.addTool("get_state", "Drum kit started or not, selected slot (its name says the game), buffer, current exercise and its state (no exercise; ready, not played; playing; finished), and answer of the user to the last proposed settings (waiting for the user, accepted, rejected, not answered).", createSchema(QJsonObject()), true,
		[this](const QJsonObject&, const McpServer::Reply& reply) {reply(getState(), QString());});

	_server.addTool("list_settings", "Settings of the selected slot: key, meaning, value, and limits. Use the filter: the whole list is long. The positions of the hi-hat pedal go from 0 (closed) to 127 (open).",
		createSchema(QJsonObject{{"filter", QJsonObject{{"type", "string"}, {"description", "Only the keys which contain this text, for example \"hihat\", \"snare\", \"flam\" or \"chameleon\""}}}}), true,
		[this](const QJsonObject& arguments, const McpServer::Reply& reply)
		{
			const Slot::Ptr pSlot = _environment.getSlot();
			if (!pSlot)
			{
				reply(QJsonObject(), "No slot is selected.");
				return;
			}
			static const char* const TYPES[] = {"switch", "whole number", "name of a pad", "lines"};
			QJsonArray settings;
			for (const SlotParameter& parameter : SlotParameter::getAll(*pSlot))
			{
				if (parameter.key.contains(arguments["filter"].toString(), Qt::CaseInsensitive))
				{
					QJsonObject object{{"key", parameter.key}, {"label", parameter.label}, {"help", parameter.help}, {"type", TYPES[parameter.type]}, {"value", parameter.getValue()}};
					if (parameter.type==SlotParameter::NUMBER)
					{
						object["minimum"] = parameter.minimum;
						object["maximum"] = parameter.maximum;
					}
					settings.append(object);
				}
			}
			reply(QJsonObject{{"slot", pSlot->getName()}, {"settings", settings}}, QString());
		});

	_server.addTool("show_exercise", "Draws a drum score in eProDrums. The user plays it with a metronome, after one measure of count which is added: do not write it. "
		"Give only the notes in the LilyPond drummode language, for example \"hhc8 hhc hhc hho | << { hhc4 hhc } \\\\\\\\ { bd4 sn } >>\". "
		"Drums: bd, sn, hhc (closed), hhho (half-open), hho (open), hhp (pedal), tomh, tomml, tomfl (toms 1, 2 and 3), cymca (left crash), cymcb (right crash), cymr (ride). "
		"Flam: \\acciaccatura sn8 sn4. Repeat: \\repeat unfold 4 { ... }. Same time signature and tempo everywhere, one page, no Scheme code (#), no \\include. "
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
				reply(QJsonObject(), _player.isEngineRunning() ? "The exercise is not played yet: ask the user to click on \"Play the Exercise\" in the Exercises tab."
						: "The exercise is not played yet, and the drum kit is not started: ask the user to click on Start, then on \"Play the Exercise\" in the Exercises tab.");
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
		[this](const QJsonObject& arguments, const McpServer::Reply& reply) {trySettings(arguments, false, reply);});

	_server.addTool("propose_settings", "Shows some changes to the user, who accepts or rejects them for the selected slot. Call get_state later to know the answer. They replace the previous proposal.",
		createSchema(QJsonObject{{"changes", QJsonObject{{"type", "object"}, {"description", CHANGES}}},
			{"reason", QJsonObject{{"type", "string"}, {"description", "Why, in the language of the user, in one or two sentences"}}}}, {"changes", "reason"}), false,
		[this](const QJsonObject& arguments, const McpServer::Reply& reply) {trySettings(arguments, true, reply);});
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
			result["next"] = _player.isEngineRunning() ? "Ask the user to click on \"Play the Exercise\", and to tell you when it is finished."
					: "The drum kit is not started. Ask the user to click on Start, then on \"Play the Exercise\", and to tell you when it is finished.";
			const double minutes = result["seconds_each_time"].toDouble()*result["times"].toInt()/60;
			if (minutes>MAX_DURATION)
			{
				result["warning"] = QString("This exercise is very long: %1 minutes.").arg(qRound(minutes));
			}
			reply(result, QString());
		});
	}
}

void Exercises::trySettings(const QJsonObject& arguments, bool bPropose, const McpServer::Reply& reply)
{
	const Slot::Ptr pSlot = _environment.getSlot();
	if (!pSlot || _player.isPlaying())
	{
		reply(QJsonObject(), pSlot ? "The user is playing: wait until the exercise is finished." : "No slot is selected.");
		return;
	}
	const ExerciseTake& take = _player.getTake();
	if (!bPropose && take.isEmpty())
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
	if (error.isEmpty() && proposal.changes.empty() && (bPropose || scan.isEmpty()))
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
	if (bPropose)
	{
		proposal.reason = arguments["reason"].toString().left(MAX_TEXT);
		_proposalState = "waiting for the user";
		propose(proposal, tr("The assistant proposes these settings"));
		result["state"] = _proposalState;
		result["next"] = "The user must accept or reject the changes in the Exercises tab. Call get_state to know the answer.";
	}
	else
	{
		if (!scan.isEmpty())
		{
			result["scan"] = scan;
		}
		if (arguments["details"].toBool(false))
		{
			result["result"] = getResult(take, *proposal.createSlot(), _environment.getBuffer(), true);
		}
	}
	reply(result, QString());
}
