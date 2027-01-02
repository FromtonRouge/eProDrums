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
#include "ExerciseList.h"
#include "SongPassage.h"
#include "ScoreCache.h"

#include <QtCore/QCryptographicHash>
#include <QtCore/QFile>
#include <QtCore/QFileInfo>
#include <QtCore/QJsonArray>
#include <QtCore/QJsonDocument>
#include <QtCore/QObject>
#include <QtCore/QRegularExpression>
#include <QtCore/QSaveFile>

#include <algorithm>
#include <map>

namespace
{
	const char* const FORMAT("eProDrums exercise list");
	const char* const PROVIDED_DIR(":/lilypond/exercises");
	const int VERSION(2);							// 1: with the drawings, they are not read anymore
	const int MAX_COUNT(2000);					// Folders and exercises
	const int MAX_DEPTH(20);					// Sub-folders
	const int MAX_NAME(200);
	const int MAX_DESCRIPTION(20000);
	const qint64 MAX_FILE_SIZE(500*1024*1024);
	const qint64 MAX_SOURCE_SIZE(20*1024*1024);

	QString getProvidedPath(const QString& name) {return QString("%1/%2.ly").arg(PROVIDED_DIR, name);}

	/// @return Only the texts. The source is empty if this exercise is not in this version
	Score readProvided(const QString& name)
	{
		static std::map<QString, Score> scores;
		const auto it = scores.find(name);
		if (it!=scores.end())
		{
			return it->second;
		}
		QFile file(getProvidedPath(name));
		Score score;
		if (QRegularExpression("^[\\w-]+$").match(name).hasMatch() && file.open(QIODevice::ReadOnly))
		{
			score.source = QString::fromUtf8(file.readAll());
			score.readTexts();
			scores[name] = score;
		}
		return score;
	}

	QJsonArray readProvidedLists()
	{
		QFile file(QString(PROVIDED_DIR)+"/lists.json");
		return file.open(QIODevice::ReadOnly) ? QJsonDocument::fromJson(file.readAll()).array() : QJsonArray();
	}

	/// @return Empty if it does not exist
	QJsonObject findProvidedList(const QString& title)
	{
		for (const QJsonValue& list : readProvidedLists())
		{
			if (list["title"].toString()==title)
			{
				return list.toObject();
			}
		}
		return QJsonObject();
	}

	bool isProvidedIn(const std::vector<ExerciseList::Node*>& nodes, const QString& name)
	{
		return std::any_of(nodes.begin(), nodes.end(), [&name](const ExerciseList::Node* pNode) {return pNode->provided==name;});
	}

	QString getFullText(const ExerciseList::Node& folder)
	{
		return ExerciseList::isScore(folder) ? QObject::tr("\"My Scores\" is full: %1 folders and scores at most.").arg(MAX_COUNT)
				: QObject::tr("The pack is full: %1 folders and exercises at most.").arg(MAX_COUNT);
	}

	QString writeJson(const QString& path, const QJsonObject& object)
	{
		const QByteArray& data = QJsonDocument(object).toJson(QJsonDocument::Indented);
		QSaveFile file(path);
		return file.open(QIODevice::WriteOnly) && file.write(data)==data.size() && file.commit() ? QString() : file.errorString();
	}

	QString readJson(const QString& path, QJsonObject& rObject)
	{
		QFile file(path);
		if (!file.open(QIODevice::ReadOnly))
		{
			return file.errorString();
		}
		if (file.size()>MAX_FILE_SIZE)
		{
			return QObject::tr("This file is too big.");
		}
		rObject = QJsonDocument::fromJson(file.readAll()).object();
		return QString();
	}

	void addExercises(const ExerciseList::Node& folder, std::vector<ExerciseList::Node*>& rNodes)
	{
		for (const ExerciseList::Node::Ptr& pNode : folder.children)
		{
			if (pNode->bFolder)
			{
				addExercises(*pNode, rNodes);
			}
			else
			{
				rNodes.push_back(pNode.get());
			}
		}
	}
}

const char* const ExerciseList::SUFFIX = "exercisepack";
const char* const ExerciseList::OLD_SUFFIX = "exerciselist";

QString ExerciseList::toName(const QString& text)
{
	const QString name = text.simplified().left(MAX_NAME);
	return name.isEmpty() ? QString("?") : name;
}

bool ExerciseList::isListFile(const QString& path)
{
	const QString suffix = QFileInfo(path).suffix().toLower();
	return suffix==SUFFIX || suffix==OLD_SUFFIX;
}

ExerciseList::Node::Node():
	id(0),
	bFolder(false),
	pParent(nullptr),
	bExpanded(true),
	repeatCount(1),
	attemptId(0),
	oldAttemptId(0)
{
	static int lastId = SCORES;
	id = ++lastId;
}

QString ExerciseList::Node::load()
{
	if (!score.isEmpty())
	{
		return QString();
	}
	if (!provided.isEmpty())
	{
		score = readProvided(provided);
	}
	if (score.source.isEmpty())
	{
		return QObject::tr("The exercise \"%1\" is not in this version of eProDrums.").arg(name);
	}
	ScoreCache::read(score);
	return QString();
}

QString ExerciseList::Node::getKey() const
{
	return provided.isEmpty() ? "score:"+getDigest((score.source.isEmpty() ? score.title : SongPassage::removeLastRests(SongPassage::removeMarks(Score::Song::remove(score.source)))).toUtf8()) : "eprodrums:"+provided;
}

Score ExerciseList::Node::getTexts() const
{
	if (!provided.isEmpty())
	{
		return readProvided(provided);
	}
	Score texts;
	texts.title = score.title;
	texts.instructions = score.instructions;
	texts.source = score.source;
	return texts;
}

void ExerciseList::Node::setScore(const Score& newScore)
{
	score = newScore;
	provided.clear();
	ScoreCache::write(score);
}

bool ExerciseList::Node::isSourceChanged() const
{
	if (path.isEmpty() || digest.isEmpty() || !isLocalPath(path))
	{
		return false;
	}
	QFile file(path);
	return file.open(QIODevice::ReadOnly) && file.size()<=MAX_SOURCE_SIZE && getDigest(file.readAll())!=digest;
}

bool ExerciseList::Node::contains(const Node* pNode) const
{
	while (pNode && pNode!=this)
	{
		pNode = pNode->pParent;
	}
	return pNode==this;
}

ExerciseList::ExerciseList(): _pRoot(new Node), _pScores(new Node)
{
	_pRoot->id = ROOT;
	_pRoot->bFolder = true;
	_pScores->id = SCORES;
	_pScores->bFolder = true;
}

const ExerciseList::Node& ExerciseList::getTop(const Node& node)
{
	return node.pParent ? getTop(*node.pParent) : node;
}

bool ExerciseList::isScore(const Node& node)
{
	return getTop(node).id==SCORES;
}

bool ExerciseList::isOutOfReach(const Node& node, bool bNoPedal, bool bNoControl)
{
	if (node.bFolder || node.provided.isEmpty() || (!bNoPedal && !bNoControl))
	{
		return false;
	}
	struct Counts
	{
		int all;
		int pedal;
		int open;
	};
	static std::map<QString, Counts> cache;
	auto it = cache.find(node.provided);
	if (it==cache.end())
	{
		// The notes as they are written: a repeat is counted once
		static const QRegularExpression COMMENT("^%[^\n]*$", QRegularExpression::MultilineOption);
		static const QRegularExpression NOTE("(?<![\\\\A-Za-z])(bda?|sn|ss|hh(?:c|o|ho|p)?|tom(?:h|mh|ml|l|fh|fl)|cym(?:c[ab]?|r[ab]?|s|ch)|rb|cb)(?![A-Za-z])");
		static const QRegularExpression OPEN("\\\\(open|halfopen)(?![A-Za-z])");
		const QString source = node.getTexts().source.remove(COMMENT);
		Counts counts = {0, 0, 0};
		QRegularExpressionMatchIterator notes = NOTE.globalMatch(source);
		while (notes.hasNext())
		{
			const QString name = notes.next().captured(1);
			++counts.all;
			counts.pedal += name=="hhp";
			counts.open += name=="hho" || name=="hhho";
		}
		QRegularExpressionMatchIterator marks = OPEN.globalMatch(source);
		while (marks.hasNext())
		{
			marks.next();
			++counts.open;
		}
		it = cache.insert(std::make_pair(node.provided, counts)).first;
	}
	const int count = std::min(it->second.all, (bNoPedal ? it->second.pedal : 0)+(bNoControl ? it->second.open : 0));
	return count>0 && 100*count>=OUT_OF_REACH_PERCENT*it->second.all;
}

ExerciseList::Node* ExerciseList::find(int id) const
{
	std::vector<Node*> nodes = {_pScores.get(), _pRoot.get()};
	while (!nodes.empty())
	{
		Node* pNode = nodes.back();
		nodes.pop_back();
		if (pNode->id==id)
		{
			return pNode;
		}
		for (const Node::Ptr& pChild : pNode->children)
		{
			nodes.push_back(pChild.get());
		}
	}
	return nullptr;
}

std::vector<ExerciseList::Node*> ExerciseList::getExercises() const
{
	std::vector<Node*> nodes;
	addExercises(*_pRoot, nodes);
	addExercises(*_pScores, nodes);
	return nodes;
}

int ExerciseList::count(const Node& node)
{
	int result = 1;
	for (const Node::Ptr& pChild : node.children)
	{
		result += count(*pChild);
	}
	return result;
}

int ExerciseList::getDepth(const Node& node)
{
	return node.pParent ? getDepth(*node.pParent)+1 : 0;
}

int ExerciseList::getHeight(const Node& node)
{
	int height = 0;
	for (const Node::Ptr& pChild : node.children)
	{
		height = std::max(height, getHeight(*pChild));
	}
	return height+(node.bFolder ? 1 : 0);
}

QString ExerciseList::add(Node::Ptr pNode, int folder, int position)
{
	Node* pFolder = find(folder);
	pFolder = pFolder && pFolder->bFolder ? pFolder : _pRoot.get();
	if (count(getTop(*pFolder))+count(*pNode)>MAX_COUNT+1)
	{
		return getFullText(*pFolder);
	}
	if (getDepth(*pFolder)+getHeight(*pNode)>MAX_DEPTH)
	{
		return QObject::tr("There are too many sub-folders.");
	}
	pNode->name = toName(pNode->name);
	pNode->pParent = pFolder;
	const int size = int(pFolder->children.size());
	pFolder->children.insert(pFolder->children.begin()+(position<0 ? size : std::min(position, size)), std::move(pNode));
	return QString();
}

QString ExerciseList::move(const std::vector<int>& ids, int folder, int position)
{
	Node* pFolder = find(folder);
	if (!pFolder || !pFolder->bFolder)
	{
		return QObject::tr("This folder does not exist.");
	}
	std::vector<Node*> nodes;
	for (int id : ids)
	{
		Node* pNode = find(id);
		if (!pNode || !pNode->pParent)
		{
			return QObject::tr("This exercise or folder does not exist.");
		}
		if (pNode->contains(pFolder))
		{
			return QObject::tr("A folder can't be moved into itself.");
		}
		if (&getTop(*pNode)!=&getTop(*pFolder) && count(getTop(*pFolder))+count(*pNode)>MAX_COUNT+1) // From a list to the other one
		{
			return getFullText(*pFolder);
		}
		if (getDepth(*pFolder)+getHeight(*pNode)>MAX_DEPTH)
		{
			return QObject::tr("There are too many sub-folders.");
		}
		nodes.push_back(pNode);
	}

	// They are inserted before the first one which stays there
	const Node* pNext = nullptr;
	for (size_t i=position<0 ? pFolder->children.size() : size_t(position); i<pFolder->children.size() && !pNext; ++i)
	{
		const Node* pChild = pFolder->children[i].get();
		pNext = std::find(nodes.begin(), nodes.end(), pChild)==nodes.end() ? pChild : nullptr;
	}
	for (Node* pNode : nodes)
	{
		Node::Ptr pMoved = remove(pNode->id);
		if (pMoved)
		{
			const auto it = std::find_if(pFolder->children.begin(), pFolder->children.end(), [pNext](const Node::Ptr& p) {return p.get()==pNext;});
			pMoved->pParent = pFolder;
			pFolder->children.insert(it, std::move(pMoved));
		}
	}
	return QString();
}

ExerciseList::Node::Ptr ExerciseList::remove(int id)
{
	Node* pNode = find(id);
	if (!pNode || !pNode->pParent)
	{
		return Node::Ptr();
	}
	std::vector<Node::Ptr>& rChildren = pNode->pParent->children;
	const auto it = std::find_if(rChildren.begin(), rChildren.end(), [pNode](const Node::Ptr& p) {return p.get()==pNode;});
	Node::Ptr pRemoved = std::move(*it);
	rChildren.erase(it);
	pRemoved->pParent = nullptr;
	return pRemoved;
}

void ExerciseList::separate(Node::Ptr pNode, Nodes& rNodes)
{
	std::vector<Node::Ptr> children;
	children.swap(pNode->children);
	for (Node::Ptr& pChild : children) {separate(std::move(pChild), rNodes);}
	pNode->pParent = nullptr;
	const int id = pNode->id;
	rNodes[id] = std::move(pNode);
}

void ExerciseList::remove(int id, Nodes& rOthers)
{
	if (Node::Ptr pNode = remove(id))
	{
		separate(std::move(pNode), rOthers);
	}
}

ExerciseList::Shape ExerciseList::getShape(const Node& node)
{
	Shape shape = {node.id, node.name, std::vector<Shape>()};
	for (const Node::Ptr& pChild : node.children) {shape.children.push_back(getShape(*pChild));}
	return shape;
}

ExerciseList::Shape ExerciseList::getShape() const
{
	return getShape(*_pRoot);
}

ExerciseList::Shape ExerciseList::getScoresShape() const
{
	return getShape(*_pScores);
}

void ExerciseList::setShape(Node& rFolder, const Shape& shape, Nodes& rNodes)
{
	for (const Shape& child : shape.children)
	{
		const auto it = rNodes.find(child.id);
		if (it==rNodes.end())
		{
			continue;
		}
		Node::Ptr pNode = std::move(it->second);
		rNodes.erase(it);
		pNode->name = child.name;
		pNode->pParent = &rFolder;
		setShape(*pNode, child, rNodes);
		rFolder.children.push_back(std::move(pNode));
	}
}

void ExerciseList::setShape(const Shape& shape, const Shape& scores, Nodes& rOthers)
{
	// Everything is taken out first: a node can go from a list to the other one
	for (Node* pTop : {_pRoot.get(), _pScores.get()})
	{
		std::vector<Node::Ptr> children;
		children.swap(pTop->children);
		for (Node::Ptr& pChild : children) {separate(std::move(pChild), rOthers);}
	}
	setShape(*_pRoot, shape, rOthers);
	setShape(*_pScores, scores, rOthers);
}

void ExerciseList::takePack(ExerciseList& rOther)
{
	_pRoot.swap(rOther._pRoot);
	title.swap(rOther.title);
	description.swap(rOther.description);
}

bool ExerciseList::moveToScores(const QStringList& names)
{
	std::vector<int> ids;
	for (const Node::Ptr& pChild : _pRoot->children)
	{
		if (pChild->bFolder && names.contains(pChild->name))
		{
			ids.push_back(pChild->id);
		}
	}
	return !ids.empty() && move(ids, SCORES).isEmpty();
}

bool ExerciseList::isSame(const Node& folder, const Node& other)
{
	if (folder.children.size()!=other.children.size())
	{
		return false;
	}
	for (size_t i=0; i<folder.children.size(); ++i)
	{
		const Node& node = *folder.children[i];
		const Node& otherNode = *other.children[i];
		if (node.bFolder!=otherNode.bFolder || node.name!=otherNode.name || node.provided!=otherNode.provided || (!node.bFolder && node.provided.isEmpty()) || !isSame(node, otherNode))
		{
			return false;
		}
	}
	return true;
}

bool ExerciseList::isSamePack(const ExerciseList& other) const
{
	return description==other.description && isSame(*_pRoot, *other._pRoot);
}

QStringList ExerciseList::getProvidedFiles()
{
	QStringList files;
	const QDir dir(PROVIDED_DIR);
	for (const QString& name : dir.entryList({"*.ly"}, QDir::Files, QDir::Name))
	{
		files << dir.filePath(name);
	}
	return files;
}

QStringList ExerciseList::getProvidedLists()
{
	QStringList titles;
	for (const QJsonValue& list : readProvidedLists())
	{
		titles << list["title"].toString();
	}
	return titles;
}

QString ExerciseList::readProvidedList(const QString& providedTitle)
{
	const QJsonObject& content = findProvidedList(providedTitle);
	if (content.isEmpty())
	{
		return QObject::tr("The pack \"%1\" is not in this version of eProDrums.").arg(providedTitle);
	}
	ExerciseList list;
	list.title = providedTitle;
	list.description = content["description"].toString();
	list.addProvided(providedTitle);
	takePack(list);
	return QString();
}

bool ExerciseList::hasAll(const QJsonArray& folders, const std::vector<Node*>& nodes)
{
	for (const QJsonValue& folder : folders)
	{
		for (const QJsonValue& exercise : folder["exercises"].toArray())
		{
			if (!isProvidedIn(nodes, exercise.toString()))
			{
				return false;
			}
		}
		if (!hasAll(folder["folders"].toArray(), nodes))
		{
			return false;
		}
	}
	return true;
}

bool ExerciseList::hasAllProvided(const QString& providedTitle) const
{
	return hasAll(findProvidedList(providedTitle)["folders"].toArray(), getExercises());
}

/**
 * The folders without a new exercise are not added.
 * @param nodes Exercises which are already there
 */
bool ExerciseList::addFolders(const QJsonArray& folders, int parent, const std::vector<Node*>& nodes)
{
	bool bAdded = false;
	for (const QJsonValue& value : folders)
	{
		if (hasAll(QJsonArray{value}, nodes))
		{
			continue;
		}
		const int folder = getFolder(value["folder"].toString(), parent, value["expanded"].toBool());
		for (const QJsonValue& exercise : value["exercises"].toArray())
		{
			const QString name = exercise.toString();
			if (!isProvidedIn(nodes, name))
			{
				Node::Ptr pNode(new Node);
				pNode->provided = name;
				pNode->name = toName(readProvided(name).title);
				bAdded = add(std::move(pNode), folder).isEmpty() || bAdded;
			}
		}
		bAdded = addFolders(value["folders"].toArray(), folder, nodes) || bAdded;
	}
	return bAdded;
}

bool ExerciseList::addProvided(const QString& providedTitle)
{
	const std::vector<Node*>& nodes = getExercises();
	const QJsonArray folders = findProvidedList(providedTitle)["folders"].toArray();
	return !hasAll(folders, nodes) && addFolders(folders, title==providedTitle ? int(ROOT) : getFolder(providedTitle, ROOT, true), nodes);
}

int ExerciseList::getFolder(const QString& name, int parent, bool bExpanded)
{
	for (const Node::Ptr& pNode : find(parent)->children)
	{
		if (pNode->bFolder && pNode->name==name)
		{
			return pNode->id;
		}
	}
	Node::Ptr pFolder(new Node);
	pFolder->bFolder = true;
	pFolder->bExpanded = bExpanded;
	pFolder->name = name;
	const int id = pFolder->id;
	return add(std::move(pFolder), parent).isEmpty() ? id : parent; // The list can be full
}

bool ExerciseList::isLocalPath(const QString& path)
{
	const QString clean = QDir::fromNativeSeparators(path);
	return QDir::isAbsolutePath(clean) && !clean.startsWith("//") && clean.indexOf(':', 2)<0;
}

QString ExerciseList::getDigest(const QByteArray& data)
{
	return QString::fromLatin1(QCryptographicHash::hash(data, QCryptographicHash::Sha1).toHex());
}

QJsonArray ExerciseList::toArray(const Node& folder, const QDir* pDir)
{
	QJsonArray items;
	for (const Node::Ptr& pNode : folder.children)
	{
		QJsonObject object;
		if (pNode->bFolder)
		{
			object = QJsonObject{{"folder", pNode->name}, {"expanded", pNode->bExpanded}, {"items", toArray(*pNode, pDir)}};
		}
		else
		{
			object["name"] = pNode->name;
			object["times"] = pNode->repeatCount;
			if (!pNode->provided.isEmpty())
			{
				object["provided"] = pNode->provided; // The score of the installed version is used
			}
			else
			{
				object["title"] = pNode->score.title;
				object["instructions"] = pNode->score.instructions;
				object["lilypond"] = pNode->score.source;
			}
			if (!pNode->path.isEmpty())
			{
				const QString relative = pDir ? pDir->relativeFilePath(pNode->path) : QString();
				object["file"] = relative.isEmpty() || relative.startsWith("..") ? pNode->path : relative;
				object["file_digest"] = pNode->digest;
			}
		}
		items.append(object);
	}
	return items;
}

QJsonObject ExerciseList::toJson(const Node& folder, const QString& listTitle, const QString& listDescription, const QDir* pDir)
{
	return QJsonObject{{"format", FORMAT}, {"version", VERSION}, {"title", listTitle}, {"description", listDescription}, {"items", toArray(folder, pDir)}};
}

QJsonObject ExerciseList::toJson(const QDir* pDir) const
{
	return toJson(*_pRoot, title, description, pDir);
}

QString ExerciseList::addChildren(Node& rFolder, const QJsonArray& items, const QDir& dir, int depth, int& rCount)
{
	for (const QJsonValue& value : items)
	{
		const QJsonObject& object = value.toObject();
		if (++rCount>MAX_COUNT || depth>MAX_DEPTH)
		{
			return QObject::tr("This pack is too big.");
		}
		Node::Ptr pNode(new Node);
		pNode->pParent = &rFolder;
		pNode->bFolder = object.contains("folder");
		pNode->name = toName(object[pNode->bFolder ? "folder" : "name"].toString());
		if (pNode->bFolder)
		{
			pNode->bExpanded = object["expanded"].toBool(true);
			const QString& error = addChildren(*pNode, object["items"].toArray(), dir, depth+1, rCount);
			if (!error.isEmpty())
			{
				return error;
			}
		}
		else
		{
			pNode->repeatCount = std::clamp(object["times"].toInt(1), 0, 99);
			pNode->provided = object["provided"].toString();
			const QJsonObject& texts = object.contains("score") ? object["score"].toObject() : object; // Version 1
			pNode->score.title = texts["title"].toString();
			pNode->score.instructions = texts["instructions"].toString();
			pNode->score.source = texts["lilypond"].toString();
			if (pNode->provided.isEmpty() && pNode->score.source.isEmpty())
			{
				return QObject::tr("The score of \"%1\" is missing.").arg(pNode->name);
			}
			const QString path = object["file"].toString();
			pNode->path = path.isEmpty() || QDir::isAbsolutePath(path) ? path : QDir::cleanPath(dir.filePath(path));
			pNode->digest = object["file_digest"].toString();
		}
		rFolder.children.push_back(std::move(pNode));
	}
	return QString();
}

QString ExerciseList::fromJson(const QJsonObject& object, const QDir& dir, Node& rFolder)
{
	if (object["format"].toString()!=FORMAT)
	{
		return QObject::tr("This file is not an exercise pack.");
	}
	if (object["version"].toInt()>VERSION)
	{
		return QObject::tr("This pack was written by a newer version of eProDrums.");
	}
	Node folder;
	int newCount = 0;
	const QString& error = addChildren(folder, object["items"].toArray(), dir, 0, newCount);
	if (error.isEmpty())
	{
		rFolder.children.swap(folder.children);
		for (const Node::Ptr& pChild : rFolder.children) {pChild->pParent = &rFolder;}
	}
	return error;
}

QString ExerciseList::fromJson(const QJsonObject& object, const QDir& dir)
{
	const QString& error = fromJson(object, dir, *_pRoot);
	if (error.isEmpty())
	{
		title = object["title"].toString().simplified().left(MAX_NAME);
		description = object["description"].toString().left(MAX_DESCRIPTION);
	}
	return error;
}

QString ExerciseList::write(const QString& path) const
{
	const QDir dir = QFileInfo(path).absoluteDir();
	return writeJson(path, toJson(&dir));
}

QString ExerciseList::read(const QString& path)
{
	QJsonObject object;
	const QString& error = readJson(path, object);
	return error.isEmpty() ? fromJson(object, QFileInfo(path).absoluteDir()) : error;
}

QString ExerciseList::writeScores(const QString& path) const
{
	const QDir dir = QFileInfo(path).absoluteDir();
	return writeJson(path, toJson(*_pScores, "My Scores", QString(), &dir));
}

QString ExerciseList::readScores(const QString& path)
{
	QJsonObject object;
	const QString& error = readJson(path, object);
	return error.isEmpty() ? fromJson(object, QFileInfo(path).absoluteDir(), *_pScores) : error;
}
