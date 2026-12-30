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
#include "Score.h"

#include <QtCore/QDir>
#include <QtCore/QJsonObject>
#include <QtCore/QString>
#include <QtCore/QStringList>

#include <map>
#include <memory>
#include <vector>

/**
 * Exercises in folders and sub-folders, with a description. The file contains the LilyPond text of the scores, without their drawing: it is
 * small, and it can be given to someone else without the files of the scores. The results are not in the file.
 *
 * A second list, "My Scores", has the scores that the user adds for themselves: the songs, the patterns, the dropped files. It is in no pack,
 * and it stays when another pack is read, see writeScores().
 */
class ExerciseList
{
public:
	/// Exercise or folder
	struct Node
	{
		typedef std::unique_ptr<Node> Ptr;

		Node();

		int					id;			///< Never used again, even in another list
		bool				bFolder;
		QString				name;		///< In the list
		Node*				pParent;	///< Null for the root

		// Folder
		std::vector<Ptr>	children;
		bool				bExpanded;

		// Exercise
		QString				provided;	///< Name of the file of eProDrums, empty for the scores of the user
		Score				score;		///< Only the texts until it is drawn, nothing for the ones of eProDrums until load()
		ExerciseTake		take;		///< Last result, not in the file
		QString				path;		///< LilyPond file which was drawn, empty if there is none
		QString				digest;		///< Of the content of this file
		int					repeatCount;
		qint64				attemptId;	///< Of the last result in the Statistics, 0 if it is not there
		ExerciseTake		oldTake;	///< Last result before "Reset the Result"
		qint64				oldAttemptId;

		/// @return Same key for the same music, even with another name or in another list
		QString getKey() const;

		/// Reads the texts, and the drawing if LilyPond has already drawn it: the score is empty if it has not
		/// @return Error message, empty if the score can be drawn
		QString load();

		/// @return Title, instructions and source, without the drawing. The source is empty if this exercise is not in this version
		Score getTexts() const;

		/// The score of the user is replaced
		void setScore(const Score& newScore);

		/// @return true if the LilyPond file is not the one which was drawn anymore
		bool isSourceChanged() const;

		/// @return true if it is this node or if it is in this folder
		bool contains(const Node* pNode) const;
	};

	static const int ROOT = 0;		///< Id of the first level of the pack
	static const int SCORES = 1;	///< Id of the first level of "My Scores"
	static const int END = -1;		///< Position after the last one

	static const char* const SUFFIX;	///< Of the files, without the dot
	static const char* const OLD_SUFFIX;	///< They can still be opened

	/// Name written in the list for this text
	static QString toName(const QString& text);

	/// @return true if it is the name of a file of exercises
	static bool isListFile(const QString& path);

	/// Name and place of all the nodes, without their content
	struct Shape
	{
		int					id;
		QString				name;
		std::vector<Shape>	children;

		bool operator==(const Shape& other) const {return id==other.id && name==other.name && children==other.children;}
	};

	typedef std::map<int, Node::Ptr> Nodes;	///< By id

public:
	ExerciseList();

	const Node& getRoot() const {return *_pRoot;}
	const Node& getScores() const {return *_pScores;}	///< First level of "My Scores"

	/// @return true if it is in "My Scores", false if it is in the pack or in no list
	static bool isScore(const Node& node);

	/// In %. An exercise is about what a drum kit can't do from this share of its written notes
	static const int OUT_OF_REACH_PERCENT = 30;

	/**
	 * @param bNoPedal The drum kit has no trigger for the hi-hat pedal: it can't play its notes
	 * @param bNoControl The drum kit does not tell if the hi-hat is open: it can't play an open note
	 * @return true for an exercise of eProDrums which is about what this drum kit can't do. Never for a score of the user
	 */
	static bool isOutOfReach(const Node& node, bool bNoPedal, bool bNoControl);

	/// @return Null if it does not exist. The two lists are searched
	Node* find(int id) const;

	/// Without the folders, in the order of the pack, then of "My Scores"
	std::vector<Node*> getExercises() const;

	/// @param folder The first level of the pack is used if it does not exist
	/// @return Error message, empty if it is added
	QString add(Node::Ptr pNode, int folder=ROOT, int position=END);

	/// @param position In the folder before the move
	/// @return Error message, empty if they are moved
	QString move(const std::vector<int>& ids, int folder, int position=END);

	/// @param[in,out] rOthers Receives what was removed, see setShape()
	void remove(int id, Nodes& rOthers);

	Shape getShape() const;				///< Of the pack
	Shape getScoresShape() const;

	/// @param[in,out] rOthers Nodes which are not in the lists. They come back if they are in these shapes, and the ones which are not in them anymore are added
	void setShape(const Shape& shape, const Shape& scores, Nodes& rOthers);

	/// The pack of the other list replaces the one of this list, with its title and its description. "My Scores" does not change
	void takePack(ExerciseList& rOther);

	/// Folders of the first level of the pack with one of these names go to "My Scores", with their results
	/// @return false if there is none
	bool moveToScores(const QStringList& names);

	/// @return true if the two packs have the same folders and the same exercises of eProDrums, and nothing else
	bool isSamePack(const ExerciseList& other) const;

	/// Titles of the lists of eProDrums, the first one is the default one
	static QStringList getProvidedLists();

	/// This list becomes one of eProDrums. It is not changed if there is an error
	/// @return Error message, empty if it is done
	QString readProvidedList(const QString& providedTitle);

	/// Adds the exercises of a list of eProDrums which are not in this one, in their folders
	/// @return false if they are all there
	bool addProvided(const QString& providedTitle);
	bool hasAllProvided(const QString& providedTitle) const;

	/// LilyPond files of the exercises of eProDrums
	static QStringList getProvidedFiles();

	/// A path of another computer would send the login of the user to it
	static bool isLocalPath(const QString& path);

	static QString getDigest(const QByteArray& data);

	/// @return Error message, empty if the file is written
	QString write(const QString& path) const;

	/// @return Error message, empty if the file is read. The pack is not changed if there is an error
	QString read(const QString& path);

	/// "My Scores", in a file of the same kind as a pack
	QString writeScores(const QString& path) const;
	QString readScores(const QString& path);

	/// @param pDir The files of the scores in this folder have a relative path, null: always the complete path
	QJsonObject toJson(const QDir* pDir) const;
	QString fromJson(const QJsonObject& object, const QDir& dir);

	QString title;			///< Of the pack. Name if it has no file: the one of the list of eProDrums it comes from
	QString description;	///< Of the pack

private:
	/// @return Id of the folder with this name, created if it does not exist
	int getFolder(const QString& name, int parent, bool bExpanded);

	/// @return What was removed, null if it does not exist
	Node::Ptr remove(int id);

	/// The folder and its content are not in a list anymore
	static void separate(Node::Ptr pNode, Nodes& rNodes);
	static Shape getShape(const Node& node);
	static const Node& getTop(const Node& node);	///< First level of its list, itself if it is in no list
	static bool isSame(const Node& folder, const Node& other);
	static QJsonObject toJson(const Node& folder, const QString& listTitle, const QString& listDescription, const QDir* pDir);

	/// @param[in,out] rFolder Receives the items of the file. It is not changed if there is an error
	static QString fromJson(const QJsonObject& object, const QDir& dir, Node& rFolder);
	static void setShape(Node& rFolder, const Shape& shape, Nodes& rNodes);

	/// @return true if all the exercises are in nodes
	static bool hasAll(const QJsonArray& folders, const std::vector<Node*>& nodes);
	bool addFolders(const QJsonArray& folders, int parent, const std::vector<Node*>& nodes);

	static int count(const Node& node);
	static int getDepth(const Node& node);			///< 0 for the first level
	static int getHeight(const Node& node);			///< Folders inside this one, itself included
	static QString addChildren(Node& rFolder, const QJsonArray& items, const QDir& dir, int depth, int& rCount);
	static QJsonArray toArray(const Node& folder, const QDir* pDir);

private:
	std::unique_ptr<Node> _pRoot;
	std::unique_ptr<Node> _pScores;
};
