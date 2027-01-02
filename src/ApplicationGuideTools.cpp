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

#include "ApplicationTools.h"
#include "Exercises.h"
#include "Guide.h"
#include "GuideBubble.h"
#include "MainWindow.h"

#include <QtCore/QJsonArray>

/**
 * Tools of the assistant for the guides: bubbles which show something in the windows. See ApplicationTools.
 */
namespace
{
	QJsonObject text(const QString& description) {return QJsonObject{{"type", "string"}, {"description", description}};}
	QJsonObject integer(const QString& description) {return QJsonObject{{"type", "integer"}, {"description", description}};}
	QJsonObject boolean(const QString& description) {return QJsonObject{{"type", "boolean"}, {"description", description}};}

	const char* const TARGET =
		"What the bubble shows, with one of these keys. \"text\": the text of a button, a tab, a check box or a label, as it is displayed. \"item\": the text of a line of a list, for example a setting of Pad Settings. "
		"\"panel\": slots, pad_settings, metronome, mixer, timing, song, exercises, analysis, progress, undo, logs or center, framed as a whole. \"object\": a name given by list_guide_targets. "
		"\"menu\": the texts to click on, [\"File\", \"Export Everything\"], also in a menu opened with a right click, [\"Add From Template\", \"YARG Elite\"]: the frame is on the action when its menu is open, or else on the menu to open. "
		"\"point\": [x, y] and \"area\": [x, y, width, height], fractions from 0 to 1 of the window or of \"in\". "
		"\"graph\": {from_ms, to_ms} a zone of the graph, with pads: [\"Snare\"] a frame around the hits of these pads, or {points: [{time_ms, pad}]} a ring on each hit. "
		"\"score\": {from_bar, to_bar} a frame around bars of the score which is displayed, or {notes: [...]} a ring on each note, with the \"note\" of the errors of get_result. "
		"\"in\": a panel or an object in which text, item, point and area are looked for. No target: a bubble in the corner of the window.";

	QJsonObject getStepSchema()
	{
		return QJsonObject{{"type", "object"}, {"properties", QJsonObject
		{
			{"title", text("Short, in bold. The title of the guide by default for the first step")},
			{"text", text("One to three short sentences: what it is, or what to do. **bold**, *italic*, and lines which begin with \"- \" for a list")},
			{"style", QJsonObject{{"type", "string"}, {"enum", QJsonArray::fromStringList(GuideBubble::STYLES)}, {"description", "Color of the bubble and of its mark, with an icon: success for what is right, warning, error for what is wrong. The color of the theme without icon by default"}}},
			{"icon", QJsonObject{{"type", "string"}, {"enum", QJsonArray::fromStringList(GuideBubble::getIconNames())}, {"description", "An icon of eProDrums before the title, instead of the one of the style"}}},
			{"target", QJsonObject{{"type", "object"}, {"description", TARGET}}},
			{"advance", QJsonObject{{"type", "string"}, {"enum", QJsonArray{"click", "next"}}, {"description", "By default a click on a target found by text, item, object or menu goes to the next step, and so does the button Next. click: no button Next, the user has to do it (a tab to open, a button which opens a window). next: only the button"}}},
			{"side", QJsonObject{{"type", "string"}, {"enum", QJsonArray{"below", "above", "left", "right", "corner"}}, {"description", "Where the bubble is, the best place by default"}}},
			{"answers", QJsonObject{{"type", "array"}, {"description", "A question to the user: 1 to 6 buttons, each one a short text (side by side when they are short, or else as a list of choices), or {text, go_to} to show another step for this answer. guide_answered gives the one that they click, then the guide goes on"}}},
			{"id", text("Name of the step, for go_to")},
			{"go_to", text("Step shown after this one instead of the following one: its id, its number from 1, or \"end\"")},
			{"answers_as_list", boolean("The answers are one under the other, even if they are short")},
			{"input", boolean("The user can type an answer in the bubble, given by guide_answered")}
		}}, {"required", QJsonArray{"text"}}};
	}

	QJsonObject getGuideIconSchema()
	{
		return QJsonObject{{"type", "string"}, {"enum", QJsonArray::fromStringList(GuideBubble::getIconNames())}, {"description", "Icon of the guide in the menu ? of eProDrums, a signpost by default"}};
	}

	QJsonObject describe(const Guide::Document& document)
	{
		QJsonObject object{{"title", document.title}, {"steps", int(document.steps.size())}};
		if (!document.name.isEmpty())
		{
			object["name"] = document.name;
		}
		if (!document.description.isEmpty())
		{
			object["description"] = document.description;
		}
		if (!document.icon.isEmpty())
		{
			object["icon"] = document.icon;
		}
		if (!document.category.isEmpty())
		{
			object["category"] = document.category;
		}
		return object;
	}

	QJsonArray describe(const Guide::Documents& documents)
	{
		QJsonArray list;
		for (const Guide::Document& document : documents)
		{
			list.append(describe(document));
		}
		return list;
	}
}

QJsonObject ApplicationTools::getGuideState() const
{
	const Guide* pGuide = _pWindow->getGuide();
	if (!pGuide->isRunning())
	{
		return QJsonObject();
	}
	const GuideTarget::Place& place = pGuide->getPlace();
	QJsonObject state{{"guide", pGuide->getDocument().title}, {"step", pGuide->getStep()+1}, {"steps", int(pGuide->getDocument().steps.size())}, {"target_displayed", place.isFound()}};
	if (!place.isFound() && !place.error.isEmpty())
	{
		state["problem"] = place.error+" The bubble waits in the corner of the window, and goes to its target when it appears.";
	}
	return state;
}

void ApplicationTools::addGuideTools()
{
	Guide* pGuide = _pWindow->getGuide();
	McpServer& rServer = _pExercises->getServer();
	const QJsonObject number{{"type", "integer"}};
	const QJsonObject string{{"type", "string"}};
	rServer.addEventType("guide_step", "A step of a guide is displayed: the user has done the previous one, or has clicked on Next or Back.", QJsonObject{{"guide", string}, {"step", number}, {"steps", number}});
	rServer.addEventType("guide_answered", "The user has answered the question of a step of a guide, with a button or with a text.", QJsonObject{{"guide", string}, {"step", number}, {"answer", string}, {"text", string}});
	rServer.addEventType("guide_finished", "A guide is closed. reason: done after its last step, closed by the user, stopped or replaced by an assistant.", QJsonObject{{"guide", string}, {"reason", string}, {"step", number}});
	connect(pGuide, &Guide::signalStep, this, [pGuide, &rServer](int step)
	{
		rServer.emitEvent("guide_step", QJsonObject{{"guide", pGuide->getDocument().title}, {"step", step+1}, {"steps", int(pGuide->getDocument().steps.size())}});
	});
	connect(pGuide, &Guide::signalAnswered, this, [pGuide, &rServer](int step, const QString& answer, const QString& text)
	{
		rServer.emitEvent("guide_answered", QJsonObject{{"guide", pGuide->getDocument().title}, {"step", step+1}, {"answer", answer}, {"text", text}});
	});
	connect(pGuide, &Guide::signalFinished, this, [pGuide, &rServer](const QString& reason, int step)
	{
		rServer.emitEvent("guide_finished", QJsonObject{{"guide", pGuide->getDocument().title}, {"reason", reason}, {"step", step+1}});
	});

	add("show_guide", "Shows bubbles in the windows of eProDrums, on what you talk about. Use it when the user asks where something is or how to do something (\"show me\", \"where is\", \"how do I\"), instead of a long text: "
		"one step for a place, several steps for a way to do, each one with a short text and a target. Also to talk to the user in the window while they are at the drum kit: a remark on what they played, "
		"with notes of the score or a part of the graph as target, or a question with answers. A panel or a tab which hides the target is shown by eProDrums. A window or a menu is not opened: "
		"its target leaves the bubble in the corner until the user opens it, so the step before tells how to open it, with what to click on as its target. "
		"A step with something to click on goes on when the user clicks on it, the others with Next; Esc or the cross closes the guide. "
		"wait_for with guide_step, guide_answered and guide_finished tells what the user does. take_screenshot with the part guide shows the result. It works over a window that the user must answer, and while they play.",
		Exercises::createSchema(QJsonObject
		{
			{"title", text("Of the guide, a few words: it is kept in the last guides of the menu ? of eProDrums")},
			{"steps", QJsonObject{{"type", "array"}, {"items", getStepSchema()}, {"description", QString("1 to %1 steps").arg(Guide::MAX_STEPS)}}},
			{"icon", getGuideIconSchema()},
			{"guide", text("Instead of title and steps: name or title of a guide of list_guides")},
			{"step", integer("Step to begin with, from 1")}
		}, {}), true, [this, pGuide](const QJsonObject& arguments, const Reply& reply)
	{
		Guide::Document document;
		QString error;
		if (arguments.contains("guide"))
		{
			error = Guide::find(arguments["guide"].toString(), document) ? QString() : QString("There is no guide \"%1\": see list_guides.").arg(arguments["guide"].toString());
		}
		else
		{
			error = Guide::Document::fromJson(QJsonObject{{"title", arguments["title"]}, {"steps", arguments["steps"]}, {"icon", arguments["icon"]}}, document);
		}
		error = error.isEmpty() ? pGuide->start(document, arguments["step"].toInt(1)-1) : error;
		if (!error.isEmpty())
		{
			reply(QJsonObject(), error);
			return;
		}
		// The answer tells if the target is on the screen: once the panel or the view which has just been shown is laid out
		QTimer::singleShot(Guide::SETTLE_TIME, this, [this, pGuide, reply]()
		{
			pGuide->refresh();
			reply(getGuideState(), QString());
		});
	});

	add("stop_guide", "Closes the guide which is displayed.", Exercises::createSchema(QJsonObject(), {}), true, [pGuide](const QJsonObject&, const Reply& reply)
	{
		const bool bRunning = pGuide->isRunning();
		pGuide->stop();
		reply(QJsonObject{{"stopped", bRunning}}, QString());
	});

	add("list_guides", "Guides provided with eProDrums, one or more for each feature, guides saved for the user, and the last guides which were shown: they are also in the menu ? of eProDrums. "
		"Look here first when the user asks how to do something: a provided guide is shown with show_guide. With search: only the guides with these words, the nearest ones first. With guide: all its steps, to show it or to write another one from it.",
		Exercises::createSchema(QJsonObject{{"guide", text("Name or title of a guide")}, {"search", text("Words of the title, the keywords or the steps, for example \"double hits\"")}}, {}), true, [this](const QJsonObject& arguments, const Reply& reply)
	{
		if (arguments.contains("guide"))
		{
			Guide::Document document;
			const bool bFound = Guide::find(arguments["guide"].toString(), document);
			reply(bFound ? document.toJson() : QJsonObject(), bFound ? QString() : QString("There is no guide \"%1\".").arg(arguments["guide"].toString()));
			return;
		}
		if (arguments.contains("search"))
		{
			Guide::Documents documents = Guide::getProvided();
			const Guide::Documents saved = Guide::getSaved();
			documents.insert(documents.end(), saved.begin(), saved.end());
			QJsonArray found;
			for (const Guide::Found& one : Guide::search(documents, arguments["search"].toString()))
			{
				QJsonObject guide = describe(documents[size_t(one.index)]);
				if (one.step>=0)
				{
					guide["found_in_step"] = one.step+1;
				}
				found.append(guide);
			}
			reply(QJsonObject{{"found", found}}, QString());
			return;
		}
		QJsonObject result{{"provided", describe(Guide::getProvided())}, {"saved", describe(Guide::getSaved())}, {"recent", describe(Guide::getRecent())}};
		const QJsonObject state = getGuideState();
		if (!state.isEmpty())
		{
			result["displayed"] = state;
		}
		reply(result, QString());
	});

	add("list_guide_targets", "What a guide can show now: the panels, the buttons, tabs, fields and lists of the window that the user sees, with their texts and their names, and the menus. "
		"A window that the user must answer hides the others. With in: what a panel or an object contains, also behind its tabs, with its texts and the lines of its lists.",
		Exercises::createSchema(QJsonObject{{"in", text("Name of a panel (pad_settings, exercises, center...) or of an object")}}, {}), true, [pGuide](const QJsonObject& arguments, const Reply& reply)
	{
		const QString in = arguments["in"].toString();
		const QJsonObject result = GuideTarget::list(pGuide->getContext(), in);
		reply(result, result.isEmpty() ? QString("\"%1\" is not a panel nor an object.").arg(in) : QString());
	});

	add("save_guide", "Keeps a guide for the user: it is then in the menu ? > Guides of eProDrums and in list_guides, and it can be shown without an assistant. A saved guide with the same name is replaced.",
		Exercises::createSchema(QJsonObject
		{
			{"title", text("A few words")},
			{"description", text("One sentence: what the guide explains")},
			{"steps", QJsonObject{{"type", "array"}, {"items", getStepSchema()}, {"description", "As show_guide"}}},
			{"icon", getGuideIconSchema()},
			{"keywords", QJsonObject{{"type", "array"}, {"items", string}, {"description", "Other words that the user can look for to find it"}}},
			{"name", text("Of its file, made from the title by default")}
		}, {"title", "steps"}), false, [](const QJsonObject& arguments, const Reply& reply)
	{
		Guide::Document document;
		QString error = Guide::Document::fromJson(arguments, document);
		error = error.isEmpty() ? Guide::save(document) : error;
		reply(error.isEmpty() ? QJsonObject{{"saved", document.name}} : QJsonObject(), error);
	});
}
