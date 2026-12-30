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

#include <QtGui/QColor>
#include <QtWidgets/QPushButton>
#include <QtWidgets/QWidget>

#include <vector>

/**
 * List of the next things to do after an exercise. It is used with the mouse, or from the drum kit: two pads move the selection, another one
 * chooses.
 */
class ReportActions : public QWidget
{
	Q_OBJECT

signals:
	void signalAction(int action);

public:
	/// In the order of the list
	enum Action
	{
		AGAIN,
		FASTER,
		WORK,
		NEXT,
		PREVIOUS,
		ACTION_COUNT
	};

	/// The pads and what they do now
	struct Commands
	{
		enum State
		{
			OFF,		///< Only the mouse
			WAITING,	///< The last hits of the user are not commands
			INACTIVE,	///< The user is in another application
			READY
		};

		/// Empty name: this pad is not on the drum kit
		struct Pad
		{
			QString	name;
			QColor	color;

			bool operator==(const Pad& other) const {return name==other.name && color==other.color;}
		};

		Commands(): state(OFF), seconds(0) {}

		bool operator==(const Commands& other) const
		{
			return state==other.state && seconds==other.seconds && up==other.up && down==other.down && choose==other.choose && cancel==other.cancel;
		}

		State	state;
		int		seconds;	///< Before READY
		Pad		up;
		Pad		down;
		Pad		choose;
		Pad		cancel;
	};

	explicit ReportActions(QWidget* pParent=nullptr);
	virtual ~ReportActions();

	/// @param detail Second line, can be empty
	void setAction(Action action, bool bVisible, const QString& title=QString(), const QString& detail=QString(), const QString& toolTip=QString());

	/// After setAction()
	/// @param action Selected at the beginning
	void setBest(Action action);
	void selectBest();
	Action getSelected() const {return _selected;}

	/// @param step -1: up, 1: down. After the last one, it goes back to the first one
	void move(int step);
	void choose();

	void setCommands(const Commands& commands);
	const Commands& getCommands() const {return _commands;}

	int getVisibleCount() const {return int(getVisibleActions().size());}

	/// Without the second lines
	void setCompact(bool state);

private:
	class Button;
	class Legend;

	std::vector<Action> getVisibleActions() const;
	void select(Action action);
	void updateButtons();

private:
	std::vector<Button*>	_buttons;	///< By action
	Legend*					_pLegend;
	Commands				_commands;
	Action					_best;
	Action					_selected;
	bool					_bMoved;	///< The user has another choice than the best one
};
