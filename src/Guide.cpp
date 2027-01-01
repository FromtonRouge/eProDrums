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

#include "Guide.h"
#include "ExportVisit.h"
#include "GuideBubble.h"
#include "GuideMarker.h"
#include "Icons.h"

#include <QtCore/QDir>
#include <QtCore/QFile>
#include <QtCore/QJsonArray>
#include <QtCore/QJsonDocument>
#include <QtCore/QRegularExpression>
#include <QtCore/QStandardPaths>
#include <QtCore/QTimer>
#include <QtGui/QKeyEvent>
#include <QtGui/QPainter>
#include <QtWidgets/QApplication>
#include <QtWidgets/QMenu>

const int Guide::MAX_STEPS = 40;
const int Guide::SETTLE_TIME = 150;
const int Guide::MAX_RECENT = 8;

namespace
{
	const int CHECK_PERIOD = 120;	// ms, the target can move, appear or disappear
	const int LOST_TIME = 500;		// ms without target before the bubble goes to the corner: a window takes a moment to open
	const int MAX_TEXT = 600;
	const QString SUFFIX(".guide.json");
	const QString RECENT_FILE("recent-guides.json");
	const QString PROVIDED_DIRECTORY(":/guides");
	const QString INDEX_FILE("index.json"); // Categories and order of the provided guides
	QString directory;
	Guide::Documents memoryRecent;	// When nothing is written: an export which is visited

	QJsonObject readFile(const QString& path)
	{
		QFile file(path);
		return file.open(QIODevice::ReadOnly) ? QJsonDocument::fromJson(file.readAll()).object() : QJsonObject();
	}

	Guide::Documents readDirectory(const QString& path)
	{
		Guide::Documents documents;
		const QDir dir(path);
		for (const QString& name : dir.entryList({"*"+SUFFIX}, QDir::Files, QDir::Name))
		{
			Guide::Document document;
			if (Guide::Document::fromJson(readFile(dir.filePath(name)), document).isEmpty())
			{
				document.name = name.left(name.size()-SUFFIX.size());
				documents.push_back(document);
			}
		}
		return documents;
	}

	/// The words of a text, without accents. "hi-hat" is found as hi, hat and hihat
	QStringList getWords(const QString& text, bool bJoined)
	{
		QStringList words;
		QString word;
		QString joined;
		for (const QChar& c : text.normalized(QString::NormalizationForm_KD).toCaseFolded()+" ")
		{
			if (c.isLetterOrNumber())
			{
				word += c;
				joined += c;
			}
			else if (c.category()!=QChar::Mark_NonSpacing)
			{
				if (!word.isEmpty())
				{
					words << word;
				}
				if (c!='-')
				{
					if (bJoined && joined!=word)
					{
						words << joined;
					}
					joined.clear();
				}
				word.clear();
			}
		}
		return words;
	}

	bool hasWord(const QStringList& words, const QString& wanted)
	{
		return std::any_of(words.begin(), words.end(), [&wanted](const QString& word) {return word.startsWith(wanted);});
	}

	/// The words to look for: "how to remove the cymbals" is found with remove and cymbal
	QStringList getWantedWords(const QString& text)
	{
		static const QStringList SMALL_WORDS({"a", "an", "and", "are", "can", "do", "for", "how", "i", "in", "is", "it", "my", "of", "on", "or", "the", "to", "what", "when", "why", "with"});
		const QStringList all = getWords(text, false);
		QStringList words;
		for (const QString& word : all)
		{
			if (!SMALL_WORDS.contains(word))
			{
				// The words are found by their beginning: without its s, a plural finds both
				words << (word.size()>3 && word.endsWith('s') && !word.endsWith("ss") ? word.chopped(1) : word);
			}
		}
		return words.isEmpty() ? all : words;
	}

	bool isNumber(const QString& text)
	{
		bool bNumber = false;
		text.toInt(&bNumber);
		return bNumber;
	}

	/// The targets found by a text or a name are something to click on
	bool isClickable(const QJsonObject& target)
	{
		return target.contains("object") || target.contains("text") || target.contains("item") || target.contains("menu");
	}
}

bool Guide::Step::isAdvancedByClick() const
{
	return advance.isEmpty() ? isClickable(target) && answers.empty() && !bInput : advance=="click";
}

QJsonObject Guide::Document::toJson() const
{
	QJsonArray list;
	for (const Step& step : steps)
	{
		QJsonObject object{{"text", step.text}};
		if (!step.title.isEmpty())
		{
			object["title"] = step.title;
		}
		if (!step.target.isEmpty())
		{
			object["target"] = step.target;
		}
		if (!step.advance.isEmpty())
		{
			object["advance"] = step.advance;
		}
		if (!step.side.isEmpty())
		{
			object["side"] = step.side;
		}
		if (!step.style.isEmpty())
		{
			object["style"] = step.style;
		}
		if (!step.icon.isEmpty())
		{
			object["icon"] = step.icon;
		}
		if (!step.id.isEmpty())
		{
			object["id"] = step.id;
		}
		if (!step.goTo.isEmpty())
		{
			object["go_to"] = step.goTo;
		}
		QJsonArray answers;
		for (const Answer& answer : step.answers)
		{
			answers.append(answer.goTo.isEmpty() ? QJsonValue(answer.text) : QJsonValue(QJsonObject{{"text", answer.text}, {"go_to", answer.goTo}}));
		}
		if (!answers.isEmpty())
		{
			object["answers"] = answers;
			if (step.bAnswerList)
			{
				object["answers_as_list"] = true;
			}
		}
		if (step.bInput)
		{
			object["input"] = true;
		}
		list.append(object);
	}
	QJsonObject result{{"title", title}, {"steps", list}};
	if (!description.isEmpty())
	{
		result["description"] = description;
	}
	if (!icon.isEmpty())
	{
		result["icon"] = icon;
	}
	if (!keywords.isEmpty())
	{
		result["keywords"] = QJsonArray::fromStringList(keywords);
	}
	if (!name.isEmpty())
	{
		result["name"] = name;
	}
	return result;
}

QIcon Guide::Document::getIcon() const
{
	const QIcon own = GuideBubble::getIcon(icon);
	return own.isNull() ? Icons::get(Icons::GUIDE) : own;
}

int Guide::Document::findStep(const QString& goTo) const
{
	bool bNumber = false;
	const int number = goTo.toInt(&bNumber);
	if (goTo=="end" || bNumber)
	{
		return goTo=="end" ? int(steps.size()) : number>=1 && number<=int(steps.size()) ? number-1 : -1;
	}
	const auto it = std::find_if(steps.begin(), steps.end(), [&goTo](const Step& step) {return !goTo.isEmpty() && step.id==goTo;});
	return it==steps.end() ? -1 : int(it-steps.begin());
}

bool Guide::Document::hasBranches() const
{
	return std::any_of(steps.begin(), steps.end(), [](const Step& step)
	{
		return !step.goTo.isEmpty() || std::any_of(step.answers.begin(), step.answers.end(), [](const Answer& answer) {return !answer.goTo.isEmpty();});
	});
}

QString Guide::Document::fromJson(const QJsonObject& json, Document& rDocument)
{
	// A step is given by its id or by its number
	const auto readGoTo = [](const QJsonValue& value) {return value.isDouble() ? QString::number(value.toInt()) : value.toString().simplified();};
	Document document;
	document.name = json["name"].toString();
	document.title = json["title"].toString().simplified();
	document.description = json["description"].toString().simplified();
	document.icon = json["icon"].toString();
	for (const QJsonValue& keyword : json["keywords"].toArray())
	{
		document.keywords << keyword.toString().simplified();
	}
	const QJsonArray steps = json["steps"].toArray();
	if (document.title.isEmpty() || steps.isEmpty() || steps.size()>MAX_STEPS)
	{
		return document.title.isEmpty() ? QString("A guide has a title.") : QString("A guide has 1 to %1 steps.").arg(MAX_STEPS);
	}
	if (!document.icon.isEmpty() && !GuideBubble::getIconNames().contains(document.icon))
	{
		return QString("The \"icon\" of a guide is one of these names: %1.").arg(GuideBubble::getIconNames().join(", "));
	}
	for (int i=0; i<steps.size(); ++i)
	{
		const QJsonObject object = steps[i].toObject();
		Step step;
		step.target = object["target"].toObject();
		step.title = object["title"].toString().simplified();
		step.text = object["text"].toString().trimmed();
		step.advance = object["advance"].toString();
		step.side = object["side"].toString();
		step.style = object["style"].toString();
		step.icon = object["icon"].toString();
		step.bInput = object["input"].toBool();
		step.bAnswerList = object["answers_as_list"].toBool();
		step.id = object["id"].toString().simplified();
		step.goTo = readGoTo(object["go_to"]);
		for (const QJsonValue& answer : object["answers"].toArray())
		{
			step.answers.push_back({(answer.isObject() ? answer["text"] : answer).toString().simplified().left(60), readGoTo(answer["go_to"])});
		}
		QString error = GuideTarget::check(step.target);
		if (step.text.isEmpty() && step.title.isEmpty())
		{
			error = "it has no text.";
		}
		else if (step.text.size()>MAX_TEXT)
		{
			error = QString("its text has more than %1 characters: a bubble is short, use several steps.").arg(MAX_TEXT);
		}
		else if (!QStringList({"", "click", "next"}).contains(step.advance))
		{
			error = "\"advance\" is click or next.";
		}
		else if (!QStringList({"", "below", "above", "left", "right", "corner"}).contains(step.side))
		{
			error = "\"side\" is below, above, left, right or corner.";
		}
		else if (!step.style.isEmpty() && !GuideBubble::STYLES.contains(step.style))
		{
			error = QString("\"style\" is %1.").arg(GuideBubble::STYLES.join(", "));
		}
		else if (!step.icon.isEmpty() && !GuideBubble::getIconNames().contains(step.icon))
		{
			error = QString("\"icon\" is one of these names: %1.").arg(GuideBubble::getIconNames().join(", "));
		}
		else if (int(step.answers.size())>GuideBubble::MAX_ANSWERS || std::any_of(step.answers.begin(), step.answers.end(), [](const Answer& answer) {return answer.text.isEmpty();}))
		{
			error = QString("\"answers\" has 1 to %1 short texts, or objects with text and go_to.").arg(GuideBubble::MAX_ANSWERS);
		}
		else if (isNumber(step.id) || step.id=="end")
		{
			error = "its id is a name, not a number nor \"end\".";
		}
		else if (!step.id.isEmpty() && std::any_of(document.steps.begin(), document.steps.end(), [&step](const Step& other) {return other.id==step.id;}))
		{
			error = QString("another step has the id \"%1\".").arg(step.id);
		}
		for (size_t answer=0; answer<step.answers.size() && error.isEmpty(); ++answer)
		{
			// An answer is known by its text
			if (std::any_of(step.answers.begin(), step.answers.begin()+answer, [&](const Answer& other) {return other.text.compare(step.answers[answer].text, Qt::CaseInsensitive)==0;}))
			{
				error = QString("two answers have the text \"%1\".").arg(step.answers[answer].text);
			}
		}
		if (!error.isEmpty())
		{
			return QString("Step %1: %2").arg(i+1).arg(error);
		}
		document.steps.push_back(step);
	}
	for (size_t i=0; i<document.steps.size(); ++i)
	{
		QStringList targets({document.steps[i].goTo});
		for (const Answer& answer : document.steps[i].answers)
		{
			targets << answer.goTo;
		}
		for (const QString& goTo : targets)
		{
			if (!goTo.isEmpty() && document.findStep(goTo)<0)
			{
				return QString("Step %1: go_to \"%2\" is not the id of a step, a number from 1 to %3 nor \"end\".").arg(i+1).arg(goTo).arg(document.steps.size());
			}
		}
	}
	rDocument = document;
	return QString();
}

Guide::Guide(const ContextProvider& provider, QObject* pParent):
	QObject(pParent),
	_provider(provider),
	_step(-1),
	_runs(0),
	_reveals(0),
	_bNewStep(false),
	_bAdvancing(false),
	_pBubble(new GuideBubble),
	_pTimer(new QTimer(this))
{
	_pTimer->setInterval(CHECK_PERIOD);
	connect(_pTimer, &QTimer::timeout, this, &Guide::update);
	connect(_pBubble, &GuideBubble::signalNext, this, &Guide::next);
	connect(_pBubble, &GuideBubble::signalBack, this, &Guide::back);
	connect(_pBubble, &GuideBubble::signalClosed, this, [this]() {finish("closed");});
	connect(_pBubble, &GuideBubble::signalAnswered, this, [this](const QString& answer, const QString& text)
	{
		const int step = _step;
		const int run = _runs;
		const std::vector<Answer>& answers = _document.steps[step].answers;
		const auto it = std::find_if(answers.begin(), answers.end(), [&answer](const Answer& other) {return other.text==answer;});
		const QString target = it==answers.end() || it->goTo.isEmpty() ? _document.steps[step].goTo : it->goTo;
		emit signalAnswered(step, answer, text);
		if (_step==step && _runs==run) // What listens to the answer can have started another guide
		{
			goTo(target);
		}
	});
}

Guide::~Guide()
{
	if (isRunning())
	{
		qApp->removeEventFilter(this);
	}
	delete _pMarker;
	delete _pBubble;
}

QString Guide::start(const Document& document, int step)
{
	if (document.steps.empty() || step<0 || step>=int(document.steps.size()))
	{
		return document.steps.empty() ? QString("This guide has no step.") : QString("This guide has %1 steps.").arg(document.steps.size());
	}
	if (isRunning())
	{
		finish("replaced");
	}
	_document = document;
	++_runs;
	_history.clear();
	addRecent(document);
	qApp->installEventFilter(this);
	_pTimer->start();
	showStep(step);
	return QString();
}

void Guide::stop(const QString& reason)
{
	if (isRunning())
	{
		finish(reason);
	}
}

void Guide::finish(const QString& reason)
{
	const int step = _step;
	_step = -1;
	_history.clear();
	_pTimer->stop();
	qApp->removeEventFilter(this);
	_pBubble->hide();
	delete _pMarker;
	_place = GuideTarget::Place();
	emit signalFinished(reason, step);
}

void Guide::next()
{
	if (isRunning())
	{
		goTo(_document.steps[_step].goTo);
	}
}

void Guide::goTo(const QString& goTo)
{
	const int step = goTo.isEmpty() ? _step+1 : _document.findStep(goTo);
	step>=0 && step<int(_document.steps.size()) ? showStep(step) : finish("done");
}

void Guide::back()
{
	if (isRunning() && !_history.empty())
	{
		const int step = _history.back();
		_history.pop_back();
		showStep(step, true);
	}
}

void Guide::showStep(int index, bool bBack)
{
	if (_step>=0 && !bBack)
	{
		_history.push_back(_step);
	}
	_step = index;
	_reveals = 2; // Now, and once the window has laid out what the first time has shown
	_bNewStep = true;
	_bAdvancing = false;
	_lostClock.invalidate();
	_place = GuideTarget::Place(); // The target of the previous step is not the one of this step: a second click on it does nothing
	const Step& step = _document.steps[index];
	const int count = int(_document.steps.size());
	GuideBubble::Content content;
	content.title = step.title.isEmpty() && index==0 ? _document.title : step.title;
	content.text = step.text;
	content.style = step.style;
	content.icon = step.icon;
	const int following = step.goTo.isEmpty() ? index+1 : _document.findStep(step.goTo);
	content.counter = count>1 && !_document.hasBranches() ? tr("Step %1 of %2").arg(index+1).arg(count) : QString();
	content.bBack = !_history.empty();
	// Without the button when the user has to click on the target
	content.next = count>1 && step.answers.empty() && step.advance!="click" ? (following<count ? tr("Next") : tr("Done")) : QString();
	for (const Answer& answer : step.answers)
	{
		content.answers << answer.text;
	}
	content.bInput = step.bInput;
	content.bList = step.bAnswerList;
	_content = content;
	_pBubble->setContent(content);
	update();
	emit signalStep(index);
}

void Guide::refresh()
{
	if (isRunning())
	{
		_lostClock.invalidate();
		update();
	}
}

void Guide::update()
{
	if (!isRunning())
	{
		return;
	}
	const Step& step = _document.steps[_step];
	const GuideTarget::Context context = _provider();
	const QWidget* pActive = GuideTarget::getActiveWindow(context);
	if (pActive && pActive->testAttribute(Qt::WA_DontShowOnScreen))
	{
		_pBubble->hide(); // A file window of the system: its place is not known. The bubble comes back after it
		return;
	}
	const GuideTarget::Place place = step.target.isEmpty() ? GuideTarget::Place() : GuideTarget::find(context, step.target, _reveals>0);
	_reveals = std::max(0, _reveals-1);
	GuideBubble::Side side = GuideBubble::toSide(step.side);
	if (place.isFound())
	{
		_lostClock.invalidate();
		QWidget* pHost = place.pHost;
		if (side==GuideBubble::AUTO && qobject_cast<QMenu*>(pHost))
		{
			side = GuideBubble::RIGHT; // Beside the menu, not on its other actions
		}
		const bool bSameHost = _pMarker && _pMarker->parentWidget()==pHost;
		if (!bSameHost)
		{
			delete _pMarker;
			_pMarker = new GuideMarker(pHost);
		}
		// The rest of the window is darker in a series of steps and around a panel, never in a menu
		const bool bDim = (_document.steps.size()>1 || place.shape==GuideTarget::PANEL) && !qobject_cast<QMenu*>(pHost);
		_pMarker->setPlace(place, bDim, !bSameHost ? GuideMarker::APPEAR : _bNewStep ? GuideMarker::MOVE : GuideMarker::FOLLOW, step.style);
		_bNewStep = false;
		_place = place;
		const QRectF bounds = place.getBounds();
		const QRectF target = place.shape==GuideTarget::POINT ? QRectF(bounds.center()-QPointF(11, 11), QSizeF(22, 22)) : bounds.adjusted(-4, -4, 4, 4);
		_pBubble->place(pHost, QRectF(pHost->mapToGlobal(target.topLeft().toPoint()), target.size()), side);
		return;
	}

	// Not on the screen: the bubble waits in the corner of the window. A window which opens is given a moment
	if (!_lostClock.isValid())
	{
		_lostClock.start();
	}
	if (step.target.isEmpty() || _lostClock.elapsed()>=LOST_TIME || !_pBubble->isVisible())
	{
		delete _pMarker;
		_place = place;
		if (_content.next.isEmpty() && step.advance=="click" && step.answers.empty() && _document.steps.size()>1)
		{
			// Nothing to click on: the user is not left without a way to go on
			_content.next = tr("Skip");
			_pBubble->setContent(_content);
		}
		_pBubble->place(GuideTarget::getActiveWindow(context), QRectF(), GuideBubble::CORNER);
	}
}

bool Guide::eventFilter(QObject* pWatched, QEvent* pEvent)
{
	const QEvent::Type type = pEvent->type();
	if (isRunning() && (type==QEvent::KeyPress || type==QEvent::ShortcutOverride) && static_cast<QKeyEvent*>(pEvent)->key()==Qt::Key_Escape && !QApplication::activePopupWidget())
	{
		// Esc closes the guide first, not the window under it. A shortcut of the window would take the key before: it is asked as a key
		if (type==QEvent::ShortcutOverride)
		{
			pEvent->accept();
		}
		else
		{
			finish("closed");
		}
		return true;
	}
	QWidget* pWidget = qobject_cast<QWidget*>(pWatched);
	if (!isRunning() || !pWidget)
	{
		return QObject::eventFilter(pWatched, pEvent);
	}
	if (pEvent->type()==QEvent::MouseButtonPress && !_bAdvancing && _place.isFound() && !_place.bOnTheWay && _document.steps[_step].isAdvancedByClick() && pWidget->window()==_place.pHost)
	{
		const QPointF position = _place.pHost->mapFromGlobal(static_cast<QMouseEvent*>(pEvent)->globalPosition());
		if (_place.getBounds().adjusted(-3, -3, 3, 3).contains(position))
		{
			// After the click has done its work: the next target can be in the window or the menu that it opens
			_bAdvancing = true;
			const int step = _step;
			QTimer::singleShot(0, this, [this, step]()
			{
				if (_step==step && _bAdvancing)
				{
					next();
				}
			});
		}
	}
	return QObject::eventFilter(pWatched, pEvent);
}

QImage Guide::grab() const
{
	QWidget* pHost = _place.isFound() ? _place.pHost.data() : GuideTarget::getActiveWindow(_provider());
	if (!isRunning() || !pHost)
	{
		return QImage();
	}
	const QRect window(pHost->mapToGlobal(QPoint(0, 0)), pHost->size());
	const QRect bubble = _pBubble->isVisible() ? _pBubble->geometry() : QRect();
	const QRect all = window.united(bubble);
	QImage image(all.size(), QImage::Format_ARGB32_Premultiplied);
	image.fill(QColor(32, 32, 32));
	QPainter painter(&image);
	painter.drawPixmap(window.topLeft()-all.topLeft(), pHost->grab());
	if (!bubble.isNull())
	{
		painter.drawPixmap(bubble.topLeft()-all.topLeft(), _pBubble->grab());
	}
	return image;
}

bool Guide::isGuideFile(const QString& path)
{
	return path.endsWith(SUFFIX, Qt::CaseInsensitive);
}

QString Guide::read(const QString& path, Document& rDocument)
{
	QFile file(path);
	QJsonParseError parseError;
	const QJsonDocument json = file.open(QIODevice::ReadOnly) ? QJsonDocument::fromJson(file.readAll(), &parseError) : QJsonDocument();
	if (!json.isObject())
	{
		return file.isOpen() ? tr("%1 is not a guide: %2").arg(QDir::toNativeSeparators(path), parseError.errorString()) : tr("The file %1 can't be read.").arg(QDir::toNativeSeparators(path));
	}
	const QString error = Document::fromJson(json.object(), rDocument);
	return error.isEmpty() ? QString() : tr("%1 is not a guide. %2").arg(QDir::toNativeSeparators(path), error);
}

QString Guide::getDirectory()
{
	return directory.isEmpty() ? QDir(QStandardPaths::writableLocation(QStandardPaths::AppLocalDataLocation)).filePath("guides") : directory;
}

void Guide::setDirectory(const QString& path)
{
	directory = path;
	memoryRecent.clear();
}

const Guide::Documents& Guide::getProvided()
{
	static const Documents provided = []()
	{
		Documents documents = readDirectory(PROVIDED_DIRECTORY);
		Documents ordered;
		for (const QJsonValue& category : readFile(QDir(PROVIDED_DIRECTORY).filePath(INDEX_FILE))["categories"].toArray())
		{
			for (const QJsonValue& name : category["guides"].toArray())
			{
				const auto it = std::find_if(documents.begin(), documents.end(), [&name](const Document& document) {return document.name==name.toString();});
				if (it!=documents.end())
				{
					it->category = category["title"].toString();
					ordered.push_back(*it);
					documents.erase(it);
				}
			}
		}
		ordered.insert(ordered.end(), documents.begin(), documents.end());
		return ordered;
	}();
	return provided;
}

std::vector<Guide::Found> Guide::search(const Documents& documents, const QString& text)
{
	struct Ranked
	{
		Found	found;
		int		rank;
	};
	const QStringList wanted = getWantedWords(text);
	std::vector<Ranked> ranked;
	for (size_t i=0; i<documents.size() && !wanted.isEmpty(); ++i)
	{
		const Document& document = documents[i];
		// The title is worth more than the keywords, and much more than the text of a step
		const std::vector<std::pair<QStringList, int>> heads = {{getWords(document.title, true), 8}, {getWords(document.keywords.join(", "), true), 5}, {getWords(document.description, true), 4}};
		std::vector<QStringList> steps;
		for (const Step& step : document.steps)
		{
			steps.push_back(getWords(step.title+" "+step.text, true));
		}
		int rank = 0;
		bool bInHead = true;
		bool bFound = true;
		for (const QString& word : wanted)
		{
			int value = 0;
			for (const auto& head : heads)
			{
				value = std::max(value, hasWord(head.first, word) ? head.second : 0);
			}
			bInHead = bInHead && value>0;
			const bool bInStep = std::any_of(steps.begin(), steps.end(), [&word](const QStringList& words) {return hasWord(words, word);});
			bFound = bFound && (value>0 || bInStep);
			rank += value+(bInStep ? 1 : 0);
		}
		if (!bFound)
		{
			continue;
		}
		int step = -1;
		int best = 0;
		for (size_t s=0; s<steps.size() && !bInHead; ++s)
		{
			const int count = int(std::count_if(wanted.begin(), wanted.end(), [&](const QString& word) {return hasWord(steps[s], word);}));
			if (count>best)
			{
				best = count;
				step = int(s);
			}
		}
		ranked.push_back({{int(i), step}, rank});
	}
	std::stable_sort(ranked.begin(), ranked.end(), [](const Ranked& left, const Ranked& right) {return left.rank>right.rank;});
	std::vector<Found> result;
	for (const Ranked& one : ranked)
	{
		result.push_back(one.found);
	}
	return result;
}

Guide::Documents Guide::getSaved()
{
	return ExportVisit::isActive() ? Documents() : readDirectory(getDirectory());
}

Guide::Documents Guide::getRecent()
{
	if (ExportVisit::isActive())
	{
		return memoryRecent;
	}
	Documents documents;
	for (const QJsonValue& value : readFile(QDir(getDirectory()).filePath(RECENT_FILE))["guides"].toArray())
	{
		Document document;
		if (Document::fromJson(value.toObject(), document).isEmpty())
		{
			documents.push_back(document);
		}
	}
	return documents;
}

void Guide::addRecent(const Document& document)
{
	Documents documents = getRecent();
	documents.erase(std::remove_if(documents.begin(), documents.end(), [&document](const Document& other) {return other.title==document.title;}), documents.end());
	documents.insert(documents.begin(), document);
	documents.resize(qMin(int(documents.size()), MAX_RECENT));
	if (ExportVisit::isActive())
	{
		memoryRecent = documents; // The files of the user are not changed by the visit of an export
	}
	else
	{
		QJsonArray list;
		for (const Document& one : documents)
		{
			list.append(one.toJson());
		}
		QDir().mkpath(getDirectory());
		QFile file(QDir(getDirectory()).filePath(RECENT_FILE));
		if (file.open(QIODevice::WriteOnly))
		{
			file.write(QJsonDocument(QJsonObject{{"guides", list}}).toJson());
		}
	}
	emit signalRecentChanged();
}

bool Guide::find(const QString& name, Document& rDocument)
{
	for (const Documents& documents : {getSaved(), getProvided(), getRecent()})
	{
		for (const Document& document : documents)
		{
			if (document.name==name || document.title.compare(name, Qt::CaseInsensitive)==0)
			{
				rDocument = document;
				return true;
			}
		}
	}
	return false;
}

QString Guide::save(Document& rDocument)
{
	if (ExportVisit::isActive())
	{
		return "An export is open: nothing is kept in it.";
	}
	static const QRegularExpression other("[^a-z0-9]+");
	QString name = (rDocument.name.isEmpty() ? rDocument.title : rDocument.name).toLower();
	name = name.replace(other, "-").left(60);
	while (name.startsWith('-') || name.endsWith('-'))
	{
		name = name.startsWith('-') ? name.mid(1) : name.left(name.size()-1);
	}
	if (name.isEmpty())
	{
		return "The name of a saved guide has letters or digits.";
	}
	rDocument.name = name;
	QDir().mkpath(getDirectory());
	QFile file(QDir(getDirectory()).filePath(name+SUFFIX));
	QJsonObject json = rDocument.toJson();
	json.remove("name"); // The one of the file
	if (!file.open(QIODevice::WriteOnly) || file.write(QJsonDocument(json).toJson())<0)
	{
		return QString("The file %1 can't be written.").arg(file.fileName());
	}
	return QString();
}
